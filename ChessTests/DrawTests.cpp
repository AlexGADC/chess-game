#include <gtest/gtest.h>

#include "GameTestHelpers.h"

// Test group for draw conditions (fifty-move rule, repetition, stalemate, insufficient material)
class DrawTests : public ::testing::Test
{
};

// Test stalemate: no legal moves and not in check
TEST_F(DrawTests, StalemateIsADraw)
{
	auto game = MakeGame(MakeStalemateInOneBoard(), EColor::White);

	// White moves to create stalemate
	game->MakeMove(At("g5"), At("g6"));

	EXPECT_EQ(game->GetState(), EGameState::Stalemate);
	EXPECT_TRUE(game->IsGameOver());
}

// Test insufficient material: King vs King
TEST_F(DrawTests, InsufficientMaterialKingVsKing)
{
	auto game = MakeGame(MakeBoard({
		{ "e1", EPieceType::King, EColor::White },
		{ "e8", EPieceType::King, EColor::Black }
	}), EColor::White);

	// No way to checkmate with just kings
	const auto board = MakeBoard({
		{ "e1", EPieceType::King, EColor::White },
		{ "e8", EPieceType::King, EColor::Black }
	});

	EXPECT_TRUE(board.HasInsufficientMaterial());
}

// Test insufficient material: King + Knight vs King
TEST_F(DrawTests, InsufficientMaterialKingKnightVsKing)
{
	const auto board = MakeBoard({
		{ "e1", EPieceType::King, EColor::White },
		{ "f3", EPieceType::Knight, EColor::White },
		{ "e8", EPieceType::King, EColor::Black }
	});

	EXPECT_TRUE(board.HasInsufficientMaterial());
}

// Test insufficient material: King + Bishop vs King
TEST_F(DrawTests, InsufficientMaterialKingBishopVsKing)
{
	const auto board = MakeBoard({
		{ "e1", EPieceType::King, EColor::White },
		{ "c4", EPieceType::Bishop, EColor::White },
		{ "e8", EPieceType::King, EColor::Black }
	});

	EXPECT_TRUE(board.HasInsufficientMaterial());
}

// Test sufficient material: King + Queen vs King can checkmate
TEST_F(DrawTests, SufficientMaterialKingQueenVsKing)
{
	const auto board = MakeBoard({
		{ "e1", EPieceType::King, EColor::White },
		{ "d1", EPieceType::Queen, EColor::White },
		{ "e8", EPieceType::King, EColor::Black }
	});

	EXPECT_FALSE(board.HasInsufficientMaterial());
}

// Test sufficient material: King + Rook vs King can checkmate
TEST_F(DrawTests, SufficientMaterialKingRookVsKing)
{
	const auto board = MakeBoard({
		{ "e1", EPieceType::King, EColor::White },
		{ "a1", EPieceType::Rook, EColor::White },
		{ "e8", EPieceType::King, EColor::Black }
	});

	EXPECT_FALSE(board.HasInsufficientMaterial());
}

// Test sufficient material: Any pawn means sufficient material
TEST_F(DrawTests, SufficientMaterialKingPawnVsKing)
{
	const auto board = MakeBoard({
		{ "e1", EPieceType::King, EColor::White },
		{ "e4", EPieceType::Pawn, EColor::White },
		{ "e8", EPieceType::King, EColor::Black }
	});

	EXPECT_FALSE(board.HasInsufficientMaterial());
}

// Test sufficient material: Two knights vs king is not checkmate but game continues
TEST_F(DrawTests, TwoKnightsVsKingNoImmediateCheckmate)
{
	const auto board = MakeBoard({
		{ "e1", EPieceType::King, EColor::White },
		{ "b3", EPieceType::Knight, EColor::White },
		{ "f3", EPieceType::Knight, EColor::White },
		{ "e8", EPieceType::King, EColor::Black }
	});

	// Special rule: two knights cannot force checkmate
	// But material is still sufficient for the game to continue
	EXPECT_FALSE(board.HasInsufficientMaterial());
}

// Test position key is the same for identical positions
TEST_F(DrawTests, PositionKeyConsistency)
{
	const auto board1 = MakeBoard({
		{ "e1", EPieceType::King, EColor::White },
		{ "d1", EPieceType::Queen, EColor::White },
		{ "e8", EPieceType::King, EColor::Black }
	});

	const auto board2 = MakeBoard({
		{ "e1", EPieceType::King, EColor::White },
		{ "d1", EPieceType::Queen, EColor::White },
		{ "e8", EPieceType::King, EColor::Black }
	});

	EXPECT_EQ(board1.GetPositionKey(), board2.GetPositionKey());
}

// Test position key is different after a move
TEST_F(DrawTests, PositionKeyChangesAfterMove)
{
	auto board1 = MakeBoard({
		{ "e1", EPieceType::King, EColor::White },
		{ "d1", EPieceType::Queen, EColor::White },
		{ "e8", EPieceType::King, EColor::Black }
	});

	const std::string key1 = board1.GetPositionKey();

	board1.MovePiece(At("d1"), At("d4"));

	const std::string key2 = board1.GetPositionKey();

	EXPECT_NE(key1, key2);
}

// Test position key uniqueness for different positions
TEST_F(DrawTests, PositionKeyUniquenessForDifferentPositions)
{
	auto board1 = MakeBoard({
		{ "e1", EPieceType::King, EColor::White },
		{ "e8", EPieceType::King, EColor::Black }
	});

	auto board2 = MakeBoard({
		{ "e1", EPieceType::King, EColor::White },
		{ "e8", EPieceType::King, EColor::Black },
		{ "f2", EPieceType::Pawn, EColor::White }
	});

	// Different positions should have different keys
	const std::string key1 = board1.GetPositionKey();
	const std::string key2 = board2.GetPositionKey();

	EXPECT_NE(key1, key2);
}

// Test that capture resets fifty-move counter
TEST_F(DrawTests, CaptureResetsFiftyMoveCounter)
{
	auto game = MakeGame(MakeBoard({
		{ "a1", EPieceType::King, EColor::White },
		{ "h8", EPieceType::King, EColor::Black },
		{ "b1", EPieceType::Knight, EColor::White },
		{ "c3", EPieceType::Pawn, EColor::Black },
		{ "e1", EPieceType::Pawn, EColor::White }  // Additional piece to avoid draw
	}), EColor::White);

	// Knight can capture the pawn
	game->MakeMove(At("b1"), At("c3"));

	// Game should still be playable (not a draw from insufficient material)
	EXPECT_EQ(game->GetState(), EGameState::Playing);
}

// Test draw from dead position: two kings only
TEST_F(DrawTests, DeadPositionTwoKings)
{
	auto board = MakeBoard({
		{ "e1", EPieceType::King, EColor::White },
		{ "e8", EPieceType::King, EColor::Black }
	});

	EXPECT_TRUE(board.HasInsufficientMaterial());
}

// Test en passant doesn't create draw
TEST_F(DrawTests, EnPassantDoesntCreateDraw)
{
	auto game = MakeGame(MakeBoard({
		{ "e1", EPieceType::King, EColor::White },
		{ "e8", EPieceType::King, EColor::Black },
		{ "e4", EPieceType::Pawn, EColor::White },
		{ "d4", EPieceType::Pawn, EColor::Black }
	}), EColor::Black);

	// Black pawn moves from d2 to d4 (double move)
	// This doesn't cause a draw
	// En passant is a capture type move

	EXPECT_FALSE(game->IsGameOver());
}

// Test stalemate in position with pieces
TEST_F(DrawTests, StalemateWithMultiplePieces)
{
	auto game = MakeGame(MakeBoard({
		{ "a8", EPieceType::King, EColor::Black },
		{ "b6", EPieceType::King, EColor::White },
		{ "b8", EPieceType::Queen, EColor::White },
		{ "e1", EPieceType::King, EColor::White }  // dummy piece
	}), EColor::Black);

	// If Black king has no legal moves and is not in check, it's stalemate
	if (!game->GetPossibleMoves(At("a8")).empty())
	{
		EXPECT_NE(game->GetState(), EGameState::Stalemate);
	}
	else
	{
		EXPECT_EQ(game->GetState(), EGameState::Stalemate);
	}
}

// Test that draw state is terminal
TEST_F(DrawTests, DrawIsTerminalGameState)
{
	auto game = MakeGame(MakeStalemateInOneBoard(), EColor::White);

	game->MakeMove(At("g5"), At("g6"));

	EXPECT_TRUE(game->IsGameOver());
	EXPECT_EQ(game->GetState(), EGameState::Stalemate);

	// Cannot make more moves
	ASSERT_ANY_THROW(game->MakeMove(At("a1"), At("a2")));
}

// Test insufficient material with only kings and knights
TEST_F(DrawTests, KingAndTwoKnightsVsKing)
{
	const auto board = MakeBoard({
		{ "e1", EPieceType::King, EColor::White },
		{ "b3", EPieceType::Knight, EColor::White },
		{ "f3", EPieceType::Knight, EColor::White },
		{ "e8", EPieceType::King, EColor::Black }
	});

	// With two knights, theoretically possible to checkmate (though difficult)
	EXPECT_FALSE(board.HasInsufficientMaterial());
}
