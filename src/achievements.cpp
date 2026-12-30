#include "achievements.h"
#include "audio.h"
#include "course.h"
#include "font.h"
#include "game_ctrl.h"
#include "gui.h"
#include "ogl.h"
#include "textures.h"
#include "translation.h"
#include "tux.h"
#include "winsys.h"
#include <fstream>
#include <set>
#include <vector>

enum {
	A_FIRST, A_HERRING, A_FISHER, A_CANADA, A_SWISS, A_ACRO,
	A_SPEED, A_SNOW, A_MIRROR, A_EXPLORER, A_GLOBE, A_FRIENDS, NUM_ACH
};

static unsigned int unlocked = 0;
static int total_herring = 0;
static set<string> courses, friends;
static vector<int> fresh;		// sbloccati nell'ultima gara
static bool loaded = false;

/* Tux da sbloccare: non si salvano a parte, dipendono dagli obiettivi.
   "announced" ricorda solo quali avvisi sono gia' usciti. */
static const char *const locked_dirs[] = {"tux_blu", "tux_platino", "tux_oro"};
static const int NUM_LOCKED = 3;
static unsigned int announced = 0;
static vector<string> fresh_chars;

static const char *AchName (int i) {
	switch (i) {
		case A_FIRST: return TR2 ("First descent", "Prima discesa");
		case A_HERRING: return TR2 ("Feast", "Scorpacciata");
		case A_FISHER: return TR2 ("Great fisher", "Gran pescatore");
		case A_CANADA: return TR2 ("Canadian champion", "Campione del Canada");
		case A_SWISS: return TR2 ("Swiss champion", "Campione di Svizzera");
		case A_ACRO: return TR2 ("Acrobat", "Acrobata");
		case A_SPEED: return TR2 ("Lightning", "Saetta");
		case A_SNOW: return TR2 ("Into the blizzard", "Nella bufera");
		case A_MIRROR: return TR2 ("Through the mirror", "Attraverso lo specchio");
		case A_EXPLORER: return TR2 ("Explorer", "Esploratore");
		case A_GLOBE: return TR2 ("Globetrotter", "Giramondo");
		default: return TR2 ("Secret friends", "Amici segreti");
	}
}

static const char *AchDesc (int i) {
	switch (i) {
		case A_FIRST: return TR2 ("Finish a race", "Arriva al traguardo");
		case A_HERRING: return TR2 ("50 herring in one race", "50 aringhe in una gara");
		case A_FISHER: return TR2 ("1000 herring in total", "1000 aringhe in totale");
		case A_CANADA: return TR2 ("Win the Canadian Cup", "Vinci la Coppa del Canada");
		case A_SWISS: return TR2 ("Win the Swiss Cup", "Vinci la Coppa Svizzera");
		case A_ACRO: return TR2 ("3 tricks in one race", "3 acrobazie in una gara");
		case A_SPEED: return TR2 ("Average 75 km/h or more", "Media di almeno 75 km/h");
		case A_SNOW: return TR2 ("Finish in heavy snow", "Arriva al traguardo con la neve fitta");
		case A_MIRROR: return TR2 ("Finish a mirrored course", "Finisci una pista a specchio");
		case A_EXPLORER: return TR2 ("Finish 10 different courses", "Finisci 10 piste diverse");
		case A_GLOBE: return TR2 ("Finish 30 different courses", "Finisci 30 piste diverse");
		default: return TR2 ("Race with Pablo, Kirby and Esli", "Gareggia nei panni di Pablo, Kirby ed Esli");
	}
}

static string AchFile () { return param.config_dir + SEP + "achievements"; }

/* file di testo: una voce "chiave valore" per riga */
static void Load () {
	if (loaded) return;
	loaded = true;
	ifstream in (AchFile().c_str());
	string key, value;
	while (in >> key >> value) {
		if (key == "unlocked") unlocked = strtoul (value.c_str(), NULL, 10);
		else if (key == "chars") announced = atoi (value.c_str());
		else if (key == "herring") total_herring = atoi (value.c_str());
		else if (key == "course") courses.insert (value);
		else if (key == "friend") friends.insert (value);
	}
}

static void Save () {
	ofstream out (AchFile().c_str());
	out << "unlocked " << unlocked << "\n" << "herring " << total_herring << "\n"
		<< "chars " << announced << "\n";
	for (set<string>::iterator i = courses.begin(); i != courses.end(); ++i)
		out << "course " << *i << "\n";
	for (set<string>::iterator i = friends.begin(); i != friends.end(); ++i)
		out << "friend " << *i << "\n";
}

static void Unlock (int i) {
	if (unlocked & (1u << i)) return;
	unlocked |= 1u << i;
	fresh.push_back (i);
}

static bool CharMissing (int i) {
	bool canada = (unlocked & (1u << A_CANADA)) != 0;
	bool swiss = (unlocked & (1u << A_SWISS)) != 0;
	if (i == 0) return !(canada || swiss);
	if (i == 1) return !(canada && swiss);
	return unlocked != (1u << NUM_ACH) - 1;
}

/* coppe vinte prima che esistessero gli obiettivi (di qualsiasi giocatore) */
static void SyncCups () {
	Load ();
	unsigned int before = unlocked;
	for (int i = 0; i < Players.numPlayers; i++) {
		string won = Players.GetUnlocked (i);
		if (won.find ("canadian") != string::npos) unlocked |= 1u << A_CANADA;
		if (won.find ("swiss") != string::npos) unlocked |= 1u << A_SWISS;
	}
	if (unlocked != before) Save ();
}

static void CheckChars () {
	for (int i = 0; i < NUM_LOCKED; i++) {
		if (CharMissing (i) || (announced & (1u << i))) continue;
		announced |= 1u << i;
		fresh_chars.push_back (locked_dirs[i]);
	}
}

bool AchCharLocked (const string &dir) {
	for (int i = 0; i < NUM_LOCKED; i++) {
		if (dir != locked_dirs[i]) continue;
		SyncCups ();
		return CharMissing (i);
	}
	return false;
}

string AchCharName (const string &dir, const string &name) {
	if (dir == "tux_blu") return TR2 ("Champion Tux", "Tux Campione");
	if (dir == "tux_platino") return TR2 ("Unbeatable Tux", "Tux Imbattibile");
	if (dir == "tux_oro") return TR2 ("Golden Tux", "Tux Dorato");
	return name;
}

void AchRaceStart () {
	g_game.tricks = 0;
	fresh.clear();
	fresh_chars.clear();
}

void AchRaceOver () {
	SyncCups ();
	fresh.clear();
	fresh_chars.clear();
	total_herring += g_game.herring;
	string course = Course.CourseList[g_game.course_id].dir;
	string who = Char.CharList[g_game.char_id].dir;
	courses.insert (course);
	if (who == "pablo" || who == "kirby" || who == "esli") friends.insert (who);
	double way = Players.GetCtrl (g_game.player_id)->way;

	Unlock (A_FIRST);
	if (g_game.herring >= 50) Unlock (A_HERRING);
	if (total_herring >= 1000) Unlock (A_FISHER);
	if (g_game.tricks >= 3) Unlock (A_ACRO);
	if (g_game.time > 1 && way / g_game.time * 3.6 >= 75) Unlock (A_SPEED);
	if (g_game.snow_id >= 3) Unlock (A_SNOW);
	if (g_game.mirror_id) Unlock (A_MIRROR);
	if (courses.size() >= 10) Unlock (A_EXPLORER);
	if (courses.size() >= 30) Unlock (A_GLOBE);
	if (friends.size() >= 3) Unlock (A_FRIENDS);
	CheckChars ();
	Save ();
}

void AchCupWon (const string &cup) {
	Load ();
	if (cup == "canadian") Unlock (A_CANADA);
	else if (cup == "swiss") Unlock (A_SWISS);
	else return;
	CheckChars ();
	Save ();
}

static void Fitted (float x, float y, float size, TColor col, const string &s,
		float maxw) {
	FT.SetSize (size);
	float len = FT.GetTextWidth (s);
	if (len > maxw) FT.SetSize (size * maxw / len);
	FT.SetColor (col);
	FT.DrawString (x, y, s);
}

static void BannerLine (float y, float size, TColor col, const string &text) {
	FT.SetSize (size);
	float len = FT.GetTextWidth (text);
	if (len > 730) len = 730;
	Fitted ((param.x_resolution - len) / 2, y, size, col, text, 730);
}

int AchBannerHeight () {
	int h = fresh.empty() ? 0 : 46;
	if (!fresh_chars.empty()) {
		if (h) h += 6;
		h += param.extra_chars ? 46 : 74;
	}
	return h;
}

void AchDrawBanner (float y) {
	float x = (param.x_resolution - 760) / 2;
	if (!fresh.empty()) {
		string text = TR2 ("Achievement unlocked: ", "Obiettivo sbloccato: ");
		for (size_t i = 0; i < fresh.size(); i++) {
			if (i) text += ", ";
			text += AchName (fresh[i]);
		}
		DrawFrameX (x, y, 760, 46, 3, colDBackgr, colDYell, 0.92);
		BannerLine (y + 7, 28, colDYell, text);
		y += 52;
	}
	if (fresh_chars.empty()) return;
	bool one = fresh_chars.size() == 1;
	string text = one ? TR2 ("Character unlocked: ", "Personaggio sbloccato: ")
		: TR2 ("Characters unlocked: ", "Personaggi sbloccati: ");
	for (size_t i = 0; i < fresh_chars.size(); i++) {
		if (i) text += ", ";
		text += AchCharName (fresh_chars[i], fresh_chars[i]);
	}
	DrawFrameX (x, y, 760, param.extra_chars ? 46 : 74, 3, colDBackgr, colDYell, 0.92);
	BannerLine (y + 7, 28, colDYell, text);
	if (!param.extra_chars)
		BannerLine (y + 43, 22, colWhite, one ?
			TR2 ("To see it, turn on Extra characters in Settings",
				"Per vederlo, attiva i Personaggi extra in Impostazioni") :
			TR2 ("To see them, turn on Extra characters in Settings",
				"Per vederli, attiva i Personaggi extra in Impostazioni"));
}

// ------------------------------ schermata ---------------------------

static void Back () { Winsys.SetMode (GAME_TYPE_SELECT); }

static void AchKeys (unsigned int key, bool, bool release, int, int) {
	if (release) return;
	if (key == SDLK_ESCAPE) Back ();
}

static void AchMouse (int, int state, int, int) {
	if (state == 1) Back ();
}

static void AchInit () {
	Load ();
	fresh.clear();
	/* coppe vinte prima che esistessero gli obiettivi */
	string won = Players.GetCurrUnlocked ();
	if (won.find ("canadian") != string::npos) Unlock (A_CANADA);
	if (won.find ("swiss") != string::npos) Unlock (A_SWISS);
	if (!fresh.empty()) Save ();
	fresh.clear();
	g_game.loopdelay = 20;
}

static void AchLoop (double time_step) {
	check_gl_error ();
	set_gl_options (GUI);
	Music.Update ();
	ClearRenderContext ();
	SetupGuiDisplay ();

	int count = 0;
	for (int i = 0; i < NUM_ACH; i++) if (unlocked & (1u << i)) count++;
	string title = string (TR2 ("Achievements", "Obiettivi")) + "  " +
		Int_StrN (count) + "/" + Int_StrN (NUM_ACH);
	FT.SetSize (48);
	FT.SetColor (colWhite);
	FT.DrawString ((param.x_resolution - FT.GetTextWidth (title)) / 2, 18, title);

	for (int i = 0; i < NUM_ACH; i++) {
		int x = 24 + (i / 6) * 464, y = 90 + (i % 6) * 66;
		bool on = (unlocked & (1u << i)) != 0;
		DrawFrameX (x, y, 448, 60, on ? 3 : 2, on ? colDBackgr : colDDBackgr,
			on ? colDYell : colLGrey, 0.9);
		glColor4f (1, 1, 1, 1);
		Tex.Draw (CHECKBOX, x + 10, y + 12, 36, 36);
		if (on) Tex.Draw (CHECKMARK, x + 12, y + 14, 32, 32);
		Fitted (x + 58, y + 3, 26, on ? colDYell : colWhite, AchName (i), 378);
		string desc = AchDesc (i);
		if (i == A_FISHER && !on) desc += "  (" + Int_StrN (total_herring) + ")";
		if ((i == A_EXPLORER || i == A_GLOBE) && !on)
			desc += "  (" + Int_StrN (courses.size()) + ")";
		Fitted (x + 58, y + 31, 20, on ? colWhite : colLGrey, desc, 378);
	}

	const char *hint = TR2 ("Back: circle or touch", "Indietro: cerchio o touch");
	FT.SetSize (24);
	FT.SetColor (colWhite);
	FT.DrawString ((param.x_resolution - FT.GetTextWidth (hint)) / 2, 500, hint);
	Winsys.SwapBuffers ();
}

static void AchTerm () {}

void AchRegister () {
	Winsys.SetModeFuncs (ACHIEVEMENTS, AchInit, AchLoop, AchTerm,
		AchKeys, AchMouse, NULL, NULL, NULL, NULL);
}
