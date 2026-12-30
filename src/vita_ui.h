#ifndef VITA_UI_H
#define VITA_UI_H
/* Elementi grandi per le schermate di scelta sulla Vita (960x544). */

#include "bh.h"
#include "font.h"
#include "gui.h"
#include "ogl.h"
#include "textures.h"
#include "translation.h"

struct VitaRect {
	int x, y, w, h;
	bool Has (int px, int py) const {
		return px >= x && px < x + w && py >= y && py < y + h;
	}
};

static const int VUI_ARROW = 48;

static inline void VuiText (float x, float y, float size, TColor col, const string &s,
		float maxw = 0) {
	FT.SetSize (size);
	if (maxw > 0) {
		float len = FT.GetTextWidth (s);
		if (len > maxw) FT.SetSize (size * maxw / len);
	}
	FT.SetColor (col);
	FT.DrawString (x, y, s);
}

/* centrato su cx; se non ci sta in maxw il carattere si stringe */
static inline void VuiCentered (float cx, float y, float size, TColor col,
		const string &s, float maxw = 0) {
	FT.SetSize (size);
	float len = FT.GetTextWidth (s);
	if (maxw > 0 && len > maxw) {
		size *= maxw / len;
		FT.SetSize (size);
		len = FT.GetTextWidth (s);
	}
	FT.SetColor (col);
	FT.DrawString (cx - len / 2, y, s);
}

/* triangolo verso sinistra o destra in un quadrato di lato VUI_ARROW */
static inline void VuiArrow (int x, int y, bool right, bool active, TColor col) {
	float yy = param.y_resolution - y;
	float base = right ? x + 10 : x + VUI_ARROW - 10;
	float tip = right ? x + VUI_ARROW - 8 : x + 8;
	const GLfloat vtx[] = {base, yy - 6, base, yy - VUI_ARROW + 6, tip, yy - VUI_ARROW / 2};
	glDisable (GL_TEXTURE_2D);
	glEnableClientState (GL_VERTEX_ARRAY);
	glColor4f (col.r, col.g, col.b, active ? 1.0 : 0.25);
	glVertexPointer (2, GL_FLOAT, 0, vtx);
	glDrawArrays (GL_TRIANGLES, 0, 3);
	glDisableClientState (GL_VERTEX_ARRAY);
	glEnable (GL_TEXTURE_2D);
}

static inline void VuiFrame (const VitaRect &r, bool focused, double transp = 0.85) {
	DrawFrameX (r.x, r.y, r.w, r.h, focused ? 5 : 2, focused ? colMBackgr : colDBackgr,
		focused ? colDYell : colWhite, transp);
}

static inline void VuiButton (const VitaRect &r, bool focused, bool enabled, const string &s) {
	VuiFrame (r, focused, 0.95);
	VuiCentered (r.x + r.w / 2, r.y + (r.h - 34) / 2 - 2, 34,
		!enabled ? colLGrey : focused ? colDYell : colWhite, s, r.w - 20);
}

/* riquadro in basso a destra che spiega i comandi */
static inline void VuiControlsHint () {
	VitaRect r = {510, 478, 430, 58};
	DrawFrameX (r.x, r.y, r.w, r.h, 2, colDDBackgr, colWhite, 0.85);
	VuiCentered (r.x + r.w / 2, r.y + 5, 21, colWhite, TR2 (
		"Up/down: select    Left/right: change",
		"Su/giù: scegli    Sinistra/destra: cambia"), r.w - 16);
	VuiCentered (r.x + r.w / 2, r.y + 30, 21, colWhite, TR2 (
		"X: next    O: back",
		"X: avanti    O: indietro"), r.w - 16);
}

/* sfondo comune: neve e angoli */
static inline void VuiBackground (double timestep) {
	if (param.ui_snow) {
		update_ui_snow (timestep);
		draw_ui_snow ();
	}
	int ww = param.x_resolution;
	int hh = param.y_resolution;
	glColor4f (1, 1, 1, 1);
	Tex.Draw (BOTTOM_LEFT, 0, hh - 256, 1);
	Tex.Draw (BOTTOM_RIGHT, ww - 256, hh - 256, 1);
	Tex.Draw (TOP_LEFT, 0, 0, 1);
	Tex.Draw (TOP_RIGHT, ww - 256, 0, 1);
}

#endif
