#include "PlayerBarView.h"

#include "UIDrawing.h"

#include <utility>

namespace
{
	constexpr unsigned int NAME_FONT_SIZE = 26;
	constexpr unsigned int MARKER_FONT_SIZE = 24;
	constexpr float HORIZONTAL_PADDING = 20.f;
	constexpr float MARKER_VERTICAL_MARGIN = 6.f;
	constexpr float MARKER_WIDTH = 140.f;

	const char* TURN_MARKER_TEXT = "To move";

	const sf::Color NAME_COLOR(255, 255, 255);
	const sf::Color MARKER_TEXT_COLOR(255, 255, 255);
}

PlayerBarView::PlayerBarView(const sf::Font& font, std::string playerName, sf::Vector2f position, sf::Vector2f size)
	: m_font(font)
	, m_playerName(std::move(playerName))
	, m_position(position)
	, m_size(size)
{
}

void PlayerBarView::Draw(sf::RenderTarget& target, bool isActive) const
{
	DrawRectangle(target, m_position, m_size, m_barColor);
	DrawPlayerName(target);
	if (isActive)
	{
		DrawTurnMarker(target);
	}
}

void PlayerBarView::SetColors(sf::Color barColor, sf::Color turnMarkerColor)
{
	m_barColor = barColor;
	m_turnMarkerColor = turnMarkerColor;
}

void PlayerBarView::DrawPlayerName(sf::RenderTarget& target) const
{
	sf::Text text(m_font, m_playerName, NAME_FONT_SIZE);
	text.setFillColor(NAME_COLOR);

	// Left-aligned, vertically centered in the bar.
	const sf::FloatRect bounds = text.getLocalBounds();
	text.setOrigin({ bounds.position.x, bounds.position.y + bounds.size.y / 2.f });
	text.setPosition(m_position + sf::Vector2f(HORIZONTAL_PADDING, m_size.y / 2.f));
	target.draw(text);
}

void PlayerBarView::DrawTurnMarker(sf::RenderTarget& target) const
{
	const sf::Vector2f markerSize(MARKER_WIDTH, m_size.y - 2.f * MARKER_VERTICAL_MARGIN);
	const sf::Vector2f markerPosition =
		m_position + sf::Vector2f(m_size.x - HORIZONTAL_PADDING - MARKER_WIDTH, MARKER_VERTICAL_MARGIN);

	DrawRectangle(target, markerPosition, markerSize, m_turnMarkerColor);
	DrawShadowedText(target, m_font, TURN_MARKER_TEXT, MARKER_FONT_SIZE, markerPosition + markerSize / 2.f, MARKER_TEXT_COLOR);
}
