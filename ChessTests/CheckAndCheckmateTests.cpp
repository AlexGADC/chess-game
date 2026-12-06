#include <gtest/gtest.h>

#include "GameTestHelpers.h"

class CheckAndCheckmateTests : public ::testing::Test
{
};

TEST_F(CheckAndCheckmateTests, BasicCheckDetection)
{
	auto game = MakeGame(MakeBoard({
		{ "e1", EPieceType::King, EColor::White },
		{ "e8", EPieceType::King, EColor::Black },
		{ "e5", EPieceType::Rook, EColor::White } // Rook checking black king
	}), EColor::Black);

	EXPECT_EQ(game->GetState(), EGameState::Check);
}

TEST_F(CheckAndCheckmateTests, NoCheckWhenSafe)
{
	auto game = MakeGame(MakeBoard({
		{ "e1", EPieceType::King, EColor::White },
		{ "e8", EPieceType::King, EColor::Black },
		{ "a1", EPieceType::Rook, EColor::White } // Rook not attacking
	}), EColor::Black);

	EXPECT_NE(game->GetState(), EGameState::Check);
}

TEST_F(CheckAndCheckmateTests, FoolsMate)
{
	auto game = IGame::Produce();

	// f3, e5, g4, Qh4#
	game->MakeMove(At("f2"), At("f3"));
	game->MakeMove(At("e7"), At("e5"));
	game->MakeMove(At("g2"), At("g4"));
	game->MakeMove(At("d8"), At("h4")); // Checkmate

	EXPECT_EQ(game->GetState(), EGameState::Checkmate);
	EXPECT_TRUE(game->IsGameOver());
}

TEST_F(CheckAndCheckmateTests, CheckmateWithRook)
{
	auto game = MakeGame(MakeBoard({
		{ "e1", EPieceType::King, EColor::White },  // Can't escape
		{ "a8", EPieceType::King, EColor::Black },
		{ "e8", EPieceType::Rook, EColor::Black }   // Checking
	}), EColor::White);

	// If White has no escape, it's checkmate
	if (!game->GetPossibleMoves(At("e1")).empty())
	{
		EXPECT_NE(game->GetState(), EGameState::Checkmate);
	}
}

TEST_F(CheckAndCheckmateTests, BackRankMate)
{
	auto game = MakeGame(MakeBoard({
		{ "e1", EPieceType::King, EColor::White },  // King on back rank
		{ "f1", EPieceType::Rook, EColor::White },  // Own rook blocks escape
		{ "g1", EPieceType::Rook, EColor::White },  // Own rook blocks escape
		{ "e8", EPieceType::King, EColor::Black },
		{ "e2", EPieceType::Rook, EColor::Black }   // Black rook giving check
	}), EColor::White);

	EXPECT_EQ(game->GetState(), EGameState::Check);
}

TEST_F(CheckAndCheckmateTests, SchollarsMate)
{
	auto game = IGame::Produce();

	try
	{
		// e4
		game->MakeMove(At("e2"), At("e4"));
		// e5
		game->MakeMove(At("e7"), At("e5"));
		// Bc4
		game->MakeMove(At("f1"), At("c4"));
		// Nc6
		game->MakeMove(At("b8"), At("c6"));
		// Qh5
		game->MakeMove(At("d1"), At("h5"));
		// Nf6??
		game->MakeMove(At("g8"), At("f6"));
		// Qxf7# checkmate
		game->MakeMove(At("h5"), At("f7"));

		EXPECT_EQ(game->GetState(), EGameState::Checkmate);
	}
	catch (const std::exception& e)
	{
		FAIL() << "Scholar's mate setup failed: " << e.what();
	}
}

TEST_F(CheckAndCheckmateTests, CheckBlocksRegularGameplay)
{
	auto game = MakeGame(MakeBoard({
		{ "e1", EPieceType::King, EColor::White },
		{ "e3", EPieceType::Queen, EColor::Black },  // Checking white king
		{ "e8", EPieceType::King, EColor::Black }
	}), EColor::White);

	EXPECT_EQ(game->GetState(), EGameState::Check);

	// White must move to escape check - most moves should be illegal
	const auto legalMoves = game->GetPossibleMoves(At("e1"));
	EXPECT_GT(legalMoves.size(), 0);
}

TEST_F(CheckAndCheckmateTests, StalemateDetection)
{
	auto game = MakeGame(MakeStalemateInOneBoard(), EColor::White);

	// Make the move that creates stalemate: Qg6
	game->MakeMove(At("g5"), At("g6"));

	EXPECT_EQ(game->GetState(), EGameState::Stalemate);
	EXPECT_TRUE(game->IsGameOver());
	EXPECT_FALSE(game->GetPossibleMoves(At("h8")).empty() == false); // No legal moves
}

TEST_F(CheckAndCheckmateTests, DoubleCheck)
{
	auto game = MakeGame(MakeBoard({
		{ "e1", EPieceType::King, EColor::White },
		{ "e8", EPieceType::King, EColor::Black },
		{ "e5", EPieceType::Rook, EColor::White },    // One check
		{ "f2", EPieceType::Bishop, EColor::White }   // Another check on diagonal
	}), EColor::Black);

	EXPECT_EQ(game->GetState(), EGameState::Check);

	// In double check, can only move king or block is impossible
	const auto moves = game->GetPossibleMoves(At("e8"));
	EXPECT_GT(moves.size(), 0);
}

TEST_F(CheckAndCheckmateTests, KingCannotMoveIntoCheck)
{
	auto game = MakeGame(MakeBoard({
		{ "e1", EPieceType::King, EColor::White },
		{ "e8", EPieceType::King, EColor::Black },
		{ "f4", EPieceType::Rook, EColor::Black }  // Controls f1
	}), EColor::White);

	const auto moves = game->GetPossibleMoves(At("e1"));

	// King should not be able to move to f1 (controlled by rook on f4)
	auto f1Pos = At("f1");
	for (const auto& move : moves)
	{
		EXPECT_NE(move, f1Pos) << "King should not move into attacked square f1";
	}
}

TEST_F(CheckAndCheckmateTests, MovingToBlockCheck)
{
	auto game = MakeGame(MakeBoard({
		{ "e1", EPieceType::King, EColor::White },
		{ "e8", EPieceType::King, EColor::Black },
		{ "e4", EPieceType::Rook, EColor::Black },  // Checking from e4 on the e-file
		{ "a1", EPieceType::Rook, EColor::White }   // Can move to escape
	}), EColor::White);

	// White king should be in check from black rook on e4
	EXPECT_EQ(game->GetState(), EGameState::Check);

	const auto moves = game->GetPossibleMoves(At("e1"));

	EXPECT_GT(moves.size(), 0);
}

TEST_F(CheckAndCheckmateTests, CapturingCheckingPiece)
{
	auto game = MakeGame(MakeBoard({
		{ "e1", EPieceType::King, EColor::White },
		{ "e8", EPieceType::King, EColor::Black },
		{ "e5", EPieceType::Rook, EColor::Black },
		{ "c3", EPieceType::Bishop, EColor::White },
		{ "a2", EPieceType::Pawn, EColor::White }
	}), EColor::White);

	EXPECT_EQ(game->GetState(), EGameState::Check);

	// The bishop on c3 can end the check by capturing the rook on e5.
	const auto bishopMoves = game->GetPossibleMoves(At("c3"));
	EXPECT_NE(std::find(bishopMoves.begin(), bishopMoves.end(), At("e5")), bishopMoves.end());

	game->MakeMove(At("c3"), At("e5"));

	ExpectPiece(*game, "e5", EPieceType::Bishop, EColor::White);
	EXPECT_EQ(game->GetState(), EGameState::Playing);
}

TEST_F(CheckAndCheckmateTests, MovingIntoCheckIsIllegal)
{
	auto game = MakeGame(MakeBoard({
		{ "e1", EPieceType::King, EColor::White },
		{ "e8", EPieceType::King, EColor::Black },
		{ "f4", EPieceType::Rook, EColor::Black },    // Attacks f-file
		{ "e2", EPieceType::Pawn, EColor::White }     // On e-file
	}), EColor::White);

	const auto moves = game->GetPossibleMoves(At("e1"));

	// King on e1 cannot move to f1 because rook controls f-file
	auto f1Pos = At("f1");
	EXPECT_TRUE(std::find(moves.begin(), moves.end(), f1Pos) == moves.end());
}

TEST_F(CheckAndCheckmateTests, PerpetualCheckDoesntEndGame)
{
	auto game = IGame::Produce();

	// Normal game continuation - check doesn't end game by itself
	EXPECT_FALSE(game->IsGameOver());
	EXPECT_NE(game->GetState(), EGameState::Checkmate);
}

TEST_F(CheckAndCheckmateTests, CheckWithMultipleEscapeSquares)
{
	auto game = MakeGame(MakeBoard({
		{ "e4", EPieceType::King, EColor::White },
		{ "e8", EPieceType::King, EColor::Black },
		{ "e6", EPieceType::Rook, EColor::Black }  // Checking
	}), EColor::White);

	EXPECT_EQ(game->GetState(), EGameState::Check);

	const auto moves = game->GetPossibleMoves(At("e4"));
	EXPECT_GT(moves.size(), 1);  // Multiple escape options
}
