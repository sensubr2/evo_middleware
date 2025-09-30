/*
Copyright (c) NDS Limited 2009

P R O P R I E T A R Y & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
*/

/*
Panorama API parameter list file
*/

#ifndef PAN_PARAMS_H
#define PAN_PARAMS_H

/*File generated from params.txt */


#include "panmw_common.h"
#include "pan_db.h"
#include "dcf.h"
#include "mwds.h"
#include "params.txt"

/* param naming conventions
PAN_PARAM_<I|U|B|S|I64|D>_<param_name>
param_name will optionally have 'i's for indicating indexes required for getting the param
*/

#include "libpan.h"

#define PAN_GROUP_MW                   ((PAN_GROUP_t)0U)
#define PAN_GROUP_PAN                  ((PAN_GROUP_t)1U)
#define PAN_GROUP_PROJ                  ((PAN_GROUP_t)2U)

#define PAN_GROUP_SAMPLER_HDD					((PAN_GROUP_t)3U)
#define PAN_GROUP_SAMPLER_TUNER					((PAN_GROUP_t)4U)
#define PAN_GROUP_SAMPLER_OSD					((PAN_GROUP_t)5U)
#define PAN_GROUP_SAMPLER_VOD_FAILURES			((PAN_GROUP_t)6U)
#define PAN_GROUP_SAMPLER_VOD_SUCCESSES			((PAN_GROUP_t)7U)
#define PAN_GROUP_SAMPLER_FAILED_RECORDINGS		((PAN_GROUP_t)8U)
#define PAN_GROUP_SAMPLER_PARTIAL_RECORDINGS	        ((PAN_GROUP_t)9U)
#define PAN_GROUP_SAMPLER_RECORDED_EVENTS		((PAN_GROUP_t)10U)

#define PAN_GROUP_SAMPLER_DESCR_FAILURE			((PAN_GROUP_t)11U)
#define PAN_GROUP_SAMPLER_SESS_SETUP_FAILURE	        ((PAN_GROUP_t)12U)
#define PAN_GROUP_SAMPLER_TUNING_FAILURE		((PAN_GROUP_t)13U)
#define PAN_GROUP_SAMPLER_PUMP_FAILURE			((PAN_GROUP_t)14U)
#define PAN_GROUP_SAMPLER_VOD_SESS			((PAN_GROUP_t)15U)
#define PAN_GROUP_SAMPLER_PDL 				((PAN_GROUP_t)16U)

#define PAN_GROUP_LAST                  ((PAN_GROUP_t)17U)

#define PAN_PARAM_PANDB_ATTR_FLAG	(0x00000040U)
#define PAN_PARAM_PANDB_ATTRIB_Interval		(PANDB_ATTRIB_Interval|PAN_PARAM_PANDB_ATTR_FLAG)
#define PAN_PARAM_PANDB_ATTRIB_MaxItems		(PANDB_ATTRIB_MaxItems|PAN_PARAM_PANDB_ATTR_FLAG)
#define PAN_PARAM_PANDB_ATTRIB_TimeDepth	(PANDB_ATTRIB_TimeDepth|PAN_PARAM_PANDB_ATTR_FLAG)
#define PAN_PARAM_PANDB_ATTRIB_LastIndex	(PANDB_ATTRIB_LastIndex|PAN_PARAM_PANDB_ATTR_FLAG)
#define PAN_PARAM_PANDB_ATTRIB_NumItems		(PANDB_ATTRIB_NumItems|PAN_PARAM_PANDB_ATTR_FLAG)
#define PAN_PARAM_PANDB_ATTRIB_LastRead		(PANDB_ATTRIB_LastRead|PAN_PARAM_PANDB_ATTR_FLAG)
#define PAN_PARAM_PANDB_ATTRIB_NextIndex	(PANDB_ATTRIB_NextIndex|PAN_PARAM_PANDB_ATTR_FLAG)
#define PAN_PARAM_PANDB_ATTRIB_TimeStamp	(PANDB_ATTRIB_TimeStamp|PAN_PARAM_PANDB_ATTR_FLAG)

typedef struct PAN_GROUP_NAME_TAG{
	PAN_GROUP_t group;
	const char* name;
} PAN_GROUP_NAME_t;
extern PAN_GROUP_NAME_t panGroupNameTable[PAN_GROUP_LAST];



/*************************************************************
STRUCTURES TO GET SAMPLER ID OUT OF NAME
 *************************************************************/    
struct SAMPLER_DATA {
    PANDB_Sampler sampler;
    const char* name;
};


struct SAMPLER_DATA_TABLE { 
    struct SAMPLER_DATA *rows;
    uint32_t numRows;
};



/*GENERATING PARAMS TABLE OUT OF PARAMS.TXT FILE*/

#define FIRST_PAN_PARAM PAN_PARAM_S_DUMMY_PARAM_FOR_ZERO_INDEX=0,
#define MAKE_PARAM(str, args...) str, 
#define MAKE_PAN_PARAM(str, args...)
#define LAST_PAN_PARAM PAN_PARAM_S_DUMMY_PARAM_FOR_LAST_INDEX=0x10000000,
#define MAKE_VIRTUAL_PARAM(str) str,
#define MAKE_PARAM_OF_DS(str, ds, index, args...) str = ((PAN_PARAM) PAN_PARAM_GROUP_ID_TO_MASK(ds) | index ) , 

enum {
    CREATE_PAN_PARAMS
};

enum {
    CREATE_PARAM_OF_DS
};


enum {
    CREATE_PAN_DS_PARAMS
};

#undef MAKE_PARAM
#undef MAKE_PAN_PARAM
#undef MAKE_PARAM_OF_DS
#undef LAST_PAN_PARAM
#undef MAKE_VIRTUAL_PARAM
#undef FIRST_PAN_PARAM 

#endif /* #ifndef PAN_PARAMS_H */
