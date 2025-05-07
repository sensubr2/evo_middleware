/*****************************************************************************
*  Copyright (c) 2006  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this code and related documentation together with
*  any other associated intellectual property rights are vested in
*  NDS Limited and may not be used except in accordance with the terms
*  of the licence that you have entered into with NDS Limited.
*  Use of this material without an express licence from NDS Limited
*  shall be an infringement of copyright and any other intellectual
*  property rights that may be incorporated with this material.
******************************************************************************
*
*  Project Name        :    VERIFIER
*  Task/Module Name    :    NAMED PARAMETERS
*  File Name           :    DVERNPNC.H
*  Author              :    Julia Rabinovich
*  Creation Date       :    23/11/2006
*  Description         :    File implements native client NP access API.
*
******************************************************************************/
#ifndef DVERNPNC_H
#define DVERNPNC_H

typedef struct
{
	int					action;
	unsigned char		usage_group;
	unsigned short		name;
	int					length;
} NP_ITEM_ACTION;

/* NP actions */
#define ADDED			0x01 
#define UPDATED			0x02 
#define REMOVED			0x03 
#define RESET			0x04 


typedef void NP_NATIVE_CLIENT ( int client_id, NP_ITEM_ACTION *nt );

int NPRegisterNativeClient ( int client_id, NP_NATIVE_CLIENT *func, 
									 unsigned char usage_group, 
									 unsigned short min_name, unsigned short max_name );

int NPUnregisterNativeClient ( int client_id ); 

int NPNativeClientGetItem ( int client_id, unsigned char usage_group, 
									unsigned short name, 
									int *length, char *data );

/* NP return codes */

enum {
	NP_OK,
	NP_UNKNOWN_USAGE_GROUP,
	NP_INSUFFICIENT_MEMORY,
	NP_NAME_NOT_FOUND,
	NP_INVALID_FLAGS,
	NP_ITEM_ALREADY_EXISTS,
	NP_INSUFFICIENT_RIGHTS,
	NP_ERROR = 100
};

#endif /* DVERNPNC_H */
