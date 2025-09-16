/*****************************************************************************\
Copyright (c) NDS Limited 2005

P R O P R I E T A R Y & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.

*/
/*****************************************************************************\
\Implementation details: 

Project:		XTV 
Module:		XTVFS
File:			general_mw_stubs.h
Author:		Elad Dinur
Date:			1/11/2009

Description:		Header file for middleware stubs
\*****************************************************************************/

/*****************************************************************************\
\Include files
\*****************************************************************************/
/* system include files */

/* project include files */
#include "xtvser_common.h"
#include "xtvtypes.h"

/*****************************************************************************\
\Definitions
\*****************************************************************************/
/*****************************************************************************\
\Function Prototypes
\*****************************************************************************/
/** 	@brief  a dispatcher that emulates the behaviour of xinit.c
	
	@param msg the message to dispatch
*/
XBOOL DefaultEmulationDispatcher(XMSG *msg); 




