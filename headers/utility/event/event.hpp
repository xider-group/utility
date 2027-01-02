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
#include <type_traits>

namespace utility::event
{

	/**
	 * @brief Base value shared by every event.
	 *
	 * Platforms fill the stamp when the event is captured: a monotonic
	 * timestamp, the opaque identifier of the window/session that produced it
	 * and a sequence number that increases in poll order. A value of zero
	 * means that the platform did not provide the field.
	 */
	class Event
	{
		private:
		std::uint64_t _timestampNs { 0 };
		std::uint64_t _sequence { 0 };
		std::uint32_t _sourceId { 0 };

		public:
		/**
		 * @brief Default constructor.
		 */
		Event(void) = default;

		/**
		 * @brief Virtual destructor.
		 */
		virtual ~Event(void) = default;

		/**
		 * @brief Set the monotonic capture time.
		 * @param timestampNs Nanoseconds since an unspecified monotonic epoch.
		 * @return Reference to this event.
		 */
		Event &setTimestamp(std::uint64_t timestampNs) noexcept
		{
			_timestampNs = timestampNs;
			return *this;
		}

		/**
		 * @brief Get the monotonic capture time in nanoseconds.
		 * @return The timestamp, or 0 when unavailable.
		 */
		std::uint64_t getTimestamp(void) const noexcept
		{
			return _timestampNs;
		}

		/**
		 * @brief Set the order of the event within its poll.
		 * @param sequence Zero-based sequence number.
		 * @return Reference to this event.
		 */
		Event &setSequence(std::uint64_t sequence) noexcept
		{
			_sequence = sequence;
			return *this;
		}

		/**
		 * @brief Get the order of the event within its poll.
		 * @return The sequence number, or 0 when unset.
		 */
		std::uint64_t getSequence(void) const noexcept
		{
			return _sequence;
		}

		/**
		 * @brief Set the opaque window or session identifier.
		 * @param sourceId Platform-assigned identifier.
		 * @return Reference to this event.
		 */
		Event &setSourceId(std::uint32_t sourceId) noexcept
		{
			_sourceId = sourceId;
			return *this;
		}

		/**
		 * @brief Get the opaque window or session identifier.
		 * @return The identifier, or 0 when unset.
		 */
		std::uint32_t getSourceId(void) const noexcept
		{
			return _sourceId;
		}
	};

	/**
	 * @brief Concept matching every concrete event type.
	 * @tparam Type The type to check.
	 */
	template<typename Type>
	concept InheritFromEvent = std::is_base_of_v<Event, Type>;

}	 // namespace utility::event
