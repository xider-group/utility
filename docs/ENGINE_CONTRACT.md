# utility::Engine Contract — v3

- Status: **Normative**. Adopted contract for `utility::Engine`; supersedes the v0 baseline (as-is record in `v0.md`) and the draft iterations v1 and v2.
- Document revision: **v3** — conformance-baseline and consistency fixes from iteration 3 (N2-M1, N2-m1…N2-m4). Interface version stays **1.0** (V2, V2.1).
- Conformance baseline: **v3 is the first issued conformance baseline.** v0 was an as-is record; v1 and v2 were draft iterations, never released, against which no implementation was certified. They contained two internal contradictions resolved in the drafts: a fallback view that failed `View`'s own validation (fixed by the concrete perspective fallback in Q1) and an assumption that the reference implementation had a default-material fallback it did not have (fixed by O1). Implementations and the conformance suite target this document; §13 governs later changes.
- Interface version: **1.0** (`Engine::kEngineInterfaceVersion == 0x00010000`).
- Applies to: `utility` (defines the interface), `evan` (reference implementation), `guillaume` (consumer), any new UI consumer, and any mock/test double.
- Scope: the `utility::Engine` interface only — roles, surface, base-owned state, frame/call sequence, objects, events, queries, scissor, viewport-input capture, text input, errors, exceptions, lifecycle/threading/reentrancy, capability rules, versioning, and testability expectations. Nothing in this document specifies renderer internals, windowing, or evan-specific extended APIs.
- Confirmation record (utility#175): Open questions 3 and 4 — the single per-frame global scissor auto-cleared after `present()` and top-left, y-down framebuffer-pixel coordinates — are **confirmed** as normative decisions. The rules in §7 S1–S6 are unchanged.
- Extension note (utility#164): the caret rectangle on `TextInputRequest` and keyboard-inset reporting (`KeyboardInsetEvent`, `Engine::getKeyboardInset()`) are implemented as the additive minor extension described in §9 T8 and Open question 12; they do not alter the v3 rules.
- Migration guide: [ENGINE_MIGRATION_1_0.md](ENGINE_MIGRATION_1_0.md). Conformance suite and reference double: `headers/utility/testing/engine_contract.hpp` and `headers/utility/testing/recording_engine.hpp` (see §14).

Conformance keywords: **MUST**, **MUST NOT**, **SHOULD**, **MAY** are used in the RFC 2119 sense. Each normative rule carries an identifier (e.g. `O4`, `X5`) so that tests and reviews can cite it.

---

## 1. Roles and ownership

1.1 **utility** defines `utility::Engine` (in `utility/headers/utility/engine.hpp`), its base state, and the value/event types it uses (`utility::graphic::*`, `utility::event::*`, `utility::EngineError`). `utility::Engine` is the *only* interface a consumer may depend on. Concrete implementation types and their extended APIs (`evan::Engine::render`, offscreen targets, AR state, frame stats, instancing, cull overrides, `setObjectTransform`, `setObjectOffscreenVisible`, `addMesh`, `addMeshWithMaterial`, …) are **not** part of this contract.

1.2 **evan** is the reference implementation. It MUST implement every rule marked for implementations.

1.3 **guillaume** is a consumer. It owns the engine as `std::unique_ptr<utility::Engine>` in `Application`, passes `utility::Engine &` to its systems and `SceneManager`, and drives the frame loop. A second UI consumer (new UI) MUST be possible without changes to `utility` or `evan`.

1.4 Test doubles (`guillaume`'s `EngineMock`, `NoopEngine`, `EngineProbe`, `utility`'s `StubEngine`) are implementations for the rules that are observable without a GPU; they MUST obey the same failure, id, and state rules (see §14).

1.5 The engine instance is owned by exactly one consumer at a time and is driven by exactly one frame loop (see §11). The consumer owns rendering policy (which objects exist, where the scissor is, whether viewport input goes to the UI).

---

## 2. Normative interface surface

```cpp
namespace utility
{
    /**
     * Fatal engine failures. Every value is fatal: the consumer must stop
     * driving the engine and tear it down. Recoverable backend conditions
     * (suboptimal swapchain, out-of-date swapchain, not-ready) are handled by
     * the implementation and are never reported here.
     */
    enum class EngineError : std::uint32_t
    {
        RuntimeError = 1, // unspecified fatal backend / renderer failure
        DeviceLost,       // GPU device lost
        RuntimeLost,      // XR session / instance lost
        OutOfMemory,      // host or device allocation failure
    };

    [[nodiscard]] constexpr bool isFatal(EngineError) noexcept { return true; }

    class Engine:
        protected utility::logging::Loggable<Engine,
                                             utility::logging::DefaultLogger>
    {
    public:
        using ViewportSize = utility::math::Vector2F;

        using Handler =
            std::function<void(std::shared_ptr<utility::event::Event> &)>;

        static constexpr std::uint32_t kEngineInterfaceMajor = 1;
        static constexpr std::uint32_t kEngineInterfaceMinor = 0;
        static constexpr std::uint32_t kEngineInterfaceVersion =
            (kEngineInterfaceMajor << 16) | kEngineInterfaceMinor;

        Engine(void);
        virtual ~Engine(void) = default;

        // ---- Base-owned state, non-virtual, not overridable (I1, E1, S1) ----
        bool shouldCaptureViewportInput(void) const;
        void setShouldCaptureViewportInput(bool capture);
        void setEventCallback(const Handler &callback);

        // ---- Pure virtual ----
        virtual void clear(void) = 0;
        virtual void present(void) = 0;
        virtual utility::graphic::SizeF
            measureText(const utility::graphic::Text &text) const = 0;
        virtual size_t
            createObject(std::shared_ptr<utility::graphic::Renderable> object) = 0;
        virtual bool
            updateObject(std::shared_ptr<utility::graphic::Renderable> object,
                         size_t objectID) = 0;
        virtual bool
            removeObject(std::shared_ptr<utility::graphic::Renderable> object,
                         size_t objectID) = 0;
        virtual utility::graphic::ViewF getView(void) const = 0;
        virtual void pollEvents(void) = 0;
        virtual void update(void) = 0;

        // ---- Virtual, with contract-bearing defaults ----
        virtual float getDeltaTime(void) const;                     // 0.0f
        virtual ViewportSize getViewportSize(void) const;           // from getView()
        virtual std::optional<EngineError> getLastError(void) const; // nullopt
        virtual void setScissor(const utility::graphic::ScissorRect &rect);
        virtual void clearScissor(void);
        virtual std::optional<utility::graphic::ScissorRect>
            getScissor(void) const;
        virtual void
            requestTextInput(const utility::event::TextInputRequest &request);
        virtual void cancelTextInput(void);
        virtual bool isTextInputAvailable(void) const;              // false

    protected:
        Handler &getEventCallback(void);
        void setLastError(EngineError error); // records the first fatal error

    private:
        Handler _callback;                              // empty by default
        bool _shouldCaptureViewportInput { true };
        std::optional<utility::graphic::ScissorRect> _scissor { std::nullopt };
        std::optional<EngineError> _lastError { std::nullopt };
    };

    template<typename Type>
    concept InheritFromEngine = std::is_base_of_v<Engine, Type>;
} // namespace utility
```

### 2.1 Changes of signature/semantics relative to v0

- Added `EngineError`, `isFatal`, `kEngineInterfaceMajor/Minor/Version`.
- Added virtuals with defaults: `getViewportSize()`, `getLastError()`, protected `setLastError()`.
- `getScissor()` is now **virtual** (was non-virtual). An override of `setScissor`/`clearScissor` MUST either delegate to the base implementation or override `getScissor()` consistently (S1).
- `getView()` MUST NOT throw (Q1). `getLastError()` is a new virtual: a concrete class MUST NOT declare a method with the same name and a different return type (evan's concrete `evan::Error getLastError() const` must be renamed or replaced; see Appendix A).
- All other signatures are unchanged from v0.

### 2.2 Base-class state

The base owns and is the single source of truth for: the event callback (`_callback`), the viewport-input capture flag (`_shouldCaptureViewportInput`, default `true`), the pending scissor rectangle (`_scissor`, default `nullopt`), and the recorded fatal error (`_lastError`, default `nullopt`). Implementations MUST NOT declare separate copies ("shadow" members or accessors) of any of these; they read and write them only through the base accessors listed above (C1, S1, X2).

---

## 3. Frame model and calling sequence

### 3.1 Definitions

- **Frame**: one iteration of the consumer's loop: `pollEvents()`, `clear()`, `update()`, zero or more object/query/input calls, `present()`.
- **Live object**: an object created by `createObject` that has not been removed (`removeObject` returned true), invalidated (failed `updateObject`, O4), or invalidated by a fatal error (X4).
- **Dispatchable event**: a polled event that the implementation delivers to the callback (§5). Implementation-internal events (E5) are not dispatchable.

### 3.2 Consumer calling sequence (normative)

- **F1.** The consumer drives frames on a single thread (the *owner thread*, §11). Per frame it MUST call, in this relative order: `pollEvents()`, `clear()`, `update()`, `present()` — each exactly once, with any number of object/query/input calls interleaved anywhere in the frame (before `pollEvents`, between the four calls, inside event handlers, or after `present` for the next frame).
- **F2.** `present()` is the only call that records and submits a frame. The engine keeps a **presentability latch** (N-m4): the latch starts **disarmed** at construction; a completed `update()` **arms** it for exactly one submission; a `present()` while armed submits the frame and **disarms** it; a `present()` while disarmed is a no-op — it MUST NOT submit, MUST NOT touch the device, MUST NOT throw, MUST log a warning, leaves the pending scissor untouched (S4), and does not change the latch. Consequently: `present()` before any completed `update()` is a no-op, and a `present()` after a submitting `present()` is a no-op until another `update()` completes (so `update → present → update → present` submits twice, while `update → present → present` submits once). Calling `update()` or `present()` more than once within one frame as defined in §3.1 is an F1 violation (F7) except for the no-op cases defined here; the latch rule makes those cases deterministic rather than undefined.
- **F3.** `clear()` begins the frame's render target: it clears the colour and depth target for the frame. It MAY be a no-op if the implementation clears at the start of `present()`. It never unregisters, removes, or modifies objects.
- **F4.** `update()` advances engine state: it MUST complete delta-time calculation for the frame (Q4) and MUST process viewport-input capture per §8. Consumer logic does not live here.
- **F5.** Visibility: every object created, updated, or removed before `present()` in a frame MUST be reflected in that `present()`. `present()` renders exactly the set of live objects at the moment it is called, each with its most recent successfully created/updated state. Changes made after `present()` in the call order apply to the next frame.
- **F6.** `setScissor`/`clearScissor` made before `present()` apply to that `present()` (S3). `setShouldCaptureViewportInput` made before `pollEvents()` or `update()` is honoured by that call, including a toggle made from inside an event handler (I3). `requestTextInput`/`cancelTextInput` take effect immediately (T2, T3). A mock with no rendering still follows F2, F5 (as bookkeeping of its live-object set), and F6 (as stored scissor state).
- **F7.** Any violation of F1 beyond what F2 and X6 cover is undefined behaviour; implementations are not required to detect it (they MAY log/assert in debug builds). In particular, after a fatal error has been recorded the consumer MAY abandon the rest of the frame without violating F1 (X6).
- **F8.** Canonical loop (guillaume's `Application::routine` already matches this order):

```cpp
engine.pollEvents();                // dispatch events; handlers may call queries/object methods
engine.clear();                     // begin frame target
engine.update();                    // delta time; viewport-input capture
// ECS phases: measureText, getView/getViewportSize, clip -> setScissor/clearScissor,
// render systems -> createObject/updateObject/removeObject, focus -> setShouldCaptureViewportInput
engine.present();                   // submit; clears pending scissor; fatal errors recorded
if (engine.getLastError()) { /* stop loop, tear down */ }
```

- **F9.** Legal before the first frame: every query, every object method, `setScissor`/`clearScissor`, `setEventCallback`, `setShouldCaptureViewportInput`, `requestTextInput`/`cancelTextInput`/`isTextInputAvailable`. The engine MUST be usable immediately after construction (F5, Q1, Q2, Q5).

---

## 4. Objects

- **O1.** *Valid renderable*: a `std::shared_ptr<utility::graphic::Renderable>` that is non-null, whose `getMeshes()` is non-empty, every element of which is non-null, and every mesh has at least one vertex. An empty or unknown `getMaterialName()` MUST be resolved before upload: the implementation either treats it as a create/update failure (`createObject` returns `0`, `updateObject` returns `false`) or substitutes its documented default material (N-M3). An implementation that substitutes MUST resolve to an existing material id — it MUST NOT upload the object keyed to an unknown material id that the draw path will silently skip. Consumers SHOULD pass a material name supplied by the application's resource provider; the engine resolves it per this rule (N2-m3).
- **O2.** `createObject(object)`:
  - If `object` is null, is not a valid renderable (O1), or a fatal error has been recorded: returns `0`, logs a warning, creates nothing, and MUST NOT dereference any null mesh entry.
  - Otherwise returns a non-zero id; the object becomes live under that id and is rendered from the next `present()` (F5).
  - `0` always means failure, on every implementation. Consumers MUST check for `0` and treat it as "not created" (retry later or skip). They MAY pass the resulting id to `updateObject`/`removeObject` (each returns `false` with no other effect, per O3) but MUST NOT rely on any result other than `false` (N-m3).
- **O3.** Object ids (`size_t`):
  - Non-zero; opaque (no arithmetic or ordering meaning).
  - Unique for the lifetime of the engine instance: an id returned by `createObject` is never returned again by that instance, even after `removeObject` or a failed `updateObject` (implementations MUST use a monotonically increasing counter and/or generation, never recycle).
  - Scoped to the creating engine instance. Any id not currently live on the engine being called — `0`, unknown, from another engine, already removed, killed by a failed update — makes `updateObject` and `removeObject` return `false` with no other effect.
- **O4.** `updateObject(object, objectID)`:
  - `object` is the **complete new state** (geometry and material) of the object; it is not a patch. The consumer MUST pass a valid renderable on every update.
  - Returns `true` iff the object was updated; then `objectID` is still live with the new state, visible at the next `present()`.
  - Returns `false` in every other case (unknown/dead id, null/invalid renderable, backend failure, fatal error). **Postcondition on `false`: `objectID` is not live.** If it was live before the call, the implementation MUST release it before returning, whether the failure was invalid input or a backend failure. The consumer may therefore recover by calling `createObject` again without calling `removeObject` first, and a mock MUST mirror this (removing the object from its live set on `false`). The consumer MUST check the new id from that `createObject` against `0` (O2).
- **O5.** `removeObject(object, objectID)`:
  - Removes by id only. The `object` parameter is ignored entirely (it may be null, stale, or a different renderable); it is kept in the signature only for source compatibility.
  - Returns `true` iff `objectID` was live; the id is dead afterwards and never reused (O3). Returns `false` with no effect if the id was not live. Calling it twice for the same id yields `true` then `false`.
- **O6.** Rendering guarantee: implementations that draw MUST submit only valid renderables (O1) for live objects; null mesh entries, empty mesh lists, and meshes without vertices must never reach the renderer (C4).
- **O7.** Renderable lifetime (M7): the engine **copies** the geometry, vertex/index data, and material name it needs during `createObject`/`updateObject`. It MUST NOT retain the `Renderable` `shared_ptr` and MUST NOT dereference it after the call returns. The consumer may drop its reference immediately after the call. A consumer that caches the renderable (as guillaume's `RenderHandle` does) is allowed; the cache is then a convenience, not a lifetime requirement, and may be dropped.
- **O8.** Snapshot semantics: mutating a `Mesh`/`Renderable` after `createObject`/`updateObject` has no effect on the engine until the next `updateObject` with a valid renderable.
- **O9.** Inventory limits: the number of simultaneously live objects is implementation-defined; when exhausted, `createObject` returns `0` (O2). There is no contract-level maximum.

---

## 5. Events

- **E1.** Exactly one callback slot, owned by the base (`_callback`, empty by default). `setEventCallback(const Handler &)` replaces it; passing an empty `Handler` clears it. These are non-virtual and not overridable.
- **E2.** `pollEvents()` polls the platform once, converts each platform item to a `std::shared_ptr<utility::event::Event>`, and dispatches each dispatchable event through the callback **synchronously, on the owner thread, inside `pollEvents()`, at most once per event**, in poll order. The implementation MAY synthesize events (e.g. a `QuitEvent` when the platform reports should-close); synthetic events are dispatched after the platform events of that call, at most one of each kind per `pollEvents()`. No callback is ever invoked outside `pollEvents()`.
- **E3.** If the callback slot is empty, no dispatch happens; polled events are discarded (not queued for a later callback, except that the implementation may hold its own copies for internal use per E5). Setting a callback later never delivers events polled while it was empty.
- **E4.** The handler signature is `void(std::shared_ptr<Event> &)`. The handler MAY move from the reference (leaving it null), assign a different pointer, or leave it unchanged. Because of this, after the callback returns the implementation MUST NOT read, write, or dereference the `shared_ptr` it passed (nor the `Event` through it). Any data the implementation needs after dispatch (for example events to feed viewport control in `update()`) it MUST copy into its own container **before** invoking the callback (M5). The implementation invokes the callback once per dispatchable event and does not inspect the pointer afterwards.
- **E5.** Implementation-internal events (M6): an implementation MAY consume some polled events purely for its own viewport/camera control and withhold them from dispatch. Withheld events MUST be documented by the implementation and MUST NOT include: `utility::event::TextInputEvent`, `utility::event::TextEditingEvent`, pointer move/button/wheel events, touch events, discrete key press/release events, or any utility-defined event type that carries user input for the UI. Implementation-specific types (e.g. evan's continuous movement type) MAY be withheld; those types are not part of this contract and consumers MUST NOT depend on them.
- **E6.** Delivery is independent of `shouldCaptureViewportInput()` (§8): every dispatchable event is delivered whether capture is on or off (M6).
- **E7.** Exceptions thrown by the handler are not caught or translated: they propagate out of `pollEvents()` unchanged (see §10.2). Events not yet dispatched in that call are discarded; the engine MUST remain usable for the next frame (unless a fatal error was recorded).
- **E8.** Event pointer contents: events are heap objects owned by the `shared_ptr` chain; once the handler moves the pointer, the handler (e.g. guillaume's `EventBus`) owns it. The implementation's internal copy (E4) keeps its own reference.
- **E9.** `setEventCallback()` MUST be called only outside the `pollEvents()`…`present()` window of a frame: before the first `pollEvents()` of a frame (e.g. in the constructor) or after `present()` has returned. Calling it while `pollEvents()`..`present()` of the same frame is in progress, or from inside the handler, is undefined behaviour (L5, m9). The callback installed before `pollEvents()` is the one used for that frame.

---

## 6. Queries

### 6.1 `getView() const -> utility::graphic::ViewF` (C3)

- **Q1.** `getView()` **always returns a valid, finite `ViewF` by value and never throws**, from immediately after construction onwards, on every implementation, including mocks.
  - The **fallback view** — returned before the implementation has a platform view (e.g. before the first frame, or a headless mock) and after a fatal error when no real view was ever returned — MUST be a valid perspective view that `View` itself accepts (N-m1): identity pose and orientation, symmetric vertical field of view **π/3 radians (60°) with aspect ratio 1** (i.e. `makeSymmetricFieldOfView(π/3, 1)`: up `+π/6`, down `-π/6`, left `-π/6`, right `+π/6`), near plane `1.0`, far plane `1000.0`, viewport size `{0, 0}` unless a real size is already known. With this fallback `View::getProjectionMatrix()` is valid (non-degenerate frustum, `far > near`). `View::viewPointToRay()` still rejects any point when the viewport is `{0, 0}` (that is `View`'s own rule, not an engine failure): a consumer that raycasts MUST first observe a non-zero `getViewportSize()` (Q2) and MUST NOT guard `getView()` otherwise.
  - Once a view is available it returns the current view (single view: view 0; stereo/XR: an implementation-defined stable single view, evan's being the midpoint view).
  - After a fatal error it returns the **last successfully returned view** (the cached value of the last real view returned before the error), or the fallback if none was ever available. Implementations MUST cache that last real view for this purpose; re-querying the platform after a fatal error is forbidden by X4.
  - All returned floats are finite; viewport width and height are `>= 0`.
- Consumers need no guard for `getView()` itself: calling it in the `Application` constructor and twice per frame before `pollEvents()` is conformant. Implementations that previously threw when no view existed MUST instead return the fallback.

### 6.2 `getViewportSize() const -> ViewportSize` (m4)

- **Q2.** Returns the current render-target extent in framebuffer pixels, `{width, height}` with both `>= 0` and finite. Never throws; callable at any time (before first frame returns whatever Q1's fallback reports, `{0,0}` if unknown). The default implementation returns the viewport size of `getView()` (same type `utility::math::Vector2F`). The `ViewportSize` typedef is now wired to this method; it is no longer dead surface. A real rendering implementation SHOULD override only if its framebuffer extent can differ from the view's viewport (then it returns the framebuffer extent).

### 6.3 `measureText(const utility::graphic::Text &) const -> utility::graphic::SizeF` (m1)

- **Q3.** Returns the layout size `{width, height}` the text would occupy, in the same units as `Text::getTextDimensions()` (pixels at scale 1), with both components finite and `>= 0`. Empty text returns `{0, 0}`. When no suitable font/glyph provider is available the implementation MUST return `{0, 0}` and log a warning (never throw, never return negative or NaN/Inf). `const`, no side effects on the engine or the text. Implementations without a renderer (mocks) may return `{0,0}` or `text.getTextDimensions()`; they must document which.

### 6.4 `getDeltaTime() const -> float` (m7, m5)

- **Q4.** Returns the duration in seconds of the most recently completed `update()` call (the frame time just consumed), finite and `>= 0`.
  - Clock-backed implementations (those overriding with a real clock) MUST return a strictly positive value (`> 0.0f`) after every completed `update()`, starting with the first one reached in a conforming frame sequence (F1). The first frame's value is the elapsed time since construction up to that first `update()`. (N-m2: v1 added "even if `update()` is the first thing called"; that scenario is an F1 violation and is not a defined case — the guarantee is scoped to conforming sequences.)
  - `0.0f` is reserved for exactly two cases: (a) the implementation has no clock (the default implementation, and mocks without one), or (b) **no `update()` has ever completed** — before the first frame and during the first frame's `pollEvents()` (including its event handlers). During an event handler of any later frame the value is that of the **previous completed `update()`** (which is `> 0.0f` on a clock-backed engine), never `0.0f`. Reading `getDeltaTime()` at any time is legal; before `update()` it returns the last completed value, or `0.0f` if none has completed.
  - Never negative, never NaN/Inf. Whether an implementation has a clock is fixed at construction (K3).
  - Clamping is the consumer's responsibility: the engine reports the raw elapsed duration. guillaume's `Animation` clamps whichever delta it uses — the engine value or its own `steady_clock` fallback — to `theme::MotionScale::MaxFrameStep`. Consumers MUST apply their own clamp and MUST treat `<= 0.0f` as "no engine clock, use own clock".

### 6.5 `getLastError()` — see §10.

---

## 7. Scissor

- **S1.** State owned by the base: `_scissor : std::optional<ScissorRect>`, initially `nullopt`.
  - `setScissor(rect)` stores `rect` (exactly as passed) in `_scissor`, replacing any previous pending rect.
  - `clearScissor()` resets `_scissor` to `nullopt`.
  - `getScissor()` (virtual; base returns `_scissor`) MUST return the rect most recently passed to `setScissor` since the last `clearScissor()`/submitting `present()`, and `nullopt` otherwise — on **every** implementation, including evan (M1). An override of `setScissor`/`clearScissor` MUST delegate to the base (`Engine::setScissor`/`Engine::clearScissor`) or override `getScissor()` to return equivalent state. A mock inherits the base behaviour unchanged.
- **S2.** Coordinate convention (m2): the rectangle is in **framebuffer pixels**, origin at the **top-left** of the framebuffer, x growing right, y growing **down**. `x, y` is the top-left corner of the rectangle; `width, height` its extent. Implementations whose graphics API uses another origin MUST convert. All four values are treated as given; `getScissor()` returns them unmodified (no clamping stored back).
- **S3.** Application: at `present()` the pending rect is intersected with the current framebuffer `[0, viewportWidth] × [0, viewportHeight]` to obtain the effective clip region. If the rect has `width <= 0`, `height <= 0`, any non-finite component, or the intersection is empty, the effective clip region is empty and nothing is drawn by that `present()`. No pending rect (`nullopt`) means no clipping (full framebuffer).
- **S4.** Persistence (M3, m2): the scissor is **single-frame**. A pending scissor applies to the next *submitting* `present()` only. When that `present()` returns (normally or having recorded a fatal error), `_scissor` is reset to `nullopt`, so `getScissor()` is `nullopt` after every submitted frame. Consumers MUST call `setScissor` in every frame in which clipping is wanted, before that frame's `present()`; they MUST NOT rely on a scissor from a previous frame. `present()` that is a no-op under F2 does not consume the pending scissor.
- **S5.** Single global scissor: one pending rectangle per frame, no stack. If `setScissor` is called several times in a frame, the last call wins (replace, not intersect). Computing intersections of nested clips is the consumer's job (guillaume's `Clip` system computes the intersection of enabled clips in layout and sets it in `cleanup()` before `present()`; its per-frame `clearScissor()`/`setScissor()` pattern stays valid under S4).
- **S6.** Scope: the effective clip applies to all drawing the implementation performs in that `present()` (every live object, whatever frame created it). Implementations that draw MUST actually clip; no implementation may silently store without clipping when it renders. Capability query: none needed — scissor is mandatory (K4).

---

## 8. Viewport input capture (input routing) (C1, M6)

- **I1.** Ownership: the flag lives only in the base (`_shouldCaptureViewportInput`, default `true`), with non-virtual `shouldCaptureViewportInput()` / `setShouldCaptureViewportInput(bool)`. Implementations MUST NOT declare their own flag member or same-named accessors; every read uses the base state via `shouldCaptureViewportInput()`. A write through `utility::Engine &` is therefore seen by the implementation (in particular evan's shadowing members and inline accessors are removed).
- **I2.** Effect: the flag controls **only** whether the implementation additionally consumes polled input events for its own viewport/camera control (movement, rotation, zoom, thumbsticks, etc.). It never gates delivery to the event callback: dispatchable events are delivered regardless of the flag (§5, E6). It does not gate objects, scissor, queries, or text input.
- **I3.** Timing: the current value is read at each `pollEvents()` and each `update()`.
  - While `false`, neither `pollEvents()` nor `update()` may consume any event for viewport control.
  - A toggle made at any time before or during `pollEvents()` or `update()` (including from inside an event handler during `pollEvents()`) takes effect at the next read, i.e. already for the `update()` of the same frame and for all subsequent frames.
  - When the flag is observed `false`, any events buffered for camera control but not yet consumed MUST be discarded and MUST NOT be replayed later when the flag becomes `true` again.
- **I4.** Consumers own the policy: guillaume's `Focus` and `Overlay` systems set the flag `false` when a text field holds focus or a modal overlay is open, and `true` when neither is the case. A new UI does the same through `utility::Engine &`. When the flag is `true`, the implementation's viewport control responds to input in addition to the UI receiving the events; a consumer that wants exclusive UI input sets it `false` for the entire time that is required.

---

## 9. Text input (m8)

- **T1.** `requestTextInput(const TextInputRequest &request)`: consumer → engine → host, asking the host to show its on-screen keyboard seeded with the focused field's snapshot (UTF-8 text, selection as byte offsets, `InputType::{Text, Number, Multiline}`). The request is a **snapshot**: the implementation MUST copy everything it needs before returning and MUST NOT retain the reference; the host MUST NOT write through it; field state is never modified by this call.
- **T2.** A second `requestTextInput` while a request is pending or keyboard is shown **replaces** the active request entirely (no merge with the previous text/selection/type); the most recent request is the active one. May be called at any time on the owner thread, including before the first frame and from inside an event handler.
- **T3.** `cancelTextInput()`: hides the on-screen keyboard and discards the active/pending request. It **never** mutates field content, selection, or focus, never emits `TextInputEvent`/`TextEditingEvent` by itself, is idempotent, and is safe when no request exists (including when `isTextInputAvailable()` is `false`). If the host dismisses its keyboard on its own, it likewise injects no text.
- **T4.** `isTextInputAvailable() const`: `true` iff `requestTextInput`/`cancelTextInput` can have an effect on this instance. Constant for the whole lifetime of the instance and callable at any time (before construction completes is not required; after construction, including before the first frame, is). Default `false`. It reports capability, not current visibility of a keyboard.
- **T5.** When `isTextInputAvailable()` is `false`, `requestTextInput` and `cancelTextInput` are no-ops. Consumers may call them unconditionally or gate on the query (K2).
- **T6.** Text entry itself never depends on the on-screen keyboard: committed text arrives through `utility::event::TextInputEvent` and incremental IME/dead-key state through `utility::event::TextEditingEvent`, via the normal callback dispatch (§5), on every implementation whose platform has a keyboard. Fields stay editable with a physical keyboard regardless of T4.
- **T7.** Consumer obligation: call `requestTextInput(snapshot)` when a field gains focus, again when its seed text/selection/type changes in a way the host should see, and `cancelTextInput()` when the field loses focus or its scene is torn down. Calling unconditionally is permitted and is what a new UI SHOULD do. (Nothing in guillaume calls these today; adding the calls is a consumer change, not a contract break.)
- **T8.** Caret rectangle and keyboard-inset reporting (tracked as utility#164) are implemented as the **additive minor extension** of this contract:
  - `TextInputRequest::setCaretRect()` / `getCaretRect()` carry the caret rectangle in surface pixels with the origin at the top-left (the same space as `PointerEvent::SurfacePosition` and `ScissorRect`); the default `{0, 0, 0, 0}` (zero size) means "unknown", so hosts that ignore it behave as before. The rectangle is part of the request snapshot and is copied like the rest of the request.
  - `utility::event::KeyboardInsetEvent` reports the height of the surface occluded by the keyboard in surface pixels (`0` when the keyboard is hidden; negative values are clamped to `0`). Hosts publish it from `Engine::pollEvents()` like every other event; it is the source of truth, and a UI computes its usable height as `surfaceHeight - inset`.
  - `Engine::getKeyboardInset() const` is a defaulted virtual query returning the current occluded height in surface pixels, default `0`, for code that needs the value before the first event arrives.
  - Both default to "unknown" / "nothing hidden", so existing engines, hosts and consumers remain conforming without changes.

---

## 10. Errors and failure semantics (C2, m3)

### 10.1 Model

- **X1.** Failures are reported by **return values and a status query**, not exceptions. `EngineError` (§2) enumerates fatal conditions only.
- **X2.** `virtual std::optional<EngineError> getLastError() const`: returns the fatal error recorded on this instance, or `nullopt` if none. Never throws; callable at any time on the owner thread, including after a fatal error and before the first frame. The base implements it by returning `_lastError`; `protected void setLastError(EngineError)` records the error if `_lastError` is empty (first error wins; `_lastError` is never cleared, so the value reported is the first fatal error and remains forever). Default is `nullopt`. Mocks may override `getLastError()` or call `setLastError()` to inject an error in tests.
- **X3.** Detection duty: any implementation method that detects a fatal condition (`DeviceLost`, `RuntimeLost`, `OutOfMemory`, or an unrecoverable `RuntimeError`) MUST record it via `setLastError()` before returning to the consumer, and MUST NOT throw. This applies in particular to `present()` (renderer/swapchain), `pollEvents()`/`update()` (platform/runtime), and object methods. Recoverable conditions (`Suboptimal`, `SwapchainOutOfDate`, `NotReady`, unsupported optional features) are handled internally, MUST NOT interrupt the frame, and are never reported by `getLastError()`.
- **X4.** Behaviour after a fatal error has been recorded (sticky for the life of the instance):
  - `pollEvents()`, `clear()`, `update()`, `present()` are no-ops: no platform or device calls, no callback invocation, no submission, no throw, no further `setLastError()` change.
  - `createObject()` returns `0`; `updateObject()` and `removeObject()` return `false`. All previously live ids are dead (O3/O6).
  - `requestTextInput()`, `cancelTextInput()` are no-ops.
  - Queries keep answering with their last known values: `getView()` (last view or fallback), `getViewportSize()`, `getDeltaTime()` (last completed value), `getScissor()` (stored value), `shouldCaptureViewportInput()`, `isTextInputAvailable()`, `measureText()` (may still measure or return `{0,0}` per Q3). `setScissor`/`clearScissor`/`setShouldCaptureViewportInput`/`setEventCallback` remain safe (they only update base state).
- **X5.** `present()` specifically: if the fatal condition arises **during `present()`** (for example the renderer returns `DeviceLost`/`OutOfMemory`), `present()` records it, returns normally, does not retry, skips any further submission for that call, and **consumes the pending scissor like a submitted frame** (S4): the scissor applies only to whatever was submitted before the failure (if anything), and `getScissor()` is `nullopt` once that `present()` call returns. This reset belongs to the `present()` call that records the error, **not to fatal errors in general** (N-M1): if the error was recorded earlier (by `pollEvents()`, `update()`, or an object method), a later `present()` is a no-op under X4 and does not consume the pending scissor (F2, S4), so `getScissor()` keeps reporting the stored rectangle; `setScissor`/`clearScissor` called after the error still update that stored state under X4. `present()` never terminates or throws.
- **X6.** Consumer obligation: check `getLastError()` at least once per frame after `present()` (and after any call whose return indicates a problem). On a non-`nullopt` value the consumer MUST stop driving the engine — it MUST NOT start another frame, and it MUST destroy the engine (it MAY log or show the error first). If the fatal error is observed **before this frame's `present()` has returned** (for example after `pollEvents()`, `update()`, or a failed `createObject`), the consumer MAY skip the remaining calls of the current frame, including `present()` (N-M2); skipping them is not an F1 violation, because X4 makes each of them a no-op. A consumer that does call them sees no effect. guillaume's `Application` SHOULD expose the error as a quit/stop reason (analogous to its quit event) so `shouldQuit()`-style loops end; a new UI does the same.
- **X7.** evan mapping: `evan::Error::{DeviceLost, RuntimeLost, OutOfMemory, RuntimeError}` record the corresponding `utility::EngineError`; `evan::Error::{Ok, Suboptimal, SwapchainOutOfDate, NotReady, Unsupported}` are not recorded. Once recorded, the error survives later calls (sticky), independent of the platform's own `getLastError()`.

### 10.2 Exception policy (m3)

- **Y1.** No virtual method is declared `noexcept`; destructors are `noexcept`. Implementations MUST NOT throw from any override or from the base methods, with the single exception of `std::bad_alloc` (or the result of a throwing allocation inside the implementation). All runtime failures are reported per X1–X5.
- **Y2.** Concrete engine constructors MAY throw on construction failure; destruction MUST NOT throw and MUST be safe even after a fatal error.
- **Y3.** Consumer code MUST NOT rely on catching exceptions from engine methods; it MUST handle return values (`0`/`false`) and `getLastError()`.
- **Y4.** Exceptions thrown by the consumer's own `Handler` propagate out of `pollEvents()` unchanged (E7); the implementation does not translate them into `EngineError`.

---

## 11. Lifecycle, threading, reentrancy (m6, m9)

- **L1.** Single consumer, single thread: an engine instance is owned by exactly one consumer and driven by at most one frame loop. Exactly one thread (the owner thread) may call any method of the instance. No method is thread-safe; no internal locking is required or assumed. Ownership may be transferred only while no frame is in progress and no method is executing.
- **L2.** Construction/destruction: usable immediately after construction (F9). An engine instance is never shared by two `Application`s or two frame loops. When destruction begins the instance and all its ids become invalid; no method may be called during or after destruction (destructors of the engine and of the consumer's systems are ordered by the consumer, as `Application` does today). Destroying the engine releases all live objects; ids are never valid on another instance.
- **L3.** All callbacks (the `Handler`) run on the owner thread, synchronously inside `pollEvents()`.
- **L4.** Reentrancy from the event handler: while `pollEvents()` is dispatching (i.e. inside the handler) the handler MAY call any of: `getView`, `getViewportSize`, `measureText`, `getDeltaTime` (returns the previous frame's value, Q4), `getScissor`, `setScissor`, `clearScissor`, `shouldCaptureViewportInput`, `setShouldCaptureViewportInput` (takes effect for this frame's `update()`, I3), `isTextInputAvailable`, `requestTextInput`, `cancelTextInput`, `getLastError`, `createObject`, `updateObject`, `removeObject`, and further calls of the same kinds. Effects are as if made anywhere else in the frame: object changes are rendered by this frame's `present()`, scissor set in a handler applies to this frame's `present()`. (guillaume's handler currently publishes to its `EventBus`; subscribers that touch the engine during that publish are exercising this rule.)
- **L5.** Forbidden reentrancy: from inside the handler (or at any point between the start of `pollEvents()` and the end of `present()` of the same frame) the consumer MUST NOT call `pollEvents()`, `clear()`, `update()`, `present()`, `setEventCallback()`, destroy the engine, or call another frame loop (`Application::routine`) recursively. Doing so is undefined behaviour; no diagnostic is required. `requestTextInput`/`cancelTextInput`/`setShouldCaptureViewportInput`/object/query methods are the only legal handler calls (L4).
- **L6.** A handler MUST NOT be invoked concurrently from another thread, nor after `pollEvents()` returns. Implementations that need to remember events do so with their own copies (E4).
- **L7.** Destruction from a handler or from inside any engine method is undefined behaviour.

---

## 12. Capability rules

- **K1.** Mandatory in this contract (every implementation, including mocks, provides the behaviour, either by override or by inheriting the base): scissor state + `getScissor` (S1), scissor clipping for any implementation that draws (S6), `getViewportSize` (Q2), `measureText` with `{0,0}` fallback (Q3), object create/update/remove semantics (O1–O8), event dispatch (E1–E9), fatal-error reporting via `getLastError` (X1–X7), viewport-input flag ownership and routing (I1–I4), `Engine::kEngineInterfaceVersion`.
- **K2.** Optional in this contract, reported by an explicit query: (a) engine-supplied frame clock — queried by `getDeltaTime() > 0.0f` after a completed `update()` (Q4); (b) on-screen keyboard — queried by `isTextInputAvailable()` (T4). For every optional feature: the query answer is constant for the lifetime of the instance; calling the feature's methods when unsupported is a safe no-op; consumers SHOULD gate with the query where one exists but MAY call unconditionally.
- **K3.** No silent degradation of mandatory features. An implementation that draws MUST clip to the pending scissor (S6). An implementation that reports a clock MUST return `> 0` after every completed `update()` (Q4). An implementation that reports text input available MUST honour T1–T3. If a mandatory behaviour cannot be provided, the implementation is non-conformant; if an optional feature cannot be provided, its query returns the "unavailable" value (`0.0f` delta, `false` keyboard).
- **K4.** Capability summary:

| Capability | Status | Query / signal |
|---|---|---|
| Render target clear/present | mandatory | — |
| Objects (create/update/remove) | mandatory | ids, `0`/`false` on failure |
| Event dispatch | mandatory | callback via `setEventCallback` |
| View | mandatory, always valid | `getView()` never throws |
| Viewport size | mandatory | `getViewportSize()` |
| Scissor (state + clipping when drawing) | mandatory | `getScissor()` consistent; no query needed |
| Viewport input capture flag | mandatory | `shouldCaptureViewportInput()` |
| Fatal error reporting | mandatory | `getLastError()` |
| Frame clock | optional | `getDeltaTime() > 0` after `update()` |
| Text measurement | mandatory, `{0,0}` fallback | `measureText()` |
| On-screen keyboard | optional | `isTextInputAvailable()` |
| Physical-keyboard text entry | mandatory where platform has one | `TextInputEvent` / `TextEditingEvent` |
| Caret rect / keyboard inset | additive minor extension (utility#164) | `TextInputRequest::getCaretRect()`, `Engine::getKeyboardInset()`, `KeyboardInsetEvent` |

---

## 13. Versioning and compatibility (M4)

- **V1.** The interface version is carried by `utility::Engine::kEngineInterfaceVersion` (major in bits 31–16, minor in bits 15–0; currently `1.0` = `0x00010000`). It is independent of any implementation's own version (`evan::Version`, package versions) and of the document revision.
- **V2.** Compatibility policy:
  - **Minor bump** (1.0 → 1.1 …): additive only — new virtual methods MUST have a default implementation preserving prior behaviour, new `EngineError` values are appended at the end, new non-virtual helpers may be added, rules may be clarified without changing what existing conforming code does. Source-compatible for implementers and consumers; since it changes the vtable it is not ABI-compatible, so `utility`, `evan`, `guillaume` and test doubles are rebuilt together from the same `utility` revision (the header is fetched from Git by consumers).
  - **Major bump** (1.x → 2.0): any removal, rename, signature change, return-type change, or semantic change that makes previously conforming consumer or implementer code non-conforming. Requires coordinated updates of `utility`, `evan`, `guillaume` and all doubles in one change set.
  - A document edit that alters no normative rule does not change the version.
- **V2.1.** Resolving an ambiguity or contradiction in an **unreleased draft** revision does not change the interface version: no conforming code existed against it (the first issued baseline is v3, interface 1.0; see the header). Once an interface version has been issued, any change of the kind made in O1 (material-name resolution) or Q1 (concrete fallback values) follows the V2 rule: additive, source-compatible changes are a minor bump; any semantic change that makes previously conforming implementer or consumer code non-conforming is a major bump. Every normative change is recorded in the document's changelog regardless of the bump (N2-M1).
- **V3.** Consumers MUST NOT `dynamic_cast` an engine to a concrete type or otherwise depend on implementation-specific members; they compile against `utility`'s header and use only §2.
- **V4.** Implementations SHOULD log their own version at startup and MUST NOT require consumers to query it. A consumer needing to know the interface version reads `Engine::kEngineInterfaceVersion` at compile time (it is a `static constexpr`).

---

## 14. Conformance and testability expectations

### 14.1 Test harness

Every implementation MUST be exercisable through `utility::Engine &` alone. A test double (`StubEngine` / `EngineMock` / new `MockEngine`) MUST:
- inherit `utility::Engine`, implement the pure virtuals, and use the base state for callback, flag, scissor, and `getLastError` (via `setLastError`);
- record a live-object table `id → snapshot` following O1–O8 (ids monotonically increasing from 1, never reused; `updateObject` failure removes the id; `removeObject` ignores `object`);
- count `present()` submissions and follow the F2 presentability latch (disarmed at construction; armed by a completed `update()`; disarmed by a submitting `present()`; a `present()` while disarmed submits nothing and leaves latch and pending scissor untouched) and F5/F6 (visible state is the live table at `present()`; scissor seen at `present()` then reset) (N2-m2);
- inject events via a test hook that runs the same dispatch path as `pollEvents()`: one call per event through the base callback reference, with no access to the pointer afterwards (E4);
- allow forcing `createObject`/`updateObject`/`removeObject` failures and `setLastError(EngineError::…)`.

### 14.2 Testable requirements (minimum conformance suite)

| Rule | Test |
|---|---|
| I1, I3 | `setShouldCaptureViewportInput(false)` through `Engine &`; a following `pollEvents()`/`update()` consumes nothing for camera control; toggling from a handler affects that frame's `update()`; buffered camera events are discarded, not replayed after re-enabling. |
| E2, E4 | Handler moves each `shared_ptr<Event>` out; implementation still processes its own copy (e.g. camera buffer); each event delivered exactly once, in order, only inside `pollEvents()`. |
| E5 | No utility-defined text/pointer/button/scroll/touch/key-press event is withheld; implementation-specific events are documented and not relied on by consumers. |
| E9, L5 | Calling `setEventCallback` from a handler or between `pollEvents()` and `present()` is never done by shipped consumers; a debug build may assert. |
| O2, O3, C5 | `createObject` returns `0` for null/empty/null-mesh/zero-vertex input with no side effect; valid ids are non-zero, strictly unique over the instance lifetime, never reused after remove or failed update; ids from another instance are rejected as unknown. |
| O4 | After `updateObject` returns `false` for a live id (invalid renderable and injected backend failure), `removeObject` on that id returns `false`; a subsequent `createObject` succeeds with a fresh id; mock mirrors the same postcondition. |
| O5 | `removeObject` succeeds with a null or different `object`; second call returns `false`. |
| O7 | Consumer drops its `Renderable` `shared_ptr` right after `createObject`/`updateObject`; subsequent `present()` and `updateObject`-with-new-renderable still work (copy semantics). |
| Q1 | `getView()` returns finite values immediately after construction, before the first `pollEvents()`, with zero platform views, and after a fatal error; never throws. The fallback equals the specified perspective view (identity pose, symmetric FOV π/3, aspect 1, near 1, far 1000, viewport {0,0}); `getProjectionMatrix()` succeeds on it; after a real view was seen and a fatal error occurs, the same (last) view is returned without touching the platform. |
| Q2 | `getViewportSize()` matches `getView().getViewportSize()` on default; non-negative; callable before first frame. |
| Q3 | `measureText` returns `{0,0}` for empty text and for missing font (with warning log); never negative/NaN; `const`. A `Text` whose font failed to load must return `{0,0}` + warning, not crash (evan: null-font guard). |
| Q4 | Clock-backed impl: `getDeltaTime()` is `0` before the first `update()` (including during the first frame's `pollEvents()` and handlers), `> 0` after every completed `update()`, and during `pollEvents()`/handlers of later frames equals the previous frame's value (`> 0`). Default/mock: always `0`. |
| S1, S2, S4 | On every implementation: `setScissor(r)` → `getScissor() == r`; `clearScissor()` → `nullopt`; after a submitting `present()` → `nullopt`; a no-op `present()` (F2) leaves it pending; last `setScissor` in a frame wins; rect origin top-left, y-down, framebuffer pixels; zero/negative/non-finite/off-screen rect clips everything; rects are clamped at application, stored value returned unmodified. |
| O1 (material) | A renderable with an empty or unknown material name either fails (`createObject` → `0`, `updateObject` → `false`) or is drawn with the implementation's documented default material — never a valid id whose object is silently skipped at draw time. |
| F2 | Presentability latch: `present()` before any `update()` and a `present()` after a submitting `present()` (without a new completed `update()`) do not increment the submission count, do not throw, and leave the pending scissor intact; `update→present→update→present` submits twice, `update→present→present` once. |
| T1–T4 | Second `requestTextInput` replaces the first; host writes to the request object after the call and the engine is unaffected; `cancelTextInput` does not emit events and leaves field state untouched; `isTextInputAvailable()` is constant; all methods safe no-ops when unavailable. |
| X2, X4, X5 | Inject `DeviceLost` in `present()`: no throw; `getLastError()` returns it; subsequent `pollEvents`/`clear`/`update`/`present` do nothing (counters unchanged, no callbacks); `createObject` → `0`; `updateObject`/`removeObject` → `false`; queries still answer; error stays after further calls; first error wins; `getScissor()` is `nullopt` right after the fatal `present()`. Inject `RuntimeLost` in `pollEvents()` while a scissor is pending: the following no-op `present()` and later `setScissor` still leave `getScissor()` truthful (no blanket reset). Recoverable backend results never surface. |
| X6, F7 | After a fatal error observed mid-frame (e.g. `createObject` returns `0` and `getLastError()` is set) the consumer may skip the rest of the frame including `present()`; that is not an F1 violation and the next call would have been a no-op. |
| Y1 | No engine method throws under the failure-injection matrix (except `bad_alloc`); handler exceptions propagate from `pollEvents()` unchanged. |
| L1, L4 | Single-thread use only (a TSan run of a normal frame with handler calls per L4 reports no races on engine state). |

### 14.3 Executable suite and rules not testable in-process

The conformance suite lives in `utility/testing/engine_contract.hpp`
(`utility::testing::EngineContract`) and the reference double in
`utility/testing/recording_engine.hpp` (`utility::testing::RecordingEngine`).
Macros `UTILITY_INSTANTIATE_ENGINE_CONTRACT` and
`UTILITY_INSTANTIATE_RECORDING_ENGINE_CONTRACT` generate the GoogleTest cases
for any implementation; `EngineContract` check methods can also be called
directly with a `utility::Engine &` / `utility::RecordingEngine &`.

Rules in §14.2 that are not testable in-process through `utility::Engine &`
alone, or that depend on the platform/consumer/host, and are therefore
reviewed rather than asserted by the generic suite:

- **F1/F7, L1, L3, L5, L6, L7** — frame ordering violations, multi-thread
  misuse, forbidden re-entry from a handler, destruction from a handler, and
  concurrent handler invocation: undefined behaviour or platform scheduling
  by contract; the suite only exercises the legal L4 handler calls and notes
  the forbidden ones.
- **S6 (clipping pixels)** — the suite observes scissor state/lifetime and
  the implementation's recorded clip at `present()`; actual pixel clipping
  requires a GPU/readback integration test in the implementation repository.
- **E2/E5 platform sourcing** — the suite injects events through the same
  dispatch path as `pollEvents()` and checks ordering/withholding/delivery;
  whether a real platform emits a particular device event is platform
  dependent.
- **K3 (real draw/clock/keyboard fidelity)** — mandatory/optional capability
  answers and the contract fallback behaviour are asserted; actual rendering
  fidelity, hardware clocks and host keyboards are platform integration
  concerns.
- **O1 material resolution with a real material table** — the suite checks
  that an empty/unknown material is either rejected (`0`/`false`) or resolved
  to the implementation's documented existing default material; the reference
  double substitutes its documented default and exposes the resolved name.
- **Q4 real clock timing** — the reference double provides an optional fixed
  clock mode to check the ordering rules; exact wall-clock accuracy is not a
  contract requirement.
- **All §16 open questions** are decisions, not runtime behaviour; items 3, 4
  and 12 are confirmed in this revision (utility#175, utility#164).

---

## 15. Out of scope for this contract (v3)

- Renderer/GPU internals, swapchain recreation strategy, offscreen targets, AR/XR state, frame stats, instancing, indirect drawing, cull overrides, `setObjectTransform`, `setObjectOffscreenVisible`, `addMesh`, `addMeshWithMaterial`, `evan::Engine::render()` — all evan-specific extended API, not reachable through `utility::Engine`.
- Caret rectangle and keyboard inset beyond the additive surface defined in §9 T8 (utility#164), clipboard, drag-and-drop, multi-window.
- Multiple simultaneously presented frames, multiple frames per `pollEvents`/`clear`/`update` cycle, background rendering threads.

---

## 16. Open questions for humans

Decisions taken in this contract where a different product choice is defensible; each lists the rejected alternative. Changing an API shape or a product choice stated here requires a major-version change; numeric conformance values (e.g. item 13) may be revised in a clarifying revision as long as `utility`, `evan`, `guillaume` and the conformance suite are updated together (N2-m4).

1. **Errors: status query, not exceptions.** This contract adds `getLastError()` returning `std::optional<EngineError>` (sticky first fatal error) and forbids throwing from engine methods. *Rejected:* throwing `std::runtime_error` on `DeviceLost`/`RuntimeLost`/`OutOfMemory` from `present()`/`update()`. Reason: `pollEvents`/`update`/`present` are called inside consumers' systems and handlers; a return-status query is testable with mocks and avoids unwinding through consumer frames. *Confirm* that consumers checking once per frame after `present()` is acceptable, and that the error set need not expose recoverable states (`Suboptimal`, `SwapchainOutOfDate`, `NotReady`) in this contract.
2. **Event delivery: single synchronous `Handler` taking `shared_ptr<Event>&`.** Kept from v0; contract makes moving/replacing the pointer legal (E4) and bans engine use of the pointer afterwards; implementation copies before dispatch. *Rejected:* `pollEvents()` returning `std::vector<Event>` or a sink/multi-listener registration. Reason: guillaume's `EventBus` and evan's viewport buffer already depend on the single-callback shape; changing it is a large breaking change with no contract-level gain. *Confirm* that neither a new UI nor scripts need multiple listeners at this layer (guillaume's bus already provides multi-subscriber semantics).
3. **Clip model: single per-frame scissor owned by the consumer, auto-cleared after `present()`.** **Confirmed (utility#175).** *Rejected:* (a) persistent scissor until explicitly cleared (v0 evan behaviour — rejected because guillaume re-issues every frame anyway and stale state across frames is a common bug; it was also inconsistent with the base); (b) an engine clip stack / push-pop API (rejected: nested UI clipping is computed in guillaume's layout; a stack would duplicate that state and complicate object batches). Confirmed for any future UI that draws multiple clipped regions in one frame; per-object clip and a clip stack remain out of scope (§15) and would need new utility/evan/guillaume issues.
4. **Scissor coordinates: top-left origin, y-down, framebuffer pixels.** **Confirmed (utility#175).** Implementations convert for APIs with a bottom-left origin (e.g. Vulkan viewports). *Rejected:* y-up origin or normalised coordinates. Confirmed that guillaume's `Clip`/layout coordinates are top-left, y-down in framebuffer pixels on every backend (desktop, XR, Android).
5. **Delta time stays `float` with `0.0f` meaning "no clock / no completed update".** *Rejected:* changing the signature to `std::optional<float> getDeltaTime()` (breaks guillaume's `Animation`, mocks, and every call site) or returning negative sentinels. *Confirm* the sentinel rule and that clamping to `MaxFrameStep` stays in the consumer (guillaume's `Animation`).
6. **Present without a completed `update()` is a warned no-op, not an assertion or undefined behaviour.** *Rejected:* treating it as UB. *Confirm* the warning-instead-of-assert policy is acceptable in release builds.
7. **Object recovery rule: `updateObject` returning `false` always kills the id.** *Rejected:* keeping the old object alive on failed update and requiring consumers to call `removeObject` before retrying (that is guillaume's current unstated pattern; making the implementation release the id keeps the existing retry code correct once it also checks for `0`). *Confirm* that losing the old object on a failed update is acceptable (there is no transactional rollback requirement).
8. **Renderable lifetime: engine copies; consumer keeps no reference.** *Rejected:* engine retains the `shared_ptr` and consumers must keep it alive until `removeObject`. *Confirm* the memory/copy cost is acceptable for all backends (evan already copies today).
9. **Stereo/XR view: `getView()` returns one implementation-defined stable view (evan: midpoint).** *Rejected here:* `getViewCount()`/`getView(i)` enumeration. *Confirm* no consumer under this contract needs per-eye views through `utility::Engine`.
10. **Fatal error is sticky for the instance lifetime; no `clearError()`/restart.** The consumer tears down and reconstructs the engine. *Rejected:* auto-recovery through swapchain/device re-creation on the same instance. *Confirm* that device-loss recovery is not required by this contract (if it is, it should be added as an additive minor API that reports recoverable states before escalation).
11. **`getViewportSize()` added as a defaulted virtual rather than dropping the `ViewportSize` typedef (m4).** *Rejected:* removing the typedef. *Confirm* the name/semantics (framebuffer pixels, fallback from `getView()`).
12. **Text-input caret rectangle and keyboard inset (utility#164).** **Implemented** as the additive minor extension in §9 T8 (`TextInputRequest::setCaretRect()`/`getCaretRect()`, `KeyboardInsetEvent`, `Engine::getKeyboardInset()`), with defaults that preserve prior behaviour; it is not a blocker for this contract.
13. **Fallback view values fixed (v2, N-m1): symmetric vertical FOV π/3 (60°), aspect ratio 1, near 1.0, far 1000.0, viewport `{0,0}`, identity pose.** Chosen so `View::getProjectionMatrix()` is valid on the fallback. *Confirm* these defaults (or name different numbers); they are not ABI-visible, only a value conformance test reads them.
14. **Unknown material name handling (v2, N-M3): reject (0/false) or substitute a documented existing default material; the contract allows either.** *Confirm* whether evan should reject or fall back to its default material so guillaume can rely on one of the two.

---

## Appendix A — Required changes in current code (informative, not normative)

Implementation (evan):
- Remove `evan::Engine::_shouldCaptureViewportInput` and its inline `shouldCaptureViewportInput`/`setShouldCaptureViewportInput`; read the base flag through `shouldCaptureViewportInput()` at each `pollEvents()`/`update()`; discard buffered camera events when the flag is observed `false` (C1, I3).
- `getView()`: when `viewCount == 0`, return the specified fallback view (identity pose, `makeSymmetricFieldOfView(π/3, 1)`, near 1, far 1000, viewport {0,0}) instead of throwing; cache the last real view returned and return it after a fatal error without querying the platform (Q1, N-m1).
- Rename or replace the concrete `evan::Error getLastError() const` (name clash with the new virtual `utility::Engine::getLastError()`); record fatal `evan::Error` values via `setLastError()`; `present()` records and does not throw or terminate (X2–X5, X7).
- `createObject`/`updateObject`: reject null mesh entries and zero-vertex meshes per O1/O2; on any `updateObject` failure for a live id, remove the object before returning `false` (O4); ids never reused (O3, already true via the object registry).
- Material names: an empty or unknown `getMaterialName()` must not be uploaded under an unknown material id that the draw path silently skips (today `getMaterialID()` returns 0 → non-drawable). Either reject it (`createObject` → 0 / `updateObject` → false) or resolve it to a documented existing default material (O1, N-M3).
- `setScissor`/`clearScissor` update the base state (or override `getScissor()`), apply the scissor only to the next `present()` and reset after it; convert rect to top-left y-down and clamp at application (S1–S5). Reset the stored scissor only inside the `present()` call that records a fatal error; if the fatal error was recorded in `pollEvents()`/`update()`/an object call, leave the stored scissor alone (X5, N-M1).
- `getLastError()` must be sticky (separate from the platform's transient error) (X2).
- `getViewportSize()`: inherit the default or return the framebuffer extent (Q2). `measureText()`: guard the font pointer — `Text::getTextDimensions()` dereferences a null `_font` when the font failed to load; on a null font return `{0,0}` and log a warning instead of crashing (Q3, N-M4).
- Frame latch: arm presentability only when `update()` completes and disarm it on each submitting `present()`; `clear()` and no-op `present()` leave it unchanged (F2, N-m4).

Consumer (guillaume):
- Every render system that retries a failed `updateObject` with `createObject` MUST check the new id for `0` before storing it and mark the handle unused (skip drawing) when it is `0` (O2, O4).
- `RenderHandle`'s cached `renderable` is no longer a lifetime requirement (O7).
- `hasGeometry()` MUST additionally reject mesh entries that are null or have zero vertices; no invalid renderable may reach `createObject`/`updateObject` (O1, C4).
- `Application::routine()` SHOULD surface `getLastError()` as a stop reason and `shouldQuit()` should report true on fatal error (X6); after observing a fatal error mid-frame it may abandon the remaining calls of that frame (X6, F7).
- Pointer-to-ray consumers (`MouseMotion`, `MouseButton`, gesture systems calling `View::viewPointToRay()`) MUST check `getViewportSize()` is non-zero before raycasting: the fallback view's viewport is `{0,0}` and `View::viewPointToRay()` throws for it (Q1, Q2).
- `Animation` clamp behaviour is unchanged and now documented as consumer responsibility (Q4).
- Optionally wire `requestTextInput`/`cancelTextInput`/`isTextInputAvailable` into focus handling (T7).
- Clip's per-frame `clearScissor`/`setScissor` pattern is conformant; no change needed for S4 beyond verifying top-left coordinates (Open question 4).

Mocks (guillaume `EngineMock`, `NoopEngine`, `EngineProbe`; utility `StubEngine`):
- Rely on base state for flag/scissor/callback/error; implement id/failure rules of §4 and F2/F5/F6; `getView()` returns a finite fallback, never throws; `getDeltaTime()` default `0.0f`.
