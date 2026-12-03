#include <memory>
#include "HorseKnight.h"

/**
 * @brief Constructor for a HorseKnight unit
 * 
 */
HorseKnight::HorseKnight() : Unit(UnitType::HORSE_KNIGHT)  {
    m_health = 30;
    m_maxMovement = 8;
}

/**
 * @brief Returns the attacking distance of a horse knight unit, which is 1 tile
 * 
 * @return int Tile distance for a valid horse knight attack
 */
int HorseKnight::calculateAttackRange() const {return 1;}

/**
 * @brief Returns a unique pointer to a new copy of a horse knight unit
 * 
 * @return std::unique_ptr<Unit> Unique pointer to a new horse knight unit
 */
std::unique_ptr<Unit> HorseKnight::clone() const {
    return std::make_unique<HorseKnight> (*this);
}

/**
 * @brief Special ability for a horse knight unit (WILL IMPLEMENT IN D3)
 * 
 */
void HorseKnight::executeSpecialAbility() {}