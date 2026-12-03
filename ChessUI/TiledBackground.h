#pragma once

#include <SFML/Graphics.hpp>

// The dirt-like tile pattern drawn behind every screen (Minecraft style).
class TiledBackground
{
public:
	TiledBackground();

	// Rebuilds the tiles so they fill `area`, given in the same coordinates the screens are drawn in.
	void Cover(sf::FloatRect area);
	void SetPalette(sf::Color baseColor, unsigned int noiseRange);

	void Draw(sf::RenderTarget& target) const;

private:
	sf::VertexArray m_tiles;
	sf::FloatRect m_lastArea;
	sf::Color m_baseColor{ 60, 42, 30 };
	unsigned int m_noiseRange = 24u;
};
