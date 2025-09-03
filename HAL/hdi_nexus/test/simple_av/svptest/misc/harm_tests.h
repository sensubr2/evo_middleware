/*============================================================================
=  Copyright (c) 1995 - 2005 : NDS Limited
=
=  P R O P R I E T A R Y	&	 C O N F I D E N T I A L
=
=  The copyright of this code and related documentation is vested in NDS
=  Limited and may not be used except in accordance with the terms of the
=  license that you have entered into with NDS Limited.
=  Use of this material without an express license from NDS Limited shall be
=  an infringement of copyright and any other intellectual property rights
=  that may be incorporated with this material.  
=  This software is intended for internal use only and is supplied "AS-IS"
=  with no other warranty expressed or implied. 
=
============================================================================*/

/* This module is used for executing test functions on the STB */
#ifndef HARM_TESTS_H
#define HARM_TESTS_H

/****************************************************************************/
/*                                                                          */
/*                Extended function for testing via RPC                     */
/****************************************************************************/

typedef void (ECM_MANAGE_FUNC)/*RPC_CB ASYNC*/(int t, int ec); 
typedef void (ECM_MANAGE_EXT_FUNC)/*RPC_CB ASYNC*/(char polarity, char *ecm/*RPC SIZECONST(256)*/); 

#ifdef __cplusplus
extern "c" {
#endif

void CBFunc(ECM_MANAGE_FUNC * pFunc /*RPC CALLBACK(6)*/);
void CBExtFunc(ECM_MANAGE_EXT_FUNC * pExtFunc /*RPC CALLBACK(6)*/);

void setCurrentTest(int t);
int getCurrentXConnection(void);

#ifdef ___cplusplus
}
#endif

#endif
