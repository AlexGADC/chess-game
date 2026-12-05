#include <gtest/gtest.h>

#include "Board.h"
#include "TestHelpers.h"

// Test group for Board class
class BoardTests : public ::testing::Test
{
public:
	Board m_board;
};

// Test that board is initialized correctly
TEST_F(BoardTests, NewBoardHasAllPieces)
{
	m_board.Reset();

	// Check first rank (white pieces)
	ExpectPiece(m_board, "a1", EPieceType::Rook, EColor::White);
	ExpectPiece(m_board, "b1", EPieceType::Knight, EColor::White);
	ExpectPiece(m_board, "c1", EPieceType::Bishop, EColor::White);
	ExpectPiece(m_board, "d1", EPieceType::Queen, EColor::White);
	ExpectPiece(m_board, "e1", EPieceType::King, EColor::White);
	ExpectPiece(m_board, "f1", EPieceType::Bishop, EColor::White);
	ExpectPiece(m_board, "g1", EPieceType::Knight, EColor::White);
	ExpectPiece(m_board, "h1", EPieceType::Rook, EColor::White);

	// Check second rank (white pawns)
	for (char file = 'a'; file <= 'h'; ++file)
	{
		std::string square;
		square += file;
		square += '2';
		ExpectPiece(m_board, square.c_str(), EPieceType::Pawn, EColor::White);
	}

	// Check 7th rank (black pawns)
	for (char file = 'a'; file <= 'h'; ++file)
	{
		std::string square;
		square += file;
		square += '7';
		ExpectPiece(m_board, square.c_str(), EPieceType::Pawn, EColor::Black);
	}

	// Check 8th rank (black pieces)
	ExpectPiece(m_board, "a8", EPieceType::Rook, EColor::Black);
	ExpectPiece(m_board, "b8", EPieceType::Knight, EColor::Black);
	ExpectPiece(m_board, "c8", EPieceType::Bishop, EColor::Black);
	ExpectPiece(m_board, "d8", EPieceType::Queen, EColor::Black);
	ExpectPiece(m_board, "e8", EPieceType::King, EColor::Black);
	ExpectPiece(m_board, "f8", EPieceType::Bishop, EColor::Black);
	ExpectPiece(m_board, "g8", EPieceType::Knight, EColor::Black);
	ExpectPiece(m_board, "h8", EPieceType::Rook, EColor::Black);
}

// Test that empty squares are truly empty
TEST_F(BoardTests, ClearedBoardIsEmpty)
{
	m_board.Clear();

	for (int row = 0; row < 8; ++row)
	{
		for (int col = 0; col < 8; ++col)
		{
			EXPECT_TRUE(m_board.IsEmpty(Position{ row, col }))
				<< "Square at (" << row << ", " << col << ") should be empty";
		}
	}
}

// Test that pieces can be placed on the board
TEST_F(BoardTests, PiecesCanBePlaced)
{
	m_board.Clear();

	const auto queen = Piece::Produce(EPieceType::Queen, EColor::White);
	m_board.PlacePiece(At("d4"), queen);

	const auto piece = m_board.GetPiece(At("d4"));
	ASSERT_NE(piece, nullptr);
	EXPECT_EQ(piece->GetType(), EPieceType::Queen);
	EXPECT_EQ(piece->GetColor(), EColor::White);
}

// Test that a piece can be moved on the board
TEST_F(BoardTests, PiecesCanBeMoved)
{
	m_board.Clear();

	const auto pawn = Piece::Produce(EPieceType::Pawn, EColor::White);
	const Position from{ 1, 4 }; // e2
	const Position to{ 3, 4 };   // e4

	m_board.PlacePiece(from, pawn);
	EXPECT_FALSE(m_board.IsEmpty(from));
	EXPECT_TRUE(m_board.IsEmpty(to));

	m_board.MovePiece(from, to);

	EXPECT_TRUE(m_board.IsEmpty(from));
	EXPECT_FALSE(m_board.IsEmpty(to));
	EXPECT_EQ(m_board.GetPiece(to)->GetType(), EPieceType::Pawn);
}

// Test that a piece remembers if it has moved
TEST_F(BoardTests, PieceTracksWhetherItHasMoved)
{
	m_board.Clear();

	const auto pawn = Piece::Produce(EPieceType::Pawn, EColor::White);
	const Position from{ 1, 4 }; // e2
	const Position to{ 3, 4 };   // e4

	m_board.PlacePiece(from, pawn);
	EXPECT_FALSE(pawn->HasMoved());

	m_board.MovePiece(from, to);

	const auto movedPawn = m_board.GetPiece(to);
	EXPECT_TRUE(movedPawn->HasMoved());
}

// Test finding the king
TEST_F(BoardTests, FindKingOnBoard)
{
	m_board.Clear();

	const auto whiteKing = Piece::Produce(EPieceType::King, EColor::White);
	const auto blackKing = Piece::Produce(EPieceType::King, EColor::Black);

	m_board.PlacePiece(At("e1"), whiteKing);
	m_board.PlacePiece(At("e8"), blackKing);

	const auto whitePosOpt = m_board.FindKing(EColor::White);
	ASSERT_TRUE(whitePosOpt.has_value());
	EXPECT_EQ(whitePosOpt.value(), At("e1"));

	const auto blackPosOpt = m_board.FindKing(EColor::Black);
	ASSERT_TRUE(blackPosOpt.has_value());
	EXPECT_EQ(blackPosOpt.value(), At("e8"));
}

// Test en passant target tracking
TEST_F(BoardTests, EnPassantTargetTracking)
{
	m_board.Clear();

	const auto whitePawn = Piece::Produce(EPieceType::Pawn, EColor::White);
	const auto blackPawn = Piece::Produce(EPieceType::Pawn, EColor::Black);

	m_board.PlacePiece(At("e2"), whitePawn);
	m_board.PlacePiece(At("e7"), blackPawn);

	auto enPassant = m_board.GetEnPassantTarget();
	EXPECT_FALSE(enPassant.has_value());

	// Double pawn push
	m_board.MovePiece(At("e2"), At("e4"));

	enPassant = m_board.GetEnPassantTarget();
	EXPECT_TRUE(enPassant.has_value());
	EXPECT_EQ(enPassant.value(), At("e3"));
}

// Test is outside check
TEST_F(BoardTests, IsOutsideDetectsOutOfBounds)
{
	EXPECT_TRUE(Board::IsInside(At("a1")));
	EXPECT_TRUE(Board::IsInside(At("h8")));
	EXPECT_TRUE(Board::IsInside(At("d4")));
	EXPECT_FALSE(Board::IsInside(Position{ -1, 0 }));
	EXPECT_FALSE(Board::IsInside(Position{ 8, 0 }));
	EXPECT_FALSE(Board::IsInside(Position{ 0, -1 }));
	EXPECT_FALSE(Board::IsInside(Position{ 0, 8 }));
}

// Test that board can be copied
TEST_F(BoardTests, BoardCanBeCopied)
{
	m_board.Reset();

	const Board copy = m_board;

	// Verify pieces are the same
	for (int row = 0; row < 8; ++row)
	{
		for (int col = 0; col < 8; ++col)
		{
			const Position pos{ row, col };
			const auto orig = m_board.GetPiece(pos);
			const auto copied = copy.GetPiece(pos);

			if (orig == nullptr)
			{
				EXPECT_EQ(copied, nullptr);
			}
			else
			{
				ASSERT_NE(copied, nullptr);
				EXPECT_EQ(copied->GetType(), orig->GetType());
				EXPECT_EQ(copied->GetColor(), orig->GetColor());
			}
		}
	}
}

// Test insufficient material detection
TEST_F(BoardTests, InsufficientMaterialDetection)
{
	m_board.Clear();

	// King vs King - insufficient
	m_board.PlacePiece(At("e1"), Piece::Produce(EPieceType::King, EColor::White));
	m_board.PlacePiece(At("e8"), Piece::Produce(EPieceType::King, EColor::Black));
	EXPECT_TRUE(m_board.HasInsufficientMaterial());

	// King + Knight vs King - insufficient
	m_board.PlacePiece(At("f3"), Piece::Produce(EPieceType::Knight, EColor::White));
	EXPECT_TRUE(m_board.HasInsufficientMaterial());

	// King + Queen vs King - sufficient
	m_board.PlacePiece(At("d1"), Piece::Produce(EPieceType::Queen, EColor::White));
	EXPECT_FALSE(m_board.HasInsufficientMaterial());
}

// Test position key generation
TEST_F(BoardTests, PositionKeyGeneration)
{
	m_board.Reset();

	const std::string key1 = m_board.GetPositionKey();
	EXPECT_FALSE(key1.empty());

	// Move a pawn
	m_board.MovePiece(At("e2"), At("e4"));

	const std::string key2 = m_board.GetPositionKey();
	EXPECT_NE(key1, key2);

	// Position key should encode piece positions but also castling and en passant
	m_board.Reset();
	const std::string key3 = m_board.GetPositionKey();
	EXPECT_EQ(key1, key3); // Same starting position should have same key
}

// Test castling rights tracking
TEST_F(BoardTests, CastlingRightsTracking)
{
	m_board.Reset();

	// In starting position, both sides can castle kingside and queenside
	EXPECT_TRUE(m_board.HasCastlingRight(EColor::White, KING_SIDE_CASTLING));
	EXPECT_TRUE(m_board.HasCastlingRight(EColor::White, QUEEN_SIDE_CASTLING));
	EXPECT_TRUE(m_board.HasCastlingRight(EColor::Black, KING_SIDE_CASTLING));
	EXPECT_TRUE(m_board.HasCastlingRight(EColor::Black, QUEEN_SIDE_CASTLING));
}

// Test that pieces can be captured
TEST_F(BoardTests, PieceCapture)
{
	m_board.Clear();

	const auto whitePawn = Piece::Produce(EPieceType::Pawn, EColor::White);
	const auto blackPawn = Piece::Produce(EPieceType::Pawn, EColor::Black);

	m_board.PlacePiece(At("e4"), whitePawn);
	m_board.PlacePiece(At("d5"), blackPawn);

	EXPECT_FALSE(m_board.IsEmpty(At("e4")));
	EXPECT_FALSE(m_board.IsEmpty(At("d5")));

	// Diagonal capture
	m_board.MovePiece(At("e4"), At("d5"));

	EXPECT_TRUE(m_board.IsEmpty(At("e4")));
	EXPECT_FALSE(m_board.IsEmpty(At("d5")));
	EXPECT_EQ(m_board.GetPiece(At("d5"))->GetType(), EPieceType::Pawn);
	EXPECT_EQ(m_board.GetPiece(At("d5"))->GetColor(), EColor::White);
}
