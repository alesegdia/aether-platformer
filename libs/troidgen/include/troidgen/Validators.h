#pragma once

#include "troidgen/Interfaces.h"
#include "troidgen/RestrictionSet.h"

#include <vector>

namespace troidgen {

class ExactRoomProvider;

/// Done when the provider reports nothing missing.
class ExactRoomProviderValidator : public IRoomGroupValidator
{
public:
    explicit ExactRoomProviderValidator(const ExactRoomProvider& provider);

    bool Validate(const std::vector<Room*>& group) override;

private:
    const ExactRoomProvider& m_provider;
};

/// Done when the group has more than min rooms.
class MinSizeRoomGroupValidator : public IRoomGroupValidator
{
public:
    explicit MinSizeRoomGroupValidator(int min);

    bool Validate(const std::vector<Room*>& group) override;

private:
    int m_min;
};

/// Done when the summed room area is more than min blocks.
class MinSpaceRoomGroupValidator : public IRoomGroupValidator
{
public:
    explicit MinSpaceRoomGroupValidator(float min);

    bool Validate(const std::vector<Room*>& group) override;

private:
    float m_min;
};

/// Accepts rooms whose template restriction set equals the given one. Rooms without a template
/// are rejected (the original would throw).
class RoomRestrictionValidator : public IRoomValidator
{
public:
    explicit RoomRestrictionValidator(RestrictionSet restriction);

    bool Validate(const Room& room) override;

private:
    RestrictionSet m_restriction;
};

/// The biggest group (the first one on ties); empty when there are no groups (the original
/// returned null).
class BiggestGroupFilter : public IRoomGroupFilter
{
public:
    std::vector<Room*> Filter(const std::vector<std::vector<Room*>>& groups) override;
};

}
