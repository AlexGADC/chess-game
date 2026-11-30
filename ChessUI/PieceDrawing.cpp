#include "PieceDrawing.h"

namespace
{
	constexpr float PIECE_OUTLINE_THICKNESS = 2.f;

	const sf::Color WHITE_PIECE_COLOR(255, 255, 255);
	const sf::Color BLACK_PIECE_COLOR(30, 30, 30);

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
		// The filled glyphs are used for both colors; the color comes from the text fill.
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
}

void DrawPieceGlyph(
	sf::RenderTarget& target,
	const sf::Font& font,
	EPieceType type,
	EColor color,
	sf::Vector2f center,
	unsigned int characterSize)
{
	const bool isWhite = color == EColor::White;

	sf::Text text(font, sf::String(GetPieceGlyph(type)), characterSize);
	text.setFillColor(isWhite ? WHITE_PIECE_COLOR : BLACK_PIECE_COLOR);
	text.setOutlineColor(isWhite ? BLACK_PIECE_COLOR : WHITE_PIECE_COLOR);
	text.setOutlineThickness(PIECE_OUTLINE_THICKNESS);

	const sf::FloatRect bounds = text.getLocalBounds();
	text.setOrigin(bounds.position + bounds.size / 2.f);
	text.setPosition(center);
	target.draw(text);
}
