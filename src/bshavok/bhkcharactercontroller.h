#include "bhkcharactercontroller_decls.h"

// @fnv 0x00560d30
float& bhkCharacterController::GetVectorElement(int index)
{
    return reinterpret_cast<float*>(this)[index];
}

// @fnv 0x00931ed0
// pdb: MobileObject::DeleteCurrentProcess | MobileObject.obj | retail, object-file gap fill, high
CharacterControllerValue MobileObject::GetVectorElement()
{
    bhkCharacterController* controller = GetPhysicsCharacterController();
    // Codex: both ABI wrappers carry the filter value in their first 32-bit field.
    return controller ? CharacterControllerValue(controller->bhkCharacterController_GetCollisionFilter().value) : CharacterControllerValue(0);
}
