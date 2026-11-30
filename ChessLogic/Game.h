#pragma once

#include "Board.h"
#include "IGame.h"

#include <functional>
#include <map>
#include <optional>
#include <string>
#include <vector>

// Runs a game of chess: whose turn it is, what state the game is in, and who has to be told
// about it. The chess rules themselves (which moves are legal, check) belong to Board.
// Game is the subject of the Observer pattern; every listener call goes through NotifyListeners.
class Game : public IGame
{
public:
	// A new game from the starting position. White moves first.
	Game();

	// A game that starts from a prepared position. Used by the unit tests; not part of the API.
	// `halfMoveClock` is the number of half-moves already played without a pawn move or a capture.
	Game(Board board, EColor firstPlayer, int halfMoveClock = 0);

	void AddListener(IGameListenerWeakPtr listener) override;
	void RemoveListener(IGameListener* listener) override;

	void MakeMove(Position from, Position to) override;
	void PromotePawn(EPieceType newType) override;
	void Restart() override;

	IPieceInfoPtr GetPieceInfo(Position position) const override;
	PositionList GetPossibleMoves(Position from) const override;

	EColor GetCurrentPlayer() const override;
	EGameState GetState() const override;
	bool IsGameOver() const override;

private:
	// Shared by both constructors and Restart: puts the game in its first state.
	void Start(Board board, EColor firstPlayer, int halfMoveClock);

	void NotifyListeners(const std::function<void(IGameListener&)>& notification);
	void RemoveExpiredListeners();

	void ValidateMove(Position from, Position to) const;
	void UpdateHalfMoveClock(bool isIrreversibleMove);

	// Called after every completed move: passes the turn and decides the new state.
	void FinishTurn();
	void RecordPosition();
	EGameState EvaluateState() const;
	bool IsDraw() const;
	std::string GetCurrentPositionKey() const;

	Board m_board;
	EColor m_currentPlayer;
	EGameState m_state;
	std::optional<Position> m_promotionPosition;
	int m_halfMoveClock;
	// How many times each position has occurred, for the threefold repetition rule.
	std::map<std::string, int> m_positionCounts;
	std::vector<IGameListenerWeakPtr> m_listeners;
};
