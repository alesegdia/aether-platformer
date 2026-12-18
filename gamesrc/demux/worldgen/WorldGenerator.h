#pragma once

#include "demux/core/Pickups.h"

#include <troidgen/Random.h>
#include <troidgen/Room.h>

#include <cstdint>
#include <memory>
#include <unordered_map>
#include <vector>

namespace Demux {

class RoomCatalog;

/// One run's world: what RestartGameScreen.show built before the first room was entered.
struct GeneratedWorld
{
    GeneratedWorld() = default;
    GeneratedWorld(const GeneratedWorld&) = delete;
    GeneratedWorld& operator=(const GeneratedWorld&) = delete;

    /// The seed this world was generated from (boot.lua seed, or the one picked at random).
    int64_t seed = 0;
    /// The run's random stream (troidgen's global RNG of the original), after generation. Later
    /// phases keep drawing from it (enemy directions), so one seed replays the whole run.
    troidgen::Random rng;

    /// Owns the rooms.
    troidgen::RoomPool pool;
    /// The layout, in composer order. Rooms keep their links (doors, connected by LinkBuilder) and
    /// the game flags isVisited / opened.
    std::vector<troidgen::Room*> rooms;
    troidgen::Room* startRoom = nullptr;

    /// RestartGameScreen.pickupMap: the pickup slots of every room, in map order, with what was
    /// placed in them.
    std::unordered_map<const troidgen::Room*, std::vector<PickupEntry>> pickups;
};

/// Port of RestartGameScreen.show: composes the layout with troidgen (MultipleConstraintComposer),
/// builds the room graph and the doors, picks the start room and places the pickups, all from one
/// Random stream.
///
/// seed 0 picks a random seed. A seed the original could not finish (troidgen gives up with
/// GenerationError where the original library looped forever, or there are fewer pickup slots than
/// pickups, where it crashed) is replaced by the next one, logged. Returns null when no seed of a
/// long run works (logged).
std::unique_ptr<GeneratedWorld> GenerateWorld(const RoomCatalog& catalog, int64_t seed);

}
