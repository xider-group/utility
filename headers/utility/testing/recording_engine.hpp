/*
 Copyright (c) 2026 ETIB Corporation

 Permission is hereby granted, free of charge, to any person obtaining a copy of
 this software and associated documentation files (the "Software"), to deal in
 the Software without restriction, including without limitation the rights to
 use, copy, modify, merge, publish, distribute, sublicense, and/or sell copies
 of the Software, and to permit persons to whom the Software is furnished to do
 so, subject to the following conditions:

 The above copyright notice and this permission notice shall be included in all
 copies or substantial portions of the Software.

 THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
 SOFTWARE.
 */

#pragma once

#include <cstddef>
#include <cstdint>
#include <map>
#include <memory>
#include <numbers>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include <utility/engine.hpp>
#include <utility/event/event.hpp>
#include <utility/event/quit_event.hpp>
#include <utility/event/text_input_request.hpp>
#include <utility/graphic/mesh.hpp>
#include <utility/graphic/renderable.hpp>
#include <utility/graphic/scissor.hpp>
#include <utility/graphic/size.hpp>
#include <utility/graphic/text/text.hpp>
#include <utility/graphic/view.hpp>
#include <utility/graphic/vertex.hpp>

namespace utility::testing
{

	/**
	 * @brief In-memory reference test double for utility::Engine (contract v3).
	 *
	 * RecordingEngine inherits the base-owned state (callback, capture flag,
	 * scissor, last error) from utility::Engine and implements the normative
	 * rules observable without a GPU:
	 * - objects: validated and snapshotted, monotonically increasing never
	 *   reused ids, update failure kills the id, remove ignores its renderable
	 *   argument, optional inventory limit;
	 * - frame model: presentability latch disarmed at construction, armed by a
	 *   completed update(), disarmed by a submitting present(); a disarmed
	 *   present() logs a warning and touches neither latch nor scissor; the
	 *   pending scissor is single-frame and reset by a submitting present();
	 * - events: queued events are dispatched synchronously inside
	 *   pollEvents() through the base callback in poll order, at most once,
	 *   with the implementation copying what it needs before invoking the
	 *   handler; an optional synthetic QuitEvent is appended after platform
	 *   events (at most one per pollEvents() call);
	 * - viewport input capture: input events are buffered for camera control
	 *   only while shouldCaptureViewportInput() is true; observed false
	 *   discards the buffer without replay; no utility-defined event is
	 *   withheld from dispatch;
	 * - errors: fatal errors record first-error-wins sticky; post-fatal frame
	 *   and object calls are no-ops, queries keep answering, fatal present()
	 *   consumes the pending scissor while errors recorded elsewhere leave it
	 *   untouched;
	 * - text input: requests are snapshotted/replaced, cancel is idempotent
	 *   and emits no events, availability is fixed at construction;
	 * - queries: getView() returns the contract fallback view (identity pose,
	 *   symmetric vertical FOV pi/3, aspect 1, near 1, far 1000, viewport
	 *   {0,0}) until setTestView() is called, never throws, and returns the
	 *   last successfully returned real view after a fatal error;
	 *   measureText() has no font provider and always returns {0,0} (documented
	 *   mock choice per Q3), logging a warning for non-empty text; delta time
	 *   is 0 unless the instance was constructed clock-backed, in which case
	 *   every completed update() yields a fixed positive step (0.016 s).
	 *
	 * Material resolution: RecordingEngine documents a default material name
	 * ("default") and substitutes it for an empty or unregistered material
	 * name (contract O1/N-M3). Use registerMaterialName() to mark a name as
	 * existing. The resolved name is visible in the stored snapshot.
	 *
	 * @note Test hooks (setTestView, inject*, fail*, queueEvent, ...) are not
	 * part of the engine contract; they exist to drive the conformance suite.
	 */
	class RecordingEngine: public utility::Engine
	{
		public:
		/** @brief Snapshot of one mesh stored by the engine. */
		struct MeshSnapshot {
			std::vector<utility::graphic::VertexF> vertices;
			std::vector<std::uint32_t> indices;

			/**
			 * @brief Equality comparison.
			 * @param other Mesh snapshot to compare with.
			 * @return True when vertices and indices are equal.
			 */
			bool operator==(const MeshSnapshot &other) const
			{
				return vertices == other.vertices && indices == other.indices;
			}
		};

		/** @brief Snapshot of one live or presented object. */
		struct ObjectSnapshot {
			std::vector<MeshSnapshot> meshes;
			std::string materialName;

			/**
			 * @brief Equality comparison.
			 * @param other Object snapshot to compare with.
			 * @return True when meshes and material name are equal.
			 */
			bool operator==(const ObjectSnapshot &other) const
			{
				return meshes == other.meshes
					&& materialName == other.materialName;
			}
		};

		/** @brief Material name substituted for empty/unknown names. */
		static constexpr const char *kDefaultMaterialName = "default";

		/** @brief Fixed positive delta time reported in clock-backed mode. */
		static constexpr float kClockStepSeconds = 0.016f;

		private:
		bool _textInputAvailable { false };
		bool _clockBacked { false };
		float _deltaTime { 0.0f };

		std::map<size_t, ObjectSnapshot> _liveObjects;
		std::map<size_t, ObjectSnapshot> _lastPresentedObjects;
		size_t _nextObjectId { 1 };
		size_t _maxObjects { 0 };
		std::vector<std::string> _knownMaterials { kDefaultMaterialName };

		std::optional<utility::graphic::ScissorRect> _lastPresentedScissor {
			std::nullopt
		};
		bool _presentArmed { false };
		size_t _clearCalls { 0 };
		size_t _updateCalls { 0 };
		size_t _pollEventsCalls { 0 };
		size_t _presentSubmissions { 0 };

		bool _failCreate { false };
		bool _failUpdate { false };
		bool _failRemove { false };
		bool _failNextCreate { false };
		bool _failNextUpdate { false };
		bool _failNextRemove { false };
		std::optional<EngineError> _pendingCreateError { std::nullopt };
		std::optional<EngineError> _pendingUpdateError { std::nullopt };
		std::optional<EngineError> _pendingPresentError { std::nullopt };
		std::optional<EngineError> _pendingPollEventsError { std::nullopt };
		size_t _recoverableResultsHandled { 0 };

		std::vector<std::shared_ptr<utility::event::Event>> _queuedEvents;
		std::vector<std::shared_ptr<utility::event::Event>> _cameraEventBuffer;
		bool _synthesizeQuitOnPoll { false };
		bool _isPollingEvents { false };
		size_t _cameraEventsConsumed { 0 };
		size_t _cameraEventsDiscarded { 0 };

		bool _textInputRequestActive { false };
		utility::event::TextInputRequest _activeTextInputRequest {};
		size_t _textInputRequestCount { 0 };
		size_t _cancelTextInputCount { 0 };

		utility::graphic::ViewF _testView {};
		bool _hasTestView { false };
		mutable utility::graphic::ViewF _lastReturnedRealView {};
		mutable bool _hasReturnedRealView { false };

		/**
		 * @brief Build the contract fallback view (Q1).
		 * @return Identity pose, symmetric vertical FOV pi/3, aspect 1, near
		 * 1.0, far 1000.0, viewport {0,0}.
		 */
		static utility::graphic::ViewF makeFallbackView(void)
		{
			utility::graphic::ViewF view;
			view.setPerspective(std::numbers::pi_v<float> / 3.0f, 1.0f);
			return view;
		}

		/**
		 * @brief Check whether a renderable is valid per O1.
		 * @param object Renderable candidate.
		 * @return True when non-null, mesh list non-empty, every mesh non-null
		 * and every mesh has at least one vertex.
		 */
		static bool isValidRenderable(
			const std::shared_ptr<utility::graphic::Renderable> &object)
		{
			if (!object) {
				return false;
			}
			const auto meshes = object->getMeshes();
			if (meshes.empty()) {
				return false;
			}
			for (const auto &mesh: meshes) {
				if (!mesh || mesh->getVertices().empty()) {
					return false;
				}
			}
			return true;
		}

		/**
		 * @brief Resolve a material name to an existing one (O1).
		 * @param materialName Requested material name.
		 * @return The requested name if registered, otherwise the documented
		 * default material name.
		 */
		std::string resolveMaterialName(const std::string &materialName) const
		{
			for (const auto &known: _knownMaterials) {
				if (known == materialName) {
					return materialName;
				}
			}
			return kDefaultMaterialName;
		}

		/**
		 * @brief Copy a valid renderable into an engine-owned snapshot (O7).
		 * @param object Valid renderable.
		 * @return Engine-owned snapshot.
		 */
		static ObjectSnapshot
			makeSnapshot(const utility::graphic::Renderable &object,
						 const std::string &materialName)
		{
			ObjectSnapshot snapshot;
			snapshot.materialName = materialName;
			for (const auto &mesh: object.getMeshes()) {
				MeshSnapshot meshSnapshot;
				meshSnapshot.vertices = mesh->getVertices();
				meshSnapshot.indices  = mesh->getIndices();
				snapshot.meshes.push_back(std::move(meshSnapshot));
			}
			return snapshot;
		}

		/**
		 * @brief Record the first fatal error and apply X4 state effects.
		 * @param error Fatal error to record.
		 */
		void recordFatalError(EngineError error)
		{
			const bool alreadyFailed = getLastError().has_value();
			setLastError(error);
			if (alreadyFailed) {
				return;
			}
			// X4: all previously live ids are dead; no future callback or
			// camera consumption. The pending scissor is intentionally left
			// alone here: only present() consumes it when it records the error
			// (X5).
			_liveObjects.clear();
			_queuedEvents.clear();
			_cameraEventBuffer.clear();
			_presentArmed = false;
		}

		public:
		/**
		 * @brief Construct a recording engine.
		 * @param textInputAvailable Value reported by isTextInputAvailable()
		 * for the lifetime of the instance.
		 * @param clockBacked When true, each completed update() yields a fixed
		 * positive delta time; when false (default mock), delta time is 0.
		 */
		explicit RecordingEngine(bool textInputAvailable = false,
								 bool clockBacked		 = false)
			: utility::Engine()
			, _textInputAvailable(textInputAvailable)
			, _clockBacked(clockBacked)
			, _testView(makeFallbackView())
		{
		}

		/**
		 * @brief Default destructor.
		 */
		~RecordingEngine(void) override = default;

		// ---- Engine implementation ----

		/**
		 * @brief Clear the frame target (bookkeeping; leaves latch unchanged).
		 */
		void clear(void) override
		{
			if (getLastError().has_value()) {
				return;
			}
			++_clearCalls;
		}

		/**
		 * @brief Submit the frame if the presentability latch is armed (F2).
		 */
		void present(void) override
		{
			if (getLastError().has_value()) {
				return;
			}
			if (!_presentArmed) {
				getLogger().warning()
					<< "RecordingEngine::present() called without a completed "
					   "update(); ignoring";
				return;
			}
			_presentArmed = false;
			if (_pendingPresentError.has_value()) {
				const EngineError error = *_pendingPresentError;
				_pendingPresentError.reset();
				recordFatalError(error);
				clearScissor();
				return;
			}
			++_presentSubmissions;
			_lastPresentedScissor = getScissor();
			_lastPresentedObjects = _liveObjects;
			clearScissor();
		}

		/**
		 * @brief Measure text. This double has no font provider and always
		 * returns {0,0} (documented mock choice, Q3), logging a warning for
		 * non-empty text.
		 * @param text Text to measure.
		 * @return {0,0}.
		 */
		utility::graphic::SizeF
			measureText(const utility::graphic::Text &text) const override
		{
			if (!text.getContent().empty()) {
				getLogger().warning()
					<< "RecordingEngine has no font provider; measureText "
					   "returns {0,0}";
			}
			return utility::graphic::SizeF(0.0f, 0.0f);
		}

		/**
		 * @brief Create an object, snapshotting its geometry (O1-O3, O7-O9).
		 * @param object Renderable to create.
		 * @return New non-zero id, or 0 on failure.
		 */
		size_t createObject(
			std::shared_ptr<utility::graphic::Renderable> object) override
		{
			if (getLastError().has_value()) {
				return 0;
			}
			if (_pendingCreateError.has_value()) {
				const EngineError error = *_pendingCreateError;
				_pendingCreateError.reset();
				recordFatalError(error);
				return 0;
			}
			if (!isValidRenderable(object)) {
				getLogger().warning()
					<< "RecordingEngine::createObject(): invalid renderable";
				return 0;
			}
			if (_failCreate) {
				return 0;
			}
			if (_failNextCreate) {
				_failNextCreate = false;
				return 0;
			}
			if (_maxObjects != 0 && _liveObjects.size() >= _maxObjects) {
				return 0;
			}
			const size_t id = _nextObjectId++;
			_liveObjects.emplace(
				id,
				makeSnapshot(*object,
							 resolveMaterialName(object->getMaterialName())));
			return id;
		}

		/**
		 * @brief Update an object with its complete new state (O4).
		 * @param object Complete new state.
		 * @param objectID Id returned by createObject().
		 * @return True when updated; false otherwise, with the id dead.
		 */
		bool updateObject(std::shared_ptr<utility::graphic::Renderable> object,
						  size_t objectID) override
		{
			if (getLastError().has_value()) {
				return false;
			}
			const auto it = _liveObjects.find(objectID);
			if (it == _liveObjects.end()) {
				return false;
			}
			const bool injectFailure = _failUpdate || _failNextUpdate;
			if (_failNextUpdate) {
				_failNextUpdate = false;
			}
			if (injectFailure || !isValidRenderable(object)) {
				// O4 postcondition: on false the id is not live.
				_liveObjects.erase(it);
				return false;
			}
			it->second = makeSnapshot(
				*object, resolveMaterialName(object->getMaterialName()));
			return true;
		}

		/**
		 * @brief Remove an object by id; the renderable argument is ignored
		 * (O5).
		 * @param object Ignored.
		 * @param objectID Id returned by createObject().
		 * @return True when the id was live and removed.
		 */
		bool removeObject(std::shared_ptr<utility::graphic::Renderable> object,
						  size_t objectID) override
		{
			(void)object;
			if (getLastError().has_value()) {
				return false;
			}
			const auto it = _liveObjects.find(objectID);
			if (it == _liveObjects.end()) {
				return false;
			}
			if (_failRemove) {
				return false;
			}
			if (_failNextRemove) {
				_failNextRemove = false;
				return false;
			}
			_liveObjects.erase(it);
			return true;
		}

		/**
		 * @brief Get the current view (Q1). Returns the test view when set,
		 * otherwise the contract fallback; after a fatal error returns the
		 * last successfully returned real view (or the fallback).
		 * @return Valid finite view.
		 */
		utility::graphic::ViewF getView(void) const override
		{
			if (getLastError().has_value()) {
				if (_hasReturnedRealView) {
					return _lastReturnedRealView;
				}
				return makeFallbackView();
			}
			if (_hasTestView) {
				_lastReturnedRealView = _testView;
				_hasReturnedRealView  = true;
				return _testView;
			}
			return makeFallbackView();
		}

		/**
		 * @brief Poll queued events and dispatch them synchronously (E2-E8).
		 */
		void pollEvents(void) override
		{
			if (getLastError().has_value()) {
				return;
			}
			if (_pendingPollEventsError.has_value()) {
				const EngineError error = *_pendingPollEventsError;
				_pendingPollEventsError.reset();
				recordFatalError(error);
				return;
			}
			++_pollEventsCalls;

			if (!shouldCaptureViewportInput()) {
				_cameraEventsDiscarded += _cameraEventBuffer.size();
				_cameraEventBuffer.clear();
			}

			auto events = std::move(_queuedEvents);
			_queuedEvents.clear();
			if (_synthesizeQuitOnPoll) {
				events.push_back(std::make_shared<utility::event::QuitEvent>());
			}

			_isPollingEvents = true;
			struct PollGuard {
				bool &flag;
				~PollGuard(void)
				{
					flag = false;
				}
			} guard { _isPollingEvents };

			for (auto &event: events) {
				if (!event) {
					continue;
				}
				// E4: copy what the implementation needs before invoking the
				// handler, then never touch the passed pointer afterwards.
				if (shouldCaptureViewportInput()) {
					_cameraEventBuffer.push_back(event);
				}
				Handler &callback = getEventCallback();
				if (!callback) {
					// E3: no callback, polled events are discarded.
					continue;
				}
				callback(event);
			}
		}

		/**
		 * @brief Advance the frame: delta time, camera buffer and latch (F4).
		 */
		void update(void) override
		{
			if (getLastError().has_value()) {
				return;
			}
			if (_pendingUpdateError.has_value()) {
				const EngineError error = *_pendingUpdateError;
				_pendingUpdateError.reset();
				recordFatalError(error);
				return;
			}
			++_updateCalls;

			if (!shouldCaptureViewportInput()) {
				_cameraEventsDiscarded += _cameraEventBuffer.size();
			} else {
				_cameraEventsConsumed += _cameraEventBuffer.size();
			}
			_cameraEventBuffer.clear();

			if (_clockBacked) {
				_deltaTime = kClockStepSeconds;
			}
			_presentArmed = true;
		}

		/**
		 * @brief Get the delta time (Q4). Always 0 unless clock-backed, in
		 * which case it becomes kClockStepSeconds after the first completed
		 * update().
		 * @return Delta time in seconds.
		 */
		float getDeltaTime(void) const override
		{
			return _deltaTime;
		}

		/**
		 * @brief Snapshot a text-input request (T1, T2).
		 * @param request Focused field snapshot.
		 */
		void requestTextInput(
			const utility::event::TextInputRequest &request) override
		{
			if (getLastError().has_value() || !_textInputAvailable) {
				return;
			}
			_activeTextInputRequest = request;
			_textInputRequestActive = true;
			++_textInputRequestCount;
		}

		/**
		 * @brief Discard the active text-input request (T3).
		 */
		void cancelTextInput(void) override
		{
			if (getLastError().has_value() || !_textInputAvailable) {
				return;
			}
			_activeTextInputRequest = utility::event::TextInputRequest {};
			_textInputRequestActive = false;
			++_cancelTextInputCount;
		}

		/**
		 * @brief Report whether soft-keyboard requests have an effect (T4).
		 * @return The value fixed at construction (default false).
		 */
		bool isTextInputAvailable(void) const override
		{
			return _textInputAvailable;
		}

		// ---- Inspection ----

		size_t getClearCount(void) const noexcept
		{
			return _clearCalls;
		}

		size_t getUpdateCount(void) const noexcept
		{
			return _updateCalls;
		}

		size_t getPollEventsCount(void) const noexcept
		{
			return _pollEventsCalls;
		}

		size_t getPresentSubmissionCount(void) const noexcept
		{
			return _presentSubmissions;
		}

		bool isPresentArmed(void) const noexcept
		{
			return _presentArmed;
		}

		bool isPollingEvents(void) const noexcept
		{
			return _isPollingEvents;
		}

		size_t getLiveObjectCount(void) const noexcept
		{
			return _liveObjects.size();
		}

		bool isObjectLive(size_t objectID) const
		{
			return _liveObjects.find(objectID) != _liveObjects.end();
		}

		std::optional<ObjectSnapshot> getLiveObject(size_t objectID) const
		{
			const auto it = _liveObjects.find(objectID);
			if (it == _liveObjects.end()) {
				return std::nullopt;
			}
			return it->second;
		}

		std::optional<std::string> getLiveObjectMaterial(size_t objectID) const
		{
			const auto object = getLiveObject(objectID);
			if (!object.has_value()) {
				return std::nullopt;
			}
			return object->materialName;
		}

		size_t getLastPresentedObjectCount(void) const noexcept
		{
			return _lastPresentedObjects.size();
		}

		bool wasObjectPresented(size_t objectID) const
		{
			return _lastPresentedObjects.find(objectID)
				!= _lastPresentedObjects.end();
		}

		std::optional<ObjectSnapshot>
			getLastPresentedObject(size_t objectID) const
		{
			const auto it = _lastPresentedObjects.find(objectID);
			if (it == _lastPresentedObjects.end()) {
				return std::nullopt;
			}
			return it->second;
		}

		std::optional<utility::graphic::ScissorRect>
			getLastPresentedScissor(void) const
		{
			return _lastPresentedScissor;
		}

		size_t getCameraEventsConsumed(void) const noexcept
		{
			return _cameraEventsConsumed;
		}

		size_t getCameraEventsDiscarded(void) const noexcept
		{
			return _cameraEventsDiscarded;
		}

		size_t getCameraEventsBuffered(void) const noexcept
		{
			return _cameraEventBuffer.size();
		}

		size_t getQueuedEventCount(void) const noexcept
		{
			return _queuedEvents.size();
		}

		size_t getTextInputRequestCount(void) const noexcept
		{
			return _textInputRequestCount;
		}

		size_t getCancelTextInputCount(void) const noexcept
		{
			return _cancelTextInputCount;
		}

		bool hasActiveTextInputRequest(void) const noexcept
		{
			return _textInputRequestActive;
		}

		std::optional<utility::event::TextInputRequest>
			getActiveTextInputRequest(void) const
		{
			if (!_textInputRequestActive) {
				return std::nullopt;
			}
			return _activeTextInputRequest;
		}

		size_t getRecoverableResultsHandled(void) const noexcept
		{
			return _recoverableResultsHandled;
		}

		// ---- Test hooks ----

		/**
		 * @brief Set the view returned by getView() until a fatal error.
		 * @param view Real view to report.
		 */
		void setTestView(const utility::graphic::ViewF &view)
		{
			_testView	 = view;
			_hasTestView = true;
		}

		/**
		 * @brief Limit the number of simultaneously live objects (0 =
		 * unlimited).
		 * @param maxObjects Maximum live objects.
		 */
		void setMaxObjects(size_t maxObjects) noexcept
		{
			_maxObjects = maxObjects;
		}

		/**
		 * @brief Register a material name as existing (O1).
		 * @param name Material name to accept without substitution.
		 */
		void registerMaterialName(const std::string &name)
		{
			for (const auto &known: _knownMaterials) {
				if (known == name) {
					return;
				}
			}
			_knownMaterials.push_back(name);
		}

		void setFailCreateObject(bool fail) noexcept
		{
			_failCreate = fail;
		}

		void failNextCreateObject(void) noexcept
		{
			_failNextCreate = true;
		}

		void setFailUpdateObject(bool fail) noexcept
		{
			_failUpdate = fail;
		}

		void failNextUpdateObject(void) noexcept
		{
			_failNextUpdate = true;
		}

		void setFailRemoveObject(bool fail) noexcept
		{
			_failRemove = fail;
		}

		void failNextRemoveObject(void) noexcept
		{
			_failNextRemove = true;
		}

		/**
		 * @brief Record a fatal error directly via the protected base hook.
		 * @param error Fatal error to record.
		 */
		void injectFatalError(EngineError error)
		{
			recordFatalError(error);
		}

		void injectErrorOnNextCreate(EngineError error) noexcept
		{
			_pendingCreateError = error;
		}

		void injectErrorOnNextUpdate(EngineError error) noexcept
		{
			_pendingUpdateError = error;
		}

		void injectErrorOnNextPresent(EngineError error) noexcept
		{
			_pendingPresentError = error;
		}

		void injectErrorOnNextPollEvents(EngineError error) noexcept
		{
			_pendingPollEventsError = error;
		}

		/**
		 * @brief Simulate a recoverable backend result handled internally.
		 *
		 * Recoverable conditions (Suboptimal, SwapchainOutOfDate, NotReady,
		 * unsupported optional features) must never surface through
		 * getLastError().
		 */
		void simulateRecoverableBackendResult(void) noexcept
		{
			++_recoverableResultsHandled;
		}

		/**
		 * @brief Queue an event for the next pollEvents() call.
		 * @param event Event to dispatch.
		 */
		void queueEvent(std::shared_ptr<utility::event::Event> event)
		{
			_queuedEvents.push_back(std::move(event));
		}

		/**
		 * @brief Enable or disable one synthetic QuitEvent per pollEvents().
		 * @param enabled True to append a QuitEvent after platform events.
		 */
		void setSynthesizeQuitOnPoll(bool enabled) noexcept
		{
			_synthesizeQuitOnPoll = enabled;
		}
	};

}	 // namespace utility::testing
