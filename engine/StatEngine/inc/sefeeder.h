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
*  Project Name        :  Statistic Engine                                    *
*  Task/Module Name    :  Statistic Engine feeder Module                      *
*  File Name           :  sefeeder.h										  *
*  Author              :  Dipankar Dey                                        *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to provide log request to Statistic		  *
*						  Engine											  *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*                                                                             *
*                                                                             *
*                                                                             *
*                                                                             *
*******************************************************************************/

#ifndef _SE_FEEDER_H_
#define _SE_FEEDER_H_

SESTATUS
    SEFEEDERAPI_LogChannelChange(SE_CHANNEL_CHANGE_LOG_PL *payload);

SESTATUS
    SEFEEDERAPI_LogStandby(SE_STANDBY_LOG_PL *payload);

SESTATUS
    SEFEEDERAPI_LogConfigUpdate(SE_AUTO_FAV_CONFIG_LOG_PL *payload);

SESTATUS
    SEFEEDERAPI_LogAllSDTAcquired(SEUBYTE *payload);

SESTATUS
    SEFEEDERAPI_LogBATUpdate(SEUBYTE *payload);


#endif
