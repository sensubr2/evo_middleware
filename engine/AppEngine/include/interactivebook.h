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
*  Task/Module Name    :  Intreractive  Booking module                        *
*  File Name           :  interacivebook.h                                    *
*  Author              :  Sunil H                                             *
*  Originated          :                                                      *
*                                                                             *
*  Description         :to deal with Interactive booking                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*                                                                             *
******************************************************************************/

#ifndef _INTERACIVEBOOK_H
#define _INTERACIVEBOOK_H

#define     _in_
#define     _out_
#define     _in_out_

STATUS ENGAPIINTERACTIVEBOOKEventBooking(_in_ XTV_BOOKABLE_EVENT *bookable_event,
										 _in_ XTV_EVENT_BOOKING_OPTION *booking_option,
										 _out_ LOCATOR *booked_xtv_event_loc,
										 _out_ XTV_BOOKING_STATUS *booking_state);

#endif /* _INTERACIVEBOOK_H */

