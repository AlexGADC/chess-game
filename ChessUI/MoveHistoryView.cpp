#include "MoveHistoryView.h"

#include "UIDrawing.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>

namespace
{
	constexpr float HEADER_HEIGHT = 50.f;
	constexpr float ROW_HEIGHT = 34.f;
	constexpr float BORDER_THICKNESS = 2.f;
	constexpr float HORIZONTAL_PADDING = 14.f;
	constexpr float SWATCH_SIZE = 12.f;
	constexpr float SWATCH_OFFSET_X = 56.f;
	constexpr float MOVE_OFFSET_X = 78.f;

	constexpr unsigned int HEADER_FONT_SIZE = 24;
	constexpr unsigned int ROW_FONT_SIZE = 18;
	constexpr unsigned int EMPTY_FONT_SIZE = 20;

	const sf::Color BORDER_COLOR(0, 0, 0);
	const sf::Color TEXT_COLOR(245, 245, 245);
	const sf::Color MUTED_TEXT_COLOR(175, 182, 192);
	const sf::Color ALT_ROW_OVERLAY(255, 255, 255, 14);
	const sf::Color WHITE_SWATCH_COLOR(245, 245, 245);
	const sf::Color BLACK_SWATCH_COLOR(32, 32, 32);
	const sf::Color SWATCH_BORDER_COLOR(150, 155, 165);

	std::string FormatSquare(Position position)
	{
		std::string text(2, ' ');
		text[0] = static_cast<char>('a' + position.col);
		text[1] = static_cast<char>('1' + position.row);
		return text;
	}

	std::string FormatMove(Position from, Position to)
	{
		return FormatSquare(from) + "-" + FormatSquare(to);
	}

	std::string FormatDuration(float seconds)
	{
		const float clamped = std::max(0.f, seconds);
		char buffer[32];
		if (clamped < 60.f)
		{
			std::snprintf(buffer, sizeof(buffer), "%.1fs", clamped);
		}
		else
		{
			const int totalSeconds = static_cast<int>(std::floor(clamped));
			const int minutes = totalSeconds / 60;
			const int remainingSeconds = totalSeconds % 60;
			std::snprintf(buffer, sizeof(buffer), "%dm %02ds", minutes, remainingSeconds);
		}
		return buffer;
	}
}

MoveHistoryView::MoveHistoryView(const sf::Font& font, sf::FloatRect area)
	: m_font(font)
	, m_area(area)
{
}

void MoveHistoryView::SetTheme(const Theme& theme)
{
	m_panelColor = theme.playerBar;
	m_headerColor = theme.statusBar;
	m_accentColor = theme.turnMarker;
}

bool MoveHistoryView::Contains(sf::Vector2i pixel) const
{
	return m_area.contains(sf::Vector2f(pixel));
}

void MoveHistoryView::Scroll(float wheelDelta, std::size_t totalMoves)
{
	const std::size_t maxOffset = GetMaxScrollOffset(totalMoves);
	if (wheelDelta > 0.f)
	{
		m_scrollFromBottom = std::min(maxOffset, m_scrollFromBottom + 2);
	}
	else if (wheelDelta < 0.f)
	{
		m_scrollFromBottom = m_scrollFromBottom > 2 ? m_scrollFromBottom - 2 : 0;
	}
}

void MoveHistoryView::ResetScroll()
{
	m_scrollFromBottom = 0;
}

void MoveHistoryView::Draw(sf::RenderTarget& target, const std::vector<MoveRecord>& history) const
{
	DrawRectangle(target, m_area.position, m_area.size, BORDER_COLOR);

	const sf::Vector2f innerPos = m_area.position + sf::Vector2f(BORDER_THICKNESS, BORDER_THICKNESS);
	const sf::Vector2f innerSize = m_area.size - sf::Vector2f(2.f * BORDER_THICKNESS, 2.f * BORDER_THICKNESS);
	DrawRectangle(target, innerPos, innerSize, m_panelColor);

	DrawRectangle(target, innerPos, { innerSize.x, HEADER_HEIGHT }, m_headerColor);
	DrawShadowedText(
		target, m_font, "Move History", HEADER_FONT_SIZE,
		innerPos + sf::Vector2f(innerSize.x / 2.f, HEADER_HEIGHT / 2.f), TEXT_COLOR);

	const float listTop = innerPos.y + HEADER_HEIGHT;
	if (history.empty())
	{
		DrawShadowedText(
			target, m_font, "No moves yet", EMPTY_FONT_SIZE,
			{ innerPos.x + innerSize.x / 2.f, listTop + (innerSize.y - HEADER_HEIGHT) / 2.f },
			MUTED_TEXT_COLOR);
		return;
	}

	const std::size_t visibleCount = GetVisibleRowCount();
	const std::size_t clampedScroll = std::min(m_scrollFromBottom, GetMaxScrollOffset(history.size()));
	const std::size_t endIndex = history.size() - clampedScroll;
	const std::size_t startIndex = endIndex > visibleCount ? endIndex - visibleCount : 0;

	for (std::size_t index = startIndex; index < endIndex; ++index)
	{
		const float rowTop = listTop + static_cast<float>(index - startIndex) * ROW_HEIGHT;
		DrawRow(target, index, history[index], rowTop, index + 1 == history.size());
	}
}

std::size_t MoveHistoryView::GetVisibleRowCount() const
{
	const float listHeight = m_area.size.y - 2.f * BORDER_THICKNESS - HEADER_HEIGHT;
	return listHeight > 0.f ? static_cast<std::size_t>(listHeight / ROW_HEIGHT) : 0;
}

std::size_t MoveHistoryView::GetMaxScrollOffset(std::size_t totalMoves) const
{
	const std::size_t visibleCount = GetVisibleRowCount();
	return totalMoves > visibleCount ? totalMoves - visibleCount : 0;
}

void MoveHistoryView::DrawRow(
	sf::RenderTarget& target, std::size_t moveIndex, const MoveRecord& record, float rowTop, bool isLatest) const
{
	const float rowLeft = m_area.position.x + BORDER_THICKNESS;
	const float rowWidth = m_area.size.x - 2.f * BORDER_THICKNESS;
	const float centerY = rowTop + ROW_HEIGHT / 2.f;

	if (isLatest)
	{
		const sf::Color highlight(m_accentColor.r, m_accentColor.g, m_accentColor.b, 85);
		DrawRectangle(target, { rowLeft, rowTop }, { rowWidth, ROW_HEIGHT }, highlight);
	}
	else if (moveIndex % 2 == 1)
	{
		DrawRectangle(target, { rowLeft, rowTop }, { rowWidth, ROW_HEIGHT }, ALT_ROW_OVERLAY);
	}

	// Move number (1., 2., ...). Even indices are White moves, odd indices are Black moves.
	const std::size_t turnNumber = moveIndex / 2 + 1;
	sf::Text numberText(m_font, std::to_string(turnNumber) + ".", ROW_FONT_SIZE);
	numberText.setFillColor(MUTED_TEXT_COLOR);
	const sf::FloatRect numBounds = numberText.getLocalBounds();
	numberText.setOrigin({ numBounds.position.x, numBounds.position.y + numBounds.size.y / 2.f });
	numberText.setPosition({ rowLeft + HORIZONTAL_PADDING, centerY });
	target.draw(numberText);

	// Small square showing whether White or Black made the move.
	const bool isWhiteMove = moveIndex % 2 == 0;
	const sf::Vector2f swatchPos(rowLeft + SWATCH_OFFSET_X, centerY - SWATCH_SIZE / 2.f);
	DrawRectangle(target, swatchPos - sf::Vector2f(1.f, 1.f), { SWATCH_SIZE + 2.f, SWATCH_SIZE + 2.f }, SWATCH_BORDER_COLOR);
	DrawRectangle(target, swatchPos, { SWATCH_SIZE, SWATCH_SIZE }, isWhiteMove ? WHITE_SWATCH_COLOR : BLACK_SWATCH_COLOR);

	// Move text (e.g. e2-e4).
	sf::Text moveText(m_font, FormatMove(record.from, record.to), ROW_FONT_SIZE);
	moveText.setFillColor(TEXT_COLOR);
	const sf::FloatRect moveBounds = moveText.getLocalBounds();
	moveText.setOrigin({ moveBounds.position.x, moveBounds.position.y + moveBounds.size.y / 2.f });
	moveText.setPosition({ rowLeft + MOVE_OFFSET_X, centerY });
	target.draw(moveText);

	// Elapsed time for this move, right-aligned.
	sf::Text timeText(m_font, FormatDuration(record.durationSeconds), ROW_FONT_SIZE);
	timeText.setFillColor(isLatest ? TEXT_COLOR : MUTED_TEXT_COLOR);
	const sf::FloatRect timeBounds = timeText.getLocalBounds();
	timeText.setOrigin({ timeBounds.position.x + timeBounds.size.x, timeBounds.position.y + timeBounds.size.y / 2.f });
	timeText.setPosition({ rowLeft + rowWidth - HORIZONTAL_PADDING, centerY });
	target.draw(timeText);
}
