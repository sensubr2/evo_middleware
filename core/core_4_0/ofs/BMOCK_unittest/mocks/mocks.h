/*  Copyright (c) 2002  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : MHC-Graphics
*  Task/Module Name    : blitter
*  File Name           : blitter.h
This file would be used to maintain prototypes 
for blitter interface APIs.
*  Author              : 
*  Originated          : 
******************************************************************************/

#ifndef __MOCKS_H__
#define __MOCKS_H__

void APIOfsObjectOpen123(char* const str); 
int APIOfsObjectOpen456(int val1, int val2);

OS_STATUS OSQEasyPost (void *payload, UBYTE payload_size, OS_EVENT *pevent,
                    UBYTE source_id, UBYTE dest_id, ULONG msg_ev);

#endif /*__MOCKS_H__*/