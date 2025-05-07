/*****************************************************************************
*  Copyright (c) 1996-1999  : NDS Ltd.
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  CORE 4.0
*  Task/Module Name    :  MHC
*  File Name           :  mhcmwif.h
*  Author              :  Ramesh babu P
*  Originated          :  17/12/2008
*
*  Description         :  Middle ware interface to MHC to collect modules
*
*
******************************************************************************/

#ifndef MHCMWIF_H_INCLUDED
#define MHCMWIF_H_INCLUDED

#define MHC_TABLE_ENABLED           (OK)
#define MAX_MHC_ENABLED             (0xDB10)

#define MHC_TABLE_DISABLED          (OK)
#define MHC_TABLE_NOT_ENABLED       (0xDB11)

#define MHC_INVALID_VERSION_NUMBER  (0xFF)
#define MHC_SUBTABLE_ALREADY_EXIST  (0xDB12)

#define MHC_INVALID_XCONNECTION     (0xDB13)


#define MHC_OPEN_FILTER_MODE_NONE                                    (0x0)
#define MHC_OPEN_FILTER_MODE_ALL_MODULES                             (0x1)
#define MHC_OPEN_FILTER_MODE_ALL_MODULES_EXCEPT_MODULE_0             (0x2)


typedef enum _MHC_SECTION_COLLECTION_STATUS_
{
    MHC_SECTION_ACQUIRED,
    MHC_SECTION_VERSION_UNCHANGED

}MHC_SECTION_COLLECTION_STATUS;

typedef enum _XCONNSTATE
{
    XCONN_STATE_START,         /*!< 0. Not to be used by client, It's
                                   only to validate the user input. */
    XCONN_STATE_CREATED,       /*!< 1. Media connection created. */
    XCONN_STATE_OPENED,        /*!< 2. Media connection opened. */
    XCONN_STATE_PREPARED,      /*!< 3. Media connection prepared. */
    XCONN_STATE_RUNNING,       /*!< 4. Media connection enters running state. */
    XCONN_STATE_STOPPED,       /*!< 5. Media connection stopped. */
    XCONN_STATE_FREED,         /*!< 6. Media connection freed. */
    XCONN_STATE_CLOSED,        /*!< 7. Media connection closed. */
    XCONN_STATE_SERVICE_START, /*!< 8. Media connection service start. */
    XCONN_STATE_SERVICE_STOP,  /*!< 9. Media connection service stop.  */
    XCONN_STATE_END            /*!< 10. Not to be used by client, It's
                                    only to validate the user input. */
} XCONNSTATE;

typedef void (*MHC_SECTION_LISTENER)(
                    ULONG  request_handle,
                    MHC_SECTION_COLLECTION_STATUS mhc_section_collection_status,
                    ULONG  user_tag,
                    void*  section_data,
                    USHORT section_length);

typedef void (*MHC_PMT_UPDATE)(
                            XCONNECTION     xconnection,
                            XCONNTYPE       xconn_type,
                            USHORT          pmt_data_length,
                            UBYTE *         pmt_data,
                            UBYTE           pmt_version );

typedef void (*MHC_XCONN_UPDATE)(
                            XCONNECTION     xconnection,
                            XCONNTYPE       xconn_type,
                            XCONNSTATE      new_state );

typedef struct _MHC_SECTION_ACQUISITION_PARAMS_
{
    MHC_SECTION_LISTENER    mhc_section_listener;
    ULONG                   xconnection;
    ULONG                   user_tag;
    USHORT                  module_id;
    USHORT                  pid;
    UBYTE                   table_id;
    UBYTE                   application_id;
    UBYTE                   version_number;
    ULONG                   open_filter_mode;
}MHC_SECTION_ACQUISITION_PARAMS;

/* ULive00789548 - To return proper value */
ULONG MHC_EnableModuleAcquisition(
            MHC_SECTION_ACQUISITION_PARAMS * acquisition_params,
            ULONG       *request_handle);

STATUS MHC_DisableModuleAcquisition (
                XCONNECTION     xconnection,
                ULONG           request_handle );

void MHC_FreeSectionMemory(void* section_data);

STATUS MHC_RegisterPMTCallback (
            MHC_PMT_UPDATE mhc_pmt_update );

STATUS MHC_RegisterXconnCallback (
            MHC_XCONN_UPDATE mhc_xconn_update );

#endif /* MHCMWIF_H_INCLUDED */

