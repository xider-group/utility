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

#include <memory>
#include <ostream>

#include "utility/math/vector.hpp"

#include "utility/event/event.hpp"

namespace utility::event
{

	/**
	 * @brief Mouse motion event.
	 *
	 * Represents mouse movement with position. This is the desktop input
	 * path; touch and pen are delivered through PointerEvent (see
	 * docs/ARCHITECTURE.md).
	 */
	class CursorPosEvent: public Event
	{
		public:
		using MousePosition = math::Vector2F; /**< 2D mouse position type */

		private:
		MousePosition _position { 0, 0 };
		MousePosition _delta { 0, 0 };

		public:
		/**
		 * @brief Default constructor.
		 */
		explicit CursorPosEvent(void);

		/**
		 * @brief Default destructor.
		 */
		~CursorPosEvent(void) override;

		/**
		 * @brief Set the current mouse position.
		 * @param position The mouse position as a 2D vector (x, y).
		 * @return Reference to this CursorPosEvent for method chaining.
		 */
		CursorPosEvent &setPosition(const MousePosition &position) noexcept;

		/**
		 * @brief Get the current mouse position.
		 * @return The mouse position as a 2D vector (x, y).
		 */
		MousePosition getPosition(void) const noexcept;

		/**
		 * @brief Set the cursor movement since the previous position event.
		 * @param delta Cursor delta in the same units as the position.
		 * @return Reference to this CursorPosEvent.
		 */
		CursorPosEvent &setDelta(const MousePosition &delta) noexcept;

		/**
		 * @brief Get the cursor movement since the previous position event.
		 * @return The cursor delta.
		 */
		MousePosition getDelta(void) const noexcept;
	};

	/**
	 * @brief Stream insertion operator for CursorPosEvent.
	 * @param stream The output stream.
	 * @param mouseMotionEvent The CursorPosEvent to output.
	 * @return Reference to the output stream.
	 */
	std::ostream &operator<<(std::ostream &stream,
							 const CursorPosEvent &mouseMotionEvent);

}	 // namespace utility::event
