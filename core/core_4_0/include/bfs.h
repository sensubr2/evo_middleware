/*******************************************************************************
*  Copyright (c) 2008  : NDS
*
*  P R O P R I E T A R Y    &     C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS . without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
********************************************************************************
*
*  Project Name        : Compact Database
*  Task/Module Name    : CDB
*  File Name           : bfs.h
*  Author              : Chethan
*  Creation Date       :
*
*  Description         : Block File System includes
*
*******************************************************************************/

#ifndef _INCLUDE_BFS_H_
#define _INCLUDE_BFS_H_

/**************
 *  Defines         *
 **************/

/*! \ingroup bfs_defines
 * \brief   general defines used in BFS
 * @{
 */

#ifndef UINT
#define UINT unsigned int
#endif

/*! \brief File Structure Information */
typedef struct _FILE_SECTOR_
{
    struct _FILE_SECTOR_ *next;
}FILE_SECTOR;

#define BFS_MAX_FILE_NAME_LEN                                       ( 100 )
#define BFS_VALUE_INVALID                                           ( 0xFFFF )
#define BYTES_IN_SECTOR(a,b)                                        ( (a) % (b) )
#define SET_BFS_STATUS(field, status)                               (field = status) 
#define BFS_PARTITION_NAME_LENGTH                                   ( 2 )
#define BFS_MAX_NO_OF_PARTITIONS                                    ( 4 )

#ifndef BFS_USED
#define BFS_MAX_MEMORY_ALLOCATED_PARTITION_A                        ( 0 )
#define BFS_MAX_MEMORY_ALLOCATED_PARTITION_B                        ( 0 )
#define BFS_MAX_MEMORY_ALLOCATED_PARTITION_C                        ( 0 )
#define BFS_MAX_MEMORY_ALLOCATED_PARTITION_D                        ( 0 )
#define BFS_MAX_NUMBER_OF_SECTORS_PER_FILE_PARTITION_A              ( 0 )
#define BFS_MAX_NUMBER_OF_SECTORS_PER_FILE_PARTITION_B              ( 0 )
#define BFS_MAX_NUMBER_OF_SECTORS_PER_FILE_PARTITION_C              ( 0 )
#define BFS_MAX_NUMBER_OF_SECTORS_PER_FILE_PARTITION_D              ( 0 )
#define BFS_MAX_NUM_FILES_PARTITION_B                               ( 0 )
#else

#ifdef BFS_MAX_MEMORY_ALLOCATED
    #define BFS_MAX_MEMORY_ALLOCATED_PARTITION_A                    ( BFS_MAX_MEMORY_ALLOCATED )
#endif /* BFS_MAX_MEMORY_ALLOCATED */

#if ((!defined (BFS_MAX_MEMORY_ALLOCATED_PARTITION_A)) && (!defined (BFS_MAX_MEMORY_ALLOCATED_PARTITION_B)) && \
     (!defined (BFS_MAX_MEMORY_ALLOCATED_PARTITION_C)) && (!defined (BFS_MAX_MEMORY_ALLOCATED_PARTITION_D)))
#error "Cant use BFS without allocating memory."
#endif

#ifdef BFS_MAX_MEMORY_ALLOCATED_PARTITION_A

    /* Sector Size of the bfs partition A */
    #ifndef BFS_SECTOR_SIZE_PARTITION_A
    #define BFS_SECTOR_SIZE_PARTITION_A                             ( 4 * 1024 )
    #endif /* !BFS_SECTOR_SIZE_PARTITION_A */

    /* Maximum number of files can exist bfs partition A */
    #ifndef BFS_MAX_NUM_FILES_PARTITION_A
    #define BFS_MAX_NUM_FILES_PARTITION_A                           ( 50 )
    #endif /* !BFS_MAX_NUM_FILES_PARTITION_A */

    #define BFS_MAX_NUMBER_OF_SECTORS_PARTITION_A                   ( BFS_MAX_MEMORY_ALLOCATED_PARTITION_A / ( (sizeof ( FILE_SECTOR )) + BFS_SECTOR_SIZE_PARTITION_A ))

    /* Maximum size a single file can grow in bfs partition A */
    #ifndef BFS_MAX_FILE_SIZE_PARTITION_A
        #define BFS_MAX_NUMBER_OF_SECTORS_PER_FILE_PARTITION_A      ( BFS_MAX_NUMBER_OF_SECTORS_PARTITION_A )
        #define BFS_MAX_FILE_SIZE_PARTITION_A                       ( BFS_SECTOR_SIZE_PARTITION_A * BFS_MAX_NUMBER_OF_SECTORS_PER_FILE_PARTITION_A )
    #else
        #define BFS_MAX_NUMBER_OF_SECTORS_PER_FILE_PARTITION_A      ( (BFS_MAX_FILE_SIZE_PARTITION_A / BFS_SECTOR_SIZE_PARTITION_A) + 1 )
    #endif /* BFS_MAX_FILE_SIZE_PARTITION_A */

#else
    #define BFS_MAX_MEMORY_ALLOCATED_PARTITION_A                    ( 0 )
    #define BFS_SECTOR_SIZE_PARTITION_A                             ( 0 )
    #define BFS_MAX_NUM_FILES_PARTITION_A                           ( 0 )
    #define BFS_MAX_NUMBER_OF_SECTORS_PARTITION_A                   ( 0 )
    #define BFS_MAX_FILE_SIZE_PARTITION_A                           ( 0 )
    #define BFS_MAX_NUMBER_OF_SECTORS_PER_FILE_PARTITION_A          ( 0 )
#endif


#ifdef BFS_MAX_MEMORY_ALLOCATED_PARTITION_B

    /* Sector Size of the bfs partition B */
    #ifndef BFS_SECTOR_SIZE_PARTITION_B
    #define BFS_SECTOR_SIZE_PARTITION_B                             ( 2 * 1024 )
    #endif /* !BFS_SECTOR_SIZE_PARTITION_B */

    /* Maximum number of files can exist bfs partition B */
    #ifndef BFS_MAX_NUM_FILES_PARTITION_B
    #define BFS_MAX_NUM_FILES_PARTITION_B                           ( 100 )
    #endif /* !BFS_MAX_NUM_FILES_PARTITION_B */

    #define BFS_MAX_NUMBER_OF_SECTORS_PARTITION_B                   ( BFS_MAX_MEMORY_ALLOCATED_PARTITION_B / ( (sizeof ( FILE_SECTOR )) + BFS_SECTOR_SIZE_PARTITION_B ))

    /* Maximum number of file size for Partition B */
    #ifndef BFS_MAX_FILE_SIZE_PARTITION_B
        #define BFS_MAX_NUMBER_OF_SECTORS_PER_FILE_PARTITION_B      ( BFS_MAX_NUMBER_OF_SECTORS_PARTITION_B )
        #define BFS_MAX_FILE_SIZE_PARTITION_B                       ( BFS_SECTOR_SIZE_PARTITION_B * BFS_MAX_NUMBER_OF_SECTORS_PER_FILE_PARTITION_B )
    #else
        #define BFS_MAX_NUMBER_OF_SECTORS_PER_FILE_PARTITION_B      ( (BFS_MAX_FILE_SIZE_PARTITION_B / BFS_SECTOR_SIZE_PARTITION_B) + 1 )
    #endif /* BFS_MAX_FILE_SIZE_PARTITION_B */

#else
    #define BFS_MAX_MEMORY_ALLOCATED_PARTITION_B                    ( 0 )
    #define BFS_SECTOR_SIZE_PARTITION_B                             ( 0 )
    #define BFS_MAX_NUM_FILES_PARTITION_B                           ( 0 )
    #define BFS_MAX_NUMBER_OF_SECTORS_PARTITION_B                   ( 0 )
    #define BFS_MAX_FILE_SIZE_PARTITION_B                           ( 0 )
    #define BFS_MAX_NUMBER_OF_SECTORS_PER_FILE_PARTITION_B          ( 0 )
#endif

#ifdef BFS_MAX_MEMORY_ALLOCATED_PARTITION_C

    /* Sector Size of the bfs partition C */
    #ifndef BFS_SECTOR_SIZE_PARTITION_C
    #define BFS_SECTOR_SIZE_PARTITION_C                             ( 4 * 1024 )
    #endif /* !BFS_SECTOR_SIZE_PARTITION_C */

    /* Maximum number of files can exist bfs partition C */
    #ifndef BFS_MAX_NUM_FILES_PARTITION_C
    #define BFS_MAX_NUM_FILES_PARTITION_C                           ( 5 )
    #endif /* !BFS_MAX_NUM_FILES_PARTITION_C */

    #define BFS_MAX_NUMBER_OF_SECTORS_PARTITION_C                   ( BFS_MAX_MEMORY_ALLOCATED_PARTITION_C / ( (sizeof ( FILE_SECTOR )) + BFS_SECTOR_SIZE_PARTITION_C ))

    /* Maximum number of file size for Partition C */
    #ifndef BFS_MAX_FILE_SIZE_PARTITION_C
        #define BFS_MAX_NUMBER_OF_SECTORS_PER_FILE_PARTITION_C      ( BFS_MAX_NUMBER_OF_SECTORS_PARTITION_C )
        #define BFS_MAX_FILE_SIZE_PARTITION_C                       ( BFS_SECTOR_SIZE_PARTITION_C * BFS_MAX_NUMBER_OF_SECTORS_PER_FILE_PARTITION_C )
    #else
        #define BFS_MAX_NUMBER_OF_SECTORS_PER_FILE_PARTITION_C      ( (BFS_MAX_FILE_SIZE_PARTITION_C / BFS_SECTOR_SIZE_PARTITION_C) + 1 )
    #endif /* BFS_MAX_FILE_SIZE_PARTITION_C */

#else
    #define BFS_MAX_MEMORY_ALLOCATED_PARTITION_C                    ( 0 )
    #define BFS_SECTOR_SIZE_PARTITION_C                             ( 0 )
    #define BFS_MAX_NUM_FILES_PARTITION_C                           ( 0 )
    #define BFS_MAX_NUMBER_OF_SECTORS_PARTITION_C                   ( 0 )
    #define BFS_MAX_FILE_SIZE_PARTITION_C                           ( 0 )
    #define BFS_MAX_NUMBER_OF_SECTORS_PER_FILE_PARTITION_C          ( 0 )
#endif

#ifdef BFS_MAX_MEMORY_ALLOCATED_PARTITION_D
    /* Sector Size of the bfs partition D */
    #ifndef BFS_SECTOR_SIZE_PARTITION_D
    #define BFS_SECTOR_SIZE_PARTITION_D                             ( 4 * 1024 )
    #endif /* !BFS_SECTOR_SIZE_PARTITION_D */

    /* Maximum number of files can exist bfs partition D */
    #ifndef BFS_MAX_NUM_FILES_PARTITION_D
    #define BFS_MAX_NUM_FILES_PARTITION_D                           ( 4 )
    #endif /* !BFS_MAX_NUM_FILES_PARTITION_D */

    #define BFS_MAX_NUMBER_OF_SECTORS_PARTITION_D                   ( BFS_MAX_MEMORY_ALLOCATED_PARTITION_D / ( (sizeof ( FILE_SECTOR )) + BFS_SECTOR_SIZE_PARTITION_D ))

    /* Maximum number of file size for Partition D */
    #ifndef BFS_MAX_FILE_SIZE_PARTITION_D
        #define BFS_MAX_NUMBER_OF_SECTORS_PER_FILE_PARTITION_D      ( BFS_MAX_NUMBER_OF_SECTORS_PARTITION_D )
        #define BFS_MAX_FILE_SIZE_PARTITION_D                       ( BFS_SECTOR_SIZE_PARTITION_D * BFS_MAX_NUMBER_OF_SECTORS_PER_FILE_PARTITION_D )
    #else
        #define BFS_MAX_NUMBER_OF_SECTORS_PER_FILE_PARTITION_D      ( (BFS_MAX_FILE_SIZE_PARTITION_D / BFS_SECTOR_SIZE_PARTITION_D) + 1 )
    #endif /* BFS_MAX_FILE_SIZE_PARTITION_D */

#else
    #define BFS_MAX_MEMORY_ALLOCATED_PARTITION_D                    ( 0 )
    #define BFS_SECTOR_SIZE_PARTITION_D                             ( 0 )
    #define BFS_MAX_NUM_FILES_PARTITION_D                           ( 0 )
    #define BFS_MAX_NUMBER_OF_SECTORS_PARTITION_D                   ( 0 )
    #define BFS_MAX_FILE_SIZE_PARTITION_D                           ( 0 )
    #define BFS_MAX_NUMBER_OF_SECTORS_PER_FILE_PARTITION_D          ( 0 )
#endif

#endif /* BFS_USED */

/*! @} */

/**************
 *  typedefs  *
 **************/

/*! \ingroup bfs_enumerations
     * @{
     */

/*! \brief Various files modes that are supported by BFS */
typedef enum _BFS_FILE_MODE_SUPPORTED_
{
    UNALLOCATED,
    CLOSED,
    READONLY,                       /* "rb" mode equivalent; Open existing file
                                     * in readonly mode */
    WRITEONLY,                      /* "wb" mode equivalent; Open/Create a file
                                     * in Write mode.
                                     * If file exists, it will be truncated */
    READWRITE_WRITE_FROM_EOF,       /* "ab+" Open for append; Open for wirting
                                     * if the file exists Or create if it does
                                     * not exist */
    READWRITE_WRITE_FROM_BEGINNING, /* "wb+" mode equivalent; Open/Create file
                                     * in read-write mode.
                                     * If file exists, it will be truncated */
    READ_WRITE_ONLY,                /* "rb+" mode equivalent; Open existing file
                                     * in read-write mode */
    BFS_FILE_MODE_SUPPORTED_END     /* no more mode supported */
} BFS_FILE_MODE_SUPPORTED;

/*! \brief Various references for seeking within a file */
typedef enum _SEEK_TYPE_
{
    SEEK_FROM_FILE_BEGIN,
    SEEK_FROM_CURR_OFFSET,
    SEEK_FROM_FILE_END
} SEEK_TYPE;

/*! \brief Various types of status possible */
typedef enum _BFS_STATUS_
{
    BFS_FILE_OP_SUCCESS,
    BFS_ILLEGAL_FILE_OP_MODE,
    BFS_ILLEGAL_PARAMETERS,
    BFS_MULTIPLE_OPENS_NOT_SUPPORTED,
    BFS_MAX_FILES_SUPPORTED_ALREADY,
    BFS_ILLEGAL_FILE_HANDLE,
    BFS_NO_MEMORY_AVAILABLE,
    BFS_NOT_INITIALISED,
    BFS_FEATURE_NOT_SUPPORTED,
    BFS_EOF_REACHED,
    BFS_READY
} BFS_STATUS;

typedef enum _BFS_PARTITION_TYPE_
{
    BFS_PARTITION_A,
    BFS_PARTITION_B,
    BFS_PARTITION_C,
    BFS_PARTITION_D,
    BFS_PARTITION_INVALID = 0xFF
}BFS_PARTITION_TYPE;

typedef FILE_SECTOR     *FILE_SECTOR_TABLE;

/*! \brief Structure to create the linked lists */
typedef struct _SECTOR_LINKABLE_
{
    struct _SECTOR_LINKABLE_ *next;
} SECTOR_LINKABLE;

/*! \brief Structure to maintain the linked list. */
typedef struct _SECTOR_FREE_LIST_STACK_
{
    void (*Push)(struct _SECTOR_FREE_LIST_STACK_ *self, void* node);
    void* (*Pop)(struct _SECTOR_FREE_LIST_STACK_ *self);
    SECTOR_LINKABLE *top;
    ULONG item_count;
} SECTOR_FREE_LIST_STACK;

typedef struct _bfs_file_
{
    char                     fname[BFS_MAX_FILE_NAME_LEN];
    UINT                     size;
    ULONG                    created_time;
    ULONG                    offset;
    BFS_FILE_MODE_SUPPORTED  mode;
    void                     *partition;
    FILE_SECTOR_TABLE        *sectorTable;
} BFS_FILE_INFO;


/* @} */

/**************
 *  structs   *
 **************/

 /*! \ingroup bfs_structures
 * @{
 */

typedef void *BFS_FILE;

/* @} */

/**************
 *  Protos    *
 **************/

void BFSInit(void);

 /************************************************************************
* BFS API FUNCTION PROTOTYPES
************************************************************************/
/*! \ingroup apisvm_functions
 * @{
 */

/*******************************************************************************
 *
 *  Function Name : BFS_API_Open
 ******************************************************************************/
 /*!
 *  \brief          1. This function must be called to open a file with
 *                     appropriate mode by giving the filename. \n
 *                  2. To create a file, open file with write mode by giving
 *                     required filename. \n
 *                  3. You cannot create a file with read mode. \n
 *                  4. Multiple Opens for same file will be rejected. i.e., if
 *                     the file is already opened, the new request will throw
 *                     error. \n
 *                  5. If the open call is successful, it returns the file
 *                     handler and sets the mode of the file appropriately. \n
 *
 *  \post           1. At any stage, appropriate errors are stored in a variable
 *                     which can be obtained by calling BFS_API_GetLastError().\n
 *
 *  \param[in]      char                     *fname
 *  \param[in]      BFS_FILE_MODE_SUPPORTED  requested_mode
 *
 *  \return         Success Case: File Handler ( BFS_FILE* ) \n
 *                  Failure Case: NULL
 *
 ******************************************************************************/
BFS_FILE* BFS_API_Open ( const char *fname,
                         BFS_FILE_MODE_SUPPORTED requested_mode );


/*******************************************************************************
 *
 *  Function Name : BFS_API_Close
 ******************************************************************************/
 /*!
 * \pre             1. The file must have been already created and the same
 *                     handler must be given. \n
 *
 * \brief           1. This function will close the file for which the handler
 *                     has been given. \n
 *                  2. The current offset of the file will be set to 0(zero). \n
 *                  3. The file mode will be set to CLOSED. It can be opened
 *                     again anytime when required. It will not be deleted.\n
 *
 * \post            1. Once Close function is called, any other call to operate
 *                     on the file will lead to error. The file has to be opened
 *                     again before any operation is to be made.\n
 *                  2. At any stage, appropriate errors are stored in a variable
 *                     which can be obtained by calling BFS_API_GetLastError().\n
 *
 *  \param[in]      BFS_FILE *file_pointer
 *
 *  \return         Success Case: 0(zero) \n
 *                  Failure Case: 0xFFFF(BFS_VALUE_INVALID)
 *
 ******************************************************************************/
int BFS_API_Close ( BFS_FILE *file_pointer );


/*******************************************************************************
 *
 *  Function Name : BFS_API_Flush
 ******************************************************************************/
 /*!
 *
 * \brief           1. This function is useful only when the file system is
 *                     working on the flash memory. Since we are using this FS
 *                     for only RAM, this function just acts as a stub. It has
 *                     been supported to keep our FS in line with any open
 *                     source code (ex:SQL) which might use the call. \n
 *                  2. The usual parameter and conditions must satisfy though. \n
 *
 * \post            1. At any stage, appropriate errors are stored in a variable
 *                     which can be obtained by calling BFS_API_GetLastError(). \n
 *
 *  \param[in]      BFS_FILE *file_pointer.
 *
 *  \return         Success Case: 0(zero) \n
 *                  Failure Case: 0xFFFF(BFS_VALUE_INVALID)
 *
 ******************************************************************************/
int BFS_API_Flush ( const BFS_FILE *file_pointer );


/*******************************************************************************
 *
 *  Function Name : BFS_API_Write
 ******************************************************************************/
 /*!
 *  \pre            1. BFS_API_Open must be called before this function.\n
 *                  2. The file must have been opened in "write" mode.\n
 *
 *  \brief          1. This function must be called to write data to a file. \n
 *                  2. The data will be written to the corresponding sectors
 *                     depending on the current file offset. If the sector is
 *                     not yet allocated, it will be allocated and data will be
 *                     written. \n
 *                  3. If the data to be written is more than  the allowed size
 *                     for a file, only maximum allowed size will be written. \n
 *                  4. If the data to be written is not continous, in that case
 *                     also, sectors will be allocated. We do not leave gaps in
 *                     between continous size. \n
 *                  5. If any parameters and condition checks fail, the output
 *                     will be 0(zero) indicating no data has been written to
 *                     file. In case, the data to be written is greater than
 *                     allowed, then the return value will the maximum data that
 &                     is written i.e., max size allowed for a file. \n
 *
 *  \post           1. The total bytes written will be returned and same will be
 *                     updated in the file size. If the offset is less than
 *                     size, no action is taken. \n
 *                  2. At any stage, appropriate errors are stored in a variable
 *                     which can be obtained by calling BFS_API_GetLastError(). \n
 *
 *  \param[in]      UBYTE*      buf  - This is the pointer to the data buffer.
 *  \param[in]      int         size - This is the size of the buffer.
 *  \param[in]      BFS_FILE*   file_pointer
 *
 *  \return         int   Number of bytes written. For explanation, see step 5
 *                        above in the function explanation.
 *
 *
 ******************************************************************************/
int BFS_API_Write ( UBYTE* buf,
                    int size,
                    BFS_FILE* file_pointer);


/*******************************************************************************
 *
 *  Function Name : BFS_API_Read
 ******************************************************************************/
 /*!
 *  \pre          1. BFS_API_Open must be called before this function. \n
 *                2. The file must have been opened in "read" mode. \n
 *
 * \brief         1. This function reads the requested amount of data from the
 *                   current offset. \n
 *                2. If the request is beyond the end of file,
 *                   it will return only the data available from the offset
 *                   till the end of file. \n
 *                3. If the offset is beyond end of file, or bytes to read is
 *                   0(zero), or file is not in read mode, or if there is no
 *                   data available at current offset, no data will be read. \n
 *                4. If any parameters and condition checks fail, the output
 *                   will be 0(zero) indicating no data has been written to
 *                   file. \n
 *
 *  \post         1. At any stage, appropriate errors are stored in a variable
 *                   which can be obtained by calling BFS_API_GetLastError(). \n
 *
 *  \param[in]    int        size  - The amount of data to be read from file.
 *  \param[in]    BFS_FILE*  file_pointer
 *
 *  \parma[out]   UBYTE*     buf   - The data is written to this buffer. This
 *                                   must be allocated by the caller.
 *
 *  \return       Success Case: number of bytes of data that is read. \n
 *                Failure Case: 0(zero)
 *
 ******************************************************************************/
int BFS_API_Read ( UBYTE* buf,
                   int size,
                   BFS_FILE *file_pointer);


/*******************************************************************************
 *
 *  Function Name : BFS_API_Seek
 ******************************************************************************/
 /*!
 *
 * \brief         1. This function will seek the file, i.e., the offset of the
 *                   file will be updated. It does not check for the file mode. \n
 *                2. The caller has the option of indicating the reference of
 *                   file from where the seek is to be done, i.e., from the
 *                   beginning of file, end of file, current offset. \n
 *                3. For proper working of this function, the file must be
 *                   opened. Operationally, this function does not throw error
 *                   if the file is closed, but the value will be lost when you
 *                   re-open it. \n
 *
 *  \post         1. The file offset will be modified and updated as per the
 *                   input value. Till the file is closed, this will be the
 *                   current file offset for any read or write operations. \n
 *                2. At any stage, appropriate errors are stored in a variable
 *                   which can be obtained by calling BFS_API_GetLastError(). \n
 *
 *  \param[in]    BFS_FILE*  file_pointer
 *  \param[in]    ULONG      offset   - The offset to which the seek has to be
 *                                      performed.
 *  \param[in]    SEEK_TYPE  origin    - The position from where the seek has to
 *                                       be performed, i.e., from the beginning,
 *                                       current offset or end of file.
 *
 *  \parma[out]    None.
 *
 *  \return        Success Case: 0(zero)  \n
 *                 Failure Case: 0xFFFF(BFS_VALUE_INVALID)
 *
 ******************************************************************************/
int BFS_API_Seek ( BFS_FILE *file_pointer,
                   ULONG offset,
                   SEEK_TYPE origin);


/*******************************************************************************
 *
 *  Function Name : BFS_API_Tell
 ******************************************************************************/
 /*!
 * \pre           1. The file must be in open state. It can be read/write. \n
 *
 * \brief         1. This function will return the current offset of the file. \n
 *
 *  \post         1. At any stage, appropriate errors are stored in a variable
 *                   which can be obtained by calling BFS_API_GetLastError(). \n
 *
 *  \param[in]    BFS_FILE*  file_pointer
 *
 *  \parma[out]    None.
 *
 *  \return        Success Case: Offset of the file. \n
 *                 Failure Case: 0xFFFF(BFS_VALUE_INVALID)
 *
 ******************************************************************************/
int BFS_API_Tell ( BFS_FILE *file_pointer);


/*******************************************************************************
 *
 *  Function Name : BFS_API_Delete
 ******************************************************************************/
 /*!
 * \pre           1. The file must be in closed state. Else this function throws
 *                   error. \n
 *
 * \brief         1. This function will delete the file. \n
 *
 *  \post         1. Once deleted, the file cannot be retrieved. \n
 *                2. At any stage, appropriate errors are stored in a variable
 *                   which can be obtained by calling BFS_API_GetLastError(). \n
 *
 *  \param[in]    char *fname - The name of the file to be deleted. This must be
 *                              same as that which was given during creation. \n
 *
 *  \parma[out]    None.
 *
 *  \return        Success Case: 0(zero) \n
 *                 Failure Case: 0xFFFF(BFS_VALUE_INVALID)
 *
 ******************************************************************************/
int BFS_API_Delete ( char *fname);


/*******************************************************************************
 *
 *  Function Name : BFS_API_Feof
 ******************************************************************************/
 /*!
 *
 * \brief         1. This function will inform whether the end of file is
 *                   reached. \n
 *                2. It will return 0(zero) if the current offset is less than
 *                   the file size. If the offset is more, it returns
 *                   BFS_VALUE_INVALID. \n
 *                3. This function must be called for files which are in open
 *                   state because, if the file is in closed state the offset
 *                   value will be 0(zero) and hence the call will not make
 *                   any real sense. \n
 *
 *  \post         1. At any stage, appropriate errors are stored in a variable
 *                   which can be obtained by calling BFS_API_GetLastError(). \n
 *
 *  \param[in]    BFS_FILE    *file_pointer
 *
 *  \parma[out]    None.
 *
 *  \return        0(zero), 0xFFFF(BFS_VALUE_INVALID). See above for explanation
 *
 ******************************************************************************/
int BFS_API_Feof ( BFS_FILE *file_pointer );


/*******************************************************************************
 *
 *  Function Name : BFS_API_Rename
 ******************************************************************************/
 /*!
 *
 * \pre           1. The file must have already been created. \n
 *                2. The file must be in "closed" state. \n
 *
 * \brief         1. This function will rename the file of interest to the
 *                   newly given name. \n
 *                2. It will return 0(zero) if the rename is successful, else it
 *                   returns BFS_VALUE_INVALID. \n
 *
 *  \post         1. At any stage, appropriate errors are stored in a variable
 *                   which can be obtained by calling BFS_API_GetLastError(). \n
 *                2. Once this call is made, the entries of the file will be
 *                   referred using the new name. The old name will become
 *                   invalid. \n
 *
 *  \param[in]    char     *oldname
 *  \param[in]    char     *newname
 *
 *  \parma[out]    None.
 *
 *  \return        Success Case: 0(zero) \n
 *                 Failure Case: 0xFFFF(BFS_VALUE_INVALID)
 *
 ******************************************************************************/
int BFS_API_Rename ( const char * oldname, const char * newname );


/*******************************************************************************
 *
 *  Function Name : BFS_API_Rewind
 ******************************************************************************/
 /*!
 *
 * \brief        Refer BFS_API_Seek() for explanation. The seek type will be from
 *               the beginning of file.
 *
 ******************************************************************************/
int BFS_API_Rewind ( BFS_FILE *file_pointer );


/*******************************************************************************
 *
 *  Function Name : BFS_API_GetFreeSpaceLeft
 ******************************************************************************/
 /*!
 *
 * \brief        This function can be used to know the amount of memory
 *               available in the BFS out of the allocated total memory.
 *
 ******************************************************************************/
BFS_STATUS BFS_API_GetFreeSpaceLeft(BFS_PARTITION_TYPE bfs_partition_type, ULONG *free_memory_available);


/*******************************************************************************
 *
 *  Function Name : BFS_API_Format
 ******************************************************************************/
 /*!
 *
 * \brief        This function is to format the entire BFS System. All sectors
 *               allocated to each file and then the file itself is deleted. All
 *               members in the file object list is set to unallocated.
 *
 ******************************************************************************/
void BFS_API_Format(BFS_PARTITION_TYPE bfs_partition_type);


/*******************************************************************************
 *
 *  Function Name : BFS_API_GetLastError
 ******************************************************************************/
 /*!
 *
 * \brief        This function can be called to know the error that occured
 *               during the last BFS Call. This value will be overwritten when
 *               the next BFS call is made.It is a single overwritten value.
 *
 ******************************************************************************/
void BFS_API_GetLastError(BFS_PARTITION_TYPE bfs_partition_type,BFS_STATUS *status );

/*******************************************************************************
 *
 *  Function Name : BFS_API_MemoryStatus
 ******************************************************************************/
 /*!
 *
 * \brief        This function can be called to know the memory status of bfs.
 *               It returns the available free memory and the used memory size
 *               in bytes.
 *
 ******************************************************************************/
void BFS_API_MemoryStatus (BFS_PARTITION_TYPE bfs_partition_type,
                            unsigned int *free_mem, unsigned int *used_mem);


/*******************************************************************************
*
*    Function Name : BFS_API_GetMemoryStatistics
*    Description   : Returns used memory, free memory size, sector_size,
*                       bfs_overhead, total_memory.
*
*    Parameters    : free_mem, used_mem, sector_size, bfs_overhead
*    Changes       : NONE
*    Returns       : used size - Size used from memory allotted,
*                    free size - memory left from the total memory,
*                    total_memory - total memory configured for BFS
*                    sector size - minimum block size that the BFS allocates
*                    bfs overhead - overhead added for the total configured
*                       memory in bytes
*                    OK if successful
*                    BFS_VALUE_INVALID if input is ivalid
*
******************************************************************************/
int BFS_API_GetMemoryStatistics(BFS_PARTITION_TYPE partition_type,
                                unsigned int *free_mem,
                                unsigned int *used_mem,
                                unsigned int *total_memory,
                                unsigned int *sector_size,
                                unsigned int *bfs_overhead);

/*******************************************************************************
 *
 *  Function Name : BFS_API_GetFileSize
 ******************************************************************************/
 /*!
 *
 * \brief        This function can be called to know the length of a file.
 *               It returns the file size in bytes.
 *
 ******************************************************************************/
int BFS_API_GetFileSize(char *file_name, unsigned int *size_in_bytes);

/*******************************************************************************
*
*    Function Name : BFS_Identify_Partition
*    Description   : Identifies the partition based on filename given
*
*    Parameters    : fname : filename
*    Changes       : NONE
*    Returns       : BFS partition
*
******************************************************************************/
BFS_PARTITION_TYPE BFS_Identify_Partition(const char *fname);

#ifdef BFS_DETAILED_DUMP
void print_all_files_details ( void );
void print_sector_details ( BFS_FILE *fp );
#endif

/*! @} */
#endif

