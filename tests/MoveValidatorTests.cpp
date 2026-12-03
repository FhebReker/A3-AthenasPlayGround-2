#include <gtest/gtest.h>
#include "../core/MoveValidator.h"
#include "../core/UnitFactory.h"
#include "../core/GameEngine.h"
 
// Helper to place units easily
static Unit* put(Board& b, std::unique_ptr<Unit>& u, UnitType t, Faction f, Position pos) {
    u = UnitFactory::createUnit(t, f, pos);
    b.placeUnit(u.get());
    return u.get();
}
 
TEST(MoveValidatorTests, AcceptsDestinationWithinRange) {
    Board board(10, 10); 
    MoveValidator v; 
    std::unique_ptr<Unit> s;
    Unit* sword = put(board, s, UnitType::SWORDSMAN, Faction::PLAYER, {0, 0});   // max movement 4

    EXPECT_TRUE(v.isPathValid(board, sword, {0, 4}));
    EXPECT_TRUE(v.isPathValid(board, sword, {2, 2}));
}
 
TEST(MoveValidatorTests, RejectsDestinationBeyondRange) {
    Board board(10, 10); 
    MoveValidator v; 
    std::unique_ptr<Unit> s;
    Unit* sword = put(board, s, UnitType::SWORDSMAN, Faction::PLAYER, {0, 0});

    EXPECT_FALSE(v.isPathValid(board, sword, {0, 5}));
    EXPECT_FALSE(v.isPathValid(board, sword, {3, 2}));
}
 
TEST(MoveValidatorTests, RejectsOffBoardAndNullAndSameTile) {
    Board board(10, 10); 
    MoveValidator v; 
    std::unique_ptr<Unit> s;
    Unit* sword = put(board, s, UnitType::SWORDSMAN, Faction::PLAYER, {0, 0});

    EXPECT_FALSE(v.isPathValid(board, sword, {-1, 0}));
    EXPECT_FALSE(v.isPathValid(board, sword, {0, 10}));
    EXPECT_FALSE(v.isPathValid(board, nullptr, {1, 1}));
    EXPECT_FALSE(v.isPathValid(board, sword, {0, 0}));
}
 
TEST(MoveValidatorTests, TerrainCostsReduceRange) {
    Board board(1, 6); 
    MoveValidator v; 
    std::unique_ptr<Unit> s;
    board.getTile({0, 1}).setTerrain(TerrainType::DESERT);                           // cost 2
    Unit* sword = put(board, s, UnitType::SWORDSMAN, Faction::PLAYER, {0, 0});   // 4 points

    EXPECT_TRUE(v.isPathValid(board, sword, {0, 3}));    // 2 + 1 + 1 = 4
    EXPECT_FALSE(v.isPathValid(board, sword, {0, 4}));   // 5 > 4
}
 
TEST(MoveValidatorTests, MountainTooExpensiveForShortRangeUnits) {
    Board board(1, 3); 
    MoveValidator v; 
    std::unique_ptr<Unit> s, h;

    board.getTile({0, 1}).setTerrain(TerrainType::MOUNTAIN);                       // cost 5
    Unit* sword = put(board, s, UnitType::SWORDSMAN, Faction::PLAYER, {0, 0});
    EXPECT_FALSE(v.isPathValid(board, sword, {0, 1}));
    
    Board board2(1, 3); 
    board2.getTile({0, 1}).setTerrain(TerrainType::MOUNTAIN);
    Unit* knight = put(board2, h, UnitType::HORSE_KNIGHT, Faction::PLAYER, {0, 0});   // 8 points
    EXPECT_TRUE(v.isPathValid(board2, knight, {0, 1}));
}
 
TEST(MoveValidatorTests, ImpassableAndSeaBlockThePath) {
    Board board(1, 5); 
    MoveValidator v; 
    std::unique_ptr<Unit> s;
    board.getTile({0, 2}).setTerrain(TerrainType::IMPASSABLE);
    Unit* sword = put(board, s, UnitType::SWORDSMAN, Faction::PLAYER, {0, 0});

    EXPECT_TRUE(v.isPathValid(board, sword, {0, 1}));
    EXPECT_FALSE(v.isPathValid(board, sword, {0, 3}));

    board.getTile({0, 2}).setTerrain(TerrainType::SEA);
    EXPECT_FALSE(v.isPathValid(board, sword, {0, 3}));
}
 
TEST(MoveValidatorTests, DetoursAroundObstaclesWhenRangeAllows) {
    Board board(3, 5); 
    MoveValidator v; 
    std::unique_ptr<Unit> h;

    board.getTile({1, 2}).setTerrain(TerrainType::IMPASSABLE);
    Unit* knight = put(board, h, UnitType::HORSE_KNIGHT, Faction::PLAYER, {1, 0});   // 8 points
    EXPECT_TRUE(v.isPathValid(board, knight, {1, 4}));   // goes around the wall
}
 
TEST(MoveValidatorTests, EnemyBlocksPathButFriendCanBePassedThrough) {
    Board board(1, 5); 
    MoveValidator v; 
    std::unique_ptr<Unit> me, other;
    Unit* sword = put(board, me, UnitType::SWORDSMAN, Faction::PLAYER, {0, 0});
    Unit* enemy = put(board, other, UnitType::AXE_WARRIOR, Faction::AI, {0, 2});

    EXPECT_TRUE(v.isPathValid(board, sword, {0, 1}));    // tile before the enemy
    EXPECT_FALSE(v.isPathValid(board, sword, {0, 3}));   // cannot pass through the enemy
    EXPECT_FALSE(v.isPathValid(board, sword, {0, 2}));   // cannot stop on the enemy
    
    enemy->setOwner(Faction::PLAYER);                  // now a friend
    EXPECT_TRUE(v.isPathValid(board, sword, {0, 3}));    // may walk through a friend
    EXPECT_FALSE(v.isPathValid(board, sword, {0, 2}));   // but not stop on it
}
 
TEST(MoveValidatorTests, UnitThatAlreadyMovedCannotMove) {
    Board board(10, 10); 
    MoveValidator v; 
    std::unique_ptr<Unit> s;

    Unit* sword = put(board, s, UnitType::SWORDSMAN, Faction::PLAYER, {0, 0});
    sword->markMoved();

    EXPECT_FALSE(v.isPathValid(board, sword, {0, 1}));
    EXPECT_TRUE(v.getValidMoves(board, sword).empty());
}
 
TEST(MoveValidatorTests, GetValidMovesMatchesIsPathValid) {
    Board board(6, 6); 
    MoveValidator v; 
    std::unique_ptr<Unit> s;
    Unit* sword = put(board, s, UnitType::SWORDSMAN, Faction::PLAYER, {2, 2});

    auto moves = v.getValidMoves(board, sword);
    int expected = 0;
    for (int r = 0; r < 6; r++) {
        for (int c = 0; c < 6; c++) {
            bool valid = v.isPathValid(board, sword, {r, c});
            if (valid) expected++;
            bool listed = false; 
            
            for (auto& m : moves) {
                if (m.x == r && m.y == c) listed = true;
            }
            EXPECT_EQ(valid, listed);
        }
    }
    EXPECT_EQ((int)moves.size(), expected);
}
 

// ---- GameEngine integration ----
TEST(MoveUnitTests, ValidMoveUpdatesBoardAndUnit) {
    GameEngine game; 
    game.startNewGame();
    Unit* sword = game.getUnits()[0].get();            // player Swordsman at (0,0)

    EXPECT_TRUE(game.moveUnit(sword, {0, 3}));
    EXPECT_EQ(sword->getPosition().x, 0); 
    EXPECT_EQ(sword->getPosition().y, 3);
    
    EXPECT_EQ(game.getBoard().getTile({0, 0}).getOccupant(), nullptr);
    EXPECT_EQ(game.getBoard().getTile({0, 3}).getOccupant(), sword);
    EXPECT_FALSE(sword->canMove());                    // marked as moved
}
 
TEST(MoveUnitTests, InvalidMoveChangesNothing) {
    GameEngine game; game.startNewGame();
    Unit* sword = game.getUnits()[0].get();

    EXPECT_FALSE(game.moveUnit(sword, {9, 9}));          // far out of range
    EXPECT_EQ(sword->getPosition().x, 0); 
    EXPECT_EQ(sword->getPosition().y, 0);
    
    EXPECT_EQ(game.getBoard().getTile({0, 0}).getOccupant(), sword);
    EXPECT_TRUE(sword->canMove());                     // no turn action consumed
}
 
TEST(MoveUnitTests, CannotMoveEnemyUnitOrMoveTwice) {
    GameEngine game; game.startNewGame();
    Unit* enemy = game.getUnits()[3].get();            // AI Swordsman
    EXPECT_FALSE(game.moveUnit(enemy, {7, 6}));          // not the AI's turn

    Unit* sword = game.getUnits()[0].get();
    EXPECT_TRUE(game.moveUnit(sword, {0, 1}));
    EXPECT_FALSE(game.moveUnit(sword, {0, 2}));          // already moved this turn
}
 
TEST(MoveUnitTests, CannotMoveOntoFriendlyUnit) {
    GameEngine game; game.startNewGame();
    Unit* sword = game.getUnits()[0].get();            // (0,0); friendly HorseKnight is at (1,0)
    
    EXPECT_FALSE(game.moveUnit(sword, {1, 0}));
    EXPECT_TRUE(sword->canMove());
}