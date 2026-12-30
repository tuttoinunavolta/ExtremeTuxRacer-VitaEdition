/* --------------------------------------------------------------------
EXTREME TUXRACER

Copyright (C) 2010 Extreme Tuxracer Team

This program is free software; you can redistribute it and/or
modify it under the terms of the GNU General Public License
as published by the Free Software Foundation; either version 2
of the License, or (at your option) any later version.

This program is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.
---------------------------------------------------------------------*/

/* 
If you want to add a new option, do this:
First add the option to the TParam struct (game_config.h).

Then edit the below functions:

- LoadConfigFile. Use
	SPIntN for integer and boolean values
	SPStrN for strings.
	The first value is always 'line', the second defines the tag within the
	brackets [ ], and the last value is the default.
	
- SetConfigDefaults. These values are used as long as no options file exists.
	It's a good idea to use the same values as the defaults in LoadConfigFile.
	
- SaveConfigFile. See the other entries; it should be self-explanatory.
	If an options file exists, you will have to change any value at runtime
	on the configuration screen to overwrite the file. Then you will see the 
	new entry.
*/

#include "game_config.h"
#include "spx.h"
#include "particles.h"
#include "audio.h"
#include "ogl.h"
#include "gui.h"
#include "textures.h"
#include "font.h"
#include "translation.h"
#include "course.h"
#include "game_ctrl.h"

TParam param;



void LoadConfigFile () {
	CSPList list(4);
	string line;
	if (!list.Load (param.configfile)) {
		Message ("Could not load 'options'");
		return;
	}

	for (int i=0; i<list.Count(); i++) {
		line = list.Line(i);

		param.fullscreen = SPIntN (line, "fullscreen", 0);
		param.res_type = SPIntN (line, "res_type", 0);
		param.perf_level = SPIntN (line, "detail_level", 0);
		param.language = SPIntN (line, "language", 0);
		param.sound_volume = SPIntN (line, "sound_volume", 100);
		param.music_volume = SPIntN (line, "music_volume", 20);

		param.forward_clip_distance = SPIntN (line, "forward_clip_distance", 75);
		param.backward_clip_distance = SPIntN (line, "backward_clip_distance", 20);
		param.fov = SPIntN (line, "fov", 60);
		param.bpp_mode = SPIntN (line, "bpp_mode", 1);
		param.tree_detail_distance = SPIntN (line, "tree_detail_distance", 20);
		param.tux_sphere_divisions = SPIntN (line, "tux_sphere_divisions", 10);
		param.tux_shadow_sphere_divisions = SPIntN (line, "tux_shadow_sphere_div", 3);
		param.course_detail_level = SPIntN (line, "course_detail_level", 75);

		param.use_papercut_font = SPIntN (line, "use_papercut_font", true);
		param.ice_cursor = SPIntN (line, "ice_cursor", true);
		param.full_skybox = SPIntN (line, "full_skybox", false);
		param.audio_freq = SPIntN (line, "audio_freq", 22050);
		param.audio_buffer_size = SPIntN (line, "audio_buffer_size", 512);
		param.restart_on_res_change = SPIntN (line, "restart_on_res_change", 0);
		param.use_quad_scale = SPIntN (line, "use_quad_scale", 0);

		param.menu_music = SPStrN (line, "menu_music", "start_1");
		param.credits_music = SPStrN (line, "credits_music", "credits_1");
		param.config_music = SPStrN (line, "config_music", "options_1");

		param.extra_chars = SPIntN (line, "extra_chars", 0);
		param.gyro = SPIntN (line, "gyro", 1);
		param.character = SPStrN (line, "character", "tux");
	}		
}

void SetConfigDefaults () {
	param.fullscreen = true;
	param.res_type = 0; // 0=auto / 1=800x600 / 2=1024x768 ...
 	param.perf_level = 3;	// detail level
	param.language = 0;
	param.sound_volume = 100;
	param.music_volume = 20;

	// ---------------------------------------
	
	param.forward_clip_distance = 75;
	param.backward_clip_distance = 20;
	param.fov = 60;
	param.bpp_mode = 1;
	param.tree_detail_distance = 20;
	param.tux_sphere_divisions = 10;
	param.tux_shadow_sphere_divisions = 3;
	param.course_detail_level = 75;
	param.audio_freq = 22050;
	param.audio_buffer_size = 512;

	param.use_papercut_font = 1;
	param.ice_cursor = true;
	param.full_skybox = false;
	param.restart_on_res_change = 0;
	param.use_quad_scale = 0;

	param.menu_music = "start_1";
	param.credits_music = "credits_1";
	param.config_music = "options_1";

	param.extra_chars = false;
	param.gyro = true;
	param.character = "tux";
}


void AddItem (CSPList *list, string tag, string content) {
	string item = "  [" +tag + "] " + content;
	list->Add (item);
}

void AddIntItem (CSPList *list, string tag, int val) {
	tag = tag;
	string vs = Int_StrN (val);
	AddItem (list, tag, vs);
}

void AddComment (CSPList &list, string comment)  {
	string line;
	line = "# " + comment;
	list.Add (line);
}

void SaveConfigFile () {
	CSPList liste (512);
	
	liste.Add ("# ------------------------------------------------------------------");
	liste.Add ("#   The first group of params can be adjusted ");
	liste.Add ("#   on the configuration screen, too");
	liste.Add ("# ------------------------------------------------------------------");
	liste.Add ("");

	AddComment (liste, "Full-screen mode [0...1]");
	AddIntItem (&liste, "fullscreen", param.fullscreen);
	liste.Add ("");

	AddComment (liste, "Screen resolution [0...9]");
	AddComment (liste, "0 = auto, 1 = 800x600, 2 = 1024x768");
	AddComment (liste, "3 = 1152x864, 4 = 1280x960, 5 = 1280x1024");
	AddComment (liste, "6 = 1360x768, 7 = 1400x1050, 8 = 1440x900, 9=1680x1050");
	AddIntItem (&liste, "res_type", param.res_type);
	liste.Add ("");

	AddComment (liste, "Level of details [1...3]");
	AddComment (liste, "1 = best performance, 3 = best appearance");
	AddIntItem (&liste, "detail_level", param.perf_level);
	liste.Add ("");

	AddComment (liste, "Language code [0...]");
	AddComment (liste, "0 = English etc.");
	AddIntItem (&liste, "language", param.language);
	liste.Add ("");

	AddComment (liste, "Sound volume [0...120]");
	AddComment (liste, "Sounds are the terrain effects or the pickup noise.");
	AddIntItem (&liste, "sound_volume", param.sound_volume);
	liste.Add ("");

	AddComment (liste, "Volume of the background music [0...120]");
    AddIntItem (&liste, "music_volume", param.music_volume);
	liste.Add ("");

	liste.Add ("# ------------------------------------------------------------------");
	liste.Add ("#   The second group of params must be adjusted in this file.");
	liste.Add ("# ------------------------------------------------------------------");
	liste.Add ("");

	AddComment (liste, "Forward clipping distance");
	AddComment (liste, "Controls how far ahead of the camera the course");
	AddComment (liste, "is rendered. Larger values mean that more of the course is");
	AddComment (liste, "rendered, resulting in slower performance. Decreasing this ");
	AddComment (liste, "value is an effective way to improve framerates.");
	AddIntItem (&liste, "forward_clip_distance", param.forward_clip_distance);
	liste.Add ("");

	AddComment (liste, "Backward clipping distance");
	AddComment (liste, "Some objects aren't yet clipped to the view frustum, ");
	AddComment (liste, "so this value is used to control how far up the course these ");
	AddComment (liste, "objects are drawn.");
	AddIntItem (&liste, "backward_clip_distance", param.backward_clip_distance);
	liste.Add ("");

	AddComment (liste, "Field of View of the camera");
	AddIntItem (&liste, "fov", param.fov);
	liste.Add ("");

	AddComment (liste, "Bpp mode - bits per pixel [0...2]");
	AddComment (liste, "Controls the color depth of the OpenGL window");
	AddComment (liste, "0 = use current bpp setting of operating system,");
	AddComment (liste, "1 = 16 bpp, 2 = 32 bpp");
	AddIntItem (&liste, "bpp_mode", param.bpp_mode);
	liste.Add ("");

	AddComment (liste, "Tree detail distance");
	AddComment (liste, "Controls how far up the course the trees are drawn crosswise.");
	AddIntItem (&liste, "tree_detail_distance", param.tree_detail_distance);
	liste.Add ("");

	AddComment (liste, "Tux sphere divisions");
	AddComment (liste, "Controls how detailled the character is drawn");
	AddIntItem (&liste, "tux_sphere_divisions", param.tux_sphere_divisions);
	liste.Add ("");

	AddComment (liste, "Tux shadow sphere divisions");
	AddComment (liste, "The same but for the shadow of the character");
	AddIntItem (&liste, "tux_shadow_sphere_div", param.tux_shadow_sphere_divisions);
	liste.Add ("");

	AddComment (liste, "Detail level of the course");
	AddComment (liste, "This param is used for the quadtree and controls the");
	AddComment (liste, "LOD of the algorithm. ");	
	AddIntItem (&liste, "course_detail_level", param.course_detail_level);
	liste.Add ("");

	AddComment (liste, "Font type [0...2]");
	AddComment (liste, "0 = always arial-like font,");
	AddComment (liste, "1 = papercut font on the menu screens");
	AddComment (liste, "2 = papercut font for the hud display, too");
	AddIntItem (&liste, "use_papercut_font", param.use_papercut_font);
	liste.Add ("");

	AddComment (liste, "Cursor type [0...1]");
	AddComment (liste, "0 = normal cursor (arrow), 1 = icicle");
	AddIntItem (&liste, "ice_cursor", param.ice_cursor);
	liste.Add ("");

	AddComment (liste, "Draw full skybox [0...1]");
	AddComment (liste, "A normal skybox consists of 6 textures. In Tuxracer");
	AddComment (liste, "3 textures are invisible (top, bottom and back).");	
	AddComment (liste, "These textures needn't be drawn.");	
	AddIntItem (&liste, "full_skybox", param.full_skybox);
	liste.Add ("");

	AddComment (liste, "Audio frequency");
	AddComment (liste, "Typical values are 11025, 22050 ...");
	AddIntItem (&liste, "audio_freq", param.audio_freq);
	liste.Add ("");

	AddComment (liste, "Size of audio buffer");
	AddComment (liste, "Typical values are 512, 1024, 2048 ...");
	AddIntItem (&liste, "audio_buffer_size", param.audio_buffer_size);
	liste.Add ("");

	AddComment (liste, "Select the music:");
	AddComment (liste, "(the racing music is defined by a music theme)");
	AddItem (&liste, "menu_music", param.menu_music);
	AddItem (&liste, "credits_music", param.credits_music);
	AddItem (&liste, "config_music", param.config_music);
	liste.Add ("");

	AddComment (liste, "Restart if the resolution has been changed [0...1]");
	AddComment (liste, "Only for Windows users: if the game crashes after");
	AddComment (liste, "changing the resolution you should set this option to 1.");
	AddComment (liste, "Then you will have to restart for the new resolution.");
	AddIntItem (&liste, "restart_on_res_change", param.restart_on_res_change);
	liste.Add ("");

	AddComment (liste, "Use sqare root of scale factors for menu screens [0...1]");
	AddComment (liste, "Exprimental: these factors reduce the effect of screen scaling.");
	AddComment (liste, "The widgets are closer to their default sizes.");
	AddIntItem (&liste, "use_quad_scale", param.use_quad_scale);
	liste.Add ("");

	AddComment (liste, "Extra characters [0...1] and last selected character");
	AddIntItem (&liste, "extra_chars", param.extra_chars);
	AddIntItem (&liste, "gyro", param.gyro);
	AddItem (&liste, "character", param.character);
	liste.Add ("");

	// ---------------------------------------
	liste.Save (param.configfile);	
}

// --------------------------------------------------------------------

void InitConfig (char *arg0) {
#if defined (__vita__)
	(void)arg0;
	param.config_dir = "ux0:data/ExtremeTuxRacer";
	param.prog_dir = "app0:";
	param.data_dir = "ux0:data/ExtremeTuxRacer/data";
	param.configfile = param.config_dir + SEP + "options";
	if (!DirExists (param.config_dir.c_str())) mkdir (param.config_dir.c_str(), 0777);
#elif defined (OS_WIN32_MINGW) || defined(OS_WIN32_NATIVE)
	// the progdir is always the current dir
	param.config_dir = "config";
	param.data_dir = "data";
	param.configfile = param.config_dir + SEP + "options.txt";
#else
	char buff[256];
	if (strcmp (arg0, "./etr") == 0) { 		// start from work directory
		char *s = getcwd (buff, 256);
		if (s==NULL) {};
	} else {								// start with full path
		strcpy (buff, arg0);		
		if (strlen (buff) > 5) buff[strlen(buff)-3] = 0;
	} 
	param.prog_dir = buff;
	struct passwd *pwent = getpwuid (getuid ());
	param.config_dir = pwent->pw_dir;
	param.config_dir += SEP;
	param.config_dir += CONFIG_DIR;
	// or: param.config_dir = param.prog_dir + SEP + "config";
    if (!DirExists (param.config_dir.c_str()))
		mkdir (param.config_dir.c_str(), 0775); 
	param.data_dir = param.prog_dir + SEP + "data";
	param.configfile = param.config_dir + SEP + "options";
#endif

	param.screenshot_dir = param.data_dir + SEP + "screenshots";
	param.obj_dir = param.data_dir + SEP + "objects";
	param.env_dir2 = param.data_dir + SEP + "env";
	param.char_dir = param.data_dir + SEP + "char";
	param.keyframe_dir = param.char_dir + SEP + "keyframes";
	param.terr_dir = param.data_dir + SEP + "terrains";
	param.tex_dir = param.data_dir + SEP + "textures";
	param.common_course_dir = param.data_dir + SEP + "courses";
	param.common_cup_dir = param.data_dir + SEP + "cups";
	param.sounds_dir = param.data_dir + SEP + "sounds";
	param.music_dir = param.data_dir + SEP + "music";
	param.font_dir = param.data_dir + SEP + "fonts";
	param.trans_dir = param.data_dir + SEP + "translations";
	param.player_dir = param.data_dir + SEP + "players";

	param.ui_snow = true;
	param.view_mode = 1;
	param.display_fps = false;
	param.show_hud = true;

	if (FileExists (param.configfile.c_str())) {
//		SetConfigDefaults ();
		LoadConfigFile ();
	} else {
		SetConfigDefaults ();
		SaveConfigFile ();
	}
#ifdef __vita__
	param.fullscreen = false;
	param.ice_cursor = false;	/* niente puntatore del mouse */
	param.perf_level = 3;
	if (param.language < 0 || param.language > 13) param.language = 0;
#endif
	string playerfile = param.config_dir + SEP + PLAYER_FILE;
	if (FileExists (playerfile.c_str())) {
	} else {
	}
}

// ********************************************************************
//			configuration screen
// ********************************************************************

//#define NUM_LANG 1

static TVector2 cursor_pos = {0, 0};
static string res_names[NUM_RESOLUTIONS];
//static string languages[NUM_LANG];

static bool curr_fullscreen = false;
static bool prev_fullscreen;
static int  curr_res = 0;
static int  prev_res;
static int  curr_focus = 0;
static int  curr_mus_vol = 20;
static int  curr_sound_vol = 100;
static int  curr_detail_level = 5;
static int  curr_language = 0;
static bool paramchanged = false;
static TLang *LangList;
static int lastLang = 0;

void RestartSDL () {
#ifdef __vita__
	return;	/* risoluzione fissa: vitaGL non si puo' inizializzare due volte */
#endif
	// first close the resources that must be restored when
	// starting a new VideoMode. That are all resourcse controlled
	// by SDL or OpenGL
	Winsys.CloseJoystick ();		// controlled by SDL
	Tex.FreeTextureList ();			// textures are controlled by OpenGL
	Course.FreeCourseList ();		// contains the preview textures
	Char.FreeCharacterPreviews ();	// they are not reloaded !!!
	Audio.Close ();					// frees music and sound as well (SDL_mixer)
	SDL_Quit ();					// SDL main

	// second restore the freed resources
	Winsys.Init ();					// includes SetVideoMode 
 	Audio.Open ();					// clear, it has been closed before
	Sound.LoadSoundList ();			// all sounds must loaded again
	Music.LoadMusicList (); 		// same with music pieces
	Tex.LoadTextureList ();			// common textures
	Course.LoadCourseList ();		// only for the previews
	Course.ResetCourse ();			// the current course must be freed and reset

	// and some start settings which refer to the restored resources,
	// probably it's not necessary.
	Music.SetVolume (param.music_volume);
	g_game.course_id = 0;
	g_game.cup_id = 0;
	g_game.race_id = 0;
}

void SetConfig () {
	if (paramchanged) {	
		if (curr_res != prev_res || curr_fullscreen != prev_fullscreen) {
			// these changes require a new VideoMode
			param.res_type = curr_res;
			param.fullscreen = curr_fullscreen;

			#if defined (OS_WIN32_MINGW)
				// on windows we need to free and restore a lot of resources
				if (!param.restart_on_res_change) RestartSDL ();
			#elif defined (OS_LINUX)
				// on linux the resources seem to be kept at new VideoMode
				if (curr_res > 0) Winsys.SetupVideoMode (curr_res);
				else RestartSDL ();
			#endif
		}
		
		// the followind config params don't require a new VideoMode
		// they only must stored in the param structure (and saved)
		param.music_volume = curr_mus_vol;
		Music.SetVolume (param.music_volume);
		param.sound_volume = curr_sound_vol;
		param.perf_level = curr_detail_level;
		Winsys.SetFonttype ();
		if (param.language != curr_language) {
			param.language = curr_language;
			Trans.LoadTranslations (curr_language);
		}
		SaveConfigFile ();
	}
	Winsys.SetMode (g_game.prev_mode);
}

void ChangeRes (int val) {
	curr_res += val;
	if (curr_res < 0) curr_res = 0;
	if (curr_res >= NUM_RESOLUTIONS) curr_res = NUM_RESOLUTIONS-1;
	paramchanged = true; 
}

void ToggleFullscreen () {
	curr_fullscreen = !curr_fullscreen; 
	paramchanged = true; 
}

void ChangeMusVol (int val) {
	curr_mus_vol += val;
	if (curr_mus_vol < 0) curr_mus_vol = 0;
	if (curr_mus_vol > 120) curr_mus_vol = 120;
	paramchanged = true; 
}

void ChangeSoundVol (int val) {
	curr_sound_vol += val;
	if (curr_sound_vol < 0) curr_sound_vol = 0;
	if (curr_sound_vol > 120) curr_sound_vol = 120;
	paramchanged = true; 
}

void ChangeDetail (int val) {
	curr_detail_level += val;
	if (curr_detail_level < 1) curr_detail_level = 1;
	if (curr_detail_level > 3) curr_detail_level = 3;
	paramchanged = true; 
}

void ChangeLanguage (int val) {
	curr_language += val;
	if (curr_language < 0) curr_language = 0;
	if (curr_language > lastLang) curr_language = lastLang;
	paramchanged = true; 
}

#ifdef __vita__
/* Schermata ridisegnata per la Vita: volume, lingua e personaggi extra.
   Risoluzione, schermo intero e dettaglio sono fissi. */
enum { CF_MUSIC, CF_SOUND, CF_LANG, CF_EXTRA, CF_GYRO, CF_CANCEL, CF_SAVE };
static const int ROW_X = 110, ROW_W = 740, ROW_Y = 106, ROW_H = 52, ROW_STEP = 57;
static const int BTN_Y = 402, BTN_W = 250, BTN_H = 66;
static const int CANCEL_X = 200, SAVE_X = 510;
static const int LESS_X = 560, MORE_X = 770, ARROW = 64;
static int old_mus_vol, old_sound_vol, old_language;
static bool curr_extra, curr_gyro;

static void ApplyPreview () {
	Music.SetVolume (curr_mus_vol);
	if (param.language != curr_language) {
		param.language = curr_language;
		Trans.LoadTranslations (curr_language);
		Course.Localize ();
		Events.Localize ();
	}
}

static void LeaveConfig (bool save) {
	if (!save) {
		curr_mus_vol = old_mus_vol;
		curr_sound_vol = old_sound_vol;
		curr_language = old_language;
		ApplyPreview ();
	}
	param.music_volume = curr_mus_vol;
	param.sound_volume = curr_sound_vol;
	if (save) {
		param.extra_chars = curr_extra;
		param.gyro = curr_gyro;
		Char.ApplyExtras ();
		/* se era scelto un extra appena tolto, si torna al primo standard */
		if (g_game.char_id >= Char.numCharacters) {
			g_game.char_id = 0;
			param.character = Char.CharList[0].dir;
		}
		SaveConfigFile ();
	}
	Winsys.SetMode (g_game.prev_mode);
}

static void ChangeValue (int row, int dir) {
	if (row == CF_EXTRA) { curr_extra = !curr_extra; return; }
	if (row == CF_GYRO) { curr_gyro = !curr_gyro; return; }
	int *vol = row == CF_MUSIC ? &curr_mus_vol : &curr_sound_vol;
	if (row == CF_LANG && Trans.numLanguages > 0)
		curr_language = (curr_language + dir + Trans.numLanguages) % Trans.numLanguages;
	else *vol = MIN (120, MAX (0, *vol + dir * 10));
	ApplyPreview ();
}

void GameConfigKeys (unsigned int key, bool /*special*/, bool release, int, int) {
	if (release) return;
	switch (key) {
		case SDLK_ESCAPE: LeaveConfig (false); break;
		case SDLK_RETURN: LeaveConfig (curr_focus != CF_CANCEL); break;
		case SDLK_UP:
			if (curr_focus >= CF_CANCEL) curr_focus = CF_GYRO;
			else if (curr_focus > 0) curr_focus--;
			break;
		case SDLK_DOWN:
			if (curr_focus < CF_GYRO) curr_focus++;
			else if (curr_focus == CF_GYRO) curr_focus = CF_SAVE;
			break;
		case SDLK_LEFT:
		case SDLK_RIGHT:
			if (curr_focus >= CF_CANCEL)
				curr_focus = key == SDLK_LEFT ? CF_CANCEL : CF_SAVE;
			else ChangeValue (curr_focus, key == SDLK_LEFT ? -1 : 1);
			break;
	}
}

void GameConfigMouseFunc (int, int state, int x, int y) {
	static int pressed = -1;
	/* i pulsanti agiscono al rilascio, per non toccare anche il menu dopo */
	if (state != 1) {
		if (pressed >= 0) LeaveConfig (pressed == CF_SAVE);
		pressed = -1;
		return;
	}
	pressed = -1;
	for (int row = 0; row <= CF_GYRO; row++) {
		int top = ROW_Y + row * ROW_STEP;
		if (y < top || y >= top + ROW_H || x < ROW_X || x >= ROW_X + ROW_W) continue;
		curr_focus = row;
		if (x >= LESS_X - 30 && x < LESS_X + ARROW + 20) ChangeValue (row, -1);
		else if (x >= MORE_X - 20) ChangeValue (row, 1);
	}
	if (y >= BTN_Y && y < BTN_Y + BTN_H) {
		if (x >= CANCEL_X && x < CANCEL_X + BTN_W) pressed = curr_focus = CF_CANCEL;
		if (x >= SAVE_X && x < SAVE_X + BTN_W) pressed = curr_focus = CF_SAVE;
	}
}

void GameConfigMotionFunc (int, int) {}

void GameConfigInit (void) {
	init_ui_snow ();
	lastLang = Trans.numLanguages - 1;
	curr_mus_vol = old_mus_vol = param.music_volume;
	curr_sound_vol = old_sound_vol = param.sound_volume;
	curr_language = old_language = param.language;
	curr_extra = param.extra_chars;
	curr_gyro = param.gyro;
	curr_focus = CF_MUSIC;
	Music.Play (param.config_music, -1);
}

static void Centered (float cx, float y, float size, TColor col, const string &s,
		float maxw = 900) {
	FT.SetSize (size);
	float len = FT.GetTextWidth (s);
	if (len > maxw) FT.SetSize (size * maxw / len);
	FT.SetColor (col);
	FT.DrawString (cx - FT.GetTextWidth (s) / 2, y, s);
}

static void Triangle (int x, int y, bool right, TColor col) {
	float yy = param.y_resolution - y;
	float base = right ? x + 12 : x + ARROW - 12;
	float tip = right ? x + ARROW - 12 : x + 12;
	const GLfloat vtx[] = {base, yy - 6, base, yy - 46, tip, yy - 26};
	glDisable (GL_TEXTURE_2D);
	glEnableClientState (GL_VERTEX_ARRAY);
	glColor4f (col.r, col.g, col.b, 1.0);
	glVertexPointer (2, GL_FLOAT, 0, vtx);
	glDrawArrays (GL_TRIANGLES, 0, 3);
	glDisableClientState (GL_VERTEX_ARRAY);
	glEnable (GL_TEXTURE_2D);
}

void GameConfigLoop (double time_step) {
	int ww = param.x_resolution;
	int hh = param.y_resolution;
	Music.Update ();
	check_gl_error ();
	set_gl_options (GUI);
	ClearRenderContext ();
	SetupGuiDisplay ();
	if (param.ui_snow) {
		update_ui_snow (time_step);
		draw_ui_snow ();
	}
	glColor4f (1, 1, 1, 1);
	Tex.Draw (BOTTOM_LEFT, 0, hh-256, 1);
	Tex.Draw (BOTTOM_RIGHT, ww-256, hh-256, 1);
	Tex.Draw (TOP_LEFT, 0, 0, 1);
	Tex.Draw (TOP_RIGHT, ww-256, 0, 1);
	Tex.Draw (T_TITLE_SMALL, CENTER, -4, 1.0);

	for (int row = 0; row <= CF_GYRO; row++) {
		int y = ROW_Y + row * ROW_STEP;
		TColor col = curr_focus == row ? colDYell : colWhite;
		DrawFrameX (ROW_X, y, ROW_W, ROW_H, curr_focus == row ? 5 : 2,
			colDBackgr, col, 0.85);
		string label = row == CF_EXTRA ?
			string (TR2 ("Extra characters", "Personaggi extra")) :
			row == CF_GYRO ? string (TR2 ("Gyro controls", "Giroscopio")) :
			Trans.Text (row == CF_MUSIC ? 33 : row == CF_SOUND ? 34 : 35);
		float size = 36;
		FT.SetSize (size);
		float len = FT.GetTextWidth (label);
		if (len > LESS_X - ROW_X - 40) FT.SetSize (size * (LESS_X - ROW_X - 40) / len);
		FT.SetColor (col);
		FT.DrawString (ROW_X + 30, y + 4, label);
		bool on = row == CF_EXTRA ? curr_extra : curr_gyro;
		string value = row == CF_LANG ? Trans.GetLanguage (curr_language) :
			row >= CF_EXTRA ? string (on ? TR2 ("On", "Sì") : TR2 ("Off", "No")) :
			Int_StrN (row == CF_MUSIC ? curr_mus_vol : curr_sound_vol);
		Centered ((LESS_X + MORE_X + ARROW) / 2, y + 4, 36, col, value,
			MORE_X - LESS_X - ARROW - 8);
		Triangle (LESS_X, y, false, col);
		Triangle (MORE_X, y, true, col);
	}
	for (int b = CF_CANCEL; b <= CF_SAVE; b++) {
		int x = b == CF_CANCEL ? CANCEL_X : SAVE_X;
		TColor col = curr_focus == b ? colDYell : colWhite;
		DrawFrameX (x, BTN_Y, BTN_W, BTN_H, curr_focus == b ? 5 : 2,
			curr_focus == b ? colMBackgr : colDBackgr, col, 0.95);
		Centered (x + BTN_W / 2, BTN_Y + 10, 40, col,
			b == CF_CANCEL ? Trans.Text (28) : TR2 ("Save", "Salva"));
	}
	DrawFrameX (80, 488, 800, 44, 0, colDDBackgr, colDDBackgr, 0.6);
	Centered (ww / 2, 495, 24, colWhite, TR2 (
		"Up/down: select    Left/right: change    X: save    O: cancel",
		"Su/giù: scegli    Sinistra/destra: cambia    X: salva    O: annulla"));
	Reshape (ww, hh);
	Winsys.SwapBuffers ();
}

void GameConfigTerm (void) {}
#else
void GameConfigKeys (unsigned int key, bool /*special*/, bool release, int /*x*/, int /*y*/) {
	if (release) return;
	switch (key) {
		case SDLK_q: Winsys.Quit (); break;
		case SDLK_ESCAPE: Winsys.SetMode (g_game.prev_mode); break;
		case SDLK_TAB: if (curr_focus < 7) curr_focus++; else curr_focus = 0; break;
		case SDLK_RETURN:
			switch (curr_focus) {
				case 6: Winsys.SetMode (g_game.prev_mode); break;
				case 7: SetConfig (); break;
				default: SetConfig (); break;
			} break;
		case SDLK_LEFT:
			switch (curr_focus) {
				case 0: ToggleFullscreen (); break; 
				case 1: ChangeRes (-1); break;
				case 2: ChangeMusVol (-1); break;
				case 3: ChangeSoundVol (-1); break;
				case 4: ChangeDetail (-1); break;
				case 5: ChangeLanguage (-1); break;
			} break;
		case SDLK_RIGHT:
			switch (curr_focus) {
				case 0: ToggleFullscreen (); break; 
				case 1: ChangeRes (1); break;
				case 2: ChangeMusVol (1); break;
				case 3: ChangeSoundVol (1); break;
				case 4: ChangeDetail (1); break;
				case 5: ChangeLanguage (1); break;
			} break;
		case SDLK_UP: if (curr_focus > 0) curr_focus--; break;
		case SDLK_DOWN: if (curr_focus < 7) curr_focus++; break;
	}
}

void ChangeConfigSelection (int focus, int dir) {
	if (dir == 0) {
		switch (focus) {
			case 1: ChangeRes (1); break;
			case 2: ChangeMusVol (1); break;
			case 3: ChangeSoundVol (1); break;
			case 4: ChangeDetail (1); break;
			case 5: ChangeLanguage (-1); break;
		}
	} else {
		switch (focus) {
			case 1: ChangeRes (-1); break;
			case 2: ChangeMusVol (-1); break;
			case 3: ChangeSoundVol (-1); break;
			case 4: ChangeDetail (-1); break;
			case 5: ChangeLanguage (1); break;
		}
	}
}

void GameConfigMouseFunc (int /*button*/, int state, int x, int y) {
	int focus, dr;
	if (state == 1) {
		GetFocus (x, y, &focus, &dr);
		switch (focus) {
			case 0: ToggleFullscreen (); break; 
			case 1: ChangeConfigSelection (focus, dr); break;
			case 2: ChangeConfigSelection (focus, dr); break;
			case 3: ChangeConfigSelection (focus, dr); break;
			case 4: ChangeConfigSelection (focus, dr); break;
			case 5: ChangeConfigSelection (focus, dr); break;
			case 6: Winsys.SetMode (g_game.prev_mode); break;
			case 7: SetConfig (); break;
		}
	}
}

void GameConfigMotionFunc (int x, int y) {

    TVector2 old_pos;
 	int sc, dir;
	if (Winsys.ModePending ()) return;
	
	GetFocus (x, y, &sc, &dir);
	if (sc >= 0) curr_focus = sc;
	y = param.y_resolution - y;

    old_pos = cursor_pos;
    cursor_pos = MakeVector2 (x, y);
    if  (old_pos.x != x || old_pos.y != y) {
		if (param.ui_snow) push_ui_snow (cursor_pos);
    }
}

// ------------------ Init --------------------------------------------

static TArea area;
static int framewidth, frameheight;
static int dd, rightpos;

void GameConfigInit (void) {
	Winsys.ShowCursor (!param.ice_cursor);    
	Winsys.KeyRepeat (true);
	init_ui_snow (); 

	LangList = Trans.languages;
	lastLang = Trans.numLanguages - 1;

	//SDL_Surface *surf = 0;
	//surf = SDL_GetVideoSurface ();

	for (int i=0; i<NUM_RESOLUTIONS; i++) res_names[i] = Winsys.GetResName (i);
 
	paramchanged = false;

	// read the start params:
	curr_res = param.res_type;
	prev_res = param.res_type;
	curr_fullscreen = param.fullscreen;
	prev_fullscreen = param.fullscreen;
	curr_mus_vol = param.music_volume;
	curr_sound_vol = param.sound_volume;
	curr_detail_level = param.perf_level;
	curr_language = param.language;
	if (curr_language > lastLang) curr_language = lastLang;

	framewidth = 550 * param.scale;
	frameheight = 50 * param.scale;
	area = AutoAreaN (30, 80, framewidth);
	FT.AutoSizeN (4);
	dd = FT.AutoDistanceN (3);
	if (dd < 36) dd = 36;
	rightpos = area.right -48;

	ResetWidgets ();
	AddCheckbox (area.left, area.top, 0, framewidth-16, Trans.Text(31));
	AddArrow (rightpos, area.top+dd*1, 0, 1);
	AddArrow (rightpos, area.top+dd*1+18, 1, 1);
	AddArrow (rightpos, area.top+dd*2, 0, 2);
	AddArrow (rightpos, area.top+dd*2+18, 1, 2);
	AddArrow (rightpos, area.top+dd*3, 0, 3);
	AddArrow (rightpos, area.top+dd*3+18, 1, 3);
	AddArrow (rightpos, area.top+dd*4, 0, 4);
	AddArrow (rightpos, area.top+dd*4+18, 1, 4);
	AddArrow (rightpos, area.top+dd*5, 0, 5);
	AddArrow (rightpos, area.top+dd*5+18, 1, 5);	

	int siz = FT.AutoSizeN (5);
	AddTextButton (Trans.Text(28), area.left+50, AutoYPosN (80), 6, siz);
	double len = FT.GetTextWidth (Trans.Text(8));
	AddTextButton (Trans.Text(15), area.right-len-50, AutoYPosN (80), 7, siz);

	curr_focus = 0;
	Music.Play (param.config_music, -1);
}

void GameConfigLoop (double time_step) {
	int ww = param.x_resolution;
	int hh = param.y_resolution;

	Music.Update ();    
			
	check_gl_error();
	Music.Update ();    
    set_gl_options (GUI);
    ClearRenderContext ();
    SetupGuiDisplay ();
    
	if (param.ui_snow) {
		update_ui_snow (time_step);
		draw_ui_snow();
    }

	Tex.Draw (T_TITLE_SMALL, CENTER, AutoYPosN (5), 1.0);
	Tex.Draw (BOTTOM_LEFT, 0, hh-256, 1);
	Tex.Draw (BOTTOM_RIGHT, ww-256, hh-256, 1);
	Tex.Draw (TOP_LEFT, 0, 0, 1);
	Tex.Draw (TOP_RIGHT, ww-256, 0, 1);

//	DrawFrameX (area.left, area.top, area.right-area.left, area.bottom - area.top, 
//			0, colMBackgr, colBlack, 0.2);

	FT.AutoSizeN (4);
	PrintCheckbox (0, curr_focus, curr_fullscreen);

	if (curr_focus == 1) FT.SetColor (colDYell); else FT.SetColor (colWhite);
	FT.DrawString (area.left, area.top + dd, Trans.Text(32));
	if (curr_focus == 2) FT.SetColor (colDYell); else FT.SetColor (colWhite);
	FT.DrawString (area.left, area.top + dd*2, Trans.Text(33));
	if (curr_focus == 3) FT.SetColor (colDYell); else FT.SetColor (colWhite);
	FT.DrawString (area.left, area.top + dd*3, Trans.Text(34));
	if (curr_focus == 4) FT.SetColor (colDYell); else FT.SetColor (colWhite);
	FT.DrawString (area.left, area.top + dd*4, Trans.Text(36));
	if (curr_focus == 5) FT.SetColor (colDYell); else FT.SetColor (colWhite);
	FT.DrawString (area.left, area.top + dd*5, Trans.Text(35));

	FT.SetColor (colWhite);
	FT.DrawString (area.left+240, area.top + dd, res_names[curr_res]);
	FT.DrawString (area.left+240, area.top + dd*2, Int_StrN (curr_mus_vol));
	FT.DrawString (area.left+240, area.top + dd*3, Int_StrN (curr_sound_vol));
	FT.DrawString (area.left+240, area.top + dd*4, Int_StrN (curr_detail_level));
	FT.DrawString (area.left+240, area.top + dd*5, LangList[curr_language].language);

	PrintArrow (0, (curr_res < (NUM_RESOLUTIONS-1)));
	PrintArrow (1, (curr_res > 0));	
	PrintArrow (2, (curr_mus_vol < 120));
	PrintArrow (3, (curr_mus_vol > 0));	
	PrintArrow (4, (curr_sound_vol < 120));
	PrintArrow (5, (curr_sound_vol > 0));	
	PrintArrow (6, (curr_detail_level < 3));
	PrintArrow (7, (curr_detail_level > 1));	
	PrintArrow (8, (curr_language > 0));	
 	PrintArrow (9, (curr_language < lastLang));
	
	PrintTextButton (0, curr_focus);
	PrintTextButton (1, curr_focus);

	#if defined (OS_WIN32_MINGW)
		if ((curr_res != prev_res || curr_fullscreen != prev_fullscreen) &&
		param.restart_on_res_change) {
			FT.SetColor (colDYell);
			FT.AutoSizeN (4);
			FT.DrawString (CENTER, AutoYPosN (68), "The video adjustments have changed,");
			FT.DrawString (CENTER, AutoYPosN (72), "You need to restart the game");
		} else {
			FT.SetColor (colLGrey);
			FT.AutoSizeN (3);
			FT.DrawString (CENTER, AutoYPosN (68), Trans.Text(41));
			FT.DrawString (CENTER, AutoYPosN (72), Trans.Text(42));
		}
	#else 
		FT.SetColor (colWhite);
		FT.AutoSizeN (3);
		FT.DrawString (CENTER, AutoYPosN (68), Trans.Text(41));
		FT.DrawString (CENTER, AutoYPosN (72), Trans.Text(42));
	#endif

	if (param.ice_cursor) DrawCursor ();
	Reshape (ww, hh);
	Winsys.SwapBuffers ();
}

void GameConfigTerm (void) {
	Winsys.KeyRepeat (false);
}

#endif

void RegisterGameConfig () {
	Winsys.SetModeFuncs (GAME_CONFIG, GameConfigInit, GameConfigLoop, GameConfigTerm,
 		GameConfigKeys, GameConfigMouseFunc, GameConfigMotionFunc, NULL, NULL, NULL);
}

