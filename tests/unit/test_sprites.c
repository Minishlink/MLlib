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
