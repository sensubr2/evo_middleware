/*****************************************************************************
*  Copyright (c) 2010       : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :MHC SDLM Client
*  Task/Module Name    :MHC SDLm Module Event Handler
*  File Name           :sdlm_module_handler.h
*  Author              :Prabahar Karnamaharajan
*  Originated          :21/08/2016
*
*  Description         :Module Event Handler for MHC SDLM Client Component.
*
******************************************************************************/

#ifndef __INC_SDLM_MODULE_HANDLER__
#define __INC_SDLM_MODULE_HANDLER__

#ifdef __cplusplus
extern "C" {
#endif

#include "sdlm_mhch_int.h"

#ifdef BUILD_UNIT_TEST
#define FLASH_PATH                        "/tmp/config/"
#else
#define FLASH_PATH                        "/mnt/flash/"
#endif

#define TEMP_FILEPATH "/tmp/"


#define SDLM_DIRECTORY_PERMISSIONS (0x0FFFU)
#define SDLM_CHMOD_PERMISSIONS     ((mode_t)((uint32_t)S_IRWXU | (uint32_t)S_IRWXG | (uint32_t)S_IRWXO ))


/*!
 *  \brief information of module
 */
typedef struct SDLM_MODULE_INFO_TAG
{
    uint32_t module_handle; /* unique module handle for each module from MHC */
    SDLM_API_DOWNLOAD_STATUS module_status; /* module status after download request */
}SDLM_MODULE_INFO;



/*!
 *  \brief structure of Payload for handling MHCH events, received from MHC
 */
typedef struct SDLM_MHCH_INT_MODULE_TAG
{
    MHC_API_NM_MODULE_INFO *nm_module_info;
    SDLM_MODULE_INFO *mod_info;
    USHORT  module_count;
    USHORT  app_table_index; /* contains the index of Application Info Module */
    BOOLEAN app_table_found;
    SDLM_PAIT_MODULE_STATUS  pait_module_info;
}SDLM_MHCH_INT_MODULE;


/*****************************************************************************
 *  Function Name : SDLM_Module_Handler_Init
 ****************************************************************************/
 /*!
 *  @brief          This function intialises the sdlm module handler(SDLM_PACKAGE_INFO)
 *
 *  \param[in]      none
 *  \param[in]      none
 *  @return         SDLM_INT_STATUS
 *
 *****************************************************************************/

SDLM_INT_STATUS SDLM_Module_Handler_Init();

void SDLM_mhch_HandleListenerModuleEvents(
                                                    MHC_API_EVENT  module_event,
                                                    SDLM_MHC_PAYLOAD_INFO    *payload,
                                                    MHC_API_HANDLE file_handle);
void SDLM_MHCH_AppContainerHandler(BOOLEAN handle_app_table);

/*****************************************************************************
 *  Function Name : SDLM_MHCH_RemoveFileOrDir
 ****************************************************************************/
 /*!
 *  @brief          This function removes the files/dir's
 *
 *  \param[in]      path - Path to be remove
 *  \param[in]      subLevlelsOnly - if this value true removes all files/dir's entries from
 *                  provided path else removes the file/dir.
 *  @return         SDLM_API_STATUS
 *
 *****************************************************************************/
SDLM_API_STATUS SDLM_MHCH_RemoveFileOrDir(const char* path, BOOLEAN subLevelsOnly);

/*****************************************************************************
 *  Function Name : SDLM_MHCH_RegisterWaitingRoomStatusHandler
 ****************************************************************************/
 /*!
 *  @brief          This function registers waiting room status handler with VWS NWM.
 *
 *  \param[in]      none
 *  \param[in]      none
 *  @return         SDLM_INT_STATUS
 *
 *****************************************************************************/
SDLM_INT_STATUS SDLM_MHCH_RegisterWaitingRoomStatusHandler();

/*****************************************************************************
 *  Function Name : SDLM_MHCH_NotifyWaitingRoomStatus
 ****************************************************************************/
 /*!
 *  @brief          This function notify waiting room status to sdlm_service over dbus.
 *
 *  \param[in]      none
 *  \param[in]      none
 *  @return         SDLM_INT_STATUS
 *
 *****************************************************************************/
SDLM_INT_STATUS SDLM_MHCH_NotifyWaitingRoomStatus ();


#ifdef __cplusplus
}
#endif

#endif /* __INC_SDLM_MODULE_HANDLER__ */

