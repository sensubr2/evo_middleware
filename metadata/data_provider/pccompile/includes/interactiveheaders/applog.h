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
*  Project Name         :  AppEngine										  *
*  Task/Module Name     :  Engine Debug Macros                                *
*  File Name            :  applog.h										      *
*  Author               :  Aditya Agarwal									  *
*  Originated           :  Feb 14 2008                                        *
*                                                                             *
*  Description          :  General Macros Extension				              *
*                       :                                                     *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   1.20  $$Author:   		 $$Date:   Feb 14 2008 19:14:24  $    *
*                                                                             *
******************************************************************************/

#include "elog.h"
#include "appdebug.h"

#define EPGE_ENTRY_DBG(params)		\
{ \
	APPENG_ENTRY_HDR;\
	APPENG_ENTRY_DBG(params);\
}

#define EPGE_EXIT_DBG(params)		\
{ \
	APPENG_EXIT_HDR;\
	APPENG_EXIT_DBG(params);\
}

#define EPGE_ERROR_DBG(params)		\
{ \
	APPENG_ERROR_HDR;\
	APPENG_ERROR_DBG(params);\
}

#define EPGE_RAW_DBG(params)		\
{ \
	APPENG_RAW_HDR;\
	APPENG_RAW_DBG(params);\
}

#define EPGE_FATAL_DBG(params)		\
{ \
	APPENG_FATAL_HDR;\
	APPENG_FATAL_DBG(params);\
}

#define EPGE_FEATURE_DBG(params)		\
{ \
	APPENG_FEATURE_HDR;\
	APPENG_FEATURE_DBG(params);\
}

#define EPGE_CHANNEL_CHANGE_DBG(params)		\
{ \
	APPENG_CHANNEL_CHANGE_HDR;\
	APPENG_CHANNEL_CHANGE_DBG(params);\
}

#define EPGE_BOOT_UP_PERFORMANCE_DBG(params)    \
{ \
        ENG_BOOT_UP_PERFORMANCE_HDR;\
        ENG_BOOT_UP_PERFORMANCE_DBG(params);\
}

#define EPGE_IEX_ENG_LOG(params)    \
{ \
	IEX_ENG_LOG_HDR;\
	IEX_ENG_LOG_DBG(params);\
}

/*******************************************************************************/

#define IENG_ENTRY_DBG(params)		\
{ \
	IENGINE_ENTRY_HDR;\
	IENGINE_ENTRY_DBG(params);\
}

#define IENG_EXIT_DBG(params)		\
{ \
	IENGINE_EXIT_HDR;\
	IENGINE_EXIT_DBG(params);\
}

#define IENG_ERROR_DBG(params)		\
{ \
	IENGINE_ERROR_HDR;\
	IENGINE_ERROR_DBG(params);\
}

/*******************************************************************************/

#define APPMGR_ENTRY_DBG(params)		\
{ \
	APPMANAGER_ENTRY_HDR;\
	APPMANAGER_ENTRY_DBG(params);\
}

#define APPMGR_EXIT_DBG(params)		\
{ \
	APPMANAGER_EXIT_HDR;\
	APPMANAGER_EXIT_DBG(params);\
}

#define APPMGR_ERROR_DBG(params)		\
{ \
	APPMANAGER_ERROR_HDR;\
	APPMANAGER_ERROR_DBG(params);\
}

/*******************************************************************************/

#define GiM_ENTRY_DBG(params)		\
{ \
	GIRGITMGR_ENTRY_HDR;\
	GIRGITMGR_ENTRY_DBG(params);\
}

#define GiM_EXIT_DBG(params)		\
{ \
	GIRGITMGR_EXIT_HDR;\
	GIRGITMGR_EXIT_DBG(params);\
}

#define GiM_ERROR_DBG(params)		\
{ \
	GIRGITMGR_ERROR_HDR;\
	GIRGITMGR_ERROR_DBG(params);\
}

#define GiM_FATAL_DBG(params)		\
{ \
	GIRGITMGR_FATAL_HDR;\
	GIRGITMGR_FATAL_DBG(params);\
}

/*******************************************************************************/

#define RP_ENTRY_DBG(params)		\
{ \
	RESPOOL_ENTRY_HDR;\
	RESPOOL_ENTRY_DBG(params);\
}

#define RP_EXIT_DBG(params)		\
{ \
	RESPOOL_EXIT_HDR;\
	RESPOOL_EXIT_DBG(params);\
}

#define RP_ERROR_DBG(params)		\
{ \
	RESPOOL_ERROR_HDR;\
	RESPOOL_ERROR_DBG(params);\
}

#define RP_FATAL_DBG(params)		\
{ \
	RESPOOL_FATAL_HDR;\
	RESPOOL_FATAL_DBG(params);\
}

/*******************************************************************************/

