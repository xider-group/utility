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
#include <string>
#include <utility>

#include "utility/event/event.hpp"

namespace utility::event
{

	enum class ViewConfigurationType : std::int32_t {
		PrimaryMono	  = 1,
		PrimaryStereo = 2,
		Unknown		  = 0,
	};

	/** @brief XR_KHR_visibility_mask: mask for one view changed. */
	class VisibilityMaskChangedEvent final: public Event
	{
		private:
		ViewConfigurationType _viewConfigurationType {
			ViewConfigurationType::Unknown
		};
		std::uint32_t _viewIndex { 0 };

		public:
		VisibilityMaskChangedEvent(ViewConfigurationType viewConfigurationType,
								   std::uint32_t viewIndex) noexcept
			: _viewConfigurationType(viewConfigurationType)
			, _viewIndex(viewIndex)
		{
		}

		ViewConfigurationType getViewConfigurationType(void) const noexcept
		{
			return _viewConfigurationType;
		}

		std::uint32_t getViewIndex(void) const noexcept
		{
			return _viewIndex;
		}
	};

	/** @brief XR_FB_display_refresh_rate: refresh rate changed. */
	class DisplayRefreshRateChangedEvent final: public Event
	{
		private:
		float _fromRefreshRate { 0.0f };
		float _toRefreshRate { 0.0f };

		public:
		DisplayRefreshRateChangedEvent(float fromRefreshRate,
									   float toRefreshRate) noexcept
			: _fromRefreshRate(fromRefreshRate)
			, _toRefreshRate(toRefreshRate)
		{
		}

		float getFromRefreshRate(void) const noexcept
		{
			return _fromRefreshRate;
		}

		float getToRefreshRate(void) const noexcept
		{
			return _toRefreshRate;
		}
	};

	enum class PerfSettingsDomain : std::int32_t {
		Cpu		= 1,
		Gpu		= 2,
		Unknown = 0,
	};

	enum class PerfSettingsSubDomain : std::int32_t {
		Compositing = 1,
		Rendering	= 2,
		Thermal		= 3,
		Unknown		= 0,
	};

	enum class PerfSettingsNotificationLevel : std::int32_t {
		Normal	 = 0,
		Warning	 = 25,
		Impaired = 75,
		Unknown	 = -1,
	};

	/** @brief XR_EXT_performance_settings: runtime throttling notification. */
	class PerfSettingsNotificationEvent final: public Event
	{
		private:
		PerfSettingsDomain _domain { PerfSettingsDomain::Unknown };
		PerfSettingsSubDomain _subDomain { PerfSettingsSubDomain::Unknown };
		PerfSettingsNotificationLevel _fromLevel {
			PerfSettingsNotificationLevel::Unknown
		};
		PerfSettingsNotificationLevel _toLevel {
			PerfSettingsNotificationLevel::Unknown
		};

		public:
		PerfSettingsNotificationEvent(
			PerfSettingsDomain domain, PerfSettingsSubDomain subDomain,
			PerfSettingsNotificationLevel fromLevel,
			PerfSettingsNotificationLevel toLevel) noexcept
			: _domain(domain)
			, _subDomain(subDomain)
			, _fromLevel(fromLevel)
			, _toLevel(toLevel)
		{
		}

		PerfSettingsDomain getDomain(void) const noexcept
		{
			return _domain;
		}

		PerfSettingsSubDomain getSubDomain(void) const noexcept
		{
			return _subDomain;
		}

		PerfSettingsNotificationLevel getFromLevel(void) const noexcept
		{
			return _fromLevel;
		}

		PerfSettingsNotificationLevel getToLevel(void) const noexcept
		{
			return _toLevel;
		}
	};

	/** @brief XR_FB_passthrough: passthrough state flags changed. */
	class PassthroughStateChangedEvent final: public Event
	{
		private:
		std::uint64_t _flags { 0 };

		public:
		explicit PassthroughStateChangedEvent(std::uint64_t flags) noexcept
			: _flags(flags)
		{
		}

		std::uint64_t getFlags(void) const noexcept
		{
			return _flags;
		}
	};

	/** @brief XR_FB_spatial_entity_query: partial query results are readable.
	 */
	class SpaceQueryResultsAvailableEvent final: public Event
	{
		private:
		std::uint64_t _requestId { 0 };

		public:
		explicit SpaceQueryResultsAvailableEvent(
			std::uint64_t requestId) noexcept
			: _requestId(requestId)
		{
		}

		std::uint64_t getRequestId(void) const noexcept
		{
			return _requestId;
		}
	};

	/** @brief XR_FB_spatial_entity_query: asynchronous query completed. */
	class SpaceQueryCompleteEvent final: public Event
	{
		private:
		std::uint64_t _requestId { 0 };
		std::int32_t _result { 0 };

		public:
		SpaceQueryCompleteEvent(std::uint64_t requestId,
								std::int32_t result) noexcept
			: _requestId(requestId)
			, _result(result)
		{
		}

		std::uint64_t getRequestId(void) const noexcept
		{
			return _requestId;
		}

		/** @brief Raw OpenXR XrResult value. */
		std::int32_t getResult(void) const noexcept
		{
			return _result;
		}
	};

	/** @brief XR_FB_spatial_entity_storage: save completed. */
	class SpaceSaveCompleteEvent final: public Event
	{
		private:
		std::uint64_t _requestId { 0 };
		std::int32_t _result { 0 };
		std::uint64_t _space { 0 };
		std::uint64_t _location { 0 };

		public:
		SpaceSaveCompleteEvent(std::uint64_t requestId, std::int32_t result,
							   std::uint64_t space,
							   std::uint64_t location) noexcept
			: _requestId(requestId)
			, _result(result)
			, _space(space)
			, _location(location)
		{
		}

		std::uint64_t getRequestId(void) const noexcept
		{
			return _requestId;
		}

		std::int32_t getResult(void) const noexcept
		{
			return _result;
		}

		std::uint64_t getSpace(void) const noexcept
		{
			return _space;
		}

		std::uint64_t getLocation(void) const noexcept
		{
			return _location;
		}
	};

	/** @brief XR_FB_spatial_entity_storage: erase completed. */
	class SpaceEraseCompleteEvent final: public Event
	{
		private:
		std::uint64_t _requestId { 0 };
		std::int32_t _result { 0 };
		std::uint64_t _space { 0 };
		std::uint64_t _location { 0 };

		public:
		SpaceEraseCompleteEvent(std::uint64_t requestId, std::int32_t result,
								std::uint64_t space,
								std::uint64_t location) noexcept
			: _requestId(requestId)
			, _result(result)
			, _space(space)
			, _location(location)
		{
		}

		std::uint64_t getRequestId(void) const noexcept
		{
			return _requestId;
		}

		std::int32_t getResult(void) const noexcept
		{
			return _result;
		}

		std::uint64_t getSpace(void) const noexcept
		{
			return _space;
		}

		std::uint64_t getLocation(void) const noexcept
		{
			return _location;
		}
	};

	/** @brief XR_EXT_user_presence: the user put the headset on or took it off.
	 */
	class UserPresenceChangedEvent final: public Event
	{
		private:
		bool _userPresent { false };

		public:
		explicit UserPresenceChangedEvent(bool userPresent) noexcept
			: _userPresent(userPresent)
		{
		}

		bool isUserPresent(void) const noexcept
		{
			return _userPresent;
		}
	};

	/** @brief XR_META_virtual_keyboard: committed text. */
	class VirtualKeyboardCommitTextEvent final: public Event
	{
		private:
		std::string _text;

		public:
		explicit VirtualKeyboardCommitTextEvent(std::string text)
			: _text(std::move(text))
		{
		}

		const std::string &getText(void) const noexcept
		{
			return _text;
		}
	};

	/** @brief XR_META_virtual_keyboard: backspace key. */
	class VirtualKeyboardBackspaceEvent final: public Event
	{
		public:
		VirtualKeyboardBackspaceEvent(void) = default;
	};

	/** @brief XR_META_virtual_keyboard: enter key. */
	class VirtualKeyboardEnterEvent final: public Event
	{
		public:
		VirtualKeyboardEnterEvent(void) = default;
	};

	/** @brief XR_META_virtual_keyboard: keyboard became visible. */
	class VirtualKeyboardShownEvent final: public Event
	{
		public:
		VirtualKeyboardShownEvent(void) = default;
	};

	/** @brief XR_META_virtual_keyboard: keyboard became hidden. */
	class VirtualKeyboardHiddenEvent final: public Event
	{
		public:
		VirtualKeyboardHiddenEvent(void) = default;
	};

	enum class BoundaryVisibility : std::int32_t {
		NotSuppressed = 1,
		Suppressed	  = 2,
		Unknown		  = 0,
	};

	/** @brief XR_META_boundary_visibility: boundary visibility changed. */
	class BoundaryVisibilityChangedEvent final: public Event
	{
		private:
		BoundaryVisibility _boundaryVisibility { BoundaryVisibility::Unknown };

		public:
		explicit BoundaryVisibilityChangedEvent(
			BoundaryVisibility boundaryVisibility) noexcept
			: _boundaryVisibility(boundaryVisibility)
		{
		}

		BoundaryVisibility getBoundaryVisibility(void) const noexcept
		{
			return _boundaryVisibility;
		}
	};

	/** @brief XR_META_passthrough_layer_resumed: layer resumed by the runtime.
	 */
	class PassthroughLayerResumedEvent final: public Event
	{
		private:
		std::uint64_t _layer { 0 };

		public:
		explicit PassthroughLayerResumedEvent(std::uint64_t layer) noexcept
			: _layer(layer)
		{
		}

		std::uint64_t getLayer(void) const noexcept
		{
			return _layer;
		}
	};

}	 // namespace utility::event
