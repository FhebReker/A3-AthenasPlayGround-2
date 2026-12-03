#include "MoveValidator.h"
#include <functional>
#include <queue>
#include <tuple>
 
namespace {
    constexpr int BLOCKED_COST = 999;
    const int ROW_STEP[4] = {-1, 1, 0, 0};
    const int COL_STEP[4] = {0, 0, -1, 1};
}
 
/**
 * @brief Returns a 2D vector of integers where each cell is the cost of movement from the unit's current position
 * 
 * @param board The board of the game
 * @param unit The given unit who's movements are being computed
 * @return std::vector<std::vector<int>> The resulting 2D vector of movement costs
 */
std::vector<std::vector<int>> MoveValidator::computeCosts(Board& board, const Unit* unit) const {
    // Initialize the 2D cost vector
    int rows = board.getRows();
    int cols = board.getCols();
    std::vector<std::vector<int>> cost(rows, std::vector<int>(cols, -1));
 
    // Check if the unit or its position is valid
    if (unit == nullptr) { return cost; }
    Position startPos = unit->getPosition();
    if (!board.isValidTile(startPos)) { return cost; }
 
    // Set up the priority queue for Dijkstra's to check costs to each cell
    using Node = std::tuple<int, int, int>;   // (cost so far, row, col)
    std::priority_queue<Node, std::vector<Node>, std::greater<Node>> frontier;
    
    // Start the queue at the unit's current cell
    cost[startPos.x][startPos.y] = 0;
    frontier.push({0, startPos.x, startPos.y});
    while (!frontier.empty()) {
        // Pop the current cell to check off of the queue
        auto [costSoFar, row, col] = frontier.top();
        frontier.pop();
        
        if (costSoFar > cost[row][col]) { continue; } // If we have a more efficient way to get to this tile, move on
 
        // Loop in all 4 directions
        for (int i = 0; i < 4; i++) {
            int nextRow = row + ROW_STEP[i];
            int nextCol = col + COL_STEP[i];
            Position nextPos = {nextRow, nextCol};
            
            if (!board.isValidTile(nextPos)) { continue; } // If this tile is invalid, move on
 
            // Find the next tile to check
            Tile& next = board.getTile(nextPos);
            int stepCost = next.getMovementCost();
            if (stepCost >= BLOCKED_COST) { continue; } // If the cost is too high/impassable, move on
 
            Unit* occupant = next.getOccupant();
            // Enemy blocks path. Friendly units can be passed through, but not stopped on.
            if (occupant != nullptr && occupant != unit && occupant->getOwner() != unit->getOwner()) {
                continue; 
            }
 
            int newCost = costSoFar + stepCost;
            if (newCost > unit->getMaxMovement()) { continue; } // If our unit cannot move to this tile, move on
 
            // If we haven't found another way of getting here or if this is a more efficient way of getting here, update the cost and add to queue
            if (cost[nextRow][nextCol] == -1 || newCost < cost[nextRow][nextCol]) {
                cost[nextRow][nextCol] = newCost;
                frontier.push({newCost, nextRow, nextCol});
            }
        }
    }

    // Return the 2D vector of movement costs
    return cost;
}
 

/**
 * @brief Checks if a unit can move to a given position on the board
 * 
 * @param board Board that the unit is on
 * @param unit The unit who's movement is being checked
 * @param destRow The x-coordinate of the position being checked
 * @param destCol The y-coordinate of the position being checked
 * @return true The unit can move to that position
 * @return false The unit cannot move to that position
 */
bool MoveValidator::isPathValid(Board& board, Unit* unit, Position destPos) const {
    // If the unit is null, the position is invalid, or if the unit can't move, return false
    if (unit == nullptr) { return false; }
    if (!board.isValidTile(destPos)) { return false; }
    if (!unit->canMove()) { return false; }
 
    // If the unit is moving to its own position or if the position is taken already, return false
    if (destPos.x == unit->getPosition().x && destPos.y == unit->getPosition().y) { return false; }
    if (board.getTile(destPos).getOccupant() != nullptr) { return false; }
 
    // Find the costs of the board, then return if it's a reachable position
    auto costs = computeCosts(board, unit);
    if (destPos.x < 0 || destPos.x >= board.getRows() || destPos.y < 0 || destPos.y >= board.getCols()) {     // TODO: Isn't this checked by the board.isValidTile() method
        return false;
    }
    return costs[destPos.x][destPos.y] != -1;
}
 

/**
 * @brief Finds the positions that a unit can legally move to
 * 
 * @param board The board the unit is on
 * @param unit The unit that's moving
 * @return std::vector<MoveValidator::Coord> The vector of possible positions the unit can move to
 */
std::vector<Position> MoveValidator::getValidMoves(Board& board, Unit* unit) const {
    std::vector<Position> moves;
    if (unit == nullptr || !unit->canMove()) { return moves; } // If the unit is null or cannot move, return empty

    // Loop through the board after finding movement costs, then add each tile that is reachable and empty to the vector
    auto cost = computeCosts(board, unit);
    for (int r = 0; r < board.getRows(); r++) {
        for (int c = 0; c < board.getCols(); c++) {
            Position pos = {r, c};
            if (cost[r][c] > 0 && cost[r][c] <= unit->getMaxMovement() && board.getTile(pos).getOccupant() == nullptr) {
                moves.push_back({r, c});
            }
        }
    }
    return moves;
}