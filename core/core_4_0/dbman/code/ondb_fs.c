/*****************************************************************************
*  Copyright (c) 2012  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name      :
*  Task/Module Name  : Other Network DB
*  File Name         : ondb_fs.c
*  Author            : Abhijit Pal
*  Originated        :
*
*  Description       : This containes the implemtations related to Other networks
*                      with the file systems required.
*
******************************************************************************
*  Last Modification  (Ref. ClearCase for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/
#include "type.h"
#include "apitype.h"
#include "api_ffs.h"
#include "cmi_cmm.h"
#include "bfs.h"
#include "api_ffs.h"
#include "apixdbg.h"
#include "coredbg.h"
#include "system_common.h"
#include "dbengine_api.h"
#include "ondb_fs.h"
#include "ondb_query.h"

/*The ONDB Engine context registered with DBEngine*/
static DBENGINE_API_DbContext *f_ondb_context = NULL;

#define MAX_BUFFER_LENGTH_64KB              (64 * 1024)
#define ONDB_NAME                           FS_BFS_NAME ON_SERVICE_DECOMP_BFS_DATABASE_NAME

extern FFS_ERROR COREFFS_Open(const UBYTE *filename,OPEN_MODE open_mode, const ULONG file_size,
                       const BOOLEAN create,  ULONG *file_id, const ULONG open_flag);
extern FFS_ERROR COREFFS_Close(const ULONG file_id);
extern FFS_ERROR COREFFS_Write(const ULONG file_id, const ULONG offset, const UBYTE *data,
                        const ULONG length,const ULONG write_flag);
extern FFS_ERROR COREFFS_Read(const ULONG file_id, const ULONG offset, UBYTE *data,  ULONG * length);
extern FFS_ERROR COREFFS_Delete(const UBYTE *filename);
extern FFS_ERROR COREFFS_GetFileSize(const ULONG file_id, ULONG *file_size);
extern int ZLibCompressFile(void *source, void *dest);
extern int ZLibUncompressFile(void *source, void *dest);

/*Enums denoting compression/decompression operation*/
typedef enum
{
    COMPRESS_FILE,
    DECOMPRESS_FILE
}ONDB_COMP_OPER;

/*******************************************************************************
 *  Function Name : ReadFlashFile
 *  Description   : Read BFS compressed file and checksum from flash
 *
 *  Parameters    : [in]in_flash_filename => Flash file to read
 *                  [out]out_buffer => The output buffer to store the data read from flash
 *                  [out]flash_file_size => Size of the flash file read
 *                  [out]checksum => The checksum of the flash file
 *  Changes       : None
 *  Returns       : OK => If flash file read successfully else NOT_OK
 *
 ******************************************************************************/
static STATUS ReadFlashFile(UBYTE *in_flash_filename,UBYTE **out_buffer,ULONG *flash_file_size,ULONG *checksum)
{
    ULONG file_id;
    ULONG file_size = 0;
    STATUS status = NOT_OK;
    FFS_ERROR ffs_status;
    /*Initialising 'read_offset' with 0 to first read the checksum from the 0th offset*/
    ULONG read_offset = 0;
    ULONG buf_size = sizeof(*checksum);

    ONDB_FS_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "ReadFlashFile","in_flash_filename=%s",in_flash_filename));

    /*Open the compressed flash file and copy it to BFS memory*/
    ffs_status = COREFFS_Open(in_flash_filename,O_RDONLY,file_size,FALSE,&file_id,0);
    if(ffs_status == FFS_ERR_OK)
    {
        ffs_status = COREFFS_GetFileSize(file_id,&file_size);
    }
    else
    {
        ONDB_FS_DBG((CORE_SEVERITY_CRITICAL,INS_FILE_LINE,"ReadFlashFile","Couldn't open Flash file"));
    }

    if(ffs_status == FFS_ERR_OK)
    {
        if(file_size >= buf_size)
        {
            /*First 4 bytes of the file is used to store the checksum*/
            ffs_status = COREFFS_Read(file_id,read_offset,(UBYTE *)checksum,&buf_size);
            if(ffs_status == FFS_ERR_OK)
            {
                /*Reset the read offset and buffer size to read the flash file data*/
                read_offset += buf_size;
                buf_size = (file_size - read_offset);

                /*Allocate buffer required to read the flash file data*/
                (*out_buffer) = PseudoMalloc(buf_size);
                if((*out_buffer) != NULL)
                {
                    ffs_status = COREFFS_Read(file_id,read_offset,*out_buffer,&buf_size);
                    if(ffs_status == FFS_ERR_OK)
                    {
                        read_offset += buf_size;
                        if(read_offset == file_size)
                        {
                            *flash_file_size = buf_size;
                            ONDB_FS_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"ReadFlashFile",
                                                               "Flash file read successfully"));
                            status = OK;
                        }
                    }
                    else
                    {
                        PseudoFree(*out_buffer);
                        *out_buffer = NULL;
                    }
                }
                else
                {
                    ONDB_FS_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"ReadFlashFile",
                                      "Unable to allocate memory for reading from flash file"));
                }
            }
            COREFFS_Close(file_id);
        }
        else
        {
            /*File size is lesser than checksum, this indicates the file is corrupted
              so deleting the file from flash*/
            COREFFS_Close(file_id);
            COREFFS_Delete(in_flash_filename);
            ffs_status = FFS_ERR_FILE;
        }
    }

    ONDB_FS_DBG((CORE_SEVERITY_EXIT,INS_FILE_LINE,"ReadFlashFile","status=%d",status));

    return status;
}


/*******************************************************************************
 *  Function Name : WriteFlashFile
 *  Description   : Reads ONDB from the BFS file and writes to flash file
 *                  also write checksum of this file into the first four bytes of the file
 *  Parameters    : [in]in_flash_filename => Flash filename to write into
 *                  [in]in_bfs_filename => BFS Filename to read from
 *                  [in]checksum => Checksum of the BFS file
 *  Changes       : none
 *  Returns       : OK => Success else NOT_OK
 *
 ******************************************************************************/
static STATUS WriteFlashFile(UBYTE *in_flash_filename,char *in_bfs_filename,ULONG checksum)
{
    BFS_FILE in_fp;
    UBYTE *read_buf=NULL;
    ULONG file_id;
    ULONG read_bytes = 0;
    ULONG wrote = sizeof(checksum);
    ULONG compressed_filesize = 0;
    STATUS status = NOT_OK;
    FFS_ERROR ffs_status = FFS_ERR_FILE;

    ONDB_FS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"WriteFlashFile","in_flash_filename=%s in_bfs_filename = %s",
                                                      in_flash_filename,in_bfs_filename));
    in_fp = BFS_API_Open(in_bfs_filename, READONLY);
    if(in_fp != NULL)
    {
        compressed_filesize = ((BFS_FILE_INFO *)in_fp)->size + sizeof(checksum);

        ffs_status = COREFFS_Open(in_flash_filename, O_RDWR, compressed_filesize, TRUE, &file_id, 0);
        if (ffs_status == FFS_ERR_OK)
        {
            /*Write the checksum at the beginning of the dbfile*/
            ffs_status = COREFFS_Write(file_id,0,(UBYTE *)&checksum,sizeof(checksum),0);
            if(ffs_status == FFS_ERR_OK)
            {
                compressed_filesize -= sizeof(checksum);
                read_buf = PseudoMalloc(compressed_filesize);
                if(read_buf != NULL)
                {
                    read_bytes = BFS_API_Read(read_buf,compressed_filesize, in_fp);
                    if(compressed_filesize == read_bytes)
                    {
                        ffs_status = COREFFS_Write(file_id, wrote, read_buf, read_bytes, 0);
                        if(ffs_status == FFS_ERR_OK)
                        {
                            status = OK;
                        }
                        else
                        {
                            ONDB_FS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"WriteFlashFile","File write failed"));
                        }
                    }

                    PseudoFree(read_buf);
                    ffs_status = COREFFS_Close(file_id);
                }
                else
                {
                    ONDB_FS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "WriteFlashFile",
                                                                  "API Memory buffer allocation failed"));
                }
            }
            else
            {
                 ONDB_FS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"WriteFlashFile","Checksum write failed"));
            }

            /*If something goes wrong for ffs_write, then delete the flash file*/
            if(status != OK)
            {
                ONDB_FS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"WriteFlashFile",
                                                "Deleting the flash file as write/close failed"));
                COREFFS_Delete(in_flash_filename);
            }
        }
        else
        {
            ONDB_FS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "WriteFlashFile",
                                                              "Opening/Creating %s Flash File Failed",
                                                              in_flash_filename ));
        }

        ONDB_FS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "WriteFlashFile",
                                                          "compressed file_name=%s, compressed_filesize=%d",
                                                          in_flash_filename, ((BFS_FILE_INFO *)in_fp)->size ));
        BFS_API_Close(in_fp);
    }
    else
    {
        ONDB_FS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "WriteFlashFile",
                                                          "Opening %s BFS File Failed",
                                                          in_flash_filename ));
    }

    return status;
}

/*******************************************************************************
 *  Function Name : WriteBFSFile
 *  Description   : Write the buffer data to the BFS file specified
 *
 *  Parameters    : [in]bfs_filename => BFS file to write
 *                  [in]buffer => Buffer containing the data to be written to BFS file
 *                  [in]buffer_length => Length of the buffer
 *  Changes       : None
 *  Returns       : OK => If BFS file written successfully else NOT_OK
 ******************************************************************************/
static STATUS WriteBFSFile(char *bfs_filename,UBYTE *buffer,ULONG buffer_length)
{
    STATUS status = NOT_OK;
    BFS_FILE in_fp = NULL;
    ULONG bytes_written = 0;

    in_fp = BFS_API_Open(bfs_filename,WRITEONLY);
    if(in_fp != NULL)
    {
        bytes_written = BFS_API_Write(buffer,buffer_length,in_fp);
        /*Close the file irrespective of the file is written properly or not*/
        BFS_API_Close(in_fp);
        if(bytes_written == buffer_length)
        {
            status = OK;
        }
        else
        {
             ONDB_FS_DBG((CORE_SEVERITY_CRITICAL,INS_FILE_LINE,"WriteBFSFile",
                                                          "BFS file write error"));
            /*If the bytes written is not equal to the total buffer length, then delete the file as
              it will be paritally written and will be of no use*/
            BFS_API_Delete(bfs_filename);
        }
    }
    else
    {
        ONDB_FS_DBG((CORE_SEVERITY_CRITICAL,INS_FILE_LINE,"WriteBFSFile",
                                                          "Unable to open BFS file to write"));
    }

    ONDB_FS_DBG((CORE_SEVERITY_EXIT,INS_FILE_LINE,"WriteBFSFile","Return status: %d",status));

    return status;
}

/*******************************************************************************
 *  Function Name : CalculateChecksum
 *  Description   : Calculate checksum for given data
 *
 *  Parameters    : [in]buff => Contains the data
 *                  [in]length => Length of data(in Bytes)
 *                  [out]checksum => Checksum calculated
 *  Changes       :
 *  Returns       : None
 ******************************************************************************/
static void CalculateChecksum(UBYTE *buff, ULONG length, ULONG *checksum)
{
    for(;length--;)
    {
      *checksum += *buff++;
    }
}

/*******************************************************************************
 *  Function Name : CalculateChecksumForBFSFile
 *  Description   : Calculate checksum for given BFS compressed file
 *
 *  Parameters    : [in]filename => BFS File for which checksum needs to be calculated
 *                  [out]checksum => Checksum for the BFS file
 *  Changes       : None
 *  Returns       : OK => If checksum is calculated successfully else NOT_OK
 ******************************************************************************/
static STATUS CalculateChecksumForBFSFile(char * filename, ULONG *checksum)
{
    BFS_FILE inFp = NULL;
    UBYTE *buffer = NULL;
    STATUS status = NOT_OK;
    ULONG read_bytes = 0;
    unsigned int buffer_size = 0;

    inFp = BFS_API_Open(filename, READONLY);
    if(inFp != NULL)
    {
        ONDB_FS_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "CalculateChecksumForBFSFile",
            "compressed file name %s, file size=%d bytes", filename, ((BFS_FILE_INFO *)inFp)->size));

        status = (STATUS)BFS_API_GetFileSize(filename,&buffer_size);
        if((status == OK)&&(buffer_size > 0))
        {
            status = NOT_OK;
            buffer = PseudoMalloc(buffer_size);
            if(buffer != NULL)
            {
                /*Read the data into buffer of buffer_size and calc checksum*/
                if(buffer_size == (read_bytes = (ULONG)BFS_API_Read(buffer, (int)buffer_size, inFp)))
                {
                    CalculateChecksum(&buffer[0], read_bytes, checksum);
                    status = OK;
                }
                else
                {
                    ONDB_FS_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "CalculateChecksumForBFSFile",
                                                                          "BFS File read error"));
                }
                PseudoFree(buffer);
            }
            else
            {
                 ONDB_FS_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "CalculateChecksumForBFSFile",
                                        "Unable to allocate buffer for reading BFS file data"));
            }
        }
        BFS_API_Close(inFp);
    }
    else
    {
        ONDB_FS_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "CalculateChecksumForBFSFile",
            "Opening file %s failed", filename));
    }

    ONDB_FS_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "CalculateChecksumForBFSFile",
        "file=%s checksum=0x%x, status=%d", filename, *checksum, status));

    return status;
}

/*******************************************************************************
 *  Function Name : ONDB_CompressDecompressFile
 *  Description   : uncompress/compress BFS file
 *
 *  Parameters    : [in]inFile => Input File Name
 *                  [in]outFile => Output File Name
 *                  [in]comp_oper => Compression/Decompression operation
 *  Changes       : None
 *  Returns       : OK => Oper done successfully else NOT_OK
 ******************************************************************************/
static STATUS ONDB_CompressDecompressFile(char *inFile,char *outFile,ONDB_COMP_OPER comp_oper)
{
    BFS_FILE inFp = NULL;
    BFS_FILE outFp = NULL;
    STATUS status = NOT_OK;

    inFp = BFS_API_Open(inFile, READONLY);
    if(inFp != NULL)
    {
        ONDB_FS_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "ONDB_CompressDecompressFile",
            "Compression op %d file_name %s, file_size=%d bytes",comp_oper,inFile,((BFS_FILE_INFO *)inFp)->size ));

        /* open file in “wb+” otherwise compression fails */
        outFp = BFS_API_Open(outFile, READWRITE_WRITE_FROM_BEGINNING);
        if(outFp != NULL)
        {
            status = (comp_oper == COMPRESS_FILE)?ZLibCompressFile(inFp, outFp):ZLibUncompressFile(inFp, outFp);
            BFS_API_Close(outFp);
            if(status != OK) /* Z_OK ==> 0 */
            {
                BFS_API_Delete(outFile);
                ONDB_FS_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"ONDB_CompressDecompressFile",
                    "Failed: Status = %d, File = %s, OutFile = %s",status, inFile, outFile));
            }
            else
            {
                ONDB_FS_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"ONDB_CompressDecompressFile",
                    "Success: Status = %d, File = %s, size = %d",status, outFile, ((BFS_FILE_INFO *)outFp)->size));
            }
        }
        BFS_API_Close(inFp);
    }
    else
    {
        ONDB_FS_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "ONDB_CompressDecompressFile",
            "Opening in file %s failed", inFile));
    }

    ONDB_FS_DBG((CORE_SEVERITY_EXIT,INS_FILE_LINE, "ONDB_CompressDecompressFile",
                                            "returns status=%d",status));

    return status;
}

/*******************************************************************************
 *  Function Name : OpenAndPrepareONDB
 *  Description   : Creates the ONDB and prepares the SQL statements to be executed
 *                  against the DB
 *  Parameters    : None
 *  Changes       : None
 *  Returns       : OK => Success else NOT_OK
 ******************************************************************************/
static STATUS OpenAndPrepareONDB()
{
    STATUS status = NOT_OK;
    DBENGINE_API_DbContext **ondb_context = &f_ondb_context;
    SYSTEM_STATUS dbe_status = DBENGINE_API_STATUS_ERROR;

    /*Initialize the SQLITE queries used for ONDB interaction*/
    /*Open the ON del type db*/
    dbe_status = DBENGINE_API_Open(ONDB_NAME,ondb_context);
    if(SYSTEM_STATUS_IS_OK(dbe_status))
    {
        ONDB_FS_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"OpenAndPrepareONDB",
                                                             "Setting DB Journal mode to OFF"));

        /*Set the journal mode to OFF as the DB is operated in memory */
        dbe_status = DBENGINE_API_Exec(*ondb_context,"PRAGMA journal_mode=OFF;",NULL,NULL,NULL);
        if(!SYSTEM_STATUS_IS_OK(dbe_status))
        {
            ONDB_FS_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"OpenAndPrepareONDB",
                                                             "DB Journal mode not set to OFF"));
        }

        ONDB_FS_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"OpenAndPrepareONDB",
                                                                     "Setting cache size to -1"));
        /*Set the cache size to store pages in cache upto 1K*/
        dbe_status = DBENGINE_API_Exec(*ondb_context,"PRAGMA cache_size=-1;",NULL,NULL,NULL);
        if(!SYSTEM_STATUS_IS_OK(dbe_status))
        {
            ONDB_FS_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"OpenAndPrepareONDB",
                                                             "Error in setting cache size"));
        }

        status = IntializeONDBQueries(*ondb_context);
        if(status != OK)
        {
            DBENGINE_API_Close(*ondb_context);
            *ondb_context = NULL;
        }
    }

    ONDB_FS_DBG((CORE_SEVERITY_EXIT,INS_FILE_LINE,"OpenAndPrepareONDB","Exit Status: %d",status));

    return status;
}

/*******************************************************************************
 *  Function Name : FinalizeAndCloseONDB
 *  Description   : Closes the ONDB and finalizes the SQL statements
 *  Parameters    : None
 *  Changes       : None
 *  Returns       : None
 ******************************************************************************/
static void FinalizeAndCloseONDB()
{
    DBENGINE_API_DbContext **ondb_context = &f_ondb_context;

    if(*ondb_context != NULL)
    {
        /*Close the db file and finalize all the prepared statements*/
        FinalizeONDBQueries();
        DBENGINE_API_Close(*ondb_context);
        *ondb_context = NULL;
    }
}

/*******************************************************************************
 *  Function Name : InitializeONDB
 *  Description   : Initializes the ONDB. In case the ONDB already exists because
 *                  of previous scans performed, reads the ONDB from flash and is used.
 *                  If the flash file is not read from flash, may be due to file
 *                  unavailable in flash or read error, previous scanned services/descriptors
 *                  will no longer be available
 *  Parameters    : None
 *  Changes       : none
 *  Returns       : None
 ******************************************************************************/
void InitializeONDB()
{
    ULONG checksum_read = 0;
    ULONG checksum_calc = 0;
    STATUS status = NOT_OK;
    UBYTE *comp_ondb_bfs_buffer = NULL;
    ULONG comp_ondb_size = 0;

    ONDB_FS_DBG((CORE_SEVERITY_ENTRY,INS_FILE_LINE,"InitializeONDB",
                          "*********Compressed file_name=%s********", ON_SERVICE_COMP_DATABASE_NAME));

    status = ReadFlashFile(ON_SERVICE_COMP_DATABASE_NAME,&comp_ondb_bfs_buffer,&comp_ondb_size,&checksum_read);
    if((status == OK)&&(comp_ondb_bfs_buffer != NULL))
    {
        CalculateChecksum(comp_ondb_bfs_buffer,comp_ondb_size,&checksum_calc);
        ONDB_FS_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"InitializeONDB",
                                    "checksum_read=0x%x, checksum_calc=0x%x", checksum_read, checksum_calc));
        if(checksum_read == checksum_calc)
        {
            /*BFS File calculated checksum and the checksum read from matched. Now write the read data from flash
              to the BFS file*/
            status = WriteBFSFile(ON_SERVICE_COMP_BFS_DATABASE_NAME,comp_ondb_bfs_buffer,comp_ondb_size);
            if(status == OK)
            {
                status = ONDB_CompressDecompressFile(ON_SERVICE_COMP_BFS_DATABASE_NAME,
                                                     ON_SERVICE_DECOMP_BFS_DATABASE_NAME,
                                                     DECOMPRESS_FILE);

                /*Irrespective of file is decompressed or not, delete the compressed BFS file*/
                BFS_API_Delete(ON_SERVICE_COMP_BFS_DATABASE_NAME);
            }
        }
        else
        {
            /*checksum not matched, delete the FLASH compressed db file as the file is corrupted*/
            status = NOT_OK;
            COREFFS_Delete(ON_SERVICE_COMP_DATABASE_NAME);
            ONDB_FS_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"InitializeONDB",
                                       "checksum not matched, delete %s ",ON_SERVICE_COMP_DATABASE_NAME));
        }
        /*Free the buffer used to read the compressed file from flash in 'ReadFlashFile'*/
        PseudoFree(comp_ondb_bfs_buffer);
    }
    else
    {
        /*If the flash file read fails, the stored Delivery Descriptors will no longer be available.
          This will result in no signal while tuning to any scanned service*/
        ONDB_FS_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"InitializeONDB",
                                                        "read from flash file failed"));
    }

    /*Initialize the SQLITE queries used for ONDB interaction*/
    /*Open the ON del type db*/
    status = OpenAndPrepareONDB();

    ONDB_FS_DBG((CORE_SEVERITY_EXIT,INS_FILE_LINE,"InitializeONDB",
                                    "f_name=%s, status=%d",ON_SERVICE_DECOMP_BFS_DATABASE_NAME, status));
}

/*******************************************************************************
 *  Function Name : ONDB_StoreInFlash
 *  Description   : Stores the ONDB to flash
 *  Parameters    : None
 *  Changes       : none
 *  Returns       : OK => Success else NOT_OK
 ******************************************************************************/
STATUS ONDB_StoreInFlash()
{
    STATUS status = NOT_OK;
    ULONG comp_file_checksum = 0;

    ONDB_FS_DBG((CORE_SEVERITY_ENTRY,INS_FILE_LINE,"ONDB_StoreInFlash","Storing ONDB in flash"));

    /*Check if the ONDB was properly initialized. This also implies that that the ONDB
      is already open in BFS partition*/
    FinalizeAndCloseONDB();

    /*Compress the ONDB*/
    status = ONDB_CompressDecompressFile(ON_SERVICE_DECOMP_BFS_DATABASE_NAME,
                                         ON_SERVICE_COMP_BFS_DATABASE_NAME,
                                         COMPRESS_FILE);
    if(status == OK)
    {
        /*Delete the db file if present in flash*/
        COREFFS_Delete(ON_SERVICE_COMP_DATABASE_NAME);

        /*Calculate the checksum for the compressed file*/
        status = CalculateChecksumForBFSFile(ON_SERVICE_COMP_BFS_DATABASE_NAME,&comp_file_checksum);
        if(status == OK)
        {
           status = WriteFlashFile(ON_SERVICE_COMP_DATABASE_NAME,ON_SERVICE_COMP_BFS_DATABASE_NAME,comp_file_checksum);
            /*Irrespective of the file is stored or not in flash we should delete the compressed file
              from BFS*/
           BFS_API_Delete(ON_SERVICE_COMP_BFS_DATABASE_NAME);
        }
    }

    /*Open the ONDB in BFS again for delivery desc queries*/
    /*Initialize the SQLITE queries used for ONDB interaction*/
    /*Open the ON del type db*/
    OpenAndPrepareONDB();

    ONDB_FS_DBG((CORE_SEVERITY_EXIT,INS_FILE_LINE,"ONDB_StoreInFlash","Return status: %d", status));

    return status;
}
