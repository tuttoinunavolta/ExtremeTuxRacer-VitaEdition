/* --------------------------------------------------------------------
EXTREME TUXRACER

Copyright (C) 1999-2001 Jasmin F. Patry (Tuxracer)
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

#include "race_select.h"
#include "ogl.h"
#include "textures.h"
#include "particles.h"
#include "audio.h"
#include "env.h"
#include "course.h"
#include "gui.h"
#include "font.h"
#include "translation.h"
#include "vita_ui.h"

static int curr_focus = 0;
static int curr_light = 0;
static int lastLight = 3;
static int curr_snow = 0;
static int lastSnow = 3;
static int curr_wind = 0;
static int lastWind = 3;
static int curr_mirror = 0;
static int lastMirror = 1;
static int curr_random = 0;
static int lastRandom = 1;
static int curr_course = 0;
static int lastCourse;
static TVector2 cursor_pos = {0, 0};

static TCourse *CourseList;

void SetRaceConditions (void) {
	if (curr_random > 0) {
		g_game.mirror_id = IRandom (0, lastMirror);
		g_game.light_id = IRandom (0, lastLight);
		g_game.snow_id = IRandom (0, lastSnow);
		g_game.wind_id = IRandom (0, lastWind);
		curr_random = 0;
	} else {
		g_game.mirror_id = curr_mirror;
		g_game.light_id = curr_light;
		g_game.snow_id = curr_snow;
		g_game.wind_id = curr_wind;
	}
	g_game.course_id = curr_course;
	g_game.theme_id = CourseList[curr_course].music_theme;
	g_game.game_type = PRACTICING;
	Winsys.SetMode (LOADING); 
}

void ChangeSelection (int focus, int dir) {
	if (dir == 0) {
		switch (focus) {
			case 0:	curr_course = curr_course > 0 ? curr_course - 1 : lastCourse; break;
			case 1: if (curr_light > 0) curr_light--; break;
			case 2: if (curr_snow > 0) curr_snow--; break;
			case 3: if (curr_wind > 0) curr_wind--; break;	
			case 4: if (curr_mirror > 0) curr_mirror--; break;	
			case 5: if (curr_random > 0) curr_random--; break;	
		}
	} else {
		switch (focus) {
			case 0:	curr_course = curr_course < lastCourse ? curr_course + 1 : 0; break;
			case 1: if (curr_light < lastLight) curr_light++; break;
			case 2: if (curr_snow < lastSnow) curr_snow++; break;
			case 3: if (curr_wind < lastWind) curr_wind++; break;	
			case 4: if (curr_mirror < lastMirror) curr_mirror++; break;	
			case 5: if (curr_random < lastRandom) curr_random++; break;	
		}
	}
}

#ifdef __vita__
/* Schermata ridisegnata: pista in alto, condizioni in colonna a sinistra,
   anteprima e descrizione a destra. Focus: 0 pista, 1-5 condizioni,
   6 gara, 7 indietro. */
enum { F_COURSE = 0, F_LAST_VAR = 5, F_RACE = 6, F_BACK = 7 };

static const VitaRect course_bar = {30, 14, 900, 66};
static const VitaRect back_btn = {30, 414, 190, 62};
static const VitaRect race_btn = {240, 414, 250, 62};
static const VitaRect info_box = {510, 270, 430, 200};

static VitaRect VarRow (int i) {	/* i = 1..5 */
	VitaRect r = {30, 96 + (i - 1) * 62, 460, 54};
	return r;
}

static int *VarValue (int i) {
	int *v[] = {&curr_light, &curr_snow, &curr_wind, &curr_mirror, &curr_random};
	return v[i - 1];
}

static int VarLast (int i) {
	int v[] = {lastLight, lastSnow, lastWind, lastMirror, lastRandom};
	return v[i - 1];
}

static const char *VarName (int i) {
	switch (i) {
		case 1: return TR2 ("Light", "Luce");
		case 2: return TR2 ("Snow", "Neve");
		case 3: return TR2 ("Wind", "Vento");
		case 4: return TR2 ("Mirror", "Specchio");
		default: return TR2 ("Random", "Casuale");
	}
}

static const char *ValueName (int i, int v) {
	static const char *en[5][4] = {
		{"Sunny", "Cloudy", "Evening", "Night"}, {"None", "Light", "Medium", "Heavy"},
		{"None", "Light", "Medium", "Strong"}, {"Off", "On"}, {"Off", "On"}};
	static const char *it[5][4] = {
		{"Sole", "Nuvole", "Sera", "Notte"}, {"Nessuna", "Leggera", "Media", "Fitta"},
		{"Nessuno", "Debole", "Medio", "Forte"}, {"No", "Sì"}, {"No", "Sì"}};
	return TR2 (en[i - 1][v], it[i - 1][v]);
}

static void VarHelp (int i, const char *&a, const char *&b, const char *&c) {
	switch (i) {
		case 1:
			a = TR2 ("Time of day and sky:", "Orario e cielo:");
			b = TR2 ("sunny, cloudy,", "sole, nuvole,");
			c = TR2 ("evening or night.", "sera o notte.");
			break;
		case 2:
			a = TR2 ("Snowfall during the race.", "Nevicata durante la gara.");
			b = TR2 ("Heavy snow makes it", "Se è fitta si vede");
			c = TR2 ("harder to see.", "peggio la pista.");
			break;
		case 3:
			a = TR2 ("Wind pushes you", "Il vento ti spinge");
			b = TR2 ("while you race:", "mentre corri: più è");
			c = TR2 ("the stronger, the more.", "forte, più ti sposta.");
			break;
		case 4:
			a = TR2 ("Mirrored course:", "Pista a specchio:");
			b = TR2 ("left turns become", "le curve a sinistra");
			c = TR2 ("right turns.", "diventano curve a destra.");
			break;
		default:
			a = TR2 ("Light, snow, wind and", "Luce, neve, vento e");
			b = TR2 ("mirror are picked at", "pista a specchio:");
			c = TR2 ("random at the start.", "a caso al via.");
			break;
	}
}

/* dir -1/1: un passo; wrap: ricomincia dal primo (tocco sul valore) */
static void Step (int focus, int dir, bool wrap = false) {
	if (wrap && focus >= 1 && focus <= F_LAST_VAR) {
		int *v = VarValue (focus);
		*v = *v < VarLast (focus) ? *v + 1 : 0;
	} else ChangeSelection (focus, dir > 0 ? 1 : 0);
}

static void RaceSelectKeys (unsigned int key, bool special, bool release, int x, int y) {
	if (release) return;
	switch (key) {
		case SDLK_ESCAPE: Winsys.SetMode (GAME_TYPE_SELECT); break;
		case SDLK_UP:
			if (curr_focus == F_BACK) curr_focus = F_LAST_VAR;
			else if (curr_focus > 0) curr_focus--;
			break;
		case SDLK_DOWN: if (curr_focus < F_RACE) curr_focus++; break;
		case SDLK_LEFT:
		case SDLK_RIGHT:
			if (curr_focus >= F_RACE)
				curr_focus = key == SDLK_LEFT ? F_BACK : F_RACE;
			else Step (curr_focus, key == SDLK_LEFT ? -1 : 1);
			break;
		case SDLK_RETURN:
			if (curr_focus == F_BACK) Winsys.SetMode (GAME_TYPE_SELECT);
			else if (curr_focus == F_RACE) SetRaceConditions ();
			else curr_focus++;
			break;
	}
}

static void RaceSelectMouseFunc (int button, int state, int x, int y) {
	static int pressed = -1;
	if (state != 1) {	/* i pulsanti agiscono al rilascio */
		if (pressed == F_RACE) SetRaceConditions ();
		else if (pressed == F_BACK) Winsys.SetMode (GAME_TYPE_SELECT);
		pressed = -1;
		return;
	}
	pressed = -1;
	if (course_bar.Has (x, y)) {
		curr_focus = F_COURSE;
		if (x < course_bar.x + 100) Step (F_COURSE, -1);
		else if (x >= course_bar.x + course_bar.w - 100) Step (F_COURSE, 1);
	}
	for (int i = 1; i <= F_LAST_VAR; i++) {
		VitaRect r = VarRow (i);
		if (!r.Has (x, y)) continue;
		curr_focus = i;
		if (x >= r.x + 170 && x < r.x + 240) Step (i, -1);
		else Step (i, 1, x < r.x + r.w - 70);
	}
	if (race_btn.Has (x, y)) pressed = curr_focus = F_RACE;
	if (back_btn.Has (x, y)) pressed = curr_focus = F_BACK;
}

static void RaceSelectMotionFunc (int x, int y) {}

void RaceSelectInit (void) {
	init_ui_snow ();
	Music.Play (param.menu_music, -1);
	CourseList = Course.CourseList;
	lastCourse = Course.numCourses - 1;
	curr_focus = F_COURSE;
	g_game.loopdelay = 20;
}

void RaceSelectLoop (double timestep) {
	check_gl_error ();
	set_gl_options (GUI);
	ClearRenderContext ();
	SetupGuiDisplay ();
	Music.Update ();
	VuiBackground (timestep);
	const TCourse &course = CourseList[curr_course];

	bool foc = curr_focus == F_COURSE;
	TColor col = foc ? colDYell : colWhite;
	VuiFrame (course_bar, foc);
	VuiCentered (480, course_bar.y + 10, 44, col, course.name, 660);
	VuiArrow (course_bar.x + 20, course_bar.y + 9, false, true, col);
	VuiArrow (course_bar.x + course_bar.w - 20 - VUI_ARROW, course_bar.y + 9, true,
		true, col);
	VuiText (course_bar.x + 86, course_bar.y + 22, 22, colWhite,
		Int_StrN (curr_course + 1) + "/" + Int_StrN (lastCourse + 1));

	for (int i = 1; i <= F_LAST_VAR; i++) {
		VitaRect r = VarRow (i);
		foc = curr_focus == i;
		col = foc ? colDYell : colWhite;
		VuiFrame (r, foc);
		VuiText (r.x + 16, r.y + 9, 32, col, VarName (i), 158);
		int v = *VarValue (i);
		VuiArrow (r.x + 180, r.y + 3, false, v > 0, col);
		VuiCentered (r.x + 314, r.y + 9, 32, col, ValueName (i, v), 160);
		VuiArrow (r.x + 400, r.y + 3, true, v < VarLast (i), col);
	}

	glColor4f (1, 1, 1, 1);
	Tex.DrawDirectFrame (course.preview, 613, 92, 224, 168, 3, colWhite);

	DrawFrameX (info_box.x, info_box.y, info_box.w, info_box.h, 2,
		colDDBackgr, colWhite, 0.9);
	if (curr_focus >= 1 && curr_focus <= F_LAST_VAR) {
		const char *a, *b, *c;
		VarHelp (curr_focus, a, b, c);
		VuiCentered (725, info_box.y + 16, 38, colDYell, VarName (curr_focus));
		VuiCentered (725, info_box.y + 74, 28, colWhite, a, 400);
		VuiCentered (725, info_box.y + 110, 28, colWhite, b, 400);
		VuiCentered (725, info_box.y + 146, 28, colWhite, c, 400);
	} else {
		for (int i = 0; i < course.num_lines; i++)
			VuiText (info_box.x + 14, info_box.y + 6 + i * 21, 20, colWhite, course.desc[i]);
		VuiCentered (725, info_box.y + info_box.h - 28, 20, colDYell,
			string (TR2 ("Author: ", "Autore: ")) + course.author, 400);
	}

	VuiButton (back_btn, curr_focus == F_BACK, true, Trans.Text (8));
	VuiButton (race_btn, curr_focus == F_RACE, true, Trans.Text (13));
	VuiControlsHint ();
	Winsys.SwapBuffers ();
}
#else
static void RaceSelectMotionFunc (int x, int y) {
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

static void RaceSelectMouseFunc (int button, int state, int x, int y ){
	int foc, dir;
	if (state == 1) {
		GetFocus (x, y, &foc, &dir);
		switch (foc) {
			case 0: ChangeSelection (foc, dir); break;
			case 1: if (curr_light < lastLight) curr_light++; else curr_light = 0; break;
			case 2: if (curr_snow < lastSnow) curr_snow++; else curr_snow = 0; break;
			case 3: if (curr_wind < lastWind) curr_wind++; else curr_wind = 0; break;
			case 4: if (curr_mirror < lastMirror) curr_mirror++; else curr_mirror = 0; break;
			case 5: if (curr_random < lastRandom) curr_random++; else curr_random = 0; break;
			case 6: SetRaceConditions (); break;
			case 7: Winsys.SetMode (GAME_TYPE_SELECT); break;
		}
	}
}

static void RaceSelectKeys (unsigned int key, bool special, bool release, int x, int y) {
	if (release) return;
	switch (key) {
		case SDLK_ESCAPE: Winsys.SetMode (GAME_TYPE_SELECT); break;
		case SDLK_TAB:
			if (curr_focus < 7) curr_focus++;
			else curr_focus = 0; break;
		case SDLK_DOWN: ChangeSelection (curr_focus, 1); break;
		case SDLK_UP: ChangeSelection (curr_focus, 0); break;
		case SDLK_LEFT: ChangeSelection (curr_focus, 0); break;
		case SDLK_RIGHT: ChangeSelection (curr_focus, 1); break;
		case SDLK_u: param.ui_snow = !param.ui_snow; break;
		case SDLK_t: g_game.force_treemap = !g_game.force_treemap; break;
		case SDLK_c: g_game.treesize++; 
				if (g_game.treesize > 5) g_game.treesize = 1; break;
		case SDLK_v: g_game.treevar++; 
				if (g_game.treevar > 5) g_game.treevar = 1; break;
		case SDLK_RETURN:
			if (curr_focus == 8) Winsys.SetMode (GAME_TYPE_SELECT);
			else SetRaceConditions ();	break;
	}
}

// --------------------------------------------------------------------
static TArea area;
static int framewidth, frameheight, frametop;
static int prevtop, prevwidth, prevheight;
static int icontop, iconsize, iconspace, iconleft, iconsumwidth;
static int boxleft, boxwidth;

void RaceSelectInit (void) {
	Winsys.ShowCursor (!param.ice_cursor);    
	Music.Play (param.menu_music, -1);
	
	CourseList = Course.CourseList;
	lastCourse = Course.numCourses - 1;

	framewidth = 550 * param.scale;
	frameheight = 50 * param.scale;
	frametop = AutoYPosN (30);
	
	area = AutoAreaN (30, 80, framewidth);
	prevtop = AutoYPosN (50);
	prevheight = 144 * param.scale;
	prevwidth = 192 * param.scale;
	boxwidth = framewidth - prevwidth - 20;
	boxleft = area.right - boxwidth;
	icontop = AutoYPosN (40);
	iconsize = 32 * param.scale;
	iconspace = (int)((iconsize+6) * 1.5);
	iconsumwidth = iconspace * 4 + iconsize;
	iconleft = (param.x_resolution - iconsumwidth) / 2;

	ResetWidgets ();
	AddArrow (area.left + framewidth + 8, frametop, 0, 0);
	AddArrow (area.left + framewidth + 8, frametop+18, 1, 0);

	AddIconButton (iconleft, icontop, 1, Tex.TexID (LIGHT_BUTT), iconsize); 
	AddIconButton (iconleft + iconspace, icontop, 2, Tex.TexID (SNOW_BUTT), iconsize); 
	AddIconButton (iconleft + iconspace*2, icontop, 3, Tex.TexID (WIND_BUTT), iconsize); 
	AddIconButton (iconleft + iconspace*3, icontop, 4, Tex.TexID (MIRROR_BUTT), iconsize); 
	AddIconButton (iconleft + iconspace*4, icontop, 5, Tex.TexID (RANDOM_BUTT), iconsize); 

	int siz = FT.AutoSizeN (5);
	double len1 = FT.GetTextWidth (Trans.Text(13));
	AddTextButton (Trans.Text(13), area.right-len1-50, AutoYPosN (80), 6, siz);
 	AddTextButton (Trans.Text(8), area.left + 50, AutoYPosN (80), 7, siz);

	curr_focus = 0;
	g_game.loopdelay = 20;
}

void RaceSelectLoop (double timestep){
	int ww = param.x_resolution;
	int hh = param.y_resolution;
	TColor col;
		
	check_gl_error();
   	set_gl_options (GUI );
    ClearRenderContext ();
	SetupGuiDisplay ();

	Music.Update ();    

	if (param.ui_snow) {
		update_ui_snow (timestep);
		draw_ui_snow ();
	}

	Tex.Draw (T_TITLE_SMALL, CENTER, AutoYPosN (5), 1.0);
	Tex.Draw (BOTTOM_LEFT, 0, hh-256, 1);
	Tex.Draw (BOTTOM_RIGHT, ww-256, hh-256, 1);
	Tex.Draw (TOP_LEFT, 0, 0, 1);
	Tex.Draw (TOP_RIGHT, ww-256, 0, 1);

//	DrawFrameX (area.left, area.top, area.right-area.left, area.bottom - area.top, 
//			0, colMBackgr, colBlack, 0.2);

	// course selection
	if (curr_focus == 0) col = colDYell; else col = colWhite;
	DrawFrameX (area.left, frametop, framewidth, frameheight, 3, colMBackgr, col, 1.0);
	FT.AutoSizeN (4);
	FT.SetColor (colDYell);
	FT.DrawString (area.left+20, frametop, CourseList[curr_course].name);

	Tex.DrawDirectFrame (CourseList[curr_course].preview, 
		area.left + 3, prevtop, prevwidth, prevheight, 3, colWhite);


	DrawFrameX (area.right-boxwidth, prevtop-3, boxwidth, prevheight+6, 3, colBackgr, colWhite, 1.0);
	FT.AutoSizeN (2);
	FT.SetColor (colWhite);
	int dist = FT.AutoDistanceN (0);
	for (int i=0; i<CourseList[curr_course].num_lines; i++) {
		FT.DrawString (boxleft+8, prevtop+i*dist, CourseList[curr_course].desc[i]);
	}
	
	FT.DrawString (CENTER, prevtop + prevheight + 10, string (TR2 ("Author:  ", "Autore:  ")) + CourseList[curr_course].author); 

	PrintArrow (0, (curr_course > 0));	
	PrintArrow (1, (curr_course < lastCourse));

	PrintIconButton (0, curr_focus, curr_light);
	PrintIconButton (1, curr_focus, curr_snow);
	PrintIconButton (2, curr_focus, curr_wind);
	PrintIconButton (3, curr_focus, curr_mirror);
	PrintIconButton (4, curr_focus, curr_random);

	PrintTextButton (0, curr_focus);
	PrintTextButton (1, curr_focus);

	FT.AutoSizeN (4);
	string forcetrees = "Load trees.png";
	string sizevar = "Size: ";
	sizevar += Int_StrN (g_game.treesize);
	sizevar += " Variation: ";
	sizevar += Int_StrN (g_game.treevar);
	if (g_game.force_treemap) {
		FT.SetColor (colYellow);
		FT.DrawString (CENTER, AutoYPosN (85), forcetrees);
 		FT.DrawString (CENTER, AutoYPosN (90), sizevar);
	}

	if (param.ice_cursor) DrawCursor ();
	Winsys.SwapBuffers();
} 

#endif

void RaceSelectTerm () {}

void RaceSelectRegister () {
	Winsys.SetModeFuncs (RACE_SELECT, RaceSelectInit, RaceSelectLoop, RaceSelectTerm,
 		RaceSelectKeys, RaceSelectMouseFunc, RaceSelectMotionFunc, NULL, NULL, NULL);
}
