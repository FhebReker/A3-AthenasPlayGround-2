#pragma once
#include "TerrainType.h"
#include "Unit.h"

class Tile {
    private:
        TerrainType m_terrain;
        Unit* m_occupant;

    public:
        Tile();
        Tile(TerrainType terrainType);

        TerrainType getTerrain() const;
        int getMovementCost() const;
        int getDefenseBonus() const;
        Unit* getOccupant() const;

        void setOccupant(Unit* unit);
        void setTerrain(TerrainType terrain);
};