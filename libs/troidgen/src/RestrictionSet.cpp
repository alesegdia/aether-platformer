#include "troidgen/RestrictionSet.h"

#include <cstddef>
#include <stdexcept>

namespace troidgen {

RestrictionSet::RestrictionSet(int size)
    : m_bits(static_cast<std::size_t>(size > 0 ? size : 0), false)
{
}

RestrictionSet::RestrictionSet(std::initializer_list<bool> bits)
    : m_bits(bits)
{
}

bool RestrictionSet::Has(int index) const
{
    if (index < 0)
    {
        throw std::out_of_range("RestrictionSet::Has: negative index");
    }
    return m_bits.at(static_cast<std::size_t>(index));
}

bool RestrictionSet::Resolves(const RestrictionSet& target) const
{
    for (int i = 0; i < Size(); ++i)
    {
        if (Has(i) && !target.Has(i))
        {
            return false;
        }
    }
    return true;
}

void RestrictionSet::Set(int index, bool value)
{
    if (index < 0)
    {
        throw std::out_of_range("RestrictionSet::Set: negative index");
    }
    m_bits.at(static_cast<std::size_t>(index)) = value;
}

int RestrictionSet::Size() const
{
    return static_cast<int>(m_bits.size());
}

std::string RestrictionSet::ToString() const
{
    std::string s;
    s.reserve(m_bits.size());
    for (const bool bit : m_bits)
    {
        s += bit ? '1' : '0';
    }
    return s;
}

RestrictionSet RestrictionSet::FromString(const std::string& bits)
{
    RestrictionSet rs(static_cast<int>(bits.size()));
    for (std::size_t i = 0; i < bits.size(); ++i)
    {
        rs.m_bits[i] = bits[i] == '1';
    }
    return rs;
}

bool RestrictionSet::operator==(const RestrictionSet& other) const
{
    return m_bits == other.m_bits;
}

bool RestrictionSet::operator!=(const RestrictionSet& other) const
{
    return !(*this == other);
}

}
