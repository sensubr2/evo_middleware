/******************************************************************************
*           Copyright (c) 2009       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  GirgitManager                                       *
*  Task/Module Name    :  SkinScheduler                                       *
*  File Name           :  skinscheduler.h                                     *
*  Author              :  Pranay J                                            *
*  Originated          :                                                      *
*                                                                             *
*  Description         :                                                      *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. Clear Case for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:         $$Author: Pranay J                $$Date:                           *
*                                                                             *
******************************************************************************/

#ifndef _SKIN_SCHEDULER_H_
#define _SKIN_SCHEDULER_H_

/************************************************************************/
/*                              Function Prototypes                     */
/************************************************************************/

/*****************************************************************************
* Function: SKINSCHEDULER_ScheduleUpdates                                                                 *
*                                                                            *
* Description: Creates dependent schedule for performing an update action                       *
*                                                                            *
* Returns: GiM_OK if success                                                                  *
*           else GiM_ERROR                      *
*                                                                            *
* Parameters:  _in_ _UPDATE_LIST updates_list                                                              *
*                     _out_ ULONG* scheduled_loaders_list                                                       *
*                                                                            *
******************************************************************************/
GiM_STATUS SKINSCHEDULER_ScheduleUpdates(_in_ UPDATE_LIST* updates_list, _out_ ULONG* scheduled_loaders_list);

#endif



