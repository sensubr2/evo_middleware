/*****************************************************************************
*  Copyright (c) 2017  : Cisco Video Technologies India Pvt Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name      :
*  Task/Module Name  : VCPWSC(voice command parsing web server client)
*  File Name         : vcpwsc_mem.h
*  Author            : Vasundhara Kamat
*  Originated        :
*
*  Description       :
*
******************************************************************************
*  Last Modification  (Ref. ClearCase for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/

#ifndef _VCPWSC_MEM_H_
#define _VCPWSC_MEM_H_

#define VCPWSC_MALLOC(size) VCPWSC_MemPoolAllocateMemory(size);
#define VCPWSC_FREE(ptr) VCPWSC_MemPoolFreeMemory(ptr);

SYSTEM_STATUS VCPWSC_MemInit(void);
void VCPWSC_MemTerm(void);
SYSTEM_STATUS VCPWSC_CreateSysUtilContext(void);
void VCPWSC_DestroySysUtilContext(void);
void *VCPWSC_MemPoolAllocateMemory(uint32_t size_to_allocate);
SYSTEM_STATUS VCPWSC_MemPoolFreeMemory(void *vcpwsc_alloc_ptr);
SYSTEMUTIL_CTX_Context VCPWSC_GetSysUtilContext(void);

#endif /* !_VCPWSC_MEM_H_ */

