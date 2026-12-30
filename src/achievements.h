#ifndef ACHIEVEMENTS_H
#define ACHIEVEMENTS_H
/* Obiettivi interni al gioco: restano sulla console, niente PSN.
   Vengono controllati solo a fine gara, mai durante. */

#include "bh.h"

void AchRegister ();					// schermata "Obiettivi"
void AchRaceStart ();					// azzera quanto contato in gara
void AchRaceOver ();					// a gara finita (non abbandonata)
void AchCupWon (const string &cup);
void AchDrawBanner (float y);			// avviso per quelli appena sbloccati
int AchBannerHeight ();

// Tux da sbloccare
bool AchCharLocked (const string &dir);
string AchCharName (const string &dir, const string &name);

#endif
