#pragma once

#include "Theme.h"
#include "UIGameListener.h"

#include <SFML/Graphics.hpp>

#include <vector>

// Side panel listing every move played so far together with the time spent on that move.
class MoveHistoryView
{
public:
	MoveHistoryView(const sf::Font& font, sf::FloatRect area);

	void SetTheme(const Theme& theme);
	bool Contains(sf::Vector2i pixel) const;
	void Scroll(float wheelDelta, std::size_t totalMoves);
	void ResetScroll();

	void Draw(sf::RenderTarget& target, const std::vector<MoveRecord>& history) const;

private:
	std::size_t GetVisibleRowCount() const;
	std::size_t GetMaxScrollOffset(std::size_t totalMoves) const;
	void DrawRow(sf::RenderTarget& target, std::size_t moveIndex, const MoveRecord& record, float rowTop, bool isLatest) const;

	const sf::Font& m_font;
	sf::FloatRect m_area;
	sf::Color m_panelColor{ 30, 30, 30 };
	sf::Color m_headerColor{ 40, 40, 40 };
	sf::Color m_accentColor{ 100, 150, 80 };
	// Number of rows scrolled up from the bottom (0 = pinned to the latest moves).
	std::size_t m_scrollFromBottom = 0;
};
