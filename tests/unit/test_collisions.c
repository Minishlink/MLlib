#include "../test.h"
#include "fakes.h"

TEST(rectangles)
{
	CHECK(ML_IsCollisionRectRect(0, 0, 10, 10, 5, 5, 10, 10));
	CHECK(!ML_IsCollisionRectRect(0, 0, 10, 10, 20, 0, 10, 10));
	CHECK(!ML_IsCollisionRectRect(0, 0, 10, 10, 0, 20, 10, 10));
}

TEST(circles)
{
	CHECK(ML_IsCollisionCircleCircle(0, 0, 10, 15, 0, 10));
	CHECK(!ML_IsCollisionCircleCircle(0, 0, 10, 15, 15, 10));
}
