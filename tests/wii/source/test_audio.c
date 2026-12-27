#include "check.h"
#include "beep_mod.h"
#include "tone_mp3.h"

static MODPlay play;

TEST(mod)
{
	ML_InitFAT();
	ML_InitMOD(&play);
	ML_PlayMODFromBuffer(&play, beep_mod);
	CHECK(ML_IsPlayingMOD());
	ML_StopMOD(&play);
	CHECK(!ML_IsPlayingMOD());

	ML_PlayMODFromFile(&play, "/beep.mod");
	ML_PlayMODFromFile(&play, "/beep.mod");
	CHECK(ML_IsPlayingMOD());
	ML_Wait(100);
	ML_StopMOD(&play);
}

TEST(mp3_from_file)
{
	ML_InitFAT();
	ML_InitMP3();
	ML_PlayMP3FromFile("/tone.mp3");
	ML_Wait(300);
	CHECK(ML_IsPlayingMP3());
	ML_StopMP3();
	CHECK(!ML_IsPlayingMP3());

	// Left playing, for the next init or the exit to stop it
	ML_PlayMP3FromFile("/tone.mp3");
	ML_Wait(100);
}

TEST(mp3_and_mod)
{
	ML_InitMP3();
	ML_PlayMP3FromBuffer(tone_mp3, tone_mp3_size);
	ML_Wait(100);

	ML_InitMOD(&play);
	CHECK(!ML_IsPlayingMP3());
	ML_PlayMODFromBuffer(&play, beep_mod);
	ML_Wait(100);
	CHECK(ML_IsPlayingMOD());

	ML_InitMP3();
	CHECK(!ML_IsPlayingMOD());
	ML_PlayMP3FromBuffer(tone_mp3, tone_mp3_size);
	ML_Wait(100);
	CHECK(ML_IsPlayingMP3());
	ML_StopMP3();
}
