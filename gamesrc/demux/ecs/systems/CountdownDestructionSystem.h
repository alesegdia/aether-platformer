#pragma once

#include "demux/ecs/Components.h"

#include <secs/secs.h>

namespace Demux {

/// Port of CountdownDestructionSystem: removes the entity (bullets) once its time to live is over.
class CountdownDestructionSystem : public secs::TypedEntitySystem<CountdownDestructionComponent>
{
public:
    SECS_SYSTEM(CountdownDestructionSystem)

    void Process(double delta, const secs::Entity& e, CountdownDestructionComponent& cdc) override;
};

}
