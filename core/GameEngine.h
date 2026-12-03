#pragma once

#include <memory>
#include <vector>
#include <string>
#include "Board.h"
#include "MatchState.h"
#include "Unit.h"
#include "MoveValidator.h"
#include "CombatResolver.h"
#include "AIEngine.h"
#include "GameSnapshot.h"
#include "ISaveRepository.h"
#include "IGameObserver.h"

class GameEngine {
    private:
        // Private variables
        Faction m_currentTurn = Faction::PLAYER;
        std::shared_ptr<ISaveRepository> m_repository; 
        std::vector<std::shared_ptr<IGameObserver>> m_observers;
        MoveValidator m_moveValidator;
        Board m_board;
        std::vector<std::unique_ptr<Unit>> m_activeUnits, m_defeatedUnits;
        int m_turnCount = 0;
        MatchState m_currentMatchState = MatchState::IN_PROGRESS;
        AIEngine m_AIEngine;
        CombatResolver m_combatResolver;
        
        // Private methods
        void refreshFactionUnits(Faction faction);
        bool canUnitAct(const Unit* unit) const;
        bool executeAIPlan(const AITurnPlan& plan);
        void runAITurn();
        int currentFactionUnitCount(Faction faction);
        void retireDefeatedUnits();
        GameSnapshot createSnapshot() const;
        void restoreFromSnapshot(const GameSnapshot& snapshot);

    public:
        // Public methods
        explicit GameEngine(std::shared_ptr<ISaveRepository> repository = nullptr);
        void addObserver(std::shared_ptr<IGameObserver> observer);
        void startNewGame();
        void endTurn();
        MatchState checkMatchOutcome();
        bool saveGame(const std::string& destination);
        bool loadGame(const std::string& source);
        bool moveUnit(Unit *unit, Position targetPos);
        bool attackUnit(Unit* attacker, Unit* defender);

        // Getters
        Faction getCurrentTurn() const;
        int getTurnCount() const;
        MatchState getMatchState() const;
        const std::vector<std::unique_ptr<Unit>>& getUnits() const;
        const std::vector<std::unique_ptr<Unit>>& getDefeatedUnits() const;
        Board& getBoard();
        const Board& getBoard() const;
};