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
*  Task/Module Name    :  Statistic Engine API								  *
*  File Name           :  setypes.h											  *
*  Author              :  Dipankar Dey                                        *
*  Originated          :                                                      *
*                                                                             *
*  Description         :													  *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*                                                                             *
*                                                                             *
*                                                                             *
*                                                                             *
*******************************************************************************/

#ifndef _SE_TYPES_H_
#define _SE_TYPES_H_

typedef unsigned short SESTATUS;

typedef unsigned long int 	SEULONG;
typedef unsigned short 		SEUSHORT;
typedef   		 short 		SESHORT;
typedef unsigned char  		SEUBYTE;

typedef struct _SE_TIME_STAMP_
{
    SEULONG		secs;
    SEUSHORT    mins;
    SEUSHORT 	day;
}SE_TIME_STAMP;

typedef enum _SE_BOOLEAN_
{
    SE_FALSE = 0,
    SE_TRUE
}SE_BOOLEAN;

#define SESTATUS_OK						((SESTATUS)0)
#define SESTATUS_ERROR					((SESTATUS)1)
#define SESTATUS_TABLE_FULL				((SESTATUS)2)
#define SESTATUS_TABLE_EMPTY			((SESTATUS)3)
#define SESTATUS_TOO_SMALL_TIMER_DELAY	((SESTATUS)4)


#define SESTATUS_ILLEGAL_PARAMETER		((SESTATUS)0xFFFA)

#define SESTATUS_CONTINUE         		((SESTATUS)0xFFFD)
#define SESTATUS_NOT_HANDLED      		((SESTATUS)0xFFFC)

/* Handle to the Stat Engine client. */
typedef void* SE_CLIENT_HANDLE;

#define _in_ 
#define _out_ 
#define _in_out_ 

#define _PRIVATE_ static
#define _PUBLIC_ 

#define MAX_SERVICE_GENRE_BYTES         (15)
#define MAX_VALUE_SEUBYTE               (255)

typedef enum 
    {
        SE_NORMAL_MODE    = 0,
        SE_STANDBY_MODE   = 1,
        SE_SHUTDOWN_MODE  = 2
    }SE_STANDBY_MODES;

typedef struct 
    _SE_STANDBY_LOG_PL_
    {
        SE_STANDBY_MODES 	se_mode;
        SE_TIME_STAMP		time_stamp;
    }SE_STANDBY_LOG_PL;

typedef struct 
    _SE_SERVICE_REF_
    {
        SEUSHORT  service_id;
        SEUSHORT  transport_stream_id;
        SEUSHORT  original_network_id;
    }SE_SERVICE_REF;

typedef struct 
    _SE_CHANNEL_CHANGE_LOG_PL_
    {
        SE_SERVICE_REF 	se_svc_ref;
        SE_TIME_STAMP	time_stamp;
    }SE_CHANNEL_CHANGE_LOG_PL;

typedef struct
    _SE_DVB_SERVICE_INFO_
    {
         SEUSHORT           pseudo_ch;
         SE_SERVICE_REF     serv_ref;
         SEUBYTE            serv_type;
         SEUBYTE            service_genre[MAX_SERVICE_GENRE_BYTES];
         SEUBYTE            num_of_genres;
    } SE_DVB_SERVICE_INFO;

typedef void* SE_TAG;

typedef void (*SE_ReadyFunc)(void);

SESTATUS
    SEAPI_SetReadyFunction(SE_ReadyFunc func);
#endif
