#pragma once

#include "Button.h"
#include "PieceRenderer.h"
#include "Theme.h"

#include <SFML/Graphics.hpp>

#include <optional>
#include <vector>

// Dedicated screen showing visual preview cards for every theme (mini-board + sample pieces).
class ThemePickerScreen
{
public:
	ThemePickerScreen(const sf::Font& menuFont, const sf::Font& symbolFont, sf::Vector2u layoutSize);

	void SetActiveTheme(ETheme theme);
	void UpdateHover(sf::Vector2i mousePosition);

	std::optional<ETheme> GetClickedTheme(sf::Vector2i pixel) const;
	bool IsBackClicked(sf::Vector2i pixel) const;

	void Draw(sf::RenderTarget& target) const;

private:
	struct ThemeCard
	{
		ETheme theme;
		sf::FloatRect area;
		PieceRenderer previewRenderer;
	};

	void DrawCard(sf::RenderTarget& target, const ThemeCard& card, bool isActive, bool isHovered) const;
	void DrawMiniBoard(sf::RenderTarget& target, const ThemeCard& card, const Theme& palette) const;

	const sf::Font& m_menuFont;
	sf::Vector2f m_titleCenter;
	sf::Vector2f m_subtitleCenter;
	std::vector<ThemeCard> m_cards;
	Button m_backButton;
	ETheme m_activeTheme = ETheme::Minecraft;
	std::optional<std::size_t> m_hoveredCard;
};
