/***************************************************************************
 *     Copyright (c) 2005, Broadcom Corporation
 *     All Rights Reserved
 *     Confidential Property of Broadcom Corporation
 *
 *  THIS SOFTWARE MAY ONLY BE USED SUBJECT TO AN EXECUTED SOFTWARE LICENSE
 *  AGREEMENT  BETWEEN THE USER AND BROADCOM.  YOU HAVE NO RIGHT TO USE OR
 *  EXPLOIT THIS MATERIAL EXCEPT SUBJECT TO THE TERMS OF SUCH AN AGREEMENT.
 *
 * $brcm_Workfile: $
 * $brcm_Revision: $
 * $brcm_Date:$
 *
 * Module Description: This file was obtained from NDS.
 * 
 * Copyright (c) 2004  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        : XTV
 *  Task/Module Name    :
 *  File Name           :
 *  Author              : Dooby H.
 *  Originated          :
 *
 *  Description         : Serializing functions for types.  This module allows
 *                        us to treat c types as objects, that can be passed
 *                        back and forth in a buffer.  And also allows handles
 *                        allocation and deallocation of type's memory.
 * 
 * Revision History:
 *
 * $brcm_Log: $
 *
 *
 ***************************************************************************/

#ifndef XOBJECT_BASIC_H
#define XOBJECT_BASIC_H

/*****************************************************************************\
\INCLUDE FILES
\*****************************************************************************/

#include "stdio.h"
#include "string.h"
#include "stdlib.h"

#include "XRPC.h"
#include "XRemoteMsg.h"

/*****************************************************************************\
\DEFINITIONS
\*****************************************************************************/

typedef enum {
	
	XOBJECT_OK, 
	XOBJECT_ARGLEN_ERROR,
	XOBJECT_NULL_POINTER_ERROR,
	XOBJECT_MEMORY_ALLOCATION_ERROR,
	XOBJECT_ZERO_LENGTH_WARNING = 0x80
	
} XOBJECT_STATUS;

#define XOBJECT_ERROR_BITS !(XOBJECT_ZERO_LENGTH_WARNING)

#define XOBJECT_MAX_ARGLEN 2048 /* max buffer size in bytes */
#define XOBJECT_NULLTERM_ARRAY -1  /* used to denote that the passed argument is a null terminated*/


/*****************************************************************************\
\GENERAL FUNCTIONS PROTOTYPES
\*****************************************************************************/


/*===========================================================================*/
XOBJECT_STATUS XOBJECT_encode_size
(
	char *buf, /* buffer on which we write */
	long *num_args, /* number to encode */
	long *offset /* offset within buffer */
 );
/*
\Description: Encodes on the buffer the given long.  
\             Advances offset!
\Returns: XOBJECT_STATUS OK.
\*===========================================================================*/

/*===========================================================================*/
XOBJECT_STATUS XOBJECT_decode_size
(
	char *buf, /* buffer on which we write */
	long *num_args, /* number to encode */
	long *offset /* offset within buffer */
 );
/*
\Description: Reads number of deserialize elements from buffer to num_args. 
\             Advances offset!
\Returns: XOBJECT_STATUS OK.
\*===========================================================================*/

/*===========================================================================*/
XOBJECT_STATUS XOBJECT_num_deserialize_elements
(
	char *buf, /* buffer on which we write */
	long *num_args, /* number to encode */
	long *offset /* offset within buffer */
 );
/*
\Description: Reads number of deserialize elements from buffer to num_args. 
\             DOES NOT advance offset!
\Returns: XOBJECT_STATUS OK.
\*===========================================================================*/

/*===========================================================================*/
void bufWrite
(
	char    *buf, /* buffer. */
	const void *arg, /* pointer to first argument to be written on buffer */
	long arg_size, /* size of a single argument */
	long num_args, /* number of arguments to be copied */
	long *offset /*the offset on the buffer in which to begin writing */ 
);
/*
\Description: Writes the given argument onto the buffer, advances offset.
\Note: Argument on buffer is converted to net endian notation.               
\*===========================================================================*/

/*===========================================================================*/
void bufRead
(
	char    *buf, /* buffer. */
	void	*arg, /* pointer  */
	long arg_size, /* size of a single argument */
	long num_args, /* number of arguments to be copied */
	long *offset /*the offset on the buffer in which to begin reading */
);
/*
\Description: Reads the given argument from the buffer, advances offset.
\Note: Argument is converted from net endian notation.
\*===========================================================================*/	

/*===========================================================================*/
void bufPeek
(
	char    *buf, /* buffer. */
	void	*arg, /* pointer  */
	long arg_size, /* size of a single argument */
	long num_args, /* number of arguments to be copied */
	long *offset /*the offset on the buffer in which to begin reading */
); 
/*
\Description: Reads the given argument from the buffer (without advancing offset.)
\Note: Argument is converted from net endian notation.
\*==========================================================================*/


/*****************************************************************************\
\SERIALIZE FUNCTIONS FOR SHORT
\*****************************************************************************/


/*===========================================================================*/
XOBJECT_STATUS XOBJECT_serialize_short 
(
	char *buf, /* buffer. */
	const short *arg, /* pointer to first argument to be written */
	long num_args, /* number of arguments to be copied */
	long *offset /*the offset on the buffer in which to begin writing */
);
/*
\Description: Serializes shorts onto the buffer (as many as specified.)
\             Advances offset.
\Returns: XOBJECT_STATUS OK if ok, other if error.
\*===========================================================================*/

/*===========================================================================*/
XOBJECT_STATUS XOBJECT_sizeof_serialize_short
(
	const short *arg, /* shorts to be serialized */
	long num_args, /* number of shorts to be serialized */
	long *size /* result*/
);
/*
\Description: The number of bytes it will take to serialize the given
\             amount of shorts.
\Returns: XOBJECT_OK if ok, other if error.
\*===========================================================================*/

/*===========================================================================*/
XOBJECT_STATUS XOBJECT_deserialize_short
(
	char *buf, /* The buffer from which we read */
	short *arg, /*The pointer on which to write the value */
	long *offset /* The offset from which we begin to read */
);
/*
\Description: Reads shorts from the buffer onto arg (as many as specified.)
\             Advances offset.
\Returns: XOBJECT_OK if ok, other if error..
\*===========================================================================*/

/*===========================================================================*/
XOBJECT_STATUS XOBJECT_num_nullterm_elements_short
(
	const short *arg, /* short array */
	long *size /* return value */
);
/*
\Description: Returns number of elements in a null-terminated short array (including the '0')
\Returns: XOBJECT_OK if ok, other if error
\*===========================================================================*/

/*===========================================================================*/
XOBJECT_STATUS XOBJECT_to_string_short
(
	const short *arg, /* char array */
	long num_args, /* size of array or XOBJECT_NULLTERM_ARRAY */
	int depth, /* depth of this to_string call */
	char *result_string /* string into which result is written */
);
/*
\Description: Creates a string representation of arg.
\Returns: XOBJECT_OK if ok, other if error
\*===========================================================================*/

/*****************************************************************************\
\SERIALIZE FUNCTIONS FOR CHAR
\*****************************************************************************/


/*===========================================================================*/
XOBJECT_STATUS XOBJECT_serialize_char 
(
	char *buf, /* buffer. */
	const char *arg, /* pointer to first argument to be written */
	long num_args, /* number of arguments to be copied */
	long *offset /*the offset on the buffer in which to begin writing */
);
/*
\Description: Serializes shorts onto the buffer (as many as specified.)
\             Advances offset.
\Returns: XOBJECT_STATUS OK if ok, other if error.
\*===========================================================================*/

/*===========================================================================*/
XOBJECT_STATUS XOBJECT_sizeof_serialize_char
(
	const char *arg, /* shorts to be serialized */
	long num_args, /* number of shorts to be serialized */
	long *size /* result*/
);
/*
\Description: The number of bytes it will take to serialize the given
\             amount of shorts.
\Returns: XOBJECT_OK if ok, other if error.
\*===========================================================================*/

/*===========================================================================*/
XOBJECT_STATUS XOBJECT_deserialize_char
(
	char *buf, /* The buffer from which we read */
	char *arg, /*The pointer on which to write the value */
	long *offset /* The offset from which we begin to read */
);
/*
\Description: Reads shorts from the buffer onto arg (as many as specified.)
\             Advances offset.
\Returns: XOBJECT_OK if ok, other if error..
\*===========================================================================*/

/*===========================================================================*/
XOBJECT_STATUS XOBJECT_num_nullterm_elements_char
(
	const char *arg, /* char array */
	long *size /* return value */
);
/*
\Description: Returns number of elements in a null-terminated char array (including the '0')
\Returns: XOBJECT_OK if ok, other if error
\*===========================================================================*/

/*===========================================================================*/
XOBJECT_STATUS XOBJECT_to_string_char
(
	const char *arg, /* char array */
	long num_args, /* size of array or XOBJECT_NULLTERM_ARRAY  */
	int depth, /* depth of this to_string call */
	char *result_string /* string into which result is written */
);
/*
\Description: Creates a string representation of arg.
\Returns: XOBJECT_OK if ok, other if error
\*===========================================================================*/


/*****************************************************************************\
\SERIALIZE FUNCTIONS FOR LONG
\*****************************************************************************/


/*===========================================================================*/
XOBJECT_STATUS XOBJECT_serialize_long 
(
	char *buf, /* buffer. */
	const long *arg, /* pointer to first argument to be written */
	long num_args, /* number of arguments to be copied */
	long *offset /*the offset on the buffer in which to begin writing */
);
/*
\Description: Serializes longs onto the buffer (as many as specified.)
\             Advances offset.
\Returns: XOBJECT_STATUS OK if ok, other if error.
\*===========================================================================*/

/*===========================================================================*/
XOBJECT_STATUS XOBJECT_sizeof_serialize_long
(
	const long *arg, /* longs to be serialized */
	long num_args, /* number of longs to be serialized */
	long *size /* result*/
);
/*
\Description: The number of bytes it will take to serialize the given
\             amount of longs.
\Returns: XOBJECT_OK if ok, other if error.
\*===========================================================================*/

/*===========================================================================*/
XOBJECT_STATUS XOBJECT_deserialize_long
(
	char *buf, /* The buffer from which we read */
	long *arg, /*The pointer on which to write the value */
	long *offset /* The offset from which we begin to read */
);
/*
\Description: Reads longs from the buffer onto arg (as many as specified.)
\             Advances offset.
\Returns: XOBJECT_OK if ok, other if error..
\*===========================================================================*/

/*===========================================================================*/
XOBJECT_STATUS XOBJECT_num_nullterm_elements_long
(
	const long *arg, /* long array */
	long *size /* return value */
);
/*
\Description: Returns number of elements in a null-terminated long array (including the '0')
\Returns: XOBJECT_OK if ok, other if error
\*===========================================================================*/

/*===========================================================================*/
XOBJECT_STATUS XOBJECT_to_string_long
(
	const long *arg, /* long array */
	long num_args, /* size of array or XOBJECT_NULLTERM_ARRAY */
	int depth, /* depth of this to_string call */
	char *result_string /* string into which result is written */
);
/*
\Description: Creates a string representation of arg.
\Returns: XOBJECT_OK if ok, other if error
\*===========================================================================*/


/*****************************************************************************\
\SERIALIZE FUNCTIONS FOR INT
\*****************************************************************************/


/*===========================================================================*/
XOBJECT_STATUS XOBJECT_serialize_int 
(
	char *buf, /* buffer. */
	const int *arg, /* pointer to first argument to be written */
	long num_args, /* number of arguments to be copied */
	long *offset /*the offset on the buffer in which to begin writing */
);
/*
\Description: Serializes ints onto the buffer (as many as specified.)
\             Advances offset.
\Returns: XOBJECT_STATUS OK if ok, other if error.
\*===========================================================================*/

/*===========================================================================*/
XOBJECT_STATUS XOBJECT_sizeof_serialize_int
(
	const int *arg, /* ints to be serialized */
	long num_args, /* number of ints to be serialized */
	long *size /* result*/
);
/*
\Description: The number of bytes it will take to serialize the given
\             amount of ints.
\Returns: XOBJECT_OK if ok, other if error.
\*===========================================================================*/

/*===========================================================================*/
XOBJECT_STATUS XOBJECT_deserialize_int
(
	char *buf, /* The buffer from which we read */
	int *arg, /*The pointer on which to write the value */
	long *offset /* The offset from which we begin to read */
);
/*
\Description: Reads ints from the buffer onto arg (as many as specified.)
\             Advances offset.
\Returns: XOBJECT_OK if ok, other if error..
\*===========================================================================*/

/*===========================================================================*/
XOBJECT_STATUS XOBJECT_num_nullterm_elements_int
(
	const int *arg, /* int array */
	long *size /* return value */
);
/*
\Description: Returns number of elements in a null-terminated int array (including the '0')
\Returns: XOBJECT_OK if ok, other if error
\*===========================================================================*/

/*===========================================================================*/
XOBJECT_STATUS XOBJECT_to_string_int
(
	const int *arg, /* int array */
	long num_args, /* size of array or XOBJECT_NULLTERM_ARRAY */
	int depth, /* depth of this to_string call */
	char *result_string /* string into which result is written */
);
/*
\Description: Creates a string representation of arg.
\Returns: XOBJECT_OK if ok, other if error
\*===========================================================================*/

/*****************************************************************************\
\SERIALIZE FUNCTIONS FOR VOID
\
\NOTE: In the case of voids, we need to copy the POINTER ITSELF and NOT THE DATA
\      it points to.  Hence the functions receive a void** and not a void*.
\*****************************************************************************/


/*===========================================================================*/
XOBJECT_STATUS XOBJECT_serialize_void 
(
	char *buf, /* buffer. */
	void* const *arg, /* pointer to first argument to be written */
	long num_args, /* number of arguments to be copied */
	long *offset /*the offset on the buffer in which to begin writing */
);
/*
\Description: Serializes voids onto the buffer (as many as specified.)
\             Advances offset.
\Returns: XOBJECT_STATUS OK if ok, other if error.
\*===========================================================================*/

/*===========================================================================*/
XOBJECT_STATUS XOBJECT_sizeof_serialize_void
(
	void* const *arg, /* voids to be serialized */
	long num_args, /* number of voids to be serialized */
	long *size /* result*/
);
/*
\Description: The number of bytes it will take to serialize the given
\             amount of voids.
\Returns: XOBJECT_OK if ok, other if error.
\*===========================================================================*/

/*===========================================================================*/
XOBJECT_STATUS XOBJECT_deserialize_void
(
	char *buf, /* The buffer from which we read */
	void* *arg, /*The pointer on which to write the value */
	long *offset /* The offset from which we begin to read */
);
/*
\Description: Reads voids from the buffer onto arg (as many as specified.)
\             Advances offset.
\Returns: XOBJECT_OK if ok, other if error..
\*===========================================================================*/

/*===========================================================================*/
XOBJECT_STATUS XOBJECT_num_nullterm_elements_void
(
	void* const *arg, /* void array */
	long *size /* return value */
);
/*
\Description: Returns number of elements in a null-terminated void array (including the '0')
\Returns: XOBJECT_OK if ok, other if error
\*===========================================================================*/

/*===========================================================================*/
XOBJECT_STATUS XOBJECT_to_string_void
(
	void* const *arg, /* void pointer array */
	long num_args, /* size of array or XOBJECT_NULLTERM_ARRAY */
	int depth, /* depth of this to_string call */
	char *result_string /* string into which result is written */
);
/*
\Description: Creates a string representation of arg.
\Returns: XOBJECT_OK if ok, other if error
\*===========================================================================*/

/*****************************************************************************\
\SERIALIZE FUNCTIONS FOR UNSIGNED CHAR
\*****************************************************************************/


/*===========================================================================*/
XOBJECT_STATUS XOBJECT_serialize_unsignedchar 
(
	char *buf, /* buffer. */
	const unsigned char *arg, /* pointer to first argument to be written */
	long num_args, /* number of arguments to be copied */
	long *offset /*the offset on the buffer in which to begin writing */
);
/*
\Description: Serializes unsigned chars onto the buffer (as many as specified.)
\             Advances offset.
\Returns: XOBJECT_STATUS OK if ok, other if error.
\*===========================================================================*/

/*===========================================================================*/
XOBJECT_STATUS XOBJECT_sizeof_serialize_unsignedchar
(
	const unsigned char *arg, /* chars to be serialized */
	long num_args, /* number of chars to be serialized */
	long *size /* result*/
);
/*
\Description: The number of bytes it will take to serialize the given
\             amount of unsigned chars.
\Returns: XOBJECT_OK if ok, other if error.
\*===========================================================================*/

/*===========================================================================*/
XOBJECT_STATUS XOBJECT_deserialize_unsignedchar
(
	char *buf, /* The buffer from which we read */
	unsigned char *arg, /*The pointer on which to write the value */
	long *offset /* The offset from which we begin to read */
);
/*
\Description: Reads unsigned chars from the buffer onto arg (as many as specified.)
\             Advances offset.
\Returns: XOBJECT_OK if ok, other if error..
\*===========================================================================*/

/*===========================================================================*/
XOBJECT_STATUS XOBJECT_num_nullterm_elements_unsignedchar
(
	const unsigned char *arg, /* unsigned char array */
	long *size /* return value */
);
/*
\Description: Returns number of elements in a null-terminated unsigned char array (including the '0')
\Returns: XOBJECT_OK if ok, other if error
\*===========================================================================*/

/*===========================================================================*/
XOBJECT_STATUS XOBJECT_to_string_unsignedchar
(
	const unsigned char *arg, /* unsigned char array */
	long num_args, /* size of array or XOBJECT_NULLTERM_ARRAY */
	int depth, /* depth of this to_string call */
	char *result_string /* string into which result is written */
);
/*
\Description: Creates a string representation of arg.
\Returns: XOBJECT_OK if ok, other if error
\*===========================================================================*/


/*****************************************************************************\
\SERIALIZE FUNCTIONS FOR UNSIGNED SHORT
\*****************************************************************************/


/*===========================================================================*/
XOBJECT_STATUS XOBJECT_serialize_unsignedshort 
(
	char *buf, /* buffer. */
	const unsigned short *arg, /* pointer to first argument to be written */
	long num_args, /* number of arguments to be copied */
	long *offset /*the offset on the buffer in which to begin writing */
);
/*
\Description: Serializes unsigned shorts onto the buffer (as many as specified.)
\             Advances offset.
\Returns: XOBJECT_STATUS OK if ok, other if error.
\*===========================================================================*/

/*===========================================================================*/
XOBJECT_STATUS XOBJECT_sizeof_serialize_unsignedshort
(
	const unsigned short *arg, /* shorts to be serialized */
	long num_args, /* number of shorts to be serialized */
	long *size /* result*/
);
/*
\Description: The number of bytes it will take to serialize the given
\             amount of unsigned shorts.
\Returns: XOBJECT_OK if ok, other if error.
\*===========================================================================*/

/*===========================================================================*/
XOBJECT_STATUS XOBJECT_deserialize_unsignedshort
(
	char *buf, /* The buffer from which we read */
	unsigned short *arg, /*The pointer on which to write the value */
	long *offset /* The offset from which we begin to read */
);
/*
\Description: Reads unsigned shorts from the buffer onto arg (as many as specified.)
\             Advances offset.
\Returns: XOBJECT_OK if ok, other if error..
\*===========================================================================*/

/*===========================================================================*/
XOBJECT_STATUS XOBJECT_num_nullterm_elements_unsignedshort
(
	const unsigned short *arg, /* unsigned short array */
	long *size /* return value */
);
/*
\Description: Returns number of elements in a null-terminated unsigned short array (including the '0')
\Returns: XOBJECT_OK if ok, other if error
\*===========================================================================*/

/*===========================================================================*/
XOBJECT_STATUS XOBJECT_to_string_unsignedshort
(
	const unsigned short *arg, /* unsigned short array */
	long num_args, /* size of array or XOBJECT_NULLTERM_ARRAY */
	int depth, /* depth of this to_string call */
	char *result_string /* string into which result is written */
);
/*
\Description: Creates a string representation of arg.
\Returns: XOBJECT_OK if ok, other if error
\*===========================================================================*/

/*****************************************************************************\
\SERIALIZE FUNCTIONS FOR UNSIGNED LONG
\*****************************************************************************/


/*===========================================================================*/
XOBJECT_STATUS XOBJECT_serialize_unsignedlong 
(
	char *buf, /* buffer. */
	const unsigned long *arg, /* pointer to first argument to be written */
	long num_args, /* number of arguments to be copied */
	long *offset /*the offset on the buffer in which to begin writing */
);
/*
\Description: Serializes unsigned longs onto the buffer (as many as specified.)
\             Advances offset.
\Returns: XOBJECT_STATUS OK if ok, other if error.
\*===========================================================================*/

/*===========================================================================*/
XOBJECT_STATUS XOBJECT_sizeof_serialize_unsignedlong
(
	const unsigned long *arg, /* longs to be serialized */
	long num_args, /* number of longs to be serialized */
	long *size /* result*/
);
/*
\Description: The number of bytes it will take to serialize the given
\             amount of unsigned longs.
\Returns: XOBJECT_OK if ok, other if error.
\*===========================================================================*/

/*===========================================================================*/
XOBJECT_STATUS XOBJECT_deserialize_unsignedlong
(
	char *buf, /* The buffer from which we read */
	unsigned long *arg, /*The pointer on which to write the value */
	long *offset /* The offset from which we begin to read */
);
/*
\Description: Reads unsigned longs from the buffer onto arg (as many as specified.)
\             Advances offset.
\Returns: XOBJECT_OK if ok, other if error..
\*===========================================================================*/

/*===========================================================================*/
XOBJECT_STATUS XOBJECT_num_nullterm_elements_unsignedlong
(
	const unsigned long *arg, /* unsigned long array */
	long *size /* return value */
);
/*
\Description: Returns number of elements in a null-terminated unsigned long array (including the '0')
\Returns: XOBJECT_OK if ok, other if error
\*===========================================================================*/

/*===========================================================================*/
XOBJECT_STATUS XOBJECT_to_string_unsignedlong
(
	const unsigned long *arg, /* unsigned int array */
	long num_args, /* size of array or XOBJECT_NULLTERM_ARRAY */
	int depth, /* depth of this to_string call */
	char *result_string /* string into which result is written */
);
/*
\Description: Creates a string representation of arg.
\Returns: XOBJECT_OK if ok, other if error
\*===========================================================================*/

/*****************************************************************************\
\SERIALIZE FUNCTIONS FOR UNSIGNED INT
\*****************************************************************************/


/*===========================================================================*/
XOBJECT_STATUS XOBJECT_serialize_unsignedint 
(
	char *buf, /* buffer. */
	const unsigned int *arg, /* pointer to first argument to be written */
	long num_args, /* number of arguments to be copied */
	long *offset /*the offset on the buffer in which to begin writing */
);
/*
\Description: Serializes unsigned ints onto the buffer (as many as specified.)
\             Advances offset.
\Returns: XOBJECT_STATUS OK if ok, other if error.
\*===========================================================================*/

/*===========================================================================*/
XOBJECT_STATUS XOBJECT_sizeof_serialize_unsignedint
(
	const unsigned int *arg, /* ints to be serialized */
	long num_args, /* number of ints to be serialized */
	long *size /* result*/
);
/*
\Description: The number of bytes it will take to serialize the given
\             amount of unsigned ints.
\Returns: XOBJECT_OK if ok, other if error.
\*===========================================================================*/

/*===========================================================================*/
XOBJECT_STATUS XOBJECT_deserialize_unsignedint
(
	char *buf, /* The buffer from which we read */
	unsigned int *arg, /*The pointer on which to write the value */
	long *offset /* The offset from which we begin to read */
);
/*
\Description: Reads unsigned ints from the buffer onto arg (as many as specified.)
\             Advances offset.
\Returns: XOBJECT_OK if ok, other if error..
\*===========================================================================*/

/*===========================================================================*/
XOBJECT_STATUS XOBJECT_num_nullterm_elements_unsignedint
(
	const unsigned int *arg, /* unsigned int array */
	long *size /* return value */
);
/*
\Description: Returns number of elements in a null-terminated unsigned int array (including the '0')
\Returns: XOBJECT_OK if ok, other if error
\*===========================================================================*/

/*===========================================================================*/
XOBJECT_STATUS XOBJECT_to_string_unsignedint
(
	const unsigned int *arg, /* unsigned int array */
	long num_args, /* size of array or XOBJECT_NULLTERM_ARRAY */
	int depth, /* depth of this to_string call */
	char *result_string /* string into which result is written */
);
/*
\Description: Creates a string representation of arg.
\Returns: XOBJECT_OK if ok, other if error
\*===========================================================================*/

#endif /* XOBJECT_BASIC_H */

/*****************************************************************************\
\END OF FILE
\*****************************************************************************/

