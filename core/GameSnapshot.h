/**
 * @file GameSnapshot.h
 * @brief Defines data structures for capturing and restoring the game state.
 * 
 * These structs act as Data Transfer Objects (DTOs) used by the ISaveRepository
 * to persist the game without coupling the storage mechanism to the domain logic.
 */
#pragma once
#include <vector>
#include "Position.h"

/**
 * @brief Represents the serialized state of a sing unit.
 * Stores core attributes needed to reconstruct a unit exactly as
 * it was during a specific turn, with the usage of integer representations for enumerations.
 */
struct UnitSnapshot {
    int unitClass;          // The type of the unit
    int ownerFaction;       // faction that owns this unit
    int health;             // unit current health points
    int actionState;        // unit's readiness state
    Position position;      // unit's X and Y coordinates on the board
};

/**
 * @brief Represents the serialized state of the entire game match.
 * 
 * Captures global match variables and a collection of all active units.
 */
struct GameSnapshot {
    int currentTurn = 0;    // The faction whose turn it currently is
    int turnCount = 1;      // The current turn number
    int matchState = 0;     // The current progression state of the match
    std::vector<UnitSnapshot> units;    // List of all active units on the board.
};