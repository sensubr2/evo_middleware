/************************************************************************************
*
*   Copyright (c) 2012       : NDS - News Digital Systems
*
*   P R O P R I E T A R Y       C O N F I D E N T I A L
*
*   The copyright of this document is vested in News Digital Systems Ltd.without
*   whose prior written permission its contents must not be published,adapted
*   or reproduced in any form or disclosed or issued to any third party.
*
**************************************************************************************
*
*   Project Name        :  AppEngine
*   Task/Module Name    :  storageutilinit
*   File Name           :  storageutilinit
*   Author              :  Ravichandranr

*   Description         :  This module is used to initilise the storageutil
*                          module with client configuration during bootup
*
*************************************************************************************
*   Modification History
*   ---------------------
*   $Revision:               $$Author:                       $$Date:                 $

*************************************************************************************/
/* System includes */
#include <string.h>

/* Core includes */
#include "type.h"
#include "device.h"

#include "xtv1_037.h"

#include "apitype.h"
#include "apigui.h"
#include "apicagen.h"
#include "apisvm.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apisienq.h"
#include "apinvram.h"
#include "apimodem.h"
#include "apicaprv.h"
#include "api_ffs.h"
#include "apidlddg.h"
#include "apidld.h"
#include "apicontext.h"

/* Navigator */
#include "navitypes.h"
#include "parambagtypes.h"
#include "parambagapi.h"
#include "naviapi.h"

/* Nvram */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "locator.h"
#include "storage_api.h"
#include "client_cfg.h"

/* Girgit */
#include "gimtypes.h"

/* AppEngine Includes */
#include "cfg.h"
#include "appbase.h"
#include "dvbsim.h"
#include "dvbeim.h"
#include "purchase.h"
#include "transportstream.h"
#include "istorage.h"
#include "xtvsim.h"
#include "xtveim.h"
#include "favourites.h"
#include "onsim.h"
#include "remotebook.h"
#include "system.h"
#include "diagnostics.h"
#include "storageutilinit.h"

/* For Logger */
#include "applog.h"

#if (defined _DEBUG  || defined WIN32)
#define EPGE_DBG(params)
#else
#define EPGE_DBG(params)
#endif

static STATUS setSoftwareComponentId(void);

STATUS STORAGEUTILINIT_Initialise (void)
{
    STATUS status = ERROR;
    EPGE_ENTRY_DBG(("STORAGEUTILINIT_Initialise "));
    
    status = setSoftwareComponentId();
    EPGE_DBG(("STORAGEUTILINIT_Initialise status[%d]", status ));
    
    EPGE_EXIT_DBG(("STORAGEUTILINIT_Initialise "));

    return status;
}

static STATUS setSoftwareComponentId(void)
{
    STATUS status = ERROR;
    DIAGNOSTICS_SOFTWARE software_diagnostics = {{0}};
    STORAGE_COMPONENT_INFO ver_component_info = {0};

    status = ENGAPIDiagnosticsGetSoftwareDiagnostics(&software_diagnostics, RECVSOFTWARE);
    ver_component_info.component_version_id = software_diagnostics.componentVersionID;
    ver_component_info.version_size = VERSION_STRING_SIZE;
    status =  STORAGE_API_SetConfigParams (STORAGE_REC_SOFTWARE_ID,(void *)&ver_component_info);

    return status;
}

