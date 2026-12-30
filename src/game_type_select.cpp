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

#include "game_type_select.h"
#include "audio.h"
#include "ogl.h"
#include "textures.h"
#include "gui.h"
#include "particles.h"
#include "font.h"
#include "translation.h"
#ifdef __vita__
#include "vita_ui.h"

/* avviso in basso a destra: cerchio (o un tocco) riporta a giocatore e personaggio */
static const VitaRect BACK_HINT = {686, 480, 260, 52};
#endif

static int scope = 0;
/* voci nell'ordine in cui compaiono sullo schermo */
static const int ORDER[8] = {0, 1, 2, 3, 7, 4, 5, 6};

static void MoveScope (int dir, bool wrap) {
	int pos = 0;
	for (int i = 0; i < 8; i++) if (ORDER[i] == scope) pos = i;
	pos += dir;
	if (pos < 0) pos = 0;
	if (pos > 7) pos = wrap ? 0 : 7;
	scope = ORDER[pos];
}
static TVector2 cursor_pos = {0, 0};

void EnterPractice () {
	g_game.game_type = PRACTICING;	
	Winsys.SetMode (RACE_SELECT);
}

void QuitGameType (int sc) {
	switch (sc) {
		case 0: Winsys.SetMode (EVENT_SELECT); break;
		case 1: EnterPractice (); break;
		case 2: Winsys.SetMode (GAME_CONFIG); break;
		case 5: Winsys.SetMode (CREDITS); break;
		case 4: Winsys.SetMode (HELP); break;
		case 3: Winsys.SetMode (SCORE); break;
		case 6: Winsys.Quit (); break;
		case 7: Winsys.SetMode (ACHIEVEMENTS); break;
	};
}

static void GameSelectMouseFunc (int button, int state, int x, int y) {
	int focus, dr;
	if (state == 1) {
#ifdef __vita__
		if (BACK_HINT.Has (x, y)) {
			Winsys.SetMode (REGIST);
			return;
		}
#endif
		GetFocus (x, y, &focus, &dr);
		QuitGameType (focus);
	}
}

void GameSelectKeys (unsigned int key, bool special, bool release, int x, int y) {
	if (release) return;

	switch (key) {
		case SDLK_u: param.ui_snow = !param.ui_snow; break;
		case SDLK_ESCAPE:
#ifdef __vita__
			Winsys.SetMode (REGIST);
#else
			Winsys.Quit ();
#endif
			break;
		case SDLK_DOWN: MoveScope (1, false); break;
		case SDLK_UP: MoveScope (-1, false); break;
		case SDLK_RETURN: QuitGameType (scope); break;
		case SDLK_TAB: MoveScope (1, true); break;
		case SDLK_w: Music.FreeMusics (); break;
	}
}

void GameSelectMotionFunc (int x, int y) {
    TVector2 old_pos;
 	int sc, dir;
    
	if (Winsys.ModePending()) return;
	GetFocus (x, y, &sc, &dir);
	if (sc >= 0) scope = sc;
	y = param.y_resolution - y;
    old_pos = cursor_pos;
    cursor_pos = MakeVector2 (x, y);

    if  (old_pos.x != x || old_pos.y != y) {
		if (param.ui_snow) push_ui_snow (cursor_pos);
    }
}

// ====================================================================

static void GameSelectInit (void) {
	Winsys.ShowCursor (!param.ice_cursor);    
	init_ui_snow (); 
	scope = 0;
	
	ResetWidgets ();
#ifdef __vita__
	/* voci grandi che riempiono lo schermo 960x544 */
	int top = 184;
	int siz = 40;
	int dist = 44;
#else
	int top = AutoYPosN (40);
	int siz = FT.AutoSizeN (6);
	int dist = FT.AutoDistanceN (2);
#endif
	AddTextButton (Trans.Text(1), CENTER, top, 0, siz);
	AddTextButton (Trans.Text(2), CENTER, top + dist, 1, siz);
	AddTextButton (Trans.Text(3), CENTER, top + dist * 2, 2, siz);
	AddTextButton (Trans.Text(4), CENTER, top + dist * 6, 5, siz);
	AddTextButton (Trans.Text(43), CENTER, top + dist * 5, 4, siz);
	AddTextButton (TR2 ("Highscore list", "Classifica"), CENTER, top + dist * 3, 3, siz);
	AddTextButton (Trans.Text(5), CENTER, top + dist * 7, 6, siz);
	AddTextButton (TR2 ("Achievements", "Obiettivi"), CENTER, top + dist * 4, 7, siz);

	Music.Play (param.menu_music, -1);
	g_game.loopdelay = 10;
}

static void GameSelectLoop (double time_step) {
	int ww = param.x_resolution;
	int hh = param.y_resolution;

	check_gl_error();
	Music.Update ();    
    set_gl_options (GUI);
    ClearRenderContext ();
    SetupGuiDisplay ();
    
	if (param.ui_snow) {
		update_ui_snow (time_step);
		draw_ui_snow();
    }

#ifdef __vita__
	Tex.Draw (T_TITLE, CENTER, -12, 0.86f);
#else
	Tex.Draw (T_TITLE, CENTER, AutoYPosN (5), param.scale);
#endif
	Tex.Draw (BOTTOM_LEFT, 0, hh-256, 1);
	Tex.Draw (BOTTOM_RIGHT, ww-256, hh-256, 1);
	Tex.Draw (TOP_LEFT, 0, 0, 1);
	Tex.Draw (TOP_RIGHT, ww-256, 0, 1);

	PrintTextButton (0, scope);
	PrintTextButton (1, scope);
	PrintTextButton (2, scope);
	PrintTextButton (3, scope);
	PrintTextButton (4, scope);
	PrintTextButton (5, scope);
	PrintTextButton (6, scope);
	PrintTextButton (7, scope);
#ifdef __vita__
	DrawFrameX (BACK_HINT.x, BACK_HINT.y, BACK_HINT.w, BACK_HINT.h, 2,
		colDDBackgr, colWhite, 0.85);
	VuiCentered (BACK_HINT.x + BACK_HINT.w / 2, BACK_HINT.y + 4, 19, colWhite,
		TR2 ("Circle: back to player", "Cerchio: torna alla scelta di"), BACK_HINT.w - 16);
	VuiCentered (BACK_HINT.x + BACK_HINT.w / 2, BACK_HINT.y + 26, 19, colWhite,
		TR2 ("and character select", "giocatore e personaggio"), BACK_HINT.w - 16);
#endif

	if (param.ice_cursor) DrawCursor ();
	Reshape (ww, hh);
	Winsys.SwapBuffers ();
}

static void GameSelectTerm (void) {
}

void game_type_select_register () {
	Winsys.SetModeFuncs (GAME_TYPE_SELECT, GameSelectInit, GameSelectLoop, GameSelectTerm,
 		GameSelectKeys, GameSelectMouseFunc, GameSelectMotionFunc, NULL, NULL, NULL);
}

