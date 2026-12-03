#include <gtest/gtest.h>
#include <cstdio>
#include "../core/GameEngine.h"
#include "../persistence/InMemorySaveRepository.h"
#include "../persistence/JsonFileSaveRepository.h"
#include "../core/IGameObserver.h"

namespace {
    // Mock Observer to verify notifications fire on save/load
    class MockGameObserver : public IGameObserver {
    public:
        int saveCount = 0;
        int loadCount = 0;
        int stateChangeCount = 0;
        std::string lastPath;

        void onGameSaved(const std::string& destination) override { 
            saveCount++; 
            lastPath = destination; 
        }
        void onGameLoaded(const std::string& source) override { 
            loadCount++; 
            lastPath = source; 
        }
        void onGameStateChanged() override { stateChangeCount++; }
        void onMatchEnded(MatchState) override {}
    };
}

class GamePersistenceTest : public ::testing::Test {
protected:
    void SetUp() override {}
    void TearDown() override {}
};

// Test 1: Verify saving and loading works correctly via Dependency Injection and In-Memory Repo
TEST_F(GamePersistenceTest, SavesAndRestoresGameStateInMemory) {
    auto memoryRepo = std::make_shared<InMemorySaveRepository>();
    auto observer = std::make_shared<MockGameObserver>();

    GameEngine engine(memoryRepo);
    engine.addObserver(observer);
    engine.startNewGame();

    // Modify state slightly before saving
    engine.endTurn(); 
    int initialTurnCount = engine.getTurnCount();
    Faction initialTurn = engine.getCurrentTurn();
    size_t initialUnitCount = engine.getUnits().size();

    // Perform save using a mock slot
    bool saveResult = engine.saveGame("test_slot_1");
    EXPECT_TRUE(saveResult);
    EXPECT_EQ(observer->saveCount, 1);
    EXPECT_EQ(observer->lastPath, "test_slot_1");

    // Create a new GameEngine instance and load state back
    GameEngine loadedEngine(memoryRepo);
    loadedEngine.addObserver(observer);
    
    bool loadResult = loadedEngine.loadGame("test_slot_1");
    EXPECT_TRUE(loadResult);
    EXPECT_EQ(observer->loadCount, 1);
    EXPECT_EQ(observer->stateChangeCount, 1);

    // Assert state properties match
    EXPECT_EQ(loadedEngine.getTurnCount(), initialTurnCount);
    EXPECT_EQ(loadedEngine.getCurrentTurn(), initialTurn);
    EXPECT_EQ(loadedEngine.getUnits().size(), initialUnitCount);
}

// Test 2: Verify that loading from a non-existent slot fails gracefully
TEST_F(GamePersistenceTest, LoadFailsOnInvalidKey) {
    auto memoryRepo = std::make_shared<InMemorySaveRepository>();
    GameEngine engine(memoryRepo);

    bool loadResult = engine.loadGame("non_existent_slot");
    EXPECT_FALSE(loadResult);
}

// Test 3: Physical disk test using JsonFileSaveRepository
TEST_F(GamePersistenceTest, SavesAndRestoresToDiskJsonFile) {
    auto diskRepo = std::make_shared<JsonFileSaveRepository>();
    GameEngine engine(diskRepo);
    engine.startNewGame();

    std::string testFilename = "integration_test_save.json";

    Unit* victim = engine.getUnits()[2].get();     // Defeat a player unit so we have a defeated unit to persist
    ASSERT_TRUE(engine.getBoard().moveUnitOnGrid(victim, {7,7}));
    victim->setHealth(1);
    engine.endTurn();
    size_t activeBefore   = engine.getUnits().size();
    size_t defeatedBefore = engine.getDefeatedUnits().size();


    // Save to actual physical file
    EXPECT_TRUE(engine.saveGame(testFilename));

    // Load into a new engine instance from the file
    GameEngine loadedEngine(diskRepo);
    EXPECT_TRUE(loadedEngine.loadGame(testFilename));

    EXPECT_EQ(loadedEngine.getTurnCount(), engine.getTurnCount());
    EXPECT_EQ(loadedEngine.getCurrentTurn(), engine.getCurrentTurn());
    ASSERT_EQ(loadedEngine.getUnits().size(), activeBefore);
    EXPECT_EQ(loadedEngine.getDefeatedUnits().size(), defeatedBefore);

    // Verify first unit attributes persisted accurately (using x and y position fields)
    EXPECT_EQ(loadedEngine.getUnits()[0]->getUnitClass(), engine.getUnits()[0]->getUnitClass());
    EXPECT_EQ(loadedEngine.getUnits()[0]->getHealth(), engine.getUnits()[0]->getHealth());
    EXPECT_EQ(loadedEngine.getUnits()[0]->getPosition().x, engine.getUnits()[0]->getPosition().x);
    EXPECT_EQ(loadedEngine.getUnits()[0]->getPosition().y, engine.getUnits()[0]->getPosition().y);

    // Clean up temporary test file from disk
    std::remove(testFilename.c_str());
}


// Save/Load Outcome Tests
TEST(SaveLoadOutcomeTests, NewGameResetsFinishedMatch) {
    GameEngine game;
    game.startNewGame();

    for (int i = 3; i < 6; i++) {game.getUnits()[i]->setActionState(UnitActionState::DEFEATED);}

    ASSERT_EQ(game.checkMatchOutcome(), MatchState::PLAYER_VICTORY);

    game.startNewGame();

    EXPECT_EQ(game.getMatchState(), MatchState::IN_PROGRESS);

    EXPECT_EQ(game.getCurrentTurn(), Faction::PLAYER);
}
/**
Add proper test after proper integration
TEST(SaveLoadOutcomeTests, LoadFinishedGameRestoresOutcome) {
    auto diskRepo = std::make_shared<JsonFileSaveRepository>();
    GameEngine game(diskRepo);
    game.startNewGame();

    for (int i = 3; i < 6; i++)
    {
        game.getUnits()[i]->setActionState(
            UnitActionState::DEFEATED);
    }

    ASSERT_EQ(
        game.checkMatchOutcome(),
        MatchState::PLAYER_VICTORY);

    ASSERT_TRUE(
        game.saveGame("finished"));
    
    GameEngine loaded(repository);

    ASSERT_TRUE(
        loaded.loadGame("finished"));

    EXPECT_EQ(
        loaded.getMatchState(),
        MatchState::PLAYER_VICTORY);
}
        */