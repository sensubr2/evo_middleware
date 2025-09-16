/*****************************************************************************
*  Copyright (c) 2012  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : PPM
*  Task/Module Name    : Memory interfaces prototypes
*  File Name           : ppm_mem.h
*  Author              : Dilip Kumar
*  Originated          :
*
*  Description         : PPM Memory interfaces.prototypes.
*
******************************************************************************/

#ifndef _PPM_MEM_H_
#define _PPM_MEM_H_

#define PPM_FREE(p)                     \
    PPM_Free(p); (p) = NULL

#define PPM_SAFE_FREE(p)                \
    if (p != NULL) { PPM_FREE(p); }

PPM_INT_STATUS PPM_MemInit(void);
PPM_INT_STATUS PPM_MemTerm(void);
void *PPM_Malloc(uint32_t size);
void PPM_Free(void *ptr);

#endif /* _PPM_MEM_H_ */
