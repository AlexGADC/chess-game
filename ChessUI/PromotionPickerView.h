#pragma once

#include "EColor.h"
#include "EPieceType.h"
#include "PieceRenderer.h"

#include <SFML/Graphics.hpp>

#include <array>
#include <optional>

// A panel shown over the board while a pawn waits for promotion: one square for each piece the
// pawn can become. It only reports which piece was clicked; App passes the choice to IGame.
class PromotionPickerView
{
public:
	// `boardArea` is the part of the screen covered by the board; the panel is centered on it.
	PromotionPickerView(const PieceRenderer& pieceRenderer, const sf::Font& textFont, sf::FloatRect boardArea);

	void UpdateHover(sf::Vector2i mousePosition);
	void SetColors(sf::Color panelColor, sf::Color choiceColor, sf::Color hoveredChoiceColor);

	// Returns nullopt when the click did not hit any of the pieces.
	std::optional<EPieceType> GetClickedType(sf::Vector2i pixel) const;

	// The pieces are drawn in `color`, the color of the pawn that is promoted.
	void Draw(sf::RenderTarget& target, EColor color) const;

private:
	static constexpr std::array<EPieceType, 4> CHOICES{
		EPieceType::Queen, EPieceType::Rook, EPieceType::Bishop, EPieceType::Knight };

	sf::FloatRect GetChoiceArea(std::size_t index) const;
	std::optional<std::size_t> FindChoice(sf::Vector2i pixel) const;

	const PieceRenderer& m_pieceRenderer;
	const sf::Font& m_textFont;
	sf::FloatRect m_boardArea;
	sf::FloatRect m_panelArea;
	sf::Color m_panelColor{ 40, 40, 40 };
	sf::Color m_choiceColor{ 181, 136, 99 };
	sf::Color m_hoveredChoiceColor{ 205, 210, 106 };
	std::optional<std::size_t> m_hoveredChoice;
};
