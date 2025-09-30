/*!******************************************************************************
*  Copyright (c) NDS Limited 2011-2012
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this code and related documentation together with
*  any other associated intellectual property rights are vested in
*  NDS Limited and may not be used except in accordance with the terms
*  of the license that you have entered into with NDS Limited.
*  Use of this material without an express license from NDS Limited
*  shall be an infringement of copyright and any other intellectual
*  property rights that may be incorporated with this material.
********************************************************************************
*
*  Project Name             : MDM
*  Task/Module Name         : MDM Image Manager Interface Defines
*  File Name                : mdm_storage.h
*  Author                   : Shruthi G M
*  Originated               : 15/03/2013
*  Description              : MDM Image Manager Interface Defines
*
*******************************************************************************/
#ifndef __INC_MDM_STORAGE__
#define __INC_MDM_STORAGE__


#define MAX_DIRECTORYPATH_LEN     (250)
#define MDM_XTV_SECTOR_SIZE       (32 * 1024)
#define MDM_SECTOR_SHIFT_VALUE    (15)

/*Enum stating the states of the Storage*/
typedef enum _MDM_STORAGE_STATE_
{
    MDM_STORAGE_STATE_UNDEF             = -1,
    MDM_STORAGE_STATE_OFF               = 0U,  /*Spin OFF state */
    MDM_STORAGE_STATE_ON                = 1U,  /*Spin ON state */
    MDM_STORAGE_STATE_SUSPEND           = 2U,  /*SUSPEND state due to format in progress*/
    MDM_STORAGE_STATE_PVR               = 3U,  /*PVR mode../ XTV is initialised*/
    MDM_STORAGE_STATE_DISCONNECT        = 4U,  /*exeternal storage being disconnected*/
    MDM_STORAGE_STATE_RELEASE_ACCESS    = 5U,  /* exeternal storage being released */
    MDM_STORAGE_STATE_ABOUT_TO_TURN_OFF = 6U,  /*Disk is about to spin down. It will spin down after
                                                    XDEVMAN_DISK_POWER_OFF_DELAY_TIME_MILLI_SEC */
    MDM_STORAGE_STATE_LAST              = 7U
} MDM_STORAGE_STATE;


/*Enum stating the events received from the Storage*/
typedef enum _MDM_STORAGE_EVENT_
{
    MDM_STORAGE_EVENT_UNDEF             = -1,
    MDM_STORAGE_EVENT_DELDIR_SUCCESS    = 0U, /*The deletion of DIR success*/
    MDM_STORAGE_EVENT_DELDIR_FAILED     = 1U, /*The deletion of DIR unsuccess*/
    MDM_STORAGE_EVENT_LAST              = 2U
} MDM_STORAGE_EVENT;

/*Enum holding the storgae type supported*/
typedef enum MDM_STORAGE_TYPE
{
    MDM_STORAGE_TYPE_UNDEF = -1,
    MDM_STORAGE_TYPE_HDD   = 0, /*HDD/XTV storage device*/
    MDM_STORAGE_TYPE_FLASH = 1, /*flash device*/
    MDM_STORAGE_TYPE_TMPFS = 2, /*flash device*/
    MDM_STORAGE_TYPE_LAST  = 3
} MDM_STORAGE_TYPE;

/*Enum holding the quota handling type */
typedef enum MDM_SE_QUOTA_OPERATE
{
    MDM_SE_QUOTA_VAL_UNDEF     = 0,
    MDM_SE_QUOTA_VAL_ADD       = 1U, /*For addition of values*/
    MDM_SE_QUOTA_VAL_SUB       = 2U, /*For substract of values*/
    MDM_SE_QUOTA_VAL_COMPARE   = 3U, /*For compare of values*/
    MDM_SE_QUOTA_VAL_LAST      = 32U,
}MDM_SE_QUOTA_OPERATE;

#define MDM_STORAGE_INDEX   (1)

/*Callback to be registered by internal clients*/
typedef void (*MDM_STORAGE_CLBK)
                    (MDM_STORAGE_TYPE storage_type,
                     MDM_STORAGE_STATE storage_state,
                     MDM_STORAGE_EVENT storage_event);

/*The datastructure for registered client to follow up
 * with the event and state notifications.*/
typedef struct _MDM_STORAGE_CLIENTS_
{
    struct _MDM_STORAGE_CLIENTS_    *next;
    MDM_STORAGE_CLBK                storage_clbk;
} MDM_STORAGE_CLIENTS;

/*The state of te storage and the clinets registered.*/
typedef struct MDM_STORAGE_INFO
{
    MDM_STORAGE_STATE       state;
    MDM_STORAGE_CLIENTS *   storage_clients;
    XINIT_USER_HANDLE       xtv_user_handle;
    DEVICEMAN_CLIENT_HANDLE xtv_deviceman_handle;
    XDEVMAN_PHYSICAL_DEVICE_HANDLE xtv_device_handle;
    uint16_t                command_tag;
    uint16_t                num_clients_need_power;
    uint16_t                suspend_ack_count;
    uint16_t                no_of_hdd_clients;
    uint16_t                stop_ack_count;
} MDM_STORAGE_INFO;

/* Data structure to hold the client requesting and procesing the
 * DIR deletion. SAM supports only requesta t a time for one client ID.
 * Hence buffering the internal MDM clients to invoke one after the other*/
typedef struct _MDM_DIR_ACTION_CLIENTS_
{
    struct _MDM_DIR_ACTION_CLIENTS_* next;
    uint8_t dir_path[MAX_DIRECTORYPATH_LEN];
    MDM_STORAGE_CLBK storage_clblk;
    bool process_status;
} MDM_DIR_ACTION_CLIENTS;


/*the Payload to be passed on for DIR deletion to SAM*/
typedef struct _OFSRMDirPL_
{
    UBYTE dirPath[MAX_DIRECTORYPATH_LEN];
} OFSRMDirPL;

/*
 * This structure contains the 
 * validate_directory_path is used to check if the path exist in SAM/client
 * Based on the validate_directory_path, the directory deletion is performed
 */
typedef struct _MDM_DIRECTORY_DELETION_PAYLOAD_
{
    XLONG               sam_client_id;
    MDM_STORAGE_CLBK    storage_callback;
    uint8_t             delete_directory_path[MDM_DELDIR_MAX_PATH_LENGTH];
    uint8_t             validate_directory_path[MDM_DELDIR_MAX_PATH_LENGTH];
}MDM_DIRECTORY_DELETION_PAYLOAD;

/*****************************************************************************
 *  Function Name : MDM_SE_Initialize
 *****************************************************************************/
 /*!
 *  \brief          Storage Engine initializes the XTV or flash or persistance
 *                  store related to the feature.
 *                  it is avoids reinitializing if already initialized for a specific
 *                  storage type.
 *
 *  \param          None.
 *
 *  \return         MDM_INT_STATUS_OK
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_SE_Initialize(
                        MDM_STORAGE_TYPE storage_type);


/*****************************************************************************
 *  Function Name : MDM_SE_Register
 *****************************************************************************/
 /*!
 *  \brief          Each of the feature registers itself the callback for
 *                  the relevant storage events
 *
 *  \param          None.
 *
 *  \return         MDM_INT_STATUS_OK
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_SE_Register(
                        MDM_STORAGE_TYPE storage_type,
                        MDM_STORAGE_CLBK storage_clblk);


/*****************************************************************************
 *  Function Name : MDM_SE_DeRegisterStorageCallback
 *****************************************************************************/
 /*!
 *  \brief          This function removes the client from the list of registered clients
 *                  HDD will be blocked on this client, if this client is left unattended
 *
 *  \param          None.
 *
 *  \return         MDM_INT_STATUS_OK
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_SE_DeRegisterStorageCallback(MDM_STORAGE_TYPE storage_type,
                                                              MDM_STORAGE_CLBK storage_clblk);


/*****************************************************************************
 *  Function Name : MDM_SE_GetStorageStatus
 *****************************************************************************/
 /*!
 *  \brief       The state of these persistance store at the requested point of time.
 *               Inactive and OK status will be returned.
 *
 *  \param       None.
 *
 *  \return      MDM_INT_STATUS_OK
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_SE_GetStorageStatus(
                            uint8_t * filename);


/*****************************************************************************
 *  Function Name : MDM_SE_Open
 *****************************************************************************/
 /*!
 * \brief      .
 *              As of current implementation based on schema sync read is
 *              supported for BFS://,FFS:// and FILE://.
 *
 * \param[in]     filename          : filename in which data to be written.
 *
 * \param[in]     object_tag           : pointer to buffer to write data into file.
 *

 *  \return     Returns the status of the request as MDM_INT_STATUS.
 *              possible values are
 *              MDM_INT_STATUS_OK - Request executed successfully.
 *              MDM_INT_STATUS_INVALID_PARAM - Invalid parameter.
 *              MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_SE_Open(
                            uint8_t *     filename,
                            uint8_t  *    open_mode,
                            OBJ_TAG*    object_tag);

/*****************************************************************************
 *  Function Name : MDM_SE_Write
 *****************************************************************************/
 /*!
 * \brief      .
 *              As of current implementation based on schema sync read is
 *              supported for BFS://,FFS:// and FILE://.
 *
 * \param[in]     filename          : filename in which data to be written.
 *
 * \param[in]     object_tag           : pointer to buffer to write data into file.
 *

 *  \return     Returns the status of the request as MDM_INT_STATUS.
 *              possible values are
 *              MDM_INT_STATUS_OK - Request executed successfully.
 *              MDM_INT_STATUS_INVALID_PARAM - Invalid parameter.
 *              MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_SE_Write(
                            uint8_t *         filename,
                            const uint8_t *   pbuffer,
                            uint32_t          size,
                            OBJ_TAG          obj_tag);

/*****************************************************************************
 *  Function Name : MDM_SE_WriteData
 *****************************************************************************/
 /*!
 * \brief      .This function is for writing data in an file.
 *              Obtains a file specified by the object_tag parameter, writes
 *              the block of data length (ULONG bytes_to_write) pointed by pbuffer
 *              to the current position in the file.
 *              In case of BFS:// or OFS:// schema the total bytes written successfully
 *              is returned as bytes_written (ULONG * bytes_written).
 *              If the sync_flag is true the synchronous write is done
 *              else it will be asynchronous.
 *
 *              As of current implementation based on schema sync read is
 *              supported for BFS://,FFS:// and FILE://.
 *
 * \param[in]     filename          : filename in which data to be written.
 *
 * \param[in]     pbuffer           : pointer to buffer to write data into file.
 *
 * \param[in]     size              : number of bytes to write to buffer
 *
 *  \return     Returns the status of the request as MDM_INT_STATUS.
 *              possible values are
 *              MDM_INT_STATUS_OK - Request executed successfully.
 *              MDM_INT_STATUS_INVALID_PARAM - Invalid parameter.
 *              MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_SE_WriteData(
                        uint8_t *         filename,
                        const uint8_t *   pbuffer,
                        uint32_t          size);

/*****************************************************************************
 *  Function Name : MDM_SE_ReadData
 *****************************************************************************/
 /*!
 * \brief       This function is for reading file data. Obtains a file specified by
 *              the object_tag parameter, reads an array of bytes_to_read
 *              (ULONG * bytes_to_read) elements and stores them in the block
 *              of memory specified by buffer.
 *              In case of BFS:// or OFS:// schema the total bytes read successfully
 *              is returned as bytes_read (ULONG * bytes_read).
 *              If the sync_flag is true the synchronous read is done else it
 *              will be asynchronous.
 *
 *              As of current implementation based on schema sync read is
 *              supported for BFS://,FFS:// and FILE://.
 *
 * \param[in]     filename          : filename from which data to be read.
 *
 * \param[in]     pbuffer           : pointer to buffer in which data to be read.
 *
 * \param[in]     size              : number of bytes to be read.
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_INVALID_PARAM - Invalid parameter.
 *                  MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_SE_ReadData(
                        uint8_t *         filename,
                        uint8_t *         pbuffer,
                        uint32_t          size);

/*****************************************************************************
 *  Function Name : MDM_SE_Read
 *****************************************************************************/
 /*!
 * \brief      .The opening of the file is by the client.
 *              As of current implementation based on schema sync read is
 *              supported for BFS://,FFS:// and FILE://.
 *
 * \param[in]     filename          : filename in which data to be written.
 *
 * \param[in]     object_tag           : pointer to buffer to write data into file.
 *

 *  \return     Returns the status of the request as MDM_INT_STATUS.
 *              possible values are
 *              MDM_INT_STATUS_OK - Request executed successfully.
 *              MDM_INT_STATUS_INVALID_PARAM - Invalid parameter.
 *              MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
 MDM_INT_STATUS MDM_SE_Read(
                        OBJ_TAG     obj_tag,
                        uint8_t*    pbuffer,
                        uint32_t    size);

/*****************************************************************************
 *  Function Name : MDM_SE_Seek
 *****************************************************************************/
 /*!
 * \brief      .
 *              As of current implementation based on schema sync read is
 *              supported for BFS://,FFS:// and FILE://.
 *
 * \param[in]     filename          : filename in which data to be written.
 *
 * \param[in]     object_tag           : pointer to buffer to write data into file.
 *

 *  \return     Returns the status of the request as MDM_INT_STATUS.
 *              possible values are
 *              MDM_INT_STATUS_OK - Request executed successfully.
 *              MDM_INT_STATUS_INVALID_PARAM - Invalid parameter.
 *              MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_SE_Seek(
                        OFS_SEEK_MODE   seek_mode,
                        uint32_t         offset,
                        OBJ_TAG        obj_tag);

/*****************************************************************************
 *  Function Name : MDM_SE_Close
 *****************************************************************************/
 /*!
 * \brief      .
 *              As of current implementation based on schema sync read is
 *              supported for BFS://,FFS:// and FILE://.
 *
 * \param[in]     filename          : filename in which data to be written.
 *
 * \param[in]     object_tag           : pointer to buffer to write data into file.
 *

 *  \return     Returns the status of the request as MDM_INT_STATUS.
 *              possible values are
 *              MDM_INT_STATUS_OK - Request executed successfully.
 *              MDM_INT_STATUS_INVALID_PARAM - Invalid parameter.
 *              MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_SE_Close(OBJ_TAG obj_tag);

/*****************************************************************************
 *  Function Name : MDM_SE_DeleteData
 *****************************************************************************/
 /*!
 *  \brief         The function invokes the calls for dleteion of the specified file
 *
 * \param[in]
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_INVALID_PARAM - Invalid parameter.
 *                  MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_SE_DeleteData(
                        const uint8_t *     filename);




/*****************************************************************************
 *  Function Name : MDM_SE_AcknowledgeStorage
 *****************************************************************************/
 /*!
 *  \brief          This on suspend notification from  XTV.. MDM client is to acknowledge
 *                  XTV of handling the event and not performing any further action related
 *                  accessing the XTV/HDD.
 *
 *  \param          None.
 *
 *  \return         MDM_INT_STATUS_OK
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_SE_AcknowledgeStorage(uint8_t * storage_path, MDM_STORAGE_STATE storage_state);



/*****************************************************************************
 *  Function Name : MDM_SE_CreateDirectory
 *****************************************************************************/
 /*!
 *  \brief           This function CREATES the MDM Directory for the specified storage path.
 *
 *  \param[in]
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_SE_CreateDirectory(uint8_t*  directory_path);


/*****************************************************************************
 *  Function Name : MDM_SE_DeleteDirectoryAsync
 *****************************************************************************/
 /*!
 *  \brief           This function delete the given MDM Directory storage path.
 *
 *  \param[in]
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_INVALID_PARAM - Invalid parameter.
 *                  MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_SE_DeleteDirectoryAsync(
                            uint8_t *directory_path,
                            MDM_STORAGE_CLBK storage_clbk);


/*****************************************************************************
 *  Function Name : MDM_SE_GetQuotaStatus
 *****************************************************************************/
 /*!
 *  \brief          This function gets the quota from the SAM and checks against
 *                   the configured value. Returns available and ot available
 *                   based on the availability.
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_INVALID_PARAM - Invalid parameter.
 *                  MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/

MDM_INT_STATUS MDM_SE_GetQuotaStatus(uint8_t *               path,
                                     xuint64_t *             config_quota,
                                     API_MDM_QUOTA_RESPONSE* quota_status,
                                     uint32_t                client_id);

/*****************************************************************************
 *  Function Name : MDM_SE_GetQuotaSize
 *****************************************************************************/
 /*!
 *  \brief          This function get the total quota size from SAM.
 *
 *  \param[in]      quota_size - pointer to get the size
 *  \param[in]      client_id - client id of particular feature
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_INVALID_PARAM - Invalid parameter.
 *                  MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_SE_GetQuotaSize(uint32_t *quota_size, uint32_t client_id);

/*****************************************************************************
 *  Function Name : MDM_SE_GetQuotaUsedSize
 *****************************************************************************/
 /*!
 *  \brief          This function get the quota used size from SAM.
 *
 *  \param[in]      quota_used_size - pointer to get the used size
 *  \param[in]      client_id       - client id of particular feature
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_INVALID_PARAM - Invalid parameter.
 *                  MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_SE_GetQuotaUsedSize(uint32_t *quota_used_size, uint32_t client_id);

/*****************************************************************************
 *  Function Name : MDM_SE_GetQuotaAvailablle
 *****************************************************************************/
 /*!
 *  \brief          This function to calculate the free size from SAM.
 *
 *  \param[in]      quota_avail_size - pointer to get the available size
 *  \param[in]      client_id        - client id of particular feature

 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_INVALID_PARAM - Invalid parameter.
 *                  MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_SE_GetQuotaAvailable(uint32_t *quota_avail_size, uint32_t client_id);

/*****************************************************************************
 *  Function Name : MDM_SE_AnaylseStorage
 *****************************************************************************/
 /*!
 *  \brief          This function is used to check if the persistance is ready.
 *                  Returns inactive status if not ready else OK.
 *
 *  \param          storage_path: storage path.
 *
 *  \return         MDM_INT_STATUS_OK
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_SE_AnaylseStorage(uint8_t * storage_path);


/*****************************************************************************
 *  Function Name : MDMX_SE_DelDirClbk
 *****************************************************************************/
 /*!
 *  \brief          On Directory Deletion, respective callaback is invoked to
 *                  intimate the status of directory deletion succesfull or unsuccessfull.
 *
 *  \param          None.
 *
 *  \return         MDM_INT_STATUS_OK
 *
 *****************************************************************************/
void MDM_SE_DelDirClbk(SAM_STATUS status, SAMRmDirPL* payload);


/*****************************************************************************
 *  Function Name : MDM_SE_IsStorageActive
 *****************************************************************************/
 /*!
 *  \brief          The get the state of the requested storage.
 *
 *
 *  \param[in]  pointer to get the size
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_INVALID_PARAM - Invalid parameter.
 *                  MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
bool MDM_SE_IsStorageActive(uint8_t * filename);


/*****************************************************************************
 *  Function Name : MDM_STORAGE_ProcessMsg
 *****************************************************************************/
 /*!
 *  \brief          The Processing the storage events.
 *
 *  \param          None.
 *
 *  \return         MDM_INT_STATUS_OK
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_SE_ProcessMsg(
                            uint32_t    event,
                            void *      event_payload,
                            uint32_t    payload_size);

/*****************************************************************************
 *  Function Name : MDM_SE_ChangeStorageStatus
 *****************************************************************************/
 /*!
 *  \brief          This function informs the storage to Spin Up/Down depending on the
 *                  spin_down flag
 *
 *
 *  \param          spin_down - true if HDD needs to be spinned down
                              - false if HDD needs to be spinned up
 *
 *  \return         MDM_INT_STATUS_OK
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_SE_ChangeStorageStatus(bool to_be_spinned_down);


/*****************************************************************************
 *  Function Name : MDM_SE_HandleQuota
 *****************************************************************************/
 /*!
 *  \brief          This function operates on the geiven size and the output size.
 *                  The operation performed arre add,sub and compare if it is HDD,
 *                  which supports quota else for flash it returs OK.
 *
 *  \param          file_path- path of the file(HDD, FLASH)
 *  \param          file_size_in- input file size
 *  \param          fiile_size_out - output filesize
 *  \param          value_operation - opeartion to be performed
 *
 *  \return         MDM_INT_STATUS_OK
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_SE_HandleQuota(uint8_t * file_path,uint32_t file_size_in,uint32_t *file_size_out,
                                   MDM_SE_QUOTA_OPERATE  value_operation);


#endif /* __INC_MDM_STORAGE__ */

