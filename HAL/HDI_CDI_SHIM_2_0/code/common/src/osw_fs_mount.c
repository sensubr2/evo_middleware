 /*****************************************************************************

*  Copyright (c) 2015 : CISCO
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name             :  Fusion 1 (F1)
*  Task/Module Name         :  HDI to CDI Conversion Layer
*  File Name                :  osw_fs_mount.c
*  Author                   :  nagesven
*  Originated               :  04/March/2015
*
******************************************************************************/

/*
    CQ=>ULive02382441-SHIM Interface for file system mounting support
    
*/

#ifdef STBS
#include <stdio.h>                /* To remove error C2183 ( STBS - win32 compiler): translation unit is empty (preprocessor generating empty file) */
#endif

#include <stdbool.h>
#include "osw_iface.h"
#include "osw_pnp.h"
#include "nds/xstore.h"
#include "common.h"
#include "ucos.h"
#include "drvinit.h"
#include "shim_debug.h"
#include "osw_fs_mount.h"

#ifdef  SHIM_ENABLE_STORAGE_HELPER_FS_MOUNT
#include <sys/mount.h>
#include <errno.h>
#endif

typedef struct stat Stat;

/* Following is needed if you want to achieve re-entrant while mounting. 
 * Ex: For nvramfs we are using global vars, refer xstore_mount_partition API in storage helper
OS_EVENT *fs_mount_sem=NULL;
*/
#ifdef SHIM_ENABLE_FS_MOUNT 
static OSW_STATUS CreateMountPath(const char *dir,const int perms);
static OSW_STATUS do_mkdir(const char *path, mode_t mode);
#endif

/************************************************************************/
#ifdef  SHIM_ENABLE_STORAGE_HELPER_FS_MOUNT
/* Max options(comma separated) size for mount system call */
#define MOUNT_OPTION_FLAG_BUFFER_SIZE             (255)

/* File System type */
#define XSTORE_FS_TMPFS			 (0x21U)	

/*  definitions for TMPFS. */
#define XSTORE_MOUNT_TMPFS_NONE               (0x00000000U)
#define XSTORE_MOUNT_TMPFS_SIZE               (0x00000001U)
#define XSTORE_MOUNT_TMPFS_MODE               (0x00000002U)

#define XSTORE_MAX_OPTION_LENGTH    (32U)

/* XStoreFSTMPMountEx structure */
typedef struct XStoreFSTMPFSMount_cdi
{
	char  size[XSTORE_MAX_OPTION_LENGTH];      // ex: size=3m means 3 MegaBytes for tmpfs
	char  mode[XSTORE_MAX_OPTION_LENGTH];
    uint32_t  options;
	
} XStoreFSTMPFSMount;

#define DBUG_ENTER(a)
#define DBUG_PRINT(a,b)
#define DBUG_RETURN(a)      return(a)

/**
*   @brief wrapper function to set errno 
*/
static inline void set_errno(int value)
{
    errno = value;
}

int32_t shim_xstore_mount_partition(
      const XStoreMountPoint mountPoint,
      const XStorePartitionInfo * const partitionInfo,
      const uint32_t mountFlags,
      const void * const mountData);

static int storage_parse_tmpfs_mount_data
                                (const XStorePartitionInfo * const partitionInfo,
                                 const void * const mountData, char *pdata);

#endif

/************************************************************************/

/* Following is needed if you want to achieve re-entrant while mounting. 
 * Ex: For nvramfs we are using global vars, refer xstore_mount_partition API in storage helper
OSW_STATUS OSW_StoreFileSystemInit(void)
{
    USB_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_ENTRY,"");    
	if ( NULL == fs_mount_sem )
	{
		fs_mount_sem = OSSemCreate(1);
	}
    if(fs_mount_sem==NULL)
    {
        USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Semaphore creation failed");
        return OSW_NOT_OK;
    }    
    
    USB_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT,"Sucess");   
    return OK;
}

*/

OSW_STATUS OSW_StoreMountFileSystem(const ShimStoragePartitionMountPoint mountPoint,
                               const OSW_STORAGE_PARTITION_INFO * const partition,
                               const uint32_t mountFlags,
                               const void * const mountData)
{

#ifdef SHIM_ENABLE_FS_MOUNT  
	int32_t retval=0;
	OSW_STATUS status=OSW_OK;
	UBYTE err=OS_NO_ERR;
	XStorePartitionInfo xpartitionInfo;

	USB_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_ENTRY,"");    
	if((partition==NULL)||(mountPoint==NULL))
	{        
		USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Invalid Parameter");                         
		return OSW_PARAMETER_ERROR;
	}
	xpartitionInfo.features             =     partition->features;
	xpartitionInfo.numSectors         =     partition->numSectors;
	xpartitionInfo.startSector        =     partition->startSector;
	xpartitionInfo.type                =     partition->type;
	xpartitionInfo.device.name         =     partition->deviceName.name;
	xpartitionInfo.device.length        =       partition->deviceName.length;
	/* Following is needed if you want to achieve re-entrant while mounting. 
	 * Ex: For nvramfs we are using global vars, refer xstore_mount_partition API in storage helper
	OSSemPend(fs_mount_sem,OS_NO_TIMEOUT,&err);
	*/
	if(err!=OS_NO_ERR)
	{
		USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed to acqurie semaphore");
		return OSW_NOT_OK;
	}
	status = CreateMountPath(mountPoint,mountFlags);
	if(!(status == OSW_OK))
	{
		USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Mount point creation failed");                        
		/* Following is needed if you want to achieve re-entrant while mounting. 
		 * Ex: For nvramfs we are using global vars, refer xstore_mount_partition API in storage helper
		OSSemPost(fs_mount_sem);
		*/
		return OSW_NOT_OK;
	}
#ifdef  SHIM_ENABLE_STORAGE_HELPER_FS_MOUNT
	retval=shim_xstore_mount_partition(mountPoint,&xpartitionInfo,mountFlags, mountData);
#else
	retval=xstore_mount_partition(mountPoint,&xpartitionInfo,mountFlags, mountData);
#endif

	if(retval==-1)
	{
		USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"xstore_mount_partition failed errno:%d",errno);                        
		/* Following is needed if you want to achieve re-entrant while mounting. 
		 * Ex: For nvramfs we are using global vars, refer xstore_mount_partition API in storage helper
		OSSemPost(fs_mount_sem);
		*/
		return OSW_NOT_OK;
	}
    /* Following is needed if you want to achieve re-entrant while mounting. 
	 * Ex: For nvramfs we are using global vars, refer xstore_mount_partition API in storage helper
	OSSemPost(fs_mount_sem);
	*/
	USB_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT,"");
	return OSW_OK;
#else    
	USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"FEATURE NOT SUPPORTED");    
	return OSW_NOT_OK;    
#endif  

}

#ifdef SHIM_ENABLE_FS_MOUNT
static OSW_STATUS CreateMountPath(const char *dir,const int perms) {
        char tmp[MOUNT_POINT_PATH_MAX];
        char *p = NULL;
		OSW_STATUS status = OSW_OK;
		int perm;
        size_t len;
		USB_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_ENTRY,"");    
	
        snprintf(tmp, sizeof(tmp),"%s",dir);
        len = strlen(tmp);
		if((tmp[0] != '/') || (len <= 1))
		{        
			USB_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Invalid Parameter");                         
			return OSW_PARAMETER_ERROR;
		}
		
		switch(perms)
		{
			case OSW_STORAGE_MOUNT_READ_WRITE: 
					perm = (S_IRWXU|S_IRWXG);
					break;
			default:
					perm = S_IRUSR;
					break;
		}
		
        if(tmp[len - 1] == '/')
                tmp[len - 1] = 0;
        for(p = tmp + 1; (*p && status == OSW_OK); p++)
		{
                if(*p == '/') {
                        *p = 0;
                        status = do_mkdir(tmp, perm);
                        *p = '/';
                }
		}
		
		if(status == OSW_OK)
		{
			status = do_mkdir(tmp, perm);
		}
		
		if(!(status == OSW_OK))
		{
			return OSW_NOT_OK;
		}
		return OSW_OK;
}

static OSW_STATUS do_mkdir(const char *path, mode_t mode)
{
    Stat            st;
    OSW_STATUS      status = OSW_OK;

    if (stat(path, &st) != OSW_OK)
    {
        /* Directory does not exist. EEXIST for race condition */
        if (mkdir(path, mode) != OSW_OK && errno != EEXIST)
            status = OSW_NOT_OK;
    }
    else if (!S_ISDIR(st.st_mode))
    {
        errno = ENOTDIR;
        status = OSW_NOT_OK;
    }

    return status;
}

#endif

#ifdef  SHIM_ENABLE_STORAGE_HELPER_FS_MOUNT
/**
 ******************************************************************
 *
 *  @brief Mounts the specified partition at the specified mount point.
 *  Internally calls the mount system call.
 *
 * @param[in] mountPoint - mount point
 * @param[in] partitionInfo - partition name and file system type
 * @param[in] mountFlags - (read-only/read-write)
 * @param[in] mountData - specific to file system
 *
 * @return 0/-1 on success/fail
 *
 *******************************************************************
 */
int32_t shim_xstore_mount_partition(
      const XStoreMountPoint mountPoint,
      const XStorePartitionInfo * const partitionInfo,
      const uint32_t mountFlags,
      const void * const mountData)
{
	char        *fstype = NULL;
	void        *data = NULL;
    int         ret = 0;
	uint8_t	    ui8Status = 0U;
	struct stat statbuf;
    char        optionFlagBuf[MOUNT_OPTION_FLAG_BUFFER_SIZE];

	DBUG_ENTER("shim_xstore_mount_partition");

	do
	{
		if(partitionInfo->type != XSTORE_FS_NFS)
		{
			DBUG_PRINT("shim_xstore_mount_partition", ("device name = %s", partitionInfo->device.name));
		}
		DBUG_PRINT("shim_xstore_mount_partition", ("mountPoint  = %s, type = %d, mountflags = %u", \
			mountPoint, partitionInfo->type, mountFlags));		
		
		switch(partitionInfo->type)
		{
			case XSTORE_FS_TMPFS:
			{
				fstype = "tmpfs";
				/* memset the option flag buffer */
		                memset(optionFlagBuf,0,sizeof(optionFlagBuf));
                		ret = storage_parse_tmpfs_mount_data(partitionInfo,mountData,optionFlagBuf);
				if(ret<0)
				{
					DBUG_RETURN(ret);
				}
				data = optionFlagBuf;
				break;					 
			}
			case XSTORE_FS_VFAT:
			{
				fstype = "vfat";
				break;			
			}
			default:
			{
				DBUG_PRINT("shim_xstore_mount_partition", ("invalid paramater" 
				            "Filesystem[0x%X] is not supported by storage helper",partitionInfo->type));
				set_errno(EINVAL);
				ui8Status = 1U;
				break;
			}
		}

		/*
		Mountpoint(i.e user,group and permissions of mountpoint) on exit from the storage helper should be same as
		mountpoint(i.e user,group and permissions of mountpoint) on entry to storage helper.
		For this, cache the directory info before mount operation and 
		modify the mount point permissions back to the original cached info after mounting
		*/
		memset(&statbuf,0,sizeof(struct stat));
		ret = stat(mountPoint, &statbuf);
		if (ret < 0)
		{
			DBUG_PRINT("shim_xstore_mount_partition", ("stat(%s) failed, errno = %d",mountPoint, errno));
			ui8Status = 1U;
			break;
		}	  
		DBUG_PRINT("shim_xstore_mount_partition", ("Before mount() uid:%d gid:%d mode:%o",statbuf.st_uid,statbuf.st_gid,statbuf.st_mode));

		/*Call the mount System call.*/
		ret = mount(partitionInfo->device.name, mountPoint, fstype, (unsigned long)mountFlags, data);
		if (ret != 0)
		{
			DBUG_PRINT("shim_xstore_mount_partition", ("mount() failed, ret = %d, errno = %d", ret, errno));
			ui8Status = 1U;
			break;
		}
		else
		{
#ifdef __linux__
			if(getuid() != 0)
			{
				if(-1 == chown(mountPoint, statbuf.st_uid, statbuf.st_gid))
				{   
					DBUG_PRINT("shim_xstore_mount_partition", ("chown(%s) for uid:%d gid:%d failed. errno = %d\n", \
						mountPoint,statbuf.st_uid,statbuf.st_gid,errno));
				}

				if(-1 == chmod(mountPoint, statbuf.st_mode))
				{
					DBUG_PRINT("shim_xstore_mount_partition",("chmod(%s) to mode:%o failed. errno =%d\n", \
						mountPoint,statbuf.st_mode,errno));
				}
			}
#endif
		}

	}while (0);

	if ( ui8Status)
	{
		DBUG_RETURN(-1);
	}
	else
	{
		DBUG_RETURN(0);
	}
}



/*
 * @breif           This function parses TMPFS moutData flags
 *
 * @return          @li  0 if no error
 *                  @li -1 if an error occurs
 */
static int storage_parse_tmpfs_mount_data
                                (const XStorePartitionInfo * const partitionInfo,
                                 const void * const mountData, char *pdata)
{
    XStoreFSTMPFSMount *pXStoreFSTMPFSMount;
	uint16_t len;

	if(mountData == NULL)
	{
		DBUG_PRINT("storage_parse_tmpfs_mount_data", ("mounting TMPFS as mountData NIL"));						
	}
	else
	{
			pXStoreFSTMPFSMount = (XStoreFSTMPFSMount *)mountData;
			if(pXStoreFSTMPFSMount->options == XSTORE_MOUNT_TMPFS_NONE)
			{
				DBUG_PRINT("storage_parse_tmpfs_mount_data", ("mounting TMPFS as flag is (0x%x)",pXStoreFSTMPFSMount->options));
			}
			else 
			{
				if((pXStoreFSTMPFSMount->options & XSTORE_MOUNT_TMPFS_SIZE) == XSTORE_MOUNT_TMPFS_SIZE)
				{
					snprintf(pdata,MOUNT_OPTION_FLAG_BUFFER_SIZE,pXStoreFSTMPFSMount->size);
					DBUG_PRINT("storage_parse_tmpfs_mount_data",("Mount option size is set"));
				}
				
				if((pXStoreFSTMPFSMount->options & XSTORE_MOUNT_TMPFS_MODE) == XSTORE_MOUNT_TMPFS_MODE)
				{
					len=strlen(pdata);
					snprintf((pdata+len),(MOUNT_OPTION_FLAG_BUFFER_SIZE-len),",");
					len=strlen(pdata);
					snprintf((pdata+len),(MOUNT_OPTION_FLAG_BUFFER_SIZE-len),pXStoreFSTMPFSMount->mode);
					DBUG_PRINT("storage_parse_tmpfs_mount_data",("Mount option mode is set"));
				}
			}
	}
	
	DBUG_RETURN(0);				
}

#endif


