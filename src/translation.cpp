/* --------------------------------------------------------------------
EXTREME TUXRACER

Copyright (C) 2004-2005 Volker Stroebel (Planetpenguin Racer)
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

#include "translation.h"
#include <fstream>
#include <map>
#include "spx.h"

CTranslation Trans;

CTranslation::CTranslation () {
	int i;
	for (i=0; i<MAX_LANGUAGES; i++) {
		languages[i].lang = "";
		languages[i].language = "";
	}
	numLanguages = 0;
	LangIndex = "";
	languages_ok = false;
	for (i=0; i<MAX_COMMON_TEXTS; i++) texts[i] = "";
}
// if anything is wrong with an translation, the program will fall back
// to these defaults (only the wrong items)
void CTranslation::SetDefaultTranslations () {
	texts[0] = "Press any key to start";
	texts[1] = "Enter an event";
	texts[2] = "Free race";
	texts[3] = "Configuration";
	texts[4] = "Credits";
	texts[5] = "Quit";
	texts[6] = "Select an event";
	texts[7] = "Select a cup";
	texts[8] = "Back";
	texts[9] = "Continue";
	texts[10] = "You cannot enter this cup yet";
	texts[11] = "Herring:";
	texts[12] = "Time:";
	texts[13] = "Race!";
	texts[14] = "seconds";
	texts[15] = "Ok";
	texts[16] = "Congratulations! You won the cup!";
	texts[17] = "You have reached level";
	texts[18] = "Sorry, you didn't advance";
	texts[19] = "You don't have any lives left";
	texts[20] = "Select a race";
	texts[21] = "Failed, -1 Tuxlive";
	texts[22] = "Passed, no extra life";
	texts[23] = "Success, +1 Tuxlive";
	texts[24] = "Success, +2 Tuxlive";
	texts[25] = "Race aborted";
	texts[26] = "Score:";
	texts[27] = "points";

	texts[28] = "Cancel"; 
	texts[29] = "Loading";
	texts[30] = "Please wait ...";
	texts[31] = "Fullscreen:";
	texts[32] = "Resolution:";
	texts[33] = "Music volume:";
	texts[34] = "Sound volume:";
	texts[35] = "Language:";
	texts[36] = "Level of detail:";
	texts[37] = "Contributed by:";
	texts[38] = "Event:";
	texts[39] = "Cup:";
	texts[40] = "Race Over";
	
	texts[41] = "For more configuration options, please edit the";
	texts[42] = "file 'options.lst' and read the documentation.";

	texts[43] = "Help";
	texts[44] = "1, 2, 3 - change view mode";
	texts[45] = "F - hide/show fps display";
	texts[46] = "H - hide/show hud display";
	texts[47] = "S - screenshot";
	texts[48] = "U - toggle ui snow";
	texts[49] = "P - set pause mode";
	texts[50] = "T - trick";
	texts[51] = "ESC - abort Race";
	texts[52] = "SPACE - jump";
	texts[53] = "CRSR Left - turn left";
	texts[54] = "CRSR Right - turn right";
	texts[55] = "CRSR Up - accelerate";
	texts[56] = "CRSR down - brake";
	texts[57] = "Keyboard functions";

}

string CTranslation::Text (int idx) {
	if (idx < 0 || idx >= MAX_COMMON_TEXTS) return "";
	return texts[idx];
}

void CTranslation::LoadLanguages () {
	CSPList list (MAX_LANGUAGES);
	int i;
	string line, lang, language;

	languages_ok = false;
	if (!list.Load (param.trans_dir, "languages.lst")) {
		Message ("could not load language list");
		return;
	}

	numLanguages = 0;
	for (i=0; i<list.Count(); i++) {
		line = list.Line(i);
		languages[numLanguages].lang = SPStrN (line, "lang", "en_GB"); 
		languages[numLanguages].language = SPStrN (line, "language", "English"); 
		LangIndex += "[" + languages[numLanguages].lang + "]";
		LangIndex += Int_StrN (numLanguages);
		numLanguages++;
	}
	if (numLanguages > 0) languages_ok = true;
}

int CTranslation::GetLangIdx (string lang) {
	return SPIntN (LangIndex, lang, 0);
}

string CTranslation::GetLanguage (int idx) {
	if (idx < 0 || idx >= numLanguages) return "error";
	return languages[idx].language;
}

string CTranslation::GetLanguage (string lang) {
	return GetLanguage (GetLangIdx (lang));
}

/* chiave: inglese + TAB + italiano (vuoto per nomi e descrizioni) */
static map<string, string> port_texts;

static void LoadPortTexts (const string &lang) {
	port_texts.clear();
	ifstream in ((param.trans_dir + SEP + lang + "_port.txt").c_str());
	string line;
	while (getline (in, line)) {
		if (!line.empty() && line[line.size()-1] == '\r') line.erase (line.size()-1);
		if (line.empty() || line[0] == '#') continue;
		size_t last = line.rfind ('\t');
		if (last == string::npos) continue;
		port_texts[line.substr (0, last)] = line.substr (last+1);
	}
}

const char *TR2 (const char *en, const char *it) {
	if (param.language == 1) return it;
	if (param.language == 0) return en;
	map<string, string>::const_iterator p = port_texts.find (string (en) + '\t' + it);
	return p == port_texts.end() ? en : p->second.c_str();
}

string TRD (const string &en) {
	map<string, string>::const_iterator p = port_texts.find (en + '\t');
	return p == port_texts.end() ? en : p->second;
}

void CTranslation::LoadTranslations (int langidx) {
	CSPList list(MAX_COMMON_TEXTS + 3);
	int i, idx;
	string line;

	SetDefaultTranslations ();
	port_texts.clear();
	if (!languages_ok) return;
	if (langidx < 0 || langidx >= numLanguages) return;
	LoadPortTexts (languages[langidx].lang);

	string filename = languages[langidx].lang + ".lst";;
	if (!list.Load (param.trans_dir, filename)) {
		Message ("could not load translations list:", filename.c_str());
		return;
	}

	for (i=0; i<list.Count(); i++) {
		line = list.Line(i);
		idx = SPIntN (line, "idx", -1);
		if (idx >= 0 && idx < MAX_COMMON_TEXTS) {
			texts[idx] = SPStrN (line, "trans", texts[idx]);
		} 
	}
}


