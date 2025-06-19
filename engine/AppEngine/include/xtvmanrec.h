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


/* PRIME_TIME feature related API. Clubbed into this file as it is inline with Manual Recording.  */

/********************************************************************************************/
/* Function:     ENGAPIXtvBookPrimeTimeRecording                                                                                       */
/*                                                                                                                                                               */
/* Description:  To Book the Prime Time Recording                                                                                        */
/*                                                                                                                                                               */
/*                                                                                                                                                               */
/* Returns:                                                                                                                                                  */
/*              XSTATUS XSTATUS_OK - On successful Booking,                                                                          */
/*              XSTATUS_ERROR otherwise                                                                                                         */
/*                                                                                                                                                               */
/* Parameters:                                                                                                                                            */
/*              _in_ LOCATOR *service_locator                                                                                                   */
/*              _in_ XTV_EVENT_BOOKING_OPTION *xtv_booking_option                                                             */
/*              _out_ XTV_BOOKING_STATUS *booking_state                                                                              */
/*              _out_ XTV_COLLECTION_INFO  *xtv_collection_info                                                                      */
/*                                                                                                                                                               */
/*********************************************************************************************/
XSTATUS ENGAPIXtvBookPrimeTimeRecording(_in_  LOCATOR *service_locator,
                                                  _in_  XTV_EVENT_BOOKING_OPTION *xtv_booking_option,
                                                  _out_ XTV_BOOKING_STATUS *booking_state,
                                                  _out_ XTV_COLLECTION_INFO  *xtv_collection_info);


/*********************************************************************************************/
/* Function:     ENGAPIXtvRebookPrimeTimeRecording                                                                                    */
/*                                                                                                                                                               */
/* Description:  To Update Prime Time Record booking with the modified booking parameters, such as                */
/*                             start_time, duration, start_extension & end_extension                                                     */
/*                                                                                                                                                               */
/* Returns:                                                                                                                                                  */
/*              XSTATUS -    XSTATUS_OK - On successful booking update                                                           */
/*                                  XSTATUS_ERROR otherwise                                                                                     */
/*                                                                                                                                                               */
/* Parameters:                                                                                                                                            */
/*              _in_ XTV_COLLECTION_INFO  *xtv_collection_info                                                                         */
/*                                                                                                                                                               */
/*********************************************************************************************/
XSTATUS ENGAPIXtvRebookPrimeTimeRecording(_in_ XTV_COLLECTION_INFO *xtv_collection_info);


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


/********************************************************************************************/
/* Function:     XTVMANREC_OrganizePrimeTimeBookings                                                                               */
/*                                                                                                                                                               */
/* Description:  To manage Prime Time Recordings on NVRAM reset or Disk Format scenarios.                           */
/*                    1. Existing Prime Time collections would be removed if the Prime Time Feature is deactivated on */
/*                    NVRAM clear.                                                                                                                       */
/*                    2. Prime Time collections would be booked with default settings, on reboot after Disk Format      */
/*                      if the Prime Time Feature is in Active state.                                                                           */
/*                                                                                                                                                               */
/* Returns:                                                                                                                                                  */
/*              XSTATUS -    XSTATUS_OK - On successful booking update                                                           */
/*                                  XSTATUS_ERROR otherwise                                                                                     */
/*                                                                                                                                                               */
/* Parameters:  None                                                                                                                                   */
/*                                                                                                                                                               */
/*********************************************************************************************/
XSTATUS XTVMANREC_OrganizePrimeTimeBookings(void);


#endif


