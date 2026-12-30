#include <math.h>
#include <stdio.h>
#include <string.h>
#include <vitaGL.h>
#include <psp2/ctrl.h>
#include <psp2/touch.h>
#include <psp2/motion.h>
#include <psp2/io/stat.h>
#include <psp2/power.h>
#include <psp2/message_dialog.h>
#include <psp2/kernel/processmgr.h>
#include "vita_platform.h"

/* Heap C/C++: deve lasciare memoria libera a vitaGL. */
int _newlib_heap_size_user = 160 * 1024 * 1024;

#define STICK_DEAD 0.18f
#define TILT_DEAD_DEG 3.0f
#define TILT_FULL_DEG 28.0f

static float tilt_sign = 1.0f;	/* creare il file invert_tilt per invertire */
static float neutral_deg = 0.0f;
static bool need_calibration = true;
static unsigned int old_buttons = 0;
static bool old_touch = false;
static int last_tx = 0, last_ty = 0;

void VitaPlatformInit () {
	sceIoMkdir ("ux0:data/ExtremeTuxRacer", 0777);
	SceIoStat st;
	if (sceIoGetstat ("ux0:data/ExtremeTuxRacer/invert_tilt", &st) >= 0) tilt_sign = -1.0f;

	scePowerSetArmClockFrequency (444);
	scePowerSetGpuClockFrequency (222);
	scePowerSetBusClockFrequency (222);
	scePowerSetGpuXbarClockFrequency (166);

	sceCtrlSetSamplingMode (SCE_CTRL_MODE_ANALOG);
	sceTouchSetSamplingState (SCE_TOUCH_PORT_FRONT, SCE_TOUCH_SAMPLING_STATE_START);
	sceMotionStartSampling ();

	vglInitExtended (0, VITA_W, VITA_H, 16 * 1024 * 1024, SCE_GXM_MULTISAMPLE_2X);
}

void VitaRecalibrateTilt () { need_calibration = true; }

// I dati stanno in ux0:data: se mancano o sono di un'altra versione, lo si dice
// con la finestra di sistema (i font del gioco potrebbero non esserci) e si esce.
void VitaCheckData () {
	char found[16] = "";
	FILE *f = fopen ("ux0:data/ExtremeTuxRacer/data/version.txt", "r");
	if (f) {
		if (fscanf (f, "%15s", found) != 1) found[0] = 0;
		fclose (f);
	}
	if (strcmp (found, DATA_VERSION) == 0) return;

	static char text[512];
	snprintf (text, sizeof (text),
		"Game data %s.\nDati del gioco %s.\n\n"
		"ExtremeTuxRacer-data.zip  ->  ux0:data/",
		found[0] ? "are old" : "not found", found[0] ? "vecchi" : "mancanti");

	SceMsgDialogUserMessageParam msg;
	memset (&msg, 0, sizeof (msg));
	msg.msg = (const SceChar8 *) text;
	msg.buttonType = SCE_MSG_DIALOG_BUTTON_TYPE_OK;
	SceMsgDialogParam dialog;
	sceMsgDialogParamInit (&dialog);
	dialog.mode = SCE_MSG_DIALOG_MODE_USER_MSG;
	dialog.userMsgParam = &msg;
	if (sceMsgDialogInit (&dialog) >= 0) {
		while (sceMsgDialogGetStatus () != SCE_COMMON_DIALOG_STATUS_FINISHED) {
			glClear (GL_COLOR_BUFFER_BIT);
			vglSwapBuffers (GL_TRUE);
		}
		sceMsgDialogTerm ();
	}
	sceKernelExitProcess (0);
}

static float StickValue (unsigned char raw) {
	float v = (raw - 128) / 127.0f;
	if (fabsf (v) < STICK_DEAD) return 0.0f;
	float out = (fabsf (v) - STICK_DEAD) / (1.0f - STICK_DEAD);
	if (out > 1.0f) out = 1.0f;
	return v < 0 ? -out : out;
}

/* Rollio (destra/sinistra), indipendente da quanto la console e' inclinata
   verso il giocatore. */
static bool ReadRollDegrees (float &deg) {
	SceMotionState m;
	memset (&m, 0, sizeof (m));
	if (sceMotionGetState (&m) < 0) return false;
	float x = m.acceleration.x, y = m.acceleration.y, z = m.acceleration.z;
	if (x * x + y * y + z * z < 0.25f) return false;	/* nessun dato */
	deg = atan2f (x, sqrtf (y * y + z * z)) * 57.29578f;
	return true;
}

void VitaReadInput (VitaFrame &f) {
	memset (&f, 0, sizeof (f));

	SceCtrlData pad;
	memset (&pad, 0, sizeof (pad));
	sceCtrlPeekBufferPositive (0, &pad, 1);
	f.held = pad.buttons;
	f.pressed = pad.buttons & ~old_buttons;
	f.released = old_buttons & ~pad.buttons;
	old_buttons = pad.buttons;
	f.stick_x = StickValue (pad.lx);
	f.stick_y = StickValue (pad.ly);

	float roll;
	if (ReadRollDegrees (roll)) {
		if (need_calibration) {
			/* non accettare come neutro una console gia' molto inclinata */
			neutral_deg = fabsf (roll) < 15.0f ? roll : 0.0f;
			need_calibration = false;
		}
		float d = (roll - neutral_deg) * tilt_sign;
		float a = (fabsf (d) - TILT_DEAD_DEG) / (TILT_FULL_DEG - TILT_DEAD_DEG);
		if (a < 0) a = 0;
		if (a > 1) a = 1;
		f.tilt = d < 0 ? -a : a;
	}

	SceTouchData t;
	memset (&t, 0, sizeof (t));
	sceTouchPeek (SCE_TOUCH_PORT_FRONT, &t, 1);
	f.touching = t.reportNum > 0;
	if (f.touching) {
		last_tx = t.report[0].x / 2;
		last_ty = t.report[0].y / 2;
	}
	f.touch_down = f.touching && !old_touch;
	f.touch_up = !f.touching && old_touch;
	old_touch = f.touching;
	f.touch_x = last_tx;
	f.touch_y = last_ty;
}
