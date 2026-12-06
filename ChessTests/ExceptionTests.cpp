#include <gtest/gtest.h>

#include "GameTestHelpers.h"

class ExceptionTests : public ::testing::Test
{
};

TEST_F(ExceptionTests, OutOfBoundsThrowsException)
{
	auto game = IGame::Produce();

	Position outOfBounds{ -1, 0 };
	ASSERT_ANY_THROW(game->MakeMove(outOfBounds, At("e4")));

	Position outOfBounds2{ 0, 8 };
	ASSERT_ANY_THROW(game->MakeMove(At("e2"), outOfBounds2));

	Position outOfBounds3{ 8, 0 };
	ASSERT_ANY_THROW(game->MakeMove(outOfBounds3, At("e4")));

	Position outOfBounds4{ 0, -1 };
	ASSERT_ANY_THROW(game->MakeMove(At("e2"), outOfBounds4));
}

TEST_F(ExceptionTests, MovingFromEmptySquareThrowsException)
{
	auto game = IGame::Produce();

	ASSERT_ANY_THROW(game->MakeMove(At("e5"), At("e6")));
}

TEST_F(ExceptionTests, CapturingOwnPieceThrowsException)
{
	auto game = IGame::Produce();

	game->MakeMove(At("e2"), At("e4"));
	game->MakeMove(At("e7"), At("e5"));

	// Try to capture own pawn (illegal)
	ASSERT_ANY_THROW(game->MakeMove(At("d1"), At("d2")));
}

TEST_F(ExceptionTests, IllegalPieceMoveThrowsException)
{
	auto game = IGame::Produce();

	// Pawn cannot move diagonally without capturing
	ASSERT_ANY_THROW(game->MakeMove(At("e2"), At("f3")));

	auto game2 = IGame::Produce();
	// Rook on starting position cannot move at all (blocked by pawns)
	ASSERT_ANY_THROW(game2->MakeMove(At("a1"), At("a3")));
}

TEST_F(ExceptionTests, MovingOpponentsPieceThrowsException)
{
	auto game = IGame::Produce();

	// White to move, but try to move black piece
	ASSERT_ANY_THROW(game->MakeMove(At("e7"), At("e5")));
}

TEST_F(ExceptionTests, PromotionWithoutRequirementThrowsException)
{
	auto game = IGame::Produce();

	ASSERT_ANY_THROW(game->PromotePawn(EPieceType::Queen));
}

TEST_F(ExceptionTests, PromotionToKingThrowsException)
{
	auto game = MakeGame(MakePromotionBoard(), EColor::White);

	game->MakeMove(At("a7"), At("a8"));

	EXPECT_EQ(game->GetState(), EGameState::WaitingForPromotion);

	ASSERT_ANY_THROW(game->PromotePawn(EPieceType::King));
}

TEST_F(ExceptionTests, PromotionToPawnThrowsException)
{
	auto game = MakeGame(MakePromotionBoard(), EColor::White);

	game->MakeMove(At("a7"), At("a8"));

	EXPECT_EQ(game->GetState(), EGameState::WaitingForPromotion);

	ASSERT_ANY_THROW(game->PromotePawn(EPieceType::Pawn));
}

TEST_F(ExceptionTests, MoveDuringGameOverThrowsException)
{
	auto game = MakeGame(MakeStalemateInOneBoard(), EColor::White);

	// Create stalemate
	game->MakeMove(At("g5"), At("g6"));

	EXPECT_TRUE(game->IsGameOver());

	ASSERT_ANY_THROW(game->MakeMove(At("e1"), At("d1")));
}

TEST_F(ExceptionTests, NullMoveThrowsException)
{
	auto game = IGame::Produce();

	auto fromPos = At("e2");
	ASSERT_ANY_THROW(game->MakeMove(fromPos, fromPos));
}

TEST_F(ExceptionTests, GetPieceInfoWithInvalidPosition)
{
	auto game = IGame::Produce();

	Position outOfBounds{ -1, 0 };
	ASSERT_ANY_THROW(game->GetPieceInfo(outOfBounds));
}

TEST_F(ExceptionTests, GetPossibleMovesFromEmptySquare)
{
	auto game = IGame::Produce();

	// e5 is empty at game start
	const auto moves = game->GetPossibleMoves(At("e5"));
	EXPECT_EQ(moves.size(), 0);
}

TEST_F(ExceptionTests, CastlingAfterKingMovesIllegal)
{
	auto game = MakeGame(MakeBoard({
		{ "e1", EPieceType::King, EColor::White },
		{ "a1", EPieceType::Rook, EColor::White },
		{ "h1", EPieceType::Rook, EColor::White },
		{ "e8", EPieceType::King, EColor::Black }
	}), EColor::White);

	// Move king away then back
	game->MakeMove(At("e1"), At("e2"));
	game->MakeMove(At("e8"), At("e7"));
	game->MakeMove(At("e2"), At("e1"));
	game->MakeMove(At("e7"), At("e8"));

	// Now castling should be illegal because king has moved
	const auto castlingMoves = game->GetPossibleMoves(At("e1"));

	EXPECT_TRUE(std::find(castlingMoves.begin(), castlingMoves.end(), At("c1")) == castlingMoves.end());
	EXPECT_TRUE(std::find(castlingMoves.begin(), castlingMoves.end(), At("g1")) == castlingMoves.end());
}

TEST_F(ExceptionTests, CastlingAfterRookMovesIllegal)
{
	auto game = MakeGame(MakeBoard({
		{ "e1", EPieceType::King, EColor::White },
		{ "a1", EPieceType::Rook, EColor::White },
		{ "h1", EPieceType::Rook, EColor::White },
		{ "e8", EPieceType::King, EColor::Black },
		{ "a8", EPieceType::Rook, EColor::Black }
	}), EColor::White);

	// Move kingside rook
	game->MakeMove(At("h1"), At("h3"));
	game->MakeMove(At("e8"), At("d7"));
	game->MakeMove(At("h3"), At("h1"));
	game->MakeMove(At("d7"), At("e8"));

	// Now kingside castling should be illegal
	const auto castlingMoves = game->GetPossibleMoves(At("e1"));

	EXPECT_TRUE(std::find(castlingMoves.begin(), castlingMoves.end(), At("g1")) == castlingMoves.end());
}

TEST_F(ExceptionTests, ProducedPieceHasCorrectType)
{
	for (int type = static_cast<int>(EPieceType::King);
		 type <= static_cast<int>(EPieceType::Pawn);
		 ++type)
	{
		const auto piece = Piece::Produce(static_cast<EPieceType>(type), EColor::White);
		EXPECT_EQ(piece->GetType(), static_cast<EPieceType>(type));
	}
}

TEST_F(ExceptionTests, IllegalMoveDoesntCorruptGameState)
{
	auto game = IGame::Produce();

	ASSERT_ANY_THROW(game->MakeMove(At("e5"), At("e6")));

	// Game should still be playable
	EXPECT_NO_THROW(game->MakeMove(At("e2"), At("e4")));
	EXPECT_EQ(game->GetCurrentPlayer(), EColor::Black);
}

TEST_F(ExceptionTests, PromotionThrowsIfGameOver)
{
	auto game = MakeGame(MakeStalemateInOneBoard(), EColor::White);
	game->MakeMove(At("g5"), At("g6"));

	// Game is over (stalemate), promotion should fail
	ASSERT_ANY_THROW(game->PromotePawn(EPieceType::Queen));
}

TEST_F(ExceptionTests, PromotionDuringPlayingStateThrowsException)
{
	auto game = IGame::Produce();

	EXPECT_EQ(game->GetState(), EGameState::Playing);

	ASSERT_ANY_THROW(game->PromotePawn(EPieceType::Queen));
}
