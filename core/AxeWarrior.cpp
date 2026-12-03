#include <memory>
#include "AxeWarrior.h"

/**
 * @brief Constructor for a AxeWarrior unit
 * 
 */
AxeWarrior::AxeWarrior() : Unit(UnitType::AXE_WARRIOR) {
    m_health = 35;
    m_maxMovement = 3;
}

/**
 * @brief Returns the attacking distance of a axe warrior unit, which is 1 tile
 * 
 * @return int Tile distance for a valid axe warrior attack
 */
int AxeWarrior::calculateAttackRange() const {return 1;}

/**
 * @brief Returns a unique pointer to a new copy of a axe warrior unit
 * 
 * @return std::unique_ptr<Unit> Unique pointer to a new axe warrior unit
 */
std::unique_ptr<Unit> AxeWarrior::clone() const {
    return std::make_unique<AxeWarrior> (*this);
}

/**
 * @brief Special ability for a axe warrior unit (WILL IMPLEMENT IN D3)
 * 
 */
void AxeWarrior::executeSpecialAbility() {}