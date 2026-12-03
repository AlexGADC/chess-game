#include "ThemePickerScreen.h"

#include "UIDrawing.h"

#include <array>

namespace
{
	constexpr unsigned int TITLE_FONT_SIZE = 40;
	constexpr unsigned int SUBTITLE_FONT_SIZE = 20;
	constexpr unsigned int CARD_NAME_FONT_SIZE = 26;
	constexpr unsigned int CARD_BADGE_FONT_SIZE = 18;

	constexpr float TITLE_Y = 90.f;
	constexpr float SUBTITLE_Y = 140.f;

	constexpr float CARD_WIDTH = 310.f;
	constexpr float CARD_HEIGHT = 250.f;
	constexpr float CARD_GAP_X = 40.f;
	constexpr float CARD_GAP_Y = 30.f;
	constexpr float GRID_TOP = 185.f;
	constexpr float CARD_BORDER = 4.f;

	constexpr int PREVIEW_COLS = 4;
	constexpr int PREVIEW_ROWS = 2;
	constexpr float PREVIEW_SQUARE_SIZE = 64.f;
	constexpr float PREVIEW_TOP_MARGIN = 22.f;

	constexpr float BACK_BUTTON_WIDTH = 320.f;
	constexpr float BACK_BUTTON_HEIGHT = 60.f;
	constexpr float BACK_BUTTON_Y = 785.f;

	const sf::Color TITLE_COLOR(255, 255, 255);
	const sf::Color SUBTITLE_COLOR(205, 210, 220);
	const sf::Color IDLE_BORDER_COLOR(0, 0, 0);
	const sf::Color HOVER_BORDER_COLOR(255, 255, 255, 190);
	const sf::Color MUTED_TEXT_COLOR(175, 180, 190);

	constexpr std::array<EPieceType, PREVIEW_COLS> TOP_ROW_PIECES{
		EPieceType::King, EPieceType::Queen, EPieceType::Knight, EPieceType::Pawn };
	constexpr std::array<EPieceType, PREVIEW_COLS> BOTTOM_ROW_PIECES{
		EPieceType::Pawn, EPieceType::Knight, EPieceType::Queen, EPieceType::King };
}

ThemePickerScreen::ThemePickerScreen(const sf::Font& menuFont, const sf::Font& symbolFont, sf::Vector2u layoutSize)
	: m_menuFont(menuFont)
	, m_titleCenter(layoutSize.x / 2.f, TITLE_Y)
	, m_subtitleCenter(layoutSize.x / 2.f, SUBTITLE_Y)
	, m_backButton(
		menuFont,
		"Back",
		{ (layoutSize.x - BACK_BUTTON_WIDTH) / 2.f, BACK_BUTTON_Y },
		{ BACK_BUTTON_WIDTH, BACK_BUTTON_HEIGHT })
{
	const float gridWidth = 2.f * CARD_WIDTH + CARD_GAP_X;
	const float gridLeft = (layoutSize.x - gridWidth) / 2.f;

	const auto& themes = GetAllThemes();
	m_cards.reserve(themes.size());
	for (std::size_t index = 0; index < themes.size(); ++index)
	{
		const std::size_t col = index % 2;
		const std::size_t row = index / 2;
		const sf::Vector2f position(
			gridLeft + static_cast<float>(col) * (CARD_WIDTH + CARD_GAP_X),
			GRID_TOP + static_cast<float>(row) * (CARD_HEIGHT + CARD_GAP_Y));

		m_cards.push_back(ThemeCard{
			themes[index].id,
			sf::FloatRect(position, { CARD_WIDTH, CARD_HEIGHT }),
			PieceRenderer(symbolFont, themes[index].pieceFolder)
		});
	}
}

void ThemePickerScreen::SetActiveTheme(ETheme theme)
{
	m_activeTheme = theme;
	const Theme& palette = GetTheme(theme);
	m_backButton.SetColors(palette.buttonFill, palette.buttonHoverFill, palette.buttonText, palette.buttonHoverText);
}

void ThemePickerScreen::UpdateHover(sf::Vector2i mousePosition)
{
	m_hoveredCard.reset();
	for (std::size_t index = 0; index < m_cards.size(); ++index)
	{
		if (m_cards[index].area.contains(sf::Vector2f(mousePosition)))
		{
			m_hoveredCard = index;
			break;
		}
	}
	m_backButton.UpdateHover(mousePosition);
}

std::optional<ETheme> ThemePickerScreen::GetClickedTheme(sf::Vector2i pixel) const
{
	for (const ThemeCard& card : m_cards)
	{
		if (card.area.contains(sf::Vector2f(pixel)))
		{
			return card.theme;
		}
	}
	return std::nullopt;
}

bool ThemePickerScreen::IsBackClicked(sf::Vector2i pixel) const
{
	return m_backButton.Contains(pixel);
}

void ThemePickerScreen::Draw(sf::RenderTarget& target) const
{
	DrawShadowedText(target, m_menuFont, "Themes", TITLE_FONT_SIZE, m_titleCenter, TITLE_COLOR);
	DrawShadowedText(target, m_menuFont, "Choose board & piece style", SUBTITLE_FONT_SIZE, m_subtitleCenter, SUBTITLE_COLOR);

	for (std::size_t index = 0; index < m_cards.size(); ++index)
	{
		const bool isActive = m_cards[index].theme == m_activeTheme;
		const bool isHovered = m_hoveredCard == index;
		DrawCard(target, m_cards[index], isActive, isHovered);
	}

	m_backButton.Draw(target);
}

void ThemePickerScreen::DrawCard(sf::RenderTarget& target, const ThemeCard& card, bool isActive, bool isHovered) const
{
	const Theme& palette = GetTheme(card.theme);

	sf::Color borderColor = IDLE_BORDER_COLOR;
	if (isActive)
	{
		borderColor = palette.turnMarker;
	}
	else if (isHovered)
	{
		borderColor = HOVER_BORDER_COLOR;
	}

	DrawRectangle(target, card.area.position, card.area.size, borderColor);

	const sf::Vector2f innerPos = card.area.position + sf::Vector2f(CARD_BORDER, CARD_BORDER);
	const sf::Vector2f innerSize = card.area.size - sf::Vector2f(2.f * CARD_BORDER, 2.f * CARD_BORDER);
	DrawRectangle(target, innerPos, innerSize, palette.playerBar);

	DrawMiniBoard(target, card, palette);

	const float centerX = card.area.position.x + card.area.size.x / 2.f;
	const float nameY = card.area.position.y + PREVIEW_TOP_MARGIN + PREVIEW_ROWS * PREVIEW_SQUARE_SIZE + 34.f;
	DrawShadowedText(target, m_menuFont, palette.name, CARD_NAME_FONT_SIZE, { centerX, nameY }, TITLE_COLOR);

	const float badgeY = nameY + 34.f;
	if (isActive)
	{
		DrawShadowedText(target, m_menuFont, "Active", CARD_BADGE_FONT_SIZE, { centerX, badgeY }, palette.turnMarker);
	}
	else
	{
		DrawShadowedText(target, m_menuFont, "Click to select", CARD_BADGE_FONT_SIZE, { centerX, badgeY }, MUTED_TEXT_COLOR);
	}
}

void ThemePickerScreen::DrawMiniBoard(sf::RenderTarget& target, const ThemeCard& card, const Theme& palette) const
{
	const float boardWidth = PREVIEW_COLS * PREVIEW_SQUARE_SIZE;
	const sf::Vector2f boardOrigin(
		card.area.position.x + (card.area.size.x - boardWidth) / 2.f,
		card.area.position.y + PREVIEW_TOP_MARGIN);

	for (int row = 0; row < PREVIEW_ROWS; ++row)
	{
		for (int col = 0; col < PREVIEW_COLS; ++col)
		{
			sf::Color squareColor = (row + col) % 2 == 0 ? palette.lightSquare : palette.darkSquare;
			if (row == 1 && col == 1)
			{
				squareColor = palette.selectedSquare;
			}
			else if (row == 0 && col == 2)
			{
				squareColor = palette.lastMove;
			}

			const sf::Vector2f squarePos = boardOrigin + sf::Vector2f(col * PREVIEW_SQUARE_SIZE, row * PREVIEW_SQUARE_SIZE);
			DrawRectangle(target, squarePos, { PREVIEW_SQUARE_SIZE, PREVIEW_SQUARE_SIZE }, squareColor);

			const sf::Vector2f squareCenter = squarePos + sf::Vector2f(PREVIEW_SQUARE_SIZE / 2.f, PREVIEW_SQUARE_SIZE / 2.f);
			const EColor pieceColor = row == 0 ? EColor::Black : EColor::White;
			const EPieceType pieceType = row == 0 ? TOP_ROW_PIECES[col] : BOTTOM_ROW_PIECES[col];
			card.previewRenderer.Draw(target, pieceType, pieceColor, squareCenter, PREVIEW_SQUARE_SIZE);
		}
	}
}
