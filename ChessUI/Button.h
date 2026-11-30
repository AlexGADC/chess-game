#pragma once

#include <SFML/Graphics.hpp>

#include <string>

// A Minecraft-style button: gray bevelled rectangle that lights up on hover.
class Button
{
public:
	Button(const sf::Font& font, std::string label, sf::Vector2f position, sf::Vector2f size);

	void UpdateHover(sf::Vector2i mousePosition);
	bool Contains(sf::Vector2i pixel) const;
	void SetLabel(std::string label);
	void SetColors(sf::Color fill, sf::Color hoverFill, sf::Color text, sf::Color hoverText);

	void Draw(sf::RenderTarget& target) const;

private:
	const sf::Font& m_font;
	std::string m_label;
	sf::Vector2f m_position;
	sf::Vector2f m_size;
	sf::Color m_fillColor{ 111, 111, 111 };
	sf::Color m_hoverFillColor{ 100, 110, 170 };
	sf::Color m_textColor{ 255, 255, 255 };
	sf::Color m_hoverTextColor{ 255, 255, 160 };
	bool m_isHovered = false;
};