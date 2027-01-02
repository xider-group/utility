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

namespace utility::event
{

	/** @brief The user asked the window to close (GLFW window close callback).
	 */
	class WindowCloseEvent final: public Event
	{
		public:
		WindowCloseEvent(void) = default;
	};

	/** @brief Window content size changed, in screen coordinates. */
	class WindowSizeEvent final: public Event
	{
		private:
		int _width { 0 };
		int _height { 0 };

		public:
		WindowSizeEvent(int width, int height) noexcept
			: _width(width)
			, _height(height)
		{
		}

		int getWidth(void) const noexcept
		{
			return _width;
		}

		int getHeight(void) const noexcept
		{
			return _height;
		}
	};

	/** @brief Framebuffer size changed, in pixels. */
	class FramebufferSizeEvent final: public Event
	{
		private:
		int _width { 0 };
		int _height { 0 };

		public:
		FramebufferSizeEvent(int width, int height) noexcept
			: _width(width)
			, _height(height)
		{
		}

		int getWidth(void) const noexcept
		{
			return _width;
		}

		int getHeight(void) const noexcept
		{
			return _height;
		}
	};

	/** @brief Window content scale changed. */
	class WindowContentScaleEvent final: public Event
	{
		private:
		float _xScale { 1.0f };
		float _yScale { 1.0f };

		public:
		WindowContentScaleEvent(float xScale, float yScale) noexcept
			: _xScale(xScale)
			, _yScale(yScale)
		{
		}

		float getXScale(void) const noexcept
		{
			return _xScale;
		}

		float getYScale(void) const noexcept
		{
			return _yScale;
		}
	};

	/** @brief Window position on the virtual screen changed. */
	class WindowPosEvent final: public Event
	{
		private:
		int _x { 0 };
		int _y { 0 };

		public:
		WindowPosEvent(int x, int y) noexcept
			: _x(x)
			, _y(y)
		{
		}

		int getX(void) const noexcept
		{
			return _x;
		}

		int getY(void) const noexcept
		{
			return _y;
		}
	};

	/** @brief Window focus changed. */
	class WindowFocusEvent final: public Event
	{
		private:
		bool _focused { false };

		public:
		explicit WindowFocusEvent(bool focused) noexcept
			: _focused(focused)
		{
		}

		bool isFocused(void) const noexcept
		{
			return _focused;
		}
	};

	/** @brief Window iconify state changed. */
	class WindowIconifyEvent final: public Event
	{
		private:
		bool _iconified { false };

		public:
		explicit WindowIconifyEvent(bool iconified) noexcept
			: _iconified(iconified)
		{
		}

		bool isIconified(void) const noexcept
		{
			return _iconified;
		}
	};

	/** @brief Window maximize state changed. */
	class WindowMaximizeEvent final: public Event
	{
		private:
		bool _maximized { false };

		public:
		explicit WindowMaximizeEvent(bool maximized) noexcept
			: _maximized(maximized)
		{
		}

		bool isMaximized(void) const noexcept
		{
			return _maximized;
		}
	};

	/** @brief The OS asked for the window content to be redrawn. */
	class WindowRefreshEvent final: public Event
	{
		public:
		WindowRefreshEvent(void) = default;
	};

}	 // namespace utility::event
