#ifndef DEF_CHECK_H
#define DEF_CHECK_H

#include <MLlib.h>
#include "../../test.h"

// Color of a pixel drawn since the last ML_Refresh, as 0xRRGGBB. In the pixels of the EFB, like drawing functions
u32 pixel(int x, int y);

#define CHECK_PIXEL(x, y, expected) \
	do { \
		u32 color_ = pixel(x, y); \
		if(color_ != (expected)) reportFailure(__FILE__, __LINE__, "pixel (%d, %d) is %06x, not %06x", (int)(x), (int)(y), (unsigned)color_, (unsigned)(expected)); \
	} while(0)

#endif
