#include "xtvtypes.h"
#include "xtvser_common.h"
#include "alarm.h"

#define	_GROUP_ID_           XDEBUG_G_HARM
#define	_FILE_NAME_          "metastubs_alm.c"

static ALARM_REL Timer;
#ifndef DSS_PLATFORM //for DSS it has stub in xtvserstubs.c
XSTATUS ALARM_Init(void)
{
	return 0;
}

XSTATUS ALARM_SetREL(ALARM_REL *pTimer)
{
	return 0;
}
#endif
void XTV_INIT_ForceInternalDevicesFormat(void)
{
	return;
}



