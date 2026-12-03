#include <gtest/gtest.h>
#include "../core/UnitFactory.h"
#include "../core/Unit.h"

TEST(UnitFactoryTests, CreatesUnits) {
    auto unit1 = UnitFactory::createUnit(UnitType::SWORDSMAN, Faction::AI, {0, 0});
    auto unit2 = UnitFactory::createUnit(UnitType::AXE_WARRIOR, Faction::AI, {1, 0});
    auto unit3 = UnitFactory::createUnit(UnitType::HORSE_KNIGHT, Faction::AI, {2, 0});

    EXPECT_NE(unit1, nullptr);
    EXPECT_NE(unit2, nullptr);
    EXPECT_NE(unit3, nullptr);

    EXPECT_EQ(unit1->getUnitClass(), UnitType::SWORDSMAN);
    EXPECT_EQ(unit2->getUnitClass(), UnitType::AXE_WARRIOR);
    EXPECT_EQ(unit3->getUnitClass(), UnitType::HORSE_KNIGHT);
}

TEST(UnitFactoryTests, AssignsToOwnerFaction) {
    auto unit1 = UnitFactory::createUnit(UnitType::SWORDSMAN, Faction::PLAYER, {0, 0});
    auto unit2 = UnitFactory::createUnit(UnitType::AXE_WARRIOR, Faction::AI, {1, 9});

    EXPECT_EQ(unit1->getOwner(), Faction::PLAYER);
    EXPECT_EQ(unit2->getOwner(), Faction::AI);
}

TEST(UnitFactoryTests, AssignsCoordinates) {
    auto unit = UnitFactory::createUnit(UnitType::SWORDSMAN, Faction::PLAYER, {3, 4});

    EXPECT_EQ(unit->getPosition().x, 3);
    EXPECT_EQ(unit->getPosition().y, 4);
}