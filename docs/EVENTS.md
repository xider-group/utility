# Event catalogue

`utility::event` owns the platform-independent event values. Platforms convert
their native events to these types; consumers subscribe to the exact concrete
type. Every event carries optional capture metadata from `Event`:

- `getTimestamp()`: monotonic capture time in nanoseconds, or `0`;
- `getSequence()`: zero-based order within one poll;
- `getSourceId()`: opaque window or session identifier, or `0`.

Events are plain values built by their producers. There are no event factories.
Where GLFW and OpenXR describe the same concept they use the same utility event
(for example `TextInputEvent`).

## GLFW mapping

| GLFW callback | Utility event |
| --- | --- |
| key | `KeyEvent` (press/repeat/release, scancode, key code, modifiers) |
| char | `TextInputEvent` |
| cursor position | `CursorPosEvent` (position and delta) |
| cursor enter | `CursorEnterEvent` |
| mouse button | `MouseButtonEvent` (button, pressed, position, modifiers) |
| scroll | `ScrollEvent` |
| drop | `DropEvent` |
| window close | `WindowCloseEvent` |
| window size | `WindowSizeEvent` |
| framebuffer size | `FramebufferSizeEvent` |
| window content scale | `WindowContentScaleEvent` |
| window position | `WindowPosEvent` |
| window focus | `WindowFocusEvent` |
| window iconify | `WindowIconifyEvent` |
| window maximize | `WindowMaximizeEvent` |
| window refresh | `WindowRefreshEvent` |
| joystick configuration | `JoystickConfigurationEvent` |
| monitor configuration | `MonitorEvent` |

GLFW has no callbacks for raw joystick and gamepad state. `evan` samples them
once per poll and emits `JoystickStateEvent` and `GamepadStateEvent` when the
value changes. `evan::MovementEvent` remains an engine-internal derived event.
`QuitEvent` is engine/application lifecycle, synthesized by evan when the
platform reports that it should close.

## OpenXR 1.1 core mapping

| OpenXR event | Utility event |
| --- | --- |
| `XrEventDataEventsLost` | `EventsLostEvent` |
| `XrEventDataInstanceLossPending` | `InstanceLossPendingEvent` |
| `XrEventDataSessionStateChanged` | `SessionStateChangedEvent` |
| `XrEventDataReferenceSpaceChangePending` | `ReferenceSpaceChangePendingEvent` |
| `XrEventDataInteractionProfileChanged` | `InteractionProfileChangedEvent` |

## Meta Quest 2/3 extension mapping

Extension events are emitted only when the runtime advertises and evan enables
the owning extension.

| Extension | Utility events |
| --- | --- |
| `XR_KHR_visibility_mask` | `VisibilityMaskChangedEvent` |
| `XR_FB_display_refresh_rate` | `DisplayRefreshRateChangedEvent` |
| `XR_EXT_performance_settings` | `PerfSettingsNotificationEvent` |
| `XR_FB_passthrough` | `PassthroughStateChangedEvent` |
| `XR_FB_spatial_entity_query` | `SpaceQueryResultsAvailableEvent`, `SpaceQueryCompleteEvent` |
| `XR_FB_spatial_entity_storage` | `SpaceSaveCompleteEvent`, `SpaceEraseCompleteEvent` |
| `XR_EXT_user_presence` | `UserPresenceChangedEvent` |
| `XR_META_virtual_keyboard` | `VirtualKeyboardCommitTextEvent`, `VirtualKeyboardBackspaceEvent`, `VirtualKeyboardEnterEvent`, `VirtualKeyboardShownEvent`, `VirtualKeyboardHiddenEvent` |
| `XR_META_boundary_visibility` | `BoundaryVisibilityChangedEvent` |
| `XR_META_passthrough_layer_resumed` | `PassthroughLayerResumedEvent` |

Haptic events are outgoing commands and are never polled. Hand tracking and
action samples are produced from OpenXR actions, not from `xrPollEvent`, and
keep their `Hand*Event` types.
