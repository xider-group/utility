# Migrating to the utility::Engine Interface 1.0

This note records the old → new changes required by
[ENGINE_CONTRACT.md](ENGINE_CONTRACT.md) (contract v3, interface version 1.0,
`utility::Engine::kEngineInterfaceVersion == 0x00010000`). The public API/ABI
change is tracked by utility#173; per `AGENTS.md` it requires maintainer
approval, recorded in the pull request that introduces it.

## Rebuild together

Even a minor interface bump is not ABI-compatible: the vtable and base class
layout changed (`getScissor()` became virtual, defaulted virtuals were added,
`_lastError` was added to the base). `utility`, `evan`, `guillaume` and all
test doubles must be rebuilt from the same `utility` revision (contract §13
V2). Merge order: utility → evan → guillaume, each CI green on the new utility
before bumping the next repository's pin.

## Old → new

| Area | Old behaviour | Interface 1.0 |
|---|---|---|
| `EngineError` / `isFatal` | No utility error enum. | `utility::EngineError::{RuntimeError=1, DeviceLost, RuntimeLost, OutOfMemory}`; `utility::isFatal(EngineError)` is always `true`. Recoverable backend states are never reported (X1, X7). |
| Interface version | None. | `Engine::kEngineInterfaceMajor = 1`, `kEngineInterfaceMinor = 0`, `kEngineInterfaceVersion = (major << 16) | minor = 0x00010000` (V1). |
| `getLastError()` | Not on `utility::Engine`. evan exposed a concrete `evan::Error getLastError() const`. | New `virtual std::optional<EngineError> getLastError() const` (default `nullopt`); protected `void setLastError(EngineError)` records the first fatal error, sticky and never cleared (X2). **evan:** rename or replace its concrete `evan::Error getLastError() const` to avoid the name clash, and map fatal `evan::Error` values through `setLastError()` (X7, Appendix A). |
| `present()` / frame calls | `present()` was `void` with no latch; calling it without an update was undefined. | `present()` stays `void`; status is reported through `EngineError`/`getLastError()`. A presentability latch is disarmed at construction, armed by a completed `update()`, disarmed by a submitting `present()`; `present()` while disarmed is a warned no-op leaving the latch and pending scissor intact (F2). A fatal error during `present()` is recorded and returns normally (X5). |
| `getViewportSize()` | `ViewportSize` typedef existed but no query. | New `virtual ViewportSize getViewportSize() const` defaulting to `getView().getViewportSize()` (Q2). |
| `getScissor()` | Non-virtual base accessor. | **`virtual`**. Overrides of `setScissor`/`clearScissor` must delegate to the base or override `getScissor()` consistently (S1). Existing callers keep compiling. |
| `setScissor`/`clearScissor` | Scissor state could persist across frames (evan behaviour). | Single-frame global scissor (**confirmed**, utility#175): top-left origin, y-down framebuffer pixels, stored value returned unmodified, clamped at application; last `setScissor` wins (no stack); consumed only by a submitting `present()` and by a fatal `present()` that records the error; no-op `present()` and fatal errors recorded elsewhere do not reset it (S1–S6, X5). |
| `getView()` | evan threw when no platform view existed. | Must **never throw**; immediately after construction and after a fatal error with no real view it returns the fallback view (identity pose, `makeSymmetricFieldOfView(π/3, 1)`, near `1.0`, far `1000.0`, viewport `{0,0}`); after a real view was returned it caches and returns the last real view after a fatal error without touching the platform (Q1). Consumers raycast only after a non-zero `getViewportSize()` (Q1, Q2). |
| `updateObject(object, id)` | Returning `false` could leave the old object alive. | Returning `false` always makes the id not live (release before returning, whether invalid input or backend failure); consumers retry with `createObject()` and must check the new id against `0` (O2, O4). |
| `removeObject(object, id)` | Renderable argument was passed through. | Removes by `id` only; the `object` argument is ignored (may be null or stale) and kept for source compatibility (O5). |
| Objects and ids | Weak validation; ids could be reused in some doubles. | Valid renderable requires non-null, non-empty mesh list, every mesh non-null with ≥1 vertex; empty/unknown material is rejected or resolved to a documented existing default material (never a valid id silently skipped); ids are non-zero, unique for the instance lifetime, never reused, instance-scoped; engine copies geometry and never retains the `Renderable` `shared_ptr`; snapshot semantics (O1–O9). |
| `getDeltaTime()` | `0.0f` ambiguous. | `0.0f` only when no clock or no `update()` has completed; clock-backed implementations return `> 0` after every completed `update()`, and previous completed value in later handlers; clamping stays in the consumer (Q4). |
| Viewport input capture | Implementations could shadow the flag. | Flag is base-owned only (`_shouldCaptureViewportInput`, default `true`); no shadow members/accessors; toggles through `Engine &` (including from handlers) take effect at the next read; buffered camera events are discarded when observed `false`, not replayed; dispatch to the UI is unaffected (I1–I4, E6). |
| Events | Handler pointer could not be relied on after dispatch. | Single base-owned callback; synchronous dispatch inside `pollEvents()` in poll order, at most once per dispatchable event; handler may move/replace the `shared_ptr` and the implementation must not touch it afterwards (copy needed data before dispatch); utility-defined input events are never withheld; empty callback discards; handler exceptions propagate unchanged (E1–E9). |
| Text input extension | No caret rectangle or keyboard-inset reporting. | Additive minor extension (utility#164, contract §9 T8 / Q12): `TextInputRequest::setCaretRect()`/`getCaretRect()` in top-left y-down surface pixels (default zero-size = unknown; reuses `utility::math::RectF` aliased by `graphic::ScissorRect`), `utility::event::KeyboardInsetEvent` reporting occluded surface height in pixels (`0` hidden; published from `pollEvents()`), and `virtual float Engine::getKeyboardInset() const` default `0` as a convenience query (event is the source of truth). Existing engines/hosts keep compiling and behaving as before. |
| Errors after fatal | Backend-dependent. | Fatal error is sticky first-error-wins; post-fatal `pollEvents`/`clear`/`update`/`present`/`createObject`/`updateObject`/`removeObject`/text-input calls are no-ops (`0`/`false`) and queries keep answering; no engine method throws except `bad_alloc`; handler exceptions propagate from `pollEvents()` (X4–X6, Y1–Y4). |

## Test doubles and conformance

Reuse `headers/utility/testing/recording_engine.hpp`
(`utility::testing::RecordingEngine`) and
`headers/utility/testing/engine_contract.hpp`
(`utility::testing::EngineContract`) instead of copying assertions. The
macros `UTILITY_INSTANTIATE_ENGINE_CONTRACT` and
`UTILITY_INSTANTIATE_RECORDING_ENGINE_CONTRACT` generate GoogleTest cases from
an engine factory. See contract §14.3 for rules that are not testable
in-process.
