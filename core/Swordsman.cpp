#include <memory>
#include "Swordsman.h"

/**
 * @brief Constructor for a Swordsman unit
 * 
 */
Swordsman::Swordsman() : Unit(UnitType::SWORDSMAN)  {
    m_health = 25;
    m_maxMovement = 4;
}

/**
 * @brief Returns the attacking distance of a swordsman unit, which is 1 tile
 * 
 * @return int Tile distance for a valid swordsman attack
 */
int Swordsman::calculateAttackRange() const {return 1;}

/**
 * @brief Returns a unique pointer to a new copy of a swordsman unit
 * 
 * @return std::unique_ptr<Unit> Unique pointer to a new swordsman unit
 */
std::unique_ptr<Unit> Swordsman::clone() const {
    return std::make_unique<Swordsman> (*this);
}

/**
 * @brief Special ability for a swordsman unit (WILL IMPLEMENT IN D3)
 * 
 */
void Swordsman::executeSpecialAbility() {}