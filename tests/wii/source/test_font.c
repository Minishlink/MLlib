#include "check.h"
#include "font_ttf.h"

// At size 20, every character advances by 20 pixels and 'A' is a 16x16 square above the baseline

TEST(font_missing_character)
{
	ML_Font font;
	CHECK(ML_LoadFontFromBuffer(&font, font_ttf, font_ttf_size, 20));
	CHECK_EQUAL(ML_DrawText(&font, 100, 100, "AzA"), 2);
	CHECK_PIXEL(128, 108, 0xFFFFFF);
	CHECK_PIXEL(148, 108, 0);
	ML_DeleteFont(&font);
}

TEST(font_from_file)
{
	ML_Font font;
	ML_InitFAT();
	CHECK(ML_LoadFontFromFile(&font, "/font.ttf", 20));
	ML_DrawText(&font, 100, 100, "A");
	CHECK_PIXEL(108, 108, 0xFFFFFF);
	ML_DeleteFont(&font);
}

TEST(font_invalid)
{
	static const u8 zeros[16];
	ML_Font font;
	CHECK(!ML_LoadFontFromBuffer(&font, zeros, sizeof zeros, 20));
	ML_DeleteFont(&font);
}

TEST(font_long_text)
{
	static char text[3001];
	ML_Font font;
	memset(text, 'A', sizeof text - 1);
	CHECK(ML_LoadFontFromBuffer(&font, font_ttf, font_ttf_size, 20));
	CHECK_EQUAL(ML_GetTextInfo(&font, "%s", text).printed, 1023);
	CHECK_EQUAL(ML_DrawText(&font, 0, 100, "%s", text), 1023);
	ML_DeleteFont(&font);
}

TEST(font_line_height)
{
	ML_Font font;
	CHECK(ML_LoadFontFromBuffer(&font, font_ttf, font_ttf_size, 20));
	CHECK(ML_GetTextInfo(&font, "A'_").height >= 20);
	ML_DrawText(&font, 100, 100, "'A#nA");
	CHECK_PIXEL(128, 108, 0xFFFFFF);
	CHECK_PIXEL(108, 110, 0);
	CHECK_PIXEL(108, 125, 0xFFFFFF);
	ML_DeleteFont(&font);
}

TEST(font_centered_control_code)
{
	ML_Font font;
	CHECK(ML_LoadFontFromBuffer(&font, font_ttf, font_ttf_size, 20));
	font.style = FONT_JUSTIFY_CENTER | FONT_ALIGN_TOP;
	ML_DrawText(&font, 200, 100, "#c1A");
	CHECK_PIXEL(195, 108, 0xFF0000);
	CHECK_PIXEL(180, 108, 0);
	ML_DeleteFont(&font);
}

TEST(font_underline_color)
{
	ML_Font font;
	CHECK(ML_LoadFontFromBuffer(&font, font_ttf, font_ttf_size, 40));
	font.style = FONT_JUSTIFY_LEFT | FONT_ALIGN_TOP | FONT_UNDERLINE;
	ML_DrawText(&font, 100, 100, "#c1A");
	// The baseline is at y = 132
	CHECK_PIXEL(116, 133, 0xFF0000);
	ML_DeleteFont(&font);
}

TEST(font_smooth_edges)
{
	ML_Font font;
	// 'A' is 15.2 pixels wide, so its last column is covered by a fifth
	CHECK(ML_LoadFontFromBuffer(&font, font_ttf, font_ttf_size, 19));
	ML_DrawText(&font, 100, 100, "A");
	CHECK_PIXEL(114, 108, 0xFFFFFF);
	u32 edge = pixel(115, 108) & 0xFF;
	CHECK(edge > 40 && edge < 62);
	ML_DeleteFont(&font);
}
