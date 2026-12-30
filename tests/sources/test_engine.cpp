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

#include "test_engine.hpp"

#include <memory>
#include <optional>

#include "utility/engine.hpp"
#include "utility/event/text_input_request.hpp"
#include "utility/graphic/scissor.hpp"
#include "utility/math/vector.hpp"
#include "utility/testing/recording_engine.hpp"

namespace tests::utility
{
	namespace
	{
		/**
		 * @brief Exposes the protected base error setter for direct tests.
		 */
		class ExposedEngine: public ::utility::testing::RecordingEngine
		{
			public:
			using ::utility::Engine::setLastError;
			using ::utility::testing::RecordingEngine::RecordingEngine;
		};

		/**
		 * @brief Engine overriding getScissor() to check virtual dispatch.
		 */
		class ScissorOverrideEngine: public ::utility::testing::RecordingEngine
		{
			private:
			::utility::graphic::ScissorRect _overrideRect { 9.0f, 8.0f, 7.0f,
															6.0f };

			public:
			std::optional<::utility::graphic::ScissorRect>
				getScissor(void) const override
			{
				return _overrideRect;
			}
		};
	}	 // namespace

	TEST_F(TestEngine, VersionConstantsMatchContract)
	{
		EXPECT_EQ(::utility::Engine::kEngineInterfaceMajor, 1u);
		EXPECT_EQ(::utility::Engine::kEngineInterfaceMinor, 0u);
		EXPECT_EQ(::utility::Engine::kEngineInterfaceVersion, 0x00010000u);
		EXPECT_EQ(::utility::Engine::kEngineInterfaceVersion,
				  (::utility::Engine::kEngineInterfaceMajor << 16)
					  | ::utility::Engine::kEngineInterfaceMinor);
	}

	TEST_F(TestEngine, EngineErrorValuesAndFatalClassification)
	{
		EXPECT_EQ(
			static_cast<std::uint32_t>(::utility::EngineError::RuntimeError),
			1u);
		EXPECT_EQ(
			static_cast<std::uint32_t>(::utility::EngineError::DeviceLost), 2u);
		EXPECT_EQ(
			static_cast<std::uint32_t>(::utility::EngineError::RuntimeLost),
			3u);
		EXPECT_EQ(
			static_cast<std::uint32_t>(::utility::EngineError::OutOfMemory),
			4u);
		EXPECT_TRUE(::utility::isFatal(::utility::EngineError::RuntimeError));
		EXPECT_TRUE(::utility::isFatal(::utility::EngineError::DeviceLost));
		EXPECT_TRUE(::utility::isFatal(::utility::EngineError::RuntimeLost));
		EXPECT_TRUE(::utility::isFatal(::utility::EngineError::OutOfMemory));
	}

	TEST_F(TestEngine, DefaultDeltaTimeIsZero)
	{
		::utility::testing::RecordingEngine engine;

		EXPECT_FLOAT_EQ(engine.getDeltaTime(), 0.0f);
	}

	TEST_F(TestEngine, DefaultViewportSizeDerivesFromView)
	{
		::utility::testing::RecordingEngine engine;

		const ::utility::math::Vector2F initial { 0.0f, 0.0f };
		EXPECT_EQ(engine.getViewportSize(), initial);

		::utility::graphic::ViewF view = engine.getView();
		view.setViewportSize({ 800.0f, 600.0f });
		engine.setTestView(view);

		const ::utility::math::Vector2F resized { 800.0f, 600.0f };
		EXPECT_EQ(engine.getViewportSize(), resized);
		EXPECT_EQ(engine.getViewportSize(), engine.getView().getViewportSize());
	}

	TEST_F(TestEngine, ScissorDefaultsToNullopt)
	{
		::utility::testing::RecordingEngine engine;

		EXPECT_FALSE(engine.getScissor().has_value());
	}

	TEST_F(TestEngine, SetScissorStoresRectangle)
	{
		::utility::testing::RecordingEngine engine;

		const ::utility::graphic::ScissorRect rect { 1.0f, 2.0f, 30.0f, 40.0f };
		engine.setScissor(rect);

		ASSERT_TRUE(engine.getScissor().has_value());
		EXPECT_EQ(engine.getScissor().value(), rect);
	}

	TEST_F(TestEngine, ClearScissorRemovesRectangle)
	{
		::utility::testing::RecordingEngine engine;

		engine.setScissor(
			::utility::graphic::ScissorRect { 1.0f, 2.0f, 3.0f, 4.0f });
		engine.clearScissor();

		EXPECT_FALSE(engine.getScissor().has_value());
	}

	TEST_F(TestEngine, GetScissorIsVirtualAndDispatchesToOverride)
	{
		ScissorOverrideEngine engine;
		::utility::Engine &base = engine;

		const auto scissor = base.getScissor();
		ASSERT_TRUE(scissor.has_value());
		const ::utility::graphic::ScissorRect expected { 9.0f, 8.0f, 7.0f,
														 6.0f };
		EXPECT_EQ(scissor.value(), expected);
	}

	TEST_F(TestEngine, ScissorRectEquality)
	{
		const ::utility::graphic::ScissorRect first { 1.0f, 2.0f, 3.0f, 4.0f };
		const ::utility::graphic::ScissorRect same { 1.0f, 2.0f, 3.0f, 4.0f };
		const ::utility::graphic::ScissorRect other { 1.0f, 2.0f, 3.0f, 5.0f };

		EXPECT_EQ(first, same);
		EXPECT_NE(first, other);
	}

	TEST_F(TestEngine, DefaultLastErrorIsNullopt)
	{
		::utility::testing::RecordingEngine engine;

		EXPECT_FALSE(engine.getLastError().has_value());
	}

	TEST_F(TestEngine, SetLastErrorIsFirstErrorWinsAndSticky)
	{
		ExposedEngine engine;

		EXPECT_FALSE(engine.getLastError().has_value());
		engine.setLastError(::utility::EngineError::DeviceLost);
		ASSERT_TRUE(engine.getLastError().has_value());
		EXPECT_EQ(engine.getLastError().value(),
				  ::utility::EngineError::DeviceLost);

		engine.setLastError(::utility::EngineError::OutOfMemory);
		ASSERT_TRUE(engine.getLastError().has_value());
		EXPECT_EQ(engine.getLastError().value(),
				  ::utility::EngineError::DeviceLost);

		EXPECT_NO_THROW(engine.pollEvents());
		EXPECT_NO_THROW(engine.clear());
		EXPECT_NO_THROW(engine.update());
		EXPECT_NO_THROW(engine.present());
		ASSERT_TRUE(engine.getLastError().has_value());
		EXPECT_EQ(engine.getLastError().value(),
				  ::utility::EngineError::DeviceLost);
	}

	TEST_F(TestEngine, TextInputIsUnavailableByDefault)
	{
		::utility::testing::RecordingEngine engine;

		EXPECT_FALSE(engine.isTextInputAvailable());
	}

	TEST_F(TestEngine, DefaultTextInputRequestsAreNoOps)
	{
		::utility::testing::RecordingEngine engine;

		EXPECT_NO_THROW(engine.requestTextInput(
			::utility::event::TextInputRequest { "hello", 5, 0 }));
		EXPECT_NO_THROW(engine.cancelTextInput());
		EXPECT_FALSE(engine.isTextInputAvailable());
		EXPECT_FALSE(engine.hasActiveTextInputRequest());
	}

	TEST_F(TestEngine, DefaultKeyboardInsetIsZero)
	{
		::utility::testing::RecordingEngine engine;

		EXPECT_FLOAT_EQ(engine.getKeyboardInset(), 0.0f);
	}

}	 // namespace tests::utility
