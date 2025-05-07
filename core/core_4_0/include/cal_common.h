#ifndef __CAL_COMMON__
#define __CAL_COMMON__

#ifdef CAL_CONFIG_DOC_SUPPORT
STATUS CAL_ConfigDocRequest(void);

STATUS ActionNewCMDCConfigDocAcq(void);
#endif

ULONG LimitServiceCount(ULONG required_num_of_services,
                               ULONG num_of_services_in_resp);
ULONG LimitEventCount(ULONG required_num_of_events,
                                 ULONG num_of_events_in_resp);
STATUS IsServiceAvailableInCAL(const SERVICE_REF *this_service_ref);

STATUS Cal_SetPreferedLang(ISO639 *language);
STATUS Cal_setCountryRegion(DBM_PL_ENABLE_TOT *ev_pl, ULONG size);
void PrintDateTime(NDS_TIME *nds_time);
#ifdef IP_CMDC_SI_CLIENT
STATUS ProcessSchEventInfoInCAL(CAL_CR_EVENT_DATA* cal_event_data, ULONG event_start_time,
                                            ULONG *event_indx);
#endif
STATUS CALCridInfoRequest(DVB_EVENT_REF *event_ref, CRID_INFO *crid_info);
STATUS CALCridInfoInband(DVB_EVENT_REF *event_ref, CRID_INFO *crid_info);
STATUS CalRequestGroupMembers(MEMORY_OBJECT *mem_object, SRS_REQUEST_ITEM  *request_item, CMDC_SI_GET_GROUP_MEMBER_REQ *si_group_member_req);
STATUS Cal_GetOOBExtendedEventInfo(EXTENDED_EVENT_INFO *event_info, SERVICE_REF *service_reference, USHORT event_id);
STATUS Cal_GetOOBExtendedEventInfobyEventID(GENRE_SCH_GRID_EVENT *event_info, SERVICE_REF * service_reference, USHORT event_id, UBYTE max_size);
STATUS CALGetCridInfoGridResponse(DVB_EVENT_REF *event_ref, CRID_INFO *crid_info);
STATUS CalGetEventDescriptionOOB(UBYTE *event_description, SERVICE_REF *service_ref, USHORT event_id, UBYTE *max_size);

/*ULive01502235 [HEADEND] [ASTRO_5C_PVR-SAT-5C-098]The Video Mosaic application is not working properly*/
STATUS GetCalEventDescription(const DVB_EVENT_REF *dvb_event_ref, 
                                    UBYTE *event_description, 
                                    UBYTE *max_size);
STATUS GetCalEventRecordReplayinfo(const DVB_EVENT_REF *dvb_event_ref, UBYTE *recordreplayinfo);

STATUS CompareServiceRef(const SERVICE_REF *serv_ref1, const SERVICE_REF* serv_ref2);

#ifdef CORE_CMDC_DBG_L2
void CalDebugPrintGridResp(GRID_WINDOW_REQ *grid_req, GRID_WINDOW_RESP *grid_resp);
#endif

/****************************************************************************
*
*  Function Name :  Cal_ClearTimer
*  Description   :
*  Parameters    :
*  Returns       :
*
*****************************************************************************/
void Cal_ClearTimer(ULONG *timer_id);

/****************************************************************************
*
*  Function Name : Cal_GetRelatedServiceInfo   
*  Description   : Gets linkage descriptor from CAL
*  Parameters    : [In]     UBYTE linkage_type
*                  [In/Out] USHORT *num_linkage_desc_info
*                  [Out]    LINKAGE_DESC_INFO *linkage_desc_info
*  Returns       : STATUS
*    
*****************************************************************************/
STATUS Cal_GetRelatedServiceInfo(UBYTE linkage_type,
                                 USHORT *num_linkage_desc_info,
                                 LINKAGE_DESC_INFO *linkage_desc_info);

void Cal_SntpcInitialised(void);

void Cal_SntpcStopped(void);

void ScheduleNextTot(STATUS error_status);

#endif
