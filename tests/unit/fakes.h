#ifndef DEF_FAKES_H
#define DEF_FAKES_H

#include <MLlib.h>

// What the fake libogc returns. Everything goes back to zero before each test

typedef struct {
	bool isConnected;
	u32 held, up;
	ir_t ir;
	expansion_t expansion;
	s32 format;
} FakeWiimote;

extern FakeWiimote fakeWiimotes[WPAD_MAX_WIIMOTES];

typedef struct { u16 held, up; s8 stickX, stickY; } FakePad;

extern FakePad fakePads[4];
extern u32 fakeTime; // In milliseconds

// What was given to _drawImage
typedef struct { int x, y; u16 width, height, frame; float scaleX, scaleY; u8 alpha; bool tiled; } Drawn;

extern Drawn drawn[256];
extern int drawnCount;

void resetFakes(void);

#endif
