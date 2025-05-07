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

#include "rf4ce_mw_adaptor.h"

#ifdef ENABLE_DEBUG
#include <iostream>
#endif

/* General includes */
#include "type.h"

/* API includes */
#include "apitype.h"

#include "ucos.h"

/* HDI includes */
#include "type.h"
#include "device.h"
#include "hditype.h"
#include "hdievent.h"
#include "hdiether.h"
#include "hdicore.h"
#include "hdidrive.h"


#ifdef CDI
#include "hdishim_common.h"
#include "hdishim_rf4ce.h"
#include "rf4cegenericrw.h"
#include "hdishim_genericrw.h"
#endif


/* SafeC includes */
#ifdef ENABLE_SAFEC_LIB_SUPPORT
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_str_lib.h"
#endif
#include "rf4ce_dbus_thread.h"
#include "rf4ce_mw_if.hpp"

/*#define ENABLE_DEBUG TODO: Has to be removed with proper DEBUG statements (CORE_DBG */

static SYSTEMUTIL_THR_Thread_t f_dbus_thread;

#define DBUS_RF4CE_OTA_THREAD "RF4CE_OTA_ADAPTOR"
#define DBUS_CONFIG_FILE "dbus.cfg"

DBus::BusDispatcher dispatcher;

static void Create_dbus_object(void);
static SYSTEM_STATUS Create_Dbus_Thread(void);

/*******************************************************************************
 *  Function Name : DBUS_RF4CE_Adaptor_init
 ******************************************************************************/
 /*!
 *  \brief          This function creates thread and register with DBC by providing listerner call back function
 *
 *  \param[in]    None.
 *
 *  \return         None.
 *
 *  \pre             None.
 *
 *  \post            None.
 *
 *  \note            For IB Profile.
 ******************************************************************************/
void DBUS_RF4CE_Adaptor_init(void)
{
    SYSTEM_STATUS status = SYSTEMUTIL_STATUS_FAILED;

    status = Create_Dbus_Thread();
#ifdef ENABLE_DEBUG
    std::cout << __FUNCTION__ << "::" << __LINE__ << ": Create_Dbus_Thread status:" << status << std::endl;
#endif
}



/*******************************************************************************
 *  Function Name : DBusThread
 ******************************************************************************/
 /*!
 *  \brief         This function creates the DBUS object; Starts server instance; Wait forever for any event;
 *
 *  \param[in]     payload.
 *
 *  \return        None.
 *
 *  \pre           None.
 *
 *  \post          None.
 *
 *  \note          For RF4CE Notification
 ******************************************************************************/

void *DBusThread(void *payload)
{
    RF4CEGenericServiceAdaptorInit();
}

/*******************************************************************************
 *  Function Name : Create_Dbus_Thread
 ******************************************************************************/
 /*!
 *  \brief         This function creates the DBUS Thread
 *
 *  \param[in]     None.
 *
 *  \return        status: System status ok if thread is created.
 *
 *  \pre           None.
 *
 *  \post          None.
 *
 *  \note          For RF4CE Notification
 ******************************************************************************/
static SYSTEM_STATUS Create_Dbus_Thread(void)
{
    SYSTEM_STATUS status = SYSTEMUTIL_STATUS_FAILED;

    if(SYSTEMUTIL_STATUS_OK != (status = SYSTEMUTIL_THR_Init()))
    {
#ifdef ENABLE_DEBUG

        std::cout << __FUNCTION__ << "::" << __LINE__ << ": DBUS SYSTEMUTIL_THR_Init() Failed.." << std::endl;
#endif
    }
    else if(SYSTEMUTIL_STATUS_OK != (status = SYSTEMUTIL_THR_InitThreadParamFromConfigFile(
                                          &f_dbus_thread,
                                          DBUS_CONFIG_FILE,
                                          DBUS_RF4CE_OTA_THREAD)))
    {
#ifdef ENABLE_DEBUG
        std::cout << __FUNCTION__ << "::" << __LINE__ << ": SYSTEMUTIL_THR_InitThreadParamFromConfigFile() Failed.." << std::endl;
#endif
    }
    else if(SYSTEMUTIL_STATUS_OK != (status = SYSTEMUTIL_THR_Create(
                                          &f_dbus_thread,
                                          DBUS_RF4CE_OTA_THREAD,
                                          DBusThread,
                                          NULL,
                                          NULL)))
    {
#ifdef ENABLE_DEBUG
        std::cout << __FUNCTION__ << "::" << __LINE__ << ": SYSTEMUTIL_THR_Create() Failed.." << std::endl;
#endif
    }
    else
    {
        status = SYSTEMUTIL_STATUS_OK;
#ifdef ENABLE_DEBUG
        std::cout << __FUNCTION__ << "::" << __LINE__ << ":DBUS SYSTEMUTIL_THR_Create() Succeeded.." << std::endl;
#endif
    }
    return status;
}

