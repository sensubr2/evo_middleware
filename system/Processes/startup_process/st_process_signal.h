/*****************************************************************************
 * Copyright (c) 2017  : Cisco Systems
 *
 * P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 * The copyright of this document is vested in System Systems without
 * whose prior written permission its contents must not be published,adapted
 * or reproduced in any form or disclosed or issued to any third party.
 ********************************************************************************
 *
 *  Project Name        :  NDS Startup Process
 *  Task/Module Name    :  Handle Singals
 *  File Name           :  st_process_signal.h
 *  Author              :  Kotresh N
 *
 *  Description         :  This module is used to handle various signals for
 *                         a process.
 * ******************************************************************************/
/******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *  $Revision:   1.0  $$Author: Kotresh N  $$Date:   Aug 23 2017 16:05:40  
 *  
 *******************************************************************************/

#ifndef __ST_PROCESS_SIGNAL_H__

#define __ST_PROCESS_SIGNAL_H__

/******************************************************************************
 *  * Function   : Startup_HandleSigKill
 *  * Scope      : Global
 *  * Description: This function creates takes appropriate action when a process
 *                 terminates with SIGKILL.
 *  * Input Parameter:
 *        spawned_procinfo -- Name of the crash log file
 *  * Output Parameter:
 *        None
 *    Return Value:
 *        None
 ******************************************************************************/
void StartUp_HandleSigKill(ST_SPAWNED_PROCESS_INFO *spawned_procinfo );

#endif /* __ST_PROCESS_SIGNAL_H__ */

