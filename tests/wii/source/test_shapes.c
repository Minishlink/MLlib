#include "check.h"

TEST(rectangle)
{
	ML_DrawRect(100, 100, 50, 50, 0xFF8000FF, true);
	CHECK_PIXEL(125, 125, 0xFF8000);
	CHECK_PIXEL(90, 125, 0);
	CHECK_PIXEL(160, 125, 0);
}

TEST(circle_outline)
{
	int angle;
	ML_DrawCircle(300, 200, 100, 0xFFFFFFFF, false);
	// The last side, between 350 and 360 degrees
	for(angle = 352; angle <= 358; angle += 3)
	{
		int x, y, lit = 0;
		float radians = angle * M_PI / 180;
		for(x = -2; x <= 2; x++)
			for(y = -2; y <= 2; y++)
				if(pixel(300 + 100 * cosf(radians) + x, 200 + 100 * sinf(radians) + y)) lit++;
		CHECK(lit > 0);
	}
}
