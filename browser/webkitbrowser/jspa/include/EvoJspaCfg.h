/*****************************************************************************
*  Copyright (c) 2014  : Cisco Systems.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in Cisco Systems, without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  Qt WebKit Browser
*  Task/Module Name    :  JSPA
*  File Name           :  EvoJspaCfg.h
*  Author              :  Jose Lejin P J
*
*  Description         :  JSPA configurations
*
******************************************************************************/
#ifndef __EVOJSPACFG_H__
#define __EVOJSPACFG_H__

#include "wkcfg.h"

/****************** JSPA FileSystem specific config *************************/
#ifndef EVO_JSPA_FILESYSTEM_MAX_FILE_RETRIVE_COUNT
    #define EVO_JSPA_FILESYSTEM_MAX_FILE_RETRIVE_COUNT 100
#endif

#ifndef EVO_JSPA_FILESYSTEM_FILE_NAME_FILTER
    #define EVO_JSPA_FILESYSTEM_FILE_NAME_FILTER "*.*" // Example: "*.jpg *.mp4"
#endif

#ifndef EVO_JSPA_FILESYSTEM_SHOW_HIDDEN_FILES
    #define EVO_JSPA_FILESYSTEM_SHOW_HIDDEN_FILES TRUE
#endif

#ifndef EVO_JSPA_FILESYSTEM_CACHE_LIMIT
    #define EVO_JSPA_FILESYSTEM_CACHE_LIMIT 0 // Cache this many recent file list results
#endif
/***************************************************************************/

#endif /* __EVOJSPACFG_H__ */
