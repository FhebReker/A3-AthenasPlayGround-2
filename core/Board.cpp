#include "Board.h"
#include <stdexcept>
#include <iostream>

/**
 * @brief Construct a new Board object
 * 
 * @param rows number of rows to initialize the board to
 * @param cols number of columns to initialize the board to
 */
Board::Board(int rows, int cols) : m_rows(rows), m_cols(cols) {
    // Initialize tiles vector with correct dimensions [rows][cols]
    m_tiles.resize(rows, std::vector<Tile>(cols, Tile(TerrainType::PLAINS)));
}

/**
 * @brief Getter for a tile at a given row and column on the board
 * 
 * @param pos Position of the tile
 * @return Tile& reference to the tile at the given row and column
 */
Tile& Board::getTile(Position pos) {
    if (!isValidTile(pos)) {throw std::out_of_range("Invalid row or column index");}
    else return m_tiles[pos.x][pos.y];
}

/**
 * @brief Places the specified unit onto its position on the board
 * 
 * @param unit The unit to be put onto the board
 * @return true The tile position is unoccupied
 * @return false The tile position is occupied
 * @throw out_of_range The tile position is invalid
 */
bool Board::placeUnit(Unit* unit) {
    Position pos = unit->getPosition();

    if (!isValidTile(pos)) {throw std::out_of_range("Invalid row or column index");}
    else {
        Tile& tile = m_tiles[pos.x][pos.y];
        if (tile.getOccupant() != nullptr) {return false;}
        else {
            tile.setOccupant(unit);
            return true;
        }
    }
}

/**
 * @brief Helper function that checks if a tile is within the board's bounds
 * 
 * @param pos The potential position of the tile
 * @return true The position is within board bounds
 * @return false The position is not within board bounds
 */
bool Board::isValidTile(Position pos) const {return (pos.x >= 0 && pos.x < m_rows && pos.y >= 0 && pos.y < m_cols);}

/**
 * @brief Relocates a unit from its current position to a target tile on the grid.
 * 
 * @param unit Pointer to the unit being moved
 * @param targetRow Destination row coordinate (X)
 * @param targetCol Destination column coordinate (Y)
 * @return true if movement was successful, false otherwise
 */
bool Board::moveUnitOnGrid(Unit* unit, Position targetPos) {
    if (unit == nullptr) return false;
    
    Position startPos = unit->getPosition();

    if (!isValidTile(startPos) || !isValidTile(targetPos)) {
        return false;
    }

    Tile& startTile = m_tiles[startPos.x][startPos.y];
    Tile& targetTile = m_tiles[targetPos.x][targetPos.y];

    // Ensure target tile is not occupied
    if (targetTile.getOccupant() != nullptr) {
        return false;
    }

    // Update board occupancy
    startTile.setOccupant(nullptr);
    targetTile.setOccupant(unit);

    // Update unit's internal coordinates
    unit->setPosition(targetPos);
    return true;
}

/**
 * @brief Getter for row count
 * 
 * @return int number of rows on the board
 */
int Board::getRows() const {return m_rows;}

/**
 * @brief Getter for column count
 * 
 * @return int number of columns on the board
 */
int Board::getCols() const {return m_cols;}

/**
 * @brief Debugger function to print the tile terrains for the board
 * 
 */
void Board::printBoard() const {
    for (int r = 0; r < m_rows; r++) {
        for (int c = 0; c < m_cols; c++) {
            TerrainType terrain = m_tiles[r][c].getTerrain();
            char tileType;
            switch (terrain) {
                case TerrainType::PLAINS:
                    tileType = 'P';
                    break;
                case TerrainType::DESERT:
                    tileType = 'D';
                    break;
                case TerrainType::IMPASSABLE:
                    tileType = 'I';
                    break;
                case TerrainType::MOUNTAIN:
                    tileType = 'M';
                    break;
                case TerrainType::SEA:
                    tileType = 'S';
                    break;
                default:
                    tileType = '?';
                    break;
            }
            std::cout << tileType << ' ';
        }
        std::cout << '\n';
    }
}

/**
 * @brief Grabs the units within a given range of a position
 * 
 * @param center The position to find units from
 * @param range The maximum distance a unit can be in range
 * @return std::vector<Unit*> The vector of all units within range
 */
std::vector<Unit*> Board::getUnitsInRange(Position center, int range) const {
    std::vector<Unit*> unitsInRange;
    for (int r = 0; r < m_rows; r++) {
        for (int c = 0; c < m_cols; c++) {
            int dist = std::abs(r-center.x) + std::abs(c-center.y);
            if (dist > range) continue;
            else {
                Unit* unit = m_tiles[r][c].getOccupant();
                if (unit != nullptr) unitsInRange.push_back(unit);
            }
        }
    }

    return unitsInRange;
}
