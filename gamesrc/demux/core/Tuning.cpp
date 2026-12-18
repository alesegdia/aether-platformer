#include "demux/core/Tuning.h"

#include "demux/core/DemuxLog.h"

#include "inipp/inipp.h"

#include <algorithm>
#include <cctype>
#include <charconv>
#include <cmath>
#include <cstdint>
#include <fstream>
#include <set>
#include <string>
#include <system_error>
#include <type_traits>
#include <utility>

namespace Demux {

namespace {

constexpr const char* kTuningPath = "assets/demux/tuning.ini";

// Keys of the rumble effects in the [rumble] section, in rumble::Effect order.
constexpr std::array<const char*, std::size_t(rumble::Effect::Count)> kRumbleKeys = {
    "shot", "dash", "enemy_hit", "pickup", "enemy_killed", "super_jump", "player_hurt", "player_death",
};

// Fast speeds are capped under a tile (8 px) per update: the tile solver checks where a move
// ends, not what it crosses, so faster entities could pass through walls and floors.
constexpr float kMaxSolidSpeed = 29.f;

Tuning g_tuning;

bool IsSeparator(char c)
{
    return std::isspace(static_cast<unsigned char>(c)) != 0 || c == ',';
}

// Exactly `count` numbers, separated by spaces or commas.
template <typename T>
bool ParseNumbers(const std::string& text, T* values, std::size_t count)
{
    const char* it = text.data();
    const char* const end = it + text.size();
    for (std::size_t i = 0; i < count; ++i)
    {
        while (it != end && IsSeparator(*it))
        {
            ++it;
        }
        const std::from_chars_result result = std::from_chars(it, end, values[i]);
        if (result.ec != std::errc())
        {
            return false;
        }
        if constexpr (std::is_floating_point_v<T>)
        {
            if (!std::isfinite(values[i]))
            {
                return false;
            }
        }
        it = result.ptr;
    }
    while (it != end && IsSeparator(*it))
    {
        ++it;
    }
    return it == end;
}

// Typed reads from the parsed file, each with its valid range, as lichwarrior's AppGlobalConfig
// does them. A key the file lacks keeps its default quietly. A value of the wrong shape keeps it
// and is logged; one out of range is clamped and logged. Keys nothing reads are logged at the end,
// since they are most likely typos.
class TuningReader
{
public:
    explicit TuningReader(const inipp::Ini<char>& ini)
        : m_ini(ini)
    {
    }

    void Read(const std::string& section, const std::string& key, float& value, float min, float max)
    {
        float parsed = 0.f;
        if (Parse(section, key, &parsed, 1, "a number"))
        {
            value = Clamp(section, key, parsed, min, max);
        }
    }

    void Read(const std::string& section, const std::string& key, int& value, int min, int max)
    {
        int parsed = 0;
        if (Parse(section, key, &parsed, 1, "a whole number"))
        {
            value = Clamp(section, key, parsed, min, max);
        }
    }

    void Read(const std::string& section, const std::string& key, bool& value)
    {
        const std::string* text = Find(section, key);
        if (text == nullptr)
        {
            return;
        }

        std::string word;
        for (const char c : *text)
        {
            word += char(std::tolower(static_cast<unsigned char>(c)));
        }

        if (word == "true" || word == "yes" || word == "on" || word == "1")
        {
            value = true;
        }
        else if (word == "false" || word == "no" || word == "off" || word == "0")
        {
            value = false;
        }
        else
        {
            LogInvalid(section, key, *text, "true or false");
        }
    }

    void Read(const std::string& section, const std::string& key, StatCurve& curve, float min, float max)
    {
        float parsed[2] = {};
        if (Parse(section, key, parsed, 2, "two numbers (at 0 points, at 10 points)"))
        {
            curve.atZero = Clamp(section, key, parsed[0], min, max);
            curve.atTen = Clamp(section, key, parsed[1], min, max);
        }
    }

    void Read(const std::string& section, const std::string& key, rumble::Pattern& pattern)
    {
        float parsed[3] = {};
        if (Parse(section, key, parsed, 3, "three numbers (low motor, high motor, milliseconds)"))
        {
            pattern.low = Clamp(section, key, parsed[0], 0.f, 1.f);
            pattern.high = Clamp(section, key, parsed[1], 0.f, 1.f);
            pattern.durationMs = uint32_t(std::lround(Clamp(section, key, parsed[2], 0.f, 5000.f)));
        }
    }

    void Read(const std::string& section, ZonePickups& zone)
    {
        Read(section, "heals", zone.heals, 0, 100);
        Read(section, "gauge_upgrades", zone.gaugeUpgrades, 0, 100);
        Read(section, "stamina_upgrades", zone.staminaUpgrades, 0, 100);
        Read(section, "ability_points", zone.abilityPoints, 0, 100);
    }

    void LogUnreadKeys() const
    {
        for (const auto& [section, values] : m_ini.sections)
        {
            for (const auto& value : values)
            {
                if (m_read.count({ section, value.first }) == 0)
                {
                    AETHER_LOG(LogDemux, Warning, "{}: unknown key '{}' in [{}], ignored.", kTuningPath, value.first, section);
                }
            }
        }
    }

private:
    const std::string* Find(const std::string& section, const std::string& key)
    {
        m_read.insert({ section, key });
        const auto sectionIt = m_ini.sections.find(section);
        if (sectionIt == m_ini.sections.end())
        {
            return nullptr;
        }
        const auto valueIt = sectionIt->second.find(key);
        return valueIt == sectionIt->second.end() ? nullptr : &valueIt->second;
    }

    template <typename T>
    bool Parse(const std::string& section, const std::string& key, T* values, std::size_t count, const char* expected)
    {
        const std::string* text = Find(section, key);
        if (text == nullptr)
        {
            return false;
        }
        if (!ParseNumbers(*text, values, count))
        {
            LogInvalid(section, key, *text, expected);
            return false;
        }
        return true;
    }

    template <typename T>
    static T Clamp(const std::string& section, const std::string& key, T value, T min, T max)
    {
        const T clamped = std::clamp(value, min, max);
        if (clamped != value)
        {
            if constexpr (std::is_floating_point_v<T>)
            {
                AETHER_LOG(LogDemux, Warning, "{}: [{}] {} = {:g} is outside {:g} to {:g}; using {:g}.", kTuningPath, section, key, value,
                    min, max, clamped);
            }
            else
            {
                AETHER_LOG(LogDemux, Warning, "{}: [{}] {} = {} is outside {} to {}; using {}.", kTuningPath, section, key, value, min,
                    max, clamped);
            }
        }
        return clamped;
    }

    static void LogInvalid(const std::string& section, const std::string& key, const std::string& text, const char* expected)
    {
        AETHER_LOG(LogDemux, Warning, "{}: [{}] {} = '{}' is not {}; keeping the default.", kTuningPath, section, key, text, expected);
    }

    const inipp::Ini<char>& m_ini;
    std::set<std::pair<std::string, std::string>> m_read;
};

void ReadAll(TuningReader& in, Tuning& t)
{
    PlayerTuning& player = t.player;
    in.Read("player", "max_hp", player.maxHP, 1.f, 100000.f);
    in.Read("player", "walk_speed", player.walkSpeed, 0.f, kMaxSolidSpeed);
    in.Read("player", "jump_speed", player.jumpSpeed, 0.f, kMaxSolidSpeed);
    in.Read("player", "invulnerability_time", player.invulnerabilityTime, 0.f, 10.f);
    in.Read("player", "starting_ability_points", player.startingAbilityPoints, 0, 1000);
    in.Read("player", "max_stamina", player.maxStamina, 1.f, 100000.f);
    in.Read("player", "stamina_regen", player.staminaRegen, 0.f, 1000.f);
    in.Read("player", "max_gauge", player.maxGauge, 1.f, 100000.f);
    in.Read("player", "gauge_regen", player.gaugeRegen, 0.f, 1000.f);

    DashTuning& dash = t.dash;
    in.Read("dash", "speed", dash.speed, 0.f, kMaxSolidSpeed);
    in.Read("dash", "time", dash.time, 0.f, 5.f);
    in.Read("dash", "stamina_cost", dash.staminaCost, 0.f, 100000.f);
    in.Read("dash", "super_jump_speed", dash.superJumpSpeed, 0.f, kMaxSolidSpeed);
    in.Read("dash", "super_jump_stamina_cost", dash.superJumpStaminaCost, 0.f, 100000.f);

    PhysicsTuning& physics = t.physics;
    in.Read("physics", "gravity", physics.gravity, 0.f, 100.f);
    in.Read("physics", "max_fall_speed", physics.maxFallSpeed, 1.f, kMaxSolidSpeed);

    SlimeTuning& slime = t.slime;
    in.Read("slime", "max_hp", slime.maxHP, 1.f, 100000.f);
    in.Read("slime", "touch_damage", slime.touchDamage, 0.f, 100000.f);
    in.Read("slime", "walk_speed", slime.walkSpeed, 0.f, kMaxSolidSpeed);
    in.Read("slime", "hit_blink_time", slime.hitBlinkTime, 0.f, 5.f);

    GunTuning& guns = t.guns;
    in.Read("guns", "damage", guns.damage, 0.f, 100000.f);
    in.Read("guns", "bullet_speed", guns.bulletSpeed, 0.1f, 100.f);
    in.Read("guns", "bullet_lifetime", guns.bulletLifetime, 0.01f, 10.f);
    in.Read("guns", "shot_interval", guns.shotInterval, 0.01f, 10.f);
    in.Read("guns", "trivium_spread", guns.triviumSpread, 0.f, 10.f);
    in.Read("guns", "wavegun_amplitude", guns.wavegunAmplitude, 0.f, 10.f);
    in.Read("guns", "wavegun_frequency", guns.wavegunFrequency, 0.f, 1000.f);

    PickupTuning& pickups = t.pickups;
    in.Read("pickups", "heal_amount", pickups.healAmount, 0.f, 100000.f);
    in.Read("pickups", "stamina_regen_bonus", pickups.staminaRegenBonus, 0.f, 1000.f);
    in.Read("pickups", "gauge_regen_bonus", pickups.gaugeRegenBonus, 0.f, 1000.f);
    in.Read("pickups", "ability_points_bonus", pickups.abilityPointsBonus, 0, 1000);
    in.Read("start_zone", pickups.startZone);
    in.Read("locked_zone", pickups.lockedZone);

    EffectTuning& effects = t.effects;
    in.Read("effects", "blink_step", effects.blinkStep, 0.01f, 1.f);
    in.Read("effects", "afterimage_interval", effects.afterimageInterval, 0.01f, 1.f);
    in.Read("effects", "afterimage_alpha", effects.afterimageAlpha, 0.f, 1.f);

    RumbleTuning& pads = t.rumble;
    in.Read("rumble", "enabled", pads.enabled);
    in.Read("rumble", "strength", pads.strength, 0.f, 1.f);
    for (std::size_t i = 0; i < kRumbleKeys.size(); ++i)
    {
        in.Read("rumble", kRumbleKeys[i], pads.patterns[i]);
    }

    UiTuning& ui = t.ui;
    in.Read("ui", "notification_time", ui.notificationTime, 0.f, 60.f);
    in.Read("ui", "game_over_confirm_delay", ui.gameOverConfirmDelay, 0.f, 10.f);
}

}

const Tuning& Tuning::Get()
{
    return g_tuning;
}

void Tuning::Load()
{
    Tuning tuning;

    std::ifstream file(kTuningPath);
    if (!file.is_open())
    {
        AETHER_LOG(LogDemux, Warning, "Could not open '{}'; using the built-in tuning.", kTuningPath);
        g_tuning = tuning;
        return;
    }

    inipp::Ini<char> ini;
    ini.parse(file);
    ini.strip_trailing_comments();
    for (const std::string& line : ini.errors)
    {
        AETHER_LOG(LogDemux, Warning, "{}: ignored line '{}' (not 'key = value', or a key given twice).", kTuningPath, line);
    }

    TuningReader reader(ini);
    ReadAll(reader, tuning);
    reader.LogUnreadKeys();

    g_tuning = tuning;
    AETHER_LOG(LogDemux, Info, "Tuning read from '{}'.", kTuningPath);
}

}
