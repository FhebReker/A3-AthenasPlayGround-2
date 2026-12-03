#include "CombatResolver.h"
#include "StatusEffect.h"
#include <algorithm>
#include <cmath>

/**
 * @brief Gets the base attack power associated with a specific unit type class.
 * 
 * @param type The unit class type (e.g., SWORDSMAN, HORSE_KNIGHT, AXE_WARRIOR).
 * @return int The base attack statistic.
 */
int CombatResolver::getBaseAttack(UnitType type) const {
    switch (type) {
        case UnitType::SWORDSMAN:    return 10;
        case UnitType::HORSE_KNIGHT: return 12;
        case UnitType::AXE_WARRIOR:  return 14;
        default:                     return 10;
    }
}

/**
 * @brief Gets the base defense power associated with a specific unit type class.
 * 
 * @param type The unit class type.
 * @return int The base defense statistic.
 */
int CombatResolver::getBaseDefense(UnitType type) const {
    switch (type) {
        case UnitType::SWORDSMAN:    return 5;
        case UnitType::HORSE_KNIGHT: return 4;
        case UnitType::AXE_WARRIOR:  return 3;
        default:                     return 4;
    }
}

/**
 * @brief Calculates damage using a Fire Emblem style formula: max(0, Attack - TotalDefense), incorporating status effects and terrain bonuses.
 * 
 * @param attacker Pointer to the attacking unit.
 * @param defender Pointer to the defending unit.
 * @param defTile Pointer to the tile the defender stands on (incorporates terrain bonuses like Mountains).
 * @return CombatResult Contains calculated damage, ending health, and defeat status.
 */
CombatResult CombatResolver::calculateDamage(Unit* attacker, Unit* defender, Tile* defTile) const {
    CombatResult result;
    if (!attacker || !defender) return result;

    int atkPower = getBaseAttack(attacker->getUnitClass());
    int defPower = getBaseDefense(defender->getUnitClass());

    // Factor in BOOSTED status effect for the attacker (+3 attack damage)
    if (attacker->hasStatus(StatusEffect::BOOSTED)) {
        atkPower += 3;
    }

    // Add terrain defense bonus if tile is provided (e.g., Mountain +2)
    int terrainBonus = (defTile != nullptr) ? defTile->getDefenseBonus() : 0;
    int totalDefense = defPower + terrainBonus;

    // RPG style damage formula: max(0, Attack - Defense)
    result.damageDealt = std::max(0, atkPower - totalDefense);
    result.defenderEndingHealth = std::max(0, defender->getHealth() - result.damageDealt);
    result.defenderDefeated = (result.defenderEndingHealth == 0);

    return result;
}

/**
 * @brief Uses helper function to validate attack distance, performs the attack engagement, and handles retaliatory counterattacks.
 * 
 * @param attacker Pointer to the attacking unit.
 * @param defender Pointer to the defending unit.
 * @param board Reference to the game board.
 * @return true If the attack successfully went through.
 * @return false If the target is out of range or validation fails.
 */
bool CombatResolver::executeAttack(Unit* attacker, Unit* defender, Board& board) {
    if (!attacker || !defender) return false;
    if (attacker->getOwner() == defender->getOwner()) return false; // Cannot attack friendly units

    // Check if the defender is within the attacker's attack range (Manhattan distance)[cite: 20, 29]
    if (!canAttack(attacker, defender)) {
        return false; // Out of range! Reject attack per FS3[cite: 29]
    }

    // Track positions and attack distance
    Position attPos = attacker->getPosition();
    Position defPos = defender->getPosition();
    int dx = std::abs(attPos.x - defPos.x);
    int dy = std::abs(attPos.y - defPos.y);
    int attackDistance = dx + dy;

    // Get defender's tile for terrain defense calculation
    Tile* defTile = nullptr;
    if (board.isValidTile(defPos)) {
        defTile = &board.getTile(defPos);
    }

    // 2. Attacker strikes defender
    CombatResult attackResult = calculateDamage(attacker, defender, defTile);
    defender->takeDamage(attackResult.damageDealt);

    if (attackResult.defenderDefeated) {
        defender->setActionState(UnitActionState::DEFEATED);
        if (defTile) {
            defTile->setOccupant(nullptr); // Clear dead unit from board
        }
        attacker->markActed();
        return true;
    }

    // 3. Counterattack (if defender survives, is within range, and is NOT STUNNED)
    Tile* attTile = nullptr;
    if (board.isValidTile(attPos)) {
        attTile = &board.getTile(attPos);
    }

    bool defenderIsStunned = defender->hasStatus(StatusEffect::STUNNED);

    if (attackDistance <= defender->calculateAttackRange() && !defenderIsStunned) {
        CombatResult counterResult = calculateDamage(defender, attacker, attTile);
        attacker->takeDamage(counterResult.damageDealt);

        if (counterResult.defenderDefeated) {
            attacker->setActionState(UnitActionState::DEFEATED);
            if (attTile) {
                attTile->setOccupant(nullptr); // Clear counterattacked unit from board
            }
        }
    }

    // Unless the counterattack defeated the attacker, mark attacker as having acted for the turn
    if (attacker->getActionState() != UnitActionState::DEFEATED) attacker->markActed();
    return true;
}

/**
 * @brief Validates distance via Manhattan distance checks
 * 
 * @param attacker Pointer to the attacking unit.
 * @param defender Pointer to the defending unit.
 * @return true If the attacker can attack.
 * @return false If the target is out of range or validation fails.
 */
bool CombatResolver::canAttack(Unit* attacker, Unit* defender) {
    // Get positions using the Position struct
    Position attPos = attacker->getPosition();
    Position defPos = defender->getPosition();

    // Check if the defender is within the attacker's attack range (Manhattan distance)[cite: 20, 29]
    int dx = std::abs(attPos.x - defPos.x);
    int dy = std::abs(attPos.y - defPos.y);
    int attackDistance = dx + dy;
    return attackDistance <= attacker->calculateAttackRange();
}