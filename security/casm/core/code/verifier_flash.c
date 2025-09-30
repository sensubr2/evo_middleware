/* Systtem include */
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
#include "apinvram.h"
/* Verifier Include */
#include "verifier_flash.h"

/* FLash File Info */
typedef struct file_info
{
  ULONG file_size;
  LONG  file_descriptor;
} FILE_INFO;

extern void CaInfo(const char *msg_str, ...);

/* Static functions declaration */
static BOOLEAN IsValidNvramAreaType(NVRAM_AREA_TYPE nvram_area_type);
static FLASH_COMPONENT_AREA_TYPE ConvertNvramAreaTypeToFlashAreaType(NVRAM_AREA_TYPE nvram_area_type);
static STATUS InitialiseFileWithDefaultValues(LONG fd, ULONG size, UBYTE value);

static FILE_INFO component_file_info[MAX_NUM_OF_COMPONENTS] =
{
    {0, -1},
    {0, -1},
    {0, -1},
    {0, -1},
    {0, -1},
    {0, -1}
};

/**************************************************************************************************
 *
 *  Function Name : IsValidNvramAreaType
 *  Description   : This function validates the specified NVRAM area type
 *
 *  Arguments In  : nvram_area_type => NVRAM area type
 *
 *  Returns       : OK          Success
 *                  NOT_OK      Failed
 *
 *************************************************************************************************/
static BOOLEAN IsValidNvramAreaType(NVRAM_AREA_TYPE nvram_area_type)
{
    BOOLEAN area_type_status = TRUE;
    	
    switch(nvram_area_type)
    {
        case CA_AREA_NVRAM:
        case EMAIL_AREA_NVRAM:
        case CHAINING_AREA_NVRAM:
        case IVG_AREA_NVRAM:
        case XTV_AREA_NVRAM:
        case VGS_AREA_NVRAM:
            break;
        default:
            area_type_status = FALSE;
            break;
    }
    	
    return (area_type_status);
}

/**************************************************************************************************
 *
 *  Function Name : ConvertNvramAreaTypeToFlashAreaType
 *  Description   : This function converts NVRAM area type to Flash area type
 *
 *  Arguments In  : nvram_area_type => NVRAM area type
 *
 *  Returns       : flash area type
 *                  
 *
 *************************************************************************************************/
static FLASH_COMPONENT_AREA_TYPE ConvertNvramAreaTypeToFlashAreaType(NVRAM_AREA_TYPE nvram_area_type)
{
    FLASH_COMPONENT_AREA_TYPE flash_area_type = FLASH_AREA_TYPE_LAST;
    	
    switch(nvram_area_type)
    {
        case CA_AREA_NVRAM:
            flash_area_type = CA_FLASH_AREA_TYPE;
            break;
        case EMAIL_AREA_NVRAM:
            flash_area_type = EMAIL_FLASH_AREA_TYPE;
            break;
        case CHAINING_AREA_NVRAM:
            flash_area_type = CHAINING_FLASH_AREA_TYPE;
            break;
        case IVG_AREA_NVRAM:
            flash_area_type = IVG_FLASH_AREA_TYPE;
            break;
        case XTV_AREA_NVRAM:
            flash_area_type = XTV_FLASH_AREA_TYPE;
            break;
        case VGS_AREA_NVRAM:
            flash_area_type = VGS_FLASH_AREA_TYPE;
            break;
        default:
            break;
    }
    
    return (flash_area_type);
}

/**************************************************************************************************
 *
 *  Function Name : InitialiseFileWithDefaultValues
 *  Description   : This function initializes the file with default value (0XFF).
 *                  
 *
 *  Arguments In  : fd      => file descriptor
 *                : size    => file zise
 *                : value   => FF
 *
 *  Returns       : OK          Success
 *                  NOT_OK      Failed
 *
 *************************************************************************************************/
static STATUS InitialiseFileWithDefaultValues(LONG fd, ULONG size, UBYTE value)
{
    
    UBYTE write_buffer[MAX_BUFFER_SIZE];
    ULONG number_of_bytes_written = 0;
    ULONG offset                  = 0;
    STATUS status                 = OK;
#ifdef CA_DEBUG
    CaInfo("InitialiseFileWithDefaultValues::ENTRY\n");
#endif
    do
    {
        if( fd >= 0 )
        {
            memset(&write_buffer[0], value, MAX_BUFFER_SIZE);
            offset = lseek(fd, FILE_BASE_OFFSET, SEEK_SET);
            if( offset != FILE_BASE_OFFSET )
            {
                status = NOT_OK;
                break;
            }
#ifdef CA_DEBUG
            CaInfo(" InitialiseFileWithDefaultValues::actual_size [%d]\n", size);
#endif
            while( size/MAX_BUFFER_SIZE )
            {
                size-= MAX_BUFFER_SIZE;
                number_of_bytes_written = write(fd, &write_buffer[0], MAX_BUFFER_SIZE);
                if( number_of_bytes_written != MAX_BUFFER_SIZE )
                {
                    status = NOT_OK;
                    break;
                }
#ifdef CA_DEBUG
                CaInfo("Remaining size [%d]\n", size/1024);
#endif
            }
            
            if( (size > 0) && (status == OK) )
            {
#ifdef CA_DEBUG
                CaInfo(" InitialiseFileWithDefaultValues:: Remaining Bytes size = [%d]\n", size);
#endif
				
                number_of_bytes_written = write(fd, &write_buffer[0], size);
                if( number_of_bytes_written != size )
                {
                   status = NOT_OK;
                }
            }
        }
    } while(FALSE);
#ifdef CA_DEBUG
    CaInfo("InitialiseFileWithDefaultValues status [%d]\n", status);
    CaInfo("InitialiseFileWithDefaultValues::EXIT\n");
#endif
    return (status);
}


/**************************************************************************************************
 *
 *  Function Name : Verifier_CreateFlashFile
 *  Description   : This function creates the file for the specified area type in the flash, if file doesn't exists.
 *                  If file already exists, then it just open the file and stores the file descriptor in global cache.
 *
 *  Arguments In  : nvram_area_type => File name suffix
 *                : size            => NVRAM area size
 *
 *  Returns       : OK          Success
 *                  NOT_OK      Failed
 *
 *************************************************************************************************/
STATUS Verifier_CreateFlashFile(NVRAM_AREA_TYPE nvram_area_type, ULONG size)
{
    STATUS status       = NOT_OK;
    LONG fd             = -1;
    UBYTE directory_name[MAX_FILE_NAME_LENGTH];
    UBYTE file_name[MAX_FILE_NAME_LENGTH];
    FLASH_COMPONENT_AREA_TYPE flash_area_type;
#ifdef CA_DEBUG
    CaInfo("Verifier_CreateFlashFile area_type [%d] size[%d]::Entry\n", nvram_area_type, size);
#endif
    do
    {
        if( (!IsValidNvramAreaType(nvram_area_type)) ||
            (size == 0) )
        {
            break;
        }
		
        flash_area_type = ConvertNvramAreaTypeToFlashAreaType(nvram_area_type);

        /* Directory name validation */
        if( strlen(DIRECTORY_NAME) >= (MAX_FILE_NAME_LENGTH - strlen(FLASH_FILE_BASE_PATH)) )
        {
            break;
        }

        /* directory name */
        sprintf((char*)directory_name, "%s%s", FLASH_FILE_BASE_PATH, DIRECTORY_NAME);
        
        /* Create Directory */
        if (mkdir((const char*)directory_name, S_IRWXU) < 0)
        {
            if (errno == EEXIST)
            {
#ifdef CA_DEBUG
                CaInfo("Directory already exist\n");
#endif
            }
            else
            {
                perror("mkdir");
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
        if( (strlen((const char*)directory_name) + strlen("file_") + strlen(".bin") + FLASH_AREA_TYPE_LEGTH) >=
            (MAX_FILE_NAME_LENGTH - strlen(FLASH_FILE_BASE_PATH)) )
        {
            break;
        }
        		
        sprintf((char*)file_name, "%s%s%d%s", directory_name, "file_", flash_area_type, ".bin");
#ifdef CA_DEBUG
        CaInfo(" Verifier_CreateFlashFile file_name[%s] file_name_length[%d] file_size [%d]\n", file_name, strlen((const char*)file_name),
                 component_file_info[flash_area_type].file_size );
#endif
        /* Need to create file with exclusive flag, If file already exists then open will return error and
                   later we shall open the file W/O EXCL flag */
        fd = open((char*)file_name, (O_CREAT | O_EXCL | O_SYNC | O_RDWR), S_IRWXU);
        if( fd < 0 )
        {
            if( errno == EEXIST )
            {
                /* File already exists, open the file to query the file handle */
#ifdef CA_DEBUG
				CaInfo("Verifier_CreateFlashFile::File already exists \n");
#endif
                fd = open((char*)file_name, (O_SYNC | O_RDWR));
                if( fd >= 0 )
                {
                    status = OK;	
                }
            }
            else
            {
                perror("open");
                break;
            }
        }
        else
        {
#ifdef CA_DEBUG
            CaInfo("File created [%d]\n", fd);
#endif
            status = InitialiseFileWithDefaultValues(fd, size, 0xFF);
        }
        		
        if( status == OK ) 
        {
            component_file_info[flash_area_type].file_descriptor = fd;
            component_file_info[flash_area_type].file_size       = size;
        }
    } while (FALSE);
#ifdef CA_DEBUG
    CaInfo("Verifier_CreateFlashFile status = [%d]::Exit\n", status);
#endif
    return (status);
}

/**************************************************************************************************
 *
 *  Function Name : Verifier_WriteFlashFile
 *  Description   : This function writes the specified data at the specified offest into the flash file.
 *
 *  Arguments In  : nvram_area_type => File name suffix
 *                : offset          => file offset
 *                : length          => length of the data to be write
 *                : write_buffer    => data buffer pointer
 *
 *  Returns       : OK          Success
 *                  NOT_OK      Failed
 *
 *************************************************************************************************/
STATUS Verifier_WriteFlashFile(NVRAM_AREA_TYPE nvram_area_type, ULONG offset, ULONG length, UBYTE *write_buffer)
{
    STATUS status             = NOT_OK;
    ULONG  no_of_bytes_written = 0;
    ULONG  write_offset        = 0;
    FLASH_COMPONENT_AREA_TYPE flash_area_type;
#ifdef CA_DEBUG
    CaInfo("Verifier_WriteFlashFile area_type [%d]::Entry\n", nvram_area_type);
#endif
    do
    {
        if( (!IsValidNvramAreaType(nvram_area_type)) ||
            (length == 0) ||
            (write_buffer == NULL) )
        {
            break;
        }
        
        flash_area_type = ConvertNvramAreaTypeToFlashAreaType(nvram_area_type);
        
        if( component_file_info[flash_area_type].file_descriptor < 0 )
        {
            break;
        }
        		
        if( (offset + length) > component_file_info[flash_area_type].file_size )
        {
            break;
        }
        
        /* seek to the correct offset */
        write_offset = lseek(component_file_info[flash_area_type].file_descriptor, offset, SEEK_SET);
       
        if (write_offset != offset)
        {
            break;
        }
        	
        no_of_bytes_written = write(component_file_info[flash_area_type].file_descriptor, write_buffer, length);
        
        if (no_of_bytes_written != length)
        {
            perror("write");
            break;
        }
        else
        {
#ifdef CA_DEBUG
            CaInfo("Verifier_WriteFlashFile:: Write successfull\n");
#endif
            status = OK;
        }
    } while(FALSE);
#ifdef CA_DEBUG
    CaInfo("Verifier_WriteFlashFile::Status [%d]\n", status);
#endif
    return (status);
}

/**************************************************************************************************
 *
 *  Function Name : Verifier_ReadFlashFile
 *  Description   : This function reads the data from the specified offest.
 *
 *  Arguments In  : nvram_area_type => File name suffix
 *                : offset          => file offset
 *                : length          => length of the data to be read
 *                : read_buffer     => read buffer pointer
 *
 *  Returns       : OK          Success
 *                  NOT_OK      Failed
 *
 *************************************************************************************************/
STATUS Verifier_ReadFlashFile(NVRAM_AREA_TYPE nvram_area_type, ULONG offset, ULONG length, UBYTE *read_buffer)
{
    STATUS status             = NOT_OK;
    ULONG no_of_bytes_read    = 0;
    ULONG read_offset         = 0;
    FLASH_COMPONENT_AREA_TYPE flash_area_type;
#ifdef CA_DEBUG
    CaInfo("Verifier_ReadFlashFile area_type [%d]::Entry\n", nvram_area_type);
#endif

    do
    {	
        if( (!IsValidNvramAreaType(nvram_area_type)) ||
            (length == 0) ||
            (read_buffer == NULL) )
        {
            break;
        }
        		
        flash_area_type = ConvertNvramAreaTypeToFlashAreaType(nvram_area_type);
        
        if( component_file_info[flash_area_type].file_descriptor < 0 )
        {
            break;
        }
        		
        if( (offset + length) > component_file_info[flash_area_type].file_size )
        {
            break;
        }
        
        /* Seek to the correct offset */
        read_offset = lseek(component_file_info[flash_area_type].file_descriptor, offset, SEEK_SET);
        		
        if (read_offset != offset)
        {
            break;
        }
        		
        no_of_bytes_read = read(component_file_info[flash_area_type].file_descriptor, read_buffer, length);
        		
        if (no_of_bytes_read != length)
        {
            perror("read");
            break;
        }
        else
        {
            status = OK;
#ifdef CA_DEBUG
            CaInfo("Verifier_ReadFlashFile:: Read successfull\n");
#endif
        }
        		
    } while (FALSE);	
#ifdef CA_DEBUG
    CaInfo("Verifier_ReadFlashFile::Status [%d]\n", status);
#endif
    return (status);
}

/**************************************************************************************************
 *
 *  Function Name : Verifier_CloseFlashFile
 *  Description   : This function close the flash file
 *
 *  Arguments In  : nvram_area_type => File name suffix
 *
 *  Returns       : OK          Success
 *                  NOT_OK      Failed
 *
 *************************************************************************************************/
STATUS Verifier_CloseFlashFile( NVRAM_AREA_TYPE nvram_area_type )
{
    STATUS status = NOT_OK;
    FLASH_COMPONENT_AREA_TYPE flash_area_type;
    LONG close_status = -1;
#ifdef CA_DEBUG
    CaInfo("Verifier_CloseFlashFile area_type [%d]::Entry\n", nvram_area_type);
#endif
    do
    {
        if( !IsValidNvramAreaType(nvram_area_type) )
        {
            break;
        }
        		
        flash_area_type = ConvertNvramAreaTypeToFlashAreaType(nvram_area_type);
        
        if( component_file_info[flash_area_type].file_descriptor >= 0 )
        {
            close_status = close(component_file_info[flash_area_type].file_descriptor);
            component_file_info[flash_area_type].file_descriptor = -1;
        }
        		
        if( close_status >= 0 )
        {
             status = OK;
        }
    } while(FALSE);
#ifdef CA_DEBUG
    CaInfo("Verifier_CloseFlashFile::status [%d]\n", status);
    CaInfo("Verifier_CloseFlashFile::ENTRY\n");
#endif
    return( status );
}
