/*****************************************************************************
*  Copyright (c) 2008  : NDS
*
*  P R O P R I E T A R Y    &     C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS . without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : XTV Core
*  Task/Module Name    : CDB
*  File Name           : bfs.c
*  Author              : Akash R
*  Creation Date       : 03/July/2009.
*
*  Description         : Block File system implementation. This file has all
*                        the calls regarding the File System(FS). The related
*                        definitions, structures can be found in bfs.h.
*                        This system to work, we need a memory chunk which is
*                        logically divided into sectors. A list of all files
*                        which are using BFS is mainatined globally within this
*                        file. The initialisation of all the relevant structure
*                        is made on the first request call to BFS in BFS_API_Open
*                        as this is the first call for any operation.
*
******************************************************************************/

/* ANSI Standard Includes */
#include "stdio.h"
#include "string.h"
#include "stdbool.h"

/* General Includes */
#include "type.h"
#include "xtvtypes.h"
#include "ucos.h"

/* API Includes */
#include "apitype.h"
#include "apixdbg.h"

/* Intermodule includes */
#include "coredbg.h"
#include "bfs.h"

#include "apimhc.h"
#include "mhc_internal.h"

#define MHC_DIAG_ID     BFS_TRACE_INFO
#ifdef BFS_USED

static void BFSSectorPush(struct _SECTOR_FREE_LIST_STACK_ *self, void* node);
static void* BFSSectorPop(struct _SECTOR_FREE_LIST_STACK_ *self);

/*
 * This holds the error that occurred during the last BFS operation.
 * It will be overwritten when the next operation is executed.
 */
static BFS_STATUS f_last_err_status = BFS_NOT_INITIALISED;

/* This indicates whether there is any BFS operation request till now or not.
 * If it is the first request to the File System, we need to initialise the
 * FS. Hence we maintain this variable. */
static bool f_first_bfs_operation = true;

/* This is to maintain all the sectors as a pool.
 * So it works on the basis of linked list.
 * Push and pop will be done as and how required.
 */
SECTOR_FREE_LIST_STACK f_free_sector_info =
{
    BFSSectorPush,
    BFSSectorPop,
    NULL,
    0
};

BFS_FILE      f_file_list[BFS_MAX_NUM_FILES];                 /* File objects */
FILE_SECTOR   f_file_sector_pool[BFS_NUM_SECTORS];         /* Pool of Sectors */
ULONG        f_bfs_free_memory_available = 0;
OS_EVENT      *bfs_sync_sem;

static SECTOR_LINKABLE* GetFreeSector(void);
static void ReleaseSector(SECTOR_LINKABLE* sector_to_free);
static void BFSInit();
static STATUS BFSSemPost(void);
static STATUS BFSSemPend(void);

/*******************************************************************************
 *
 *    Function Name : BFSSemPend
 *    Description   : Refer to the Function Declaration in the header file for
 *                    detailed description.
 *    Parameters    :
 *    Changes       :
 *    Returns       :
 *
 ******************************************************************************/
static STATUS BFSSemPend(void)
{
    STATUS status = OK;
    UBYTE err;

    DIAG_DECLARE_FUNCTION("BFSSemPend");

    OSSemPend(bfs_sync_sem, 0, &err);

    if ( err != OS_NO_ERR )
    {
        MHC_LOG_INFO(("Returned %d", err));
    }

    status = (STATUS)err;

    return ( status );
}

/*******************************************************************************
 *
 *    Function Name : BFSSemPost
 *    Description   : Refer to the Function Declaration in the header file for
 *                    detailed description.
 *    Parameters    :
 *    Changes       :
 *    Returns       :
 *
 ******************************************************************************/
static STATUS BFSSemPost(void)
{
    STATUS status = OK;
    DIAG_DECLARE_FUNCTION("BFSSemPost");

    status = OSSemPost(bfs_sync_sem);

    if ( status != OS_NO_ERR )
    {
        MHC_LOG_INFO(("OSSemPost Returned %d", status));
    }
    return ( status );
}

/*******************************************************************************
*
*    Function Name : BFSSectorPush
*    Description   : Refer to the Function Declaration in the header file for
*                    detailed description.
*    Parameters    :
*    Changes       :
*    Returns       :
*
******************************************************************************/
static void BFSSectorPush(struct _SECTOR_FREE_LIST_STACK_ *self, void* node)
{
    (( SECTOR_LINKABLE* )node)->next = self->top;
    self->top = node;
    self->item_count += 1;
    f_bfs_free_memory_available += sizeof(FILE_SECTOR);
}

/*******************************************************************************
*
*    Function Name : BFSSectorPop
*    Description   : Refer to the Function Declaration in the header file for
*                    detailed description.
*    Parameters    :
*    Changes       :
*    Returns       :
*
******************************************************************************/
static void* BFSSectorPop(struct _SECTOR_FREE_LIST_STACK_ *self)
{
    SECTOR_LINKABLE* return_node = NULL;
    DIAG_DECLARE_FUNCTION("BFSSectorPop");

    MHC_LOG_INFO(("Here %d", self->item_count));
    if ( self->item_count != 0 )
    {
        return_node = self->top;
        self->top = return_node->next;
        return_node->next = NULL;
        self->item_count -= 1;
        f_bfs_free_memory_available -= sizeof(FILE_SECTOR);
    }

    return ( return_node );
}

/*******************************************************************************
*
*    Function Name : BFSInit
*    Description   : Refer to the Function Declaration in the header file for
*                    detailed description.
*    Parameters    :
*    Changes       :
*    Returns       :
*
******************************************************************************/
static void BFSInit()
{
    ULONG index, index1;
    DIAG_DECLARE_FUNCTION("BFSInit");

    bfs_sync_sem = OSSemCreate( 1 );

    BFSSemPend();

    for  ( index = 0; index < BFS_NUM_SECTORS; index++ )
    {
         f_file_sector_pool[index].data[0] = '\0';
        (f_free_sector_info.Push)(&f_free_sector_info, &f_file_sector_pool[index]);
    }

    for ( index = 0; index < BFS_MAX_NUM_FILES; index++ )
    {
        f_file_list[index].created_time = 0;
        f_file_list[index].size = 0;
        f_file_list[index].fname[0] = 0;

        for  ( index1 = 0; index1 < MAX_SECTORS_PER_FILE; index1++ )
        {
            f_file_list[index].sectorTable[index1] = NULL;
        }
    }

    f_last_err_status = BFS_READY;

    BFSSemPost();

    MHC_LOG_INFO(("BFS_NUM_SECTORS:%d; stack:%d",
                  BFS_NUM_SECTORS,
                  f_free_sector_info.item_count ));
}

/*******************************************************************************
*
*    Function Name : GetFreeSector
*    Description   : Refer to the Function Declaration in the header file for
*                    detailed description.
*    Parameters    :
*    Changes       :
*    Returns       :
*
******************************************************************************/
static SECTOR_LINKABLE* GetFreeSector(void)
{
    SECTOR_LINKABLE *node = NULL;
    DIAG_DECLARE_FUNCTION("GetFreeSector");

    BFSSemPend();

    node = (f_free_sector_info.Pop)(&f_free_sector_info);

    BFSSemPost();

    if ( node == NULL )
    {
        MHC_LOG_INFO(("No more sectors available"));

        SET_BFS_STATUS ( f_last_err_status, BFS_NO_MEMORY_AVAILABLE );
    }

    return node;
}


/*******************************************************************************
*
*    Function Name : ReleaseSector
*    Description   : Refer to the Function Declaration in the header file for
*                    detailed description.
*    Parameters    :
*    Changes       :
*    Returns       :
*
******************************************************************************/
static void ReleaseSector(SECTOR_LINKABLE* sector_to_free)
{
    if ( sector_to_free != NULL )
    {
        BFSSemPend();
        (f_free_sector_info.Push)(&f_free_sector_info, sector_to_free );
        BFSSemPost();
    }
}

/*******************************************************************************
*
*    Function Name : BFS_API_Open
*    Description   : Refer to the Function Declaration in the header file for
*                    detailed description.
*    Parameters    :
*    Changes       :
*    Returns       :
*
******************************************************************************/
BFS_FILE* BFS_API_Open(const char *fname, BFS_FILE_MODE_SUPPORTED requested_mode)
{
    int index;
    unsigned int temp_index = 0;
    int first_free_index = BFS_VALUE_INVALID;
    int file_found_index = BFS_VALUE_INVALID;
    BFS_FILE *temp = NULL;
    DIAG_DECLARE_FUNCTION("BFS_API_Open");

    if ( f_first_bfs_operation == true )
    {
      /* This is just to prevent BFS from depending on some other task to
       * initialise the BFS.
       * Instead, the first time a call is made, we internally initialise.
       * Since Open must be the first call before any operation is made, we have
       * put this code here. */

       f_first_bfs_operation = false; /* should never be made true again. */

       MHC_LOG_INFO(("First Op in BFS. So initialising the file system."));

       BFSInit();
    }

    if( fname != NULL )
    {
        /*
         * 1. Linear search the list for the given fname.
         * 2. Remeber the first index which is unallocated. This will be used
              a. If the filename is not in our list and
              b. the request is to create the file.
         * 3. If the file with the given name is found, remember index and break.
         */
        MHC_LOG_INFO(("Entry: fname:%s; requested_mode:%d", fname, requested_mode));

        BFSSemPend();

        for (index = 0; index < BFS_MAX_NUM_FILES; index++)
        {
            if(f_file_list[index].mode != UNALLOCATED)
            {
                if( strcmp( fname, f_file_list[index].fname ) == 0 )
                {
                    file_found_index = index;
                    break;
                }
            }

            else if ( first_free_index == BFS_VALUE_INVALID )
            {
                first_free_index = index;
            }

        }

        BFSSemPost();

        MHC_LOG_INFO(("first_free_index:%d, file_found_index:%d",
                      first_free_index,
                      file_found_index));

        if ( file_found_index != BFS_VALUE_INVALID )
        { /* We have found the file with the given name. */
            if ( f_file_list[index].mode == CLOSED )
            {
                BFSSemPend();
                temp         = &(f_file_list[index]);
                temp->offset = 0;
                if ( ( requested_mode >= READONLY ) &&
                     ( requested_mode <= READWRITE_WRITE_FROM_BEGINNING ) )
                {
                    temp->mode = requested_mode;
                }

                BFSSemPost();

                switch ( requested_mode )
                {
                    case READONLY:
                    case READ_WRITE_ONLY:
                        break;

                    case READWRITE_WRITE_FROM_EOF:
                        temp->offset = temp->size;
                        SET_BFS_STATUS ( f_last_err_status, BFS_FILE_OP_SUCCESS );
                        break;

                    case WRITEONLY:
                    case READWRITE_WRITE_FROM_BEGINNING:
                        for ( temp_index = 0u; \
                              temp_index < MAX_SECTORS_PER_FILE; \
                              temp_index++)
                        {
                            if ( temp->sectorTable[temp_index] != NULL )
                            { /* Release all sectors allocated to this file */
                                ReleaseSector(((SECTOR_LINKABLE *)(&(temp->sectorTable[temp_index]))));
                            }
                            temp->sectorTable[temp_index] = NULL;
                        }

                        temp->created_time = 0; /* OSTimeGet(); */
                        temp->size = 0; /* Truncate the file in this mode */
                        SET_BFS_STATUS ( f_last_err_status, BFS_FILE_OP_SUCCESS );
                        break;

                    default:
                        SET_BFS_STATUS ( f_last_err_status, BFS_ILLEGAL_PARAMETERS );
                        temp = NULL;
                        break;
                }
            }
            else
            {
                SET_BFS_STATUS ( f_last_err_status, BFS_MULTIPLE_OPENS_NOT_SUPPORTED );
            }
        }

        else if ( ( first_free_index != BFS_VALUE_INVALID ) &&
                  ( ( requested_mode == WRITEONLY ) ||
                    ( requested_mode == READWRITE_WRITE_FROM_EOF ) ||
                    ( requested_mode == READWRITE_WRITE_FROM_BEGINNING ) ) )
        { /* We have not found the file name in our list and the request is for creation. */

            BFSSemPend();

            temp               = &(f_file_list[first_free_index]);
            temp->offset       = 0;
            temp->size         = 0;
            strcpy(temp->fname,fname);
            temp->created_time = 0; /* OSTimeGet(); */
            temp->mode = requested_mode;

            for (temp_index = 0; temp_index < MAX_SECTORS_PER_FILE; temp_index++)
            {
                temp->sectorTable[temp_index] = NULL;
            }

            BFSSemPost();

            SET_BFS_STATUS ( f_last_err_status, BFS_FILE_OP_SUCCESS );
        }
        else
        {
            if ( file_found_index == BFS_VALUE_INVALID )
            {
                if ( first_free_index == BFS_VALUE_INVALID )
                {
                    SET_BFS_STATUS ( f_last_err_status, BFS_MAX_FILES_SUPPORTED_ALREADY );
                }

                else
                {
                    SET_BFS_STATUS ( f_last_err_status, BFS_ILLEGAL_FILE_OP_MODE );
                }
            }
        }
    }
    else
    {
        SET_BFS_STATUS ( f_last_err_status, BFS_ILLEGAL_PARAMETERS );
    }

    MHC_LOG_INFO(("Exit: temp:0x%x; f_last_err_status:%d", temp, f_last_err_status));

    return ( temp );
}

/*******************************************************************************
*
*    Function Name : BFS_API_Close
*    Description   : Refer to the Function Declaration in the header file for
*                    detailed description.
*    Parameters    :
*    Changes       :
*    Returns       :
*
******************************************************************************/
int BFS_API_Close(BFS_FILE *file_pointer)
{
    int return_value = BFS_VALUE_INVALID;
    DIAG_DECLARE_FUNCTION("BFS_API_Close");

    SET_BFS_STATUS ( f_last_err_status, BFS_ILLEGAL_FILE_OP_MODE );

    if ( file_pointer != NULL )
    {
        if ( file_pointer->mode != UNALLOCATED)
        {
            MHC_LOG_INFO(("Entry: fname:%s; curr_mode:%d", file_pointer->fname, file_pointer->mode));

            file_pointer->mode = CLOSED;  /* Set mode of file to CLOSED */
            file_pointer->offset = 0;     /* Reset the offset */
            return_value = OK;
            SET_BFS_STATUS ( f_last_err_status, BFS_FILE_OP_SUCCESS );
        }
    }
    else
    {
        SET_BFS_STATUS ( f_last_err_status, BFS_ILLEGAL_FILE_HANDLE );
    }

    MHC_LOG_INFO(("Exit: return_value:%d; f_last_err_status:%d", return_value, f_last_err_status));

    return ( return_value );
}


/*******************************************************************************
*
*    Function Name : BFS_API_Flush
*    Description   : Refer to the Function Declaration in the header file for
*                    detailed description.
*    Parameters    :
*    Changes       :
*    Returns       :
*
******************************************************************************/
int BFS_API_Flush(const BFS_FILE *file_pointer)
{
    int return_value = BFS_VALUE_INVALID;

    SET_BFS_STATUS ( f_last_err_status, BFS_ILLEGAL_FILE_OP_MODE );

    if ( file_pointer != NULL )
    {
        if ( ( file_pointer->mode != UNALLOCATED ) &&
             ( file_pointer->mode != CLOSED ) )
        {
            return_value = OK;
            SET_BFS_STATUS ( f_last_err_status, BFS_FILE_OP_SUCCESS );
        }
    }
    else
    {
        SET_BFS_STATUS ( f_last_err_status, BFS_ILLEGAL_FILE_HANDLE );
    }

    return ( return_value );
}


/*******************************************************************************
*
*    Function Name : BFS_API_Write
*    Description   : Refer to the Function Declaration in the header file for
*                    detailed description.
*    Parameters    :
*    Changes       :
*    Returns       :
*
******************************************************************************/
int BFS_API_Write(UBYTE *buf,int size, BFS_FILE *file_pointer)
{
    int        index;
    int        return_value = 0;
    unsigned int bytes_to_write = 0;
    unsigned int bytes_already_written = 0;
    USHORT     tmp_indx;
    int        present_cycle_bytes_to_write = 0;
    UBYTE      *data_ptr = NULL;
    USHORT     sector_to_access = 0;
    DIAG_DECLARE_FUNCTION("BFS_API_Write");

    if ( file_pointer != NULL )
    {
        MHC_LOG_INFO(("Entry: fname:%s; bytes_to_write:%d MAX_SECTORS_PER_FILE:%d",
                      file_pointer->fname, size, MAX_SECTORS_PER_FILE ));
        /* Calculate which sector you got to access */
        sector_to_access = ( file_pointer->offset / BFS_SECTOR_SIZE );
        if ( ( file_pointer->mode != UNALLOCATED ) &&
             ( file_pointer->mode != CLOSED ) )
        {
            if ( ( file_pointer->mode == READONLY ) ||
                 ( sector_to_access >= MAX_SECTORS_PER_FILE ) ||
                 ( ( bytes_to_write = size ) == 0 ) )
            {
                return_value = 0;
                SET_BFS_STATUS ( f_last_err_status, BFS_ILLEGAL_FILE_OP_MODE );
            }
            else
            {
                return_value = BFS_VALUE_INVALID;
            }

            /* See if we have seeked far away and trying to write
             * if so, got to fill the gap(if any) first.
             */

            for ( index = sector_to_access; \
                  ( (index >= 0 ) && ( return_value == BFS_VALUE_INVALID ) );\
                  index-- )
            {
                MHC_LOG_INFO(("Entry: fname:%s; bytes_to_write:%d index:%d, return_value:%d",
                              file_pointer->fname,
                              size,
                              index,
                              return_value));

                if(file_pointer->sectorTable[index] == NULL)
                {
                    file_pointer->sectorTable[index] = (FILE_SECTOR *)GetFreeSector();

                    if ( file_pointer->sectorTable[index] == NULL )
                    { /* so release all the sectors allocated in this loop */
                        for ( tmp_indx = ( index + 1 ); \
                              tmp_indx < sector_to_access; \
                              tmp_indx++)
                        {
                            ReleaseSector((SECTOR_LINKABLE *)file_pointer->sectorTable[tmp_indx]);
                        }
                        return_value = 0;
                    }
                }
                else
                {
                    SET_BFS_STATUS ( f_last_err_status, BFS_NO_MEMORY_AVAILABLE );
                    break;
                }
            }

            while ( ( bytes_already_written < bytes_to_write ) &&
                    ( return_value == BFS_VALUE_INVALID ) &&
                    ( file_pointer->size < MAX_FILE_SIZE ) )
            {
                sector_to_access = ( file_pointer->offset /BFS_SECTOR_SIZE );

                if( file_pointer->sectorTable[sector_to_access] == NULL )
                {
                    file_pointer->sectorTable[sector_to_access] = (FILE_SECTOR *)GetFreeSector();

                    if ( file_pointer->sectorTable[sector_to_access] == NULL )
                    {
                        SET_BFS_STATUS ( f_last_err_status, BFS_NO_MEMORY_AVAILABLE );
                        break;
                    }
                }

                if ( (bytes_to_write - bytes_already_written) < \
                     ( BFS_SECTOR_SIZE - BYTES_IN_SECTOR( file_pointer->offset ) ) )
                {
                    present_cycle_bytes_to_write = ( bytes_to_write - bytes_already_written );
                }
                else
                {
                    present_cycle_bytes_to_write = \
                    ( BFS_SECTOR_SIZE - BYTES_IN_SECTOR( file_pointer->offset ) );
                }

                data_ptr = ( ( file_pointer->sectorTable[sector_to_access])->data + \
                             BYTES_IN_SECTOR( file_pointer->offset ) );

                memcpy(data_ptr, &(buf[bytes_already_written]),
                       present_cycle_bytes_to_write);

                file_pointer->offset += present_cycle_bytes_to_write;

                if ( file_pointer->offset > file_pointer->size )
                {
                    file_pointer->size = file_pointer->offset;
                }

                SET_BFS_STATUS ( f_last_err_status, BFS_FILE_OP_SUCCESS );

                bytes_already_written += present_cycle_bytes_to_write;

                MHC_LOG_INFO(("Entry: fname:%s; bytes_to_write:%d bytes_already_written:%d, return_value:%d",
                              file_pointer->fname, size,
                              bytes_already_written, return_value));
            }

            return_value = bytes_already_written;
        }
        else
        {
            SET_BFS_STATUS ( f_last_err_status, BFS_ILLEGAL_FILE_OP_MODE);
        }
    }
    else
    {
        SET_BFS_STATUS ( f_last_err_status, BFS_ILLEGAL_FILE_HANDLE );
    }

    MHC_LOG_INFO(("Exit: bytes_written:%d; f_last_err_status:%d",
                  return_value, f_last_err_status ));

    return ( return_value );
}


/*******************************************************************************
*
*    Function Name : BFS_API_Read
*    Description   : Refer to the Function Declaration in the header file for
*                    detailed description.
*    Parameters    :
*    Changes       :
*    Returns       :
*
******************************************************************************/
int BFS_API_Read(UBYTE* buf, int size, BFS_FILE *file_pointer)
{
    unsigned int bytes_to_read = 0;
    unsigned int bytes_already_read = 0;
    int return_value = BFS_VALUE_INVALID;
    int present_cycle_bytes_to_read = 0;
    UBYTE *data_ptr = NULL;
    USHORT sector_to_access = 0;
    DIAG_DECLARE_FUNCTION("BFS_API_Read");

    if ( file_pointer != NULL )
    {
        if ( ( file_pointer->mode != UNALLOCATED ) && ( file_pointer->mode != CLOSED ) )
        { /* The file must be present and should not be closed */
            MHC_LOG_INFO(("Entry: size_to_read:%d; filename:%s",
                          size, file_pointer->fname ));
            if ( ( file_pointer->mode == WRITEONLY ) ||    /* The file must be in ReadOnly or ReadWrite. */
                 ( file_pointer->offset >= file_pointer->size ) ||   /* We should not already be at the EoF. */
                 ( ( bytes_to_read = size ) == 0) )
            {
                return_value = 0;
                SET_BFS_STATUS ( f_last_err_status, BFS_ILLEGAL_FILE_OP_MODE );
            }

            if ( ( file_pointer->offset + bytes_to_read ) >= file_pointer->size ) /* No of bytes to read must be within EoF. */
            {  /* If request is more than available, give only as much is available. */
                bytes_to_read = file_pointer->size - file_pointer->offset;
            }

            if ( return_value == BFS_VALUE_INVALID ) /* This means that all the params and conditions are satisfied. */
            {
                sector_to_access = ( file_pointer->offset / BFS_SECTOR_SIZE );

                while ( ( bytes_already_read < bytes_to_read ) &&
                        ( file_pointer->sectorTable[sector_to_access] != NULL ) )
                {
                    data_ptr = (file_pointer->sectorTable[sector_to_access])->data + BYTES_IN_SECTOR( file_pointer->offset );

                    /* Calculate how many bytes to read in this cycle */
                    if ( ( bytes_to_read - bytes_already_read ) < ( BFS_SECTOR_SIZE - BYTES_IN_SECTOR( file_pointer->offset ) ) )
                    {
                        present_cycle_bytes_to_read = (bytes_to_read - bytes_already_read);
                    }
                    else
                    {
                        present_cycle_bytes_to_read = ( BFS_SECTOR_SIZE - BYTES_IN_SECTOR( file_pointer->offset ) );
                    }

                    /* Read/copy data into buff given */
                    memcpy(((UBYTE*)&(buf[bytes_already_read])), data_ptr, present_cycle_bytes_to_read);

                    file_pointer->offset += present_cycle_bytes_to_read;

                    bytes_already_read += present_cycle_bytes_to_read;

                    sector_to_access = ( file_pointer->offset / BFS_SECTOR_SIZE );
                }

                SET_BFS_STATUS ( f_last_err_status, BFS_FILE_OP_SUCCESS );

                return_value = bytes_already_read;
            }
        }
        else
        {
            SET_BFS_STATUS ( f_last_err_status, BFS_ILLEGAL_FILE_OP_MODE );

        }
    }
    else
    {
        SET_BFS_STATUS ( f_last_err_status, BFS_ILLEGAL_FILE_HANDLE );
    }

    MHC_LOG_INFO(("Exit: bytes_read:%d; f_last_err_status:%d",
                  return_value, f_last_err_status ));

    return return_value;
}


/*******************************************************************************
*
*    Function Name : BFS_API_Seek
*    Description   : Refer to the Function Declaration in the header file for
*                    detailed description.
*    Parameters    :
*    Changes       :
*    Returns       :
*
******************************************************************************/
int BFS_API_Seek( BFS_FILE *file_pointer, ULONG offset, SEEK_TYPE origin)
{
    int resultant_offset = BFS_VALUE_INVALID;
    DIAG_DECLARE_FUNCTION("BFS_API_Seek");

    SET_BFS_STATUS ( f_last_err_status, BFS_ILLEGAL_FILE_OP_MODE );

    if ( file_pointer != NULL )
    {
        if ( ( file_pointer->mode != UNALLOCATED) && ( file_pointer->mode != CLOSED ) )
        {
            if ( origin == SEEK_FROM_FILE_BEGIN )
            {
                resultant_offset = offset;
            }
            else if ( origin == SEEK_FROM_CURR_OFFSET )
            {
                resultant_offset = file_pointer->offset + offset;
            }
            else if ( origin == SEEK_FROM_FILE_END )
            {
                resultant_offset = file_pointer->size + offset;
            }
        }

        if ( resultant_offset != BFS_VALUE_INVALID )
        {
            file_pointer->offset = resultant_offset; /* Update the offset */
            resultant_offset = OK;
            SET_BFS_STATUS ( f_last_err_status, BFS_FILE_OP_SUCCESS );
        }
    }
    else
    {
        SET_BFS_STATUS ( f_last_err_status, BFS_ILLEGAL_FILE_HANDLE );
    }

     MHC_LOG_INFO(("Exit: resultant_offset:%d; f_last_err_status:%d",
                   resultant_offset, f_last_err_status ));

    return ( resultant_offset );
}


/*******************************************************************************
*
*    Function Name : BFS_API_Tell
*    Description   : Refer to the Function Declaration in the header file for
*                    detailed description.
*    Parameters    :
*    Changes       :
*    Returns       :
*
******************************************************************************/
int BFS_API_Tell(BFS_FILE *file_pointer)
{
    int return_value = BFS_VALUE_INVALID;
    DIAG_DECLARE_FUNCTION("BFS_API_Tell");

    SET_BFS_STATUS ( f_last_err_status, BFS_ILLEGAL_FILE_OP_MODE );

    if ( file_pointer != NULL )
    {
        if ( ( file_pointer->mode != UNALLOCATED ) &&
             ( file_pointer->mode != CLOSED ) )
        {
            return_value = file_pointer->offset;
            SET_BFS_STATUS ( f_last_err_status, BFS_FILE_OP_SUCCESS );
        }
    }
    else
    {
        SET_BFS_STATUS ( f_last_err_status, BFS_ILLEGAL_FILE_HANDLE );
    }

     MHC_LOG_INFO(("Exit: bytes_read:%d; f_last_err_status:%d",
                   return_value, f_last_err_status ));

    return ( return_value );
}

/*******************************************************************************
*
*    Function Name : BFS_API_Delete
*    Description   : Refer to the Function Declaration in the header file for
*                    detailed description.
*    Parameters    :
*    Changes       :
*    Returns       :
*
******************************************************************************/
int BFS_API_Delete(char *fname)
{
    int file_index = BFS_VALUE_INVALID;
    unsigned int temp_index = BFS_VALUE_INVALID;
    int return_value = BFS_VALUE_INVALID;
    BFS_FILE *temp = NULL;
    DIAG_DECLARE_FUNCTION("BFS_API_Delete");

    SET_BFS_STATUS ( f_last_err_status, BFS_ILLEGAL_FILE_OP_MODE );

    if ( fname != NULL )
    {
        MHC_LOG_INFO(("Entry: fname:%s", fname ));

        for (file_index = 0; file_index < BFS_MAX_NUM_FILES ; file_index++)
        {
            if ( f_file_list[file_index].mode != UNALLOCATED )
            {
                if(strcmp(fname,f_file_list[file_index].fname) == 0 )
                {
                    break;
                }
            }
        }

        if ( file_index < BFS_MAX_NUM_FILES )
        {
            if ( f_file_list[file_index].mode == CLOSED )
            {
                temp           = &(f_file_list[file_index]);

                for ( temp_index = 0u; temp_index < MAX_SECTORS_PER_FILE; temp_index++)
                { /* Release all sectors allocated to this file */
                    if ( temp->sectorTable[temp_index] != NULL )
                    {
                        ReleaseSector((SECTOR_LINKABLE *)temp->sectorTable[temp_index]);
                        temp->sectorTable[temp_index] = NULL;
                    }
                }

                BFSSemPend();

                temp->fname[0] = 0;
                temp->mode     = UNALLOCATED;
                temp->offset   = 0;
                temp->size     = 0;

                BFSSemPost();

                return_value = OK;
                SET_BFS_STATUS ( f_last_err_status, BFS_FILE_OP_SUCCESS );
            }
        }
        else
        {
            SET_BFS_STATUS ( f_last_err_status, BFS_ILLEGAL_PARAMETERS );
        }
    }
    else
    {
         SET_BFS_STATUS ( f_last_err_status, BFS_ILLEGAL_PARAMETERS );
    }

    MHC_LOG_INFO(("return_value:%d; f_last_err_status:%d", return_value,
                  f_last_err_status ));

    return ( return_value );
}

/*******************************************************************************
*
*    Function Name : BFS_API_Feof
*    Description   : Refer to the Function Declaration in the header file for
*                    detailed description.
*    Parameters    :
*    Changes       :
*    Returns       :
*
******************************************************************************/
int BFS_API_Feof(BFS_FILE *file_pointer)
{
    int return_value = BFS_VALUE_INVALID;

    if ( file_pointer != NULL )
    {
        if ( file_pointer->offset >= file_pointer->size )
        {
            return_value = BFS_VALUE_INVALID;
        }
        else
        {
            return_value = OK;
        }

        SET_BFS_STATUS ( f_last_err_status, BFS_FILE_OP_SUCCESS );
    }
    else
    {
        SET_BFS_STATUS ( f_last_err_status, BFS_ILLEGAL_FILE_HANDLE );
    }

    return ( return_value );
}


/*******************************************************************************
*
*    Function Name : BFS_API_Rename
*    Description   : Refer to the Function Declaration in the header file for
*                    detailed description.
*    Parameters    :
*                  :
*    Changes       :
*    Returns       :
*
******************************************************************************/
int BFS_API_Rename ( const char * oldname, const char * newname )
{
    int index;
    int index_of_file_to_rename = BFS_VALUE_INVALID;
    int return_value = BFS_VALUE_INVALID;
    int index_of_same_name_file = BFS_VALUE_INVALID;
    DIAG_DECLARE_FUNCTION("BFS_API_Rename");

    SET_BFS_STATUS ( f_last_err_status, BFS_ILLEGAL_FILE_OP_MODE );

    if ( ( oldname != NULL ) &&
         ( newname != NULL ) )
    {
        for(index = 0 ; index < BFS_MAX_NUM_FILES; index++)
        {
            if( strcmp( f_file_list[index].fname, oldname) == 0 )
            {
                index_of_file_to_rename = index;
                MHC_LOG_INFO(("File with given name found" ));
                break;
            }
        }

        /* We should not allow two files with same name to be present within BFS
         * Hence if the new name to be assigned matches with any of the existing
         * files, we should not allow the renaming of the file. Hence the below
         * for() loop.
         */
        for(index = 0 ; index < BFS_MAX_NUM_FILES; index++)
        {
            if( strcmp( f_file_list[index].fname, newname) == 0 )
            {
                index_of_same_name_file = index;
                MHC_LOG_INFO(("File with given new name already exists!!" ));
                break;
            }
        }

        if ( ( index_of_file_to_rename < BFS_MAX_NUM_FILES ) &&
             ( f_file_list[index_of_file_to_rename].mode == CLOSED ) &&
             ( index_of_same_name_file == BFS_VALUE_INVALID ) )
        {
            BFSSemPend();
            strcpy(f_file_list[index_of_file_to_rename].fname , newname);
            BFSSemPost();
            return_value = OK;
            SET_BFS_STATUS ( f_last_err_status, BFS_FILE_OP_SUCCESS );
        }
    }
    else
    {
        SET_BFS_STATUS ( f_last_err_status, BFS_ILLEGAL_PARAMETERS );
    }

    MHC_LOG_INFO(("return_value:%d; f_last_err_status:%d", return_value,
                  f_last_err_status ));

    return ( return_value );
}


/*******************************************************************************
*
*    Function Name : BFS_API_Rewind
*    Description   : Refer to the Function Declaration in the header file for
*                    detailed description.
*    Parameters    :
*    Changes       :
*    Returns       :
*
******************************************************************************/
int BFS_API_Rewind(BFS_FILE *file_pointer)
{
    int return_value = BFS_VALUE_INVALID;

    if( file_pointer != NULL )
    {
        return_value = BFS_API_Seek( file_pointer, 0, SEEK_FROM_FILE_BEGIN );
        SET_BFS_STATUS ( f_last_err_status, BFS_FILE_OP_SUCCESS );
    }
    else
    {
        SET_BFS_STATUS ( f_last_err_status, BFS_ILLEGAL_FILE_HANDLE );
    }

    return ( return_value );
}


/*******************************************************************************
*
*    Function Name : BFS_API_Format
*    Description   : Refer to the Function Declaration in the header file for
*                    detailed description.
*    Parameters    :
*    Changes       :
*    Returns       :
*
******************************************************************************/
void BFS_API_Format(void)
{
    int i;

    BFSSemPend();

    for (i = 0; i < BFS_MAX_NUM_FILES; i++)
    {
        if ( f_file_list[i].mode != UNALLOCATED )
        {
            BFS_API_Delete(f_file_list[i].fname);
        }
        SET_BFS_STATUS ( f_last_err_status, BFS_FILE_OP_SUCCESS );
    }

    BFSSemPost();
}

/*******************************************************************************
*
*    Function Name : BFS_API_GetLastError
*    Description   : Refer to the Function Declaration in the header file for
*                    detailed description.
*    Parameters    :
*    Changes       :
*    Returns       :
*
******************************************************************************/
void BFS_API_GetLastError(BFS_STATUS *status )
{
    if ( status != NULL )
    {
        *status = f_last_err_status;
    }
}

/*******************************************************************************
*
*    Function Name : BFS_API_GetFreeSpaceLeft
*    Description   : Refer to the Function Declaration in the header file for
*                    detailed description.
*    Parameters    :
*    Changes       :
*    Returns       :
*
******************************************************************************/
int BFS_API_GetFreeSpaceLeft(void)
{
    return ( f_bfs_free_memory_available );
}

/*******************************************************************************
*
*    Function Name : BFS_API_GetFileSize
*    Description   : Returns file size.
*
*    Parameters    : file name
*    Changes       : NONE
*    Returns       : File size in bytes.
*
******************************************************************************/
int BFS_API_GetFileSize(char *file_name, unsigned int *size_in_bytes)
{
    int index;
    int err_val = 1;

    *size_in_bytes  = 0;

    for (index = 0; index < BFS_MAX_NUM_FILES; index++)
    {
        if ((f_file_list[index].mode!= UNALLOCATED)
            && (strcmp(file_name, f_file_list[index].fname) == 0))
        {
            *size_in_bytes = f_file_list[index].size;
            err_val = 0;
            break;
        }
    }
    return err_val;
}

/*******************************************************************************
*
*    Function Name : BFS_API_MemoryStatus
*    Description   : Returns used memory nd free memory size.
*
*    Parameters    : free_mem, used_mem
*    Changes       : NONE
*    Returns       : used and free sizes in byte.
*
******************************************************************************/
void BFS_API_MemoryStatus(unsigned int *free_mem, unsigned int *used_mem)
{
    *free_mem   = f_bfs_free_memory_available;
    *used_mem   = (BFS_MAX_MEMORY_ALLOCATED - f_bfs_free_memory_available);
}


/*******************************************************************************
*
*    Function Name : BFS_MOCK_IsFileClosed
*    Description   : this function will just check and confirm whether the
*                    file is already in CLOSED state or not.
*    Parameters    :
*    Changes       :
*    Returns       : 1 - if file is not yet closed
*                    0 - if file is closed already
					 0xFFFF - otherwise
*
******************************************************************************/
bool BFS_MOCK_IsFileClosed(char *p_file_name)
{
    BFS_FILE *p_file_data = f_file_list;
    bool     return_value = false;
    int      loopvar = 0;

    DIAG_DECLARE_FUNCTION("BFS_API_Close");

    SET_BFS_STATUS ( f_last_err_status, BFS_ILLEGAL_FILE_OP_MODE );

    if (p_file_name != NULL)
    {
        for (loopvar = 0; loopvar < BFS_MAX_NUM_FILES; loopvar++)
        {
            if (p_file_data[loopvar].mode != UNALLOCATED)
            {
                if (strncmp(p_file_data[loopvar].fname, p_file_name, BFS_MAX_FILE_NAME_LEN) == 0)
                {
                    if (p_file_data[loopvar].mode == CLOSED)
                    {
                        return_value = true;
                    }
                    break;
                }
            }
        }
    }
    MHC_LOG_INFO(("Exit: return_value:%d; f_last_err_status:%d", return_value, f_last_err_status ));

    return ( return_value );
}

#ifdef BFS_DETAILED_DUMP
/*******************************************************************************
*
*    Function Name : print_sector_details
*    Description   :
*
*    Parameters    :
*    Changes       :
*    Returns       :
*
******************************************************************************/
void print_sector_details(BFS_FILE *file_pointer)
{
    int index;
    USHORT number_of_sectors_allocated = 0;
    DIAG_DECLARE_FUNCTION("BFS print_sector_details");

    for ( index = 0; index < MAX_SECTORS_PER_FILE; index++ )
    {
        if ( file_pointer->sectorTable[index] != NULL )
        {
            number_of_sectors_allocated++;
            MHC_LOG_INFO(("index:%d; sector_addr:0x%x", index, file_pointer->sectorTable[index] ));

        }
    }
    MHC_LOG_INFO(("Num of sectors ==> %d", number_of_sectors_allocated ));
}

/*******************************************************************************
*
*    Function Name : print_all_files_details
*    Description   :
*
*    Parameters    :
*    Changes       :
*    Returns       :
*
******************************************************************************/
void print_all_files_details(bool print_detailed_sector_data )
{
    USHORT index = 0;
    DIAG_DECLARE_FUNCTION("BFS print_all_files_details");

    MHC_LOG_INFO(("\n--------------- DETAILS OF FILES IN BFS-START -------------"));;

    for ( index = 0; index < BFS_MAX_NUM_FILES; index++)
    {
        if ( f_file_list[index].mode != UNALLOCATED )
        {
            MHC_LOG_INFO(("Name:%s; offset:%d; size:%d;created_time:%d",
                          f_file_list[index].fname,
                          f_file_list[index].offset,
                          f_file_list[index].size,
                          f_file_list[index].created_time ));

            if ( print_detailed_sector_data == true )
            {
                print_sector_details(&(f_file_list[index]));
            }
        }
    }


    MHC_LOG_INFO(("\n--------------- DETAILS OF FILES IN BFS-END -------------"));
}
#endif /* BFS_DETAILED_DUMP */

#else  /* Feature is not supported/ */

BFS_FILE* BFS_API_Open(const char *fname, BFS_FILE_MODE_SUPPORTED requested_mode)
{
    return ( NULL );
}

int BFS_API_Close(BFS_FILE *file_pointer)
{
    return ( BFS_FEATURE_NOT_SUPPORTED );
}

int BFS_API_Flush(const BFS_FILE *file_pointer)
{
    return ( BFS_FEATURE_NOT_SUPPORTED );
}

int BFS_API_Write(UBYTE *buf,int size, BFS_FILE *file_pointer)
{
    return ( BFS_FEATURE_NOT_SUPPORTED );
}

int BFS_API_Read(UBYTE* buf, int size, BFS_FILE *file_pointer)
{
    return ( BFS_FEATURE_NOT_SUPPORTED );
}

int BFS_API_Seek( BFS_FILE *file_pointer, ULONG offset, SEEK_TYPE origin)
{
    return ( BFS_FEATURE_NOT_SUPPORTED );
}

int BFS_API_Tell(BFS_FILE *file_pointer)
{
    return ( BFS_FEATURE_NOT_SUPPORTED );
}

int BFS_API_Delete(char *fname)
{
    return ( BFS_FEATURE_NOT_SUPPORTED );
}

int BFS_API_Feof(BFS_FILE *file_pointer)
{
    return ( BFS_FEATURE_NOT_SUPPORTED );
}

int BFS_API_Rename ( const char * oldname, const char * newname )
{
    return ( BFS_FEATURE_NOT_SUPPORTED );
}

int BFS_API_Rewind(BFS_FILE *file_pointer)
{
    return ( BFS_FEATURE_NOT_SUPPORTED );
}

void BFS_API_Format(void)
{
}

void BFS_API_GetLastError(BFS_STATUS *status )
{
}

int BFS_API_GetFreeSpaceLeft(void)
{
    return ( BFS_FEATURE_NOT_SUPPORTED );
}


bool BFS_MOCK_IsFileClosed(char *p_file_name)
{
    return 0;
}

#endif /* BFS_USED */
