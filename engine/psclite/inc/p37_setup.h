/****************************************************************************
*           Copyright (c) 2009       : NDS - News Digital Systems             					*
*                                                                             								*
*            P R O P R I E T A R Y       C O N F I D E N T I A L              						*
*****************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       				*
* without whose prior written permission its contents must not be published,  				*
* adapted or reproduced in any form or disclosed or issued to any third party.			*
*****************************************************************************
*                                                                             								*
*  Project Name        :  PSC Lite                                           							*
*  Task/Module Name    :  							                        				*
*  File Name           :  p37_setup.h                                            						*
*  Author              :  Pranay Jain                                       							*
*  Originated          :                                                      								*
*                                                                             								*
*  Description         :  								                  					*
*                      :                                                      								*
*                                                                             								*
*****************************************************************************
*                                                                             								*
*  Last Modification  (Ref. ClearCase for Modification History)                 					*
*  -------------------------------------------------------                    		*
*  $Revision:   1.0  $$Author:   pranayj  $$Date:   May 25 2009 16:01:58  $ 				*
*                                                                             								*
****************************************************************************/

#ifndef _P37_SETUP_H_
#define _P37_SETUP_H_

/*===========================================================================*/
/** @brief Sets the time before the start of an event that PSCLite Services
                should send a reminder notification to the application.
    @param[in] duration  The time difference between the notification and the event.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see PSETUP_GetTimeBeforeReminder()
*/
PUBFUNC XSTATUS PSETUP_SetTimeBeforeReminder ( _in_ XDURATION duration );
/*==========================================================================*/

/*===========================================================================*/
/** @brief Returns the time before the start of an event start that PSCLite Services
                should send a reminder notification to the application.
    @param[out] pDuration  The time difference between the notification and the event.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see PSETUP_SetTimeBeforeReminder()
*/
PUBFUNC XSTATUS PSETUP_GetTimeBeforeReminder ( _out_ XDURATION *pDuration);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Returns the fatal error status.
    @param[in out] pFatal_error_status  Pointer to the variable where error should be updated.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
*/
PUBFUNC XSTATUS PUTIL_GetFatalErrorStatus ( _in_out_ XDATA* pFatal_error_status);
/*==========================================================================*/

/*===========================================================*/
/** @brief Returns the fatal error status.
    @param void.
    @return #XSTATUS_OK Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
*/
PUBFUNC XSTATUS PINIT_XTVShutdown(void);
/*===========================================================*/

/*===========================================================================*/
/** @brief Sets the time value for which If the user wants to book a program,
        there shouldn't be other booked programs to start play before or
        after the interval of this value.
    @param[in] duration The time duration for which there shouldn't be other
        booked programs to start play before or after the duration.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
*/
PUBFUNC XSTATUS PSETUP_SetConflictIntervalTime( _in_ XDURATION duration );
/*==========================================================================*/

/*===========================================================================*/
/** @brief Returns the time value for which If the user wants to book a program,
        there shouldn't be other booked programs to start play before or
        after the interval of this value.
    @param[out] pDuration The time duration for which there shouldn't be other
        booked programs to start play before or after the duration.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
*/
PUBFUNC XSTATUS PSETUP_GetConflictIntervalTime( _out_ XDURATION *pDuration);
/*==========================================================================*/

#endif

