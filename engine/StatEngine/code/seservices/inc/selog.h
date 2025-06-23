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
*  Task/Module Name    :  Statistic Engine Services Module					  *
*  File Name           :  selog.h											  *
*  Author              :  Dipankar Dey                                        *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface for Statistic Engine's Debug log utility  *
*						  module											  *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*                                                                             *
*                                                                             *
*                                                                             *
*                                                                             *
*******************************************************************************/

#ifndef _SE_LOG_H_
#define _SE_LOG_H_

#ifdef SE_DEBUG
	#define SE_ERROR_DBG(param)	printf param; \
                                printf("\n")
    #define SE_INFO_DBG(param) printf param; \
                                printf("\n")
#else
	#define SE_ERROR_DBG(param)
    #define SE_INFO_DBG(param)
#endif

#endif
