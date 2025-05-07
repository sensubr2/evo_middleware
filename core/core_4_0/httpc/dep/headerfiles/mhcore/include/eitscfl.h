/*****************************************************************************
*  Copyright (c) 2003  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS . without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :    EIT SC Fast Load
*  Task/Module Name    :    Core Includes
*  File Name           :    eitscfl.h
*  Author              :    Vaijayanthi Mala
*  Creation Date       :    09/04/08
*
*  Description         :
*
******************************************************************************/
#ifndef _EITSCFL_H_
#define _EITSCFL_H_

#ifdef EITSC_FAST_LOAD
#define DAYS_0_3_TBL_COUNT 2
#define DAYS_4_7_TBL_COUNT 4
#define EIT_SC_GLOBAL 0
#define EIT_SC_SERVICE 1
#define MAX_NUM_SERVICES NUM_OF_EIT_SC_SUB_TABLES
#define EITSC_RESCHEDULE_TIME_DLY	100
#define EITSC_OPEN_FILTER_SUBTABLE_CNT		4 /*maximum number of days of schedule/ 2 */
#define FOUR_DAY 	(4)
#define EIGHT_DAY	(8)
#if (EITSC_FAST_LOAD == EIGHT_DAY)
	#define EITSC_SPLIT_DAY (4)
#else
	#define EITSC_SPLIT_DAY  EITSC_FAST_LOAD
#endif


#define SVC_EMPTY		0x01
#define SVC_COMPLETE	        0x02
#define SVC_UPDATING	        0x04

#define SVC_LIST_STATE_DISABLED              (0x0001)
#define SVC_LIST_STATE_ENABLED               (0x0002)
#define SVC_LIST_STATE_ACQUISITION_STOPPED   (0x0004)

/*Status of service*/
typedef enum {
	SVC_ADDED,
	SVC_COLLECTION_STARTED,
	SVC_COLLECTION_COMPLETED
} SERVICE_STATE;



/*Structure to hold service details present in current bouquet*/
typedef struct _svc_list {
	int chn_no;
	SERVICE_REF 	svc_ref;
	SERVICE_STATE	state[EITSC_OPEN_FILTER_SUBTABLE_CNT]; /*State - 0:TID 0x50, 1:TID 0x51, 2:TID 0x60, 3:TID 0x61.*/
	STATUS          service_acq_status;
	struct _svc_list *next;
} SVC_LIST;

extern  SVC_LIST 	svc_list_head[MAX_NUM_SERVICES];
extern  SVC_LIST 	*svc_list_head_ptr;
extern  USHORT	g_svc_count;

extern BOOLEAN g_fast_load_on;
extern USHORT g_svc_count_tbl[EITSC_OPEN_FILTER_SUBTABLE_CNT];
extern int g_eit_sc_tbl_complete_cnt;
extern UBYTE g_eitsc_days_acquired;
#endif

#define DBG_LIST_SIZE	(MAX_NUM_SERVICES + EITSC_OPEN_FILTER_SUBTABLE_CNT)

#ifdef EITSC_FAST_LOAD_SECTION_DEBUG
#define MAX_SECTIONS     256

typedef struct
{
	ULONG section_acquired_time;
	int section_number;
	USHORT sec_size;
   	int table_id;
}eit_sc_section_acq_time;

typedef struct
{
   UBYTE action; /*0-setallocation 1-resetallocation 2- subtable complete*/
   ULONG acquisition_time;
   eit_sc_section_acq_time sec_day_0_3[EITSC_OPEN_FILTER_SUBTABLE_CNT][MAX_SECTIONS];
   eit_sc_section_acq_time sec_day_4_7[EITSC_OPEN_FILTER_SUBTABLE_CNT][MAX_SECTIONS];
   int table_id;
   int svcId;
   int ts_id;
   int network_id;
   int sec_count_day_0_3;
   int sec_count_day_4_7;
}eit_sc_acquisition_time;


extern eit_sc_acquisition_time sec_acq_time[DBG_LIST_SIZE];
extern int sec_acq_index;
#endif

#ifdef EITSC_FAST_LOAD_DEBUG
typedef struct _set_alloc {
   UBYTE action; /*0-setallocation 1-resetallocation 2- subtable complete*/
   ULONG acquisition_time[EITSC_OPEN_FILTER_SUBTABLE_CNT * 2];
   UBYTE  table_id[EITSC_OPEN_FILTER_SUBTABLE_CNT * 2];
   UBYTE secNum[EITSC_OPEN_FILTER_SUBTABLE_CNT * 2];
   UBYTE verNum[EITSC_OPEN_FILTER_SUBTABLE_CNT * 2];
   UBYTE lastSecNum[EITSC_OPEN_FILTER_SUBTABLE_CNT * 2];
   UBYTE segNum[EITSC_OPEN_FILTER_SUBTABLE_CNT * 2];
   int svcId;
   int ts_id;
   int network_id;
} set_alloc;

extern USHORT svc_list_index;
extern set_alloc svc_comp_list[DBG_LIST_SIZE];
extern ULONG eitsc_start_time;
#endif


#endif /*_EITSCFL_H_*/

