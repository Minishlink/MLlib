#include <MLlib.h>

/**
* \file
* \brief This file contains mp3 player functions.
*/

// The MP3 thread reads the file while it plays
static char *_mp3File = NULL;

static void _freeMP3File()
{
	free(_mp3File);
	_mp3File = NULL;
}

//---------------------------------------------

static void _stopMP3()
{
	ML_StopMP3();
	ASND_Pause(1);
	ASND_End();
	setAsnd(FALSE);
	_stopMP3System = NULL;
}

//---------------------------------------------

void ML_InitMP3()
{
	if(_stopMODSystem != NULL) _stopMODSystem();
	
	if(!getAsnd())
	{
		ASND_Init();
		setAsnd(TRUE);
	}
	MP3Player_Init();
	ASND_Pause(0); // MP3Player_Init only does it the first time
	_stopMP3System = _stopMP3;
}

//---------------------------------------------

void ML_StopMP3()
{
	MP3Player_Stop();
	_freeMP3File();
}

//---------------------------------------------

bool ML_IsPlayingMP3()
{
	return MP3Player_IsPlaying();
}

//---------------------------------------------

void ML_PlayMP3FromBuffer(const u8 *filename, u32 len)
{
	void *mp3_buffer = (void *)filename;
	if(!MP3Player_IsPlaying()) _freeMP3File();
	MP3Player_PlayBuffer(mp3_buffer, len, NULL);
}

//---------------------------------------------

void ML_PlayMP3FromFile(const char* filename)
{
	if(MP3Player_IsPlaying()) return;
	_freeMP3File();

	FILE *fp = fopen(filename,"rb");
	if(fp == NULL) return;
	
	fseek(fp, 0, SEEK_END);  // Obtient la taille du fichier
	long size = ftell(fp);
	rewind (fp);
	
	char *buffer = (char *)malloc(size);
	if(buffer ==  NULL)
	{
		fclose (fp);
		return;
	}
	
	size_t read = fread (buffer, 1, size, fp);
	fclose (fp);
	
	if(read != size || MP3Player_PlayBuffer(buffer, size, NULL) < 0) free(buffer);
	else _mp3File = buffer;
}
