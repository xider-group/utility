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

#include "utility/event/key_event.hpp"

namespace utility::event
{

	KeyEvent::KeyEvent(void) = default;

	KeyEvent::~KeyEvent(void) = default;

	KeyEvent::ScanCode KeyEvent::getScancode(void) const noexcept
	{
		return _scancode;
	}

	KeyEvent &KeyEvent::setScancode(const ScanCode scancode) noexcept
	{
		_scancode = scancode;
		return *this;
	}

	KeyEvent &KeyEvent::setKeycode(const KeyCode keycode) noexcept
	{
		_keycode = keycode;
		return *this;
	}

	KeyEvent::KeyCode KeyEvent::getKeycode(void) const noexcept
	{
		return _keycode;
	}

	KeyEvent &KeyEvent::setModifiers(const KeyModifiers modifiers) noexcept
	{
		_modifiers = std::bitset<sizeof(KeyModifiers) * 8>(
			static_cast<std::size_t>(modifiers));
		return *this;
	}

	bool KeyEvent::isModifierSet(const KeyModifiers modifier) const noexcept
	{
		const auto mask = static_cast<std::size_t>(modifier);
		if (mask == 0) {
			return _modifiers.none();
		}
		return (_modifiers.to_ulong() & mask) != 0;
	}

	KeyEvent &KeyEvent::setIsDownEvent(const bool isDown) noexcept
	{
		_action = isDown ? Action::Press : Action::Release;
		return *this;
	}

	bool KeyEvent::getIsDownEvent(void) const noexcept
	{
		return _action != Action::Release;
	}

	KeyEvent &KeyEvent::setIsRepeatEvent(const bool isRepeat) noexcept
	{
		if (isRepeat) {
			_action = Action::Repeat;
		} else if (_action == Action::Repeat) {
			_action = Action::Press;
		}
		return *this;
	}

	bool KeyEvent::getIsRepeatEvent(void) const noexcept
	{
		return _action == Action::Repeat;
	}

	KeyEvent &KeyEvent::setAction(const Action action) noexcept
	{
		_action = action;
		return *this;
	}

	KeyEvent::Action KeyEvent::getAction(void) const noexcept
	{
		return _action;
	}

}	 // namespace utility::event