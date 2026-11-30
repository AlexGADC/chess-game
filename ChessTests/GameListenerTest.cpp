#include "GameTestHelpers.h"
#include "MockGameListener.h"

#include "ChessExceptions.h"

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include <memory>

using testing::_;
using testing::InSequence;
using testing::NiceMock;
using testing::StrictMock;

namespace
{
	// Registers a new mock listener on the game and returns it; the test keeps it alive.
	template <typename MockType = StrictMock<MockGameListener>>
	std::shared_ptr<MockType> AddMockListener(IGame& game)
	{
		auto listener = std::make_shared<MockType>();
		game.AddListener(listener);
		return listener;
	}
}

TEST(GameListenerTest, MakeMove_NotifiesTheMove)
{
	IGamePtr game = IGame::Produce();
	auto listener = AddMockListener(*game);

	EXPECT_CALL(*listener, OnMoveMade(At("e2"), At("e4"))).Times(1);

	PlayMoves(*game, { { "e2", "e4" } });
}

TEST(GameListenerTest, InvalidMove_NotifiesNobody)
{
	IGamePtr game = IGame::Produce();
	// A StrictMock fails the test on any call that was not expected.
	auto listener = AddMockListener(*game);

	EXPECT_THROW(game->MakeMove(At("e2"), At("e5")), InvalidMoveException);
}

TEST(GameListenerTest, MoveThatGivesCheck_NotifiesTheMoveThenTheCheck)
{
	IGamePtr game = MakeGame(MakeBoard({
		{ "e1", EPieceType::King, EColor::White },
		{ "a1", EPieceType::Rook, EColor::White },
		{ "e8", EPieceType::King, EColor::Black } }), EColor::White);
	auto listener = AddMockListener(*game);

	InSequence inOrder;
	EXPECT_CALL(*listener, OnMoveMade(At("a1"), At("a8")));
	EXPECT_CALL(*listener, OnCheck(EColor::Black));

	PlayMoves(*game, { { "a1", "a8" } });
}

TEST(GameListenerTest, Checkmate_NotifiesGameOverAndNoCheck)
{
	IGamePtr game = IGame::Produce();
	PlayMoves(*game, { { "f2", "f3" }, { "e7", "e5" }, { "g2", "g4" } });
	auto listener = AddMockListener(*game);

	InSequence inOrder;
	EXPECT_CALL(*listener, OnMoveMade(At("d8"), At("h4")));
	EXPECT_CALL(*listener, OnGameOver(EGameState::Checkmate));

	PlayMoves(*game, { { "d8", "h4" } });
}

TEST(GameListenerTest, Stalemate_NotifiesGameOver)
{
	IGamePtr game = MakeGame(MakeStalemateInOneBoard(), EColor::White);
	auto listener = AddMockListener<NiceMock<MockGameListener>>(*game);

	EXPECT_CALL(*listener, OnGameOver(EGameState::Stalemate)).Times(1);

	PlayMoves(*game, { { "g5", "g6" } });
}

TEST(GameListenerTest, Draw_NotifiesGameOver)
{
	IGamePtr game = MakeGame(MakeBoard({
		{ "e1", EPieceType::King, EColor::White },
		{ "e2", EPieceType::Rook, EColor::Black },
		{ "e8", EPieceType::King, EColor::Black } }), EColor::White);
	auto listener = AddMockListener<NiceMock<MockGameListener>>(*game);

	EXPECT_CALL(*listener, OnGameOver(EGameState::Draw)).Times(1);

	PlayMoves(*game, { { "e1", "e2" } });
}

TEST(GameListenerTest, PawnOnLastRank_NotifiesTheMoveThenThePromotion)
{
	IGamePtr game = MakeGame(MakePromotionBoard(), EColor::White);
	auto listener = AddMockListener(*game);

	InSequence inOrder;
	EXPECT_CALL(*listener, OnMoveMade(At("a7"), At("a8")));
	EXPECT_CALL(*listener, OnPawnPromotionRequired(At("a8")));

	PlayMoves(*game, { { "a7", "a8" } });
}

TEST(GameListenerTest, PromotionThatGivesCheck_NotifiesTheCheck)
{
	IGamePtr game = MakeGame(MakePromotionBoard(), EColor::White);
	PlayMoves(*game, { { "a7", "a8" } });
	auto listener = AddMockListener(*game);

	// The promotion is not a new move, so OnMoveMade is not sent again.
	EXPECT_CALL(*listener, OnCheck(EColor::Black)).Times(1);

	game->PromotePawn(EPieceType::Queen);
}

TEST(GameListenerTest, Restart_NotifiesRestart)
{
	IGamePtr game = IGame::Produce();
	auto listener = AddMockListener(*game);

	EXPECT_CALL(*listener, OnGameRestarted()).Times(1);

	game->Restart();
}

TEST(GameListenerTest, RemovedListener_IsNotNotified)
{
	IGamePtr game = IGame::Produce();
	auto listener = AddMockListener(*game);

	game->RemoveListener(listener.get());

	PlayMoves(*game, { { "e2", "e4" } });
	game->Restart();
}

TEST(GameListenerTest, RemoveListener_KeepsTheOtherListeners)
{
	IGamePtr game = IGame::Produce();
	auto removed = AddMockListener(*game);
	auto kept = AddMockListener(*game);

	EXPECT_CALL(*kept, OnMoveMade(At("e2"), At("e4"))).Times(1);

	game->RemoveListener(removed.get());
	PlayMoves(*game, { { "e2", "e4" } });
}

TEST(GameListenerTest, TwoListeners_BothAreNotified)
{
	IGamePtr game = IGame::Produce();
	auto first = AddMockListener(*game);
	auto second = AddMockListener(*game);

	EXPECT_CALL(*first, OnMoveMade(At("e2"), At("e4"))).Times(1);
	EXPECT_CALL(*second, OnMoveMade(At("e2"), At("e4"))).Times(1);

	PlayMoves(*game, { { "e2", "e4" } });
}

TEST(GameListenerTest, DestroyedListener_IsSkippedWithoutCrash)
{
	IGamePtr game = IGame::Produce();
	auto destroyed = AddMockListener(*game);
	auto alive = AddMockListener(*game);
	destroyed.reset();

	EXPECT_CALL(*alive, OnMoveMade(At("e2"), At("e4"))).Times(1);

	PlayMoves(*game, { { "e2", "e4" } });
}

TEST(GameListenerTest, ListenerThatRemovesItselfWhileNotified_GetsNoLaterNotifications)
{
	IGamePtr game = IGame::Produce();
	auto listener = AddMockListener(*game);

	EXPECT_CALL(*listener, OnMoveMade(At("e2"), At("e4")))
		.WillOnce([&game, &listener](Position, Position) { game->RemoveListener(listener.get()); });

	PlayMoves(*game, { { "e2", "e4" }, { "e7", "e5" } });
}

TEST(GameListenerTest, ListenersStayRegisteredAfterRestart)
{
	IGamePtr game = IGame::Produce();
	auto listener = AddMockListener<NiceMock<MockGameListener>>(*game);
	game->Restart();

	EXPECT_CALL(*listener, OnMoveMade(_, _)).Times(1);

	PlayMoves(*game, { { "e2", "e4" } });
}
