#include "Theme.h"

namespace
{
	const std::array<Theme, 4> THEMES{
		Theme{
			ETheme::Minecraft,
			"Minecraft",
			"assets/pieces",
			sf::Color(240, 217, 181),
			sf::Color(181, 136, 99),
			sf::Color(205, 210, 106),
			sf::Color(130, 151, 105),
			sf::Color(220, 70, 70),
			sf::Color(20, 85, 30, 130),
			sf::Color(60, 42, 30),
			24u,
			sf::Color(30, 30, 30),
			sf::Color(100, 150, 80),
			sf::Color(40, 40, 40),
			sf::Color(111, 111, 111),
			sf::Color(100, 110, 170),
			sf::Color(255, 255, 255),
			sf::Color(255, 255, 160)
		},
		Theme{
			ETheme::Classic,
			"Classic Wood",
			"assets/pieces/classic",
			sf::Color(245, 228, 198),
			sf::Color(150, 96, 56),
			sf::Color(218, 188, 92),
			sf::Color(178, 138, 72),
			sf::Color(210, 55, 55),
			sf::Color(55, 32, 16, 135),
			sf::Color(44, 28, 18),
			14u,
			sf::Color(34, 22, 14),
			sf::Color(168, 116, 56),
			sf::Color(42, 28, 18),
			sf::Color(92, 62, 40),
			sf::Color(138, 94, 58),
			sf::Color(255, 248, 235),
			sf::Color(255, 232, 165)
		},
		Theme{
			ETheme::Neon,
			"Cyber Neon",
			"assets/pieces/neon",
			sf::Color(58, 52, 86),
			sf::Color(30, 26, 48),
			sf::Color(0, 180, 216, 185),
			sf::Color(214, 48, 168),
			sf::Color(255, 46, 99),
			sf::Color(0, 245, 212, 175),
			sf::Color(14, 12, 26),
			12u,
			sf::Color(18, 14, 34),
			sf::Color(0, 188, 212),
			sf::Color(22, 18, 40),
			sf::Color(46, 36, 78),
			sf::Color(178, 38, 148),
			sf::Color(235, 245, 255),
			sf::Color(120, 255, 245)
		},
		Theme{
			ETheme::Ocean,
			"Ocean",
			"assets/pieces/ocean",
			sf::Color(222, 234, 242),
			sf::Color(88, 132, 162),
			sf::Color(110, 198, 214),
			sf::Color(56, 148, 184),
			sf::Color(224, 72, 86),
			sf::Color(18, 66, 98, 135),
			sf::Color(16, 32, 46),
			12u,
			sf::Color(14, 28, 42),
			sf::Color(46, 148, 184),
			sf::Color(20, 36, 52),
			sf::Color(38, 72, 98),
			sf::Color(56, 128, 166),
			sf::Color(240, 248, 255),
			sf::Color(195, 248, 255)
		}
	};
}

const std::array<Theme, 4>& GetAllThemes()
{
	return THEMES;
}

const Theme& GetTheme(ETheme theme)
{
	for (const Theme& entry : THEMES)
	{
		if (entry.id == theme)
		{
			return entry;
		}
	}
	return THEMES.front();
}

ETheme GetNextTheme(ETheme current)
{
	for (std::size_t i = 0; i < THEMES.size(); ++i)
	{
		if (THEMES[i].id == current)
		{
			return THEMES[(i + 1) % THEMES.size()].id;
		}
	}
	return THEMES.front().id;
}
