#include <MLlib.h>

/**
* \file
* \brief This file contains mod player functions.
*/

// The player keeps pointers into the file, and never frees it
static char *_modFile = NULL;
static MODPlay *_modFilePlayer = NULL;
// Last player started, for ML_IsPlayingMOD
static MODPlay *_lastMOD = NULL;

static void _freeMODFile()
{
	free(_modFile);
	_modFile = NULL;
	_modFilePlayer = NULL;
}

static bool _setMOD(MODPlay *play, const void *mod)
{
	if(MODPlay_SetMOD(play, mod) < 0) return FALSE;
	if(play == _modFilePlayer) _freeMODFile();
	return TRUE;
}

//---------------------------------------------

static void _stopMOD()
{
	if(_lastMOD != NULL) ML_StopMOD(_lastMOD);
	AESND_Reset();
	_freeMODFile();
	setAesnd(FALSE);
	_stopMODSystem = NULL;
}

//---------------------------------------------

void ML_InitMOD(MODPlay *play)
{	
	if(_stopMP3System != NULL) _stopMP3System();
	
	if(!getAesnd())
	{
		AESND_Init();
		setAesnd(TRUE);
	}
	MODPlay_Init(play);
	_stopMODSystem = _stopMOD;
}

//---------------------------------------------

void ML_PlayMODFromBuffer(MODPlay *play, const u8 *mod)
{
	if(_setMOD(play, mod)) ML_PlayMOD(play);
}

//---------------------------------------------

void ML_PlayMODFromFile(MODPlay *play, const char *filename)
{	
	FILE *fp = fopen(filename,"rb");
	if(fp == NULL) return;
	
	fseek(fp, 0 , SEEK_END);  // Obtient la taille du fichier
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
	
	if(read != size || MODPlay_SetMOD(play, buffer) < 0)
	{
		free(buffer);
		return;
	}
	
	// Another player may still be reading the previous file
	if(_modFilePlayer != NULL && _modFilePlayer != play) MODPlay_Stop(_modFilePlayer);
	_freeMODFile();
	_modFile = buffer;
	_modFilePlayer = play;
	ML_PlayMOD(play);
}

//---------------------------------------------

bool ML_IsPlayingMOD()
{
	return _lastMOD != NULL && _lastMOD->playing;
}

//---------------------------------------------

void ML_LoadMOD(MODPlay *play, const void *mod)
{
	_setMOD(play, mod);
}

//---------------------------------------------

void ML_PlayMOD(MODPlay *play)
{
	MODPlay_Start(play);
	_lastMOD = play;
}

//---------------------------------------------

void ML_StopMOD(MODPlay *play)
{
	MODPlay_Stop(play);
	if(play == _lastMOD) _lastMOD = NULL;
}

//---------------------------------------------

void ML_PauseMOD(MODPlay *play, bool pause)
{
	MODPlay_Pause(play, pause);
}

