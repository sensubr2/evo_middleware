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
*  Task/Module Name    :  DBManager: EIT Present/Following Subtable
*  File Name           :  eitpf_st.h
*  Author              :  Anxo Cerqueiro
*  Originated          :  26/02/02
*
*  Description         :  EIT-PF subtable description. 
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.2  $$Author:   EDWARDSL  $$Date:   May 20 2004 16:20:40  $
*
******************************************************************************/

#ifndef EITPF_ST_INCLUDED
#define EITPF_ST_INCLUDED

typedef struct eitpf_sub_table
{
    struct eitpf_sub_table *next;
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
	/* To make compatible API and CORE_Enable... interface */
	UBYTE api_enabled;
    /* PRIVATE */
    SECTION *section_ptr; /* used in CORE_NextSISubTableSection() */    
	UBYTE table_id; /* only used for CORE_EnableSISubTable() type activations */
	SUB_TABLE_HANDLE* sub_table_handle[MAX_NUM_ST_CLBCK_FNS];
} SUB_TABLE_EIT_PF;

extern const SUB_TABLE_CLASS sub_table_class_eit_pf;

#endif

