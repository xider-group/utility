#include "event/test_event.hpp"

#include "utility/event/cursor_pos_event.hpp"
#include "utility/event/event.hpp"
#include "utility/event/key_event.hpp"
#include "utility/event/mouse_button_event.hpp"
#include "utility/event/quit_event.hpp"
#include "utility/math/vector.hpp"

using namespace utility::event;
using namespace utility::math;
using namespace tests::utility::event;

TEST_F(TestEvent, EventMetadataDefaults)
{
	QuitEvent event;
	EXPECT_EQ(event.getTimestamp(), 0u);
	EXPECT_EQ(event.getSequence(), 0u);
	EXPECT_EQ(event.getSourceId(), 0u);
}

TEST_F(TestEvent, EventMetadataChaining)
{
	QuitEvent event;
	Event &ref = event.setTimestamp(42).setSequence(7).setSourceId(3);
	EXPECT_EQ(&ref, &event);
	EXPECT_EQ(event.getTimestamp(), 42u);
	EXPECT_EQ(event.getSequence(), 7u);
	EXPECT_EQ(event.getSourceId(), 3u);
}

TEST_F(TestEvent, CursorPositionDelta)
{
	CursorPosEvent event;
	Vector2F pos { 12.5f, 7.0f };
	Vector2F delta { 0.5f, -1.0f };
	event.setPosition(pos).setDelta(delta);
	EXPECT_EQ(event.getPosition(), pos);
	EXPECT_EQ(event.getDelta(), delta);
}

TEST_F(TestEvent, KeyActionAndModifiers)
{
	KeyEvent event;
	event.setScancode(KeyEvent::ScanCode::A)
		.setKeycode(KeyEvent::KeyCode::A)
		.setAction(KeyEvent::Action::Repeat)
		.setModifiers(KeyEvent::KeyModifiers::Shift);
	EXPECT_EQ(event.getScancode(), KeyEvent::ScanCode::A);
	EXPECT_EQ(event.getKeycode(), KeyEvent::KeyCode::A);
	EXPECT_EQ(event.getAction(), KeyEvent::Action::Repeat);
	EXPECT_TRUE(event.getIsDownEvent());
	EXPECT_TRUE(event.getIsRepeatEvent());
	EXPECT_TRUE(event.isModifierSet(KeyEvent::KeyModifiers::Shift));
	EXPECT_FALSE(event.isModifierSet(KeyEvent::KeyModifiers::Ctrl));
}

TEST_F(TestEvent, MouseButtonModifiers)
{
	MouseButtonEvent event;
	Vector2F pos { 1.0f, 2.0f };
	event.setButton(MouseButtonEvent::Button::Right)
		.setPressed(true)
		.setPosition(pos)
		.setModifiers(KeyEvent::KeyModifiers::Alt);
	EXPECT_EQ(event.getButton(), MouseButtonEvent::Button::Right);
	EXPECT_TRUE(event.isButtonPressed());
	EXPECT_EQ(event.getPosition(), pos);
	EXPECT_EQ(event.getModifiers(), KeyEvent::KeyModifiers::Alt);
}
