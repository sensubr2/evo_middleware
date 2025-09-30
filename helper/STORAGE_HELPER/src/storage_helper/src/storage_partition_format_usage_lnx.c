/**
 * @file storage_partition_format_usage_lnx.c
 *
 * @verbatim
 *
 * Copyright (c) NDS Limited 2007
 *
 * P R O P R I E T A R Y  & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in
 * NDS Limited and may not be used except in accordance with the terms
 * of the licence that you have entered into with NDS Limited.
 * Use of this material without an express licence from NDS Limited
 * shall be an infringement of copyright and any other intellectual
 * property rights that may be incorporated with this material.
 *
 * @endverbatim
 *
 * @project    $project $
 * @component     $component $
 * @interface     $filename$
 * @identifier    $id   $
 * @creation      $date $
 * @author     $author $
 * @version    $revision $
 * @modification  $author:$$date:$$modtime:$
 *
 * @brief   Convert request/response objects into byte array buffer
 *    Convert byte array buffer into request/response objects
 */

/*****************************************************************************/
/*** I N C L U D E S *********************************************************/
/*****************************************************************************/


#include <storage_partition_format_usage_lnx.h>

#define MOUNT_OPTION_FLAG_BUFFER_SIZE             (255)

#if defined(ENABLE_PROCESS_PRIVILEGE) && defined (ENABLE_INFINITE_UX_SUPPORT)
int setpermission(char *path, int permission, int user, int group);
int setpermission_pattern(char *path, int permission, int user, int group, char* pattern);
int file_select(struct direct *entry);
#endif

#if defined (_STORAGE_LINUX_STB)
/**
 * @brief To encode the parameters passing to remote procedure
 *
 * @param[in]   servermntlocation - is  the  address of the procedures argument
 * @param[out] xdr - encoded input parameter
 *
 * @return  TRUE/FALSE
 */
static bool_t storage_servermntlocation (XDR *xdr, char **servermntlocation)
{
	if (!xdr_string (xdr, servermntlocation, DIR_SIZE))
	{
		return FALSE;
	}
	else
	{
		return TRUE;
	}
}

/**
 * @brief To decode  the results from the  remote procedure
 *
 * @param[in] xdr - encoded result
 * @param[out] objp - root file handle after parsing encoded result
 *
 * @return  TRUE/FALSE
 */
static bool_t storage_getmountoutput (XDR *xdr, mountoutput *objp)
{
	if (!xdr_u_int (xdr, &objp->mount_error))
	{
		return FALSE;
	}

	if(objp->mount_error == 0)
	{
		if (!xdr_opaque (xdr, objp->rootfilehandle,ROOTHANDLESIZE))
		{
			return FALSE;
		}
	}
	return TRUE;
}

static int storage_mount_nfs(
      const XStoreMountPoint mountPoint,
      const XStorePartitionInfo * const partitionInfo,
      const uint32_t mountFlags,
      const void * const mountData)
	
{
	char * fstype = NULL;
	void * data = NULL;
	int ret = 0;	
	uint32_t ui32Flag = 0U;
	struct nfs_mount_data * p_nfs_mount_data = NULL;
	XStoreFSNFSMount * pXStoreFSNFSMount = NULL;
	char *host, *servermntlocation;
	enum clnt_stat clntstat;
	struct sockaddr_in nfs_server_addr;
	static struct pmap pmap_mountdata = {MNTDEMON, 2U, IPPROTO_UDP, 0U};
	int32_t	nfsclientsock;
	mountoutput mount_output;
	uint16_t nfsport = 0U;
	long unsigned nfsvers = 0U;
	void *		  addr = NULL;
	uint8_t	   ui8Status = 0U;
	struct pmaplist * pmapl;

	do
	{
		mount_output.mount_error = 0U;
		fstype = "nfs";

		pXStoreFSNFSMount = (XStoreFSNFSMount *)mountData;
		p_nfs_mount_data = (struct nfs_mount_data *)STORAGE_MALLOC(sizeof(struct nfs_mount_data));
		if (p_nfs_mount_data == NULL)
		{
			DBUG_PRINT("xstore_mount_partition", ("malloc() failed, errno = %d", errno));
			set_errno(ENOMEM);
			ui8Status = 1U;
			break;
		}
		DBUG_PRINT_MEM("xstore_mount_partition", p_nfs_mount_data);
		memset(p_nfs_mount_data, 0, sizeof(struct nfs_mount_data));
		servermntlocation = pXStoreFSNFSMount->serverMountPoint;

		ui32Flag = ((uint32_t)p_nfs_mount_data->flags) | 0U /*NFS_MOUNT_UDP*/;
		p_nfs_mount_data->flags = (int32_t)ui32Flag ;
		ui32Flag = ((uint32_t)p_nfs_mount_data->flags) | ((uint32_t)NFS_MOUNT_NONLM);
		p_nfs_mount_data->flags  = (int32_t)ui32Flag;

		p_nfs_mount_data->version  = MOUNT_VERSION;
		p_nfs_mount_data->timeo    = MOUNT_TIME;
		p_nfs_mount_data->retrans  = MOUNT_RETRANS;
		p_nfs_mount_data->acregmin = MOUNT_ACREGMIN;
		p_nfs_mount_data->acregmax = MOUNT_ACREGMAX;
		p_nfs_mount_data->acdirmin = MOUNT_ACDIRMIN;
		p_nfs_mount_data->acdirmax = MOUNT_ACDIRMAX;
		p_nfs_mount_data->namlen   = MOUNT_NAMLEN;

		/*
		MOUNT protocol :
		MOUNT protocol is to get initial filehandle for the root of the exported filesystem. 
		PROTOCOL : UDP is used in preference to TCP for the MOUNT call since it requires 
		only a single RPC taht conveys a small amount of data. The overhead in setting up a 
		TCP connection cannot justify such a brief exchange.

		AUTHENTICATION : Since the MOUNT protocol cannot be used to change state on the server, 
		client authentication is not particularly important. Since MOUNT requests generally originate 
		from a system mount process using superuser (UID = 0) credentials, there is no need to 
		identify a particular user. Servers generaaly ignore the credential permitting either 
		AUTH_NONE or AUTH_SYS credentials.*/

		/*get the mount version from mount demon */
		nfs_server_addr.sin_family = (uint16_t)AF_INET;
		nfs_server_addr.sin_addr.s_addr = pXStoreFSNFSMount->serverIpAddress;
		nfs_server_addr.sin_port = PMAPPORT;

		for(( pmapl = (struct pmaplist *)pmap_getmaps(&nfs_server_addr));pmapl; (pmapl = pmapl->pml_next))
		{
			if ((pmapl->pml_map.pm_prog != pmap_mountdata.pm_prog)  )
			{
				continue;
			}

			if ( pmapl->pml_map.pm_vers > 2U ||pmapl->pml_map.pm_vers <=0)
			{
				continue;
			}
			if (  ( pmap_mountdata.pm_prot && ( pmapl->pml_map.pm_prot != pmap_mountdata.pm_prot )) ||
				(pmap_mountdata.pm_port && ( pmapl->pml_map.pm_port != pmap_mountdata.pm_port )))
			{
				continue;
			}

			memcpy(&pmap_mountdata, &pmapl->pml_map, sizeof(pmap_mountdata));
		}

		host = inet_ntoa(nfs_server_addr.sin_addr);

		/* callrpc: get initial filehandle for the root of the exported filesystem using MOUNT protocol. 
		inputs: server name, mount demon number, version, and mount procedure running on server.
		Mount demon has only one procedure. 
		outputs:  filehandle for the root of the exported filesystem */

		clntstat = callrpc ( host, MNTDEMON,  pmap_mountdata.pm_vers, 
					MNTPROCESS, (xdrproc_t) storage_servermntlocation, (char *)&servermntlocation, 
					(xdrproc_t) storage_getmountoutput, (char *) &mount_output);
		if (clntstat != 0)
		{
			clnt_perrno (clntstat);
		}

		if (mount_output.mount_error != 0U)
		{
			DBUG_PRINT("xstore_mount_partition",("clnt_call() %s:%s failed, reason given by server: %d",  \
				 host, servermntlocation, mount_output.mount_error));
			ui8Status = 1U;
			break;
		}

		nfsvers = ( ( pmap_mountdata.pm_vers < 2U) ? (2U) : ( pmap_mountdata.pm_vers) );
		if (nfsvers == 2U)
		{
			/* Pass root file handle to client nfs filesystem */
			memcpy(p_nfs_mount_data->root.data, (char *) mount_output.rootfilehandle,(size_t)NFS_FHSIZE);
			p_nfs_mount_data->root.size = (unsigned short)NFS_FHSIZE;
			memcpy(p_nfs_mount_data->old_root.data,(char *) mount_output.rootfilehandle,(size_t)NFS_FHSIZE);
		}
		else
		{
			DBUG_PRINT("xstore_mount_partition", ("Currently storage helper has support for only nfs version 2. nfsvers = %d ", nfsvers));
			break;
		}

		/* nfs server and client communicate through socket. So create client socket and connect it to nfs server demon */
		nfsclientsock = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
		if (nfsclientsock < 0)
		{
			DBUG_PRINT("xstore_mount_partition", ("socket() failed, errno = %d", errno));
			ui8Status = 1U;
			break;
		}

		nfs_server_addr.sin_family = (uint16_t)AF_INET;
		nfs_server_addr.sin_addr.s_addr = pXStoreFSNFSMount->serverIpAddress;
		nfs_server_addr.sin_port = 111U /*PMAPPORT*/;
		nfsport = pmap_getport(&nfs_server_addr, 100003U/*NFS_PROGRAM*/, 2U, (uint32_t)IPPROTO_UDP);
		if (nfsport != 0U)
		{
			nfs_server_addr.sin_port = htons((uint16_t)nfsport);
		}

		if (bindresvport(nfsclientsock, 0) < 0)
		{
			DBUG_PRINT("xstore_mount_partition", ("bindresvport() failed, errno = %d", errno));
			ui8Status = 1U;
			break;
		}
		memcpy(&p_nfs_mount_data->addr, &nfs_server_addr, sizeof(struct sockaddr_in));
		addr = (void*)&p_nfs_mount_data->addr;
		ret = connect(nfsclientsock, (struct sockaddr *)addr , sizeof(struct sockaddr_in));
		if (ret < 0)
		{
			DBUG_PRINT("xstore_mount_partition", ("connect() failed, errno = %d", errno));
			ui8Status = 1U;
			break;
		}

		/*pass client socket to client nfs filesystem */
		p_nfs_mount_data->fd = nfsclientsock;
		data = (void *)p_nfs_mount_data;
	}while(0);

	if ( ui8Status )
	{
		DBUG_RETURN(-1);
	}

	ret = mount(NULL, mountPoint, fstype, (unsigned long)mountFlags, data);

	if (p_nfs_mount_data != NULL)
	{
		STORAGE_FREE(p_nfs_mount_data);
	}
	if ( ret<0)
	{
		DBUG_RETURN(-1);
	}
	else
	{
		DBUG_RETURN(0);
	}

}
#endif

/*
* @breif - This function parses the user input flags and create mount options for ext2/3/4 file system
* For EXT2/3/4 filesystem mount use case is like this.
* 1)If mountdata is NULL or flags (in mountdata) is  XSTORE_MOUNT_EXT_NONE(i.e no jounalling), mount EXT2 filesystem
* 2)If flags (in mountdata) is  WRITEBACK and partition contains EXT3 filesystem, mount EXT3 filesystem in WRITEBACK journalling mode.
* 3)If flags (in mountdata) is  ORDERED and partition contains EXT3 filesystem, mount EXT3 filesystem in ORDERED journalling mode.
* 4)If flags (in mountdata) is  JOURNALED and partition contains EXT3 filesystem, mount EXT3 filesystem in JOURNALED mode.
* 5)If flags (in mountdata) is  WRITEBACK and partition contains EXT4 filesystem, mount EXT4 filesystem in WRITEBACK journalling mode.
* 6)If flags (in mountdata) is  ORDERED and partition contains EXT4 filesystem, mount EXT4 filesystem in ORDERED journalling mode.
* 7)If flags (in mountdata) is  JOURNALED and partition contains EXT4 filesystem, mount EXT4 filesystem in JOURNALED mode.
* 8)If flags (in mountdata) is  XSTORE_MOUNT_EXT_EXT4_ASYNC_COMMIT and partition contains EXT4 filesystem, mount EXT4 filesystem with journal_async_commit option.
* 9)If flags (in mountdata) is  XSTORE_MOUNT_EXT_EXT4_NOXATTR and partition contains EXT4 filesystem, mount EXT4 filesystem with nouser_xattr option.
* 10)If flags (in mountdata) is  XSTORE_MOUNT_EXT_EXT4_NO_DEFALLOC and partition contains EXT4 filesystem, mount EXT4 filesystem with nodelalloc option.
*/
static int storage_parse_extfs_mount_flags(
      const XStorePartitionInfo * const partitionInfo,
      const void * const mountData, char **pfstype, char *pdata)
{
	XStoreFSEXTMount *pXStoreFSEXTMount;
	XStoreFSEXTMountEx *pXStoreFSEXTMountEx = NULL;
	uint16_t    inodeReadahead = 0,
	            len;
	char    *fstype = NULL;
		
    *pfstype = NULL;
    
	if(mountData == NULL)
	{
		fstype = "ext2";
		DBUG_PRINT("xstore_mount_partition", ("mounting EXT2 fs as mountData is NULL."));						
	}
	else
	{
	    pXStoreFSEXTMount = (XStoreFSEXTMount *)mountData;
		if(pXStoreFSEXTMount->flags == XSTORE_MOUNT_EXT_NONE)
		{
			fstype = "ext2";
    		DBUG_PRINT("xstore_mount_partition", ("mounting EXT2 fs as flag is (0x%x)",pXStoreFSEXTMount->flags));
		}
		else 
	    {
	        if((partitionInfo->features & XSTORE_PARTITION_FEATURE_EXT3) == XSTORE_PARTITION_FEATURE_EXT3)
    		{
    			fstype = "ext3";
                DBUG_PRINT("xstore_mount_partition", ("EXT3 Mount flags(0x%x)",pXStoreFSEXTMount->flags));
        	}
    		else if((partitionInfo->features & XSTORE_PARTITION_FEATURE_EXT4) == XSTORE_PARTITION_FEATURE_EXT4)
    		{
    			fstype = "ext4";
    			pXStoreFSEXTMountEx = (XStoreFSEXTMountEx *)mountData;
    			inodeReadahead = pXStoreFSEXTMountEx->inodeReadahead;
    			
    			DBUG_PRINT("xstore_mount_partition", ("EXT4 Mount flags(0x%X) commitInterval(%d) inodeReadahead[%d]",
                       pXStoreFSEXTMountEx->flags,pXStoreFSEXTMountEx->commitInterval,pXStoreFSEXTMountEx->inodeReadahead));

    			/*This is done because default value for inode_readahead_blks is 32 and if set lesser than 32 might affect the performance*/
    			if(inodeReadahead < 32) 
    			{ 
    				inodeReadahead = 32; 
    				DBUG_PRINT("xstore_mount_partition", ("Mount option inode_readahead_blks is set to 32"));
    			}
    		}
    		else
    		{
              DBUG_PRINT("xstore_mount_partition",("XSTORE_PARTITION_FEATURE_EXT3 or XSTORE_PARTITION_FEATURE_EXT4 flag is not set in partitionInfo->features"  \
        				"call xstore_get_num_partitions and xstore_get_partition_info after xstore_format_parttion."));
        			DBUG_PRINT("xstore_mount_partition", ("invalid paramater. flags = 0x%x features = 0x%x",pXStoreFSEXTMount->flags,partitionInfo->features));
        			set_errno(EINVAL);
        			DEBUG_ASSERT();
        			return -1;
    		}

        	if(((partitionInfo->features & XSTORE_PARTITION_FEATURE_EXT4) == XSTORE_PARTITION_FEATURE_EXT4) || \
    	        ((partitionInfo->features & XSTORE_PARTITION_FEATURE_EXT3) == XSTORE_PARTITION_FEATURE_EXT3))
    		{

		        if((pXStoreFSEXTMount->flags & XSTORE_MOUNT_EXT_BARRIER) == XSTORE_MOUNT_EXT_BARRIER)
        		{
        			snprintf(pdata,MOUNT_OPTION_FLAG_BUFFER_SIZE,"barrier=1");
        		}
        		else
        		{
        			snprintf(pdata,MOUNT_OPTION_FLAG_BUFFER_SIZE,"barrier=0");
        		}

    	        if((partitionInfo->features & XSTORE_PARTITION_FEATURE_EXT4) == XSTORE_PARTITION_FEATURE_EXT4)
        		{
                    len=strlen(pdata);
        			snprintf((pdata+len),(MOUNT_OPTION_FLAG_BUFFER_SIZE-len),",commit=%d,inode_readahead_blks=%d",
        			            pXStoreFSEXTMountEx->commitInterval,inodeReadahead);
           		}
        		
    		    if((pXStoreFSEXTMount->flags & XSTORE_MOUNT_EXT_JOURNALED) == XSTORE_MOUNT_EXT_JOURNALED)
        		{
                    len=strlen(pdata);
                    snprintf((pdata+len),(MOUNT_OPTION_FLAG_BUFFER_SIZE-len),",data=journal");
        			DBUG_PRINT("xstore_mount_partition",("Mount option journalled data mode is set"));
        		}
        		else if((pXStoreFSEXTMount->flags & XSTORE_MOUNT_EXT_ORDERED) == XSTORE_MOUNT_EXT_ORDERED)
        		{
                    len=strlen(pdata);
                    snprintf((pdata+len),(MOUNT_OPTION_FLAG_BUFFER_SIZE-len),",data=ordered");
        			DBUG_PRINT("xstore_mount_partition",("Mount option ordered data mode is set"));
        		}
        		else 
        		{
        		    if((pXStoreFSEXTMount->flags & XSTORE_MOUNT_EXT_WRITEBACK) == XSTORE_MOUNT_EXT_WRITEBACK)
            		{
                        len=strlen(pdata);
                        snprintf((pdata+len),(MOUNT_OPTION_FLAG_BUFFER_SIZE-len),",data=writeback");
            			DBUG_PRINT("xstore_mount_partition",("Mount option writeback data mode is set"));
            		}
                }

    	        if((partitionInfo->features & XSTORE_PARTITION_FEATURE_EXT4) == XSTORE_PARTITION_FEATURE_EXT4)
        		{
                    if((pXStoreFSEXTMountEx->flags & XSTORE_MOUNT_EXT_EXT4_ASYNC_COMMIT) == XSTORE_MOUNT_EXT_EXT4_ASYNC_COMMIT)
        			{
            		    len=strlen(pdata);
                    	snprintf((pdata+len),(MOUNT_OPTION_FLAG_BUFFER_SIZE-len),",journal_async_commit");
        				DBUG_PRINT("xstore_mount_partition", ("Ext4 Journal async commit option is set"));
        			}

        			if((pXStoreFSEXTMountEx->flags & XSTORE_MOUNT_EXT_EXT4_NOXATTR) == XSTORE_MOUNT_EXT_EXT4_NOXATTR)
        			{
            		    len=strlen(pdata);
            		    snprintf((pdata+len),(MOUNT_OPTION_FLAG_BUFFER_SIZE-len),",nouser_xattr");
        				DBUG_PRINT("xstore_mount_partition", ("Ext4 No Extended User Attributes option is set"));
        			}

        			if((pXStoreFSEXTMountEx->flags & XSTORE_MOUNT_EXT_EXT4_NO_DEFALLOC) == XSTORE_MOUNT_EXT_EXT4_NO_DEFALLOC)
        			{
            		    len=strlen(pdata);
            		    snprintf((pdata+len),(MOUNT_OPTION_FLAG_BUFFER_SIZE-len),",nodelalloc");
            			DBUG_PRINT("xstore_mount_partition", ("Ext4 no delyed allocation option is set"));
        			}
        		}
            }
        }
	}
	*pfstype = fstype;

    DBUG_PRINT("xstore_mount_partition", ("mounting %s with %s Option: %s",partitionInfo->device.name,*pfstype,pdata));

	return 0;				
}

/*
 * @breif           This function parses XTVFS moutData flags
 *
 * @return          @li  0 if no error
 *                  @li -1 if an error occurs
 */
static int storage_parse_xtvfs_mount_data
                                (const XStorePartitionInfo * const partitionInfo,
                                 const void * const mountData, char *pdata)
{
/* Todo: TEMPORARY MANUALLY ADDED DEFINITIONS FOR WP 3102 */
#if !defined(XSTORE_FS_XTVFS_FAST_BOOT_ENABLE)
#define XSTORE_FS_XTVFS_FAST_BOOT_ENABLE  (1)
#endif /* XSTORE_FS_XTVFS_FAST_BOOT_ENABLE */
    uint32_t    mountDataFlags;

	if(mountData == NULL)
	{
		DBUG_PRINT("xstore_mount_partition", ("mounting XTVFS as mountData NIL"));						
	}
	else
	{
		mountDataFlags = *(uint32_t *)mountData;
		DBUG_PRINT("xstore_mount_partition", ("XTVFS Mountdata flags[0x%X]",mountDataFlags));
		if(mountDataFlags  == 0)
		{
			DBUG_PRINT("xstore_mount_partition", ("mounting XTVFS fs as flag 0"));
		}
		else if(mountDataFlags & XSTORE_FS_XTVFS_FAST_BOOT_ENABLE)
		{
    		snprintf(pdata,MOUNT_OPTION_FLAG_BUFFER_SIZE,"fast");
    		DBUG_PRINT("xstore_mount_partition", ("mounting XTVFS with %s boot mode",pdata));
		}
		else
		{
			DBUG_PRINT("xstore_mount_partition", ("invalid paramater. XTVFS Mountdata[0x%X]",mountDataFlags));
			set_errno(EINVAL);
			DBUG_RETURN(-1);						
		}
	}
	
	DBUG_RETURN(0);				
}

/*@}*/
/*****************************************************************************/
/*** S T A T I C *************************************************************/
/*****************************************************************************/



#ifdef _STORAGE_NVRAMFS_V2 
/**
 **********************************************************************
 * @brief return nvram device size by opening device and lseeking to end
 *
 * @param[in] device - nvram device name
 *   
 * @return SUCCESS/FAILURE, or nvram size
 **********************************************************************
 */
static int storage_get_nvram_device_size(const char *device) /*get device size by opening device and lseeking to end*/
{
	int   l_fd,l_status;
	unsigned int l_NvramSize;
	off_t    l_pos;

	DBUG_PRINT("storage_get_nvram_device_size",(" open NVRAM device = %s for finding size of NVRAM \n", device));

	l_fd = open(device,O_RDWR);
	if(l_fd < 0)
	{
		DBUG_PRINT("storage_get_nvram_device_size", \
			("ERROR: opening NVRAM device %s failed  ERRMSG : '%s', errno=%d \n", device,strerror(errno), errno ));
		return FAILURE;
	}

	DBUG_PRINT("storage_get_nvram_device_size",("NVRAM device %s opened successfully \n",device));
	DBUG_PRINT("storage_get_nvram_device_size",("lseek to end to find nvram size\n"));      

	/*lseek to end of device*/
	l_pos = lseek(l_fd,(loff_t)0,SEEK_END);
	if(-1 == l_pos)
	{
		close(l_fd);
		DBUG_PRINT("storage_get_nvram_device_size", \
			(" ERROR: lseek failed to find the size of nvram0 ERRMSG : '%s', errno=%d \n", strerror(errno), errno ));
		return FAILURE;   
	}

	/*size of the device is lseeked position*/
	l_NvramSize = (unsigned int)l_pos;
	DBUG_PRINT("storage_get_nvram_device_size",("lseek sucess: Nvram size = %d\n", l_NvramSize)); 

	/* close the device */
	l_status = close(l_fd);
	if(l_status < 0)
	{
		DBUG_PRINT("storage_get_nvram_device_size",(" nvram device close failed ERRMSG: %s\n",strerror(errno)));
		return FAILURE;   
	}

	DBUG_PRINT("storage_get_nvram_device_size",("nvram device is closed successfully\n"));
	return l_NvramSize;
}
#endif

/**
 **********************************************************************
 * This API will format NVRAM device by taking data from cache.
 * Write the data from cache to the device. Cache contain superblock data
 * and 0xff as remaining data.
 *
 * @brief This API will format NVRAM device by taking data from cache.
 *
 * @param[in] device - nvram device name
 * @param[in] buf - cache containing data to be written to device
 * @param[in] l_NvramSize - size of nvram device
 *
 * @return  SUCCESS/FAILURE
 **********************************************************************
 */
static int storage_write_device(const char *device, off_t start_offset, unsigned char *buf,unsigned int buf_size)
{
	int   l_fd,l_status=0;
	unsigned int bytesWritten,totalbytesWritten=0;
	off_t    l_pos=0;
	unsigned char * l_cache=buf;

	DBUG_PRINT("storage_write_device",(" Open device = %s \n", device));
	l_fd = open(device,O_RDWR);
	if(l_fd < 0)
	{
		DBUG_PRINT("storage_write_device", \
			("ERROR: Opening device %s failed  ERRMSG : '%s', errno=%d \n", device,strerror(errno), errno ));
		return FAILURE;
	}

	DBUG_PRINT("storage_write_device",("Device %s opened successfully \n",device));

	/*lseek to the provided start offset  to write the data*/
	DBUG_PRINT("storage_write_device",("lseek to start offset : %u to write to the device\n",start_offset));    
	l_pos = lseek(l_fd,(loff_t)start_offset,SEEK_SET);
	if(start_offset != l_pos)
	{
		close(l_fd);
		DBUG_PRINT("storage_write_device", \
			("ERROR: lseek to offset : %u of device %s failed  ERRMSG : '%s', errno=%d \n", \
			start_offset,device,strerror(errno), errno ));
		return FAILURE;
	}
	DBUG_PRINT("storage_write_device",("lseek sucess \n"));
	
	/* write in loop until all data is written to nvram device*/   
	DBUG_PRINT("storage_write_device",("write in loop until all data is written to the device\n"));
	do
	{
		bytesWritten = write(l_fd, l_cache, buf_size - totalbytesWritten);
		if( bytesWritten == -1) 
		{
			DBUG_PRINT("storage_write_device", \
				("ERROR: nvram SB device %s write failed ERRMSG : '%s', errno=%d \n", device,strerror(errno), errno ));
			close(l_fd);
			return FAILURE;
		}
		totalbytesWritten += bytesWritten;
		l_cache = &(buf[totalbytesWritten]);
	}while (totalbytesWritten < buf_size);

	DBUG_PRINT("storage_write_device",("write in loop  to the device is DONE\n"));
	l_status = close(l_fd);
	if(l_status < 0)
	{
		DBUG_PRINT("storage_write_device", \
			("ERROR: closing the device %s failed  ERRMSG : '%s', errno=%d \n", device,strerror(errno), errno ));
		return FAILURE;   
	}

	DBUG_PRINT("storage_write_device",("Succesfully written data to the device \n"));
	return SUCCESS;
}

/*
 * @Brief This function writes nvramfs superblock to the nvram device.
 * For nvramfs version2, it writes both primary and secondary superblocks.
 */
static int storage_format_nvram_device(const XStorePartitionInfo   * const partition)
{
#ifdef _STORAGE_NVRAMFS_V2 
	/*Implementation according to CR1070. This is implemented for all Darwin
	platforms.This implementation includes writing two superblocks to nvram
	device. Remaining bytes of the devices is filled with 0xff.
	The data is first written to cache and then to device.*/
	{
		unsigned int   l_NvramSize, uiRequiredPagesForSB, num_pages = -1;
		unsigned char *l_cache = NULL, *sb_cache = NULL;
		unsigned int sb_offset2 = 0; /* fixed in nvramfs */

		l_NvramSize = storage_get_nvram_device_size(partition->device.name);
		if (l_NvramSize == FAILURE)
		{
			DBUG_PRINT("storage_format_nvram_device", ("storage_get_nvram_device_size is failed"));
			DBUG_RETURN(-1);                 
		}

		/* Write NVRAM/Superblock information to cache before writing to device. 
		Later this cache data is written to Nvram */
		l_cache = (void *)sh_malloc(l_NvramSize);
		if ( l_cache == NULL )
		{
			DBUG_PRINT("storage_format_nvram_device", \
				("ERROR: malloc failed for NCRAM cache of size = %lu: no memory",l_NvramSize));
			set_errno(ENOMEM);
			DBUG_RETURN(-1);
		}

		/* reset cache with 1s */
		memset( l_cache,0xff, l_NvramSize);

		if((nvramfs_sb != NULL) &&  
		(nvramfs_sbsize > 0U) && (nvramfs_sbsize < l_NvramSize) &&
		(nvramfs_sboffset >= 0) && (nvramfs_sboffset < (l_NvramSize -nvramfs_sbsize)))
		{
			/*copy SB data into cache */
			sb_cache = &(l_cache[nvramfs_sboffset]);
			memcpy(sb_cache,nvramfs_sb,nvramfs_sbsize);

			/*Calculate secondary superblock offset */
			num_pages = ( l_NvramSize - nvramfs_pagestart)/nvramfs_pagesize;				  
			uiRequiredPagesForSB = (nvramfs_sbsize/nvramfs_pagesize)+1;
			sb_offset2 = (( num_pages - uiRequiredPagesForSB) * nvramfs_pagesize) + nvramfs_pagestart;

			/*copy secondary SB data into cache */
			if( sb_offset2 < (l_NvramSize - nvramfs_sbsize))
			{
				sb_cache = &(l_cache[sb_offset2]);
				memcpy(sb_cache,nvramfs_sb,nvramfs_sbsize);
			}

			/*copy cache data to device */
			if(FAILURE == storage_write_device(partition->device.name, 0, l_cache,  l_NvramSize))
			{
				DBUG_PRINT("storage_format_nvram_device", ("ERROR: formatting NVRAM Device failed \n"));
				sh_free(l_cache);
				DBUG_RETURN(-1);                 
			}
		}
		sh_free(l_cache);
	}
#else

	/*write nvram superblock data from array to nvram device at specified offset.*/
	if ((nvramfs_sb != NULL) &&
	(nvramfs_sbsize > 0U) && (nvramfs_sbsize < 1024U) &&
	(nvramfs_sboffset >= 0) && (nvramfs_sboffset < 32708))
	{
		if(FAILURE == storage_write_device(partition->device.name, nvramfs_sboffset, nvramfs_sb,  nvramfs_sbsize))
		{
			DBUG_PRINT("storage_format_nvram_device", ("ERROR: formatting NVRAM Device failed \n"));
			DBUG_RETURN(-1);                 
		}				
	}
#endif
	DBUG_RETURN(0);
}

#if defined (_STORAGE_LINUX_FLASH)
/**
*   @brief This function truncates the ubi volume
*/
static int storage_truncate_ubivolume(const char *ubivolname)
{
	int fd, ret = -1;
	int64_t bytes = 0;

	DBUG_ENTER("storage_truncate_ubivolume");

	fd = open(ubivolname,O_RDWR);
	DBUG_PRINT("storage_truncate_ubivolume",("open of [%s] returned fd [%d]",ubivolname,fd));
	if(fd != -1)
	{
		DBUG_PRINT("storage_truncate_ubivolume",("truncating the ubi volume"));

		ret = ioctl(fd, UBI_IOCVOLUP, &bytes);
		DBUG_PRINT("storage_truncate_ubivolume", ("UBI_IOCVOLUP for [%s] returned [%d] : errno = [%d]",ubivolname,ret,errno));
		close(fd);
	}

	DBUG_RETURN(ret);
}

/*
 * @brief This function checks whethers UBI volume is corrupted or not 
 */
static int storage_validate_ubifs_partition_status(const char *deviceName, int *isUSBFSCorrupted)
{
	int ret, fd, UBIDevice, UBIVolume;
	char *sysfsEntry;	 
	char buffer[MAX_BUFFER_SIZE]="";	 

	*isUSBFSCorrupted=0;	 
	ret=sscanf(deviceName,"/dev/ubi%d_%d",&UBIDevice,&UBIVolume);
	if (ret!=2)     
	{ 
		DBUG_PRINT("storage_validate_ubifs_partition_status",("DeviceName [%s] is Invalid \n",deviceName));
		return -1;   
	}				 

	sysfsEntry=STORAGE_MALLOC(MAX_SYSFS_ENTRY_SIZE);
	if (sysfsEntry == NULL)
	{
		DBUG_PRINT("storage_validate_ubifs_partition_status",("Failed to allocate memory of size %d bytes. errno = %d \n",MAX_SYSFS_ENTRY_SIZE,errno));
		return -1;   
	}

	sprintf(sysfsEntry,"/sys/devices/virtual/ubi/ubi%d/ubi%d_%d/corrupted",UBIDevice,UBIDevice,UBIVolume);
	fd=open(sysfsEntry,O_RDONLY);    
	if (fd == -1)    
	{        
		DBUG_PRINT("storage_validate_ubifs_partition_status",("Opening the sysfs entry [%s] failed with errno = %d \n",sysfsEntry,errno));        
		STORAGE_FREE(sysfsEntry);
		return -1;  
	}    

	ret = read(fd,buffer,MAX_BUFFER_SIZE);    
	if (ret > 0)    
	{        
		if (buffer[0] == '0')        
		{            
			DBUG_PRINT("storage_validate_ubifs_partition_status",("UBIFS volume is not corrupted. \n"));
				*isUSBFSCorrupted=0;        
		}
		else if (buffer[0] == '1')
		{  
			DBUG_PRINT("storage_validate_ubifs_partition_status",("UBIFS volume is corrupted. \n"));
				*isUSBFSCorrupted=1;
		}
		else 
		{ 
			*isUSBFSCorrupted=0;	 
			DBUG_PRINT("storage_validate_ubifs_partition_status",("The sysfs value for [%s] does not match with standard values. Value = %s \n",sysfsEntry,buffer));
		} 
		}
#ifdef _STORAGE_HELPER_DEBUG	  
	else
	{ 
		DBUG_PRINT("storage_validate_ubifs_partition_status",("Reading the sysfs entry [%s] failed with errno = %d \n",sysfsEntry,errno));
	} 
#endif	
	close(fd);    
	STORAGE_FREE(sysfsEntry);	
	return 0;
}
#endif

/*
 * @Brief This function retruns the file system format utility name for the coressponding file system type 
 */
static char* storage_get_format_utility_name(const XStorePartitionInfo   * const partition)
{
	char *format_utility;
	
	switch(partition->type)
	{
		case XSTORE_FS_XTV:
		{
			format_utility = "xtvfs_format";
			break;
		}
		case XSTORE_FS_EXT_GENERIC:
		{
			format_utility =  "mke2fs";
			break;
		}
		case XSTORE_FS_MHSBFS:
		{
			format_utility =  "MkMhwSbfs";
			break;
		}
		case XSTORE_FS_JFFS2:
		case XSTORE_FS_YAFFS:
		{
			format_utility =  "flash_eraseall";
			break;		
		}
		default:
		{
			format_utility =  NULL;
			break;
		}
	}
	return format_utility;
}

/**
 ******************************************************************
 * @brief Decode and Print the exit status of child process.
 *
 * @param[in] status - exist status of child process.
 *
 * @return 0 if child status indicates command execution in child was success
 * otherwise -1
 *******************************************************************
 */
static int storage_process_child_exit_status(int32_t status,const char * execName)
{
	DBUG_ENTER("storage_process_child_exit_status");

	/*WIFEXITED - If the child process for which status was returned by the wait or waitpid function exited normally,
	the WIFEXITED macro evaluates to TRUE and the WEXITSTATUS macro is used to query the exit code of the child process.
	Otherwise, the WIFEXITED macro evaluates to FALSE*/

	if (WIFEXITED(status))                 /*child process exited normally*/
	{
		DBUG_PRINT("storage_process_child_exit_status", ("child exited normally, status = %d", WEXITSTATUS(status)));

		/*WEXITSTATUS - This macro queries the child termination status provided by the wait and waitpid functions.
		If the WIFEXITED macro indicates that the child process exited normally, 
		the WEXITSTATUS macro returns the exit code specified by the child process. */		

		if (WEXITSTATUS(status) != 0)       
		{
			if(0 == strncmp(execName,STORAGE_FSCHECK_UTIL_EXT,strlen(STORAGE_FSCHECK_UTIL_EXT))) /*man e2fsck, to know the exit codes of e2fsck utility*/
			{
				if((WEXITSTATUS(status) >= 1) && (WEXITSTATUS(status) <= 3))
				{
					DBUG_PRINT("storage_process_child_exit_status", \
						("e2fsck is success, e2fsck exit code = %d", WEXITSTATUS(status)));
					DBUG_RETURN(0);
				}
			}

			DBUG_PRINT("storage_process_child_exit_status", \
				("Child process execution status or utility exit code = %d", WEXITSTATUS(status)));
			DBUG_RETURN(-1); 
		}
		DBUG_RETURN(0); /*utility execution in the child process is success(i.e status == 0).*/  
	}
#ifdef _STORAGE_HELPER_DEBUG   
	else if (WIFSIGNALED(status))          /*child process killed*/
	{
		DBUG_PRINT("storage_process_child_exit_status", ("child killed (signal %d)", WTERMSIG(status)));
	}
	else if (WIFSTOPPED(status))           /*child process stopped*/
	{
		DBUG_PRINT("storage_process_child_exit_status", ("child stopped (signal %d)", WSTOPSIG(status)));
	}
	else
	{
		DBUG_PRINT("storage_process_child_exit_status", ("Unexpected status (0x%x)", status));
	}
#endif   
	DBUG_RETURN(-1);
}

#ifdef _STORAGE_CLONE_EXEC
/**
 ******************************************************************
 * @brief Execute the utility in child process clone function.
 * This is the clone function which runs in child process.
 * This function retreives the path of the executable file
 * and executes it with execve system call.
 *
 *
 * @input[in] args - array containg execuable name and 
 *                  parameters to the executable
 *
 * @return 0/-1 on success/fail
 *******************************************************************
 */
static int storage_clone_exec(void *args)
{
	int ret;
	char **cmd = (char **)args;
	char *path = NULL;

	DBUG_ENTER("storage_clone_exec");
	path = cmd[0];   

	/*Run the executable through execve as seperate process. */
	DBUG_PRINT("storage_clone_exec", ("Running the Executable(%s) through execve", path));
	ret = execve(path,&(cmd[1]),NULL);
	if(ret == -1)
	{
		DBUG_PRINT("storage_clone_exec", ("execve failed. errno = %d", errno));
	}
	else
	{
		DBUG_PRINT("storage_clone_exec", ("execve success."));
	}

	/*Return from child process.*/
	_exit(ret);
}
#endif

/**
 ******************************************************************
 *
 * @brief Format the partition with xtvfs format utility.
 * This function is called when fomratting with "p4k" i.e
 * 4k sector size aligned formatting is required.
 *
 * @param[in] execName - xtvfs format utility name
 * @param[in] cmd - arguments to be passed to the format utility
 *
 * @return 0 on successfully formatting the device, otherwise -1 
 *
 *******************************************************************
 */
int storage_find_and_execute_utility(char * cmd[CMD_ARGS_NB])
{
	int32_t  status;
	pid_t pid,Retpid;
	char *path = NULL;
#ifdef _STORAGE_CLONE_EXEC
	char *child_stack= NULL;
#else
	int fd;
#endif
	int ret = -1;

	do
	{
		/*Get the path of the executable.*/
		DBUG_PRINT("storage_find_and_execute_utility", ("Get the path for the executable(%s)", cmd[1]));
		path = (char *)storage_tool_research(cmd[1], NULL /*fileExt*/, strlen(cmd[1]));
		if (path == NULL)
		{
			DBUG_PRINT("storage_find_and_execute_utility", ("path for %s not found", cmd[1]));
			break;      
		}
		DBUG_PRINT("storage_find_and_execute_utility", ("Successfully found path (%s) for executable (%s)",path, cmd[1]));
		cmd[0] = path;

#ifdef _STORAGE_CLONE_EXEC
#ifdef ENABLE_LP64_SUPPORT
        /*Stack address for clone system call should be aligned at 16 bytes for Arm 64 bit architecture on 4.1.20 kernel */
        /* unaligned address wll return -EINVAL error */
        ret  = posix_memalign(&child_stack,16,CHILD_STACK_SIZE);
        if(!child_stack || ret != 0)
        {
            DBUG_PRINT("storage_find_and_execute_utility", (" posix_memalign() failed for size: %d ",CHILD_STACK_SIZE));
            break;
        }
        memset(child_stack, 0 ,CHILD_STACK_SIZE);
        /* address of stack is passed as (address aligned at 16 bytes + 8k) */
        pid = clone(&storage_clone_exec,(char *)child_stack+CHILD_STACK_SIZE,CLONE_VM|SIGCHLD,&cmd[0]);
#else
        child_stack = sh_malloc(CHILD_STACK_SIZE);
        if(!child_stack)
        {
            DBUG_PRINT("storage_find_and_execute_utility", (" sh_malloc() failed for size: %d, errno = %d",CHILD_STACK_SIZE, errno));
            break;
        }
        memset(child_stack, 0 ,CHILD_STACK_SIZE);

        pid = clone(storage_clone_exec,(((char *)child_stack)+CHILD_STACK_SIZE-4), CLONE_VM | SIGCHLD,&cmd[0]);
#endif
		DBUG_PRINT("storage_find_and_execute_utility", (" child process created with clone()...pid = %d", pid));
#else
		pid = fork();
#endif
		switch(pid)
		{
			case -1: /* fork/clone() failed */			
			{
				DBUG_PRINT("storage_find_and_execute_utility", (" creating child process failed, errno = %d", errno));
				break;
			}
#ifndef _STORAGE_CLONE_EXEC 		 
			case 0:	   	/*Child for fork()*/
			{
				for (fd = 3; fd < getdtablesize(); fd++) 
				{
					close(fd);
				}
				DBUG_PRINT("storage_find_and_execute_utility", ("child process executes %s", cmd[1]));
				ret = execv(path, &(cmd[1]));
				if(ret == -1)
				{
					DBUG_PRINT("storage_find_and_execute_utility", ("execv failed, errno = %d", errno));
				}
				exit(ret);		
				break;
			}
#endif	  
			default: /* Parent */
			{
#ifdef ENABLE_LP64_SUPPORT
				/*
				 *Proper API for wait is "waitpid()" instead of "wait", in waitpid() parent process waits 
				 *for THE child (PID) created using fork or clone whereas in wait() parent process waits
				 *for any child process. wait() is equivalent to waitpid(-1,status,0)
				 */
				Retpid = waitpid(pid,&status,0);
#else
				/* Parent waits till child exits or terminated. Status of child execution is obtained and processed.*/
				Retpid = wait(&status);
#endif /*ENABLE_LP64_SUPPORT*/				
				ret = storage_process_child_exit_status(status,cmd[1]);
				if(ret == 0)
				{
					DBUG_PRINT("xstore_format_partition", (" format is success."));
				}
				else
				{
					DBUG_PRINT("xstore_format_partition", ("format failed."));
				}
				break;
			}
		} 
	}	while(0);

	if(path)
	{
		sh_free(path);
	}
#ifdef _STORAGE_CLONE_EXEC	
	if(child_stack)
	{
		sh_free(child_stack);
	}
#endif	

	DBUG_RETURN(ret);	

}


#if defined (_STORAGE_LINUX_FLASH)
/**
 ******************************************************************
 * @brief Get MTD char device name from MTD block device name. 
 * For example, /dev/mtd8 will be retreived  from /dev/mtblock8
 * @input[in] name - (MTD Block Device name)
 * @input[out] pMtd_name - (MTD char Device name)
 * @return 0/-1 on success/fail
 *******************************************************************
 */
static int storage_get_mtd_name(const char *name,char *pMtd_name)
{
	int mtd_num = -1;

	DBUG_ENTER("get_mtd_name"); 
	DBUG_PRINT("get_mtd_name", ("Input MTD Block Device name for formatting is %s.",name));

	memset(pMtd_name,0,MTD_DEVICE_NAME_SIZE);
	if(0 == strncmp(name, DEV_MTD, strlen(DEV_MTD)))
	{
		/*Get MTD number from MTD block device name
			For example, 8 from /dev/mtdblock8*/
		mtd_num = atoi(name + strlen(DEV_MTD_BLOCK));
		if ((mtd_num >=0) && (mtd_num <= 99))
		{
			DBUG_PRINT("get_mtd_name", ("MTD number = %d.",mtd_num));   
			/*Append MTD number to MTD char device name
			For example,add 8 to /dev/mtd to get /dev/mtd8*/
			sprintf(pMtd_name, "%s%d", DEV_MTD,mtd_num);
			DBUG_PRINT("get_mtd_name", ("MTD name derived for formatting is %s.",pMtd_name));
			DBUG_RETURN(0);
		}
	}

	DBUG_PRINT("get_mtd_name", ("First %d characters of MTD device name should be %s",strlen(DEV_MTD),DEV_MTD));
	DBUG_PRINT("get_mtd_name", ("Invalid Input MTD Block device name = %s",name));
	DBUG_RETURN(-1);
}
#endif

/*
* @breif - This function parses the user input flags and create format options for ext2/3/4 file system
For EXT2/3/4 filsysytems format use case is like this.
For EXT2/3/4, client passes flags as arguments to decide to format with EXT2, EXT3, EXT4 or upgrade from EXT2 to EXT3 or EXT2/3 to EXT4.  
1)If client specifies to upgrade EXT2 to EXT3 filesystem or EXT2/3 to EXT4 filesystem
  through flags(fmtFlags & fsFlags),call tune2fs(add journalling support to ext2)  instead of formatting the disk.
2)If client specifies to format with  EXT2 fs along with FMT_DESTRUCTIVE flag,   call mke2fs (i.e format with EXT2).
3)If client specifies to format with  EXT3 fs along with FMT_DESTRUCTIVE flag,  call mkfs.ext3 (i.e format with EXT3).
4)If client specifies to format with  EXT4 fs along with FMT_DESTRUCTIVE flag,  call mkfs.ext4 (i.e format with EXT4).
*/
static int storage_parse_extfs_format_data(const XStorePartitionInfo   * const partition,const void * const fsData,char **cmd)
{
	XStoreFSEXTFormat * pXStoreFSEXTFormat = (XStoreFSEXTFormat *)fsData;

	if (fsData != NULL)
	{
		DBUG_PRINT("storage_parse_extfs_format_data", (" blockSize = %d fmtFlags = (0x%x) fsFlags = (0x%x)", \
			pXStoreFSEXTFormat->blockSize,pXStoreFSEXTFormat->fmtFlags,pXStoreFSEXTFormat->fsFlags));			   
		if((pXStoreFSEXTFormat->fmtFlags == XSTORE_FORMAT_EXT_FMT_UPGRADE)
			&&(pXStoreFSEXTFormat->fsFlags	== XSTORE_FORMAT_EXT_FS_EXT4))
		{
            DBUG_PRINT("storage_parse_extfs_format_data", \
                   ("partition[%s] Type[0x%02X] Features[0x%X]",
                   partition->device.name,partition->type,partition->features)); 
					
			if(((partition->features) & XSTORE_PARTITION_FEATURE_EXT3) == XSTORE_PARTITION_FEATURE_EXT3)
			{
				/* Request to upgrade an EXT3 partition as EXT4 without losing the existing contents */
				cmd[1]	= STORAGE_FORMAT_UTIL_EXT_UPGRADE;
				cmd[3] = "-O extents,uninit_bg,dir_index";
				DBUG_PRINT("storage_parse_extfs_format_data", ("upgrade an EXT3 partition as EXT4 without losing \n" \
					"the existing contents using tune2fs utility."));
			}
			else
			{
				/* Request to upgrade an EXT2 partition as EXT4 without losing the existing contents */
				cmd[1]	= STORAGE_FORMAT_UTIL_EXT_UPGRADE;
				cmd[3] = "-O has_journal,extents,uninit_bg,dir_index";
				DBUG_PRINT("storage_parse_extfs_format_data", ("upgrade an EXT2 partition as EXT4 without losing \n" \
					"the existing contents using tune2fs utility."));
			}
			
		}
		else if((pXStoreFSEXTFormat->fmtFlags == XSTORE_FORMAT_EXT_FMT_UPGRADE)
			&&(pXStoreFSEXTFormat->fsFlags	== XSTORE_FORMAT_EXT_FS_EXT3))
		{
			/* Request to upgrade an EXT2 partition as EXT3 without losing the existing contents */
			cmd[1]	= STORAGE_FORMAT_UTIL_EXT_UPGRADE;
			cmd[3] = "-j";
			DBUG_PRINT("storage_parse_extfs_format_data", ("upgrade an EXT2 partition as EXT3 without losing \n" \
				"the existing contents using tune2fs utility."));
		}
		else if(pXStoreFSEXTFormat->fmtFlags  == XSTORE_FORMAT_EXT_FMT_DESTRUCTIVE) 		
		{
			if(pXStoreFSEXTFormat->fsFlags	== XSTORE_FORMAT_EXT_FS_EXT2)
			{
				/* Request to format a disk with EXT2 filesystem */
				cmd[1]	= STORAGE_FORMAT_UTIL_EXT2;
				DBUG_PRINT("storage_parse_extfs_format_data", ("EXT2 formatting with mke2fs utility."));
			}
			else if(pXStoreFSEXTFormat->fsFlags  == XSTORE_FORMAT_EXT_FS_EXT3)
			{
				/* Request to format a disk with EXT3 filesystem */
				cmd[1]	= STORAGE_FORMAT_UTIL_EXT3;
				DBUG_PRINT("storage_parse_extfs_format_data", ("EXT3 formatting with mkfs.ext3 utility."));
			}
			else if(pXStoreFSEXTFormat->fsFlags  == XSTORE_FORMAT_EXT_FS_EXT4)
			{
				/* Request to format a disk with EXT4 filesystem */
				cmd[1]	= STORAGE_FORMAT_UTIL_EXT4;
				DBUG_PRINT("storage_parse_extfs_format_data", ("EXT4 formatting with mkfs.ext4 utility."));
			}
			else
			{
				DBUG_PRINT("storage_parse_extfs_format_data", ("Invalid fsFlags (0x%x)",pXStoreFSEXTFormat->fsFlags));
				set_errno(EINVAL);
				DEBUG_ASSERT();
				DBUG_RETURN(-1);
			}

			if ((pXStoreFSEXTFormat->blockSize == 1024U) || (pXStoreFSEXTFormat->blockSize == 2048U) || 
				(pXStoreFSEXTFormat->blockSize == 4096U))
			{
				cmd[3] = "-b";

				if(pXStoreFSEXTFormat->blockSize == 1024U)
				{
					cmd[4] = "1024";
				}
				else if(pXStoreFSEXTFormat->blockSize == 2048U)
				{
					cmd[4] = "2048";
				}
				else 
				{
					cmd[4] = "4096";				
				}
				
				DBUG_PRINT("storage_parse_extfs_format_data", ("blockSize = %d ",pXStoreFSEXTFormat->blockSize));
			}
			else
			{
				DBUG_PRINT("storage_parse_extfs_format_data", ("blockSize (= %d) value unknown for EXT2/3 filesystem.", \
					pXStoreFSEXTFormat->blockSize));
				set_errno(EINVAL);
				DEBUG_ASSERT();
				DBUG_RETURN(-1);
			}
		}
		else
		{
			DBUG_PRINT("storage_parse_extfs_format_data", ("Invalid combination. fmtFlags = (0x%x) fsFlags = (0x%x)", \
				pXStoreFSEXTFormat->fmtFlags,pXStoreFSEXTFormat->fsFlags));
			set_errno(EINVAL);
			DEBUG_ASSERT();
			DBUG_RETURN(-1);
		}
	}
	else
	{
		DBUG_PRINT("storage_parse_extfs_format_data", ("pXStoreFSEXTFormat is NULL "));
		DBUG_RETURN(-1);		
	}
	DBUG_RETURN(0);
}

/*
   * @breif - This function parses the user input flags and create format options for xtvfs file system
   Backward Compatibility(From FOS-ICD-022):
   Two steps are taken to ensure backward compatibility.
   1)The fsData parameter may be NULL (that is (void*)0 ). In this case, the default value of 512 byte 
   sectors is used. By this means, the Storage API library implementation emulates the behaviour of 
   previous versions.
   2)The fsData parameter may point to a uint32_t which has one of two possible values to select 512 
   byte formatting, or 4K byte formatting.The Storage API library implementation should expect either 
   of these cases and behave appropriately.

   Implemenation:
   1) If fsData == NULL, PDM is of previous version. fomat with "p" option.
   2) a) If fsData points to 4k(i.e XSTORE_FS_XTVFS_SECTOR_4K) formatting, we try formatting with p4k option. 
		 If format fails(because, previous version of xtvfs_format utlity),we asserts.
	  b) If fsData points to 512(i.e XSTORE_FS_XTVFS_SECTOR_DEFAULT) byte formatting, we format with "p" option.
 */

static int storage_parse_xtvfs_format_data(const XStorePartitionInfo   * const partition,const void * const fsData,char **cmd)
{
	uint32_t xtvfs_sector_size;

	if (fsData == NULL)
	{
		cmd[3]   = "p";		   	   
	}
	else
	{
		xtvfs_sector_size = *(uint32_t *)fsData;
		if(xtvfs_sector_size == XSTORE_FS_XTVFS_SECTOR_DEFAULT)
		{
			cmd[3] = "p"; 
			DBUG_PRINT("xstore_format_partition", (" disk is  formatted with %d  sector size(option = %s).",xtvfs_sector_size,cmd[3]));			
		}				
		else if(xtvfs_sector_size == XSTORE_FS_XTVFS_SECTOR_4K)
		{
			cmd[3] = "p4k";
			DBUG_PRINT("xstore_format_partition", (" disk is  formatted with %d  sector size(option = %s).",xtvfs_sector_size,cmd[3]));			
		}
		else
		{
			DBUG_PRINT("xstore_format_partition", (" Invalid fsData(%d) for XTV formatting.",xtvfs_sector_size));
			DBUG_RETURN(-1);
		}
	}
	DBUG_RETURN(0);	
}

/*
 * @breif - This function parses the user input flags and creates options for "e2fsck" utility
 */
static int storage_parse_extfs_check_partition_data(const XStorePartitionInfo   * const partition,const uint32_t checkFlags,char **cmd)
{
	int32_t  ret, iter = 3;
	static 	char s_altSuperBlockOffset[64] = {0};
	uint64_t altSuperBlockOffset=0U;
	uint32_t ext_blk_size = 0;

	/* It is important to check the flag from the smaller value to the biggest */                
	cmd[1]   = STORAGE_FSCHECK_UTIL_EXT;

	if ((checkFlags & XSTORE_CHECK_VERBOSE) == XSTORE_CHECK_VERBOSE)
	{
		cmd[iter] = "-v";
		iter++;
	}
	
	if ((checkFlags & XSTORE_CHECK_AUTO_REPAIR) == XSTORE_CHECK_AUTO_REPAIR)
	{
		ret = storage_recover_corrupted_extfs_metadata_blocks(partition, IGNORE_FIRST_GROUP_INODE_TABLE);
		if(ret<0)
		{
			DBUG_PRINT("storage_parse_extfs_check_partition_data", ("storage_recover_corrupted_extfs_metadata_blocks failed."));						
		}					
		cmd[iter] = "-p";
		iter++;
	}
	
	if ((checkFlags & XSTORE_CHECK_REPAIR_FORCE_REPAIR) == XSTORE_CHECK_REPAIR_FORCE_REPAIR)
	{
		ret = storage_recover_corrupted_extfs_metadata_blocks(partition, IGNORE_FIRST_GROUP_INODE_TABLE);
		if(ret<0)
		{
			DBUG_PRINT("storage_parse_extfs_check_partition_data", ("storage_recover_corrupted_extfs_metadata_blocks failed."));						
		}					
		cmd[iter] = "-y";
		iter++;
	}
	
	if ((checkFlags & XSTORE_CHECK_FORCE_CHECK) == XSTORE_CHECK_FORCE_CHECK)
	{
		cmd[iter] = "-f";
		iter++;
	}

	if ((checkFlags & XSTORE_CHECK_REPAIR_USE_ALT_SUPERBLOCK) == XSTORE_CHECK_REPAIR_USE_ALT_SUPERBLOCK)
	{
		ret = storage_recover_corrupted_extfs_metadata_blocks(partition, FIX_FIRST_GROUP_INODE_TABLE);
		if(ret == FIXED_CORRUPTED_SECTORS)
		{
			DBUG_PRINT("storage_parse_extfs_check_partition_data", ("root directory is corrupted, need to format the partition."));						
			DBUG_RETURN(-1);
		}
		cmd[iter] = "-b";
		iter++;
		altSuperBlockOffset = storage_extfs_get_alt_sb_block_num(partition->device.name,&ext_blk_size);
		if(xuint64_t_cmp(&altSuperBlockOffset,&u64zero) == 0)
		{
			DBUG_PRINT("storage_parse_extfs_check_partition_data", ("  storage_extfs_get_alt_sb_block_num failed"));
			set_errno(EIO);
			DBUG_RETURN(-1);
		}
		sprintf(s_altSuperBlockOffset, "%llu", altSuperBlockOffset);
		cmd[iter] = s_altSuperBlockOffset;
		DBUG_PRINT("storage_parse_extfs_check_partition_data", ("alter superblock offset = %llu in string %s",altSuperBlockOffset,cmd[iter] ));	
		iter++;
		cmd[iter] = "-y";
	}
	DBUG_RETURN(0);
}

#if defined(ENABLE_PROCESS_PRIVILEGE) && defined (ENABLE_INFINITE_UX_SUPPORT)
int file_select(struct direct *entry)
{
   if ((strncmp(entry->d_name, ".", strlen(entry->d_name)+1) == 0) || (strncmp(entry->d_name, "..", strlen(entry->d_name)+1) == 0))
      return 0;
   else
      return 1;
}

int setpermission_pattern(char *path, int permission, int user, int group, char* pattern)
{
    struct direct **files;
    struct stat fileStat;
    int ret;
    int count;
    int i;
    unsigned char abs_path[256];

    int pat_len=0;

    while(pattern[pat_len] != '\0')
    {
        pat_len++;
    }

   count = scandir(path, &files, file_select, alphasort);
   if (count <= 0)
   {
      return 0;
   }

   for (i = 0; i < count; i++)
   {
      snprintf((char *)abs_path, 256U,  "%s/%s", path, files[i]->d_name);
      if (stat(abs_path, &fileStat) < 0)
      {
         return 0;
      }

      int len = 0;
      while(abs_path[len] != '\0')
      {
          if(abs_path[len] == pattern[0])
          {
                len++;
                int i;
                for(i=1;i<pat_len;i++)
                {
                    if(abs_path[len] == pattern[i])
                    {
                        len++;
                    }
                    else
                        break;
                }
                if(i == pat_len)
                {
                    ret = chown(abs_path, user, group);
                    if(-1 == ret)
                    {
                        DBUG_PRINT("setpermission_pattern", ("chown failed for = %s", abs_path));
                    }

                    ret = chmod(abs_path, permission);
                    if(-1 == ret)
                    {
                        DBUG_PRINT("setpermission_pattern", ("chmod failed for = %s", abs_path));
                    }
                    break;
                }
                len--;
          }
          len++;
      }
      len = 0;
      if (S_ISDIR(fileStat.st_mode))
      {
         setpermission((char *)abs_path, permission, user, group);
      }

      free(files[i]);
   }
   free(files);
   return 0;
}

int setpermission(char *path, int permission, int user, int group)
{
    struct direct **files;
    struct stat fileStat;
    int ret;
    int count;
    int i;
    unsigned char abs_path[256];

    count = scandir(path, &files, file_select, alphasort);
    if (count <= 0)
    {
        return 0;
    }

    for (i = 0; i < count; i++)
    {
        snprintf(abs_path, 256U,  "%s/%s", path, files[i]->d_name);
        if (stat(abs_path, &fileStat) < 0)
        {
            return 0;
        }
        ret = chown(abs_path, user, group);
        if(-1 == ret)
        {
            DBUG_PRINT("setpermission", ("chown failed for = %s", abs_path));
        }

        ret = chmod(abs_path, permission);
        if(-1 == ret)
        {
            DBUG_PRINT("setpermission", ("chmod failed for = %s", abs_path));
        }

        if (S_ISDIR(fileStat.st_mode))
        {
            setpermission((char *)abs_path, permission, user, group);
        }

        free(files[i]);
    }
    free(files);
    return 0;
}
#endif
/*****************************************************************************/
/*** P U B L I C  I N T E R F A C E ******************************************/
/*****************************************************************************/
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
int32_t xstore_mount_partition(
      const XStoreMountPoint mountPoint,
      const XStorePartitionInfo * const partitionInfo,
      const uint32_t mountFlags,
      const void * const mountData)
{
    char        *fstype = NULL;
    void        *data = NULL;
    int         ret = 0;
    uint8_t     ui8Status = 0U;
    struct stat statbuf;
    char        optionFlagBuf[MOUNT_OPTION_FLAG_BUFFER_SIZE];
#if defined(ENABLE_PROCESS_PRIVILEGE) && defined (ENABLE_INFINITE_UX_SUPPORT)
    int access_perm;
#endif
    DBUG_ENTER("xstore_mount_partition");

    do
    {
        if(partitionInfo->type != XSTORE_FS_NFS)
        {
            DBUG_PRINT("xstore_mount_partition", ("device name = %s", partitionInfo->device.name));
        }
        DBUG_PRINT("xstore_mount_partition", ("mountPoint  = %s, type = %d, mountflags = %u", \
            mountPoint, partitionInfo->type, mountFlags));

        switch(partitionInfo->type)
        {
            case XSTORE_FS_NFS:
            {
#if defined (_STORAGE_LINUX_STB)
                ret = storage_mount_nfs(mountPoint, partitionInfo,mountFlags,mountData);
                DBUG_RETURN(ret);
#else
                DBUG_RETURN(0);
#endif
                break;
            }
            case XSTORE_FS_EXT_GENERIC:
            {
                /* memset the option flag buffer */
                memset(optionFlagBuf,0,sizeof(optionFlagBuf));
                ret = storage_parse_extfs_mount_flags(partitionInfo, mountData, &fstype,optionFlagBuf);
                if(ret<0)
                {
                    DBUG_RETURN(ret);
                }
                data = optionFlagBuf;

                break;
            }
            case XSTORE_FS_XTV:
            {
                fstype = "xtvfs";
                /* memset the option flag buffer */
                memset(optionFlagBuf,0,sizeof(optionFlagBuf));
                ret = storage_parse_xtvfs_mount_data(partitionInfo, mountData,optionFlagBuf);
                if(ret<0)
                {
                    DBUG_RETURN(ret);
                }
                data = optionFlagBuf;

                break;
            }
            case XSTORE_FS_MHSBFS:
            {
                fstype = "MHSBFS";
                break;
            }
            case XSTORE_FS_MHFFS:
            {
                fstype = "MHFFS";
                break;
            }
#if defined (_STORAGE_LINUX_FLASH)
            case XSTORE_FS_JFFS2:
            {
                fstype = "jffs2";
                break;
            }
            case XSTORE_FS_YAFFS:
            {
                fstype = "yaffs";
                break;
            }
            case XSTORE_FS_UBIFS:
            {
                int isUBIFSCorrupted;
                ret = storage_validate_ubifs_partition_status(partitionInfo->device.name,&isUBIFSCorrupted);
                if ((ret<0) || (isUBIFSCorrupted))
                {
                    set_errno(ENODATA);
                    ui8Status = 1U;
                    break;
                }
                fstype = "ubifs";
                break;
            }
#endif           
            case XSTORE_FS_MHNVRAMFS:
            {
                fstype = "MHNVRAMFS";
                data = &nvramfs_sboffset;
                break;
            }
            case XSTORE_FS_MHPLUGFS:
            {
                fstype = "MHPLUGFS";
                break;
            }
            default:
            {
                DBUG_PRINT("xstore_mount_partition", ("invalid paramater"
                            "Filesystem[0x%X] is not supported by storage helper",partitionInfo->type));
                set_errno(EINVAL);
                ui8Status = 1U;
                break;
            }
        }

        if(ui8Status)
        {
            break;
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
            DBUG_PRINT("xstore_mount_partition", ("stat(%s) failed, errno = %d",mountPoint, errno));
            ui8Status = 1U;
            break;
        }
        DBUG_PRINT("xstore_mount_partition", ("Before mount() uid:%d gid:%d mode:%o",statbuf.st_uid,statbuf.st_gid,statbuf.st_mode));

        /*Call the mount System call.*/
        ret = mount(partitionInfo->device.name, mountPoint, fstype, (unsigned long)mountFlags, data);
        if (ret != 0)
        {
            DBUG_PRINT("xstore_mount_partition", ("mount() failed, ret = %d, errno = %d", ret, errno));
            ui8Status = 1U;
            break;
        }
        else
        {
#ifdef __linux__

#if defined(ENABLE_PROCESS_PRIVILEGE) && defined (ENABLE_INFINITE_UX_SUPPORT)
            if(0 == strcmp((const char*) mountPoint, (const char*) DB_PATH))
            {
                char * sam_file_name = "/mnt/db/sam";
                char pat_name[4] = ".db";

                access_perm = ACCESS_PERM_777;
                ret = chown(mountPoint, NDS_U1, NDS_MW);
                if(-1 == ret)
                {
                    DBUG_PRINT("setpermission", ("chown failed for = %s", mountPoint));
                }

                ret = chmod(mountPoint, access_perm);
                if(-1 == ret)
                {
                    DBUG_PRINT("setpermission", ("chmod failed for = %s", mountPoint));
                }

                access_perm = ACCESS_PERM_777;
                ret = chown(sam_file_name, NDS_U1, NDS_MW);
                if(-1 == ret)
                {
                    DBUG_PRINT("setpermission", ("chown failed for = %s", sam_file_name));
                }

                ret = chmod(sam_file_name, access_perm);
                if(-1 == ret)
                {
                    DBUG_PRINT("setpermission", ("chmod failed for = %s", sam_file_name));
                }

                access_perm = ACCESS_PERM_777;
                ret = setpermission_pattern((char *) mountPoint, access_perm, NDS_U1, NDS_MW, pat_name); //setpermission for "/mnt/db/*.db* files"
            }
#else
            if(getuid() != 0)
            {
                if(-1 == chown(mountPoint, statbuf.st_uid, statbuf.st_gid))
                {
                    DBUG_PRINT("xstore_mount_partition", ("chown(%s) for uid:%d gid:%d failed. errno = %d\n", \
                        mountPoint,statbuf.st_uid,statbuf.st_gid,errno));
                }

                if(-1 == chmod(mountPoint, statbuf.st_mode))
                {
                    DBUG_PRINT("xstore_mount_partition",("chmod(%s) to mode:%o failed. errno =%d\n", \
                        mountPoint,statbuf.st_mode,errno));
                }
            }
#endif

#ifdef _STORAGE_HELPER_DEBUG
            memset(&statbuf,0,sizeof(struct stat));
            ret = stat(mountPoint, &statbuf);
            if (ret < 0)
            {
                DBUG_PRINT("xstore_mount_partition", ("stat(%s) failed, errno = %d",mountPoint, errno));
                ui8Status = 1U;
                break;
            }
            DBUG_PRINT("xstore_mount_partition", ("After mount() uid:%d gid:%d mode:%o",statbuf.st_uid,statbuf.st_gid,statbuf.st_mode));
#endif /* _STORAGE_HELPER_DEBUG */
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

/**
 ******************************************************************
 * @brief Unmount the specified partition from the file system 
 * @param mountPoint - mount point for unmounting
 * @param unmountFlags - flags for unmounting 
 * @return 0/-1 on success/fail
 *******************************************************************
 */
int32_t xstore_unmount_partition(
      const XStoreMountPoint mountPoint,
      const uint32_t unmountFlags)
{
	int32_t ret;

	DBUG_ENTER("xstore_unmount_partition");
	DBUG_PRINT("xstore_unmount_partition", ("  mountPoint   = %s, unmountFlags = %d", mountPoint,unmountFlags));

	if (unmountFlags == 0)
	{
		ret = umount(mountPoint);
		if (ret != 0)
		{
			DBUG_PRINT("xstore_unmount_partition", ("umount failed, ret = %d, errno = %d", ret, errno));
			DBUG_RETURN(-1);
		}
	}
	else if (unmountFlags & XSTORE_UNMOUNT_FORCE)
	{
		ret = umount2(mountPoint,((uint32_t)(MNT_FORCE)|(uint32_t)(0x02U)));
		if (ret != 0)
		{
			DBUG_PRINT("xstore_unmount_partition", ("umount2 failed, ret = %d, errno = %d", ret, errno));
			DBUG_RETURN(-1);
		}    
	}
	else
	{
		DBUG_RETURN(0);
	}

	DBUG_RETURN(0);
}


/**
 ******************************************************************
 *
 * @brief Format a partition ready to use.
 * Runs the file system specific formatting utility with 
 * corresponding arguments. This function prepares arguments for the utility.
 * Runs the utility using execve() in child process by forking parent process.
 * This function also searches for the utility path which has to be passed
 * to execve() system call.
 *
 *
 * @param[in] partition - device name, file system type
 * @param[in] fsData - file system specific data
 *
 * @return 0/-1 on success/fail
 *
 *******************************************************************
 */
int32_t xstore_format_partition(
      const XStorePartitionInfo   * const partition,
      const void * const fsData)
{
	int32_t  ret = -1;
	uint8_t	   ui8Status = 0U;	
	char * cmd[CMD_ARGS_NB] = {(char *)0};
#if defined (_STORAGE_LINUX_FLASH)   
	char mtd_name[MTD_DEVICE_NAME_SIZE]=""; 
#endif

	DBUG_ENTER("xstore_format_partition");
	DBUG_PRINT("xstore_format_partition", ("  device name = %s type = 0x%x", partition->device.name,partition->type));

	/*Each file system use their own format utility. So arguments to their
	utility also depend on the file system.*/     

	/*
	cmd[0] = path of the executable, filled inside storage_find_and_execute_utility()
	*/
	cmd[1] = storage_get_format_utility_name(partition);
	cmd[2] = partition->device.name;

	do
	{
		switch(partition->type)
		{
			case XSTORE_FS_MHFFS:
			case XSTORE_FS_MHPLUGFS:
			{
				DBUG_RETURN(0);   
				break;
			}
#if defined (_STORAGE_LINUX_FLASH)                  
			case XSTORE_FS_JFFS2:
			/*break statement is purposefully skipped here.cmd[0-1] is needed for both yaffs and jffs2.*/
			case XSTORE_FS_YAFFS:	  	
			{
				if(partition->type == XSTORE_FS_JFFS2)
				{
#ifndef _STORAGE_EXCLUDE_FLASH_ERASE_J_OPTION
					cmd[3] = "-j"; /* for jffs file system formatting */
#endif
				}
				ret = storage_get_mtd_name(partition->device.name,mtd_name);
				if(ret == -1)
				{
					DBUG_PRINT("xstore_format_partition", ("storage_get_mtd_name is failed"));
					ui8Status = 1U;
					break;
				} 
				cmd[2] = mtd_name;         
				break;
			}
			case XSTORE_FS_UBIFS:
			{
				/* call storage_truncate_ubivolume to truncate the ubi volume instead of using ubiupdatevol */	  	
				ret = storage_truncate_ubivolume(partition->device.name);
				DBUG_RETURN(ret);
				break;
			}
#endif        
			case XSTORE_FS_MHNVRAMFS:
			{
				ret = storage_format_nvram_device(partition);
				DBUG_RETURN(ret);
				break;
			}      
			case XSTORE_FS_EXT_GENERIC:
			{
				ret = storage_parse_extfs_format_data(partition, fsData, cmd);
				if(ret == -1)
				{
					DBUG_PRINT("xstore_format_partition", ("storage_parse_extfs_format_data is failed"));
					ui8Status = 1U;
					break;					
				}			
				break;   
			}
			case XSTORE_FS_XTV:
			{
				ret = storage_parse_xtvfs_format_data(partition, fsData, cmd);
				if(ret == -1)
				{
					DBUG_PRINT("xstore_format_partition", ("storage_parse_xtvfs_format_data is failed"));
					ui8Status = 1U;
					break;					
				}			
				break;				
			}
			case XSTORE_FS_MHSBFS:
			{
				cmd[3]   = N_BLOCKS_PER_CLUSTER_BIT;
				cmd[4]   = N_BLOCKS;
				break;
			}
			default:
			{
				DBUG_PRINT("xstore_format_partition", ("Partition type[0x%x] is not supported by storage helper.",partition->type));				
				ui8Status = 1U;
				break;
			}
		}
		
		if ( ui8Status )
		{
			break;
		}

		ret = storage_find_and_execute_utility(cmd);
		if(ret == 0) 
		{
			DBUG_PRINT("xstore_format_partition", (" format partition is success."));			
		}
		else
		{
			DBUG_PRINT("xstore_format_partition", ("format partition failed. "));
			ui8Status = 1U;
		}
	}while(0);
	
	if ( ui8Status)
	{
		DBUG_RETURN(-1);
	}
	else
	{
		DBUG_RETURN(0);
	}
	
}
/**
 ******************************************************************
 *
 * @brief Check the filesystem held on a partition for inconsistencies.
 * Runs the file system specific check consistency utility with 
 * corresponding arguments. This function prepares arguments for the utility.
 * Runs the utility using execve() in child process by forking parent process.
 * This function also searches for the utility path which has to be passed
 * to execve() system call.
 *
 *
 * @param[in] partition - file system type and deive name
 * @param[in] checkFlags - file system consistency check flags
 *
 *
 * @return 0/-1 on success/fail
 *
 *******************************************************************
 */
int32_t xstore_check_partition(
      const XStorePartitionInfo    * const partition,
      const uint32_t               checkFlags)
{
	int32_t  ret;
	char * cmd[CMD_ARGS_NB] = {(char *)0};

	DBUG_ENTER("xstore_check_partition");
	DBUG_PRINT("xstore_check_partition", ("  device name = %s type = %d checkFlags  = %d", \
		partition->device.name, partition->type, checkFlags));

	/*Each file system use their own check consistency utility. So arguments to their
	utility also depend on the file system.*/
	cmd[2]	= partition->device.name;

	switch(partition->type)
	{
#if defined (_STORAGE_LINUX_FLASH)                  
		case XSTORE_FS_JFFS2:
		case XSTORE_FS_YAFFS:	  	
		case XSTORE_FS_UBIFS:  	  		  	
#endif         
		case XSTORE_FS_XTV:
		case XSTORE_FS_MHFFS:
		case XSTORE_FS_MHNVRAMFS:
		case XSTORE_FS_MHPLUGFS:
		{
			DBUG_RETURN(0);
			break;
		}
		case XSTORE_FS_EXT_GENERIC:
		{
			ret = storage_parse_extfs_check_partition_data(partition, checkFlags,cmd);
			if(ret<0)
			{
				DBUG_RETURN(ret);
			}
			break;
		}
		case XSTORE_FS_MHSBFS:
		{
			cmd[1]   = STORAGE_FSCHECK_UTIL_MHSBFS;
			if ((checkFlags & XSTORE_CHECK_FORCE_CHECK) == XSTORE_CHECK_FORCE_CHECK)
			{
				cmd[2] = "-f";
			}
			break;
		}
		default:
		{
			DBUG_RETURN(-1);
			break;
		}
	}

	ret = storage_find_and_execute_utility(cmd);
	if(ret == 0) 
	{
		DBUG_PRINT("xstore_check_partition", (" check partition is success."));
		DBUG_RETURN(0);
	}
	else
	{
		DBUG_PRINT("xstore_check_partition", ("check partition failed. "));
		DBUG_RETURN(-1);
	}
}




