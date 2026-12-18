#pragma once

#include <initializer_list>
#include <string>
#include <vector>

namespace troidgen {

/// Set of abilities (bits) a zone requires. A room whose set is "1000" can only be reached with
/// ability 0. Bit i of the string form is character i ("1000" = bit 0 set).
class RestrictionSet
{
public:
    RestrictionSet() = default;

    /// All bits cleared. Use parentheses: RestrictionSet{4} would pick the bit-list constructor.
    explicit RestrictionSet(int size);

    /// One bit per value, in order: RestrictionSet({true, false, false, false}) is "1000".
    RestrictionSet(std::initializer_list<bool> bits);

    /// Throws std::out_of_range for an index outside the set, like the original's array access.
    bool Has(int index) const;

    /// True when every bit set here is also set in target, i.e. target's abilities are enough
    /// for this set. Throws std::out_of_range when target is shorter and the bit is set here.
    bool Resolves(const RestrictionSet& target) const;

    void Set(int index, bool value);

    int Size() const;

    std::string ToString() const;

    /// Parses "0101": '1' sets the bit, any other character leaves it cleared (the original
    /// asserted on characters other than '0' and '1', with assertions disabled).
    static RestrictionSet FromString(const std::string& bits);

    bool operator==(const RestrictionSet& other) const;
    bool operator!=(const RestrictionSet& other) const;

private:
    std::vector<bool> m_bits;
};

}
