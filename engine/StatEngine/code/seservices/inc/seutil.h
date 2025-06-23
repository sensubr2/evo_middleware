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
*  File Name           :  seutil.h											  *
*  Author              :  Dipankar Dey                                        *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Implementation of Statistic Engine's DB module	  *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*                                                                             *
*                                                                             *
*                                                                             *
*                                                                             *
*******************************************************************************/

#define EQUAL_SERVICE_REF(A, B)	((A->service_id == B->service_id) && \
                    (A->transport_stream_id == B->transport_stream_id) && \
                    (A->original_network_id == B->original_network_id))

void
	SEUTIL_ConvertTimeStampToSeconds(SE_TIME_STAMP *time_stamp_1, SEULONG *secs_1);

void
	SEUTIL_ConvertTimeStampToMinutes(SE_TIME_STAMP *time_stamp_1, SEULONG *mins_1);

void
	SEUTIL_GetTimeDifferenceInSeconds(SE_TIME_STAMP *time_stamp_1, SE_TIME_STAMP *time_stamp_2, SEULONG *diff);

void
	SEUTIL_GetTimeDifferenceInMinutes(SE_TIME_STAMP *time_stamp_1, SE_TIME_STAMP *time_stamp_2, SEULONG *diff);

