#include "entity.h"

bool entity_handle_equals(EntityHandle first, EntityHandle second)
{
    return first.index == second.index && first.generation == second.generation;
}
