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
File:       ccbuffer.h
Purpose:    Declaration of types and interfaces to the  byte buffer class.

            The  byte buffer class implements the  buffer 
            producer / consumer model for bytes. Filling and emptying the buffer
            is done with standard class reader and writer interfaces.

            Also provided is functionality to 'roll-back' previously written chunk. 
            This is accomplished by Interim readers and writers.
---------------------------------------------------------------------------
Last Modification  (Ref. PVCS for Modification History)
$Revision:   1.0  $$Author:   bolta  $$Date:   Apr 25 2005 10:44:42  $
=========================================================================*/

/*==========================================================================
Conditional compilation directives.
*=========================================================================*/

#ifndef CCM_CCUTILITY_H
#define CCM_CCUTILITY_H

/*==========================================================================
Global 'lint' directives.
*=========================================================================*/

/*==========================================================================
Header files.
=========================================================================*/

/* Implimentation Headers. */
#include "type.h" 
#include "ucos.h"
#include "hditype.h"
#include "cctypes.h"
#include "ccutil.h"
#include "ccbuffer.h"

/* Module-scope Headers. */

/*==========================================================================
Constant definitions.
=========================================================================*/

/** maximum number of CC byte buffers supported */
#define CCM_CC_MAX_BUFFERS  10

/*==========================================================================
Public macros.
=========================================================================*/

/*==========================================================================
Public error codes.
=========================================================================*/

/*==========================================================================
Public structures/unions & typedef's.
NB. All structures/unions must be typedef'd.
=========================================================================*/

/** definition of pointer to opaque data type held within CC byte buffer implementation */
typedef struct CCS_UtilitiesByteBufferData_tag * CCS_UtilitiesByteBufferDataT;

/** coding data ready struct containing cc data in buffer */
typedef struct cc_pl_coding_data_ready
{
    CCS_UtilitiesByteBufferDataT coding_buffer; /**< cc data buffer */
} CC_PL_CODING_DATA_READY;

/** public CC byte buffer object */
typedef struct CCM_CCByteBuffer_Object_tag
{
    CCS_UtilitiesByteBufferDataT                    ptBufferData; /**< byte buffer data pointer */

    CCS_UtilitiesByteBufferCreateFuncT              *pfCreate; /**< create function pointer */
    CCS_UtilitiesByteBufferDestroyFuncT             *pfDestroy; /**< destroy function pointer */

    CCS_UtilitiesByteBufferResetFuncT               *pfReset; /**< reset function pointer */

    CCS_UtilitiesByteBufferResetPeekPointerFuncT    *pfInterimResetPeekPointer; /**< reset peek pointer function */
    CCS_UtilitiesByteBufferUpdateReadPointerFuncT   *pfInterimUpdatePeekPointer; /**< update peek pointer function */
    CCS_UtilitiesByteBufferPeekReadByteFuncT        *pfInterimPeekReadByte; /**< read byte function */
    CCS_UtilitiesByteBufferPeekReadChunkFuncT       *pfInterimPeekReadChunk; /**< read chunk function */

    CCS_UtilitiesByteBufferResetPokePointerFuncT    *pfInterimResetWritePointer; /**< reset write pointer */
    CCS_UtilitiesByteBufferUpdateWritePointerFuncT  *pfInterimUpdateWritePointer; /**< update write pointer */
    CCS_UtilitiesByteBufferPokeWriteByteFuncT       *pfInterimPokeWriteByte; /**< write byte */
    CCS_UtilitiesByteBufferPokeWriteChunkFuncT      *pfWrite; /**< write chunk */

    CCM_CCBoolT                                 tInUse; /**< flag to indicate byte buffer current usage status */
} CCM_CCByteBuffer_ObjectT;

/*==========================================================================
Public function prototypes.
=========================================================================*/

/*---------------------------------------------------------------------------------*/
/**
 * initialise the byte buffers
 * @return CCM_CCSuccess - initialisation successful
 */
CCM_CCReturnT CCM_CCByteBuffer_tInit(void);

/*----------------------------------------------------------------------------------*/
/**
 * create new byte buffer object
 * @return CCM_CCByteBuffer_ObjectT * - pointer to created buffer
 */
CCM_CCByteBuffer_ObjectT * CCM_CCByteBuffer_ptCreateNewObject(void);

/*-----------------------------------------------------------------------------------*/
/**
 * destroy a given data buffer
 * @param ptBufferObj - pointer to buffer to destroy
 * @return CCM_CCSuccess - buffer destroyed ok
 * @return CCM_CCErrorBadParameter - invalid buffer address passed to function
 */
CCM_CCReturnT CCM_CCByteBuffer_ptDestroyObject(CCM_CCByteBuffer_ObjectT * ptBufferObj);

/*==========================================================================
End of conditional compilation directive.
==========================================================================*/

#endif      /* CCM_CCBYTEBUFFER_H */

/*==========================================================================
End of File.
=========================================================================*/

