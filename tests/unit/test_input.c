#include "../test.h"
#include "fakes.h"

TEST(wiimote_button)
{
	fakeWiimotes[0].isConnected = true;
	fakeWiimotes[0].held = WPAD_BUTTON_A;
	ML_GetPads();
	CHECK(Wiimote[0].Newpress.A && Wiimote[0].Held.A);
	ML_GetPads();
	CHECK(!Wiimote[0].Newpress.A && Wiimote[0].Held.A);
	fakeWiimotes[0].held = 0;
	fakeWiimotes[0].up = WPAD_BUTTON_A;
	ML_GetPads();
	CHECK(Wiimote[0].Released.A && !Wiimote[0].Held.A);
}
