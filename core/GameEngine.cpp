#include "GameEngine.h"
#include "UnitFactory.h"

// PRIVATE METHODS
/**
 * @brief Helper function that resets the units of the given faction for use on their respective turn
 * 
 * @param faction The faction who's turn is coming up
 */
void GameEngine::refreshFactionUnits(Faction faction) {
    for (auto& unit : m_activeUnits) {
        if (unit->getOwner() == faction) {unit->refreshTurn();}
    }
}

/**
 * @brief Helper function that checks if a unit can currently be used
 * 
 * @param unit The unit that is being checked
 * @return true The unit can be used this turn
 * @return false The unit cannot be used this turn
 */
bool GameEngine::canUnitAct(const Unit* unit) const {
    if (unit == nullptr) return false;
    else if (unit->getOwner() != m_currentTurn) return false;
    else return true;
}

/**
 * @brief Runs through an AI unit plan
 * 
 * @param plan The AI turn plan for a unit
 * @return true The AI's unit attacked or moved successfully
 * @return false Either the AI didn't have a plan, didn't move successfully, or couldn't attack successfully
 */
bool GameEngine::executeAIPlan(const AITurnPlan& plan) {
    if (plan.isEmpty()) return false; // Empty plan
    else if (plan.hasMove() && !moveUnit(plan.actor, plan.destination)) return false; // Cannot move unit to planned destination
    else if (plan.hasAttack()) return attackUnit(plan.actor, plan.target); // If we've moved and can attack, then return attack success
    else return true; // If we don't have an attack, we successfully moved so return true
}

/**
 * @brief Execute unit actions for each AI unit
 * 
 */
void GameEngine::runAITurn() {
    std::vector<Unit*> AIUnits;
    for (auto& ptr : m_activeUnits) {
        if (ptr->getOwner() == Faction::AI) AIUnits.push_back(ptr.get());
    }

    for (Unit* unit : AIUnits) {
        if (checkMatchOutcome() != MatchState::IN_PROGRESS) return; // No need to run an AI turn if match is over
        else if (unit->getActionState() == UnitActionState::DEFEATED || !unit->canAct()) continue; // If defeated or cannot act, move on
        else {
            executeAIPlan(m_AIEngine.planUnitTurn(*this, unit));
            if (unit->canAct()) unit->markActed(); // 
        }
    }
}

/**
 * @brief Counts the number of active units a given faction has
 * 
 * @param faction The faction whose unita are being counted
 * @return int The number of active units of the faction
 */
int GameEngine::currentFactionUnitCount(Faction faction) {
    int count = 0;
    for (const auto& unit : m_activeUnits) {
        if (unit->getOwner() == faction && unit->getActionState() != UnitActionState::DEFEATED) count++;
    }

    return count;
}

/**
 * @brief Moves every defeated unit off the active list and into the defeated list
 * 
 */
void GameEngine::retireDefeatedUnits() {
    // Loop through all active units
    auto index = m_activeUnits.begin();
    while (index != m_activeUnits.end()) {
        // Skip active units
        if ((*index)->getActionState() != UnitActionState::DEFEATED) {
            ++index; 
            continue;
        }

        // Clear unit tile if it still lists the unit, then add to defeated list
        else {
            Position pos = (*index)->getPosition();
            if (m_board.isValidTile(pos) && m_board.getTile(pos).getOccupant() == index->get()) m_board.getTile(pos).setOccupant(nullptr);
            m_defeatedUnits.push_back(std::move(*index));
            index = m_activeUnits.erase(index);
        }
    }
}

 /**
  * @brief Captures the current match state and active units into a serializable snapshot
 *  
 * @return GameSnapshot The snapshot representing the current game state
 */
GameSnapshot GameEngine::createSnapshot() const {
    GameSnapshot snapshot;
    snapshot.currentTurn = static_cast<int>(m_currentTurn);
    snapshot.turnCount = m_turnCount;
    snapshot.matchState = static_cast<int>(m_currentMatchState);

    auto appendUnit = [&snapshot](const std::unique_ptr<Unit>& unit) {
        UnitSnapshot uSnap;
        uSnap.unitClass = static_cast<int>(unit->getUnitClass());
        uSnap.ownerFaction = static_cast<int>(unit->getOwner());
        uSnap.health = unit->getHealth();
        uSnap.actionState = static_cast<int>(unit->getActionState());
        uSnap.position = unit->getPosition();
        snapshot.units.push_back(uSnap);
    };

    for (const auto& unit : m_activeUnits) {appendUnit(unit);}
    for (const auto& unit : m_defeatedUnits) {appendUnit(unit);}
    return snapshot;
}

/**
 * @brief Restores the board, match metadata, and active units from a saved snapshot
 * 
 * @param snapshot The snapshot data to load into the engine
 */
void GameEngine::restoreFromSnapshot(const GameSnapshot& snapshot) {
    // 1. Clear current board occupants and active units
    for (const auto& unit : m_activeUnits) {
        if (m_board.isValidTile(unit->getPosition()) && m_board.getTile(unit->getPosition()).getOccupant() == unit.get())
            m_board.getTile(unit->getPosition()).setOccupant(nullptr);
    }
    for (const auto& unit : m_defeatedUnits) {
        if (m_board.isValidTile(unit->getPosition()) && m_board.getTile(unit->getPosition()).getOccupant() == unit.get())
            m_board.getTile(unit->getPosition()).setOccupant(nullptr);
    }
    m_defeatedUnits.clear();
    m_activeUnits.clear();

    // 2. Restore match metadata
    m_currentTurn = static_cast<Faction>(snapshot.currentTurn);
    m_turnCount = snapshot.turnCount;
    m_currentMatchState = static_cast<MatchState>(snapshot.matchState);

    // 3. Recreate units via Factory and place them back on the board
    for (const auto& uSnap : snapshot.units) {
        auto unit = UnitFactory::createUnit(
            static_cast<UnitType>(uSnap.unitClass),
            static_cast<Faction>(uSnap.ownerFaction),
            uSnap.position
        );
        unit->setHealth(uSnap.health);
        unit->setActionState(static_cast<UnitActionState>(uSnap.actionState));

        if (unit->getActionState() != UnitActionState::DEFEATED) {
            m_board.placeUnit(unit.get());
            m_activeUnits.push_back(std::move(unit));
        }
        else m_defeatedUnits.push_back(std::move(unit));
    }
}


// PUBLIC METHODS
GameEngine::GameEngine(std::shared_ptr<ISaveRepository> repository) : m_board(10, 10), m_repository(std::move(repository)) {}

/**
 * @brief Registers an observer to receive save/load and state change notifications
 * 
 * @param observer Shared pointer to an IGameObserver implementation
 */
void GameEngine::addObserver(std::shared_ptr<IGameObserver> observer) {
    if (observer) {m_observers.push_back(observer);}
}

/**
 * @brief Initializes the board and units for a new game
 * 
 */
void GameEngine::startNewGame() {
    // Set up the new game
    m_activeUnits.clear();
    m_defeatedUnits.clear();
    m_currentTurn = Faction::PLAYER;
    m_currentMatchState = MatchState::IN_PROGRESS;
    m_board = Board(10, 10);
    m_turnCount = 1;


    // Add player units
    m_activeUnits.push_back(UnitFactory::createUnit(UnitType::SWORDSMAN, Faction::PLAYER, {0, 0}));
    m_board.placeUnit(m_activeUnits.back().get());

    m_activeUnits.push_back(UnitFactory::createUnit(UnitType::HORSE_KNIGHT, Faction::PLAYER, {1, 0}));
    m_board.placeUnit(m_activeUnits.back().get());

    m_activeUnits.push_back(UnitFactory::createUnit(UnitType::AXE_WARRIOR, Faction::PLAYER, {2, 0}));
    m_board.placeUnit(m_activeUnits.back().get());


    // Add AI units
    m_activeUnits.push_back(UnitFactory::createUnit(UnitType::SWORDSMAN, Faction::AI, {7, 8}));
    m_board.placeUnit(m_activeUnits.back().get());

    m_activeUnits.push_back(UnitFactory::createUnit(UnitType::HORSE_KNIGHT, Faction::AI, {8, 8}));
    m_board.placeUnit(m_activeUnits.back().get());

    m_activeUnits.push_back(UnitFactory::createUnit(UnitType::AXE_WARRIOR, Faction::AI, {9, 8}));
    m_board.placeUnit(m_activeUnits.back().get());


    // Set opposing faction units to acted (so that they cannot do anything outside their turn)
    for (auto& unit : m_activeUnits) {
        if (m_currentTurn != unit->getOwner()) {unit->markActed();}
    }
}

/**
 * @brief Ends the turn on the current faction, switches to the next faction
 * 
 */
void GameEngine::endTurn() {
    if (m_currentMatchState != MatchState::IN_PROGRESS) return; // No turns after a game ends
    else if (m_currentTurn == Faction::PLAYER) {
        // Set up for AI turn
        m_currentTurn = Faction::AI;
        refreshFactionUnits(Faction::AI);
        runAITurn();

        // Check for win and set up player units after AI turn
        if (checkMatchOutcome() != MatchState::IN_PROGRESS) return; // No turns after a game ends
        m_currentTurn = Faction::PLAYER;
        refreshFactionUnits(Faction::PLAYER);
        m_turnCount++;
    }
    else return; // AI auto finishes its turn so no need to call
}

/**
 * @brief Evaluates win/loss condition and updates match state
 * 
 * @return MatchState 
 */
MatchState GameEngine::checkMatchOutcome() {
    MatchState prevState = m_currentMatchState;

    // Update current match state based on both faction's statuses
    if (currentFactionUnitCount(Faction::AI) == 0) m_currentMatchState = MatchState::PLAYER_VICTORY;
    else if (currentFactionUnitCount(Faction::PLAYER) == 0) m_currentMatchState = MatchState::AI_VICTORY;
    else m_currentMatchState = MatchState::IN_PROGRESS;

    // Update observers if match has ended
    if (prevState == MatchState::IN_PROGRESS && m_currentMatchState != prevState) {
        for (const auto& observer : m_observers) observer->onMatchEnded(m_currentMatchState);
    }

    return m_currentMatchState;
}

/**
 * @brief Saves the current game state via the injected repository and notifies observers
 * 
 * @param destination File path or storage key for the save
 * @return true If the save succeeded
 * @return false If no repository was injected or saving failed
 */
bool GameEngine::saveGame(const std::string& destination) {
    if (!m_repository) return false;

    GameSnapshot snapshot = createSnapshot();
    bool success = m_repository->save(destination, snapshot);

    if (success) {
        for (const auto& obs : m_observers) {
            obs->onGameSaved(destination);
        }
    }
    return success;
}

/**
 * @brief Loads a saved game state via the injected repository and notifies observers
 * 
 * @param source File path or storage key to load from
 * @return true If loading succeeded
 * @return false If no repository was injected or loading failed
 */
bool GameEngine::loadGame(const std::string& source) {
    if (!m_repository) return false;

    GameSnapshot snapshot;
    if (!m_repository->load(source, snapshot)) {
        return false;
    }

    restoreFromSnapshot(snapshot);
    checkMatchOutcome();

    for (const auto& obs : m_observers) {
        obs->onGameLoaded(source);
        obs->onGameStateChanged();
    }
    return true;
}

// Getters
Faction GameEngine::getCurrentTurn() const {return m_currentTurn;}
int GameEngine::getTurnCount() const {return m_turnCount;}
MatchState GameEngine::getMatchState() const {return m_currentMatchState;}
const std::vector<std::unique_ptr<Unit>>& GameEngine::getUnits() const {return m_activeUnits;}
const std::vector<std::unique_ptr<Unit>>& GameEngine::getDefeatedUnits() const {return m_defeatedUnits;}
const Board& GameEngine::getBoard() const {return m_board;}
Board& GameEngine::getBoard() {return m_board;}

/**
 * @brief Uses the move validator to confirm a unit's movement
 * @author Aaron Mendoza
 * 
 * @param unit The unit to be moved
 * @param targetRow The x-coordinate of the position to move to
 * @param targetCol The y-coordinate of the position to move to
 * @return true The unit has been moved to the new position
 * @return false The unit could not move to the position
 */
bool GameEngine::moveUnit(Unit* unit, Position targetPos) {
    if (m_currentMatchState != MatchState::IN_PROGRESS) return false; // Finished game cannot execute another move

    // Null check
    if (unit == nullptr) { return false; }

    // 1. Ensure it is currently this unit owner's turn
    if (unit->getOwner() != getCurrentTurn()) {return false; }

    // 2. Ensure unit has action points / can move this turn
    if (!unit->canMove()) {return false; }

    // 3. Validate path via MoveValidator first
    MoveValidator validator;
    if (!validator.isPathValid(m_board, unit, targetPos)) {return false; }

    // 4. Clear old tile occupant
    Position oldPos = unit->getPosition();
    m_board.getTile(oldPos).setOccupant(nullptr);

    // 5. Update unit position using individual setters
    unit->setPosition(targetPos);
    m_board.getTile(targetPos).setOccupant(unit);

    // 6. Mark unit as moved and return success
    unit->markMoved();
    return true;
}

/**
 * @brief Uses the combat resolver to confirm a unit's attack
 * 
 * @param attacker The attacking unit
 * @param defender The defending unit
 * @return true If combat resolved successfully
 * @return false If there was an issue in attacking
 */
bool GameEngine::attackUnit(Unit* attacker, Unit* defender) {
    if (m_currentMatchState != MatchState::IN_PROGRESS) return false; // Finished game cannot execute another attack
    else if (attacker == nullptr || defender == nullptr) return false; // Null units cannot fight
    else if (attacker->getOwner() != m_currentTurn) return false; // Attacker must be from the current faction
    else if (!attacker->canAct()) return false; // Attacker must be able to attack
    else if (defender->getActionState() == UnitActionState::DEFEATED) return false; // Defender must not already be defeated

    // Call on CombatResolver to attack the defender, clear defeated units off the board
    else {
        bool attack = m_combatResolver.executeAttack(attacker, defender, m_board);
        if (attack) {
            retireDefeatedUnits();
            checkMatchOutcome();
        }
        return attack;
    }
}