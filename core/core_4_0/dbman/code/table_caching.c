/*****************************************************************************
*  Copyright (c) 2001  : NDS
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  XTV Core
*  Task/Module Name    :  DB Manager: API
*  File Name           :  nit_bat_caching.c
*  Author              :  Akash R
*  Originated          :  01/04/13
*
*  Description         :  This file is used to write, retrieve & delete the 
*                         NIT & BAT tables to/from flash file system.
*
*
******************************************************************************/
#include "type.h"
#include "xtvtypes.h"
#include "ucos.h"

#include "device.h"
#include "hditype.h"
#include "hdisectn.h"
#ifdef CDI
#include "hdishim_demux.h"
#endif

#include "apitype.h"
#include "api_ffs.h"
#include "apixdbg.h"

#include "enqutils.h"
#include "dvb.h"
#include "coredbg.h"

#include "section.h"
#include "subtable.h"
#include "table.h"
#include "nit_st.h"
#include "bat_st.h"

#define NIT_FLASH_FILENAME "nit_table.bin"
#define BAT_FLASH_FILENAME "bat_table.bin"

#define ADD_SECTION_FROM_FLASH_TO_SUBTABLE(a,b,c)   \
{                                                   \
    if ( a == NIT )                                 \
    {                                               \
        AddSectionNIT(b,c);                         \
    }                                               \
    else if ( a == BAT )                            \
    {                                               \
        AddSectionBAT(b,c);                         \
    }                                               \
}

typedef enum _TABLE_CACHE_READ_STATUS_
{
    TABLE_CACHE_READ_STATUS_NONE                        = 0X00,
    TABLE_CACHE_READ_STATUS_NO_FILE_IN_FLASH            = 0X01,
    TABLE_CACHE_READ_STATUS_FULL_DATA_AVAILABLE         = 0X02,
    TABLE_CACHE_READ_STATUS_PARTIAL_DATA_AVAILABLE      = 0X03,    
    TABLE_CACHE_READ_STATUS_MEMORY_UNAVAILABLE          = 0X04,
    TABLE_CACHE_READ_STATUS_DATA_MISMATCH_IN_FLASH      = 0X81,
    TABLE_CACHE_READ_STATUS_FLASH_READ_ERROR            = 0X82,
    TABLE_CACHE_READ_STATUS_FLASH_CORRUPTED             = 0X83,
    TABLE_CACHE_READ_STATUS_CRC_FAILED                  = 0X84,
    TABLE_CACHE_READ_STATUS_INVALID                     = 0XFF
} TABLE_CACHE_READ_STATUS;

extern FFS_ERROR COREFFS_Close(const ULONG file_id);
extern FFS_ERROR COREFFS_Delete(const UBYTE *filename);
extern FFS_ERROR COREFFS_Open( const UBYTE *filename,OPEN_MODE open_mode, 
                               const ULONG file_size, const BOOLEAN create,  
                               ULONG *file_id, const ULONG open_flag);
extern FFS_ERROR COREFFS_Write( const ULONG file_id, const ULONG offset,
                                const UBYTE *data, const ULONG length,
                                const ULONG write_flag);
extern FFS_ERROR COREFFS_Read( const ULONG file_id, const ULONG offset,
                               UBYTE *data,  ULONG * length);

static char* Table_GetFlashFilename(TABLE_TYPE a)
{
    if ( a == NIT )
    {
        return NIT_FLASH_FILENAME;
    }
    else if ( a == BAT )
    {
        return BAT_FLASH_FILENAME;
    }
    else
    {
        return NULL;
    }
}

void Table_DeleteFromFlash( TABLE_TYPE type )
{
    FFS_ERROR ffs_value = FFS_ERR_OK;

    ffs_value = COREFFS_Delete(((UBYTE*)Table_GetFlashFilename(type)));

    ffs_value = ffs_value;
        
    NIT_BAT_CACHING_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "Table_DeleteFromFlash", 
                          "type:%d, ffs_value:%d", type, ffs_value ));
}

STATUS Table_WriteToFlash( SUB_TABLE* sub_table, TABLE_TYPE type, ULONG size )
{
    STATUS ret_stat = NOT_OK;
    SECTION* section_ptr = NULL;
    UBYTE* section_data = NULL;
    USHORT section_length = 0;
    ULONG write_offset = 0;
    FFS_ERROR ffs_status = FFS_ERR_NOT_SUPPORTED;
    ULONG file_id; /* O/P param; no assignment required */
    UBYTE debug_count = 0;  /* used only for debug purpose */

    ffs_status = COREFFS_Open( ((UBYTE*)Table_GetFlashFilename(type)), O_WRONLY, 
                               size, TRUE, &file_id, ((ULONG)TRUE) );

    section_ptr = (*sub_table->class->GetFirstSection)(sub_table);
    
    if ( ffs_status == FFS_ERR_OK )
    {
        do
        {
            section_data    = (*section_ptr->class->GetSectionData)(section_ptr);
            section_length  = GET_SECTION_LENGTH(section_data) + 3;
            /* +3 to compensate for table_id & the section_length fields */
            
            ffs_status = COREFFS_Write( file_id, write_offset, section_data,
                                        section_length, ((ULONG)TRUE) );
            if ( ffs_status != FFS_ERR_OK ) 
            {
                break;
            }
            
            section_ptr = (*section_ptr->class->GetNextSection)(section_ptr);

            write_offset += section_length;
            section_length = 0; /* reset it for the next loop, safety sake. */
            debug_count++;
        } while ( section_ptr != NULL );

        debug_count = debug_count;
        
        NIT_BAT_CACHING_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "Table_WriteToFlash",
                              "ffs_status:%d, Loop Run:%d", ffs_status,debug_count ));

        COREFFS_Close(file_id);
    }

    ret_stat = ( ( ffs_status == FFS_ERR_OK ) ? OK : NOT_OK );

    return ( ret_stat );
}


STATUS Table_ReadFromFlash( SUB_TABLE* sub_table, TABLE_TYPE type, 
                            USHORT* reqd_bat_nit_id, UBYTE* version_num )
{
    FFS_ERROR ffs_status = FFS_ERR_NOT_SUPPORTED;
    ULONG total_mem_required = 0, read_offset = 0;
    ULONG file_id; /* O/P param; no assignment required */
    UBYTE sec_header_data[12];
    ULONG length = 12;
    ULONG section_length = 0;
    UBYTE* sec_ptr = NULL;
    SECTION* section = NULL;
    HDI_STATUS hdi_status = NOT_OK;
    UBYTE sec_num = 0, last_sec_num = 0, sec_ver_num = 0xFF;
    USHORT bat_nit_id = 0;
    UBYTE debug_count = 0;  /* used only for debug purpose */
    TABLE_CACHE_READ_STATUS read_state = TABLE_CACHE_READ_STATUS_INVALID;
    STATUS ret_stat = NOT_OK;
    /* The value of this variable:read_state will give the flow of the code. 
     * Also, if MSB is set, it indicates the flash file must be deleted.
     * i.e., the value will be 80+.
     */

    NIT_BAT_CACHING_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "Table_ReadFromFlash",
                          "type:%d; id:%d", type, *reqd_bat_nit_id));
    
    ffs_status = COREFFS_Open( ((UBYTE*)Table_GetFlashFilename(type)), O_RDONLY, 
                               total_mem_required, FALSE, &file_id, (ULONG)TRUE );

    if ( ffs_status == FFS_ERR_OK )
    {
        do
        {
            length = 12;    /* Read the header first */
            ffs_status = COREFFS_Read(file_id, read_offset, &(sec_header_data[0]), &length);

            if ( ffs_status != FFS_ERR_OK )
            {
                read_state = TABLE_CACHE_READ_STATUS_FLASH_READ_ERROR;
                break;
            }

            bat_nit_id = GET_TID_EXTENSION_1(sec_header_data);

            if ( ( type == BAT ) && ( bat_nit_id != *reqd_bat_nit_id ) )
            {
                read_state = TABLE_CACHE_READ_STATUS_DATA_MISMATCH_IN_FLASH;
                break;
            }

            section_length  = GET_SECTION_LENGTH(sec_header_data) + 3;
            last_sec_num    = GET_LAST_SECTION_NUMBER(sec_header_data);
            sec_num         = GET_SECTION_NUMBER(sec_header_data);
            sec_ver_num     = GET_VERSION_NUMBER( sec_header_data );

            hdi_status = COREGetSectionBuffer(section_length, &sec_ptr, ((TAG*)&section));

            if ( hdi_status != OK )
            {
                read_state = TABLE_CACHE_READ_STATUS_MEMORY_UNAVAILABLE;
                break;
            }

            ffs_status = COREFFS_Read(file_id, read_offset, sec_ptr, &section_length);
            
            if ( hdi_status != OK )
            {
                COREFreeSectionBuffer(section);                
                read_state = TABLE_CACHE_READ_STATUS_FLASH_READ_ERROR;
                break;
            }

            if ( ( GET_SECTION_LENGTH(sec_header_data) + 3 ) != section_length )
            {   /* some problem in flash, not getting the required number of bytes */
                COREFreeSectionBuffer(section);                
                read_state = TABLE_CACHE_READ_STATUS_FLASH_CORRUPTED;
                break;
            }

            /* TestCrcOk is modified for this feature: FEATURE_NIT_BAT_CACHING.
             * To make use of the existing function. By passing FALSE as 3rd param,
             * you are forcing the function to do a software CRC check without
             * validating the xconnection. */

            if (!((*section->class->TestCrcOk)(section,XCONNECTION_INVALID,FALSE)))
            {   /* CRC failed */
                COREFreeSectionBuffer(section);                
                read_state = TABLE_CACHE_READ_STATUS_CRC_FAILED;
                break;
            }

            ADD_SECTION_FROM_FLASH_TO_SUBTABLE(type, sub_table, section );
            
            read_offset += section_length;
            section_length = 0; /* reset it for the next loop, safety sake. */
            sec_ptr = NULL; /* reset it for the next loop, safety sake. */
            section = NULL; /* reset it for the next loop, safety sake. */
            debug_count++;
        } while( sec_num < last_sec_num );

        COREFFS_Close(file_id);

        if ( ( read_state >= TABLE_CACHE_READ_STATUS_DATA_MISMATCH_IN_FLASH ) &&
             ( read_state < TABLE_CACHE_READ_STATUS_INVALID ) )
        {
            COREFFS_Delete(((UBYTE*)Table_GetFlashFilename(type)));
            ret_stat = NOT_OK;
        }
        
        if ( ( sec_num != last_sec_num ) &&
             ( read_state == TABLE_CACHE_READ_STATUS_INVALID) )
        {
            read_state = TABLE_CACHE_READ_STATUS_PARTIAL_DATA_AVAILABLE;
            ret_stat = OK;
        }
        else if ( read_state == TABLE_CACHE_READ_STATUS_INVALID)
        {
            read_state = TABLE_CACHE_READ_STATUS_FULL_DATA_AVAILABLE;
            ret_stat = OK;
        }

        *reqd_bat_nit_id = bat_nit_id;
        *version_num = sec_ver_num;
    }
    else
    {
       read_state = TABLE_CACHE_READ_STATUS_NO_FILE_IN_FLASH;
    }

    debug_count = debug_count;
    
    NIT_BAT_CACHING_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "Table_ReadFromFlash",
                          "read_state:%d, debug_count:%d;read_offset:%d", 
                          read_state, debug_count,read_offset ));

    return ( ret_stat );
}

