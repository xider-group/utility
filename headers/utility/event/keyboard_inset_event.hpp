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

#include "utility/event/event.hpp"

namespace utility::event
{

	/**
	 * @brief Event reporting how much of the surface the keyboard hides.
	 *
	 * Carries the occluded height in surface pixels with the origin at the
	 * top-left. A value of 0 means the keyboard is hidden. Hosts publish this
	 * event from Engine::pollEvents() whenever the keyboard height changes.
	 */
	class KeyboardInsetEvent: public Event
	{
		private:
		float _inset { 0.0f };	  ///< Occluded surface height in pixels.

		public:
		/**
		 * @brief Factory for creating KeyboardInsetEvent instances.
		 */
		class Factory: public Event::AbstractFactory
		{
			public:
			~Factory(void) override;

			/**
			 * @brief Create a KeyboardInsetEvent as a base Event pointer.
			 * @return Newly created KeyboardInsetEvent as
			 * std::shared_ptr<Event>.
			 */
			std::shared_ptr<Event> create(void) const override;

			/**
			 * @brief Create a strongly-typed KeyboardInsetEvent.
			 * @return Newly created KeyboardInsetEvent as
			 * std::shared_ptr<KeyboardInsetEvent>.
			 */
			std::shared_ptr<KeyboardInsetEvent> createTyped(void) const;
		};

		/**
		 * @brief Default constructor.
		 */
		explicit KeyboardInsetEvent(void);

		/**
		 * @brief Default destructor.
		 */
		~KeyboardInsetEvent(void) override;

		/**
		 * @brief Set the occluded surface height in pixels.
		 * @param inset Occluded height in surface pixels; negative values are
		 * clamped to 0.
		 * @return Reference to this KeyboardInsetEvent for method chaining.
		 */
		KeyboardInsetEvent &setInset(const float inset) noexcept;

		/**
		 * @brief Get the occluded surface height in pixels.
		 * @return Occluded height in surface pixels; 0 when the keyboard is
		 * hidden.
		 */
		float getInset(void) const noexcept;
	};

}	 // namespace utility::event
