/*****************************************************************************
*  Copyright (c) 2001  : NDS
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  XTV Core
*  Task/Module Name    :  DBManager: Private Data SubTable
*  File Name           :  pdt_st.h
*  Author              :  Anxo Cerqueiro
*  Originated          :  21/02/02
*
*  Description         :  Definition of PDT subtable.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.1  $$Author:   EDWARDSL  $$Date:   Aug 26 2003 14:05:12  $
*
******************************************************************************/

#ifndef PDT_ST_INCLUDED
#define PDT_ST_INCLUDED

#include "ca_core.h"

typedef struct sub_table_pdt
{
    struct sub_table_pdt *next;
    /* methods */
    const struct sub_table_class *class;
    /* sub-table params */
    USHORT table_id_extension_1;
    USHORT table_id_extension_2;
    USHORT table_id_extension_3;
    TABLE_ID_COMBINATIONS type;
    UBYTE version_number;
    /* section association */
    UBYTE section_count;
    SECTION *section;
    /* table association */
    struct table *parent;
    STATUS status;
    UBYTE priority;
    XCONNECTION xconnection;
    /* PRIVATE */
    UBYTE table_id;
    UBYTE locked;
    UBYTE task_id; /* locking task */
    USHORT PID;
#ifdef USE_OSAL_INTERFACE_API
    OSAL_MUTEX mutex;
#else
    OS_EVENT *semaphore;
#endif
    SECTION *section_ptr;
    SUB_TABLE_HANDLE* sub_table_handle[MAX_NUM_ST_CLBCK_FNS];
    BOOLEAN ComnXConnBased;

/* BEGIN_IRIS_DATA_PDT */
/* PURPOSE: Support for IRIS private section tables 'TMS' and 'SCTE35' filtering */
#if defined(ENABLE_DAI_PDT_SUPPORT) || defined(IRIS_DATA_PDT)
    UBYTE   req_type;
    SECTION_FILTER_REQ_PARAMS filter_params;
#endif
/* END_IRIS_DATA_PDT */

} SUB_TABLE_PDT;

extern const SUB_TABLE_CLASS sub_table_class_pdt;
#endif

