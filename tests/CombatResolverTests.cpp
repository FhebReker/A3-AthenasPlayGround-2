#include <gtest/gtest.h>
#include "../core/CombatResolver.h"
#include "../core/UnitFactory.h"
#include "../core/Board.h"
#include "../core/Tile.h"

// Helper to place units easily using the Position struct
static Unit* put(Board& b, std::unique_ptr<Unit>& u, UnitType t, Faction f, int x, int y) {
    u = UnitFactory::createUnit(t, f, {x, y});
    b.placeUnit(u.get());
    return u.get();
}

TEST(CombatResolverTests, CalculateDamageBasic) {
    CombatResolver resolver;
    std::unique_ptr<Unit> s1, s2;
    Board board(5, 5);
    
    // Swordsman attack (10) vs Swordsman defense (5) -> Expected damage: 5
    Unit* attacker = put(board, s1, UnitType::SWORDSMAN, Faction::PLAYER, 0, 0);
    Unit* defender = put(board, s2, UnitType::SWORDSMAN, Faction::AI, 0, 1);

    Tile* defTile = &board.getTile({0, 1});
    CombatResult result = resolver.calculateDamage(attacker, defender, defTile);

    EXPECT_EQ(result.damageDealt, 5);
    EXPECT_FALSE(result.defenderDefeated);
}

TEST(CombatResolverTests, TerrainDefenseBonusReducesDamage) {
    CombatResolver resolver;
    std::unique_ptr<Unit> s1, s2;
    Board board(5, 5);
    
    Unit* attacker = put(board, s1, UnitType::SWORDSMAN, Faction::PLAYER, 0, 0);
    Unit* defender = put(board, s2, UnitType::SWORDSMAN, Faction::AI, 0, 1);

    // Place defender on a Mountain tile (+2 defense bonus)[cite: 34]
    Tile& defTile = board.getTile({0, 1});
    defTile.setTerrain(TerrainType::MOUNTAIN);

    // Total Defense = 5 (base) + 2 (mountain) = 7 -> Damage = 10 - 7 = 3
    CombatResult result = resolver.calculateDamage(attacker, defender, &defTile);

    EXPECT_EQ(result.damageDealt, 3);
}

TEST(CombatResolverTests, AttackWithinRangeSucceeds) {
    CombatResolver resolver;
    std::unique_ptr<Unit> s1, s2;
    Board board(5, 5);

    Unit* attacker = put(board, s1, UnitType::SWORDSMAN, Faction::PLAYER, 0, 0);
    Unit* defender = put(board, s2, UnitType::SWORDSMAN, Faction::AI, 0, 1); // Distance = 1

    int initialHealth = defender->getHealth();
    bool success = resolver.executeAttack(attacker, defender, board);

    EXPECT_TRUE(success);
    EXPECT_EQ(defender->getHealth(), initialHealth - 5);
    EXPECT_FALSE(attacker->canMove()); 
}

TEST(CombatResolverTests, AttackOutsideRangeIsRejected) {
    CombatResolver resolver;
    std::unique_ptr<Unit> s1, s2;
    Board board(5, 5);

    Unit* attacker = put(board, s1, UnitType::SWORDSMAN, Faction::PLAYER, 0, 0);
    Unit* defender = put(board, s2, UnitType::SWORDSMAN, Faction::AI, 0, 2); // Distance = 2 (Out of range 1)[cite: 29]

    int initialHealth = defender->getHealth();
    bool success = resolver.executeAttack(attacker, defender, board);

    EXPECT_FALSE(success); // FS3 validation[cite: 29]
    EXPECT_EQ(defender->getHealth(), initialHealth); // Health should remain unchanged
}

TEST(CombatResolverTests, CounterattackHappensWhenDefenderSurvivesInRange) {
    CombatResolver resolver;
    std::unique_ptr<Unit> s1, s2;
    Board board(5, 5);

    Unit* attacker = put(board, s1, UnitType::SWORDSMAN, Faction::PLAYER, 0, 0);
    Unit* defender = put(board, s2, UnitType::SWORDSMAN, Faction::AI, 0, 1);

    int attackerInitialHealth = attacker->getHealth();
    int defenderInitialHealth = defender->getHealth();

    bool success = resolver.executeAttack(attacker, defender, board);

    EXPECT_TRUE(success);
    EXPECT_LT(defender->getHealth(), defenderInitialHealth);
    
    // Since the defender survived and the attacker is within range 1, a counterattack triggers
    EXPECT_EQ(attacker->getHealth(), attackerInitialHealth - 5);
}

TEST(CombatResolverTests, BoostedStatusIncreasesDamage) {
    CombatResolver resolver;
    std::unique_ptr<Unit> s1, s2;
    Board board(5, 5);

    Unit* attacker = put(board, s1, UnitType::SWORDSMAN, Faction::PLAYER, 0, 0); // Attack = 10
    Unit* defender = put(board, s2, UnitType::SWORDSMAN, Faction::AI, 0, 1);     // Defense = 5

    // Apply BOOSTED status to attacker (+3 attack)
    attacker->applyStatus(StatusEffect::BOOSTED);

    // Expected damage = (10 + 3) - 5 = 8
    Tile* defTile = &board.getTile({0, 1});
    CombatResult result = resolver.calculateDamage(attacker, defender, defTile);

    EXPECT_EQ(result.damageDealt, 8);
}

TEST(CombatResolverTests, StunnedDefenderCannotCounterattack) {
    CombatResolver resolver;
    std::unique_ptr<Unit> s1, s2;
    Board board(5, 5);

    Unit* attacker = put(board, s1, UnitType::SWORDSMAN, Faction::PLAYER, 0, 0);
    Unit* defender = put(board, s2, UnitType::SWORDSMAN, Faction::AI, 0, 1);

    int attackerInitialHealth = attacker->getHealth();
    
    // Apply STUNNED status to defender so they cannot counterattack
    defender->applyStatus(StatusEffect::STUNNED);

    bool success = resolver.executeAttack(attacker, defender, board);

    EXPECT_TRUE(success);
    // Attacker health should remain unchanged because the defender was stunned and couldn't counterattack
    EXPECT_EQ(attacker->getHealth(), attackerInitialHealth);
}

TEST(CombatResolverTests, DefeatedDefenderDoesNotCounterattack) {
    CombatResolver resolver;
    std::unique_ptr<Unit> s1, s2;
    Board board(5, 5);

    Unit* attacker = put(board, s1, UnitType::SWORDSMAN, Faction::PLAYER, 0, 0);
    Unit* defender = put(board, s2, UnitType::SWORDSMAN, Faction::AI, 0, 1);
    defender->setHealth(1);
    int attackerHealth = attacker->getHealth();

    EXPECT_TRUE(resolver.executeAttack(attacker, defender, board));
    EXPECT_EQ(defender->getActionState(), UnitActionState::DEFEATED);
    EXPECT_EQ(attacker->getHealth(), attackerHealth);
    EXPECT_EQ(board.getTile({0, 1}).getOccupant(), nullptr);
}