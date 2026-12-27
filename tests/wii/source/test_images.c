#include "check.h"
#include "quarters_png.h"
#include "odd_png.h"
#include "palette4_png.h"
#include "deep16_png.h"

static ML_Image image;
static ML_Sprite sprite;
static ML_Background background;

// The middle of each quarter of quarters.png and odd.png, drawn in this rectangle
static void checkQuarters(int x, int y, int width, int height)
{
	CHECK_PIXEL(x + width / 4, y + height / 4, 0xFF0000);
	CHECK_PIXEL(x + width * 3 / 4, y + height / 4, 0x00FF00);
	CHECK_PIXEL(x + width / 4, y + height * 3 / 4, 0x0000FF);
	CHECK_PIXEL(x + width * 3 / 4, y + height * 3 / 4, 0xFFFFFF);
	CHECK_PIXEL(x - 2, y + height / 2, 0);
	CHECK_PIXEL(x + width + 2, y + height / 4, 0);
	CHECK_PIXEL(x + width / 4, y - 2, 0);
	CHECK_PIXEL(x + width / 4, y + height + 2, 0);
}

TEST(sprite)
{
	CHECK(ML_LoadSpriteFromBuffer(&image, &sprite, quarters_png, 100, 100));
	ML_DrawSprite(&sprite);
	checkQuarters(100, 100, 16, 16);
	ML_Refresh();
	ML_DeleteImage(&image);
}

TEST(sprite_from_file)
{
	CHECK(ML_LoadSpriteFromFile(&image, &sprite, "/quarters.png", 100, 100));
	ML_DrawSprite(&sprite);
	checkQuarters(100, 100, 16, 16);
	ML_Refresh();
	ML_DeleteImage(&image);
	CHECK(!ML_LoadSpriteFromFile(&image, &sprite, "/missing.png", 0, 0));
}

TEST(sprite_scale)
{
	ML_LoadSpriteFromBuffer(&image, &sprite, quarters_png, 100, 100);
	ML_SetSpriteScale(&sprite, 2, 3);
	ML_DrawSprite(&sprite);
	checkQuarters(100, 100, 32, 48);
	ML_Refresh();
	ML_DeleteImage(&image);
}

TEST(tile_scale)
{
	ML_LoadSpriteFromBuffer(&image, &sprite, quarters_png, 100, 100);
	ML_InitTile(&sprite, 8, 8);
	ML_SetSpriteScale(&sprite, 4, 4);
	ML_DrawTile(&sprite, 200, 200, 2);
	CHECK_PIXEL(204, 204, 0x0000FF);
	CHECK_PIXEL(228, 228, 0x0000FF);
	CHECK_PIXEL(234, 216, 0);
	CHECK_PIXEL(196, 216, 0);
	ML_Refresh();
	ML_DeleteImage(&image);
}

TEST(sprite_size)
{
	ML_LoadSpriteFromBuffer(&image, &sprite, quarters_png, 100, 100);
	ML_SetSpriteSize(&sprite, 40, 24);
	ML_DrawSprite(&sprite);
	checkQuarters(100, 100, 40, 24);
	ML_Refresh();
	ML_DeleteImage(&image);
}

TEST(background)
{
	CHECK(ML_LoadBackgroundFromBuffer(&image, &background, quarters_png, 0, 0));
	ML_SetBackgroundSize(&background, 32, 32);
	ML_SetBackgroundScale(&background, 4, 2);
	ML_DrawBackground(&background);
	CHECK_PIXEL(4, 4, 0xFF0000);
	CHECK_PIXEL(124, 60, 0xFFFFFF);
	CHECK_PIXEL(132, 32, 0);
	CHECK_PIXEL(64, 68, 0);
	ML_Refresh();
	ML_DeleteImage(&image);
}

TEST(odd_size)
{
	CHECK(ML_LoadSpriteFromBuffer(&image, &sprite, odd_png, 100, 100));
	CHECK_EQUAL(image.width, 10);
	CHECK_EQUAL(image.height, 6);
	CHECK_EQUAL(ML_GetPixelColor(&image, 9, 0), 0x00FF00FF);
	CHECK_EQUAL(ML_GetPixelColor(&image, 9, 5), 0xFFFFFFFF);
	ML_SetSpriteScale(&sprite, 4, 4);
	ML_DrawSprite(&sprite);
	checkQuarters(100, 100, 40, 24);
	ML_Refresh();
	ML_DeleteImage(&image);
}

TEST(bit_depths)
{
	CHECK(ML_LoadSpriteFromBuffer(&image, &sprite, palette4_png, 100, 100));
	ML_DrawSprite(&sprite);
	CHECK_PIXEL(102, 104, 0x00FF00);
	CHECK_PIXEL(106, 104, 0x0000FF);
	ML_Refresh();
	ML_DeleteImage(&image);
	CHECK(ML_LoadSpriteFromBuffer(&image, &sprite, deep16_png, 100, 100));
	ML_DrawSprite(&sprite);
	CHECK_PIXEL(104, 104, 0xFF0000);
	ML_Refresh();
	ML_DeleteImage(&image);
}

TEST(invalid_image)
{
	static const u8 nothing[64];
	CHECK(!ML_LoadSpriteFromBuffer(&image, &sprite, nothing, 0, 0));
}

TEST(fade_in_sprite)
{
	ML_LoadSpriteFromBuffer(&image, &sprite, quarters_png, 100, 100);
	ML_SetSpriteAlpha(&sprite, 0);
	ML_DrawSprite(&sprite);
	CHECK_PIXEL(104, 104, 0);
	ML_SetSpriteAlpha(&sprite, 255);
	ML_DrawSprite(&sprite);
	CHECK_PIXEL(104, 104, 0xFF0000);
	ML_Refresh();
	ML_DeleteImage(&image);
}
