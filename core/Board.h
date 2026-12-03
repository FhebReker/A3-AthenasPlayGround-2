#pragma once

#include <vector>
#include "Tile.h"
#include "Position.h"

class Board {
    private:
        int m_rows;
        int m_cols;

        std::vector<std::vector<Tile>> m_tiles;

    public:
        Board(int row, int col);
        Tile& getTile(Position pos);
        std::vector<Unit*> getUnitsInRange(Position center, int range) const;
        bool moveUnitOnGrid(Unit* unit, Position targetPos);
        bool placeUnit(Unit* unit);
        bool isValidTile(Position tilePosition) const;
        int getRows() const;
        int getCols() const;
        void printBoard() const;
};