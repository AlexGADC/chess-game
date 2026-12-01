#pragma once

#include "IGameListener.h"

#include <SFML/System/Clock.hpp>

#include <optional>
#include <utility>
#include <vector>

struct MoveRecord
{
	Position from;
	Position to;
	float durationSeconds = 0.f;
};

// The UI's observer of the game (Observer pattern: Game is the subject).
// Remembers the move history (with per-move elapsed time) and the last move to highlight.
class UIGameListener : public IGameListener
{
public:
	using Move = std::pair<Position, Position>;

	void OnMoveMade(Position from, Position to) override
	{
		const float elapsed = m_turnClock.restart().asSeconds();
		m_lastMove = Move{ from, to };
		m_history.push_back(MoveRecord{ from, to, elapsed });
	}

	void OnPawnPromotionRequired(Position) override {}
	void OnCheck(EColor) override {}
	void OnGameOver(EGameState) override {}

	void OnGameRestarted() override
	{
		m_lastMove.reset();
		m_history.clear();
		m_turnClock.restart();
	}

	const std::optional<Move>& GetLastMove() const
	{
		return m_lastMove;
	}

	const std::vector<MoveRecord>& GetMoveHistory() const
	{
		return m_history;
	}

private:
	std::optional<Move> m_lastMove;
	std::vector<MoveRecord> m_history;
	sf::Clock m_turnClock;
};
