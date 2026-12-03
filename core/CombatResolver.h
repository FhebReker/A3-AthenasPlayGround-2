#pragma once
#include "Unit.h"
#include "Board.h"
#include "Tile.h"
#include "Position.h"

/**
 * @brief Struct representing the numerical and state outcome of a combat calculation.
 */
struct CombatResult {
    int damageDealt = 0;
    int defenderEndingHealth;
    bool defenderDefeated = false;
};

/**
 * @brief Handles combat resolution mechanics, including damage formulas, terrain bonuses, attack range validation, and counterattacks.
 */
class CombatResolver {
    public:
        // Calculates damage based on attacker stats, defender stats, and defender's tile terrain defense bonus
        CombatResult calculateDamage(Unit* attacker, Unit* defender, Tile* defTile) const;

        // Validates attack range and executes engagement (returns true if attack went through, false if out of range)
        bool executeAttack(Unit* attacker, Unit* defender, Board& board);
        bool canAttack(Unit* attacker, Unit* defender);

    private:
        int getBaseAttack(UnitType type) const;
        int getBaseDefense(UnitType type) const;
};