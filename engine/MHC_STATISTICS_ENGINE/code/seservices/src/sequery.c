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
*  File Name           :  sequery.c											  *
*  Author              :  Dipankar Dey                                        *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Implementation of Statistic Engine's query module   *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*                                                                             *
*                                                                             *
*                                                                             *
*                                                                             *
*******************************************************************************/

#include <stdio.h>

#include "seevent.h"
#include "setypes.h"
#include "sequery.h"
#include "sedbm.h"
#include "selog.h"

_PUBLIC_ SESTATUS 
    SEQUERYAPI_GetList(SE_LIST_PARAM *list_param, SEUSHORT start_index, SEUSHORT *num_items, void *memory)
    {
        SESTATUS se_status = SESTATUS_ERROR	;
        SEUSHORT num_rec   = 0				;

        SE_ERROR_DBG(("\nSE:: Entry: SEQUERYAPI_GetList. list_param [%u], num_items [%d], memory [%u] ",list_param, *num_items, memory ));
        if((list_param != NULL) && (num_items != NULL) && (memory != NULL))
        {
            num_rec = *num_items;
            se_status = SEDBM_GetList(list_param, (SE_SERVICE_RECORD *)memory, &num_rec);
            SE_ERROR_DBG(("\nSE:: SEDBM_GetList() returned status [%d] and num_rec [%d] ",se_status,num_rec));
            *num_items = num_rec;
        }

        SE_ERROR_DBG(("\nSE:: Exit: SEQUERYAPI_GetList. status [%d] ",se_status));
        return se_status;
    }

