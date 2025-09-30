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
*  File Name           :    ca_mem.c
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
*  $Revision:   1.13  $$Author:   bharathirajak  $$Date:   Aug 23 2006 19:56:04  $
*
******************************************************************************/
/* Ansi Includes */
#include <string.h>

/* General Includes */
#include "type.h"

/* API includes */
#include "apicagen.h"

#ifdef NVRAM_MANAGER_SUPPORTED
/* Intermodule Includes */
#include "_n3t008.h"
#include "apinvram.h"
#include "ca_core.h"
#include "nvmcore.h"

#ifdef EXTENDED_NVRAM_SUPPORTED
#include "core_env.h"
#else
#include "core_nv.h"
#endif /* EXTENDED_NVRAM_SUPPORTED */

#ifdef STORE_VERIFIER_DATA_IN_FLASH
#include "verifier_flash.h"
#endif /* STORE_VERIFIER_DATA_IN_FLASH */


#else /* !NVRAM_MANAGER_SUPPORTED */
/* Intermodule Includes */
#include "_n3t008.h"
#include "ca_core.h"
#include "nvmcore.h"
#endif /* NVRAM_MANAGER_SUPPORTED */

extern void CaInfo(const char *msg_str, ...);

#ifdef STORE_VERIFIER_DATA_IN_FLASH
NVRAM_AREA_TYPE ConvertVerifierAreaTypeToCoreAreaType(NDS_USHORT nvram_area_type);
#else
#ifdef ENABLE_LP64_SUPPORT
NVRAM_AREA_TYPE ConvertVerifierAreaTypeToCoreAreaType(NDS_USHORT nvram_area_type);
#endif /* ENABLE_LP64_SUPPORT */
#endif

#ifndef NVRAM_MANAGER_SUPPORTED

typedef struct
{
    USHORT start;
    USHORT size;
    USHORT no_of_slots;
    USHORT slot_size;
}NVM_FILE;

#define empty_file {NVM_FILE_START, (USHORT)0x0000, (USHORT)0x0000, (USHORT)0x0000}

#ifndef IVG_AREA_NVRAM /* this should be defined in N3T008.H */
#define IVG_AREA_NVRAM 4
#endif

/* CA_AREA_NVRAM, EMAIL_AREA_NVRAM, CHAINING_AREA_NVRAM,IVG_AREA_NVRAM, XTV_AREA_NVRAM */
/* in total, there are 5 different CA NVRAM types */
#define CA_NVRAM_TYPES 5

static NVM_FILE ca_nvm_file[CA_NVRAM_TYPES] =
/*
 * WARNING:
 * the following aggregate initialisation places an upper
 * limit of 6 on the CA_NVRAM_TYPES #define above
 */
{
#if CA_NVRAM_TYPES > 0
        empty_file
#if CA_NVRAM_TYPES > 1
        ,empty_file
#if CA_NVRAM_TYPES > 2
        ,empty_file
#if CA_NVRAM_TYPES > 3
        ,empty_file
#if CA_NVRAM_TYPES > 4
        ,empty_file
#if CA_NVRAM_TYPES > 5
        ,empty_file
#endif
#endif
#endif
#endif
#endif
#endif
};

/* this is implementerd in core_nv.c */
extern UBYTE UpdateNvramFile(NVM_FILE *nvm_file, USHORT slots, USHORT slot_size);
#endif /* !NVRAM_MANAGER_SUPPORTED */

/*******************************************************************************
 *
 *  Function Name : X_VerAllocateRam
 *  Description   : This function will allocate a buffer of RAM for use by the
 *                : verifier. The function will store the TAG of the buffer in
 *                : before the actual buffer, this way there is no need for a
 *                : seperate array holding a limited number of dynamically
 *                : assigned buffers
 *
 *  Parameters    : int ram_size        IN
 *                : NDS_BYTE **ram_adr  OUT
 *
 *  Changes       :
 *
 *  Returns       : STATUS
 *
 ******************************************************************************/
NDS_STATUS X_VerAllocateRam(int ram_size, NDS_BYTE **ram_adr)
{
    TAG tag;
    UBYTE *p_buffer;

    if(ram_size)
    {
        /* Include extra memory to accomodate embedded tag */
        ram_size += (USHORT)sizeof(TAG);

        if((tag = CORE_MAlloc((ULONG)ram_size)) != NULL)
        {
            if((p_buffer = CORE_MLock(tag)) != NULL)
            {
                /* Store tag in the extra requested
                   memory just above footer */
                *((TAG **)p_buffer) = tag;

                /*Return pointer to byte above stored tag */
                p_buffer += (USHORT)sizeof(TAG);

                *ram_adr = p_buffer;

                return(OK);
            }
            else
            {
                CORE_MFree(tag);
            }
        }
    }

    return(NOT_OK);
}

/*******************************************************************************
 *
 *  Function Name : X_VerDeallocateRam
 *  Description   : This function will deallocate a buffer of RAM used by the
 *                : verifier, previously assigned with a call to
 *                : X_VerAllocateRam()
 *
 *  Parameters    : NDS_BYTE *ram_adr   IN
 *
 *  Changes       :
 *
 *  Returns       : STATUS
 *
 ******************************************************************************/
NDS_STATUS X_VerDeallocateRam(NDS_BYTE *ram_adr)
{
    TAG tag;

    if(ram_adr)
    {
        /*Extract tag from block*/
        tag = *((TAG**)((UBYTE*)ram_adr - sizeof(TAG)));

        if(tag)
        {
            /*Release old block*/
            CORE_MFree(tag);
            return(OK);
        }
    }
    return(NOT_OK);
}


#ifdef NVRAM_MANAGER_SUPPORTED

/******************************************************************************
 *
 *  Function Name : X_InitNvramArea
 *  Description   : This functiuon initialises a specific area of NVRAM for
 *                : verifier use
 *
 *  Parameters    : int nvram_area_size
 *                : NDS_USHORT nvram_area_type
 *                : NDS_USHORT *nvram_area_access_handle
 *
 *  Changes       :
 *  Returns       : NDS_STATUS
 *
 ******************************************************************************/

NDS_STATUS X_InitNvramArea (int nvram_area_size,
                               NDS_USHORT nvram_area_type,
                               NDS_USHORT *nvram_area_access_handle)
{
    NDS_STATUS status = NOT_OK;

#ifdef ENABLE_VERIFIER_STATIC_NVRAM_AREA_SUPPORT
    nvram_area_type += VERIFIER_STATIC_SLOT_IDX_START_OFFSET;
#endif

#ifdef STORE_VERIFIER_DATA_IN_FLASH
    nvram_area_type = (NDS_USHORT)ConvertVerifierAreaTypeToCoreAreaType(nvram_area_type);
#endif

    if( (NULL != nvram_area_access_handle) && ((NVRAM_AREA_TYPE)nvram_area_type < MAX_NVRAM_AREA_TYPE) )
    {
        switch(nvram_area_type)
        {
            case CA_AREA_NVRAM:
            case EMAIL_AREA_NVRAM:
            case CHAINING_AREA_NVRAM:
            case IVG_AREA_NVRAM:
            case XTV_AREA_NVRAM:
            case DRM_AREA_NVRAM:
            case VGS_AREA_NVRAM:
            {
                *nvram_area_access_handle = nvram_area_type;
#ifndef STORE_VERIFIER_DATA_IN_FLASH
                if (CORE_RequestNvram( (NVRAM_AREA_TYPE) nvram_area_type,
                                nvram_area_size) == OK)
                    status = OK;
#else
                if (Verifier_CreateFlashFile((NVRAM_AREA_TYPE) nvram_area_type, nvram_area_size) == OK)
                {
                    status = OK;
                }
#endif
            }
            break;
            default:
            break;
        }
    }

#ifdef CA_DEBUG
    {
        CaInfo("X_InitNvramArea()->0x%X", status);
    }
#endif /* CA_DEBUG */

    return status;

}



/******************************************************************************
 *
 *  Function Name : ConvertVerifierAreaTypeToCoreAreaType
 *  Description   : This functiuon converts verifier area type to core area type
 *                
 *
 *  Parameters    : int nvram_area_type
 *                :       NDS_USHORT nvram_area_type
 *
 *  Changes       :
 *  Returns       : Core Area Type
 *
 ******************************************************************************/

NVRAM_AREA_TYPE ConvertVerifierAreaTypeToCoreAreaType(NDS_USHORT nvram_area_type)
{
    NVRAM_AREA_TYPE core_area_type = MAX_NVRAM_AREA_TYPE;
    switch(nvram_area_type)
    {
        case CA_AREA_NVRAM:
        case EMAIL_AREA_NVRAM:
        case CHAINING_AREA_NVRAM:
        case IVG_AREA_NVRAM:
        case XTV_AREA_NVRAM:
        case DRM_AREA_NVRAM:
            core_area_type = (NVRAM_AREA_TYPE)nvram_area_type;
        break;
        case VGS_DATA_AREA_FLASH:
            core_area_type = VGS_AREA_NVRAM;
        break;
        default:
        break;
    }
    return (core_area_type);
}


/******************************************************************************
 *
 *  Function Name : CA_RequestEraseNvramArea
 *  Description   : This functiuon request verifier to erase its nvram area.
 *  Returns       : STATUS
 ******************************************************************************/
USHORT CA_RequestEraseNvramArea(void)
{
    STATUS status              	 = OK;
    NDS_ULONG oper_id            = VOP_MEMORY_CLEAN_UP;
    NDS_UBYTE *oper_inp_data     = NULL;
    NDS_ULONG oper_inp_data_size = 0;
    NDS_UBYTE *oper_op_data      = NULL;
    NDS_ULONG oper_op_data_size  = 0;
    /*
        X_PerformVerifierOperation will erase its nvram components data area.
    */

    if (OK != X_PerformVerifierOperation( oper_id,
                                          oper_inp_data,
                                          oper_inp_data_size,
                                          oper_op_data,
                                          &oper_op_data_size) )
    { 	
        status = NOT_OK;
    }

    return (status);
}

/******************************************************************************
 *
 *  Function Name : X_WriteNvramData
 *  Description   : This function will write to NVRam
 *
 *  Parameters    : NDS_USHORT nvram_area_access_handle
 *                : int location
 *                : int length
 *                : NDS_BYTE *data
 *  Changes       :
 *
 *  Returns       : NDS_STATUS
 *
 ******************************************************************************/

NDS_STATUS X_WriteNvramData(NDS_USHORT nvram_area_access_handle,
								int location,
								int length,
								NDS_BYTE *data)
{
    NDS_STATUS status = NOT_OK;
    if(NULL != data)
    {
        switch(nvram_area_access_handle)
        {
            case CA_AREA_NVRAM:
            case EMAIL_AREA_NVRAM:
            case CHAINING_AREA_NVRAM:
            case IVG_AREA_NVRAM:
            case XTV_AREA_NVRAM:
            case DRM_AREA_NVRAM:
            case VGS_AREA_NVRAM:
            {
#ifndef STORE_VERIFIER_DATA_IN_FLASH
                if (CORE_WriteNvram( (NVRAM_AREA_TYPE) nvram_area_access_handle,
                        location, length, data) == OK)
                status = OK;
#else
                if( Verifier_WriteFlashFile((NVRAM_AREA_TYPE) nvram_area_access_handle,
                                            location, length, data) == OK )
                {
                    status = OK;
                }
#endif
            }
            break;
            default:
            break;
        }
    }

    return(status);
}

/******************************************************************************
 *
 *  Function Name : X_ReadNvramData
 *  Description   : This function will read from NVRam
 *
 *  Parameters    : NDS_USHORT nvram_area_access_handle
 *                : int location
 *                : int length
 *                : NDS_BYTE *data
 *
 *  Changes       :
 *  Returns       : NDS_STATUS
 *
 ******************************************************************************/

NDS_STATUS X_ReadNvramData(NDS_USHORT nvram_area_access_handle,
								int location,
								int length,
								NDS_BYTE *data)
{
    NDS_STATUS status = NOT_OK;
	
    if(NULL != data)
    {
        switch(nvram_area_access_handle)
        {
            case CA_AREA_NVRAM:
            case EMAIL_AREA_NVRAM:
            case CHAINING_AREA_NVRAM:
            case IVG_AREA_NVRAM:
            case XTV_AREA_NVRAM:
            case DRM_AREA_NVRAM:
            case VGS_AREA_NVRAM:
            {
#ifndef STORE_VERIFIER_DATA_IN_FLASH
                if (CORE_ReadNvram( (NVRAM_AREA_TYPE) nvram_area_access_handle,
                            location, length, data) == OK)
                status = OK;
#else
                if( Verifier_ReadFlashFile((NVRAM_AREA_TYPE) nvram_area_access_handle,
                                            location, length, data) == OK )
                {
                     status = OK;
                }
#endif
            }
            break;

            default:
            break;
        }
    }

    return(status);
}

/******************************************************************************
 *
 *  Function Name : X_CloseNvramArea
 *  Description   :
 *
 *  Parameters    : NDS_USHORT nvram_area_access_handle
 *
 *  Changes       :
 *  Returns       : NDS_STATUS
 *
 ******************************************************************************/
NDS_STATUS X_CloseNvramArea(NDS_USHORT nvram_area_access_handle)
{

    NDS_STATUS status = NOT_OK;

    switch(nvram_area_access_handle)
    {
        case CA_AREA_NVRAM:
        case EMAIL_AREA_NVRAM:
        case CHAINING_AREA_NVRAM:
        case IVG_AREA_NVRAM:
        case XTV_AREA_NVRAM:
        case DRM_AREA_NVRAM:
        case VGS_AREA_NVRAM:
        {
#ifdef STORE_VERIFIER_DATA_IN_FLASH
            if(Verifier_CloseFlashFile((NVRAM_AREA_TYPE) nvram_area_access_handle) == OK)
            {
                status = OK;
            }
#else
            status = OK;
#endif
        }
        break;
        default:
        break;
    }
    
	return (status);
}

#else

#ifdef NVRAM_MAP_PATCH
void InitialiseNVM(void)
{
    UpdateNvramFile(&ca_nvm_file[0], 1, 1024);
    UpdateNvramFile(&ca_nvm_file[1], 1, 2546);
    UpdateNvramFile(&ca_nvm_file[3], 1, 717);
}
#endif
#ifdef DBS_NVRAM_MAP_PATCH
void InitialiseNVM(void)
{
    NVM_FILE unused_ca_nvm_file;

    UpdateNvramFile(&ca_nvm_file[1], 1, 4096);
    UpdateNvramFile(&unused_ca_nvm_file, 1, 191);
}
#endif


/******************************************************************************
 *
 *  Function Name : X_InitNvramArea
 *  Description   : This functiuon initialises a specific area of NVRam for
 *                : verifier use
 *
 *  Parameters    : int nvram_area_size
 *                : NDS_USHORT nvram_area_type
 *                : NDS_USHORT *nvram_area_access_handle
 *
 *  Changes       :
 *  Returns       : NDS_STATUS
 *
 ******************************************************************************/
#ifndef DBS_NVRAM_MAP_PATCH
NDS_STATUS X_InitNvramArea(int nvram_area_size,
                           NDS_USHORT nvram_area_type,
                           NDS_USHORT *nvram_area_access_handle)
{
    NDS_STATUS status = NOT_OK;


    if ((nvram_area_type <= CA_NVRAM_TYPES) && (nvram_area_type != CHAINING_AREA_NVRAM))
    {
        /* access handle = index into ca_nvm_file array */
        *nvram_area_access_handle = nvram_area_type - 1;

#ifndef NVRAM_MAP_PATCH
        if(UpdateNvramFile(&ca_nvm_file[*nvram_area_access_handle],
                        1,
                        (USHORT)nvram_area_size) == 1)
        {
            status = OK;
        }
#else
        /* NVRAM has already been allocated in InitialiseNVM() */
        if (ca_nvm_file[*nvram_area_access_handle].size == nvram_area_size)
        {
            status = OK;
        }
#endif
    }

#ifdef CA_DEBUG
    {
        unsigned char debug_text[128];
        sprintf((char *)&debug_text[0], "GCA: Initialise NVRam Area");
        CaDebugPrintLine(&debug_text[0]);
    }
#endif /* CA_DEBUG */

    return status;
}
#else
NDS_STATUS X_InitNvramArea(int nvram_area_size,
                           NDS_USHORT nvram_area_type,
                           NDS_USHORT *nvram_area_access_handle)
{
    NDS_STATUS status = NOT_OK;


    /* access handle = index into ca_nvm_file array */
    *nvram_area_access_handle = nvram_area_type - 1;

    switch (nvram_area_type)
    {
        case EMAIL_AREA_NVRAM:
                /* NVRAM has already been allocated in InitialiseNVM() */
                if (nvram_area_size <= ca_nvm_file[EMAIL_AREA_NVRAM - 1].size)
                {
                    status = OK;
                }
            break;
        case CA_AREA_NVRAM:
        case IVG_AREA_NVRAM:
                if (
                    UpdateNvramFile(&ca_nvm_file[*nvram_area_access_handle],
                    1,
                    (USHORT)nvram_area_size) == 1)
                {
                    status = OK;
                }
            break;
        case CHAINING_AREA_NVRAM:
        default:
            break;
    }

    return status;
}
#endif


/******************************************************************************
 *
 *  Function Name : X_WriteNvramData
 *  Description   : This function will write to NVRam
 *
 *  Parameters    : NDS_USHORT nvram_area_access_handle
 *                : int location
 *                : int length
 *                : NDS_BYTE *data
 *
 *  Changes       :
 *  Returns       : NDS_STATUS
 *
 ******************************************************************************/
NDS_STATUS X_WriteNvramData(NDS_USHORT nvram_area_access_handle,
                            int location,
                            int length,
                            NDS_BYTE *data)
{
    if(!((nvram_area_access_handle > CA_NVRAM_TYPES) ||
         ((ULONG)(location + length) > (ULONG)(ca_nvm_file[nvram_area_access_handle].start +
                                               ca_nvm_file[nvram_area_access_handle].size))))
    {
        if(CORE_NVMWrite(NULL,
                         (USHORT)(ca_nvm_file[nvram_area_access_handle].start + location),
                         (USHORT)length,
                         data) == OK)
        {
            return(OK);
        }
    }
    return(NOT_OK);
}

/******************************************************************************
 *
 *  Function Name : X_ReadNvramData
 *  Description   : This function will read from NVRam
 *
 *  Parameters    : NDS_USHORT nvram_area_access_handle
 *                : int location
 *                : int length
 *                : NDS_BYTE *data
 *
 *  Changes       :
 *  Returns       : NDS_STATUS
 *
 ******************************************************************************/
NDS_STATUS X_ReadNvramData(NDS_USHORT nvram_area_access_handle,
                           int location,
                           int length,
                           NDS_BYTE *data)
{
    if(!((nvram_area_access_handle > CA_NVRAM_TYPES) ||
         ((ULONG)(location + length) > (ULONG)(ca_nvm_file[nvram_area_access_handle].start +
                                               ca_nvm_file[nvram_area_access_handle].size))))
    {
        if(CORE_NVMRead(data,
                        NULL,
                        (USHORT)(ca_nvm_file[nvram_area_access_handle].start + location),
                        (USHORT)length) == OK)
        {
            return(OK);
        }
    }
    return(NOT_OK);
}

/******************************************************************************
 *
 *  Function Name : X_CloseNvramArea
 *  Description   :
 *
 *  Parameters    : NDS_USHORT nvram_area_access_handle
 *
 *  Changes       :
 *  Returns       : NDS_STATUS
 *
 ******************************************************************************/
NDS_STATUS X_CloseNvramArea(NDS_USHORT nvram_area_access_handle)
{
	return NOT_OK;
}

/******************************************************************************
 *
 *  Function Name : X_ShutDownVerifier
 *  Description   :
 *
 *  Parameters    : int shutdown_type
 *
 *  Changes       :
 *  Returns       : NDS_STATUS
 *
 ******************************************************************************/
NDS_STATUS X_ShutDownVerifier (int shutdown_type)
{
	return NOT_OK;
}

#endif /* NVRAM_MANAGER_SUPPORTED */


