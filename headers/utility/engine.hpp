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

#include <cstdint>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <type_traits>

#include <utility/logging/loggable.hpp>
#include <utility/logging/default_logger.hpp>

#include <utility/graphic/view.hpp>
#include <utility/graphic/mesh.hpp>
#include <utility/graphic/model.hpp>
#include <utility/graphic/scissor.hpp>
#include <utility/graphic/size.hpp>
#include <utility/graphic/text/text.hpp>

#include <utility/math/vector.hpp>

#include <utility/event/event.hpp>
#include <utility/event/text_input_request.hpp>

namespace utility
{

	/**
	 * @brief Fatal engine failures.
	 *
	 * Every value is fatal: the consumer must stop driving the engine and tear
	 * it down. Recoverable backend conditions (suboptimal swapchain,
	 * out-of-date swapchain, not-ready) are handled by the implementation and
	 * are never reported here.
	 */
	enum class EngineError : std::uint32_t {
		RuntimeError = 1, /**< Unspecified fatal backend / renderer failure. */
		DeviceLost,		  /**< GPU device lost. */
		RuntimeLost,	  /**< XR session / instance lost. */
		OutOfMemory,	  /**< Host or device allocation failure. */
	};

	/**
	 * @brief Check whether an engine error is fatal.
	 * @param error The error to classify.
	 * @return Always true: every EngineError value is fatal.
	 */
	[[nodiscard]] constexpr bool isFatal(EngineError) noexcept
	{
		return true;
	}

	/**
	 * @brief Engine interface combining rendering and event handling.
	 *
	 * This class provides an abstract interface for the core engine loop.
	 * Implementations should provide platform-specific rendering and event
	 * polling capabilities. The normative interface contract (v3, interface
	 * version 1.0) is specified in `docs/ENGINE_CONTRACT.md`.
	 *
	 * Base-owned state (event callback, viewport-input capture flag, pending
	 * scissor and recorded fatal error) is the single source of truth:
	 * implementations read and write it only through the accessors declared
	 * here (contract §2.2, §5 E1, §7 S1, §8 I1, §10.1 X2).
	 *
	 * @code
	 * class MyEngine : public Engine { ... };
	 * @endcode
	 */
	class Engine:
		protected utility::logging::Loggable<Engine,
											 utility::logging::DefaultLogger>
	{
		public:
		/**
		 * @brief 2D vector representing viewport width and height in pixels.
		 */
		using ViewportSize = utility::math::Vector2F;

		/**
		 * @brief Type alias for an event handler callback function.
		 *
		 * Takes a shared pointer to an Event and performs an action.
		 */
		using Handler =
			std::function<void(std::shared_ptr<utility::event::Event> &)>;

		/**
		 * @brief Major version of the utility::Engine interface.
		 */
		static constexpr std::uint32_t kEngineInterfaceMajor = 1;

		/**
		 * @brief Minor version of the utility::Engine interface.
		 */
		static constexpr std::uint32_t kEngineInterfaceMinor = 0;

		/**
		 * @brief Combined interface version: major in bits 31-16, minor in
		 * bits 15-0 (1.0 == 0x00010000).
		 */
		static constexpr std::uint32_t kEngineInterfaceVersion =
			(kEngineInterfaceMajor << 16) | kEngineInterfaceMinor;

		/**
		 * @brief Default constructor.
		 */
		Engine(void);

		/**
		 * @brief Default destructor.
		 */
		virtual ~Engine(void) = default;

		// ---- Base-owned state, non-virtual, not overridable ----

		/**
		 * @brief Check if viewport input capture is enabled.
		 * @return True when viewport input is captured for camera movement.
		 */
		bool shouldCaptureViewportInput(void) const;

		/**
		 * @brief Set the viewport input capture state.
		 * @param capture True to enable viewport input capture, false to
		 * disable. When disabled, input is routed to UI instead of camera
		 * controls.
		 */
		void setShouldCaptureViewportInput(bool capture);

		/**
		 * @brief Set the event callback function.
		 *
		 * The callback is invoked for each dispatchable event when pollEvents()
		 * is called. Passing an empty handler clears it.
		 *
		 * @param callback Function to call when an event is received.
		 */
		void setEventCallback(const Handler &callback);

		// ---- Pure virtual ----

		/**
		 * @brief Clear the current rendering target with the drawing color.
		 */
		virtual void clear(void) = 0;

		/**
		 * @brief Present the composed back buffer to the screen.
		 */
		virtual void present(void) = 0;

		/**
		 * @brief Measures the pixel dimensions of a given text string when
		 * rendered with a specific font.
		 * @param text The text to measure.
		 * @return A 2D vector containing the width and height of the rendered
		 * text in pixels in the form of utility::math::Vector2F.
		 */
		virtual utility::graphic::SizeF
			measureText(const utility::graphic::Text &text) const = 0;

		/**
		 * @brief Create a new render object.
		 *
		 * @param object A shared pointer to the renderable object to create.
		 * @return A unique non-zero identifier for the created object, or 0 on
		 * failure.
		 */
		virtual size_t createObject(
			std::shared_ptr<utility::graphic::Renderable> object) = 0;

		/**
		 * @brief Update a previously added render object.
		 *
		 * @param object The complete new state of the renderable object.
		 * @param objectID The identifier returned by createObject.
		 * @return True when the object was updated; on false the id is no
		 * longer live.
		 */
		virtual bool
			updateObject(std::shared_ptr<utility::graphic::Renderable> object,
						 size_t objectID) = 0;

		/**
		 * @brief Remove a previously added render object.
		 *
		 * @param object Ignored; kept for source compatibility.
		 * @param objectID The identifier returned by createObject.
		 * @return True when the object was removed.
		 */
		virtual bool
			removeObject(std::shared_ptr<utility::graphic::Renderable> object,
						 size_t objectID) = 0;

		/**
		 * @brief Get the full view model.
		 *
		 * Must always return a valid, finite view and never throw; before a
		 * platform view is available it returns the contract fallback view.
		 *
		 * @return The view instance.
		 */
		virtual utility::graphic::ViewF getView(void) const = 0;

		/**
		 * @brief Poll for events and dispatch them.
		 *
		 * This method should check for pending events from the underlying
		 * platform, convert them to Event objects, and call the registered
		 * callback for each event.
		 */
		virtual void pollEvents(void) = 0;

		/**
		 * @brief Update the engine state.
		 *
		 * This method should handle logic updates, input processing, and other
		 * non-rendering related tasks. It is typically called once per frame,
		 * allowing the engine to respond to user input and update the state of
		 * objects in the renderer.
		 */
		virtual void update(void) = 0;

		// ---- Virtual, with contract-bearing defaults ----

		/**
		 * @brief Get the time elapsed since the previous frame.
		 *
		 * Implementations backed by a real clock should override this so that
		 * time-based systems (animations, transitions) advance with the
		 * platform frame rate. The default returns 0, in which case callers
		 * fall back to their own monotonic clock.
		 *
		 * @return Delta time in seconds.
		 */
		virtual float getDeltaTime(void) const;

		/**
		 * @brief Get the current render-target extent in framebuffer pixels.
		 *
		 * The default implementation returns the viewport size of getView().
		 * Implementations whose framebuffer extent can differ from the view's
		 * viewport should override this.
		 *
		 * @return Viewport width and height in pixels (both >= 0 and finite).
		 */
		virtual ViewportSize getViewportSize(void) const;

		/**
		 * @brief Get the first fatal error recorded on this instance.
		 *
		 * The base implementation returns the value recorded through
		 * setLastError(), or std::nullopt when no fatal error occurred. Never
		 * throws; callable at any time on the owner thread.
		 *
		 * @return The recorded fatal error, or std::nullopt.
		 */
		virtual std::optional<EngineError> getLastError(void) const;

		/**
		 * @brief Set the active scissor (clip) rectangle.
		 *
		 * The rectangle is expressed in framebuffer pixels, origin at the
		 * top-left, y growing down. Implementations backed by a renderer
		 * should clip subsequent draws to it; the base implementation stores
		 * the rectangle so it can be queried with getScissor().
		 *
		 * @param rect The scissor rectangle to apply.
		 */
		virtual void setScissor(const utility::graphic::ScissorRect &rect);

		/**
		 * @brief Clear the active scissor (clip) rectangle.
		 */
		virtual void clearScissor(void);

		/**
		 * @brief Get the active scissor (clip) rectangle.
		 *
		 * Implementations overriding setScissor()/clearScissor() must delegate
		 * to the base implementation or override this method consistently.
		 *
		 * @return The active rectangle unmodified, or std::nullopt when none
		 * is set.
		 */
		virtual std::optional<utility::graphic::ScissorRect>
			getScissor(void) const;

		/**
		 * @brief Ask the host to show its on-screen keyboard for a field.
		 *
		 * The engine calls this when a text field gains focus. The request
		 * carries the current UTF-8 text, the selection, the preferred
		 * keyboard layout and the caret rectangle so the host can seed its
		 * keyboard and keep the field visible.
		 *
		 * The default implementation does nothing, which keeps engines
		 * without soft-keyboard support valid; call isTextInputAvailable() to
		 * detect that case. Whether or not the host shows a keyboard,
		 * committed text is still delivered through
		 * utility::event::TextInputEvent and incremental editing state through
		 * utility::event::TextEditingEvent, so fields remain editable with a
		 * physical keyboard.
		 *
		 * @param request Snapshot of the focused field.
		 */
		virtual void
			requestTextInput(const utility::event::TextInputRequest &request);

		/**
		 * @brief Ask the host to hide its on-screen keyboard.
		 *
		 * The engine calls this when the focused field loses focus or when the
		 * scene owning it is torn down. The default implementation does
		 * nothing.
		 */
		virtual void cancelTextInput(void);

		/**
		 * @brief Check whether the host can display an on-screen keyboard.
		 *
		 * @return False by default, meaning requestTextInput() and
		 * cancelTextInput() have no effect and text must come from a physical
		 * keyboard.
		 */
		virtual bool isTextInputAvailable(void) const;

		/**
		 * @brief Get the height of the surface occluded by the on-screen
		 * keyboard.
		 *
		 * Implementations should return the current occluded height in surface
		 * pixels, 0 when the keyboard is hidden or unsupported. The default
		 * returns 0. utility::event::KeyboardInsetEvent remains the source of
		 * truth; this is a convenience query for code that runs before the
		 * first event arrives.
		 *
		 * @return Occluded height in surface pixels.
		 */
		virtual float getKeyboardInset(void) const;

		protected:
		/**
		 * @brief Get the current event callback function.
		 * @return Reference to the event callback function.
		 */
		Handler &getEventCallback(void);

		/**
		 * @brief Record the first fatal error on this instance.
		 *
		 * First error wins: if an error is already recorded the call does not
		 * replace it. The recorded error is sticky and never cleared.
		 *
		 * @param error The fatal error to record.
		 */
		void setLastError(EngineError error);

		private:
		Handler _callback;	  ///< Event callback function
		bool _shouldCaptureViewportInput {
			true
		};	  ///< Viewport input capture state
		std::optional<utility::graphic::ScissorRect> _scissor {
			std::nullopt
		};	  ///< Active scissor rectangle
		std::optional<EngineError> _lastError {
			std::nullopt
		};	  ///< First recorded fatal error
	};

	/**
	 * @brief Concept to ensure a type inherits from Engine.
	 * @tparam Type The type to check.
	 */
	template<typename Type>
	concept InheritFromEngine = std::is_base_of_v<Engine, Type>;

}	 // namespace utility
