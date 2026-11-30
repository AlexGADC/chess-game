#include "TiledBackground.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <initializer_list>

namespace
{
	constexpr float TILE_SIZE = 32.f;

	constexpr unsigned int NOISE_COLUMN_FACTOR = 73856093u;
	constexpr unsigned int NOISE_ROW_FACTOR = 19349663u;

	// Deterministic pseudo-random brightness, so a tile looks the same on every run and in every window size.
	sf::Color GetTileColor(int col, int row, sf::Color baseColor, unsigned int noiseRange)
	{
		const unsigned int noise = noiseRange > 0u
			? ((static_cast<unsigned int>(col) * NOISE_COLUMN_FACTOR) ^ (static_cast<unsigned int>(row) * NOISE_ROW_FACTOR))
				% noiseRange
			: 0u;
		const auto channel = [noise](std::uint8_t base)
		{
			return static_cast<std::uint8_t>(std::min(255u, static_cast<unsigned int>(base) + noise));
		};

		return sf::Color(channel(baseColor.r), channel(baseColor.g), channel(baseColor.b));
	}

	void AppendTile(sf::VertexArray& vertices, sf::Vector2f position, sf::Color color)
	{
		const sf::Vector2f topLeft = position;
		const sf::Vector2f topRight = position + sf::Vector2f(TILE_SIZE, 0.f);
		const sf::Vector2f bottomLeft = position + sf::Vector2f(0.f, TILE_SIZE);
		const sf::Vector2f bottomRight = position + sf::Vector2f(TILE_SIZE, TILE_SIZE);

		for (const sf::Vector2f& corner : { topLeft, topRight, bottomLeft, topRight, bottomRight, bottomLeft })
		{
			vertices.append(sf::Vertex{ corner, color });
		}
	}

	int GetTileIndex(float coordinate)
	{
		return static_cast<int>(std::floor(coordinate / TILE_SIZE));
	}
}

TiledBackground::TiledBackground()
	: m_tiles(sf::PrimitiveType::Triangles)
{
}

void TiledBackground::Cover(sf::FloatRect area)
{
	m_lastArea = area;
	m_tiles.clear();

	if (area.size.x <= 0.f || area.size.y <= 0.f)
	{
		return;
	}

	// The area can start at negative coordinates, so the tile indices can be negative too.
	const int firstCol = GetTileIndex(area.position.x);
	const int lastCol = GetTileIndex(area.position.x + area.size.x);
	const int firstRow = GetTileIndex(area.position.y);
	const int lastRow = GetTileIndex(area.position.y + area.size.y);

	for (int row = firstRow; row <= lastRow; ++row)
	{
		for (int col = firstCol; col <= lastCol; ++col)
		{
			AppendTile(m_tiles, { col * TILE_SIZE, row * TILE_SIZE }, GetTileColor(col, row, m_baseColor, m_noiseRange));
		}
	}
}

void TiledBackground::SetPalette(sf::Color baseColor, unsigned int noiseRange)
{
	m_baseColor = baseColor;
	m_noiseRange = noiseRange;
	Cover(m_lastArea);
}

void TiledBackground::Draw(sf::RenderTarget& target) const
{
	target.draw(m_tiles);
}
