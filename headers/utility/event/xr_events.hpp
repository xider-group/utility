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

#include "utility/event/event.hpp"
#include "utility/graphic/pose.hpp"

namespace utility::event
{

	/** @brief OpenXR session lifecycle state (XrSessionState). */
	enum class SessionState : std::int32_t {
		Unknown		 = 0,
		Idle		 = 1,
		Ready		 = 2,
		Synchronized = 3,
		Visible		 = 4,
		Focused		 = 5,
		Stopping	 = 6,
		LossPending	 = 7,
		Exiting		 = 8,
	};

	/** @brief OpenXR reference space kind (XrReferenceSpaceType). */
	enum class ReferenceSpaceType : std::int32_t {
		Unknown		  = 0,
		View		  = 1,
		Local		  = 2,
		Stage		  = 3,
		LocalFloor	  = 1000426000,
		Unbounded	  = 1000467000,
		LocalFloorExt = 1000426000,
		Stationary	  = 1000742000,
	};

	/** @brief The runtime event queue overflowed (XrEventDataEventsLost). */
	class EventsLostEvent final: public Event
	{
		private:
		std::uint32_t _lostEventCount { 0 };

		public:
		explicit EventsLostEvent(std::uint32_t lostEventCount) noexcept
			: _lostEventCount(lostEventCount)
		{
		}

		std::uint32_t getLostEventCount(void) const noexcept
		{
			return _lostEventCount;
		}
	};

	/** @brief The OpenXR instance will be lost
	 * (XrEventDataInstanceLossPending). */
	class InstanceLossPendingEvent final: public Event
	{
		private:
		std::int64_t _lossTime { 0 };

		public:
		explicit InstanceLossPendingEvent(std::int64_t lossTime) noexcept
			: _lossTime(lossTime)
		{
		}

		std::int64_t getLossTime(void) const noexcept
		{
			return _lossTime;
		}
	};

	/** @brief The session lifecycle state changed. */
	class SessionStateChangedEvent final: public Event
	{
		private:
		SessionState _state { SessionState::Unknown };
		std::int64_t _changeTime { 0 };

		public:
		SessionStateChangedEvent(SessionState state,
								 std::int64_t changeTime) noexcept
			: _state(state)
			, _changeTime(changeTime)
		{
		}

		SessionState getState(void) const noexcept
		{
			return _state;
		}

		std::int64_t getChangeTime(void) const noexcept
		{
			return _changeTime;
		}
	};

	/** @brief A reference space will change at changeTime. */
	class ReferenceSpaceChangePendingEvent final: public Event
	{
		private:
		ReferenceSpaceType _referenceSpaceType { ReferenceSpaceType::Unknown };
		std::int64_t _changeTime { 0 };
		bool _poseValid { false };
		graphic::PoseF _poseInPreviousSpace {};

		public:
		ReferenceSpaceChangePendingEvent(
			ReferenceSpaceType referenceSpaceType, std::int64_t changeTime,
			bool poseValid, const graphic::PoseF &poseInPreviousSpace) noexcept
			: _referenceSpaceType(referenceSpaceType)
			, _changeTime(changeTime)
			, _poseValid(poseValid)
			, _poseInPreviousSpace(poseInPreviousSpace)
		{
		}

		ReferenceSpaceType getReferenceSpaceType(void) const noexcept
		{
			return _referenceSpaceType;
		}

		std::int64_t getChangeTime(void) const noexcept
		{
			return _changeTime;
		}

		bool isPoseValid(void) const noexcept
		{
			return _poseValid;
		}

		graphic::PoseF getPoseInPreviousSpace(void) const noexcept
		{
			return _poseInPreviousSpace;
		}
	};

	/** @brief One or more top-level interaction profiles changed. */
	class InteractionProfileChangedEvent final: public Event
	{
		public:
		InteractionProfileChangedEvent(void) = default;
	};

}	 // namespace utility::event
