/*****************************************************************************
*  Copyright (c) 2004  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS . without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Core 4.2
*  Task/Module Name    : Service Monitor / Diagnostigs
*  File Name           : diags.h
*  Author              : 
*  Creation Date       : 
*
*  Description         : Header file for internal SVM diagnostics definitions
*
******************************************************************************/

#ifndef DIAGS_HEADER
#define DIAGS_HEADER

STATUS ActionDiagnosticAlarm(void *payload);
STATUS ActionCheckHDDTemperatureWarning(void *payload);
STATUS ActionCheckCPUTemperatureWarning(void *payload);
STATUS ActionGetTemperatureWarning(void *payload);

#endif /* DIAGS_HEADER */


