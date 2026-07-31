/*****************************************************************************
*  Copyright (c) 2005  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  NDS Core EPG Engine
*  Task/Module Name    :
*
*  File Name           :  statengineinit.c
*  Author              :  Supreet Kaur
*  Originated          :  20/05/2019
*
*  Description         :  Infrastructure for initialisation of stat Engine.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:   skaur  $$Date:   May 20 2019  03:38:20  $
*
******************************************************************************/

#ifndef _SE_INIT_H_
#define _SE_INIT_H_

/* Channel list type for ENGAPIStatisticsEngineGetChannelLcnList */
typedef enum
{
    SE_CHANNEL_LIST_TYPE_MOST_WATCHED   = 0,
    SE_CHANNEL_LIST_TYPE_RECENT_WATCHED = 1
} SE_CHANNEL_LIST_TYPE;

/* SE_MAX_MOST_WATCHED_CHANNELS / SE_MAX_RECENT_WATCHED_CHANNELS are defined
 * in sequery.h (StatEngine list-type hard caps); reused here rather than
 * duplicated. */

/************************************************************************/
/* Function Name: STATISTICS_ENGINE_Init                                   */
/*                                                                      */
/* Description  : Function to Initialize Statistics Engine module.  */
/*                Called at the time of applicaiton initilization.      */
/*                Configures StatisticsEngine, with Client specific     */
/*                configuration values.                                 */
/*                                                                      */
/* Parameters   : None                                                  */
/*                                                                      */
/* Returns      : STATUS    - OK      if successful                     */
/*                            ERROR   otherwise                         */
/************************************************************************/
STATUS STATISTICS_ENGINE_Init(void);

/************************************************************************/
/* Function Name: STATISTICS_ENGINE_HandleChannelChange    ...      */
/*                                                                      */
/* Description  : Function to make a Log request to Statistics Engine   */
/*                on channel change.                                    */
/*                Called on every channel change.                       */
/*                                                                      */
/* Parameters   : _in_ svc_ref      DVB Service Reference of the        */
/*                                  currently tuned chanel.             */
/*                                                                      */
/* Returns      : STATUS    - OK      if successful                     */
/*                            ERROR   otherwise                         */
/************************************************************************/
STATUS STATISTICS_ENGINE_HandleChannelChange(_in_ SERVICE_REF *svc_ref);

/************************************************************************/
/* Function Name: STATISTICS_ENGINE_HandleStandby                          */
/*                                                                      */
/* Description  : Function to make a Log request to Statistics Engine   */
/*                when STB's operating mode is changed.                 */
/*                                                                      */
/* Parameters   : _in_ operating_mode   Current STB Operating Mode.     */
/*                                                                      */
/* Returns      : STATUS    - OK      if successful                     */
/*                            ERROR   otherwise                         */
/************************************************************************/
STATUS STATISTICS_ENGINE_HandleStandby(OPERATING_MODES operating_mode);

/************************************************************************/
/* Function Name: ENGAPIStatisticsEngineGetChannelLcnList               */
/*                                                                      */
/* Description  : Returns a list of channel LCNs for the requested      */
/*                list type (most-watched or recently-watched).         */
/*                                                                      */
/* Parameters   : _in_     list_type List type:                         */
/*                                    SE_CHANNEL_LIST_TYPE_MOST_WATCHED */
/*                                    SE_CHANNEL_LIST_TYPE_RECENT_WATCHED */
/*                _in_out_ count     In: Maximum number of LCNs to      */
/*                                    return (caller's buffer capacity).*/
/*                                    Must be greater than 0.           */
/*                                    Out: Number of LCNs written into  */
/*                                    lcn_list on success.              */
/*                _out_    lcn_list  Caller-allocated array to receive */
/*                                    the LCN values.                   */
/*                                                                      */
/* Returns      : STATUS    - OK      if successful (or no data)        */
/*                            ERROR   if parameters are invalid or      */
/*                                    StatEngine hard-fails             */
/************************************************************************/
STATUS ENGAPIStatisticsEngineGetChannelLcnList(
    _in_     SE_CHANNEL_LIST_TYPE  list_type,
    _in_out_ USHORT *count,
    _out_    USHORT *lcn_list);


#endif /*_SE_INIT_H_*/
