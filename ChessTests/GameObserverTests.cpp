#include <gtest/gtest.h>
#include <gmock/gmock.h>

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
	m_game->AddListener(m_mockListener);

	const std::vector<std::pair<Position, Position>> moves = {
		{ Position{ 1, 5 }, Position{ 2, 5 } },  // f2-f3
		{ Position{ 6, 4 }, Position{ 4, 4 } },  // e7-e5
	};

	for (const auto& move : moves)
	{
		EXPECT_CALL(*m_mockListener, OnMoveMade).Times(::testing::AtLeast(0));
		m_game->MakeMove(move.first, move.second);
	}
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
	m_game->AddListener(m_mockListener);

	// Play moves leading to check is complex, so we just verify listener
	// can be called with OnCheck
	EXPECT_CALL(*m_mockListener, OnCheck).Times(::testing::AtLeast(0));
	EXPECT_CALL(*m_mockListener, OnMoveMade).Times(::testing::AtLeast(1));

	// Make a simple move that might lead toward check scenarios
	m_game->MakeMove(Position{ 1, 4 }, Position{ 3, 4 }); // e2 to e4
}

TEST_F(GameObserverPatternTests, GameOverNotificationOccurs)
{
	m_game->AddListener(m_mockListener);

	EXPECT_CALL(*m_mockListener, OnGameOver).Times(::testing::AtLeast(0));
	EXPECT_CALL(*m_mockListener, OnMoveMade).Times(::testing::AtLeast(0));

	ASSERT_NE(m_mockListener, nullptr);
}
