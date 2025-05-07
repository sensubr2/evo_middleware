/*****************************************************************************
*  Copyright (c) 2000 - 2001 : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS . without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :    Core 3.5
*  Task/Module Name    :    Jupiter Verifier Generic CA Middleware Interface
*  File Name           :    mw_mem.c
*  Author              :    Chris Power
*  Originated          :    12/09/01
*
*  Description         :    This file contains memory manipulation routienes
*                      :    used by the the Generic CA wrapper
*
******************************************************************************
*
*  Modification History
*  --------------------
*
*  $Revision:   1.5  $$Author:   bharathirajak  $$Date:   May 31 2007 15:53:54  $
*
******************************************************************************/
/* ANSI includes */
#include <string.h>
#ifdef _DEBUG
#include <assert.h>
#endif

/* General includes */
#include "type.h"

/* HDI includes */
#include "hditype.h"
#include "hdinvram.h"

/* API includes */
#include "apitype.h"
#include "api_cmm.h"
#include "apinvram.h"

/* Intermodule includes */
#include "cmi_cmm.h"
#include "ca_core.h"
#include "nvmcore.h"

#ifdef EXTENDED_NVRAM_SUPPORTED
#include "core_env.h"
#else
#include "core_nv.h"
#endif /* EXTENDED_NVRAM_SUPPORTED */

static USHORT ResolveHandle(HANDLE *handle);

/* Dynamic Ram Control */
/*******************************************************************************
 *
 *  Function Name : CORE_MAlloc
 *  Description   : This function will return a void * memory tag of a memory
 *                : block, this is not a pointer to memory, rather a tag for the
 *                : memory which must be locked by a call to CORE_MLock which
 *                : will then return a memory pointer.
 *
 *  Parameters    : ULONG num_bytes
 *
 *  Changes       :
 *
 *  Returns       : void *
 *
 ******************************************************************************/
HANDLE CORE_MAlloc(ULONG num_bytes)
{
    MEMORY_TAG tag;

    if(num_bytes > 0)
    {
        if(CMIMemoryRequest(&tag,
                            0,
                            (size_t)num_bytes) == OK)
        {
            return(tag);
        }
    }
    return(NULL);
}

/*******************************************************************************
 *
 *  Function Name : CORE_MFree
 *  Description   : This function will free a memory block assigned by a
 *                : previous call to CORE_MAlloc()
 *
 *  Parameters    : const void *reference_tag
 *
 *  Changes       :
 *
 *  Returns       : void
 *
 ******************************************************************************/
void CORE_MFree(const HANDLE handle)
{
    MEMORY_TAG tag = (MEMORY_TAG)handle;

    if(tag != NULL)
    {
        CMIMemoryRelease(&tag);
    }
}

/*******************************************************************************
 *
 *  Function Name : CORE_MLock
 *  Description   : This function will return a memory pointer and lock the
 *                : memory block referenced by a reference_tag returnned by a
 *                : previous call to CORE_MAlloc().  The memory can now be read
 *                : from and written to safely.
 *
 *  Parameters    : const void *reference_tag
 *
 *  Changes       :
 *
 *  Returns       : void*
 *
 ******************************************************************************/
void *CORE_MLock(const HANDLE handle)
{
    UBYTE *p_buffer;
    MEMORY_TAG tag = (MEMORY_TAG)handle;

    if(tag != NULL)
    {
        if(CMIMemoryLock(tag,
                         (void **)&p_buffer) == OK)
        {
            return(p_buffer);
        }
    }
    return(NULL);
}

/*******************************************************************************
 *
 *  Function Name : CORE_MFree
 *  Description   : This function will unlock a memory block created by a
 *                : previous call to COREMAlloc() and then locked with a call
 *                : to CORE_MLock(), this memory can then no longer be read
 *                : until a further call to CORE_MLock()
 *
 *  Parameters    : const void *reference_tag
 *
 *  Changes       :
 *
 *  Returns       : void
 *
 ******************************************************************************/
void CORE_MUnlock(const HANDLE handle)
{
    MEMORY_TAG tag = (MEMORY_TAG)handle;

    if(tag != NULL)
    {
        CMIMemoryUnlock(tag);
    }
}

/* NVRam Control */
/*******************************************************************************
 *
 *  Function Name : CORE_NVMAlloc
 *  Description   : This function will allocate an area of NVRam
 *                : If the nvm_id identifies NVRAM that has not previously been
 *                : allocated then attempt to allocate size_to_allocate bytes
 *                : of non-voltile memory (NVRAM). If successful, return a
 *                : reference of type TAG (void *) for use in the associated
 *                : functions of CORE_NVMRead() and CORE_NVMWrite(). The
 *                : reference or handle returned is not a pointer to the
 *                : allocated area in NVRAM. Reading and writing to this area
 *                : can only be achieved with CORE_NVMRead() and
 *                : CORE_NVMWrite(). If the amount of NVRAM remaining available
 *                : cannot accommodate the amount of NVRAM requested in
 *                : size_to_allocate, return NULL. If the nvm_id identifies
 *                : NVRAM that has already been allocated, return a reference
 *                : of type TAG to this area in order to allow read/write access
 *                : with CORE_NVMRead() and CORE_NVMWrite()
 *
 *  Parameters    : USHORT size_to_allocate
 *                : UBYTE nvm_id
 *
 *  Changes       :
 *
 *  Returns       : TAG
 *
 ******************************************************************************/
HANDLE CORE_NVMAlloc(USHORT size_to_allocate, UBYTE nvm_id)
{
    return(NULL);
}

/*******************************************************************************
 *
 *  Function Name : This Funtion will free an area of NVRam
 *  Description   : This function de-allocates non-volatile memory previously
 *                : allocated with CORE_NVMAlloc().
 *                : Unlock the allocated area of NVRAM referenced by handle if
 *                : currently locked. Release the NVRAM back to the pool of free
 *                : (available) memory.
 *
 *  Parameters    : const TAG handle
 *
 *  Changes       :
 *
 *  Returns       : void
 *
 ******************************************************************************/
void CORE_NVMFree(const HANDLE handle)
{
}

/*******************************************************************************
 *
 *  Function Name : CORE_NVMRead
 *  Description   : This function reads from NVRAM.
 *                : From offset number of bytes from the beginning of the area
 *                : of NVRAM referenced by handle, copy bytes_to_copy number of
 *                : bytes to the buffer pointed to by destination_buffer.
 *
 *  Parameters    : UBYTE *destination_buffer
 *                : TAG handle
 *                : USHORT offset
 *                : USHORT bytes_to_copy
 *
 *  Changes       : destination_buffer
 *
 *  Returns       : STATUS
 *
 ******************************************************************************/
int CORE_NVMRead(void *destination_buffer, HANDLE handle, USHORT offset, USHORT bytes_to_copy)
{
    return((int)NVM_ReadDataFromCoreArea((ULONG)(ResolveHandle(handle) + offset),
                                         (ULONG) bytes_to_copy,
                                         destination_buffer));
}

/*******************************************************************************
 *
 *  Function Name : CORE_NVMWrite
 *  Description   : This function writes to NVRAM.
 *                : Copy bytes_to_copy number of bytes of data pointed to by
 *                : source_buffer to locations in NVRAM offset from the beginning
 *                : of the area referenced by handle by offset number of bytes.
 *
 *  Parameters    : TAG handle
 *                : USHORT offset
 *                : USHORT bytes_to_copy
 *                : UBYTE *source_buffer
 *
 *  Changes       :
 *
 *  Returns       : STATUS
 *
 ******************************************************************************/
int CORE_NVMWrite(HANDLE handle, USHORT offset, USHORT bytes_to_copy, void *source_buffer)
{
    return((int)NVM_WriteDataToCoreArea((ULONG)(ResolveHandle(handle) + offset),
                                        (ULONG) bytes_to_copy,
                                        source_buffer));
}

/******************************************************************************
 *
 *  Function Name : ResolveHandle
 *  Description   : This function will resolve a TAG into a base offset into
 *                : NVRam.
 *
 *  Parameters    : TAG *tag
 *
 *  Changes       :
 *  Returns       : USHORT
 *
 ******************************************************************************/
static USHORT ResolveHandle(HANDLE *handle)
{
    /* if TAG is not NULL someone is using the handle
       parameter, which is not implemented yet */
#ifdef _DEBUG
    assert(handle == NULL);
#endif

    return(0);
}
