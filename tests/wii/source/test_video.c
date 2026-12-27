#include "check.h"

// Both framebuffers must show what was drawn once ML_Refresh returns
TEST(frame_is_complete)
{
	int i;
	for(i = 0; i < 4; i++)
	{
		ML_DrawRect(0, 0, 640, 480, i % 2 ? 0xFFFFFFFF : 0x000000FF, true);
		ML_Refresh();
		u32 *shown = VIDEO_GetCurrentFramebuffer();
		// The last pixels copied, as Y Cb Y Cr
		u32 luma = ((vu32*)shown)[(screenMode->xfbHeight - 2) * screenMode->fbWidth / 2 + 10] >> 24;
		CHECK(i % 2 ? luma > 200 : luma < 40);
	}
}

TEST(screenshot)
{
	FILE *file;
	u8 header[24] = {0};
	ML_DrawRect(0, 0, 640, 480, 0xFF0000FF, true);
	ML_Refresh();
	CHECK(ML_Screenshot("/shot.png"));
	file = fopen("/shot.png", "rb");
	CHECK(file != NULL);
	if(!file) return;
	fread(header, 1, sizeof header, file);
	fclose(file);
	CHECK_EQUAL(header[18] << 8 | header[19], screenMode->fbWidth);
	CHECK_EQUAL(header[22] << 8 | header[23], screenMode->xfbHeight);
	// It shows the last frame
	static ML_Image image;
	static ML_Sprite sprite;
	CHECK(ML_LoadSpriteFromFile(&image, &sprite, "/shot.png", 0, 0));
	if(image.data) CHECK((ML_GetPixelColor(&image, 320, 240) >> 24) > 200);
	ML_DeleteImage(&image);
}

TEST(debug_keeps_folder)
{
	char before[256] = "", after[256] = "";
	ML_InitFAT();
	chdir("/");
	getcwd(before, sizeof before);
	ML_Debug("test.txt");
	getcwd(after, sizeof after);
	CHECK(strcmp(before, after) == 0);
	FILE *file = fopen("/logs/test.txt", "rb");
	CHECK(file != NULL);
	if(file) fclose(file);
}

TEST(invalid_power_mode)
{
	ML_SetPowerMode(0);
	ML_DrawRect(100, 100, 50, 50, 0xFF8000FF, true);
	CHECK_PIXEL(125, 125, 0xFF8000);
}

TEST(matrix)
{
	Mtx a, b, product;
	guMtxTrans(a, 1, 2, 3);
	guMtxScale(b, 2, 2, 2);
	guMtxConcat(a, b, product);
	CHECK_EQUAL(product[0][3] * 10, 10);
	CHECK_EQUAL(product[1][3] * 10, 20);
	CHECK_EQUAL(product[2][3] * 10, 30);
	CHECK_EQUAL(product[2][2] * 10, 20);
}
