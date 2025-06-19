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


#endif /*_SE_INIT_H_*/
