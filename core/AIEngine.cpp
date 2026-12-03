#include "AIEngine.h"
#include "GameEngine.h"

// PRIVATE FUNCTIONS
/**
 * @brief Helper function that collects all of the AI's units
 * @private
 * 
 * @param game The current game engine
 * @param AIFaction The AI's faction
 * @return std::vector<Unit*> The vector of all AI units
 */
std::vector<Unit*> AIEngine::getAIUnits(const GameEngine& game, Faction AIFaction) {
    std::vector<Unit*> availableUnits;

    const auto& units = game.getUnits();
    for (const auto& unit : units) {
        if (unit->getOwner() == AIFaction && unit->canAct()) availableUnits.push_back(unit.get());
    }

    return availableUnits;
}

/**
 * @brief Picks a target for the attacking unit to attack, choice depends on AI difficulty
 * 
 * @param board The board currently in use
 * @param attacker The AI unit that is attacking
 * @param targets The vector of player units that the attacker can choose to attack from
 * @return Unit* The unit that the attacker will target
 */
Unit* AIEngine::chooseTarget(Board& board, Unit* attacker, const std::vector<Unit*>& targets) {
    if (attacker == nullptr || targets.empty()) return nullptr; // No attacker or targets means no target to choose

    switch (m_difficultyLevel) {
        /* For FR11 Integration in D3:
        Easy: Choose the first target

        Normal: Choose the target with the lowest health

        Hard: Choose targets that will die, if not then try to deal the most damage, if not then find lowest remaining health
        */
        default:
            return targets[0];
    }
}

/**
 * @brief Choose a move to a position that is closest to an enemy unit
 * 
 * @param game The game that is currently in play
 * @param unit The attacking AI unit
 * @param moves The possible moves that the AI unit can make
 * @return Position 
 */
Position AIEngine::chooseAdvanceMove(const GameEngine& game, Unit* unit, const std::vector<Position>& moves) {
    // Initialize variables
    Position bestMove = {-1, -1};
    int bestDistance = INT_MAX;

    // Loop through all the possible moves
    for (const Position& currentMove : moves) {
        for (const auto& otherUnit : game.getUnits()) {
            // If we found a non-defeated player unit, check if it's the closest one and adjust the above variables accordingly
            if (otherUnit->getOwner() != unit->getOwner() && otherUnit->getActionState() != UnitActionState::DEFEATED) {
                Position pos = otherUnit->getPosition();
                int currentDistance = std::abs(pos.x - currentMove.x) + std::abs(pos.y - currentMove.y);
                if (currentDistance < bestDistance) {
                    bestDistance = currentDistance;
                    bestMove = currentMove;
                }
            }
        }
    }

    return bestMove;
}


// PUBLIC FUNCTIONS
AIEngine::AIEngine(int difficulty) : m_difficultyLevel(difficulty) {}

/**
 * @brief Returns a vector of enemy units that the AI can attack
 * 
 * @param game The game currently in play
 * @param attacker The attacking AI unit
 * @param attackingPos The position that the attacker is attacking from
 * @return std::vector<Unit*> The vector of enemy units the AI unit can attack
 */
std::vector<Unit*> AIEngine::getAttackableUnits(const GameEngine& game, Unit* attacker, Position attackingPos) {
    std::vector<Unit*> targetUnits;
    for (const auto& playerUnit : game.getBoard().getUnitsInRange(attackingPos, attacker->calculateAttackRange())) {
        if (playerUnit->getOwner() == Faction::PLAYER) {
            if (playerUnit->getActionState() != UnitActionState::DEFEATED) targetUnits.push_back(playerUnit);
        }
    }

    return targetUnits;
}

/**
 * @brief Creates a turn plan for a given AI unit
 * 
 * @param game The game currently in play
 * @param unit The AI unit whose turn is being decided
 * @return AITurnPlan A turn plan for that AI unit
 */
AITurnPlan AIEngine::planUnitTurn(GameEngine& game, Unit* unit) {
    // Initialize plan and board
    AITurnPlan plan;
    Board& board = game.getBoard();
    if (unit == nullptr || !unit->canAct()) return plan; // If unit is null or has acted already, return an empty plan

    // See if the unit can attack without a move
    auto targets = getAttackableUnits(game, unit, unit->getPosition());
    if (!targets.empty()) {
        plan.actor = unit;
        plan.target = chooseTarget(board, unit, targets);
        return plan;
    }

    // Check the moves the unit can make and see if the unit can move and attack
    auto moves = m_moveValidator.getValidMoves(board, unit);
    for (const Position& dest : moves) {
        auto reachableTargets = getAttackableUnits(game, unit, dest);
        if (!reachableTargets.empty()) {
            plan.actor = unit;
            plan.destination = dest;
            plan.target = chooseTarget(board, unit, reachableTargets);
            return plan;
        }
    }

    // If we cannot attack anyone, just find a valid move if available and return the plan
    plan.destination = chooseAdvanceMove(game, unit, moves);
    if (plan.hasMove()) {plan.actor = unit;}
    return plan;
}