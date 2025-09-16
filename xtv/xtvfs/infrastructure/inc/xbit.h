/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Purpose:
  Work with bitmaps. 

****************************************************************************/

#define BAD_XBIT_HANDLE (-1)

/*---------------------------------------------------------------------------*/
XTVFSSTATUS XBIT_InitBitMap(int ppartno,int size,int *handle);
/*!<
  \Description: Create and init bitmap
  \Parameters: 
      \- in:   ppartno :  Physical partition number
      \- in:   size :     size of bitmap in bits
      \- out:  handle     handle for user future requests

  \Returns: XTVFS_ERROR if allocation/init failed,otherwise XTVFS_SUCCEED
\*---------------------------------------------------------------------------*/

/*---------------------------------------------------------------------------*/
XTVFSSTATUS XBIT_SetRun1(int handle,int idx,int size);
/*!<
  \Description: Set value to 1 in the range, from idx to idx + size -1  of the bitmap represented by the handle.
  \Precondition: index and size should be multiple of 8.
  \Parameters: 
      \- in:   handle :     handle of the bitmap
      \- in:   idx        index in the bitmap
      \- in:   size        number of bits to be set

  \Returns: XTVFS_ERROR if handle or index not valid, otherwise XTVFS_SUCCEED
\*---------------------------------------------------------------------------*/

/*---------------------------------------------------------------------------*/
XTVFSSTATUS XBIT_Set(int handle,int idx,int value);
/*!<
  \Description: Set value in the given index of the bitmap represented by the handle.
  \Parameters: 
      \- in:   handle :     handle of the bitmap
      \- in:   idx        index in the bitmap
      \- in:   value        value to be set

  \Returns: XTVFS_ERROR if handle or index not valid, otherwise XTVFS_SUCCEED
\*---------------------------------------------------------------------------*/

/*---------------------------------------------------------------------------*/
XTVFSSTATUS XBIT_Get(int handle,int idx,int *value);
/*!<
  \Description: return value stored in the given index of the relevant bitmap
  \Parameters: 
      \- in:   handle :     handle of the bitmap
      \- in:   idx        index in the bitmap
      \- out:  value        returned value
  \Returns: XTVFS_ERROR if handle or index not valid, otherwise XTVFS_SUCCEED
\*---------------------------------------------------------------------------*/

/*---------------------------------------------------------------------------*/
XTVFSSTATUS XBIT_Free(int handle);
/*!<
  \Description: Free the bitmap
  \Parameters: 
      \- in:  handle     handle of bitmap

  \Returns:  XTVFS_SUCCEED
\*---------------------------------------------------------------------------*/

/*---------------------------------------------------------------------------*/
XTVFSSTATUS XBIT_GetContinuousRange(int handle,int idx,int value, int upBoundary, int *size);
/*!<
  \Description: return the number of continuous bits which has the given value from the
                given index and forward 
  \Parameters: 
      \- in:   handle :     handle of the bitmap
      \- in:   idx        index in the bitmap
      \- in:   value        value of continuous bits to be look for
	  \- in:   upBoundary   if >0 - upper boundary to which to check			
      \- out:  size         the size of continuous bits which has the given value

  \Returns: XTVFS_ERROR if handle or index not valid, otherwise XTVFS_SUCCEED
\*---------------------------------------------------------------------------*/


