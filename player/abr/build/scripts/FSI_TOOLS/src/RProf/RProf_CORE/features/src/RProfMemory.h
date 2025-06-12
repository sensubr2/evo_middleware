/*
 *     Copyright (c) NDS Limited 2005-2010
 *
 *     P R O P R I E T A R Y  & C O N F I D E N T I A L
 *
 *     The copyright of this code and related documentation together with
 *     any other associated intellectual property rights are vested in
 *     NDS Limited and may not be used except in accordance with the terms
 *     of the licence that you have entered into with NDS Limited.
 *     Use of this material without an express licence from NDS Limited
 *     shall be an infringement of copyright and any other intellectual
 *     property rights that may be incorporated with this material.
 *
 *     @author Mazen Tlais
 *
 *     @date 17/04/2012
 */

#ifndef __RPROF_MEMORY_H__
#define __RPROF_MEMORY_H__

#include <RProfTypes.h>

#define 	RPROF_MEM_COMPONENT_NAME       "Component"
#define 	RPROF_MEM_POOL_NAME            "Pool"
#define 	RPROF_MEM_PROCESS_NAME         "Process"
#define 	RPROF_MEM_USED_NAME            "Used"
#define 	RPROF_MEM_SIZE_NAME            "Pool Size"
#define 	RPROF_MEM_PEAK_NAME            "Peak"
#define 	RPROF_MEM_HIGH_WATERMARK_NAME  "High Watermark"
#define 	RPROF_MEM_BIGGEST_BLOCK_NAME   "Biggest Block"
#define 	RPROF_MEM_FREE_FRAGMENTS_NAME  "Free Fragments"
#define 	RPROF_MEM_STATUS_NAME          "Status"

#define 	RPROF_MEM_COMPONENT_ID        1
#define 	RPROF_MEM_POOL_ID             2
#define 	RPROF_MEM_PROCESS_ID          3
#define 	RPROF_MEM_USED_ID             4
#define 	RPROF_MEM_SIZE_ID             5
#define 	RPROF_MEM_TIME_ID             6
#define 	RPROF_MEM_PEAK_ID             7
#define 	RPROF_MEM_HIGH_WATERMARK_ID   8
#define 	RPROF_MEM_BIGGEST_BLOCK_ID    9
#define 	RPROF_MEM_FREE_FRAGMENTS_ID  10
#define 	RPROF_MEM_STATUS_ID          11

typedef struct
{
	short fieldID;
	short fieldType;
	char * fieldDescription;
}rprof_memory_field_t;

typedef rprof_status (*RProfMemoryCBK)(void **data,void * context);

rprof_status RPROF_MEMORY_Notification(void **data,void * context);

#endif
