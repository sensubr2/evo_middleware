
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
 *  Project Name            :  MOR
 *  Task/Module Name        :  HDI to CDI Conversion Layer
 *  File Name               :  shim_utils.c
 *  Author                  :  
 *  Originated              :  09/July/2012
 *  Description             :  Support for Panorama Feature 
 *
 ******************************************************************************
 *  Modification History  (Ref. CVS for Modification History)
 *  ---------------------------------------------------------------------------
 *  $Revision:   1.0  $$Author:   Nagaraj Hegde  $$Date:   July 2012 12:50:00  $
 *******************************************************************************/
 /*CQ=>ULive01741319 - Initial SHIM transcoding changes CI_373*/
 
 #include <stdlib.h>
 #include <stdint.h>
 #include <string.h>
 #include <stdbool.h>
 #include "shim_utils.h"
 #include "shim_debug.h"
 
 
SHIM_LIST_t *SHIM_Add_Node_To_List_At_End(SHIM_LIST_t **list_head,void *data)
{
    SHIM_LIST_t *new_node = NULL;
    SHIM_LIST_t *list_temp = NULL;
    PANORAMA_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,""); 
    do
    {
        new_node = malloc(sizeof(SHIM_LIST_t));
        if((new_node == NULL))
        {
            PANORAMA_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"MALLOC FAILED");
            break;
        }
        new_node->data= data;
        new_node->next =NULL;
        if(*list_head==NULL)
        { 
            PANORAMA_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"ADDING THE FIRST NODE");
            new_node->prev = NULL;
            *list_head = new_node;
        }
        else
        {
            PANORAMA_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"ADDING TO THE END OF LIST");
            list_temp = *list_head;
            while(list_temp->next!=NULL)
            {
                list_temp = list_temp->next;
            }
            new_node->prev=list_temp;
            list_temp->next=new_node;
        }
       
     }while(0);
    PANORAMA_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"");
    return new_node;
}


void SHIM_Delete_Node_From_List(SHIM_LIST_t **list_head,SHIM_LIST_t *del_node)
{
    PANORAMA_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"");
    if(del_node->prev!=NULL)        
    {
        del_node->prev->next = del_node->next;
    }
    else
    {
        *list_head=del_node->next;
    }
    if(del_node->next!=NULL)
    {      
        del_node->next->prev =del_node->prev;           
    }     
   
    free(del_node);   
    PANORAMA_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"");
}

int SHIM_Find_Number_Of_Nodes_In_List(SHIM_LIST_t **list_head)
{
    uint32_t no_of_nodes=0;
    SHIM_LIST_t *tmp_node =*list_head;
    PANORAMA_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"");
    do
    {
        while(tmp_node!=NULL)
        {
            ++no_of_nodes;
            tmp_node=tmp_node->next;
        }
    
    }while(0);    
    PANORAMA_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"");
    return no_of_nodes;
}

unsigned int SHIM_Count_Bits(long n) 
{     
  unsigned int count; // c accumulates the total bits set in c
  
  for (count = 0; n; count++) 
    n &= n - 1; // clear the least significant bit set
    
  return count;
}




