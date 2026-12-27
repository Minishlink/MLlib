#include "../test.h"
#include "fakes.h"

TEST(random_range)
{
	int i;
	for(i = 0; i < 1000; i++)
	{
		int number = ML_Rand(5, 10);
		CHECK(number >= 5 && number < 10);
		if(number < 5 || number >= 10) break;
	}
	CHECK_EQUAL(ML_Rand(7, 7), 7);
	CHECK_EQUAL(ML_Rand(7, 3), 7);
}
