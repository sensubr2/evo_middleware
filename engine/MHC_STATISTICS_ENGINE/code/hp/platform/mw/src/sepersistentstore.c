/******************************************************************************
*           Copyright (c) 2006       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  Statistic Engine                                    *
*  Task/Module Name    :  Statistic Engine Host Port (HP) Module			  *
*  File Name           :  sepersistentstore.c								  *
*  Author              :  Dipankar Dey                                        *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Implementation of common persistent store module	  *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*                                                                             *
*                                                                             *
*                                                                             *
*                                                                             *
*******************************************************************************/

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <time.h>
/* Core Includes */
#include "type.h"
#include "hditype.h"
#include "device.h"
#include "apitype.h"
#include "apiinit.h"
#include "api_ffs.h"

#include "setypes.h"
#include "sequery.h"
#include "sedbm.h"
#include "sepersistentstore.h"
#include "seffsservices.h"
#include "senvramservices.h"
#include "selog.h"

#define MAX_FILE_STATE_SIZE 	(2)

typedef struct _FILE_ID_STATE_
{
    ULONG 				file_handle;
    STORAGE_LOCATION 	location;
    OPEN_MODE 			file_open_mode;
}FILE_ID_STATE;

_PRIVATE_ FILE_ID_STATE
    file_state[MAX_FILE_STATE_SIZE];

_PRIVATE_ USHORT file_state_index = 0;

_PRIVATE_ SESTATUS
    getLocationFromFileHandle(ULONG file_handle, FILE_ID_STATE **state);

_PUBLIC_ SE_BOOLEAN
    SEHPFS_IsFileAvailable(_in_ STORAGE_LOCATION location)
    {
        SE_BOOLEAN 	file_found	= SE_FALSE;

        SE_ERROR_DBG(("\nSE :: SEHPFS_IsFileAvailable"));
        switch(location)
        {
            case FFS:
                file_found = IsFileAvailableOnFFS();
            break;
            case NVRAM:
                file_found = SE_TRUE;
            break;
            case DISK:
                file_found = SE_TRUE;
            break;
            case UNDEF:
                file_found = SE_FALSE;
            break;
        }

        SE_ERROR_DBG(("\nSE :: SEHPFS_IsFileAvailable file_found %d", file_found));
        return file_found;
    }

_PUBLIC_ SESTATUS
    SEHPFS_OpenFile( STORAGE_LOCATION location, SE_FILE_OPEN_MODE file_open_mode, _in_ SEULONG file_size, 
        _in_ SE_BOOLEAN create, _out_ SEULONG* file_handle)
    {
        SESTATUS se_status  = SESTATUS_ERROR;

        SE_ERROR_DBG(("\nSE :: SEHPFS_OpenFile"));
        switch(location)
        {
        case NVRAM:
            se_status = SENVRAMOpen((ULONG *)file_handle);
            break;
        case FFS:
            se_status = FFSOpen(FFS_SE_STORAGE_FILE, (OPEN_MODE)file_open_mode, (ULONG)file_size, (BOOLEAN)create, (ULONG*)file_handle);
            break;
        case DISK:
            break;
        case UNDEF:
        default:
            break;
        }

        if(se_status == SESTATUS_OK)
        {
            file_state[file_state_index].file_handle = *file_handle;
            file_state[file_state_index].file_open_mode = file_open_mode;
            file_state[file_state_index].location = location;
            if(file_state_index < (MAX_FILE_STATE_SIZE-1))
            {
                file_state_index++;
            }else{
                file_state_index = 0;
            }
        }

        SE_ERROR_DBG(("\nSE :: SEHPFS_OpenFile Exit se_status %d", se_status));
        return se_status;
    }

_PUBLIC_ SESTATUS
    SEHPFS_CloseFile(_in_ SEULONG file_handle)
    {
        FILE_ID_STATE 	*state 		= NULL;
        SESTATUS 		se_status 	= SESTATUS_ERROR;

        SE_ERROR_DBG(("\nSE :: SEHPFS_CloseFile"));
        se_status = getLocationFromFileHandle((ULONG)file_handle, &state);
        SE_ERROR_DBG(("\nSE :: SEHPFS_CloseFile getLocationFromFileHandle(file_handle = %u, state = %d) se_status %d", file_handle, state, se_status));
        
        if(se_status == SESTATUS_OK)
        {
            switch(state->location)
            {
                case FFS:
                    se_status = FFSCloseFile((ULONG)file_handle);
                    break;
                case NVRAM:
                    break;
                case DISK:
                    se_status = SESTATUS_ERROR;
                break;
                case UNDEF:
                    se_status = SESTATUS_ERROR;
                break;
            }
            
        }
        
        if(se_status == SESTATUS_OK)
        {
            state->file_handle 		= -1;
            state->file_open_mode 	= -1;
            state->location			= UNDEF;
        }

        SE_ERROR_DBG(("\nSE :: SEHPFS_CloseFile Exit se_status %d", se_status));
        return se_status;
    }

_PUBLIC_ SESTATUS 
    SEHPFS_Write(_in_ const SEULONG file_handle, _in_ const SEULONG offset, _in_ const SEUBYTE *data, _in_ const SEULONG length)
    {
        FILE_ID_STATE *state = NULL;
        SESTATUS se_status = SESTATUS_ERROR;

        SE_ERROR_DBG(("\nSE :: SEHPFS_Write "));
        se_status = getLocationFromFileHandle((ULONG)file_handle, &state);
        SE_ERROR_DBG(("\nSE :: SEHPFS_Write getLocationFromFileHandle(file_handle = %u, state = %d) se_status %d", file_handle, state, se_status));
        if(se_status == SESTATUS_OK)
        {
            se_status = SESTATUS_ERROR;
            SE_ERROR_DBG(("\nSE :: SEHPFS_Write state->file_open_mode %d", state->file_open_mode));
            if((state->file_open_mode == O_WRONLY) || (state->file_open_mode == O_RDWR))
            {
                se_status = SESTATUS_OK;
            }
        }

        if(se_status == SESTATUS_OK)
        {
            switch(state->location)
            {
                case FFS:
                    se_status = FFSWrite((ULONG)file_handle, (ULONG)offset, (UBYTE*)data, (ULONG)length);
                    break;
                case NVRAM:
                    break;
                case DISK:
                    se_status = SESTATUS_ERROR;
                    break;
                case UNDEF:
                    se_status = SESTATUS_ERROR;
                    break;
            }
        }
        
        SE_ERROR_DBG(("\nSE :: SEHPFS_Write Exit se_status %d", se_status));
        return se_status;
    }
    
_PUBLIC_ SESTATUS 
    SEHPFS_Read(_in_ const SEULONG file_handle, _in_ const SEULONG offset, _in_ const SEUBYTE *data, _in_out_ const SEULONG *length)
    {
        FILE_ID_STATE *state = NULL;
        SESTATUS se_status = SESTATUS_ERROR;

        SE_ERROR_DBG(("\nSE :: SEHPFS_Read "));
        se_status = getLocationFromFileHandle((ULONG)file_handle, &state);
        SE_ERROR_DBG(("\nSE :: SEHPFS_Read getLocationFromFileHandle(file_handle = %u, state = %d) se_status %d", file_handle, state, se_status));
        if(se_status == SESTATUS_OK)
        {
            se_status = SESTATUS_ERROR;
            SE_ERROR_DBG(("\nSE :: SEHPFS_Read state->file_open_mode %d", state->file_open_mode));
            if((state->file_open_mode == O_RDONLY) || (state->file_open_mode == O_RDWR))
            {
                se_status = SESTATUS_OK;
            }
        }

        if(se_status == SESTATUS_OK)
        {
            switch(state->location)
            {
                case FFS:
                    se_status = FFSRead((ULONG)file_handle, (ULONG)offset, (UBYTE*)data, (ULONG *)length);
                    break;
                case NVRAM:
                    break;
                case DISK:
                    se_status = SESTATUS_ERROR;
                    break;
                case UNDEF:
                    se_status = SESTATUS_ERROR;
                    break;
            }
        }

        SE_ERROR_DBG(("\nSE :: SEHPFS_Read Exit se_status %d", se_status));
        return se_status;
    }

_PRIVATE_ SESTATUS
    getLocationFromFileHandle(ULONG file_handle, FILE_ID_STATE **state)
    {
        int state_index = 0;
        SESTATUS se_status = SESTATUS_ERROR;
        
        for(state_index=0; state_index<MAX_FILE_STATE_SIZE; state_index++)
        {
            if(file_state[state_index].file_handle == file_handle)
            {
                *state = &(file_state[file_state_index]);
                se_status = SESTATUS_OK;
                break;
            }
        }
        
        return se_status;
    }

