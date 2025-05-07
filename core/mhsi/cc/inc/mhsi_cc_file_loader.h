/*****************************************************************************
*  Copyright (c) 2010  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Broadcast Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name      :MHSI
*  Task/Module Name  :File Loader
*  File Name         :mhsi_cc_file_loader.h
*  Author            :Pooja S
*  Originated        :19/04/10
*
*  Description       :API header file for MH.SI file loader component.
*                     It exposes all the deta structures and functions
*                     of file Loader
*
******************************************************************************/
#ifndef __INC_FL_INT_MHSI__
#define __INC_FL_INT_MHSI__

/*! \file mhsi_cc_fileloader.h
 *  \brief  Internal header file for MHSI component. It provides all the
 *          exposed data structures and interfaces from MHSI.
 */

/******************************************************************************
##############################################################
#               Defines of MHSI.                             #
##############################################################
******************************************************************************/

/* Invalid File Handle */
#define MHSI_INVALID_FILE_HANDLE                (0U)

#define MHSI_USE_CURRENT_LIST                   (1U)

#define MHSI_USE_NEW_LIST                       (2U)

#define MHSI_USE_INVALID_LIST                   (3U)

/******************************************************************************
##############################################################
#                               Enumerations Section.                         #
##############################################################
******************************************************************************/
/*! \ingroup mhsi_fl_internal_enums
 * @{
 */

typedef enum MHSI_CC_FILE_LOADER_COLLECTION_STATE_TAG
{
    MHSI_CC_FILE_LOADER_COLLECTION_STATE_START          = (0x00000000),
                                        /*!< 0. For validate the user input */

    MHSI_CC_FILE_LOADER_COLLECTION_STATE_NOT_STARTED            = (0x00000001),
                                        /*!< 1. File loader Collection Not started */
    MHSI_CC_FILE_LOADER_COLLECTION_STATE_STARTED                = (0x00000002),
                                        /*!< 2. File Loader Collection started */
    MHSI_CC_FILE_LOADER_COLLECTION_STATE_COMPLETED              = (0x00000003),
                                        /*!< 3. File Loader Collection completed */
    MHSI_CC_FILE_LOADER_COLLECTION_STATE_STOPPING               = (0x00000004),
                                        /*!< 4. File Loader Collection requested
                                         *   to Stop
                                         */
    MHSI_CC_FILE_LOADER_COLLECTION_STATE_STOPPING_CURRENT_LIST  = (0x00000005),
                                        /*!< 5. File Loader Collection is being
                                         *   stopped because, new list is given
                                         *   for collection
                                         */
    MHSI_CC_FILE_LOADER_COLLECTION_STATE_STOPPED_DUE_TO_UPDATE  = (0x00000006),
                                        /*!< 6. File Loader Collection Stopped
                                         *   because, new list is given for
                                         *   collection
                                         */
    MHSI_CC_FILE_LOADER_COLLECTION_STATE_STOPPED                = (0x00000007),
                                        /*!< 7. File Loader Collection Stopped */
    MHSI_CC_FILE_LOADER_COLLECTION_STATE_SUSPENDED              = (0x00000008),
                                        /*!< 8. File Loader Collection suspended
                                         *   because of file collection failure,
                                         *   it will be resumed when data
                                         *   collection possible comes
                                         */

    MHSI_CC_FILE_LOADER_COLLECTION_STATE_FAILED                 = (0x00000009),
                                        /*!< 9. File Loader collection failed.
                                         *   This is notified even if some of
                                         *   the files fails or all the fails
                                         *   This will nto be sent if all the
                                         *   files are acquired. This will
                                         *   notified to the client when the
                                         *   failed files will be re-tried for
                                         *   the acquisition
                                         */

    MHSI_CC_FILE_LOADER_COLLECTION_STATE_WAITING_FOR_CANCELLATION  = (0x0000000A),
                                         /*!< 0xA. File Loader is waiting for
                                          *   cancelled notification for all the files which 
                                          *   are requested for cancelling.
                                          */

    MHSI_CC_FILE_LOADER_COLLECTION_STATE_END                    = (0xFFFFFFFF)
                                         /*!< . For validate the user input */

}MHSI_CC_FILE_LOADER_COLLECTION_STATE;

typedef enum MHSI_COLLECTION_TYPE_TAG
{
    MHSI_COLLECTION_BASED_ON_START              = (0x00000000),
                                                /*!< 0. For validate the user input */


    MHSI_COLLECTION_BASED_ON_SEGMENT            = (0x00000001),
                                                /*!< 1. Request segmentwise */
    MHSI_COLLECTION_BASED_ON_NUMBER_OF_FILES    = (0x00000002),
                                                /*!< 2.Request "N" number of files at a time */

    MHSI_COLLECTION_BASED_ON_END                = (0xFFFFFFFF)
                                                /*!< 0. For validate the user input */

}MHSI_COLLECTION_TYPE;

/*! @} */

/******************************************************************************
##############################################################
#                                 Data Structures.                            #
##############################################################
******************************************************************************/
/*! \ingroup mhsi_fl_internal_structs
  * @{
  */

typedef void (*MHSI_CC_FILE_LOADER_STATE_CHANGE_CALLBACK)(
                            MHSI_LIST_INFO* mhsi_list_info,
                          MHSI_CC_FILE_LOADER_COLLECTION_STATE collection_status);

typedef void (*MHSI_CC_FILE_LOADER_FILE_COLLECTION_CALLBACK)(
                            const MHSI_LIST_INFO* mhsi_list_info,
                            MHSI_CC_FL_FILE_INFO* file_collection_ptr);


/*!
 *  \brief – File loader state changed
 */
typedef struct MHSI_CC_FILE_LOADER_STATE_CHANGED_PL_TAG
{
    void* mhsi_list_info;
    MHSI_CC_FILE_LOADER_COLLECTION_STATE file_loader_state;
}MHSI_CC_FILE_LOADER_STATE_CHANGED_PL;

typedef struct MHSI_COLLECTION_CONFIG_PARAMS_TAG
{
    MHSI_COLLECTION_TYPE                            mhsi_collection_type;
    uint32_t                                        max_num_files_for_acquisition;
    MHSI_CC_FILE_LOADER_STATE_CHANGE_CALLBACK       mhsi_cc_file_state_callbk;
    MHSI_CC_FILE_LOADER_FILE_COLLECTION_CALLBACK    mhsi_cc_file_collection_state_callbk;
    bool                                            mhsi_immediate_acquisition_retrial;
} MHSI_COLLECTION_CONFIG_PARAMS;

typedef struct MHSI_FILE_LOADER_LIST_INFO_TAG
{
    MHSI_LIST_INFO                                  *current_mhsi_list_ptr;
    MHSI_LIST_INFO                                  *update_mhsi_list_ptr;
    MHSI_CC_FILE_LOADER_COLLECTION_STATE            current_file_collection_state;
    MHSI_COLLECTION_CONFIG_PARAMS                   current_list_cfg_params;
    MHSI_COLLECTION_CONFIG_PARAMS                   new_list_cfg_params;
    /* Remove Below Ones */
}MHSI_FILE_LOADER_LIST_INFO;

/*! @} */


/*!
******************************************************************************
##############################################################
#                               extern Variables.                          #
##############################################################
******************************************************************************/
/*! \ingroup
 * @{
 */

/* MHSI file information will be pushed into this stack in initialisation and
 * it will be poped when new file is found in directory file and added to file list.
 * when the file is deleted it will be pushed back to this stack */
extern MHSI_STACK g_free_mhsi_file_collection_info;

/*! @} */

/******************************************************************************
##############################################################
#                               Function prototypes.                          #
##############################################################
******************************************************************************/
/*! \ingroup mhsi_internal_functions
 * @{
 */

/*****************************************************************************/
/*                     MHSI GENERIC INTERFACES                        */
/*****************************************************************************/

void MHSI_CC_fileloader_Reset(void);

MHSI_INT_STATUS MHSI_CC_fileloader_StartFilesAcquisition(
                        const MHSI_LIST_INFO*                mhsi_list,
                        const MHSI_COLLECTION_CONFIG_PARAMS* collection_config_params);

MHSI_INT_STATUS MHSI_CC_fileloader_StopFilesAcquisition(
                        const MHSI_LIST_INFO* list,
                        bool                  is_source_stopped);

MHSI_INT_STATUS MHSI_CC_fileloader_ResumeFileAcquisition(void);

MHSI_INT_STATUS MHSI_CC_fileloader_FileAcquired(
                        void * event_payload);

MHSI_INT_STATUS MHSI_CC_fileloader_FileAcquisitionFailed(
                        void* event_payload);

MHSI_INT_STATUS MHSI_CC_fileloader_FileAcquisitionCancelled(
                        void *event_payload);

MHSI_INT_STATUS MHSI_CC_fileloader_StopAllModifiedFileAcquisition(
                            const MHSI_LIST_INFO *list,
                            const MHSI_LIST_INFO *new_list);

/*! @} */

#endif /* __INC_FL_INT_MHSI__ */
