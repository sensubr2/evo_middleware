/*****************************************************************************
*  Copyright (c) 2015  : Cisco Systems.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in Cisco Systems. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  RF4CE Adaptor
*  Task/Module Name    :
*  File Name           :  rf4ce_adaptor.cpp
*  Author              :
*  Originated          :
*
*  Description         : Bridge between the MW process and DBus Adaptor for RF4CE notifications
*
*                      :
*
******************************************************************************/

#ifdef ENABLE_DEBUG
#include <iostream>
#endif

#include <dbus-c++/dbus.h>
#include <cassert>
#include <RF4CEGenericServiceAdaptor.hpp>

/* General includes */
#include <stdarg.h>
#include "type.h"
#include "xt_t048.h"
#include "ucos.h"

/* HDI includes */
#include "hditype.h"
#include "hdidemux.h"
#include "hx_vcr.h"
#ifdef CDI
#include "hdishim_common.h"
#include "hdishim_rf4ce.h"
#include "rf4cegenericrw.h"
#include "hdishim_genericrw.h"
#endif

/* API includes */
#include "apitype.h"
#include "api_cmm.h"
#include "coredbg.h"
#include "apixdbg.h"
#include "api_dev_swupgrade.h"

/* Intermodule includes */
#include "SWupgrade_common.h"

/* Intramodule includes */
#include "rf4ce_mw_if.hpp"
#include "SWUpgradeService.hpp"

static RF4CEGenericServiceAdaptor * f_rf4ceGenericServiceAdaptor = NULL;
static DBus::BusDispatcher mwDispatcher;
static const char *MW_DBUS_SERVER_NAME = "cisco.evo.RF4CE.MWService";
static const char *MW_DBUS_SERVER_PATH = "/cisco/evo/RF4CE/MWService";

/*****************************************************************************
* Function Name :   RF4CEGenericServiceAdaptorInit
* Description   :   This method initializes the MW Service Adaptor for RF4CE
* Parameters    :   void
* Changes       :
* Returns       :   None
*****************************************************************************/
void RF4CEGenericServiceAdaptorInit(void)
{
    STATUS status = NOT_OK;
    DBus::default_dispatcher = &mwDispatcher;

    RF4CEOTA_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "RF4CEGenericServiceAdaptorInit", "ENTRY!!!"));


    try
    {
        DBus::Connection bus = DBus::Connection::SessionBus();



        /* TODO: To be moved to initcore or to be invoked from a new thread */
        status = SWUpgradeServiceInit();
        RF4CEOTA_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,__FUNCTION__, "SWUpgradeServiceInit returned %X ",status));

        f_rf4ceGenericServiceAdaptor = new RF4CEGenericServiceAdaptor(bus, MW_DBUS_SERVER_PATH);

        if(f_rf4ceGenericServiceAdaptor != NULL)
        {
            bus.request_name(MW_DBUS_SERVER_NAME);

            f_rf4ceGenericServiceAdaptor->setDBusServerInstance(f_rf4ceGenericServiceAdaptor);

            RF4CEOTA_DBG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, __FUNCTION__, "MW Dispatcher Entering in Loop"));
            /* Wait for DBUS messages */
            mwDispatcher.enter();
        }
        else
        {
            while(1)
            {
                /* TODO: Thread exit to be analysed and implemented */
                sleep(100);
            }
        }
    }
    catch(DBus::Error e)
    {

        RF4CEOTA_DBG(( "Failed to get DBUS - session bus"));

        while(1)
        {
            /* TODO: Thread exit to be analysed and implemented */
            sleep(100);
        }
    }
    RF4CEOTA_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "RF4CEGenericServiceAdaptorInit","EXIT!!!"));
}


