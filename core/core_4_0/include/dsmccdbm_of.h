/*****************************************************************************
*  Copyright (c) 1997  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS . without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :    DSMCC (NAB-98 Version) -R41
*  Task/Module Name    :    
*  File Name           :    dsmccdbm.h
*  Author              :    K.Cheung
*  Originated          :
*
*  Description         :	#define and prototype definitions for dsmccdbm.c
*                      :
*
******************************************************************************
*
*  Modification History
*  --------------------
*  Issue    Author   Date     Time     Comment
*
*  $Revision:   1.0  $$Author:   CHEUNGK  $$Date:   Apr 24 1998 16:40:56  $
*
******************************************************************************/

#ifdef DSMCC_USED

#ifndef DSMCC_DBM_INCLUDED
#define DSMCC_DBM_INCLUDED

#define DSMCC_TABLE_ENABLED         OK   /* status return */
#define MAX_DSMCC_ENABLED		    0xDB08

#define DSMCC_TABLE_DISABLED		OK   /* status return */
#define DSMCC_TABLE_NOT_ENABLED		0xDB09

#define DSM_DSI_DII_DEFAULT_SIZE    (4*1024)        /*Both DSI and DII holds one DVB section*/
#define DSM_DDB_BLOCK_SIZE          (4*1024)

/* DSM open filter acquition state */
#define DSM_OPEN_FILTER_ACQUISITION_ENABLED	 (1)
#define DSM_OPEN_FILTER_ACQUISITION_DISABLED (0)

#ifdef CORE_DSMCC_OPEN_FILTER
#ifdef CONTINUOUS_MONITOR_DSMCC
#define DSMCC_OBJECT_TIMER_LIMIT    (TMR_DSMCC - 2)/*1 - used for dsmcc continuous monitoring
                                                     1 - used for internal request from SRG object*/
#else
#define DSMCC_OBJECT_TIMER_LIMIT    (TMR_DSMCC - 1)/*1 - used for internal request from SRG object*/
#endif /* CONTINUOUS_MONITOR_DSMCC */
#else
#define DSMCC_OBJECT_TIMER_LIMIT    0
#endif /* CORE_DSMCC_OPEN_FILTER */

typedef enum
{   
    DSM_INDIVIDUAL_SUBTABLE_REQUEST = 1,  /*It will allocate or remove the subtable and schedule or deschedule will be happened*/
    DSM_OPEN_FILTER_REQUEST,              /*It will allocate the open filter subtable and schedule will be happened*/
    DSM_SUBTABLE_ASSOCIATION_REQUEST,     /*It will allocate the subtable and schedule will not be happened*/
    DSM_SUBTABLE_DISASSOCIATION_REQUEST,  /*It will remove the subtable and deschedule will not be happened*/
    DSM_SUBTABLE_SCHEDULE_REQUEST,        /*It will not allocate the subtable but, schedule alone will be happened for already availed subtable*/
    DSM_SUBTABLE_DESCHEDULE_REQUEST       /*It will not remove the subtable but, deschedule alone will be happened for already availed subtable*/
}DSM_TABLE_REQ_TYPE;

STATUS DSMCCEnableMsg (USHORT es_pid, UBYTE dsmcc_msg_type, USHORT identity, USHORT timeout, BOOLEAN update, ULONG mod_size, USHORT block_size, DSM_TABLE_REQ_TYPE dsmcc_req_type);/* $dsmcc$ */
STATUS DSMCCDisableMsg(USHORT es_pid, UBYTE dsmcc_msg_type, USHORT identity, DSM_TABLE_REQ_TYPE dsmcc_req_type);/* $dsmcc$ */

void DSMCCGetModBlockNumFromSection(UBYTE *p_section, USHORT *p_mod_block_num);
extern STATUS MCMFindApplRequestedDiiInCache(USHORT pid, USHORT mod_id);
extern STATUS MCMFindApplRequestedModuleInCache(USHORT pid, USHORT mod_id);
extern DSM_TABLE_REQ_TYPE DSMCCGetSubtableRequestType(UBYTE dsmcc_msg_type, BOOLEAN b_enable_subtable);
extern UBYTE GetOpenFilterState(UBYTE dsmcc_msg_type);
extern void UpdateOpenFilterState(UBYTE dsmcc_msg_type, UBYTE open_filter_state);
extern STATUS MCMDiscardNotRequiredModule(USHORT es_pid, USHORT identity, UBYTE dsmcc_msg_type, ULONG module_size, USHORT block_size);
extern STATUS MCMSetDsmccObjectTimer(USHORT es_pid, UBYTE dsmcc_msg_type, USHORT identity, ULONG timeout);

#endif
#endif

