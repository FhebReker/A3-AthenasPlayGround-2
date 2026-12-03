#include <gtest/gtest.h>
#include "../core/GameEngine.h"

// Game Start Tests
TEST(NewGameTests, InitializesTurnCount) {
    GameEngine game;
    game.startNewGame();

    EXPECT_EQ(game.getTurnCount(), 1);
}
TEST(NewGameTests, StartsWithPlayerTurn) {
    GameEngine game;
    game.startNewGame();

    EXPECT_EQ(game.getCurrentTurn(), Faction::PLAYER);
}
TEST(NewGameTests, MatchStartsInProgress) {
    GameEngine game;
    game.startNewGame();

    EXPECT_EQ(game.getMatchState(), MatchState::IN_PROGRESS);
}
TEST(NewGameTests, SecondNewGameResetsBoardAndUnits) {
    GameEngine game;
    game.startNewGame();
    
    ASSERT_TRUE(game.moveUnit(game.getUnits()[0].get(), {0, 3}));
    
    for (const auto& u : game.getUnits()) {
        if (u->getOwner() == Faction::AI) u->setActionState(UnitActionState::DEFEATED);
    }

    ASSERT_EQ(game.checkMatchOutcome(), MatchState::PLAYER_VICTORY);

    game.startNewGame();

    EXPECT_EQ(game.getMatchState(), MatchState::IN_PROGRESS);
    EXPECT_EQ(game.getTurnCount(), 1);
    EXPECT_EQ(game.getBoard().getTile({0, 0}).getOccupant(), game.getUnits()[0].get());
    EXPECT_EQ(game.getBoard().getTile({1, 0}).getOccupant(), game.getUnits()[1].get());
    EXPECT_EQ(game.getBoard().getTile({0, 3}).getOccupant(), nullptr);
    EXPECT_EQ(game.getBoard().getTile({7, 8}).getOccupant(), game.getUnits()[3].get());
}
// TODO: Test with dynamic unit spawning later on
/*TEST(NewGameTests, StartsWithExpectedUnits) {
    GameEngine game;
    game.startNewGame();

    EXPECT_EQ();
}
*/

// Turn Management Tests
TEST (TurnManagementTests, EndTurnPassesThroughAIBackToPlayer) {
    GameEngine game;
    game.startNewGame();

    game.endTurn();
    EXPECT_EQ(game.getCurrentTurn(), Faction::PLAYER);
}
TEST (TurnManagementTests, TurnCounterUpdatesOnFullRounds) {
    GameEngine game;
    game.startNewGame();

    for (int i = 0; i < 3; i++) game.endTurn();

    EXPECT_EQ(game.getTurnCount(), 4);
}
TEST (TurnManagementTests, OpposingUnitsCannotAct) {
    GameEngine game;
    game.startNewGame();

    const auto& units = game.getUnits();
    Unit* aiUnit = nullptr;
    
    for (const auto& unit : units) {
        if (unit->getOwner() == Faction::AI) {
            aiUnit = unit.get();
            break;
        }
    }
    ASSERT_NE(aiUnit, nullptr);
    EXPECT_FALSE(game.moveUnit(aiUnit, {3, 3}));
}
TEST (TurnManagementTests, UnitsRefreshOnTurnStart) {
    GameEngine game;
    game.startNewGame();
    Unit* playerUnit = game.getUnits()[0].get();

    ASSERT_TRUE(game.moveUnit(playerUnit, {0, 1}));
    EXPECT_FALSE(playerUnit->canMove());
    game.endTurn();
    EXPECT_TRUE(playerUnit->canMove());
}
TEST (TurnManagementTests, ControlAlwaysReturnsToPlayer) {
    GameEngine game;
    game.startNewGame();

    for (int i = 0; i < 3; i++) {
        EXPECT_EQ(game.getCurrentTurn(), Faction::PLAYER);
        game.endTurn();
    }
}


// Match Outcome Tests
TEST(MatchOutcomeTests, InProgressAtStartOfGame) {
    GameEngine game;
    game.startNewGame();

    EXPECT_EQ(game.checkMatchOutcome(), MatchState::IN_PROGRESS);
    EXPECT_EQ(game.getMatchState(), MatchState::IN_PROGRESS);
}
TEST(MatchOutcomeTests, PlayerVictoryWhenAllAIUnitsDefeated) {
    GameEngine game;
    game.startNewGame();

    for (int i = 3; i < 6; i++) game.getUnits()[i]->setActionState(UnitActionState::DEFEATED);

    EXPECT_EQ(game.checkMatchOutcome(), MatchState::PLAYER_VICTORY);
    EXPECT_EQ(game.getMatchState(), MatchState::PLAYER_VICTORY);   // the stored state is updated too
}
TEST(MatchOutcomeTests, AIVictoryWhenAllPlayerUnitsDefeated) {
    GameEngine game;
    game.startNewGame();

    for (int i = 0; i < 3; i++) game.getUnits()[i]->setActionState(UnitActionState::DEFEATED);

    EXPECT_EQ(game.checkMatchOutcome(), MatchState::AI_VICTORY);
    EXPECT_EQ(game.getMatchState(), MatchState::AI_VICTORY);
}
TEST(MatchOutcomeTests, StaysInProgressWhileEachFactionHasAUnit) {
    GameEngine game;
    game.startNewGame();

    // Leave one living unit per faction
    for (int i : {0, 1, 3, 4}) game.getUnits()[i]->setActionState(UnitActionState::DEFEATED);

    EXPECT_EQ(game.checkMatchOutcome(), MatchState::IN_PROGRESS);
}
TEST(MatchOutcomeTests, DefeatedUnitsOfOneFactionDoNotAffectTheOther) {
    GameEngine game;
    game.startNewGame();

    // Two AI units down, no player units down
    game.getUnits()[3]->setActionState(UnitActionState::DEFEATED);
    game.getUnits()[4]->setActionState(UnitActionState::DEFEATED);

    EXPECT_EQ(game.checkMatchOutcome(), MatchState::IN_PROGRESS);
}

// Defeated Unit Tests
TEST(DefeatedUnitTests, AllyCanTakeTileOfUnitDefeatedByCounterattack) {
    GameEngine game; game.startNewGame();
    Unit* sword  = game.getUnits()[0].get();   // player Swordsman (0,0)
    Unit* knight = game.getUnits()[1].get();   // player Knight (1,0)
    Unit* enemy  = game.getUnits()[3].get();   // AI Swordsman
    
    ASSERT_TRUE(game.getBoard().moveUnitOnGrid(enemy, {0, 1}));
    sword->setHealth(1);                       // the counterattack will defeat it

    ASSERT_TRUE(game.attackUnit(sword, enemy));
    EXPECT_EQ(sword->getActionState(), UnitActionState::DEFEATED);

    ASSERT_TRUE(game.moveUnit(knight, {0, 0}));   // ally steps into the defeated unit's tile

    // The defeated unit is tracked separately
    ASSERT_EQ(game.getDefeatedUnits().size(), 1u);
    EXPECT_EQ(game.getDefeatedUnits()[0].get(), sword);

    // No two active units share a tile
    const auto& units = game.getUnits();
    for (size_t i = 0; i < units.size(); i++) {
        for (size_t j = i + 1; j < units.size(); j++) {
            Position a = units[i]->getPosition(), b = units[j]->getPosition();
            EXPECT_TRUE(a.x != b.x || a.y != b.y);
        }
    }
    EXPECT_EQ(game.getBoard().getTile({0, 0}).getOccupant(), knight);
}
TEST(DefeatedUnitTests, DefeatedDefenderLeavesActiveList) {
    GameEngine game; game.startNewGame();
    Unit* sword = game.getUnits()[0].get();
    Unit* enemy = game.getUnits()[3].get();
    
    ASSERT_TRUE(game.getBoard().moveUnitOnGrid(enemy, {0, 1}));
    enemy->setHealth(1);

    ASSERT_TRUE(game.attackUnit(sword, enemy));

    EXPECT_EQ(game.getUnits().size(), 5u);
    ASSERT_EQ(game.getDefeatedUnits().size(), 1u);
    EXPECT_EQ(game.getDefeatedUnits()[0].get(), enemy);
    EXPECT_EQ(game.getBoard().getTile({0, 1}).getOccupant(), nullptr);
}

// Automatic Match Outcome Tests
TEST(AutoOutcomeTests, DefeatingLastAIUnitEndsMatchImmediately) {
    GameEngine game; game.startNewGame();
    Unit* sword = game.getUnits()[0].get();
    Unit* enemy = game.getUnits()[3].get();
    game.getUnits()[4]->setActionState(UnitActionState::DEFEATED);   // leave the Swordsman as the last AI unit
    game.getUnits()[5]->setActionState(UnitActionState::DEFEATED);
    ASSERT_TRUE(game.getBoard().moveUnitOnGrid(enemy, {0, 1}));
    enemy->setHealth(1);

    ASSERT_TRUE(game.attackUnit(sword, enemy));

    EXPECT_EQ(game.getMatchState(), MatchState::PLAYER_VICTORY);   // no manual check needed
}
TEST(AutoOutcomeTests, CounterattackDefeatingLastPlayerUnitEndsMatch) {
    GameEngine game; game.startNewGame();
    Unit* sword = game.getUnits()[0].get();
    Unit* enemy = game.getUnits()[3].get();
    game.getUnits()[1]->setActionState(UnitActionState::DEFEATED);   // leave the Swordsman as the last player unit
    game.getUnits()[2]->setActionState(UnitActionState::DEFEATED);
    
    ASSERT_TRUE(game.getBoard().moveUnitOnGrid(enemy, {0, 1}));
    
    sword->setHealth(1);                                             // the defender survives and counters

    ASSERT_TRUE(game.attackUnit(sword, enemy));

    EXPECT_EQ(sword->getActionState(), UnitActionState::DEFEATED);
    EXPECT_EQ(game.getMatchState(), MatchState::AI_VICTORY);
}
TEST(AutoOutcomeTests, CounterattackDefeatingLastAIUnitEndsMatch) {
    GameEngine game;
    game.startNewGame();
    Unit* sword = game.getUnits()[0].get();
    Unit* enemy = game.getUnits()[3].get();
    game.getUnits()[4]->setActionState(UnitActionState::DEFEATED);
    game.getUnits()[5]->setActionState(UnitActionState::DEFEATED);

    ASSERT_TRUE(game.getBoard().moveUnitOnGrid(enemy, {0, 1}));

    enemy->setHealth(1);

    ASSERT_TRUE(game.attackUnit(sword, enemy));
    EXPECT_EQ(game.getMatchState(), MatchState::PLAYER_VICTORY);
}
TEST(AutoOutcomeTests, NonLethalAttackLeavesMatchInProgress) {
    GameEngine game; game.startNewGame();
    Unit* sword = game.getUnits()[0].get();
    Unit* enemy = game.getUnits()[3].get();
    ASSERT_TRUE(game.getBoard().moveUnitOnGrid(enemy, {0, 1}));

    ASSERT_TRUE(game.attackUnit(sword, enemy));

    EXPECT_EQ(game.getMatchState(), MatchState::IN_PROGRESS);
}
TEST(AutoOutcomeTests, DefeatingOneOfSeveralAIUnitsDoesNotEndMatch) {
    GameEngine game; game.startNewGame();
    Unit* sword = game.getUnits()[0].get();
    Unit* enemy = game.getUnits()[3].get();
    ASSERT_TRUE(game.getBoard().moveUnitOnGrid(enemy, {0, 1}));
    enemy->setHealth(1);

    ASSERT_TRUE(game.attackUnit(sword, enemy));

    EXPECT_EQ(enemy->getActionState(), UnitActionState::DEFEATED);
    EXPECT_EQ(game.getMatchState(), MatchState::IN_PROGRESS);       // two AI units remain
}

// Match End Tests
TEST(MatchLockTests, CannotMoveUnitsAfterMatchEnds) {
    GameEngine game;
    game.startNewGame();

    for (int i = 3; i < 6; i++) {
        game.getUnits()[i]->setActionState(
            UnitActionState::DEFEATED);
    }

    ASSERT_EQ(game.checkMatchOutcome(), MatchState::PLAYER_VICTORY);

    Unit* unit = game.getUnits()[0].get();
    Position before = unit->getPosition();

    EXPECT_FALSE(game.moveUnit(unit, {0,1}));
    EXPECT_EQ(unit->getPosition().x, before.x);
    EXPECT_EQ(unit->getPosition().y,before.y);
}
TEST(MatchLockTests, CannotAttackAfterMatchEnds) {
    GameEngine game;
    game.startNewGame();

    for (int i = 3; i < 6; i++) {game.getUnits()[i]->setActionState(UnitActionState::DEFEATED);}

    ASSERT_EQ(game.checkMatchOutcome(), MatchState::PLAYER_VICTORY);

    Unit* attacker = game.getUnits()[0].get();
    Unit* defender = game.getUnits()[3].get();

    EXPECT_FALSE(game.attackUnit(attacker, defender));
}
TEST(MatchLockTests, StartNewGameResetsMatchState) {
    GameEngine game;
    game.startNewGame();

    for (int i = 3; i < 6; i++) {game.getUnits()[i]->setActionState(UnitActionState::DEFEATED);}

    ASSERT_EQ(game.checkMatchOutcome(), MatchState::PLAYER_VICTORY);

    game.startNewGame();

    EXPECT_EQ(game.getMatchState(), MatchState::IN_PROGRESS);
    EXPECT_TRUE(game.moveUnit(game.getUnits()[0].get(), {0,1}));
}

namespace {
    // Observer Tests
    class MockGameObserver : public IGameObserver {
    public:
        int onMatchEndedCalls = 0;
        MatchState lastResult = MatchState::IN_PROGRESS;

        void onGameSaved(const std::string&) override {}
        void onGameLoaded(const std::string&) override {}
        void onGameStateChanged() override {}
        void onMatchEnded(MatchState result) override {
            onMatchEndedCalls++;
            lastResult = result;
        }
    };
}
TEST(ObserverTests, MatchEndNotificationSentExactlyOnce) {
    GameEngine game;
    auto observer = std::make_shared<MockGameObserver>();
    game.addObserver(observer);
    game.startNewGame();

    for (int i = 3; i < 6; i++) {game.getUnits()[i]->setActionState(UnitActionState::DEFEATED);}
    game.checkMatchOutcome();

    EXPECT_EQ(observer->onMatchEndedCalls, 1);
    EXPECT_EQ(observer->lastResult, MatchState::PLAYER_VICTORY);

    game.checkMatchOutcome();

    EXPECT_EQ(observer->onMatchEndedCalls, 1);
}
TEST(ObserverTests, ObserverReceivesCorrectResult) {
    GameEngine game;
    auto observer = std::make_shared<MockGameObserver>();
    game.addObserver(observer);
    game.startNewGame();

    for (int i = 0; i < 3; i++) {game.getUnits()[i]->setActionState(UnitActionState::DEFEATED);}
    game.checkMatchOutcome();

    EXPECT_EQ(observer->lastResult, MatchState::AI_VICTORY);
}
TEST(ObserverTests, NoObserverDoesNotCrash) {
    GameEngine game;
    game.startNewGame();

    for (int i = 3; i < 6; i++) {game.getUnits()[i]->setActionState(UnitActionState::DEFEATED);}

    EXPECT_NO_THROW(game.checkMatchOutcome());
}