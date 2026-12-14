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

#include "utility/event/keyboard_inset_event.hpp"

namespace utility::event
{

	KeyboardInsetEvent::Factory::~Factory(void) = default;

	std::shared_ptr<Event> KeyboardInsetEvent::Factory::create(void) const
	{
		return std::make_unique<KeyboardInsetEvent>();
	}

	std::shared_ptr<KeyboardInsetEvent>
		KeyboardInsetEvent::Factory::createTyped(void) const
	{
		return std::make_unique<KeyboardInsetEvent>();
	}

	KeyboardInsetEvent::KeyboardInsetEvent(void) = default;

	KeyboardInsetEvent::~KeyboardInsetEvent(void) = default;

	KeyboardInsetEvent &KeyboardInsetEvent::setInset(const float inset) noexcept
	{
		_inset = inset < 0.0f ? 0.0f : inset;
		return *this;
	}

	float KeyboardInsetEvent::getInset(void) const noexcept
	{
		return _inset;
	}

}	 // namespace utility::event
