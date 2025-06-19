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
 *  Project Name        :  animagik
 *  Task/Module Name    :  animagik
 *  Description         :  Class represents overloading of new/delete operator
 *  File Name           :  axinit.cpp
 *  Author              :  Uvaraja Pandian
 *
 ******************************************************************************/
#include "axtype.h"
#include "axbase.hpp"
#include "axcompositetype.hpp"
#include "axrect.hpp"
#include "aximage.hpp"
#include "axsys.hpp"
#include "axlogger.hpp"

extern "C" void PDdbg_msg(const char *msg, ...);
AX_UINT32 AXBase::totalAllocCnt;
AX_UINT32 AXBase::totalDeAllocCnt;

void * AXBase::operator new(size_t size)
{
    void *memPtr = AXSys::pfMalloc(size);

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

void AXBase::operator delete(void* ptr)
{
    if(NULL != ptr)
    {
        AXSys::pfFree(ptr);

        totalDeAllocCnt++;
        DBG((CVR_FRQ, MOD_MEM, "delete [%d] \n", totalDeAllocCnt));
    }
    else
    {
        DBG((CVR_ERR, MOD_MEM, "Deallocation Invalid Pointer\n"));
    }
}

void * AXBase::operator new[](size_t size)
{
    void *memPtr = AXSys::pfMalloc(size);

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

void AXBase::operator delete[](void* ptr)
{
    if(NULL != ptr)
    {
        AXSys::pfFree(ptr);

        totalDeAllocCnt++;
        DBG((CVR_FRQ, MOD_MEM, "delete [%d] \n", totalDeAllocCnt));
    }
    else
    {
        DBG((CVR_ERR, MOD_MEM, "Deallocation Invalid Pointer\n"));
    }
}

void AXBase::heapDeallocate(void* ptr)
{
    if(NULL != ptr)
    {
        AXSys::pfFree(ptr);

        totalDeAllocCnt++;
        DBG((CVR_FRQ, MOD_MEM, "heapDeallocate [%d] \n", totalDeAllocCnt));
    }
    else
    {
        DBG((CVR_ERR, MOD_MEM, "heapDeallocate Invalid Pointer\n"));
    }
}

void * AXBase::heapAllocate(size_t size)
{
    void *memPtr = AXSys::pfMalloc(size);

    if(memPtr == NULL)
    {
        DBG((CVR_ERR, MOD_MEM, "Allocation failed @heapAllocate size[%d]\n", size));
    }
    else
    {
        totalAllocCnt++;

        DBG((CVR_FRQ, MOD_MEM, "heapAllocate [%d] \n", totalAllocCnt));
    }
    return memPtr;
}

