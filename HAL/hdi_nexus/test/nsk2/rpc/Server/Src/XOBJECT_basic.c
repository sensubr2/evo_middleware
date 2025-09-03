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
 *  Copyright (c) 2004  : NDS Ltd.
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
 *  Author              : Dov H.
 *  Originated          :
 *
 *  Description         : Implementation of XOBJECT_basic.h
 *
 * 
 * Revision History:
 *
 * $brcm_Log: $
 *
 *
 ***************************************************************************/
/*****************************************************************************\
\INCLUDE FILES
\*****************************************************************************/

#include "XOBJECT_basic.h"

/*****************************************************************************\
\FUNCTIONS BODIES
\*****************************************************************************/


/*===========================================================================*/
void bufWrite(char *buf, const void *arg, long arg_size, 
						 long num_args, long *offset)
{
	/* copy the data onto the buffer */
	memcpy(buf+(*offset),arg,arg_size * num_args);

	/* convert to proper endian notation */
	XRPC_BYTES_TO_NET_ENDIAN(buf+(*offset), arg_size, num_args);
	(*offset) += (arg_size * num_args); /* advance offset */ 
	
	return;
}


/*===========================================================================*/
void bufRead(char *buf, void *arg, long arg_size, 
			 long num_args, long *offset)
{
	/* read the data from the buffer */
	memcpy(arg,buf+(*offset),arg_size * num_args);

	/* convert to proper endian notation */
	XRPC_BYTES_FROM_NET_ENDIAN(arg, arg_size, num_args);
	(*offset) += (arg_size * num_args); /* advance offset */
	
	return;
}
	

/*===========================================================================*/
void bufPeek(char *buf, void *arg, long arg_size, 
						 long num_args, long *offset)
{
	/* read the data from the buffer */
	memcpy(arg,buf+(*offset),arg_size * num_args);

	/* convert to proper endian notation */
	XRPC_BYTES_FROM_NET_ENDIAN(arg, arg_size, num_args); 
	
	return;
}


/*===========================================================================*/
XOBJECT_STATUS XOBJECT_encode_size
(char *buf, long *num_args, long *offset) 
{
	bufWrite(buf,num_args,sizeof(long),1,offset);
	return XOBJECT_OK;
}


/*===========================================================================*/
XOBJECT_STATUS XOBJECT_decode_size
(char *buf, long *num_args, long *offset)
{
	bufRead(buf,num_args,sizeof(long),1,offset);
	return XOBJECT_OK;
}


/*===========================================================================*/
XOBJECT_STATUS XOBJECT_num_deserialize_elements
(char *buf, long *num_args, long *offset)
{	
	bufPeek(buf,num_args,sizeof(long),1,offset);
	return XOBJECT_OK;
}



/*****************************************************************************\
\SERIALIZE FUNCTIONS FOR SHORT
\*****************************************************************************/


/*===========================================================================*/
XOBJECT_STATUS XOBJECT_serialize_short(char *buf, const short *arg, long num_args,
								 long *offset)
{
	/* case of a null pointer or no items*/
	if((!arg) || (num_args==0)){
		num_args = 0;
		XOBJECT_encode_size(buf,&num_args,offset);
		return XOBJECT_OK;
	}
	
	/* deal with null terminated array */
	if (num_args==XOBJECT_NULLTERM_ARRAY) {
		XOBJECT_num_nullterm_elements_short(arg,&num_args);
	}

	/* first copy onto the buffer the number of arguments that will be copied */
	XOBJECT_encode_size(buf,&num_args,offset);

	/* copy arguments onto buffer */
	bufWrite(buf,arg,sizeof(short),num_args,offset);
	return XOBJECT_OK;
}


/*===========================================================================*/
XOBJECT_STATUS XOBJECT_sizeof_serialize_short
(const short *arg, long num_args, long *size)
{
	if(arg) {
		
		/* deal with null terminated array */
		if (num_args==XOBJECT_NULLTERM_ARRAY) {
			XOBJECT_num_nullterm_elements_short(arg,&num_args);
		}

		/* return size of short array + one long to encode size */
		(*size) = ((sizeof(short) * num_args) + sizeof(long));
	}
	else { /*case of null argument - encoding size is 1 - just write 0 on buffer*/
		(*size) = sizeof(long);
	}
	return XOBJECT_OK;
}


/*===========================================================================*/
XOBJECT_STATUS XOBJECT_deserialize_short(char *buf, short *arg, 
									  long *offset)
{	
	long num_args;
	/* read the number of arguments (which we want to read) from buffer */
	XOBJECT_decode_size(buf,&num_args,offset);
	
	if(num_args==0){ /* case of no arguments, return*/
		return XOBJECT_OK;
	}

	if(!arg) { /* case of null pointer, cannot continue this is an error*/ 
		return XOBJECT_NULL_POINTER_ERROR;
	}

	/* copy arguments from buffer */
	bufRead(buf,arg,sizeof(short),num_args,offset);
	return XOBJECT_OK;	

}


/*===========================================================================*/
XOBJECT_STATUS XOBJECT_num_nullterm_elements_short
(const short *arg, long *size)
{
	XOBJECT_STATUS status = XOBJECT_OK;
	short *my_arg  = (short*) arg;

	/*case of null pointer - returns zero*/
	if(!arg) {
		(*size) = 0;
		return status;
	}

	(*size) = 1;

	while (*my_arg) {
		if ((*size) >= XOBJECT_MAX_ARGLEN) {
			status = XOBJECT_ARGLEN_ERROR;
			break;
		}
		(*size)++;
		my_arg++;
	}

	return(status);
}


/*===========================================================================*/
XOBJECT_STATUS XOBJECT_to_string_short
(const short *arg, long num_args, int depth, char *result_string)
{
	long i=0;
	char comma[2] = {0,0};
	
	if(!arg) {
		sprintf(result_string, "null");
		return XOBJECT_OK;
	}

	if (num_args==XOBJECT_NULLTERM_ARRAY) {
		XOBJECT_num_nullterm_elements_short(arg,&num_args);
	}
	
	for(i=0;i<num_args;i++) {
		
		sprintf(result_string,"%s%i",comma,arg[i]);
		while(*result_string) {result_string++;};
		comma[0] = ',';
	}

       /* This does nothing.  Its in here to remove warning since depth is unused.
            The input parameter is not removed because this is third party code
            and may need to be integrated with customers code in the future. */
       i = depth;

	return XOBJECT_OK;
}


/*****************************************************************************\
\SERIALIZE FUNCTIONS FOR CHAR
\*****************************************************************************/


/*===========================================================================*/
XOBJECT_STATUS XOBJECT_serialize_char(char *buf, const char *arg, long num_args,
								 long *offset)
{
	
	/* case of a null pointer or no items*/
	if((!arg) || (num_args==0)){
		num_args = 0;
		XOBJECT_encode_size(buf,&num_args,offset);
		return XOBJECT_OK;
	}

	/* deal with null terminated array */
	if (num_args==XOBJECT_NULLTERM_ARRAY) {
		XOBJECT_num_nullterm_elements_char(arg,&num_args);
	}

	/* first copy onto the buffer the number of arguments that will be copied */
	XOBJECT_encode_size(buf,&num_args,offset);

	/* copy arguments onto buffer */
	bufWrite(buf,arg,sizeof(char),num_args,offset);
	return XOBJECT_OK;
}


/*===========================================================================*/
XOBJECT_STATUS XOBJECT_sizeof_serialize_char
(const char *arg, long num_args, long *size)
{
	if(arg) {
		
		/* deal with null terminated array */
		if (num_args==XOBJECT_NULLTERM_ARRAY) {
			XOBJECT_num_nullterm_elements_char(arg,&num_args);
		}

		/* return size of short array + one long to encode size */
		(*size) = ((sizeof(char) * num_args) + sizeof(long));
	}
	else { /*case of null argument - encoding size is 1 - just write 0 on buffer*/
		(*size) = sizeof(long);
	}
	return XOBJECT_OK;
}


/*===========================================================================*/
XOBJECT_STATUS XOBJECT_deserialize_char(char *buf, char *arg, 
									  long *offset)
{	
	long num_args;
	/* read the number of arguments (which we want to read) from buffer */
	XOBJECT_decode_size(buf,&num_args,offset);
	
	if(num_args==0){ /* case of no arguments, return*/
		return XOBJECT_OK;
	}

	if(!arg) { /* case of null pointer, cannot continue this is an error*/ 
		return XOBJECT_NULL_POINTER_ERROR;
	}

	/* copy arguments from buffer */
	bufRead(buf,arg,sizeof(char),num_args,offset);
	return XOBJECT_OK;	

}


/*===========================================================================*/
XOBJECT_STATUS XOBJECT_num_nullterm_elements_char
(const char *arg, long *size)
{
	XOBJECT_STATUS status = XOBJECT_OK;
	char *my_arg  = (char*) arg;

	/*case of null pointer - returns zero*/
	if(!arg) {
		(*size) = 0;
		return status;
	}

	(*size) = 1;

	while (*my_arg) {
		if ((*size) >= XOBJECT_MAX_ARGLEN) {
			status = XOBJECT_ARGLEN_ERROR;
			break;
		}
		(*size)++;
		my_arg++;
	}

	return(status);
}


/*===========================================================================*/
XOBJECT_STATUS XOBJECT_to_string_char
(const char *arg, long num_args, int depth, char *result_string)
{
	long i=0;
	
	if(!arg) {
		sprintf(result_string, "null");
		return XOBJECT_OK;
	}

	if (num_args==XOBJECT_NULLTERM_ARRAY) {
		strcpy(result_string,arg);
		return XOBJECT_OK;
	}

	for(i=0;i<num_args;i++) {
		result_string[i] = arg[i];
	}
	result_string[i] = '\0';

       /* This does nothing.  Its in here to remove warning since depth is unused.
            The input parameter is not removed because this is third party code
            and may need to be integrated with customers code in the future. */
       i = depth;

	return XOBJECT_OK;
}


/*****************************************************************************\
\SERIALIZE FUNCTIONS FOR LONG
\*****************************************************************************/


/*===========================================================================*/
XOBJECT_STATUS XOBJECT_serialize_long(char *buf, const long *arg, long num_args,
								 long *offset)
{
	
	/* case of a null pointer or no items*/
	if((!arg) || (num_args==0)){
		num_args = 0;
		XOBJECT_encode_size(buf,&num_args,offset);
		return XOBJECT_OK;
	}
	
	/* deal with null terminated array */
	if (num_args==XOBJECT_NULLTERM_ARRAY) {
		XOBJECT_num_nullterm_elements_long(arg,&num_args);
	}

	/* first copy onto the buffer the number of arguments that will be copied */
	XOBJECT_encode_size(buf,&num_args,offset);

	/* copy arguments onto buffer */
	bufWrite(buf,arg,sizeof(long),num_args,offset);
	return XOBJECT_OK;
}


/*===========================================================================*/
XOBJECT_STATUS XOBJECT_sizeof_serialize_long
(const long *arg, long num_args, long *size)
{
	if(arg) {
		
		/* deal with null terminated array */
		if (num_args==XOBJECT_NULLTERM_ARRAY) {
			XOBJECT_num_nullterm_elements_long(arg,&num_args);
		}

		/* return size of short array + one long to encode size */
		(*size) = ((sizeof(long) * num_args) + sizeof(long));
	}
	else { /*case of null argument - encoding size is 1 - just write 0 on buffer*/
		(*size) = sizeof(long);
	}
	return XOBJECT_OK;
}


/*===========================================================================*/
XOBJECT_STATUS XOBJECT_deserialize_long(char *buf, long *arg, 
									  long *offset)
{	
	long num_args;
	/* read the number of arguments (which we want to read) from buffer */
	XOBJECT_decode_size(buf,&num_args,offset);
	
	if(num_args==0){ /* case of no arguments, return*/
		return XOBJECT_OK;
	}

	if(!arg) { /* case of null pointer, cannot continue this is an error*/ 
		return XOBJECT_NULL_POINTER_ERROR;
	}

	/* copy arguments from buffer */
	bufRead(buf,arg,sizeof(long),num_args,offset);
	return XOBJECT_OK;

}


/*===========================================================================*/
XOBJECT_STATUS XOBJECT_num_nullterm_elements_long
(const long *arg, long *size)
{
	XOBJECT_STATUS status = XOBJECT_OK;
	long *my_arg  = (long*) arg;

	/*case of null pointer - returns zero*/
	if(!arg) {
		(*size) = 0;
		return status;
	}

	(*size) = 1;

	while (*my_arg) {
		if ((*size) >= XOBJECT_MAX_ARGLEN) {
			status = XOBJECT_ARGLEN_ERROR;
			break;
		}
		(*size)++;
		my_arg++;
	}

	return(status);
}


/*===========================================================================*/
XOBJECT_STATUS XOBJECT_to_string_long
(const long *arg, long num_args, int depth, char *result_string)
{
	long i=0;
	char comma[2] = {0,0};
	
	if(!arg) {
		sprintf(result_string, "null");
		return XOBJECT_OK;
	}

	if (num_args==XOBJECT_NULLTERM_ARRAY) {
		XOBJECT_num_nullterm_elements_long(arg,&num_args);
	}
	
	for(i=0;i<num_args;i++) {
		
		sprintf(result_string,"%s%ld",comma,arg[i]);
		while(*result_string) {result_string++;};
		comma[0] = ',';
	}

       /* This does nothing.  Its in here to remove warning since depth is unused.
            The input parameter is not removed because this is third party code
            and may need to be integrated with customers code in the future. */
       i = depth;

	return XOBJECT_OK;
}


/*****************************************************************************\
\SERIALIZE FUNCTIONS FOR INT
\remark: ints are converted to longs before serializing to ensure they do
\not get corrupted by machines with different representations of int.
\*****************************************************************************/


/*===========================================================================*/
XOBJECT_STATUS XOBJECT_serialize_int(char *buf, const int *arg, long num_args,
	long *offset)
	
{	
	long l_arg[XOBJECT_MAX_ARGLEN];  /* an array of longs to which we shall copy our ints */
	long i;
	XOBJECT_STATUS status = XOBJECT_OK;

	/* case of a null pointer or no items*/
	if((!arg) || (num_args==0)){
		num_args = 0;
		XOBJECT_encode_size(buf,&num_args,offset);
		return XOBJECT_OK;
	}
	
	/* deal with null terminated array */
	if (num_args==XOBJECT_NULLTERM_ARRAY) {
		XOBJECT_num_nullterm_elements_int(arg,&num_args);
	}

	/* cast the ints to longs */
	for(i=0; i<num_args; i++) {
		l_arg[i] = (long)(arg[i]);
	}

	/*serialize the longs*/
	status = XOBJECT_serialize_long(buf, l_arg, num_args, offset);

	return status;
}


/*===========================================================================*/
XOBJECT_STATUS XOBJECT_sizeof_serialize_int
(const int *arg, long num_args, long *size)
{
	
	/* same as long since ints are cast to long*/
	if(arg) {
		
		/* deal with null terminated array */
		if (num_args==XOBJECT_NULLTERM_ARRAY) {
			XOBJECT_num_nullterm_elements_int(arg,&num_args);
		}

		/* return size of short array + one long to encode size */
		(*size) = ((sizeof(long) * num_args) + sizeof(long));
	}
	else { /*case of null argument - encoding size is 1 - just write 0 on buffer*/
		(*size) = sizeof(long);
	}
	return XOBJECT_OK;
}


/*===========================================================================*/
XOBJECT_STATUS XOBJECT_deserialize_int(char *buf, int *arg, long *offset)
{	
	long num_args;
	long l_arg[XOBJECT_MAX_ARGLEN]; /* an array of longs on which to copy the data */
	long i;
	XOBJECT_STATUS status = XOBJECT_OK;

	/* read the number of arguments (which we want to read) from buffer */
	XOBJECT_num_deserialize_elements(buf,&num_args,offset);
	
	if(num_args==0){ /* case of no arguments, return*/
		return XOBJECT_OK;
	}

	if(!arg) { /* case of null pointer, cannot continue this is an error*/ 
		return XOBJECT_NULL_POINTER_ERROR;
	}

	/* copy arguments from buffer */
	status = XOBJECT_deserialize_long(buf,l_arg,offset);
	
	/* convert the longs to ints */
	for (i=0; i<num_args; i++) {
		arg[i] = (int)(l_arg[i]);
	}
	
	return status;	
}

/*===========================================================================*/
XOBJECT_STATUS XOBJECT_num_nullterm_elements_int
(const int *arg, long *size)
{
	XOBJECT_STATUS status = XOBJECT_OK;
	int *my_arg  = (int*) arg;
	
	/*case of null pointer - returns zero*/
	if(!arg) {
		(*size) = 0;
		return status;
	}

	(*size) = 1;

	while (*my_arg) {
		if ((*size) >= XOBJECT_MAX_ARGLEN) {
			status = XOBJECT_ARGLEN_ERROR;
			break;
		}
		(*size)++;
		my_arg++;
	}

	return(status);
}


/*===========================================================================*/
XOBJECT_STATUS XOBJECT_to_string_int
(const int *arg, long num_args, int depth, char *result_string)
{
	long i=0;
	char comma[2] = {0,0};
	
	if(!arg) {
		sprintf(result_string, "null");
		return XOBJECT_OK;
	}

	if (num_args==XOBJECT_NULLTERM_ARRAY) {
		XOBJECT_num_nullterm_elements_int(arg,&num_args);
	}
	
	for(i=0;i<num_args;i++) {
		
		sprintf(result_string,"%s%i",comma,arg[i]);
		while(*result_string) {result_string++;};
		comma[0] = ',';
	}

       /* This does nothing.  Its in here to remove warning since depth is unused.
            The input parameter is not removed because this is third party code
            and may need to be integrated with customers code in the future. */
       i = depth;

	return XOBJECT_OK;
}


/*****************************************************************************\
\SERIALIZE FUNCTIONS FOR UNSIGNED SHORT
\*****************************************************************************/


/*===========================================================================*/
XOBJECT_STATUS XOBJECT_serialize_unsignedshort(char *buf, const unsigned short *arg, long num_args,
								 long *offset)
{
	
	/* case of a null pointer or no items*/
	if((!arg) || (num_args==0)){
		num_args = 0;
		XOBJECT_encode_size(buf,&num_args,offset);
		return XOBJECT_OK;
	}

	/* null terminated array */
	if (num_args==XOBJECT_NULLTERM_ARRAY) {
		XOBJECT_num_nullterm_elements_unsignedshort(arg,&num_args);
	}

	/* first copy onto the buffer the number of arguments that will be copied */
	XOBJECT_encode_size(buf,&num_args,offset);

	/* copy arguments onto buffer */
	bufWrite(buf,arg,sizeof(unsigned short),num_args,offset);
	return XOBJECT_OK;
}


/*===========================================================================*/
XOBJECT_STATUS XOBJECT_sizeof_serialize_unsignedshort
(const unsigned short *arg, long num_args, long *size)
{
	if(arg) {
		
		/* null terminated array */
		if (num_args==XOBJECT_NULLTERM_ARRAY) {
			XOBJECT_num_nullterm_elements_unsignedshort(arg,&num_args);
		}

		/* return size of short array + one long to encode size */
		(*size) = ((sizeof(unsigned short) * num_args) + sizeof(long));
	}
	else { /*case of null argument - encoding size is 1 - just write 0 on buffer*/
		(*size) = sizeof(long);
	}
	return XOBJECT_OK;
}


/*===========================================================================*/
XOBJECT_STATUS XOBJECT_deserialize_unsignedshort(char *buf, unsigned short *arg, 
									  long *offset)
{	
	long num_args;
	/* read the number of arguments (which we want to read) from buffer */
	XOBJECT_decode_size(buf,&num_args,offset);
	
	if(num_args==0){ /* case of no arguments, return*/
		return XOBJECT_OK;
	}

	if(!arg) { /* case of null pointer, cannot continue this is an error*/ 
		return XOBJECT_NULL_POINTER_ERROR;
	}

	/* copy arguments from buffer */
	bufRead(buf,arg,sizeof(unsigned short),num_args,offset);
	return XOBJECT_OK;	

}


/*===========================================================================*/
XOBJECT_STATUS XOBJECT_num_nullterm_elements_unsignedshort
(const unsigned short *arg, long *size)
{
	XOBJECT_STATUS status = XOBJECT_OK;
	unsigned short *my_arg  = (unsigned short*) arg;

	/*case of null pointer - returns zero*/
	if(!arg) {
		(*size) = 0;
		return status;
	}
	
	(*size) = 1;

	while (*my_arg) {
		if ((*size) >= XOBJECT_MAX_ARGLEN) {
			status = XOBJECT_ARGLEN_ERROR;
			break;
		}
		(*size)++;
		my_arg++;
	}

	return(status);
}


/*===========================================================================*/
XOBJECT_STATUS XOBJECT_to_string_unsignedshort
(const unsigned short *arg, long num_args, int depth, char *result_string)
{
	long i=0;
	char comma[2] = {0,0};
	
	if(!arg) {
		sprintf(result_string, "null");
		return XOBJECT_OK;
	}

	if (num_args==XOBJECT_NULLTERM_ARRAY) {
		XOBJECT_num_nullterm_elements_unsignedshort(arg,&num_args);
	}
	
	for(i=0;i<num_args;i++) {
		
		sprintf(result_string,"%s%u",comma,arg[i]);
		while(*result_string) {result_string++;};
		comma[0] = ',';
	}

       /* This does nothing.  Its in here to remove warning since depth is unused.
            The input parameter is not removed because this is third party code
            and may need to be integrated with customers code in the future. */
       i = depth;

	return XOBJECT_OK;
}


/*****************************************************************************\
\SERIALIZE FUNCTIONS FOR UNSIGNED CHAR
\*****************************************************************************/


/*===========================================================================*/
XOBJECT_STATUS XOBJECT_serialize_unsignedchar(char *buf, const unsigned char *arg, long num_args,
								 long *offset)
{
	
	/* case of a null pointer or no items*/
	if((!arg) || (num_args==0)){
		num_args = 0;
		XOBJECT_encode_size(buf,&num_args,offset);
		return XOBJECT_OK;
	}
	
	if (num_args==XOBJECT_NULLTERM_ARRAY) {
		XOBJECT_num_nullterm_elements_unsignedchar(arg,&num_args);
	}

	/* first copy onto the buffer the number of arguments that will be copied */
	XOBJECT_encode_size(buf,&num_args,offset);

	/* copy arguments onto buffer */
	bufWrite(buf,arg,sizeof(unsigned char),num_args,offset);
	return XOBJECT_OK;
}


/*===========================================================================*/
XOBJECT_STATUS XOBJECT_sizeof_serialize_unsignedchar
(const unsigned char *arg, long num_args, long *size)
{
	if(arg) {
		
		if (num_args==XOBJECT_NULLTERM_ARRAY) {
			XOBJECT_num_nullterm_elements_unsignedchar(arg,&num_args);
		}

		/* return size of short array + one long to encode size */
		(*size) = ((sizeof(unsigned char) * num_args) + sizeof(long));
	}
	else { /*case of null argument - encoding size is 1 - just write 0 on buffer*/
		(*size) = sizeof(long);
	}
	return XOBJECT_OK;
}


/*===========================================================================*/
XOBJECT_STATUS XOBJECT_deserialize_unsignedchar(char *buf, unsigned char *arg, 
									  long *offset)
{	
	long num_args;
	/* read the number of arguments (which we want to read) from buffer */
	XOBJECT_decode_size(buf,&num_args,offset);
	
	if(num_args==0){ /* case of no arguments, return*/
		return XOBJECT_OK;
	}

	if(!arg) { /* case of null pointer, cannot continue this is an error*/ 
		return XOBJECT_NULL_POINTER_ERROR;
	}

	/* copy arguments from buffer */
	bufRead(buf,arg,sizeof(unsigned char),num_args,offset);
	return XOBJECT_OK;	

}


/*===========================================================================*/
XOBJECT_STATUS XOBJECT_num_nullterm_elements_unsignedchar
(const unsigned char *arg, long *size)
{
	XOBJECT_STATUS status = XOBJECT_OK;
	unsigned char *my_arg  = (unsigned char*) arg;

	/*case of null pointer - returns zero*/
	if(!arg) {
		(*size) = 0;
		return status;
	}

	(*size) = 1;
	
	while (*my_arg) {
		if ((*size) >= XOBJECT_MAX_ARGLEN) {
			status = XOBJECT_ARGLEN_ERROR;
			break;
		}
		(*size)++;
		my_arg++;
	}

	return(status);
}


/*===========================================================================*/
XOBJECT_STATUS XOBJECT_to_string_unsignedchar
(const unsigned char *arg, long num_args, int depth, char *result_string)
{
	long i=0;
	
	if(!arg) {
		sprintf(result_string, "null");
		return XOBJECT_OK;
	}

	if (num_args==XOBJECT_NULLTERM_ARRAY) {
		XOBJECT_num_nullterm_elements_unsignedchar(arg,&num_args);
	}
	
	for(i=0;i<num_args;i++) {
		sprintf(result_string,"%02X",arg[i]);
		while(*result_string) {result_string++;};
	}

       /* This does nothing.  Its in here to remove warning since depth is unused.
            The input parameter is not removed because this is third party code
            and may need to be integrated with customers code in the future. */
       i = depth;

	return XOBJECT_OK;
}

/*****************************************************************************\
\SERIALIZE FUNCTIONS FOR UNSIGNED LONG
\*****************************************************************************/


/*===========================================================================*/
XOBJECT_STATUS XOBJECT_serialize_unsignedlong(char *buf,const unsigned long *arg, long num_args,
								 long *offset)
{
	
	/* case of a null pointer or no items*/
	if((!arg) || (num_args==0)){
		num_args = 0;
		XOBJECT_encode_size(buf,&num_args,offset);
		return XOBJECT_OK;
	}

	if (num_args==XOBJECT_NULLTERM_ARRAY) {
		XOBJECT_num_nullterm_elements_unsignedlong(arg,&num_args);
	}

	/* first copy onto the buffer the number of arguments that will be copied */
	XOBJECT_encode_size(buf,&num_args,offset);

	/* copy arguments onto buffer */
	bufWrite(buf,arg,sizeof(unsigned long),num_args,offset);
	return XOBJECT_OK;
}


/*===========================================================================*/
XOBJECT_STATUS XOBJECT_sizeof_serialize_unsignedlong
(const unsigned long *arg, long num_args, long *size)
{
	if(arg) {
		
		if (num_args==XOBJECT_NULLTERM_ARRAY) {
			XOBJECT_num_nullterm_elements_unsignedlong(arg,&num_args);
		}

		/* return size of short array + one long to encode size */
		(*size) = ((sizeof(unsigned long) * num_args) + sizeof(long));
	}
	else { /*case of null argument - encoding size is 1 - just write 0 on buffer*/
		(*size) = sizeof(long);
	}
	return XOBJECT_OK;
}


/*===========================================================================*/
XOBJECT_STATUS XOBJECT_deserialize_unsignedlong(char *buf,unsigned long *arg, 
									  long *offset)
{	
	long num_args;
	/* read the number of arguments (which we want to read) from buffer */
	XOBJECT_decode_size(buf,&num_args,offset);
	
	if(num_args==0){ /* case of no arguments, return*/
		return XOBJECT_OK;
	}

	if(!arg) { /* case of null pointer, cannot continue this is an error*/ 
		return XOBJECT_NULL_POINTER_ERROR;
	}

	/* copy arguments from buffer */
	bufRead(buf,arg,sizeof(unsigned long),num_args,offset);
	return XOBJECT_OK;	

}


/*===========================================================================*/
XOBJECT_STATUS XOBJECT_num_nullterm_elements_unsignedlong(const unsigned long *arg, long *size)
{
	XOBJECT_STATUS status = XOBJECT_OK;
	unsigned long *my_arg  = (unsigned long*) arg;
	
	/*case of null pointer - returns zero*/
	if(!arg) {
		(*size) = 0;
		return status;
	}

	(*size) = 1;

	while (*my_arg) {
		if ((*size) >= XOBJECT_MAX_ARGLEN) {
			status = XOBJECT_ARGLEN_ERROR;
			break;
		}
		(*size)++;
		my_arg++;
	}

	return(status);
}


/*===========================================================================*/
XOBJECT_STATUS XOBJECT_to_string_unsignedlong
(const unsigned long *arg, long num_args, int depth, char *result_string)
{
	long i=0;
	char comma[2] = {0,0};
	
	if(!arg) {
		sprintf(result_string, "null");
		return XOBJECT_OK;
	}

	if (num_args==XOBJECT_NULLTERM_ARRAY) {
		XOBJECT_num_nullterm_elements_unsignedlong(arg,&num_args);
	}
	
	for(i=0;i<num_args;i++) {
		sprintf(result_string,"%s%ld",comma,arg[i]);
		while(*result_string) {result_string++;};
		comma[0] = ',';
	}

       /* This does nothing.  Its in here to remove warning since depth is unused.
            The input parameter is not removed because this is third party code
            and may need to be integrated with customers code in the future. */
       i = depth;

	return XOBJECT_OK;
}


/*****************************************************************************\
\SERIALIZE FUNCTIONS FOR UNSIGNED INT
\remark: unsigned ints are converted to unsigned longs before serializing to ensure they do
\not get corrupted by machines with different representations of unsigned int.
\*****************************************************************************/


/*===========================================================================*/
XOBJECT_STATUS XOBJECT_serialize_unsignedint(char *buf,const unsigned int *arg, long num_args,
	long *offset)
	
{	
	unsigned long l_arg[XOBJECT_MAX_ARGLEN]; /* an array of longs to which we shall copy our ints */
	long i;

	/* case of a null pointer or no items*/
	if((!arg) || (num_args==0)){
		num_args = 0;
		XOBJECT_encode_size(buf,&num_args,offset);
		return XOBJECT_OK;
	}
	
	if (num_args==XOBJECT_NULLTERM_ARRAY) {
		XOBJECT_num_nullterm_elements_unsignedint(arg,&num_args);
	}

	/* cast the ints to longs */
	for(i=0; i<num_args; i++) {
		l_arg[i] = (unsigned long)(arg[i]);
	}

	/*serialize the longs*/
	return XOBJECT_serialize_unsignedlong(buf, l_arg, num_args, offset);	
}


/*===========================================================================*/
XOBJECT_STATUS XOBJECT_sizeof_serialize_unsignedint
(const unsigned int *arg, long num_args, long *size)
{	
	/*same as unsigned long since ints are converted*/
	if(arg) {
		
		if (num_args==XOBJECT_NULLTERM_ARRAY) {
			XOBJECT_num_nullterm_elements_unsignedint(arg,&num_args);
		}

		/* return size of array + one unsigned long to encode size */
		(*size) = ((sizeof(unsigned long) * num_args) + sizeof(long));
	}
	else { /*case of null argument - encoding size is 1 - just write 0 on buffer*/
		(*size) = sizeof(long);
	}
	return XOBJECT_OK;
}


/*===========================================================================*/
XOBJECT_STATUS XOBJECT_deserialize_unsignedint(char *buf,unsigned int *arg, long *offset)
{	
	long num_args;
	unsigned long l_arg[XOBJECT_MAX_ARGLEN];  /* an array of longs on which to copy the data */
	long i;

	/* read the number of arguments (which we want to read) from buffer */
	XOBJECT_num_deserialize_elements(buf,&num_args,offset);
	
	if(num_args==0){ /* case of no arguments, return*/
		return XOBJECT_OK;
	}

	if(!arg) { /* case of null pointer, cannot continue this is an error*/ 
		return XOBJECT_NULL_POINTER_ERROR;
	}

	/* copy arguments from buffer */
	XOBJECT_deserialize_unsignedlong(buf,l_arg,offset);
	
	/* convert the longs to ints */
	for (i=0; i<num_args; i++) {
		arg[i] = (unsigned int)(l_arg[i]);
	}

	return XOBJECT_OK;	
}

/*===========================================================================*/
XOBJECT_STATUS XOBJECT_num_nullterm_elements_unsignedint
(const unsigned int *arg, long *size)
{
	XOBJECT_STATUS status = XOBJECT_OK;
	unsigned int *my_arg  = (unsigned int*) arg;
	
	/*case of null pointer - returns zero*/
	if(!arg) {
		(*size) = 0;
		return status;
	}

	(*size) = 1;

	while (*my_arg) {
		if ((*size) >= XOBJECT_MAX_ARGLEN) {
			status = XOBJECT_ARGLEN_ERROR;
			break;
		}
		(*size)++;
		my_arg++;
	}

	return(status);
}


/*===========================================================================*/
XOBJECT_STATUS XOBJECT_to_string_unsignedint
(const unsigned int *arg, long num_args, int depth, char *result_string)
{
	long i=0;
	char comma[2] = {0,0};
	
	if(!arg) {
		sprintf(result_string, "null");
		return XOBJECT_OK;
	}

	if (num_args==XOBJECT_NULLTERM_ARRAY) {
		XOBJECT_num_nullterm_elements_unsignedint(arg,&num_args);
	}
	
	for(i=0;i<num_args;i++) {
		
		sprintf(result_string,"%s%u",comma,arg[i]);
		while(*result_string) {result_string++;};
		comma[0] = ',';
	}

       /* This does nothing.  Its in here to remove warning since depth is unused.
            The input parameter is not removed because this is third party code
            and may need to be integrated with customers code in the future. */
       i = depth;

	return XOBJECT_OK;
}


/*****************************************************************************\
\SERIALIZE FUNCTIONS FOR VOID POINTER
\*****************************************************************************/


/*===========================================================================*/
XOBJECT_STATUS XOBJECT_serialize_void(char *buf, void* const *arg, long num_args,
								 long *offset)
{
	/* case of a null pointer or no items*/
	if((!arg) || (num_args==0)){
		num_args = 0;
		XOBJECT_encode_size(buf,&num_args,offset);
		return XOBJECT_OK;
	}

	if (num_args==XOBJECT_NULLTERM_ARRAY) {
		XOBJECT_num_nullterm_elements_void(arg,&num_args);
	}

	/* first copy onto the buffer the number of arguments that will be copied */
	XOBJECT_encode_size(buf,&num_args,offset);

	/* copy arguments onto buffer */
	bufWrite(buf,arg,sizeof(void*),num_args,offset);
	return XOBJECT_OK;
}


/*===========================================================================*/
XOBJECT_STATUS XOBJECT_sizeof_serialize_void
(void* const *arg, long num_args, long *size)
{
	if(arg) {
		
		if (num_args==XOBJECT_NULLTERM_ARRAY) {
			XOBJECT_num_nullterm_elements_void(arg,&num_args);
		}

		/* return size of void array + one long to encode size */
		(*size) = ((sizeof(void*) * num_args) + sizeof(long));
	}
	else { /*case of null argument - encoding size is 1 - just write 0 on buffer*/
		(*size) = sizeof(long);
	}
	return XOBJECT_OK;
}


/*===========================================================================*/
XOBJECT_STATUS XOBJECT_deserialize_void(char *buf, void* *arg, long *offset)
{	
	long num_args;
	/* read the number of arguments (which we want to read) from buffer */
	XOBJECT_decode_size(buf,&num_args,offset);
	
	if(num_args==0){ /* case of no arguments, return*/
		return XOBJECT_OK;
	}

	if(!arg) { /* case of null pointer, cannot continue this is an error*/ 
		return XOBJECT_NULL_POINTER_ERROR;
	}

	/* copy arguments from buffer */
	bufRead(buf,arg,sizeof(void*),num_args,offset);
	return XOBJECT_OK;	

}


/*===========================================================================*/
XOBJECT_STATUS XOBJECT_num_nullterm_elements_void
(void* const *arg, long *size)
{
	XOBJECT_STATUS status = XOBJECT_OK;
	unsigned long *my_arg  = (unsigned long*) arg;
	
	/*case of null pointer - returns zero*/
	if(!arg) {
		(*size) = 0;
		return status;
	}

	(*size) = 1;
	
	while (*my_arg) {
		if ((*size) >= XOBJECT_MAX_ARGLEN) {
			status = XOBJECT_ARGLEN_ERROR;
			break;
		}
		(*size)++;
		my_arg++;
	}

	return(status);
}


/*===========================================================================*/
XOBJECT_STATUS XOBJECT_to_string_void
(void* const *arg, long num_args, int depth, char *result_string)
{
	long i=0;
	char comma[2] = {0,0};
	
	if(!arg) {
		sprintf(result_string, "null");
		return XOBJECT_OK;
	}

	if (num_args==XOBJECT_NULLTERM_ARRAY) {
		XOBJECT_num_nullterm_elements_void(arg,&num_args);
	}
	
	for(i=0;i<num_args;i++) {
		
		sprintf(result_string,"%s0x%x",comma,(unsigned int)arg[i]);
		while(*result_string) {result_string++;};
		comma[0] = ',';
	}

       /* This does nothing.  Its in here to remove warning since depth is unused.
            The input parameter is not removed because this is third party code
            and may need to be integrated with customers code in the future. */
       i = depth;

	return XOBJECT_OK;
}


/*****************************************************************************\
\END OF FILE
\*****************************************************************************/

