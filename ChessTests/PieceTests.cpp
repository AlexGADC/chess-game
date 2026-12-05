#include <gtest/gtest.h>

#include "Piece.h"
#include "Board.h"
#include "TestHelpers.h"

// Test group for Piece movement
class PieceTests : public ::testing::Test
{
public:
	Board m_board;

	void SetUp() override
	{
		m_board.Clear();
	}
};

// Test that pieces can be produced
TEST_F(PieceTests, PiecesCanBeProduced)
{
	const auto pawn = Piece::Produce(EPieceType::Pawn, EColor::White);
	ASSERT_NE(pawn, nullptr);
	EXPECT_EQ(pawn->GetType(), EPieceType::Pawn);
	EXPECT_EQ(pawn->GetColor(), EColor::White);

	const auto king = Piece::Produce(EPieceType::King, EColor::Black);
	ASSERT_NE(king, nullptr);
	EXPECT_EQ(king->GetType(), EPieceType::King);
	EXPECT_EQ(king->GetColor(), EColor::Black);
}

// Test pawn movement
TEST_F(PieceTests, PawnMovement)
{
	const auto pawn = Piece::Produce(EPieceType::Pawn, EColor::White);
	m_board.PlacePiece(At("e2"), pawn);

	const PositionList moves = m_board.GetLegalMoves(At("e2"));

	// White pawn on e2 can move to e3 or e4
	EXPECT_FALSE(moves.empty());
	EXPECT_TRUE(std::find(moves.begin(), moves.end(), At("e3")) != moves.end());
	EXPECT_TRUE(std::find(moves.begin(), moves.end(), At("e4")) != moves.end());
}

// Test pawn capture
TEST_F(PieceTests, PawnCapture)
{
	const auto whitePawn = Piece::Produce(EPieceType::Pawn, EColor::White);
	const auto blackPawn = Piece::Produce(EPieceType::Pawn, EColor::Black);

	m_board.PlacePiece(At("e4"), whitePawn);
	m_board.PlacePiece(At("d5"), blackPawn);

	const PositionList moves = m_board.GetLegalMoves(At("e4"));

	// Should be able to capture the black pawn
	EXPECT_TRUE(std::find(moves.begin(), moves.end(), At("d5")) != moves.end());
}

// Test king movement
TEST_F(PieceTests, KingMovement)
{
	const auto king = Piece::Produce(EPieceType::King, EColor::White);
	m_board.PlacePiece(At("e4"), king);

	const PositionList moves = m_board.GetLegalMoves(At("e4"));

	// King in center can move to 8 surrounding squares
	EXPECT_GE(moves.size(), 8);
	EXPECT_TRUE(std::find(moves.begin(), moves.end(), At("d3")) != moves.end());
	EXPECT_TRUE(std::find(moves.begin(), moves.end(), At("e3")) != moves.end());
	EXPECT_TRUE(std::find(moves.begin(), moves.end(), At("f3")) != moves.end());
	EXPECT_TRUE(std::find(moves.begin(), moves.end(), At("d4")) != moves.end());
	EXPECT_TRUE(std::find(moves.begin(), moves.end(), At("f4")) != moves.end());
	EXPECT_TRUE(std::find(moves.begin(), moves.end(), At("d5")) != moves.end());
	EXPECT_TRUE(std::find(moves.begin(), moves.end(), At("e5")) != moves.end());
	EXPECT_TRUE(std::find(moves.begin(), moves.end(), At("f5")) != moves.end());
}

// Test queen movement
TEST_F(PieceTests, QueenMovement)
{
	const auto queen = Piece::Produce(EPieceType::Queen, EColor::White);
	m_board.PlacePiece(At("d4"), queen);

	const PositionList moves = m_board.GetLegalMoves(At("d4"));

	// Queen should have many moves (diagonals, straights)
	EXPECT_GT(moves.size(), 20);

	// Test some specific moves
	EXPECT_TRUE(std::find(moves.begin(), moves.end(), At("d1")) != moves.end()); // down file
	EXPECT_TRUE(std::find(moves.begin(), moves.end(), At("d8")) != moves.end()); // up file
	EXPECT_TRUE(std::find(moves.begin(), moves.end(), At("a4")) != moves.end()); // left rank
	EXPECT_TRUE(std::find(moves.begin(), moves.end(), At("h4")) != moves.end()); // right rank
	EXPECT_TRUE(std::find(moves.begin(), moves.end(), At("a1")) != moves.end()); // diagonal
	EXPECT_TRUE(std::find(moves.begin(), moves.end(), At("h8")) != moves.end()); // diagonal
}

// Test rook movement
TEST_F(PieceTests, RookMovement)
{
	const auto rook = Piece::Produce(EPieceType::Rook, EColor::White);
	m_board.PlacePiece(At("a1"), rook);

	const PositionList moves = m_board.GetLegalMoves(At("a1"));

	// Rook on corner can move along rank and file
	EXPECT_TRUE(std::find(moves.begin(), moves.end(), At("a8")) != moves.end()); // up file
	EXPECT_TRUE(std::find(moves.begin(), moves.end(), At("h1")) != moves.end()); // across rank
}

// Test bishop movement
TEST_F(PieceTests, BishopMovement)
{
	const auto bishop = Piece::Produce(EPieceType::Bishop, EColor::White);
	m_board.PlacePiece(At("c3"), bishop);

	const PositionList moves = m_board.GetLegalMoves(At("c3"));

	// Bishop moves diagonally
	EXPECT_TRUE(std::find(moves.begin(), moves.end(), At("a1")) != moves.end());
	EXPECT_TRUE(std::find(moves.begin(), moves.end(), At("h8")) != moves.end());
	EXPECT_TRUE(std::find(moves.begin(), moves.end(), At("a5")) != moves.end());
}

// Test knight movement
TEST_F(PieceTests, KnightMovement)
{
	const auto knight = Piece::Produce(EPieceType::Knight, EColor::White);
	m_board.PlacePiece(At("c3"), knight);

	const PositionList moves = m_board.GetLegalMoves(At("c3"));

	// Knight has exactly 8 moves from center
	EXPECT_EQ(moves.size(), 8);

	// Check L-shaped moves
	EXPECT_TRUE(std::find(moves.begin(), moves.end(), At("a2")) != moves.end());
	EXPECT_TRUE(std::find(moves.begin(), moves.end(), At("a4")) != moves.end());
	EXPECT_TRUE(std::find(moves.begin(), moves.end(), At("b1")) != moves.end());
	EXPECT_TRUE(std::find(moves.begin(), moves.end(), At("b5")) != moves.end());
	EXPECT_TRUE(std::find(moves.begin(), moves.end(), At("d1")) != moves.end());
	EXPECT_TRUE(std::find(moves.begin(), moves.end(), At("d5")) != moves.end());
	EXPECT_TRUE(std::find(moves.begin(), moves.end(), At("e2")) != moves.end());
	EXPECT_TRUE(std::find(moves.begin(), moves.end(), At("e4")) != moves.end());
}

// Test knight movement in corners (fewer valid moves)
TEST_F(PieceTests, KnightMovementInCorner)
{
	const auto knight = Piece::Produce(EPieceType::Knight, EColor::White);
	m_board.PlacePiece(At("a1"), knight);

	const PositionList moves = m_board.GetLegalMoves(At("a1"));

	// Knight in corner has only 2 valid moves
	EXPECT_EQ(moves.size(), 2);
	EXPECT_TRUE(std::find(moves.begin(), moves.end(), At("b3")) != moves.end());
	EXPECT_TRUE(std::find(moves.begin(), moves.end(), At("c2")) != moves.end());
}

// Test that a piece cannot move to its own color
TEST_F(PieceTests, CannotCaptureOwnColor)
{
	const auto whitePawn1 = Piece::Produce(EPieceType::Pawn, EColor::White);
	const auto whitePawn2 = Piece::Produce(EPieceType::Pawn, EColor::White);

	m_board.PlacePiece(At("e2"), whitePawn1);
	m_board.PlacePiece(At("e3"), whitePawn2);

	const PositionList moves = m_board.GetLegalMoves(At("e2"));

	// Should not be able to capture own pawn
	EXPECT_TRUE(std::find(moves.begin(), moves.end(), At("e3")) == moves.end());
}

// Test blocking pieces stop piece movement
TEST_F(PieceTests, BlockingPieceStopsMovement)
{
	const auto queen = Piece::Produce(EPieceType::Queen, EColor::White);
	const auto blockingPawn = Piece::Produce(EPieceType::Pawn, EColor::Black);

	m_board.PlacePiece(At("d4"), queen);
	m_board.PlacePiece(At("d6"), blockingPawn);

	const PositionList moves = m_board.GetLegalMoves(At("d4"));

	// Queen should be able to move to d5
	EXPECT_TRUE(std::find(moves.begin(), moves.end(), At("d5")) != moves.end());

	// Queen should NOT be able to move past the blocker to d7
	// (it can capture d6, but that's already there)
	EXPECT_TRUE(std::find(moves.begin(), moves.end(), At("d6")) != moves.end());
	EXPECT_TRUE(std::find(moves.begin(), moves.end(), At("d7")) == moves.end());
}

// Test piece cloning
TEST_F(PieceTests, PieceCanBeCloned)
{
	const auto original = Piece::Produce(EPieceType::Queen, EColor::Black);
	original->MarkMoved();

	const auto cloned = original->Clone();

	ASSERT_NE(cloned, nullptr);
	EXPECT_EQ(cloned->GetType(), original->GetType());
	EXPECT_EQ(cloned->GetColor(), original->GetColor());
	EXPECT_EQ(cloned->HasMoved(), original->HasMoved());
}

// Test pawn promotion position
TEST_F(PieceTests, PawnNearPromotion)
{
	const auto whitePawn = Piece::Produce(EPieceType::Pawn, EColor::White);
	m_board.PlacePiece(At("e7"), whitePawn);

	const PositionList moves = m_board.GetLegalMoves(At("e7"));

	// Pawn can move to e8 (promotion rank)
	EXPECT_TRUE(std::find(moves.begin(), moves.end(), At("e8")) != moves.end());
}

// Test black pawn movement
TEST_F(PieceTests, BlackPawnMovement)
{
	const auto blackPawn = Piece::Produce(EPieceType::Pawn, EColor::Black);
	m_board.PlacePiece(At("e7"), blackPawn);

	const PositionList moves = m_board.GetLegalMoves(At("e7"));

	// Black pawn moves down the board
	EXPECT_TRUE(std::find(moves.begin(), moves.end(), At("e6")) != moves.end());
	EXPECT_TRUE(std::find(moves.begin(), moves.end(), At("e5")) != moves.end());
}

// Test piece attacked squares
TEST_F(PieceTests, PieceAttackedSquares)
{
	const auto queen = Piece::Produce(EPieceType::Queen, EColor::White);
	m_board.PlacePiece(At("d4"), queen);

	const PositionList attacked = queen->GetAttackedSquares(m_board, At("d4"));

	// Queen should attack many squares
	EXPECT_GT(attacked.size(), 20);
}
