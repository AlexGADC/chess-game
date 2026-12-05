#pragma once

#include "ChessLogicAPI.h"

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
// Remembers the move history (with per-move elapsed time), the last move to highlight,
// and game events like check, promotion, and game over for UI rendering.
class UIGameListener : public IGameListener
{
public:
	using Move = std::pair<Position, Position>;

	void OnMoveMade(Position from, Position to) override
	{
		const float elapsed = m_turnClock.restart().asSeconds();
		m_lastMove = Move{ from, to };
		m_history.push_back(MoveRecord{ from, to, elapsed });
		m_isInCheck = false;
		m_colorInCheck = EColor::White;
	}

	void OnPawnPromotionRequired(Position position) override
	{
		m_promotionRequired = true;
		m_promotionPosition = position;
	}

	void OnCheck(EColor colorInCheck) override
	{
		m_isInCheck = true;
		m_colorInCheck = colorInCheck;
	}

	void OnGameOver(EGameState finalState) override
	{
		m_isGameOver = true;
		m_finalState = finalState;
	}

	void OnGameRestarted() override
	{
		m_lastMove.reset();
		m_history.clear();
		m_turnClock.restart();
		m_promotionRequired = false;
		m_promotionPosition.reset();
		m_isInCheck = false;
		m_colorInCheck = EColor::White;
		m_isGameOver = false;
		m_finalState = EGameState::Playing;
	}

	// Getters for UI state
	const std::optional<Move>& GetLastMove() const
	{
		return m_lastMove;
	}

	const std::vector<MoveRecord>& GetMoveHistory() const
	{
		return m_history;
	}

	bool IsPromotionRequired() const
	{
		return m_promotionRequired;
	}

	std::optional<Position> GetPromotionPosition() const
	{
		return m_promotionPosition;
	}

	bool IsInCheck() const
	{
		return m_isInCheck;
	}

	EColor GetColorInCheck() const
	{
		return m_colorInCheck;
	}

	bool IsGameOver() const
	{
		return m_isGameOver;
	}

	EGameState GetFinalGameState() const
	{
		return m_finalState;
	}

private:
	std::optional<Move> m_lastMove;
	std::vector<MoveRecord> m_history;
	sf::Clock m_turnClock;

	// Promotion state
	bool m_promotionRequired = false;
	std::optional<Position> m_promotionPosition;

	// Check state
	bool m_isInCheck = false;
	EColor m_colorInCheck = EColor::White;

	// Game over state
	bool m_isGameOver = false;
	EGameState m_finalState = EGameState::Playing;
};
