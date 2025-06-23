/*******************************************************************************
 *            Copyright (c) 2019       : Synamedia                             *
 *                                                                             *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              *
 *******************************************************************************
 * The copyright of this document is vested in Synamedia                       *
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
#define XTV_SIM_CATALOG_DOWNLOADED          "DOWNLOADED"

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
 /* Function: LPSXCTLGSER_GetXTVEventSchedulerLocator                      */
 /*                                                                   */
 /* Description:                                                      */
 /*                                                                   */
 /* Returns:                                                          */
 /*   XSTATUS            :                                            */
 /*                      :                                            */
 /* Parameters:                                                       */
 /*********************************************************************/
 XSTATUS
     LPSXCTLGSER_GetXTVEventSchedulerLocator(_in_ XCATHANDLE catalog_handle,
         _in_ XPROGHANDLE program_handle, _out_ LOCATOR *event_locator);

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

 /* PDL Changes */
 /*********************************************************************/
 /* Function: LPSXCTLGSER_SetEventDuration                              */
 /*                                                                   */
 /* Description:                                                      */
 /*                                                                   */
 /* Returns:                                                          */
 /*   XSTATUS            :                                            */
 /*                      :                                            */
 /* Parameters:                                                       */
 /*********************************************************************/
 XSTATUS
     LPSXCTLGSER_SetEventDuration(_in_ XCATHANDLE catalog_handle,
         _in_ XPROGHANDLE program_handle, _out_ XULONG duration);


 /*********************************************************************/
 /* Function: LPSXCTLGSER_SetIPEventUrl                                    */
 /*                                                                   */
 /* Description:                                                      */
 /*                                                                   */
 /* Returns:                                                          */
 /*   XSTATUS            :                                            */
 /*                      :                                            */
 /* Parameters:                                                       */
 /*********************************************************************/
 XSTATUS
     LPSXCTLGSER_SetUrl(_in_ XCATHANDLE catalog_handle,
         _in_ XPROGHANDLE program_handle, _out_ UBYTE *duration);

 /*********************************************************************/
 /* Function: LPSXCTLGSER_GetUrl                                           */
 /*                                                                   */
 /* Description:                                                      */
 /*                                                                   */
 /* Returns:                                                          */
 /*   XSTATUS            :                                            */
 /*                      :                                            */
 /* Parameters:                                                       */
 /*********************************************************************/
 XSTATUS
     LPSXCTLGSER_GetUrl(_in_ XCATHANDLE       catalog_handle,
                           _in_ XPROGHANDLE      program_handle,
                           _out_ XUCHAR*     url,
                           _out_ XUSHORT*        length);

 /*********************************************************************/
 /* Function: LPSXCTLGSER_SetXTVEventOecmUrl                               */
 /*                                                                   */
 /* Description: This function sets oecm url to XTV.                  */
 /*              Default value of xcatalog property                   */
 /*              E_XCATALOG_PROP_CONTENT_OECM_URL is null             */
 /*                                                                   */
 /* Returns: XSTATUS                                                  */
 /*                                                                   */
 /* Parameters: IN: XCATHANDLE                                        */
 /*             IN: XPROGHANDLE                                       */
 /*             IN: XUCHAR * - pointer to OEM URL string              */
 /*********************************************************************/
 XSTATUS LPSXCTLGSER_SetXTVEventOecmUrl(_in_ XCATHANDLE catalog_handle,
         _in_ XPROGHANDLE program_handle, _in_ XUCHAR *oecm_url);

 /* PDL Changes - END */
 /*********************************************************************/
 /* Function: LPSXCTLGSER_GetXTVEventServiceName                           */
 /*                                                                   */
 /* Description:                                                      */
 /*                                                                   */
 /* Returns:                                                          */
 /*   XSTATUS            :                                            */
 /*                      :                                            */
 /* Parameters:                                                       */
 /*********************************************************************/
 XSTATUS
     LPSXCTLGSER_GetXTVEventServiceName(_in_ XCATHANDLE catalog_handle,
         _in_ XPROGHANDLE program_handle,_out_ XUCHAR * service_name,
         _in_out_ XUSHORT * length);

 /*********************************************************************/
 /* Function: LPSXCTLGSER_SetXTVEventServiceName                           */
 /*                                                                   */
 /* Description:                                                      */
 /*                                                                   */
 /* Returns:                                                          */
 /*   XSTATUS            :                                            */
 /*                      :                                            */
 /* Parameters:                                                       */
 /*********************************************************************/
 XSTATUS
     LPSXCTLGSER_SetXTVEventServiceName(_in_ XCATHANDLE catalog_handle,
         _in_ XPROGHANDLE program_handle, _in_ XUCHAR *service_name,
         _in_ XULONG length);

 /*********************************************************************/
 /* Function: LPSXCTLGSER_GetXTVEventServiceChannelNumber                  */
 /*                                                                   */
 /* Description:                                                      */
 /*                                                                   */
 /* Returns:                                                          */
 /*   XSTATUS            :                                            */
 /*                      :                                            */
 /* Parameters:                                                       */
 /*********************************************************************/
 XSTATUS
     LPSXCTLGSER_GetXTVEventServiceChannelNumber(_in_ XCATHANDLE catalog_handle,
         _in_ XPROGHANDLE program_handle, _out_ SERVICE_CHANNEL_NUM * channel_number);

 /*********************************************************************/
 /* Function: LPSXCTLGSER_SetXTVEventServiceChannelNumber                  */
 /*                                                                   */
 /* Description:                                                      */
 /*                                                                   */
 /* Returns:                                                          */
 /*   XSTATUS            :                                            */
 /*                      :                                            */
 /* Parameters:                                                       */
 /*********************************************************************/
 XSTATUS
     LPSXCTLGSER_SetXTVEventServiceChannelNumber(_in_ XCATHANDLE catalog_handle,
         _in_ XPROGHANDLE program_handle, _in_ SERVICE_CHANNEL_NUM channel_number);

 /*********************************************************************/
 /* Function: LPSXCTLGSER_GetXTVEventStatus                                */
 /*                                                                   */
 /* Description:                                                      */
 /*                                                                   */
 /* Returns:                                                          */
 /*   XSTATUS            :                                            */
 /*                      :                                            */
 /* Parameters:                                                       */
 /*********************************************************************/
 XSTATUS
 LPSXCTLGSER_GetXTVEventStatus(_in_ XCATHANDLE catalog_handle,
         _in_ XPROGHANDLE program_handle, _out_ XTV_EVENT_STATUS *event_status);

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
 /* Function: LPSXCTLGSER_GetXTVEventRecordStatusReason                    */
 /*                                                                   */
 /* Description:                                                      */
 /*                                                                   */
 /* Returns:                                                          */
 /*   XSTATUS            :                                            */
 /*                      :                                            */
 /* Parameters:                                                       */
 /*********************************************************************/
 XSTATUS
     LPSXCTLGSER_GetXTVEventRecordStatusReason(_in_ XCATHANDLE catalog_handle,
         _in_ XPROGHANDLE program_handle,
         _out_ XRECORD_REASON *record_status_reason);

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
     LPSXCTLGSER_GetXTVEventRemindStatus(_in_ XCATHANDLE catalog_handle,
         _in_ XPROGHANDLE program_handle,
         _out_ XTV_EVENT_REMIND_STATUS *remind_status);

#ifdef FEATURE_HEP_BILL_ON_VIEW
  /*************************************************************************************
  * Function: LPSXCTLGSER_GetXTVEventIsHEP
  *
  * Description: If E_XCATALOG_PROP_HEP_PURCHASED is set to TRUE, is_hep = TRUE; FALSE otherwise.
  *
  * Returns:
  *   XSTATUS_OK    on successful updation.
  *   XSTATUS_ERROR otherwise.
  *
  * Parameters: catalog_handle _IN_  : Catalog Hande
  *             program_handle _IN_ : Program Handle
  *             is_hep          _OUT_  : TRUE or FALSE.
  ***********************************************************************************/
  XSTATUS LPSXCTLGSER_GetXTVEventIsHEP(_in_ XCATHANDLE catalog_handle,
         _in_ XPROGHANDLE program_handle, _out_ BOOLEAN *is_hep);

 /*************************************************************************************
  * Function: LPSXCTLGSER_SetXTVEventIsHEP
  *
  * Description: If the asset is purchased via HEP, E_XCATALOG_PROP_HEP_PURCHASED is set to TRUE.
  *              FALSE otherwise.
  *
  * Returns:
  *   XSTATUS_OK    on successful updation.
  *   XSTATUS_ERROR otherwise.
  *
  * Parameters: catalog_handle _IN_  : Catalog Hande
  *             program_handle _IN_ : Program Handle
  *             is_hep         _IN_  : TRUE or FALSE.
  ***********************************************************************************/
  XSTATUS LPSXCTLGSER_SetXTVEventIsHEP(_in_ XCATHANDLE catalog_handle,
         _in_ XPROGHANDLE program_handle, _in_ BOOLEAN is_hep);

 /*************************************************************************************
  * Function: LPSXCTLGSER_SetXTVEventReportedViewedProperty
  *
  * Description: Sets the E_XCATALOG_PROP_REPORTED_VIEWED property in catalog.
  *              This property is specific to HEP events only & it indicates
  *              whether the given PDL asset has been viewed or not. It is stored
  *              in an encrypted format in catalog.
  *
  * Returns:
  *   XSTATUS_OK    on successful updation.
  *   XSTATUS_ERROR otherwise.
  *
  * Parameters: catalog_handle _IN_      : Catalog Handle
  *             program_handle _IN_     : Program Handle
  *             reported_viewed   _IN_  : Pointer to XTV_EVENT_REPORTED_VIEWED_INFO structure.
  ***********************************************************************************/
  XSTATUS LPSXCTLGSER_SetXTVEventReportedViewedProperty(_in_ XCATHANDLE catalog_handle,
         _in_ XPROGHANDLE program_handle, _in_ XTV_EVENT_REPORTED_VIEWED_INFO *reported_viewed);

 /*************************************************************************************
  * Function: LPSXCTLGSER_GetXTVEventReportedViewedProperty
  *
  * Description: Retrieves the E_XCATALOG_PROP_REPORTED_VIEWED property in catalog.
  *              This property is specific to HEP events only & it indicates whether
  *              the given PDL asset has been viewed or not. It is stored in an
  *              encrypted format in catalog. Upon retrieval, the XDATa field should
  *              be parsed & reported_viewed should be populated.
  *
  * Returns:
  *   XSTATUS_OK    on successful retrieval.
  *   XSTATUS_ERROR otherwise.
  *
  * Parameters: catalog_handle  _IN_      : Catalog Hande
  *             program_handle  _IN_     : Program Handle
  *             reported_viewed  _OUT_  : Pointer to XTV_EVENT_REPORTED_VIEWED_INFO structure.
  ***********************************************************************************/
  XSTATUS LPSXCTLGSER_GetXTVEventReportedViewedProperty(_in_ XCATHANDLE catalog_handle,
         _in_ XPROGHANDLE program_handle, _out_ XTV_EVENT_REPORTED_VIEWED_INFO *reported_viewed);

 /*************************************************************************************
  * Function: LPSXCTLGSER_GetXTVEventOfferID
  *
  * Description: To get the event offer ID..
  *
  * Returns:
  *   XSTATUS_OK    on successful retrieval.
  *   XSTATUS_ERROR otherwise.
  *
  * Parameters: catalog_handle  _IN_   : Catalog Hande
  *             program_handle  _IN_   : Program Handle
  *             offer_id        _OUT_  : Pointer to ULONG offer_id.
  ***********************************************************************************/
 XSTATUS LPSXCTLGSER_GetXTVEventOfferID(_in_ XCATHANDLE catalog_handle,
         _in_ XPROGHANDLE program_handle, _in_ ULONG *offer_id);

 /*************************************************************************************
  * Function: LPSXCTLGSER_SetXTVEventOfferID
  *
  * Description: To set the event offer ID.
  *
  * Returns:
  *   XSTATUS_OK    on successful retrieval.
  *   XSTATUS_ERROR otherwise.
  *
  * Parameters: catalog_handle  _IN_   : Catalog Hande
  *             program_handle  _IN_   : Program Handle
  *             offer_id        _OUT_  : offer id.
  ***********************************************************************************/
 XSTATUS LPSXCTLGSER_SetXTVEventOfferID(_in_ XCATHANDLE catalog_handle,
        _in_ XPROGHANDLE program_handle, _in_ ULONG offer_id);

 /****************************************************************************
  * Function:      LPSXCTLGSER_GetEventGroupID
  *
  * Description:   To Get the group ID from catalog
  *
  * Returns:
  *    XSTATUS_OK    on successful retrieval.
  *    XSTATUS_ERROR otherwise.
  *
  * Parameters:
  *    catalog_handle    _IN_   : Catalog Hande
  *    program_handle    _IN_   : Program Handle
  *    group_program_id  _OUT_  : Group ID string
  ****************************************************************************/
  XSTATUS LPSXCTLGSER_GetEventGroupID(_in_ XCATHANDLE catalog_handle,
          _in_ XPROGHANDLE program_handle,_out_ XUCHAR * group_program_id);

  /****************************************************************************/
 /* Function:     LPSXCTLGSER_SetXTVEventRentalExpiryDate                        */
 /* Description:    */
 /* Returns:                                                                 */
 /*            OK -  */
 /* XTV catalog successfully                                                 */
 /* Parameters:
 /*                            _in_ XCATHANDLE catalog_handle               */
 /*                            _in_ XPROGHANDLE program_handle               */
 /*                            _in_ XULONG offer_id               */
 /*                            __in_ XULONG rental_expiry_date               */
 /****************************************************************************/
 XSTATUS LPSXCTLGSER_SetXTVEventRentalExpiryDate(_in_ XCATHANDLE catalog_handle, _in_ XPROGHANDLE program_handle,
               _in_ XULONG offer_id,_in_ XULONG rental_expiry_date);
#endif /* FEATURE_HEP_BILL_ON_VIEW */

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
 XSTATUS
     LPSXCTLGSER_SetOPPVIdentifier(_in_ XCATHANDLE catalog_handle,
                 _in_ XPROGHANDLE program_handle, _in_ USHORT length, _in_ UBYTE *content_id);

 /*********************************************************************/
 /* Function: LPSXCTLGSER_GetXTVEventDescription                           */
 /*                                                                   */
 /* Description:                                                      */
 /*                                                                   */
 /* Returns:                                                          */
 /*   XSTATUS            :                                            */
 /*                      :                                            */
 /* Parameters:                                                       */
 /*********************************************************************/
 XSTATUS
     LPSXCTLGSER_GetXTVEventDescription(_in_ XCATHANDLE catalog_handle,
         _in_ XPROGHANDLE program_handle, _out_ XUCHAR * event_description,
         _out_ XUSHORT * length);

 /*********************************************************************/
 /* Function: LPSXCTLGSER_SetXTVEventDescription                           */
 /*                                                                   */
 /* Description:                                                      */
 /*                                                                   */
 /* Returns:                                                          */
 /*   XSTATUS            :                                            */
 /*                      :                                            */
 /* Parameters:                                                       */
 /*********************************************************************/
 XSTATUS
     LPSXCTLGSER_SetXTVEventDescription(_in_ XCATHANDLE catalog_handle,
         _in_ XPROGHANDLE program_handle, _in_ XUCHAR * event_description,
         _in_ XULONG length);

 /*********************************************************************/
 /* Function: LPSXCTLGSER_GetXTVEventDisplayInfoDescription                */
 /*                                                                   */
 /* Description:                                                      */
 /*                                                                   */
 /* Returns:                                                          */
 /*   XSTATUS            :                                            */
 /*                      :                                            */
 /* Parameters:                                                       */
 /*********************************************************************/
 XSTATUS
     LPSXCTLGSER_GetXTVEventDisplayInfoDescription(_in_ XCATHANDLE catalog_handle,
         _in_ XPROGHANDLE program_handle, _out_ XUCHAR * event_display_info,
         _in_out_ XUSHORT *length);

 /*********************************************************************/
 /* Function: LPSXCTLGSER_SetXTVEventDisplayInfoDescription                */
 /*                                                                   */
 /* Description:                                                      */
 /*                                                                   */
 /* Returns:                                                          */
 /*   XSTATUS            :                                            */
 /*                      :                                            */
 /* Parameters:                                                       */
 /*********************************************************************/
 XSTATUS
     LPSXCTLGSER_SetXTVEventDisplayInfoDescription(_in_ XCATHANDLE catalog_handle,
         _in_ XPROGHANDLE program_handle, _in_ XUCHAR * event_display_info,
         _in_ XULONG length);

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
 /* Function: LPSXCTLGSER_SetXTVEventRating                                */
 /*                                                                   */
 /* Description:                                                      */
 /*                                                                   */
 /* Returns:                                                          */
 /*   XSTATUS            :                                            */
 /*                      :                                            */
 /* Parameters:                                                       */
 /*********************************************************************/
 XSTATUS
     LPSXCTLGSER_SetXTVEventRating(_in_ XCATHANDLE catalog_handle,
         _in_ XPROGHANDLE program_handle, _in_ XUCHAR rating);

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
 /* Function: LPSXCTLGSER_SetXTVEventGenere                                */
 /*                                                                   */
 /* Description:                                                      */
 /*                                                                   */
 /* Returns:                                                          */
 /*   XSTATUS            :                                            */
 /*                      :                                            */
 /* Parameters:                                                       */
 /*********************************************************************/
 XSTATUS
     LPSXCTLGSER_SetXTVEventGenere(_in_ XCATHANDLE catalog_handle,
         _in_ XPROGHANDLE program_handle, _in_ XUCHAR genere);

 /*********************************************************************/
 /* Function: LPSXCTLGSER_GetXTVEventCatchupStartTime                                */
 /*                                                                   */
 /* Description:This function is used to get the start time of a Catchup event.                */
 /* This requirement is for a catch-up event.                                 */
 /* Currently there is no "date" field in the "my VOD" section which,is used to give     */
 /* information regarding the date and time during which the event was live broadcast-ed. */
 /* in the my VOD screen, the start time needs to be displayed as well.               */
 /* Currently for PDL events XTV is storing the download start time value             */
 /* into the property E_XCATALOG_PROP_START_TIME.                      */
 /* E_XCATALOG_PROP_START_TIME  is meant to be set when we use scheduled based   */
 /* download  and the same is set only when the content part of the NFF is requested    */
 /* for downloading. Since this property is already used for scheduled downloads,        */
 /* a new property is introduced by XTV to store the Start time of a catch-up event      */
 /* in the xcatalog named as E_XCATALOG_PROP_CATCHUP_BROADCAST_START_TIME.   */
 /*                                                                   */
 /* Returns:                                                          */
 /*   XSTATUS            :  XSTATUS_OK if successfull,                                          */
 /*                              XSTATUS_ERROR if failed                                            */
 /*                        :                                         */
 /* Parameters:  _in_ XCATHANDLE catalog_handle,                                                     */
 /*                   _in_ XPROGHANDLE program_handle,                                               */
 /*                   _out_ XULONG *catchup_evt_start_time                                        */
 /*********************************************************************/
 XSTATUS
     LPSXCTLGSER_GetXTVEventCatchupStartTime(_in_ XCATHANDLE catalog_handle,
         _in_ XPROGHANDLE program_handle, _out_ XULONG *catchup_evt_start_time);

 /*********************************************************************/
 /* Function: LPSXCTLGSER_SetXTVEventCatchupStartTime                                */
 /*                                                                   */
 /* Description:This function is used to set the start time of a Catchup event.                */
 /* This requirement is for a catch-up event.                                 */
 /* Currently there is no "date" field in the "my VOD" section which,is used to give     */
 /* information regarding the date and time during which the event was live broadcast-ed. */
 /* in the my VOD screen, the start time needs to be displayed as well.               */
 /* Currently for PDL events XTV is storing the download start time value             */
 /* into the property E_XCATALOG_PROP_START_TIME.                       */
 /* E_XCATALOG_PROP_START_TIME  is meant to be set when we use scheduled based   */
 /* download  and the same is set only when the content part of the NFF is requested    */
 /* for downloading. Since this property is already used for scheduled downloads,        */
 /* a new property is introduced by XTV to store the Start time of a catch-up event      */
 /* in the xcatalog named as E_XCATALOG_PROP_CATCHUP_BROADCAST_START_TIME.   */
 /*                                                                   */
 /* Returns:                                                          */
 /*   XSTATUS            :XSTATUS_OK if successfull,                                            */
 /*                             XSTATUS_ERROR if failed                                              */
 /*                      :                                            */
 /* Parameters: _in_ XCATHANDLE catalog_handle,                                                   */
 /*                  _in_ XPROGHANDLE program_handle,                                                    */
 /*                  _in_ XULONG catchup_evt_start_time                                                  */
 /*********************************************************************/
 XSTATUS
     LPSXCTLGSER_SetXTVEventCatchupStartTime(_in_ XCATHANDLE catalog_handle,
         _in_ XPROGHANDLE program_handle, _in_ XULONG catchup_evt_start_time);

 /*********************************************************************/
 /* Function: LPSXCTLGSER_GetXTVEventContent                               */
 /*                                                                   */
 /* Description:                                                      */
 /*                                                                   */
 /* Returns:                                                          */
 /*   XSTATUS            :                                            */
 /*                      :                                            */
 /* Parameters:                                                       */
 /*********************************************************************/
 XSTATUS
     LPSXCTLGSER_GetXTVEventContent(_in_ XCATHANDLE catalog_handle,
         _in_ XPROGHANDLE program_handle, _in_ XUCHAR *content);

 /*********************************************************************/
 /* Function: LPSXCTLGSER_SetXTVEventContent                               */
 /*                                                                   */
 /* Description:                                                      */
 /*                                                                   */
 /* Returns:                                                          */
 /*   XSTATUS            :                                            */
 /*                      :                                            */
 /* Parameters:                                                       */
 /*********************************************************************/
 XSTATUS
     LPSXCTLGSER_SetXTVEventContent(_in_ XCATHANDLE catalog_handle,
         _in_ XPROGHANDLE program_handle, _in_ XUCHAR content);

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
 /* Function: LPSXCTLGSER_GetXTVEventBookingPriority                       */
 /*                                                                   */
 /* Description:                                                      */
 /*                                                                   */
 /* Returns:                                                          */
 /*   XSTATUS            :                                            */
 /*                      :                                            */
 /* Parameters:                                                       */
 /*********************************************************************/
 XSTATUS
     LPSXCTLGSER_GetXTVEventBookingPriority(_in_ XCATHANDLE catalog_handle,
         _in_ XPROGHANDLE program_handle, _out_ XULONG *booking_priority);

 /*********************************************************************/
 /* Function: LPSXCTLGSER_SetXTVEventBookingPriority                       */
 /*                                                                   */
 /* Description:                                                      */
 /*                                                                   */
 /* Returns:                                                          */
 /*   XSTATUS            :                                            */
 /*                      :                                            */
 /* Parameters:                                                       */
 /*********************************************************************/
 XSTATUS
     LPSXCTLGSER_SetXTVEventBookingPriority(_in_ XCATHANDLE catalog_handle,
         _in_ XPROGHANDLE program_handle, _in_ XULONG booking_priority);

 /*********************************************************************/
 /* Function: LPSXCTLGSER_GetXTVEventDiskPartitionType                     */
 /*                                                                   */
 /* Description:                                                      */
 /*                                                                   */
 /* Returns:                                                          */
 /*   XSTATUS            :                                            */
 /*                      :                                            */
 /* Parameters:                                                       */
 /*********************************************************************/
 XSTATUS
     LPSXCTLGSER_GetXTVEventDiskPartitionType(_in_ XCATHANDLE catalog_handle,
         _in_ XPROGHANDLE program_handle, _out_ XULONG *disk_partition_type);

 /*********************************************************************/
 /* Function: LPSXCTLGSER_SetXTVEventDiskPartitionType                     */
 /*                                                                   */
 /* Description:                                                      */
 /*                                                                   */
 /* Returns:                                                          */
 /*   XSTATUS            :                                            */
 /*                      :                                            */
 /* Parameters:                                                       */
 /*********************************************************************/
 XSTATUS
     LPSXCTLGSER_SetXTVEventDiskPartitionType(_in_ XCATHANDLE catalog_handle,
         _in_ XPROGHANDLE program_handle, _in_ XULONG disk_partition_type);

 /*********************************************************************/
 /* Function: LPSXCTLGSER_GetXTVEventRecordedDiskSpace                     */
 /*                                                                   */
 /* Description:                                                      */
 /*                                                                   */
 /* Returns:                                                          */
 /*   XSTATUS            :                                            */
 /*                      :                                            */
 /* Parameters:                                                       */
 /*********************************************************************/
 XSTATUS
     LPSXCTLGSER_GetXTVEventRecordedDiskSpace(_in_ XCATHANDLE catalog_handle,
         _in_ XPROGHANDLE program_handle, _out_ XULONG *recorded_disk_space);

 /*********************************************************************/
 /* Function: LPSXCTLGSER_GetXTVEventEstimatedDiskSpace                    */
 /*                                                                   */
 /* Description:                                                      */
 /*                                                                   */
 /* Returns:                                                          */
 /*   XSTATUS            :                                            */
 /*                      :                                            */
 /* Parameters:                                                       */
 /*********************************************************************/
 XSTATUS
     LPSXCTLGSER_GetXTVEventEstimatedDiskSpace(_in_ XCATHANDLE catalog_handle,
         _in_ XPROGHANDLE program_handle, _out_ XULONG *estimated_disk_space);

 /*********************************************************************/
 /* Function: LPSXCTLGSER_GetXTVEventDiskStorageType                       */
 /*                                                                   */
 /* Description:                                                      */
 /*                                                                   */
 /* Returns:                                                          */
 /*   XSTATUS            :                                            */
 /*                      :                                            */
 /* Parameters:                                                       */
 /*********************************************************************/
 XSTATUS
     LPSXCTLGSER_GetXTVEventDiskStorageType(_in_ XCATHANDLE catalog_handle,
         _in_ XPROGHANDLE program_handle, _out_ XBOOL *disk_storing_type);

 /*********************************************************************/
 /* Function: LPSXCTLGSER_SetXTVEventDiskStorageType                       */
 /*                                                                   */
 /* Description:                                                      */
 /*                                                                   */
 /* Returns:                                                          */
 /*   XSTATUS            :                                            */
 /*                      :                                            */
 /* Parameters:                                                       */
 /*********************************************************************/
 XSTATUS
     LPSXCTLGSER_SetXTVEventDiskStorageType(_in_ XCATHANDLE catalog_handle,
         _in_ XPROGHANDLE program_handle, _out_ XBOOL disk_storing_type);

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
 /* Function: LPSXCTLGSER_SetXTVEventViewedStatus                          */
 /*                                                                   */
 /* Description:                                                      */
 /*                                                                   */
 /* Returns:                                                          */
 /*   XSTATUS            :                                            */
 /*                      :                                            */
 /* Parameters:                                                       */
 /*********************************************************************/
 XSTATUS
     LPSXCTLGSER_SetXTVEventViewedStatus(_in_ XCATHANDLE catalog_handle,
         _in_ XPROGHANDLE program_handle, _in_ XBOOL viewed_status);

 /*********************************************************************/
 /* Function         :  LPSXCTLGSER_GetXTVEventRecordStrategy               */
 /*                                                                    */
 /* Description      :  Reads the catalog property                     */
 /*                     'E_XCATALOG_PROP_STRATEGY_RECORD'              */
 /*                     of the recorded event                          */
 /*                                                                    */
 /* Returns          :  XSTATUS_OK - succesfull,                       */
 /*                     XSTATUS_ERROR -Otherwise Error value           */
 /*                                                                    */
 /* Parameters       :                                                 */
 /*           _in_ XCATHANDLE - Handle for the Catalog                 */
 /*           _in_ XPROGHANDLE- Handle for the Item in the catalog     */
 /*           _in_ XBOOL      - Bool value of property(Strategy)       */
 /*********************************************************************/
 XSTATUS
     LPSXCTLGSER_GetXTVEventRecordStrategy(_in_ XCATHANDLE catalog_handle,
         _in_ XPROGHANDLE program_handle, _out_ XBOOL *record_strategy);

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
  /* Function     :  LPSXCTLGSER_GetXTVEventFullyViewedStatus               */
  /*                                                                   */
  /* Description  :  Gets the value of Fully viewed property           */
  /*                 (E_XCATALOG_PROP_IS_FULLY_VIEWED)of RecordedEvent */
  /*                                                                   */
  /* Returns      :  XSTATUS_OK - succesfull,                          */
  /*                 XSTATUS_ERROR -Otherwise Error value              */
  /*                                                                   */
  /* Parameters:                                                       */
  /*           _in_ XCATHANDLE - Handle for the Catalog                */
  /*           _in_ XPROGHANDLE- Handle for the Item in the catalog    */
  /*           _out_ XBOOL      - Bool value of property               */
  /*********************************************************************/
  XSTATUS
      LPSXCTLGSER_GetXTVEventFullyViewedStatus(_in_ XCATHANDLE catalog_handle,
          _in_ XPROGHANDLE program_handle, _in_ XBOOL *fully_viewed_status);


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
 /* Function: LPSXCTLGSER_SetXTVEventPlayBackPosition                      */
 /*                                                                   */
 /* Description:   Sets the playback position                         */
 /*                                                                   */
 /* Returns:                                                          */
 /*   XSTATUS            :   XSTATUS_OK on success                    */
 /*                      :                                            */
 /* Parameters: catalog_handle - Catalog Handle                       */
 /*             program_handle - Program Handle                       */
 /*             play_back_position - Playback Position                */
 /*********************************************************************/
 XSTATUS
     LPSXCTLGSER_SetXTVEventPlayBackPosition(_in_ XCATHANDLE catalog_handle,
         _in_ XPROGHANDLE program_handle, _in_ XULONG play_back_position);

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
#ifdef FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE
 /*********************************************************************/
 /* Function: LPSXCTLGSER_ClearXTVEventToCSERBooking                  */
 /*                                                                   */
 /* Description: To clear all the flags set while trying  to do       */
 /* a scheduled booking and failed for an already booked PT event     */
 /*                                                                   */
 /* Returns:                                                          */
 /*          OK - If Booking type is set to XTV catalog successfully  */
 /* Parameters:  _in_ XCATHANDLE catalog_handle                       */
 /*              _in_ XPROGHANDLE program_handle                      */
 /*              _in_ F_XBOOKING_TYPE  booking_type                   */
 /*********************************************************************/
  XSTATUS
     LPSXCTLGSER_ClearXTVEventToCSERBooking(_in_ XCATHANDLE catalog_handle,
         _in_ XPROGHANDLE program_handle, _in_ XTV_BOOKING_TYPE booking_type);
#endif /*FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE*/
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
     LPSXCTLGSER_SetXTVEventBookingType(_in_ XCATHANDLE catalog_handle,
         _in_ XPROGHANDLE program_handle, _in_ XTV_BOOKING_TYPE booking_type);


 /*********************************************************************/
 /* Function: LPSXCTLGSER_SetXTVEventRecordResumeState                     */
 /*                                                                   */
 /* Description:                                                      */
 /*                                                                   */
 /* Returns:                                                          */
 /*   XSTATUS            :                                            */
 /*                      :                                            */
 /* Parameters:                                                       */
 /*********************************************************************/
 XSTATUS
     LPSXCTLGSER_SetXTVEventRecordResumeState(_in_ XCATHANDLE catalog_handle,
         _in_ XPROGHANDLE program_handle, _in_ XBOOL record_resumed);

 /*********************************************************************/
 /* Function: LPSXCTLGSER_GetXTVEventRecordResumeState                     */
 /*                                                                   */
 /* Description:                                                      */
 /*                                                                   */
 /* Returns:                                                          */
 /*   XSTATUS            :                                            */
 /*                      :                                            */
 /* Parameters:                                                       */
 /*********************************************************************/
 XSTATUS
     LPSXCTLGSER_GetXTVEventRecordResumeState(_in_ XCATHANDLE catalog_handle,
         _in_ XPROGHANDLE program_handle, _in_ XBOOL *record_resumed);

 /*********************************************************************/
 /* Function: LPSXCTLGSER_GetXTVPropLocaterEvent                                     */
 /*                                                                                               */
 /* Description:                                                                                 */
 /*                                                                   */
 /* Returns:                                                          */
 /*   XSTATUS            :                                            */
 /*                      :                                            */
 /* Parameters:                                                       */
 /*********************************************************************/
 XSTATUS
 LPSXCTLGSER_GetXTVPropLocaterEvent( _in_ XPROGRAM_ID prog_id,_out_ XDATA *property_data);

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
 /* Function: LPSXCTLGSER_GetXTVEventCopyProperty                          */
 /*                                                                   */
 /* Description:                                                      */
 /*                                                                   */
 /* Returns:                                                          */
 /*   XSTATUS            :                                            */
 /*                      :                                            */
 /* Parameters:                                                       */
 /*********************************************************************/
 XSTATUS
     LPSXCTLGSER_GetXTVEventCopyProperty(_in_ XCATHANDLE catalog_handle,
         _in_ XPROGHANDLE program_handle, _in_ XBOOL *program_to_copy);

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
 /* Function: LPSXCTLGSER_SetXTVEventPlannerFlagsProperty                  */
 /*                                                                   */
 /* Description:                                                      */
 /*                                                                   */
 /* Returns:                                                          */
 /*   XSTATUS            :                                            */
 /*                      :                                            */
 /* Parameters:                                                       */
 /*********************************************************************/
 XSTATUS
     LPSXCTLGSER_SetXTVEventPlannerFlagsProperty(_in_ XCATHANDLE catalog_handle,
         _in_ XPROGHANDLE program_handle, _in_ XULONG  planner_flags);

 /*********************************************************************/
 /* Function: LPSXCTLGSER_GetXTVEventCopiedStatus                          */
 /*                                                                   */
 /* Description:                                                      */
 /*                                                                   */
 /* Returns:                                                          */
 /*   XSTATUS            :                                            */
 /*                      :                                            */
 /* Parameters:                                                       */
 /*********************************************************************/
 XSTATUS
     LPSXCTLGSER_GetXTVEventCopiedStatus(_in_ XCATHANDLE catalog_handle,
         _in_ XPROGHANDLE program_handle, _in_ XBOOL *program_copied);

 /*********************************************************************/
 /* Function: LPSXCTLGSER_GetXTVEventScheduleInfoAvailable                 */
 /*                                                                   */
 /* Description:                                                      */
 /*                                                                   */
 /* Returns:                                                          */
 /*   XSTATUS            :                                            */
 /*                      :                                            */
 /* Parameters:                                                       */
 /*********************************************************************/
 XSTATUS
     LPSXCTLGSER_GetXTVEventScheduleInfoAvailable(_in_ XCATHANDLE catalog_handle,
         _in_ XPROGHANDLE program_handle, _out_ XBOOL *schedule_info_available);

 /*********************************************************************/
 /* Function: LPSXCTLGSER_SetXTVEventScheduleInfoAvailable                 */
 /*                                                                   */
 /* Description:                                                      */
 /*                                                                   */
 /* Returns:                                                          */
 /*   XSTATUS            :                                            */
 /*                      :                                            */
 /* Parameters:                                                       */
 /*********************************************************************/
 XSTATUS
     LPSXCTLGSER_SetXTVEventScheduleInfoAvailable(_in_ XCATHANDLE catalog_handle,
         _in_ XPROGHANDLE program_handle, _in_ XBOOL schedule_info_available);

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
 /* Function: LPSXCTLGSER_StartPropertiesChangeProcess                     */
 /*                                                                   */
 /* Description:                                                      */
 /*                                                                   */
 /* Returns:                                                          */
 /*   XSTATUS            :                                            */
 /*                      :                                            */
 /* Parameters:                                                       */
 /*********************************************************************/
 XSTATUS
     LPSXCTLGSER_StartPropertiesChangeProcess(_in_ XCATHANDLE catalog_handle,
         _in_ XPROGHANDLE program_handle);

 /*********************************************************************/
 /* Function: LPSXCTLGSER_FinishPropertiesChangeProcess                    */
 /*                                                                   */
 /* Description:                                                      */
 /*                                                                   */
 /* Returns:                                                          */
 /*   XSTATUS            :                                            */
 /*                      :                                            */
 /* Parameters:                                                       */
 /*********************************************************************/
 XSTATUS
     LPSXCTLGSER_FinishPropertiesChangeProcess(_in_ XCATHANDLE catalog_handle,
         _in_ XPROGHANDLE program_handle, _in_ XBOOL commit);

 /*********************************************************************/
 /* Function: LPSXCTLGSER_AddItemToCatalog                                 */
 /*                                                                   */
 /* Description:                                                      */
 /*                                                                   */
 /* Returns:                                                          */
 /*   XSTATUS            :                                            */
 /*                      :                                            */
 /* Parameters:                                                       */
 /*********************************************************************/

 XSTATUS
     LPSXCTLGSER_AddEventToCatalog(_in_ XCATHANDLE catalog_handle, _in_ XTV_PROGRAM_EVENT_LOCATOR *event_program_loc,
         _in_ XTV_BOOKING_TYPE booking_type, _out_ XPROGHANDLE *program_handle,LPS_BOOKING_PURCHASE_INFO *purchaseInf);


 /* PDL Changes */
 /*********************************************************************/
 /* Function: LPSXCTLGSER_AddIPEventToCatalog                                 */
 /*                                                                   */
 /* Description:                                                      */
 /*                                                                   */
 /* Returns:                                                          */
 /*   XSTATUS            :                                            */
 /*                      :                                            */
 /* Parameters:                                                       */
 /*********************************************************************/
 XSTATUS
     LPSXCTLGSER_AddIPEventToCatalog(_in_ XCATHANDLE catalog_handle,
                                          _in_ XLOCATOR_IP_PROGRAM *ip_event_program_loc,
                                       _in_ XIP_PROGRAM_BOOKING_PARAMS *pBooking_params,
                                       _out_ XPROGHANDLE *program_handle);
 /* PDL Changes - END */
 /*********************************************************************/
 /* Function: LPSXCTLGSER_AddReviewBufferEventToCatalog                    */
 /*                                                                   */
 /* Description:                                                      */
 /*                                                                   */
 /* Returns:                                                          */
 /*   XSTATUS            :                                            */
 /*                      :                                            */
 /* Parameters:                                                       */
 /*********************************************************************/
 XSTATUS
     LPSXCTLGSER_AddReviewBufferEventToCatalog(_in_ XCATHANDLE catalog_handle,
         _in_ LOCATOR *rb_event_loc, _out_ XPROGHANDLE *program_handle);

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
 /* Function: LPSXCTLGSER_CancelXTVEventFromCatalog                        */
 /*                                                                   */
 /* Description:                                                      */
 /*                                                                   */
 /* Returns:                                                          */
 /*   XSTATUS            :                                            */
 /*                      :                                            */
 /* Parameters:                                                       */
 /*********************************************************************/
 XSTATUS
     LPSXCTLGSER_CancelXTVEventFromCatalog(_in_ XCATHANDLE catalog_handle,
         _in_ XPROGHANDLE program_handle, _in_ XULONG cancel_reason);

 /*********************************************************************/
 /* Function: LPSXCTLGSER_StopXTVEventRecordingFromCatalog                 */
 /*                                                                   */
 /* Description:                                                      */
 /*                                                                   */
 /* Returns:                                                          */
 /*   XSTATUS            :                                            */
 /*                      :                                            */
 /* Parameters:                                                       */
 /*********************************************************************/
 XSTATUS
     LPSXCTLGSER_StopXTVEventRecordingFromCatalog(_in_ XCATHANDLE catalog_handle,
         _in_ XPROGHANDLE program_handle, _in_ XULONG stop_reason);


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
 /* Function: LPSXCTLGSER_GetXTVEventEITRecordStartOffset                  */
 /*                                                                   */
 /* Description:                                                      */
 /*                                                                   */
 /* Returns:                                                          */
 /*   XSTATUS            :                                            */
 /*                      :                                            */
 /* Parameters:                                                       */
 /*********************************************************************/
 XSTATUS
     LPSXCTLGSER_GetXTVEventEITRecordStartOffset(_in_ XCATHANDLE catalog_handle,
         XPROGHANDLE program_handle, _out_ XLONG *record_offset);

 /*********************************************************************/
 /* Function: LPSXCTLGSER_GetXTVEventEITRecordEndOffset                    */
 /*                                                                   */
 /* Description:                                                      */
 /*                                                                   */
 /* Returns:                                                          */
 /*   XSTATUS            :                                            */
 /*                      :                                            */
 /* Parameters:                                                       */
 /*********************************************************************/
 XSTATUS
     LPSXCTLGSER_GetXTVEventEITRecordEndOffset(_in_ XCATHANDLE catalog_handle,
         XPROGHANDLE program_handle, _out_ XLONG *record_offset);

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
 /* Function: LPSXCTLGSER_GetXTVEventReviewBufferBookingInfo               */
 /*                                                                   */
 /* Description:                                                      */
 /*                                                                   */
 /* Returns:                                                          */
 /*   XSTATUS            :                                            */
 /*                      :                                            */
 /* Parameters:                                                       */
 /*********************************************************************/
 XSTATUS
     LPSXCTLGSER_GetXTVEventReviewBufferBookingInfo(_in_ XCATHANDLE catalog_handle,
         _in_ XPROGHANDLE program_handle,
         _out_ REVIEW_BUFFER_EVENT_BOOKING_INFO *booked_rb_event_info);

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
     LPSXCTLGSER_GetXTVEventPPVData(_in_ XCATHANDLE catalog_handle,
         _in_ XPROGHANDLE program_handle, _out_ LPS_BOOKING_PURCHASE_INFO *ppv_data);

 /*********************************************************************/
 /* Function: LPSXCTLGSER_SetXTVEventPPVData                               */
 /*                                                                   */
 /* Description:                                                      */
 /*                                                                   */
 /* Returns:                                                          */
 /*   XSTATUS            :                                            */
 /*                      :                                            */
 /* Parameters:                                                       */
 /*********************************************************************/
 XSTATUS
     LPSXCTLGSER_SetXTVEventPPVData(_in_ XCATHANDLE catalog_handle,
         _in_ XPROGHANDLE program_handle, _in_ LPS_BOOKING_PURCHASE_INFO *ppv_data);

 /*********************************************************************/
 /* Function: LPSXCTLGSER_SetXTVEventReminderInfo                          */
 /*                                                                   */
 /* Description:  Sets the auto tune timer for the reminder           */
 /*                                                                   */
 /* Returns:                                                          */
 /*   XSTATUS            :                                            */
 /*                      :                                            */
 /* Parameters:                                                       */
 /*********************************************************************/
 STATUS
     LPSXCTLGSER_SetXTVEventReminderInfo(_in_ XCATHANDLE catalog_handle,
         _in_ XPROGHANDLE program_handle,_in_ LOCATOR *event_locator);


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
void LPSXCTLGSER_ClearAutoTuneInformation(_in_ LOCATOR *xtv_event_locator);

 /*********************************************************************/
 /* Function: LPSXCTLGSER_SetXTVEventRecordProperty                        */
 /*                                                                   */
 /* Description: Set the catalog property                             */
 /*              E_XCATALOG_PROP_STRATEGY_RECORD                      */
 /*                                                                   */
 /* Returns:                                                          */
 /*   XSTATUS            :                                            */
 /*                      :                                            */
 /* Parameters:                                                       */
 /*********************************************************************/
 XSTATUS
     LPSXCTLGSER_SetXTVEventRecordProperty(_in_ XCATHANDLE catalog_handle,
         _in_ XPROGHANDLE program_handle, _in_ XBOOL is_record);

 /*********************************************************************/
 /* Function: LPSXCTLGSER_SetXTVEventRemindProperty                        */
 /*                                                                   */
 /* Description: Set the catalog property                             */
 /*              E_XCATALOG_PROP_STRATEGY_REMIND                      */
 /*                                                                   */
 /* Returns:                                                          */
 /*   XSTATUS            :                                            */
 /*                      :                                            */
 /* Parameters:                                                       */
 /*********************************************************************/
 XSTATUS
     LPSXCTLGSER_SetXTVEventRemindProperty(_in_ XCATHANDLE catalog_handle,
         _in_ XPROGHANDLE program_handle, _in_ XBOOL is_remind);

 /*********************************************************************/
 /* Function: LPSXCTLGSER_GetXTVEventRemindProperty                        */
 /*                                                                   */
 /* Description: Get the remind property from catalog                             */
 /*              E_XCATALOG_PROP_STRATEGY_REMIND                      */
 /*                                                                   */
 /* Returns:                                                          */
 /*   XSTATUS            :    XSTATUS_OK if sucessful else                                       */
 /*                      :               return XSTATUS_ERROR                              */
 /*                                                                                                                      */
 /* Parameters       : _in_ XCATHANDLE catalog_handle,                                         */
 /*                           _in_ XPROGHANDLE program_handle,                                    */
 /*                            _out_ XBOOL *is_remind                                                      */
 /*********************************************************************/
 XSTATUS
     LPSXCTLGSER_GetXTVEventRemindProperty(_in_ XCATHANDLE catalog_handle,
         _in_ XPROGHANDLE program_handle, _out_ XBOOL *is_remind);

 /*********************************************************************/
 /* Function: LPSXCTLGSER_GetXTVEventTempProperty                     */
 /*                                                                   */
 /* Description: Get the catalog property (E_XCATALOG_PROP_TEMP)      */
 /*                                                                   */
 /* Returns: XSTATUS : XSTATUS_OK if sucessful else XSTATUS_ERROR     */
 /*                                                                   */
 /* Parameters: _in_ XCATHANDLE catalog_handle 						  */
 /*             _in_ XPROGHANDLE program_handle 				      */
 /*             _out_ XBOOL *is_temp 						          */
 /*********************************************************************/
XSTATUS LPSXCTLGSER_GetXTVEventTempProperty(_in_ XCATHANDLE catalog_handle,
    _in_ XPROGHANDLE program_handle, _out_ XBOOL *is_temp);

 /*********************************************************************/
 /* Function: LPSXCTLGSER_SetXTVEventTempProperty                          */
 /*                                                                   */
 /* Description: Set the catalog property E_XCATALOG_PROP_TEMP        */
 /*                                                                   */
 /* Returns:                                                          */
 /*   XSTATUS            :                                            */
 /*                      :                                            */
 /* Parameters:                                                       */
 /*********************************************************************/
 XSTATUS
     LPSXCTLGSER_SetXTVEventTempProperty(_in_ XCATHANDLE catalog_handle,
         _in_ XPROGHANDLE program_handle, _in_ XBOOL is_temp);

 /*********************************************************************/
 /* Function: LPSXCTLGSER_GetXTVEventCridInfo                              */
 /*                                                                   */
 /* Description: Get the CRID_INFO of an event to catalog             */
 /*                                                                   */
 /* Returns:                                                          */
 /*   XSTATUS            :                                            */
 /*                      :                                            */
 /* Parameters:                                                       */
 /*********************************************************************/
 XSTATUS
     LPSXCTLGSER_GetXTVEventCridInfo(_in_ XCATHANDLE catalog_handle,
         _in_ XPROGHANDLE program_handle, _out_ CRID_INFO *crid_info);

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
 /* Function: LPSXCTLGSER_GetXTVEventReminderShownProp                             */
 /*                                                                   */
 /* Description:              */
 /*                                                                   */
 /* Returns:                                                          */
 /*   XSTATUS            :                                            */
 /*                      :                                            */
 /* Parameters:                                                       */
 /*********************************************************************/
 XSTATUS
     LPSXCTLGSER_GetXTVEventReminderShownProp(    _in_ XCATHANDLE catalog_handle,
                                                         _in_ XPROGHANDLE program_handle,
                                                         _out_ XULONG *Val);
 /*********************************************************************/
 /* Function: LPSXCTLGSER_SetXTVEventReminderShownProp                             */
 /*                                                                   */
 /* Description:              */
 /*                                                                   */
 /* Returns:                                                          */
 /*   XSTATUS            :                                            */
 /*                      :                                            */
 /* Parameters:                                                       */
 /*********************************************************************/
 XSTATUS
     LPSXCTLGSER_SetXTVEventReminderShownProp(    _in_ XCATHANDLE catalog_handle,
                                                         _in_ XPROGHANDLE program_handle,
                                                         _in_ XULONG Val);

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
     LPSXCTLGSER_ClearReminderInformation( _in_ XPROGHANDLE xtv_prog_handle);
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
 /* Function: LPSXCTLGSER_GetMatchingEventListFromCatalog                  */
 /*                                                                   */
 /* Description: Get the matching event list                          */
 /*                                                                   */
 /* Returns:                                                          */
 /*   XSTATUS            :                                            */
 /*                      :                                            */
 /* Parameters:                                                       */
 /*********************************************************************/
 XSTATUS
     LPSXCTLGSER_GetMatchingEventListFromCatalog(_in_ XCATHANDLE catalog_handle,
         _in_ XTV_PROGRAM_EVENT_LOCATOR *event_program_loc,
         _out_ XPROGHANDLE *program_handle_list, _in_out_ XULONG *program_handle_list_size);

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
 /* Function: LPSXCTLGSER_OpenXTVDownloadedprogramCatalog               */
 /*                                                                     */
 /* Description:  Open the downloaded program catalog handler           */
 /*                                                                     */
 /* Returns:                                                            */
 /*  XSTATUS            :                                               */
 /*                     :                                               */
 /* Parameters:                                                         */
 /*********************************************************************/
 XSTATUS
    LPSXCTLGSER_OpenXTVDownloadedprogramCatalog(void);

 /*********************************************************************/
 /* Function: LPSXCTLGSER_GetXTVDownloadedprogramCatalogHandle       */
 /*                                                                  */
 /* Description:   Get the downlaoded program catalog handler        */
 /*                                                                  */
 /* Returns: catalog handle                                          */
 /*                                                                  */
 /* Parameters:                                                      */
 /*********************************************************************/
 XCATHANDLE
    LPSXCTLGSER_GetXTVDownloadedprogramCatalogHandle(void);

 /*********************************************************************/
 /* Function: LPSXCTLGSER_CloseXTVDownloadedprogramCatalog           */
 /*                                                                  */
 /* Description:   Close the downloaded program catalog handler      */
 /*                                                                  */
 /* Returns:                                                         */
 /*   XSTATUS            :                                           */
 /*                      :                                           */
 /* Parameters:                                                      */
 /*********************************************************************/
 XSTATUS
    LPSXCTLGSER_CloseXTVDownloadedprogramCatalog(void);

 /*********************************************************************/
 /* Function: LPSXCTLGSER_SetXTVEventResolutionType                           */
 /*                                                                  */
 /* Description:   Sets the event resolution type in the catalog proerty      */
 /*                                                                  */
 /* Returns:                                                         */
 /*   XSTATUS                                                        */
 /*                                                                  */
 /* Parameters:                                                      */
 /*********************************************************************/
 XSTATUS
     LPSXCTLGSER_SetXTVEventResolutionType(_in_ XCATHANDLE catalog_handle,
         _in_ XPROGHANDLE program_handle, _in_  XULONG  xresolution_type);

 /*********************************************************************/
 /* Function: LPSXCTLGSER_GETXTVEventNumberProperty                        */
 /*                                                                   */
 /* Description: Get the property of the proghandle in the            */
 /*              given catalog and the property name                  */
 /*                                                                   */
 /* Returns:                                                          */
 /*   XSTATUS            :                                            */
 /*                      :                                            */
 /* Parameters:                                                       */
 /*********************************************************************/

 XSTATUS
     LPSXCTLGSER_GetXTVPropEventStatus(_in_ XCATHANDLE catalog_handle,
     _in_ XPROGHANDLE program_handle, _out_ XULONG *property_value);

 /*********************************************************************/
 /* Function: LPSXCTLGSER_GetXTVPropCancelled                                  */
 /*                                                                                               */
 /* Description: Get the property of the proghandle in the                        */
 /*              given catalog and the property name                      */
 /*                                                                                                   */
 /* Returns:                                                                                      */
 /*   XSTATUS            :                                                                        */
 /*                      :                                                                        */
 /* Parameters:                                                                              */
 /*********************************************************************/
 XSTATUS
     LPSXCTLGSER_GetXTVPropCancelled(_in_ XCATHANDLE catalog_handle,
         _in_ XPROGHANDLE program_handle, _out_ XBOOL *is_cancelled);
 /*********************************************************************/
 /* Function: LPSXCTLGSER_GetXprogID                                       */
 /*                                                                   */
 /* Description: Get the program id in the given xconnection          */
 /*                                                                   */
 /* Returns:                                                          */
 /*   XSTATUS            :                                            */
 /*                      :                                            */
 /* Parameters:                                                       */
 /*********************************************************************/
 XSTATUS
 LPSXCTLGSER_GetXprogID(_in_ XCONNECTION xconn, _out_ XPROGRAM_ID *xprog_id);

 /*********************************************************************/
 /* Function: LPSXCTLGSER_GETXTVProgramInfo                                */
 /*                                                                   */
 /* Description: Get the program info of the program id in the general catalog */
 /*                                                                   */
 /* Returns:                                                          */
 /*   XSTATUS            :                                            */
 /*                      :                                            */
 /* Parameters:                                                       */
 /*********************************************************************/
 XSTATUS
 LPSXCTLGSER_GETXTVProgramInfo(XPROGRAM_ID prog_id ,XPVR_PROGRAM_INFO *xpvr_program_info);

 /* Latish - PDL Scrambled changes */

 XSTATUS
     LPSXCTLGSER_SetXTVEventAssetID(_in_ XCATHANDLE catalog_handle,
                                       _in_ XPROGHANDLE program_handle,
                                       _in_ XUCHAR* asset_id,
                                       _in_ XULONG asset_id_len);

 XSTATUS
     LPSXCTLGSER_SetXTVEventFECMData(_in_ XCATHANDLE catalog_handle,
                                          _in_ XPROGHANDLE program_handle,
                                          _in_ XUCHAR* fecm,
                                          _in_ XULONG fecm_len);

 XSTATUS
     LPSXCTLGSER_GetPDLEventProgressivePlaybackOption(_in_ XCATHANDLE     catalog_handle,
                                                                _in_ XPROGHANDLE     program_handle,
                                                                _out_ XBOOL*     progressive_playback_allowed);

 XSTATUS
     LPSXCTLGSER_SetPDLEventProgressivePlaybackOption(_in_ XCATHANDLE     catalog_handle,
                                                                _in_ XPROGHANDLE     program_handle,
                                                                _in_ XBOOL       progressive_playback_allowed);

 XSTATUS
     LPSXCTLGSER_GetXTVEventContentStatus(_in_ XCATHANDLE         catalog_handle,
                                                  _in_ XPROGHANDLE       program_handle,
                                                  _out_ XCONTENT_STATUS* content_status );

 XSTATUS
     LPSXCTLGSER_GetXTVEventDownloadStatus(_in_ XCATHANDLE                        catalog_handle,
                                                     _in_ XPROGHANDLE                    program_handle,
                                                     _out_ XDOWNLOAD_BOOKING_STATUS*     download_status );

 XSTATUS
     LPSXCTLGSER_IsDownloadEvent(_in_  XCATHANDLE     catalog_handle,
                                     _in_  XPROGHANDLE   program_handle,
                                     _out_ XBOOL*            is_download);

 XSTATUS
     LPSXCTLGSER_SetXTVEventExpectedSize(_in_  XCATHANDLE     catalog_handle,
                                             _in_  XPROGHANDLE   program_handle,
                                             _in_  XULONG        expected_size);

 /* Latish - PDL Scrambled changes  - END */

 /*********************************************************************/
 /* Function: LPSXCTLGSER_FindEventInCatalog                               */
 /*                                                                   */
 /* Description: find the event in to the catalog                     */
 /*                                                                   */
 /*                                                                   */
 /* Returns:                                                          */
 /*   XSTATUS            :  XSTATUS_OK if event find in catalog       */
 /*                      :                                            */
 /* Parameters:      _in_ XCATHANDLE catalog_handle                   */
 /*              _in_ XTV_PROGRAM_EVENT_LOCATOR *prog_event_loc       */
 /*              _out_ XPROGHANDLE *program_handle                    */
 /*********************************************************************/
 XSTATUS
     LPSXCTLGSER_FindEventInCatalog(_in_ XCATHANDLE catalog_handle,
         _in_ XTV_PROGRAM_EVENT_LOCATOR *prog_event_loc, _out_ XPROGHANDLE *program_handle);

 /*********************************************************************/
 /* Function: LPSXCTLGSER_GetXTVEventResolutionType                */
 /*                                                                   */
 /* Description: function will return the event resolution type */
 /*                                                                   */
 /*                                                                   */
 /* Returns:                                                          */
 /*   XSTATUS            :  XSTATUS_OK  if success fully get          */
 /*                          the service type                 */
 /*                      :                                            */
 /* Parameters:  _in_ XCATHANDLE catalog_handle                       */
 /*             _in_ XPROGHANDLE program_handle                       */
 /*             _out_ XULONG *service_type                */
 /*********************************************************************/
 XSTATUS
     LPSXCTLGSER_GetXTVEventResolutionType(_in_ XCATHANDLE catalog_handle,
         _in_ XPROGHANDLE program_handle, _out_ XULONG *xresolution_type);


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

#ifdef FEATURE_EXT_EVENT_INFO

 /****************************************************************************/
 /* Function:     LPSXCTLGSER_SetXTVExtendedEventDescription                      */
 /* Description:   API to set Extended event information to the XTV catalog  */
 /* Returns:                                                                 */
 /*          OK - If set info to XTV catalog successfully                    */
 /* Parameters:  _in_ XCATHANDLE catalog_handle                              */
 /*              _in_ XPROGHANDLE program_handle                             */
 /*              _in_ XUCHAR * extended_event_descr                          */
 /*              _in_  XUSHORT length                                            */
 /****************************************************************************/

 XSTATUS
     LPSXCTLGSER_SetXTVExtendedEventDescription(_in_ XCATHANDLE catalog_handle,
         _in_ XPROGHANDLE program_handle, _in_ XUCHAR * extended_event_descr, _in_  XUSHORT length);

 /****************************************************************************/
 /* Function:     LPSXCTLGSER_GetXTVExtendedEventDescription                      */
 /* Description:   API to get Extended event information from the XTV catalog*/
 /* Returns:                                                                 */
 /*          OK - If got info from XTV catalog successfully                  */
 /* Parameters:  _in_ XCATHANDLE catalog_handle                              */
 /*              _in_ XPROGHANDLE program_handle                             */
 /*              _out_ XUCHAR * extended_event_descr                         */
 /*              _in_out  XUSHORT length                                     */
 /****************************************************************************/

 XSTATUS
     LPSXCTLGSER_GetXTVExtendedEventDescription(_in_ XCATHANDLE catalog_handle,
         _in_ XPROGHANDLE program_handle, _out_ XUCHAR *extended_event_descr, _in_out_ XUSHORT *length);

#endif /*FEATURE_EXT_EVENT_INFO*/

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

 /*********************************************************************/
 /* Function: LPSXCTLGSER_SetXTVEventContentType                                */
 /*                                                                   */
 /* Description:                                                      */
 /*                                                                   */
 /* Returns:                                                          */
 /*   XSTATUS            :                                            */
 /*                      :                                            */
 /* Parameters:                                                       */
 /*********************************************************************/
 XSTATUS
     LPSXCTLGSER_SetXTVEventContentType(_in_ XCATHANDLE catalog_handle,
     _in_ XPROGHANDLE program_handle, _in_ UBYTE  content_type);

 /*********************************************************************/
 /* Function: LPSXCTLGSER_GetXTVEventContentType                                */
 /*                                                                   */
 /* Description:                                                      */
 /*                                                                   */
 /* Returns:                                                          */
 /*   XSTATUS            :                                            */
 /*                      :                                            */
 /* Parameters:                                                       */
 /*********************************************************************/
 XSTATUS
     LPSXCTLGSER_GetXTVEventContentType(_in_ XCATHANDLE catalog_handle,
     _in_ XPROGHANDLE program_handle, _in_ UBYTE*  content_type);

 /*********************************************************************/
 /* Function: LPSXCTLGSER_SetXTVEventAutoDeleteProperty                                */
 /*                                                                   */
 /* Description:                                                      */
 /*                                                                   */
 /* Returns:                                                          */
 /*   XSTATUS            :                                            */
 /*                      :                                            */
 /* Parameters:                                                       */
 /*********************************************************************/

 XSTATUS
     LPSXCTLGSER_SetXTVEventAutoDeleteProperty(_in_ XCATHANDLE catalog_handle,
         _in_ XPROGHANDLE program_handle, _in_ XBOOL is_auto_delete);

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

#ifdef FEATURE_IP_PDL
 /*********************************************************************/
 /* Function: LPSXCTLGSER_GetIPEventLocator                                */
 /*                                                                   */
 /* Description:  Get the IP Event Locator from the program and       */
 /*               catalog handler                                     */
 /*                                                                   */
 /* Returns:                                                          */
 /*      XSTATUS :   XSTATUS_OK - On successful                       */
 /*                  XSTATUS_ERROR otherwise                          */
 /*                                                                   */
 /* Parameters:      _in_ XCATHANDLE catalog_handle                   */
 /*                  _in_ XPROGHANDLE program_handle                  */
 /*                  _out_ LOCATOR *ip_event_locator                  */
 /*********************************************************************/
 XSTATUS
     LPSXCTLGSER_GetIPEventLocator(_in_ XCATHANDLE catalog_handle,
         _in_ XPROGHANDLE program_handle, _out_ LOCATOR *ip_event_locator);

#endif /*FEATURE_IP_PDL */

 /*********************************************************************/
 /* Function: LPSXCTLGSER_SetXTVEventOfferType                   */
 /*                                                                   */
 /* Description:   Set the offer type with XTV catalog            */
 /*                                                                   */
 /* Returns:                                                          */
 /*   XSTATUS                                                         */
 /*                                                                   */
 /* Parameters: _in_ XCATHANDLE catalog_handle                        */
 /*             _in_ XPROGHANDLE program_handle                       */
 /*             _in_ ULONG offer_type                      */
 /*********************************************************************/
 XSTATUS
     LPSXCTLGSER_SetXTVEventOfferType(_in_ XCATHANDLE catalog_handle,
                                       _in_ XPROGHANDLE program_handle,
                                       _in_ ULONG offer_type);

 /*********************************************************************/
 /* Function: LPSXCTLGSER_GetXTVEventOfferType                */
 /*                                                                   */
 /* Description: function will return the event offer type */
 /*                                                                   */
 /*                                                                   */
 /* Returns:                                                          */
 /*   XSTATUS            :  XSTATUS_OK  if success fully get          */
 /*                          the offer type                 */
 /*                      :                                            */
 /* Parameters:  _in_ XCATHANDLE catalog_handle                       */
 /*             _in_ XPROGHANDLE program_handle                       */
 /*             _out_ XUSHORT *xoffer_type                */
 /*********************************************************************/
XSTATUS LPSXCTLGSER_GetXTVEventOfferType(_in_ XCATHANDLE catalog_handle,
    _in_ XPROGHANDLE program_handle, _out_ XULONG *xoffer_type);

 /*********************************************************************/
 /* Function: LPSXCTLGSER_GetXTVEventEncryptionType                */
 /*                                                                   */
 /* Description: function will return the event encryption type */
 /*                                                                   */
 /*                                                                   */
 /* Returns:                                                          */
 /*   XSTATUS            :  XSTATUS_OK  if success fully get          */
 /*                          the encryption type                 */
 /*                      :                                            */
 /* Parameters:  _in_ XCATHANDLE catalog_handle                       */
 /*             _in_ XPROGHANDLE program_handle                       */
 /*             _out_ XUSHORT *encrytion_type                */
 /*********************************************************************/
  XSTATUS LPSXCTLGSER_GetXTVEventEncryptionType(_in_ XCATHANDLE catalog_handle,
                                        _in_ XPROGHANDLE program_handle,
                                        _out_ XULONG *encrytion_type);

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

 /*********************************************************************/
 /* Function: LPSXCTLGSER_GetXTVEventFinalExpirationDate                   */
 /*                                                                   */
 /* Description:   Get the XTV event final expiration date           */
 /*                                                                   */
 /* Returns:                                                          */
 /*   XSTATUS                                                         */
 /*                                                                   */
 /* Parameters: _in_ XCATHANDLE catalog_handle                        */
 /*             _in_ XPROGHANDLE program_handle                       */
 /*             _out_ ULONG *final_expiration_date                      */
 /*********************************************************************/

 XSTATUS
     LPSXCTLGSER_GetXTVEventFinalExpirationDate(_in_ XCATHANDLE catalog_handle,
                                           _in_ XPROGHANDLE program_handle,
                                           _out_ ULONG *final_expiration_date);
 /****************************************************************************/
 /* Function:     LPSXCTLGSER_SetXTVEventServiceType                      */
 /* Description:   API to set event service type                         */
 /* Returns:                                                     */
 /*          OK - If set info into XTV catalog successfully                  */
 /* Parameters:  _in_ XCATHANDLE catalog_handle                  */
 /*              _in_ XPROGHANDLE program_handle                 */
 /*              _in_ XUSHORT  xservice_type                     */
 /****************************************************************************/
 XSTATUS
    LPSXCTLGSER_SetXTVEventServiceType(_in_ XCATHANDLE catalog_handle,
    _in_ XPROGHANDLE program_handle, _in_ XUSHORT  xservice_type);

 /****************************************************************************/
 /* Function:     LPSXCTLGSER_GetXTVEventServiceType                      */
 /* Description:   API to get event service type                 */
 /* Returns:                                                         */
 /*          OK - If get info from XTV catalog successfully                  */
 /* Parameters:  _in_ XCATHANDLE catalog_handle                  */
 /*              _in_ XPROGHANDLE program_handle                 */
 /*              _out_ XSHORT  *xservice_type                        */
 /****************************************************************************/

 XSTATUS
    LPSXCTLGSER_GetXTVEventServiceType(_in_ XCATHANDLE catalog_handle,
        _in_ XPROGHANDLE program_handle, _out_ XSHORT  *xservice_type);

 /****************************************************************************/
 /* Function:     LPSXCTLGSER_SetXTVEventDVBServiceType                           */
 /* Description:  API to set event's dvb service type                        */
 /* Returns:                                                                 */
 /*          OK - If set info into XTV catalog successfully                  */
 /* Parameters:  _in_ XCATHANDLE catalog_handle                              */
 /*              _in_ XPROGHANDLE program_handle                             */
 /*              _in_ SERVICE_TYPE  dvb_service_type                         */
 /****************************************************************************/
 XSTATUS LPSXCTLGSER_SetXTVEventDVBServiceType(_in_ XCATHANDLE catalog_handle,
     _in_ XPROGHANDLE program_handle, _in_ SERVICE_TYPE  dvb_service_type);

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

 /****************************************************************************/
 /* Function:     LPSXCTLGSER_SetXTVEventExpirationDate                       */
 /* Description:   API to set event ExpirationDate                   */
 /* Returns:                                                         */
 /*          OK - If ExpirationDate set to XTV catalog successfully      */
 /* Parameters:  _in_ XCATHANDLE catalog_handle                  */
 /*              _in_ XPROGHANDLE program_handle                 */
 /*              _in_ XULONG  expiration_date                        */
 /****************************************************************************/
 XSTATUS
     LPSXCTLGSER_SetXTVEventExpirationDate(_in_ XCATHANDLE catalog_handle,
                                         _in_ XPROGHANDLE program_handle,
                                         _in_ XULONG expiration_date);

 /******************************************************************************/
 /* Function     : LPSXCTLGSER_GetXTVEventExpirationDate                            */
 /* Description  : API to get the ExpirationDate from XTV catalog              */
 /* Returns      : XSTATUS_OK- on Success,XSTATUS_ERROR- Otherwise             */
 /* Parameneters : _in_ XCATHANDLE catalog_handle                              */
 /*                _in_ XPROGHANDLE program_handle                             */
 /*                _out_ XULONG expiration_date                                */
 /******************************************************************************/
 XSTATUS
     LPSXCTLGSER_GetXTVEventExpirationDate(_in_ XCATHANDLE catalog_handle,
                                         _in_ XPROGHANDLE program_handle,
                                         _out_ XULONG* expiration_date);

 /****************************************************************************/
 /* Function:     LPSXCTLGSER_SetXTVEventPPVGracePeriod                      */
 /* Description:   API to set event Grace Period for OPPV and IPPV services                */
 /* Returns:                                                         */
 /*          OK - If IPPV/OPPV Grace Period set to XTV catalog successfully       */
 /* Parameters:  _in_ XCATHANDLE catalog_handle                  */
 /*              _in_ XPROGHANDLE program_handle                 */
 /*              _in_ PPV_TYPE ppv_type                 */
 /****************************************************************************/
 XSTATUS
     LPSXCTLGSER_SetXTVEventPPVGracePeriod(_in_ XCATHANDLE catalog_handle,
                                         _in_ XPROGHANDLE program_handle,
                                         _in_ PPV_TYPE ppv_type);

 /*********************************************************************/
 /* Function: LPSXCTLGSER_GetXTVEventBookingTime                           */
 /*                                                                   */
 /* Description: This function returns event booking time in UTC format*/
 /*                                                                   */
 /* Returns:                                                          */
 /*   XSTATUS            :  XSTATUS_OK on sucess  else XSTATUS_ERROR  */
 /*                                                                   */
 /* Parameters:     _in_ XCATHANDLE catalog_handle                    */
 /*                 _in_ XPROGHANDLE program_handle                   */
 /*                 _out_ XULONG *event_booking_time                  */
 /*********************************************************************/

 XSTATUS
 LPSXCTLGSER_GetXTVEventBookingTime(_in_ XCATHANDLE catalog_handle,
         _in_ XPROGHANDLE program_handle, _out_ XULONG *event_booking_time);

 /*********************************************************************/
 /* Function: LPSXCTLGSER_FindAllRefEventsInCatalog                                */
 /*                                                                   */
 /* Description: find the all ref events in the catalog                   */
 /*                                                                   */
 /*                                                                   */
 /* Returns:                                                          */
 /*   XSTATUS            :  XSTATUS_OK if event(s) found in catalog       */
 /*                      :                                            */
 /* Parameters:      _in_ XCATHANDLE catalog_handle                   */
 /*              _in_ XLOCATOR_EVENT *xtv_event_locator       */
 /*              _in_ XTIME *event_time       */
 /*              _in_ int *num_items_found        */
 /*              _out_ XPROGHANDLE *program_handle_list                   */
 /*********************************************************************/
 XSTATUS
     LPSXCTLGSER_FindAllRefEventsInCatalog(_in_ XCATHANDLE catalog_handle, _in_ XLOCATOR_EVENT *xtv_event_locator,
                             _in_ XTIME *event_time,_in_out_ int *num_items_found,_out_ XPROGHANDLE *program_handle_list);

 /*********************************************************************/
 /* Function: LPSXCTLGSER_FindAllRefEventsByIpProgramLoc                               */
 /*                                                                   */
 /* Description: find the all ref events in the catalog  by ip prog locator               */
 /*                                                                   */
 /*                                                                   */
 /* Returns:                                                          */
 /*   XSTATUS            :  XSTATUS_OK if event(s) found in catalog       */
 /*                      :                                            */
 /* Parameters:      _in_ XCATHANDLE catalog_handle                   */
 /*              _in_ XLOCATOR_IP_PROGRAM *xlocator_ip_prog       */
 /*              _in_ int *num_items_found        */
 /*              _out_ XPROGHANDLE *program_handle_list                   */
 /*********************************************************************/
 XSTATUS
     LPSXCTLGSER_FindAllRefEventsByIpProgramLoc(_in_ XCATHANDLE catalog_handle, _in_ XLOCATOR_IP_PROGRAM *xlocator_ip_prog,
                             _in_out_ int *num_items_found,_out_ XPROGHANDLE *program_handle_list);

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

 /*****************************************************************************/
 /* Function:     LPSXCTLGSER_SetXTVEventPropsUpdatedValue                         */
 /* Description:   API to set value of E_XCATALOG_PROP_IS_EPG_PROPS_UPDATED,  */
 /* this should be set when  XTV Event EPG Properties like rating             */
 /* resolution type, servicetype, Event Service name and Event Service channel*/
 /* number are updated successfully                                           */
 /* Returns:                                                                  */
 /*        OK - If E_XCATALOG_PROP_IS_EPG_PROPS_UPDATED is set to XTV catalog */
 /* successfully                                                              */
 /* Parameters:       _in_ XCATHANDLE catalog_handle                          */
 /*                           _in_ XPROGHANDLE program_handle                 */
 /*                           _in_ XBOOL  is_epg_props_updated                */
 /*****************************************************************************/

 XSTATUS LPSXCTLGSER_SetXTVEventPropsUpdatedValue (_in_ XCATHANDLE catalog_handle,
                                      _in_ XPROGHANDLE program_handle,
                                      _in_ XBOOL  is_epg_props_updated);

 /****************************************************************************/
 /* Function:     LPSXCTLGSER_GetXTVEventPropsUpdatedValue                        */
 /* Description:   API to get value of  E_XCATALOG_PROP_IS_EPG_PROPS_UPDATED */
 /* Returns:                                                                 */
 /*            OK - If E_XCATALOG_PROP_IS_EPG_PROPS_UPDATED is retrieved from*/
 /* XTV catalog successfully                                                 */
 /* Parameters:       _in_ XCATHANDLE catalog_handle                         */
 /*                            _in_ XPROGHANDLE program_handle               */
 /*                            _out_ XBOOL *is_epg_props_updated             */
 /****************************************************************************/

 XSTATUS LPSXCTLGSER_GetXTVEventPropsUpdatedValue (_in_ XCATHANDLE catalog_handle,
                                          _in_ XPROGHANDLE program_handle,
                                          _out_ XBOOL *is_epg_props_updated);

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

 /****************************************************************************/
 /* Function    :   LPSXCTLGSER_SetXTVEventBookingTimeOffset                      */
 /* Description :  Set booking time offset during TBR once recording.        */
 /* Parameters  : _in_ XCATHANDLE catalog_handle                             */
 /*                    _in_ XPROGHANDLE  program_handle                      */
 /*                    _in_ XLONG booking_time_offset in Seconds             */
 /*                                                                          */
 /* Returns     :OK - if succesfully notified                                */
 /****************************************************************************/
 XSTATUS LPSXCTLGSER_SetXTVEventBookingTimeOffset(_in_ XCATHANDLE catalog_handle,
         _in_ XPROGHANDLE program_handle, _in_ XLONG booking_time_offset);

 /****************************************************************************/
 /* Function    :   LPSXCTLGSER_GetXTVEventBookingTimeOffset                      */
 /* Description :  Set booking time offset during TBR once recording.        */
 /* Parameters  : _in_ XCATHANDLE catalog_handle                             */
 /*                    _in_ XPROGHANDLE  program_handle                      */
 /*                    _out_ XLONG *booking_time_offset in Second            */
 /*                                                                          */
 /* Returns     :OK - if succesfully notified                                */
 /****************************************************************************/
 XSTATUS LPSXCTLGSER_GetXTVEventBookingTimeOffset(_in_ XCATHANDLE catalog_handle,
         _in_ XPROGHANDLE program_handle, _out_ XLONG *booking_time_offset);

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
 /* Function: LPSXCTLGSER_GetXTVEventFileName                              */
 /*                                                                   */
 /* Description:Get the File name from the received prog handle       */
 /*                                                                   */
 /* Returns: returns OK if success, else XCATALOG failure status      */
 /*                                                                   */
 /* Parameters:  _in_ XCATHANDLE catalog_handle,                      */
 /*              _in_ XPROGHANDLE program_handle,                     */
 /*              _out_ XUCHAR *file_name,                             */
 /*              _in_out_ XUSHORT *length                             */
 /*********************************************************************/
 XSTATUS
     LPSXCTLGSER_GetXTVEventFileName(_in_ XCATHANDLE catalog_handle,
         _in_ XPROGHANDLE program_handle, _out_ XUCHAR *file_name,
         _in_out_ XUSHORT *length);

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

 /*********************************************************************/
 /* Function: LPSXCTLGSER_GetXTVEventCatchUpInfo                           */
 /*                                                                   */
 /* Description:Get Catch up info of the XTV event                    */
 /*                                                                   */
 /* Returns: returns OK if success, else XCATALOG failure status      */
 /*                                                                   */
 /* Parameters:  _in_ XCATHANDLE cat_handle,                          */
 /*              _in_ XPROGHANDLE program_handle,                     */
 /*              _out_ BOOLEAN *is_catch_up_available                 */
 /*********************************************************************/
 XSTATUS LPSXCTLGSER_GetXTVEventCatchUpInfo(_in_ XCATHANDLE cat_handle,
     _in_ XPROGHANDLE program_handle, _out_ BOOLEAN *is_catch_up_available);

 /*********************************************************************/
 /* Function: LPSXCTLGSER_GetXTVEventRestartInfo                           */
 /*                                                                   */
 /* Description:Get restart info of the XTV event                    */
 /*                                                                   */
 /* Returns: returns OK if success, else XCATALOG failure status      */
 /*                                                                   */
 /* Parameters:  _in_ XCATHANDLE cat_handle,                          */
 /*              _in_ XPROGHANDLE program_handle,                     */
 /*              _out_ BOOLEAN *is_restartable                 */
 /*********************************************************************/
 XSTATUS LPSXCTLGSER_GetXTVEventRestartInfo(_in_ XCATHANDLE cat_handle,
     _in_ XPROGHANDLE program_handle, _out_ BOOLEAN *is_restartable);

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

XSTATUS LPSXCTLGSER_GetEventImageData(_in_ XCATHANDLE catalog_handle,
        _in_ XPROGHANDLE program_handle, _out_ XDATA * image_data);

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

/****************************************************************************/
/* Function:       LPSXCTLGSER_GetEventSeasonNumber                         */
/* Description:  API to get event season number                            */
/* Returns:                                                                 */
/*         OK - If get info from XTV catalog successfully                   */
/* Parameters:  _in_ XCATHANDLE catalog_handle                              */
/*              _in_ XPROGHANDLE program_handle                             */
/*              _out_ XULONG  *season_number                                */
/****************************************************************************/

XSTATUS LPSXCTLGSER_GetEventSeasonNumber(_in_ XCATHANDLE catalog_handle,
        _in_ XPROGHANDLE program_handle,_out_ XULONG *season_number);

/****************************************************************************/
/* Function:       LPSXCTLGSER_GetEventEpisodeNumber                        */
/* Description:  API to get event episode number                           */
/* Returns:                                                                 */
/*           OK - If get info from XTV catalog successfully                 */
/* Parameters:  _in_ XCATHANDLE catalog_handle                              */
/*              _in_ XPROGHANDLE program_handle                             */
/*              _out_ XULONG  *episode_number                               */
/****************************************************************************/

XSTATUS LPSXCTLGSER_GetEventEpisodeNumber(_in_ XCATHANDLE catalog_handle,
        _in_ XPROGHANDLE program_handle,_out_ XULONG *episode_number);
#endif /* FEATURE_RICH_METADATA_STORAGE_IN_DISK */

#ifdef FEATURE_GROUP_PROP_IN_HDD
XSTATUS LPSXCTLGSER_SetEventGroupType(_in_ XCATHANDLE catalog_handle,
        _in_ XPROGHANDLE program_handle, _in_ XULONG group_type);

XSTATUS LPSXCTLGSER_SetParentEventGroupType(_in_ XCATHANDLE catalog_handle,
        _in_ XPROGHANDLE program_handle, _in_ XULONG group_type);

XSTATUS LPSXCTLGSER_SetEventSeriesID(_in_ XCATHANDLE catalog_handle,
        _in_ XPROGHANDLE program_handle, _in_ XULONG series_id);

XSTATUS LPSXCTLGSER_SetEventGroupID(_in_ XCATHANDLE catalog_handle,
        _in_ XPROGHANDLE program_handle, _in_ XUCHAR *group_id,
        _in_ XULONG length);

XSTATUS LPSXCTLGSER_SetParentEventGroupID(_in_ XCATHANDLE catalog_handle,
        _in_ XPROGHANDLE program_handle, _in_ XUCHAR *group_id,
        _in_ XULONG length);

XSTATUS LPSXCTLGSER_SetEventGroupTitle(_in_ XCATHANDLE catalog_handle,
        _in_ XPROGHANDLE program_handle, _in_ XUCHAR *group_title,
        _in_ XULONG length);
XSTATUS LPSXCTLGSER_SetParentEventGroupTitle(_in_ XCATHANDLE catalog_handle,
        _in_ XPROGHANDLE program_handle, _in_ XUCHAR *group_title,
        _in_ XULONG length);

#endif /* FEATURE_GROUP_PROP_IN_HDD */

/*********************************************************************/
/* Function: LPSXCTLGSER_IsIPPVBooking                               */
/*                                                                   */
/* Description: Gets the Boolean property  of the event              */
/*                                                                   */
/* Returns: returns OK if success, else XCATALOG failure status      */
/*                      :                                            */
/* Parameters:  _in_ XCATHANDLE catalog_handle,                      */
/*              _in_ XPROGHANDLE program_handle,                     */
/*              _out_ XBOOL *is_ippv                                 */
/*********************************************************************/
XSTATUS LPSXCTLGSER_IsIPPVBooking(_in_  XCATHANDLE catalog_handle,
                                            _in_  XPROGHANDLE program_handle,
                                            _out_ XBOOL *is_ippv);

#ifdef FEATURE_GLOBAL_SEARCH
/*********************************************************************/
/* Function: LPSXCTLGSER_SetXTVEventIdentifierData                        */
/*                                                                   */
/* Description:Set Event identifier data i.e.group and content identifier*/
/*                                                                   */
/* Returns: returns XSTATUS_OK if success, else XSTATUS_ERROR        */
/*                                                                   */
/* Parameters:  _in_ XCATHANDLE cat_handle,                          */
/*              _in_ XPROGHANDLE program_handle,                     */
/*              _in_ XCATALOG_PROP property_name,                    */
/*              _in_ LOCATOR* locator which has identifier           */
/*********************************************************************/
XSTATUS LPSXCTLGSER_SetXTVEventIdentifierData(_in_ XCATHANDLE cat_handle,
    _in_ XPROGHANDLE program_handle, _in_ XCATALOG_PROP property_name,
    _in_ LOCATOR* locator);
#endif
 /************************************************************************/
 /* Function: LPSXCTLGSER_GetClientBits                                  */
 /*                                                                      */
 /* Description: To get client bits prop value from catalog         	 */
 /*                                                                      */
 /* Returns:                                                             */
 /*      XSTATUS     :    XSTATUS_OK on sucesss                          */
 /*                       Other XSTATUS value if an error occurred.      */
 /*                                                                      */
 /* Parameters:  _in_ XCATHANDLE catalog_handle                          */
 /*              _in_ XPROGHANDLE program_handle                         */
 /*              _out_ CLIENT_BIT_MASK *client_bit_mask                  */
 /************************************************************************/
XSTATUS LPSXCTLGSER_GetClientBits(_in_ XCATHANDLE catalog_handle,
        _in_ XPROGHANDLE program_handle, _out_ CLIENT_BIT_MASK *client_bit_mask);

  /***********************************************************************/
 /* Function: LPSXCTLGSER_SetClientBits                                  */
 /*                                                                      */
 /* Description: To set client bits prop value from catalog         	 */
 /*                                                                      */
 /* Returns:                                                             */
 /*      XSTATUS     :    XSTATUS_OK on sucesss                          */
 /*                       Other XSTATUS value if an error occurred.      */
 /*                                                                      */
 /* Parameters:  _in_ XCATHANDLE catalog_handle                          */
 /*              _in_ XPROGHANDLE program_handle                         */
 /*              _in_ CLIENT_BIT_MASK client_bit_mask                    */
 /************************************************************************/
XSTATUS LPSXCTLGSER_SetClientBits(_in_ XCATHANDLE catalog_handle,
    _in_ XPROGHANDLE program_handle, _in_ CLIENT_BIT_MASK client_bit_mask);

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

/************************************************************************/
/* Function: LPSXCTLGSER_GetXTVEventTranscodeBookingStatus              */
/*                                                                      */
/* Description: Gets the current transcode booking status of the passed */
/*              transcoded program handle                               */
/*                                                                      */
/* Returns: returns XSTATUS_OK if success, else XSTATUS_ERROR           */
/*                                                                      */
/* Parameters:  _in_ XCATHANDLE catalog_handle,                         */
/*              _in_ XPROGHANDLE transcode_program_handle,              */
/*              _out_ LPS_TRANSFER_STATE *transcode_booking_status      */
/************************************************************************/
XSTATUS LPSXCTLGSER_GetXTVEventTranscodeBookingStatus(_in_ XCATHANDLE catalog_handle,
    _in_ XPROGHANDLE program_handle, _out_ XULONG *transcode_booking_status);

#endif /* FEATURE_SYNC_AND_GO */

#ifdef FEATURE_USB_XTVLITE
/************************************************************************/
/* Function: LPSXCTLGSER_SetEngineStateChange                                                             */
/*                                                                                                                              */
/* Description: Sets the Engine state change                                                                     */
/*                                                                                                                              */
/* Returns: Nothing                                                                                                       */
/*                                                                                                                              */
/* Parameters:  _in_ BOOLEAN state_change                                                                     */
/************************************************************************/

void LPSXCTLGSER_SetEngineStateChange(_in_ BOOLEAN state_change);
#endif /* FEATURE_USB_XTVLITE */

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


/*********************************************************************/
 /* Function: LPSXCTLGSER_GetXEventLoc                        */
 /*                                                                   */
 /* Description:                                                      */
 /*                                                                   */
 /* Returns:                                                          */
 /*   XSTATUS            :                                            */
 /*                      :                                            */
 /* Parameters:                                                       */
 /*********************************************************************/
 XSTATUS LPSXCTLGSER_GetXEventLoc(_in_ XCATHANDLE catalog_handle, _in_ XPROGHANDLE program_handle, _out_ XLOCATOR_EVENT *event_Ref);


/*********************************************************************/
/* Function: LPSXCTLGSER_UpdateXTVEventContentType                   */
/*                                                                   */
/* Description: Update the content type stored already               */
/*                                                                   */
/* Returns: returns XSTATUS_OK if success, else XSTATUS_ERROR        */
/*                      :                                            */
/* Parameters: _in_ XCATHANDLE catalog_handle,                       */
/*             _in_ XPROGHANDLE program_handle,                      */
/*             _in_ UBYTE content_type                               */
/*********************************************************************/
XSTATUS LPSXCTLGSER_UpdateXTVEventContentType(_in_ XCATHANDLE catalog_handle,
    _in_ XPROGHANDLE program_handle, _in_ UBYTE  content_type);


/*********************************************************************/
/* Function: LPSXCTLGSER_SetXTVEventPrice                            */
/*                                                                   */
/* Description: Sets the Price for the program handle passed.        */
/*                                                                   */
/* Returns: returns XSTATUS_OK if success, else XSTATUS_ERROR        */
/*                      :                                            */
/* Parameters: _in_ XCATHANDLE catalog_handle,                       */
/*             _in_ XPROGHANDLE program_handle,                      */
/*             _in_ XUCHAR price                                     */
/*********************************************************************/
XSTATUS LPSXCTLGSER_SetXTVEventPrice(_in_ XCATHANDLE catalog_handle,
                        _in_ XPROGHANDLE program_handle, _in_ XUCHAR* price);

/*********************************************************************/
/* Function: LPSXCTLGSER_GetXTVEventPrice                            */
/*                                                                   */
/* Description: Gets the Price for the program handle passed.         */
/*                                                                   */
/* Returns: returns XSTATUS_OK if success, else XSTATUS_ERROR        */
/*                      :                                            */
/* Parameters: _in_ XCATHANDLE catalog_handle,                       */
/*             _in_ XPROGHANDLE program_handle,                      */
/*             _out_ XUCHAR price                                    */
/*             _in_out_ XUSHORT length                               */
/*********************************************************************/
XSTATUS LPSXCTLGSER_GetXTVEventPrice(_in_ XCATHANDLE catalog_handle, _in_ XPROGHANDLE program_handle,
        _out_ XUCHAR *price, _in_out_ XUSHORT *length);


/*********************************************************************/
/* Function: LPSXCTLGSER_SetXTVEventServiceGenre                                         */
/*                                                                                                               */
/* Description: Sets the service genre details for the event.                                */
/*                                                                                                               */
/* Returns: returns XSTATUS_OK if success, else XSTATUS_ERROR                       */
/*                      :                                                                                        */
/* Parameters: _in_ XCATHANDLE catalog_handle,                                             */
/*             _in_ XPROGHANDLE program_handle,                                               */
/*             _in_ DVB_SERVICE_GENRE_INFO *service_genre                                */
/*********************************************************************/

XSTATUS LPSXCTLGSER_SetXTVEventServiceGenre(_in_ XCATHANDLE catalog_handle,
    _in_ XPROGHANDLE program_handle, _in_ DVB_SERVICE_GENRE_INFO *service_genre);

/*********************************************************************/
/* Function: LPSXCTLGSER_GetXTVEventServiceGenre                                         */
/*                                                                                                               */
/* Description: Read service genre details for recorded content.                          */
/*                  If it is not present, then read from SI data and set it                    */
/*                                                                                                               */
/* Returns: returns XSTATUS_OK if success, else XSTATUS_ERROR                       */
/*                      :                                                                                        */
/* Parameters: _in_ XCATHANDLE catalog_handle,                                             */
/*             _in_ XPROGHANDLE program_handle,                                               */
/*             _out_ DVB_SERVICE_GENRE_INFO *service_genre                                */
/*********************************************************************/

/**/
XSTATUS LPSXCTLGSER_GetXTVEventServiceGenre(_in_ XCATHANDLE catalog_handle,
    _in_ XPROGHANDLE program_handle, _out_ DVB_SERVICE_GENRE_INFO *service_genre);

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

/*********************************************************************/
/* Function: LPSXCTLGSER_SetXTVEventArchiveProperty                  */
/*                                                                   */
/* Description: Sets the Event archive property in catalog for       */
/*                 the program handle passed.                        */
/* Returns: returns XSTATUS_OK if success, else XSTATUS_ERROR        */
/*                      :                                            */
/* Parameters: _in_ XCATHANDLE catalog_handle,                       */
/*             _in_ XPROGHANDLE program_handle,                      */
/*             _in_ XTV_EVENT_CANCEL_OPTION cancel_option            */
/*********************************************************************/
XSTATUS LPSXCTLGSER_SetXTVEventArchiveProperty (_in_ XCATHANDLE catalog_handle,
                    _in_ XPROGHANDLE program_handle, _in_ XTV_EVENT_CANCEL_OPTION cancel_option);

/*********************************************************************/
/* Function: LPSXCTLGSER_GetXTVEventArchiveProperty                  */
/*                                                                   */
/* Description: Gets the Event archive property in catalog for       */
/*                 the program handle passed.                        */
/* Returns: returns XSTATUS_OK if success, else XSTATUS_ERROR        */
/*                      :                                            */
/* Parameters: _in_ XCATHANDLE catalog_handle,                       */
/*             _in_ XPROGHANDLE program_handle,                      */
/*             _out_ XULONG *disk_archived_property                  */
/*********************************************************************/
XSTATUS LPSXCTLGSER_GetXTVEventArchiveProperty (_in_ XCATHANDLE catalog_handle,
                    _in_ XPROGHANDLE program_handle, _out_ XULONG *disk_archived_property);

#endif /* _LPS_XCTLGSER_H */


