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

#include "event_select.h"
#include "gui.h"
#include "font.h"
#include "particles.h"
#include "audio.h"
#include "ogl.h"
#include "course.h"
#include "textures.h"
#include "game_ctrl.h"
#include "translation.h"
#include "vita_ui.h"

static TEvent2 *EventList;
static int last_event;
static int curr_event = 0;
static int curr_focus = 0;
static TCup2 *CupList;
static int curr_cup = 0;
static int last_cup;
static TVector2 cursor_pos = {0, 0};

void EnterEvent () {
	g_game.game_type = CUPRACING;
	g_game.cup_id = EventList[curr_event].cups[curr_cup];
	g_game.race_id = 0;
	Winsys.SetMode (EVENT);
}

void ChangeEventSelection (int focus, int dir) {
	if (focus != 0) return;
	if (dir == 0 && curr_event > 0) {
		curr_event--;
		curr_cup = 0;
		last_cup = EventList[curr_event].num_cups - 1;
	}
	if (dir != 0 && curr_event < last_event) {
		curr_event++;
		curr_cup = 0;
		last_cup = EventList[curr_event].num_cups - 1;
	}
}

void ChangeCupSelection (int focus, int dir) {
	if (focus != 1) return;
	if (dir == 0 && curr_cup > 0) curr_cup--;
	if (dir != 0 && curr_cup < last_cup) curr_cup++;
}

#ifdef __vita__
/* Schermata ridisegnata: evento e coppa in colonna, sotto le piste della
   coppa. Focus: 0 evento, 1 coppa, 2 continua, 3 indietro. */
enum { E_EVENT, E_CUP, E_GO, E_BACK };

static const VitaRect event_row = {60, 112, 840, 70};
static const VitaRect cup_row = {60, 192, 840, 70};
static const VitaRect races_box = {60, 269, 840, 140};
static const VitaRect back_btn = {30, 414, 190, 62};
static const VitaRect go_btn = {240, 414, 250, 62};

static bool CupOpen () { return Events.IsUnlocked (curr_event, curr_cup); }

static void ChangeRow (int row, int dir) {
	if (row == E_EVENT) ChangeEventSelection (row, dir > 0 ? 1 : 0);
	else ChangeCupSelection (row, dir > 0 ? 1 : 0);
}

void EventSelectKeys (unsigned int key, bool special, bool release, int x, int y) {
	if (release) return;
	switch (key) {
		case SDLK_ESCAPE: Winsys.SetMode (GAME_TYPE_SELECT); break;
		case SDLK_UP:
			if (curr_focus >= E_GO) curr_focus = E_CUP;
			else curr_focus = E_EVENT;
			break;
		case SDLK_DOWN:
			if (curr_focus == E_EVENT) curr_focus = E_CUP;
			else if (curr_focus == E_CUP) curr_focus = CupOpen () ? E_GO : E_BACK;
			break;
		case SDLK_LEFT:
		case SDLK_RIGHT:
			if (curr_focus >= E_GO)
				curr_focus = key == SDLK_RIGHT && CupOpen () ? E_GO : E_BACK;
			else ChangeRow (curr_focus, key == SDLK_LEFT ? -1 : 1);
			break;
		case SDLK_RETURN:
			if (curr_focus == E_EVENT) curr_focus = E_CUP;
			else if (curr_focus == E_CUP) curr_focus = CupOpen () ? E_GO : E_BACK;
			else if (curr_focus == E_BACK) Winsys.SetMode (GAME_TYPE_SELECT);
			else if (CupOpen ()) EnterEvent ();
			break;
	}
}

void EventSelectMouseFunc (int button, int state, int x, int y) {
	static int pressed = -1;
	if (state != 1) {
		if (pressed == E_GO && CupOpen ()) EnterEvent ();
		else if (pressed == E_BACK) Winsys.SetMode (GAME_TYPE_SELECT);
		pressed = -1;
		return;
	}
	pressed = -1;
	for (int row = E_EVENT; row <= E_CUP; row++) {
		const VitaRect &r = row == E_EVENT ? event_row : cup_row;
		if (!r.Has (x, y)) continue;
		curr_focus = row;
		if (x < r.x + 240) ChangeRow (row, -1);
		else if (x >= r.x + r.w - 120) ChangeRow (row, 1);
	}
	if (go_btn.Has (x, y) && CupOpen ()) pressed = curr_focus = E_GO;
	if (back_btn.Has (x, y)) pressed = curr_focus = E_BACK;
}

void EventSelectMotionFunc (int x, int y) {}

void EventSelectInit () {
	init_ui_snow ();
	EventList = Events.EventList;
	curr_event = 0;
	last_event = Events.numEvents - 1;
	CupList = Events.CupList;
	curr_cup = 0;
	last_cup = EventList[curr_event].num_cups - 1;
	curr_focus = E_EVENT;
	Events.MakeUnlockList (Players.GetCurrUnlocked ());
	Music.Play (param.menu_music, -1);
	g_game.loopdelay = 20;
}

static void DrawRow (const VitaRect &r, bool foc, const char *label,
		const string &name, TColor namecol, bool prev, bool next) {
	TColor col = foc ? colDYell : colWhite;
	VuiFrame (r, foc);
	VuiText (r.x + 20, r.y + 20, 28, col, label, 155);
	VuiArrow (r.x + 180, r.y + 11, false, prev, col);
	VuiCentered (r.x + 505, r.y + 15, 38, namecol, name, 510);
	VuiArrow (r.x + r.w - 20 - VUI_ARROW, r.y + 11, true, next, col);
}

void EventSelectLoop (double timestep) {
	check_gl_error ();
	set_gl_options (GUI);
	Music.Update ();
	ClearRenderContext ();
	SetupGuiDisplay ();
	VuiBackground (timestep);
	glColor4f (1, 1, 1, 1);
	Tex.Draw (T_TITLE_SMALL, CENTER, -4, 1.0);

	bool open = CupOpen ();
	DrawRow (event_row, curr_focus == E_EVENT, TR2 ("Event", "Evento"),
		EventList[curr_event].name, curr_focus == E_EVENT ? colDYell : colWhite,
		curr_event > 0, curr_event < last_event);
	DrawRow (cup_row, curr_focus == E_CUP, TR2 ("Cup", "Coppa"),
		Events.GetCupTrivialName (curr_event, curr_cup),
		!open ? colLGrey : curr_focus == E_CUP ? colDYell : colWhite,
		curr_cup > 0, curr_cup < last_cup);

	DrawFrameX (races_box.x, races_box.y, races_box.w, races_box.h, 2,
		colDDBackgr, colWhite, 0.9);
	if (!open) {
		VuiCentered (480, races_box.y + 44, 30, colLGrey, Trans.Text (10), 800);
	} else {
		const TCup2 &cup = CupList[EventList[curr_event].cups[curr_cup]];
		VuiCentered (480, races_box.y + 6, 24, colDYell,
			Int_StrN (cup.num_races) + TR2 (" races, one after another:",
			" gare, una dopo l'altra:"), 800);
		/* una gara per riga, a tutta larghezza: ci stanno anche i titoli lunghi */
		float step = cup.num_races > 3 ? 96.0 / cup.num_races : 32.0;
		float top = races_box.y + 38 + (96 - step * cup.num_races) / 2;
		for (int i = 0; i < cup.num_races; i++) {
			const TRace2 &race = Events.RaceList[cup.races[i]];
			VuiCentered (480, top + i * step, step - 2, colWhite,
				Int_StrN (i + 1) + ". " + Course.CourseList[race.course].name, 800);
		}
	}

	VuiButton (back_btn, curr_focus == E_BACK, true, Trans.Text (8));
	VuiButton (go_btn, curr_focus == E_GO, open, Trans.Text (9));
	VuiControlsHint ();
	Winsys.SwapBuffers ();
}
#else
void EventSelectKeys (unsigned int key, bool special, bool release, int x, int y) {
	if (release) return;
	switch (key) {
		case SDLK_ESCAPE: Winsys.SetMode (GAME_TYPE_SELECT); break;
		case SDLK_TAB: if (curr_focus < 3) curr_focus++; else curr_focus = 0; 
			if (Events.IsUnlocked (curr_event, curr_cup) == false && curr_focus == 2)
			curr_focus = 3;
			break;
		case SDLK_q: Winsys.Quit (); break;
		case SDLK_RETURN:
			if (curr_focus == 3) Winsys.SetMode (GAME_TYPE_SELECT);
			else if (Events.IsUnlocked (curr_event, curr_cup)) EnterEvent(); break;
		case SDLK_DOWN: 
			if (curr_focus == 0) ChangeEventSelection (curr_focus, 1); 
			else ChangeCupSelection (curr_focus, 1); 
			break;
		case SDLK_UP:
			if (curr_focus == 0) ChangeEventSelection (curr_focus, 0); 
			else ChangeCupSelection (curr_focus, 0); break;
		case SDLK_u: param.ui_snow = !param.ui_snow; break;
	}
}

void EventSelectMouseFunc (int button, int state, int x, int y ) {
	int foc, dir;
	if (state == 1) {
		GetFocus (x, y, &foc, &dir);
		switch (foc) {
			case 0: ChangeEventSelection (foc, dir); break;
			case 1: ChangeCupSelection (foc, dir); break;
			case 2: if (Events.IsUnlocked (curr_event, curr_cup)) EnterEvent(); break;
			case 3: Winsys.SetMode (GAME_TYPE_SELECT); break;
		}
	}
}

void EventSelectMotionFunc (int x, int y ){
	TVector2 old_pos;
 	int foc, dir;
	if (Winsys.ModePending ()) return;
	GetFocus (x, y, &foc, &dir);
	if (foc >= 0) curr_focus = foc;
	   
	y = param.y_resolution - y;
    old_pos = cursor_pos;
    cursor_pos = MakeVector2 (x, y);

    if  (old_pos.x != x || old_pos.y != y) {
		if (param.ui_snow) push_ui_snow (cursor_pos);
    }
}

// --------------------------------------------------------------------
static TArea area;
static int framewidth, frameheight, frametop1, frametop2;

void EventSelectInit () {
	Winsys.ShowCursor (!param.ice_cursor);    
	EventList = Events.EventList;
	curr_event = 0;
	last_event = Events.numEvents - 1;
	CupList = Events.CupList;
	curr_cup = 0;
	last_cup = EventList[curr_event].num_cups - 1;
	curr_focus = 1;

	framewidth = 500 * param.scale;
	frameheight = 50 * param.scale;
	area = AutoAreaN (30, 80, framewidth);
	frametop1 = AutoYPosN (35);
	frametop2 = AutoYPosN (50);

	ResetWidgets ();
	AddArrow (area.right+8, frametop1, 0, 0);
	AddArrow (area.right+8, frametop1+18, 1, 0);
	AddArrow (area.right+8, frametop2, 0, 1);
	AddArrow (area.right+8, frametop2+18, 1, 1);

	int siz = FT.AutoSizeN (5);

	double len = FT.GetTextWidth (Trans.Text(9));
	AddTextButton (Trans.Text(9), area.right-len-50, AutoYPosN (70), 2, siz);
	AddTextButton (Trans.Text(8), area.left+50, AutoYPosN (70), 3, siz);

	Events.MakeUnlockList (Players.GetCurrUnlocked());
	Music.Play (param.menu_music, -1);
	g_game.loopdelay = 20;
}

void EventSelectLoop (double timestep) {
	int ww = param.x_resolution;
	int hh = param.y_resolution;
	TColor col;
		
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

	FT.AutoSizeN (3);
	FT.SetColor (colWhite);
	FT.DrawString (area.left, AutoYPosN (30), Trans.Text (6));
	FT.DrawString (area.left,AutoYPosN (45), Trans.Text (7));
	if (Events.IsUnlocked (curr_event, curr_cup) == false) {
		FT.SetColor (colLGrey);
 		FT.DrawString (CENTER, AutoYPosN (58), Trans.Text (10));
	}

	FT.AutoSizeN (4);

	if (curr_focus == 0) col = colDYell; else col = colWhite;
	DrawFrameX (area.left, frametop1, framewidth, frameheight, 3, colMBackgr, col, 1.0);
	FT.SetColor (colDYell);
	FT.DrawString (area.left + 20, frametop1, EventList[curr_event].name);

	if (curr_focus == 1) col = colDYell; else col = colWhite;
	DrawFrameX (area.left, frametop2, framewidth, frameheight, 3, colMBackgr, col, 1.0);
	if (Events.IsUnlocked (curr_event, curr_cup)) FT.SetColor (colDYell); 
		else FT.SetColor (colLGrey);
	FT.DrawString (area.left + 20, frametop2, Events.GetCupTrivialName (curr_event, curr_cup));

	PrintArrow (0, (curr_event > 0));	
	PrintArrow (1, (curr_event < last_event));
	PrintArrow (2, (curr_cup > 0));	
	PrintArrow (3, (curr_cup < last_cup));

	if (Events.IsUnlocked (curr_event, curr_cup)) PrintTextButton (0, curr_focus);
	PrintTextButton (1, curr_focus);

	if (param.ice_cursor) DrawCursor ();
	Winsys.SwapBuffers();
}

#endif

void EventSelectTerm () {
}

void event_select_register() {
	Winsys.SetModeFuncs (EVENT_SELECT, EventSelectInit, EventSelectLoop, EventSelectTerm,
 		EventSelectKeys, EventSelectMouseFunc, EventSelectMotionFunc, NULL, NULL, NULL);
}

