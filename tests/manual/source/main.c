#include <MLlib.h>
#include "beep_mod.h"
#include "quarters_png.h"
#include "tone_mp3.h"

// What only a person, or an agent looking at Dolphin, can tell. See tests/manual/README.md

#define RESULTS "/mllib_manual.txt"
#define REPORT(...) SYS_Report("MLMANUAL " __VA_ARGS__)

enum { WHITE, GRAY, GREEN, RED, YELLOW, NB_COLORS };
enum { BTN_A = 1, BTN_PLUS = 2, BTN_MINUS = 4, BTN_HOME = 8, BTN_ONE = 16, BTN_TWO = 32, BTN_UP = 64, BTN_DOWN = 128 };

typedef struct {
	const char *id, *title;
	const char *help[6];
	void (*enter)(void);
	void (*update)(int pressed); // Also draws, below y = 200
	void (*leave)(void);
	void (*quit)(void); // Ends the program: the answer is asked at the next start
	char status; // 'P'assed, 'F'ailed, 'W'aiting for an answer, or 0
} Page;

extern const u8 console_font_8x16[];
extern Page pages[];
extern const int nbPages;

static ML_Image letters[NB_COLORS], quarters;
static ML_Sprite text[NB_COLORS], quartersSprite;
static MODPlay mod;
static bool hasSD;
static char message[80];

// ---------------
//      Text
// ---------------

static void makeLetters(void)
{
	static const u32 colors[NB_COLORS] = {0xFFFFFFFF, 0xA0A0A0FF, 0x40FF40FF, 0xFF5050FF, 0xFFE040FF};
	int color, c, x, y;
	for(color = 0; color < NB_COLORS; color++)
	{
		ML_Image *image = &letters[color];
		_initImage(image);
		image->width = 128;
		image->height = 96;
		image->data = memalign(32, _imageDataSize(image));
		if(!image->data) continue;
		for(c = 0; c < 96; c++)
			for(y = 0; y < 16; y++)
				for(x = 0; x < 8; x++)
					ML_SetPixelColor(image, c % 16 * 8 + x, c / 16 * 16 + y, console_font_8x16[(c + 32) * 16 + y] >> (7 - x) & 1 ? colors[color] : 0);
		ML_FlushImage(image);
		_initSprite(&text[color]);
		text[color].image = image;
		text[color].width = image->width;
		text[color].height = image->height;
		ML_InitTile(&text[color], 8, 16);
	}
}

static void draw(int x, int y, int color, const char *format, ...)
{
	char line[128];
	va_list arguments;
	va_start(arguments, format);
	vsnprintf(line, sizeof line, format, arguments);
	va_end(arguments);
	ML_DrawSpriteSimpleText(&text[color], x, y, line);
}

// ---------------
//    Results
// ---------------

static int refreshRate(void)
{
	u32 format = screenMode->viTVMode >> 2;
	return format == VI_PAL || format == VI_DEBUG_PAL ? 50 : 60;
}

static const char *modeName(void)
{
	static char name[48];
	snprintf(name, sizeof name, "%d Hz %s %s", refreshRate(), (screenMode->viTVMode & 3) == VI_PROGRESSIVE ? "progressive" : "interlaced",
		CONF_GetAspectRatio() == CONF_ASPECT_16_9 ? "16:9" : "4:3");
	return name;
}

static void setStatus(Page *page, char status)
{
	const char *name = status == 'P' ? "PASS" : status == 'F' ? "FAIL" : status == 'W' ? "WAIT" : "NONE";
	FILE *file = hasSD ? fopen(RESULTS, "a") : NULL;
	page->status = status;
	REPORT("result %s %s, %s\n", name, page->id, modeName());
	if(!file) return;
	fprintf(file, "%s %s, %s, %s\n", name, page->id, modeName(), __DATE__);
	fclose(file);
}

// The last line about a test wins
static void loadResults(void)
{
	char line[128], name[8], id[32];
	int i;
	FILE *file = hasSD ? fopen(RESULTS, "r") : NULL;
	if(!file) return;
	while(fgets(line, sizeof line, file))
	{
		if(strncmp(line, "RUN", 3) == 0) for(i = 0; i < nbPages; i++) pages[i].status = 0;
		if(sscanf(line, "%7s %31[^,]", name, id) != 2) continue;
		for(i = 0; i < nbPages; i++)
			if(strcmp(pages[i].id, id) == 0) pages[i].status = name[0] == 'N' ? 0 : name[0];
	}
	fclose(file);
}

static void startNewRun(void)
{
	int i;
	FILE *file = hasSD ? fopen(RESULTS, "a") : NULL;
	for(i = 0; i < nbPages; i++) pages[i].status = 0;
	REPORT("new run\n");
	if(!file) return;
	fprintf(file, "RUN\n");
	fclose(file);
}

// ---------------
//   Controllers
// ---------------

static int pressedButtons(void)
{
	int i, buttons = 0;
	for(i = 0; i < 4; i++)
	{
		Wii_WPad *w = &Wiimote[i].Newpress;
		if(w->A || Pad[i].Newpress.A) buttons |= BTN_A;
		if(w->Plus || Pad[i].Newpress.R) buttons |= BTN_PLUS;
		if(w->Minus || Pad[i].Newpress.L) buttons |= BTN_MINUS;
		if(w->Home || Pad[i].Newpress.Start) buttons |= BTN_HOME;
		if(w->One || Pad[i].Newpress.X) buttons |= BTN_ONE;
		if(w->Two || Pad[i].Newpress.Y) buttons |= BTN_TWO;
		if(w->Up || Pad[i].Newpress.Up || Pad[i].Stick.Newpress.Up) buttons |= BTN_UP;
		if(w->Down || Pad[i].Newpress.Down || Pad[i].Stick.Newpress.Down) buttons |= BTN_DOWN;
	}
	return buttons;
}

static bool isRumbling;

static void setRumble(bool enabled)
{
	int i;
	isRumbling = enabled;
	for(i = 0; i < 4; i++)
	{
		if(Wiimote[i].Enabled) ML_RumbleWiimote(i, enabled);
		PAD_ControlMotor(i, enabled ? PAD_MOTOR_RUMBLE : PAD_MOTOR_STOP);
	}
	REPORT("rumble %d\n", enabled);
}

static void stopRumble(void)
{
	setRumble(false);
}

static void updateRumble(int pressed)
{
	if(pressed & BTN_A) setRumble(!isRumbling);
	draw(40, 220, isRumbling ? GREEN : GRAY, "Vibration: %s", isRumbling ? "on" : "off");
}

static char released[4][32];

static void enterControllers(void)
{
	memset(released, 0, sizeof released);
}

static void updateControllers(int pressed)
{
	static const char *names[] = {"A", "B", "+", "-", "HOME", "1", "2", "Up", "Down", "Left", "Right"};
	static WPads last[4];
	static const Wii_WPad nothing;
	int i, j, y = 216;
	if(pressed & BTN_TWO) for(i = 0; i < 4; i++) if(Wiimote[i].Held.Two) WPAD_Disconnect(i);
	for(i = 0; i < 4; i++, y += 36)
	{
		WPads *w = &Wiimote[i];
		char held[80] = "";
		for(j = 0; j < 11; j++)
			if(((int*)&w->Held)[j]) { strcat(held, names[j]); strcat(held, " "); }
		
		if(last[i].Enabled != w->Enabled) REPORT("wiimote %d %s\n", i + 1, w->Enabled ? "connected" : "disconnected");
		if(last[i].Enabled && !w->Enabled && memcmp(&last[i].Held, &nothing, sizeof nothing) != 0)
		{
			bool isOk = memcmp(&w->Held, &nothing, sizeof nothing) == 0 && memcmp(&w->Released, &last[i].Held, sizeof nothing) == 0;
			snprintf(released[i], sizeof released[i], "buttons released: %s", isOk ? "OK" : "WRONG");
			REPORT("wiimote %d %s\n", i + 1, released[i]);
		}
		last[i] = *w;
		
		draw(40, y, w->Enabled ? GREEN : GRAY, "Wiimote %d: %s %s", i + 1, w->Enabled ? "connected" : "disconnected", held);
		if(released[i][0]) draw(400, y, strstr(released[i], "OK") ? GREEN : RED, "%s", released[i]);
		if(!w->Enabled) continue;
		draw(56, y + 16, WHITE, "roll %4d  pitch %4d  %s", (int)w->Orient.Roll, (int)w->Orient.Pitch, w->IR.Valid ? "pointer" : "no pointer");
		if(Nunchuk[i].Stick.Magnitude > 0.1f || Nunchuk[i].Held.C || Nunchuk[i].Held.Z)
			draw(330, y + 16, WHITE, "Nunchuk %d%% at %d %s%s", (int)(Nunchuk[i].Stick.Magnitude * 100), (int)Nunchuk[i].Stick.Angle, Nunchuk[i].Held.C ? "C" : "", Nunchuk[i].Held.Z ? "Z" : "");
		if(w->IR.Valid) ML_DrawCircle(w->IR.X, w->IR.Y, 8, 0xFFE040FF, false);
	}
	for(i = 0; i < 4; i++) draw(40 + i * 140, y + 4, WHITE, "GC%d %4d %4d %s", i + 1, Pad[i].Stick.X, Pad[i].Stick.Y, Pad[i].Held.A ? "A" : "");
}

// ---------------
//      Video
// ---------------

static void updateVideo(int rate)
{
	static u64 start;
	static int frames, measured;
	static int position;
	if(ticks_to_millisecs(gettime() - start) >= 1000)
	{
		// More than 2 seconds: the page was just opened
		measured = ticks_to_millisecs(gettime() - start) > 2000 ? 0 : (frames * 1000 + 500) / (int)ticks_to_millisecs(gettime() - start);
		start = gettime();
		frames = 0;
	}
	frames++;
	position = (position + 4) % _screenWidth;
	
	ML_DrawRect(0, 0, _screenWidth, 4, 0xFF3030FF, true);
	ML_DrawRect(0, _screenHeight - 4, _screenWidth, 4, 0x30FF30FF, true);
	ML_DrawRect(0, 0, 4, _screenHeight, 0x30C0FFFF, true);
	ML_DrawRect(_screenWidth - 4, 0, 4, _screenHeight, 0xFFE040FF, true);
	ML_DrawRect(position, 370, 8, 50, 0xFFFFFFFF, true);
	ML_DrawRect(400, 210, 140, 140, 0xFFFFFFFF, false);
	ML_DrawCircle(470, 280, 70, 0xFFFFFFFF, false);
	
	if(CONF_GetAspectRatio() == CONF_ASPECT_16_9) draw(400, 354, GRAY, "16:9 stretches it");
	
	draw(40, 216, refreshRate() == rate ? GREEN : RED, "%s", modeName());
	draw(40, 236, WHITE, "Drawn %dx%d, TV %d lines", _screenWidth, _screenHeight, screenMode->xfbHeight);
	draw(40, 256, measured == refreshRate() ? GREEN : YELLOW, "%d frames per second", measured);
	if(refreshRate() != rate)
	{
		draw(40, 296, RED, "Not the right mode. Choose %d Hz in the", rate);
		draw(40, 312, RED, "settings of the Wii, then start again");
	}
}

static void updateVideo50(int pressed) { updateVideo(50); }
static void updateVideo60(int pressed) { updateVideo(60); }

static int fade; // 1: out, 2: in

static void enterPicture(void)
{
	fade = 0;
}

static void updatePicture(int pressed)
{
	static const u32 colors[] = {0xFF0000FF, 0x00FF00FF, 0x0000FFFF, 0xFFFFFFFF};
	static const char *names[] = {"red", "green", "blue", "white"};
	int i;
	if(pressed & BTN_ONE) ML_SplashScreen();
	if(pressed & BTN_TWO) snprintf(message, sizeof message, "%s", ML_Screenshot("/mllib_manual.png") ? "Saved mllib_manual.png" : "No picture saved");
	if(pressed & BTN_A && !fade) fade = 1;
	
	for(i = 0; i < 4; i++)
	{
		ML_DrawRect(40 + i * 70, 210, 60, 30, colors[i], true);
		draw(40 + i * 70, 244, WHITE, names[i]);
	}
	// Same place and size as the frame
	ML_DrawRect(39, 279, 98, 98, 0xFFE040FF, false);
	quartersSprite.angle = 0;
	quartersSprite.scaleX = quartersSprite.scaleY = 6;
	quartersSprite.x = 40;
	quartersSprite.y = 280;
	ML_DrawSprite(&quartersSprite);
	draw(40, 384, WHITE, "in its frame");
	quartersSprite.x = 190;
	quartersSprite.angle = 45;
	ML_DrawSprite(&quartersSprite);
	draw(190, 404, WHITE, "turned 45");
	ML_DrawCircle(400, 330, 50, 0x30C0FFFF, false);
	ML_DrawCircle(520, 330, 50, 0x30C0FFFF, true);
	draw(360, 384, WHITE, "closed");
	draw(480, 384, WHITE, "full");
	
	if(fade == 1 && ML_FadeOut()) fade = 2;
	else if(fade == 2 && ML_FadeIn()) fade = 0;
}

// ---------------
//      Sound
// ---------------

static bool isPlaying;
static u64 playStart;
static int playTime;

static void playMP3(void)
{
	ML_StopMP3();
	ML_PlayMP3FromBuffer(tone_mp3, tone_mp3_size);
	playStart = gettime();
	isPlaying = true;
}

static void enterMP3(void)
{
	ML_InitMP3();
	playTime = 0;
	playMP3();
}

static void updateMP3(int pressed)
{
	if(pressed & BTN_A) playMP3();
	if(pressed & BTN_ONE)
	{
		ML_StopMP3();
		ML_PlayMP3FromFile("/test.mp3");
		playStart = gettime();
		isPlaying = true;
	}
	if(pressed & BTN_TWO) ML_StopMP3();
	if(isPlaying && !ML_IsPlayingMP3())
	{
		isPlaying = false;
		playTime = ticks_to_millisecs(gettime() - playStart);
		REPORT("mp3 played %d ms\n", playTime);
	}
	draw(40, 220, isPlaying ? GREEN : GRAY, "%s", isPlaying ? "Playing" : "Stopped");
	if(playTime) draw(40, 240, WHITE, "Lasted %d.%d s", playTime / 1000, playTime % 1000 / 100);
}

static bool isPaused;

static void playMOD(void)
{
	ML_InitMOD(&mod);
	ML_PlayMODFromBuffer(&mod, beep_mod);
	isPaused = false;
}

static void updateMOD(int pressed)
{
	if(pressed & BTN_A) ML_PauseMOD(&mod, isPaused = !isPaused);
	if(pressed & BTN_ONE)
	{
		ML_PlayMODFromFile(&mod, "/test.mod");
		isPaused = false;
	}
	draw(40, 220, isPaused ? GRAY : GREEN, "%s", isPaused ? "Paused" : ML_IsPlayingMOD() ? "Playing" : "Stopped");
}

static void leaveMOD(void)
{
	ML_StopMOD(&mod);
}

// ---------------
//      Exit
// ---------------

static bool isMP3Repeated;

static void exitBusy(void)
{
	playMOD();
	setRumble(true);
	ML_Wait(1000);
	ML_Exit();
}

static void waitForButton(void)
{
	ML_InitMP3();
	isMP3Repeated = true;
	setRumble(true);
}

static void updateWait(int pressed)
{
	if(isMP3Repeated && !ML_IsPlayingMP3()) playMP3();
	draw(40, 220, isMP3Repeated ? GREEN : GRAY, isMP3Repeated ? "Ready: press the button on the console or the Wiimote" : "Press A first");
}

static void leaveWait(void)
{
	if(!isMP3Repeated) return;
	isMP3Repeated = false;
	ML_StopMP3();
	setRumble(false);
}

static Page *findPage(const char *id)
{
	int i;
	for(i = 0; i < nbPages; i++) if(strcmp(pages[i].id, id) == 0) return &pages[i];
	return NULL;
}

// A program normally chooses its mode at the start. This cleans everything, then starts again in the other one
static void runConsole(void)
{
	int frame = 0;
	_flushAndClean(1, 1);
	ML_InitConsoleMode();
	REPORT("show console mode\n");
	printf("\x1b[2J\x1b[2;0H  MLlib console mode, %s\n\n", modeName());
	printf("  This text must be stable, without flicker, and the number must grow.\n\n\n\n");
	printf("  + or R: works    - or L: doesn't work    HOME or START: no answer\n\n");
	printf("  Then the program exits: look for a colored flash.\n");
	while(1)
	{
		int pressed;
		printf("\x1b[6;0H  %d ", frame++);
		ML_RefreshConsoleMode();
		pressed = pressedButtons();
		if(pressed & (BTN_PLUS | BTN_MINUS)) setStatus(findPage("console"), pressed & BTN_PLUS ? 'P' : 'F');
		else if(pressed & BTN_HOME) setStatus(findPage("console"), 0);
		else continue;
		setStatus(findPage("exit_console"), 'W');
		ML_ExitConsoleMode();
	}
}

// ---------------
//      Tests
// ---------------

#define NO_FLASH "The screen must become black, without a colored flash (often purple)."

Page pages[] = {
	{"picture", "Images, shapes and fades", {"Colors must match their names. The square is red, green, blue, white.", "It must fill its yellow frame, and circles must have no gap.",
		"A: fade out then in    1: splash screen    2: screenshot"}, enterPicture, updatePicture},
	{"video_60", "Video at 60 Hz", {"The bar must move smoothly, without a horizontal cut.", "The circle must fill its square, and be round on 4:3. Sharp text.",
		"The four edges are red (top), green, blue (left) and yellow.", "A TV may hide some of them."}, NULL, updateVideo60},
	{"video_50", "Video in PAL at 50 Hz", {"The bar must move smoothly, without a horizontal cut.", "The circle must fill its square, and be round on 4:3. Sharp text.",
		"The green line must be at the bottom, not cut nor far from it.", "Only for a PAL Wii."}, NULL, updateVideo50},
	{"mp3", "MP3", {"A steady note (440 Hz) of 2 seconds: no crack, no hole.", "A: play again    1: play test.mp3 of the SD card    2: stop"}, enterMP3, updateMP3, ML_StopMP3},
	{"mod", "MOD", {"A square wave, that starts again regularly, without cracks.", "Lower than the note of the MP3 (262 Hz). Silent when paused.",
		"A: pause or continue    1: play test.mod of the SD card"}, playMOD, updateMOD, leaveMOD},
	{"rumble", "Vibration", {"All the controllers vibrate when it's on, and stop when it's off.", "The settings of the Wii can disable it for Wiimotes.", "A: on or off"}, NULL, updateRumble, stopRumble},
	{"controllers", "Wiimotes that disconnect", {"Hold A, and remove a battery of this Wiimote while holding it.", "Wait: it becomes disconnected, and its buttons must be released.",
		"Put the battery back and connect it: buttons, roll and pointer", "must work again. Try with an extension and other Wiimotes too.",
		"2: disconnect this Wiimote without touching its battery"}, enterControllers, updateControllers},
	{"exit", "Exit", {NO_FLASH, "Then the Homebrew Channel, or the Wii menu, must appear.", "A: exit"}, NULL, NULL, NULL, ML_Exit},
	{"exit_busy", "Exit with sound and vibration", {NO_FLASH, "Sound and vibration start, then both must stop with the program.", "A: exit after one second"}, NULL, NULL, NULL, exitBusy},
	{"exit_menu", "Return to the Wii menu", {NO_FLASH, "The Wii menu must appear.", "A: exit"}, NULL, NULL, NULL, ML_ReturnToWii},
	{"exit_off", "Turn the Wii off", {NO_FLASH, "The Wii must turn off.", "A: turn off"}, NULL, NULL, NULL, ML_ShutdownWii},
	{"exit_reset", "RESET button", {NO_FLASH, "Sound and vibration must stop, and the Wii menu appear.", "A: start sound and vibration, then press RESET on the Wii"}, NULL, updateWait, leaveWait, waitForButton},
	{"exit_power", "POWER button", {NO_FLASH, "Sound and vibration must stop, and the Wii turn off.", "A: start them, then press POWER on the Wii, or on any Wiimote"}, NULL, updateWait, leaveWait, waitForButton},
	{"console", "Console mode", {"Text only. It ends the program, so do it last.", "A: start"}, NULL, NULL, NULL, runConsole},
	{"exit_console", "Exit from console mode", {NO_FLASH, "Comes after the test of the console mode."}},
};
const int nbPages = sizeof pages / sizeof *pages;

static void drawHeader(const char *title)
{
	draw(40, 32, YELLOW, "%s", title);
	draw(40, _screenHeight - 40, GRAY, "%s", message);
}

static void drawHelp(Page *page)
{
	int i;
	for(i = 0; i < 6 && page->help[i]; i++) draw(40, 64 + i * 20, WHITE, "%s", page->help[i]);
}

// For the tests that ended the program
static void askLastExit(Page *page)
{
	REPORT("show question %s\n", page->id);
	while(1)
	{
		int pressed = pressedButtons();
		if(pressed & (BTN_PLUS | BTN_MINUS)) { setStatus(page, pressed & BTN_PLUS ? 'P' : 'F'); return; }
		if(pressed & BTN_HOME) { setStatus(page, 0); return; }
		drawHeader("Did the last exit work?");
		draw(40, 184, YELLOW, "%s", page->title);
		drawHelp(page);
		draw(40, 230, GREEN, "+ or R: it did");
		draw(40, 250, RED, "- or L: it didn't");
		draw(40, 270, GRAY, "HOME or START: no answer, do it again");
		ML_Refresh();
	}
}

static void showPage(Page *page)
{
	bool isWaiting = false;
	REPORT("show %s\n", page->id);
	message[0] = 0;
	if(page->enter) page->enter();
	ML_Refresh();
	while(1)
	{
		int pressed = pressedButtons();
		bool canAnswer = !page->quit && strcmp(page->id, "exit_console") != 0;
		if(canAnswer && pressed & (BTN_PLUS | BTN_MINUS)) { setStatus(page, pressed & BTN_PLUS ? 'P' : 'F'); break; }
		if(pressed & BTN_HOME)
		{
			if(isWaiting) setStatus(page, 0);
			break;
		}
		if(page->quit && pressed & BTN_A && !isWaiting)
		{
			isWaiting = true;
			if(page->quit != runConsole) setStatus(page, 'W');
			page->quit();
		}
		if(page->update) page->update(pressed);
		drawHeader(page->title);
		drawHelp(page);
		draw(40, 176, GRAY, canAnswer ? "+ or R: works   - or L: doesn't work   HOME or START: back" : "HOME or START: back. The answer is asked at the next start.");
		ML_Refresh();
	}
	if(page->leave) page->leave();
	message[0] = 0;
	ML_Refresh();
}

int main(int argc, char **argv)
{
	int i, selected = 0;
	ML_Init();
	ML_SetNumberOfPads(4, 4);
	ML_EnableNunchuk(1);
	hasSD = fatInitDefault();
	makeLetters();
	if(!ML_LoadSpriteFromBuffer(&quarters, &quartersSprite, quarters_png, 0, 0)) REPORT("can't load quarters.png\n");
	loadResults();
	REPORT("start, %s, SD card: %d\n", modeName(), hasSD);
	for(i = 0; i < nbPages; i++) if(pages[i].status == 'W') { askLastExit(&pages[i]); ML_Refresh(); }
	
	REPORT("show menu\n");
	while(1)
	{
		int passed = 0, failed = 0, pressed = pressedButtons();
		if(pressed & BTN_UP) selected = (selected + nbPages - 1) % nbPages;
		if(pressed & BTN_DOWN) selected = (selected + 1) % nbPages;
		if(pressed & (BTN_UP | BTN_DOWN)) REPORT("select %s\n", pages[selected].id);
		if(pressed & BTN_ONE) startNewRun();
		if(pressed & BTN_HOME) ML_Exit();
		if(pressed & BTN_A)
		{
			char before = pages[selected].status;
			showPage(&pages[selected]);
			if(pages[selected].status && pages[selected].status != before) selected = (selected + 1) % nbPages;
			REPORT("show menu\n");
			REPORT("select %s\n", pages[selected].id);
			continue;
		}
		
		drawHeader("MLlib manual tests");
		draw(380, 32, WHITE, "%s", modeName());
		for(i = 0; i < nbPages; i++)
		{
			char status = pages[i].status;
			if(i == selected) ML_DrawRect(36, 64 + i * 20, 568, 18, 0x304080FF, true);
			draw(44, 65 + i * 20, status == 'P' ? GREEN : status == 'F' ? RED : GRAY, status == 'P' ? "pass" : status == 'F' ? "FAIL" : " -");
			draw(100, 65 + i * 20, WHITE, "%s", pages[i].title);
			passed += status == 'P';
			failed += status == 'F';
		}
		draw(40, 376, WHITE, "%d passed, %d failed, %d left%s", passed, failed, nbPages - passed - failed, hasSD ? "" : ". No SD card: results aren't kept!");
		draw(40, 400, GRAY, "A: open   1 or X: forget the results   HOME or START: exit");
		ML_Refresh();
	}
	return 0;
}
