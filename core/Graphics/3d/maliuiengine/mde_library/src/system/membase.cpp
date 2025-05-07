/*****************************************************************************
 *  Copyright (c) 2012  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  DV3D
 *  Task/Module Name    :  DV3D
 *  Description         :  Class represents overloading of new/delete operator
 *  File Name           :  membase.cpp
 *  Author              :  Uvaraja Pandian
 *
 ******************************************************************************/
 #include <stdio.h>
 #include <mde/system/membase.h>
 #include "dv3ddefines.h"
 #include "davincidebug.h"
 #include "malloc_3d.h"

unsigned int MemBase::totalAllocCnt;
unsigned int MemBase::totalDeAllocCnt;

void * MemBase::operator new(size_t size)
{
    void *memPtr = malloc_3d(size);

	DBG((CVR_API, MOD_DV3D, "Bon:: Reached Membase::new()\n"));

    if(memPtr == NULL)
    {
        DBG((CVR_ERR, MOD_MEM, "Allocation failed size[%d]\n", size));
    }
    else
    {
        totalAllocCnt++;

        DBG((CVR_FRQ, MOD_MEM, "new [%d] \n", totalAllocCnt));
    }

    return memPtr;
}

void MemBase::operator delete(void* ptr)
{

	DBG((CVR_API, MOD_DV3D, "Bon:: Reached Membase::delete()\n"));

    if(NULL != ptr)
    {
        free_3d(ptr);

        totalDeAllocCnt++;
        DBG((CVR_FRQ, MOD_MEM, "delete [%d] \n", totalDeAllocCnt));
    }
    else
    {
        DBG((CVR_ERR, MOD_MEM, "Deallocation Invalid Pointer\n"));
    }
}

void * MemBase::operator new[](size_t size)
{
	DBG((CVR_API, MOD_DV3D, "Bon:: Reached Membase::new[] \n"));
	
    void *memPtr = malloc_3d(size);

    if(memPtr == NULL)
    {
        DBG((CVR_ERR, MOD_MEM, "Allocation failed size[%d]\n", size));
    }
    else
    {
        totalAllocCnt++;

        DBG((CVR_FRQ, MOD_MEM, "new [%d] \n", totalAllocCnt));
    }
    return memPtr;
}

void MemBase::operator delete[](void* ptr)
{
	DBG((CVR_API, MOD_DV3D, "Bon:: Reached Membase::delete[] \n"));

    if(NULL != ptr)
    {
        free_3d(ptr);

        totalDeAllocCnt++;
        DBG((CVR_FRQ, MOD_MEM, "delete [%d] \n", totalDeAllocCnt));
    }
    else
    {
        DBG((CVR_ERR, MOD_MEM, "Deallocation Invalid Pointer\n"));
    }
}


