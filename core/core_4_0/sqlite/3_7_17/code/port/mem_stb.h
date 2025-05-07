/*****************************************************************************
*  Copyright (c) 2009  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS . without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Core 4.0
*  Task/Module Name    : EMD
*  File Name           : mem_stb.h
*  Author              : Johnson J.
*  Creation Date       :
*
*  Description         :
*
******************************************************************************/

#ifndef MEM_STB_H
#define MEM_STB_H

void* SqliteMalloc(size_t size);
void SqliteFree(void *ptr);
size_t SqliteMemsize(void *ptr);
void* SqliteRealloc(void* ptr, size_t newsize);
void* ZLibMalloc(size_t size);
void* ZLibCalloc(size_t nelem, size_t elem_size);
void ZLibFree(void *ptr);


#endif
