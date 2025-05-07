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
*  File Name           :  mhc_free_list.c
*  Author              :  D. G. Patel
*  Originated          :  27 Sep 2010
*
*  Description         :  Allocate & gives required free list.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.10  $$Author:   dharmendrap  $$Date:   Sep 27 2010 12:10:42  $
*
******************************************************************************/
/* ANSI includes */
#include <stdint.h>
#include <string.h>

/* intramodule includes */
#include "system_common.h"
#include "mhc_free_list.h"

#define MHC_DIAG_ID     (g_mhc_logging_id)

/*******************************************************************************
 *
 *  Function Name : FreeListPop
 *  Description   : Pops top object from a free list and initialises its fields.
 *
 *  Parameters    : Free list object pointer.
 *  Changes       : Free lists top and item_count fields and the popped objects
 *                  fields.
 *  Returns       : Pointer to popped object.
 *
 ******************************************************************************/
void * MHC_FREE_LIST_Pop(MHC_FREE_LIST * self)
{
    MHC_LINKABLE_NODE * node = NULL;

    if (self->item_count != 0)
    {
        node = self->top;
        self->top = node->next;
        node->next = NULL;
        self->item_count -= 1;
    }

    return ((void *)node);
}

/*******************************************************************************
 *
 *  Function Name : MHC_FREE_LIST_Push
 *  Description   : Pushes current object onto a free list.
 *
 *  Parameters    : Free list object and current object pointers.
 *  Changes       : Current object next field and free list item count and top
 *                  fields.
 *  Returns       : Nothing.
 *
 ******************************************************************************/
void MHC_FREE_LIST_Push(MHC_FREE_LIST * self, void * node, uint8_t size)
{
    memset(node, 0, size);
    ((MHC_LINKABLE_NODE *)node)->next = self->top;
    self->top = node;
    self->item_count += 1;
}


