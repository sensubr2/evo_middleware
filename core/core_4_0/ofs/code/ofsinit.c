/*****************************************************************************
*  Copyright (c) 2000: NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS . without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :    Object Filing System
*  Task/Module Name    :    OFS
*  File Name           :    OfsInit.c
*  Author              :    A.Boden
*  Originated          :
*
*  Description         :    The initialisation function for the OFS
*                      :
*
******************************************************************************
*
*  Modification History
*  --------------------
*  Issue    Author   Date     Time     Comment
*  $Revision:   1.7  $$Author:   DuplockP  $$Date:   Nov 15 2002 11:00:16  $
*
******************************************************************************/
/*ANSI includes */
#include <string.h>

/*General includes */
#include "type.h"
#include "ucos.h"

/*HDI Includes */

/*API includes */
#include "apitype.h"
#include "apiofs.h"
#include "apirtc.h"

/*Intermodule includes */
#include "cmi_cmm.h"
#include "file.h"
#include "rtc.h"
#ifdef HTTPC_USED
#include "ip_util.h"
#endif
#include "ofs.h"
#include "ofsevent.h"
#include "dsmevent.h"
#ifdef HTTPC_USED
  #include "httpcevt.h"
#endif
#include "ofs_int.h"

/*Global OFS data*/
OFS_DATA g_ofs_data;

/*******************************************************************************
 *
 *  Function Name : OfsInit
 *  Description   : initialise the ofs data
 *
 *  Parameters    : None
 *  Changes       : None
 *  Returns       : None
 *    
 ******************************************************************************/
void OfsInit (void)
{
  
    /* clear global memory used by ofs */
    memset(&g_ofs_data, 0, sizeof (g_ofs_data));

    /*Initialise the cache records*/
    OfsCacheInit();

#ifdef HTTPC_USED
    OfsSessionsInit();
    OfsConnInit();
#endif
}


