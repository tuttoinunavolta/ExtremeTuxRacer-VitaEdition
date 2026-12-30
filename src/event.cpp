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

#include "event.h"
#include "achievements.h"
#include "ogl.h"
#include "audio.h"
#include "particles.h"
#include "textures.h"
#include "gui.h"
#include "course.h"
#include "env.h"
#include "spx.h"
#include "font.h"
#include "game_ctrl.h"
#include "translation.h"
#include "vita_ui.h"

// ready: 0 - racing  1 - ready with success  2 - ready with failure
static int ready = 0; 						// indicates if last race is done
static int curr_focus = 0;
static TCup2 *ecup = 0;						
static TRace2 *eraces[MAX_RACES_PER_CUP];	
static int ecourseidx[MAX_RACES_PER_CUP];	
static int curr_race = 0;
static int curr_bonus = 0;
static TVector2 cursor_pos = {0, 0};

void StartRace () {
	if (ready > 0) {
		Winsys.SetMode (EVENT_SELECT);
		return;
	}
	g_game.mirror_id = 0;
	g_game.course_id = eraces[curr_race]->course;
	g_game.theme_id = eraces[curr_race]->music_theme;
	g_game.light_id = eraces[curr_race]->light;
	g_game.snow_id = eraces[curr_race]->snow;
	g_game.wind_id = eraces[curr_race]->wind;
	g_game.herring_req = eraces[curr_race]->herrings;
	g_game.time_req = eraces[curr_race]->time;
	g_game.numraces = ecup->num_races;
	g_game.game_type = CUPRACING;
	Winsys.SetMode (LOADING); 
}

void InitCupRacing () {
	ecup = &Events.CupList[g_game.cup_id];
	for (int i=0; i<ecup->num_races; i++) {
		eraces[i] = &Events.RaceList[ecup->races[i]];	// pointer to race struct
		ecourseidx[i] = eraces[i]->course;				// idx of course list
	}
	curr_race = 0;
	curr_bonus = ecup->num_races;
	ready = 0;
	curr_focus = 0;
}

void UpdateCupRacing () {
	int lastrace = ecup->num_races - 1;
	curr_bonus += g_game.race_result;
	if (g_game.race_result >= 0) {
		if (curr_race < lastrace) curr_race++; else ready = 1;
	} else {
		if (curr_bonus <= 0) ready = 2;
	}
	if (ready == 1) {
		Players.AddPassedCup (ecup->cup);
		Players.SavePlayers ();
		AchCupWon (ecup->cup);
	}
}

int resultlevel (int num, int numraces) {
	if (num < 1) return 0;
	int q = (int)((num - 0.01) / numraces);
	return q + 1;
} 

#ifdef __vita__
/* Schermata ridisegnata come la scelta di pista ed evento: gare della coppa a
   sinistra, dettagli di quella evidenziata a destra, pulsanti grandi.
   Focus: 0 elenco, 1 indietro, 2 via (a coppa finita: ok). */
enum { C_LIST, C_BACK, C_GO };

static const VitaRect list_box = {30, 190, 460, 214};
static const VitaRect info_box = {510, 190, 430, 280};
static const VitaRect back_btn = {30, 414, 190, 62};
static const VitaRect go_btn = {240, 414, 250, 62};
static const VitaRect ok_btn = {355, 344, 250, 56};
static const int RACE_STEP = 34;

static int view_race = 0;	// gara di cui si vedono i dettagli
static int pressed = -1;

/* avviso prima di lasciare una coppa non finita */
static bool ask_quit = false;
static int quit_focus = 0;		// 0 resta, 1 esci
static const VitaRect quit_box = {130, 150, 700, 250};
static const VitaRect stay_btn = {180, 306, 280, 66};
static const VitaRect leave_btn = {500, 306, 280, 66};

static void AskQuit () {
	ask_quit = true;
	quit_focus = 0;
	pressed = -1;
}

static void AnswerQuit (bool leave) {
	ask_quit = false;
	if (leave) Winsys.SetMode (EVENT_SELECT);
}

static void ViewRace (int i) {
	view_race = MAX (0, MIN (ecup->num_races - 1, i));
}

void EventKeys (unsigned int key, bool special, bool release, int x, int y) {
	if (release) return;
	if (ready > 0) {
		if (key == SDLK_RETURN || key == SDLK_ESCAPE) Winsys.SetMode (EVENT_SELECT);
		return;
	}
	if (ask_quit) {
		if (key == SDLK_LEFT) quit_focus = 0;
		else if (key == SDLK_RIGHT) quit_focus = 1;
		else if (key == SDLK_RETURN) AnswerQuit (quit_focus == 1);
		else if (key == SDLK_ESCAPE) AnswerQuit (false);
		return;
	}
	switch (key) {
		case SDLK_ESCAPE: AskQuit (); break;
		case SDLK_RETURN:
			if (curr_focus == C_BACK) AskQuit ();
			else StartRace ();
			break;
		case SDLK_UP:
			if (curr_focus != C_LIST) curr_focus = C_LIST;
			else ViewRace (view_race - 1);
			break;
		case SDLK_DOWN:
			if (curr_focus != C_LIST) break;
			if (view_race < ecup->num_races - 1) ViewRace (view_race + 1);
			else curr_focus = C_GO;
			break;
		case SDLK_LEFT:
		case SDLK_RIGHT:
			if (curr_focus == C_LIST) ViewRace (view_race + (key == SDLK_LEFT ? -1 : 1));
			else curr_focus = key == SDLK_LEFT ? C_BACK : C_GO;
			break;
	}
}

void EventMouseFunc (int button, int state, int x, int y) {
	if (ask_quit) {
		if (state == 1)
			pressed = stay_btn.Has (x, y) ? 0 : leave_btn.Has (x, y) ? 1 : -1;
		else if (pressed >= 0) {
			AnswerQuit (pressed == 1);
			pressed = -1;
		}
		return;
	}
	if (state != 1) {	/* i pulsanti agiscono al rilascio */
		if (pressed == C_GO && ready < 1) StartRace ();
		else if (pressed >= 0 && ready < 1) AskQuit ();
		else if (pressed >= 0) Winsys.SetMode (EVENT_SELECT);
		pressed = -1;
		return;
	}
	pressed = -1;
	if (ready > 0) {
		if (ok_btn.Has (x, y)) pressed = C_GO;
		return;
	}
	if (go_btn.Has (x, y)) pressed = curr_focus = C_GO;
	if (back_btn.Has (x, y)) pressed = curr_focus = C_BACK;
	if (list_box.Has (x, y)) {
		curr_focus = C_LIST;
		int i = (y - list_box.y - 5) / RACE_STEP;
		if (i >= 0 && i < ecup->num_races) view_race = i;
	}
}

void EventMotionFunc (int x, int y) {}

static void InitVitaCup () {
	view_race = curr_race;
	pressed = -1;
	ask_quit = false;
	curr_focus = C_GO;
}

static void DrawQuitPopup () {
	DrawFrameX (0, 0, param.x_resolution, param.y_resolution, 0,
		colBlack, colBlack, 0.4);
	DrawFrameX (quit_box.x, quit_box.y, quit_box.w, quit_box.h, 4,
		colDDBackgr, colDYell, 1.0);
	VuiCentered (480, quit_box.y + 24, 40, colDYell,
		TR2 ("Leave the cup?", "Lasciare la coppa?"), 660);
	VuiCentered (480, quit_box.y + 90, 28, colWhite,
		TR2 ("If you leave now, you lose", "Se esci adesso, perdi"), 660);
	VuiCentered (480, quit_box.y + 122, 28, colWhite,
		TR2 ("your progress in this cup.", "i progressi di questa coppa."), 660);
	VuiButton (stay_btn, quit_focus == 0, true, TR2 ("Stay", "Resta"));
	VuiButton (leave_btn, quit_focus == 1, true, TR2 ("Leave", "Esci"));
}

static void DrawRaceList () {
	DrawFrameX (list_box.x, list_box.y, list_box.w, list_box.h,
		curr_focus == C_LIST ? 5 : 2, colDDBackgr,
		curr_focus == C_LIST ? colDYell : colWhite, 0.9);
	for (int i = 0; i < ecup->num_races; i++) {
		int y = list_box.y + 5 + i * RACE_STEP;
		if (i == view_race)
			DrawFrameX (list_box.x + 8, y, list_box.w - 16, RACE_STEP, 2,
				colMBackgr, colWhite, 1.0);
		string name = Int_StrN (i + 1) + ". " + Course.CourseList[ecourseidx[i]].name;
		float size = 26;
		FT.SetSize (size);
		float len = FT.GetTextWidth (name);
		if (len > list_box.w - 90) size *= (list_box.w - 90) / len;
		VuiText (list_box.x + 20, y + 4, size, i == curr_race ? colDYell : colWhite, name);
		glColor4f (1, 1, 1, 1);
		Tex.Draw (CHECKBOX, list_box.x + list_box.w - 46, y + 3, 28, 28);
		if (curr_race > i)
			Tex.Draw (CHECKMARK, list_box.x + list_box.w - 44, y + 5, 24, 24);
	}
}

static void DrawRaceInfo () {
	static const char *light_en[] = {"Sunny", "Cloudy", "Evening", "Night"};
	static const char *light_it[] = {"Sole", "Nuvole", "Sera", "Notte"};
	static const char *snow_en[] = {"None", "Light", "Medium", "Heavy"};
	static const char *snow_it[] = {"Nessuna", "Leggera", "Media", "Fitta"};
	static const char *wind_en[] = {"None", "Light", "Medium", "Strong"};
	static const char *wind_it[] = {"Nessuno", "Debole", "Medio", "Forte"};
	const TRace2 &race = *eraces[view_race];
	const TCourse &course = Course.CourseList[race.course];

	DrawFrameX (info_box.x, info_box.y, info_box.w, info_box.h, 2,
		colDDBackgr, colWhite, 0.9);
	VuiCentered (725, info_box.y + 6, 30, colDYell, course.name, 400);
	glColor4f (1, 1, 1, 1);
	Tex.DrawDirectFrame (course.preview, 526, info_box.y + 48, 168, 126, 3, colWhite);

	const char *label[] = {TR2 ("Light", "Luce"), TR2 ("Snow", "Neve"), TR2 ("Wind", "Vento")};
	const char *value[] = {
		TR2 (light_en[MAX (0, MIN (3, race.light))],
			light_it[MAX (0, MIN (3, race.light))]),
		TR2 (snow_en[MAX (0, MIN (3, race.snow))],
			snow_it[MAX (0, MIN (3, race.snow))]),
		TR2 (wind_en[MAX (0, MIN (3, race.wind))],
			wind_it[MAX (0, MIN (3, race.wind))])};
	for (int i = 0; i < 3; i++) {
		VuiText (712, info_box.y + 58 + i * 40, 24, colWhite, label[i], 100);
		VuiCentered (868, info_box.y + 58 + i * 40, 24, colDYell, value[i], 110);
	}

	const int col_x[] = {724, 809, 894};
	const int herrings[] = {race.herrings.i, race.herrings.j, race.herrings.k};
	const double times[] = {race.time.x, race.time.y, race.time.z};
	int y = info_box.y + 184;
	VuiText (526, y, 24, colWhite, TR2 ("You get", "Ottieni"), 152);
	VuiText (526, y + 30, 24, colWhite, TR2 ("Herring", "Aringhe"), 152);
	VuiText (526, y + 60, 24, colWhite, TR2 ("Time (s)", "Tempo (s)"), 152);
	for (int i = 0; i < 3; i++) {
		VuiCentered (col_x[i], y, 24, colWhite, i == 0 ? TR2 ("Pass", "Superata") :
			i == 1 ? TR2 ("+1 life", "+1 vita") : TR2 ("+2 lives", "+2 vite"), 82);
		VuiCentered (col_x[i], y + 30, 24, colDYell, Int_StrN (herrings[i]));
		VuiCentered (col_x[i], y + 60, 24, colDYell, Float_StrN (times[i], 0));
	}
}

void EventLoop (double timestep) {
	check_gl_error ();
	set_gl_options (GUI);
	Music.Update ();
	ClearRenderContext ();
	SetupGuiDisplay ();
	VuiBackground (timestep);
	glColor4f (1, 1, 1, 1);
	Tex.Draw (T_TITLE_SMALL, CENTER, -4, 1.0);

	VuiCentered (480, 100, 36, colWhite, ecup->name, 800);
	if (ready == 0) {
		DrawBonusExt (142, ecup->num_races, curr_bonus);
		DrawRaceList ();
		DrawRaceInfo ();
		VuiButton (back_btn, curr_focus == C_BACK, true, Trans.Text (8));
		VuiButton (go_btn, curr_focus == C_GO, true, Trans.Text (13));
		VuiControlsHint ();
		if (ask_quit) DrawQuitPopup ();
	} else {
		VitaRect box = {80, 204, 800, 130};
		DrawFrameX (box.x, box.y, box.w, box.h, 2, colDDBackgr, colWhite, 0.9);
		VuiCentered (480, box.y + 18, 42, ready == 1 ? colDYell : colLRed,
			Trans.Text (ready == 1 ? 16 : 18), 760);
		VuiCentered (480, box.y + 80, 32, colWhite, ready == 1 ?
			string (TR2 ("Your rating:", "Il tuo voto:")) + "  " +
				Int_StrN (resultlevel (curr_bonus, ecup->num_races)) + " / 3" :
			Trans.Text (19), 760);
		DrawBonusExt (142, ecup->num_races, curr_bonus);
		if (ready == 1) AchDrawBanner (MIN (416, 540 - AchBannerHeight ()));
		VuiButton (ok_btn, true, true, Trans.Text (15));
	}
	Winsys.SwapBuffers ();
}
#else
void EventKeys (unsigned int key, bool special, bool release, int x, int y) {
	if (release) return;
	switch (key) {
	case SDLK_RETURN: 
		if (curr_focus < 1 && ready < 1) StartRace (); 
		else Winsys.SetMode (EVENT_SELECT);
		break;
	case SDLK_ESCAPE:
		Winsys.SetMode (EVENT_SELECT);
		break;
	case SDLK_TAB:
		if (ready > 0) {
			curr_focus = 2;
		} else {
			if (curr_focus < 1) curr_focus = 1; else curr_focus = 0;
		}
		break;
	case SDLK_LEFT: if (curr_focus < 1) curr_focus = 1; break; 
	case SDLK_RIGHT: if (curr_focus == 1) curr_focus = 0; break; 
	case SDLK_u: param.ui_snow = !param.ui_snow; break;
	}
}

void EventMouseFunc (int button, int state, int x, int y ) {
	int foc, dr;
	if (state != 1) return;

	GetFocus (x, y, &foc, &dr);
	if (ready < 1) {
		if (foc >= 0) {
			if (foc == 0) StartRace ();
			else Winsys.SetMode (EVENT_SELECT);
		}
	} else Winsys.SetMode (EVENT_SELECT);
}

void EventMotionFunc (int x, int y ){
	TVector2 old_pos;
 	int dir, foc;
	if (Winsys.ModePending ()) return;
	GetFocus (x, y, &foc, &dir); // necessary for drawing the cursor
	if (foc >= 0) curr_focus = foc;
	y = param.y_resolution - y;
    old_pos = cursor_pos;
    cursor_pos = MakeVector2 (x, y);

    if  (old_pos.x != x || old_pos.y != y) {
		if (param.ui_snow) push_ui_snow (cursor_pos);
    }
}

#endif

// --------------------------------------------------------------------

static TArea area;
static int messtop, messtop2;
static int bonustop, framewidth, frametop, framebottom;
static int dist, texsize;

void EventInit () {
	Winsys.ShowCursor (!param.ice_cursor);    

	if (g_game.prev_mode == GAME_OVER) UpdateCupRacing ();
		else InitCupRacing ();

#ifdef __vita__
	InitVitaCup ();
	Music.Play (param.menu_music, -1);
	g_game.loopdelay = 20;
}
#else
	framewidth = 500;
	frametop = AutoYPosN (45);
	area = AutoAreaN (30, 80, framewidth);
	messtop = AutoYPosN (50);
	messtop2 = AutoYPosN (60);
	bonustop = AutoYPosN (35);
	texsize = 32 * param.scale;
	if (texsize < 32) texsize = 32;
	dist = texsize + 2 * 4;
	framebottom = frametop + ecup->num_races * dist + 10;

	ResetWidgets ();
	int siz = FT.AutoSizeN (5);
	AddTextButton (Trans.Text(8), area.left + 100, AutoYPosN (80), 1, siz);
	double len = FT.GetTextWidth (Trans.Text(13));
	AddTextButton (Trans.Text(13), area.right -len - 100, AutoYPosN (80), 0, siz);
	AddTextButton (Trans.Text(15), CENTER, AutoYPosN (80), 2, siz);
	
	Music.Play (param.menu_music, -1);
	if (ready < 1) curr_focus = 0; else curr_focus = 2;
	g_game.loopdelay = 20;
}
#endif

#ifndef __vita__
void EventLoop (double timestep) {
	int ww = param.x_resolution;
	int hh = param.y_resolution;
 	int i;
	TColor col;
	int y;
	string info;

	check_gl_error();
	set_gl_options (GUI );
	Music.Update ();    
    ClearRenderContext ();
	SetupGuiDisplay ();

	if (param.ui_snow) {
		update_ui_snow (timestep);
		draw_ui_snow ();
	}
	Tex.Draw (T_TITLE_SMALL, CENTER, AutoYPosN (5), param.scale);
	Tex.Draw (BOTTOM_LEFT, 0, hh-256, 1);
	Tex.Draw (BOTTOM_RIGHT, ww-256, hh-256, 1);
	Tex.Draw (TOP_LEFT, 0, 0, 1);
	Tex.Draw (TOP_RIGHT, ww-256, 0, 1);

//	DrawFrameX (area.left, area.top, area.right-area.left, area.bottom - area.top, 
//			0, colMBackgr, colBlack, 0.2);

	if (ready == 0) {			// cup not finished
		FT.AutoSizeN (6);
		FT.SetColor (colWhite);
		FT.DrawString (CENTER, AutoYPosN (25), ecup->name);

		DrawBonusExt (bonustop, ecup->num_races, curr_bonus);

		DrawFrameX (area.left, frametop, framewidth, 
			ecup->num_races * dist + 20, 3, colBackgr, colWhite, 1);

		for (i=0; i<ecup->num_races; i++) {
			if (i == curr_race) col = colDYell; else col = colWhite;
			FT.AutoSizeN (3);
				
			y = frametop + 10 + i * dist;
			FT.SetColor (col);
			FT.DrawString (area.left + 29, y, Course.CourseList[ecourseidx[i]].name);
			Tex.Draw (CHECKBOX, area.right -54, y, texsize, texsize);
			if (curr_race > i) Tex.Draw (CHECKMARK, area.right-50, y + 4, 0.8);
		}			

		FT.AutoSizeN (3);
		int ddd = FT.AutoDistanceN (1);
		FT.SetColor (colDBlue);
		info = Trans.Text(11);
		info += "   " + Int_StrN (eraces[curr_race]->herrings.i);
		info += "   " + Int_StrN (eraces[curr_race]->herrings.j);
		info += "   " + Int_StrN (eraces[curr_race]->herrings.k);
		FT.DrawString (CENTER, framebottom+15, info);

		info = Trans.Text(12);
		info += "   " + Float_StrN (eraces[curr_race]->time.x, 0);
		info += "   " + Float_StrN (eraces[curr_race]->time.y, 0);
		info += "   " + Float_StrN (eraces[curr_race]->time.z, 0);
		info += "  " + Trans.Text(14);
		FT.DrawString (CENTER, framebottom+15+ddd, info);

	} else if (ready == 1) {		// cup successfully finished
		FT.AutoSizeN (5);
		FT.SetColor (colWhite);
		FT.DrawString (CENTER, messtop, Trans.Text(16));
		DrawBonusExt (bonustop, ecup->num_races, curr_bonus);
		int res = resultlevel(curr_bonus, ecup->num_races);
		FT.DrawString (CENTER, messtop2, Trans.Text(17) + "  "+Int_StrN (res));
	} else if (ready == 2) {		// cup finished but failed
		FT.AutoSizeN (5);
		FT.SetColor (colLRed);
		FT.DrawString (CENTER, messtop, Trans.Text(18));
		DrawBonusExt (bonustop, ecup->num_races, curr_bonus);
		FT.DrawString (CENTER, messtop2, Trans.Text(19));
	}
	if (ready < 1) {
		PrintTextButton (0, curr_focus);
		PrintTextButton (1, curr_focus);
	} else PrintTextButton (2, curr_focus);

	if (param.ice_cursor) DrawCursor ();
	Winsys.SwapBuffers();
}

#endif

void EventTerm () {
}

void event_register() {
	Winsys.SetModeFuncs (EVENT, EventInit, EventLoop, EventTerm,
 		EventKeys, EventMouseFunc, EventMotionFunc, NULL, NULL, NULL);
}

