#pragma once

#include <SFML/Graphics.hpp>

#include <array>

enum class ETheme
{
	Minecraft,
	Classic,
	Neon,
	Ocean
};

// Visual palette and piece asset folder shared across every screen in ChessUI.
struct Theme
{
	ETheme id;
	const char* name;
	const char* pieceFolder;

	sf::Color lightSquare;
	sf::Color darkSquare;
	sf::Color lastMove;
	sf::Color selectedSquare;
	sf::Color checkSquare;
	sf::Color moveHint;

	sf::Color backgroundBase;
	unsigned int backgroundNoiseRange;

	sf::Color playerBar;
	sf::Color turnMarker;
	sf::Color statusBar;

	sf::Color buttonFill;
	sf::Color buttonHoverFill;
	sf::Color buttonText;
	sf::Color buttonHoverText;
};

const std::array<Theme, 4>& GetAllThemes();
const Theme& GetTheme(ETheme theme);
ETheme GetNextTheme(ETheme current);
