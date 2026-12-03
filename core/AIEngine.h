#pragma once
#include "MoveValidator.h"
#include "Faction.h"
#include "Position.h"
#include "CombatResolver.h"
#include <vector>

// Forward declarations to break circular dependency
class GameEngine;
class Unit;

struct AITurnPlan
{
    Unit* actor = nullptr;
    Position destination = {-1, -1};
    Unit* target = nullptr;

    bool hasMove() const { return destination.x >= 0 && destination.y >= 0; }
    bool hasAttack() const { return target!= nullptr; }
    bool isEmpty() const { return actor == nullptr || (!hasMove() && !hasAttack()); }
};

class AIEngine {
    private:
        // Private variables
        int m_difficultyLevel;
        MoveValidator m_moveValidator;
        CombatResolver m_combatResolver;

        // Private functions
        std::vector<Unit*> getAIUnits(const GameEngine& game, Faction AIFaction);
        Unit* chooseTarget(Board& board, Unit* attacker, const std::vector<Unit*>& targets);
        Position chooseAdvanceMove(const GameEngine& game, Unit* unit, const std::vector<Position>& moves);

    public:
        // Public difficulty enum
        enum Difficulty {EASY = 0, NORMAL = 1, HARD = 2};

        // Public functions
        AIEngine(int difficulty = 0);
        std::vector<Unit*> getAttackableUnits(const GameEngine& game, Unit* attacker, Position attackingPos);
        AITurnPlan planUnitTurn(GameEngine& game, Unit* unit);
};