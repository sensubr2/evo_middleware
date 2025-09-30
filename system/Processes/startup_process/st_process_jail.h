/**********************************************************************
*
* Copyright (c) Cisco Systems Inc. 2014
*
* P R O P R I E T A R Y  &  C O N F I D E N T I A L
*
* The copyright of this code and related documentation together with any other
* associated intellectual property rights are vested in Cisco Systems and may
* not be used except in accordance with the terms of the license that you have
* entered into with Cisco Systems Inc.. Use of this material without an express
* license from Cisco Systems Inc. shall be an infringement of copyright and any
* other intellectual property rights that may be incorporated with this 
* material.
*
***********************************************************************
*
* Project Name     : Startup Process
* Task/Module Name :
* File Name        : st_process_jail.h
* Author           : Saravanan KR
* Description      : Jail the un-trusted process
*
***********************************************************************/

#ifndef __ST_PROCESS_JAIL_H__
#define __ST_PROCESS_JAIL_H__

/** @brief Spawn the mentioned process in Jailed Directory as per the mentioned
  * configuration file.
  * @param  # [in] - procinfo - Process info of the spwaned process
  * @param  # [in] - arg - To spawn the process
  * @retval #pid_t
  */
pid_t StartUp_SpawnInJail(ST_PROCESS_INFO *procinfo, char *args[]);

#endif /* __ST_PROCESS_JAIL_H__ */

