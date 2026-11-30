#pragma once

#include "Game.h"
#include "TestHelpers.h"

#include <initializer_list>
#include <memory>

inline void ExpectPiece(const IGame& game, const char* square, EPieceType type, EColor color)
{
	ExpectPieceInfo(game.GetPieceInfo(At(square)), square, type, color);
}

// A game that starts from a prepared position instead of the starting one.
inline IGamePtr MakeGame(Board board, EColor firstPlayer, int halfMoveClock = 0)
{
	return std::make_shared<Game>(std::move(board), firstPlayer, halfMoveClock);
}

struct Move
{
	const char* from;
	const char* to;
};

// Plays the moves in order, in algebraic notation: PlayMoves(*game, { { "e2", "e4" }, { "e7", "e5" } }).
inline void PlayMoves(IGame& game, std::initializer_list<Move> moves)
{
	for (const Move& move : moves)
	{
		game.MakeMove(At(move.from), At(move.to));
	}
}

// f3, e5, g4, Qh4#: the shortest possible checkmate. Black wins.
inline void PlayFoolsMate(IGame& game)
{
	PlayMoves(game, { { "f2", "f3" }, { "e7", "e5" }, { "g2", "g4" }, { "d8", "h4" } });
}

// White to move; Qg6 leaves the black king on h8 without a legal move, but not in check.
inline Board MakeStalemateInOneBoard()
{
	return MakeBoard({
		{ "h8", EPieceType::King, EColor::Black },
		{ "f7", EPieceType::King, EColor::White },
		{ "g5", EPieceType::Queen, EColor::White } });
}

// White to move; a7-a8 promotes. The black king on e8 is on the same rank as a8.
// The black pawn keeps enough material on the board, so a knight promotion is not a draw.
inline Board MakePromotionBoard()
{
	return MakeBoard({
		{ "e1", EPieceType::King, EColor::White },
		{ "a7", EPieceType::Pawn, EColor::White },
		{ "e8", EPieceType::King, EColor::Black },
		{ "h7", EPieceType::Pawn, EColor::Black } });
}
