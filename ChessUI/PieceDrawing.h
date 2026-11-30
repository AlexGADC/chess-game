#pragma once

#include "EColor.h"
#include "EPieceType.h"

#include <SFML/Graphics.hpp>

// Draws a chess piece as a font glyph centered on `center`, in the piece's color with an outline.
// Shared by the board and the promotion picker, so pieces look the same everywhere.
void DrawPieceGlyph(
	sf::RenderTarget& target,
	const sf::Font& font,
	EPieceType type,
	EColor color,
	sf::Vector2f center,
	unsigned int characterSize);
