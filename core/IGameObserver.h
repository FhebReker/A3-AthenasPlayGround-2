/**
 * @file IGameObserver.h
 * @brief Defines the Observer interface for UI notifications.
 * 
 * Part of the Observer Design Pattern. This interface allows the GameEngine
 * to notify external systems (like a Qt User Interface) about internal state 
 * changes without directly depending on those UI classes.
 */
#pragma once
#include <string>

class IGameObserver {
public:
    virtual ~IGameObserver() = default;                                 // Vitrual destructor for proper polymorphic cleanup.
    virtual void onGameSaved(const std::string& destination) = 0;       // Triggered when game state is successfully saved to storage.
    virtual void onGameLoaded(const std::string& source) = 0;           // Triggered when game state is successfully loaded from storage.
    virtual void onGameStateChanged() = 0;                              // Triggered when the board or match state changes
    virtual void onMatchEnded(MatchState result) = 0;
};