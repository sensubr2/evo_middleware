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
*  Task/Module Name    :  Statistic Engine query Module                       *
*  File Name           :  sequery.h                                           *
*  Author              :  Dipankar Dey                                        *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to query different data digest from       *
*                         Statistic Engine                                    *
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

/* Max number of channels returned by list type. */
#define SE_MAX_MOST_WATCHED_CHANNELS     (20)
#define SE_MAX_RECENT_WATCHED_CHANNELS   (10)

/* EPG defined service Genre menu hirarchy.
 * This could be used to get valid combinations of genres for a service
 */
#define MAX_GENRE_HIERARCHY         (2)
/* Enum to specify the Query List type.
 * This could be used to get most viewed services and genres
 */
typedef enum 
    _SE_LIST_TYPE_
    {
        /* Legacy list type used by existing EPG/AppEngine flows. */
        FAOURITE_CHANNEL = 0,                   /*_IN_ Specifies to query for most viewed channels */
        MOST_VIEWED_SERVICE_GENRE_HIERARCHY,    /*_IN_ Specifies to query for most viewed genre combinations */
        MOST_VIEWED_SERVICE_GENRE,              /*_IN_ Specifies to query for most viewed genres individually */
        MOST_WATCHED_CHANNEL,                   /*_IN_ Specifies to query for most viewed channels(LCN output). */
        RECENT_WATCHED_CHANNEL                  /*_IN_ Specifies to query for recently viewed channels (LCN output) */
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
         SEULONG         duration            ;
         SEULONG         hit                 ;
    } SE_SERVICE_RECORD;

typedef struct
    _SE_SERVICE_GENRE_RECORD_
    {
         SEUBYTE         srv_genres[MAX_GENRE_HIERARCHY];
         SEULONG         duration;
         SEULONG         hit;
    } SE_SERVICE_GENRE_RECORD;


/****************************************************************************
 *
 *  Function Name : SEQUERYAPI_GetList
 *  Description   : To get the statistics engine service/genre list.
 *
 * \param    IN : SE_LIST_PARAM list_param: List for Favourite channels, Most viewed Genre,
 *                                           Most watched channels, Recently watched channels
 *           IN : SEUSHORT start_index : Start Index
 *           IN : SEUSHORT num_items : In&out parameter of number of items
 *           OUT: void *memory : SE_SERVICE_RECORD -> if list type is FAOURITE_CHANNEL
 *              : void *memory : SEUSHORT[] -> if list type is MOST_WATCHED_CHANNEL
 *              : void *memory : SEUSHORT[] -> if list type is RECENT_WATCHED_CHANNEL
 *              : void *memory : SE_SERVICE_GENRE_RECORD -> if list type is MOST_VIEWED_SERVICE_GENRE_HIERARCHY
 *              : void *memory : SE_SERVICE_GENRE_RECORD -> if list type is MOST_VIEWED_SERVICE_GENRE
 *
 *  Note         : When list_param->list_type is RECENT_WATCHED_CHANNEL, this function
 *                 is non-reentrant due to shared file-scope scratch buffers. Callers
 *                 must serialize concurrent access externally.
 *
 *  Modifies      : Nothing.
 *
 *  Returns       : OK if succesful
 *                  ILLEGAL_FEATURE
 *                  ILLEGAL_PARAMETER
 *
 ******************************************************************************/
SESTATUS SEQUERYAPI_GetList(SE_LIST_PARAM *list_param,
                            SEUSHORT start_index,
                            SEUSHORT *num_items,
                            void *memory);

#endif

