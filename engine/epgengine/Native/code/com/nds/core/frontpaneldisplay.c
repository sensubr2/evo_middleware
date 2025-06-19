#include "string.h"
#include "natdata.h"
#include "type.h"
#include "apitype.h"

#include "device.h"
#include "xtvtypes.h"
#include "apisvm.h"
#include "apisienq.h"
#include "apigui.h"
#include "appmgr.h"
#include "applog.h"

#ifndef FEATURE_STANDARD_JNI
#include "vm_defs.h"
#endif 
#include "natutil.h"
#include "nat.h"

#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params) EPGE_VIDEO_DBG(params)
#else
    #define EPGE_DBG(params)
#endif

#define MAX_DISPLAY_STRING_LEN 20

static char f_displayString[MAX_DISPLAY_STRING_LEN];

NATEXPORT jint NATCALL Java_com_nds_core_FrontPanelDisplay_clearDisplay(NatEnv *env, jobject jThis)
{
	STATUS status;
	EPGE_ENTRY_DBG(("FrontPanelDisplay_clearDisplay"));

	status = APPMGRInvokeOperation(APPMGR_CB_LEDDISPLAY_CLEAR,NULL);

	EPGE_EXIT_DBG(("FrontPanelDisplay_clearDisplay"));
	return (jint) status;
}
NATEXPORT jint NATCALL Java_com_nds_core_FrontPanelDisplay_setDisplayAlignment(NatEnv *env , jobject jThis, jint alignment)
{
	STATUS status;
	char temp_str[MAX_DISPLAY_STRING_LEN] = {0};

	EPGE_ENTRY_DBG(("FrontPanelDisplay_setDisplayAlignment"));

	status = APPMGRInvokeOperation(APPMGR_CB_LEDDISPLAY_INIT,&alignment);
	/* Copying to temporary string since the APPMGR Callback might reverse string in place */
	strncpy(temp_str,f_displayString,MAX_DISPLAY_STRING_LEN-1);
	status = APPMGRInvokeOperation(APPMGR_CB_LEDDISPLAY_SHOWSTRING,(void *)temp_str);

	EPGE_EXIT_DBG(("FrontPanelDisplay_setDisplayAlignment"));
	return (jint) status;
}
NATEXPORT jint NATCALL Java_com_nds_core_FrontPanelDisplay_showString(NatEnv *env , jobject jThis, jstring str)
{
	STATUS status;
	static BOOLEAN init_done = FALSE;
	BOOLEAN alignment = FALSE;
	char temp_str[MAX_DISPLAY_STRING_LEN] = {0};
	EPGE_ENTRY_DBG(("FrontPanelDisplay_showString"));

	if(init_done == FALSE)
	{
		init_done = TRUE;
		status = APPMGRInvokeOperation(APPMGR_CB_LEDDISPLAY_INIT,(void*)&alignment);
	}

	JavaStringToCUBYTEArray(env,str,(UBYTE *)f_displayString,MAX_DISPLAY_STRING_LEN-1);
	/* Copying to temporary string since the APPMGR Callback might reverse string in place */
	strncpy(temp_str,f_displayString,MAX_DISPLAY_STRING_LEN-1);		
	status = APPMGRInvokeOperation(APPMGR_CB_LEDDISPLAY_SHOWSTRING,(void *)temp_str);

	EPGE_EXIT_DBG(("FrontPanelDisplay_showString"));
	return (jint) status;
}







