#include <MLlib.h>

/**
* \file
* \brief This file contains font functions.
*/

/*				CREDITS
 * This file is mainly the work of Armin Tamzarian who made FreeTypeGX and Metaphrasis.
 * I just ported his library from C++ to C and added some things here and there. :)
 * I adapted it to the MLlib.
 */

static FT_Library ftLibrary;

// NULL if the font doesn't have the character
static ftgxCharData *_findCharData(ML_Font *font, wchar_t charCode)
{
	ftMap *s = _findTexInFtMap(font, charCode);
	return s != NULL ? &s->charData : NULL;
}

bool ML_InitFont()
{
	int status = 1;

	if(!getTTF())
	{
		FT_Error error = FT_Init_FreeType(&ftLibrary);
		if(error)
		{
			status--;
		}
	}

	if(status == 1)
	{
		setTTF(TRUE);
	}

	return status;
}

void ML_QuitFont()
{
	if(getTTF())
	{
		FT_Done_FreeType(ftLibrary);
		setTTF(FALSE);
	}
}

void ML_DeleteFont(ML_Font *font)
{
	if(!font->ftFace) return; // not loaded

	GX_DrawDone();
	GX_Flush();
	
	ftMap *s, *next;

	for(s = font->fontData; s != NULL; s = next)
	{
		next = s->hh.next;
		HASH_DEL(font->fontData, s);
		free(s->charData.glyphDataTexture);
		free(s);
	}
	
	FT_Done_Face(font->ftFace);
	font->ftFace = NULL;
	free(font->fileData);
	font->fileData = NULL;
}

bool ML_LoadFontFromFile(ML_Font *font, const char *filename, FT_UInt pointSize)
{
	return _loadFont(font, filename, NULL, 0, pointSize, 1);
}

bool ML_LoadFontFromBuffer(ML_Font *font, const uint8_t *filename, FT_Long bufferSize, FT_UInt pointSize)
{
	return _loadFont(font, NULL, filename, bufferSize, pointSize, 0);
}

bool _loadFont(ML_Font *font, const char *filename, const uint8_t* buffer, FT_Long bufferSize, FT_UInt pointSize, bool fat)
{
	if(!getTTF())
	{
		ML_InitFont();
	}
	font->fontData = NULL;
	font->fileData = NULL;
	font->ftFace = NULL;

	font->ftPointSize = pointSize;

	FT_Error error;

	if(!fat) // from buffer
		error = FT_New_Memory_Face(ftLibrary, (FT_Byte *)buffer, bufferSize, 0, &font->ftFace);
	else // from file
	{
		FILE *fp = fopen(filename, "rb");
		if(fp == NULL) return 0;

		fseek(fp, 0, SEEK_END);  // Obtient la taille du fichier
		long size = ftell(fp);
		rewind(fp);

		char *ftBuffer = (char *)malloc(size);
		if(ftBuffer ==  NULL)
		{
			fclose(fp);
			return 0;
		}

		size_t bytesRead = fread(ftBuffer, 1, size, fp);
		fclose(fp);
		if(bytesRead != (size_t)size)
		{
			free(ftBuffer);
			return 0;
		}

		error = FT_New_Memory_Face(ftLibrary, (FT_Byte *)ftBuffer, size, 0, &font->ftFace);

		// FreeType reads it as long as the face exists
		font->fileData = (u8 *)ftBuffer;
	}

	if(error)
	{
		font->ftFace = NULL;
		free(font->fileData);
		font->fileData = NULL;
		return false;
	}

	FT_Set_Pixel_Sizes(font->ftFace, 0, font->ftPointSize);

	font->ftSlot = font->ftFace->glyph;
	font->ftKerningEnabled = FT_HAS_KERNING(font->ftFace);
	
	font->ftAscender = font->ftPointSize * font->ftFace->ascender / font->ftFace->units_per_EM;
	font->ftDescender = font->ftPointSize * font->ftFace->descender / font->ftFace->units_per_EM;

	font->alpha = 255;
	font->color = (GXColor){0xff, 0xff, 0xff, 0xff};
	font->angle = 0;
	font->flipX = 0;
	font->flipY = 0;
	font->style = FONT_DEFAULT;

	FreeTypeGX_cacheGlyphDataComplete(font);

	return true;
}

// originally FreeTypeGX::drawText();
u16 ML_DrawText(ML_Font *font, int x, int y, char *text, ...)
{	
	char buffer[1024];
	
	bool draw = false;

	va_list argp;
	va_start(argp, text);
	int length = vsnprintf(buffer, sizeof(buffer), text, argp);
	va_end(argp);
	if(length < 0) return 0;

	uint16_t strLength = length < (int)sizeof(buffer) ? length : (int)sizeof(buffer) - 1;

	wchar_t *wText = malloc(sizeof(wchar_t) * (strLength + 1));

	if(wText)
		 FreeTypeGX_charToWideChar(buffer, wText);
	else return 0;
	
	strLength = wcslen(wText);
	
	u16 newLineHeight = FreeTypeGX_getHeight(font, wText) + (font->ftPointSize >> 4 > 0 ? font->ftPointSize >> 4 : 1);
	
	uint16_t x_pos = x, y_pos = y, printed = 0;
	uint16_t x_offset = 0, y_offset = 0;
	uint16_t i = 0;
	GXTexObj glyphTexture;
	FT_Vector pairDelta;
	ftgxCharData* prevData = NULL; // for kerning

	GXColor colorTemp = font->color;

	if(font->style & FONT_JUSTIFY_MASK)
		x_offset = FreeTypeGX_getStyleOffsetWidth(FreeTypeGX_getWidth(font, wText), font->style);
	
	if(font->style & FONT_ALIGN_MASK)
		y_offset = FreeTypeGX_getStyleOffsetHeight(font->ftAscender, font->ftDescender, font->style);

	while(wText[i])
	{
		switch(wText[i])
		{
			case L'#': // is there a special key ?
				switch(wText[i+1])
				{ // we look at the next char
					case L'c':
						switch(wText[i+2])
						{
							case L'0': // white
								colorTemp = (GXColor){0xff, 0xff, 0xff, 0xff};
								i++;
								break;
							case L'1': // red
								colorTemp = (GXColor){0xff, 0x00, 0x00, 0xff};
								i++;
								break;
							case L'2': // green
								colorTemp = (GXColor){0x00, 0xff, 0x00, 0xff};
								i++;
								break;
							case L'3': // deep-blue
								colorTemp = (GXColor){0x00, 0x00, 0xa0, 0xff};
								i++;
								break;
							case L'4': // purple
								colorTemp = (GXColor){0x80, 0x00, 0x80, 0xff};
								i++;
								break;
							case L'5': // light-blue
								colorTemp = (GXColor){0x00, 0x00, 0xff, 0xff};
								i++;
								break;
							case L'6': // yellow
								colorTemp = (GXColor){0xff, 0xff, 0x00, 0xff};
								i++;
								break;
							case L'7': // grey
								colorTemp = (GXColor){0xc0, 0xc0, 0xc0, 0xff};
								i++;
								break;
							case L'8': // dark-gray
								colorTemp = (GXColor){0x80, 0x80, 0x80, 0xff};
								i++;
								break;
							case L'9': // black
								colorTemp = (GXColor){0x00, 0x00, 0x00, 0xff};
								i++;
								break;
							default:
								colorTemp = font->color;
								break;
						}
						i++;
						draw = false;
						break;
					case L'n': // jump line
							x_pos = x;
							y_pos += newLineHeight;
							prevData = NULL;
							i++;
							draw = false;
						break;
					case L't': // tabulation
							x_pos += 12*3;
							prevData = NULL;
							i++;
							draw = false;
						break;
					default: // if nothing then we draw it !
						draw = true;
						break;	
				} // finished looking at the next char
				break; 
			default: // if no special key, we draw
				draw = true;
				break;
		}
		
		if(draw)
		{
			ftgxCharData* glyphData = _findCharData(font, wText[i]);

			if(glyphData != NULL)
			{
				if(font->ftKerningEnabled && prevData != NULL)
				{
					FT_Get_Kerning(font->ftFace, prevData->glyphIndex, glyphData->glyphIndex, FT_KERNING_DEFAULT, &pairDelta);
					x_pos += pairDelta.x >> 6;
				}
				prevData = glyphData;

				GX_InitTexObj(&glyphTexture, glyphData->glyphDataTexture, glyphData->textureWidth, glyphData->textureHeight, GX_TF_RGBA8, GX_CLAMP, GX_CLAMP, GX_FALSE);
				if(!getAA())
					GX_InitTexObjLOD(&glyphTexture, GX_NEAR, GX_NEAR, 0.0f, 0.0f, 0.0f, 0, 0, GX_ANISO_1);		
				FreeTypeGX_copyTextureToFramebuffer(&glyphTexture, x_pos - x_offset, y_pos - glyphData->renderOffsetY - y_offset, glyphData->textureWidth, glyphData->textureHeight, colorTemp, font->alpha, 1, 1, font->angle, font->flipX, font->flipY);
				x_pos += glyphData->glyphAdvanceX;
				
				if(font->style & FONT_STYLE_MASK)
				{
					GXColor color = font->color;
					font->color = colorTemp;
					FreeTypeGX_drawTextFeature(font, x_pos - glyphData->glyphAdvanceX, y_pos - y_offset, FreeTypeGX_getWidthEx(font, wText, i), font->style);
					font->color = color;
				}
				
				printed++;
			}
		}
		
		i++;
	}

	free(wText);

	return printed;
}

ML_TextInfo ML_GetTextInfo(ML_Font* font, char* text, ...)
{
	ML_TextInfo textinfo = { 0, 0, 0 };
	
	char buffer[1024];
	
	bool draw = false;
	
	va_list argp;
	va_start(argp, text);
	int length = vsnprintf(buffer, sizeof(buffer), text, argp);
	va_end(argp);
	if(length < 0) return textinfo;
	
	uint16_t strLength = length < (int)sizeof(buffer) ? length : (int)sizeof(buffer) - 1;
	
	wchar_t *wText = malloc(sizeof(wchar_t) * (strLength + 1));
	
	if(wText)
		FreeTypeGX_charToWideChar(buffer, wText);
	else return textinfo;
	
	strLength = wcslen(wText);
	
	u16 newLineHeight = FreeTypeGX_getHeight(font, wText) + (font->ftPointSize >> 4 > 0 ? font->ftPointSize >> 4 : 1);
	
	uint16_t x = 0, y = 0;
	uint16_t x_pos = x, y_pos = y, printed = 0;
	uint16_t x_offset = 0, y_offset = 0;
	uint16_t i = 0;
	FT_Vector pairDelta;
	ftgxCharData* prevData = NULL; // for kerning
	
	if(font->style & FONT_JUSTIFY_MASK)
		x_offset = FreeTypeGX_getStyleOffsetWidth(FreeTypeGX_getWidth(font, wText), font->style);
	
	if(font->style & FONT_ALIGN_MASK)
		y_offset = FreeTypeGX_getStyleOffsetHeight(font->ftAscender, font->ftDescender, font->style);
	
	while(wText[i])
	{
		if(wText[i] == L'#')
		{
			if(wText[i+1] == L'n')
			{
				if (x_pos - x > textinfo.width) textinfo.width = x_pos - x;
				x_pos = x;
				y_pos += newLineHeight;
				prevData = NULL;
				i++;
				draw = FALSE;
			}
			else if(wText[i+1] == L't')
			{
				x_pos+= 12*3;
				prevData = NULL;
				i++;
				draw = FALSE;
			}
			else if(wText[i+1] == L'c')
			{
				if(wText[i+2] >= L'0' && wText[i+2] <= L'9') i++;
				i++;
				draw = FALSE;
			}
			else draw = true;
		}
		else draw = TRUE;
		
		if(draw)
		{
			ftgxCharData* glyphData = _findCharData(font, wText[i]);
			
			if(glyphData != NULL)
			{
				if(font->ftKerningEnabled && prevData != NULL)
				{
					FT_Get_Kerning(font->ftFace, prevData->glyphIndex, glyphData->glyphIndex, FT_KERNING_DEFAULT, &pairDelta);
					x_pos += pairDelta.x >> 6;
				}
				prevData = glyphData;
				
				x_pos += glyphData->glyphAdvanceX;
				
				printed++;
			}
		}
		
		i++;
	}
	
	free(wText);
	
	if (x_pos - x > textinfo.width) textinfo.width = x_pos -x;
	textinfo.height = y_pos - y + newLineHeight;
	textinfo.printed = printed;
	
	return textinfo;
}

bool FreeTypeGX_cacheGlyphData(ML_Font *font, wchar_t charCode)
{
	FT_UInt gIndex;
	uint16_t textureWidth = 0, textureHeight = 0;

	gIndex = FT_Get_Char_Index(font->ftFace, charCode);
	if (!FT_Load_Glyph(font->ftFace, gIndex, FT_LOAD_DEFAULT | FT_LOAD_RENDER))
	{
		if(font->ftSlot->format == FT_GLYPH_FORMAT_BITMAP)
		{
			FT_Bitmap *glyphBitmap = &font->ftSlot->bitmap;

			textureWidth = FreeTypeGX_adjustTextureWidth(glyphBitmap->width);
			textureHeight = FreeTypeGX_adjustTextureHeight(glyphBitmap->rows);

			ftgxCharData charData = {
				font->ftSlot->advance.x >> 6,
				gIndex,
				textureWidth,
				textureHeight,
				font->ftSlot->bitmap_top,
				font->ftSlot->bitmap_top,
				textureHeight - font->ftSlot->bitmap_top,
				NULL
			};
			FreeTypeGX_loadGlyphData(glyphBitmap, &charData);
			if(charData.glyphDataTexture == NULL) return false;

			_addTexToFtMap(font, charCode, charData);

			return _findTexInFtMap(font, charCode) != NULL;
		}
	}

	return false;
}

uint16_t FreeTypeGX_cacheGlyphDataComplete(ML_Font *font)
{
	uint16_t i = 0;
	FT_UInt gIndex;
	FT_ULong charCode = FT_Get_First_Char(font->ftFace, &gIndex);

	while (gIndex != 0)
	{
		if(FreeTypeGX_cacheGlyphData(font, charCode) != 0) {
			i++;
		}

		charCode = FT_Get_Next_Char(font->ftFace, charCode, &gIndex);
	}

	return i;
}

void FreeTypeGX_loadGlyphData(FT_Bitmap *bmp, ftgxCharData *charData)
{
	uint32_t *glyphData = (uint32_t *)(memalign(32, charData->textureWidth * charData->textureHeight * 4));
	if(glyphData == NULL)
	{
		charData->glyphDataTexture = NULL;
		return;
	}
	memset(glyphData, 0x00, charData->textureWidth * charData->textureHeight * 4);
	
	uint8_t *src = (uint8_t *)bmp->buffer;
	uint16_t imagePosY = 0, imagePosX = 0;
	uint32_t *dest = glyphData, *ptr = dest;

	for(imagePosY = 0; imagePosY < bmp->rows; imagePosY++) 
	{
		for(imagePosX = 0; imagePosX < bmp->width; imagePosX++) 
		{
			*ptr++ = EXPLODE_UINT8_TO_UINT32(*src);
			src++;
		}
		ptr = dest += charData->textureWidth;
	}

	charData->glyphDataTexture = Metaphrasis_convertBufferToRGBA8(glyphData, charData->textureWidth, charData->textureHeight);

	free(glyphData);
}

void FreeTypeGX_drawTextFeature(ML_Font *font, int16_t x, int16_t y, uint16_t width, uint16_t format)
{		
	uint16_t featureHeight = font->ftPointSize >> 4 > 0 ? font->ftPointSize >> 4 : 1;
	
	if(format & FONT_STYLE_UNDERLINE)
		FreeTypeGX_copyFeatureToFramebuffer(width, featureHeight, x, y + 1, font->color, font->alpha);

	if(format & FONT_STYLE_STRIKE)
		FreeTypeGX_copyFeatureToFramebuffer(width, featureHeight, x, y - (font->ftAscender >> 2), font->color, font->alpha);
}


uint16_t FreeTypeGX_adjustTextureWidth(uint16_t textureWidth) {
	return textureWidth % 4 == 0 ? textureWidth : 4 + textureWidth - (textureWidth % 4); }

uint16_t FreeTypeGX_adjustTextureHeight(uint16_t textureHeight) {
	return textureHeight % 4 == 0 ? textureHeight : 4 + textureHeight - (textureHeight % 4); }

void FreeTypeGX_charToWideChar(char* strChar, wchar_t *strWChar)
{
	int bt = mbstowcs(strWChar, strChar, strlen(strChar));
	if (bt > 0) // -1 on an invalid sequence
	{
		strWChar[bt] = (wchar_t)'\0';
		return;
	}
	
	char *tempSrc = strChar;
	wchar_t *tempDest = strWChar;
	while((*tempDest++ = *tempSrc++));
}

uint32_t* Metaphrasis_convertBufferToRGBA8(uint32_t* rgbaBuffer, uint16_t bufferWidth, uint16_t bufferHeight)
{
	uint32_t bufferSize = (bufferWidth * bufferHeight) << 2;
	uint32_t* dataBufferRGBA8 = (uint32_t *)memalign(32, bufferSize);
	if(dataBufferRGBA8 == NULL) return NULL;
	memset(dataBufferRGBA8, 0x00, bufferSize);

	uint8_t *src = (uint8_t *)rgbaBuffer;
	uint8_t *dst = (uint8_t *)dataBufferRGBA8;

	uint16_t block = 0, i = 0;
	uint32_t c = 0, blockWid = 0;

	for(block = 0; block < bufferHeight; block += 4) {
		for(i = 0; i < bufferWidth; i += 4) {
            for (c = 0; c < 4; c++) {
				blockWid = (((block + c) * bufferWidth) + i) << 2 ;

				*dst++ = src[blockWid + 3];  // ar = 0
				*dst++ = src[blockWid + 0];
				*dst++ = src[blockWid + 7];  // ar = 1
				*dst++ = src[blockWid + 4];
				*dst++ = src[blockWid + 11]; // ar = 2
				*dst++ = src[blockWid + 8];
				*dst++ = src[blockWid + 15]; // ar = 3
				*dst++ = src[blockWid + 12];
            }
            for (c = 0; c < 4; c++) {
				blockWid = (((block + c) * bufferWidth) + i ) << 2 ;

				*dst++ = src[blockWid + 1];  // gb = 0
				*dst++ = src[blockWid + 2];
				*dst++ = src[blockWid + 5];  // gb = 1
				*dst++ = src[blockWid + 6];
				*dst++ = src[blockWid + 9];  // gb = 2
				*dst++ = src[blockWid + 10];
				*dst++ = src[blockWid + 13]; // gb = 3
				*dst++ = src[blockWid + 14];
            }
		}
	}
	DCFlushRange(dataBufferRGBA8, bufferSize);

	return dataBufferRGBA8;
}

uint16_t FreeTypeGX_getWidth(ML_Font *font, const wchar_t *text)
{
	uint16_t strWidth = 0, maxWidth = 0;
	FT_Vector pairDelta;
	int i = 0;
	ftgxCharData* prevData = NULL; // for kerning

	while(text[i])
	{
		if(text[i] == L'#') // control codes, as parsed by ML_DrawText
		{
			if(text[i+1] == L'c')
			{
				i += (text[i+2] >= L'0' && text[i+2] <= L'9') ? 3 : 2;
				continue;
			}
			if(text[i+1] == L'n')
			{
				if(strWidth > maxWidth) maxWidth = strWidth;
				strWidth = 0;
				prevData = NULL;
				i += 2;
				continue;
			}
			if(text[i+1] == L't')
			{
				strWidth += 12*3;
				prevData = NULL;
				i += 2;
				continue;
			}
		}

		ftgxCharData* glyphData = _findCharData(font, text[i]);

		if(glyphData != NULL)
		{
			if(font->ftKerningEnabled && prevData != NULL)
			{
				FT_Get_Kerning(font->ftFace, prevData->glyphIndex, glyphData->glyphIndex, FT_KERNING_DEFAULT, &pairDelta);
				strWidth += pairDelta.x >> 6;
			}
			prevData = glyphData;

			strWidth += glyphData->glyphAdvanceX;
		}
		i++;
	}

	return strWidth > maxWidth ? strWidth : maxWidth;
}

uint16_t FreeTypeGX_getWidthEx(ML_Font *font, const wchar_t *text, int i)
{
	uint16_t strWidth = 0;
	FT_Vector pairDelta;

	ftgxCharData* glyphData = _findCharData(font, text[i]);

	if(glyphData != NULL)
	{
		if(font->ftKerningEnabled && (i > 0))
		{
			FT_Get_Kerning(font->ftFace, glyphData->glyphIndex, glyphData->glyphIndex, FT_KERNING_DEFAULT, &pairDelta);
			strWidth += pairDelta.x >> 6;
		}

		strWidth += glyphData->glyphAdvanceX;
	}

	return strWidth+1;
}

uint16_t FreeTypeGX_getHeight(ML_Font *font, const wchar_t *text)
{
	int16_t strMax = 0, strMin = 0;
	int i = 0;

	while(text[i])
	{
		ftgxCharData* glyphData = _findCharData(font, text[i]);

		if(glyphData != NULL)
		{
			// these fields can hold negative values
			strMax = (int16_t)glyphData->renderOffsetMax > strMax ? (int16_t)glyphData->renderOffsetMax : strMax;
			strMin = (int16_t)glyphData->renderOffsetMin > strMin ? (int16_t)glyphData->renderOffsetMin : strMin;
		}
		i++;
	}

	return strMax + strMin;
}

uint16_t FreeTypeGX_getStyleOffsetWidth(uint16_t width, uint16_t format)
{
	switch(format & FONT_JUSTIFY_MASK) 
	{
		case FONT_JUSTIFY_LEFT:
			return 0;
		case FONT_JUSTIFY_CENTER:
			return width >> 1;
		case FONT_JUSTIFY_RIGHT:
			return width;
		default:
			return 0;
	}
}

uint16_t FreeTypeGX_getStyleOffsetHeight(FT_Short ftAscender, FT_Short ftDescender, uint16_t format)
{
	switch(format & FONT_ALIGN_MASK)
	{
		case FONT_ALIGN_TOP:
			return -ftAscender;
		case FONT_ALIGN_MIDDLE:
			return -(ftDescender + ftAscender) >> 1;
		case FONT_ALIGN_BOTTOM:
			return ftDescender;
		default:
			return 0;
	}
}

ftMap *_findTexInFtMap(ML_Font *font, wchar_t charCode)
{
	ftMap *s;
	HASH_FIND(hh, font->fontData, &charCode, sizeof(wchar_t), s);  /* s: output pointer */
	return s;
}


void _addTexToFtMap(ML_Font *font, wchar_t charCode, ftgxCharData charData)
{
    ftMap *s;
    s = malloc(sizeof(ftMap));
    if(s == NULL)
    {
        free(charData.glyphDataTexture);
        return;
    }
    s->id = charCode;
    s->charData = charData;
    HASH_ADD(hh, font->fontData, id, sizeof(wchar_t), s);
}

