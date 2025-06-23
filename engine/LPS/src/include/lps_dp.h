/*******************************************************************************
 *            Copyright (c) 2013       : NDS - NDS is now CISCO                *
 *                                                                             *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              *
 *******************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       *
 * without whose prior written permission its contents must not be published,  *
 * adapted or reproduced in any form or disclosed or issued to any third party.*
 *******************************************************************************/

/*! \file lps_dp.h
 *  \brief LPS CATALOG SERVICES.
 *
 *  Interfaces to LPS internal modules for accessing DP services
 *
 *  $$Author: $
 *
 */

#ifndef _LPS_DP_H_
#define _LPS_DP_H_


/*******************************************************************************
 *                               Includes                                       *
 *******************************************************************************/


/*******************************************************************************
 *                               Defines                                       *
 *******************************************************************************/
#define     _in_
#define     _out_
#define     _in_out_


#define CA_SERV_DATA_LENGTH                     (8)
#define INVALID_CARD_SLOT_NUMBER                (0xFFFFFFFF)
#define IPPV_RECORD_HANDLE_DESCRIPTOR_TAG       (0x21)
#define IPPV_RECORD_HANDLE_DESCRIPTOR_LENGTH    (6)


typedef struct
    _XTV_EVENT_BOOKING_TYPE_PARAMS
    {
        ULONG is_remind;
        ULONG is_record;
        ULONG is_manual;
        ULONG is_download;
        ULONG is_auto_tune;
        ULONG xbooking_type;
    }XTV_EVENT_BOOKING_TYPE_PARAMS;

/*******************************************************************************
 *                          Public Function Prototypes                         *
 ***************************************************************************** */

 /*********************************************************************/
 /* Function: PPVR_LPSXCTLGSER_GetXTVEventStartTime                   */
 /*                                                                   */
 /* Description:                                                      */
 /*                                                                   */
 /* Returns:                                                          */
 /*   XSTATUS            :                                            */
 /*                      :                                            */
 /* Parameters:                                                       */
 /*********************************************************************/
 XSTATUS
     LPSDP_GetXTVEventStartTime(_in_ ULONG program_id, _out_ XULONG *start_time);

 /*********************************************************************/
 /* Function: PPVR_LPSXCTLGSER_GetXTVEventReminderShownProp           */
 /*                                                                   */
 /* Description:              */
 /*                                                                   */
 /* Returns:                                                          */
 /*   XSTATUS            :                                            */
 /*                      :                                            */
 /* Parameters:                                                       */
 /*********************************************************************/
XSTATUS
    LPSDP_GetXTVEventReminderShownProp(_in_ ULONG program_id, _out_ XULONG *val);


 /*********************************************************************/
 /* Function: LPSDP_SetXTVEventReminderShownProp               */
 /*                                                                   */
 /* Description:              */
 /*                                                                   */
 /* Returns:                                                          */
 /*   XSTATUS            :                                            */
 /*                      :                                            */
 /* Parameters:                                                       */
 /*********************************************************************/
XSTATUS
    LPSDP_SetXTVEventReminderShownProp(_in_ ULONG program_id,_in_ XULONG val);

/*********************************************************************/
/* Function: LPSDP_StopXTVEventRecordingFromCatalog         */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS LPSDP_StopXTVEventRecording(_in_ LOCATOR *xtv_locator,
                                                        _in_ XULONG stop_reason);

XSTATUS LPSDP_CancelXTVEvent(_in_ LOCATOR *xtv_locator,
                                                 _in_ XULONG stop_reason);

XSTATUS LPSDP_GetOnlyShowableProgramIDFromLoc(_in_ XTV_PROGRAM_EVENT_LOCATOR *prog_event_loc,
                                               _in_ BOOLEAN use_start_time,
                                               _out_ ULONG *program_id);

XSTATUS LPSDP_GetXTVEventProgramIDFromLoc(_in_ XTV_PROGRAM_EVENT_LOCATOR *prog_event_loc,
                                              _in_ BOOLEAN use_start_time,
                                              _out_ ULONG *program_id);

XSTATUS LPSDP_GetXTVEventProgramIDFromEventRef(_in_ DVB_EVENT_REF *event_ref,
                                       _in_ XTIME time,
                                       _in_ BOOLEAN use_start_time,
                                       _out_ ULONG *program_id);

XSTATUS LPSDP_MakeXTVEventBookingType(_in_ ULONG prog_id,
                                        _in_ XTV_BOOKING_TYPE event_booking_type,
                                              _out_ DBP_CONTENT_PROPERTY *update_prop,
                                              _in_out_ ULONG *prop_index);

XSTATUS LPSDP_MakeXTVBookingServiceInfoProperties(_in_ DVB_SERVICE_INFO *service_info,
                                          _in_ EXTENDED_DVB_SERVICE_INFO *ext_service_info,
                                          _in_ DBP_CONTENT_ELEMENT *update_content);

XSTATUS LPSDP_MakeXTVEventName(_in_ XUCHAR *title,
                                        _in_ XULONG length,
                                        _out_ DBP_CONTENT_PROPERTY *update_prop,
                                        _in_out_ ULONG *prop_index);

XSTATUS LPSDP_MakeXTVDefaultEventName(_in_ XUCHAR *title,
                                        _in_ XULONG length,
                                        _out_ DBP_CONTENT_PROPERTY *update_prop,
                                        _in_out_ ULONG *prop_index);

XSTATUS LPSDP_MakeXTVEventSynopsis(_in_ XUCHAR *title,
                                            _in_ XULONG length,
                                            _out_ DBP_CONTENT_PROPERTY *update_prop,
                                            _in_out_ ULONG *prop_index);

XSTATUS LPSDP_MakeXTVExtEventDesc (_in_ XUCHAR *title,
                                            _in_ XULONG length,
                                            _out_ DBP_CONTENT_PROPERTY *update_prop,
                                            _in_out_ ULONG *prop_index);

/* Deprecated */
XSTATUS LPSDP_GetXTVEventBookingType(_in_  ULONG program_id,
                                              _out_ XULONG *booking_type);

void LPSDP_GetXTVEventBookingType2(_in_  XTV_EVENT_BOOKING_TYPE_PARAMS *params,
                                   _out_ ULONG *booking_type);

XSTATUS LPSDP_MakeXTVBookingProperties(_in_  ULONG program_id,
                                        _in_ XTV_BOOKING_STATUS booking_status,
                                        _in_ XTV_EVENT_BOOKING_OPTION *booking_option,
                                        _out_ DBP_CONTENT_ELEMENT *update_content,
                                        _in_ UBYTE *ca_service_data,
                                        _in_ LOCATOR *event_loc,
                                        _in_ XTV_PROGRAM_EVENT_LOCATOR *prog_event_loc);

XSTATUS
    LPSDP_GetXTVEventReviewBufferInfo(_in_ XTV_PROGRAM_EVENT_LOCATOR *prog_event_loc,
                                      _out_ XBOOL *rb_event);
XSTATUS
    LPSDP_GetXTVEventReviewBufferInfoByProgId(ULONG _in_ program_id,
                                      _out_ XBOOL *rb_event);

XSTATUS
    LPSDP_CheckForReminderNotification(_in_ ULONG program_id,
                _in_ LOCATOR *loc);

void LPSDP_ClearReminderInformation( _in_ ULONG program_id);

XSTATUS LPSDP_GetEventRefFromProgID(_in_ ULONG prog_id, _out_ DVB_EVENT_REF *event_ref);

XSTATUS LPSDP_GetXTVEventRecordStartTime(_in_ ULONG program_id, _out_ XULONG *event_record_start_time);

XSTATUS LPSXCTLGSER_MakeXTVEventBookingType(_in_ ULONG prog_id, _in_ XTV_BOOKING_TYPE booking_type,
            _out_ DBP_CONTENT_PROPERTY *update_prop, ULONG *num_of_props);

XSTATUS LPSDP_MakeAddEvent(_in_ XTV_PROGRAM_EVENT_LOCATOR *event_program_loc,
                        _in_ XTV_BOOKING_TYPE booking_type,
                        _in_ LPS_BOOKING_PURCHASE_INFO *purchaseInf,
                        _out_ DBP_CONTENT_ELEMENT *update_content,
                        _out_ DVB_EVENT_REF *event_ref);

XSTATUS LPSDP_MakePDLContentType(   _in_ UBYTE event_content_type,
                                    _in_out_ DBP_CONTENT_PROPERTY *update_prop,
                                    _in_ ULONG *prop_index);

XSTATUS LPSDP_SetXTVEventDiskInfo(_in_ ULONG program_id,
                                    _in_ XTV_EVENT_DISK_INFO *disk_info,
                                    _in_ XTV_DISK_RECORD_INFO disk_record_info_code);

XSTATUS LPSDP_GetFirstValidReminder(_out_ XULONG *program_id);
XSTATUS LPSDP_GetFirstExpiredEvent(_out_ XULONG *program_id);
XSTATUS LPSDP_GetExpiredReminderEvent(_out_ XULONG *program_id);
XSTATUS LPSXCTLGSER_MakeXTVEventPrivateData(_in_ XTV_PRIVATE_DATA_ITEM_ID id,
    _in_ UBYTE *catalog_data, _out_ UBYTE *catalog_buffer, _out_ DBP_CONTENT_ELEMENT *update_content_element);

XSTATUS LPSDP_MakeXTVEventPPVData(
                        _in_        LPS_BOOKING_PURCHASE_INFO   *ppv_data,
                        _in_        XUSHORT                     event_booking_type,
                        _in_out_    UBYTE                       *ca_service_data,
                        _in_out_    DBP_CONTENT_ELEMENT         *update_content,
                        _in_ XTV_PROGRAM_EVENT_LOCATOR *prog_event_loc);

XSTATUS MakeXTVEventPPVType(_in_        PPV_TYPE            ppv_type,
                            _in_out_    DBP_CONTENT_ELEMENT *update_content
                           );

XSTATUS LPSDP_GetPropertyUpdatingEPGEventProp(_in_ LOCATOR* xtv_event_loc,
                                              _in_ ULONG property,
                                              _out_ ULONG *value);

XSTATUS LPSDP_FindAllRefEventsByIpProgramLocExt(_in_ IP_EVENT_LOC *ip_locator,
        _in_out_ ULONG *num_items_found, _out_ ULONG *program_id_list);

XSTATUS LPSDP_IsPdlGroupLocked(_in_ LOCATOR *group_locator, XBOOL *value);

XSTATUS LPSDP_GetPDLEventInfo(_in_   LOCATOR* event_locator, _out_ PDL_EVENT_INFO*  pdl_info);

#ifdef FEATURE_HEP_BILL_ON_VIEW
SYSTEM_STATUS LPSDP_MakePPVAuxilaryInfo(
                        _in_        LPS_BOOKING_PURCHASE_INFO   *ppv_info,
                        _in_out_    DBP_CONTENT_ELEMENT         *update_content,
                        _out_       XTV_EVENT_REPORTED_VIEWED_INFO      *viewed_info,
                        _in_out_    ULONG                      *len_viewed_info);

GCA_STATUS MakeDataCryption(
        CASM_CRYPTO_OPERATION_TYPE type, UBYTE *in_msg, ULONG in_size, UBYTE *out_msg, ULONG *out_size);

#endif

#ifdef ENABLE_FORM_TBR_TITLE_IN_MW
XSTATUS LPSDP_FormTBRTitle(
                            _in_        USHORT channel_number,
                            _in_        XULONG start_date_time,
                            _in_        XULONG manual_record_frequency,
                            _out_       UBYTE *tbr_title);
#endif

#endif /* _LPS_DP_H_ */

