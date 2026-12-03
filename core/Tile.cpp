#include "Tile.h"

/**
 * @brief Blank constructor for a tile, uses PLAINS as a default
 * 
 */
Tile::Tile() : m_terrain(TerrainType::PLAINS), m_occupant(nullptr) {}

/**
 * @brief Constructor for a tile, uses the given terrain type
 * 
 * @param terrain The terrain type to set the tile as
 */
Tile::Tile(TerrainType terrain) : m_terrain(terrain), m_occupant(nullptr) {}

/**
 * @brief Getter for the tile's terrain
 * 
 * @return TerrainType The tile's terrain
 */
TerrainType Tile::getTerrain() const {
    return m_terrain;
}

/**
 * @brief Getter for tile movement cost based on terrain type
 * 
 * @return int Tile movement cost
 */
int Tile::getMovementCost() const {
    switch (m_terrain) {
    case TerrainType::PLAINS:
        return 1;
        
    case TerrainType::DESERT:
        return 2;
        
    case TerrainType::MOUNTAIN:
        return 5;
        
    case TerrainType::SEA:
        return 999;
        
    case TerrainType::IMPASSABLE:
        return 999;
    
    default:
        return 999;
    }
}

/**
 * @brief Getter for the tile's defensive bonus based on terrain type
 * 
 * @return int Tile defense bonus
 */
int Tile::getDefenseBonus() const {
    switch(m_terrain) {
        case TerrainType::PLAINS:
            return 0;

        case TerrainType::DESERT:
            return 0;

        case TerrainType::MOUNTAIN:
            return 2;

        case TerrainType::SEA:
            return 0;

        case TerrainType::IMPASSABLE:
            return 0;

        default:
            return 0;
    }
}

Unit* Tile::getOccupant() const {return m_occupant;}
void Tile::setOccupant(Unit* unit) {m_occupant = unit;}
void Tile::setTerrain(TerrainType terrain) {
    m_terrain = terrain;
}