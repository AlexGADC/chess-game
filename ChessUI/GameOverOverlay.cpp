#include "GameOverOverlay.h"

#include "UIDrawing.h"

#include <string>

namespace
{
	constexpr float PANEL_WIDTH = 480.f;
	constexpr float PANEL_HEIGHT = 250.f;
	constexpr float PANEL_BORDER = 4.f;
	constexpr float BUTTON_WIDTH = 200.f;
	constexpr float BUTTON_HEIGHT = 54.f;
	constexpr float BUTTON_GAP = 24.f;
	constexpr float BUTTON_BOTTOM_MARGIN = 28.f;
	constexpr float TITLE_OFFSET_Y = 56.f;
	constexpr float SUBTITLE_OFFSET_Y = 110.f;

	constexpr unsigned int TITLE_FONT_SIZE = 38;
	constexpr unsigned int SUBTITLE_FONT_SIZE = 22;

	const sf::Color BOARD_DIMMING_COLOR(0, 0, 0, 145);
	const sf::Color TITLE_COLOR(255, 255, 255);
	const sf::Color SUBTITLE_COLOR(220, 224, 232);

	sf::FloatRect ComputePanelArea(sf::FloatRect boardArea)
	{
		const sf::Vector2f panelSize(PANEL_WIDTH, PANEL_HEIGHT);
		const sf::Vector2f boardCenter = boardArea.position + boardArea.size / 2.f;
		return sf::FloatRect(boardCenter - panelSize / 2.f, panelSize);
	}

	sf::Vector2f ComputeButtonPosition(sf::FloatRect panelArea, bool isLeftButton)
	{
		const float totalWidth = 2.f * BUTTON_WIDTH + BUTTON_GAP;
		const float left = panelArea.position.x + (panelArea.size.x - totalWidth) / 2.f;
		const float x = isLeftButton ? left : left + BUTTON_WIDTH + BUTTON_GAP;
		const float y = panelArea.position.y + panelArea.size.y - BUTTON_HEIGHT - BUTTON_BOTTOM_MARGIN;
		return { x, y };
	}

	std::string BuildTitle(EGameState state)
	{
		switch (state)
		{
		case EGameState::Checkmate: return "Checkmate!";
		case EGameState::Stalemate: return "Stalemate";
		case EGameState::Draw:      return "Draw";
		default:                    return "Game Over";
		}
	}

	std::string BuildSubtitle(EGameState state, EColor currentPlayer)
	{
		switch (state)
		{
		case EGameState::Checkmate:
		{
			// After checkmate, the side to move is the one that was mated.
			const char* winner = currentPlayer == EColor::White ? "Black" : "White";
			return std::string(winner) + " wins the game";
		}
		case EGameState::Stalemate:
			return "No legal moves remaining";
		case EGameState::Draw:
			return "Game ended in a draw";
		default:
			return {};
		}
	}
}

GameOverOverlay::GameOverOverlay(const sf::Font& font, sf::FloatRect boardArea)
	: m_font(font)
	, m_boardArea(boardArea)
	, m_panelArea(ComputePanelArea(boardArea))
	, m_playAgainButton(font, "Play Again", ComputeButtonPosition(m_panelArea, true), { BUTTON_WIDTH, BUTTON_HEIGHT })
	, m_mainMenuButton(font, "Main Menu", ComputeButtonPosition(m_panelArea, false), { BUTTON_WIDTH, BUTTON_HEIGHT })
{
}

void GameOverOverlay::SetTheme(const Theme& theme)
{
	m_panelColor = theme.statusBar;
	m_accentColor = theme.turnMarker;
	m_playAgainButton.SetColors(theme.buttonFill, theme.buttonHoverFill, theme.buttonText, theme.buttonHoverText);
	m_mainMenuButton.SetColors(theme.buttonFill, theme.buttonHoverFill, theme.buttonText, theme.buttonHoverText);
}

void GameOverOverlay::UpdateHover(sf::Vector2i mousePosition)
{
	m_playAgainButton.UpdateHover(mousePosition);
	m_mainMenuButton.UpdateHover(mousePosition);
}

EGameOverAction GameOverOverlay::GetClickedAction(sf::Vector2i pixel) const
{
	if (m_playAgainButton.Contains(pixel))
	{
		return EGameOverAction::PlayAgain;
	}
	if (m_mainMenuButton.Contains(pixel))
	{
		return EGameOverAction::MainMenu;
	}
	return EGameOverAction::None;
}

void GameOverOverlay::Draw(sf::RenderTarget& target, EGameState state, EColor currentPlayer) const
{
	DrawRectangle(target, m_boardArea.position, m_boardArea.size, BOARD_DIMMING_COLOR);
	DrawRectangle(target, m_panelArea.position, m_panelArea.size, m_accentColor);

	const sf::Vector2f innerPos = m_panelArea.position + sf::Vector2f(PANEL_BORDER, PANEL_BORDER);
	const sf::Vector2f innerSize = m_panelArea.size - sf::Vector2f(2.f * PANEL_BORDER, 2.f * PANEL_BORDER);
	DrawRectangle(target, innerPos, innerSize, m_panelColor);

	const float centerX = m_panelArea.position.x + m_panelArea.size.x / 2.f;
	DrawShadowedText(
		target, m_font, BuildTitle(state), TITLE_FONT_SIZE,
		{ centerX, m_panelArea.position.y + TITLE_OFFSET_Y }, TITLE_COLOR);
	DrawShadowedText(
		target, m_font, BuildSubtitle(state, currentPlayer), SUBTITLE_FONT_SIZE,
		{ centerX, m_panelArea.position.y + SUBTITLE_OFFSET_Y }, SUBTITLE_COLOR);

	m_playAgainButton.Draw(target);
	m_mainMenuButton.Draw(target);
}
