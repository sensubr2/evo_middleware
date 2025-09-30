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
*  Task/Module Name    :  Manual Record Booking module                        *
*  File Name           :  xtvmanrec.h                                         *
*  Author              :  Surendras                                           *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to manual record                          *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   1.0  $$Author:   Surendras  $$Date:   May 16 2008 11:43:20  $ *
*                                                                             *
*******************************************************************************/

#ifndef XTVMANREC_H
#define XTVMANREC_H

#include "lpsapi_manrec.h"

/*************************************************************************/
/* Function:     ENGAPIXtvManRecBookRecurranceManualRecord               */
/*                                                                       */
/* Description:  To Book the Recurrance Manual Record                    */
/*                                                                       */
/*                                                                       */
/* Returns:                                                              */
/*              XSTATUS XSTATUS_OK - On successful Booking,              */
/*              XSTATUS_ERROR otherwise                                  */
/*                                                                       */
/* Parameters:                                                           */
/*              _in_ LOCATOR *service_locator                            */
/*              _in_ XTV_EVENT_BOOKING_OPTION *xtv_booking_option        */
/*              _out_ XTV_BOOKING_STATUS *booking_state                  */
/*              _out_ XTV_COLLECTION_INFO  *xtv_collection_info          */
/*                                                                       */
/*************************************************************************/
XSTATUS ENGAPIXtvManRecBookRecurranceManualRecord(_in_ LOCATOR *service_locator,
    _in_ XTV_EVENT_BOOKING_OPTION *xtv_booking_option,
    _out_ XTV_BOOKING_STATUS *booking_state,
    _out_ XTV_COLLECTION_INFO *xtv_collection_info);

/*************************************************************************/
/* Function:     ENGAPIXtvManRecBookOnceManualRecord                     */
/*                                                                       */
/* Description:  To Book the Once Manual Record                          */
/*                                                                       */
/*                                                                       */
/* Returns:                                                              */
/*              XSTATUS XSTATUS_OK - On successful Booking,              */
/*              XSTATUS_ERROR otherwise                                  */
/*                                                                       */
/* Parameters:                                                           */
/*               _in_ LOCATOR *service_locator                           */
/*               _in_ XTV_EVENT_BOOKING_OPTION *xtv_booking_option       */
/*               _out_ XTV_BOOKING_STATUS *booking_state                 */
/*          _out_ LOCATOR *loc                                           */
/*                                                                       */
/*************************************************************************/
XSTATUS
    ENGAPIXtvManRecBookOnceManualRecord(_in_ LOCATOR *service_locator,
            _in_ XTV_EVENT_BOOKING_OPTION *xtv_booking_option, _out_ LOCATOR *loc,_out_ XTV_BOOKING_STATUS *booking_state);

/*********************************************************************/
/* Function: XTVMANREC_GetManualRecordFrequency                      */
/*                                                                   */
/* Description: function will return the Frequency of manual Record  */
/*                                                                   */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS  :  XSTATUS_OK - on successful                          */
/*               XSTATUS_ERROR -otherwise                            */
/*                                                                   */
/* Parameters:                                                       */
/*              _in_ UBYTE *frequency                                */
/*             _out_ XULONG *manual_record_frequency                 */
/*                                                                   */
/*********************************************************************/

XSTATUS
    XTVMANREC_GetManualRecordFrequency(_in_ UBYTE *frequency, _out_ XULONG *manual_record_frequency);

#endif


