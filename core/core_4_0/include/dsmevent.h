/*****************************************************************************
*  Copyright (c) 1997 - 2001  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS . without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :    DSMCC
*  Task/Module Name    :    
*  File Name           :    dsmevent.h
*  Author              :    K.Cheung
*  Originated          :
*
*  Description         :    This file contains events and payload definitions
*                      :    used by dsmcceng.c
*
******************************************************************************
*
*  Modification History
*  --------------------
*  Issue    Author   Date     Time     Comment
*
*  $Revision:   1.11  $$Author:   HOWROYDN  $$Date:   May 04 2001 14:45:42  $
*
******************************************************************************/

#ifndef DSMEVENT_INCLUDED
#define DSMEVENT_INCLUDED

/****** Defines ******/

/*Events sent from OFS -> DSMCC*/

#define DSM_EV_OFFSET                     (0x72000000UL)  /* CHECK THAT THIS IS NOT USED BY ANYONE ELSE */
#define	DSM_EV_SYNC_RETURN                (DSM_EV_OFFSET + 0x0001)
#define	DSM_EV_NEW_DSMCC_MSG              (DSM_EV_OFFSET + 0x0002)  /* generated from DBManager */
#define	DSM_EV_DSMCC_OBJECT_TIMED_OUT     (DSM_EV_OFFSET + 0x0003)  /* generated from DBManager	*/
#define DSM_EV_DSMCC_TIMEOUT_MSG          (DSM_EV_OFFSET + 0x0004)  /* generated from DBManager*/				
#define DSM_EV_ENABLE_DSMCC_CAROUSEL      (DSM_EV_OFFSET + 0x0005)  /* generated from Serv Mon*/				
#define DSM_EV_DISABLE_DSMCC_CAROUSEL     (DSM_EV_OFFSET + 0x0006)  /* generated from Serv Mon*/				
#define	DSM_EV_ACQUIRE_OBJECT             (DSM_EV_OFFSET + 0x0007)  /* generated from OFS/APP */
#define DSM_EV_DELETE_OBJECT              (DSM_EV_OFFSET + 0x0008)  /* generated from OFS/APP */
#define DSM_EV_READ_OBJECT                (DSM_EV_OFFSET + 0x0009)  /* generated from OFS/APP */
#define DSM_EV_RETURN_READ_COMPLETE       (DSM_EV_OFFSET + 0x000a)  /* generated from OFS/APP */
#define DSM_EV_ENQUIRE_OBJECT_VERSION     (DSM_EV_OFFSET + 0x000b)  /* generated from OFS/APP */
#define DSM_EV_RET_ENQ_OBJ_VER_COMPLETE   (DSM_EV_OFFSET + 0x000c)  /* generated from OFS/APP */
#define DSM_EV_ENABLE_TRIGGER_HANDLER     (DSM_EV_OFFSET + 0x000d)  /* generated from Serv Mon */
#define DSM_EV_DISABLE_TRIGGER_HANDLER    (DSM_EV_OFFSET + 0x000e)  /* generated from Serv Mon */
#define DSM_EV_LOW_SECTION_MEMORY         (DSM_EV_OFFSET + 0x000f) /*DEMO DSMCC ONLY*/
#define DSM_EV_READ_START_URL             (DSM_EV_OFFSET + 0x0010) /* generated from OFS/APP */
#define DSM_EV_RET_READ_START_URL         (DSM_EV_OFFSET + 0x0011) /* generated from OFS/APP */


#define DSM_EV_GET_OBJECT_NAME_LIST       (DSM_EV_OFFSET + 0x0012) /* generated from OFS/APP */
#define DSM_EV_RETURN_GET_OBJECT_NAME_LIST      (DSM_EV_OFFSET + 0x0013) /* generated from OFS/APP */
#define DSM_EV_DSMCC_MONITOR_TIMER_EXPIRED      (DSM_EV_OFFSET + 0x0014)  /* generated from timer   */
#define DSM_EV_DSMCC_OBJECT_TIMER_EXPIRED    	(DSM_EV_OFFSET + 0x0015)  /* generated from timer   */
#define DSM_EV_DSMCC_SRG_OBJECT_TIMER_EXPIRED   (DSM_EV_OFFSET + 0x0016)  /* generated from timer   */
#define DSM_EV_SCHEDULE_OBJECT_MODULES          (DSM_EV_OFFSET + 0x0017) /* generated from OFS/APP */
#define DSM_EV_RETURN_SCHEDULE_OBJECT_MODULES   (DSM_EV_OFFSET + 0x0018) /* generated from OFS/APP */

/******* Data structure definitions *********/

typedef enum
{
  DSM_OK = OK,
  DSM_INVALID_OBJECT_NAME,
  DSM_STARTUP_NOT_COMPLETE,
  DSM_INVALID_OBJ_REF,
  DSM_BUFFER_TOO_SMALL,
  DSM_AWAITING_OBJ_ACQ,
  DSM_UNABLE_TO_ACCESS_DATA,
  DSM_CAROUSEL_NOT_AVAILABLE,
  DSM_UNSPECIFIED,
  DSM_SRG_NOT_ACQUIRED,
  DSM_COMPONENT_NOT_AVAILABLE,
  DSM_INTERNAL_ERROR
} DSM_STATUS;


/*Payloads of events sent from DSMCC -> OFS*/

/*Payload associated with OFS_EV_DSMCC_OBJECT_ACQUIRED */
typedef struct ofs_pl_dsmcc_object_acquired
{
  OBJ_TAG object_tag;
  ULONG object_size;
  UBYTE version;
}OFS_PL_DSMCC_OBJECT_ACQUIRED;

/*Payload associated with OFS_EV_DSMCC_OBJECT_NOT_ACQUIRED */
typedef struct ofs_pl_dsmcc_object_not_acquired
{
  OBJ_TAG object_tag;
  DSM_STATUS status;
}OFS_PL_DSMCC_OBJECT_NOT_ACQUIRED;

typedef struct ofs_pl_trg_atvef_trigger
{
  ULONG version;
  UBYTE payload_len;
}OFS_PL_TRG_ATVEF_TRIGGER;

/* Payload associated with a Start URL */
typedef struct ofs_pl_dsmcc_start_url
{
  SERVICE_REF service_ref;
  ULONG carousel_id;
  UBYTE payload_len;
}OFS_PL_DSMCC_START_URL;

/*Payloads of events sent from OFS -> DSMCC*/

typedef struct dsm_pl_get_object_name_list    /* payload for DSM_EV_GET_OBJECT_NAME_LIST*/
{
  UBYTE *carousel_id_tag; 
  USHORT *no_of_objects;
  OBJECT_REQUEST *object_request; 
  BOOLEAN count_only_flag;        
  OBJ_NAME_LIST *obj_name_list;/* will be updated if count_only_flag is FALSE */
  UBYTE enquirers_task_id; 
}DSM_PL_GET_OBJECT_NAME_LIST;


/*Payloads of events sent from OFS -> DSMCC*/

typedef struct dsm_pl_schedule_object_modules    /* payload for DSM_PL_SCHEDULE_OBJECT_MODULES*/
{
  OBJ_NAME_LIST *obj_name_list;
  USHORT no_of_objects;
  UBYTE enquirers_task_id; 
}DSM_PL_SCHEDULE_OBJECT_MODULES;


typedef struct dsm_pl_return_get_object_name_list
{
  DSM_STATUS get_object_name_list_status;
}DSM_PL_RETURN_GET_OBJECT_NAME_LIST;


typedef struct dsm_pl_return_schedule_object_modules
{
  DSM_STATUS schedule_object_modules_status;
}DSM_PL_RETURN_SCHEDULE_OBJECT_MODULES;



typedef struct dsm_pl_new_dsmcc_msg		/* payload for	DSM_EV_NEW_DSMCC_MSG */
{
  USHORT es_pid;
  USHORT identity;
  UBYTE dsmcc_msg_type;

} DSM_PL_NEW_DSMCC_MSG;

typedef struct dsm_pl_dsmcc_timeout_msg		/* payload for	DSM_EV_DSMCC_TIMEOUT_MSG */
{
  USHORT es_pid;
  USHORT identity;
  UBYTE dsmcc_msg_type;

} DSM_PL_DSMCC_TIMEOUT_MSG;

typedef struct dsm_pl_enable_dsmcc_carousel     /* payload for DSM_EV_ENABLE_DSMCC_CAROUSEL*/
{
  SERVICE_REF service_ref;
  USHORT es_pid;
  UBYTE component_tag;
}DSM_PL_ENABLE_DSMCC_CAROUSEL;

typedef struct dsm_pl_enable_trigger_handler     /* payload for DSM_EV_ENABLE_TRIGGER_HANDLER*/
{
  SERVICE_REF service_ref;
  USHORT es_pid;
}DSM_PL_ENABLE_TRIGGER_HANDLER;

typedef struct dsm_pl_acquire_object     /* payload for DSM_EV_ACQUIRE_OBJECT*/
{
  OBJ_TAG object_tag;
  MEMORY_TAG object_name_tag; /*Free on receipt!*/
  UBYTE object_name_len;
}DSM_PL_ACQUIRE_OBJECT;

typedef struct dsm_pl_delete_object     /* payload for DSM_EV_DELETE_DSMCC_OBJECT*/
{
  OBJ_TAG object_tag;
}DSM_PL_DELETE_OBJECT;

typedef struct dsm_pl_read_object     /* payload for DSM_EV_READ_DSMCC_OBJECT*/
{
  OBJ_TAG object_tag;
  UBYTE *buffer;
  ULONG buffer_size;
  UBYTE readers_task_id; 
}DSM_PL_READ_OBJECT;

typedef struct dsm_pl_return_read_complete
{
  DSM_STATUS read_status;
}DSM_PL_RETURN_READ_COMPLETE;

typedef struct dsm_pl_enquire_object_version    /* payload for DSM_EV_ENQUIRE_OBJECT_VERSION*/
{
  UBYTE *object_name;
  UBYTE object_name_len;
  UBYTE *p_version;
  UBYTE enquirers_task_id; 
}DSM_PL_ENQUIRE_OBJECT_VERSION;

typedef struct dsm_pl_return_enquire_object_version
{
  DSM_STATUS enquire_status;
}DSM_PL_RETURN_ENQUIRE_OBJECT_VERSION;

typedef struct dsm_pl_read_start_url    /* payload for DSM_EV_READ_START_URL*/
{
  ULONG carousel_id;
  UBYTE *ptr;
  UBYTE ptr_len;
  UBYTE readers_task_id; 
}DSM_PL_READ_START_URL;

typedef struct dsm_pl_return_read_start_url
{
  DSM_STATUS read_status;
}DSM_PL_RETURN_READ_START_URL;



#endif /* #ifndef DSMEVENT_INCLUDED  */

