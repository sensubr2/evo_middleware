/*******************************************************************************
*  Copyright(c) 2000 : NDS Ltd.
*
*  P R O P R I E T A R Y    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd.
*  without whose prior written permission its contents must not be published,
*  adapted or reproduced in any form or disclosed or issued to any third party.
*
********************************************************************************
*
*  Project Name     : Netfront Browser
*  Task/Module Name : Applications - Cookies
*  File Name        : nfcookies.c
*  Author           : Dakshina.P
*
*  Description      :
*
********************************************************************************
*
*  Last Modification (Ref. PVCS for Modification History)
*  ------------------------------------------------------
*
*
*******************************************************************************/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "type.h"
#if API >= 40
#include "xtvtypes.h"
#endif

#include "xtv1_037.h"

#include "hditype.h"
#include "apitype.h"
#include "apigui.h"
#include "api_cmm.h"
#include "device.h"
#include "apisvm.h"
#include "apisienq.h"
#include "apiinit.h"
#include "appmgr.h"

#include "nfengine.h"

#include "netappdef.h"
#include "netfunctdec.h"
#include "netfrontmemory.h"
#include "nffile.h"
#include "pinman.h"
#include "netfrontconfig.h"
#include "netfrontdebug.h"

#ifdef NF_DEBUG
    #define NF_DBG(params)  NF_COOKIE_DBG(params)
#else
    #define NF_DBG(params) 
#endif

static BOOLEAN GetEngineCookieBuffer(_out_ UBYTE **cookie_buffer, _out_ LONG *engine_buffer_length);

static BOOLEAN GetFlashCookieBuffer(_out_ UBYTE **flash_cookie_buffer, 
    _out_ LONG *flash_buffer_length, _out_ BOOLEAN *is_file_create);

static void CheckAndSaveCookies(void);

STATUS NFCOOKIES_MinuteTicker(_in_ ULONG event, _in_ void *payload)
{
    static SHORT minute_counter = 0;
           
    NF_ENTRY_DBG(("NFCOOKIES_MinuteTicker"));
  
    minute_counter++;

    if (NETFRONT_COOKIES_AUTO_SAVE_TIMER_IN_MINS != (-1))
    {
        if (minute_counter == NETFRONT_COOKIES_AUTO_SAVE_TIMER_IN_MINS)
        {   
            minute_counter = 0;

            CheckAndSaveCookies();
        }
    }
     
    NF_EXIT_DBG(("NFCOOKIES_MinuteTicker"));
    return STATUS_DEFER_DEFAULT;
}

void NFCOOKIES_SaveToFile(void)
{
    NF_ENTRY_DBG(("NFCOOKIES_SaveToFile"));
   
    CheckAndSaveCookies(); 
   
    NF_EXIT_DBG(("NFCOOKIES_SaveToFile"));
}

void NFCOOKIES_LoadFromFile(_in_ NF_ENGINE_DATA_TYPE_EFront app_ez_front)
{
    NF_ENTRY_DBG(("NFCOOKIES_LoadFromFile"));

    NF_ENGINE_API_Front_Cookies_loadFromFile(app_ez_front, (UBYTE*)NETFRONT_COOKIES_FILE_NAME);
    
    NF_EXIT_DBG(("NFCOOKIES_LoadFromFile"));
}

static void CheckAndSaveCookies(void)
{
    UBYTE  *engine_buffer                 = NULL;
    UBYTE  *flash_buffer                  = NULL;
    LONG    engine_buffer_length          = 0;
    LONG    flash_buffer_length           = 0;
    SHORT   buffer_length_difference      = 0;
    BOOLEAN is_flash_file_create          = FALSE;
    BOOLEAN is_engine_cookie_buffer_ready = FALSE; 
    BOOLEAN is_flash_cookie_buffer_ready  = FALSE; 

    
    if (NETFRONTCONFIG_IsPersistantCookie() == TRUE)
    {   
        is_flash_cookie_buffer_ready = GetFlashCookieBuffer(&flash_buffer, 
            &flash_buffer_length, &is_flash_file_create);

        if (is_flash_file_create == TRUE)
        {   
            NF_ENGINE_API_Front_Cookies_saveToFile(NetfrontEng_getEZFront(), 
                (UBYTE*)NETFRONT_COOKIES_FILE_NAME);
        }
        else
        {
            is_engine_cookie_buffer_ready = GetEngineCookieBuffer(&engine_buffer, &engine_buffer_length);

            if ((is_engine_cookie_buffer_ready == TRUE) && (is_flash_cookie_buffer_ready == TRUE))
            {  
                if ((flash_buffer != NULL) && (engine_buffer != NULL))
                {   
                    buffer_length_difference = (flash_buffer_length - engine_buffer_length);  

                    if (buffer_length_difference == 0)
                    {
                        if ((slim_memcmp(flash_buffer, engine_buffer, engine_buffer_length)) != 0)
                        {
                            NF_ENGINE_API_Front_Cookies_saveToFile(NetfrontEng_getEZFront(), 
                                (UBYTE*)NETFRONT_COOKIES_FILE_NAME); 
                        }
                        else
                        {
                            NF_DBG(("CheckAndSaveCookies: Same information present in buffers"));
                        }
                    }
                    else
                    {   
                        NF_ENGINE_API_Front_Cookies_saveToFile(NetfrontEng_getEZFront(),
                            (UBYTE*)NETFRONT_COOKIES_FILE_NAME); 
                    }
                }
            }
            else
            {
                NF_ENGINE_API_Front_Cookies_saveToFile(NetfrontEng_getEZFront(), 
                                (UBYTE*)NETFRONT_COOKIES_FILE_NAME);
            }
            
            if (engine_buffer != NULL)
            {      
                NFMEM_Free(engine_buffer);

                engine_buffer = NULL;
            }
            if (flash_buffer != NULL)
            {   
                NFMEM_Free(flash_buffer);

                flash_buffer = NULL;
            }
        }
    }
    else
    {  
        NF_DBG(("CheckAndSaveCookies: No persistent cookie"));
    }
}    

static BOOLEAN GetEngineCookieBuffer(_out_ UBYTE **cookie_buffer, _out_ LONG *engine_buffer_length)
{      
    BOOLEAN is_buffer_ready = FALSE;

    NF_ENGINE_API_saveCookiesToBuffer(NetfrontEng_getEZFront(), NULL, (slim_int *)engine_buffer_length); 

    if(*engine_buffer_length > 0)
    {   
        *cookie_buffer = (UBYTE*)NFMEM_Malloc((*engine_buffer_length) * sizeof(UBYTE));

        if(*cookie_buffer != NULL) 
        {  
            NF_ENGINE_API_saveCookiesToBuffer(NetfrontEng_getEZFront(), 
                *cookie_buffer, (slim_int *)engine_buffer_length); 

            is_buffer_ready = TRUE;
        }
        else
        {
            NF_ERROR_DBG(("GetEngineCookieBuffer: Memory allocation failed for size[%d]",
                ((*engine_buffer_length) * sizeof(UBYTE))));
        }
    }
    else
    {
        NF_DBG(("GetEngineCookieBuffer: No information present in engine cookie buffer"));
    }
    
    NF_DBG(("GetEngineCookieBuffer: buffer_ready[%d]", is_buffer_ready));
    return is_buffer_ready;
}

static BOOLEAN GetFlashCookieBuffer(_out_ UBYTE **flash_cookie_buffer, 
    _out_ LONG *flash_buffer_length, _out_ BOOLEAN *is_file_create)
{
    LONG   file_id          = FILE_OPEN_ERROR;
    LONG   file_size        = 0;
    BOOLEAN is_buffer_ready = FALSE;
    
    file_id = NFFILE_Open((slim_char *)NETFRONT_COOKIES_FILE_NAME, SLIM_STREAM_READ, NULL, NULL);

    if ((file_id != FILE_OPEN_ERROR) && (file_id != FILE_OPEN_ERROR_NOT_FOUND))
    {   
        *is_file_create = FALSE;

        file_size = NFFILE_GetSize(file_id);

        if (file_size > 0)
        {
            *flash_cookie_buffer = (UBYTE*)NFMEM_Malloc(file_size * sizeof(UBYTE));

            if (*flash_cookie_buffer != NULL)
            {
                *flash_buffer_length = NFFILE_Read(file_id, *flash_cookie_buffer, file_size);

                if (*flash_buffer_length == file_size)
                {
                    is_buffer_ready = TRUE;
                }
                else
                {
                    NF_ERROR_DBG(("GetFlashCookieBuffer: file size[%d], number of byter read into buffer[%d]",
                        file_size, flash_buffer_length));
                }    
            }
            else
            {
                NF_ERROR_DBG(("GetFlashCookieBuffer: Could not allocate memory to buffer of size[%d]", 
                    (file_size * sizeof(UBYTE))));
            }
        }
        else
        {
            NF_DBG(("GetFlashCookieBuffer: File is empty"));
        }

        NFFILE_Close(file_id);

        file_id = FILE_OPEN_ERROR;
    }
    else if (file_id == FILE_OPEN_ERROR_NOT_FOUND)
    {
        *is_file_create = TRUE;
    }
    else
    {
        NF_ERROR_DBG(("GetFlashCookieBuffer: File open error"));
    }
   
    NF_DBG(("GetFlashCookieBuffer: buffer_ready[%d]", is_buffer_ready));
    return is_buffer_ready;
}

