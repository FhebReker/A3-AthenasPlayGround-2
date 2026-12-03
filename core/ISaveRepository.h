/**
 * @file ISaveRepository.h
 * @brief Defines the Repository interface for game persistence.
 * 
 * Part of the Repository Design Pattern. This abstraction allows the GameEngine
 * to save and load game states without knowing the underlying storage format 
 * (e.g., JSON, XML, or In-Memory).
 */
#pragma once
#include <string>
#include "GameSnapshot.h"

class ISaveRepository {
public:
    virtual ~ISaveRepository() = default;   // Virtual destructor for proper polymorphic cleanup.
    /**
     * @brief Persists the provided game snapshot to its designated storage.
     * 
     * @param destination The file path, database key, or slot to save to.
     * @param snapshot The data structure containing the current game state.
     * @return true If the save operation was completed successfully.
     * @return false If the save operation failed (e.g., disk full, invalid path).
     */
    virtual bool save(const std::string& destination, const GameSnapshot& snapshot) = 0;
    /**
     * @brief Loads a game snapshot from the designated storage.
     * 
     * @param source The file path, database key, or slot to load from.
     * @param snapshot The data structure to populate with the loaded game state.
     * @return true If the load operation completed and populated the snapshot successfully.
     * @return false If the load operation failed (e.g., file not found, corrupt data).
     */
    virtual bool load(const std::string& source, GameSnapshot& snapshot) = 0;
};