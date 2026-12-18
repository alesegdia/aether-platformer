# Demux port: known bugs not fixed yet

Bugs found in the C++ port (`gamesrc/demux`) and left as they are, to pick and fix later. Most come
from the original Java game: the port copied its behaviour on purpose (decision 3 in
[demux-port.md](demux-port.md) §10: fixes come later, in a separate pass, when you pick them). The
"Origin" line of each entry says whether it comes from the original or from the port.

Already fixed (for context): bullets hurt enemies, enemies hurt the player, HP kept between rooms,
game over screen, heal pickups placed and healing, stamina regen applied once per update. See
[demux-port.md](demux-port.md) §6.12 to §6.15.

Priority: **high** = players notice it in normal play; **medium** = noticeable but rare or mild;
**low** = cosmetic or needs a design decision first.

| # | Bug | Origin | Priority |
|---|---|---|---|
| 1 | A dash in the air costs stamina but does not dash | original | high |
| 2 | The gun that fires can differ from the selected slot | original | high |
| 3 | The binary pickup also turns slot 2 into trivium | original | medium |
| 4 | Slimes fall very slowly off ledges | original | medium |
| 5 | The demux pickup gives no gun | original | low (design) |
| 6 | Wavegun bullets move at the wrong speed | original | low |
| 7 | A pickup touched in the same update as a door is not taken | original | low |
| 8 | Every gun slot can spend the whole ability point pool | original | low (design) |
| 9 | Invulnerability after a hit ends at a door | port | low |
| 10 | Unused inputs and platform type (TAB, DOWN, one-way platforms) | original | low (design) |

---

## 1. A dash in the air costs stamina but does not dash

- **Symptom:** with the dash pickup, pressing dash (E / Q, LB / RB) while jumping or falling takes
  10 stamina (`[dash] stamina_cost`) and nothing happens.
- **Cause:** `HumanControllerSystem::Process` spends the stamina and starts `dashTimer` in the
  dash blocks, and only afterwards does `if (!phc.grounded) dc.dashTimer = 0;` cancel the dash.
  The stamina is never given back.
- **Fix:** add `phc.grounded` to both dash conditions (`IsJustPressed(DashRight/DashLeft) && ...`),
  so an air dash is ignored without cost. Keep the later `!phc.grounded` reset: it also ends a
  ground dash when the player walks off a ledge. The `dashed` flag (rumble) then only fires for
  real dashes; its `else if (dashed)` check can become a plain `if (dashed)`.
- **Check:** an air dash leaves stamina unchanged; a ground dash still costs 10; the dash jump
  (jump while dashing on the ground) still works.

## 2. The gun that fires can differ from the selected slot

- **Symptom:** after a gun pickup, or after saving new stats for a slot in the menu, the player
  fires that slot's gun while the selected slot stays the same. The weapon HUD (top right) then
  shows e.g. `[1]` while trivium (slot 2) fires, and each shot costs the gauge of the *selected*
  slot's stats, not the gun that fires. Pressing a slot key (1-4, pad Y) puts things back in sync.
- **Cause:** `PickupSystem::UpdateWeapon` and `MenuView::SaveRedist` rebuild a slot and copy its
  gun into `AttackComponent::attackCooldown` and `ShootComponent::bulletConfigs` (the active gun)
  without touching `WeaponComponent::selectedWeapon`. `GaugeSystem` charges
  `WeaponComponent::ComputeShootCost()`, which reads the selected slot. Documented as a kept quirk
  in `PickupSystem.h` and `Components.h` (`WeaponComponent`).
- **Related:** the F4 tuning reload (`DemuxWorld::HandleDebugKeys`) rebuilds every slot and makes the
  *selected* slot's gun the active one, so F4 also puts things back in sync.
- **Fix (recommended):** in both places, after rebuilding the slot, copy its gun into the active
  gun only when `slot == wc.selectedWeapon`. A pickup then upgrades its slot, and the player sees
  the new gun when selecting that slot. Alternative: also set `selectedWeapon = slot` (picking up
  a gun switches to it); the HUD follows either way.
- **Check:** take the binary pickup while slot 2 is selected: slot 2's gun keeps firing, the HUD
  shows `1 [2] 3 4`; press 1: binary fires. Redistribute slot 3 from the menu while slot 1 is
  selected: slot 1's gun still fires.

## 3. The binary pickup also turns slot 2 into trivium

- **Symptom:** after the binary pickup, slot 2 (index 1) becomes trivium the next time that slot is
  rebuilt (saving its stats in the menu, or F4), without the trivium pickup.
- **Cause:** the `PickupType::BiMod` case of `PickupSystem::Process` sets
  `weaponModel[1].ws.modifier = 2` (trivium) before `UpdateWeapon(e, 0, 1)` makes slot 1 (index 0)
  binary. The original did the same.
- **Fix:** delete the `weaponModel[1].ws.modifier = 2;` line in the `BiMod` case, and the comment
  above it. Update the quirk note in `PickupSystem.h`.
- **Check:** binary pickup, then menu → slot 2 → R → assign points → Escape: slot 2 still fires
  one bullet. The trivium pickup still makes slot 2 trivium.

## 4. Slimes fall very slowly off ledges

- **Symptom:** a slime that walks off a ledge (no enemy limit there) drifts down at about
  2.7 px/s instead of falling.
- **Cause:** `AIWalkingSystem::Process` sets the whole velocity each update,
  `vc.velocity.Set(walkSpeed, 0)`, so the fall speed starts again from 0 every update and the
  gravity step only adds one update's worth (0.044 px). The original did the same with
  `body.setLinearVelocity(x, 0)`.
- **Fix:** set only the x part: `vc.velocity.SetX(...)`. Gravity (`[physics]`) and
  `WallContactSystem` (which zeroes the y speed when a body lands) then handle the fall.
- **Check:** slimes still walk normally on floors and turn at enemy limits; one that walks off a
  ledge falls like the player. Door slots need no care: enemies move against walls where every
  door slot stays closed (demux-port.md §6.16).

## 5. The demux pickup gives no gun

- **Symptom:** picking up "demux" only shows its icon in the menu; slot 4 (index 3) keeps the
  default gun.
- **Cause:** the `PickupType::DemuxMod` case only sets `UpgradesComponent::hasDemux`. In the
  original, `makeDemuxType()` returned null (it would have crashed when fired, but nothing set
  modifier 4). `WeaponStats::MakeModel` makes an empty bullet list for modifier 4.
- **Fix (needs a design):** the comment on `WeaponStats::modifier` says "triple gun, sine gun,
  5-gun", so demux was probably meant to fire 5 bullets. Write `MakeDemuxType` in `Weapons.cpp`
  (e.g. five bullets spread like trivium's, `dir = (1, ±spread)` and `(1, ±2·spread)`), handle
  `case 4` in `MakeModel`, and call `UpdateWeapon(e, 3, 4)` in the `DemuxMod` case. A tuning key
  for its spread would fit in `[guns]`.
- **Check:** demux pickup, select slot 4: it fires the new pattern; the menu's slot screen shows
  one stat value per bullet.

## 6. Wavegun bullets move at the wrong speed

- **Symptom:** wavegun bullets fly up to 0.5 px per update faster or slower than their speed stat
  says: a 1.6 px/update bullet moves 2, a 2.4 px/update bullet moves 2.
- **Cause:** `SineMovementSystem::Process` sets the bullet's x to `fmath::Round(x)` every update
  before the movement step adds the speed. The original did the same: it set the body to its
  pixel-rounded drawn position, `setTransform(tc.position.x, finalY)`.
- **Fix:** keep x as it is: `tc.position.SetY(finalY * kMetersToPixels)` only.
- **Check:** wavegun bullets travel as far in their lifetime as default bullets with the same
  stats.

## 7. A pickup touched in the same update as a door is not taken

- **Symptom:** rare. When the player touches a pickup and a door in the same update, the room
  changes and the pickup is not taken. It stays in that room (its slot is not marked collected),
  so it is not lost for good.
- **Cause:** `TriggerSystem` records both contacts at the end of update N. In update N+1,
  `DemuxWorld::Update` calls `ChangeRoomIfRequested()` before `m_ecs->Step()`, so the room changes
  before `PickupSystem` applies the pickup. The new player entity starts with an empty
  `pickupsCollectedLastFrame`.
- **Fix:** in `ChangeRoomIfRequested`, return without changing rooms while the player's
  `PickupEffectComponent::pickupsCollectedLastFrame` is not empty. `PickupSystem` applies it in
  this update's step, `gotoRoom` stays set, and the room changes one update later.
- **Check:** hard to reproduce by hand. Place a pickup slot next to a door in a test map, or log
  when the delay happens.

## 8. Every gun slot can spend the whole ability point pool

- **Symptom:** in the menu, each slot's redistribution (R) starts from all the ability points the
  player ever collected, so every slot can be maxed with the same points.
- **Cause:** `MenuView::ResetSkillsAndRedist` sets `remainingPoints` to
  `PlayerComponent::accumulatedAbilityPoints` for whichever slot is open; spending never reduces the
  pool. Same as the original, and maybe intended (points as a level, not a currency).
- **Fix (needs a design):** decide between "points are a level" (keep it) and "points are shared":
  subtract the points spent in the other slots (cost of point n is n, so the cost of a stat value
  v is v·(v+1)/2) from the pool when opening a slot's redistribution.
- **Check:** with shared points, maxing slot 1 leaves fewer points for slot 2; the `[N] sp left`
  line matches.

## 9. Invulnerability after a hit ends at a door

- **Symptom:** after taking a hit, going through a door ends the 1 s of invulnerability (and the
  blink). A slime close to the arrival point can hit again at once.
- **Cause:** the player's `PainComponent` (its timers) is made fresh in every room by
  `DemuxFactory::MakePlayer` (`ConfigAlive`) and is not part of `PlayerState`. The port added the
  invulnerability (§6.12), so this one is the port's own.
- **Fix:** add `std::optional<PainComponent> pc` to `PlayerState`, save it in
  `DemuxWorld::SavePlayerState`, and restore its `invulnerableTimer` and `blinkTimer` in
  `MakePlayer` after `ConfigAlive`. Clear `lastFrameDamage` when restoring it.
- **Check:** get hit, run through a door: the player keeps blinking for the rest of the second
  and takes no damage meanwhile.

## 10. Unused inputs and platform type

Carried over from the phase 9 list in [demux-port.md](demux-port.md) §9. They are not broken, just
unfinished in the original:

- **TAB:** the original set `PlayerComponent::showMap` and nothing read it (the map is in the
  menu, Escape).
- **DOWN:** sets `PlayerComponent::isPressingDown` (bound in `InputBindings.h`, `Action::Down`),
  never read. It was probably meant for dropping through one-way platforms.
- **One-way platforms:** `kCategoryOneWayPlatforms` exists in `CollisionLayers.h`, but no map has
  any. aether's tile solver supports one-way cells, so they would need tiles with that collision
  type in `maps/tiles.tsx` plus the DOWN drop-through.
