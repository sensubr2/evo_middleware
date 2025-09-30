/*****************************************************************************
*  Copyright (c) Synamedia Limited                                           *
*                                                                            *
*  P R O P R I E T A R Y & C O N F I D E N T I A L                           *
*                                                                            *
*  The copyright of this code and related documentation together with        *
*  any other associated intellectual property rights are vested in           *
*  Synamedia Limited and may not be used except in accordance with the terms *
*  of the licence that you have entered into with Synamedia Limited.         *
*  Use of this material without an express license from Synamedia Limited    *
*  shall be an infringement of copyright and any other intellectual          *
*  property rights that may be incorporated with this material.              *
******************************************************************************
*                                                                            *
*  Project Name        : DataProvider                                        *
*  Task/Module Name    : ibsi_event_metadata                                 *
*  File Name           : ibsi_dvbeim.h                                       *
*  Author              : vuppu                                               *
*                                                                            *
*  Description         : meta data fetching from ibsi data base              *
*                                                                            *
******************************************************************************/
#ifndef _IBSI_DVBEIM_H_
#define _IBSI_DVBEIM_H_

STATUS DVBEIM_GetEventInfoByEventLocator(LOCATOR *evt_loc,
    DVB_EVENT_IBSI_BOOKING_INFO *event_info);

#endif /* _IBSI_DVBEIM_H_ */