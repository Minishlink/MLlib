#ifndef DEF_MLLIB_H
#define DEF_MLLIB_H

// Replaces MLlib.h on the computer: the few types and functions of libogc that the tested files need

#include <math.h>
#include <stdarg.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

typedef uint8_t u8;
typedef uint16_t u16;
typedef uint32_t u32;
typedef uint64_t u64;
typedef int8_t s8;
typedef int16_t s16;
typedef int32_t s32;
typedef int64_t s64;
typedef float f32;

#define TRUE 1
#define FALSE 0

typedef struct { u8 r, g, b, a; } GXColor;
typedef struct { u32 val[8]; } GXTexObj;
typedef struct { u16 fbWidth, efbHeight, xfbHeight; } GXRModeObj;
typedef f32 Mtx[3][4];

enum { GX_FALSE, GX_TRUE, GX_CLAMP = 0, GX_NEAR = 0, GX_ANISO_1 = 0, GX_TF_RGBA8 = 6 };

void DCFlushRange(void *start, u32 size);
void GX_InitTexObj(GXTexObj *object, void *data, u16 width, u16 height, u8 format, u8 wrapS, u8 wrapT, u8 mipmap);
void GX_InitTexObjLOD(GXTexObj *object, u8 min, u8 mag, f32 minLod, f32 maxLod, f32 bias, u8 clamp, u8 edge, u8 aniso);
void GX_InvalidateTexAll(void);

#define TB_TIMER_CLOCK 60750
u64 gettime(void);

// Values of libogc
enum { WPAD_CHAN_ALL = -1, WPAD_CHAN_0 };
enum { WPAD_EXP_NONE, WPAD_EXP_NUNCHUK, WPAD_EXP_CLASSIC, WPAD_EXP_GUITARHERO3 };
enum { WPAD_ERR_NONE = 0, WPAD_ERR_NO_CONTROLLER = -1, WPAD_FMT_BTNS = 0, WPAD_FMT_BTNS_ACC_IR = 2, WPAD_DATA_ACCEL = 2, WPAD_MAX_WIIMOTES = 5 };

#define WPAD_BUTTON_2 0x0001
#define WPAD_BUTTON_1 0x0002
#define WPAD_BUTTON_B 0x0004
#define WPAD_BUTTON_A 0x0008
#define WPAD_BUTTON_MINUS 0x0010
#define WPAD_BUTTON_HOME 0x0080
#define WPAD_BUTTON_LEFT 0x0100
#define WPAD_BUTTON_RIGHT 0x0200
#define WPAD_BUTTON_DOWN 0x0400
#define WPAD_BUTTON_UP 0x0800
#define WPAD_BUTTON_PLUS 0x1000
#define WPAD_NUNCHUK_BUTTON_Z (0x0001u << 16)
#define WPAD_NUNCHUK_BUTTON_C (0x0002u << 16)
#define WPAD_CLASSIC_BUTTON_UP (0x0001u << 16)
#define WPAD_CLASSIC_BUTTON_LEFT (0x0002u << 16)
#define WPAD_CLASSIC_BUTTON_ZR (0x0004u << 16)
#define WPAD_CLASSIC_BUTTON_X (0x0008u << 16)
#define WPAD_CLASSIC_BUTTON_A (0x0010u << 16)
#define WPAD_CLASSIC_BUTTON_Y (0x0020u << 16)
#define WPAD_CLASSIC_BUTTON_B (0x0040u << 16)
#define WPAD_CLASSIC_BUTTON_ZL (0x0080u << 16)
#define WPAD_CLASSIC_BUTTON_FULL_R (0x0200u << 16)
#define WPAD_CLASSIC_BUTTON_PLUS (0x0400u << 16)
#define WPAD_CLASSIC_BUTTON_HOME (0x0800u << 16)
#define WPAD_CLASSIC_BUTTON_MINUS (0x1000u << 16)
#define WPAD_CLASSIC_BUTTON_FULL_L (0x2000u << 16)
#define WPAD_CLASSIC_BUTTON_DOWN (0x4000u << 16)
#define WPAD_CLASSIC_BUTTON_RIGHT (0x8000u << 16)
#define WPAD_GUITAR_HERO_3_BUTTON_STRUM_UP (0x0001u << 16)
#define WPAD_GUITAR_HERO_3_BUTTON_YELLOW (0x0008u << 16)
#define WPAD_GUITAR_HERO_3_BUTTON_GREEN (0x0010u << 16)
#define WPAD_GUITAR_HERO_3_BUTTON_BLUE (0x0020u << 16)
#define WPAD_GUITAR_HERO_3_BUTTON_RED (0x0040u << 16)
#define WPAD_GUITAR_HERO_3_BUTTON_ORANGE (0x0080u << 16)
#define WPAD_GUITAR_HERO_3_BUTTON_PLUS (0x0400u << 16)
#define WPAD_GUITAR_HERO_3_BUTTON_MINUS (0x1000u << 16)
#define WPAD_GUITAR_HERO_3_BUTTON_STRUM_DOWN (0x4000u << 16)

typedef struct { float ang, mag; } joystick_t;
typedef struct { float roll, pitch, yaw, a_roll, a_pitch; } orient_t;
typedef struct { float x, y, z; } gforce_t;
typedef struct { int valid, raw_valid, smooth_valid; float x, y, z, angle, sx, sy; } ir_t;
typedef struct {
	int type;
	union {
		struct { joystick_t js; orient_t orient; gforce_t gforce; } nunchuk;
		struct { joystick_t ljs, rjs; } classic;
		struct { joystick_t js; } gh3;
	};
} expansion_t;
typedef struct { u16 data_present; expansion_t exp; } WPADData;

s32 WPAD_Init(void);
s32 WPAD_SetDataFormat(s32 channel, s32 format);
s32 WPAD_SetVRes(s32 channel, u32 width, u32 height);
s32 WPAD_ScanPads(void);
s32 WPAD_Probe(s32 channel, u32 *type);
s32 WPAD_Rumble(s32 channel, int status);
u32 WPAD_ButtonsHeld(int channel);
u32 WPAD_ButtonsUp(int channel);
void WPAD_IR(int channel, ir_t *ir);
void WPAD_Orientation(int channel, orient_t *orient);
void WPAD_GForce(int channel, gforce_t *gforce);
void WPAD_Expansion(int channel, expansion_t *expansion);
WPADData *WPAD_Data(int channel);

#define PAD_BUTTON_LEFT 0x0001
#define PAD_BUTTON_RIGHT 0x0002
#define PAD_BUTTON_DOWN 0x0004
#define PAD_BUTTON_UP 0x0008
#define PAD_TRIGGER_Z 0x0010
#define PAD_TRIGGER_R 0x0020
#define PAD_TRIGGER_L 0x0040
#define PAD_BUTTON_A 0x0100
#define PAD_BUTTON_B 0x0200
#define PAD_BUTTON_X 0x0400
#define PAD_BUTTON_Y 0x0800
#define PAD_BUTTON_START 0x1000

u32 PAD_Init(void);
u32 PAD_ScanPads(void);
u16 PAD_ButtonsHeld(int port);
u16 PAD_ButtonsUp(int port);
s8 PAD_StickX(int port);
s8 PAD_StickY(int port);

#include "ML_define.h"
#include "globals.h"
#include "ML_draw.h"
#include "ML_time.h"
#include "ML_video.h"
#include "ML_sprites.h"
#include "ML_input.h"
#include "ML_images.h"
#include "ML_math.h"

#endif
