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

#include "paused.h"
#include "audio.h"
#include "ogl.h"
#include "view.h"
#include "course_render.h"
#include "tux.h"
#include "env.h"
#include "hud.h"
#include "track_marks.h"
#include "particles.h"
#include "textures.h"
#include "game_ctrl.h"
#include "gui.h"
#include "font.h"
#include "winsys.h"
#include "translation.h"

static bool sky = true;
static bool fog = true;
static bool terr = true;

// ------------------------- menu di pausa ----------------------------

static const int NUM_ITEMS = 3;
static int selected = 0;
static int touched = -1;
static bool help_open = false;

static const int BOX_W = 500, BOX_H = 390;
static const int BTN_W = 420, BTN_H = 72, BTN_STEP = 88;

static int BoxY () { return (param.y_resolution - BOX_H) / 2; }
static int BtnX () { return (param.x_resolution - BTN_W) / 2; }
static int BtnY (int i) { return BoxY () + 100 + i * BTN_STEP; }

static void ActivateItem (int item) {
	switch (item) {
		case 0: Winsys.SetMode (RACING); break;
		case 1: help_open = true; break;
		case 2:
			g_game.raceaborted = true;
			g_game.race_result = -1;
			Winsys.SetMode (GAME_OVER);
			break;
	}
}

void PausedKeys (unsigned int key, bool special, bool release, int x, int y) {
    if (release) return;
	if (help_open) {
		if (key == SDLK_RETURN || key == SDLK_ESCAPE || key == SDLK_p)
			help_open = false;
		return;
	}
	switch (key) {
		case SDLK_UP: selected = (selected + NUM_ITEMS - 1) % NUM_ITEMS; break;
		case SDLK_DOWN: selected = (selected + 1) % NUM_ITEMS; break;
		case SDLK_RETURN: ActivateItem (selected); break;
		case SDLK_ESCAPE:
		case SDLK_p: Winsys.SetMode (RACING); break;
		case SDLK_s: ScreenshotN (); break;
	}
}

/* Si agisce al rilascio del dito, cosi' il tocco non arriva anche
   alla schermata successiva. */
static void PausedMouseFunc (int button, int state, int x, int y){
	if (state == 1) {
		touched = -1;
		if (help_open) touched = NUM_ITEMS;
		else for (int i = 0; i < NUM_ITEMS; i++) {
			if (x >= BtnX () && x < BtnX () + BTN_W && y >= BtnY (i) && y < BtnY (i) + BTN_H) {
				touched = selected = i;
			}
		}
	} else {
		if (touched == NUM_ITEMS) help_open = false;
		else if (touched >= 0) ActivateItem (touched);
		touched = -1;
	}
}

static void DrawFitted (float x, float y, float size, TColor col, const char *s,
		float maxw) {
	FT.SetSize (size);
	float len = FT.GetTextWidth (s);
	if (len > maxw) FT.SetSize (size * maxw / len);
	FT.SetColor (col);
	FT.DrawString (x, y, s);
}

static void DrawCentered (float y, float size, TColor col, const char *s) {
	FT.SetSize (size);
	FT.SetColor (col);
	FT.DrawString ((param.x_resolution - FT.GetTextWidth (s)) / 2, y, s);
}

static void DrawPauseMenu () {
	DrawFrameX (0, 0, param.x_resolution, param.y_resolution, 0,
		colBlack, colBlack, 0.3);
	DrawFrameX (-1, BoxY (), BOX_W, BOX_H, 4, colDBackgr, colWhite, 0.92);
	DrawCentered (BoxY () + 16, 56, colWhite, TR2 ("Paused", "Pausa"));
	for (int i = 0; i < NUM_ITEMS; i++) {
		bool sel = i == selected;
		TColor col = sel ? colDYell : colWhite;
		DrawFrameX (BtnX (), BtnY (i), BTN_W, BTN_H, sel ? 5 : 2,
			sel ? colMBackgr : colDDBackgr, col, 1.0);
		DrawCentered (BtnY (i) + 12, param.language >= 2 ? 34 : 40, col,
			i == 0 ? TR2 ("Resume", "Riprendi") :
			i == 1 ? TR2 ("How to play", "Come si gioca") :
			TR2 ("Abandon race", "Abbandona gara"));
	}
}

/* Tabella dei comandi, usata dalla pausa e dalla voce Help del menu. */
void DrawControlsHelp (const char *footer) {
	static const char *rows[][4] = {
		{"Steer", "left stick, D-pad or tilt the console",
		 "Sterza", "levetta, frecce o giroscopio"},
		{"Push", "stick or D-pad up", "Spingi", "levetta o freccia in su"},
		{"Brake", "stick or D-pad down", "Frena", "levetta o freccia in giù"},
		{"Jump", "hold X, then release", "Salta", "tieni premuto X e rilascia"},
		{"Tricks in the air", "Square + stick, D-pad or tilt",
		 "Acrobazie in volo", "Quadrato + levetta, frecce, giroscopio"},
		{"Pause", "START", "Pausa", "START"},
		{"Quit the race", "SELECT", "Abbandona la gara", "SELECT"},
		{"Show FPS", "Triangle", "Mostra FPS", "Triangolo"},
		{"In menus", "stick or D-pad, X ok, O back, touch",
		 "Nei menu", "levetta o frecce, X ok, O indietro, touch"}
	};
	const int w = 920, h = 510;
	int left = (param.x_resolution - w) / 2;
	int top = (param.y_resolution - h) / 2;
	DrawFrameX (0, 0, param.x_resolution, param.y_resolution, 0,
		colBlack, colBlack, 0.3);
	DrawFrameX (left, top, w, h, 4, colDBackgr, colWhite, 0.95);
	DrawCentered (top + 12, 46, colWhite, TR2 ("How to play", "Come si gioca"));
	for (int i = 0; i < 9; i++) {
		int y = top + 80 + i * 41;
		DrawFitted (left + 34, y, 28, colDYell, TR2 (rows[i][0], rows[i][2]), 270);
		DrawFitted (left + 320, y, 28, colWhite, TR2 (rows[i][1], rows[i][3]), w - 340);
	}
	DrawCentered (top + h - 46, 28, colDYell, footer);
}

void PausedSetupDisplay () {
    double offset = 0.0;

    glMatrixMode (GL_PROJECTION);
    glLoadIdentity();
    glOrtho (0, param.x_resolution,  0, param.y_resolution, -1.0, 1.0);
    glMatrixMode (GL_MODELVIEW);
    glLoadIdentity();
    glTranslatef (offset, offset, -1.0);
    glColor4f (1.0, 1.0, 1.0, 1.0);
}

// ====================================================================

void paused_init (void) {
	selected = 0;
	touched = -1;
	help_open = false;
	Sound.HaltAll ();	/* niente fruscio della neve durante la pausa */
}

void paused_loop (double time_step) {
    CControl *ctrl = Players.GetCtrl (g_game.player_id);
    int width, height;
    width = param.x_resolution;
    height = param.y_resolution;
    check_gl_error();

	Music.Update ();
	ClearRenderContext ();
    Env.SetupFog ();
    ctrl->UpdatePlayerPos (0);
    update_view (ctrl, 0);
    SetupViewFrustum (ctrl);

    if (sky) Env.DrawSkybox (ctrl->viewpos);
    if (fog) Env.DrawFog ();
	Env.SetupLight ();
    if (terr) RenderCourse();
    DrawTrackmarks ();
    DrawTrees();
	
	UpdateWind (time_step, ctrl);
	UpdateSnow (time_step, ctrl);
	DrawSnow (ctrl);

    if (param.perf_level > 2) draw_particles (ctrl);
	Char.Draw (g_game.char_id);

    set_gl_options (GUI);
	SetupGuiDisplay ();
	PausedSetupDisplay ();
	DrawHud (ctrl);

	set_gl_options (GUI);
	SetupGuiDisplay ();
	PausedSetupDisplay ();
	if (help_open) DrawControlsHelp (TR2 ("Back: circle or touch", "Indietro: cerchio o touch"));
	else DrawPauseMenu ();
    Reshape (width, height);
    Winsys.SwapBuffers ();
} 

void paused_register() {
	Winsys.SetModeFuncs (PAUSED, paused_init, paused_loop, NULL,
 		PausedKeys, PausedMouseFunc, NULL, NULL, NULL, NULL);
}
