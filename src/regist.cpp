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

#include "regist.h"
#include "ogl.h"
#include "textures.h"
#include "audio.h"
#include "gui.h"
#include "course.h"
#include "tux.h"
#include "env.h"
#include "particles.h"
#include "credits.h"
#include "font.h"
#include "game_ctrl.h"
#include "translation.h"
#include "achievements.h"

static TVector2 cursor_pos = {0, 0};
static int curr_focus = 0;
static TCharacter *CharList;
static int curr_character = 0;
static int last_character;
//static int xleft, ytop;
static int curr_player = 0;
static int last_player;
static int old_last;

static bool CharLocked () {
	return AchCharLocked (CharList[curr_character].dir);
}

void QuitRegistration () {
	if (CharLocked ()) return;
	Players.ResetControls ();
	Players.AllocControl (curr_player);
	g_game.player_id = curr_player;

	g_game.char_id = curr_character;
	if (param.character != CharList[curr_character].dir) {
		param.character = CharList[curr_character].dir;
		SaveConfigFile ();
	}
	Winsys.SetMode (GAME_TYPE_SELECT);
}

void ChangeRegistSelection (int focus, int dir) {
	if (dir == 0) {
		switch (focus) {
			case 0:	if (curr_player > 0) curr_player--; break;
			case 1:	if (curr_character > 0) curr_character--; break;
		}
	} else {
		switch (focus) {
			case 0:	if (curr_player < last_player) curr_player++; break;
			case 1:	if (curr_character < last_character) curr_character++; break;
		}
	}
}
				  
#ifdef __vita__
/* Schermata ridisegnata per i 960x544 della Vita: due riquadri affiancati
   (giocatore, personaggio) e il pulsante OK al centro. */
static const int CARD_Y = 140, CARD_W = 384, CARD_H = 304;
static const int CARD_X[2] = {76, 500};
static const int OK_X = 370, OK_Y = 458, OK_W = 220, OK_H = 68;
static const int NAME_Y = 190, NAME_H = 56, AVATAR_Y = 262, AVATAR = 168;
static const int ARROW_W = 56, ARROW_H = 30;

static int ArrowX (int card) { return CARD_X[card] + CARD_W - ARROW_W - 12; }

static bool InBox (int x, int y, int bx, int by, int bw, int bh) {
	return x >= bx && x < bx + bw && y >= by && y < by + bh;
}

static void DrawCentered (float cx, float y, float size, TColor col, const string &s) {
	FT.SetSize (size);
	FT.SetColor (col);
	FT.DrawString (cx - FT.GetTextWidth (s) / 2, y, s);
}

static void DrawTriangle (int x, int y, bool up, bool active, TColor col) {
	float top = param.y_resolution - y;
	float bott = top - ARROW_H + 4;
	const GLfloat vtx[] = {
		(GLfloat)(x + 8), up ? bott : top,
		(GLfloat)(x + ARROW_W - 8), up ? bott : top,
		(GLfloat)(x + ARROW_W / 2), up ? top : bott
	};
	glDisable (GL_TEXTURE_2D);
	glEnableClientState (GL_VERTEX_ARRAY);
	glColor4f (col.r, col.g, col.b, active ? 1.0 : 0.25);
	glVertexPointer (2, GL_FLOAT, 0, vtx);
	glDrawArrays (GL_TRIANGLES, 0, 3);
	glDisableClientState (GL_VERTEX_ARRAY);
	glEnable (GL_TEXTURE_2D);
}

static void DrawCard (int card, const char *label, const string &name, GLuint tex,
		bool can_prev, bool can_next) {
	TColor col = curr_focus == card ? colDYell : colWhite;
	int x = CARD_X[card];
	DrawFrameX (x, CARD_Y, CARD_W, CARD_H, curr_focus == card ? 5 : 2,
		colDBackgr, col, 0.7);
	DrawCentered (x + CARD_W / 2, CARD_Y + 8, 30, col, label);
	int boxw = CARD_W - ARROW_W - 36;
	DrawFrameX (x + 12, NAME_Y, boxw, NAME_H, 2, colMBackgr, col, 1.0);
	float size = 34;
	FT.SetSize (size);
	float len = FT.GetTextWidth (name);
	if (len > boxw - 16) size = size * (boxw - 16) / len;
	DrawCentered (x + 12 + boxw / 2, NAME_Y + 8 + (34 - size) / 2, size, col, name);
	DrawTriangle (ArrowX (card), NAME_Y - 4, true, can_prev, col);
	DrawTriangle (ArrowX (card), NAME_Y + ARROW_H + 2, false, can_next, col);
	glColor4f (1, 1, 1, 1);
	Tex.DrawDirectFrame (tex, x + (CARD_W - AVATAR) / 2, AVATAR_Y,
		AVATAR, AVATAR, 3, col);
}

static void DrawRegistVita () {
	glColor4f (1, 1, 1, 1);
	Tex.Draw (T_TITLE, CENTER, -10, 0.62);
	DrawCard (0, TR2 ("Select your player name", "Scegli il giocatore"), Players.GetName (curr_player),
		Players.GetAvatarID (curr_player),
		curr_player > 0, curr_player < last_player);
	const TCharacter &ch = CharList[curr_character];
	bool locked = CharLocked ();
	DrawCard (1, TR2 ("Select a character", "Scegli il personaggio"),
		locked ? string (TR2 ("Locked character", "Personaggio bloccato")) :
			AchCharName (ch.dir, ch.name),
		locked ? ch.locked_preview : ch.preview,
		curr_character > 0, curr_character < last_character);
	TColor col = locked ? colLGrey : curr_focus == 2 ? colDYell : colWhite;
	DrawFrameX (OK_X, OK_Y, OK_W, OK_H, curr_focus == 2 ? 5 : 2,
		curr_focus == 2 ? colMBackgr : colDBackgr, col, 0.9);
	DrawCentered (OK_X + OK_W / 2, OK_Y + 6, 48, col, "OK");
}

static void TouchRegistVita (int x, int y) {
	if (InBox (x, y, OK_X, OK_Y, OK_W, OK_H)) { QuitRegistration (); return; }
	for (int card = 0; card < 2; card++) {
		if (!InBox (x, y, CARD_X[card], CARD_Y, CARD_W, CARD_H)) continue;
		curr_focus = card;
		if (InBox (x, y, ArrowX (card) - 6, NAME_Y - 14, ARROW_W + 18, ARROW_H + 16))
			ChangeRegistSelection (card, 0);
		else if (InBox (x, y, ArrowX (card) - 6, NAME_Y + ARROW_H + 2, ARROW_W + 18, ARROW_H + 16))
			ChangeRegistSelection (card, 1);
		else if (y >= AVATAR_Y) {	/* tocco sull'immagine: scorre in cerchio */
			int &cur = card == 0 ? curr_player : curr_character;
			int last = card == 0 ? last_player : last_character;
			cur = cur < last ? cur + 1 : 0;
		}
	}
}
#endif

void RegistKeys (unsigned int key, bool special, bool release, int x, int y) {
	if (release) return;
	switch (key) {
		case SDLK_ESCAPE:
#ifndef __vita__
			Winsys.Quit ();
#else	/* sulla Vita si esce col tasto PS: cerchio torna al passo prima */
			if (curr_focus > 0) curr_focus--;
#endif
			break;
#ifdef __vita__
		case SDLK_LEFT: curr_focus = 0; break;
		case SDLK_RIGHT: curr_focus = 1; break;
#endif
		case SDLK_RETURN: 
#ifdef __vita__	/* X: giocatore -> personaggio -> OK -> avanti */
			if (curr_focus == 1 && CharLocked ()) break;
			if (curr_focus < 2) { curr_focus++; break; }
#endif

			if (curr_focus == 3) {
				old_last = last_player;
				Winsys.SetMode (NEWPLAYER);
			} else QuitRegistration ();	break;
		case SDLK_TAB: 
			curr_focus++; 
			if (curr_focus > 3) curr_focus = 0; 
#ifdef __vita__
			if (curr_focus == 3) curr_focus = 0;
#endif
			break;
		case SDLK_DOWN: ChangeRegistSelection (curr_focus, 1); break;
		case SDLK_UP: ChangeRegistSelection (curr_focus, 0); break;
	}
}

void RegistMouseFunc (int button, int state, int x, int y) {
#ifdef __vita__
	if (state == 1) TouchRegistVita (x, y);
#else
	int foc, dir;
	if (state == 1) {
		GetFocus (x, y, &foc, &dir);
		switch (foc) {
			case 0: ChangeRegistSelection (foc, dir); break;
			case 1: ChangeRegistSelection (foc, dir); break;
			case 2: QuitRegistration (); break;
			case 3: old_last = last_player; Winsys.SetMode (NEWPLAYER); break;
		}
	}
#endif
}

void RegistMotionFunc (int x, int y ){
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

static int framewidth, frameheight, arrowwidth, sumwidth;
static TArea area;
static double scale, texsize;

void RegistInit (void) {  
	Winsys.ShowCursor (!param.ice_cursor);    
	init_ui_snow (); 
	Music.Play (param.menu_music, -1);

	scale = param.scale;
	framewidth = (int)(scale * 280);
	frameheight = (int)(scale * 50);
	arrowwidth = 50;
	sumwidth = framewidth * 2 + arrowwidth * 2;
	area = AutoAreaN (30, 80, sumwidth);
	texsize = 128 * scale;

	ResetWidgets ();
#ifndef __vita__
	AddArrow (area.left + framewidth + 8, area.top, 0, 0);
	AddArrow (area.left + framewidth + 8, area.top + 18, 1, 0);
	AddArrow (area.left + framewidth * 2 + arrowwidth + 8, area.top, 0, 1);
	AddArrow (area.left + framewidth * 2 + arrowwidth + 8, area.top + 18, 1, 1);
	int siz = FT.AutoSizeN (5);
	AddTextButton ("OK", CENTER, AutoYPosN (62), 2, siz);
	AddTextButton ("Register a new player", CENTER, AutoYPosN (70), 3, siz);
#endif

	curr_focus = 0;
	g_game.loopdelay = 10;
	CharList = Char.CharList;
	last_character = Char.numCharacters - 1;
	/* riparte dal personaggio salvato (tranne tornando da "nuovo giocatore") */
	if (g_game.prev_mode != NEWPLAYER || curr_character > last_character) {
		curr_character = 0;
		for (int i = 0; i <= last_character; i++)
			if (CharList[i].dir == param.character) curr_character = i;
	}
	if (CharLocked ()) curr_character = 0;
	last_player = Players.numPlayers - 1;
	if (g_game.prev_mode == NEWPLAYER && old_last != last_player) {
		curr_player = last_player; 
	} else curr_player = g_game.start_player;
}

void RegistLoop (double timestep ){
	int ww = param.x_resolution;
	int hh = param.y_resolution;
	Music.Update ();    
	check_gl_error();
    ClearRenderContext ();
    set_gl_options (GUI);
    SetupGuiDisplay ();
	TColor col;
		
	update_ui_snow (timestep);
	draw_ui_snow();

	Tex.Draw (BOTTOM_LEFT, 0, hh - 256, 1);
	Tex.Draw (BOTTOM_RIGHT, ww-256, hh-256, 1);
	Tex.Draw (TOP_LEFT, 0, 0, 1);
	Tex.Draw (TOP_RIGHT, ww-256, 0, 1);
#ifdef __vita__
	DrawRegistVita ();
#else
	Tex.Draw (T_TITLE_SMALL, CENTER, AutoYPosN (5), scale);

//	DrawFrameX (area.left, area.top, area.right-area.left, area.bottom - area.top, 
//			0, colMBackgr, col, 0.2);

	FT.AutoSizeN (3);
	FT.SetColor (colWhite);
	int top = AutoYPosN (24);
	FT.DrawString (area.left, top, "Select your player name:");
	FT.DrawString (area.left + framewidth + arrowwidth, top, "Select a character:");

	FT.AutoSizeN (4);
	if (curr_focus == 0) col = colDYell; else col = colWhite;
	DrawFrameX (area.left, area.top, framewidth, frameheight, 3, colMBackgr, col, 1.0);
	FT.SetColor (col);
	FT.DrawString (area.left + 20, area.top, Players.GetName (curr_player));
	Tex.DrawDirectFrame (Players.GetAvatarID (curr_player), 
		area.left + 60, AutoYPosN (40), texsize, texsize, 3, colWhite);

	if (curr_focus == 1) col = colDYell; else col = colWhite;
	DrawFrameX (area.left + framewidth + arrowwidth, area.top, 
		framewidth, frameheight, 3, colMBackgr, col, 1.0);
	FT.SetColor (col);
	FT.DrawString (area.left + framewidth + arrowwidth + 20, 
		area.top, CharList[curr_character].name);
	Tex.DrawDirectFrame (CharList[curr_character].preview, 
		area.right - texsize - 60 - arrowwidth, 
		AutoYPosN (40), texsize, texsize, 3, colWhite);


	FT.SetColor (colWhite);
	PrintArrow (0, (curr_player > 0));	

	PrintArrow (1, (curr_player < last_player));
	PrintArrow (2, (curr_character > 0));	
	PrintArrow (3, (curr_character < last_character));

	PrintTextButton (0, curr_focus);
	PrintTextButton (1, curr_focus);

	if (param.ice_cursor) DrawCursor ();
#endif
    Winsys.SwapBuffers();
} 

void RegistTerm () {
}

void regist_register() {
	Winsys.SetModeFuncs (REGIST,  RegistInit,  RegistLoop,  RegistTerm,
 		 RegistKeys,  RegistMouseFunc,  RegistMotionFunc, NULL, NULL, NULL);
}
