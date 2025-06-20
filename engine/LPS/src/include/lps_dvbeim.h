/*******************************************************************************
 *            Copyright (c) 2013       : NDS - NDS is now CISCO                *
 *                                                                             *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              *
 *******************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       *
 * without whose prior written permission its contents must not be published,  *
 * adapted or reproduced in any form or disclosed or issued to any third party.*
 *******************************************************************************/

/*! \file lps_dvbeim.h
 *  \brief LPS DVB Event Info Module.
 *
 *  Interfaces to LPS internal modules for providing dvb eit informaions
 *
 *  $$Author: $
 *
 */
#ifndef _LPS_DVBEIM_H_
#define _LPS_DVBEIM_H_

/*******************************************************************************
 *                               Defines                                       *
 *******************************************************************************/
/* Define duplicated from Appengine's dvbeim.h for creating the buffer for getting
   the dvb extended event description from core */
#ifdef EPGE_MAX_DVB_EXTENDED_EVENT_INFO_LEN
/* Includes NULL also */
#define LPS_MAX_DVB_EXEVENT_INFO_LEN (EPGE_MAX_DVB_EXTENDED_EVENT_INFO_LEN + 2)
#endif

/*******************************************************************************
 *                            Typedefs                                         *
 ***************************************************************************** */

/*******************************************************************************
 *                            Typedef enumerations                             *
 ***************************************************************************** */

/******************************************************************************
 *                            Typedef Structures                              *
 ******************************************************************************/

/*******************************************************************************
 *                          Public Function Prototypes                         *
 *******************************************************************************/

STATUS LPSDVBEIM_GetEPGInfoBits(_in_ LOCATOR *event_locator, _in_ UBYTE num_bytes,
    _out_ UBYTE* epg_info);

STATUS LPSDVBEIM_GetExtendedEventInfo(_in_ LOCATOR *evt_loc,
    _out_ EXTENDED_EVENT_INFO *sch_event_extended_info);

STATUS LPSDVBEIM_GetEventName(_in_ LOCATOR * evt_loc, _out_ UBYTE * evt_name, _in_out_ USHORT * size);

STATUS LPSDVBEIM_GetContentID(_in_ LOCATOR *evt_loc, _out_ UBYTE *contentID, _in_out_ USHORT *size);

STATUS LPSDVBEIM_GetInstanceID(_in_ LOCATOR *evt_loc, _out_ UBYTE *contentID, _in_out_ USHORT *size);

STATUS LPSDVBEIM_GetEventInfo(_in_ LOCATOR *evt_loc, _out_ LPS_BOOKABLE_EVENT_INFO *sch_event_info, _in_ UBYTE max_size);

STATUS LPSDVBEIM_GetCRIDInfoFromEvent(_in_ LOCATOR *evt_loc, _out_ CRID_INFO *crid_info);

/*Function to get DVB Event Refference from DVB Service Refference */
STATUS LPSDVBEIM_GetEventRefFromServiceRef(_in_ SERVICE_REF *service_ref,_out_ DVB_EVENT_REF   *event_ref );

/* incase of EMD enabled, caller does not required to allocate memory since it is handled in data provider */
STATUS LPSDVBEIM_GetExtendedEventDescription(_in_ LOCATOR *evt_loc,
    _out_ UBYTE **ext_event_desc, _in_out_ USHORT *size, _in_ ULONG evt_start_time);

STATUS LPSDVBEIM_GetSeriesInfo(_in_ LOCATOR *evt_loc,_out_ BOOLEAN *is_series,
                            _out_ USHORT *series_id);

STATUS LPSDVBEIM_GetEventName(_in_ LOCATOR *evt_loc, _out_ UBYTE *evt_name,
                              _in_out_ USHORT *size);

STATUS LPSDVBEIM_GetSeriesExtendedInfo(GROUP_INFO *group_info);

#endif /* _LPS_DVBEIM_H_ */

