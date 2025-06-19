/******************************************************************************
*           Copyright (c) 2006       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  AppEngine                                           *
*  Task/Module Name    :  Application utility                                 *
*  File Name           :  AppBase.h                                           *
*  Author              :  Surendra Singh                                      *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with App utility                  *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   1.1  $$Author:   ramarajb  $$Date:   27 Sep 2006 23:03:32  $ *
*                                                                             *
******************************************************************************/


#ifndef _CORESTUBS_H_
#define _CORESTUBS_H_


#ifndef _in_
#define _in_
#endif

#ifndef _out_
#define _out_
#endif

#ifndef _in_out_
#define _in_out_
#endif

/*********************External Functions exposed*****************************/


/****************Functions Internal To AppEngine ******************************/

STATUS
    APIGetCurrentLocalTimeOffsetSeconds(LONG* seconds);

STATUS
    APISchRefEventServiceGroup(SERVICE_REF *service_reference, UBYTE present_following,
                                      UBYTE max_size, NVOD_GENRE_REF_EVENT *grid_event, UBYTE *num_events,
                                      BOOLEAN use_on_demand_requests);
STATUS
    APISchTsEventServiceGroup(DVB_EVENT_REF *dvb_event_ref, UBYTE present_following,
                                        NVOD_TIME_SHIFT_EVENT *grid_event,
                                        UBYTE *num_events, BOOLEAN use_on_demand_requests);
STATUS
    APISchGetRefEventInfoByEventId(DVB_EVENT_REF *nvod_ref_event, NVOD_GENRE_REF_EVENT *nvod_grid);

STATUS
    APISchGetTsEventInfoByEventId(DVB_EVENT_REF *nvod_ref_event, DVB_EVENT_REF *nvod_ts_event,
                                        NVOD_TIME_SHIFT_EVENT *nvod_ts_grid);
STATUS
    APIGetExtendedRefEventInfo(SERVICE_REF *service_reference,
                                USHORT event_id, EXTENDED_EVENT_INFO *event_info);

STATUS
    APIInitSdtMode(TABLE_TYPE mode);

STATUS
    APIInitEitServices(ULONG num_services, UBYTE *num_days);

XLOCATOR*
    APIXLocatorMakeFromLocatorEvent(const XLOCATOR_EVENT *p_xloc_event,
                                                    XLOCATOR       *p_xlocator);
STATUS
    APIXLocatorReadEvent(const XLOCATOR       *p_xlocator,
                                      XBOOL          *p_valid_event_id,
                                      DVB_EVENT_REF  *p_dvb_event_ref);
STATUS
    APIXLocatorMakeDecoder(const XULONG    decoder_id,
                                        XLOCATOR *p_decoder_locator);

STATUS
    APIXLocatorMakeContext(const CONTEXT_ID context_id,
                                        XLOCATOR *p_decoder_locator);

STATUS
    APIGetPurchaseOptionFromIndexByType(const DVB_EVENT_REF *event_ref, USHORT event_index,
                                        TAG *option_tag, UBYTE *type, UBYTE *status,
                                        CA_DATA *price, UBYTE extra_info_type,
                                        void *extra_info);
STATUS
    GetDolbyDigitalSupport(BOOLEAN *dd_decoder_present, IEC958_SUPPORT *iec_958_support, OPMODE_SUPPORT *op_mode_switching);

LONG
    FindTimeDifference(NDS_TIME time1, NDS_TIME time2);

#endif /* _CORESTUBS_H_ */
