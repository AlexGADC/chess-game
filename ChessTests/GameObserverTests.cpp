#include <gtest/gtest.h>
#include <gmock/gmock.h>

#include "GameTestHelpers.h"
#include "IGame.h"
// The one mock of IGameListener, shared by all the Observer tests.
#include "MockGameListener.h"

class GameObserverPatternTests : public ::testing::Test
{
protected:
	void SetUp() override
	{
		m_game = IGame::Produce();
		m_mockListener = std::make_shared<MockGameListener>();
	}

	IGamePtr m_game;
	std::shared_ptr<MockGameListener> m_mockListener;
};

TEST_F(GameObserverPatternTests, ListenerNotifiedOnMoveMade)
{
	m_game->AddListener(m_mockListener);

	EXPECT_CALL(*m_mockListener, OnMoveMade)
		.Times(1)
		.WillOnce(::testing::DoDefault());

	m_game->MakeMove(Position{ 1, 4 }, Position{ 3, 4 }); // e2 to e4
}

TEST_F(GameObserverPatternTests, ListenerNotifiedOnPromotionRequired)
{
	const IGamePtr game = MakeGame(MakePromotionBoard(), EColor::White);
	game->AddListener(m_mockListener);

	::testing::InSequence inOrder;
	EXPECT_CALL(*m_mockListener, OnMoveMade(At("a7"), At("a8"))).Times(1);
	EXPECT_CALL(*m_mockListener, OnPawnPromotionRequired(At("a8"))).Times(1);

	game->MakeMove(At("a7"), At("a8"));
}

TEST_F(GameObserverPatternTests, ListenerCanBeRemoved)
{
	m_game->AddListener(m_mockListener);

	m_game->RemoveListener(m_mockListener.get());

	EXPECT_CALL(*m_mockListener, OnMoveMade).Times(0);

	m_game->MakeMove(Position{ 1, 4 }, Position{ 3, 4 }); // e2 to e4
}

TEST_F(GameObserverPatternTests, MultipleListenersNotified)
{
	auto mockListener2 = std::make_shared<MockGameListener>();

	m_game->AddListener(m_mockListener);
	m_game->AddListener(mockListener2);

	EXPECT_CALL(*m_mockListener, OnMoveMade).Times(1);
	EXPECT_CALL(*mockListener2, OnMoveMade).Times(1);

	m_game->MakeMove(Position{ 1, 4 }, Position{ 3, 4 }); // e2 to e4
}

TEST_F(GameObserverPatternTests, ListenerNotifiedOnRestart)
{
	m_game->AddListener(m_mockListener);

	EXPECT_CALL(*m_mockListener, OnMoveMade)
		.Times(1)
		.WillOnce(::testing::DoDefault());

	m_game->MakeMove(Position{ 1, 4 }, Position{ 3, 4 }); // e2 to e4

	EXPECT_CALL(*m_mockListener, OnGameRestarted).Times(1);

	m_game->Restart();
}

TEST_F(GameObserverPatternTests, ExpiredWeakPointersAreRemoved)
{
	{
		auto tempListener = std::make_shared<MockGameListener>();
		m_game->AddListener(tempListener);

		EXPECT_CALL(*tempListener, OnMoveMade).Times(1);
		m_game->MakeMove(Position{ 1, 4 }, Position{ 3, 4 });
	}

	// tempListener is destroyed here; the next notification must skip it without crashing.
	// Black replies e7-e5 (row 6 is rank 7).
	ASSERT_NO_THROW(m_game->MakeMove(Position{ 6, 4 }, Position{ 4, 4 }));
}

TEST_F(GameObserverPatternTests, MovesNotifiedInCorrectOrder)
{
	m_game->AddListener(m_mockListener);

	::testing::InSequence seq;

	EXPECT_CALL(*m_mockListener, OnMoveMade(Position{ 1, 4 }, Position{ 3, 4 })).Times(1);
	EXPECT_CALL(*m_mockListener, OnMoveMade(Position{ 6, 4 }, Position{ 4, 4 })).Times(1);

	m_game->MakeMove(Position{ 1, 4 }, Position{ 3, 4 }); // e2 to e4
	m_game->MakeMove(Position{ 6, 4 }, Position{ 4, 4 }); // e7 to e5
}

TEST_F(GameObserverPatternTests, CheckNotificationOccursCorrectly)
{
	// The rook move to a8 attacks the black king on e8 along the eighth rank.
	const IGamePtr game = MakeGame(MakeBoard({
		{ "e1", EPieceType::King, EColor::White },
		{ "a1", EPieceType::Rook, EColor::White },
		{ "e8", EPieceType::King, EColor::Black } }), EColor::White);
	game->AddListener(m_mockListener);

	::testing::InSequence inOrder;
	EXPECT_CALL(*m_mockListener, OnMoveMade(At("a1"), At("a8"))).Times(1);
	EXPECT_CALL(*m_mockListener, OnCheck(EColor::Black)).Times(1);
	EXPECT_CALL(*m_mockListener, OnGameOver).Times(0);

	game->MakeMove(At("a1"), At("a8"));
}

TEST_F(GameObserverPatternTests, GameOverNotificationOccurs)
{
	m_game->AddListener(m_mockListener);

	EXPECT_CALL(*m_mockListener, OnMoveMade).Times(4);
	EXPECT_CALL(*m_mockListener, OnCheck).Times(0);
	EXPECT_CALL(*m_mockListener, OnGameOver(EGameState::Checkmate)).Times(1);

	PlayFoolsMate(*m_game);
}
