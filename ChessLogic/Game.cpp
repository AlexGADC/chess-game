#include "Game.h"

#include "BoardGeometry.h"
#include "ChessExceptions.h"

#include <algorithm>
#include <utility>

namespace
{
	// 50 moves by each player = 100 half-moves without a pawn move or a capture.
	constexpr int FIFTY_MOVE_RULE_HALF_MOVES = 100;
	constexpr int REPETITIONS_FOR_DRAW = 3;

	constexpr char WHITE_TO_MOVE_SYMBOL = 'w';
	constexpr char BLACK_TO_MOVE_SYMBOL = 'b';

	const char* OUT_OF_BOUNDS_MESSAGE = "Position outside the board.";
	const char* GAME_OVER_MESSAGE = "The game is over.";
	const char* PROMOTION_PENDING_MESSAGE = "A pawn must be promoted first.";
	const char* NO_PROMOTION_PENDING_MESSAGE = "No pawn is waiting for promotion.";
	const char* EMPTY_SQUARE_MESSAGE = "There is no piece on the starting square.";
	const char* OPPONENT_PIECE_MESSAGE = "That piece belongs to the other player.";
	const char* ILLEGAL_DESTINATION_MESSAGE = "That piece cannot move there.";
	const char* INVALID_PROMOTION_TYPE_MESSAGE = "A pawn can only become a queen, rook, bishop or knight.";

	Board MakeStartingBoard()
	{
		Board board;
		board.Reset();
		return board;
	}
}

IGamePtr IGame::Produce()
{
	return std::make_shared<Game>();
}

Game::Game()
	: Game(MakeStartingBoard(), EColor::White)
{
}

Game::Game(Board board, EColor firstPlayer, int halfMoveClock)
	: m_currentPlayer(firstPlayer)
	, m_state(EGameState::Playing)
	, m_halfMoveClock(halfMoveClock)
{
	Start(std::move(board), firstPlayer, halfMoveClock);
}

void Game::Start(Board board, EColor firstPlayer, int halfMoveClock)
{
	m_board = std::move(board);
	m_currentPlayer = firstPlayer;
	m_promotionPosition.reset();
	m_halfMoveClock = halfMoveClock;
	m_positionCounts.clear();

	RecordPosition();
	m_state = EvaluateState();
}

void Game::AddListener(IGameListenerWeakPtr listener)
{
	m_listeners.push_back(std::move(listener));
}

// Listeners that were destroyed without being removed are dropped by NotifyListeners.
void Game::RemoveListener(IGameListener* listener)
{
	m_listeners.erase(
		std::remove_if(m_listeners.begin(), m_listeners.end(),
			[listener](const IGameListenerWeakPtr& registered) { return registered.lock().get() == listener; }),
		m_listeners.end());
}

void Game::NotifyListeners(const std::function<void(IGameListener&)>& notification)
{
	// Iterate over a copy, so a listener may add or remove listeners while it is being notified.
	const std::vector<IGameListenerWeakPtr> listeners = m_listeners;
	for (const IGameListenerWeakPtr& registered : listeners)
	{
		if (const IGameListenerPtr listener = registered.lock())
		{
			notification(*listener);
		}
	}

	RemoveExpiredListeners();
}

void Game::RemoveExpiredListeners()
{
	m_listeners.erase(
		std::remove_if(m_listeners.begin(), m_listeners.end(),
			[](const IGameListenerWeakPtr& registered) { return registered.expired(); }),
		m_listeners.end());
}

void Game::MakeMove(Position from, Position to)
{
	ValidateMove(from, to);

	const bool isPawnMove = m_board.GetPiece(from)->GetType() == EPieceType::Pawn;
	// An en passant capture lands on an empty square, but it is a pawn move, so it is covered too.
	const bool isCapture = !m_board.IsEmpty(to);

	m_board.MovePiece(from, to);
	UpdateHalfMoveClock(isPawnMove || isCapture);
	NotifyListeners([from, to](IGameListener& listener) { listener.OnMoveMade(from, to); });

	if (isPawnMove && to.row == GetPromotionRow(m_currentPlayer))
	{
		// The turn passes only after the player has chosen the new piece.
		m_state = EGameState::WaitingForPromotion;
		m_promotionPosition = to;
		NotifyListeners([to](IGameListener& listener) { listener.OnPawnPromotionRequired(to); });
		return;
	}

	FinishTurn();
}

void Game::ValidateMove(Position from, Position to) const
{
	if (!Board::IsInside(from) || !Board::IsInside(to))
	{
		throw OutOfBoundsException(OUT_OF_BOUNDS_MESSAGE);
	}
	if (IsGameOver())
	{
		throw InvalidStateException(GAME_OVER_MESSAGE);
	}
	if (m_state == EGameState::WaitingForPromotion)
	{
		throw InvalidStateException(PROMOTION_PENDING_MESSAGE);
	}

	const PiecePtr piece = m_board.GetPiece(from);
	if (!piece)
	{
		throw InvalidMoveException(EMPTY_SQUARE_MESSAGE);
	}
	if (piece->GetColor() != m_currentPlayer)
	{
		throw InvalidMoveException(OPPONENT_PIECE_MESSAGE);
	}

	const PositionList legalMoves = m_board.GetLegalMoves(from);
	if (std::find(legalMoves.begin(), legalMoves.end(), to) == legalMoves.end())
	{
		throw InvalidMoveException(ILLEGAL_DESTINATION_MESSAGE);
	}
}

void Game::UpdateHalfMoveClock(bool isIrreversibleMove)
{
	if (isIrreversibleMove)
	{
		m_halfMoveClock = 0;
		// After a pawn move or a capture no earlier position can come back, so the history can go.
		m_positionCounts.clear();
	}
	else
	{
		++m_halfMoveClock;
	}
}

void Game::PromotePawn(EPieceType newType)
{
	if (m_state != EGameState::WaitingForPromotion)
	{
		throw InvalidStateException(NO_PROMOTION_PENDING_MESSAGE);
	}
	if (newType == EPieceType::King || newType == EPieceType::Pawn)
	{
		throw InvalidMoveException(INVALID_PROMOTION_TYPE_MESSAGE);
	}

	m_board.PlacePiece(*m_promotionPosition, Piece::Produce(newType, m_currentPlayer));
	m_promotionPosition.reset();
	FinishTurn();
}

void Game::FinishTurn()
{
	m_currentPlayer = GetOpponent(m_currentPlayer);
	RecordPosition();
	m_state = EvaluateState();

	if (m_state == EGameState::Check)
	{
		const EColor colorInCheck = m_currentPlayer;
		NotifyListeners([colorInCheck](IGameListener& listener) { listener.OnCheck(colorInCheck); });
	}
	else if (IsGameOver())
	{
		const EGameState finalState = m_state;
		NotifyListeners([finalState](IGameListener& listener) { listener.OnGameOver(finalState); });
	}
}

void Game::RecordPosition()
{
	++m_positionCounts[GetCurrentPositionKey()];
}

EGameState Game::EvaluateState() const
{
	const bool isInCheck = m_board.IsInCheck(m_currentPlayer);

	// Checked first, so a checkmate counts even on the move that also completes fifty moves.
	if (!m_board.HasAnyLegalMove(m_currentPlayer))
	{
		return isInCheck ? EGameState::Checkmate : EGameState::Stalemate;
	}
	if (IsDraw())
	{
		return EGameState::Draw;
	}
	return isInCheck ? EGameState::Check : EGameState::Playing;
}

bool Game::IsDraw() const
{
	const auto position = m_positionCounts.find(GetCurrentPositionKey());
	const bool isThreefoldRepetition = position != m_positionCounts.end()
		&& position->second >= REPETITIONS_FOR_DRAW;

	return m_board.HasInsufficientMaterial()
		|| isThreefoldRepetition
		|| m_halfMoveClock >= FIFTY_MOVE_RULE_HALF_MOVES;
}

std::string Game::GetCurrentPositionKey() const
{
	// The same placement with the other player to move is a different position.
	return m_board.GetPositionKey()
		+ (m_currentPlayer == EColor::White ? WHITE_TO_MOVE_SYMBOL : BLACK_TO_MOVE_SYMBOL);
}

void Game::Restart()
{
	Start(MakeStartingBoard(), EColor::White, 0);
	NotifyListeners([](IGameListener& listener) { listener.OnGameRestarted(); });
}

IPieceInfoPtr Game::GetPieceInfo(Position position) const
{
	return m_board.GetPiece(position);
}

PositionList Game::GetPossibleMoves(Position from) const
{
	if (!Board::IsInside(from))
	{
		throw OutOfBoundsException(OUT_OF_BOUNDS_MESSAGE);
	}
	if (IsGameOver() || m_state == EGameState::WaitingForPromotion)
	{
		return {};
	}

	const PiecePtr piece = m_board.GetPiece(from);
	if (!piece || piece->GetColor() != m_currentPlayer)
	{
		return {};
	}
	return m_board.GetLegalMoves(from);
}

EColor Game::GetCurrentPlayer() const
{
	return m_currentPlayer;
}

EGameState Game::GetState() const
{
	return m_state;
}

bool Game::IsGameOver() const
{
	return m_state == EGameState::Checkmate
		|| m_state == EGameState::Stalemate
		|| m_state == EGameState::Draw;
}
