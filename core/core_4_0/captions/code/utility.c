/*
Copyright (c) 2002  : NDS - News Digital Systems
---------------------------------------------------------------------------
P R O P R I E T A R Y    &    C O N F I D E N T I A L
---------------------------------------------------------------------------
The copyright of this document is vested in DigiMedia Vision Ltd. without
whose prior written permission its contents must not be published,adapted
or reproduced in any form or disclosed or issued to any third party.
*/

/*
---------------------------------------------------------------------------
File:       <Filename>.h
Purpose:    <Description>
---------------------------------------------------------------------------
Last Modification  (Ref. PVCS for Modification History)
$Revision:   1.0  $$Author:   bolta  $$Date:   Apr 25 2005 10:46:52  $
=========================================================================*/

/*=========================================================================
Header files.
=========================================================================*/

/* Implimentation Headers. */

/* Module-scope Headers. */
#include "ccbuffer.h"
#include "Utility.h"

/*==========================================================================
File scope constant definitions.
=========================================================================*/

/*==========================================================================
File scope macros.
=========================================================================*/

/*=========================================================================
Private (i.e. file scope) structures/unions & typedef's.
NB. All structures/unions must be typedef'd.
=========================================================================*/

typedef struct PRV_CCBuffers_tag
{
    CCM_CCByteBuffer_ObjectT    atBufferObj[CCM_CC_MAX_BUFFERS];
    CCM_CCByteBuffer_DataT      atBufferData[CCM_CC_MAX_BUFFERS];
    CCM_CCUInt32T               uiNumberBuffersRegistered;
} PRV_CCBuffersT;

/*=========================================================================
File scope function prototypes.
=========================================================================*/

/*=========================================================================
Local (i.e. static ) variables.
=========================================================================*/

static PRV_CCBuffersT gtCCBuffers;

/*=========================================================================
Definitions of local (file scope) functions.
=========================================================================*/

/*=========================================================================
Definitions of external linkage (i.e. public) functions.
=========================================================================*/

CCM_CCReturnT CCM_CCByteBuffer_tInit(void)
{
    CCM_CCUInt32T uiBufferCount = 0;

    for (uiBufferCount = 0; uiBufferCount < CCM_CC_MAX_BUFFERS; uiBufferCount++)
    {
        memset(&gtCCBuffers.atBufferObj[uiBufferCount], 0, sizeof(PRV_CCBuffersT));
        memset(&gtCCBuffers.atBufferData[uiBufferCount], 0, sizeof(CCM_CCByteBuffer_DataT));
        gtCCBuffers.atBufferObj[uiBufferCount].tInUse = FALSE;
    }

    gtCCBuffers.uiNumberBuffersRegistered = 0;

    return CCM_CCSuccess;
}

CCM_CCByteBuffer_ObjectT * CCM_CCByteBuffer_ptCreateNewObject(void)
{
    CCM_CCUInt32T uiBufferCount = 0;
    CCM_CCByteBuffer_ObjectT * ptFreeBufferObj = NULL;

    /* if reached max number of buffers we can handle return error - NULL */
    if (gtCCBuffers.uiNumberBuffersRegistered >= CCM_CC_MAX_BUFFERS)
    {
        return NULL;
    }

    /* look for a free  buffer */
    for (uiBufferCount = 0; uiBufferCount < CCM_CC_MAX_BUFFERS; uiBufferCount++)
    {
        if (gtCCBuffers.atBufferObj[uiBufferCount].tInUse == FALSE)
        {
            /* found a free  buffer, so store address and break */
            ptFreeBufferObj = &gtCCBuffers.atBufferObj[uiBufferCount];

            /* increment number buffers currently in use */
            gtCCBuffers.uiNumberBuffersRegistered++;
            break;
        }
    }

    /* assign function pointers for this object */
    ptFreeBufferObj->ptBufferData = (void*)&gtCCBuffers.atBufferData[uiBufferCount];
    ptFreeBufferObj->pfCreate = CCM_CCByteBuffer_tCreate;
    ptFreeBufferObj->pfReset = CCM_CCByteBuffer_tClear;

    /* else return address of cc buffer as handle */
    return ptFreeBufferObj;
}

CCM_CCReturnT CCM_CCByteBuffer_ptDestroyObject(CCM_CCByteBuffer_ObjectT * ptBufferObj)
{
    if (ptBufferObj == NULL)
    {
        return CCM_CCErrorBadParameter;
    }

    /* check this object is really in use */
    if (ptBufferObj->tInUse == TRUE)
    {
        /* reset this object */
        ptBufferObj->tInUse = FALSE;
        memset((ptBufferObj->ptBufferData), 0, sizeof(CCM_CCByteBuffer_DataT));
        memset(ptBufferObj, 0, sizeof(CCM_CCByteBuffer_ObjectT));
        /* decrement number of buffer objects in use */
        gtCCBuffers.uiNumberBuffersRegistered--;
    }
}

/*=========================================================================
End of File.
=========================================================================*/
