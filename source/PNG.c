#include <MLlib.h>

/*			CREDITS
 * This file is the work of Chaosteil and Feesh! who made libwiisprite, a part was made by Dhewg/
 */

// Everything to free, also when libpng jumps back after an error
typedef struct {
	png_structp png;
	png_infop info;
	png_bytep *rows;
	const u8 *buffer; // When it isn't read from a file
} PngReader;

static void readBuffer(png_structp png, png_bytep data, png_size_t length)
{
	PngReader *reader = png_get_io_ptr(png);
	memcpy(data, reader->buffer, length);
	reader->buffer += length;
}

// Rows of ARGB pixels, or RGB without alpha, to blocks of 4x4: first alpha and red, then green and blue.
// Blocks on the edges repeat the last pixels if the size isn't a multiple of 4
static void convertRows(png_bytep *rows, bool hasAlpha, ML_Image *image)
{
	u32 x, y, i;
	u8 *d = image->data;
	
	for(y = 0; y < image->height; y += 4)
	{
		for(x = 0; x < image->width; x += 4, d += 64)
		{
			for(i = 0; i < 16; i++)
			{
				u32 column = x + i%4 < image->width ? x + i%4 : image->width - 1;
				u32 row = y + i/4 < image->height ? y + i/4 : image->height - 1;
				u8 *s = &rows[row][column * (hasAlpha ? 4 : 3)];
				d[i*2] = hasAlpha ? *s++ : 0xff;
				d[i*2 + 1] = s[0];
				d[i*2 + 32] = s[1];
				d[i*2 + 33] = s[2];
			}
		}
	}
}

static bool readImage(PngReader *reader, FILE *fp, ML_Image *image)
{
	u32 y, rowbytes;
	png_byte color_type;
	
	reader->png = png_create_read_struct(PNG_LIBPNG_VER_STRING, NULL, NULL, NULL);
	if(!reader->png) return 0;
	
	reader->info = png_create_info_struct(reader->png);
	if(!reader->info) return 0;
	
	if(setjmp(png_jmpbuf(reader->png))) return 0;
	
	if(fp) png_init_io(reader->png, fp);
	else png_set_read_fn(reader->png, reader, readBuffer);
	
	png_read_info(reader->png, reader->info);
	
	// The biggest texture of the GPU
	if(png_get_image_width(reader->png, reader->info) > 1024 || png_get_image_height(reader->png, reader->info) > 1024) return 0;
	image->width = png_get_image_width(reader->png, reader->info);
	image->height = png_get_image_height(reader->png, reader->info);
	
	// They all have to be requested before png_read_update_info
	color_type = png_get_color_type(reader->png, reader->info);
	png_set_scale_16(reader->png);
	if(color_type == PNG_COLOR_TYPE_PALETTE)
		png_set_palette_to_rgb(reader->png);
	if(color_type == PNG_COLOR_TYPE_GRAY)
		png_set_expand_gray_1_2_4_to_8(reader->png);
	if(color_type == PNG_COLOR_TYPE_GRAY || color_type == PNG_COLOR_TYPE_GRAY_ALPHA)
		png_set_gray_to_rgb(reader->png);
	if(png_get_valid(reader->png, reader->info, PNG_INFO_tRNS))
		png_set_tRNS_to_alpha(reader->png);
	png_set_swap_alpha(reader->png); // Swap RGBA to ARGB, no effect without alpha
	png_set_interlace_handling(reader->png);
	png_read_update_info(reader->png, reader->info);
	color_type = png_get_color_type(reader->png, reader->info);
	
	// The pointers, then the pixels
	rowbytes = png_get_rowbytes(reader->png, reader->info);
	reader->rows = malloc(image->height * (sizeof(png_bytep) + rowbytes));
	if(!reader->rows) return 0;
	for(y = 0; y < image->height; y++)
		reader->rows[y] = (png_bytep)(reader->rows + image->height) + y * rowbytes;
	
	png_read_image(reader->png, reader->rows);
	
	free(image->data);
	image->data = memalign(32, _imageDataSize(image));
	if(!image->data) return 0;
	
	convertRows(reader->rows, color_type & PNG_COLOR_MASK_ALPHA, image);
	DCFlushRange(image->data, _imageDataSize(image));
	return 1;
}

static bool loadPng(FILE *fp, const u8 *buffer, ML_Image *image)
{
	PngReader reader = { .buffer = buffer };
	bool ok = readImage(&reader, fp, image);
	
	free(reader.rows);
	png_destroy_read_struct(&reader.png, &reader.info, NULL);
	return ok;
}

bool read_png_gx_file(char* file_name, ML_Image *image)
{
	FILE *fp = fopen(file_name, "rb");
	if(!fp) return 0;
	
	bool ok = loadPng(fp, NULL, image);
	fclose(fp);
	return ok;
}

bool read_png_gx_file_buffer(const u8* file_name, ML_Image *image) 
{
	return loadPng(NULL, file_name, image);
}
