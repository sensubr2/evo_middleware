/*****************************************************************************
*  Copyright (c) 2010  : CISCO
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in CISCO without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name         :
*  Task/Module Name     :
*  File Name            : pvrqueryutil.h
*  Author               :
*  Originated           :
*
*  Description          :
*
******************************************************************************/
#ifndef _PVRQUERYUTIL_H_
#define _PVRQUERYUTIL_H_

SYSTEM_STATUS PVRQUERY_Util_GetProgramIDFromIPProgramID(
                                        _in_ ULONG catalogue_id,
                                        _in_ ULONG programme_id,
                                        _in_ ULONG group_programme_id,
                                        _out_ ULONG *program_id);

SYSTEM_STATUS PVRQUERY_Util_GetNumberPropertiesFromProgID(
                                        _in_ ULONG prog_id,
                                        _in_ EMD_PLANNER_PROP *pvr_prop_list,
                                        _out_ ULONG *int_result_list,
                                        _in_out_ USHORT *no_of_properties,
                                        _in_ ULONG update_type);

SYSTEM_STATUS PVRQUERY_Util_GetNumberPropertiesByEvtRef(
                                        _in_ DVB_EVENT_REF *event_ref,
                                        _in_ ULONG time_val,
                                        _in_ EMD_PLANNER_PROP *pvr_prop_list,
                                        _out_ ULONG *int_result_list,
                                        _in_out_ USHORT *no_of_properties,
                                        _in_ ULONG update_type);
/* New Interface framed as similar to PVRQUERY_Util_GetNumberPropertiesByEvtRef, here this interface 
  * gets called only at the time of RB playback, so here we should not refer the IS_SHOW property as TRUE
  * where RB event should not be shown to the EPG UI, so while fetching these RB events we should 
  * refer only the TEMP_BOOK, IS_DELETE, EVENT_REF,START_TIME
  */
SYSTEM_STATUS PVRQUERY_Util_GetNumberPropertiesByEvtRefForSFRB(
                                        _in_ DVB_EVENT_REF *event_ref,
                                        _in_ ULONG time_val,
                                        _in_ EMD_PLANNER_PROP *pvr_prop_list,
                                        _out_ ULONG *int_result_list,
                                        _in_out_ USHORT *no_of_properties,
                                        _in_ ULONG update_type);

SYSTEM_STATUS PVRQUERY_Util_GetPlannerProgramIDFromIPProgramID(
                                        _in_ ULONG programme_id,
                                        _out_ ULONG *program_id);


SYSTEM_STATUS PVRQUERY_Util_PopulateBookingDetails(
                                     _in_   XBOOL                   is_remind,
                                     _in_   XBOOL                   is_record,      
                                     _in_   XBOOL                   is_manual,      
                                     _in_   XBOOL                   is_download,    
                                     _in_   XBOOL                   is_auto_tune,   
                                     _in_   DBP_BOOKING_TYPE        booking_type,
                                     _out_  DBP_BOOKING_DETAILS  *booking_details);

SYSTEM_STATUS PVRQUERY_Util_ConvertXTVEventStatus(
                                     _in_   ULONG xtv_event_status,   
                                     _out_  ULONG *mapped_status);

#ifdef FEATURE_VOD_DLD_SUPPORT

SYSTEM_STATUS PVRQUERY_Util_GetProgramIDFromContentInstanceId (_in_ UBYTE* content_instance_id, _out_ ULONG *program_id);

#endif

#endif /* _PVRQUERYUTIL_H_ */

