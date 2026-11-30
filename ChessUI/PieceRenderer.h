#pragma once

#include "EColor.h"
#include "EPieceType.h"

#include <SFML/Graphics.hpp>

#include <map>
#include <string>
#include <utility>

// Draws chess pieces with the Minecraft-style sprites from `textureFolder`
// ("<color>_<piece>.png", for example "white_king.png"). A piece whose image cannot be loaded
// is drawn as a font glyph instead, so the game still works without the image files.
// Shared by the board and the promotion picker, so pieces look the same everywhere.
class PieceRenderer
{
public:
	PieceRenderer(const sf::Font& glyphFont, const std::string& textureFolder);

	// Reloads piece PNGs from `textureFolder`; any missing piece falls back to font glyphs.
	void LoadTextures(const std::string& textureFolder);

	// Draws the piece standing in the square of side `squareSize` centered on `squareCenter`.
	void Draw(sf::RenderTarget& target, EPieceType type, EColor color, sf::Vector2f squareCenter, float squareSize) const;

private:
	using PieceKey = std::pair<EColor, EPieceType>;

	void DrawSprite(sf::RenderTarget& target, const sf::Texture& texture, sf::Vector2f squareCenter, float squareSize) const;
	void DrawGlyph(sf::RenderTarget& target, EPieceType type, EColor color, sf::Vector2f squareCenter, float squareSize) const;

	const sf::Font& m_glyphFont;
	std::map<PieceKey, sf::Texture> m_textures;
	// The tallest sprite fills the same share of a square for every piece, so a pawn stays
	// smaller than a king, like on a real board.
	float m_tallestTextureHeight = 0.f;
};
