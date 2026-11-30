#include "GameTestHelpers.h"

#include "ChessExceptions.h"

#include <gmock/gmock.h>
#include <gtest/gtest.h>

using testing::IsEmpty;
using testing::UnorderedElementsAreArray;

namespace
{
	void ExpectPiece(const IGame& game, const char* square, EPieceType type, EColor color)
	{
		const IPieceInfoPtr piece = game.GetPieceInfo(At(square));
		ASSERT_NE(piece, nullptr) << "no piece on " << square;
		EXPECT_EQ(piece->GetType(), type) << square;
		EXPECT_EQ(piece->GetColor(), color) << square;
	}

	// Kings, a rook and a pawn: enough material, so only the fifty-move rule or a repetition can
	// end the game. The rook is not on a corner square, so nobody can castle.
	Board MakeKingsAndRookBoard()
	{
		return MakeBoard({
			{ "e1", EPieceType::King, EColor::White },
			{ "b1", EPieceType::Rook, EColor::White },
			{ "h2", EPieceType::Pawn, EColor::White },
			{ "e8", EPieceType::King, EColor::Black } });
	}
}

// --- New game ---

TEST(GameTest, NewGame_WhiteMovesFirst)
{
	IGamePtr game = IGame::Produce();

	EXPECT_EQ(game->GetCurrentPlayer(), EColor::White);
}

TEST(GameTest, NewGame_StateIsPlayingAndNotOver)
{
	IGamePtr game = IGame::Produce();

	EXPECT_EQ(game->GetState(), EGameState::Playing);
	EXPECT_FALSE(game->IsGameOver());
}

TEST(GameTest, NewGame_PiecesStandOnTheirStartingSquares)
{
	IGamePtr game = IGame::Produce();

	ExpectPiece(*game, "e1", EPieceType::King, EColor::White);
	ExpectPiece(*game, "d8", EPieceType::Queen, EColor::Black);
	ExpectPiece(*game, "a2", EPieceType::Pawn, EColor::White);
	EXPECT_EQ(game->GetPieceInfo(At("e4")), nullptr);
}

TEST(GameTest, GetPieceInfo_OutsideTheBoard_ThrowsOutOfBounds)
{
	IGamePtr game = IGame::Produce();

	EXPECT_THROW(game->GetPieceInfo(Position{ 8, 0 }), OutOfBoundsException);
}

// --- Moves and turns ---

TEST(GameTest, MakeMove_MovesThePiece)
{
	IGamePtr game = IGame::Produce();

	PlayMoves(*game, { { "e2", "e4" } });

	ExpectPiece(*game, "e4", EPieceType::Pawn, EColor::White);
	EXPECT_EQ(game->GetPieceInfo(At("e2")), nullptr);
}

TEST(GameTest, MakeMove_PassesTheTurnToTheOtherPlayer)
{
	IGamePtr game = IGame::Produce();

	PlayMoves(*game, { { "e2", "e4" } });
	EXPECT_EQ(game->GetCurrentPlayer(), EColor::Black);

	PlayMoves(*game, { { "e7", "e5" } });
	EXPECT_EQ(game->GetCurrentPlayer(), EColor::White);
}

TEST(GameTest, MakeMove_Capture_RemovesTheCapturedPiece)
{
	IGamePtr game = IGame::Produce();

	PlayMoves(*game, { { "e2", "e4" }, { "d7", "d5" }, { "e4", "d5" } });

	ExpectPiece(*game, "d5", EPieceType::Pawn, EColor::White);
	EXPECT_EQ(game->GetPieceInfo(At("e4")), nullptr);
}

// --- Invalid moves ---

TEST(GameTest, MakeMove_PositionOutsideTheBoard_ThrowsOutOfBounds)
{
	IGamePtr game = IGame::Produce();

	EXPECT_THROW(game->MakeMove(Position{ -1, 4 }, At("e4")), OutOfBoundsException);
	EXPECT_THROW(game->MakeMove(At("e2"), Position{ 3, 8 }), OutOfBoundsException);
}

TEST(GameTest, MakeMove_FromEmptySquare_ThrowsInvalidMove)
{
	IGamePtr game = IGame::Produce();

	EXPECT_THROW(game->MakeMove(At("e4"), At("e5")), InvalidMoveException);
}

TEST(GameTest, MakeMove_OpponentsPiece_ThrowsInvalidMove)
{
	IGamePtr game = IGame::Produce();

	EXPECT_THROW(game->MakeMove(At("e7"), At("e5")), InvalidMoveException);
}

TEST(GameTest, MakeMove_IllegalDestination_ThrowsInvalidMove)
{
	IGamePtr game = IGame::Produce();

	EXPECT_THROW(game->MakeMove(At("e2"), At("e5")), InvalidMoveException);
}

TEST(GameTest, MakeMove_MoveThatLeavesOwnKingInCheck_ThrowsInvalidMove)
{
	// The white bishop on e2 is pinned by the black rook on e8.
	IGamePtr game = MakeGame(MakeBoard({
		{ "e1", EPieceType::King, EColor::White },
		{ "e2", EPieceType::Bishop, EColor::White },
		{ "e8", EPieceType::Rook, EColor::Black },
		{ "a8", EPieceType::King, EColor::Black } }), EColor::White);

	EXPECT_THROW(game->MakeMove(At("e2"), At("d3")), InvalidMoveException);
}

TEST(GameTest, MakeMove_InvalidMove_ChangesNothing)
{
	IGamePtr game = IGame::Produce();

	EXPECT_THROW(game->MakeMove(At("e2"), At("e5")), InvalidMoveException);

	EXPECT_EQ(game->GetCurrentPlayer(), EColor::White);
	EXPECT_EQ(game->GetState(), EGameState::Playing);
	ExpectPiece(*game, "e2", EPieceType::Pawn, EColor::White);
}

TEST(GameTest, MakeMove_AfterGameOver_ThrowsInvalidState)
{
	IGamePtr game = IGame::Produce();
	PlayFoolsMate(*game);

	EXPECT_THROW(game->MakeMove(At("a2"), At("a3")), InvalidStateException);
}

TEST(GameTest, MakeMove_OutsideTheBoardAfterGameOver_ThrowsOutOfBoundsFirst)
{
	IGamePtr game = IGame::Produce();
	PlayFoolsMate(*game);

	EXPECT_THROW(game->MakeMove(Position{ 8, 8 }, At("a3")), OutOfBoundsException);
}

// --- Possible moves ---

TEST(GameTest, GetPossibleMoves_PawnAtStart_OneOrTwoSquaresForward)
{
	IGamePtr game = IGame::Produce();

	EXPECT_THAT(game->GetPossibleMoves(At("e2")), UnorderedElementsAreArray(Squares({ "e3", "e4" })));
}

TEST(GameTest, GetPossibleMoves_OpponentsPiece_IsEmpty)
{
	IGamePtr game = IGame::Produce();

	EXPECT_THAT(game->GetPossibleMoves(At("e7")), IsEmpty());
}

TEST(GameTest, GetPossibleMoves_EmptySquare_IsEmpty)
{
	IGamePtr game = IGame::Produce();

	EXPECT_THAT(game->GetPossibleMoves(At("e4")), IsEmpty());
}

TEST(GameTest, GetPossibleMoves_AfterGameOver_IsEmpty)
{
	IGamePtr game = IGame::Produce();
	PlayFoolsMate(*game);

	EXPECT_THAT(game->GetPossibleMoves(At("a2")), IsEmpty());
}

TEST(GameTest, GetPossibleMoves_OutsideTheBoard_ThrowsOutOfBounds)
{
	IGamePtr game = IGame::Produce();

	EXPECT_THROW(game->GetPossibleMoves(Position{ 0, -1 }), OutOfBoundsException);
}

// --- Check, checkmate, stalemate ---

TEST(GameTest, MoveThatAttacksTheKing_StateIsCheck)
{
	IGamePtr game = MakeGame(MakeBoard({
		{ "e1", EPieceType::King, EColor::White },
		{ "a1", EPieceType::Rook, EColor::White },
		{ "e8", EPieceType::King, EColor::Black } }), EColor::White);

	PlayMoves(*game, { { "a1", "a8" } });

	EXPECT_EQ(game->GetState(), EGameState::Check);
	EXPECT_EQ(game->GetCurrentPlayer(), EColor::Black);
	EXPECT_FALSE(game->IsGameOver());
}

TEST(GameTest, EscapingFromCheck_StateIsPlayingAgain)
{
	IGamePtr game = MakeGame(MakeBoard({
		{ "e1", EPieceType::King, EColor::White },
		{ "a1", EPieceType::Rook, EColor::White },
		{ "e8", EPieceType::King, EColor::Black } }), EColor::White);

	PlayMoves(*game, { { "a1", "a8" }, { "e8", "e7" } });

	EXPECT_EQ(game->GetState(), EGameState::Playing);
}

TEST(GameTest, InCheck_OnlyMovesThatEndTheCheckArePossible)
{
	IGamePtr game = MakeGame(MakeBoard({
		{ "e1", EPieceType::King, EColor::White },
		{ "a1", EPieceType::Rook, EColor::White },
		{ "e8", EPieceType::King, EColor::Black } }), EColor::White);

	PlayMoves(*game, { { "a1", "a8" } });

	EXPECT_THAT(game->GetPossibleMoves(At("e8")), UnorderedElementsAreArray(Squares({ "d7", "e7", "f7" })));
}

TEST(GameTest, FoolsMate_IsCheckmateAndTheGameIsOver)
{
	IGamePtr game = IGame::Produce();

	PlayFoolsMate(*game);

	EXPECT_EQ(game->GetState(), EGameState::Checkmate);
	EXPECT_TRUE(game->IsGameOver());
	// The side that is mated is the side to move.
	EXPECT_EQ(game->GetCurrentPlayer(), EColor::White);
}

TEST(GameTest, KingWithoutMovesAndNotInCheck_IsStalemate)
{
	IGamePtr game = MakeGame(MakeStalemateInOneBoard(), EColor::White);

	PlayMoves(*game, { { "g5", "g6" } });

	EXPECT_EQ(game->GetState(), EGameState::Stalemate);
	EXPECT_TRUE(game->IsGameOver());
}

TEST(GameTest, PreparedPositionAlreadyInCheck_StartsInCheck)
{
	IGamePtr game = MakeGame(MakeBoard({
		{ "e1", EPieceType::King, EColor::White },
		{ "e8", EPieceType::King, EColor::Black },
		{ "e5", EPieceType::Rook, EColor::Black } }), EColor::White);

	EXPECT_EQ(game->GetState(), EGameState::Check);
}

// --- Pawn promotion ---

TEST(GameTest, PawnReachesLastRank_WaitsForPromotionAndTurnDoesNotPass)
{
	IGamePtr game = MakeGame(MakePromotionBoard(), EColor::White);

	PlayMoves(*game, { { "a7", "a8" } });

	EXPECT_EQ(game->GetState(), EGameState::WaitingForPromotion);
	EXPECT_EQ(game->GetCurrentPlayer(), EColor::White);
	EXPECT_FALSE(game->IsGameOver());
}

TEST(GameTest, WaitingForPromotion_MakeMoveThrowsInvalidState)
{
	IGamePtr game = MakeGame(MakePromotionBoard(), EColor::White);
	PlayMoves(*game, { { "a7", "a8" } });

	EXPECT_THROW(game->MakeMove(At("e1"), At("d1")), InvalidStateException);
}

TEST(GameTest, WaitingForPromotion_NoPossibleMoves)
{
	IGamePtr game = MakeGame(MakePromotionBoard(), EColor::White);
	PlayMoves(*game, { { "a7", "a8" } });

	EXPECT_THAT(game->GetPossibleMoves(At("e1")), IsEmpty());
}

TEST(GameTest, PromotePawn_ReplacesThePawnAndPassesTheTurn)
{
	IGamePtr game = MakeGame(MakePromotionBoard(), EColor::White);
	PlayMoves(*game, { { "a7", "a8" } });

	game->PromotePawn(EPieceType::Knight);

	ExpectPiece(*game, "a8", EPieceType::Knight, EColor::White);
	EXPECT_EQ(game->GetCurrentPlayer(), EColor::Black);
	EXPECT_EQ(game->GetState(), EGameState::Playing);
}

TEST(GameTest, PromotePawn_IntoAQueenThatAttacksTheKing_IsCheck)
{
	IGamePtr game = MakeGame(MakePromotionBoard(), EColor::White);
	PlayMoves(*game, { { "a7", "a8" } });

	game->PromotePawn(EPieceType::Queen);

	EXPECT_EQ(game->GetState(), EGameState::Check);
}

TEST(GameTest, PromotePawn_IntoCheckmate_IsCheckmate)
{
	// Black's own pawns keep the king on h8 from escaping the new queen on a8.
	IGamePtr game = MakeGame(MakeBoard({
		{ "e1", EPieceType::King, EColor::White },
		{ "a7", EPieceType::Pawn, EColor::White },
		{ "h8", EPieceType::King, EColor::Black },
		{ "g7", EPieceType::Pawn, EColor::Black },
		{ "h7", EPieceType::Pawn, EColor::Black } }), EColor::White);
	PlayMoves(*game, { { "a7", "a8" } });

	game->PromotePawn(EPieceType::Queen);

	EXPECT_EQ(game->GetState(), EGameState::Checkmate);
}

TEST(GameTest, PromotePawn_BlackPawnPromotesOnTheFirstRank)
{
	IGamePtr game = MakeGame(MakeBoard({
		{ "a5", EPieceType::King, EColor::White },
		{ "e8", EPieceType::King, EColor::Black },
		{ "h2", EPieceType::Pawn, EColor::Black } }), EColor::Black);

	PlayMoves(*game, { { "h2", "h1" } });
	game->PromotePawn(EPieceType::Rook);

	ExpectPiece(*game, "h1", EPieceType::Rook, EColor::Black);
	EXPECT_EQ(game->GetCurrentPlayer(), EColor::White);
}

TEST(GameTest, PromotePawn_IntoKingOrPawn_ThrowsInvalidMoveAndKeepsWaiting)
{
	IGamePtr game = MakeGame(MakePromotionBoard(), EColor::White);
	PlayMoves(*game, { { "a7", "a8" } });

	EXPECT_THROW(game->PromotePawn(EPieceType::King), InvalidMoveException);
	EXPECT_THROW(game->PromotePawn(EPieceType::Pawn), InvalidMoveException);
	EXPECT_EQ(game->GetState(), EGameState::WaitingForPromotion);
}

TEST(GameTest, PromotePawn_WithoutAPawnToPromote_ThrowsInvalidState)
{
	IGamePtr game = IGame::Produce();

	EXPECT_THROW(game->PromotePawn(EPieceType::Queen), InvalidStateException);
}

class PromotionTypeTest : public testing::TestWithParam<EPieceType>
{
};

TEST_P(PromotionTypeTest, PromotePawn_BecomesTheChosenPiece)
{
	IGamePtr game = MakeGame(MakePromotionBoard(), EColor::White);
	PlayMoves(*game, { { "a7", "a8" } });

	game->PromotePawn(GetParam());

	ExpectPiece(*game, "a8", GetParam(), EColor::White);
}

INSTANTIATE_TEST_SUITE_P(AllowedTypes, PromotionTypeTest,
	testing::Values(EPieceType::Queen, EPieceType::Rook, EPieceType::Bishop, EPieceType::Knight));

// --- Draws ---

TEST(GameTest, CaptureThatLeavesOnlyTheKings_IsDraw)
{
	// The black rook gives check; the white king takes it and only the two kings are left.
	IGamePtr game = MakeGame(MakeBoard({
		{ "e1", EPieceType::King, EColor::White },
		{ "e2", EPieceType::Rook, EColor::Black },
		{ "e8", EPieceType::King, EColor::Black } }), EColor::White);

	PlayMoves(*game, { { "e1", "e2" } });

	EXPECT_EQ(game->GetState(), EGameState::Draw);
	EXPECT_TRUE(game->IsGameOver());
}

TEST(GameTest, SamePositionForTheThirdTime_IsDraw)
{
	IGamePtr game = IGame::Produce();
	const Move knightsOutAndBack[] = {
		{ "g1", "f3" }, { "g8", "f6" }, { "f3", "g1" }, { "f6", "g8" } };

	// The starting position comes back for the second time: not a draw yet.
	for (const Move& move : knightsOutAndBack)
	{
		game->MakeMove(At(move.from), At(move.to));
	}
	EXPECT_EQ(game->GetState(), EGameState::Playing);

	// ... and for the third time.
	for (const Move& move : knightsOutAndBack)
	{
		game->MakeMove(At(move.from), At(move.to));
	}
	EXPECT_EQ(game->GetState(), EGameState::Draw);
}

TEST(GameTest, SamePlacementWithTheOtherPlayerToMove_IsNotARepetition)
{
	// The white king walks a triangle (3 moves) and the black king walks back and forth (2 moves).
	// The kings stand on e1 and e8 three times: White to move, then Black to move, then White again.
	// Only two of those are the same position, so this is not a draw yet.
	IGamePtr game = MakeGame(MakeKingsAndRookBoard(), EColor::White);

	PlayMoves(*game, {
		{ "e1", "d1" }, { "e8", "d8" }, { "d1", "d2" }, { "d8", "e8" }, { "d2", "e1" }, { "e8", "d8" },
		{ "e1", "d1" }, { "d8", "e8" }, { "d1", "d2" }, { "e8", "d8" }, { "d2", "e1" }, { "d8", "e8" } });

	EXPECT_EQ(game->GetState(), EGameState::Playing);
}

TEST(GameTest, FiftyMovesWithoutPawnMoveOrCapture_IsDraw)
{
	IGamePtr game = MakeGame(MakeKingsAndRookBoard(), EColor::White, 99);

	PlayMoves(*game, { { "b1", "b2" } });

	EXPECT_EQ(game->GetState(), EGameState::Draw);
}

TEST(GameTest, PawnMoveResetsTheFiftyMoveCount)
{
	IGamePtr game = MakeGame(MakeKingsAndRookBoard(), EColor::White, 99);

	PlayMoves(*game, { { "h2", "h3" } });

	EXPECT_EQ(game->GetState(), EGameState::Playing);
}

TEST(GameTest, CaptureResetsTheFiftyMoveCount)
{
	IGamePtr game = MakeGame(MakeBoard({
		{ "e1", EPieceType::King, EColor::White },
		{ "a1", EPieceType::Rook, EColor::White },
		{ "a7", EPieceType::Knight, EColor::Black },
		{ "h7", EPieceType::Pawn, EColor::Black },
		{ "e8", EPieceType::King, EColor::Black } }), EColor::White, 99);

	PlayMoves(*game, { { "a1", "a7" } });

	EXPECT_EQ(game->GetState(), EGameState::Playing);
}

TEST(GameTest, CheckmateOnTheFiftiethMove_IsCheckmateNotDraw)
{
	IGamePtr game = MakeGame(MakeBoard({
		{ "e1", EPieceType::King, EColor::White },
		{ "a1", EPieceType::Rook, EColor::White },
		{ "h8", EPieceType::King, EColor::Black },
		{ "g7", EPieceType::Pawn, EColor::Black },
		{ "h7", EPieceType::Pawn, EColor::Black } }), EColor::White, 99);

	PlayMoves(*game, { { "a1", "a8" } });

	EXPECT_EQ(game->GetState(), EGameState::Checkmate);
}

// --- Restart ---

TEST(GameTest, Restart_PutsEverythingBackToTheStart)
{
	IGamePtr game = IGame::Produce();
	PlayMoves(*game, { { "e2", "e4" } });

	game->Restart();

	EXPECT_EQ(game->GetCurrentPlayer(), EColor::White);
	EXPECT_EQ(game->GetState(), EGameState::Playing);
	ExpectPiece(*game, "e2", EPieceType::Pawn, EColor::White);
	EXPECT_EQ(game->GetPieceInfo(At("e4")), nullptr);
}

TEST(GameTest, Restart_AfterGameOver_MovesAreAllowedAgain)
{
	IGamePtr game = IGame::Produce();
	PlayFoolsMate(*game);

	game->Restart();

	EXPECT_FALSE(game->IsGameOver());
	EXPECT_NO_THROW(game->MakeMove(At("e2"), At("e4")));
}

TEST(GameTest, Restart_ForgetsEarlierPositionsForRepetition)
{
	IGamePtr game = IGame::Produce();
	PlayMoves(*game, { { "g1", "f3" }, { "g8", "f6" }, { "f3", "g1" }, { "f6", "g8" } });

	game->Restart();
	PlayMoves(*game, { { "g1", "f3" }, { "g8", "f6" }, { "f3", "g1" }, { "f6", "g8" } });

	// Without the restart this would be the third time; after it, it is only the second.
	EXPECT_EQ(game->GetState(), EGameState::Playing);
}
