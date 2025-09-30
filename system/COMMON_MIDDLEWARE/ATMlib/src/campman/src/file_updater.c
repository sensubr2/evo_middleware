/*****************************************************************************\
  Copyright (C) 2016  : Cisco Video Technologies Pvt Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in Cisco Video Technologies Pvt Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details:

  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $

\*****************************************************************************/

/* system include files */
#include "nds/xstd.h"
#include "atm_debug.h"
#include "systemconfig.h"
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <errno.h>

/* project include files */
#include "atmlib_mpl_disk_man.h"
#include "carman.h"
#include "campman.h"
#if 0
/* ANBU TRACE: fatal error: pdm_fs.h: No such file or directory */
#include "pdm_fs.h"
#endif
#include "carman_parser.h"
#include "file_updater.h"
#include "fusionsafec.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
#define ATMLIB_SECONDPASS_FILE_NAME                           "sp_camp"
#define ATMLIB_SECONDPASS_FILE_PARTITION_NAME                 "TEMP"
#define ATMLIB_SECONDPASS_PARTITION_NAME_MAX_LENGTH            10U

#define ATMLIB_SECONDPASS_FILE_MAX_MOUNT_LOCATION_LENGTH       64U
#define ATMLIB_SECONDPASS_FULL_FILE_LOCATION_LENGTH            75U

#define FILE_DESCRIPTOR_DEFAULT_VALUE                          0xFFFFFFFF
#define MAX_SECONDPASS_READ_BUFFER_SIZE	                       200U
#define CAMPAIGN_VERSION_LENGTH_BYTES                          2U

/*****************************************************************************\
  \Variables
\*****************************************************************************/
static char SPFilePath[ATMLIB_SECONDPASS_FULL_FILE_LOCATION_LENGTH];
static uint32_t fd = FILE_DESCRIPTOR_DEFAULT_VALUE;
static uint8_t RBuffer[MAX_SECONDPASS_READ_BUFFER_SIZE];

/*****************************************************************************\
  \Constants
\*****************************************************************************/
ATM_DEFINE_LOGGING_ID

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
/** @brief Function is used to get the status of file 
    @return TRUE if ok, FALSE otherwise
*/
static bool GetFileStatus(void);
static void ReadPartitionNameFromConfigFile(char *partition_name);

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/

static void ReadPartitionNameFromConfigFile(char *partition_name)
{
    ATM_DEBUG_DEFINE_FUNC(ReadPartitionNameFromConfigFile)
    ATM_LOG_LOW_REPORT_0("Start ReadPartitionNameFromConfigFile");

    SYSTEM_STATUS  status = CAMPMAN_STATUS_OK;
    SYSTEMCONFIG_HANDLE  file_handle = SYSTEMCONFIG_HANDLE_INVALID;
    uint32_t  len = 0U;

    /* Open config file */
    status = SYSTEMCONFIG_OpenFile(ATMLIB_CONFIG_FILE_NAME, &file_handle);
    if (SYSTEM_STATUS_IS_OK(status))
    {
        /* Get partition name */
        len = ATMLIB_SECONDPASS_PARTITION_NAME_MAX_LENGTH;
        status = SYSTEMCONFIG_GetStringValue(file_handle, CAMPMAN_CONFIG_FILE_SECTION_NAME, "CAMPAIGN_TEMP_PARTITION_NAME", &len, partition_name);
        if (!SYSTEM_STATUS_IS_OK(status))
        {
            /* set the Default value */
            ATM_LOG_WARNING_3("Unable read section: %s ,Key: %s, 0x%x. Using Default", CAMPMAN_CONFIG_FILE_SECTION_NAME, "ADSMART_PARTITION_NAME", status);
            strncpy(partition_name, ATMLIB_SECONDPASS_FILE_PARTITION_NAME, ATMLIB_SECONDPASS_PARTITION_NAME_MAX_LENGTH);
        }

        /* Close config file */
        status = SYSTEMCONFIG_CloseFile(file_handle);
        ATM_XDEBUG_CHECK_P(status, SYSTEMCONFIG_STATUS_OK);
    }
    else
    {
        /* set the Default value */
        ATM_LOG_WARNING_2("Unable to open atm config file: %s, 0x%x. Using Default", ATMLIB_CONFIG_FILE_NAME, status);
        strncpy(partition_name, ATMLIB_SECONDPASS_FILE_PARTITION_NAME, ATMLIB_SECONDPASS_PARTITION_NAME_MAX_LENGTH);
    }
}

static bool GetFileStatus()
{
    ATM_DEBUG_DEFINE_FUNC(GetFileStatus)
    SYSTEM_STATUS status = CAMPMAN_STATUS_OK;
    char mount_point[ATMLIB_SECONDPASS_FILE_MAX_MOUNT_LOCATION_LENGTH];
    char partition_name[ATMLIB_SECONDPASS_PARTITION_NAME_MAX_LENGTH];
    struct stat filestatus;
    bool bIsFileExist = false;
    errno_t rc;

    /* Get Partition Name */
    ReadPartitionNameFromConfigFile(partition_name);
    /*get the mount point */
#if 0
    status = PDM_FS_GetMountPoint((uint8_t*)partition_name, (uint8_t*)mount_point, ATMLIB_SECONDPASS_FILE_MAX_MOUNT_LOCATION_LENGTH);
    ATM_XERR_GO_P(status, PDM_FS_STATUS_OK);
#else
    status = ATMLIB_MPL_DISK_MAN_FS_GetMountPoint((uint8_t*)partition_name, (uint8_t*)mount_point, ATMLIB_PROMO_MAX_LOCATION_NAME_LENGTH);
    ATM_XERR_GO_P(status, ATMLIB_MPL_DISK_MAN_STATUS_OK);
#endif

    rc = memset_s(SPFilePath, ATMLIB_SECONDPASS_FULL_FILE_LOCATION_LENGTH, 0, ATMLIB_SECONDPASS_FULL_FILE_LOCATION_LENGTH);
    ATM_XERR_GO(rc == EOK);

    SPFilePath[0] = '\0';
    rc = strncpy_s(SPFilePath, ATMLIB_SECONDPASS_FULL_FILE_LOCATION_LENGTH, mount_point, ATMLIB_SECONDPASS_FILE_MAX_MOUNT_LOCATION_LENGTH);
    ATM_XERR_GO(rc == EOK);

    ATM_LOG_LOW_REPORT_1("Mount Point is <%s>", SPFilePath);

    rc = strcat_s(SPFilePath, ATMLIB_SECONDPASS_FULL_FILE_LOCATION_LENGTH, "/");
    ATM_XERR_GO(rc == EOK);

    rc = strcat_s(SPFilePath, ATMLIB_SECONDPASS_FULL_FILE_LOCATION_LENGTH, ATMLIB_SECONDPASS_FILE_NAME);
    ATM_XERR_GO(rc == EOK);

    ATM_LOG_LOW_REPORT_1("file path is <%s>", SPFilePath);

    if(stat(SPFilePath,&filestatus) == -1)
    {
        ATM_LOG_LOW_REPORT_0("File is not exist");
        bIsFileExist = false;
    }
    else
    {
        ATM_LOG_LOW_REPORT_0("File is  exist");
        bIsFileExist = true;
    }

    ATM_EXIT_POINT
    ATM_LOG_FN_EXIT(status);
    return bIsFileExist;
	
}

/*===========================================================================*/
SYSTEM_STATUS OpenCampaignCacheFileForWrite()
{
    ATM_DEBUG_DEFINE_FUNC(OpenCampaignCacheFileForWrite)
    SYSTEM_STATUS status               = CAMPMAN_STATUS_OK;

    if(fd == -1)
    {
        /* Checking file status. If the file already exist remove and create fresh file*/
        if(GetFileStatus() == true)
        {
            /* Remove the file from the disk*/
            RemoveCampaignCacheFile();
        }
        /* Creates the file if not exists and opens the second pass file with Read write mode if exists from the disk*/
        fd = open(SPFilePath,O_CREAT|O_RDWR ,0644);
        if (fd == -1)
        {
          status = CAMPMAN_STATUS_ERROR;
          ATM_LOG_LOW_REPORT_1("Failed to open the file, errno:%u",errno);
        }
    }

    return status;

}

/*===========================================================================*/
SYSTEM_STATUS WriteCampaignDataintoCacheFile(uint8_t* data, int length)
{
    ATM_DEBUG_DEFINE_FUNC(WriteCampaignDataintoCacheFile)
    SYSTEM_STATUS status = CAMPMAN_STATUS_OK;
    uint32_t   writtenbytes;

    if((data == NULL) || (length <= 0))
    {
        ATM_LOG_LOW_REPORT_0("No campaign data to write into second pass file");
        status = CAMPMAN_STATUS_INVALID_PARAMS;
    }
    else
    {
        /* Writes the campaign data into the second pass file*/
        writtenbytes= (uint32_t)write(fd, data, (length+CAMPAIGN_VERSION_LENGTH_BYTES));
        ATM_LOG_LOW_REPORT_1("number of bytes written into file = <%d> ", writtenbytes);
    }

    return status;
}
/*===========================================================================*/
SYSTEM_STATUS OpenCampaignCacheFileForRead()
{
    ATM_DEBUG_DEFINE_FUNC(OpenCampaignCacheFileForRead)
    SYSTEM_STATUS status = CAMPMAN_STATUS_OK;

    /* Opens the second pass file with Read only mode from the disk*/
    fd = open(SPFilePath,O_RDONLY ,0644);
    if (fd == -1)
    {
        status = CAMPMAN_STATUS_ERROR;
        ATM_LOG_LOW_REPORT_1("Failed to open the file, errno:%u",errno);
    }

    return status;
}
/*===========================================================================*/
SYSTEM_STATUS GetCampaignDataFromCacheFile(uint8_t** campaign, uint32_t * length)
{
    ATM_DEBUG_DEFINE_FUNC(GetCampaignDataFromCacheFile)
    uint32_t    readbytes = 0U;
    uint32_t    cmpnln = 0U;
    errno_t rc;

    rc = memset_s(RBuffer, MAX_SECONDPASS_READ_BUFFER_SIZE, 0, MAX_SECONDPASS_READ_BUFFER_SIZE);
    ATM_XERR_GO(rc == EOK);

    /* Reads the campaign data from the second pass file*/
    if(read(fd,RBuffer,CAMPAIGN_VERSION_LENGTH_BYTES) <= 0)
    {
        *length = 0U;
        return CAMPMAN_STATUS_ERROR;
    }

    /* Caculate the campaign length from the read data*/
    cmpnln = CAL_CAMPAIGN_LENGTH(RBuffer);

    /* Reads the campaign data from the second pass file*/
    readbytes =  (uint32_t)read(fd,(RBuffer+CAMPAIGN_VERSION_LENGTH_BYTES),cmpnln);

    *campaign = RBuffer;
    *length= cmpnln+CAMPAIGN_VERSION_LENGTH_BYTES;

    ATM_LOG_LOW_REPORT_1("Total bytes read from file for the campaign = <%d>",*length);

    ATM_EXIT_POINT
    return CAMPMAN_STATUS_OK;
}
/*===========================================================================*/
SYSTEM_STATUS CloseCampaignCacheFile()
{
    ATM_DEBUG_DEFINE_FUNC(CloseCampaignCacheFile)
    SYSTEM_STATUS status = CAMPMAN_STATUS_OK;

    /* Close the second pass file if it is open*/
    if(fd != -1)
    {
        close(fd);
    }
    ATM_LOG_LOW_REPORT_0("closed the second pass file ");
    return status;
}
/*===========================================================================*/
SYSTEM_STATUS RemoveCampaignCacheFile()
{
    ATM_DEBUG_DEFINE_FUNC(RemoveCampaignCacheFile)
    SYSTEM_STATUS status = CAMPMAN_STATUS_OK;
    uint32_t rval = -1;

    /* Close the second pass file before it is remove from disk*/
    if(fd != -1)
    {
        close(fd);
        fd = -1;
    }

    /* Remove the second pass file*/
    rval = remove(SPFilePath);

    if(rval == 0)
    {
        ATM_LOG_LOW_REPORT_0("Second pass file successfully removed");
    }

    return status;
}
/*===========================================================================*/
/*EOF*/

