#include "demux/ecs/systems/TriggerSystem.h"

#include "demux/physics/CollisionLayers.h"

namespace Demux {

void TriggerSystem::ContactRecorder::OnCollisionEnter(hadron::Body& b1, hadron::Body& b2, hadron::CollisionResult /*cr*/)
{
    entered.emplace_back(&b1, &b2);
}

void TriggerSystem::ContactRecorder::OnCollisionStay(hadron::Body& b1, hadron::Body& b2)
{
    staying.emplace_back(&b1, &b2);
}

void TriggerSystem::ContactRecorder::Clear()
{
    entered.clear();
    staying.clear();
}

TriggerSystem::TriggerSystem()
{
    SetStepConfiguration(false, false);
    m_world.RegisterListener(&m_recorder);
}

TriggerSystem::~TriggerSystem()
{
    // The hadron world deletes the bodies still registered in it.
    m_world.UnregisterListener(&m_recorder);
}

void TriggerSystem::OnEntityAdded(const secs::Entity& e)
{
    auto& hcc = GetComponent<HadronCollisionComponent>(e);
    if (hcc.body == nullptr)
    {
        return;
    }

    m_world.RegisterBody(hcc.body);
    m_owners[hcc.body] = e;
}

void TriggerSystem::OnEntityRemoved(const secs::Entity& e)
{
    auto& hcc = GetComponent<HadronCollisionComponent>(e);
    if (hcc.body == nullptr)
    {
        return;
    }

    // Unregistering reports the end of its overlaps, which no handler listens to.
    m_world.UnregisterBody(hcc.body);
    m_owners.erase(hcc.body);
    delete hcc.body;
    hcc.body = nullptr;
}

void TriggerSystem::Process(double /*delta*/, const secs::Entity& /*e*/, HadronCollisionComponent& hcc, TransformComponent& tc)
{
    if (hcc.body == nullptr)
    {
        return;
    }

    const auto& position = tc.position;
    hcc.body->SetPosition(position.GetX() + hcc.offset.GetX(), position.GetY() + hcc.offset.GetY());
}

void TriggerSystem::ResolveContacts()
{
    m_recorder.Clear();
    m_world.Step();

    // Handlers add no entities and remove them deferred, so every recorded body still has its owner.
    for (const auto& [b1, b2] : m_recorder.entered)
    {
        OnContact(*b1, *b2, true);
    }
    for (const auto& [b1, b2] : m_recorder.staying)
    {
        OnContact(*b1, *b2, false);
    }
    m_recorder.Clear();
}

void TriggerSystem::VisitTriggers(const std::function<void(float x, float y, float w, float h, uint32_t category)>& visitor) const
{
    for (const auto& owner : m_owners)
    {
        const hadron::Body* body = owner.first;
        const hadron::AABB& box = body->GetLocalAABB();
        visitor(box.x, box.y, box.width, box.height, body->GetCategory());
    }
}

void TriggerSystem::OnContact(const hadron::Body& a, const hadron::Body& b, bool started)
{
    using namespace collision_layers;

    const auto ownerA = m_owners.find(&a);
    const auto ownerB = m_owners.find(&b);
    if (ownerA == m_owners.end() || ownerB == m_owners.end())
    {
        return;
    }

    // PhysicsSystem matched a callback to a contact in either order of its two fixtures, and ran
    // the first callback whose categories matched.
    const uint32_t categoryA = a.GetCategory();
    const uint32_t categoryB = b.GetCategory();
    const auto matches = [categoryA, categoryB](uint32_t first, uint32_t second) {
        return (categoryA == first && categoryB == second) || (categoryA == second && categoryB == first);
    };
    // The owner of the body of the given category (the first one for a pair of equal categories).
    const auto ownerOf = [&](uint32_t category) -> const secs::Entity& {
        return categoryA == category ? ownerA->second : ownerB->second;
    };

    // Overlaps that go on keep hurting the player, and offer again a pickup the player left (a heal
    // at full health: taken once health drops). Taken pickups are gone before the next contacts.
    if (!started)
    {
        if (matches(kCategoryPlayerLogic, kCategoryEnemyLogic))
        {
            OnPlayerTouchesEnemy(ownerOf(kCategoryPlayerLogic), ownerOf(kCategoryEnemyLogic));
        }
        else if (matches(kCategoryPickup, kCategoryPlayerLogic))
        {
            OnPickupTouchesPlayer(ownerOf(kCategoryPickup), ownerOf(kCategoryPlayerLogic));
        }
        return;
    }

    if (matches(kCategoryPlayerLogic, kCategoryLink))
    {
        OnPlayerEntersLink(ownerOf(kCategoryPlayerLogic), ownerOf(kCategoryLink));
    }
    else if (matches(kCategoryPickup, kCategoryPlayerLogic))
    {
        OnPickupTouchesPlayer(ownerOf(kCategoryPickup), ownerOf(kCategoryPlayerLogic));
    }
    else if (matches(kCategoryEnemyLogic, kCategoryEnemyLimit))
    {
        OnEnemyEntersLimit(ownerOf(kCategoryEnemyLogic));
    }
    else if (matches(kCategoryPlayerLogic, kCategoryEnemyLogic))
    {
        OnPlayerTouchesEnemy(ownerOf(kCategoryPlayerLogic), ownerOf(kCategoryEnemyLogic));
    }
    else if (matches(kCategoryPlayerBullets, kCategoryEnemyLogic))
    {
        OnBulletHitsEnemy(ownerOf(kCategoryPlayerBullets), ownerOf(kCategoryEnemyLogic));
    }
}

void TriggerSystem::OnPlayerEntersLink(const secs::Entity& player, const secs::Entity& link)
{
    if (!HasComponent<PlayerComponent>(player) || !HasComponent<RoomLinkComponent>(link))
    {
        return;
    }

    // startCollision(player, link): plc.gotoRoom = lc.link (and linkEntity, never read).
    GetComponent<PlayerComponent>(player).gotoRoom = GetComponent<RoomLinkComponent>(link).link;
}

void TriggerSystem::OnPickupTouchesPlayer(const secs::Entity& pickup, const secs::Entity& player)
{
    if (!HasComponent<PickupEffectComponent>(player))
    {
        return;
    }

    // pec.pickupsCollectedLastFrame.add(pickup)
    GetComponent<PickupEffectComponent>(player).pickupsCollectedLastFrame.push_back(pickup);
}

void TriggerSystem::OnEnemyEntersLimit(const secs::Entity& enemy)
{
    if (!HasComponent<AIWalkComponent>(enemy))
    {
        return;
    }

    AIWalkComponent& aiwc = GetComponent<AIWalkComponent>(enemy);
    aiwc.walkingLeft = !aiwc.walkingLeft;
}

void TriggerSystem::OnPlayerTouchesEnemy(const secs::Entity& player, const secs::Entity& enemy)
{
    if (!HasComponent<PainComponent>(player) || !HasComponent<ContactDamageComponent>(enemy))
    {
        return;
    }

    // The original: dc.lastFrameDamage += 1 (and a debug print, "ENTRA!!").
    GetComponent<PainComponent>(player).lastFrameDamage += GetComponent<ContactDamageComponent>(enemy).damage;
}

void TriggerSystem::OnBulletHitsEnemy(const secs::Entity& bullet, const secs::Entity& enemy)
{
    if (!HasComponent<BulletComponent>(bullet) || !HasComponent<PainComponent>(enemy))
    {
        return;
    }

    BulletComponent& bc = GetComponent<BulletComponent>(bullet);
    if (bc.spent)
    {
        return;
    }

    GetComponent<PainComponent>(enemy).lastFrameDamage += bc.power;
    if (!bc.trespassingEnabled)
    {
        bc.spent = true;
        DestroyEntity(bullet);
    }
}

}
