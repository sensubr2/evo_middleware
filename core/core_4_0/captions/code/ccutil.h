/*
Copyright (c) 2002	: NDS - News Digital Systems
---------------------------------------------------------------------------
P R O P R I E T A R Y	 &	  C O N F I D E N T I A L
---------------------------------------------------------------------------
The copyright of this document is vested in DigiMedia Vision Ltd. without
whose prior written permission its contents must not be published,adapted
or reproduced in any form or disclosed or issued to any third party.
*/

/*
---------------------------------------------------------------------------
File:		ccutil.h
Purpose:	Declaration of types and interfaces to the CC Stack Utilities.

            The following classes are implemented by the CC Stack Utilities.

            + DataStream
            + Timer
            + CCCircularByteBuffer

---------------------------------------------------------------------------
Last Modification  (Ref. PVCS for Modification History)
$Revision:   1.3  $$Author:   kennedyl  $$Date:   Jun 14 2005 14:02:56  $
=========================================================================*/

/*==========================================================================
Conditional compilation directives.
*=========================================================================*/

#ifndef CCS_UTILITIES_H
#define CCS_UTILITIES_H

/*==========================================================================
Global 'lint' directives.
*=========================================================================*/

/*==========================================================================
Header files.
=========================================================================*/

/* Implimentation Headers. */

/* Module-scope Headers. */

/*==========================================================================
Constant definitions.
=========================================================================*/

#define CUSTOM_VERTICAL_ANCHOR_OFFSET (101U)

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

/*--------------------------------------------------------------------------
Opaque type definition.
*/

typedef struct CCS_UtilitiesByteBufferData_tag* CCS_UtilitiesByteBufferDataT;

/** coding data ready struct containing cc data in buffer */
typedef struct cc_pl_coding_data_ready
{
    CCS_UtilitiesByteBufferDataT coding_buffer; /**< cc data buffer */
} CC_PL_CODING_DATA_READY;

/*--------------------------------------------------------------------------
Interface type definition.
*/

/* DataStream. */
typedef CCS_ReturnT (CCS_UtilitiesDataStreamNextBitFuncT)
                        (UBYTE   *pubBufferPtr,
                         UBYTE   *pubBitValue,
                         USHORT  *pusByteOffset,
                         UBYTE   *pubBitOffset);

typedef CCS_ReturnT (CCS_UtilitiesDataStreamNextBitsFuncT)
                        (UBYTE  *pubBufferPtr,
                         UBYTE  ubBitsToExtract,
                         ULONG  *pulBitStream,
                         USHORT *pusByteOffset,
                         UBYTE  *pubBitOffset);

/* Timer. */
typedef CCS_ReturnT (CCS_UtilitiesStartTimerFuncT) 
                        (ULONG    ulTimeOut,
                         ULONG    ulTimerEvent,
                         OS_EVENT *pDesitnationEventQueue, 
                         UBYTE    ubDestinationEventTask,
                         UBYTE    *pubTimerId);

typedef CCS_ReturnT (CCS_UtilitiesStopTimerFuncT) 
                        (UBYTE ubTimerId);

typedef CCS_ReturnT (CCS_UtilitiesGetTimerIdFuncT)
                        (ULONG ulTimerEvent, 
                         UBYTE *pubTimerId);

/* Byte Buffer. */
typedef CCS_ReturnT (CCS_UtilitiesByteBufferCreateFuncT)
                        (ULONG                            ulBufferSize,
                         ULONG                            ulReserveSize,
                         UBYTE                            *pubData,
                         CCS_UtilitiesByteBufferDataT *ptBufferData);

typedef CCS_ReturnT (CCS_UtilitiesByteBufferDestroyFuncT)
                        (CCS_UtilitiesByteBufferDataT ptBufferData);

typedef CCS_ReturnT (CCS_UtilitiesByteBufferResetFuncT)
                        (CCS_UtilitiesByteBufferDataT ptBufferData);

typedef CCS_ReturnT (CCS_UtilitiesByteBufferResetPeekPointerFuncT)
                        (CCS_UtilitiesByteBufferDataT ptBufferData);

typedef CCS_ReturnT (CCS_UtilitiesByteBufferUpdateReadPointerFuncT)
                        (CCS_UtilitiesByteBufferDataT ptBufferData);

typedef CCS_ReturnT (CCS_UtilitiesByteBufferPeekReadByteFuncT)
                        (CCS_UtilitiesByteBufferDataT ptBufferData,UBYTE **ppubDataBytePtr);

typedef CCS_ReturnT (CCS_UtilitiesByteBufferPeekReadChunkFuncT)
                        (CCS_UtilitiesByteBufferDataT ptBufferData,
                         ULONG ulBytesToRead,
                         UBYTE **ppubDataChunkPtr);

typedef CCS_ReturnT (CCS_UtilitiesByteBufferReadChunkFuncT)
                        (CCS_UtilitiesByteBufferDataT ptBufferData,
                         ULONG                                  ulBytesToRead,
                         UBYTE                                  **ppubDataPtr);

typedef CCS_ReturnT (CCS_UtilitiesByteBufferPokeWriteByteFuncT)
                        (CCS_UtilitiesByteBufferDataT ptBufferData,
                         UBYTE                               ubDataByte);

typedef CCS_ReturnT (CCS_UtilitiesByteBufferPokeWriteChunkFuncT)
                        (CCS_UtilitiesByteBufferDataT ptBufferData,
                         ULONG                                  ulBytesToWrite,
                         UBYTE                                  *pubDataToWrite);

typedef CCS_ReturnT (CCS_UtilitiesByteBufferWriteChunkFuncT)
                        (CCS_UtilitiesByteBufferDataT ptBufferData,
                         ULONG                               ulBytesToWrite,
                         UBYTE                            *pubDataToWrite);

typedef CCS_ReturnT (CCS_UtilitiesByteBufferResetPokePointerFuncT)
                        (CCS_UtilitiesByteBufferDataT ptBufferData);

typedef CCS_ReturnT (CCS_UtilitiesByteBufferUpdateWritePointerFuncT)
                        (CCS_UtilitiesByteBufferDataT ptBufferData);

typedef ULONG (CCS_UtilitiesByteBufferGetNumberOfUsedBytesFuncT)
              (CCS_UtilitiesByteBufferDataT ptBufferData);

typedef ULONG (CCS_UtilitiesByteBufferGetNumberOfFreeBytesFuncT)
              (CCS_UtilitiesByteBufferDataT ptBufferData);

/*--------------------------------------------------------------------------
Public type definition.
*/

typedef struct CCS_UtilitiesDataStreamClass_tag
{
    CCS_UtilitiesDataStreamNextBitFuncT  *pfGetNextBit;
    CCS_UtilitiesDataStreamNextBitsFuncT *pfGetNextBits;
} CCS_UtilitiesDataStreamClassT;

typedef struct CCS_UtilitiesTimerClass_tag 
{
    CCS_UtilitiesStartTimerFuncT   *pfStart;
    CCS_UtilitiesStopTimerFuncT    *pfStop;
    CCS_UtilitiesGetTimerIdFuncT   *pfGetTimerId;
} CCS_UtilitiesTimerClassT;

typedef struct CCS_UtilitiesByteBufferClass_tag
{
    CCS_UtilitiesByteBufferCreateFuncT                     *pfCreate;
    CCS_UtilitiesByteBufferDestroyFuncT                   *pfDestroy;
    
    CCS_UtilitiesByteBufferResetFuncT                       *pfReset;

    CCS_UtilitiesByteBufferResetPeekPointerFuncT     *pfResetPeekPtr;
    CCS_UtilitiesByteBufferResetPokePointerFuncT     *pfResetPokePtr;

    CCS_UtilitiesByteBufferUpdateReadPointerFuncT    *pfUpdateReadPtr;
    CCS_UtilitiesByteBufferUpdateWritePointerFuncT    *pfUpdateWritePtr;

    CCS_UtilitiesByteBufferPeekReadByteFuncT          *pfPeekReadByte;
    CCS_UtilitiesByteBufferPeekReadChunkFuncT       *pfPeekReadChunk;

    CCS_UtilitiesByteBufferPokeWriteByteFuncT          *pfPokeWriteByte;
    CCS_UtilitiesByteBufferPokeWriteChunkFuncT        *pfPokeWriteChunk;

    CCS_UtilitiesByteBufferReadChunkFuncT               *pfReadChunk;
    CCS_UtilitiesByteBufferWriteChunkFuncT               *pfWriteChunk;

    CCS_UtilitiesByteBufferGetNumberOfUsedBytesFuncT *pfGetNumberOfBytesUsed;
    CCS_UtilitiesByteBufferGetNumberOfFreeBytesFuncT *pfGetNumberOfBytesFree;

    CCS_UtilitiesByteBufferDataT                                   ptInstanceData;
} CCS_UtilitiesByteBufferClassT;

/*==========================================================================
Public function prototypes.
=========================================================================*/

/*--------------------------------------------------------------------------
Function Name: CCS_UtilitiesInitialise
Description:   Initialises all classes managed by the utilities module.
Parameters:    None.
Returns:       eSuccess - Command successfully done.
*/
CCS_ReturnT CCS_UtilitiesInitialise(void);

/*--------------------------------------------------------------------------
Function Name: CCS_UtilitiesTerminate
Description:   Terminates all classes managed by the utilities module.
Parameters:    None.
Returns:       eSuccess - Command successfully done.
*/
CCS_ReturnT CCS_UtilitiesTerminate(void);

/*--------------------------------------------------------------------------
Function Name: CCS_UtilitiesNewDataStream
Description:   Requests a data stream object.
Parameters:    ptDataStreamObject   - Pointer to data stream object.
Returns:       eSuccess             - Command successfully done.
               eErrorBadParameter   - Invalid parameter detected.
*/
CCS_ReturnT CCS_UtilitiesNewDataStream(CCS_UtilitiesDataStreamClassT *ptDataStreamObject);

/*--------------------------------------------------------------------------
Function Name: CCS_UtilitiesNewTimer
Description:   Requests a timer object.
Parameters:    ptTimerObject        - Pointer to timer object.
Returns:       eSuccess             - Command successfully done.
               eErrorBadParameter   - Invalid parameter detected.
*/
CCS_ReturnT CCS_UtilitiesNewTimer(CCS_UtilitiesTimerClassT *ptTimerObject);

/*--------------------------------------------------------------------------
Function Name: CCS_UtilitiesNewByteBuffer
Description:   Requests a byte buffer object.
Parameters:    ptByteBufferObject   - Pointer to byte buffer object.
Returns:       eSuccess             - Command successfully done.
               eErrorBadParameter   - Invalid parameter detected.
*/
CCS_ReturnT CCS_UtilitiesNewByteBuffer(CCS_UtilitiesByteBufferClassT *ptByteBufferObject);

/*==========================================================================
End of conditional compilation directive.
==========================================================================*/

#endif		/* CCS_UTILITIES_H */

/*==========================================================================
End of File.
=========================================================================*/

