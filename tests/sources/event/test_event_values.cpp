#include "event/test_event.hpp"

#include <sstream>

#include "utility/event/cursor_enter_event.hpp"
#include "utility/event/cursor_pos_event.hpp"
#include "utility/event/text_editing_event.hpp"
#include "utility/event/drop_event.hpp"
#include "utility/event/joystick_events.hpp"
#include "utility/event/keyboard_inset_event.hpp"
#include "utility/event/pointer_event.hpp"
#include "utility/event/scroll_event.hpp"
#include "utility/event/text_input_event.hpp"
#include "utility/event/text_input_request.hpp"
#include "utility/event/window_events.hpp"
#include "utility/event/xr_events.hpp"
#include "utility/event/xr_extension_events.hpp"
#include "utility/math/vector.hpp"

using namespace utility::event;
using namespace utility::math;
using namespace tests::utility::event;

TEST_F(TestEvent, CursorPosDefaultsAndStream)
{
	CursorPosEvent event;
	EXPECT_EQ(event.getPosition(), (Vector2F { 0, 0 }));
	EXPECT_EQ(event.getDelta(), (Vector2F { 0, 0 }));
	std::ostringstream stream;
	stream << event;
	EXPECT_NE(stream.str().find("CursorPosEvent"), std::string::npos);
}

TEST_F(TestEvent, ScrollStoresOffset)
{
	ScrollEvent event;
	Vector2F offset { 0.5f, -1.0f };
	event.setOffset(offset);
	EXPECT_EQ(event.getOffset(), offset);
}

TEST_F(TestEvent, CursorEnterStoresState)
{
	CursorEnterEvent event;
	event.setEntered(true);
	EXPECT_TRUE(event.isEntered());
}

TEST_F(TestEvent, DropStoresPaths)
{
	DropEvent event;
	event.setPaths({ "/tmp/a", "/tmp/b" });
	EXPECT_EQ(event.getCount(), 2u);
	EXPECT_EQ(event.getPaths()[1], "/tmp/b");
}

TEST_F(TestEvent, TextEventsStoreText)
{
	TextInputEvent input;
	input.setText("hello");
	EXPECT_EQ(input.getText(), "hello");

	TextEditingEvent editing;
	editing.setText("hel").setStart(1).setLength(2);
	EXPECT_EQ(editing.getText(), "hel");
	EXPECT_EQ(editing.getStart(), 1);
	EXPECT_EQ(editing.getLength(), 2);
}

TEST_F(TestEvent, TextInputRequestDefaultsAndSetters)
{
	TextInputRequest request;
	EXPECT_TRUE(request.getText().empty());
	EXPECT_EQ(request.getSelectionStart(), 0);
	EXPECT_EQ(request.getSelectionLength(), 0);
	EXPECT_EQ(request.getInputType(), TextInputRequest::InputType::Text);

	const RectF caret { 10.0f, 20.0f, 2.0f, 24.0f };
	request.setText("line").setSelection(1, 2).setCaretRect(caret);
	EXPECT_EQ(request.getText(), "line");
	EXPECT_EQ(request.getSelectionStart(), 1);
	EXPECT_EQ(request.getSelectionLength(), 2);
	EXPECT_EQ(request.getCaretRect(), caret);
}

TEST_F(TestEvent, KeyboardInsetClampsNegativeValues)
{
	KeyboardInsetEvent event;
	event.setInset(-10.0f);
	EXPECT_FLOAT_EQ(event.getInset(), 0.0f);
	event.setInset(120.0f);
	EXPECT_FLOAT_EQ(event.getInset(), 120.0f);
}

TEST_F(TestEvent, PointerStoresFields)
{
	PointerEvent event;
	event.setPointerId(7)
		.setPhase(PointerEvent::Phase::Move)
		.setKind(PointerEvent::Kind::Touch)
		.setPosition(Vector2F { 10.0f, 20.0f })
		.setPressure(0.75f)
		.setTimestamp(1234);
	EXPECT_EQ(event.getPointerId(), 7u);
	EXPECT_EQ(event.getPhase(), PointerEvent::Phase::Move);
	EXPECT_EQ(event.getKind(), PointerEvent::Kind::Touch);
	EXPECT_FLOAT_EQ(event.getPressure(), 0.75f);
	EXPECT_EQ(event.getTimestamp(), 1234u);
}

TEST_F(TestEvent, WindowEventsStorePayloads)
{
	EXPECT_EQ(WindowSizeEvent(640, 480).getWidth(), 640);
	EXPECT_EQ(FramebufferSizeEvent(1280, 960).getHeight(), 960);
	EXPECT_FLOAT_EQ(WindowContentScaleEvent(2.0f, 1.5f).getYScale(), 1.5f);
	EXPECT_EQ(WindowPosEvent(-20, 30).getX(), -20);
	EXPECT_TRUE(WindowFocusEvent(true).isFocused());
	EXPECT_TRUE(WindowIconifyEvent(true).isIconified());
	EXPECT_TRUE(WindowMaximizeEvent(true).isMaximized());
	(void)WindowCloseEvent {};
	(void)WindowRefreshEvent {};
}

TEST_F(TestEvent, JoystickEventsStoreState)
{
	JoystickConfigurationEvent config(1, true, "Pad", "guid", true);
	EXPECT_EQ(config.getJoystickId(), 1);
	EXPECT_TRUE(config.isConnected());
	EXPECT_EQ(config.getName(), "Pad");
	EXPECT_TRUE(config.isGamepad());

	JoystickStateEvent state(1, { 0.5f }, { 1 }, { 2 });
	EXPECT_EQ(state.getAxes().size(), 1u);
	EXPECT_EQ(state.getButtons()[0], 1u);
	EXPECT_EQ(state.getHats()[0], 2u);

	std::array<std::uint8_t, GamepadStateEvent::ButtonCount> buttons {};
	buttons[0] = 1;
	std::array<float, GamepadStateEvent::AxisCount> axes {};
	axes[2] = -0.5f;
	GamepadStateEvent gamepad(1, buttons, axes);
	EXPECT_EQ(gamepad.getButtons()[0], 1u);
	EXPECT_FLOAT_EQ(gamepad.getAxes()[2], -0.5f);

	MonitorEvent monitor(3, false);
	EXPECT_EQ(monitor.getMonitorId(), 3u);
	EXPECT_FALSE(monitor.isConnected());
}

TEST_F(TestEvent, XrCoreEventsStorePayloads)
{
	EXPECT_EQ(EventsLostEvent(9).getLostEventCount(), 9u);
	EXPECT_EQ(InstanceLossPendingEvent(100).getLossTime(), 100);

	SessionStateChangedEvent state(SessionState::Focused, 200);
	EXPECT_EQ(state.getState(), SessionState::Focused);
	EXPECT_EQ(state.getChangeTime(), 200);

	ReferenceSpaceChangePendingEvent change(ReferenceSpaceType::Stage, 300,
											false, {});
	EXPECT_EQ(change.getReferenceSpaceType(), ReferenceSpaceType::Stage);
	EXPECT_EQ(change.getChangeTime(), 300);
	EXPECT_FALSE(change.isPoseValid());
	(void)InteractionProfileChangedEvent {};
}

TEST_F(TestEvent, XrExtensionEventsStorePayloads)
{
	VisibilityMaskChangedEvent mask(ViewConfigurationType::PrimaryStereo, 1);
	EXPECT_EQ(mask.getViewIndex(), 1u);

	DisplayRefreshRateChangedEvent rate(72.0f, 90.0f);
	EXPECT_FLOAT_EQ(rate.getToRefreshRate(), 90.0f);

	PerfSettingsNotificationEvent perf(PerfSettingsDomain::Gpu,
									   PerfSettingsSubDomain::Thermal,
									   PerfSettingsNotificationLevel::Warning,
									   PerfSettingsNotificationLevel::Impaired);
	EXPECT_EQ(perf.getSubDomain(), PerfSettingsSubDomain::Thermal);
	EXPECT_EQ(perf.getToLevel(), PerfSettingsNotificationLevel::Impaired);

	EXPECT_EQ(PassthroughStateChangedEvent(3).getFlags(), 3u);
	EXPECT_EQ(SpaceQueryResultsAvailableEvent(4).getRequestId(), 4u);
	EXPECT_EQ(SpaceQueryCompleteEvent(4, 0).getResult(), 0);
	EXPECT_EQ(SpaceSaveCompleteEvent(4, 0, 5, 6).getSpace(), 5u);
	EXPECT_EQ(SpaceEraseCompleteEvent(4, 0, 5, 6).getLocation(), 6u);
	EXPECT_TRUE(UserPresenceChangedEvent(true).isUserPresent());
	EXPECT_EQ(VirtualKeyboardCommitTextEvent("ok").getText(), "ok");
	(void)VirtualKeyboardBackspaceEvent {};
	(void)VirtualKeyboardEnterEvent {};
	(void)VirtualKeyboardShownEvent {};
	(void)VirtualKeyboardHiddenEvent {};
	EXPECT_EQ(BoundaryVisibilityChangedEvent(BoundaryVisibility::Suppressed)
				  .getBoundaryVisibility(),
			  BoundaryVisibility::Suppressed);
	EXPECT_EQ(PassthroughLayerResumedEvent(8).getLayer(), 8u);
}
