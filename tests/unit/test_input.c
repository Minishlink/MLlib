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

TEST(wiimote_disconnect)
{
	fakeWiimotes[0].isConnected = true;
	fakeWiimotes[0].held = WPAD_BUTTON_A;
	fakeWiimotes[0].ir.valid = 1;
	ML_GetPads();
	fakeWiimotes[0].isConnected = false;
	ML_GetPads();
	CHECK(!Wiimote[0].Enabled && Wiimote[0].Released.A);
	CHECK(!Wiimote[0].Held.A && !Wiimote[0].Newpress.A && !Wiimote[0].IR.Valid);
	ML_GetPads();
	CHECK(!Wiimote[0].Released.A);
}

// Asking for the motion while a Wiimote connects breaks its extension
TEST(format_after_connecting)
{
	int i;
	ML_InitPad();
	for(i = 0; i < 2; i++)
	{
		ML_GetPads();
		CHECK_EQUAL(fakeWiimotes[0].format, WPAD_FMT_BTNS);
		fakeWiimotes[0].isConnected = true;
		ML_GetPads();
		CHECK_EQUAL(fakeWiimotes[0].format, WPAD_FMT_BTNS);
		fakeTime += 600;
		ML_GetPads();
		CHECK_EQUAL(fakeWiimotes[0].format, WPAD_FMT_BTNS_ACC_IR);
		// Asked again if it didn't work
		fakeWiimotes[0].format = WPAD_FMT_BTNS;
		fakeTime += 600;
		ML_GetPads();
		CHECK_EQUAL(fakeWiimotes[0].format, WPAD_FMT_BTNS_ACC_IR);
		fakeWiimotes[0].isConnected = false;
		ML_GetPads();
	}
}

// The three expansions use the same bits for their buttons
static void getExpansions(int type, u32 held)
{
	fakeWiimotes[0].isConnected = true;
	fakeWiimotes[0].expansion.type = type;
	fakeWiimotes[0].held = held;
	ML_GetPads();
}

TEST(other_expansion)
{
	ML_EnableNunchuk(1);
	ML_EnableCPad(1);
	ML_EnableGuitar(1);

	getExpansions(WPAD_EXP_CLASSIC, WPAD_CLASSIC_BUTTON_UP);
	CHECK(CPad[0].Held.Up && !Nunchuk[0].Held.Z && !Guitar[0].Held.StrumUp);
	getExpansions(WPAD_EXP_NUNCHUK, WPAD_NUNCHUK_BUTTON_Z);
	CHECK(Nunchuk[0].Held.Z && !CPad[0].Held.Up && !Guitar[0].Held.StrumUp);
	CHECK(CPad[0].Released.Up);
	getExpansions(WPAD_EXP_GUITARHERO3, WPAD_GUITAR_HERO_3_BUTTON_STRUM_UP);
	CHECK(Guitar[0].Held.StrumUp && !CPad[0].Held.Up && !Nunchuk[0].Held.Z);
	CHECK(Nunchuk[0].Released.Z && !CPad[0].Released.Up);

	fakeWiimotes[0].isConnected = false;
	ML_GetPads();
	CHECK(Guitar[0].Released.StrumUp && !Guitar[0].Held.StrumUp);
	ML_GetPads();
	CHECK(!Guitar[0].Released.StrumUp);

	ML_EnableNunchuk(0);
	ML_EnableCPad(0);
	ML_EnableGuitar(0);
}

TEST(uncalibrated_stick)
{
	ML_EnableNunchuk(1);
	fakeWiimotes[0].expansion.nunchuk.js.ang = NAN;
	fakeWiimotes[0].expansion.nunchuk.js.mag = NAN;
	getExpansions(WPAD_EXP_NUNCHUK, 0);
	CHECK(Nunchuk[0].Stick.Angle == 0 && Nunchuk[0].Stick.Magnitude == 0);
	ML_EnableNunchuk(0);

	ML_EnableCPad(1);
	fakeWiimotes[0].expansion.classic.ljs.ang = NAN;
	fakeWiimotes[0].expansion.classic.ljs.mag = NAN;
	fakeWiimotes[0].expansion.classic.rjs.ang = NAN;
	fakeWiimotes[0].expansion.classic.rjs.mag = NAN;
	getExpansions(WPAD_EXP_CLASSIC, 0);
	CHECK(CPad[0].LeftStick.Angle == 0 && CPad[0].LeftStick.Magnitude == 0);
	CHECK(CPad[0].RightStick.Angle == 0 && CPad[0].RightStick.Magnitude == 0);
	ML_EnableCPad(0);

	ML_EnableGuitar(1);
	fakeWiimotes[0].expansion.gh3.js.ang = NAN;
	fakeWiimotes[0].expansion.gh3.js.mag = NAN;
	getExpansions(WPAD_EXP_GUITARHERO3, 0);
	CHECK(Guitar[0].Stick.Angle == 0 && Guitar[0].Stick.Magnitude == 0);
	ML_EnableGuitar(0);
}

TEST(too_many_gamecube_pads)
{
	ML_SetNumberOfPads(1, 1);
	ML_SetNumberOfPads(1, 5);
	fakePads[0].held = PAD_BUTTON_A;
	fakePads[1].held = PAD_BUTTON_A;
	ML_GetPads();
	CHECK(Pad[0].Held.A && !Pad[1].Held.A);
	fakePads[0].held = 0;
	ML_GetPads();
	ML_SetNumberOfPads(1, 0);
}

TEST(power_button)
{
	bPowerOff = false;
	_doPadPowerOff(2);
	CHECK(bPowerOff);
	bPowerOff = false;
}
