#include "../test.h"
#include "fakes.h"

static ML_Image image;

static ML_Sprite textSprite(void)
{
	ML_Sprite sprite;
	_initSprite(&sprite);
	sprite.image = &image;
	sprite.width = 128;
	sprite.height = 128;
	sprite.tiled = true;
	sprite.tileWidth = 8;
	sprite.tileHeight = 16;
	return sprite;
}

TEST(transparent_sprite_can_fade_in)
{
	ML_Sprite sprite = textSprite();
	sprite.alpha = 0;
	CHECK(!ML_IsSpriteVisible(&sprite));
	CHECK(sprite.visible);
	sprite.alpha = 10;
	CHECK(ML_IsSpriteVisible(&sprite));
}

TEST(velocity)
{
	ML_Sprite sprite = textSprite();
	ML_SetSpriteVelocity(&sprite, 3, 4);
	CHECK_EQUAL(sprite.dx, 3);
	CHECK_EQUAL(sprite.dy, 4);
	CHECK_EQUAL(sprite.x, 0);
}

static u8 data[16*16*4] __attribute__((aligned(32)));
static ML_Image pixels;

// Fully transparent image with a single opaque pixel
static ML_Sprite pixelSprite(int x, int y)
{
	pixels.data = data;
	pixels.width = 16;
	pixels.height = 16;
	memset(data, 0, sizeof data);
	ML_SetPixelColor(&pixels, x, y, 0xFFFFFFFF);

	ML_Sprite sprite;
	_initSprite(&sprite);
	sprite.image = &pixels;
	sprite.width = sprite.height = sprite.tileWidth = sprite.tileHeight = 16;
	return sprite;
}

static bool pointed(const ML_Sprite *sprite, int x, int y)
{
	fakeWiimotes[0].ir.x = x;
	fakeWiimotes[0].ir.y = y;
	Wiimote[0].IR.X = x;
	Wiimote[0].IR.Y = y;
	return ML_IsWiimoteInSpriteEx(0, sprite);
}

TEST(pixel_detection_with_scale)
{
	ML_Sprite sprite = pixelSprite(10, 6);
	sprite.scaleX = sprite.scaleY = 2;
	CHECK(pointed(&sprite, 21, 13));
	CHECK(!pointed(&sprite, 10, 6));
	CHECK(!pointed(&sprite, 32, 13));

	ML_Sprite other = sprite;
	other.x = 1;
	CHECK(ML_IsCollisionEx(&sprite, &sprite));
	CHECK(ML_IsCollisionEx(&sprite, &other));
	other.x = 2;
	CHECK(!ML_IsCollisionEx(&sprite, &other));
}

TEST(pixel_detection_with_a_tile)
{
	ML_Sprite sprite = pixelSprite(11, 2);
	sprite.tiled = true;
	sprite.tileWidth = sprite.tileHeight = 8;
	CHECK(!pointed(&sprite, 3, 2));
	sprite.currentFrame = 1;
	CHECK(pointed(&sprite, 3, 2));
	CHECK(ML_IsCollisionEx(&sprite, &sprite));
}

TEST(pixel_detection_with_flip)
{
	ML_Sprite sprite = pixelSprite(2, 3);
	sprite.flipX = sprite.flipY = true;
	CHECK(pointed(&sprite, 13, 12));
	CHECK(!pointed(&sprite, 2, 3));

	ML_Sprite other = sprite;
	other.flipX = other.flipY = false;
	CHECK(!ML_IsCollisionEx(&sprite, &other));
}

TEST(text_after_a_line_break)
{
	ML_Sprite sprite = textSprite();
	ML_DrawSpriteText(&sprite, 100, 50, "a\nb");
	CHECK_EQUAL(drawnCount, 2);
	CHECK_EQUAL(drawn[1].x, 100);
	CHECK_EQUAL(drawn[1].y, 66);

	drawnCount = 0;
	ML_DrawSpriteTextBox(&sprite, 100, 50, 300, 300, "a\nb");
	CHECK_EQUAL(drawn[1].x, 100);
}

TEST(text_longer_than_the_buffer)
{
	static char longText[3001];
	memset(longText, 'a', 3000);

	ML_Sprite sprite = textSprite();
	sprite.tileWidth = sprite.tileHeight = 64;
	ML_DrawSpriteText(&sprite, 0, 0, "%s", longText);
	CHECK(drawnCount > 0);
}

TEST(text_ending_on_the_bottom_limit)
{
	ML_Sprite sprite = textSprite();
	ML_DrawSpriteTextBox(&sprite, 0, 0, 100, 16, "abc");
	CHECK_EQUAL(drawnCount, 3);
}

TEST(text_below_the_bottom_limit)
{
	ML_Sprite sprite = textSprite();
	ML_DrawSpriteTextBox(&sprite, 0, 0, 100, 20, "ab\ncd");
	CHECK_EQUAL(drawnCount, 2);
}

TEST(text_limit)
{
	ML_Sprite sprite = textSprite();
	char *text = malloc(3);
	strcpy(text, "ab");
	ML_DrawSpriteTextLimit(&sprite, 0, 0, text, 10);
	CHECK_EQUAL(drawnCount, 2);

	drawnCount = 0;
	ML_DrawSpriteTextLimit(&sprite, 0, 0, text, 1);
	CHECK_EQUAL(drawnCount, 1);
	free(text);
}

TEST(resize)
{
	ML_Sprite sprite = textSprite();
	ML_SetSpriteSize(&sprite, 40, 50);
	CHECK_EQUAL(sprite.tileWidth, 8);

	sprite.tiled = false;
	ML_SetSpriteSize(&sprite, 40, 50);
	CHECK_EQUAL(sprite.tileWidth, 40);
	CHECK_EQUAL(sprite.tileHeight, 50);
}
