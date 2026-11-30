#include "PromotionPickerView.h"

#include "PieceDrawing.h"
#include "UIDrawing.h"

namespace
{
	constexpr float CHOICE_SIZE = 110.f;
	constexpr float CHOICE_SPACING = 15.f;
	constexpr float TITLE_HEIGHT = 60.f;
	constexpr unsigned int TITLE_FONT_SIZE = 28;
	constexpr unsigned int PIECE_FONT_SIZE = 88;

	const char* TITLE_TEXT = "Promote pawn to:";

	const sf::Color BOARD_DIMMING_COLOR(0, 0, 0, 120);
	const sf::Color PANEL_COLOR(40, 40, 40);
	const sf::Color CHOICE_COLOR(181, 136, 99);
	const sf::Color HOVERED_CHOICE_COLOR(205, 210, 106);
	const sf::Color TITLE_COLOR(255, 255, 255);
}

PromotionPickerView::PromotionPickerView(const sf::Font& pieceFont, const sf::Font& textFont, sf::FloatRect boardArea)
	: m_pieceFont(pieceFont)
	, m_textFont(textFont)
	, m_boardArea(boardArea)
{
	const float choiceCount = static_cast<float>(CHOICES.size());
	const sf::Vector2f panelSize(
		choiceCount * CHOICE_SIZE + (choiceCount + 1.f) * CHOICE_SPACING,
		TITLE_HEIGHT + CHOICE_SIZE + CHOICE_SPACING);
	const sf::Vector2f boardCenter = boardArea.position + boardArea.size / 2.f;

	m_panelArea = sf::FloatRect(boardCenter - panelSize / 2.f, panelSize);
}

void PromotionPickerView::UpdateHover(sf::Vector2i mousePosition)
{
	m_hoveredChoice = FindChoice(mousePosition);
}

std::optional<EPieceType> PromotionPickerView::GetClickedType(sf::Vector2i pixel) const
{
	if (const std::optional<std::size_t> choice = FindChoice(pixel))
	{
		return CHOICES[*choice];
	}
	return std::nullopt;
}

void PromotionPickerView::Draw(sf::RenderTarget& target, EColor color) const
{
	// Dims the board, so it is clear that the game waits for this choice.
	DrawRectangle(target, m_boardArea.position, m_boardArea.size, BOARD_DIMMING_COLOR);
	DrawRectangle(target, m_panelArea.position, m_panelArea.size, PANEL_COLOR);

	const sf::Vector2f titleCenter = m_panelArea.position + sf::Vector2f(m_panelArea.size.x / 2.f, TITLE_HEIGHT / 2.f);
	DrawShadowedText(target, m_textFont, TITLE_TEXT, TITLE_FONT_SIZE, titleCenter, TITLE_COLOR);

	for (std::size_t index = 0; index < CHOICES.size(); ++index)
	{
		const sf::FloatRect area = GetChoiceArea(index);
		DrawRectangle(target, area.position, area.size, m_hoveredChoice == index ? HOVERED_CHOICE_COLOR : CHOICE_COLOR);
		DrawPieceGlyph(target, m_pieceFont, CHOICES[index], color, area.position + area.size / 2.f, PIECE_FONT_SIZE);
	}
}

sf::FloatRect PromotionPickerView::GetChoiceArea(std::size_t index) const
{
	const sf::Vector2f position = m_panelArea.position + sf::Vector2f(
		CHOICE_SPACING + static_cast<float>(index) * (CHOICE_SIZE + CHOICE_SPACING),
		TITLE_HEIGHT);
	return sf::FloatRect(position, { CHOICE_SIZE, CHOICE_SIZE });
}

std::optional<std::size_t> PromotionPickerView::FindChoice(sf::Vector2i pixel) const
{
	for (std::size_t index = 0; index < CHOICES.size(); ++index)
	{
		if (GetChoiceArea(index).contains(sf::Vector2f(pixel)))
		{
			return index;
		}
	}
	return std::nullopt;
}
