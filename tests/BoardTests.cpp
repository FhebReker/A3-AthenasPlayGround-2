#include <gtest/gtest.h>
#include "../core/Board.h"

// Board Tests
TEST (BoardTests, StoresBoardDimensions) {
    Board board(10,10);

    EXPECT_EQ(board.getRows(), 10);
    EXPECT_EQ(board.getCols(), 10);
}
TEST (BoardTests, ValidTileAccepted) {
    Board board(10,10);

    EXPECT_TRUE(board.isValidTile({0,0}));
}
TEST (BoardTests, InvalidTilesRejected) {
    Board board(10,10);

    EXPECT_FALSE(board.isValidTile({-1, 0}));
    EXPECT_FALSE(board.isValidTile({11, 0}));
    EXPECT_FALSE(board.isValidTile({0, -1}));
    EXPECT_FALSE(board.isValidTile({0, 11}));
}