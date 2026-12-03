#include <gtest/gtest.h>
#include <chrono>
#include "../core/GameEngine.h"
#include "../core/AIEngine.h"

// AI Plan Tests
TEST(AIPlanTests, AttackOnlyWhenTargetAlreadyInRange) {
    GameEngine game; game.startNewGame();
    Unit* player = game.getUnits()[0].get();
    Unit* enemy  = game.getUnits()[3].get();

    ASSERT_TRUE(game.getBoard().moveUnitOnGrid(player, {7, 7}));
    enemy->refreshTurn();

    AIEngine ai(AIEngine::NORMAL);
    AITurnPlan plan = ai.planUnitTurn(game, enemy);

    EXPECT_EQ(plan.actor, enemy);
    EXPECT_FALSE(plan.hasMove());
    EXPECT_TRUE(plan.hasAttack());
    EXPECT_EQ(plan.target, player);
    EXPECT_EQ(plan.target->getOwner(), Faction::PLAYER);
}
TEST(AIPlanTests, MoveAndAttackWhenTargetReachable) {
    GameEngine game; game.startNewGame();
    Unit* player = game.getUnits()[0].get();
    Unit* enemy  = game.getUnits()[3].get();

    ASSERT_TRUE(game.getBoard().moveUnitOnGrid(player, {7, 4}));   // 4 tiles away; Swordsman moves 4
    enemy->refreshTurn();

    AIEngine ai(AIEngine::NORMAL);
    AITurnPlan plan = ai.planUnitTurn(game, enemy);

    ASSERT_TRUE(plan.hasMove());
    ASSERT_TRUE(plan.hasAttack());
    EXPECT_EQ(plan.target, player);
    EXPECT_EQ(std::abs(plan.destination.x - 7) + std::abs(plan.destination.y - 4), 1);   // lands adjacent
    
    MoveValidator v;
    EXPECT_TRUE(v.isPathValid(game.getBoard(), enemy, plan.destination));
}
TEST(AIPlanTests, MoveOnlyAdvancesTowardNearestEnemy) {
    GameEngine game; game.startNewGame();
    Unit* enemy = game.getUnits()[3].get();
    enemy->refreshTurn();

    AIEngine ai(AIEngine::NORMAL);
    AITurnPlan plan = ai.planUnitTurn(game, enemy);

    ASSERT_TRUE(plan.hasMove());
    EXPECT_FALSE(plan.hasAttack());

    MoveValidator v;
    EXPECT_TRUE(v.isPathValid(game.getBoard(), enemy, plan.destination));
    EXPECT_LT(std::abs(plan.destination.x - 2) + plan.destination.y, 13); // Nearest player unit is the Axe at (2,0), 13 tiles from (7,8)
}
TEST(AIPlanTests, UnitThatAlreadyMovedCanOnlyAttack) {
    GameEngine game; game.startNewGame();
    Unit* player = game.getUnits()[0].get();
    Unit* enemy  = game.getUnits()[3].get();
    enemy->refreshTurn();
    enemy->markMoved();
    AIEngine ai(AIEngine::NORMAL);

    ASSERT_TRUE(game.getBoard().moveUnitOnGrid(player, {7, 4}));      // reachable only by moving
    EXPECT_TRUE(ai.planUnitTurn(game, enemy).isEmpty());
    ASSERT_TRUE(game.getBoard().moveUnitOnGrid(player, {7, 7}));      // now adjacent

    AITurnPlan plan = ai.planUnitTurn(game, enemy);
    EXPECT_FALSE(plan.hasMove());
    EXPECT_TRUE(plan.hasAttack());
}
TEST(AIPlanTests, UnitThatAlreadyActedHasNoPlan) {
    GameEngine game; game.startNewGame();
    Unit* enemy = game.getUnits()[3].get();   // starts ACTED
    AIEngine ai(AIEngine::NORMAL);

    EXPECT_TRUE(ai.planUnitTurn(game, enemy).isEmpty());
}
TEST(AIPlanTests, EndTurnRunsEveryAIUnitAndDamagesPlayer) {
    GameEngine game; game.startNewGame();
    Unit* player = game.getUnits()[0].get();

    ASSERT_TRUE(game.getBoard().moveUnitOnGrid(player, {7, 7}));
    int before = player->getHealth();

    game.endTurn();   // player -> AI; AI plans and acts
    EXPECT_LT(player->getHealth(), before);

    for (const auto& u : game.getUnits()) {
        if (u->getOwner() == Faction::AI) EXPECT_FALSE(u->canAct());   // each unit finished (or was defeated)
    }
}

// AI Full Turn Tests
TEST(AIFullTurnTests, EndTurnReturnsControlToPlayer) {
    GameEngine game; game.startNewGame();

    game.endTurn();

    EXPECT_EQ(game.getCurrentTurn(), Faction::PLAYER);
    EXPECT_EQ(game.getTurnCount(), 2);
    EXPECT_EQ(game.getMatchState(), MatchState::IN_PROGRESS);
}
TEST(AIFullTurnTests, EveryAIUnitActsAndPlayerIsRefreshed) {
    GameEngine game; game.startNewGame();

    game.endTurn();

    for (const auto& u : game.getUnits()) {
        if (u->getOwner() == Faction::AI) EXPECT_FALSE(u->canAct());
        else EXPECT_TRUE(u->canMove());
    }
}
TEST(AIFullTurnTests, EveryAIUnitAdvances) {
    GameEngine game; game.startNewGame();
    Position before[3] = { game.getUnits()[3]->getPosition(), game.getUnits()[4]->getPosition(), game.getUnits()[5]->getPosition() };

    game.endTurn();

    for (int i = 0; i < 3; i++) {
        Position after = game.getUnits()[3 + i]->getPosition();
        EXPECT_TRUE(after.x != before[i].x || after.y != before[i].y);   // each unit moved
    }
}
TEST(AIFullTurnTests, MultipleUnitsCanAttackInOneTurn) {
    GameEngine game; game.startNewGame();
    Unit* p0 = game.getUnits()[0].get();
    Unit* p1 = game.getUnits()[1].get();

    ASSERT_TRUE(game.getBoard().moveUnitOnGrid(p0, {7, 7}));   // next to AI Swordsman (7,8)
    ASSERT_TRUE(game.getBoard().moveUnitOnGrid(p1, {8, 7}));   // next to AI Knight (8,8)
    
    int h0 = p0->getHealth(), h1 = p1->getHealth();
    game.endTurn();

    EXPECT_LT(p0->getHealth(), h0);
    EXPECT_LT(p1->getHealth(), h1);
}
TEST(AIFullTurnTests, MatchEndsWhenAllPlayerUnitsDefeated) {
    GameEngine game; game.startNewGame();
    for (const auto& u : game.getUnits()) {
        if (u->getOwner() == Faction::PLAYER) u->setActionState(UnitActionState::DEFEATED);
    }

    EXPECT_EQ(game.checkMatchOutcome(), MatchState::AI_VICTORY);
    
    game.endTurn();                                              // locked
    
    EXPECT_EQ(game.getCurrentTurn(), Faction::PLAYER);
    EXPECT_EQ(game.getTurnCount(), 1);
}
TEST(AIFullTurnTests, MatchEndsWhenAllAIUnitsDefeated) {
    GameEngine game; game.startNewGame();
    
    for (const auto& u : game.getUnits()) {
        if (u->getOwner() == Faction::AI) u->setActionState(UnitActionState::DEFEATED);
    }

    EXPECT_EQ(game.checkMatchOutcome(), MatchState::PLAYER_VICTORY);
}
TEST(AIFullTurnTests, AIDefeatingLastPlayerUnitEndsMatchAndStopsAI) {
    GameEngine game; game.startNewGame();
    Unit* last = game.getUnits()[0].get();
    Unit* knight = game.getUnits()[4].get();       // ← capture pointer up front
    game.getUnits()[1]->setActionState(UnitActionState::DEFEATED);
    game.getUnits()[2]->setActionState(UnitActionState::DEFEATED);

    ASSERT_TRUE(game.getBoard().moveUnitOnGrid(last, {7, 7}));

    last->setHealth(1);
    Position knightBefore = knight->getPosition();
    game.endTurn();

    EXPECT_EQ(last->getActionState(), UnitActionState::DEFEATED);
    EXPECT_EQ(game.getMatchState(), MatchState::AI_VICTORY);
    EXPECT_EQ(game.getTurnCount(), 1);

    Position knightAfter = knight->getPosition();   // ← pointer is still valid

    EXPECT_EQ(knightAfter.x, knightBefore.x);
    EXPECT_EQ(knightAfter.y, knightBefore.y);
}
TEST(AIFullTurnTests, EndTurnDoesNothingAfterMatchEnds) {
    GameEngine game;
    game.startNewGame();

    for (int i = 0; i < 3; i++) {game.getUnits()[i]->setActionState(UnitActionState::DEFEATED);}

    ASSERT_EQ(game.checkMatchOutcome(), MatchState::AI_VICTORY);

    Faction turnBefore = game.getCurrentTurn();
    int turnCountBefore = game.getTurnCount();
    game.endTurn();

    EXPECT_EQ(game.getCurrentTurn(), turnBefore);
    EXPECT_EQ(game.getTurnCount(), turnCountBefore);
}
// AI Legality Tests
static int dist(Position a, Position b) { return std::abs(a.x - b.x) + std::abs(a.y - b.y); }
TEST(AILegalityTests, MovesStayWithinMovementRange) {
    GameEngine game; game.startNewGame();

    // Capture the three AI units by pointer before any turns run
    Unit* aiUnits[3] = {
        game.getUnits()[3].get(),
        game.getUnits()[4].get(),
        game.getUnits()[5].get()
    };

    for (int round = 0; round < 5; round++) {
        Position before[3];
        for (int i = 0; i < 3; i++) before[i] = aiUnits[i]->getPosition();

        game.endTurn();

        for (int i = 0; i < 3; i++) {
            // aiUnits[i] may be dead (defeated list) — skip if so
            if (aiUnits[i]->getActionState() == UnitActionState::DEFEATED) continue;

            Position after = aiUnits[i]->getPosition();
            EXPECT_LE(dist(before[i], after), aiUnits[i]->getMaxMovement())
                << "unit " << i << " moved too far in round " << round;
        }
    }
}
TEST(AILegalityTests, NeverMovesOntoAnotherUnit) {
    GameEngine game; game.startNewGame();
    game.getBoard().moveUnitOnGrid(game.getUnits()[3].get(), {5, 5});
    game.getBoard().moveUnitOnGrid(game.getUnits()[4].get(), {5, 6});
    game.getBoard().moveUnitOnGrid(game.getUnits()[5].get(), {6, 5});

    for (int round = 0; round < 3; round++) {
        game.endTurn();

        const auto& units = game.getUnits();
        for (size_t i = 0; i < units.size(); i++) {
            for (size_t j = i + 1; j < units.size(); j++) {
                Position a = units[i]->getPosition(), b = units[j]->getPosition();
                EXPECT_TRUE(a.x != b.x || a.y != b.y)
                    << "round=" << round
                    << " i=" << i << " owner=" << (int)units[i]->getOwner()
                    << " state=" << (int)units[i]->getActionState()
                    << " pos=(" << a.x << "," << a.y << ")"
                    << " | j=" << j << " owner=" << (int)units[j]->getOwner()
                    << " state=" << (int)units[j]->getActionState()
                    << " pos=(" << b.x << "," << b.y << ")";
            }
        }
    }
}
TEST(AILegalityTests, NeverAttacksOutsideRange) {
    GameEngine game; game.startNewGame();
    Unit* player = game.getUnits()[0].get();
    Unit* enemy  = game.getUnits()[3].get();
    AIEngine ai(AIEngine::NORMAL);

    game.getBoard().moveUnitOnGrid(enemy, {5, 5});
    enemy->refreshTurn();
    enemy->markMoved();                                         // can't move, so only an attack is possible

    game.getBoard().moveUnitOnGrid(player, {5, 7});             // distance 2, Swordsman range is 1
    EXPECT_TRUE(ai.planUnitTurn(game, enemy).isEmpty());

    game.getBoard().moveUnitOnGrid(player, {5, 6});             // distance 1
    EXPECT_TRUE(ai.planUnitTurn(game, enemy).hasAttack());
}
TEST(AILegalityTests, DefeatedUnitsAreNeitherMovedNorTargeted) {
    GameEngine game; game.startNewGame();
    AIEngine ai(AIEngine::NORMAL);

    // A defeated AI unit stays put and stays defeated through a full AI turn
    Unit* deadAI = game.getUnits()[3].get();
    Position start = deadAI->getPosition();
    deadAI->setActionState(UnitActionState::DEFEATED);
    game.endTurn();
    
    EXPECT_EQ(deadAI->getActionState(), UnitActionState::DEFEATED);
    EXPECT_EQ(deadAI->getPosition().x, start.x);
    EXPECT_EQ(deadAI->getPosition().y, start.y);


    // A defeated player unit is never a valid target
    Unit* deadPlayer = game.getUnits()[0].get();
    Unit* enemy = game.getUnits()[4].get();
    ASSERT_TRUE(game.getBoard().moveUnitOnGrid(deadPlayer, {enemy->getPosition().x, enemy->getPosition().y - 1}));
    
    deadPlayer->setActionState(UnitActionState::DEFEATED);
    EXPECT_TRUE(ai.getAttackableUnits(game, enemy, enemy->getPosition()).empty());
}

// AI Performance Tests
TEST(AIPerformanceTests, TurnsFinishUnderOneSecond) {
    GameEngine game; game.startNewGame();
    game.getBoard().getTile({5, 5}).setTerrain(TerrainType::MOUNTAIN);
    game.getBoard().getTile({4, 6}).setTerrain(TerrainType::DESERT);
    game.getBoard().getTile({6, 4}).setTerrain(TerrainType::SEA);

    for (int round = 0; round < 10 && game.getMatchState() == MatchState::IN_PROGRESS; round++) {
        auto start = std::chrono::steady_clock::now();
        game.endTurn();
        auto ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count();

        EXPECT_LT(ms, 1000.0);
    }
}