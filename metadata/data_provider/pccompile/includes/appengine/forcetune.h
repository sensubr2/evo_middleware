#ifndef _FORCETUNE_H
#define _FORCETUNE_H

#define NCP2_FORCE_CHANNEL_SELECTION	(0x12)

STATUS
    ENGForceTune_GetForceTuneLocator(LOCATOR * serv_loc);

void
    ENGForceTune_ClearForceTuneLocator(void);

#endif
