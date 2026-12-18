#pragma once

#include <stdexcept>

namespace troidgen {

/// Thrown where the original library would loop forever or crash: an iteration cap was hit
/// (LayoutBuilderConfig::maxIterations, OverlapSolverConfig::maxPasses), no room group could be
/// formed, or a room was listed twice. Callers are expected to retry with another seed.
class GenerationError : public std::runtime_error
{
public:
    using std::runtime_error::runtime_error;
};

}
