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

#include <gtest/gtest.h>

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <limits>
#include <memory>
#include <numbers>
#include <optional>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

#include <utility/engine.hpp>
#include <utility/event/cursor_enter_event.hpp>
#include <utility/event/event.hpp>
#include <utility/event/keyboard_event.hpp>
#include <utility/event/keyboard_inset_event.hpp>
#include <utility/event/mouse_button_event.hpp>
#include <utility/event/mouse_motion_event.hpp>
#include <utility/event/mouse_wheel_event.hpp>
#include <utility/event/pointer_event.hpp>
#include <utility/event/quit_event.hpp>
#include <utility/event/text_editing_event.hpp>
#include <utility/event/text_input_event.hpp>
#include <utility/event/text_input_request.hpp>
#include <utility/graphic/color.hpp>
#include <utility/graphic/mesh.hpp>
#include <utility/graphic/pose.hpp>
#include <utility/graphic/renderable.hpp>
#include <utility/graphic/scissor.hpp>
#include <utility/graphic/size.hpp>
#include <utility/graphic/text/text.hpp>
#include <utility/graphic/view.hpp>
#include <utility/graphic/vertex.hpp>
#include <utility/math/rect.hpp>
#include <utility/math/vector.hpp>
#include <utility/ressource_provider.hpp>
#include <utility/system_io/default_system_io.hpp>
#include <utility/testing/recording_engine.hpp>
#include <utility/testing/test_renderable.hpp>

namespace utility::testing
{

	/**
	 * @brief Reusable GoogleTest conformance checks for utility::Engine
	 * (contract v3).
	 *
	 * The static `check*` methods take an engine by reference and perform the
	 * assertions for one rule group on a fresh instance. Most checks only use
	 * `utility::Engine &` and therefore work for any implementation; checks
	 * suffixed `checkRecording*` take a `RecordingEngine &` and use its test
	 * hooks to cover error/event/failure injection, the reference-double
	 * rules of contract §14.1 and camera-control routing.
	 *
	 * Use `UTILITY_INSTANTIATE_ENGINE_CONTRACT` and
	 * `UTILITY_INSTANTIATE_RECORDING_ENGINE_CONTRACT` to generate GoogleTest
	 * cases for a factory, or call the check methods directly.
	 */
	class EngineContract
	{
		public:
		using EngineFactory =
			std::function<std::unique_ptr<utility::Engine>(void)>;

		/**
		 * @brief Check interface version constants and the public error enum.
		 * @param engine Fresh engine.
		 */
		static void checkInterfaceVersion(utility::Engine &engine)
		{
			static_assert(InheritFromEngine<RecordingEngine>);
			static_assert(std::is_base_of_v<utility::Engine, RecordingEngine>);
			static_assert(std::is_same_v<utility::Engine::ViewportSize,
										 utility::math::Vector2F>);

			EXPECT_EQ(utility::Engine::kEngineInterfaceMajor, 1u);
			EXPECT_EQ(utility::Engine::kEngineInterfaceMinor, 0u);
			EXPECT_EQ(utility::Engine::kEngineInterfaceVersion, 0x00010000u);
			EXPECT_EQ(utility::Engine::kEngineInterfaceVersion,
					  (utility::Engine::kEngineInterfaceMajor << 16)
						  | utility::Engine::kEngineInterfaceMinor);

			EXPECT_EQ(
				static_cast<std::uint32_t>(utility::EngineError::RuntimeError),
				1u);
			EXPECT_EQ(
				static_cast<std::uint32_t>(utility::EngineError::DeviceLost),
				2u);
			EXPECT_EQ(
				static_cast<std::uint32_t>(utility::EngineError::RuntimeLost),
				3u);
			EXPECT_EQ(
				static_cast<std::uint32_t>(utility::EngineError::OutOfMemory),
				4u);
			EXPECT_TRUE(utility::isFatal(utility::EngineError::RuntimeError));
			EXPECT_TRUE(utility::isFatal(utility::EngineError::DeviceLost));
			EXPECT_TRUE(utility::isFatal(utility::EngineError::RuntimeLost));
			EXPECT_TRUE(utility::isFatal(utility::EngineError::OutOfMemory));
			EXPECT_FALSE(engine.getLastError().has_value());
		}

		/**
		 * @brief Check base-owned state defaults and base accessors (§2.2).
		 * @param engine Fresh engine.
		 */
		static void checkBaseState(utility::Engine &engine)
		{
			EXPECT_TRUE(engine.shouldCaptureViewportInput());
			engine.setShouldCaptureViewportInput(false);
			EXPECT_FALSE(engine.shouldCaptureViewportInput());
			engine.setShouldCaptureViewportInput(true);
			EXPECT_TRUE(engine.shouldCaptureViewportInput());

			EXPECT_FALSE(engine.getScissor().has_value());
			EXPECT_FALSE(engine.getLastError().has_value());
			EXPECT_FLOAT_EQ(engine.getKeyboardInset(), 0.0f);
			EXPECT_TRUE(std::isfinite(engine.getDeltaTime()));
			EXPECT_GE(engine.getDeltaTime(), 0.0f);

			EXPECT_NO_THROW(engine.setEventCallback(
				[](std::shared_ptr<utility::event::Event> &) {
				}));
			EXPECT_NO_THROW(
				engine.setEventCallback(utility::Engine::Handler {}));
			EXPECT_NO_THROW(engine.setEventCallback(
				[](std::shared_ptr<utility::event::Event> &) {
				}));
		}

		/**
		 * @brief Check scissor state round-trip and storage rules (S1, S2).
		 * @param engine Fresh engine.
		 */
		static void checkScissorState(utility::Engine &engine)
		{
			EXPECT_FALSE(engine.getScissor().has_value());

			const utility::graphic::ScissorRect first { 10.0f, 20.0f, 300.0f,
														400.0f };
			engine.setScissor(first);
			ASSERT_TRUE(engine.getScissor().has_value());
			EXPECT_EQ(engine.getScissor().value(), first);

			const utility::graphic::ScissorRect second { 11.5f, 22.5f, 33.5f,
														 44.5f };
			engine.setScissor(second);
			ASSERT_TRUE(engine.getScissor().has_value());
			EXPECT_EQ(engine.getScissor().value(), second);

			const utility::graphic::ScissorRect negative { -5.0f, -6.0f, -7.0f,
														   -8.0f };
			engine.setScissor(negative);
			ASSERT_TRUE(engine.getScissor().has_value());
			EXPECT_EQ(engine.getScissor().value(), negative);

			const utility::graphic::ScissorRect zero { 0.0f, 0.0f, 0.0f, 0.0f };
			engine.setScissor(zero);
			ASSERT_TRUE(engine.getScissor().has_value());
			EXPECT_EQ(engine.getScissor().value(), zero);

			const float nan = std::numeric_limits<float>::quiet_NaN();
			const utility::graphic::ScissorRect nonFinite {
				nan, 1.0f, std::numeric_limits<float>::infinity(), 2.0f
			};
			engine.setScissor(nonFinite);
			ASSERT_TRUE(engine.getScissor().has_value());
			EXPECT_TRUE(std::isnan(engine.getScissor()->x));
			EXPECT_TRUE(std::isinf(engine.getScissor()->width));

			engine.clearScissor();
			EXPECT_FALSE(engine.getScissor().has_value());
			EXPECT_NO_THROW(engine.clearScissor());
			EXPECT_FALSE(engine.getScissor().has_value());

			engine.setScissor(first);
			EXPECT_TRUE(engine.getScissor().has_value());
			engine.setScissor(second);
			ASSERT_TRUE(engine.getScissor().has_value());
			EXPECT_EQ(engine.getScissor().value(), second);
		}

		/**
		 * @brief Check the contract fallback view and viewport size query
		 * (Q1, Q2).
		 * @param engine Fresh engine.
		 */
		static void checkQueriesFallback(utility::Engine &engine)
		{
			utility::graphic::ViewF view;
			EXPECT_NO_THROW(view = engine.getView());
			EXPECT_NO_THROW(view = engine.getView());

			const auto position = view.getPose().getPosition();
			EXPECT_FLOAT_EQ(position.x, 0.0f);
			EXPECT_FLOAT_EQ(position.y, 0.0f);
			EXPECT_FLOAT_EQ(position.z, 0.0f);

			const auto orientation = view.getPose().getOrientation();
			EXPECT_FLOAT_EQ(orientation.x, 0.0f);
			EXPECT_FLOAT_EQ(orientation.y, 0.0f);
			EXPECT_FLOAT_EQ(orientation.z, 0.0f);
			EXPECT_FLOAT_EQ(orientation.w, 1.0f);

			const auto fov	 = view.getFieldOfView();
			const float half = std::numbers::pi_v<float> / 6.0f;
			EXPECT_NEAR(fov.getUp(), half, 1e-5f);
			EXPECT_NEAR(fov.getDown(), -half, 1e-5f);
			EXPECT_NEAR(fov.getLeft(), -half, 1e-5f);
			EXPECT_NEAR(fov.getRight(), half, 1e-5f);
			EXPECT_NEAR(view.getNearPlane(), 1.0f, 1e-6f);
			EXPECT_NEAR(view.getFarPlane(), 1000.0f, 1e-6f);
			EXPECT_FLOAT_EQ(view.getViewportSize().x, 0.0f);
			EXPECT_FLOAT_EQ(view.getViewportSize().y, 0.0f);
			EXPECT_NO_THROW((void)view.getProjectionMatrix());

			utility::Engine::ViewportSize viewportSize;
			EXPECT_NO_THROW(viewportSize = engine.getViewportSize());
			EXPECT_TRUE(std::isfinite(viewportSize.x));
			EXPECT_TRUE(std::isfinite(viewportSize.y));
			EXPECT_GE(viewportSize.x, 0.0f);
			EXPECT_GE(viewportSize.y, 0.0f);
		}

		/**
		 * @brief Check measureText for empty and fontless text (Q3).
		 * @param engine Fresh engine.
		 */
		static void checkMeasureText(utility::Engine &engine)
		{
			utility::DefaultSystemIO systemIO;
			auto provider =
				std::make_shared<utility::RessourceProvider>(systemIO);

			utility::graphic::Text emptyText(
				provider, utility::graphic::PoseF {},
				utility::graphic::Color32Bit {}, "", 12, "missing-font.ttf");
			utility::graphic::Text fontlessText(
				provider, utility::graphic::PoseF {},
				utility::graphic::Color32Bit {}, "fontless", 12,
				"missing-font.ttf");

			utility::graphic::SizeF size;
			EXPECT_NO_THROW(size = engine.measureText(emptyText));
			EXPECT_FLOAT_EQ(size.getWidth(), 0.0f);
			EXPECT_FLOAT_EQ(size.getHeight(), 0.0f);
			EXPECT_TRUE(std::isfinite(size.getWidth()));
			EXPECT_TRUE(std::isfinite(size.getHeight()));
			EXPECT_GE(size.getWidth(), 0.0f);
			EXPECT_GE(size.getHeight(), 0.0f);

			EXPECT_NO_THROW(size = engine.measureText(fontlessText));
			EXPECT_FLOAT_EQ(size.getWidth(), 0.0f);
			EXPECT_FLOAT_EQ(size.getHeight(), 0.0f);
			EXPECT_TRUE(std::isfinite(size.getWidth()));
			EXPECT_TRUE(std::isfinite(size.getHeight()));
			EXPECT_GE(size.getWidth(), 0.0f);
			EXPECT_GE(size.getHeight(), 0.0f);

			const utility::Engine &constEngine = engine;
			EXPECT_NO_THROW(size = constEngine.measureText(emptyText));
			EXPECT_FLOAT_EQ(size.getWidth(), 0.0f);
			EXPECT_FLOAT_EQ(size.getHeight(), 0.0f);
		}

		/**
		 * @brief Check presentability latch and single-frame scissor lifetime
		 * through the public API (F2, S4, X6/F7).
		 * @param engine Fresh engine.
		 */
		static void checkFrameLatch(utility::Engine &engine)
		{
			const utility::graphic::ScissorRect rect { 1.0f, 2.0f, 3.0f, 4.0f };

			engine.setScissor(rect);
			EXPECT_NO_THROW(engine.present());
			ASSERT_TRUE(engine.getScissor().has_value());
			EXPECT_EQ(engine.getScissor().value(), rect);

			EXPECT_NO_THROW(engine.update());
			EXPECT_NO_THROW(engine.present());
			EXPECT_FALSE(engine.getScissor().has_value());

			engine.setScissor(rect);
			EXPECT_NO_THROW(engine.present());
			ASSERT_TRUE(engine.getScissor().has_value());
			EXPECT_EQ(engine.getScissor().value(), rect);

			EXPECT_NO_THROW(engine.clear());
			EXPECT_NO_THROW(engine.present());
			ASSERT_TRUE(engine.getScissor().has_value());
			EXPECT_EQ(engine.getScissor().value(), rect);

			EXPECT_NO_THROW(engine.update());
			EXPECT_NO_THROW(engine.present());
			EXPECT_FALSE(engine.getScissor().has_value());
		}

		/**
		 * @brief Check object rules observable through the public API (O1-O8).
		 * @param engine Fresh engine.
		 */
		static void checkObjectsGeneric(utility::Engine &engine)
		{
			EXPECT_EQ(engine.createObject(nullptr), 0u);

			auto emptyMeshes = std::make_shared<TestRenderable>(
				std::vector<std::shared_ptr<utility::graphic::Mesh>> {},
				"default");
			EXPECT_EQ(engine.createObject(emptyMeshes), 0u);

			auto nullMesh = std::make_shared<TestRenderable>(
				std::vector<std::shared_ptr<utility::graphic::Mesh>> {
					nullptr },
				"default");
			EXPECT_EQ(engine.createObject(nullMesh), 0u);

			auto zeroVertexMesh = std::make_shared<TestRenderable>(
				std::vector<std::shared_ptr<utility::graphic::Mesh>> {
					TestRenderable::makeMesh(0) },
				"default");
			EXPECT_EQ(engine.createObject(zeroVertexMesh), 0u);

			auto first			 = TestRenderable::makeValid("default");
			const size_t firstId = engine.createObject(first);
			ASSERT_NE(firstId, 0u);

			auto second			  = TestRenderable::makeValid("default");
			const size_t secondId = engine.createObject(second);
			ASSERT_NE(secondId, 0u);
			EXPECT_NE(secondId, firstId);

			const size_t removedId =
				engine.createObject(TestRenderable::makeValid("default"));
			ASSERT_NE(removedId, 0u);
			EXPECT_NE(removedId, firstId);
			EXPECT_NE(removedId, secondId);
			EXPECT_TRUE(engine.removeObject(nullptr, removedId));
			EXPECT_FALSE(engine.removeObject(second, removedId));

			const size_t reusedId =
				engine.createObject(TestRenderable::makeValid("default"));
			ASSERT_NE(reusedId, 0u);
			EXPECT_NE(reusedId, firstId);
			EXPECT_NE(reusedId, secondId);
			EXPECT_NE(reusedId, removedId);

			// removeObject ignores its renderable argument.
			EXPECT_TRUE(engine.removeObject(nullptr, secondId));
			EXPECT_FALSE(engine.removeObject(first, secondId));
			EXPECT_FALSE(engine.removeObject(nullptr, 0u));
			EXPECT_FALSE(engine.removeObject(
				nullptr, std::numeric_limits<size_t>::max()));

			// O4: failed update kills a live id; retry needs a fresh id.
			const size_t updatedId =
				engine.createObject(TestRenderable::makeValid("default"));
			ASSERT_NE(updatedId, 0u);
			EXPECT_TRUE(engine.updateObject(
				TestRenderable::makeValid("default"), updatedId));
			EXPECT_FALSE(engine.updateObject(nullptr, updatedId));
			EXPECT_FALSE(engine.removeObject(nullptr, updatedId));

			const size_t afterFailedUpdate =
				engine.createObject(TestRenderable::makeValid("default"));
			ASSERT_NE(afterFailedUpdate, 0u);
			EXPECT_NE(afterFailedUpdate, updatedId);

			// Unknown/dead ids make updateObject return false with no effect.
			EXPECT_FALSE(engine.updateObject(
				TestRenderable::makeValid("default"), updatedId));
			EXPECT_FALSE(
				engine.updateObject(TestRenderable::makeValid("default"), 0u));
			EXPECT_TRUE(engine.removeObject(nullptr, afterFailedUpdate));

			// Empty/unknown material names: either rejected or resolved; never
			// a crash or silent invalid id.
			const size_t emptyMaterialId =
				engine.createObject(TestRenderable::makeValid(""));
			if (emptyMaterialId != 0u) {
				EXPECT_TRUE(engine.removeObject(nullptr, emptyMaterialId));
			}
			const size_t unknownMaterialId = engine.createObject(
				TestRenderable::makeValid("unknown_material"));
			if (unknownMaterialId != 0u) {
				EXPECT_TRUE(engine.removeObject(nullptr, unknownMaterialId));
			}

			// Copy and snapshot semantics (O7, O8): drop/mutate the consumer's
			// renderable and keep using the engine.
			auto mesh		= TestRenderable::makeMesh(1);
			auto renderable = std::make_shared<TestRenderable>(
				std::vector<std::shared_ptr<utility::graphic::Mesh>> { mesh },
				"default");
			const size_t copiedId = engine.createObject(renderable);
			ASSERT_NE(copiedId, 0u);
			EXPECT_TRUE(engine.updateObject(renderable, copiedId));
			mesh->addVertex(utility::graphic::VertexF {});
			EXPECT_TRUE(engine.updateObject(renderable, copiedId));
			renderable.reset();
			mesh.reset();
			EXPECT_NO_THROW(engine.update());
			EXPECT_NO_THROW(engine.present());
			EXPECT_TRUE(engine.removeObject(nullptr, copiedId));
		}

		/**
		 * @brief Check text-input defaults and safe no-throw calls (T1-T8).
		 * @param engine Fresh engine.
		 */
		static void checkTextInputDefaults(utility::Engine &engine)
		{
			const bool available = engine.isTextInputAvailable();
			EXPECT_EQ(engine.isTextInputAvailable(), available);

			utility::event::TextInputRequest request(
				"hello", 5, 0,
				utility::event::TextInputRequest::InputType::Text);
			request.setCaretRect({ 10.0f, 20.0f, 2.0f, 24.0f });
			EXPECT_NO_THROW(engine.requestTextInput(request));
			EXPECT_NO_THROW(engine.requestTextInput(request));
			EXPECT_NO_THROW(engine.cancelTextInput());
			EXPECT_NO_THROW(engine.cancelTextInput());
			EXPECT_EQ(engine.isTextInputAvailable(), available);
			EXPECT_FALSE(engine.getLastError().has_value());
		}

		/**
		 * @brief Check the additive caret/keyboard-inset extension defaults
		 * (T8, utility#164).
		 * @param engine Fresh engine.
		 */
		static void checkTextInputExtension(utility::Engine &engine)
		{
			utility::event::TextInputRequest request;
			const utility::math::RectF unknownCaret {};
			EXPECT_EQ(request.getCaretRect(), unknownCaret);
			const utility::math::RectF caret { 12.0f, 34.0f, 2.0f, 20.0f };
			request.setCaretRect(caret);
			EXPECT_EQ(request.getCaretRect(), caret);

			utility::event::KeyboardInsetEvent inset;
			EXPECT_FLOAT_EQ(inset.getInset(), 0.0f);
			inset.setInset(120.0f);
			EXPECT_FLOAT_EQ(inset.getInset(), 120.0f);
			inset.setInset(-10.0f);
			EXPECT_FLOAT_EQ(inset.getInset(), 0.0f);

			utility::event::KeyboardInsetEvent::Factory factory;
			auto base = factory.create();
			ASSERT_NE(base, nullptr);
			EXPECT_NE(
				std::dynamic_pointer_cast<utility::event::KeyboardInsetEvent>(
					base),
				nullptr);
			auto typed = factory.createTyped();
			ASSERT_NE(typed, nullptr);
			EXPECT_FLOAT_EQ(typed->getInset(), 0.0f);

			EXPECT_FLOAT_EQ(engine.getKeyboardInset(), 0.0f);
		}

		/**
		 * @brief Check first-error-wins and sticky getLastError() (X2).
		 * @param engine Fresh recording engine.
		 */
		static void checkRecordingErrorSticky(RecordingEngine &engine)
		{
			EXPECT_FALSE(engine.getLastError().has_value());
			engine.injectFatalError(utility::EngineError::DeviceLost);
			ASSERT_TRUE(engine.getLastError().has_value());
			EXPECT_EQ(engine.getLastError().value(),
					  utility::EngineError::DeviceLost);

			engine.injectFatalError(utility::EngineError::OutOfMemory);
			ASSERT_TRUE(engine.getLastError().has_value());
			EXPECT_EQ(engine.getLastError().value(),
					  utility::EngineError::DeviceLost);

			EXPECT_NO_THROW(engine.pollEvents());
			EXPECT_NO_THROW(engine.clear());
			EXPECT_NO_THROW(engine.update());
			EXPECT_NO_THROW(engine.present());
			EXPECT_EQ(engine.getLastError().value(),
					  utility::EngineError::DeviceLost);
		}

		/**
		 * @brief Check errors and failure semantics (X1-X7, Y1).
		 * @param engine Fresh recording engine.
		 */
		static void checkRecordingErrors(RecordingEngine &engine)
		{
			// X5: fatal in present() consumes the pending scissor.
			const utility::graphic::ScissorRect rectA { 1.0f, 2.0f, 3.0f,
														4.0f };
			const utility::graphic::ScissorRect rectB { 5.0f, 6.0f, 7.0f,
														8.0f };

			const size_t liveId =
				engine.createObject(TestRenderable::makeValid("default"));
			ASSERT_NE(liveId, 0u);

			size_t callbackCount = 0;
			engine.setEventCallback(
				[&callbackCount](std::shared_ptr<utility::event::Event> &) {
					++callbackCount;
				});
			engine.setScissor(rectA);
			engine.update();
			engine.injectErrorOnNextPresent(utility::EngineError::DeviceLost);
			EXPECT_NO_THROW(engine.present());
			ASSERT_TRUE(engine.getLastError().has_value());
			EXPECT_EQ(engine.getLastError().value(),
					  utility::EngineError::DeviceLost);
			EXPECT_FALSE(engine.getScissor().has_value());
			EXPECT_EQ(engine.getPresentSubmissionCount(), 0u);

			const size_t clearBefore   = engine.getClearCount();
			const size_t updateBefore  = engine.getUpdateCount();
			const size_t pollBefore	   = engine.getPollEventsCount();
			const size_t presentBefore = engine.getPresentSubmissionCount();

			engine.queueEvent(
				std::make_shared<utility::event::MouseMotionEvent>());
			EXPECT_NO_THROW(engine.pollEvents());
			EXPECT_NO_THROW(engine.clear());
			EXPECT_NO_THROW(engine.update());
			EXPECT_NO_THROW(engine.present());
			EXPECT_EQ(callbackCount, 0u);
			EXPECT_EQ(engine.getClearCount(), clearBefore);
			EXPECT_EQ(engine.getUpdateCount(), updateBefore);
			EXPECT_EQ(engine.getPollEventsCount(), pollBefore);
			EXPECT_EQ(engine.getPresentSubmissionCount(), presentBefore);

			EXPECT_EQ(engine.createObject(TestRenderable::makeValid("default")),
					  0u);
			EXPECT_FALSE(engine.updateObject(
				TestRenderable::makeValid("default"), liveId));
			EXPECT_FALSE(engine.removeObject(nullptr, liveId));
			EXPECT_FALSE(engine.isObjectLive(liveId));

			// Queries keep answering after a fatal error (X4).
			EXPECT_NO_THROW((void)engine.getView());
			EXPECT_NO_THROW((void)engine.getViewportSize());
			EXPECT_NO_THROW((void)engine.getDeltaTime());
			EXPECT_TRUE(engine.shouldCaptureViewportInput());
			engine.setShouldCaptureViewportInput(false);
			EXPECT_FALSE(engine.shouldCaptureViewportInput());
			engine.setShouldCaptureViewportInput(true);
			engine.setScissor(rectB);
			ASSERT_TRUE(engine.getScissor().has_value());
			EXPECT_EQ(engine.getScissor().value(), rectB);
			engine.clearScissor();
			EXPECT_FALSE(engine.getScissor().has_value());
			EXPECT_NO_THROW(engine.cancelTextInput());
			EXPECT_NO_THROW(engine.requestTextInput(
				utility::event::TextInputRequest { "x", 1, 0 }));
			EXPECT_EQ(engine.getLastError().value(),
					  utility::EngineError::DeviceLost);
			engine.injectFatalError(utility::EngineError::OutOfMemory);
			EXPECT_EQ(engine.getLastError().value(),
					  utility::EngineError::DeviceLost);

			// X5: fatal error recorded in pollEvents() leaves the stored
			// scissor untouched (no blanket reset).
			RecordingEngine pollEngine;
			size_t pollCallbackCount = 0;
			pollEngine.setEventCallback(
				[&pollCallbackCount](std::shared_ptr<utility::event::Event> &) {
					++pollCallbackCount;
				});
			pollEngine.setScissor(rectA);
			pollEngine.queueEvent(
				std::make_shared<utility::event::MouseMotionEvent>());
			pollEngine.injectErrorOnNextPollEvents(
				utility::EngineError::RuntimeLost);
			EXPECT_NO_THROW(pollEngine.pollEvents());
			ASSERT_TRUE(pollEngine.getLastError().has_value());
			EXPECT_EQ(pollEngine.getLastError().value(),
					  utility::EngineError::RuntimeLost);
			EXPECT_EQ(pollCallbackCount, 0u);
			ASSERT_TRUE(pollEngine.getScissor().has_value());
			EXPECT_EQ(pollEngine.getScissor().value(), rectA);
			EXPECT_NO_THROW(pollEngine.present());
			ASSERT_TRUE(pollEngine.getScissor().has_value());
			EXPECT_EQ(pollEngine.getScissor().value(), rectA);
			pollEngine.setScissor(rectB);
			ASSERT_TRUE(pollEngine.getScissor().has_value());
			EXPECT_EQ(pollEngine.getScissor().value(), rectB);
			EXPECT_NO_THROW(pollEngine.present());
			ASSERT_TRUE(pollEngine.getScissor().has_value());
			EXPECT_EQ(pollEngine.getScissor().value(), rectB);
			pollEngine.clearScissor();
			EXPECT_FALSE(pollEngine.getScissor().has_value());

			// X5: fatal error recorded in update() leaves the stored scissor
			// untouched as well.
			RecordingEngine updateEngine;
			updateEngine.setScissor(rectA);
			updateEngine.injectErrorOnNextUpdate(
				utility::EngineError::RuntimeError);
			EXPECT_NO_THROW(updateEngine.update());
			ASSERT_TRUE(updateEngine.getLastError().has_value());
			EXPECT_EQ(updateEngine.getLastError().value(),
					  utility::EngineError::RuntimeError);
			EXPECT_FALSE(updateEngine.isPresentArmed());
			ASSERT_TRUE(updateEngine.getScissor().has_value());
			EXPECT_EQ(updateEngine.getScissor().value(), rectA);
			updateEngine.present();
			ASSERT_TRUE(updateEngine.getScissor().has_value());
			EXPECT_EQ(updateEngine.getScissor().value(), rectA);
			updateEngine.setScissor(rectB);
			ASSERT_TRUE(updateEngine.getScissor().has_value());
			EXPECT_EQ(updateEngine.getScissor().value(), rectB);

			// X6/F7: fatal error detected by createObject(); the consumer may
			// skip the rest of the frame and subsequent calls are no-ops.
			RecordingEngine createEngine;
			createEngine.setScissor(rectA);
			createEngine.injectErrorOnNextCreate(
				utility::EngineError::OutOfMemory);
			EXPECT_EQ(
				createEngine.createObject(TestRenderable::makeValid("default")),
				0u);
			ASSERT_TRUE(createEngine.getLastError().has_value());
			EXPECT_EQ(createEngine.getLastError().value(),
					  utility::EngineError::OutOfMemory);
			EXPECT_NO_THROW(createEngine.clear());
			EXPECT_NO_THROW(createEngine.update());
			EXPECT_NO_THROW(createEngine.present());
			EXPECT_EQ(createEngine.getClearCount(), 0u);
			EXPECT_EQ(createEngine.getUpdateCount(), 0u);
			EXPECT_EQ(createEngine.getPresentSubmissionCount(), 0u);
			ASSERT_TRUE(createEngine.getScissor().has_value());
			EXPECT_EQ(createEngine.getScissor().value(), rectA);

			// Y1: no method throws under the failure-injection matrix.
			utility::DefaultSystemIO matrixIO;
			auto matrixProvider =
				std::make_shared<utility::RessourceProvider>(matrixIO);
			utility::graphic::Text matrixText(
				matrixProvider, utility::graphic::PoseF {},
				utility::graphic::Color32Bit {}, "", 12, "missing");
			EXPECT_NO_THROW({
				RecordingEngine matrix;
				matrix.setFailCreateObject(true);
				matrix.setFailUpdateObject(true);
				matrix.setFailRemoveObject(true);
				matrix.failNextCreateObject();
				matrix.failNextUpdateObject();
				matrix.failNextRemoveObject();
				matrix.injectFatalError(utility::EngineError::DeviceLost);
				matrix.pollEvents();
				matrix.clear();
				matrix.update();
				matrix.present();
				(void)matrix.createObject(nullptr);
				(void)matrix.updateObject(nullptr, 0);
				(void)matrix.removeObject(nullptr, 0);
				(void)matrix.getView();
				(void)matrix.getViewportSize();
				(void)matrix.measureText(matrixText);
			});

			// Recoverable backend results never surface through getLastError().
			RecordingEngine recoverable;
			recoverable.simulateRecoverableBackendResult();
			recoverable.pollEvents();
			recoverable.clear();
			recoverable.update();
			recoverable.present();
			EXPECT_EQ(recoverable.getRecoverableResultsHandled(), 1u);
			EXPECT_FALSE(recoverable.getLastError().has_value());
		}

		/**
		 * @brief Check presentability latch, F5/F6 visibility and scissor
		 * consumption rules (F2, F5, F6, S4, S5).
		 * @param engine Fresh recording engine.
		 */
		static void
			checkRecordingFrameLatchAndVisibility(RecordingEngine &engine)
		{
			EXPECT_FALSE(engine.isPresentArmed());
			EXPECT_NO_THROW(engine.present());
			EXPECT_EQ(engine.getPresentSubmissionCount(), 0u);
			EXPECT_FALSE(engine.isPresentArmed());

			const utility::graphic::ScissorRect rectA { 10.0f, 20.0f, 30.0f,
														40.0f };
			const utility::graphic::ScissorRect rectB { 50.0f, 60.0f, 70.0f,
														80.0f };
			engine.setScissor(rectA);
			EXPECT_NO_THROW(engine.present());
			EXPECT_EQ(engine.getPresentSubmissionCount(), 0u);
			ASSERT_TRUE(engine.getScissor().has_value());
			EXPECT_EQ(engine.getScissor().value(), rectA);
			EXPECT_FALSE(engine.isPresentArmed());

			engine.update();
			EXPECT_TRUE(engine.isPresentArmed());
			engine.clear();
			EXPECT_TRUE(engine.isPresentArmed());
			engine.present();
			EXPECT_EQ(engine.getPresentSubmissionCount(), 1u);
			EXPECT_FALSE(engine.isPresentArmed());
			EXPECT_FALSE(engine.getScissor().has_value());
			ASSERT_TRUE(engine.getLastPresentedScissor().has_value());
			EXPECT_EQ(engine.getLastPresentedScissor().value(), rectA);

			// update -> present -> present submits once; disarmed present
			// leaves pending scissor intact.
			engine.present();
			EXPECT_EQ(engine.getPresentSubmissionCount(), 1u);
			engine.setScissor(rectB);
			engine.present();
			EXPECT_EQ(engine.getPresentSubmissionCount(), 1u);
			ASSERT_TRUE(engine.getScissor().has_value());
			EXPECT_EQ(engine.getScissor().value(), rectB);

			engine.update();
			engine.present();
			EXPECT_EQ(engine.getPresentSubmissionCount(), 2u);
			EXPECT_FALSE(engine.getScissor().has_value());
			ASSERT_TRUE(engine.getLastPresentedScissor().has_value());
			EXPECT_EQ(engine.getLastPresentedScissor().value(), rectB);

			// update -> present -> update -> present submits twice.
			engine.update();
			engine.present();
			EXPECT_EQ(engine.getPresentSubmissionCount(), 3u);
			engine.update();
			engine.present();
			EXPECT_EQ(engine.getPresentSubmissionCount(), 4u);

			// F5/F6 visibility: live objects and pending scissor at present().
			RecordingEngine visible;
			auto first			 = TestRenderable::makeValid("default");
			const size_t firstId = visible.createObject(first);
			ASSERT_NE(firstId, 0u);
			EXPECT_FALSE(visible.wasObjectPresented(firstId));
			visible.update();
			visible.setScissor(rectA);
			visible.present();
			EXPECT_TRUE(visible.wasObjectPresented(firstId));
			EXPECT_EQ(visible.getLastPresentedObjectCount(), 1u);
			ASSERT_TRUE(visible.getLastPresentedScissor().has_value());
			EXPECT_EQ(visible.getLastPresentedScissor().value(), rectA);
			EXPECT_EQ(visible.getLastPresentedObject(firstId),
					  visible.getLiveObject(firstId));

			auto replacement = std::make_shared<TestRenderable>(
				std::vector<std::shared_ptr<utility::graphic::Mesh>> {
					TestRenderable::makeMesh(3) },
				"default");
			EXPECT_TRUE(visible.updateObject(replacement, firstId));
			visible.update();
			visible.present();
			auto presented = visible.getLastPresentedObject(firstId);
			ASSERT_TRUE(presented.has_value());
			ASSERT_EQ(presented->meshes.size(), 1u);
			EXPECT_EQ(presented->meshes[0].vertices.size(), 3u);

			// Changes after present apply to the next frame.
			const size_t secondId =
				visible.createObject(TestRenderable::makeValid("default"));
			ASSERT_NE(secondId, 0u);
			EXPECT_FALSE(visible.wasObjectPresented(secondId));
			visible.update();
			visible.present();
			EXPECT_TRUE(visible.wasObjectPresented(secondId));

			EXPECT_TRUE(visible.removeObject(nullptr, firstId));
			visible.update();
			visible.present();
			EXPECT_FALSE(visible.wasObjectPresented(firstId));
			EXPECT_TRUE(visible.wasObjectPresented(secondId));
			EXPECT_EQ(visible.getLastPresentedObjectCount(), 1u);
		}

		/**
		 * @brief Check reference-double object rules including injection,
		 * snapshots, ids and inventory limits (§14.1, O1-O9).
		 * @param engine Fresh recording engine.
		 */
		static void checkRecordingObjectRules(RecordingEngine &engine)
		{
			// O1 material resolution: documented default substitution.
			const size_t defaultId =
				engine.createObject(TestRenderable::makeValid(""));
			ASSERT_NE(defaultId, 0u);
			EXPECT_EQ(engine.getLiveObjectMaterial(defaultId).value(),
					  RecordingEngine::kDefaultMaterialName);

			const size_t unknownId =
				engine.createObject(TestRenderable::makeValid("mystery"));
			ASSERT_NE(unknownId, 0u);
			EXPECT_EQ(engine.getLiveObjectMaterial(unknownId).value(),
					  RecordingEngine::kDefaultMaterialName);

			engine.registerMaterialName("known");
			const size_t knownId =
				engine.createObject(TestRenderable::makeValid("known"));
			ASSERT_NE(knownId, 0u);
			EXPECT_EQ(engine.getLiveObjectMaterial(knownId).value(), "known");

			// Invalid renderables: no side effect, no crash.
			const size_t liveBeforeInvalid = engine.getLiveObjectCount();
			EXPECT_EQ(engine.createObject(nullptr), 0u);
			auto nullMesh = std::make_shared<TestRenderable>(
				std::vector<std::shared_ptr<utility::graphic::Mesh>> {
					nullptr },
				"default");
			EXPECT_EQ(engine.createObject(nullMesh), 0u);
			auto zeroVertices = std::make_shared<TestRenderable>(
				std::vector<std::shared_ptr<utility::graphic::Mesh>> {
					TestRenderable::makeMesh(0) },
				"default");
			EXPECT_EQ(engine.createObject(zeroVertices), 0u);
			EXPECT_EQ(engine.getLiveObjectCount(), liveBeforeInvalid);

			// O9 inventory limit.
			RecordingEngine limited;
			limited.setMaxObjects(2);
			const size_t limitFirst =
				limited.createObject(TestRenderable::makeValid("default"));
			const size_t limitSecond =
				limited.createObject(TestRenderable::makeValid("default"));
			ASSERT_NE(limitFirst, 0u);
			ASSERT_NE(limitSecond, 0u);
			EXPECT_EQ(
				limited.createObject(TestRenderable::makeValid("default")), 0u);
			EXPECT_EQ(limited.getLiveObjectCount(), 2u);
			EXPECT_TRUE(limited.removeObject(nullptr, limitFirst));
			const size_t limitThird =
				limited.createObject(TestRenderable::makeValid("default"));
			ASSERT_NE(limitThird, 0u);
			EXPECT_NE(limitThird, limitFirst);
			EXPECT_NE(limitThird, limitSecond);
			limited.setMaxObjects(0);

			// O3 ids are instance-scoped: an id from another engine is unknown.
			RecordingEngine source;
			RecordingEngine target;
			const size_t foreignId =
				source.createObject(TestRenderable::makeValid("default"));
			ASSERT_NE(foreignId, 0u);
			EXPECT_FALSE(target.updateObject(
				TestRenderable::makeValid("default"), foreignId));
			EXPECT_FALSE(target.removeObject(nullptr, foreignId));

			// O4: update failure kills a live id; fresh create gets a new id.
			RecordingEngine updates;
			const size_t failedUpdateId =
				updates.createObject(TestRenderable::makeValid("default"));
			ASSERT_NE(failedUpdateId, 0u);
			updates.failNextUpdateObject();
			EXPECT_FALSE(updates.updateObject(
				TestRenderable::makeValid("default"), failedUpdateId));
			EXPECT_FALSE(updates.isObjectLive(failedUpdateId));
			EXPECT_FALSE(updates.removeObject(nullptr, failedUpdateId));
			const size_t replacementId =
				updates.createObject(TestRenderable::makeValid("default"));
			ASSERT_NE(replacementId, 0u);
			EXPECT_NE(replacementId, failedUpdateId);

			const size_t invalidUpdateId =
				updates.createObject(TestRenderable::makeValid("default"));
			ASSERT_NE(invalidUpdateId, 0u);
			EXPECT_FALSE(updates.updateObject(nullptr, invalidUpdateId));
			EXPECT_FALSE(updates.isObjectLive(invalidUpdateId));
			EXPECT_FALSE(updates.removeObject(nullptr, invalidUpdateId));

			updates.setFailUpdateObject(true);
			const size_t persistentFailId =
				updates.createObject(TestRenderable::makeValid("default"));
			ASSERT_NE(persistentFailId, 0u);
			EXPECT_FALSE(updates.updateObject(
				TestRenderable::makeValid("default"), persistentFailId));
			EXPECT_FALSE(updates.isObjectLive(persistentFailId));
			updates.setFailUpdateObject(false);

			// O5 removeObject ignores argument; hit/miss and injected failure.
			RecordingEngine removals;
			const size_t removableId =
				removals.createObject(TestRenderable::makeValid("default"));
			ASSERT_NE(removableId, 0u);
			EXPECT_TRUE(removals.removeObject(nullptr, removableId));
			EXPECT_FALSE(removals.removeObject(nullptr, removableId));

			const size_t secondRemovableId =
				removals.createObject(TestRenderable::makeValid("default"));
			ASSERT_NE(secondRemovableId, 0u);
			EXPECT_TRUE(removals.removeObject(
				TestRenderable::makeValid("other"), secondRemovableId));
			EXPECT_FALSE(removals.removeObject(nullptr, 0u));
			EXPECT_FALSE(removals.removeObject(
				nullptr, std::numeric_limits<size_t>::max()));

			const size_t failingRemovalId =
				removals.createObject(TestRenderable::makeValid("default"));
			ASSERT_NE(failingRemovalId, 0u);
			removals.failNextRemoveObject();
			EXPECT_FALSE(removals.removeObject(nullptr, failingRemovalId));
			EXPECT_TRUE(removals.isObjectLive(failingRemovalId));
			EXPECT_TRUE(removals.removeObject(nullptr, failingRemovalId));

			// O7/O8 snapshot and copy semantics.
			RecordingEngine snapshotEngine;
			auto mesh		= TestRenderable::makeMesh(1);
			auto renderable = std::make_shared<TestRenderable>(
				std::vector<std::shared_ptr<utility::graphic::Mesh>> { mesh },
				"default");
			const size_t snapshotId = snapshotEngine.createObject(renderable);
			ASSERT_NE(snapshotId, 0u);
			auto snapshot = snapshotEngine.getLiveObject(snapshotId);
			ASSERT_TRUE(snapshot.has_value());
			ASSERT_EQ(snapshot->meshes.size(), 1u);
			ASSERT_EQ(snapshot->meshes[0].vertices.size(), 1u);

			mesh->addVertex(utility::graphic::VertexF {});
			renderable->setMaterialName("default");
			auto mutatedSnapshot = snapshotEngine.getLiveObject(snapshotId);
			ASSERT_TRUE(mutatedSnapshot.has_value());
			ASSERT_EQ(mutatedSnapshot->meshes[0].vertices.size(), 1u);
			EXPECT_EQ(mutatedSnapshot->materialName, "default");

			EXPECT_TRUE(snapshotEngine.updateObject(renderable, snapshotId));
			auto updatedSnapshot = snapshotEngine.getLiveObject(snapshotId);
			ASSERT_TRUE(updatedSnapshot.has_value());
			ASSERT_EQ(updatedSnapshot->meshes[0].vertices.size(), 2u);
			renderable.reset();
			mesh.reset();
			EXPECT_TRUE(snapshotEngine.updateObject(
				TestRenderable::makeValid("default"), snapshotId));
			snapshotEngine.update();
			EXPECT_NO_THROW(snapshotEngine.present());
			EXPECT_TRUE(snapshotEngine.wasObjectPresented(snapshotId));
		}

		/**
		 * @brief Check event dispatch rules (E1-E9).
		 * @param engine Fresh recording engine.
		 */
		static void checkRecordingEvents(RecordingEngine &engine)
		{
			// E2/E4/E8: move from the handler reference, order, once, inside
			// pollEvents, implementation keeps its own copy.
			std::vector<std::shared_ptr<utility::event::Event>> moved;
			std::vector<bool> insidePoll;
			engine.setEventCallback(
				[&engine, &moved,
				 &insidePoll](std::shared_ptr<utility::event::Event> &event) {
					insidePoll.push_back(engine.isPollingEvents());
					moved.push_back(std::move(event));
					EXPECT_EQ(event, nullptr);
				});
			auto first	= std::make_shared<utility::event::MouseMotionEvent>();
			auto second = std::make_shared<utility::event::TextInputEvent>();
			second->setText("hello");
			engine.queueEvent(first);
			engine.queueEvent(second);
			EXPECT_NO_THROW(engine.pollEvents());
			ASSERT_EQ(moved.size(), 2u);
			EXPECT_EQ(moved[0].get(), first.get());
			EXPECT_EQ(moved[1].get(), second.get());
			ASSERT_EQ(insidePoll.size(), 2u);
			EXPECT_TRUE(insidePoll[0]);
			EXPECT_TRUE(insidePoll[1]);
			EXPECT_FALSE(engine.isPollingEvents());
			EXPECT_EQ(engine.getQueuedEventCount(), 0u);
			engine.update();
			EXPECT_EQ(engine.getCameraEventsConsumed(), 2u);

			// E1: single callback slot, replacing works; empty handler clears.
			RecordingEngine single;
			size_t firstCallbackCount  = 0;
			size_t secondCallbackCount = 0;
			single.setEventCallback(
				[&firstCallbackCount](
					std::shared_ptr<utility::event::Event> &) {
					++firstCallbackCount;
				});
			single.setEventCallback(
				[&secondCallbackCount](
					std::shared_ptr<utility::event::Event> &) {
					++secondCallbackCount;
				});
			single.queueEvent(
				std::make_shared<utility::event::MouseMotionEvent>());
			single.pollEvents();
			EXPECT_EQ(firstCallbackCount, 0u);
			EXPECT_EQ(secondCallbackCount, 1u);

			// E3: empty callback discards; setting it later does not replay.
			RecordingEngine empty;
			empty.queueEvent(
				std::make_shared<utility::event::MouseMotionEvent>());
			EXPECT_NO_THROW(empty.pollEvents());
			EXPECT_EQ(empty.getQueuedEventCount(), 0u);
			size_t lateCallbackCount = 0;
			empty.setEventCallback(
				[&lateCallbackCount](std::shared_ptr<utility::event::Event> &) {
					++lateCallbackCount;
				});
			EXPECT_NO_THROW(empty.pollEvents());
			EXPECT_EQ(lateCallbackCount, 0u);

			RecordingEngine cleared;
			size_t clearedCallbackCount = 0;
			cleared.setEventCallback(
				[&clearedCallbackCount](
					std::shared_ptr<utility::event::Event> &) {
					++clearedCallbackCount;
				});
			cleared.setEventCallback(utility::Engine::Handler {});
			cleared.queueEvent(
				std::make_shared<utility::event::MouseMotionEvent>());
			EXPECT_NO_THROW(cleared.pollEvents());
			EXPECT_EQ(clearedCallbackCount, 0u);

			// E2: synthetic events after platform events, at most one of each
			// kind per pollEvents().
			RecordingEngine synthetic;
			std::vector<std::shared_ptr<utility::event::Event>> syntheticMoved;
			synthetic.setEventCallback(
				[&syntheticMoved](
					std::shared_ptr<utility::event::Event> &event) {
					syntheticMoved.push_back(std::move(event));
				});
			synthetic.setSynthesizeQuitOnPoll(true);
			auto platformMotion =
				std::make_shared<utility::event::MouseMotionEvent>();
			auto platformText =
				std::make_shared<utility::event::TextInputEvent>();
			synthetic.queueEvent(platformMotion);
			synthetic.queueEvent(platformText);
			synthetic.pollEvents();
			ASSERT_EQ(syntheticMoved.size(), 3u);
			EXPECT_EQ(syntheticMoved[0].get(), platformMotion.get());
			EXPECT_EQ(syntheticMoved[1].get(), platformText.get());
			EXPECT_NE(std::dynamic_pointer_cast<utility::event::QuitEvent>(
						  syntheticMoved[2]),
					  nullptr);
			synthetic.pollEvents();
			ASSERT_EQ(syntheticMoved.size(), 4u);
			EXPECT_NE(std::dynamic_pointer_cast<utility::event::QuitEvent>(
						  syntheticMoved[3]),
					  nullptr);

			// E5/E6: utility-defined input events are never withheld and
			// delivery is independent of the capture flag.
			std::vector<std::shared_ptr<utility::event::Event>> inputEvents;
			inputEvents.push_back(
				std::make_shared<utility::event::KeyboardEvent>());
			inputEvents.push_back(
				std::make_shared<utility::event::TextInputEvent>());
			inputEvents.push_back(
				std::make_shared<utility::event::TextEditingEvent>());
			inputEvents.push_back(
				std::make_shared<utility::event::PointerEvent>());
			inputEvents.push_back(
				std::make_shared<utility::event::MouseMotionEvent>());
			inputEvents.push_back(
				std::make_shared<utility::event::MouseButtonEvent>());
			inputEvents.push_back(
				std::make_shared<utility::event::MouseWheelEvent>());

			RecordingEngine delivery;
			delivery.setShouldCaptureViewportInput(false);
			std::vector<std::shared_ptr<utility::event::Event>> delivered;
			delivery.setEventCallback(
				[&delivered](std::shared_ptr<utility::event::Event> &event) {
					delivered.push_back(std::move(event));
				});
			for (const auto &event: inputEvents) {
				delivery.queueEvent(event);
			}
			delivery.pollEvents();
			ASSERT_EQ(delivered.size(), inputEvents.size());
			for (size_t i = 0; i < inputEvents.size(); ++i) {
				EXPECT_EQ(delivered[i].get(), inputEvents[i].get());
			}
			EXPECT_EQ(delivery.getCameraEventsConsumed(), 0u);

			// E7: handler exceptions propagate unchanged, remaining events of
			// the call are discarded, engine stays usable next frame.
			RecordingEngine exceptional;
			struct HandlerBoom {
			};
			size_t throwingCalls = 0;
			exceptional.setEventCallback(
				[&throwingCalls](std::shared_ptr<utility::event::Event> &) {
					++throwingCalls;
					throw HandlerBoom {};
				});
			exceptional.queueEvent(
				std::make_shared<utility::event::MouseMotionEvent>());
			exceptional.queueEvent(
				std::make_shared<utility::event::MouseMotionEvent>());
			EXPECT_THROW(exceptional.pollEvents(), HandlerBoom);
			EXPECT_EQ(throwingCalls, 1u);
			EXPECT_FALSE(exceptional.isPollingEvents());
			EXPECT_EQ(exceptional.getQueuedEventCount(), 0u);

			size_t recoveredCalls = 0;
			exceptional.setEventCallback(
				[&recoveredCalls](std::shared_ptr<utility::event::Event> &) {
					++recoveredCalls;
				});
			exceptional.queueEvent(
				std::make_shared<utility::event::MouseMotionEvent>());
			EXPECT_NO_THROW(exceptional.pollEvents());
			EXPECT_EQ(recoveredCalls, 1u);
			EXPECT_NO_THROW(exceptional.clear());
			EXPECT_NO_THROW(exceptional.update());
			EXPECT_NO_THROW(exceptional.present());
		}

		/**
		 * @brief Check viewport input capture rules (I1-I3).
		 * @param engine Fresh recording engine.
		 */
		static void checkRecordingCameraRouting(RecordingEngine &engine)
		{
			utility::Engine &base = engine;
			EXPECT_TRUE(base.shouldCaptureViewportInput());
			base.setShouldCaptureViewportInput(false);
			EXPECT_FALSE(base.shouldCaptureViewportInput());

			size_t delivered = 0;
			base.setEventCallback(
				[&delivered](std::shared_ptr<utility::event::Event> &) {
					++delivered;
				});

			// While false, pollEvents/update consume nothing for camera; the
			// events are still delivered (I2, E6).
			engine.queueEvent(
				std::make_shared<utility::event::MouseMotionEvent>());
			base.pollEvents();
			base.update();
			EXPECT_EQ(delivered, 1u);
			EXPECT_EQ(engine.getCameraEventsConsumed(), 0u);

			// Re-enabling does not replay anything discarded while false.
			base.setShouldCaptureViewportInput(true);
			base.update();
			EXPECT_EQ(engine.getCameraEventsConsumed(), 0u);
			engine.queueEvent(
				std::make_shared<utility::event::MouseMotionEvent>());
			base.pollEvents();
			base.update();
			EXPECT_EQ(engine.getCameraEventsConsumed(), 1u);

			// Toggle from a handler affects this frame's update: the event
			// buffered before dispatch is discarded, not consumed or replayed.
			RecordingEngine toggled;
			bool toggleOnce = true;
			toggled.setEventCallback(
				[&toggled,
				 &toggleOnce](std::shared_ptr<utility::event::Event> &) {
					if (toggleOnce) {
						toggleOnce = false;
						toggled.setShouldCaptureViewportInput(false);
					}
				});
			toggled.queueEvent(
				std::make_shared<utility::event::MouseMotionEvent>());
			toggled.pollEvents();
			EXPECT_EQ(toggled.getCameraEventsBuffered(), 1u);
			toggled.update();
			EXPECT_FALSE(toggled.shouldCaptureViewportInput());
			EXPECT_EQ(toggled.getCameraEventsConsumed(), 0u);
			EXPECT_GE(toggled.getCameraEventsDiscarded(), 1u);
			toggled.present();

			toggled.setShouldCaptureViewportInput(true);
			toggled.queueEvent(
				std::make_shared<utility::event::MouseMotionEvent>());
			toggled.pollEvents();
			toggled.update();
			EXPECT_EQ(toggled.getCameraEventsConsumed(), 1u);
		}

		/**
		 * @brief Check queries, fallback/cached view, viewport size and
		 * measureText (Q1-Q3).
		 * @param engine Fresh recording engine.
		 */
		static void checkRecordingQueries(RecordingEngine &engine)
		{
			checkQueriesFallback(engine);
			checkMeasureText(engine);

			// Default getViewportSize() derives from getView().
			EXPECT_EQ(engine.getViewportSize(),
					  engine.getView().getViewportSize());
			EXPECT_FLOAT_EQ(engine.getViewportSize().x, 0.0f);
			EXPECT_FLOAT_EQ(engine.getViewportSize().y, 0.0f);

			utility::graphic::ViewF real = engine.getView();
			real.setPerspective(std::numbers::pi_v<float> / 2.0f, 16.0f / 9.0f);
			real.setClippingPlanes(0.1f, 500.0f);
			real.setViewportSize({ 640.0f, 360.0f });
			real.move({ 1.0f, 2.0f, 3.0f });
			engine.setTestView(real);

			const utility::math::Vector2F realViewport { 640.0f, 360.0f };
			const utility::math::Vector2F fallbackViewport { 0.0f, 0.0f };

			utility::graphic::ViewF returned;
			EXPECT_NO_THROW(returned = engine.getView());
			EXPECT_EQ(returned.getViewportSize(), realViewport);
			EXPECT_NEAR(returned.getNearPlane(), 0.1f, 1e-6f);
			EXPECT_NEAR(returned.getFarPlane(), 500.0f, 1e-6f);
			EXPECT_EQ(engine.getViewportSize(), realViewport);
			EXPECT_EQ(engine.getViewportSize(),
					  engine.getView().getViewportSize());

			// After a fatal error the cached last real view is returned.
			engine.injectFatalError(utility::EngineError::DeviceLost);
			utility::graphic::ViewF afterFatal;
			EXPECT_NO_THROW(afterFatal = engine.getView());
			EXPECT_EQ(afterFatal.getViewportSize(), realViewport);
			EXPECT_NEAR(afterFatal.getNearPlane(), 0.1f, 1e-6f);
			EXPECT_NEAR(afterFatal.getFarPlane(), 500.0f, 1e-6f);
			EXPECT_EQ(engine.getViewportSize(), realViewport);

			// Fatal error before any real view: fallback is still returned.
			RecordingEngine neverReal;
			neverReal.injectFatalError(utility::EngineError::RuntimeLost);
			utility::graphic::ViewF fallback;
			EXPECT_NO_THROW(fallback = neverReal.getView());
			EXPECT_EQ(fallback.getViewportSize(), fallbackViewport);
			EXPECT_NEAR(fallback.getNearPlane(), 1.0f, 1e-6f);
			EXPECT_NEAR(fallback.getFarPlane(), 1000.0f, 1e-6f);
			EXPECT_NO_THROW((void)fallback.getProjectionMatrix());
		}

		/**
		 * @brief Check delta-time rules for mock and clock-backed engines
		 * (Q4).
		 * @param engine Fresh default recording engine.
		 */
		static void checkRecordingClock(RecordingEngine &engine)
		{
			// Default mock: always 0.
			EXPECT_FLOAT_EQ(engine.getDeltaTime(), 0.0f);
			float handlerDelta = -1.0f;
			engine.setEventCallback(
				[&engine,
				 &handlerDelta](std::shared_ptr<utility::event::Event> &) {
					handlerDelta = engine.getDeltaTime();
				});
			engine.queueEvent(
				std::make_shared<utility::event::MouseMotionEvent>());
			engine.pollEvents();
			EXPECT_FLOAT_EQ(handlerDelta, 0.0f);
			engine.clear();
			engine.update();
			EXPECT_FLOAT_EQ(engine.getDeltaTime(), 0.0f);
			engine.present();
			EXPECT_FLOAT_EQ(engine.getDeltaTime(), 0.0f);

			// Clock-backed double: 0 before first completed update, >0 after
			// every completed update, previous value during later handlers.
			RecordingEngine clock(false, true);
			EXPECT_FLOAT_EQ(clock.getDeltaTime(), 0.0f);
			float firstFrameHandlerDelta = -1.0f;
			clock.setEventCallback(
				[&clock, &firstFrameHandlerDelta](
					std::shared_ptr<utility::event::Event> &) {
					firstFrameHandlerDelta = clock.getDeltaTime();
				});
			clock.queueEvent(
				std::make_shared<utility::event::MouseMotionEvent>());
			clock.pollEvents();
			EXPECT_FLOAT_EQ(firstFrameHandlerDelta, 0.0f);
			clock.clear();
			clock.update();
			EXPECT_GT(clock.getDeltaTime(), 0.0f);
			const float afterFirstUpdate = clock.getDeltaTime();
			clock.present();

			float secondFrameHandlerDelta = -1.0f;
			clock.setEventCallback(
				[&clock, &secondFrameHandlerDelta](
					std::shared_ptr<utility::event::Event> &) {
					secondFrameHandlerDelta = clock.getDeltaTime();
				});
			clock.queueEvent(
				std::make_shared<utility::event::MouseMotionEvent>());
			clock.pollEvents();
			EXPECT_FLOAT_EQ(secondFrameHandlerDelta, afterFirstUpdate);
			EXPECT_GT(secondFrameHandlerDelta, 0.0f);
			clock.update();
			EXPECT_GT(clock.getDeltaTime(), 0.0f);
			clock.present();
		}

		/**
		 * @brief Check text-input rules (T1-T8).
		 * @param engine Fresh default recording engine.
		 */
		static void checkRecordingTextInput(RecordingEngine &engine)
		{
			// Default double: unavailable, safe no-ops, constant answer.
			EXPECT_FALSE(engine.isTextInputAvailable());
			utility::event::TextInputRequest request(
				"hello", 5, 0,
				utility::event::TextInputRequest::InputType::Text);
			request.setCaretRect({ 10.0f, 20.0f, 2.0f, 24.0f });
			EXPECT_NO_THROW(engine.requestTextInput(request));
			EXPECT_EQ(engine.getTextInputRequestCount(), 0u);
			EXPECT_FALSE(engine.hasActiveTextInputRequest());
			EXPECT_NO_THROW(engine.cancelTextInput());
			EXPECT_FALSE(engine.isTextInputAvailable());
			EXPECT_FALSE(engine.getLastError().has_value());

			// Available double: snapshot, replacement, cancel semantics.
			RecordingEngine available(true);
			EXPECT_TRUE(available.isTextInputAvailable());
			available.requestTextInput(request);
			EXPECT_EQ(available.getTextInputRequestCount(), 1u);
			const utility::math::RectF firstCaret { 10.0f, 20.0f, 2.0f, 24.0f };
			auto active = available.getActiveTextInputRequest();
			ASSERT_TRUE(active.has_value());
			EXPECT_EQ(active->getText(), "hello");
			EXPECT_EQ(active->getSelectionStart(), 5);
			EXPECT_EQ(active->getSelectionLength(), 0);
			EXPECT_EQ(active->getInputType(),
					  utility::event::TextInputRequest::InputType::Text);
			EXPECT_EQ(active->getCaretRect(), firstCaret);

			// Host writing to the request after the call cannot affect the
			// engine: it copied the request.
			request.setText("mutated");
			request.setSelection(0, 1);
			request.setInputType(
				utility::event::TextInputRequest::InputType::Multiline);
			request.setCaretRect({ 1.0f, 2.0f, 3.0f, 4.0f });
			active = available.getActiveTextInputRequest();
			ASSERT_TRUE(active.has_value());
			EXPECT_EQ(active->getText(), "hello");
			EXPECT_EQ(active->getSelectionStart(), 5);
			EXPECT_EQ(active->getSelectionLength(), 0);
			EXPECT_EQ(active->getInputType(),
					  utility::event::TextInputRequest::InputType::Text);
			EXPECT_EQ(active->getCaretRect(), firstCaret);

			// Second request replaces the first entirely (T2).
			utility::event::TextInputRequest second(
				"second", 1, 2,
				utility::event::TextInputRequest::InputType::Number);
			second.setCaretRect({ 5.0f, 6.0f, 7.0f, 8.0f });
			const utility::math::RectF secondCaret { 5.0f, 6.0f, 7.0f, 8.0f };
			available.requestTextInput(second);
			EXPECT_EQ(available.getTextInputRequestCount(), 2u);
			active = available.getActiveTextInputRequest();
			ASSERT_TRUE(active.has_value());
			EXPECT_EQ(active->getText(), "second");
			EXPECT_EQ(active->getSelectionStart(), 1);
			EXPECT_EQ(active->getSelectionLength(), 2);
			EXPECT_EQ(active->getInputType(),
					  utility::event::TextInputRequest::InputType::Number);
			EXPECT_EQ(active->getCaretRect(), secondCaret);

			// Cancel is idempotent and emits no events (T3).
			size_t callbackCount = 0;
			available.setEventCallback(
				[&callbackCount](std::shared_ptr<utility::event::Event> &) {
					++callbackCount;
				});
			available.cancelTextInput();
			EXPECT_FALSE(available.hasActiveTextInputRequest());
			EXPECT_EQ(available.getCancelTextInputCount(), 1u);
			available.cancelTextInput();
			EXPECT_FALSE(available.hasActiveTextInputRequest());
			EXPECT_EQ(available.getCancelTextInputCount(), 2u);
			EXPECT_NO_THROW(available.pollEvents());
			EXPECT_EQ(callbackCount, 0u);

			// Request from inside an event handler (T2, L4).
			utility::event::TextInputRequest fromHandler(
				"from-handler", 12, 0,
				utility::event::TextInputRequest::InputType::Text);
			available.setEventCallback(
				[&available,
				 &fromHandler](std::shared_ptr<utility::event::Event> &) {
					available.requestTextInput(fromHandler);
				});
			available.queueEvent(
				std::make_shared<utility::event::MouseMotionEvent>());
			available.pollEvents();
			active = available.getActiveTextInputRequest();
			ASSERT_TRUE(active.has_value());
			EXPECT_EQ(active->getText(), "from-handler");
			available.cancelTextInput();
		}

		/**
		 * @brief Check legal handler calls and their frame effects (L4, points
		 * into E and T rules).
		 * @param engine Fresh recording engine.
		 */
		static void checkRecordingReentrancy(RecordingEngine &engine)
		{
			engine.setTestView(engine.getView());
			const utility::graphic::ScissorRect handlerRect { 4.0f, 5.0f, 6.0f,
															  7.0f };
			const size_t preexisting =
				engine.createObject(TestRenderable::makeValid("default"));
			ASSERT_NE(preexisting, 0u);

			utility::event::TextInputRequest request(
				"handler", 7, 0,
				utility::event::TextInputRequest::InputType::Text);
			request.setCaretRect({ 8.0f, 9.0f, 1.0f, 2.0f });

			size_t createdInHandler	 = 0;
			bool handlerRan			 = false;
			bool handlerSawNullError = false;
			bool handlerInsidePoll	 = false;
			float firstFrameDelta	 = -1.0f;
			bool queryCallsOk		 = true;

			engine.setEventCallback(
				[&engine, &handlerRect, &preexisting, &request,
				 &createdInHandler, &handlerRan, &handlerSawNullError,
				 &handlerInsidePoll, &firstFrameDelta,
				 &queryCallsOk](std::shared_ptr<utility::event::Event> &) {
					handlerRan		  = true;
					handlerInsidePoll = engine.isPollingEvents();
					try {
						const auto view		= engine.getView();
						const auto viewport = engine.getViewportSize();
						(void)view;
						(void)viewport;
						handlerSawNullError =
							!engine.getLastError().has_value();
						firstFrameDelta = engine.getDeltaTime();
						engine.setScissor(handlerRect);
						const auto scissor = engine.getScissor();
						if (!scissor.has_value()
							|| scissor.value() != handlerRect) {
							queryCallsOk = false;
						}
						engine.setShouldCaptureViewportInput(
							engine.shouldCaptureViewportInput());
						engine.requestTextInput(request);
						engine.cancelTextInput();
						if (engine.isTextInputAvailable()) {
							queryCallsOk = false;
						}
						createdInHandler = engine.createObject(
							TestRenderable::makeValid("default"));
						if (createdInHandler == 0u
							|| !engine.updateObject(
								TestRenderable::makeValid("default"),
								createdInHandler)) {
							queryCallsOk = false;
						}
						if (engine.removeObject(nullptr, preexisting)
							&& engine.isObjectLive(preexisting)) {
							queryCallsOk = false;
						}
					} catch (...) {
						queryCallsOk = false;
					}
				});

			engine.queueEvent(
				std::make_shared<utility::event::MouseMotionEvent>());
			EXPECT_NO_THROW(engine.pollEvents());
			EXPECT_TRUE(handlerRan);
			EXPECT_TRUE(handlerInsidePoll);
			EXPECT_TRUE(handlerSawNullError);
			EXPECT_TRUE(queryCallsOk);
			EXPECT_FLOAT_EQ(firstFrameDelta, 0.0f);
			EXPECT_FALSE(engine.isPollingEvents());
			EXPECT_NE(createdInHandler, 0u);
			EXPECT_TRUE(engine.isObjectLive(createdInHandler));
			EXPECT_FALSE(engine.isObjectLive(preexisting));
			EXPECT_FALSE(engine.hasActiveTextInputRequest());
			ASSERT_TRUE(engine.getScissor().has_value());
			EXPECT_EQ(engine.getScissor().value(), handlerRect);
			EXPECT_NO_THROW(engine.update());
			EXPECT_NO_THROW(engine.present());
			EXPECT_TRUE(engine.wasObjectPresented(createdInHandler));
			EXPECT_FALSE(engine.wasObjectPresented(preexisting));
			ASSERT_TRUE(engine.getLastPresentedScissor().has_value());
			EXPECT_EQ(engine.getLastPresentedScissor().value(), handlerRect);
			EXPECT_FALSE(engine.getScissor().has_value());
			EXPECT_FALSE(engine.getLastError().has_value());
		}
	};

}	 // namespace utility::testing

// NOLINTBEGIN
#define UTILITY_INSTANTIATE_ENGINE_CONTRACT(SuiteName, ...)                   \
	TEST(SuiteName, InterfaceVersion)                                         \
	{                                                                         \
		auto engine = (__VA_ARGS__)();                                        \
		ASSERT_NE(engine, nullptr);                                           \
		::utility::testing::EngineContract::checkInterfaceVersion(*engine);   \
	}                                                                         \
	TEST(SuiteName, BaseState)                                                \
	{                                                                         \
		auto engine = (__VA_ARGS__)();                                        \
		ASSERT_NE(engine, nullptr);                                           \
		::utility::testing::EngineContract::checkBaseState(*engine);          \
	}                                                                         \
	TEST(SuiteName, ScissorState)                                             \
	{                                                                         \
		auto engine = (__VA_ARGS__)();                                        \
		ASSERT_NE(engine, nullptr);                                           \
		::utility::testing::EngineContract::checkScissorState(*engine);       \
	}                                                                         \
	TEST(SuiteName, QueriesFallback)                                          \
	{                                                                         \
		auto engine = (__VA_ARGS__)();                                        \
		ASSERT_NE(engine, nullptr);                                           \
		::utility::testing::EngineContract::checkQueriesFallback(*engine);    \
	}                                                                         \
	TEST(SuiteName, MeasureText)                                              \
	{                                                                         \
		auto engine = (__VA_ARGS__)();                                        \
		ASSERT_NE(engine, nullptr);                                           \
		::utility::testing::EngineContract::checkMeasureText(*engine);        \
	}                                                                         \
	TEST(SuiteName, FrameLatch)                                               \
	{                                                                         \
		auto engine = (__VA_ARGS__)();                                        \
		ASSERT_NE(engine, nullptr);                                           \
		::utility::testing::EngineContract::checkFrameLatch(*engine);         \
	}                                                                         \
	TEST(SuiteName, ObjectsGeneric)                                           \
	{                                                                         \
		auto engine = (__VA_ARGS__)();                                        \
		ASSERT_NE(engine, nullptr);                                           \
		::utility::testing::EngineContract::checkObjectsGeneric(*engine);     \
	}                                                                         \
	TEST(SuiteName, TextInputDefaults)                                        \
	{                                                                         \
		auto engine = (__VA_ARGS__)();                                        \
		ASSERT_NE(engine, nullptr);                                           \
		::utility::testing::EngineContract::checkTextInputDefaults(*engine);  \
	}                                                                         \
	TEST(SuiteName, TextInputExtension)                                       \
	{                                                                         \
		auto engine = (__VA_ARGS__)();                                        \
		ASSERT_NE(engine, nullptr);                                           \
		::utility::testing::EngineContract::checkTextInputExtension(*engine); \
	}

#define UTILITY_INSTANTIATE_RECORDING_ENGINE_CONTRACT(SuiteName, ...)          \
	TEST(SuiteName, ErrorSticky)                                               \
	{                                                                          \
		auto recording = (__VA_ARGS__)();                                      \
		ASSERT_NE(recording, nullptr);                                         \
		auto *engine = dynamic_cast<::utility::testing::RecordingEngine *>(    \
			recording.get());                                                  \
		ASSERT_NE(engine, nullptr);                                            \
		::utility::testing::EngineContract::checkRecordingErrorSticky(         \
			*engine);                                                          \
	}                                                                          \
	TEST(SuiteName, Errors)                                                    \
	{                                                                          \
		auto recording = (__VA_ARGS__)();                                      \
		ASSERT_NE(recording, nullptr);                                         \
		auto *engine = dynamic_cast<::utility::testing::RecordingEngine *>(    \
			recording.get());                                                  \
		ASSERT_NE(engine, nullptr);                                            \
		::utility::testing::EngineContract::checkRecordingErrors(*engine);     \
	}                                                                          \
	TEST(SuiteName, FrameLatchAndVisibility)                                   \
	{                                                                          \
		auto recording = (__VA_ARGS__)();                                      \
		ASSERT_NE(recording, nullptr);                                         \
		auto *engine = dynamic_cast<::utility::testing::RecordingEngine *>(    \
			recording.get());                                                  \
		ASSERT_NE(engine, nullptr);                                            \
		::utility::testing::EngineContract::                                   \
			checkRecordingFrameLatchAndVisibility(*engine);                    \
	}                                                                          \
	TEST(SuiteName, ObjectRules)                                               \
	{                                                                          \
		auto recording = (__VA_ARGS__)();                                      \
		ASSERT_NE(recording, nullptr);                                         \
		auto *engine = dynamic_cast<::utility::testing::RecordingEngine *>(    \
			recording.get());                                                  \
		ASSERT_NE(engine, nullptr);                                            \
		::utility::testing::EngineContract::checkRecordingObjectRules(         \
			*engine);                                                          \
	}                                                                          \
	TEST(SuiteName, Events)                                                    \
	{                                                                          \
		auto recording = (__VA_ARGS__)();                                      \
		ASSERT_NE(recording, nullptr);                                         \
		auto *engine = dynamic_cast<::utility::testing::RecordingEngine *>(    \
			recording.get());                                                  \
		ASSERT_NE(engine, nullptr);                                            \
		::utility::testing::EngineContract::checkRecordingEvents(*engine);     \
	}                                                                          \
	TEST(SuiteName, CameraRouting)                                             \
	{                                                                          \
		auto recording = (__VA_ARGS__)();                                      \
		ASSERT_NE(recording, nullptr);                                         \
		auto *engine = dynamic_cast<::utility::testing::RecordingEngine *>(    \
			recording.get());                                                  \
		ASSERT_NE(engine, nullptr);                                            \
		::utility::testing::EngineContract::checkRecordingCameraRouting(       \
			*engine);                                                          \
	}                                                                          \
	TEST(SuiteName, Queries)                                                   \
	{                                                                          \
		auto recording = (__VA_ARGS__)();                                      \
		ASSERT_NE(recording, nullptr);                                         \
		auto *engine = dynamic_cast<::utility::testing::RecordingEngine *>(    \
			recording.get());                                                  \
		ASSERT_NE(engine, nullptr);                                            \
		::utility::testing::EngineContract::checkRecordingQueries(*engine);    \
	}                                                                          \
	TEST(SuiteName, Clock)                                                     \
	{                                                                          \
		auto recording = (__VA_ARGS__)();                                      \
		ASSERT_NE(recording, nullptr);                                         \
		auto *engine = dynamic_cast<::utility::testing::RecordingEngine *>(    \
			recording.get());                                                  \
		ASSERT_NE(engine, nullptr);                                            \
		::utility::testing::EngineContract::checkRecordingClock(*engine);      \
	}                                                                          \
	TEST(SuiteName, TextInput)                                                 \
	{                                                                          \
		auto recording = (__VA_ARGS__)();                                      \
		ASSERT_NE(recording, nullptr);                                         \
		auto *engine = dynamic_cast<::utility::testing::RecordingEngine *>(    \
			recording.get());                                                  \
		ASSERT_NE(engine, nullptr);                                            \
		::utility::testing::EngineContract::checkRecordingTextInput(*engine);  \
	}                                                                          \
	TEST(SuiteName, Reentrancy)                                                \
	{                                                                          \
		auto recording = (__VA_ARGS__)();                                      \
		ASSERT_NE(recording, nullptr);                                         \
		auto *engine = dynamic_cast<::utility::testing::RecordingEngine *>(    \
			recording.get());                                                  \
		ASSERT_NE(engine, nullptr);                                            \
		::utility::testing::EngineContract::checkRecordingReentrancy(*engine); \
	}
// NOLINTEND
