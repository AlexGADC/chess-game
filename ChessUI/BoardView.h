
#pragma once

#include "IGame.h"
#include "PieceRenderer.h"
#include "Theme.h"

#include <SFML/Graphics.hpp>

#include <optional>
#include <utility>
#include <vector>

// Draws the board, pieces and highlights, and converts pixels to board positions.
// It only reads state through IGame; it never changes the game.
class BoardView
{
public:
	static constexpr float SQUARE_SIZE = 100.f;

	// `origin` is the top-left corner of the board on the screen.
	BoardView(const PieceRenderer& pieceRenderer, const sf::Font& coordinateFont, sf::Vector2f origin);

	void SetSelection(std::optional<Position> selected, PositionList possibleMoves);
	void SetLastMove(std::optional<std::pair<Position, Position>> lastMove);
	void SetTheme(const Theme& theme);

	void StartMoveAnimation(EPieceType type, EColor color, Position from, Position to);
	void ClearAnimations();
	void Update(float deltaSeconds);

	void Draw(sf::RenderTarget& target, const IGame& game) const;

	// Returns nullopt when the pixel is outside the board.
	std::optional<Position> PixelToPosition(sf::Vector2i pixel) const;

private:
	struct MoveAnimation
	{
		EPieceType type;
		EColor color;
		Position from;
		Position to;
		float elapsed = 0.f;
		float duration = 0.18f;
	};

	// row 0 is the white base rank, so it is drawn at the bottom of the screen.
	sf::Vector2f PositionToPixel(Position position) const;
	sf::Vector2f PositionToCenter(Position position) const;
	bool IsAnimatedDestination(Position position) const;

	void DrawSquare(sf::RenderTarget& target, Position position, sf::Color color) const;
	void DrawCoordinates(sf::RenderTarget& target) const;
	void DrawPiece(sf::RenderTarget& target, Position position, const IPieceInfo& piece) const;
	void DrawAnimatedPiece(sf::RenderTarget& target, const MoveAnimation& animation) const;
	void DrawMoveHint(sf::RenderTarget& target, Position position) const;
	std::optional<Position> FindKing(const IGame& game, EColor color) const;

	const PieceRenderer& m_pieceRenderer;
	const sf::Font& m_coordinateFont;
	sf::Vector2f m_origin;
	Theme m_theme = GetTheme(ETheme::Minecraft);
	std::optional<Position> m_selected;
	PositionList m_possibleMoves;
	std::optional<std::pair<Position, Position>> m_lastMove;
	std::vector<MoveAnimation> m_animations;
};