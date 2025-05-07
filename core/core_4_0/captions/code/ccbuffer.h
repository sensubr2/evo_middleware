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
$Revision:   1.0  $$Author:   bolta  $$Date:   Apr 25 2005 10:44:48  $
=========================================================================*/

/*==========================================================================
Conditional compilation directives.
*=========================================================================*/

#ifndef CCM_CCBYTEBUFFER_H
#define CCM_CCBYTEBUFFER_H

/** \file */

/**
 * \defgroup CCByteBuffer Closed Caption byte buffers
 * \ingroup ClosedCaptionStack
 * \brief Byte buffers for processing and handing on closed caption data between layers in the closed caption stack.
 */

/*==========================================================================
Global 'lint' directives.
*=========================================================================*/

/*==========================================================================
Header files.
=========================================================================*/

/* Implementation Headers. */

/* Module-scope Headers. */

/*==========================================================================
Constant definitions.
=========================================================================*/

#define CCM_CIRCULAR_BUFFER_SIZE 4096 /**< circular buffer size */
#define CCM_RESERVE_BUFFER_SIZE   1024 /**< size of reserve segment in circular buffer */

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

typedef struct CCM_CCByteBuffer_DynamicData_tag
{
    /* Read and Write pointers of the  buffer. */
    UBYTE *pubWritePtr;
    UBYTE *pubReadPtr;

    /* Peek and Poke pointers for data retrieval from and addition to the buffer. */
    UBYTE *pubPeekPtr;
    UBYTE *pubPokePtr;

    /* Bytes written or read from  buffer. */
    ULONG ulBytesWritten;
    ULONG ulBytesRead;

    /* bytes peeked to or poked from buffer. */
    ULONG ulBytesAlreadyPeeked;
    ULONG ulBytesAlreadyPoked;

} CCM_CCByteBuffer_DynamicDataT;

struct CCS_UtilitiesByteBufferData_tag
{
    /* Pointer to memory, marking beginning and end of the buffer. */
    UBYTE *pubBufferStartPtr;
    UBYTE *pubBufferEndPtr;

    /* Size of buffer. */
    ULONG ulTotalBufferSize;
    ULONG ulUsableBufferSize;
    ULONG ulReserveBufferSize;

    /* Buffer data stats. */
    ULONG ulBufferBytesUsed;
    ULONG ulBufferBytesFree;

    /*  Byte buffer, dynamic data. */
    CCM_CCByteBuffer_DynamicDataT tDynamicData;
    CCM_CCByteBuffer_DynamicDataT tInterimDynamicData;

    /* Flag to tell whether this buffer is in use or not. */
    BOOLEAN bInUse;
};

/*==========================================================================
Public function prototypes.
=========================================================================*/

/*--------------------------------------------------------------------------
Function Name: CCM_CCByteBufferInitialise
Description:   This function initialises the static arrays of byte buffers.
Parameters:    None.
Returns:       eSuccess             - Command successfully done.
               eErrorBadParameter   - Invalid parameter detected.
               eErrorCommandNotDone - Internal error.
*/
CCS_ReturnT CCM_CCByteBufferInitialise(void);

/*--------------------------------------------------------------------------
Function Name: CCM_CCByteBufferTerminate
Description:   This function terminates the static arrays of byte buffers.
Parameters:    None.
Returns:       eSuccess             - Command successfully done.
               eErrorBadParameter   - Invalid parameter detected.
               eErrorCommandNotDone - Internal error.
*/
CCS_ReturnT CCM_CCByteBufferTerminate(void);

/*--------------------------------------------------------------------------
Function Name: CCM_CCByteBufferCreate
Description:   This function creates the data buffers for each buffer object.
               NB. The memory for the buffer is allocated by the client and no
               memory allocation is done by this function.
Parameters:    ulBufferSize         - Total buffer size (i.e. size of memory passed in).
               ulReserveSize        - Size of reserve to be used (must be less than total).
               pubData              - Pointer to data allocated by calling client for buffer.
               ptBufferData         - Pointer to buffer control block data (buffer instance).
Returns:       eSuccess             - Command successfully done.
               eErrorBadParameter   - Invalid parameter detected.
               eErrorCommandNotDone - Internal error.
*/
CCS_ReturnT CCM_CCByteBufferCreate(ULONG                            ulBufferSize,
                                       ULONG                            ulReserveSize,
                                       UBYTE                            *pubData,
                                       struct CCS_UtilitiesByteBufferData_tag* *ptBufferData);

/*--------------------------------------------------------------------------
Function Name: CCM_CCByteBufferDestroy
Description:   This function destroys the given buffer.
Parameters:    ptBufferData         - Buffer instance.
Returns:       eSuccess             - Command successfully done.
               eErrorBadParameter   - Invalid parameter detected.
               eErrorCommandNotDone - Internal error.
*/
CCS_ReturnT CCM_CCByteBufferDestroy(struct CCS_UtilitiesByteBufferData_tag* ptBufferData);

/*--------------------------------------------------------------------------
Function Name: CCM_CCByteBufferClear
Description:   This function clears (resets) the given buffer.
Parameters:    ptBufferData         - Buffer instance.
Returns:       eSuccess             - Command successfully done.
               eErrorBadParameter   - Invalid parameter detected.
               eErrorCommandNotDone - Internal error.
*/
CCS_ReturnT CCM_CCByteBufferClear(struct CCS_UtilitiesByteBufferData_tag* ptBufferData);

/*--------------------------------------------------------------------------
Function Name: CCM_CCByteBufferResetPeekPtr
Description:   This function resets the peek pointer.
Parameters:    ptBufferData         - Buffer instance.
Returns:       eSuccess             - Command successfully done.
               eErrorBadParameter   - Invalid parameter detected.
               eErrorCommandNotDone - Internal error.
*/
CCS_ReturnT CCM_CCByteBufferResetPeekPtr(struct CCS_UtilitiesByteBufferData_tag* ptBufferData);

/*--------------------------------------------------------------------------
Function Name: CCM_CCByteBufferUpdateReadPtr
Description:   This function updates the read pointer.
Parameters:    ptBufferData         - Buffer instance.
Returns:       eSuccess             - Command successfully done.
               eErrorBadParameter   - Invalid parameter detected.
               eErrorCommandNotDone - Internal error.
*/
CCS_ReturnT CCM_CCByteBufferUpdateReadPtr(struct CCS_UtilitiesByteBufferData_tag* ptBufferData);

/*--------------------------------------------------------------------------
Function Name: CCM_CCByteBufferPeekReadByte
Description:   This function reads one byte of data from a given buffer. The peek
               pointer is then updated.
Parameters:    ptBufferData         - Buffer instance.
               ppubDataBytePtr      - Data bytes read.
Returns:       eSuccess             - Command successfully done.
               eErrorBadParameter   - Invalid parameter detected.
               eErrorCommandNotDone - Internal error.
*/
CCS_ReturnT CCM_CCByteBufferPeekReadByte(struct CCS_UtilitiesByteBufferData_tag* ptBufferData,
                                             UBYTE                            **ppubDataBytePtr);

/*--------------------------------------------------------------------------
Function Name: CCM_CCByteBufferReadChunk
Description:   This function reads a block of data of given size from the buffer. 
               The peek pointer is then updated. The read pointer is 'NOT' updated though.
Parameters:    ptBufferData         - Buffer instance.
               ulBytesToRead        - Number of bytes to read.
               ppubDataChunkPtr     - Pointer to data read.
Returns:       eSuccess             - Command successfully done.
               eErrorBadParameter   - Invalid parameter detected.
               eErrorCommandNotDone - Internal error.
*/
CCS_ReturnT CCM_CCByteBufferReadChunk(struct CCS_UtilitiesByteBufferData_tag* ptBufferData,
                                                 ULONG                 ulBytesToRead,
                                          UBYTE                            **ppubDataChunkPtr);

/*--------------------------------------------------------------------------
Function Name: CCM_CCByteBufferRead
Description:   This function does the same as ReadChunk except that the read pointer 'IS' also updated.
Parameters:    ptBufferData         - Buffer instance.
               ulBytesToRead        - Number of bytes to read.
               ppubDataPtr          - Pointer to data read.
Returns:       eSuccess             - Command successfully done.
               eErrorBadParameter   - Invalid parameter detected.
               eErrorCommandNotDone - Internal error.
*/
CCS_ReturnT CCM_CCByteBufferRead(struct CCS_UtilitiesByteBufferData_tag* ptBufferData,
                                            ULONG                 ulBytesToRead,
                                     UBYTE                            **ppubDataPtr);

/*--------------------------------------------------------------------------
Function Name: CCM_CCByteBufferWriteChunk
Description:   This function writes some data to the given buffer. It writes to the 
               buffer using the poke pointer which gets updated, but the write pointer 
               is 'NOT' updated. See ResetPokePtr and UpdateWritePtr functions also.
Parameters:    ptBufferData         - buffer instance
               pubData              - pointer to data to write to buffer
               ulBytesToWrite       - size of data to write
Returns:       eSuccess             - Command successfully done.
               eErrorBadParameter   - Invalid parameter detected.
               eErrorCommandNotDone - Internal error.
*/
CCS_ReturnT CCM_CCByteBufferWriteChunk(struct CCS_UtilitiesByteBufferData_tag* ptBufferData,
                                                  ULONG                 ulBytesToWrite,
                                                  UBYTE                 *pubDataToWrite);

/*--------------------------------------------------------------------------
Function Name: CCM_CCByteBufferWrite
Description:   This function does the same as WriteChunk 'BUT' it also updates
               the write pointer as well as the poke pointer. See UpdateWritePtr
               function.
Parameters:    ptBufferData         - Buffer instance.
               pubData              - Pointer to data to write to buffer.
               ulBytesToWrite       - Size of data to write.
Returns:       eSuccess             - Command successfully done.
               eErrorBadParameter   - Invalid parameter detected.
               eErrorCommandNotDone - Internal error.
*/
CCS_ReturnT CCM_CCByteBufferWrite(struct CCS_UtilitiesByteBufferData_tag* ptBufferData,
                                             ULONG                 ulBytesToWrite,
                                             UBYTE                 *pubDataToWrite);

/*--------------------------------------------------------------------------
Function Name: CCM_CCByteBufferResetPokePtr
Description:   This function resets the poke (write to buffer) pointer.
Parameters:    ptBufferData         - Buffer instance.
Returns:       eSuccess             - Command successfully done.
               eErrorBadParameter   - Invalid parameter detected.
               eErrorCommandNotDone - Internal error.
*/
CCS_ReturnT CCM_CCByteBufferResetPokePtr(struct CCS_UtilitiesByteBufferData_tag* ptBufferData);

/*--------------------------------------------------------------------------
Function Name: CCM_CCByteBufferUpdateWritePtr
Description:   This function updates the write pointer.
Parameters:    ptBufferData         - Buffer instance.
Returns:       eSuccess             - Command successfully done.
               eErrorBadParameter   - Invalid parameter detected.
               eErrorCommandNotDone - Internal error.
*/
CCS_ReturnT CCM_CCByteBufferUpdateWritePtr(struct CCS_UtilitiesByteBufferData_tag* ptBufferData);

/*--------------------------------------------------------------------------
Function Name: CCM_CCByteBufferWriteByte
Description:   This function writes one byte to the given buffer.
Parameters:    ptBufferData         - Buffer instance.
               ubDataByte           - Byte to write to buffer.
Returns:       eSuccess             - Command successfully done.
               eErrorBadParameter   - Invalid parameter detected.
               eErrorCommandNotDone - Internal error.
*/
CCS_ReturnT CCM_CCByteBufferWriteByte(struct CCS_UtilitiesByteBufferData_tag* ptBufferData,
                                                 UBYTE                 ubDataByte);

/*--------------------------------------------------------------------------
Function Name: CCM_CCByteBufferGetNumberOfBytesUsed
Description:   This function returns the number of bytes used in the buffer.
Parameters:    ptBufferData         - Buffer instance.
Returns:       ulBufferBytesUsed    - Number of bytes in buffer used.
*/
ULONG CCM_CCByteBufferGetNumberOfBytesUsed(struct CCS_UtilitiesByteBufferData_tag* ptBufferData);

/*--------------------------------------------------------------------------
Function Name: CCM_CCByteBufferGetNumberOfBytesFree
Description:   This function returns the number of bytes free in the buffer.
Parameters:    ptBufferData         - Buffer instance.
Returns:       ulBufferBytesFree    - Number of free bytes in buffer.
*/
ULONG CCM_CCByteBufferGetNumberOfBytesFree(struct CCS_UtilitiesByteBufferData_tag* ptBufferData);

/*==========================================================================
End of conditional compilation directive.
==========================================================================*/

#endif      /* CCM_CCBYTEBUFFER_H */

/*==========================================================================
End of File.
=========================================================================*/

