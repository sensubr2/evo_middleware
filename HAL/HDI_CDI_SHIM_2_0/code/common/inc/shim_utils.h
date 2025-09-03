/*****************************************************************************
 *  Copyright (c) 2009  : NDS Ltd
 *
 *  P R O P R I E T A R Y    &    C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name             :  MOR
 *  Task/Module Name    :  HDI to CDI Conversion Layer
 *  File Name                  :  shim_utils.h
 *  Author                      :  
 *  Originated                 :  09/July/2012
 *
 *  Description                :  Support for Panorama Feature 
 *
 ******************************************************************************
 *  Modification History  (Ref. CVS for Modification History)
 *  ---------------------------------------------------------------------------
 *  $Revision:   1.0  $$Author:   Nagaraj Hegde  $$Date:   July 2012 12:55:00  $
 *******************************************************************************/
/* CQ=>ULive01296519 - Boot up profiling support in SHIM - v3.14_CI_244, CI_280 
   CQ=>ULive01741319 - Initial SHIM transcoding changes CI_373
*/
 
 
  
#ifndef SHIM_UTILS_PRIV_H
#define SHIM_UTILS_PRIV_H


typedef struct _node_
{
    void *data;
    struct  _node_ *next;
    struct  _node_ *prev;
}SHIM_LIST_t;


 SHIM_LIST_t *SHIM_Add_Node_To_List_At_End(SHIM_LIST_t **shim_list_head,void *data);
 void SHIM_Delete_Node_From_List(SHIM_LIST_t **shim_list,SHIM_LIST_t *del_node);
 int SHIM_Find_Number_Of_Nodes_In_List(SHIM_LIST_t **list_head);
 unsigned int SHIM_Count_Bits(long n);

#endif

#ifdef BOOTP_PROFILING_ENABLED
   void UpdateHdiInitTimeDifference(int tdiff,char* tskname);
   void Debug_PrintHdiInit(void);
#endif

