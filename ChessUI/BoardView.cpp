#include "BoardView.h"

#include <algorithm>

namespace
{
	constexpr int BOARD_SIZE = 8;
	constexpr float MOVE_HINT_RADIUS = 14.f;
	constexpr float MOVE_ANIMATION_DURATION = 0.18f;
	constexpr unsigned int COORDINATE_FONT_SIZE = 18;
	constexpr float COORDINATE_MARGIN = 6.f;

	float EaseOutCubic(float t)
	{
		const float clamped = std::clamp(t, 0.f, 1.f);
		const float inv = 1.f - clamped;
		return 1.f - inv * inv * inv;
	}
}

BoardView::BoardView(const PieceRenderer& pieceRenderer, const sf::Font& coordinateFont, sf::Vector2f origin)
	: m_pieceRenderer(pieceRenderer)
	, m_coordinateFont(coordinateFont)
	, m_origin(origin)
{
}

void BoardView::SetSelection(std::optional<Position> selected, PositionList possibleMoves)
{
	m_selected = selected;
	m_possibleMoves = std::move(possibleMoves);
}

void BoardView::SetLastMove(std::optional<std::pair<Position, Position>> lastMove)
{
	m_lastMove = lastMove;
}

void BoardView::SetTheme(const Theme& theme)
{
	m_theme = theme;
}

void BoardView::StartMoveAnimation(EPieceType type, EColor color, Position from, Position to)
{
	m_animations.push_back(MoveAnimation{ type, color, from, to, 0.f, MOVE_ANIMATION_DURATION });
}

void BoardView::ClearAnimations()
{
	m_animations.clear();
}

void BoardView::Update(float deltaSeconds)
{
	for (MoveAnimation& animation : m_animations)
	{
		animation.elapsed += deltaSeconds;
	}

	m_animations.erase(
		std::remove_if(
			m_animations.begin(),
			m_animations.end(),
			[](const MoveAnimation& animation) { return animation.elapsed >= animation.duration; }),
		m_animations.end());
}

void BoardView::Draw(sf::RenderTarget& target, const IGame& game) const
{
	DrawCoordinates(target);

	for (int row = 0; row < BOARD_SIZE; ++row)
	{
		for (int col = 0; col < BOARD_SIZE; ++col)
		{
			const bool isLightSquare = (row + col) % 2 == 1;
			DrawSquare(target, Position{ row, col }, isLightSquare ? m_theme.lightSquare : m_theme.darkSquare);
		}
	}

	if (m_lastMove)
	{
		DrawSquare(target, m_lastMove->first, m_theme.lastMove);
		DrawSquare(target, m_lastMove->second, m_theme.lastMove);
	}

	if (m_selected)
	{
		DrawSquare(target, *m_selected, m_theme.selectedSquare);
	}

	const EGameState state = game.GetState();
	if (state == EGameState::Check || state == EGameState::Checkmate)
	{
		if (const auto king = FindKing(game, game.GetCurrentPlayer()))
		{
			DrawSquare(target, *king, m_theme.checkSquare);
		}
	}

	DrawCoordinates(target);

	for (int row = 0; row < BOARD_SIZE; ++row)
	{
		for (int col = 0; col < BOARD_SIZE; ++col)
		{
			const Position position{ row, col };
			if (IsAnimatedDestination(position))
			{
				continue;
			}
			if (const IPieceInfoPtr piece = game.GetPieceInfo(position))
			{
				DrawPiece(target, position, *piece);
			}
		}
	}

	for (const MoveAnimation& animation : m_animations)
	{
		DrawAnimatedPiece(target, animation);
	}

	for (const Position& move : m_possibleMoves)
	{
		DrawMoveHint(target, move);
	}
}

std::optional<Position> BoardView::PixelToPosition(sf::Vector2i pixel) const
{
	const sf::Vector2f boardPoint = sf::Vector2f(pixel) - m_origin;
	if (boardPoint.x < 0.f || boardPoint.y < 0.f)
	{
		return std::nullopt;
	}

	const int col = static_cast<int>(boardPoint.x / SQUARE_SIZE);
	const int rowFromTop = static_cast<int>(boardPoint.y / SQUARE_SIZE);
	if (col >= BOARD_SIZE || rowFromTop >= BOARD_SIZE)
	{
		return std::nullopt;
	}

	return Position{ BOARD_SIZE - 1 - rowFromTop, col };
}

sf::Vector2f BoardView::PositionToPixel(Position position) const
{
	return m_origin + sf::Vector2f(position.col * SQUARE_SIZE, (BOARD_SIZE - 1 - position.row) * SQUARE_SIZE);
}

sf::Vector2f BoardView::PositionToCenter(Position position) const
{
	return PositionToPixel(position) + sf::Vector2f(SQUARE_SIZE / 2.f, SQUARE_SIZE / 2.f);
}

bool BoardView::IsAnimatedDestination(Position position) const
{
	return std::any_of(
		m_animations.begin(),
		m_animations.end(),
		[position](const MoveAnimation& animation) { return animation.to == position; });
}

void BoardView::DrawSquare(sf::RenderTarget& target, Position position, sf::Color color) const
{
	sf::RectangleShape square({ SQUARE_SIZE, SQUARE_SIZE });
	square.setPosition(PositionToPixel(position));
	square.setFillColor(color);
	target.draw(square);
}

void BoardView::DrawCoordinates(sf::RenderTarget& target) const
{
	for (int row = 0; row < BOARD_SIZE; ++row)
	{
		const Position position{ row, 0 };
		const bool isLightSquare = (row + 0) % 2 == 1;
		sf::Text rankText(m_coordinateFont, std::string(1, static_cast<char>('1' + row)), COORDINATE_FONT_SIZE);
		rankText.setFillColor(isLightSquare ? m_theme.darkSquare : m_theme.lightSquare);

		const sf::FloatRect bounds = rankText.getLocalBounds();
		rankText.setOrigin(bounds.position);
		rankText.setPosition(PositionToPixel(position) + sf::Vector2f(COORDINATE_MARGIN, COORDINATE_MARGIN));
		target.draw(rankText);
	}

	for (int col = 0; col < BOARD_SIZE; ++col)
	{
		const Position position{ 0, col };
		const bool isLightSquare = (0 + col) % 2 == 1;
		sf::Text fileText(m_coordinateFont, std::string(1, static_cast<char>('a' + col)), COORDINATE_FONT_SIZE);
		fileText.setFillColor(isLightSquare ? m_theme.darkSquare : m_theme.lightSquare);

		const sf::FloatRect bounds = fileText.getLocalBounds();
		fileText.setOrigin(bounds.position + bounds.size);
		fileText.setPosition(
			PositionToPixel(position) + sf::Vector2f(SQUARE_SIZE - COORDINATE_MARGIN, SQUARE_SIZE - COORDINATE_MARGIN));
		target.draw(fileText);
	}
}

void BoardView::DrawPiece(sf::RenderTarget& target, Position position, const IPieceInfo& piece) const
{
	m_pieceRenderer.Draw(target, piece.GetType(), piece.GetColor(), PositionToCenter(position), SQUARE_SIZE);
}

void BoardView::DrawAnimatedPiece(sf::RenderTarget& target, const MoveAnimation& animation) const
{
	const float progress = EaseOutCubic(animation.elapsed / animation.duration);
	const sf::Vector2f start = PositionToCenter(animation.from);
	const sf::Vector2f end = PositionToCenter(animation.to);
	const sf::Vector2f currentCenter = start + (end - start) * progress;

	m_pieceRenderer.Draw(target, animation.type, animation.color, currentCenter, SQUARE_SIZE);
}

void BoardView::DrawMoveHint(sf::RenderTarget& target, Position position) const
{
	sf::CircleShape hint(MOVE_HINT_RADIUS);
	hint.setOrigin({ MOVE_HINT_RADIUS, MOVE_HINT_RADIUS });
	hint.setPosition(PositionToCenter(position));
	hint.setFillColor(m_theme.moveHint);
	target.draw(hint);
}

std::optional<Position> BoardView::FindKing(const IGame& game, EColor color) const
{
	DrawCoordinates(target);

	for (int row = 0; row < BOARD_SIZE; ++row)
	{
		for (int col = 0; col < BOARD_SIZE; ++col)
		{
			const Position position{ row, col };
			const IPieceInfoPtr piece = game.GetPieceInfo(position);
			if (piece && piece->GetType() == EPieceType::King && piece->GetColor() == color)
			{
				return position;
			}
		}
	}
	return std::nullopt;
}