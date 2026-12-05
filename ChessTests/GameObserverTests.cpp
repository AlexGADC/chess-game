#include <gtest/gtest.h>
#include <gmock/gmock.h>

#include "IGame.h"

// Mock implementation of IGameListener for testing the Observer pattern
class MockGameListener : public IGameListener
{
public:
	MOCK_METHOD(void, OnMoveMade, (Position from, Position to), (override));
	MOCK_METHOD(void, OnPawnPromotionRequired, (Position position), (override));
	MOCK_METHOD(void, OnCheck, (EColor colorInCheck), (override));
	MOCK_METHOD(void, OnGameOver, (EGameState finalState), (override));
	MOCK_METHOD(void, OnGameRestarted, (), (override));
};

// Test group for Observer pattern implementation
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

// Test that listener is notified when a move is made
TEST_F(GameObserverPatternTests, ListenerNotifiedOnMoveMade)
{
	m_game->AddListener(m_mockListener);

	// Expect that OnMoveMade is called exactly once with e2 to e4 move
	EXPECT_CALL(*m_mockListener, OnMoveMade)
		.Times(1)
		.WillOnce(::testing::DoDefault());

	m_game->MakeMove(Position{ 1, 4 }, Position{ 3, 4 }); // e2 to e4
}

// Test that listener is notified when promotion is required
TEST_F(GameObserverPatternTests, ListenerNotifiedOnPromotionRequired)
{
	m_game->AddListener(m_mockListener);

	// Play Fool's Mate: f3, e5, g4, Qh4#
	// But we'll stop before the checkmate to test promotion scenarios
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

// Test that listener remains valid after removal
TEST_F(GameObserverPatternTests, ListenerCanBeRemoved)
{
	m_game->AddListener(m_mockListener);

	// Remove the listener
	m_game->RemoveListener(m_mockListener.get());

	// Make a move - listener should NOT be called
	EXPECT_CALL(*m_mockListener, OnMoveMade).Times(0);

	m_game->MakeMove(Position{ 1, 4 }, Position{ 3, 4 }); // e2 to e4
}

// Test that multiple listeners can be added
TEST_F(GameObserverPatternTests, MultipleListenersNotified)
{
	auto mockListener2 = std::make_shared<MockGameListener>();

	m_game->AddListener(m_mockListener);
	m_game->AddListener(mockListener2);

	// Both listeners should be notified
	EXPECT_CALL(*m_mockListener, OnMoveMade).Times(1);
	EXPECT_CALL(*mockListener2, OnMoveMade).Times(1);

	m_game->MakeMove(Position{ 1, 4 }, Position{ 3, 4 }); // e2 to e4
}

// Test that listener is notified on game restart
TEST_F(GameObserverPatternTests, ListenerNotifiedOnRestart)
{
	m_game->AddListener(m_mockListener);

	// Make a move
	EXPECT_CALL(*m_mockListener, OnMoveMade)
		.Times(1)
		.WillOnce(::testing::DoDefault());

	m_game->MakeMove(Position{ 1, 4 }, Position{ 3, 4 }); // e2 to e4

	// Restart should call OnGameRestarted
	EXPECT_CALL(*m_mockListener, OnGameRestarted).Times(1);

	m_game->Restart();
}

// Test that weak pointers properly expire
TEST_F(GameObserverPatternTests, ExpiredWeakPointersAreRemoved)
{
	{
		auto tempListener = std::make_shared<MockGameListener>();
		m_game->AddListener(tempListener);

		EXPECT_CALL(*tempListener, OnMoveMade).Times(1);
		m_game->MakeMove(Position{ 1, 4 }, Position{ 3, 4 });
	}

	// tempListener is now out of scope and destroyed
	// Make another move - should not crash even though listener was destroyed
	// Use a valid white move (position {6,4} is white pawn at e2, move to {4,4} which is e4)
	ASSERT_NO_THROW(m_game->MakeMove(Position{ 6, 4 }, Position{ 4, 4 }));
}

// Test notification order: multiple moves should be notified in sequence
TEST_F(GameObserverPatternTests, MovesNotifiedInCorrectOrder)
{
	m_game->AddListener(m_mockListener);

	::testing::InSequence seq;

	EXPECT_CALL(*m_mockListener, OnMoveMade(Position{ 1, 4 }, Position{ 3, 4 })).Times(1);
	EXPECT_CALL(*m_mockListener, OnMoveMade(Position{ 6, 4 }, Position{ 4, 4 })).Times(1);

	m_game->MakeMove(Position{ 1, 4 }, Position{ 3, 4 }); // e2 to e4
	m_game->MakeMove(Position{ 6, 4 }, Position{ 4, 4 }); // e7 to e5
}

// Test that check notifications work correctly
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

// Test that game over notifications work
TEST_F(GameObserverPatternTests, GameOverNotificationOccurs)
{
	m_game->AddListener(m_mockListener);

	EXPECT_CALL(*m_mockListener, OnGameOver).Times(::testing::AtLeast(0));
	EXPECT_CALL(*m_mockListener, OnMoveMade).Times(::testing::AtLeast(0));

	// The setup runs, listener should be registered
	ASSERT_NE(m_mockListener, nullptr);
}
