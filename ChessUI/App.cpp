#include "App.h"

#include "ChessExceptions.h"
#include "FontLoader.h"
#include "UIDrawing.h"

#include <algorithm>
#include <cmath>

namespace
{
	// Every screen is laid out in this fixed logical space; a view scales and centers it in the real window.
	constexpr float BOARD_PIXELS = 800.f;
	constexpr float PLAYER_BAR_HEIGHT = 50.f;
	constexpr float STATUS_BAR_HEIGHT = 60.f;
	constexpr float HISTORY_PANEL_GAP = 16.f;
	constexpr float HISTORY_PANEL_WIDTH = 280.f;
	constexpr float TOTAL_WIDTH = BOARD_PIXELS + HISTORY_PANEL_GAP + HISTORY_PANEL_WIDTH;

	constexpr float BOARD_TOP = PLAYER_BAR_HEIGHT;
	constexpr float WHITE_BAR_TOP = BOARD_TOP + BOARD_PIXELS;
	constexpr float STATUS_BAR_TOP = WHITE_BAR_TOP + PLAYER_BAR_HEIGHT;

	const sf::Vector2f LOGICAL_SIZE(TOTAL_WIDTH, STATUS_BAR_TOP + STATUS_BAR_HEIGHT);
	const sf::Vector2f PLAYER_BAR_SIZE(BOARD_PIXELS, PLAYER_BAR_HEIGHT);
	const sf::Vector2f STATUS_BAR_SIZE(TOTAL_WIDTH, STATUS_BAR_HEIGHT);
	const sf::FloatRect HISTORY_PANEL_AREA(
		{ BOARD_PIXELS + HISTORY_PANEL_GAP, 0.f },
		{ HISTORY_PANEL_WIDTH, WHITE_BAR_TOP + PLAYER_BAR_HEIGHT });

	constexpr float STATUS_TEXT_LEFT = 20.f;
	constexpr float STATUS_TEXT_TOP_MARGIN = 12.f;
	constexpr float STATUS_BUTTON_MARGIN = 8.f;
	const sf::Vector2f EXIT_BUTTON_SIZE(150.f, STATUS_BAR_HEIGHT - 2.f * STATUS_BUTTON_MARGIN);
	const sf::Vector2f EXIT_BUTTON_POSITION(
		TOTAL_WIDTH - EXIT_BUTTON_SIZE.x - STATUS_BUTTON_MARGIN,
		STATUS_BAR_TOP + STATUS_BUTTON_MARGIN);
	const sf::Vector2f THEME_BUTTON_SIZE(140.f, STATUS_BAR_HEIGHT - 2.f * STATUS_BUTTON_MARGIN);
	const sf::Vector2f THEME_BUTTON_POSITION(
		EXIT_BUTTON_POSITION.x - THEME_BUTTON_SIZE.x - STATUS_BUTTON_MARGIN,
		STATUS_BAR_TOP + STATUS_BUTTON_MARGIN);

	// Room left for the taskbar and the title bar when the window is not fullscreen.
	constexpr float DESKTOP_VERTICAL_MARGIN = 120.f;

	constexpr unsigned int STATUS_FONT_SIZE = 28;
	constexpr unsigned int FRAMERATE_LIMIT = 60;

	const char* WINDOW_TITLE = "Chess";

	// Both fonts ship with Windows. Segoe UI Symbol has the chess glyphs.
	const char* SYMBOL_FONT_PATH = "C:/Windows/Fonts/seguisym.ttf";
	const char* MENU_FONT_PATH = "C:/Windows/Fonts/consolab.ttf";
	// Copied next to ChessUI.exe by the build; pieces without an image are drawn as font glyphs.
	const char* PIECE_TEXTURE_FOLDER = "assets/pieces";

	const char* GetColorName(EColor color)
	{
		return color == EColor::White ? "White" : "Black";
	}

	EColor GetOtherColor(EColor color)
	{
		return color == EColor::White ? EColor::Black : EColor::White;
	}

	// The logical size, shrunk if needed so the window fits on a small desktop.
	sf::Vector2u GetWindowedSize()
	{
		const float availableHeight = sf::VideoMode::getDesktopMode().size.y - DESKTOP_VERTICAL_MARGIN;
		const float scale = std::min(1.f, availableHeight / LOGICAL_SIZE.y);

		return sf::Vector2u(LOGICAL_SIZE * scale);
	}
}

App::App(IGamePtr game)
	: m_game(std::move(game))
	, m_listener(std::make_shared<UIGameListener>())
	, m_symbolFont(LoadFontOrThrow(SYMBOL_FONT_PATH))
	, m_menuFont(LoadFontOrThrow(MENU_FONT_PATH))
	, m_pieceRenderer(m_symbolFont, PIECE_TEXTURE_FOLDER)
	, m_boardView(m_pieceRenderer, m_menuFont, { 0.f, BOARD_TOP })
	, m_promotionPicker(m_pieceRenderer, m_menuFont, sf::FloatRect({ 0.f, BOARD_TOP }, { BOARD_PIXELS, BOARD_PIXELS }))
	, m_gameOverOverlay(m_menuFont, sf::FloatRect({ 0.f, BOARD_TOP }, { BOARD_PIXELS, BOARD_PIXELS }))
	, m_blackBar(m_menuFont, "Black", { 0.f, 0.f }, PLAYER_BAR_SIZE)
	, m_whiteBar(m_menuFont, "White", { 0.f, WHITE_BAR_TOP }, PLAYER_BAR_SIZE)
	, m_moveHistory(m_menuFont, HISTORY_PANEL_AREA)
	, m_themeButton(m_menuFont, "Themes", THEME_BUTTON_POSITION, THEME_BUTTON_SIZE)
	, m_exitButton(m_menuFont, "Exit", EXIT_BUTTON_POSITION, EXIT_BUTTON_SIZE)
	, m_mainMenu(
		m_menuFont,
		"Welcome to our chess game",
		{
			{ "Play", EMenuAction::Play },
			{ "Themes", EMenuAction::Themes },
			{ "Settings", EMenuAction::Settings },
			{ "Exit", EMenuAction::Exit }
		},
		sf::Vector2u(LOGICAL_SIZE))
	, m_settingsMenu(
		m_menuFont,
		"Settings",
		{
			{ "Themes", EMenuAction::Themes },
			{ "Fullscreen (F11)", EMenuAction::ToggleFullscreen },
			{ "Back", EMenuAction::Back }
		},
		sf::Vector2u(LOGICAL_SIZE))
	, m_themePicker(m_menuFont, m_symbolFont, sf::Vector2u(LOGICAL_SIZE))
{
	m_game->AddListener(m_listener);
	OpenWindow();
	ApplyTheme(m_theme);
}

void App::Run()
{
	m_frameClock.restart();
	while (m_window.isOpen())
	{
		const float deltaSeconds = m_frameClock.restart().asSeconds();
		HandleEvents();
		m_boardView.Update(deltaSeconds);
		Render();
	}
}

void App::OpenWindow()
{
	if (m_isFullscreen)
	{
		m_window.create(sf::VideoMode::getDesktopMode(), WINDOW_TITLE, sf::State::Fullscreen);
	}
	else
	{
		m_window.create(
			sf::VideoMode(GetWindowedSize()),
			WINDOW_TITLE,
			sf::Style::Titlebar | sf::Style::Close,
			sf::State::Windowed);
	}

	// A newly created window loses these settings.
	m_window.setFramerateLimit(FRAMERATE_LIMIT);
	ApplyLayoutView();
}

void App::ApplyLayoutView()
{
	const sf::Vector2f windowSize(m_window.getSize());
	const float windowRatio = windowSize.x / windowSize.y;
	const float logicalRatio = LOGICAL_SIZE.x / LOGICAL_SIZE.y;

	// The view shows the whole logical layout plus the extra space of a wider (or taller) window.
	sf::Vector2f visibleSize = LOGICAL_SIZE;
	if (windowRatio > logicalRatio)
	{
		visibleSize.x = LOGICAL_SIZE.y * windowRatio;
	}
	else
	{
		visibleSize.y = LOGICAL_SIZE.x / windowRatio;
	}

	const sf::Vector2f layoutCenter = LOGICAL_SIZE / 2.f;
	m_window.setView(sf::View(layoutCenter, visibleSize));
	m_background.Cover(sf::FloatRect(layoutCenter - visibleSize / 2.f, visibleSize));
}

void App::ToggleFullscreen()
{
	m_isFullscreen = !m_isFullscreen;
	OpenWindow();
}

void App::ApplyTheme(ETheme theme)
{
	m_theme = theme;
	const Theme& palette = GetTheme(theme);

	m_pieceRenderer.LoadTextures(palette.pieceFolder);
	m_boardView.SetTheme(palette);
	m_promotionPicker.SetColors(palette.statusBar, palette.darkSquare, palette.lastMove);
	m_gameOverOverlay.SetTheme(palette);
	m_background.SetPalette(palette.backgroundBase, palette.backgroundNoiseRange);
	m_blackBar.SetColors(palette.playerBar, palette.turnMarker);
	m_whiteBar.SetColors(palette.playerBar, palette.turnMarker);
	m_moveHistory.SetTheme(palette);
	m_themeButton.SetColors(palette.buttonFill, palette.buttonHoverFill, palette.buttonText, palette.buttonHoverText);
	m_exitButton.SetColors(palette.buttonFill, palette.buttonHoverFill, palette.buttonText, palette.buttonHoverText);
	m_mainMenu.SetTheme(palette);
	m_settingsMenu.SetTheme(palette);
	m_themePicker.SetActiveTheme(theme);
}

void App::CycleTheme()
{
	ApplyTheme(GetNextTheme(m_theme));
}

void App::OpenThemes(EScreen returnScreen)
{
	m_returnScreen = returnScreen;
	m_screen = EScreen::Themes;
}

sf::Vector2i App::ToLogicalPoint(sf::Vector2i pixel) const
{
	const sf::Vector2f point = m_window.mapPixelToCoords(pixel);
	return { static_cast<int>(std::floor(point.x)), static_cast<int>(std::floor(point.y)) };
}

void App::HandleEvents()
{
	while (const std::optional event = m_window.pollEvent())
	{
		if (event->is<sf::Event::Closed>())
		{
			m_window.close();
		}
		else if (const auto* click = event->getIf<sf::Event::MouseButtonPressed>())
		{
			if (click->button == sf::Mouse::Button::Left)
			{
				HandleLeftClick(ToLogicalPoint(click->position));
			}
		}
		else if (const auto* wheel = event->getIf<sf::Event::MouseWheelScrolled>())
		{
			if (m_screen == EScreen::Playing && m_moveHistory.Contains(ToLogicalPoint(wheel->position)))
			{
				m_moveHistory.Scroll(wheel->delta, m_listener->GetMoveHistory().size());
			}
		}
		else if (const auto* key = event->getIf<sf::Event::KeyPressed>())
		{
			HandleKeyPress(key->code);
		}
	}
}

void App::HandleLeftClick(sf::Vector2i point)
{
	if (m_screen == EScreen::Themes)
	{
		if (const std::optional<ETheme> clickedTheme = m_themePicker.GetClickedTheme(point))
		{
			ApplyTheme(*clickedTheme);
		}
		else if (m_themePicker.IsBackClicked(point))
		{
			m_screen = m_returnScreen;
		}
		return;
	}

	if (const MenuScreen* menu = GetActiveMenu())
	{
		ApplyMenuAction(menu->GetClickedAction(point));
	}
	else if (m_themeButton.Contains(point))
	{
		OpenThemes(EScreen::Playing);
	}
	else if (m_exitButton.Contains(point))
	{
		ExitToMainMenu();
	}
	else
	{
		HandleBoardClick(point);
	}
}

void App::HandleKeyPress(sf::Keyboard::Key key)
{
	if (key == sf::Keyboard::Key::F11)
	{
		ToggleFullscreen();
		return;
	}

	if (key == sf::Keyboard::Key::Escape)
	{
		if (m_screen == EScreen::Themes)
		{
			m_screen = m_returnScreen;
		}
		else
		{
			ExitToMainMenu();
		}
		return;
	}

	if (m_screen == EScreen::Playing)
	{
		HandleGameKeyPress(key);
	}
}

MenuScreen* App::GetActiveMenu()
{
	switch (m_screen)
	{
	case EScreen::MainMenu: return &m_mainMenu;
	case EScreen::Settings: return &m_settingsMenu;
	case EScreen::Themes:
	case EScreen::Playing:  return nullptr;
	}
	return nullptr;
}

void App::ApplyMenuAction(EMenuAction action)
{
	switch (action)
	{
	case EMenuAction::Play:
		StartGame();
		break;
	case EMenuAction::Themes:
		OpenThemes(m_screen);
		break;
	case EMenuAction::Settings:
		m_screen = EScreen::Settings;
		break;
	case EMenuAction::ToggleFullscreen:
		ToggleFullscreen();
		break;
	case EMenuAction::Back:
		m_screen = EScreen::MainMenu;
		break;
	case EMenuAction::Exit:
		m_window.close();
		break;
	case EMenuAction::None:
		break;
	}
}

void App::StartGame()
{
	RestartGame();
	m_screen = EScreen::Playing;
}

void App::RestartGame()
{
	m_game->Restart();
	m_errorMessage.clear();
	m_boardView.ClearAnimations();
	m_moveHistory.ResetScroll();
	ClearSelection();
}

void App::ExitToMainMenu()
{
	m_errorMessage.clear();
	m_boardView.ClearAnimations();
	ClearSelection();
	m_screen = EScreen::MainMenu;
}

void App::HandleBoardClick(sf::Vector2i point)
{
	m_errorMessage.clear();

	if (m_game->IsGameOver())
	{
		switch (m_gameOverOverlay.GetClickedAction(point))
		{
		case EGameOverAction::PlayAgain:
			RestartGame();
			break;
		case EGameOverAction::MainMenu:
			ExitToMainMenu();
			break;
		case EGameOverAction::None:
			break;
		}
		return;
	}

	if (m_game->GetState() == EGameState::WaitingForPromotion)
	{
		if (const std::optional<EPieceType> type = m_promotionPicker.GetClickedType(point))
		{
			TryPromote(*type);
		}
		return;
	}

	const std::optional<Position> clicked = m_boardView.PixelToPosition(point);
	if (!clicked)
	{
		return;
	}

	const bool isDestination = m_selected
		&& std::find(m_possibleMoves.begin(), m_possibleMoves.end(), *clicked) != m_possibleMoves.end();

	if (isDestination)
	{
		TryMove(*m_selected, *clicked);
		ClearSelection();
	}
	else
	{
		SelectOwnPiece(*clicked);
	}
}

void App::HandleGameKeyPress(sf::Keyboard::Key key)
{
	if (key == sf::Keyboard::Key::F5)
	{
		RestartGame();
		return;
	}

	if (key == sf::Keyboard::Key::T && m_game->GetState() != EGameState::WaitingForPromotion)
	{
		CycleTheme();
		return;
	}

	if (m_game->GetState() != EGameState::WaitingForPromotion)
	{
		return;
	}

	switch (key)
	{
	case sf::Keyboard::Key::Q: TryPromote(EPieceType::Queen); break;
	case sf::Keyboard::Key::R: TryPromote(EPieceType::Rook); break;
	case sf::Keyboard::Key::B: TryPromote(EPieceType::Bishop); break;
	case sf::Keyboard::Key::N: TryPromote(EPieceType::Knight); break;
	default: break;
	}
}

void App::SelectOwnPiece(Position position)
{
	const IPieceInfoPtr piece = m_game->GetPieceInfo(position);
	if (piece && piece->GetColor() == m_game->GetCurrentPlayer())
	{
		m_selected = position;
		m_possibleMoves = m_game->GetPossibleMoves(position);
		m_boardView.SetSelection(m_selected, m_possibleMoves);
	}
	else
	{
		ClearSelection();
	}
}

void App::ClearSelection()
{
	m_selected.reset();
	m_possibleMoves.clear();
	m_boardView.SetSelection(std::nullopt, {});
}

void App::TryMove(Position from, Position to)
{
	const IPieceInfoPtr movingPiece = m_game->GetPieceInfo(from);

	try
	{
		m_game->MakeMove(from, to);
	}
	catch (const ChessException& exception)
	{
		m_errorMessage = exception.what();
		return;
	}

	m_boardView.ClearAnimations();
	m_moveHistory.ResetScroll();
	if (!movingPiece)
	{
		return;
	}

	m_boardView.StartMoveAnimation(movingPiece->GetType(), movingPiece->GetColor(), from, to);

	// Animate the rook too when castling moves two pieces at once.
	if (movingPiece->GetType() == EPieceType::King && std::abs(to.col - from.col) == 2)
	{
		const int rookFromCol = to.col > from.col ? 7 : 0;
		const int rookToCol = to.col > from.col ? 5 : 3;
		const Position rookTo{ to.row, rookToCol };
		if (const IPieceInfoPtr rook = m_game->GetPieceInfo(rookTo); rook && rook->GetType() == EPieceType::Rook)
		{
			m_boardView.StartMoveAnimation(rook->GetType(), rook->GetColor(), Position{ from.row, rookFromCol }, rookTo);
		}
	}
}

void App::TryPromote(EPieceType type)
{
	try
	{
		m_game->PromotePawn(type);
		m_boardView.ClearAnimations();
	}
	catch (const ChessException& exception)
	{
		m_errorMessage = exception.what();
	}
}

void App::Render()
{
	m_window.clear();
	m_background.Draw(m_window);

	const sf::Vector2i mousePoint = ToLogicalPoint(sf::Mouse::getPosition(m_window));

	if (m_screen == EScreen::Themes)
	{
		m_themePicker.UpdateHover(mousePoint);
		m_themePicker.Draw(m_window);
	}
	else if (MenuScreen* menu = GetActiveMenu())
	{
		menu->UpdateHover(mousePoint);
		menu->Draw(m_window);
	}
	else
	{
		RenderGame(mousePoint);
	}

	m_window.display();
}

void App::RenderGame(sf::Vector2i mousePoint)
{
	const bool isGameRunning = !m_game->IsGameOver();
	const EColor currentPlayer = m_game->GetCurrentPlayer();
	m_blackBar.Draw(m_window, isGameRunning && currentPlayer == EColor::Black);
	m_whiteBar.Draw(m_window, isGameRunning && currentPlayer == EColor::White);

	m_boardView.SetLastMove(m_listener->GetLastMove());
	m_boardView.Draw(m_window, *m_game);
	m_moveHistory.Draw(m_window, m_listener->GetMoveHistory());

	if (m_game->GetState() == EGameState::WaitingForPromotion)
	{
		m_promotionPicker.UpdateHover(mousePoint);
		m_promotionPicker.Draw(m_window, m_game->GetCurrentPlayer());
	}
	else if (m_game->IsGameOver())
	{
		m_gameOverOverlay.UpdateHover(mousePoint);
		m_gameOverOverlay.Draw(m_window, m_game->GetState(), currentPlayer);
	}

	DrawStatusBar();
	m_themeButton.UpdateHover(mousePoint);
	m_themeButton.Draw(m_window);
	m_exitButton.UpdateHover(mousePoint);
	m_exitButton.Draw(m_window);
}

void App::DrawStatusBar()
{
	DrawRectangle(m_window, { 0.f, STATUS_BAR_TOP }, STATUS_BAR_SIZE, GetTheme(m_theme).statusBar);

	sf::Text text(m_symbolFont, BuildStatusText(), STATUS_FONT_SIZE);
	text.setFillColor(sf::Color::White);
	text.setPosition({ STATUS_TEXT_LEFT, STATUS_BAR_TOP + STATUS_TEXT_TOP_MARGIN });
	m_window.draw(text);
}

std::string App::BuildStatusText() const
{
	if (!m_errorMessage.empty())
	{
		return m_errorMessage;
	}

	const EColor currentPlayer = m_game->GetCurrentPlayer();
	const std::string player = GetColorName(currentPlayer);
	// After checkmate the side to move is the one that was mated.
	const std::string winner = GetColorName(GetOtherColor(currentPlayer));

	switch (m_game->GetState())
	{
	case EGameState::Playing:             return player + " to move";
	case EGameState::Check:               return player + " is in check";
	case EGameState::WaitingForPromotion: return "Click a piece (or press Q, R, B, N)";
	case EGameState::Checkmate:           return "Checkmate - " + winner + " wins. F5 restarts";
	case EGameState::Stalemate:           return "Stalemate. Press F5 to restart";
	case EGameState::Draw:                return "Draw. Press F5 to restart";
	}
	return {};
}
