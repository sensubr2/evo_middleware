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
*  Task/Module Name    :  DBManager: CAT SubTable
*  File Name           :  cat_st.h
*  Author              :  Ian Moore
*  Originated          :  03-03-2004
*
*  Description         :  Definition of NIT subtable.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:   MOOREI  $$Date:   04 Mar 2004 11:53:06  $
*
******************************************************************************/

#ifndef CAT_ST_INCLUDED
#define CAT_ST_INCLUDED


typedef struct sub_table_cat
{
    struct sub_table *next;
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
    /* only used if allowed subtables from several xconnections. Otherwise, the xconnection
    is stored in the structure dbm_xconnections in dbmanger.c */
    XCONNECTION xconnection;
    SUB_TABLE_HANDLE* sub_table_handle[MAX_NUM_ST_CLBCK_FNS];
} SUB_TABLE_CAT;

#endif /*CAT_ST_INCLUDED*/


