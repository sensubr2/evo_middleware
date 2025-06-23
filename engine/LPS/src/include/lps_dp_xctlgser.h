/*******************************************************************************
 *            Copyright (c) 2013       : NDS - NDS is now CISCO                *
 *                                                                             *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              *
 *******************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       *
 * without whose prior written permission its contents must not be published,  *
 * adapted or reproduced in any form or disclosed or issued to any third party.*
 *******************************************************************************/

/*! \file lps_xctlgser.h
 *  \brief LPS CATALOG SERVICES.
 *
 *  Interfaces to LPS internal modules for accessing xcatalog services
 *
 *  $$Author: $
 *
 */

#ifndef _LPS_XCTLGSER_H
#define _LPS_XCTLGSER_H


/*******************************************************************************
 *                               Includes                                       *
 *******************************************************************************/


/*******************************************************************************
 *                               Defines                                       *
 *******************************************************************************/
#define     _in_
#define     _out_
#define     _in_out_

 /* XTV Catalog name's */
#define XTV_SIM_CATALOG_GENERAL             "GENERAL"
#define XTV_SIM_CATALOG_FILTER              "FILTER"
#define XTV_SIM_CATALOG_REVIEW_BUFFER       "REVIEW BUFFER"
#define XTV_SIM_CATALOG_BOOKED_PROGRAMS     "BOOKED PROGRAMS"
#define XTV_SIM_CATALOG_HIDDEN              "HIDDEN"
#define XTV_SIM_CATALOG_RECORDED            "RECORDED"

#define INVALID_SLOT_NUMBER         (0xFF)
#define CONTENT_BIT_IS_PPV_FLAG (0x80)

/*******************************************************************************
 *                            Typedefs                                         *
 ***************************************************************************** */

/*******************************************************************************
 *                            Typedef enumerations                             *
 ***************************************************************************** */

 typedef enum
     _XTV_EVENT_RECORD_NOTIFICATION_TYPE
     {
         XTV_EVENT_RECORD_NOTIFICATION_TYPE_RECORD_START     = 1,
         XTV_EVENT_RECORD_NOTIFICATION_TYPE_RECORD_STOP      = 2,
         XTV_EVENT_RECORD_NOTIFICATION_TYPE_RECORD_FAIL      = 3

     } XTV_EVENT_RECORD_NOTIFICATION_TYPE;

 typedef enum
     _XTV_EVENT_REMIND_STATUS
     {
         XTV_EVENT_REMIND_STATUS_UNKNOWN             = 0,
         XTV_EVENT_REMIND_STATUS_REMIND              = 1,
         XTV_EVENT_REMIND_STATUS_REMINDED            = 2
     } XTV_EVENT_REMIND_STATUS;

 typedef enum
     _EVENT_NOTIFICATION_ID
     {
         UNKNOWN_EVENT_NOTIFICATION_ID       = 0,
         BOOKED_EVENT_NOTIFICATION_ID        = 1,
         CANCELED_EVENT_NOTIFICATION_ID      = 2,
         UPDATED_EVENT_NOTIFICATION_ID       = 3
     } EVENT_NOTIFICATION_ID;
 typedef enum
     _XTV_EVENT_STATUS
     {
         XTV_EVENT_STATUS_UNKNOWN                    = 0,
         XTV_EVENT_STATUS_CANCELED                   = 1,
         XTV_EVENT_STATUS_BOOKED                     = 2,
         XTV_EVENT_STATUS_DISAPPEARED                = 3,
         XTV_EVENT_STATUS_LIVE                       = 4
     } XTV_EVENT_STATUS;

 /*******************************************************************************
 *                            Typedef Structures                               *
 ***************************************************************************** */
 typedef struct
     _XTV_PRIVATE_DATA_ITEM_DESC
     {
         UBYTE   item_id;
         USHORT  item_size;
     }XTV_PRIVATE_DATA_ITEM_DESC;

 typedef struct
     _REVIEW_BUFFER_EVENT_BOOKING_INFO
     {
         XBOOL                           booked_rb_event;
         XCATALOG_SAVE_FROM_RB_EXTENT    booked_rb_event_state;
     } REVIEW_BUFFER_EVENT_BOOKING_INFO;

 typedef struct
     _XTV_EVENT_AUTO_TUNE_TIMER_INFO
     {
         LOCATOR         xtv_event_locator       ;
         TIMEUTIL_TIMER  timer                   ;
         XBOOL           valid_program           ;
     } XTV_EVENT_AUTO_TUNE_TIMER_INFO;

 typedef struct
     _XTV_EVENT_REMIND_NOTIFY_INFO
     {
         XPROGHANDLE     xtv_prog_handle;
         UBYTE           valid_program;
         ULONG           program_id;
     }XTV_EVENT_REMIND_NOTIFY_INFO;


/*******************************************************************************
 *                          Public Function Prototypes                         *
 ***************************************************************************** */

 /****************************************************************************************/
 /* Function: LPSXCTLGSER_InitGlobals                                                    */
 /*                                                                                      */
 /* Description: Function To Initialize Unitialized global variables                     */
 /*                                                                                      */
 /* Returns:                                                                             */
 /*                                                                                      */
 /*Parameters:                                                                           */
 /*                                                                                      */
 /****************************************************************************************/
 void
     LPSXCTLGSER_InitGlobals(void);

 void UpdateNextReminderEvent(void);

 /*********************************************************************/
 /* Function: LPSXCTLGSER_OpenGeneralCatalogs                          */
 /*                                                                   */
 /* Description:                                                      */
 /*                                                                   */
 /* Returns:                                                          */
 /*   XSTATUS            :                                            */
 /*                      :                                            */
 /* Parameters:                                                       */
 /*********************************************************************/
 XSTATUS
     LPSXCTLGSER_OpenGeneralCatalogs(void);

 /*********************************************************************/
 /* Function: LPSXCTLGSER_OpenPVRCatalogs                            */
 /*                                                                   */
 /* Description:                                                      */
 /*                                                                   */
 /* Returns:                                                          */
 /*   XSTATUS            :                                            */
 /*                      :                                            */
 /* Parameters:                                                       */
 /*********************************************************************/
 XSTATUS
     LPSXCTLGSER_OpenPVRCatalogs(void);

 /*********************************************************************/
 /* Function: LPSXCTLGSER_CloseAllCatalogs                            */
 /*                                                                   */
 /* Description:                                                      */
 /*                                                                   */
 /* Returns:                                                          */
 /*   XSTATUS            :                                            */
 /*                      :                                            */
 /* Parameters:                                                       */
 /*********************************************************************/
 XSTATUS
     LPSXCTLGSER_CloseAllCatalogs(void);

 /* General XTV catalog view */
 /*********************************************************************/
 /* Function: LPSXCTLGSER_OpenXTVGeneralCatalog                            */
 /*                                                                   */
 /* Description:                                                      */
 /*                                                                   */
 /* Returns:                                                          */
 /*   XSTATUS            :                                            */
 /*                      :                                            */
 /* Parameters:                                                       */
 /*********************************************************************/
 XSTATUS
     LPSXCTLGSER_OpenXTVGeneralCatalog(void);

 /*********************************************************************/
 /* Function: LPSXCTLGSER_GetXTVGeneralCatalogHandle                       */
 /*                                                                   */
 /* Description:                                                      */
 /*                                                                   */
 /* Returns:                                                          */
 /*   XSTATUS            :                                            */
 /*                      :                                            */
 /* Parameters:                                                       */
 /*********************************************************************/
 XCATHANDLE
     LPSXCTLGSER_GetXTVGeneralCatalogHandle(void);

 /*********************************************************************/
 /* Function: LPSXCTLGSER_CloseXTVGeneralCatalog                           */
 /*                                                                   */
 /* Description:                                                      */
 /*                                                                   */
 /* Returns:                                                          */
 /*   XSTATUS            :                                            */
 /*                      :                                            */
 /* Parameters:                                                       */
 /*********************************************************************/
 XSTATUS
     LPSXCTLGSER_CloseXTVGeneralCatalog(void);

 /* Filterable XTV catalog view */
 /*********************************************************************/
 /* Function: LPSXCTLGSER_OpenXTVFilterCatalog                             */
 /*                                                                   */
 /* Description:                                                      */
 /*                                                                   */
 /* Returns:                                                          */
 /*   XSTATUS            :                                            */
 /*                      :                                            */
 /* Parameters:                                                       */
 /*********************************************************************/
 XSTATUS
     LPSXCTLGSER_OpenXTVFilterCatalog(void);

 /*********************************************************************/
 /* Function: LPSXCTLGSER_GetXTVFilterCatalogHandle                        */
 /*                                                                   */
 /* Description:                                                      */
 /*                                                                   */
 /* Returns:                                                          */
 /*   XSTATUS            :                                            */
 /*                      :                                            */
 /* Parameters:                                                       */
 /*********************************************************************/
 XCATHANDLE
     LPSXCTLGSER_GetXTVFilterCatalogHandle(void);

 /*********************************************************************/
 /* Function: LPSXCTLGSER_CloseXTVFilterCatalog                            */
 /*                                                                   */
 /* Description:                                                      */
 /*                                                                   */
 /* Returns:                                                          */
 /*   XSTATUS            :                                            */
 /*                      :                                            */
 /* Parameters:                                                       */
 /*********************************************************************/
 XSTATUS
     LPSXCTLGSER_CloseXTVFilterCatalog(void);

 /* Review Buffer XTV catalog view */
 /*********************************************************************/
 /* Function: LPSXCTLGSER_OpenXTVReviewBufferCatalog                       */
 /*                                                                   */
 /* Description:                                                      */
 /*                                                                   */
 /* Returns:                                                          */
 /*   XSTATUS            :                                            */
 /*                      :                                            */
 /* Parameters:                                                       */
 /*********************************************************************/
 XSTATUS
     LPSXCTLGSER_OpenXTVReviewBufferCatalog(void);

 /*********************************************************************/
 /* Function: LPSXCTLGSER_GetXTVReviewBufferCatalogHandle                  */
 /*                                                                   */
 /* Description:                                                      */
 /*                                                                   */
 /* Returns:                                                          */
 /*   XSTATUS            :                                            */
 /*                      :                                            */
 /* Parameters:                                                       */
 /*********************************************************************/
 XCATHANDLE
     LPSXCTLGSER_GetXTVReviewBufferCatalogHandle(void);

 /*********************************************************************/
 /* Function: LPSXCTLGSER_CloseXTVReviewBufferCatalog                      */
 /*                                                                   */
 /* Description:                                                      */
 /*                                                                   */
 /* Returns:                                                          */
 /*   XSTATUS            :                                            */
 /*                      :                                            */
 /* Parameters:                                                       */
 /*********************************************************************/
 XSTATUS
     LPSXCTLGSER_CloseXTVReviewBufferCatalog(void);

 /* Basic catalog view operations */
 /*********************************************************************/
 /* Function: LPSXCTLGSER_LockXTVCatalog                                   */
 /*                                                                   */
 /* Description:                                                      */
 /*                                                                   */
 /* Returns:                                                          */
 /*   XSTATUS            :                                            */
 /*                      :                                            */
 /* Parameters:                                                       */
 /*********************************************************************/
 XSTATUS
     LPSXCTLGSER_LockXTVCatalog(_in_ XCATHANDLE catlog_handle);

 /*********************************************************************/
 /* Function: LPSXCTLGSER_UnLockXTVCatalog                                 */
 /*                                                                   */
 /* Description:                                                      */
 /*                                                                   */
 /* Returns:                                                          */
 /*   XSTATUS            :                                            */
 /*                      :                                            */
 /* Parameters:                                                       */
 /*********************************************************************/
 XSTATUS
     LPSXCTLGSER_UnLockXTVCatalog(_in_ XCATHANDLE catlog_handle);

 /*********************************************************************/
 /* Function: LPSXCTLGSER_SetXTVCatalogClientId                            */
 /*                                                                   */
 /* Description:                                                      */
 /*                                                                   */
 /* Returns:                                                          */
 /*   XSTATUS            :                                            */
 /*                      :                                            */
 /* Parameters:                                                       */
 /*********************************************************************/
 XSTATUS
     LPSXCTLGSER_SetXTVCatalogClientId(_in_ XCATHANDLE catlog_handle,
         _in_ XCLIENT_ID catalog_client_id);

 /*********************************************************************/
 /* Function: LPSXCTLGSER_GetXTVCatalogClientId                            */
 /*                                                                   */
 /* Description:                                                      */
 /*                                                                   */
 /* Returns:                                                          */
 /*   XSTATUS            :                                            */
 /*                      :                                            */
 /* Parameters:                                                       */
 /*********************************************************************/
 XSTATUS
     LPSXCTLGSER_GetXTVCatalogClientId(_in_ XCATHANDLE catlog_handle,
         _in_out_ XCLIENT_ID *catalog_client_id);

 /*********************************************************************/
 /* Function: LPSXCTLGSER_SetXTVCatalogFilterAndSort                       */
 /*                                                                   */
 /* Description:                                                      */
 /*                                                                   */
 /* Returns:                                                          */
 /*   XSTATUS            :                                            */
 /*                      :                                            */
 /* Parameters:                                                       */
 /*********************************************************************/
 XSTATUS
     LPSXCTLGSER_SetXTVCatalogFilterAndSort(_in_ XCATHANDLE catlog_handle,
         _in_ XFILTER_FUNC_TYPE catalog_filter, _in_ XSORT_FUNC_TYPE catalog_sort);

 /*********************************************************************/
 /* Function: LPSXCTLGSER_XTVCatalogDeleteAllItems                         */
 /*                                                                   */
 /* Description:                                                      */
 /*                                                                   */
 /* Returns:                                                          */
 /*   XSTATUS            :                                            */
 /*                      :                                            */
 /* Parameters:                                                       */
 /*********************************************************************/
 XSTATUS
     LPSXCTLGSER_XTVCatalogDeleteAllItems(_in_ XCATHANDLE catlog_handle);


 /*********************************************************************/
 /* Function: LPSXCTLGSER_OpenXTVEventList                                 */
 /*                                                                   */
 /* Description:                                                      */
 /*                                                                   */
 /* Returns:                                                          */
 /*   XSTATUS            :                                            */
 /*                      :                                            */
 /* Parameters:                                                       */
 /*********************************************************************/
 XSTATUS
     LPSXCTLGSER_OpenXTVEventList(_in_ XCATHANDLE catalog_handle,
         _in_ XSORT_FUNC_TYPE event_list_sort, _out_ XPROGHANDLE *program_handle);

 /*********************************************************************/
 /* Function: LPSXCTLGSER_GetXTVEventListSize                              */
 /*                                                                   */
 /* Description:                                                      */
 /*                                                                   */
 /* Returns:                                                          */
 /*   XSTATUS            :                                            */
 /*                      :                                            */
 /* Parameters:                                                       */
 /*********************************************************************/
 XSTATUS
     LPSXCTLGSER_GetXTVEventListSize(_in_ XCATHANDLE catlog_handle,
         _out_ XULONG *event_list_size);

 /*********************************************************************/
 /* Function: LPSXCTLGSER_GetXTVEventListIndexedProgramHandler             */
 /*                                                                   */
 /* Description:                                                      */
 /*                                                                   */
 /* Returns:                                                          */
 /*   XSTATUS            :                                            */
 /*                      :                                            */
 /* Parameters:                                                       */
 /*********************************************************************/
 XSTATUS
     LPSXCTLGSER_GetXTVEventListIndexedProgramHandler(_in_ XCATHANDLE catlog_handle,
         _in_ XULONG event_list_index, _out_ XPROGHANDLE *program_handle);

 /*********************************************************************/
 /* Function: LPSXCTLGSER_GetXTVEventListNextProgramHandler                */
 /*                                                                   */
 /* Description:                                                      */
 /*                                                                   */
 /* Returns:                                                          */
 /*   XSTATUS            :                                            */
 /*                      :                                            */
 /* Parameters:                                                       */
 /*********************************************************************/
 XSTATUS
     LPSXCTLGSER_GetXTVEventListNextProgramHandler(_in_ XCATHANDLE catlog_handle,
         _in_ XPROGHANDLE current_program_handle,
         _out_ XPROGHANDLE *next_program_handle);

 /*********************************************************************/
 /* Function: LPSXCTLGSER_GetXTVEventListPreviousProgramHandler            */
 /*                                                                   */
 /* Description:                                                      */
 /*                                                                   */
 /* Returns:                                                          */
 /*   XSTATUS            :                                            */
 /*                      :                                            */
 /* Parameters:                                                       */
 /*********************************************************************/
 XSTATUS
     LPSXCTLGSER_GetXTVEventListPreviousProgramHandler(_in_ XCATHANDLE catlog_handle,
         _in_ XPROGHANDLE current_program_handle,
         _out_ XPROGHANDLE *previous_program_handle);

 /*********************************************************************/
 /* Function: LPSXCTLGSER_GetXTVEventProgramHandler                        */
 /*                                                                   */
 /* Description:                                                      */
 /*                                                                   */
 /* Returns:                                                          */
 /*   XSTATUS            :                                            */
 /*                      :                                            */
 /* Parameters:                                                       */
 /*********************************************************************/
 XSTATUS
     LPSXCTLGSER_GetXTVEventProgramHandler(_in_ XCATHANDLE catlog_handle,
         _in_ LOCATOR *event_locator, _out_ XPROGHANDLE *program_handle);

 /*********************************************************************/
 /* Function: LPSXCTLGSER_FreeXTVEventProgramHandler                       */
 /*                                                                   */
 /* Description:                                                      */
 /*                                                                   */
 /* Returns:                                                          */
 /*   XSTATUS            :                                            */
 /*                      :                                            */
 /* Parameters:                                                       */
 /*********************************************************************/
 XSTATUS
     LPSXCTLGSER_FreeXTVEventProgramHandler(_in_ XCATHANDLE catlog_handle,
         _in_out_ XPROGHANDLE *program_handle);


 /* XTV Scheduler Event properties */
 /*********************************************************************/
 /* Function: LPSXCTLGSER_GetXTVEventLocator                               */
 /*                                                                   */
 /* Description:                                                      */
 /*                                                                   */
 /* Returns:                                                          */
 /*   XSTATUS            :                                            */
 /*                      :                                            */
 /* Parameters:                                                       */
 /*********************************************************************/
 XSTATUS
     LPSXCTLGSER_GetXTVEventLocator(_in_ XCATHANDLE catalog_handle,
         _in_ XPROGHANDLE program_handle, _out_ LOCATOR *xtv_locator);

 /*********************************************************************/
 /* Function: LPSXCTLGSER_GetXTVEventStartTime                             */
 /*                                                                   */
 /* Description:                                                      */
 /*                                                                   */
 /* Returns:                                                          */
 /*   XSTATUS            :                                            */
 /*                      :                                            */
 /* Parameters:                                                       */
 /*********************************************************************/
 XSTATUS
     LPSXCTLGSER_GetXTVEventStartTime(_in_ XCATHANDLE catalog_handle,
         _in_ XPROGHANDLE program_handle, _out_ XULONG *start_time);

 /*********************************************************************/
 /* Function: LPSXCTLGSER_GetXTVEventDuration                              */
 /*                                                                   */
 /* Description:                                                      */
 /*                                                                   */
 /* Returns:                                                          */
 /*   XSTATUS            :                                            */
 /*                      :                                            */
 /* Parameters:                                                       */
 /*********************************************************************/
 XSTATUS
     LPSXCTLGSER_GetXTVEventDuration(_in_ XCATHANDLE catalog_handle,
         _in_ XPROGHANDLE program_handle, _out_ XULONG *duration);

 /*********************************************************************/
 /* Function: LPSXCTLGSER_GetXTVEventRecordStatus                          */
 /*                                                                   */
 /* Description:                                                      */
 /*                                                                   */
 /* Returns:                                                          */
 /*   XSTATUS            :                                            */
 /*                      :                                            */
 /* Parameters:                                                       */
 /*********************************************************************/
 XSTATUS
     LPSXCTLGSER_GetXTVEventRecordStatus(_in_ XCATHANDLE catalog_handle,
         _in_ XPROGHANDLE program_handle,
         _out_ XTV_EVENT_RECORD_STATUS *record_status);

 /*********************************************************************/
 /* Function: LPSXCTLGSER_GetXTVEventRemindStatus                          */
 /*                                                                   */
 /* Description:                                                      */
 /*                                                                   */
 /* Returns:                                                          */
 /*   XSTATUS            :                                            */
 /*                      :                                            */
 /* Parameters:                                                       */
 /*********************************************************************/
 XSTATUS
     LPSXCTLGSER_GetXTVEventRemindStatus(_in_ ULONG prog_id,
         _out_ XTV_EVENT_REMIND_STATUS *remind_status);

 /*********************************************************************/
 /* Function: LPSXCTLGSER_GetXTVEventName                                  */
 /*                                                                   */
 /* Description:                                                      */
 /*                                                                   */
 /* Returns:                                                          */
 /*   XSTATUS            :                                            */
 /*                      :                                            */
 /* Parameters:                                                       */
 /*********************************************************************/
 XSTATUS
     LPSXCTLGSER_GetXTVEventName(_in_ XCATHANDLE catalog_handle,
         _in_ XPROGHANDLE program_handle, _out_ XUCHAR *event_name,
         _out_ XUSHORT * length);

 /*********************************************************************/
 /* Function: LPSXCTLGSER_SetXTVEventName                                  */
 /*                                                                   */
 /* Description:                                                      */
 /*                                                                   */
 /* Returns:                                                          */
 /*   XSTATUS            :                                            */
 /*                      :                                            */
 /* Parameters:                                                       */
 /*********************************************************************/
 XSTATUS
     LPSXCTLGSER_SetXTVEventName(_in_ XCATHANDLE catalog_handle,
         _in_ XPROGHANDLE program_handle, _in_ XUCHAR *event_name,
         _in_ XULONG length);

 /*********************************************************************/
 /* Function: LPSXCTLGSER_GetOPPVIdentifier                                */
 /*                                                                   */
 /* Description:                                                      */
 /*                                                                   */
 /* Returns:                                                          */
 /*   XSTATUS            :                                            */
 /*                      :                                            */
 /* Parameters:                                                       */
 /*********************************************************************/
 XSTATUS
     LPSXCTLGSER_GetOPPVIdentifier(_in_ XCATHANDLE catalog_handle,
             _in_ XPROGHANDLE program_handle, _in_ USHORT length, _out_ UBYTE *content_id);

 /*********************************************************************/
 /* Function: LPSXCTLGSER_SetOPPVIdentifier                                */
 /*                                                                   */
 /* Description:                                                      */
 /*                                                                   */
 /* Returns:                                                          */
 /*   XSTATUS            :                                            */
 /*                      :                                            */
 /* Parameters:                                                       */
 /*********************************************************************/
XSTATUS LPSXCTLGSER_SetOPPVIdentifier(_in_ ULONG prog_id,
                                      _in_ USHORT length,
                                      _in_ UBYTE *content_id);

 /*********************************************************************/
 /* Function: LPSXCTLGSER_GetXTVEventRating                                */
 /*                                                                   */
 /* Description:                                                      */
 /*                                                                   */
 /* Returns:                                                          */
 /*   XSTATUS            :                                            */
 /*                      :                                            */
 /* Parameters:                                                       */
 /*********************************************************************/
 XSTATUS
     LPSXCTLGSER_GetXTVEventRating(_in_ XCATHANDLE catalog_handle,
         _in_ XPROGHANDLE program_handle, _in_ XUCHAR *rating);

 /*********************************************************************/
 /* Function: LPSXCTLGSER_GetXTVEventGenere                                */
 /*                                                                   */
 /* Description:                                                      */
 /*                                                                   */
 /* Returns:                                                          */
 /*   XSTATUS            :                                            */
 /*                      :                                            */
 /* Parameters:                                                       */
 /*********************************************************************/
 XSTATUS
     LPSXCTLGSER_GetXTVEventGenere(_in_ XCATHANDLE catalog_handle,
         _in_ XPROGHANDLE program_handle, _in_ XUCHAR *genere);

 /*********************************************************************/
 /* Function: LPSXCTLGSER_GetXTVEventRecordStartTime                       */
 /*                                                                   */
 /* Description:                                                      */
 /*                                                                   */
 /* Returns:                                                          */
 /*   XSTATUS            :                                            */
 /*                      :                                            */
 /* Parameters:                                                       */
 /*********************************************************************/
 XSTATUS
     LPSXCTLGSER_GetXTVEventRecordStartTime(_in_ XCATHANDLE catalog_handle,
         _in_ XPROGHANDLE program_handle, _out_ XULONG *record_start_time);

 /*********************************************************************/
 /* Function: LPSXCTLGSER_GetXTVEventScheduledRecordStartOffset            */
 /*                                                                   */
 /* ULive00669646 : API to get the current event record start offset  */
 /*   including the guard time in the current xconnection record file */
 /*                                                                   */
 /* Returns:                                                          */
 /* XSTATUS:                                                         */
 /*                                                                   */
 /* Parameters:                                                       */
 /*********************************************************************/
 XSTATUS
     LPSXCTLGSER_GetXTVEventRecordStartGuardTimeOffset(_in_ XCATHANDLE catalog_handle,
       _in_ XPROGHANDLE program_handle, _out_ XULONG *event_record_start_gt_offset);

 /*********************************************************************/
 /* Function: LPSXCTLGSER_GetXTVEventRecordDuration                        */
 /*                                                                   */
 /* Description:                                                      */
 /*                                                                   */
 /* Returns:                                                          */
 /*   XSTATUS            :                                            */
 /*                      :                                            */
 /* Parameters:                                                       */
 /*********************************************************************/
 XSTATUS
     LPSXCTLGSER_GetXTVEventRecordDuration(_in_ XCATHANDLE catalog_handle,
         _in_ XPROGHANDLE program_handle, _out_ XULONG *record_duration);

 /*********************************************************************/
 /* Function: LPSXCTLGSER_GetXTVEventViewedStatus                          */
 /*                                                                   */
 /* Description:                                                      */
 /*                                                                   */
 /* Returns:                                                          */
 /*   XSTATUS            :                                            */
 /*                      :                                            */
 /* Parameters:                                                       */
 /*********************************************************************/
 XSTATUS
     LPSXCTLGSER_GetXTVEventViewedStatus(_in_ XCATHANDLE catalog_handle,
         _in_ XPROGHANDLE program_handle, _out_ XBOOL *viewed_status);

 /*********************************************************************/
 /* Function     :  LPSXCTLGSER_setXTVEventFullyViewedStatus               */
 /*                                                                   */
 /* Description  :  Sets the value of Fully viewed property           */
 /*                 (E_XCATALOG_PROP_IS_FULLY_VIEWED)of RecordedEvent */
 /*                                                                   */
 /* Returns      :  XSTATUS_OK - succesfull,                          */
 /*                 XSTATUS_ERROR -Otherwise Error value              */
 /*                                                                   */
 /* Parameters:                                                       */
 /*           _in_ XCATHANDLE - Handle for the Catalog                */
 /*           _in_ XPROGHANDLE- Handle for the Item in the catalog    */
 /*           _in_ XBOOL      - Bool value of property                */
 /*********************************************************************/
 XSTATUS
     LPSXCTLGSER_SetXTVEventFullyViewedStatus(_in_ XCATHANDLE catalog_handle,
         _in_ XPROGHANDLE program_handle, _in_ XBOOL fully_viewed_status);

 /*********************************************************************/
 /* Function: LPSXCTLGSER_GetXTVEventPlayBackStatus                        */
 /*                                                                   */
 /* Description:                                                      */
 /*                                                                   */
 /* Returns:                                                          */
 /*   XSTATUS            :                                            */
 /*                      :                                            */
 /* Parameters:                                                       */
 /*********************************************************************/
 XSTATUS
     LPSXCTLGSER_GetXTVEventPlayBackStatus(_in_ XCATHANDLE catalog_handle,
         _in_ XPROGHANDLE program_handle, _out_ XBOOL *play_back_status);

 /*********************************************************************/
 /* Function: LPSXCTLGSER_GetXTVEventPlayBackPosition                      */
 /*                                                                   */
 /* Description:                                                      */
 /*                                                                   */
 /* Returns:                                                          */
 /*   XSTATUS            :                                            */
 /*                      :                                            */
 /* Parameters:                                                       */
 /*********************************************************************/
 XSTATUS
     LPSXCTLGSER_GetXTVEventPlayBackPosition(_in_ XCATHANDLE catalog_handle,
         _in_ XPROGHANDLE program_handle, _out_ XULONG *play_back_status);

 /*********************************************************************/
 /* Function: LPSXCTLGSER_GetXTVEventBookingType                           */
 /*                                                                   */
 /* Description:                                                      */
 /*                                                                   */
 /* Returns:                                                          */
 /*   XSTATUS            :                                            */
 /*                      :                                            */
 /* Parameters:                                                       */
 /*********************************************************************/
 XSTATUS
     LPSXCTLGSER_GetXTVEventBookingType(_in_ XCATHANDLE catalog_handle,
         _in_ XPROGHANDLE program_handle, _out_ XULONG *booking_type);

 /*********************************************************************/
 /* Function: LPSXCTLGSER_SetXTVEventBookingType                           */
 /*                                                                   */
 /* Description:                                                      */
 /*                                                                   */
 /* Returns:                                                          */
 /*   XSTATUS            :                                            */
 /*                      :                                            */
 /* Parameters:                                                       */
 /*********************************************************************/
 XSTATUS
     LPSDP_SetXTVEventBookingType(ULONG program_id, _in_ XTV_BOOKING_TYPE booking_type);

 /*********************************************************************/
 /* Function: LPSXCTLGSER_SetXTVEventCopyProperty                          */
 /*                                                                   */
 /* Description:                                                      */
 /*                                                                   */
 /* Returns:                                                          */
 /*   XSTATUS            :                                            */
 /*                      :                                            */
 /* Parameters:                                                       */
 /*********************************************************************/
 XSTATUS
     LPSXCTLGSER_SetXTVEventCopyProperty(_in_ XCATHANDLE catalog_handle,
         _in_ XPROGHANDLE program_handle, _in_ XBOOL program_to_copy);


 /*********************************************************************/
 /* Function: LPSXCTLGSER_GetXTVEventPlannerFlagsProperty                  */
 /*                                                                   */
 /* Description:                                                      */
 /*                                                                   */
 /* Returns:                                                          */
 /*   XSTATUS            :                                            */
 /*                      :                                            */
 /* Parameters:                                                       */
 /*********************************************************************/
 XSTATUS
     LPSXCTLGSER_GetXTVEventPlannerFlagsProperty(_in_ XCATHANDLE catalog_handle,
         _in_ XPROGHANDLE program_handle, _out_ XULONG  *planner_flags);

 /*********************************************************************/
 /* Function: LPSXCTLGSER_GetXTVEventTotalBookMarks                        */
 /*                                                                   */
 /* Description:                                                      */
 /*                                                                   */
 /* Returns:                                                          */
 /*   XSTATUS            :                                            */
 /*                      :                                            */
 /* Parameters:                                                       */
 /*********************************************************************/
 XSTATUS
     LPSXCTLGSER_GetXTVEventTotalBookMarks(_in_ XCATHANDLE catalog_handle,
         _in_ XPROGHANDLE program_handle, _out_ XULONG *total_book_marks);

 /*********************************************************************/
 /* Function: LPSXCTLGSER_GetXTVEventBookMark                              */
 /*                                                                   */
 /* Description:                                                      */
 /*                                                                   */
 /* Returns:                                                          */
 /*   XSTATUS            :                                            */
 /*                      :                                            */
 /* Parameters:                                                       */
 /*********************************************************************/
 XSTATUS
     LPSXCTLGSER_GetXTVEventBookMark(_in_ XCATHANDLE catalog_handle,
         _in_ XPROGHANDLE program_handle, _in_ XULONG book_mark_index,
         _out_ XDURATION *book_mark_duration);

 /*********************************************************************/
 /* Function: LPSXCTLGSER_GetXTVEventNextBookMark                          */
 /*                                                                   */
 /* Description:                                                      */
 /*                                                                   */
 /* Returns:                                                          */
 /*   XSTATUS            :                                            */
 /*                      :                                            */
 /* Parameters:                                                       */
 /*********************************************************************/
 XSTATUS
     LPSXCTLGSER_GetXTVEventNextBookMark(_in_ XCATHANDLE catalog_handle,
         _in_ XPROGHANDLE program_handle, _in_out_ XDURATION *book_mark_duration,
         _out_ XULONG *book_mark_index);

 /*********************************************************************/
 /* Function: LPSXCTLGSER_GetXTVEventPreviousBookMark                      */
 /*                                                                   */
 /* Description:                                                      */
 /*                                                                   */
 /* Returns:                                                          */
 /*   XSTATUS            :                                            */
 /*                      :                                            */
 /* Parameters:                                                       */
 /*********************************************************************/
 XSTATUS
     LPSXCTLGSER_GetXTVEventPreviousBookMark(_in_ XCATHANDLE catalog_handle,
         _in_ XPROGHANDLE program_handle, _in_out_ XDURATION *book_mark_duration,
         _out_ XULONG *book_mark_index);

 /*********************************************************************/
 /* Function: LPSXCTLGSER_SetXTVEventBookMark                              */
 /*                                                                   */
 /* Description:                                                      */
 /*                                                                   */
 /* Returns:                                                          */
 /*   XSTATUS            :                                            */
 /*                      :                                            */
 /* Parameters:                                                       */
 /*********************************************************************/
 XSTATUS
     LPSXCTLGSER_SetXTVEventBookMark(_in_ XCATHANDLE catalog_handle,
         _in_ XPROGHANDLE program_handle, _in_ XDURATION book_mark_duration);

 /*********************************************************************/
 /* Function: LPSXCTLGSER_ClearXTVEventBookMark                            */
 /*                                                                   */
 /* Description:                                                      */
 /*                                                                   */
 /* Returns:                                                          */
 /*   XSTATUS            :                                            */
 /*                      :                                            */
 /* Parameters:                                                       */
 /*********************************************************************/
 XSTATUS
     LPSXCTLGSER_ClearXTVEventBookMark(_in_ XCATHANDLE catalog_handle,
         _in_ XPROGHANDLE program_handle, _in_ XULONG bookmark_index);

 /*********************************************************************/
 /* Function: LPSXCTLGSER_DeleteXTVEventFromCatalog                        */
 /*                                                                   */
 /* Description:                                                      */
 /*                                                                   */
 /* Returns:                                                          */
 /*   XSTATUS            :                                            */
 /*                      :                                            */
 /* Parameters:                                                       */
 /*********************************************************************/
 XSTATUS
     LPSXCTLGSER_DeleteXTVEventFromCatalog(_in_ XCATHANDLE catalog_handle,
         _in_ XPROGHANDLE program_handle);

 /*********************************************************************/
 /* Function: LPSXCTLGSER_GetXTVEventReminderType                          */
 /*                                                                   */
 /* Description:                                                      */
 /*                                                                   */
 /* Returns:                                                          */
 /*   XSTATUS            :                                            */
 /*                      :                                            */
 /* Parameters:                                                       */
 /*********************************************************************/
 XSTATUS
     LPSXCTLGSER_GetXTVEventReminderType(_in_ XCATHANDLE catalog_handle,
         _in_ XPROGHANDLE program_handle, _out_ XBOOL *reminder_type);

 /*********************************************************************/
 /* Function: LPSXCTLGSER_SetXTVEventReminderType                          */
 /*                                                                   */
 /* Description:                                                      */
 /*                                                                   */
 /* Returns:                                                          */
 /*   XSTATUS            :                                            */
 /*                      :                                            */
 /* Parameters:                                                       */
 /*********************************************************************/
 XSTATUS
     LPSXCTLGSER_SetXTVEventReminderType(_in_ XCATHANDLE catalog_handle,
         _in_ XPROGHANDLE program_handle, _in_ XBOOL reminder_type);

 /*********************************************************************/
 /* Function: LPSXCTLGSER_GetXTVEventReviewBufferInfo                      */
 /*                                                                   */
 /* Description:                                                      */
 /*                                                                   */
 /* Returns:                                                          */
 /*   XSTATUS            :                                            */
 /*                      :                                            */
 /* Parameters:                                                       */
 /*********************************************************************/
 XSTATUS
     LPSXCTLGSER_GetXTVEventReviewBufferInfo(_in_ XCATHANDLE catalog_handle,
         _in_ XPROGHANDLE program_handle, _out_ XBOOL *rb_event);

 /*********************************************************************/
 /* Function: LPSXCTLGSER_GetXTVEventPPVData                               */
 /*                                                                   */
 /* Description:                                                      */
 /*                                                                   */
 /* Returns:                                                          */
 /*   XSTATUS            :                                            */
 /*                      :                                            */
 /* Parameters:                                                       */
 /*********************************************************************/
 XSTATUS
     LPSXCTLGSER_GetXTVEventPPVData(_out_ LPS_BOOKING_PURCHASE_INFO *ppv_data);


 /*********************************************************************/
 /* Function: LPDP_SetXTVEventReminderInfo                          */
 /*                                                                   */
 /* Description:  Sets the auto tune timer for the reminder           */
 /*                                                                   */
 /* Returns:                                                          */
 /*   XSTATUS            :                                            */
 /*                      :                                            */
 /* Parameters:                                                       */
 /*********************************************************************/
 STATUS
     LPSDP_SetXTVEventReminderInfo(ULONG program_id);


 /*********************************************************************/
 /* Function: LPSXCTLGSER_ClearAutoTuneInformation               */
 /*                                                                   */
 /* Description: Clear the auto tune timer for the reminder           */
 /*                                                                   */
 /* Returns:                                                          */
 /*   XSTATUS            :                                            */
 /*                      :                                            */
 /* Parameters:                                                       */
 /*********************************************************************/
void LPSDP_ClearAutoTuneInformation(ULONG program_id);

/* Data provider version of above interface, use this when PPVR is ON and arguements are available */
 XSTATUS LPSDP_GetXTVEventCridInfo(_in_ ULONG prog_id, _out_ CRID_INFO *crid_info);

 /*********************************************************************/
 /* Function: LPSXCTLGSER_SetXTVEventCridInfo                              */
 /*                                                                   */
 /* Description: Set the CRID_INFO of an event to catalog             */
 /*                                                                   */
 /* Returns:                                                          */
 /*   XSTATUS            :                                            */
 /*                      :                                            */
 /* Parameters:                                                       */
 /*********************************************************************/
 XSTATUS
     LPSXCTLGSER_SetXTVEventCridInfo(_in_ XCATHANDLE catalog_handle,
         _in_ XPROGHANDLE program_handle, _in_ CRID_INFO *crid_info);

 /*********************************************************************/
 /* Function: LPSXCTLGSER_SetXTVEventSignupHandle                          */
 /*                                                                   */
 /* Description: Set the CRID_INFO of an event to catalog             */
 /*                                                                   */
 /* Returns:                                                          */
 /*   XSTATUS            :                                            */
 /*                      :                                            */
 /* Parameters:                                                       */
 /*********************************************************************/
 XSTATUS
     LPSXCTLGSER_SetXTVEventSignupHandle(_in_ XCATHANDLE catalog_handle,
         _in_ XPROGHANDLE program_handle, _in_ XSIGNUP_HANDLE *xsignup_handle);

 /*********************************************************************/
 /* Function: LPSXCTLGSER_GetXTVEventSiguupHandle                          */
 /*                                                                   */
 /* Description: Set the CRID_INFO of an event to catalog             */
 /*                                                                   */
 /* Returns:                                                          */
 /*   XSTATUS            :                                            */
 /*                      :                                            */
 /* Parameters:                                                       */
 /*********************************************************************/
 XSTATUS
     LPSXCTLGSER_GetXTVEventSignupHandle(_in_ XCATHANDLE catalog_handle,
         _in_ XPROGHANDLE program_handle, _out_ XSIGNUP_HANDLE *xsignup_handle);

 /*********************************************************************/
 /* Function: LPSXCTLGSER_ClearReminderListToNotify                        */
 /*                                                                   */
 /* Description:               */
 /*                                                                   */
 /* Returns:                                                          */
 /*   XSTATUS            :                                            */
 /*                      :                                            */
 /* Parameters:                                                       */
 /*********************************************************************/

 void LPSXCTLGSER_ClearReminderListToNotify(void);

 /*********************************************************************/
 /* Function: LPSXCTLGSER_ClearReminderInformation                             */
 /*                                                                   */
 /* Description:              */
 /*                                                                   */
 /* Returns:                                                          */
 /*   XSTATUS            :                                            */
 /*                      :                                            */
 /* Parameters:                                                       */
 /*********************************************************************/

 void
     LPSDP_ClearReminderInformation( ULONG program_id);
 /*********************************************************************/
 /* Function: LPSXCTLGSER_UpdateReminders                              */
 /*                                                                   */
 /* Description:              */
 /*                                                                   */
 /* Returns:                                                          */
 /*   XSTATUS            :                                            */
 /*                      :                                            */
 /* Parameters:                                                       */
 /*********************************************************************/
 XSTATUS
     LPSXCTLGSER_UpdateReminders( void );

 /*********************************************************************/
 /* Function: LPSXCTLGSER_NotifyReminders                              */
 /*                                                                   */
 /* Description:              */
 /*                                                                   */
 /* Returns:                                                          */
 /*   XSTATUS            :                                            */
 /*                      :                                            */
 /* Parameters:                                                       */
 /*********************************************************************/
 XSTATUS
     LPSXCTLGSER_NotifyReminders( void );


 /*********************************************************************/
 /* Function: LPSXCTLGSER_HandleXTVEventRecordNotification                 */
 /*                                                                   */
 /* Description: Set the CRID_INFO of an event to catalog             */
 /*                                                                   */
 /* Returns:                                                          */
 /*   XSTATUS            :                                            */
 /*                      :                                            */
 /* Parameters:                                                       */
 /*********************************************************************/
 void
     LPSXCTLGSER_HandleXTVEventRecordNotification(LOCATOR *loc,
         XULONG notification_reason, XULONG extra_data);

 /*********************************************************************/
 /* Function: LPSXCTLGSER_GetIndexFromProgramHandle                        */
 /*                                                                   */
 /* Description: Get the index of the proghandle in the given catalog */
 /*                                                                   */
 /* Returns:                                                          */
 /*   XSTATUS            :                                            */
 /*                      :                                            */
 /* Parameters:                                                       */
 /*********************************************************************/
 XSTATUS
     LPSXCTLGSER_GetIndexFromProgramHandle(_in_ XCATHANDLE catalog_handle,
         _in_ XPROGHANDLE prog_handle, _out_ XULONG *prog_index );

 /*********************************************************************/
 /* Function: LPSXCTLGSER_OpenXTVBookedprogramCatalog                       */
 /*                                                                   */
 /* Description:   Open the booked program catalog handler            */
 /*                                                                   */
 /* Returns:                                                          */
 /*   XSTATUS            :                                            */
 /*                      :                                            */
 /* Parameters:                                                       */
 /*********************************************************************/
 XSTATUS
     LPSXCTLGSER_OpenXTVBookedprogramCatalog(void);

 /*********************************************************************/
 /* Function: LPSXCTLGSER_GetXTVBookedprogramCatalogHandle                    */
 /*                                                                  */
 /* Description:  Open the booked program catalog handler            */
 /*                                                                  */
 /* Returns:                                                         */
 /*  XSTATUS            :                                                */
 /*                     :                                                */
 /* Parameters:                                                      */
 /*********************************************************************/
 XCATHANDLE
     LPSXCTLGSER_GetXTVBookedprogramCatalogHandle(void);

 /*********************************************************************/
 /* Function: LPSXCTLGSER_CloseXTVBookedprogramCatalog                         */
 /*                                                                  */
 /* Description:  close the booked program catalog handler            */
 /*                                                                  */
 /* Returns:                                                         */
 /*  XSTATUS            :                                                */
 /*                     :                                                */
 /* Parameters:                                                      */
 /*********************************************************************/
 XSTATUS
     LPSXCTLGSER_CloseXTVBookedprogramCatalog(void);

 /*********************************************************************/
 /* Function: LPSXCTLGSER_OpenXTVRecordedprogramCatalog                     */
 /*                                                                   */
 /* Description:   Open the recorded program catalog handler           */
 /*                                                                   */
 /* Returns:                                                          */
 /*   XSTATUS            :                                            */
 /*                      :                                            */
 /* Parameters:                                                       */
 /*********************************************************************/
 XSTATUS
     LPSXCTLGSER_OpenXTVRecordedprogramCatalog(void);

 /*********************************************************************/
 /* Function: LPSXCTLGSER_GetXTVRecordedprogramCatalogHandle                 */
 /*                                                                   */
 /* Description:   Get the recorded program catalog handler             */
 /*                                                                   */
 /* Returns:                                                          */
 /*   XSTATUS            :                                            */
 /*                      :                                            */
 /* Parameters:                                                       */
 /*********************************************************************/
 XCATHANDLE
     LPSXCTLGSER_GetXTVRecordedprogramCatalogHandle(void);

 /*********************************************************************/
 /* Function: LPSXCTLGSER_CloseXTVRecordedprogramCatalog                      */
 /*                                                                      */
 /* Description:   Close the recorded program catalog handler            */
 /*                                                                      */
 /* Returns:                                                             */
 /*   XSTATUS            :                                               */
 /*                      :                                               */
 /* Parameters:                                                          */
 /*********************************************************************/
 XSTATUS
     LPSXCTLGSER_CloseXTVRecordedprogramCatalog(void);

 /*********************************************************************/
 /* Function: LPSXCTLGSER_OpenXTVHiddenCatalog                            */
 /*                                                                  */
 /* Description:   open the hidden program catalog handler            */
 /*                                                                  */
 /* Returns:                                                         */
 /*   XSTATUS            :                                           */
 /*                      :                                           */
 /* Parameters:                                                      */
 /*********************************************************************/
 XSTATUS
     LPSXCTLGSER_OpenXTVHiddenCatalog(void);

 /*********************************************************************/
 /* Function: LPSXCTLGSER_GetXTVHiddenCatalogHandle                        */
 /*                                                                    */
 /* Description:  Get the hidden program catalog handler               */
 /*                                                                     */
 /* Returns:                                                            */
 /*  XSTATUS            :                                               */
 /*                     :                                               */
 /* Parameters:                                                         */
 /*********************************************************************/
 XCATHANDLE
     LPSXCTLGSER_GetXTVHiddenCatalogHandle(void);

 /*********************************************************************/
 /* Function: LPSXCTLGSER_CloseXTVHiddenCatalog                           */
 /*                                                                  */
 /* Description:   Close the hidden program catalog handler          */
 /*                                                                  */
 /* Returns:                                                         */
 /*   XSTATUS            :                                           */
 /*                      :                                           */
 /* Parameters:                                                      */
 /*********************************************************************/
 XSTATUS
     LPSXCTLGSER_CloseXTVHiddenCatalog(void);

 /*********************************************************************/
 /* Function: LPSXCTLGSER_GetXTVPropEventStatus                      */
 /*                                                                  */
 /* Description: Gets the status of a event(recorded,recording etc.) */
 /*                                                                  */
 /* Returns:                                                         */
 /*   XSTATUS            :                                           */
 /*                                                                  */
 /* Parameters:                                                      */
 /*********************************************************************/
 XSTATUS
     LPSXCTLGSER_GetXTVPropEventStatus(_in_ ULONG prog_id, _out_ uint32_t *property_value);

 /* Latish - PDL Scrambled changes */
 XSTATUS
     LPSXCTLGSER_GetXTVEventDownloadStatus(_in_ XCATHANDLE                        catalog_handle,
                                                     _in_ XPROGHANDLE                    program_handle,
                                                     _out_ XDOWNLOAD_BOOKING_STATUS*     download_status );

 XSTATUS
     LPSXCTLGSER_IsDownloadEvent(_in_  XCATHANDLE     catalog_handle,
                                     _in_  XPROGHANDLE   program_handle,
                                     _out_ XBOOL*            is_download);

 /* Latish - PDL Scrambled changes  - END */

 /*********************************************************************/
 /* Function: LPSXCTLGSER_GetCardSlotFromCAServiceID                       */
 /*                                                                   */
 /* Description: get the smart card slot for a given ca service ID    */
 /*              gets the slot no. from PPV man - engine need not     */
 /*              cache the smart card info in ram, instead get the    */
 /* Returns:     info from PPV Man                                    */
 /*                                                                   */
 /*   XSTATUS            :  XSTATUS_OK  if successfully get           */
 /*                          the slot no                              */
 /*                      :                                            */
 /* Parameters:  _in_ ULONG  ca_service_id                            */
 /*             _out_ TAG *slot_number                                */
 /*********************************************************************/

 XSTATUS
     LPSXCTLGSER_GetCardSlotFromCAServiceID(_in_ ULONG ca_service_id,
                                       _out_ TAG* slot_number);

 /******************************************************************************
 Function    :   LPSXCTLGSER_GetXTVEventPrivateData

 Description :   To get the item specific data from private catalog memory

 Parameters  :[IN]LOCATOR - Xtv program handle for the event
             [IN] XTV_PRIVATE_DATA_ITEM_ID - to specify xtv private catalog id
                 [IN]UBYTE* - pointer which can hold the catalog data
                 [OUT]USHORT - length of data to read

 Returns     :   STATUS
 ******************************************************************************/
 XSTATUS
     LPSXCTLGSER_GetXTVEventPrivateData(_in_ LOCATOR *xtv_locator, _in_ XTV_PRIVATE_DATA_ITEM_ID id,
         _out_ UBYTE *catalog_data, _out_ USHORT *length);

 /******************************************************************************
 Function    :   LPSXCTLGSER_SetXTVEventPrivateData

 Description :    To set store the item specific data from private catalog memory

 Parameters  :    [IN]LOCATOR - Xtv program handle for the event
                 [IN]XTV_PRIVATE_DATA_ITEM_ID - xtv private catalog item id
                 [OUT]UBYTE* - catalog data

 Returns     :   STATUS
 ******************************************************************************/
 XSTATUS
     LPSXCTLGSER_SetXTVEventPrivateData( _in_ LOCATOR *xtv_locator, _in_ XTV_PRIVATE_DATA_ITEM_ID id,
                     _in_ UBYTE *catalog_data);

#ifdef FEATURE_MULTI_OFFER
 /****************************************************************************/
 /* Function:     LPSXCTLGSER_GetMultiOfferMetaData                               */
 /* Description:   API to get multi offer meta data from the XTV catalog*/
 /* Returns:                                                                 */
 /*          OK - If got info from XTV catalog successfully                  */
 /* Parameters:  _in_ LOCATOR* xtv event locator                         */
 /*              _in_ XDATA* contains property data                          */
 /****************************************************************************/
 XSTATUS
     LPSXCTLGSER_GetMultiOfferMetaData(_in_ LOCATOR* loc, _out_ XDATA *property_data );


#endif /* FEATURE_MULTI_OFFER */

 /****************************************************************************/
 /* Function:     LPSXCTLGSER_SetFilterData                                       */
 /* Description:   Set the catalog xfilter extra data which needs to applied */
 /*                  eg. filter quota                                        */
 /* Returns:                                                                 */
 /*          OK - If got info from XTV catalog successfully                  */
 /* Parameters:  _in_ XCATHANDLE catalog_handle                              */
 /*              _in_ XULONG data    filter quota                            */
 /*                                                                          */
 /****************************************************************************/

 /* Set the catalog xfilter extra data which needs to applied eg. filter quota*/
 XSTATUS
     LPSXCTLGSER_SetFilterData(_in_ XCATHANDLE cat_handle, _in_ XULONG data);

 /****************************************************************************/
 /* Function:     LPSXCTLGSER_InitializeXTVEventPrivateDataItemOrder                  */
 /* Description:   API to change the default xtv event private item order            */
 /*              to client specific item order                                   */
 /* Returns:                                                             */
 /*          OK - If re-order was successfull                                        */
 /* Parameters:  void                                                        */
 /****************************************************************************/

 /* Initialise the xtv event private data item order with respect to client specific */
 STATUS
     LPSXCTLGSER_InitializeXTVEventPrivateDataItemOrder(void);

 /*********************************************************************/
 /* Function: LPSXCTLGSER_SetXTVEventFinalExpirationDate                   */
 /*                                                                   */
 /* Description:   Set the XTV event final expiration date            */
 /*                                                                   */
 /* Returns:                                                          */
 /*   XSTATUS                                                         */
 /*                                                                   */
 /* Parameters: _in_ XCATHANDLE catalog_handle                        */
 /*             _in_ XPROGHANDLE program_handle                       */
 /*             _in_ ULONG final_expiration_date                      */
 /*********************************************************************/
 XSTATUS
     LPSXCTLGSER_SetXTVEventFinalExpirationDate(_in_ XCATHANDLE catalog_handle,
                                           _in_ XPROGHANDLE program_handle,
                                           _in_ ULONG final_expiration_date);

 /****************************************************************************/
 /* Function:     LPSXCTLGSER_GetXTVEventDVBServiceType                           */
 /* Description:  API to get event's dvb service type                        */
 /* Returns:                                                                 */
 /*          OK - If get info from XTV catalog successfully                  */
 /* Parameters:  _in_ XCATHANDLE catalog_handle                              */
 /*              _in_ XPROGHANDLE program_handle                             */
 /*              _out_ SERVICE_TYPE  dvb_service_type                        */
 /****************************************************************************/
 XSTATUS LPSXCTLGSER_GetXTVEventDVBServiceType(_in_ XCATHANDLE catalog_handle,
     _in_ XPROGHANDLE program_handle, _out_ SERVICE_TYPE  *dvb_service_type);

#ifdef FEATURE_XTV_TWO_STEP_INIT
 /************************************************************************/
 /* Function: LPSXCTLGSER_GetCACompatibility                                      */
 /*                                                                      */
 /* Description: Checks the given program is compatible with the         */
 /*              present smart card or not.                              */
 /*                                                                      */
 /* Returns:                                                             */
 /*      XSTATUS     :    XSTATUS_OK on sucesss                          */
 /*                       Other XSTATUS value if an error occurred.      */
 /*                                                                      */
 /* Parameters:  _in_ XCATHANDLE catalog_handle                          */
 /*              _in_ XPROGHANDLE program_handle                         */
 /*              _out_ XBOOL * is_ca_compatible                          */
 /************************************************************************/
 XSTATUS
    LPSXCTLGSER_GetCACompatibility(_in_ XCATHANDLE catalog_handle,
         _in_ XPROGHANDLE program_handle, _out_ XBOOL* is_ca_compatible);
#endif/* FEATURE_XTV_TWO_STEP_INIT */

 SYSTEM_STATUS LPSDP_FindAllRefEventsByIpProgramLoc(_in_ IP_EVENT_LOC *ip_locator,
         _in_out_ ULONG *num_items_found, _out_ ULONG *program_id_list);

 /*********************************************************************/
 /* Function: LPSXCTLGSER_GetApproxFreeDiskSize                                */
 /*                                                                   */
 /* Description: find the all ref events in the catalog  by ip prog locator               */
 /*                                                                   */
 /*                                                                   */
 /* Returns:                                                          */
 /*   XSTATUS            :  XSTATUS_OK if event(s) found in catalog       */
 /*                      :                                            */
 /* Parameters:      _in_ XCATHANDLE catalog_handle                   */
 /*              _in_ XBOOL add_deleted       */
 /*              _in_ XBOOL remove_booked         */
 /*              _out_ XULONG *disk_size                  */
 /*********************************************************************/
 XSTATUS
     LPSXCTLGSER_GetApproxFreeDiskSize(_in_ XCATHANDLE catalog_handle,_in_ XBOOL add_deleted, _in_ XBOOL remove_booked,
                                         _out_ XULONG *disk_size);

 /****************************************************************************/
 /* Function:     LPSXCTLGSER_SetXTVEventBookingTypeProperty                      */
 /* Description:   API to set event booking type                             */
 /* Returns:                                                                 */
 /*          OK - If Booking type is set to XTV catalog successfully         */
 /* Parameters:  _in_ XCATHANDLE catalog_handle                              */
 /*              _in_ XPROGHANDLE program_handle                             */
 /*              _in_ F_XBOOKING_TYPE  booking_type                          */
 /****************************************************************************/

 XSTATUS
     LPSXCTLGSER_SetXTVEventBookingTypeProperty(_in_ XCATHANDLE catalog_handle,
         _in_ XPROGHANDLE program_handle, _in_ F_XBOOKING_TYPE booking_type);

 /*****************************************************************************/
 /* Function:     LPSXCTLGSER_SetXTVEventEPGProps                                  */
 /* Description:   API to set XTV Event EPG Properties like rating            */
 /*resolution type, servicetype, Event Service name and Event Service channel */
 /* number for if these are  not updated for SEMS booking.                    */
 /* Returns:                                                                  */
 /*          OK - If all the properties set successfully                      */
 /* Parameters:      _in_ XCATHANDLE catalog_handle                           */
 /*                          _in_ XPROGHANDLE program_handle                  */
 /*****************************************************************************/

 XSTATUS LPSXCTLGSER_SetXTVEventEPGProps(_in_ XCATHANDLE catalog_handle,
                                    _in_ XPROGHANDLE program_handle);

 /****************************************************************************/
 /* Function    :   LPSXCTLGSER_GetNextRecordingInfo                              */
 /* Description :  To get the information about next recording.              */
 /* Parameters  : _in_ XCATHANDLE catalog_handle                             */
 /*                    _out_ XPROGRAM_ID *next_prog_id                       */
 /*                    _out_ XTIME *next_trigger_time                        */
 /*                                                                          */
 /* Returns     :OK - If XTV shutdown happens successfully                   */
 /****************************************************************************/
 XSTATUS LPSXCTLGSER_GetNextRecordingInfo(_in_ XCATHANDLE catalog_handle,
                     _out_ XPROGRAM_ID *next_prog_id, _out_ XTIME *next_trigger_time);

 /*****************************************************************************
 *
 * Function Name :   LPSXCTLGSER_GetXTVEventBookingTypeProperty
 * Description   :   Reads the catalog property  E_XCATALOG_PROP_BOOKING_TYPE.
 *
 * Parameters    :   IN: catalog_handle - The identifier to the catalog,
 *                   IN: program_handle - catalog index &
 *                   OUT: booking_type - booking type
 *
 * Returns       :   STATUS
 *
 *****************************************************************************/
 XSTATUS LPSXCTLGSER_GetXTVEventBookingTypeProperty(_in_ XCATHANDLE catalog_handle,
                                               _in_ XPROGHANDLE program_handle,
                                               _in_ F_XBOOKING_TYPE *booking_type);

#ifdef FEATURE_USB_XTVLITE
 /*********************************************************************/
 /* Function: LPSXCTLGSER_HandleCatalogSynchronization                     */
 /*                                                                   */
 /* Description: Handling of synchronization between PCATALOG entries */
 /*              and XCATALOG entries. Currently the synchronization  */
 /*              handled for Auto tune timer entries                  */
 /*                                                                   */
 /* Returns:                                                          */
 /*   void                                                            */
 /*                                                                   */
 /* Parameters:                                                       */
 /*********************************************************************/
 void
     LPSXCTLGSER_HandleSynchronization(_in_ XPROGRAM_ID p_prog_id, _in_ XPROGRAM_ID x_prog_id);
#endif /* FEATURE_USB_XTVLITE */

 /****************************************************************************/
 /* Function:     LPSXCTLGSER_CheckForReminderNotification                        */
 /* Description:   Check whether the time to notify the event start has reached or not. */
 /*    If so then this function will self post an event to trigger the notification to EPG  */
 /* Returns: XSTATUS_OK if success                                            */
 /*            */
 /* Parameters:       _in_ XCATHANDLE catalog_handle                         */
 /*                            _in_ XPROGHANDLE program_handle               */
 /*                            _in_ LOCATOR Locator of the event  */
 /****************************************************************************/
 XSTATUS LPSXCTLGSER_CheckForReminderNotification(_in_ XCATHANDLE catalog_handle,
                                             _in_ XPROGHANDLE program_handle,
                                             _in_ LOCATOR *loc);

#ifdef FEATURE_USB_XTVLITE
 /****************************************************************************/
 /* Function    :  LPSXCTLGSER_ResendReminderNotification                         */
 /* Description :  Resend reminder notification from Catalog on change of    */
 /*                Engine System State                                       */
 /* Parameters  :  void                                                      */
 /*                                                                          */
 /* Returns     :  void                                                      */
 /****************************************************************************/
 void LPSXCTLGSER_ResendReminderNotification(void);
#endif /* FEATURE_USB_XTVLITE */

 /*********************************************************************/
 /* Function: LPS_API_XCtlgGetXTVLocatorFromIPLocator                       */
 /*                                                                   */
 /* Description: Get the XTV locator from the received IP locator     */
 /*                                                                   */
 /* Returns: XSTATUS_OK if success and others when failed             */
 /*                                                                   */
 /* Parameters:  _in_ LOCATOR  *ip_locator,                           */
 /*              _out_ LOCATOR *xtv_locator                           */
 /*********************************************************************/
 XSTATUS LPS_API_XCtlgGetXTVLocatorFromIPLocator(_in_ LOCATOR  *ip_locator,
                                           _out_ LOCATOR *xtv_locator);

 /*********************************************************************/
 /* Function: LPSXCTLGSER_GetXTVLocatorFromFileName                   */
 /*                                                                   */
 /* Description:Get XTV locator from the file name of recorded event  */
 /*                                                                   */
 /* Returns: returns OK if success, else XCATALOG failure status      */
 /*                                                                   */
 /* Parameters:  _in_ XCATHANDLE catalog_handle,                      */
 /*              _in_ UBYTE *file_name,                               */
 /*              _in_ USHORT folder_name_length,                      */
 /*              _out_ LOCATOR *xtv_loc                               */
 /*********************************************************************/
 XSTATUS LPSXCTLGSER_GetXTVLocatorFromFileName(_in_ XCATHANDLE cat_handle,
     _in_ UBYTE *file_name, _in_ USHORT folder_name_length, _out_ LOCATOR *xtv_loc);

 /*********************************************************************/
 /* Function: LPSXCTLGSER_SetXTVEventUcridProperty                         */
 /*                                                                   */
 /* Description:Set the UCRID value with the XTV                      */
 /*                                                                   */
 /* Returns: returns OK if success, else XCATALOG failure status      */
 /*                      :                                            */
 /* Parameters:  _in_ XCATHANDLE catalog_handle,                      */
 /*              _in_ XPROGHANDLE program_handle,                     */
 /*              _in_ XULONG *ucrid                                    */
 /*********************************************************************/
 XSTATUS
     LPSXCTLGSER_SetXTVEventUcridProperty(_in_ XCATHANDLE catalog_handle,
         _in_ XPROGHANDLE program_handle, _in_ XULONG ucrid);

#if ((defined FEATURE_EPGE_UPNP_DEVICE_SETTINGS) || (defined FEATURE_MR_DVR_SERVER))
 /*********************************************************************/
 /* Function: LPSXCTLGSER_GetXTVEventRemotePlaySessionCount                */
 /*                                                                   */
 /* Description: Gets the total number of remote session count. ie, it*/
 /*              will return the number of clients which are accesing */
 /*              or playing the event                                 */
 /*                                                                   */
 /* Returns: returns XSTATUS_OK if success, else XSTATUS_ERROR        */
 /*                                                                   */
 /* Parameters:  _in_ XCATHANDLE catalog_handle,                      */
 /*              _in_ XPROGHANDLE program_handle,                     */
 /*              _out_ XULONG *remote_session_count                   */
 /*********************************************************************/
 XSTATUS
     LPSXCTLGSER_GetXTVEventRemotePlaySessionCount(_in_ XCATHANDLE catalog_handle,
         _in_ XPROGHANDLE program_handle, _out_ XULONG *remote_session_count);

 /*********************************************************************/
 /* Function: LPSXCTLGSER_SetXTVEventRemotePlaySessionCount                */
 /*                                                                   */
 /* Description: Used to set the remote session count. Whenever an    */
 /*              asset is played by any client this count will be     */
 /*              incremented.                                         */
 /*                                                                   */
 /* Returns: returns XSTATUS_OK if success, else XSTATUS_ERROR        */
 /*                                                                   */
 /* Parameters:  _in_ XCATHANDLE catalog_handle,                      */
 /*              _in_ XPROGHANDLE program_handle,                     */
 /*              _in_ XULONG remote_session_count                     */
 /*********************************************************************/
 XSTATUS
     LPSXCTLGSER_SetXTVEventRemotePlaySessionCount(_in_ XCATHANDLE catalog_handle,
         _in_ XPROGHANDLE program_handle, _in_ XULONG remote_session_count);
#endif /* #if ((defined FEATURE_EPGE_UPNP_DEVICE_SETTINGS) || (defined FEATURE_MR_DVR_SERVER)) */

 /*********************************************************************/
 /* Function: LPSXCTLGSER_GetXTVProgramHandleFromFilename                  */
 /*                                                                   */
 /* Description: Used to get the program handle from filename.        */
 /*                                                                   */
 /* Returns: returns XSTATUS_OK if success, else XSTATUS_ERROR        */
 /*                                                                   */
 /* Parameters:  _in_ XCATHANDLE catalog_handle                       */
 /*              _out_ XPROGHANDLE* program_handle: should be an array*/
 /*                   of size XCATALOG_MAX_SAME_FILE_NAME_ITEMS, since*/
 /*                   there can be multiple program handles for same  */
 /*                   file name                                       */
 /*              _out_ XULONG* no_of_items_found                      */
 /*              _in_ XUCHAR* file_name                               */
 /*********************************************************************/
 XSTATUS
     LPSXCTLGSER_GetXTVProgramHandleFromFilename(_in_ XCATHANDLE catalog_handle,
          _in_ XUCHAR* file_name, _out_ XPROGHANDLE *program_handle,
         _out_ XULONG *no_of_items_found);

STATUS LPSXCTLGSER_HandleXTVNotifications(_in_ void* payload, _in_ BOOLEAN is_propagate);

XSTATUS LPSXCTLGSER_GetSignupHandle(_in_ LOCATOR *xtv_evt_locator, _out_ XSIGNUP_HANDLE *xsignup_handle);

#ifdef FEATURE_HDD_EXTENDER_SUPPORT
/*********************************************************************/
/* Function: LPSXCTLGSER_GetXTVEventStorageLocation                  */
/*                                                                   */
/* Description: Gets the storage location of the event               */
/*                                                                   */
/* Returns: returns OK if success, else XCATALOG failure status      */
/*                      :                                            */
/* Parameters:  _in_ XCATHANDLE catalog_handle,                      */
/*              _in_ XPROGHANDLE program_handle,                     */
/*              _out_ XTV_EVENT_STORAGE_LOCATION storage location    */
/*********************************************************************/
XSTATUS LPSXCTLGSER_GetXTVEventStorageLocation(_in_ XCATHANDLE catalog_handle,
        _in_ XPROGHANDLE program_handle, _out_ XTV_EVENT_STORAGE_LOCATION *location);

/*********************************************************************/
/* Function: LPSXCTLGSER_GetXTVContentAvailableStatus                */
/*                                                                   */
/* Description: Gets the value of CONTENT_AVAILABLE property         */
/*                 (E_XCATALOG_PROP_IS_CONTENT_AVAILABLE)of          */
/*                   RecordedEvent in current disk                   */
/* Returns      :  XSTATUS_OK - succesfull,                          */
/*                 XSTATUS_ERROR -Otherwise Error value              */
/*                      :                                            */
/* Parameters:                                                       */
/*           _in_ XCATHANDLE - Handle for the Catalog                */
/*           _in_ XPROGHANDLE- Handle for the Item in the catalog    */
/*           _out_ XBOOL      - Bool value of property               */
/*********************************************************************/
XSTATUS LPSXCTLGSER_GetXTVContentAvailableStatus(_in_ XCATHANDLE catalog_handle,
        _in_ XPROGHANDLE program_handle, _out_ XBOOL *content_status);
#endif /* FEATURE_HDD_EXTENDER_SUPPORT */

#ifdef FEATURE_RICH_METADATA_STORAGE_IN_DISK
XSTATUS LPSXCTLGSER_SetEventEpisodeNumber(_in_ XCATHANDLE catalog_handle,
        _in_ XPROGHANDLE program_handle, _in_ XULONG episode_number);

XSTATUS LPSXCTLGSER_SetEventSeasonNumber(_in_ XCATHANDLE catalog_handle,
        _in_ XPROGHANDLE program_handle, _in_ XULONG season_number);

XSTATUS LPSXCTLGSER_SetEventAudioFormat(_in_ XCATHANDLE catalog_handle,
        _in_ XPROGHANDLE program_handle, _in_ XULONG audio_format);

XSTATUS LPSXCTLGSER_SetEventAspectRatio(_in_ XCATHANDLE catalog_handle,
        _in_ XPROGHANDLE program_handle, _in_ XULONG aspect_rato);

XSTATUS LPSXCTLGSER_SetEventStarRating(_in_ XCATHANDLE catalog_handle,
        _in_ XPROGHANDLE program_handle, _in_ XULONG star_rating);

XSTATUS LPSXCTLGSER_SetEventYearOfRelease(_in_ XCATHANDLE catalog_handle,
        _in_ XPROGHANDLE program_handle, _in_ XULONG  year_release);

XSTATUS LPSXCTLGSER_SetEventCountryOfRelease(_in_ XCATHANDLE catalog_handle,
        _in_ XPROGHANDLE program_handle, _in_ XUCHAR *country_of_release,
        _in_ XULONG length);

XSTATUS LPSXCTLGSER_SetEventMarketingMsg(_in_ XCATHANDLE catalog_handle,
        _in_ XPROGHANDLE program_handle, _in_ XUCHAR *marketing_msg,
        _in_ XULONG length);

XSTATUS LPSXCTLGSER_SetEventImageData(_in_ XCATHANDLE catalog_handle,
        _in_ XPROGHANDLE program_handle, _in_ XUCHAR *data_desc, _in_ ULONG length);

XSTATUS LPSXCTLGSER_SetEventAudioLangList(_in_ XCATHANDLE catalog_handle,
        _in_ XPROGHANDLE program_handle, _in_ XUCHAR *data_desc, _in_ ULONG length);

XSTATUS LPSXCTLGSER_SetEventSubTitleLangList(_in_ XCATHANDLE catalog_handle,
        _in_ XPROGHANDLE program_handle, _in_ XUCHAR *data_desc, _in_ ULONG length);

XSTATUS LPSXCTLGSER_SetEventCriticsReviewList(_in_ XCATHANDLE catalog_handle,
        _in_ XPROGHANDLE program_handle, _in_ XUCHAR *data_desc, _in_ ULONG length);

XSTATUS LPSXCTLGSER_SetEventAwardList(_in_ XCATHANDLE catalog_handle,
        _in_ XPROGHANDLE program_handle, _in_ XUCHAR *data_desc, _in_ ULONG length);

XSTATUS LPSXCTLGSER_SetEventKeywordTagList(_in_ XCATHANDLE catalog_handle,
        _in_ XPROGHANDLE program_handle, _in_ XUCHAR *data_desc, _in_ ULONG length);

XSTATUS LPSXCTLGSER_SetEventCreditList(_in_ XCATHANDLE catalog_handle,
        _in_ XPROGHANDLE program_handle, _in_ XUCHAR *data_desc, _in_ ULONG length);

/******************************************************************************/
/* Function:      LPSXCTLGSER_GetXTVEventRMDPropsUpdatedValue                 */
/* Description:  API for checking the update status of RMD properties         */
/*               after getting XTV notification of download                   */
/* Returns:                                                                   */
/*          XTSTAUS - Status returned by XTV functions.                       */
/* Parameters:  _out_ ULONG *are_rmd_props_updated                            */
/******************************************************************************/
XSTATUS  LPSXCTLGSER_GetXTVEventRMDPropsUpdatedValue (_in_ XCATHANDLE catalog_handle,
        _in_ XPROGHANDLE program_handle, _out_ ULONG *are_rmd_props_updated);

/******************************************************************************/
/* Function:      LPSXCTLGSER_SetXTVEventRMDPropsUpdatedValue                 */
/* Description:  API for setting the update status of RMD properties          */
/*               after committing the download                                */
/* Returns:                                                                   */
/*          XTSTAUS - Status returned by XTV functions.                       */
/* Parameters:  _in_ ULONG is_rmd_props_updated                               */
/******************************************************************************/
XSTATUS  LPSXCTLGSER_SetXTVEventRMDPropsUpdatedValue(_in_ XCATHANDLE catalog_handle,
                        _in_ XPROGHANDLE program_handle, _in_ ULONG are_rmd_props_updated);
#endif /* FEATURE_RICH_METADATA_STORAGE_IN_DISK */

#ifdef FEATURE_GLOBAL_SEARCH
XSTATUS LPSXCTLGSER_PopulateXTVEventIdentifierData(_in_ XCATALOG_PROP property_name,
        _in_ LOCATOR* locator, XDATA *identifier_data);
#endif

#ifdef FEATURE_SYNC_AND_GO
/***********************************************************************/
/* Function: LPSXCTLGSER_AddTranscodeEventToCatalog                    */
/*                                                                     */
/* Description:                                                        */
/*                                                                     */
/* Returns:                                                            */
/*   XSTATUS            :                                              */
/*                      :                                              */
/* Parameters:                                                         */
/***********************************************************************/
XSTATUS LPSXCTLGSER_AddTranscodeEventToCatalog(_in_ XCATHANDLE catalog_handle,
   _in_ XULONG source_prog_id, _in_ XULONG transcode_profile_id,
   _out_ XPROGHANDLE* program_handle);

/************************************************************************/
/* Function: LPSXCTLGSER_GetTranscodedLocators                          */
/*                                                                      */
/* Description: To Get the list of transcoded program ID's              */
/*                                                                      */
/* Returns:                                                             */
/*      XSTATUS     :    XSTATUS_OK on sucesss                          */
/*                       Other XSTATUS value if an error occurred.      */
/*                                                                      */
/* Parameters:  _in_ XCATHANDLE catalog_handle                          */
/*              _in_ XPROGHANDLE program_handle                         */
/*              _out_ USHORT no_of_locators                             */
/*              _out_ program handle list                               */
/************************************************************************/
XSTATUS LPSXCTLGSER_GetTranscodedLocators(_in_ XCATHANDLE catalog_handle,
    _in_ XPROGHANDLE program_handle, _out_ USHORT *no_of_locators,
    _out_ XPROGHANDLE *prog_handle_list);

/************************************************************************/
/* Function: LPSXCTLGSER_GetXTVEventSourceProgramID                     */
/*                                                                      */
/* Description: Gets the source record program ID for the passed        */
/*              transcoded program handle                               */
/*                                                                      */
/* Returns: returns XSTATUS_OK if success, else XSTATUS_ERROR           */
/*                                                                      */
/* Parameters:  _in_ XCATHANDLE catalog_handle,                         */
/*              _in_ XPROGHANDLE transcode_program_handle,              */
/*              _out_ XPROGRAM_ID *record_program_id                    */
/************************************************************************/
XSTATUS LPSXCTLGSER_GetXTVEventSourceProgramID(_in_ XCATHANDLE catalog_handle,
    _in_ XPROGHANDLE transcode_program_handle,
    _out_ XPROGRAM_ID *record_program_id);

/************************************************************************/
/* Function: LPSXCTLGSER_GetXTVEventTranscodeStatus                     */
/*                                                                      */
/* Description: Gets the transcode state for the passed                 */
/*              transcoded program handle                               */
/*                                                                      */
/* Returns: returns XSTATUS_OK if success, else XSTATUS_ERROR           */
/*                                                                      */
/* Parameters:  _in_ XCATHANDLE catalog_handle,                         */
/*              _in_ XPROGHANDLE transcode_program_handle,              */
/*              _out_ LPS_TRANSCODE_STATE *transcode_state              */
/************************************************************************/
XSTATUS LPSXCTLGSER_GetXTVEventTranscodeStatus(_in_ XCATHANDLE catalog_handle,
        _in_ XPROGHANDLE program_handle,
        _out_ LPS_TRANSCODE_STATE *transcode_state);

/************************************************************************/
/* Function: LPSXCTLGSER_GetXTVEventTransferStatus                      */
/*                                                                      */
/* Description: Gets the transfer state for the passed                  */
/*              transcoded program handle                               */
/*                                                                      */
/* Returns: returns XSTATUS_OK if success, else XSTATUS_ERROR           */
/*                                                                      */
/* Parameters:  _in_ XCATHANDLE catalog_handle,                         */
/*              _in_ XPROGHANDLE transcode_program_handle,              */
/*              _out_ LPS_TRANSFER_STATE *transfer_state                */
/************************************************************************/
XSTATUS LPSXCTLGSER_GetXTVEventTransferStatus(_in_ XCATHANDLE catalog_handle,
        _in_ XPROGHANDLE program_handle,
        _out_ LPS_TRANSFER_STATE *transfer_state);


/***********************************************************************/
 /* Function: LPSXCTLGSER_GetXtvTranscodeEventProfileId                 */
 /*                                                                     */
 /* Description:                                                        */
 /*                                                                     */
 /* Returns:                                                            */
 /*   XSTATUS            :                                              */
 /*                      :                                              */
 /* Parameters:                                                         */
 /***********************************************************************/
XSTATUS LPSXCTLGSER_GetXtvTranscodeEventProfileId(_in_ XCATHANDLE catalog_handle,
        XPROGHANDLE program_handle, _out_ XLONG *profile_id);
#endif /* FEATURE_SYNC_AND_GO */

/************************************************************************/
/* Function: LPSXCTLGSER_GetSeriesID                                    */
/*                                                                      */
/* Description: Gets the series ID for the  passed program handle       */
/*                                                                      */
/* Returns: returns XSTATUS_OK if success, else XSTATUS_ERROR           */
/*                                                                      */
/* Parameters:  _in_ XCATHANDLE catalog_handle,                         */
/*              _in_ XPROGHANDLE transcode_program_handle,              */
/*              _out_ XULONG *series_id                                 */
/************************************************************************/
XSTATUS LPSXCTLGSER_GetSeriesID(_in_ XCATHANDLE catalog_handle,
        _in_ XPROGHANDLE program_handle, _out_ XULONG *series_id);

XSTATUS LPSDP_GetSeriesID(const ULONG prog_id, _out_ XULONG *series_id);
XSTATUS LPSDPXCTLGSER_GetXTVEventSignupHandle(_in_ const ULONG prog_id, _out_ XSIGNUP_HANDLE *xsignup_handle);

/*********************************************************************/
/* Function: LPSXCTLGSER_SetContentOffsetInfo                        */
/*                                                                   */
/* Description: Sets content offset info.                            */
/*                                                                   */
/* Returns: returns XSTATUS_OK if success, else XSTATUS_ERROR        */
/*                      :                                            */
/* Parameters: _in_ XCATHANDLE catalog_handle,                       */
/*             _in_ XPROGHANDLE program_handle,                      */
/*             _in_ XUCHAR *offset_info                              */
/*********************************************************************/
XSTATUS LPSXCTLGSER_SetContentOffsetInfo(_in_ XCATHANDLE catalog_handle,
                        _in_ XPROGHANDLE program_handle,
                        _in_ XCDATA *offset_info);

/*********************************************************************/
/* Function: LPSXCTLGSER_GetContentOffsetInfo                        */
/*                                                                   */
/* Description: Get content offset info.                             */
/*                                                                   */
/* Returns: returns XSTATUS_OK if success, else XSTATUS_ERROR        */
/*                      :                                            */
/* Parameters: _in_ XCATHANDLE catalog_handle,                       */
/*             _in_ XPROGHANDLE program_handle,                      */
/*             _out_ XUCHAR *offset_info                             */
/*********************************************************************/
XSTATUS LPSXCTLGSER_GetContentOffsetInfo(_in_ XCATHANDLE catalog_handle,
                        _in_ XPROGHANDLE program_handle,
                        _out_ XCDATA *offset_info);

#endif /* _LPS_XCTLGSER_H */


