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
*  Task/Module Name    :  Statistic Engine query Module						  *
*  File Name           :  sequery.h											  *
*  Author              :  Dipankar Dey                                        *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to query different data digest from 	  *
*						  Statistic Engine									  *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*                                                                             *
*                                                                             *
*                                                                             *
*                                                                             *
*******************************************************************************/

#ifndef _SE_QUERY_H_
#define _SE_QUERY_H_

typedef enum 
    _SE_LIST_TYPE_
    {
        FAOURITE_CHANNEL = 0,
        SERVICE_GENRE 
    }SE_LIST_TYPE;

typedef enum 
    _SE_LIST_SORT_TYPE_
    {
        SE_LIST_SORT_TYPE_DURATION,
        SE_LIST_SORT_TYPE_PSEUDO_CHANNEL,
        SE_LIST_SORT_TYPE_HIT,
        SE_LIST_SORT_TYPE_TIME,
        SE_LIST_SORT_TYPE_RANK
    }SE_LIST_SORT_TYPE;

typedef enum 
    _SE_LIST_SORT_ORDER_
    {
        ASCENDING = 0,
        DESCENDING
    }SE_LIST_SORT_ORDER;

typedef enum 
    _SE_LIST_FILTER_TYPE_
    {
        RADIO_CHANNELS = 0,
        NON_RADIO_CHANNELS
    }SE_LIST_FILTER_TYPE;

typedef struct 
    _SE_LIST_PARAM_
    {
        SE_LIST_TYPE         list_type;
        SE_LIST_SORT_ORDER   sort_order;
        SE_LIST_SORT_TYPE    sort_type;
        SE_LIST_FILTER_TYPE  filter;
        SEUBYTE              list_user_id;
    } SE_LIST_PARAM;

typedef struct
    _SE_SERVICE_RECORD_
    {
         SE_SERVICE_REF  serv_ref            ;
         SEUBYTE         service_genre       ;
         SEULONG		 duration			 ;
         SEULONG		 hit				 ;
    } SE_SERVICE_RECORD;

SESTATUS SEQUERYAPI_GetList(SE_LIST_PARAM *list_param, SEUSHORT start_index, SEUSHORT *num_items, void *memory);

#endif

