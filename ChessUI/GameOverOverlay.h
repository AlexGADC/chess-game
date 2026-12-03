#pragma once

#include "Button.h"
#include "EColor.h"
#include "EGameState.h"
#include "Theme.h"

#include <SFML/Graphics.hpp>

enum class EGameOverAction
{
	None,
	PlayAgain,
	MainMenu
};

// Semi-transparent modal card shown over the board when the game ends
// (checkmate, stalemate or draw), offering Play Again and Main Menu buttons.
class GameOverOverlay
{
public:
	GameOverOverlay(const sf::Font& font, sf::FloatRect boardArea);

	void SetTheme(const Theme& theme);
	void UpdateHover(sf::Vector2i mousePosition);
	EGameOverAction GetClickedAction(sf::Vector2i pixel) const;

	void Draw(sf::RenderTarget& target, EGameState state, EColor currentPlayer) const;

private:
	const sf::Font& m_font;
	sf::FloatRect m_boardArea;
	sf::FloatRect m_panelArea;
	sf::Color m_panelColor{ 40, 40, 40 };
	sf::Color m_accentColor{ 100, 150, 80 };
	Button m_playAgainButton;
	Button m_mainMenuButton;
};
