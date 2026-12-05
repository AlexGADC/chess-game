#pragma once

// API from ChessLogic - only interface, no implementation details
#include "ChessLogicAPI.h"

// UI components
#include "BoardView.h"
#include "Button.h"
#include "GameOverOverlay.h"
#include "MenuScreen.h"
#include "MoveHistoryView.h"
#include "PieceRenderer.h"
#include "PlayerBarView.h"
#include "PromotionPickerView.h"
#include "Theme.h"
#include "ThemePickerScreen.h"
#include "TiledBackground.h"
#include "UIGameListener.h"

#include <SFML/Graphics.hpp>

#include <memory>
#include <optional>
#include <string>

// The window of the game: menus, board, player bars and status bar. It only shows the game and
// passes the player's clicks to IGame; all chess rules live in ChessLogic.
class App
{
public:
	explicit App(IGamePtr game);

	void Run();

private:
	enum class EScreen
	{
		MainMenu,
		Settings,
		Themes,
		Playing
	};

	// (Re)creates the window in the current mode (windowed or fullscreen).
	void OpenWindow();
	// Centers the fixed logical layout in the window at the largest scale that fits,
	// and makes the background fill whatever is left around it.
	void ApplyLayoutView();
	void ToggleFullscreen();
	void ApplyTheme(ETheme theme);
	void CycleTheme();
	void OpenThemes(EScreen returnScreen);
	// Converts a window pixel to a point in the logical layout that all screens are drawn in.
	sf::Vector2i ToLogicalPoint(sf::Vector2i pixel) const;

	void HandleEvents();
	void HandleLeftClick(sf::Vector2i point);
	void HandleKeyPress(sf::Keyboard::Key key);

	// Returns nullptr when the current screen is not a menu.
	MenuScreen* GetActiveMenu();
	void ApplyMenuAction(EMenuAction action);

	void StartGame();
	void RestartGame();
	void ExitToMainMenu();

	void HandleBoardClick(sf::Vector2i point);
	void HandleGameKeyPress(sf::Keyboard::Key key);
	void SelectOwnPiece(Position position);
	void ClearSelection();
	void TryMove(Position from, Position to);
	void TryPromote(EPieceType type);

	void Render();
	void RenderGame(sf::Vector2i mousePoint);
	void DrawStatusBar();
	std::string BuildStatusText() const;

	// Declaration order matters: members are initialized top to bottom.
	IGamePtr m_game;
	std::shared_ptr<UIGameListener> m_listener; // IGame keeps only a weak_ptr, so we must own it.
	sf::RenderWindow m_window;
	sf::Font m_symbolFont; // chess piece glyphs and in-game text
	sf::Font m_menuFont;
	PieceRenderer m_pieceRenderer; // used by the board and the promotion picker
	TiledBackground m_background;
	BoardView m_boardView;
	PromotionPickerView m_promotionPicker;
	GameOverOverlay m_gameOverOverlay;
	PlayerBarView m_blackBar;
	PlayerBarView m_whiteBar;
	MoveHistoryView m_moveHistory;
	Button m_themeButton;
	Button m_exitButton;
	MenuScreen m_mainMenu;
	MenuScreen m_settingsMenu;
	ThemePickerScreen m_themePicker;

	EScreen m_screen = EScreen::MainMenu;
	EScreen m_returnScreen = EScreen::MainMenu;
	ETheme m_theme = ETheme::Minecraft;
	bool m_isFullscreen = false;
	std::optional<Position> m_selected;
	PositionList m_possibleMoves;
	std::string m_errorMessage;
	sf::Clock m_frameClock;
};
