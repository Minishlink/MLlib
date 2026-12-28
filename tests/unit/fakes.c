#include "fakes.h"

FakeWiimote fakeWiimotes[WPAD_MAX_WIIMOTES];
FakePad fakePads[4];
Drawn drawn[256];
int drawnCount;
u32 fakeTime;

GXRModeObj *screenMode;
int _screenWidth, _screenHeight;

void resetFakes(void)
{
	static GXRModeObj mode = {640, 480, 480};
	screenMode = &mode;
	_screenWidth = 640;
	_screenHeight = 480;
	memset(fakeWiimotes, 0, sizeof fakeWiimotes);
	memset(fakePads, 0, sizeof fakePads);
	drawnCount = 0;
}

void _drawImage(GXTexObj *texObj, u8 *data, int x, int y, u16 _width, u16 _height, float scaleX, float scaleY, float angle, u8 alpha, bool tiled, u16 frame, u16 tileWidth, u16 tileHeight, bool flipX, bool flipY)
{
	if(drawnCount < 256) drawn[drawnCount++] = (Drawn){x, y, _width, _height, frame, scaleX, scaleY, alpha, tiled};
}

void DCFlushRange(void *start, u32 size) {}
void GX_InitTexObj(GXTexObj *object, void *data, u16 width, u16 height, u8 format, u8 wrapS, u8 wrapT, u8 mipmap) {}
void GX_InitTexObjLOD(GXTexObj *object, u8 min, u8 mag, f32 minLod, f32 maxLod, f32 bias, u8 clamp, u8 edge, u8 aniso) {}
void GX_InvalidateTexAll(void) {}
u64 gettime(void) { return (u64)fakeTime * TB_TIMER_CLOCK; }

s32 WPAD_Init(void) { return 0; }

s32 WPAD_SetDataFormat(s32 channel, s32 format)
{
	int i;
	for(i = 0; i < 4; i++) if(channel == WPAD_CHAN_ALL || channel == i) fakeWiimotes[i].format = format;
	return 0;
}

s32 WPAD_SetVRes(s32 channel, u32 width, u32 height) { return 0; }
s32 WPAD_ScanPads(void) { return 0; }
s32 WPAD_Rumble(s32 channel, int status) { return 0; }

s32 WPAD_Probe(s32 channel, u32 *type)
{
	if(!fakeWiimotes[channel].isConnected) return WPAD_ERR_NO_CONTROLLER;
	*type = fakeWiimotes[channel].expansion.type;
	return WPAD_ERR_NONE;
}

u32 WPAD_ButtonsHeld(int channel) { return fakeWiimotes[channel].held; }
u32 WPAD_ButtonsUp(int channel) { return fakeWiimotes[channel].up; }
void WPAD_IR(int channel, ir_t *ir) { *ir = fakeWiimotes[channel].ir; }
void WPAD_Orientation(int channel, orient_t *orient) { memset(orient, 0, sizeof *orient); }
void WPAD_GForce(int channel, gforce_t *gforce) { memset(gforce, 0, sizeof *gforce); }
void WPAD_Expansion(int channel, expansion_t *expansion) { *expansion = fakeWiimotes[channel].expansion; }

WPADData *WPAD_Data(int channel)
{
	static WPADData data;
	data.data_present = fakeWiimotes[channel].format == WPAD_FMT_BTNS_ACC_IR ? WPAD_DATA_ACCEL : 0;
	data.exp = fakeWiimotes[channel].expansion;
	return &data;
}

u32 PAD_Init(void) { return 0; }
u32 PAD_ScanPads(void) { return 0xF; }
u16 PAD_ButtonsHeld(int port) { return fakePads[port].held; }
u16 PAD_ButtonsUp(int port) { return fakePads[port].up; }
s8 PAD_StickX(int port) { return fakePads[port].stickX; }
s8 PAD_StickY(int port) { return fakePads[port].stickY; }
