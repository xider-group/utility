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

#include <array>
#include <cstdint>
#include <string>
#include <utility>
#include <vector>

#include "utility/event/event.hpp"

namespace utility::event
{

	/** @brief A joystick was connected or disconnected (GLFW joystick
	 * callback). */
	class JoystickConfigurationEvent final: public Event
	{
		private:
		int _joystickId { -1 };
		bool _connected { false };
		std::string _name;
		std::string _guid;
		bool _gamepad { false };

		public:
		JoystickConfigurationEvent(int joystickId, bool connected,
								   std::string name = {}, std::string guid = {},
								   bool gamepad = false)
			: _joystickId(joystickId)
			, _connected(connected)
			, _name(std::move(name))
			, _guid(std::move(guid))
			, _gamepad(gamepad)
		{
		}

		int getJoystickId(void) const noexcept
		{
			return _joystickId;
		}

		bool isConnected(void) const noexcept
		{
			return _connected;
		}

		const std::string &getName(void) const noexcept
		{
			return _name;
		}

		const std::string &getGuid(void) const noexcept
		{
			return _guid;
		}

		bool isGamepad(void) const noexcept
		{
			return _gamepad;
		}
	};

	/** @brief Raw joystick state changed (sampled: GLFW has no axis callback).
	 */
	class JoystickStateEvent final: public Event
	{
		private:
		int _joystickId { -1 };
		std::vector<float> _axes;
		std::vector<std::uint8_t> _buttons;
		std::vector<std::uint8_t> _hats;

		public:
		JoystickStateEvent(int joystickId, std::vector<float> axes,
						   std::vector<std::uint8_t> buttons,
						   std::vector<std::uint8_t> hats)
			: _joystickId(joystickId)
			, _axes(std::move(axes))
			, _buttons(std::move(buttons))
			, _hats(std::move(hats))
		{
		}

		int getJoystickId(void) const noexcept
		{
			return _joystickId;
		}

		const std::vector<float> &getAxes(void) const noexcept
		{
			return _axes;
		}

		const std::vector<std::uint8_t> &getButtons(void) const noexcept
		{
			return _buttons;
		}

		const std::vector<std::uint8_t> &getHats(void) const noexcept
		{
			return _hats;
		}
	};

	/** @brief Mapped gamepad state changed (sampled). */
	class GamepadStateEvent final: public Event
	{
		public:
		static constexpr std::size_t ButtonCount = 15;
		static constexpr std::size_t AxisCount	 = 6;

		private:
		int _joystickId { -1 };
		std::array<std::uint8_t, ButtonCount> _buttons {};
		std::array<float, AxisCount> _axes {};

		public:
		GamepadStateEvent(int joystickId,
						  const std::array<std::uint8_t, ButtonCount> &buttons,
						  const std::array<float, AxisCount> &axes) noexcept
			: _joystickId(joystickId)
			, _buttons(buttons)
			, _axes(axes)
		{
		}

		int getJoystickId(void) const noexcept
		{
			return _joystickId;
		}

		const std::array<std::uint8_t, ButtonCount> &
			getButtons(void) const noexcept
		{
			return _buttons;
		}

		const std::array<float, AxisCount> &getAxes(void) const noexcept
		{
			return _axes;
		}
	};

	/** @brief A monitor was connected or disconnected. */
	class MonitorEvent final: public Event
	{
		private:
		std::uint32_t _monitorId { 0 };
		bool _connected { false };
		std::string _name;

		public:
		MonitorEvent(std::uint32_t monitorId, bool connected,
					 std::string name = {})
			: _monitorId(monitorId)
			, _connected(connected)
			, _name(std::move(name))
		{
		}

		std::uint32_t getMonitorId(void) const noexcept
		{
			return _monitorId;
		}

		bool isConnected(void) const noexcept
		{
			return _connected;
		}

		const std::string &getName(void) const noexcept
		{
			return _name;
		}
	};

}	 // namespace utility::event
