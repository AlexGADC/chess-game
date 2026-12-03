#include "PieceRenderer.h"

#include <algorithm>
#include <array>

namespace
{
	// How much of the square the tallest piece (the bishop) fills.
	constexpr float TALLEST_PIECE_SHARE = 0.94f;
	// Space left below the feet of a sprite, as a share of the square.
	constexpr float SPRITE_BOTTOM_MARGIN_SHARE = 0.03f;
	constexpr float GLYPH_SIZE_SHARE = 0.8f;
	constexpr float GLYPH_OUTLINE_THICKNESS = 2.f;

	const sf::Color WHITE_PIECE_COLOR(255, 255, 255);
	const sf::Color BLACK_PIECE_COLOR(30, 30, 30);

	constexpr std::array<EColor, 2> ALL_COLORS{ EColor::White, EColor::Black };
	constexpr std::array<EPieceType, 6> ALL_TYPES{
		EPieceType::King, EPieceType::Queen, EPieceType::Rook,
		EPieceType::Bishop, EPieceType::Knight, EPieceType::Pawn };

	// Unicode code points of the black chess symbols (U+265A to U+265F). They are written as
	// numbers, so the file stays plain ASCII and no source encoding can garble them.
	constexpr char32_t KING_GLYPH = 0x265A;
	constexpr char32_t QUEEN_GLYPH = 0x265B;
	constexpr char32_t ROOK_GLYPH = 0x265C;
	constexpr char32_t BISHOP_GLYPH = 0x265D;
	constexpr char32_t KNIGHT_GLYPH = 0x265E;
	constexpr char32_t PAWN_GLYPH = 0x265F;
	constexpr char32_t UNKNOWN_GLYPH = '?';

	char32_t GetPieceGlyph(EPieceType type)
	{
		switch (type)
		{
		case EPieceType::King:   return KING_GLYPH;
		case EPieceType::Queen:  return QUEEN_GLYPH;
		case EPieceType::Rook:   return ROOK_GLYPH;
		case EPieceType::Bishop: return BISHOP_GLYPH;
		case EPieceType::Knight: return KNIGHT_GLYPH;
		case EPieceType::Pawn:   return PAWN_GLYPH;
		}
		return UNKNOWN_GLYPH;
	}

	const char* GetColorName(EColor color)
	{
		return color == EColor::White ? "white" : "black";
	}

	const char* GetTypeName(EPieceType type)
	{
		switch (type)
		{
		case EPieceType::King:   return "king";
		case EPieceType::Queen:  return "queen";
		case EPieceType::Rook:   return "rook";
		case EPieceType::Bishop: return "bishop";
		case EPieceType::Knight: return "knight";
		case EPieceType::Pawn:   return "pawn";
		}
		return "unknown";
	}
}

PieceRenderer::PieceRenderer(const sf::Font& glyphFont, const std::string& textureFolder)
	: m_glyphFont(glyphFont)
{
	LoadTextures(textureFolder);
}

void PieceRenderer::LoadTextures(const std::string& textureFolder)
{
	m_textures.clear();
	m_tallestTextureHeight = 0.f;

	if (textureFolder.empty())
	{
		return;
	}

	for (EColor color : ALL_COLORS)
	{
		for (EPieceType type : ALL_TYPES)
		{
			sf::Texture texture;
			const std::string path = textureFolder + "/" + GetColorName(color) + "_" + GetTypeName(type) + ".png";
			if (!texture.loadFromFile(path))
			{
				continue;
			}

			// Smooth filtering and mipmaps keep the large sprites clean when they are drawn small.
			texture.setSmooth(true);
			(void)texture.generateMipmap();
			m_tallestTextureHeight = std::max(m_tallestTextureHeight, static_cast<float>(texture.getSize().y));
			m_textures.emplace(PieceKey{ color, type }, std::move(texture));
		}
	}
}

void PieceRenderer::Draw(
	sf::RenderTarget& target, EPieceType type, EColor color, sf::Vector2f squareCenter, float squareSize) const
{
	const auto texture = m_textures.find(PieceKey{ color, type });
	if (texture != m_textures.end())
	{
		DrawSprite(target, texture->second, squareCenter, squareSize);
		return;
	}

	DrawGlyph(target, type, color, squareCenter, squareSize);
}

void PieceRenderer::DrawSprite(
	sf::RenderTarget& target, const sf::Texture& texture, sf::Vector2f squareCenter, float squareSize) const
{
	const float scale = TALLEST_PIECE_SHARE * squareSize / m_tallestTextureHeight;
	const sf::Vector2f textureSize(texture.getSize());

	// The piece stands on the bottom of the square, centered horizontally.
	sf::Sprite sprite(texture);
	sprite.setScale({ scale, scale });
	sprite.setOrigin({ textureSize.x / 2.f, textureSize.y });
	sprite.setPosition(squareCenter + sf::Vector2f(0.f, squareSize / 2.f - SPRITE_BOTTOM_MARGIN_SHARE * squareSize));
	target.draw(sprite);
}

void PieceRenderer::DrawGlyph(
	sf::RenderTarget& target, EPieceType type, EColor color, sf::Vector2f squareCenter, float squareSize) const
{
	const bool isWhite = color == EColor::White;
	const auto characterSize = static_cast<unsigned int>(GLYPH_SIZE_SHARE * squareSize);

	sf::Text text(m_glyphFont, sf::String(GetPieceGlyph(type)), characterSize);
	text.setFillColor(isWhite ? WHITE_PIECE_COLOR : BLACK_PIECE_COLOR);
	text.setOutlineColor(isWhite ? BLACK_PIECE_COLOR : WHITE_PIECE_COLOR);
	text.setOutlineThickness(GLYPH_OUTLINE_THICKNESS);

	const sf::FloatRect bounds = text.getLocalBounds();
	text.setOrigin(bounds.position + bounds.size / 2.f);
	text.setPosition(squareCenter);
	target.draw(text);
}
