#ifndef VITA_PLATFORM_H
#define VITA_PLATFORM_H
/* Video, input tattile/pulsanti e sensore di movimento per PS Vita. */

#define VITA_W 960
#define VITA_H 544

struct VitaFrame {
	unsigned int held, pressed, released;	/* SCE_CTRL_* */
	float stick_x, stick_y;			/* -1..1, zona morta applicata */
	float tilt;				/* -1..1, inclinazione dal punto neutro */
	bool touch_down, touch_up, touching;
	int touch_x, touch_y;			/* pixel schermo, origine in alto */
};

void VitaPlatformInit ();
void VitaReadInput (VitaFrame &f);
void VitaRecalibrateTilt ();
void VitaCheckData ();	/* dati presenti e aggiornati, altrimenti avvisa ed esce */
#endif
