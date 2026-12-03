#include "UnitFactory.h"
#include "Swordsman.h"
#include "HorseKnight.h"
#include "AxeWarrior.h"

/**
 * @brief Creates a unit of the specified type owned by the specified faction at the given coordinates.
 * 
 * @param type Type of unit to make
 * @param owner Faction that owns the unit
 * @param x X coordinate of the new unit
 * @param y Y coordinate of the new unit
 * @return std::unique_ptr<Unit> The created unit (or nullptr if invalid unit type)
 */
std::unique_ptr<Unit> UnitFactory::createUnit(UnitType type, Faction owner, Position pos) {
    // Initialize unit
    std::unique_ptr<Unit> unit;

    // Create the unit based on the given unit type
    switch (type) {
    case UnitType::SWORDSMAN:
        unit = std::make_unique<Swordsman> ();
        break;
    case UnitType::HORSE_KNIGHT:
        unit = std::make_unique<HorseKnight> ();
        break;
    case UnitType::AXE_WARRIOR:
        unit = std::make_unique<AxeWarrior> ();
        break;
    
    default:
        return nullptr; // Returning null pointer on invalid unit type
    }

    // Give it the specified owning faction and position before returning it
    unit->setOwner(owner);
    unit->setPosition(pos);
    return unit;
}