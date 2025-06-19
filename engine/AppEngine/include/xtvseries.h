/*****************************************************************************
*  Copyright (c) 2000 - 2002 : NDS Ltd
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published, adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :    Series
*  Task/Module Name    :
*  File Name           :    XtvSeries.h
*  Author              :    Dipankar Dey
*  Creation Date       :
*  Description         :    Initial Version
*
*****************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:   dipankard  $$Date:   Jun 05 2007 00:45:38  $
*
******************************************************************************/

#ifndef XTVSERIES_H_INCLUDED
#define XTVSERIES_H_INCLUDED

/*************************************************************************/
/* Function:     ENGAPIXtvSeriesBookSeries                               */
/*                                                                       */
/* Description:  This API will do the series booking. The first event    */
/*               has to be booked explictly and then pass the locator    */
/*               to this API, it will book the entire series             */
/*                                                                       */
/*                                                                       */
/* Returns:                                                              */
/*              XSTATUS XSTATUS_OK - On successful series booking,       */
/*              XSTATUS_ERROR otherwise                                  */
/*                                                                       */
/* Parameters:                                                           */
/*              _in_ LOCATOR *xtv_event_locator                          */
/*                      This is the first event of the series which      */
/*                      has been booked as explictly                     */
/*              _out_ XSIGNUP_ID *signup_id                              */
/*                      which is give the signup_id after successful     */
/*                      booking in signup DB                             */
/*************************************************************************/
XSTATUS
    ENGAPIXtvSeriesBookSeries(_in_ LOCATOR *xtv_event_locator, _out_ XSIGNUP_ID *signup_id);

/*************************************************************************/
/* Function:     ENGAPIXtvSeriesDeleteSeries                             */
/*                                                                       */
/* Description:  Delete the series depending upon the cancel option      */
/*                                                                       */
/*                                                                       */
/* Returns:                                                              */
/*              XSTATUS XSTATUS_OK - On successful series deletion       */
/*              XSTATUS_ERROR otherwise                                  */
/*                                                                       */
/* Parameters:                                                           */
/*              _in_ XSIGNUP_ID signup_id                                */
/*              _in_ XTV_EVENT_CANCEL_OPTION cancel_type                 */
/*                                                                       */
/*************************************************************************/
XSTATUS
    ENGAPIXtvSeriesDeleteSeries(_in_ XSIGNUP_ID signup_id, _in_ XTV_EVENT_CANCEL_OPTION cancel_type);


/*************************************************************************/
/* Function:     ENGAPIXtvSeriesMergeEventToSignup                       */
/*                                                                       */
/* Description:  This APi merge the event to the series                  */
/*                                                                       */
/*                                                                       */
/* Returns:                                                              */
/*              XSTATUS XSTATUS_OK - On successful set,                  */
/*              XSTATUS_ERROR otherwise                                  */
/*                                                                       */
/* Parameters:                                                           */
/*              _in_ LOCATOR *xtv_evt_locator                            */
/*              _in_ XSIGNUP_ID signup_id                                */
/*                                                                       */
/*************************************************************************/
XSTATUS
    ENGAPIXtvSeriesMergeEventToSignup (_in_ LOCATOR *xtv_evt_locator, _in_ XSIGNUP_ID signup_id);

#ifdef FEATURE_AMS
STATUS XTVSERIES_AMSLoggingForNewSignup(XSIGNUP_ID signup_id);
STATUS XTVSERIES_AMSLoggingForDeleteSignup(ULONG group_id);
#endif

#endif
