/* System include */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <sys/errno.h>
#include <unistd.h>
/* General Includes */
#include "type.h"
/* API Include */
#include "apitype.h"
/* Verifier Include */
#include "drm_flash.h"
#include "pal_common.h"
#include "pal_nv_mem.h"

/* DRM Flash Area Type */
typedef enum
{
  DRM_FLASH_AREA_TYPE         = 0,
  DRM_FLASH_AREA_TYPE_LAST    = 0xFF
} DRM_FLASH_COMPONENT_AREA_TYPE;

/* Static functions declaration */
static BOOLEAN IsValidDRMAreaType(int partition_handle);
static DRM_FLASH_COMPONENT_AREA_TYPE ConvertDRMAreaTypeToFlashAreaType(int drm_area_type);
static int InitialiseDRMFileWithDefaultValues(LONG fd, ULONG partition_size, UBYTE value);

extern void CaInfo(const char *msg_str, ...);

static DRM_FILE_INFO component_file_info[DRM_MAX_NUM_OF_COMPONENTS] =
{
    {0, -1}
};

/**************************************************************************************************
 *
 *  Function Name : IsValidDRMAreaType
 *  Description   : This function validates the specified NVRAM area type
 *
 *  Arguments In  : partition_handle => NVRAM area type
 *
 *  Returns       : TRUE       Success
 *                      FALSE      Failed
 *
 *************************************************************************************************/
static BOOLEAN IsValidDRMAreaType(int partition_handle)
{
    BOOLEAN area_type_status = TRUE;

#ifdef CA_DEBUG
    CaInfo("IsValidDRMAreaType: Entry: partition_handle=%d \n",partition_handle);
#endif  
    
    switch(partition_handle)
    {
        case PAL_NV_PARTITION_TYPE_DRM_INFO:
            break;
        default:
            area_type_status = FALSE;
            break;
    }

#ifdef CA_DEBUG
    CaInfo("IsValidDRMAreaType:  :   area_type_status=%d\n" ,area_type_status);
#endif  
    
    return (area_type_status);
}

/**************************************************************************************************
 *
 *  Function Name : ConvertDRMAreaTypeToFlashAreaType
 *  Description   : This function converts NVRAM area type to Flash area type
 *
 *  Arguments In  : nvram_area_type => NVRAM area type
 *
 *  Returns       : flash area type
 *                  
 *
 *************************************************************************************************/
static DRM_FLASH_COMPONENT_AREA_TYPE ConvertDRMAreaTypeToFlashAreaType(int drm_area_type)
{
    DRM_FLASH_COMPONENT_AREA_TYPE flash_area_type=DRM_FLASH_AREA_TYPE_LAST;
    
    switch(drm_area_type)
    {
        case PAL_NV_PARTITION_TYPE_DRM_INFO:
            flash_area_type = DRM_FLASH_AREA_TYPE;
            break;
        default:
            break;
    }
    
    return (flash_area_type);
}

/**************************************************************************************************
 *
 *  Function Name : InitialiseDRMFileWithDefaultValues
 *  Description   : This function initializes the file with default value (0XFF).
 *                  
 *
 *  Arguments In  : fd      => file descriptor
 *                : size    => file zise
 *                : value   => FF
 *
 *  Returns       : PAL_STATUS_OK          Success
 *                      PAL_STATUS_FAIL      Failed
 *
 *************************************************************************************************/
static int InitialiseDRMFileWithDefaultValues(LONG fd, ULONG size, UBYTE value)
{
    
    UBYTE write_buffer[DRM_MAX_BUFFER_SIZE];
    ULONG number_of_bytes_written = 0;
    ULONG offset                  = 0;
    int status                 = PAL_STATUS_OK;

#ifdef CA_DEBUG 
    CaInfo("InitialiseDRMFileWithDefaultValues::ENTRY\n");
#endif

    do
    {
        if( fd >= 0 )
        {
            memset(&write_buffer[0], value, DRM_MAX_BUFFER_SIZE);
            offset = DRM_FLASH_SEEK(fd, DRM_FILE_BASE_OFFSET, SEEK_SET);
            if( offset != DRM_FILE_BASE_OFFSET )
            {
                status = PAL_STATUS_FAIL;
                break;
            }
#ifdef CA_DEBUG             
            CaInfo("InitialiseDRMFileWithDefaultValues::actual_size [%d]\n", size);
#endif          
            while( size/DRM_MAX_BUFFER_SIZE )
            {
                size-= DRM_MAX_BUFFER_SIZE;
                number_of_bytes_written = DRM_FLASH_WRITE(fd, &write_buffer[0], DRM_MAX_BUFFER_SIZE);
                if( number_of_bytes_written != DRM_MAX_BUFFER_SIZE )
                {
                    status = PAL_STATUS_FAIL;
                    break;
                }
#ifdef CA_DEBUG                 
            CaInfo("Remaining size [%d]\n", size/1024);
#endif              
            }
        
            if( (size > 0) && (PAL_STATUS_OK == status) )
            {
#ifdef CA_DEBUG             
                CaInfo(" InitialiseDRMFileWithDefaultValues:: Remaining Bytes size = [%d]\n", size);
#endif              
                number_of_bytes_written = DRM_FLASH_WRITE(fd, &write_buffer[0], size);
                if( number_of_bytes_written != size )
                {
                   status = PAL_STATUS_FAIL;
                }
            }
        }
    } while(FALSE);
#ifdef CA_DEBUG     
    CaInfo("InitialiseDRMFileWithDefaultValues status [%d]\n", status);
#endif  
    
    return (status);
}


/**************************************************************************************************
 *
 *  Function Name : PAL_NV_OpenPartition
 *  Description   : This function creates the file for the specified partition type in the flash, 
 *                  if file doesn't exists. If file already exists, then it just open the file and stores the   
 *                  file descriptor in global cache.
 *
 *  Arguments In  : partition_type => File name suffix
 *                : partition_size            => NVRAM area size
 *
 *  Returns       : PAL_STATUS_OK               Success
*             PAL_STATUS_INVALID_PARAMETER  Parameter Error 
 *                      PAL_STATUS_FAIL      Failed
 *
 *************************************************************************************************/
int32_t PAL_NV_OpenPartition ( uint32_t        partition_size,
                               int32_t         partition_type,
                               uint32_t        partition_flags,
                               uint32_t        *p_partition_handle )

{
    int status          = PAL_STATUS_FAIL;
    LONG fd             = -1;
    UBYTE directory_name[DRM_MAX_FILE_NAME_LENGTH];
    UBYTE file_name[DRM_MAX_FILE_NAME_LENGTH];
    DRM_FLASH_COMPONENT_AREA_TYPE flash_area_type;

#ifdef CA_DEBUG 
    CaInfo("PAL_NV_OpenPartition area_type [%d] partition_size[%d]:: p_partition_handle = %u Entry\n", partition_type, partition_size ,p_partition_handle);
#endif

    do
    {
        if( (!IsValidDRMAreaType(partition_type)) || (partition_size == 0) || (NULL == p_partition_handle))
        {
            status = PAL_STATUS_INVALID_PARAMETER;
#ifdef CA_DEBUG        
            CaInfo("PAL_NV_OpenPartition: PAL_STATUS_INVALID_PARAMETER\n" );
#endif          
            break;
        }
        
        flash_area_type = ConvertDRMAreaTypeToFlashAreaType(partition_type);

        /* Directory name validation */
        if( strlen(DRM_DIRECTORY_NAME) >= (DRM_MAX_FILE_NAME_LENGTH - strlen(FLASH_FILE_BASE_PATH)) )
        {
            break;
        }
        
        /* directory name */
        sprintf((char *)directory_name, "%s%s", FLASH_FILE_BASE_PATH, DRM_DIRECTORY_NAME);

#ifdef CA_DEBUG        
        CaInfo("PAL_NV_OpenPartition: directory_name=%s ::Entry\n",directory_name );
#endif
        /* Create Directory */
        if (DRM_FLASH_MKDIR((const char *)directory_name, S_IRWXU) < 0)
        {
            if (errno == EEXIST)
            {
#ifdef CA_DEBUG
            CaInfo("Directory already exist:  \n" );
#endif 
            }
            else
            {
#ifdef CA_DEBUG
                CaInfo("PAL_NV_OpenPartition: mkdir Error\n");
#endif          
                break;
            }
        }
        else
        {
#ifdef CA_DEBUG         
        CaInfo("Directory created successfully\n");
#endif
        }
        
        /* File name validation */
        if( (strlen((const char *)directory_name) + strlen("file_") + strlen(".bin") + DRM_FLASH_AREA_TYPE_LENGTH) >= (DRM_MAX_FILE_NAME_LENGTH - strlen(FLASH_FILE_BASE_PATH)) )
        {
            break;
        }
        
        sprintf( (char *)file_name, "%s%s%d%s", directory_name, "file_", flash_area_type, ".bin");

#ifdef CA_DEBUG     
        CaInfo(" PAL_NV_OpenPartition: file_name[%s] file_name_length[%d] file_size [%d]\n", file_name, strlen(file_name),component_file_info[flash_area_type].file_size );
#endif      
                 
        /* Need to create file with exclusive flag, If file already exists then open will return error and later we shall open the file W/O EXCL flag */
        fd = DRM_FLASH_OPEN((char *)file_name, (O_CREAT | O_EXCL | O_SYNC | O_RDWR),S_IRWXU);
        if( fd < 0 )
        {
            if( errno == EEXIST )
            {
#ifdef CA_DEBUG
                /* File already exists, open the file to query the file handle */
                CaInfo("PAL_NV_OpenPartition::File already exists\n" );
#endif
                fd = DRM_FLASH_OPEN((char *)file_name, (O_SYNC | O_RDWR));
                if( fd >= 0 )
                {
                    status = PAL_STATUS_OK; 
                }
            }
            else
            {
#ifdef CA_DEBUG
                CaInfo("PAL_NV_OpenPartition: open Error\n");
#endif
                break;
            }
        }
        else
        {
#ifdef CA_DEBUG     
            CaInfo("File created FD=[%d] \n",fd);
#endif          
            status = InitialiseDRMFileWithDefaultValues(fd, partition_size, 0xFF);
        }
        
        if(PAL_STATUS_OK == status) 
        {
            component_file_info[flash_area_type].file_descriptor = fd;
            component_file_info[flash_area_type].file_size       = partition_size;
            *p_partition_handle = partition_type;
        }
    } while (FALSE);

#ifdef CA_DEBUG     
    CaInfo("PAL_NV_OpenPartition status = [%d]  ::Exit\n", status );
#endif  
    
    return (status);
}

/**************************************************************************************************
 *
 *  Function Name : PAL_NV_WriteData
 *  Description   : This function writes the specified data at the specified offest into the flash file.
 *
 *  Arguments In  : partition_type => File name suffix
 *                : offset          => file offset
 *                : length          => length of the data to be write
 *                : write_buffer    => data buffer pointer
 *
 *  Returns       : PAL_STATUS_OK               Success
*             PAL_STATUS_INVALID_PARAMETER  Parameter Error 
 *                      PAL_STATUS_FAIL      Failed
 *
 *************************************************************************************************/
int32_t PAL_NV_WriteData ( uint32_t        partition_handle,
                           uint32_t        length,
                           uint32_t        offset,
                           uint8_t         *p_data )


{
    int status             = PAL_STATUS_FAIL;
    ULONG  no_of_bytes_written = 0;
    ULONG  write_offset        = 0;
    DRM_FLASH_COMPONENT_AREA_TYPE flash_area_type;

#ifdef CA_DEBUG     
    CaInfo("PAL_NV_WriteData area_type [%d] length[%d] offset[%d]::  Entry\n", partition_handle, length, offset);
#endif
    
    do
    {
        if( (!IsValidDRMAreaType(partition_handle)) || (length == 0) || (NULL == p_data) )
        {
            status = PAL_STATUS_INVALID_PARAMETER;
            break;
        }
    
        flash_area_type = ConvertDRMAreaTypeToFlashAreaType(partition_handle);

        if( component_file_info[flash_area_type].file_descriptor < 0 )
        {
            break;
        }
        
        if( (offset + length) > component_file_info[flash_area_type].file_size )
        {
            status = PAL_STATUS_INVALID_PARAMETER;
            break;
        }

        /* seek to the correct offset */
        write_offset = DRM_FLASH_SEEK(component_file_info[flash_area_type].file_descriptor, offset, SEEK_SET);
    
        if (write_offset != offset)
        {
            break;
        }
    
        no_of_bytes_written = DRM_FLASH_WRITE(component_file_info[flash_area_type].file_descriptor, p_data, length);

        if (no_of_bytes_written != length)
        {
#ifdef CA_DEBUG
            CaInfo("PAL_NV_OpenPartition: write Error\n");
#endif
            break;
        }
        else
        {
#ifdef CA_DEBUG
            CaInfo("PAL_NV_WriteData:: Write successfull \n");
#endif
            status = PAL_STATUS_OK;
        }
    } while(FALSE);

#ifdef CA_DEBUG     
    CaInfo("PAL_NV_WriteData::Status [%d]\n", status);
#endif  
    return (status);
}

/**************************************************************************************************
 *
 *  Function Name : PAL_NV_ReadData
 *  Description   : This function reads the data from the specified offest.
 *
 *  Arguments In  : partition_type => File name suffix
 *                : offset          => file offset
 *                : length          => length of the data to be read
 *                : p_data     => read buffer pointer
 *
 *  Returns       : PAL_STATUS_OK               Success
*             PAL_STATUS_INVALID_PARAMETER  Parameter Error 
 *                      PAL_STATUS_FAIL      Failed
 *
 *************************************************************************************************/
int32_t PAL_NV_ReadData ( uint32_t    partition_handle,
                          uint32_t    length,
                          uint32_t    offset,
                          uint8_t     *p_data )

{
    int status             = PAL_STATUS_FAIL;
    ULONG no_of_bytes_read    = 0;
    ULONG read_offset         = 0;
    DRM_FLASH_COMPONENT_AREA_TYPE flash_area_type;

#ifdef CA_DEBUG     
    CaInfo("PAL_NV_ReadData area_type [%d] length[%d] offset[%d]::Entry\n", partition_handle, length, offset);
#endif 
    
    do 
    {   
        if( (!IsValidDRMAreaType(partition_handle)) || (length == 0) || (NULL == p_data) )
        {
            status = PAL_STATUS_INVALID_PARAMETER;
            break;
        }
        
        flash_area_type = ConvertDRMAreaTypeToFlashAreaType(partition_handle);

        if( component_file_info[flash_area_type].file_descriptor < 0 )
        {
            break;
        }
        
        if( (offset + length) > component_file_info[flash_area_type].file_size )
        {
            status = PAL_STATUS_INVALID_PARAMETER;
            break;
        }
        
        /* Seek to the correct offset */
        read_offset = DRM_FLASH_SEEK(component_file_info[flash_area_type].file_descriptor, offset, SEEK_SET);
        
        if (read_offset != offset)
        {
            break;
        }
        
        no_of_bytes_read = DRM_FLASH_READ(component_file_info[flash_area_type].file_descriptor, p_data, length);
        
        if (no_of_bytes_read != length)
        {
#ifdef CA_DEBUG
            CaInfo("PAL_NV_OpenPartition: read Error\n");
#endif      
            break;
        }
        else
        {
            status = PAL_STATUS_OK;
#ifdef CA_DEBUG             
            CaInfo("PAL_NV_ReadData:: Read successfull\n");
#endif          
        }
    } while (FALSE);    

#ifdef CA_DEBUG     
    CaInfo("PAL_NV_ReadData::Status [%d] \n", status );
#endif  
    return (status);
}

/**************************************************************************************************
 *
 *  Function Name : Verifier_CloseFlashFile
 *  Description   : This function close the flash file
 *
 *  Arguments In  : partition_type => File name suffix
 *
 *  Returns       : PAL_STATUS_OK               Success
*             PAL_STATUS_INVALID_PARAMETER  Parameter Error 
 *                      PAL_STATUS_FAIL      Failed
 *
 *************************************************************************************************/
int32_t PAL_NV_ClosePartition ( uint32_t partition_handle )

{
    int status = PAL_STATUS_FAIL;
    DRM_FLASH_COMPONENT_AREA_TYPE flash_area_type;
    LONG close_status = -1;

#ifdef CA_DEBUG     
    CaInfo("PAL_NV_ClosePartition area_type [%d]:: Entry\n", partition_handle);
#endif
    
    do
    {
        if( !IsValidDRMAreaType(partition_handle) )
        {
            status = PAL_STATUS_INVALID_PARAMETER;
            break;
        }
        
        flash_area_type = ConvertDRMAreaTypeToFlashAreaType(partition_handle);

        if( component_file_info[flash_area_type].file_descriptor >= 0 )
        {
            close_status = DRM_FLASH_CLOSE(component_file_info[flash_area_type].file_descriptor);
            component_file_info[flash_area_type].file_descriptor = -1;
        }
        
        if( close_status >= 0 )
        {
            status = PAL_STATUS_OK;
        }
    } while(FALSE);

#ifdef CA_DEBUG     
    CaInfo("PAL_NV_ClosePartition::status [%d] \n", status);
#endif
    return( status );
}
