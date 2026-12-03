#pragma once
#include <utility>
#include <vector>
#include "Board.h"
#include "Unit.h"
 
/**
 * @brief Implements UC3 (Validate Move Path) / FR2.
 *        Decides which tiles a unit may legally move to this turn.
 */
class MoveValidator {
public: 
    // True if 'unit' may legally end its move on (destRow, destCol)
    bool isPathValid(Board& board, Unit* unit, Position destPos) const;
 
    // Every tile 'unit' may legally end its move on (empty if the unit cannot move)
    std::vector<Position> getValidMoves(Board& board, Unit* unit) const;
 
private:
    // Cheapest movement cost from the unit's tile to every tile (-1 = unreachable)
    std::vector<std::vector<int>> computeCosts(Board& board, const Unit* unit) const;
};
