#include <MLlib.h>

/**
* \file
* \brief This file contains time functions and rand functions.
*/

//---------------------------------------------

time_t ML_GetTime()
{
	time_t NGCtime;
	return NGCtime = time(NULL);
}

//---------------------------------------------

char* ML_GetTimeChar()
{
	time_t time = ML_GetTime();
	return ctime(&time);
}

//---------------------------------------------

void ML_InitRand()
{	
	srand(time(NULL));
}

//---------------------------------------------

int ML_Rand(int min, int max)
{
	if(max <= min) return min;
	return (rand() % (max - min)) + min;
}

//---------------------------------------------
// Made by Hackotedelaplaque, thanks !
int ML_GetFPS()
{
	static int fps = 0, count = 0;
	static time_t lastTime;
	static bool started = false;
	
	time_t now = ML_GetTime();
	count++;
	
	if(!started)
	{
		started = true;
		lastTime = now;
	}
	else if(now != lastTime)
	{
		lastTime = now;
		fps = count;
		count = 0;
	}
	
	return fps;
}

//---------------------------------------------

void ML_Wait(u32 ms)
{
	usleep(ms * 1000);
}

//---------------------------------------------

u32 ML_ElapsedTime()
{
	return ((gettime() / TB_TIMER_CLOCK) - getStartTime());
}	

