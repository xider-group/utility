#include <utility/graphic/model.hpp>
#include <utility/math/matrix.hpp>
#include <utility/math/vector.hpp>

int main(void)
{
	utility::math::Vector3F point { 1.0f, 2.0f, 3.0f };
	utility::math::Matrix2x2F matrix { 4.0f, 7.0f, 2.0f, 6.0f };
	const auto inverse = utility::math::inverse(matrix);

	return point.x == 1.0f && inverse[0][0] != 0.0f ? 0 : 1;
}
