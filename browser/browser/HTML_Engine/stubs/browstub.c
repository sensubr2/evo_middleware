/******************************************************************************
*           Copyright (c) 2006       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  Browser                                             *
*  Task/Module Name    :  Browser                                             *
*  File Name           :  browstub.c             	                          *
*  Author              :  Saravana                                            *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Stubs included for browser not supported projects   *
*                      :                                                      *
*                                                                             *
******************************************************************************/
#ifdef ENABLE_BROWSER_STUBS
#include "type.h"
#include "apitype.h"
#include "apiofs.h"

/* Flag for keeping same iframe when iApp starts */
BOOLEAN gKeepIFrameOnAppStart = FALSE;

/* Whether one iApp is launched from within another iApp */
BOOLEAN gLaunchingIAppFromWithinIApp = FALSE;

char* GetMHCoreBrowserRcsId (void);

STATUS AppMgr_Browser_Init(void);

STATUS Browser_StoreReturnPathConfig(IP_NETWK_IFACE *config);

char* Browser_GetVersion(void);

char* GetMHCoreBrowserRcsId (void)
	{ return("ReceiverSw SOFTWARE_VERSION NDS_BUILD_TYPE "__DATE__); }

/* This should be removed on Integrating HTML engine */
STATUS AppMgr_Browser_Init(void)
{
    STATUS retstate=OK;

    return (retstate);
}

STATUS Browser_StoreReturnPathConfig(IP_NETWK_IFACE *config)
{
	return OK;
}

#define VERSION_STR		"0.0.0"

char* Browser_GetVersion(void)
{
	return(VERSION_STR __DATE__);
}


#endif

