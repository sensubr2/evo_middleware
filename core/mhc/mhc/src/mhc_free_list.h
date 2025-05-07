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
*  Project Name        :  MHC
*  Task/Module Name    :  Free list
*  File Name           :  mhc_free_list.h
*  Author              :  D. G. Patel
*  Originated          :  27 Sep 2010
*
*  Description         :  All free list structure & prototypes.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.10  $$Author:   dharmendrap  $$Date:   Sep 27 2010 12:10:42  $
*
******************************************************************************/

#ifdef __cplusplus

extern "C" {

#endif

#ifndef __INC_MHC_FREE_LIST__
#define __INC_MHC_FREE_LIST__

/* linkable inherited from by each free list object */
typedef struct _MHC_LINKABLE_NODE_
{
    struct _MHC_LINKABLE_NODE_ * next;
} MHC_LINKABLE_NODE;

/* free list class */
typedef struct _MHC_FREE_LIST_
{
    MHC_LINKABLE_NODE * top;
    uint8_t             item_count;
} MHC_FREE_LIST;

void * MHC_FREE_LIST_Pop (MHC_FREE_LIST * self);

void MHC_FREE_LIST_Push(MHC_FREE_LIST * self, void * node, uint8_t size);

#endif /* __INC_MHC_FREE_LIST__ */

#ifdef __cplusplus

}

#endif

