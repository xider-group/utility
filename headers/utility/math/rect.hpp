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

namespace utility::math
{

	/**
	 * @brief Axis-aligned rectangle in 2D space.
	 *
	 * Stores the origin corner and extent. Units follow the caller's coordinate
	 * space; equality compares all four components exactly.
	 */
	struct RectF {
		float x { 0.0f };		  ///< Rectangle origin along X.
		float y { 0.0f };		  ///< Rectangle origin along Y.
		float width { 0.0f };	  ///< Rectangle width.
		float height { 0.0f };	  ///< Rectangle height.

		/**
		 * @brief Equality operator.
		 * @param other The other rectangle to compare with.
		 * @return True when both rectangles have identical components.
		 */
		bool operator==(const RectF &other) const
		{
			return x == other.x && y == other.y && width == other.width
				&& height == other.height;
		}

		/**
		 * @brief Inequality operator.
		 * @param other The other rectangle to compare with.
		 * @return True when the rectangles differ.
		 */
		bool operator!=(const RectF &other) const
		{
			return !(*this == other);
		}
	};

}	 // namespace utility::math
