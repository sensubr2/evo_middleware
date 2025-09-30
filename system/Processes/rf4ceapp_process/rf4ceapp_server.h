
/*****************************************************************************
*  Copyright (c) NDS Limited 2006
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
* The copyright of this code and related documentation together with
* any other associated intellectual property rights are vested in
* NDS Limited and may not be used except in accordance with the terms
* of the licence that you have entered into with NDS Limited.
* Use of this material without an express licence from NDS Limited
* shall be an infringement of copyright and any other intellectual
* property rights that may be incorporated with this material.
*****************************************************************************
*
*  Project Name        :  Processes
*  Task/Module Name    :  rf4ceapp process
*  File Name           :  rf4ceapp_server.h
*  Author              :  vasundhara kamat
*  Originated          :  08/8/2017
*  Description         :  Header file for the rf4ceapp server interfaces
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:
*
******************************************************************************/

#ifndef _RF4CEAPP_SERVER_H_
#define _RF4CEAPP_SERVER_H_


void APIRf4ceAppStartUpClientCreate(void);
void Rf4ceAppSetCommandLineArguments(ULONG argc, UBYTE** argv);

#endif /*_RF4CEAPP_SERVER_H_*/
