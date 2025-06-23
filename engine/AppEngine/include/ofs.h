
/*****************************************************************************
*  Copyright (c) 2013  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS . without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :    Object Filing System interface for AppEngine
*  Task/Module Name    :    AppEngine
*  File Name           :    OFSINF.H
*  Author              :
*  Originated          :
*
*  Description         :    The application header file for the OFS
*                      :
*
******************************************************************************
*
*  Modification History
*  --------------------
*
*  $Revision:   1.0  $$Author:     $$Date:     $
*
******************************************************************************/

#ifndef _APPENG_OFS_H
#define _APPENG_OFS_H

typedef enum _OFS_OBJECT_ACQUIRED_STATUS
{
    OFS_FILE_OBJECT_ACQUIRED,
    OFS_FILE_OBJECT_NOT_ACQUIRED
}OFS_OBJECT_ACQUIRED_STATUS;

typedef struct _OFS_FILE_ACQUIRED_STATUS
{
    OBJ_TAG                    object_tag;
    OFS_OBJECT_ACQUIRED_STATUS status;
    ULONG                      size;
} OFS_FILE_ACQUIRED_STATUS;

typedef void (*FileAcquiredStatusClbk) (OFS_FILE_ACQUIRED_STATUS file_status);

/******************************************************************************
 * Function: ENGAPIOfsObjectOpenSync
 ******************************************************************************/
 /*!
 *
 * \brief      .        Open an object for use. Ptr to object will be returned
 *                      back if the operation completes successfully.
 *
 * \param[in]  .        object_name     The name of the object and its path
 *
 * \param[in]  .        open_mode       "r" open existing
 *
 *
 * \param[out]  .       size            The size of the object
 *
 *
 * \param[out] .        object_tag      (output) where to return the reference to
 *                                      the object
 *
 * \param[out] .        file_base       pointer to the file data
 *
 * \return     .        STATUS          OK if successful
 *	                    ERR_OFS_NO_INTERNAL_RESOURCE if cannot obtain a free object tag or enough free memory.
 *	                    ERR_OFS_UNSPECIFIED if the length of the URL exceeds the maximum supported length.
 *	                    ERR_OFS_OBJ_IN_USE if  object is presently unavailable.
 *	                    ERR_OFS_OBJ_NOT_FOUND if object is not found
 *	                    ERR_OFS_INVALID_REQ invalid request made
 *	                    ERR_OFS_NO_INTERNAL_RESOURCE ran out of internal resource - eg. Insufficient memory space.
 *	                    ERR_OFS_INVALID_SCHEME for non file schemes.
 *	                    ILLEGAL_PARAMETER for illegal parameters.
 *
 ******************************************************************************/
STATUS ENGAPIOfsObjectOpenSync(const UBYTE *object_name, UBYTE *open_mode, UBYTE **file_base, ULONG *size, OBJ_TAG *object_tag);

/******************************************************************************
 * Function: ENGAPIOfsObjectOpen
 ******************************************************************************/
 /*!
 *
 * \brief      .        Open an object for use. Ptr to object will be posted
 *                      back. If the operation completes successfully then either
 *                      an EV_OFS_OBJECT_ACQUIRED or EV_OFS_OBJECT_NOT_ACQUIRED
 *                      event will be posted on the application event queue.
 *
 * \param[in]  .        object_name     The name of the object and its path
 *
 * \param[in]  .        open_mode       "r" open existing
 *                                      "w" to create new
 *
 * \param[in]  .        size            The size of the object
 *                                      (valid only if "w" open mode)
 *
 *
 * \param[out] .        object_tag      (output) where to return the reference to
 *                                      the object
 *
 * \return     .        STATUS          OK if successful
 *
 ******************************************************************************/
STATUS ENGAPIOfsObjectOpen (const UBYTE *object_name, UBYTE *open_mode, ULONG size, OBJ_TAG *object_tag);

/******************************************************************************
 * Function: ENGAPIOfsObjectReadData
 ******************************************************************************/
/*!
*
* \brief       This API is for reading file data. Obtains a file specified by
*              the object_tag parameter, reads an array of bytes_to_read
*              (ULONG * bytes_to_read) elements and stores them in the block
*              of memory specified by buffer.
*              In case of BFS:// or OFS:// schema the total bytes read successfully
*              is returned as bytes_read (ULONG * bytes_read).
*              If the sync_flag is true the synchronous read is done else it
*              will be asynchronous.
*
*              Note    As of current implementation based on schema sync read is
*              supported for BFS:// and FFS:// only; for schemas FILE://, DSMCC://,
*              HTTP://, HTTPS:// async read is supported.
*
* \param[in]  .        OBJ_TAG object_tag
* \param[in]  .        UBYTE  *buffer
* \param[in]  .        ULONG bytes_to_read
* \param[in ] .        BOOLEAN sync_flag
* \param[out] .        ULONG *bytes_read
*
* \return     .        OK      success
*                      ERROR   failure
*
******************************************************************************/
STATUS ENGAPIOfsObjectReadData(OBJ_TAG object_tag,
                        UBYTE *buffer,
                        ULONG bytes_to_read,
                        BOOLEAN sync_flag,
                        ULONG *bytes_read);


/******************************************************************************
 * Function: ENGAPIOfsObjectWriteData
 ******************************************************************************/
 /*!
 *
 * \brief      .This API is for writing data in an existing file.
 *              Obtains a file specified by the object_tag parameter, writes
 *              the block of data length (ULONG bytes_to_write) pointed by pbuffer
 *              to the current position in the file.
 *              In case of BFS:// or OFS:// schema the total bytes written successfully
 *              is returned as bytes_written (ULONG * bytes_written).
 *              If the sync_flag is true the synchronous write is done else it will be asynchronous.
 *
 *              NOTE: As of current implementation based on schema sync write is supported
 *              for BFS:// and FFS:// only; for schemas FILE://, DSMCC://, HTTP://, HTTPS://
 *              async write is supported.
 *
 * \param[in]  .   OBJ_TAG object_tag       : obj tag of the file to be read from
 * \param[in]  .   UBYTE *buffer       : pointer to buffer to write data to.
 * \param[in]  .   ULONG bytes_to_write       : number of bytes to write to buffer
 * \param[in]  .   BOOLEAN sync_flag    : Make the write synchronous/asynchronous
 * \param[out] .   ULONG *bytes_written : Will be updated with the number of
 *                                        successful written bytes.
 * \return     .   STATUS
 *
 ******************************************************************************/
STATUS ENGAPIOfsObjectWriteData (OBJ_TAG object_tag,
                            const UBYTE *buffer,
                            ULONG bytes_to_write,
                            BOOLEAN sync_flag,
                            ULONG *bytes_written);

/******************************************************************************
 * Function: ENGAPIOfsObjectSeek
 ******************************************************************************/
 /*!
 *
 * \brief      .   This API will reposition the read/write offset of the
 *                   open file associated with the file tag "objtag" to the argument
 *                   "poffset" according to the directive "whence". "poffset" can
 *                   denote either a positive or a negative value. The new offset
 *                   reached is returned in "poffset"
 *
 * \param[in]  .   OBJ_TAG objtag   : File referenced by the object tag
 *
 * \param[in]  .   OFS_SEEK_MODE whence : Origin from where the file position
 *                                          has to be set
 * \param[in,out]  . MW_LONG64 *poffset     :Allocated pointer with the offset that
 *                                          needs to be set is given as input. Returned
 *                                          with the new offset position reached in
 *                                           the file
 *
 * \return     .   STATUS
 *
 ******************************************************************************/
STATUS ENGAPIOfsObjectSeek (OBJ_TAG objtag, OFS_SEEK_MODE whence, MW_LONG64 *poffset);

/******************************************************************************
 * Function: ENGAPIOfsObjectClose
 ******************************************************************************/
 /*!
 *
 * \brief      .        API interface to release an object
 *
 * \param[in]  .        object_tag      A reference to the object
 *
 * \return     .        STATUS          OK if successful
 *
s******************************************************************************/
STATUS ENGAPIOfsObjectClose (OBJ_TAG object_tag);

/******************************************************************************
 * Function: ENGAPIOfsObjectRemove
 ******************************************************************************/
 /*!
 *
 * \brief      .        API interface to remove an object resident in file system
 *
 * \param[in]  .        object_name         The name of the object
 *
 * \return     .        STATUS          OK if successful
 *
 ******************************************************************************/
STATUS ENGAPIOfsObjectRemove (const UBYTE *object_name);

/******************************************************************************
 * Function: APIOfsGetObjectAttributes
 ******************************************************************************/
 /*!
 *
 * \brief      .   This API is used to get the attributes of a file that is
 *                   stored in the file-system.
 *
 * \param[in]  .   UBYTE *pfilepath   : Absolute path of the file
 *
 * \param[in,out]  . OFS_OBJECT_ATTRIBUTES *pobjectattr
 *                                            :pointer to object that will be
 *                                             populated with the properties of
 *                                             the file
 *
 * \return     .     STATUS
 *
 ******************************************************************************/
STATUS ENGAPIOfsGetObjectAttributes (UBYTE *pfilepath, OFS_OBJECT_ATTRIBUTES *pobjectattr);

/******************************************************************************
 * Function: ENGAPIOfsReadStartUrlTriggerPayload
 ******************************************************************************/
 /*!
 *
 * \brief      .        API get start URL for interactive content.
 *
 * \param[in]  .        tag
 *
 * \param[in]  .        ptr
 *
 * \param[in]  .        ptr_len
 *
 * \return     .        STATUS          OK if successful
 *
 *****************************************************************************/
STATUS ENGAPIOfsReadStartUrlTriggerPayload(TAG tag, UBYTE *ptr, UBYTE ptr_len);

/****************************************************************************
 *
 *  Function Name : ENGAPIOfsGetCommLinkState
 *  Description   : API to allow to query for a communication link state
 *                  Specifes, if connected or not connected
 *
 *  Parameters    : COMM_LINK_IF_TYPE comm_link_type
 *                  UBYTE if_device_no
 *                  COMM_LINK_STATE * comm_link_state
 *
 *  Returns       : NOT_OK - Cant give the state
 *                  OK - State of communication link returned
 *
 ******************************************************************************/
STATUS ENGAPIOfsGetCommLinkState(COMM_LINK_IF_TYPE comm_link_type, UBYTE if_device_no,
                             COMM_LINK_STATE* comm_link_state);

void ENGAPIOfsRegisterClient (FileAcquiredStatusClbk clbk);

void OFS_NotifyToClient(OFS_FILE_ACQUIRED_STATUS file_status);

#endif
