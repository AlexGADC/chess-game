#pragma once

#include <SFML/Graphics.hpp>

#include <string>

// A horizontal bar for one player: the name on the left and, while it is that player's turn,
// a "To move" marker on the right.
class PlayerBarView
{
public:
	PlayerBarView(const sf::Font& font, std::string playerName, sf::Vector2f position, sf::Vector2f size);

	// `isActive` is true for the player who is to move.
	void Draw(sf::RenderTarget& target, bool isActive) const;

private:
	void DrawPlayerName(sf::RenderTarget& target) const;
	void DrawTurnMarker(sf::RenderTarget& target) const;

	const sf::Font& m_font;
	std::string m_playerName;
	sf::Vector2f m_position;
	sf::Vector2f m_size;
};
