/*****************************************************************************
*  Copyright (c) 2000  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS . without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :    Object Filing System
*  Task/Module Name    :    OFS
*  File Name           :    Ofsusbfs.c
*  Author              :    Prabhu Murali
*  Originated          :
*  Description         :    USB mass storage file system interfaces
*                      :
*
******************************************************************************/

#if (defined(LINUX_FS_ENABLE) || defined(FAT_SUPPORT))
/*lint -e628 */ //Built in library functions producing more lint warnings
/*lint -e39 -e830 -e631 -e452 -e547 -e114 -e38 -e18 -e10 -e19 */

/*ANSI includes */
#include <string.h>
#ifdef LINUX_FS_ENABLE
#include <sys/stat.h>
#endif /* LINUX_FS_ENABLE */

/* POSIX includes */
#include <stdio.h>
#include <unistd.h>
#include <sys/types.h>
#include <dirent.h>
#include <errno.h>

/*General includes */
#include "type.h"
#include "ucos.h"

/*HDI Includes */
#include "hditype.h"

/*API includes */
#include "apitype.h"
#include "apiofs.h"
#include "api_ffs.h"
#include "apirtc.h"
#include "apixdbg.h"

/*Intermodule includes */
#include "cmi_cmm.h"
#include "file.h"
#include "rtc.h"
#ifdef HTTPC_USED
#include "ip_util.h" /* HTTPC/IP utility function prototypes and definitions */
#endif
#include "ofs.h"
#include "bfs.h"
#include "ofsevent.h"
#include "dsmevent.h"
#ifdef  FAT_SUPPORT
#include "mwpcdisk.h"
#endif
#include "coredbg.h"
#include "xtvtypes.h"
//#include "rtfsapi.h"
/*Intramodule includes */
#include "httpcevt.h"
#include "ofs_int.h"
#include "ofserr.h"
#ifdef XTVFS_ENABLE
#include "xtvfsapi.h"
#endif /* #ifdef XTVFS_ENABLE */

/*lint +e39 +e830 +e631 +e452 +e547 +e114 +e38 +e18 +e10 +e19*/

#define OFS_ISDIR(m)  ((m & S_IFMT) == S_IFDIR)  /* directory */
#define OFS_ISCHR(m)  ((m & S_IFMT) == S_IFCHR)  /* char special */
#define OFS_ISBLK(m)  ((m & S_IFMT) == S_IFBLK)  /* block special */
#define OFS_ISREG(m)  ((m & S_IFMT) == S_IFREG)  /* regular file */
#define OFS_ISWRITABLE(m)  ((m & S_IFMT) == S_IWRITE)  /* write permitted */
#define OFS_ISREADABLE(m)  ((m & S_IFMT) == S_IREAD)  /* read permitted */

#define MAX_NUM_SUBDIRS 100 /*100 is just a random number for the num of subdirs*/
#define MAX_ERTFS_FILESIZE 9

typedef struct tagUsbfsDirSearch{
    ULONG match_flags;
    UBYTE path[OFS_USBFS_MAX_ABSOLUTE_PATH_LENGTH];
    UBYTE match_pattern[OFS_USBFS_MAX_FILENAME_SIZE];
    USB_FILESYSTEM_TYPE fstype;
#ifdef  FAT_SUPPORT
    DSTAT statobj;
#endif
}USBFS_DIR_SEARCH;

typedef struct tagUsbfsCwd{
    BOOLEAN is_set_cwd;
    UBYTE cwd_drive[USBFS_SCHEME_TAG_LEN];
    USB_FILESYSTEM_TYPE fstype;
}USBFS_CWD;

typedef struct tagUsbfsInfo{
    USB_FILESYSTEM_TYPE fstype;
    LONG device_no;
    BYTE drive;
    OFS_USBFS_STATE state;
}USBFS_INFO;

typedef struct tagDirPath{
    UBYTE path[OFS_USBFS_MAX_ABSOLUTE_PATH_LENGTH];  /*absolute path of subdirectory*/
    BOOLEAN not_traversed; /*set to FALSE if the path has been traversed to while searching
                         for subdirs by TraversePath*/
}DIR_PATH;

typedef struct tagDirTree{
    USHORT count; /* total number of subdirs*/
    DIR_PATH dir[MAX_NUM_SUBDIRS]; /*array of subdir struct info*/
    MW_ULONG64 size; /*total size of dir*/
}DIR_TREE;

static  DIR_TREE f_dir_tree = {0};

static USBFS_CWD f_usbfs_cwd; /*used by OfsSetCWD and OfsGetCWD*/

static USBFS_INFO usb_lookup_table[OFS_MAX_USBFS_DRIVES_SUPPORTED];

static USBFS_DIR_SEARCH f_dir_search; /*used for searching a dir by ERTFS*/
static BOOLEAN f_GetNrItems;
static BOOLEAN f_GetFirstItem;

#if 0
extern int close(int fd);
extern int read(int fd, char *Buff, int NumBytes);
extern int chdir(const char *path);
#endif
void ConvertERTFSTimeToNDSTime(ULONG mod_date, ULONG mod_time, NDS_TIME *nds_time);
extern int rmdir(const char *path);

#ifdef FAT_SUPPORT
static STATUS ConvertAppModeToErtfsMode(UBYTE *app_mode, USHORT *flag, USHORT *mode);
#endif /* #ifdef FAT_SUPPORT */

#ifdef LINUX_FS_ENABLE
static STATUS ConvertAppModeToLinuxfsMode(UBYTE *app_mode, USHORT *flag, USHORT *mode);
#endif /* #ifdef LINUX_FS_ENABLE */


/*************************************************************************************
 *
 *  Function Name : InitialiseUsbfs
 *  Description   : This fucntion is called from Ofstask. It resets all USB device
 *                  information in the usb_lookup_table structure.
 *
 *  Parameters    : --
 *  Returns       : --
 *
 *************************************************************************************/

void InitialiseUsbfs(void)
{
    UBYTE drive_count = 0;

    while (drive_count < OFS_MAX_USBFS_DRIVES_SUPPORTED)
    {
        usb_lookup_table[drive_count].fstype = UNKNOWN_FS;
        usb_lookup_table[drive_count].device_no = 0;
        usb_lookup_table[drive_count].state = FS_NOT_IN_USE;
        usb_lookup_table[drive_count].drive = (BYTE)('e' + drive_count); /* a, b, c, d is reserved for XTVFS */
        drive_count++;
    }
}

/*************************************************************************************
 *
 *  Function Name : OfsMountDrive
 *  Description   : This fucntion will mount the connected USB device by device
 *                  number and returns the drive associated with the device
 *
 *  Parameters    : INPUT:
 *                      LONG device_no          : Device number to be mounted
 *
 *                  OUTPUT:
 *                      BYTE drives             : Drive associated with the device.
 *                                                Drive names can be A:,B:, C: etc.
 *                                                which is incrementally assigned based
 *                                                on number of devices connected
 *                      UBYTE *pnrofpartitions  : number of partitions on the USB
 *                                                device.
 *
 *  Returns       : STATUS
 *
 *************************************************************************************/
STATUS OfsMountDrive(LONG device_no, BYTE drives[OFS_MAX_USBFS_DRIVES_SUPPORTED], UBYTE *pnr_of_partitions)
{
    STATUS status = NOT_OK;
    UBYTE drive_count = 0;
#ifdef LINUX_FS_ENABLE
    LONG ret_status = NOT_OK;
#endif
    USB_FILESYSTEM_TYPE fstype = UNKNOWN_FS;

    *pnr_of_partitions = 0;

    /* TBD: Currently supporting one partition per device.
            To add support for more partitions */

    /* Try mounting the disk using ERTFS (or) linux, based on the compile switch
     */

    while (drive_count < OFS_MAX_USBFS_DRIVES_SUPPORTED)
    {
        if (usb_lookup_table[drive_count].state == FS_NOT_IN_USE)
        {
#ifdef LINUX_FS_ENABLE
            /*ret_status = mount(pdevice_file, usb_lookup_table[drive_count].drive, "vfat", MS_MGC_VAL, NULL);*/
            if (ret_status == OK) /* TBD: Chk if linux returns OK */
            {
                status = OK;
                fstype = LINUXFS;
            }
#endif /* LINUX_FS_ENABLE */

#ifdef FAT_SUPPORT
           CHECK_MEM(STATUS, NOT_OK) /*initialize ERTFS memory, required for calling check_media_entry()*/
           if(check_media_entry(device_no))
            {
                status = OK;
                fstype = ERTFS;
            }
#endif /* FAT_SUPPORT*/
            else
            {
                status = NOT_OK;
            }

            if ((status == OK) && (fstype != UNKNOWN_FS))
            {
                *pnr_of_partitions += 1;
                drives[drive_count] = usb_lookup_table[drive_count].drive;
                usb_lookup_table[drive_count].state = FS_IN_USE;
                usb_lookup_table[drive_count].device_no = device_no;
                usb_lookup_table[drive_count].fstype = fstype;
                status = OK;
                OFS_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"OfsMountDrive ","Mounting device Success!! *pnr_of_partitions = %d ,drives[%d]= %c ",*pnr_of_partitions,drive_count,drives[drive_count]));
                break;
            }
            else
            {
                /*probably wrong device number*/
                status = NOT_OK;
                OFS_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"OfsMountDrive ","Mounting Failed!!"));
                break;
            }

        }
        else
        {
            /*Go to the next drive in the lookup table till you find one that is not in use*/
            drive_count++;
        }

    }

    return status;
}

/*************************************************************************************
 *
 *  Function Name : OfsGetFstypeFromPath
 *  Description   : Given the absolute path as input, this function will return the file
 *                  system type (either LINUX_FS, ERTFS or XTVFS)
 *
 *  Parameters    : INPUT:
 *                      UBYTE *pPath            : Absolute path
 *
 *                  OUTPUT:
 *                      USB_FILESYSTEM_TYPE *pfstype
 *                                              : file system the input path belongs to
 *
 *  Returns       : STATUS
 *
 *************************************************************************************/
STATUS OfsGetFstypeFromPath(UBYTE *pPath, USB_FILESYSTEM_TYPE *pfstype)
{
    STATUS status = NOT_OK;
    UBYTE drive[USBFS_SCHEME_TAG_LEN] = {'\0','\0','\0'};
    UBYTE count = 0;

#ifdef FAT_SUPPORT
    if ((pPath != NULL) && (pfstype != NULL))
    {
        while ((pPath[count] != '\0') && (count < 3))
        {
            drive[count] = pPath[count];

            if ((drive[count] >= 'A') && (drive[count] <= 'Z'))
            {
                /* Upper to lower case conversion */
                drive[count] = 'a' + (drive[count] - 'A');

            }
            if (drive[count] == '\\')
            {
                /* convert \ to / in cached name */
                  drive[count] = '/';
            }
            count++;
        }

        if ((drive[2] == '/') && (drive[1] == ':'))
        {
            for (count = 0; count < OFS_MAX_USBFS_DRIVES_SUPPORTED; count++)
            {
                if ((usb_lookup_table[count].state  == FS_IN_USE) &&
                        (drive[0] == usb_lookup_table[count].drive))
                {
                    *pfstype = usb_lookup_table[count].fstype;
                    status = OK;
                    break;

                }
            }
        }
        else
        {
            status = ERR_OFS_NOT_A_DIR;
        }
    }
    else
    {
        status = ILLEGAL_PARAMETER;
    }
#endif
#ifdef LINUX_FS_ENABLE
    if (pfstype != NULL)
    {
        *pfstype = LINUXFS;
        status = OK;
    }
#endif
    return status;
}

#ifdef LINUX_FS_ENABLE
static STATUS ConvertAppModeToLinuxfsMode(UBYTE *app_mode, USHORT *flag, USHORT *mode)
{

/*  FLAGS Required for LinuxFS -
    ------------------------
    O_RDONLY
    O_WRONLY
    O_RDWR
    O_APPEND
    O_ASYNC
    O_CREAT
    O_DIRECT
    O_EXCL
    O_TRUNC

    MODE for LinuxFS -
    --------------
    S_IRWXU
    S_IRUSR
    S_IWUSR
    S_IXUSR
    S_IRWXG
    S_IRGRP
    S_IWGRP
    S_IXGRP
*/
    STATUS status = NOT_OK;

    if (*app_mode == 'r')   /* TBD: To support rest of the flags & modes as shown in the comment */
    {
        *flag = 0x0000; //O_RDONLY;
        *mode = S_IRUSR;
        status = OK;
    }
    else if (*app_mode == 'w')
    {
        *flag = 0x0001|O_CREAT; //O_WRONLY|O_CREAT;
        *mode = S_IWUSR;
        status = OK;
    }
    else
    {
        status = FEATURE_NOT_IMPLEMENTED;
    }

    return status;
}

#endif  /* LINUX_FS_ENABLE */


#ifdef FAT_SUPPORT
static STATUS ConvertAppModeToErtfsMode(UBYTE *app_mode, USHORT *flag, USHORT *mode)
{
/*  FLAGS Required for ERTFS -
    ------------------------
    PO_RDONLY       0x0000
    PO_WRONLY       0x0001
    PO_RDWR         0x0002
    PO_APPEND       0x0008
    PO_CREAT        0x0100
    PO_TRUNC        0x0200
    PO_EXCL         0x0400
    PO_TEXT         0x4000
    PO_BINARY       0x8000
    PO_NOSHAREANY   0x0004
    PO_NOSHAREWRITE 0x0800

    MODE for ERTFS -
    --------------
    PS_IWRITE   - Write permitted
    PS_IREAD    - Read permitted. (Always true anyway)
*/
    STATUS status = NOT_OK;

    if((app_mode != NULL) && (flag != NULL) && (mode != NULL))
    {
    if (*app_mode == 'r')   /* TBD: To support rest of the flags & modes as shown in the comment */
    {
        *flag = PO_RDONLY;
        *mode = PS_IREAD;
        status = OK;
    }
    else if (*app_mode == 'w')
    {
        *flag = PO_RDWR|PO_CREAT;
        *mode = PS_IWRITE;
        status = OK;
    }
    else
    {
        status = FEATURE_NOT_IMPLEMENTED;
    }
    }
    else
    {
        status = ILLEGAL_PARAMETER;
    }

    return status;
}

#endif /*#ifdef FAT_SUPPORT*/
/*******************************************************************************
 *
 *  Function Name : OfsOpenUsbfsObject
 *  Description   : Open an object resident in the USB mass storage disk
 *
 *  Parameters    :
 *                  cache_filename      the name of the object
 *                  open_mode           read-only (ro), read-write (rw),
 *                                      write-only (wo), append (a) etc
 *                  object_size         object size (valid only if 'wo'/'rw' mode)
 *                  index               index of object in object_tag_list
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS OfsOpenUsbfsObject(UBYTE *cache_filename, UBYTE *open_mode, ULONG object_size, USHORT indx)
{
    USB_FILESYSTEM_TYPE fstype = UNKNOWN_FS;
    STATUS status = NOT_OK;
    USHORT flag;
    USHORT mode = 0;
    UBYTE path_filename[OFS_USBFS_MAX_ABSOLUTE_PATH_LENGTH];
#ifdef FAT_SUPPORT
    STAT  file_stat;
#endif /* FAT_SUPPORT */
    USHORT count = 0;
    OFS_OBJ_CACHE_REQUEST   obj_cache;
    ULONG cache_size_available;
    LONG bytesread = 0;
    ULONG total_bytes_read = 0;
    USHORT bytes_to_read = 0;
#ifdef LINUX_FS_ENABLE
    UBYTE *p_obj_data = NULL;
#endif /* LINUX_FS_ENABLE */

    OFS_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"OfsOpenUsbfsObject ","filename =%s , open_mode=%c",cache_filename,*open_mode));

    status = OfsGetFstypeFromPath(cache_filename, &fstype);
    if (status == OK)
    {
        switch (fstype)
        {
#ifdef LINUX_FS_ENABLE
            case LINUXFS:
                if( ConvertAppModeToLinuxfsMode(open_mode, &flag, &mode) == OK)
                {
                    g_ofs_data.object_tag_list[indx].usb_handle = open(cache_filename, flag, open_mode);
                    if(g_ofs_data.object_tag_list[indx].usb_handle >= 0)
                    {
                        bytes_to_read = lseek (g_ofs_data.object_tag_list[indx].usb_handle, 0, SEEK_END);
                        p_obj_data = (UBYTE *)APIPseudoMalloc(bytes_to_read + 1);

                        if((bytes_to_read > 0) && (p_obj_data != NULL))
                        {
                            if( open_mode[0] == 'r')
                            {
                                /* reset the pointers for the read */
                                lseek (g_ofs_data.object_tag_list[indx].usb_handle, 0, SEEK_SET);

                                /* read file data into buffer */
                                total_bytes_read = read (g_ofs_data.object_tag_list[indx].usb_handle, (void*)p_obj_data, (unsigned int *)bytes_to_read);
                                if(total_bytes_read > 1)
                                {
                                    /* Send notification to app of succesful object aquisition*/
                                    OfsOpenSucceeded(indx, p_obj_data, total_bytes_read);

                                    status = OK;
                                }
                            }
                            else if( open_mode[0] == 'w')
                            {
                                object_size = 0; /*object size is irrelevant*/
                                /*Notify Application that the object is opened*/
                                OfsOpenSucceeded(indx,NULL,object_size);
                            }
                        }
                        else
                        {
                            status = ERR_OFS_UNSPECIFIED;
                        }
                    }
                    else
                    {
                        /*Application will be notified by OfsActionOpenObject*/
                        status = ERR_OFS_OBJ_NOT_FOUND;
                    }
                }
                else
                {
                    /*Application will be notified by OfsActionOpenObject*/
                    status = NOT_OK;
                    OFS_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"OfsOpenUsbfsObject ","Error - Wrong input mode"));
                }
                break;
#endif
#ifdef FAT_SUPPORT
            case ERTFS:
                /*copy the cachefilename to path_filename and then convert path_filename to the format required by po_open
                eg: e:/file.txt needs to be changed to A:\FILE.TXT */
                if (cache_filename != NULL)
                {
                    while ((count < OFS_USBFS_MAX_ABSOLUTE_PATH_LENGTH) && (cache_filename[count] != '\0'))
                    {
                        path_filename[count] = cache_filename[count];

                        /*lower to upper case conversion*/
                        if ((path_filename[count] >= 'a') && (path_filename[count] <= 'z'))
                        {
                            path_filename[count] = 'A' + (path_filename[count] - 'a');
                        }

                        if(count == 0)
                        {
                            /*lookup table to proper drive name conversion*/
                            path_filename[0] = 'A' + (path_filename[0] - 'E');
                        }
                        /*cachefile name format will always contain forward slashes.We need to change this to backward
                        slahes before calling ERTFS fucntion po_open*/
                        if(path_filename[count] == '/')
                        {
                            path_filename[count] = '\\';
                        }

                        count++;
                    }

                    if(count < OFS_USBFS_MAX_ABSOLUTE_PATH_LENGTH)
                    {
                        path_filename[count] = '\0';
                    }
                }

                if (ConvertAppModeToErtfsMode(open_mode, &flag, &mode) == OK)
                {
                    g_ofs_data.object_tag_list[indx].usb_handle = po_open((char *)path_filename, flag, mode);

                    if(g_ofs_data.object_tag_list[indx].usb_handle  >= 0)
                    {
                        /*Object is successfully opened.
                          If it is opened for reading then, check if the file size is within the within the USB cache size in OFS
                          - If so, then cache the whole file in OFS and send the pointer to the client.
                          - If not, then cache only the file size equivalent to the availble OFS cache for USB and send the pointer to
                          the client. The client will then call APIOfsReadObject in succession to read the entire file.*/

                        g_ofs_data.object_tag_list[indx].object_open_mode = *open_mode;

                        if( *open_mode == 'r')
                        {
                            count = 0;

                            /*first find the size of the opened file*/

                            status = (STATUS) pc_stat((char *)path_filename,&file_stat);

                            if ( status == OK )
                            {
                                /*Get the OFS cache size available for USBFS*/
                                cache_size_available = OfsGetAvailableUSBCacheSize();

                                obj_cache.object_size = (( file_stat.st_size < cache_size_available)? file_stat.st_size : cache_size_available);

                                /*create object in OFS cache*/
                                obj_cache.object_name       = cache_filename;
                                obj_cache.validity.usbfs.reserved = 0;
                                obj_cache.scheme            = USBFS_SCHEME;
                                obj_cache.cache_priority    = OFS_OBJ_CACHING_PRIORITY_NORMAL;

                                status = OfsCacheObject(&obj_cache);

                                if (status == OK)
                                {
                                    OfsUsbfsCacheSizeIncrement(obj_cache.object_size);

                                    g_ofs_data.object_tag_list[indx].cache_index= obj_cache.cache_index;

                                    /*Read from file and put data into cache*/

                                    bytes_to_read = (word)obj_cache.object_size;

                                    do
                                    {
                                        if ( (obj_cache.object_size - total_bytes_read) < bytes_to_read)
                                        {
                                            bytes_to_read = (word)(obj_cache.object_size - total_bytes_read);
                                        }

                                        bytesread = po_read(g_ofs_data.object_tag_list[indx].usb_handle, (byte *)obj_cache.p_obj_data, bytes_to_read);

                                        total_bytes_read += (ULONG) bytesread;
                                        obj_cache.p_obj_data += bytesread;

                                    }
                                    while ( (total_bytes_read < obj_cache.object_size) && (bytesread > 0 ));

                                    obj_cache.p_obj_data -= total_bytes_read;

                                    if (total_bytes_read > 0)
                                    {
                                        if ( total_bytes_read == file_stat.st_size )
                                        {
                                            /*we read entire file in one shot :send data pointer to client through  EV_OFS_OBJ_ACQUIRED*/
                                            OfsOpenSucceeded(indx, obj_cache.p_obj_data, total_bytes_read);
                                        }
                                        else
                                        {
                                            /*we read as much as available space in OFS for USB, so send data pointer to client through EV_OFS_CHUNK_ACQUIRED */
                                            status = OFS_CHUNK_ARRIVED;
                                            OfsReadSendSuccessNotification(indx ,obj_cache.p_obj_data ,(LONG)total_bytes_read, status);
                                        }

                                    }
                                    else
                                    {

                                        /*reading failed. EV_OFS_OBJECT_NOT_ACQUIRED will be sent to client*/
                                        status = ERR_OFS_UNSPECIFIED;
                                    }

                                }

                            }
                            else
                            {
                                /*pc_stat on file failed. Could not find its size*/
                                status = ERR_OFS_UNSPECIFIED;
                            }
                        }
                        else if( *open_mode == 'w')
                        {
                            object_size = 0; /*object size is irrelevant*/
                            /*Notify Application that the object is opened*/
                            OfsOpenSucceeded(indx,NULL,object_size);
                        }

                    }
                    else
                    {
                        /*Application will be notified by OfsActionOpenObject*/
                        status = ERR_OFS_OBJ_NOT_FOUND;
                    }
                }
                else
                {
                    /*Application will be notified by OfsActionOpenObject*/
                    status = NOT_OK;
                    OFS_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"OfsOpenUsbfsObject ","Error - Wrong input mode"));
                }
                break;

#endif /* FAT_SUPPORT*/
#ifdef XTVFS_ENABLE
            case XTVFS:
                /* TBD: What are the valid input values for 'mode' */
                status = (STATUS)XFS_Open((BYTE*)cache_filename, mode, (XI64*)&object_size, (int *)g_ofs_data.object_tag_list[indx].usb_handle);
                break;
#endif
            default:
                status = FEATURE_NOT_SUPPORTED;
                break;
        }
    }
    return status;

}

/*******************************************************************************
 *
 *  Function Name : OfsCloseUsbfsObject
 *  Description   : Close a file referenced by the its file descriptor given as
 *                  input
 *
 *  Parameters    :
 *                 USHORT index  : file descriptor of the file to be closed
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS OfsCloseUsbfsObject(USHORT indx)
{
    USB_FILESYSTEM_TYPE fstype = UNKNOWN_FS;
    STATUS status = NOT_OK;
    ULONG object_size = 0;

    /* get the file system type based on the drive in the cache filename */
    status = OfsGetFstypeFromPath(g_ofs_data.object_tag_list[indx].cache_filename, &fstype);
    if (status == OK)
    {
        switch (fstype)
        {
#ifdef LINUX_FS_ENABLE
            case LINUXFS:
                status = close(g_ofs_data.object_tag_list[indx].usb_handle);
                break;
#endif
#ifdef FAT_SUPPORT
            case ERTFS:
                status = (STATUS) po_close(g_ofs_data.object_tag_list[indx].usb_handle);

                if (g_ofs_data.object_tag_list[indx].object_open_mode == 'r')
                {
                    /*Remove object from OFS Cache*/
                    status = OfsCacheUnlock(g_ofs_data.object_tag_list[indx].cache_index);

                    if ( status == OK)
                    {
                        status = OfsCacheRemoveObject(g_ofs_data.object_tag_list[indx].cache_index);
                    }

                    object_size = OfsUsbfsGetObjectCacheSize(g_ofs_data.object_tag_list[indx].cache_index);

                    OfsUsbfsCacheSizeDecrement(object_size);
                }

                break;
#endif  /* FAT_SUPPORT*/
#ifdef XTVFS_ENABLE
            case XTVFS:
               status = (STATUS)XTVFS_Close(g_ofs_data.object_tag_list[indx].usb_handle);
                break;
#endif
            default:
                status = FEATURE_NOT_SUPPORTED;
                break;
        }
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : OfsReadUsbfsObject
 *  Description   : Read "length" bytes from a file and fill in in the buffer
 *
 *  Parameters    :
 *                  OBJ_TAG p_object_tag : object tag of the file to be read from
 *                  UBYTE* buffer        : pointer to buffer
 *                  ULONG length         : number of bytes to be read from file
 *                  LONG *pbytesread     : bytes actually read from the file
 *
 *  Returns       : STATUS
 *
 ******************************************************************************/

STATUS OfsReadUsbfsObject(OBJ_TAG p_object_tag, UBYTE* buffer, ULONG length, LONG *pbytesread)
{
    STATUS status = NOT_OK;
    USHORT indx = 0;
    USB_FILESYSTEM_TYPE fstype = UNKNOWN_FS;
    ULONG obj_cache_size;
    ULONG total_bytes_read = 0;
    USHORT bytes_to_read = 0;

    status = OfsSchemeObjTagToIndex(USBFS_SCHEME, p_object_tag, &indx);

    if ((status == OK) && (buffer != NULL) && (length > 0) && (pbytesread != NULL))
    {
        OFS_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"OfsReadUsbfsObject","filename = %s ",g_ofs_data.object_tag_list[indx].cache_filename));

        /* get the file system type based on the drive in the cache filename */
        status = OfsGetFstypeFromPath(g_ofs_data.object_tag_list[indx].cache_filename, &fstype);
        if (status == OK)
        {
            switch (fstype)
            {
#ifdef LINUX_FS_ENABLE
                case LINUXFS:
                    *pbytesread = read(g_ofs_data.object_tag_list[indx].usb_handle, (void *)buffer, (unsigned int *)length);
                    break;
#endif
#ifdef FAT_SUPPORT
                case ERTFS:

                    /* check if client is providing buffer for read or we have to.
                        1. if we have to then read the required size into OFS cache and return the cache pointer to client .
                        2. if client is providing the buffer, then just read into the buffer provided.*/

                    if ( !g_ofs_data.object_tag_list[indx].extra_obj_info.client_provides_memory )
                    {

                        /* Client is not providing the buffer for read. We have to do it by reading the data into OFS cache and sending
                           back the pointer to cached data to client*/

                        /*Find the size of OFS cache available for USBFS. We will read of this size from the file.*/

                        obj_cache_size = OfsUsbfsGetObjectCacheSize(g_ofs_data.object_tag_list[indx].cache_index);

                        length = ( length < obj_cache_size ? length : obj_cache_size );

                        status = OfsGetCacheObjectPointer(g_ofs_data.object_tag_list[indx].cache_index, buffer);

                    }

                    if ( status == OK)
                    {

                        bytes_to_read = (word)length;

                        do
                        {
                            if ( (length - total_bytes_read) < bytes_to_read)
                            {
                                bytes_to_read = (word)(length - total_bytes_read);
                            }

                            *pbytesread = po_read(g_ofs_data.object_tag_list[indx].usb_handle, (byte *)buffer, bytes_to_read);

                            total_bytes_read += (ULONG)*pbytesread;
                            buffer += *pbytesread;
                        }
                        while ( (total_bytes_read < length) && ( *pbytesread > 0));

                        buffer -= total_bytes_read;

                        *pbytesread = (LONG)total_bytes_read ;

                        if(*pbytesread < 0)
                        {
                            status = ERR_OFS_OBJ_NOT_FOUND;
                        }
                        else if ((*pbytesread < (LONG)length) || ( *pbytesread == 0))
                        {
                            status = OFS_FINAL_CHUNK_ARRIVED;
                        }
                        else
                        {
                            status = OFS_CHUNK_ARRIVED;
                        }

                        OFS_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"OfsReadUsbfsObject","length=%ld ,*pbytesread =%ld",length,*pbytesread));
                    }


                    break;
#endif /* FAT_SUPPORT*/
#ifdef XTVFS_ENABLE
                case XTVFS:
                    *pbytesread = XTVFS_Read(g_ofs_data.object_tag_list[indx].usb_handle, (char *)buffer, (int)length);
                    break;
#endif
                default:
                    status = FEATURE_NOT_SUPPORTED;
                    break;
            }
        }
    }
    else
    {
        status = ILLEGAL_PARAMETER;

        OFS_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                "OfsReadUsbfsObject",
                "ERROR WRONG INPUT status = %d ",status));
    }
    return status;
}

/*************************************************************************************
 *
 *  Function Name : OfsWriteUsbObject
 *  Description   : This function will write 'pnumbytes' of a buffer and
 *                  write it into a USBFS file
 *
 *  Parameters    : INPUT:
 *                      OBJ_TAG objtag          : obj tag of the file to be written to
 *                      UBYTE *pbuffer          : pointer to buffer to write data from.
 *
 *                  OUTPUT:
 *                      ULONG numbytes          :num of bytes to write to file.
 *                                              once write in complete,it return the
 *                                               number of bytes written to the file
 *
 *  Returns       : STATUS
 *
 *************************************************************************************/
STATUS OfsWriteUsbObject(OBJ_TAG objtag, const UBYTE *pbuffer,ULONG numbytes)
{
    STATUS status = NOT_OK;
    USHORT indx = 0;
    USB_FILESYSTEM_TYPE fstype = UNKNOWN_FS;
    LONG numbyteswritten = 0;
    ULONG total_bytes_written = 0;
    USHORT bytes_to_write = 0;

#ifdef XTVFS_ENABLE
    XTVFS_Trans trans_handle = 0;
#endif

    status = OfsSchemeObjTagToIndex(USBFS_SCHEME, objtag, &indx);

    if ((status == OK) && (pbuffer != NULL) )
    {
        /* get the file system type based on the drive in the cache filename */
        status = OfsGetFstypeFromPath(g_ofs_data.object_tag_list[indx].cache_filename, &fstype);
        if (status == OK)
        {
            switch (fstype)
            {
#ifdef LINUX_FS_ENABLE
                case LINUXFS:

                    break;
#endif
#ifdef FAT_SUPPORT
                case ERTFS:


                    bytes_to_write = (word)numbytes;

                    do
                    {
                        if ( (numbytes - total_bytes_written) < bytes_to_write)
                        {
                            bytes_to_write = (word)(numbytes - total_bytes_written);
                        }

                        numbyteswritten = po_write(g_ofs_data.object_tag_list[indx].usb_handle,(byte *)(pbuffer + total_bytes_written), bytes_to_write);

                        total_bytes_written += (ULONG) numbyteswritten;

                    }
                    while ( (total_bytes_written < numbytes) && (numbyteswritten > 0));

                    numbytes = total_bytes_written;
                    status = OK;

                   break;
#endif /* FAT_SUPPORT*/
#ifdef XTVFS_ENABLE
                case XTVFS:
                   numbyteswritten = XTVFS_Write(g_ofs_data.object_tag_list[indx].usb_handle,
                                        (char *)pbuffer, numbytes, trans_handle);

                    break;
#endif
                default:
                    status = FEATURE_NOT_SUPPORTED;
                    break;
            }

        }
    }
    else
    {
        OFS_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"OfsWriteUsbObject ","Error - Wrong input"));
        status = ILLEGAL_PARAMETER;
    }

    /*Notify Application of the success or failure of the write operation*/
    OfsWriteSendNotifcation(indx,total_bytes_written,status);

    return status;
}

/*******************************************************************************
 *  Function Name : OfsRemoveUsbfsObject
 *  Description   : This function is used to delete a file from the file system
 *
 *  Parameters    : INPUT:
 *                      UBYTE *pPath  : Absolute path of the file to be deleted.
 *
 *  Returns       : STATUS
 ******************************************************************************/
STATUS OfsRemoveUsbfsObject(UBYTE *pPath)
{
    STATUS status = NOT_OK;
    USB_FILESYSTEM_TYPE fstype = UNKNOWN_FS;
    USHORT count = 0;
#ifdef FAT_SUPPORT
    STAT srcstat;
#endif

    OFS_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "OfsRemoveUsbfsObject" ," object path = %s",pPath));

   /* get the file system type based on the drive in the cache filename */
    status = OfsGetFstypeFromPath(pPath, &fstype);
    if (status == OK)
    {
        switch (fstype)
        {
#ifdef LINUX_FS_ENABLE
            case LINUXFS:
                (void)remove(pPath);
                OFS_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                "OfsRemoveUsbfsObject","Removing LINUXFS object '%s': %s",
                pPath, strerror(errno)));
                break;
#endif
#ifdef FAT_SUPPORT
            case ERTFS:

                ERTFS_InputPathConversion(pPath);

                while ((pPath[count] != '\0') && (count < OFS_USBFS_MAX_ABSOLUTE_PATH_LENGTH))
                {
                    /*Convert forward to backslashes before pasing to ERTFS*/
                    if(pPath[count] == '/')
                    {
                        pPath[count] = '\\';
                    }

                    count++;
                }
                /*do a pc_stat on the path for validation that the path exists and is indeed a file*/
                status = (STATUS) pc_stat((char *)pPath, &srcstat);
                if(status == OK)
                {
                    if (OFS_ISREG(srcstat.st_mode))
                    {
                        if(pc_unlink((char *)pPath))
                        {
                            OFS_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "OfsRemoveUsbfsObject", "file delete Success"));
                            status = OK;
                        }
                        else
                        {
                            OFS_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "OfsRemoveUsbfsObject","file delete Failed"));
                            status = NOT_OK;
                        }
                    }
                    else
                    {
                        status = ERR_OFS_OBJ_NOT_FOUND;
                        OFS_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "OfsRemoveUsbfsObject"," Error - Object not a file ,status = %d",status));
                    }
                }
                else
                {
                    status = ERR_OFS_OBJ_NOT_FOUND;
                    OFS_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "OfsRemoveUsbfsObject","Error - stat on file failed! status = %d",status));
                }

                break;

#endif /* FAT_SUPPORT */
            case XTVFS:

                break;

            default:
                status = FEATURE_NOT_SUPPORTED;
                break;
        }
    }

    return status;
}
/*******************************************************************************
 *  Function Name : OfsItemCountInDir
 *  Description   : Given a path to a directory containing a match pattern, this
 *                  function will reutrn the number of directories, files and
 *                  hidden files that match the pattern.
 *                  NOTE: This is to be used only for ERTFS system.
 *
 *  Parameters    :INPUT:
 *
 *                  UBYTE *pPath        : Absolute directory path including match
 *                                        pattern
 *
 *                  OUTPUT:
 *                  ULONG *dir_count    :Number of directories in the input path
 *                                       that match the input match pattern.
 *                  ULONG *file_count   :Number of files in the input path
 *                                       that match the input match pattern.
 *                  ULONG *hidden_count :Number of hidden files in the input path
 *                                       that match the input match pattern.
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS OfsItemCountInDir (UBYTE *pPath,ULONG *dir_count,ULONG *file_count,ULONG *hidden_count)
{
    STATUS status = NOT_OK;
#ifdef  FAT_SUPPORT
    DSTAT statobj;
#endif
    *dir_count = 0;
    *file_count = 0;
    *hidden_count =0;

#ifdef FAT_SUPPORT

    if(pc_gfirst(&statobj,(char *)pPath))
    {
        do
        {
            /*skip if filename is '.' or '..'*/
            if(!(pc_isdot((byte *)statobj.fname, (byte *)statobj.fext)) && !(pc_isdotdot((byte *)statobj.fname, (byte *)statobj.fext)))
            {
                /*we have found the first match, check the kind of item*/
                if(statobj.fattribute & ADIRENT)
                {
                    *dir_count +=1;
                    OFS_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "OfsItemCountInDir", "FOUND DIR Name=%s ,dir_count = %d",statobj.filename,*dir_count));
                }
                else
                {
                    if(!(statobj.fattribute & AVOLUME))
                    {
                        if(statobj.fattribute & AHIDDEN)
                        {
                            *hidden_count +=1;
                            OFS_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "OfsItemCountInDir"," FOUND HIDDEN Name=%s ,hidden_count =%d ",statobj.filename,*hidden_count));
                        }
                        else
                        {
                            *file_count +=1;
                            OFS_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "OfsItemCountInDir", "FOUND FILE Name=%s ,file_count = %d ",statobj.filename,*file_count));
                        }
                    }
                }
            }
        }
        while(pc_gnext(&statobj));

        /*free internal elements used by statobj*/
        pc_gdone(&statobj);
        status = OK;
    }

#endif

    return status;

}

/*******************************************************************************
 *
 *  Function Name : OfsGetCWD
 *  Description   : This function returns the absolute path of the current
 *                  working directory of the USB mass storage device.
 *
 *  Parameters    : OUTPUT:
 *                      UBYTE *pPwd   : Absolute path of the CWD
 *
 *  Returns       : STATUS
 *
 ******************************************************************************/

STATUS OfsGetCWD(UBYTE *pPwd)
{
    STATUS status = NOT_OK;
    UBYTE pdrive[USBFS_SCHEME_TAG_LEN+1];
    UBYTE dirpath[OFS_USBFS_MAX_ABSOLUTE_PATH_LENGTH];

    if(f_usbfs_cwd.is_set_cwd) /*Get the CWD only after one has been set*/
    {
        switch (f_usbfs_cwd.fstype)
        {
#ifdef LINUX_FS_ENABLE
           case LINUXFS:
                break;
#endif

#ifdef FAT_SUPPORT
           case ERTFS:
                /*Get the drive name from global set by OfsSetCWD*/
              memcpy(pdrive,f_usbfs_cwd.cwd_drive,USBFS_SCHEME_TAG_LEN);

              pdrive[USBFS_SCHEME_TAG_LEN] = '\0';

            if(pc_pwd((char *)pdrive, (char *)dirpath))
               {

                    /*convert to ERTFS drive to user drive*/
                    if ((pdrive[0] >= 'A') && (pdrive[0] <= 'Z'))
                    {
                        pdrive[0] = 'E' + (pdrive[0] - 'A');
                    }

                    /*concatenate drive and dirpath to give the absolute path of CWD*/
                    pPwd[0] = '\0';
                    tc_strcat((char *)pPwd,(char *)pdrive);
                    tc_strcat((char *)pPwd,(char *)(dirpath+1));
                    status = OK;

                    OFS_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                            "OfsGetCWD",
                            "Current working dir = %s",pPwd));

               }
               else
               {
                   status = NOT_OK;
               }

               break;

#endif /* FAT_SUPPORT*/
#ifdef XTVFS_ENABLE
           case XTVFS:

              status = (STATUS)XTVFS_getCWD((BYTE*)pPwd);
               /* TBD: Convert xtvstatus to status */
               break;
#endif
           default:
               status = FEATURE_NOT_SUPPORTED;
               break;
        }
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : OfsSetCWD
 *  Description   : This sets the directory path given in input as the current
 *                  working directory of the USB mass storage device.
 *
 *  Parameters    : INPUT:
 *                      UBYTE *pPwd   : Absolute directory path to be set as CWD
 *
 *  Returns       : STATUS
 *
 ******************************************************************************/

STATUS OfsSetCWD(UBYTE *pPwd)
{
    STATUS status = NOT_OK;
    USB_FILESYSTEM_TYPE fstype = UNKNOWN_FS;

    /* get the file system type based on the input path */
    status = OfsGetFstypeFromPath(pPwd, &fstype);
    if (status == OK)
    {
        switch (fstype)
        {
#ifdef LINUX_FS_ENABLE
           case LINUXFS:
                status = chdir((const char *)pPwd);
                /* TBD: Convert ret_status to status */
                break;
#endif
#ifdef FAT_SUPPORT
           case ERTFS:

                ERTFS_InputPathConversion(pPwd);

               if(pc_set_cwd((char *)pPwd))
               {

                   /*fill global structure with drive name and file system type to
                     be used by OfsGetCWD*/
                   f_usbfs_cwd.is_set_cwd = TRUE;
                   memcpy(f_usbfs_cwd.cwd_drive,pPwd,USBFS_SCHEME_TAG_LEN);
                   f_usbfs_cwd.fstype = ERTFS;
                   status = OK;

               }
               else
               {
                    f_usbfs_cwd.is_set_cwd = FALSE;
                    OFS_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "OfsSetCWD" ,"Error - (pc_set_pwd) failed!"));
                    status = ERR_OFS_NOT_A_DIR;
               }
               break;
#endif /* FAT_SUPPORT*/
#ifdef XTVFS_ENABLE
           case XTVFS:

               status = (STATUS)XTVFS_setCWD((BYTE*)pPwd);
               /* TBD: Convert xtvstatus to status */
               break;
#endif
           default:
               status = FEATURE_NOT_SUPPORTED;
               break;
        }
    }
    else
    {
        if(status != ERR_OFS_NOT_A_DIR)
        {
            /*maybe input path is wrong*/
            status = ERR_OFS_INVALID_PATH;
        }

        OFS_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                "OfsSetCWD",
                "ERROR - INVALID INPUT PATH!"));
    }
    return status;
}

STATUS OfsCopyObject(UBYTE *psrcpath, UBYTE *pdestpath)
{
    STATUS status = NOT_OK;
    USB_FILESYSTEM_TYPE fstypesrc = UNKNOWN_FS;
    USB_FILESYSTEM_TYPE fstypedest = UNKNOWN_FS;

    /* get the file system type based on the input path */
    status = OfsGetFstypeFromPath(psrcpath, &fstypesrc);
    status |= OfsGetFstypeFromPath(pdestpath, &fstypedest);
    if ((status == OK) && (fstypedest == fstypesrc))
    {
        switch (fstypesrc)
        {
#ifdef LINUX_FS_ENABLE
           case LINUXFS:
             status = FEATURE_NOT_IMPLEMENTED;
             break;
#endif
#ifdef FAT_SUPPORT
           case ERTFS:

            status = FEATURE_NOT_SUPPORTED;

            break;
#endif /* FAT_SUPPORT*/
           case XTVFS:
               status = FEATURE_NOT_IMPLEMENTED;
               break;

           default:
               status = FEATURE_NOT_SUPPORTED;
               break;
        }
    }
    return status;
}
/*******************************************************************************
 *
 *  Function Name : OfsRenameObject
 *  Description   : This function is used to rename the file specified by "psrcpath"
 *                  to the name specified by "pdestfilename
 *
 *  Parameters    : INPUT:
 *                      UBYTE *psrcpath   : Source filename including the absolute
 *                                          file path
 *
 *                      UBYTE *pdestfilename : Filename to which the source file's
 *                                             name is changed
 *
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS OfsRenameObject(UBYTE *psrcpath, UBYTE *pdestfilename)
{
    STATUS status = NOT_OK;
    USB_FILESYSTEM_TYPE fstypesrc = UNKNOWN_FS;
    UBYTE pdestpath[OFS_USBFS_MAX_ABSOLUTE_PATH_LENGTH];
    UBYTE p_path[OFS_USBFS_MAX_ABSOLUTE_PATH_LENGTH];
    UBYTE p_filename[OFS_USBFS_MAX_FILENAME_SIZE];
    UBYTE p_extn[OFS_USBFS_MAX_FILE_EXTN_LENGTH];
#ifdef FAT_SUPPORT
    DROBJ *psrc_obj;
    STAT srcstat;
#endif

    /*initalizing the destination path*/
    memset(pdestpath,0,OFS_USBFS_MAX_ABSOLUTE_PATH_LENGTH-1);

    /* get the file system type based on the input path */
    status = OfsGetFstypeFromPath(psrcpath, &fstypesrc);

    if (status == OK)
    {
        switch (fstypesrc)
        {
#ifdef LINUX_FS_ENABLE
           case LINUXFS:

            status = FEATURE_NOT_IMPLEMENTED;
            break;
#endif
#ifdef FAT_SUPPORT
           case ERTFS:

            ERTFS_InputPathConversion(psrcpath);
            status = (STATUS) pc_stat((char *)psrcpath, &srcstat);

            if(status == OK)
            {
                if (OFS_ISREG(srcstat.st_mode))
                {
                    /*build the absolute destination path (from source path and destfilename) before passing to pc_mv*/
                    pc_parsepath((char *)p_path,(char *)p_filename,(char *)p_extn,(char *)psrcpath);

                    tc_strcat((char *)pdestpath,(char *)p_path);
                    psrc_obj = pc_fndnode((char *)p_path);

                    if(!pc_isroot(psrc_obj))
                    {
                        tc_strcat((char *)pdestpath,"\\");
                    }
                    pc_freeobj(psrc_obj);
                    tc_strcat((char *)pdestpath,(char *)pdestfilename);
                    pdestpath[OFS_USBFS_MAX_ABSOLUTE_PATH_LENGTH -1] = '\0';

                    if(pc_mv((char*)psrcpath,(char *)pdestpath))
                    {
                        OFS_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "OfsRenameObject","File rename Success!"));
                        status = OK;
                    }
                    else
                    {
                        OFS_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "OfsRenameObject ","File rename Failed!"));
                        status = NOT_OK;
                    }
                }
                else
                {
                    status = ERR_OFS_OBJ_NOT_FOUND;
                    OFS_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "OfsRenameObject" ,"Error - Source is not a file! status = %d",status));
                }

            }
            else
            {
                status = ERR_OFS_OBJ_NOT_FOUND;
                OFS_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "OfsRenameObject" ,"Error - (pc_stat) on file failed! status = %d",status));
            }

            break;
#endif /* FAT_SUPPORT*/
            case XTVFS:
                status = FEATURE_NOT_IMPLEMENTED;
            break;

            default:
                status = FEATURE_NOT_SUPPORTED;
            break;
        }
    }
    else
    {
        OFS_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "OfsRenameObject" ,"Error - Wrong Input path"));
        status = ERR_OFS_OBJ_NOT_FOUND;
    }
    return status;
}

/*******************************************************************************
 *  Function Name : OfsGetDirAttributes
 *  Description   : This function will be used by the Engine to get the properties
 *                  the drive or a directory like the number of files, sub-dir
 *                  of etc in the given directory. In case of a drive, total capacity
 *                  of the drive storage and free space available in the drive is
 *                  given as an additional info
 *
 *  Parameters    : INPUT:
 *                      UBYTE *pPath   : Absolute path of the directory. A drive
 *                                       can also be given as input
 *
 *                  OUTPUT:
 *                       OFS_DIR_ATTRIBUTES *pdir_attributes
 *                                      :An allocated pointer of type
 *                                       OFS_DIR_ATTRIBUTES, whose member variables
 *                                       will be populated upon returning from the
 *                                       API
 *
 *  Returns       : STATUS
 ******************************************************************************/
STATUS OfsGetDirAttributes(UBYTE *pPath, OFS_DIR_ATTRIBUTES *pdir_attributes)
{
    STATUS status = NOT_OK;
    USB_FILESYSTEM_TYPE fstype = UNKNOWN_FS;

    status = OfsGetFstypeFromPath(pPath, &fstype);
    if (status == OK)
    {
        switch (fstype)
        {
#ifdef LINUX_FS_ENABLE
            case LINUXFS:
                status = FEATURE_NOT_IMPLEMENTED;
                break;
#endif
#ifdef FAT_SUPPORT
            case ERTFS:

                ERTFS_InputPathConversion(pPath);

                /*first check whether path is really a directory*/
                if (pc_isdir((char *)pPath))
                {

                    status = GetDirAttributes(pPath,pdir_attributes);

                    OFS_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"OfsGetDirAttributes","status = %d " "=============== PRINTING DIRECTORY ATTRIBUTES ============",status));
                    OFS_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"OfsGetDirAttributes","Drive Capacity0 = %lu , Drive Capacity1 = %lu",pdir_attributes->drive_attr.drive_capacity.data[0],pdir_attributes->drive_attr.drive_capacity.data[1]));
                    OFS_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"OfsGetDirAttributes","Drive Free0 = %lu ,Drive Free1 = %lu",pdir_attributes->drive_attr.drive_free_size.data[0],pdir_attributes->drive_attr.drive_free_size.data[1]));
                    OFS_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"OfsGetDirAttributes","Dir Size0 = %lu , Dir Size1 = %lu",pdir_attributes->size_of_directory.data[0],pdir_attributes->size_of_directory.data[1]));
                    OFS_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"OfsGetDirAttributes","Modified Time MJD = %d , MUTC = %lu",pdir_attributes->last_modified.mjd,pdir_attributes->last_modified.mutc));
                    OFS_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"OfsGetDirAttributes","Num_Subdirs = %d ,Num_Hidden = %d , Total_Num_Files = %d ",pdir_attributes->nr_of_subdirs,pdir_attributes->nr_of_hidden_files,pdir_attributes->total_nr_of_files));
                    OFS_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"OfsGetDirAttributes","=========================================================================="));

                }
                else
                {
                    /*this is not a directory */
                    status = ERR_OFS_INVALID_PATH;
                    OFS_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"OfsGetDirAttributes","ERROR - PATH NOT A DIRECTORY! status = %d" ,status));
                }


                break;
#endif /*FAT_SUPPORT*/
            case XTVFS:
                status = FEATURE_NOT_IMPLEMENTED;
                break;
            default:
                break;

        }
    }

    return status;
}


/*******************************************************************************
 *
 *  Function Name : USBFS_Create_Dir
 *  Description   :
 *  Parameters    :
 *  Returns       :
 *
 ******************************************************************************/
STATUS USBFS_Create_Dir(UBYTE *object_name)
{
    STATUS status = FEATURE_NOT_SUPPORTED;

    USB_FILESYSTEM_TYPE fstype = UNKNOWN_FS;

    /* get the file system type based on the input path */
    status = OfsGetFstypeFromPath(object_name, &fstype);
    if (status == OK)
    {
        switch (fstype)
        {
#ifdef LINUX_FS_ENABLE
            case LINUXFS:
                status = (STATUS)mkdir((const char *)object_name, 0777);
                /* TBD: Convert ret_status to status */
                break;
#endif
#ifdef FAT_SUPPORT
            case ERTFS:

                ERTFS_InputPathConversion(object_name);

                if(pc_mkdir((char *)object_name))
                {
                    OFS_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "OfsCreateDirectory" ," Directory Created!"));
                    status = OK;
                }
                else
                {
                    OFS_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "OfsCreateDirectory ", "Directory Creation Failed!!"));
                    status = NOT_OK;
                }
                break;
#endif /*FAT_SUPPORT*/
#ifdef XTVFS_ENABLE
            case XTVFS:
                status = (STATUS)XTVFS_MkDir((BYTE*)object_name);
                /* TBD: Convert xtvstatus to status */
                break;
#endif
            default:
                status = FEATURE_NOT_SUPPORTED;
                break;
        }
    }
    else
    {
        if(status != ERR_OFS_NOT_A_DIR)
        {
            /*maybe input path is wrong*/
            status = ERR_OFS_INVALID_PATH;
        }

        OFS_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                "OfsCreateDirectory",
                "ERROR - INVALID INPUT PATH!"));
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : USBFS_Remove_Dir
 *  Description   :
 *  Parameters    :
 *  Returns       :
 *
 ******************************************************************************/
STATUS USBFS_Remove_Dir(UBYTE *object_name)
{
    STATUS status = FEATURE_NOT_SUPPORTED;
    USB_FILESYSTEM_TYPE fstype = UNKNOWN_FS;

    /* get the file system type based on the input path */
    status = OfsGetFstypeFromPath(object_name, &fstype);
    if (status == OK)
    {
        switch (fstype)
        {
#ifdef LINUX_FS_ENABLE
           case LINUXFS:
               status = (STATUS)rmdir((const char *)object_name);
               /* TBD: Convert ret_status to status */
               break;
#endif
#ifdef FAT_SUPPORT
           case ERTFS:

                ERTFS_InputPathConversion(object_name);

               if(pc_deltree((char *)object_name))
               {
                   OFS_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "OfsRemoveDirectory", "Directory Deleted!"));
                   status = OK;
               }
               else
               {
                    OFS_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "OfsRemoveDirectory"," Directory Deletion Failed!"));
                    status = ERR_OFS_DIR_ACCESS;
               }
               break;
#endif /* FAT_SUPPORT*/
#ifdef XTVFS_ENABLE
           case XTVFS:

               status = (STATUS)XTVFS_RmDir((BYTE*)object_name);
               /* TBD: Convert xtvstatus to status */
               break;
#endif
           default:
               status = FEATURE_NOT_SUPPORTED;
               break;
        }
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : USBFS_Rename_Dir
 *  Description   :
 *  Parameters    :
 *  Returns       :
 *
 ******************************************************************************/
STATUS USBFS_Rename_Dir(UBYTE *psrc, UBYTE *pdest)
{
    STATUS              status = FEATURE_NOT_SUPPORTED;
    USB_FILESYSTEM_TYPE fstypesrc = UNKNOWN_FS;
    USB_FILESYSTEM_TYPE fstypedest = UNKNOWN_FS;

    /* get the file system type based on the input path */
    status = OfsGetFstypeFromPath(psrc, &fstypesrc);
    status |= OfsGetFstypeFromPath(psrc, &fstypedest);

    if ((status == OK) && (fstypedest == fstypesrc))
    {
        switch (fstypesrc)
        {
#ifdef LINUX_FS_ENABLE
           case LINUXFS:
               status = (STATUS)rename((BYTE*)psrc, (BYTE*)pdest);
               break;
#endif
#ifdef FAT_SUPPORT
           case ERTFS:

                status = FEATURE_NOT_SUPPORTED;

               break;
#endif /* FAT_SUPPORT*/
#ifdef XTVFS_ENABLE
           case XTVFS:

               status = (STATUS)XTVFS_Rename((BYTE*)psrc, (BYTE*)pdest);
               break;
#endif
           default:
               status = FEATURE_NOT_SUPPORTED;
               break;
        }
    }

    return status;
}


/*******************************************************************************
 *
 *  Function Name : USBFS_Change_Dir
 *  Description   :
 *  Parameters    :
 *  Returns       :
 *
 ******************************************************************************/
STATUS USBFS_Change_Dir(UBYTE *pPath, OFS_FILESYS_MODE action)
{
    STATUS              status = FEATURE_NOT_SUPPORTED;
    BYTE                attributes ;
    USB_FILESYSTEM_TYPE fstype = UNKNOWN_FS;

    /* get the file system type based on the input path */
    status = OfsGetFstypeFromPath(pPath, &fstype);
    if (status == OK)
    {
        switch (fstype)
        {
#ifdef LINUX_FS_ENABLE
           case LINUXFS:
                break;
#endif
#ifdef FAT_SUPPORT
           case ERTFS:

                ERTFS_InputPathConversion(pPath);

                /*convert input mode to ERTFS mode*/
                if(action == READ_ONLY)
                {
                    attributes = (BYTE)(ARDONLY|ADIRENT);
                }
                else if(action == READ_WRITE)
                {
                    attributes = ADIRENT;
                }
                else
                {
                    status =NOT_OK;

                    OFS_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                            "OfsChangeDirectoryMode",
                            "INPUT MODE INCORRECT : status = %d",status));

                    return status;

                }

                if(pc_set_attributes((char *)pPath,attributes))
                {
                    OFS_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "OfsChangeDirectoryMode" , "Directory attributes changed!"));
                    status = OK;
                }
                else
                {
                    OFS_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "OfsChangeDirectoryMode ", "Failed to change Directory attributes!"));
                    status = ERR_OFS_DIR_ACCESS;
                }

               break;
#endif /* FAT_SUPPORT*/
           case XTVFS:
               break;

           default:
               status = FEATURE_NOT_SUPPORTED;
               break;
        }
    }

    return status;
}

/*******************************************************************************
 *  Function Name : USBFS_Seek
 *  Description   :
 *  Parameters    :
 *  Returns       : STATUS
 ******************************************************************************/

STATUS USBFS_Seek(OBJECT_LIST *object_entry, MW_LONG64 *poffset, OFS_SEEK_MODE whence)
{
    STATUS status = ERR_OFS_OBJ_NOT_FOUND;

#ifdef XTVFS_ENABLE
    XTVFSSTATUS         xtvstatus   = (XTVFSSTATUS)OK;
#endif
    MW_LONG64           new_offset  = {{0}};

    USB_FILESYSTEM_TYPE fstype      = UNKNOWN_FS;

    /* get the file system type based on the drive in the cache filename */
    status = OfsGetFstypeFromPath(object_entry->cache_filename, &fstype);

    if (status == OK)
    {
        switch (fstype)
        {
#ifdef LINUX_FS_ENABLE
            case LINUXFS:
                new_offset.data[0] = (LONG)lseek(object_entry->usb_handle,
                            (LONG)poffset->data[0], whence);
                break;
#endif

#ifdef FAT_SUPPORT
            case ERTFS:
                new_offset.data[0] = po_lseek(object_entry->usb_handle, poffset->data[0],(int) whence);
                if(new_offset.data[0] < 0)
                {
                    status = NOT_OK;
                }
                else
                {
                    status = OK;
                }

                break;
#endif /* FAT_SUPPORT*/

#ifdef XTVFS_ENABLE
            case XTVFS:
                xtvstatus = XTVFS_Seek(object_entry->usb_handle, (XI64*)poffset, (XFS_SEEK_MODE)whence, (XI64*)&new_offset);
                if (xtvstatus == (XTVFSSTATUS)OK)
                {
                    status = OK;
                }
            break;
#endif
            default:
            break;
        }
    }

    if (status == OK)
    {
        poffset->data[0] = new_offset.data[0];
        poffset->data[1] = new_offset.data[1];
    }

    return status;
}



/*******************************************************************************
 *
 *  Function Name : OfsIsFileOrDirectory
 *  Description   : This function will check whether the input pPath is a directory
 *                  or not.
 *
 *  Parameters    : INPUT:
 *                      UBYTE *pPath   : Absolute directory/file path
 *                  OUTPUT:
 *                      BOOLEAN *pstatus :
 *                                      TRUE : indicates it is a DIRECTORY
 *                                      FALSE: indicates it is a FILE
 *
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS OfsIsFileOrDirectory (UBYTE *pPath, BOOLEAN *pstatus)
{
    STATUS status = NOT_OK;
    LONG ret_status = NOT_OK;
    USB_FILESYSTEM_TYPE fstype = UNKNOWN_FS;
#ifdef FAT_SUPPORT
    STAT dir_stat;
#endif

    status = OfsGetFstypeFromPath(pPath, &fstype);
    if (status == OK)
    {
        switch (fstype)
        {
#ifdef LINUX_FS_ENABLE
            case LINUXFS:
                status = FEATURE_NOT_IMPLEMENTED;
                break;
#endif
#ifdef FAT_SUPPORT
            case ERTFS:

                ERTFS_InputPathConversion(pPath);

                ret_status = (STATUS) pc_stat((char *)pPath, &dir_stat);
                if (ret_status == OK)
                {
                    if (OFS_ISDIR(dir_stat.st_mode))
                    {
                        *pstatus = TRUE;
                        status = OK;

                    }
                    else if (OFS_ISREG(dir_stat.st_mode))
                    {
                        *pstatus = FALSE;
                        status = OK;

                    }
                    OFS_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"OfsIsFileOrDirectory",
                        " result = %d" ,*pstatus));
                }
                else
                {
                    status = ERR_OFS_INVALID_PATH;
                    OFS_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"OfsIsFileOrDirectory",
                        "ERROR - pc_stat Failed! pc_stat return = %d" ,ret_status));
                }
                break;
#endif /* FAT_SUPPORT*/
            case XTVFS:
                status = FEATURE_NOT_IMPLEMENTED;
                break;
            default:
                break;
        }
    }
    return status;
}

/*******************************************************************************
 *
 *  Function Name : OfsGetObjectAttributes
 *  Description   : This function  is used to get the attributes of a file that is
 *                  stored in the file-system.
 *
 *  Parameters    : INPUT:
 *                      UBYTE *pfilepath   : Absolute path of the file
 *
 *                  OUTPUT:
 *                       OFS_OBJECT_ATTRIBUTES *pobjectattr
 *                                          :pointer to object that will be
 *                                           populated with the properties of
 *                                           the file
 *
 *  Returns       : STATUS
 *
 ******************************************************************************/

STATUS OfsGetObjectAttributes (UBYTE *pfilepath, OFS_OBJECT_ATTRIBUTES *pobjectattr)
{
    STATUS status = NOT_OK;
    USB_FILESYSTEM_TYPE fstype = UNKNOWN_FS;

    status = OfsGetFstypeFromPath(pfilepath, &fstype);
    if (status == OK)
    {
        switch (fstype)
        {
#ifdef LINUX_FS_ENABLE
            case LINUXFS:
                status = OfsGetLinuxObjectAttributes(pfilepath, pobjectattr);
                break;
#endif /* LINUX_FS_ENABLE */
#ifdef FAT_SUPPORT
            case ERTFS:

                ERTFS_InputPathConversion(pfilepath);

                status = GetObjectAttributes(pfilepath,pobjectattr);

                OFS_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"OfsGetObjectAttributes","status = %d " "=============== PRINTING OBJECT ATTRIBUTES ============",status));
                OFS_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"OfsGetObjectAttributes","Object_size0 = %lu, Object_size1 = %lu",pobjectattr->object_size.data[0],pobjectattr->object_size.data[1]));
                OFS_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"OfsGetObjectAttributes","Format = %d , Mode = %d ",pobjectattr->objformat,pobjectattr->mode));
                OFS_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"OfsGetObjectAttributes","Modified Time MJD = %d  , MUTC = %lu",pobjectattr->last_modified.mjd,pobjectattr->last_modified.mutc));
                OFS_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"OfsGetDirAttributes","=========================================================================="));

                break;
#endif /* FAT_SUPPORT*/
            case XTVFS:
                status = FEATURE_NOT_IMPLEMENTED;
                break;
            default:
                break;
        }
    }
    return status;

}
/*************************************************************************************
 *
 *  Function Name : OfsUnmount
 *  Description   : This fucntion will unmount the connected USB device by device
 *                  number
 *
 *  Parameters    : INPUT:
 *                      LONG device_no          : Device number to be unmounted or
 *                                                disconnected.  The device number has
 *                                                to be less than maximum number of
 *                                                devices
 *
 *  Returns       : STATUS
 *
 *************************************************************************************/

STATUS OfsUnmount (LONG device_no)
{
    STATUS status = NOT_OK;
    USB_FILESYSTEM_TYPE fstype = UNKNOWN_FS;
    UBYTE count = 0;
    BOOLEAN found_device = FALSE;

    /* get the file system type based on the device number */
    for (count = 0; count < OFS_MAX_USBFS_DRIVES_SUPPORTED; count++)
    {
        if ((usb_lookup_table[count].state == FS_IN_USE) &&
                (device_no == usb_lookup_table[count].device_no))
        {
            fstype = usb_lookup_table[count].fstype;
            found_device = TRUE;
            break;

        }
    }

    if(found_device)
    {
        switch (fstype)
        {
#ifdef LINUX_FS_ENABLE
            case LINUXFS:
                /* TBD */
                status = FEATURE_NOT_IMPLEMENTED;
            break;
#endif
#ifdef FAT_SUPPORT
            case ERTFS:
                if (pc_dskfree(device_no,(UBYTE)TRUE))
                {
                    OFS_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "OfsUnmount" ," Device unmounted"));
                    status = OK;
                }
                else
                {
                    OFS_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "OfsUnmount" ," Device unmount failed"));
                    status = NOT_OK;
                }

            break;

#endif /* FAT_SUPPORT*/

            case XTVFS:
                status = FEATURE_NOT_IMPLEMENTED;
            break;

            default:
                status = FEATURE_NOT_SUPPORTED;
            break;
        }

        if(status == OK)
        {
            /*update usb lookup table*/

            for (count = 0; count < OFS_MAX_USBFS_DRIVES_SUPPORTED; count++)
            {
                if ((usb_lookup_table[count].state == FS_IN_USE) &&
                        (device_no == usb_lookup_table[count].device_no))
                {
                    usb_lookup_table[count].fstype = UNKNOWN_FS;
                    usb_lookup_table[count].device_no = 0;
                    usb_lookup_table[count].state = FS_NOT_IN_USE;
                    usb_lookup_table[count].drive = (BYTE)('e' + count); /* a, b, c, d is reserved for XTVFS */

                }
            }

        }
    }
    else
    {
        status = NOT_OK;

        OFS_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"OfsUnmount",
                        "ERROR - DRIVE NOT FOUND status = %d",status));
    }

    return status;

}

/*************************************************************************************
 *
 *  Function Name : OfsGetNrOfItemsInDirectory
 *  Description   : This function will count the number of items in a specified dir
 *                  (or root) that match a given pattern
 *
 *  Parameters    : INPUT:
 *                      UBYTE *pPath          : Refers to the directory/drive path
 *                                              (absolute path)
 *                      ULONG match_flags     : ORed flags of OFS Object Format
 *                                              mentioning whether to get files or
 *                                              directory or hidden files
 *                      UBYTE *pmatch_pattern : Standard wildcard pattern for matching
 *
 *                  OUTPUT:
 *                      ULONG *pnr_of_items   : Allocated pointer of type ULONG as input.
 *                                              It is updated with the number of items
 *                                              available in the directory path that matches
 *                                              with the requested flag and pattern
 *  Returns       : STATUS
 *
 *************************************************************************************/
STATUS OfsGetNrOfItemsInDirectory (UBYTE *pPath, ULONG match_flags, UBYTE *pmatch_pattern,ULONG *pnr_of_items)
{

    STATUS status = NOT_OK;
    STATUS ret_status = NOT_OK;
    USB_FILESYSTEM_TYPE fstype = UNKNOWN_FS;

    ULONG dir_count = 0;
    ULONG file_count = 0;
    ULONG hidden_count = 0;
    ULONG total_item_count = 0;

    status = OfsGetFstypeFromPath(pPath, &fstype);
    if (status == OK)
    {
        switch (fstype)
        {
#ifdef LINUX_FS_ENABLE
            case LINUXFS:
                status = FEATURE_NOT_IMPLEMENTED;
                break;
#endif
#ifdef FAT_SUPPORT
            case ERTFS:

                /*fill global struct for subsequent calls to OfsGetFirstItemInDirectory,OfsGetNextItemInDirectory...*/
                f_GetNrItems = FALSE;
                memcpy((f_dir_search.match_pattern),(pmatch_pattern),(OFS_USBFS_MAX_FILENAME_SIZE - 1));
                f_dir_search.match_pattern[OFS_USBFS_MAX_FILENAME_SIZE-1] = '\0';

                f_dir_search.match_flags = match_flags;
                f_dir_search.fstype = ERTFS;

                ERTFS_InputPathConversion(pPath);

                memcpy((f_dir_search.path),(pPath),(OFS_USBFS_MAX_ABSOLUTE_PATH_LENGTH - 1));
                f_dir_search.path[OFS_USBFS_MAX_FILENAME_SIZE-1] = '\0';

                if (pc_isdir((char *)pPath))
                {

                    /*combine path and match pattern into a single string*/
                    tc_strcat((char *)pPath,(char *)pmatch_pattern);

                    ret_status = OfsItemCountInDir(pPath,&dir_count,&file_count,&hidden_count);
                    if(ret_status == OK)
                    {
                        /*return only the required item count depending on the match flag*/

                        if(match_flags & OFS_OBJECT_TYPE_DIRECTORY)
                        {
                            total_item_count += dir_count;
                        }

                        if(match_flags & OFS_OBJECT_TYPE_HIDDEN_FILE)
                        {
                            total_item_count += hidden_count;
                        }

                        if(match_flags & OFS_OBJECT_TYPE_FILE)
                        {
                            total_item_count += file_count;
                        }

                        *pnr_of_items = total_item_count;
                        f_GetNrItems = TRUE;
                        status = OK;

                        OFS_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"OfsGetNrOfItemsInDirectory",
                        "status = %d , pnr_of_items = %d",status,*pnr_of_items));

                    }
                }
                else
                {
                    status = ERR_OFS_INVALID_PATH;

                    OFS_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"OfsGetNrOfItemsInDirectory",
                        "ERROR - PATH NOT A DIRECTORY! status = %d",status));
                }
                break;
#endif /* FAT_SUPPORT*/
            case XTVFS:
                status = FEATURE_NOT_IMPLEMENTED;
            break;
            default:
                break;
        }
    }

    return status;

}

/*************************************************************************************
 *  Function Name : OfsGetItem
 *  Description   : This function will get the first item of type provided by match_flags
 *                  that matches a pattern provided as input.
 *
 *                  FOR ERTFS :It internally calls pc_gfirst,pc_gnext till a match is found
 *
 *                  NOTE:This API shall be called only after APIOfsGetNrOfItemsInDirectory
 *                  has been called.
 *
 *  Parameters    :
 *                  INPUT:
 *                  USB_GET_ITEM_ORDER item_order : indicates whether the first item
 *                                                  (called by APIOfsGetFirstItem)
 *                                                  or next item (called by APIOfsGetNextItem)
 *                                                  need to be retrieved.
 *                  OUTPUT:
 *                  OFS_ITEM_INFO *pitem_info  : Information pertaining to the first
 *                                               item in the directory
 *
 *  Returns       : STATUS
 *************************************************************************************/
STATUS OfsGetItem(OFS_ITEM_INFO *pitem_info, USB_GET_ITEM_ORDER item_order)
{

    STATUS status = NOT_OK;
    BOOLEAN item_state = FALSE;

    /*local copy of global variables*/
    UBYTE pPath[OFS_USBFS_MAX_ABSOLUTE_PATH_LENGTH];
    UBYTE pmatch_pattern[OFS_USBFS_MAX_FILENAME_SIZE];

    BOOLEAN skip_item = FALSE;
    UBYTE dir_attrib_path[OFS_USBFS_MAX_ABSOLUTE_PATH_LENGTH];
    UBYTE file_attrib_path[OFS_USBFS_MAX_ABSOLUTE_PATH_LENGTH];
    USHORT count = 0;


    if (f_GetNrItems)  /* Go for processing only if APIOfsGetNrOfItemsInDirectory() is called */
    {

        switch (f_dir_search.fstype)
        {
#ifdef LINUX_FS_ENABLE
            case LINUXFS:
                status = FEATURE_NOT_IMPLEMENTED;
                /*enable f_GetFirstItem when successfully complete*/
                break;
#endif
#ifdef FAT_SUPPORT
            case ERTFS:

                memcpy((pPath),(f_dir_search.path),OFS_USBFS_MAX_ABSOLUTE_PATH_LENGTH);
                memcpy((pmatch_pattern),(f_dir_search.match_pattern),OFS_USBFS_MAX_FILENAME_SIZE);

                tc_strcat((char *)pPath,(char *)pmatch_pattern);

                if (item_order == GET_FIRST)
                {
                    OFS_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"OfsGetItem -first","search path = %s ",pPath));
                    item_state = pc_gfirst(&f_dir_search.statobj,(char *)pPath);
                }
                else if ((item_order == GET_NEXT) && (f_GetFirstItem))
                {
                    OFS_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"OfsGetItem -next","search path = %s ",pPath));
                    item_state = pc_gnext(&f_dir_search.statobj);
                }

                if(item_state) /* An item is present in the directory */
                {

                    do
                    {
                        skip_item = FALSE;
                        if((pc_isdot((byte *)f_dir_search.statobj.fname,(byte *)f_dir_search.statobj.fext)) || (pc_isdotdot((byte *)f_dir_search.statobj.fname,(byte *) f_dir_search.statobj.fext)))
                        {
                            skip_item = TRUE;
                        }

                        if(skip_item == FALSE)
                        {

                            if (f_dir_search.statobj.fattribute & ADIRENT)
                            {
                                if (f_dir_search.match_flags & OFS_OBJECT_TYPE_DIRECTORY)
                                {

                                    /*we found the first dir, get info on it and exit*/
                                    /*name and format*/
                                    memcpy((pitem_info->item_name),(f_dir_search.statobj.fname),9);
                                    pitem_info->item_format = OFS_OBJECT_TYPE_DIRECTORY;

                                    /*Fill directory object structure*/
                                    dir_attrib_path[0] ='\0';
                                    tc_strcat((char *)dir_attrib_path,(char *)f_dir_search.path);

                                    /*remove addditional spaces(if any at dir_attrib_path). This is required to be done before
                                    passing to GetDirAttributes */
                                    while(count < MAX_ERTFS_FILESIZE)
                                    {
                                        if (f_dir_search.statobj.fname[count] == ' ')
                                        {
                                            f_dir_search.statobj.fname[count] = '\0';
                                        }

                                        count ++;
                                    }

                                    tc_strcat((char *)dir_attrib_path,(char *)f_dir_search.statobj.fname);


                                    status = GetDirAttributes(dir_attrib_path,&(pitem_info->OFS_ITEM.dir_info));

                                    OFS_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"OfsGetItem","status = %d " "=============== PRINTING DIRECTORY ATTRIBUTES ============",status));
                                    OFS_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"OfsGetItem","Name = %s , Format = 0x%X ",pitem_info->item_name,pitem_info->item_format));
                                    OFS_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"OfsGetItem","Drive Capacity0 = %lu , Drive Capacity1 = %lu",pitem_info->OFS_ITEM.dir_info.drive_attr.drive_capacity.data[0],pitem_info->OFS_ITEM.dir_info.drive_attr.drive_capacity.data[1]));
                                    OFS_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"OfsGetItem","Drive Free0 = %lu ,Drive Free1 = %lu",pitem_info->OFS_ITEM.dir_info.drive_attr.drive_free_size.data[0],pitem_info->OFS_ITEM.dir_info.drive_attr.drive_free_size.data[1]));
                                    OFS_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"OfsGetItem","Dir Size0 = %lu , Dir Size1 = %lu",pitem_info->OFS_ITEM.dir_info.size_of_directory.data[0],pitem_info->OFS_ITEM.dir_info.size_of_directory.data[1]));
                                    OFS_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"OfsGetItem","Modified Time MJD = %d , MUTC = %lu",pitem_info->OFS_ITEM.dir_info.last_modified.mjd,pitem_info->OFS_ITEM.dir_info.last_modified.mutc));
                                    OFS_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"OfsGetItem","Num_Subdirs = %d ,Num_Hidden = %d , Total_Num_Files = %d ",pitem_info->OFS_ITEM.dir_info.nr_of_subdirs,pitem_info->OFS_ITEM.dir_info.nr_of_hidden_files,pitem_info->OFS_ITEM.dir_info.total_nr_of_files));
                                    OFS_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"OfsGetItem","=========================================================================="));

                                    break; /*got info so exit loop*/
                                }

                            }
                            else if (!(f_dir_search.statobj.fattribute & AVOLUME))
                            {

                                if (f_dir_search.statobj.fattribute & AHIDDEN)
                                {
                                    if (f_dir_search.match_flags & OFS_OBJECT_TYPE_HIDDEN_FILE)
                                    {

                                        /*we found the first hidden file, get info on it and exit*/
                                        pitem_info->item_format = OFS_OBJECT_TYPE_HIDDEN_FILE;

                                        pitem_info->item_name[0]='\0';
                                        tc_strcat((char *)pitem_info->item_name,(char *)f_dir_search.statobj.filename);

                                        file_attrib_path[0] ='\0';
                                        tc_strcat((char *)file_attrib_path,(char *)f_dir_search.path);
                                        tc_strcat((char *)file_attrib_path,(char *)f_dir_search.statobj.filename);

                                        status = GetObjectAttributes(file_attrib_path,&(pitem_info->OFS_ITEM.obj_info));

                                        OFS_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"OfsGetItem", "=============== PRINTING OBJECT ATTRIBUTES ============"));
                                        OFS_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"OfsGetItem","Name = %s , Format = 0x%X ",pitem_info->item_name,pitem_info->item_format));
                                        OFS_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"OfsGetItem","Object_size0 = %lu, Object_size1 = %lu",pitem_info->OFS_ITEM.obj_info.object_size.data[0],pitem_info->OFS_ITEM.obj_info.object_size.data[1]));
                                        OFS_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"OfsGetItem","Format = %d , Mode = %d ",pitem_info->OFS_ITEM.obj_info.objformat,pitem_info->OFS_ITEM.obj_info.mode));
                                        OFS_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"OfsGetItem","Modified Time MJD = %d  , MUTC = %lu",pitem_info->OFS_ITEM.obj_info.last_modified.mjd,pitem_info->OFS_ITEM.obj_info.last_modified.mutc));
                                        OFS_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"OfsGetItem","=========================================================================="));

                                        break;
                                    }

                                }
                                else if (f_dir_search.match_flags & OFS_OBJECT_TYPE_FILE)
                                {

                                    /*we found the first file, get info on it and exit*/
                                    pitem_info->item_format = OFS_OBJECT_TYPE_FILE;

                                    pitem_info->item_name[0]='\0';
                                    tc_strcat((char *)pitem_info->item_name,(char *)f_dir_search.statobj.filename);

                                    file_attrib_path[0] ='\0';
                                    tc_strcat((char *)file_attrib_path,(char *)f_dir_search.path);
                                    tc_strcat((char *)file_attrib_path,(char *)f_dir_search.statobj.filename);

                                    status = GetObjectAttributes(file_attrib_path,&(pitem_info->OFS_ITEM.obj_info));

                                    OFS_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"OfsGetItem", "=============== PRINTING OBJECT ATTRIBUTES ============"));
                                    OFS_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"OfsGetItem","Name = %s , Format = 0x%X ",pitem_info->item_name,pitem_info->item_format));
                                    OFS_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"OfsGetItem","Object_size0 = %lu, Object_size1 = %lu",pitem_info->OFS_ITEM.obj_info.object_size.data[0],pitem_info->OFS_ITEM.obj_info.object_size.data[1]));
                                    OFS_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"OfsGetItem","Format = %d , Mode = %d ",pitem_info->OFS_ITEM.obj_info.objformat,pitem_info->OFS_ITEM.obj_info.mode));
                                    OFS_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"OfsGetItem","Modified Time MJD = %d  , MUTC = %lu",pitem_info->OFS_ITEM.obj_info.last_modified.mjd,pitem_info->OFS_ITEM.obj_info.last_modified.mutc));
                                    OFS_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"OfsGetItem","=========================================================================="));

                                    break; /*got info so exit loop*/
                                }

                            }

                        }/*skip == FALSE*/

                    }while(pc_gnext(&f_dir_search.statobj));

                    if (item_order == GET_FIRST)
                    {
                        f_GetFirstItem = TRUE;
                    }
                    status = OK;
                }
                break;
#endif /* FAT_SUPPORT*/
            case XTVFS:
                /*enable f_GetFirstItem when successfully complete*/
                status = FEATURE_NOT_IMPLEMENTED;
                break;

            default:
                status = NOT_OK;
                break;

        }
    }

    return status;
}

/*************************************************************************************
 *  Function Name : OfsEndItemListing
 *  Description   : This function should be called after items info has been collected
 *                  by OfsGetFirstItem and/or subsequent calls to
 *                  OfsGetNextItem.
 *                  It internally frees the objects used by OfsGetFirstItem (and
 *                  OfsGetNextItem.
 *
 *                  NOTE:This function shall be called only after OfsGetFirstItem
 *                  (and OfsGetNextItem) has been called.
 *
 *  Parameters    : --
 *
 *  Returns       : STATUS
 *************************************************************************************/

STATUS OfsEndItemListing(void)
{

    STATUS status = NOT_OK;

    /*do something only if OfsGetItem(GET_FIRST) has been called*/

    if(f_GetFirstItem)
    {
        switch (f_dir_search.fstype)
        {
#ifdef LINUX_FS_ENABLE
            case LINUXFS:
                status = FEATURE_NOT_IMPLEMENTED;
                break;
#endif
#ifdef FAT_SUPPORT
            case ERTFS:
                pc_gdone(&f_dir_search.statobj);
                f_GetFirstItem = FALSE;
                f_GetNrItems = FALSE;

                OFS_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"OfsEndItemListing",
                        "Item Listing Ended"));

                status = OK;

                break;
#endif /* FAT_SUPPORT*/
            case XTVFS:
                status = FEATURE_NOT_IMPLEMENTED;
                break;
            default:
                break;

        }


    }

    return status;
}

/*************************************************************************************
 *  Function Name : OfsGetUSBDriveInfo
 *  Description   : This function returns the device number and drive of all mounted USB
 *                  devices.
 *  Parameters    : INOUT: OFS_USB_DRIVES drive_info[OFS_MAX_USBFS_DRIVES_SUPPORTED]
 *                        : this struct will be filled with the mounted devices' info.
 *
 *  Returns       : STATUS
 *************************************************************************************/

STATUS OfsGetUSBDriveInfo(OFS_USB_DRIVES drive_info[OFS_MAX_USBFS_DRIVES_SUPPORTED])
{

    STATUS status = OK;
    UBYTE count = 0;

    for (count = 0; count < OFS_MAX_USBFS_DRIVES_SUPPORTED; count++)
    {
        if ((usb_lookup_table[count].state == FS_IN_USE))
        {
            drive_info[count].device_no = usb_lookup_table[count].device_no;
            drive_info[count].drive = usb_lookup_table[count].drive;
            drive_info[count].state = FS_IN_USE;

        }
    }

    return status;

}


/*************************************************************************************
 *  Function Name : GetDirSize
 *  Description   : This is an internal function used ONLY FOR ERTFS to find the size
 *                  of a dir given the absolute path of the dir as input.It recursively
 *                  scans through subdirs (there is no limit on the depth) and sums up
 *                  the sizes of files within it.
 *
 *
 *  Parameters    : INPUT: UBYTE *dir_path : Absolute path of directory (with drive name
 *                                          as expected by ERTFS)
 *
 *                    OUTPUT: MW_ULONG64 *drive_size:
 *                                         : size of directory.
 *
 *  Returns       : STATUS
 *************************************************************************************/

STATUS GetDirSize (UBYTE *dir_path, MW_ULONG64 *drive_size)
{

    STATUS status = NOT_OK;

#ifdef FAT_SUPPORT

    USHORT pcount = 0;

    /*inititalize directory size to 0*/
    f_dir_tree.size.data[0] = 0;
    f_dir_tree.size.data[1] = 0;

    f_dir_tree.count++ ;
    memcpy(f_dir_tree.dir[pcount].path,dir_path,OFS_USBFS_MAX_ABSOLUTE_PATH_LENGTH);
    f_dir_tree.dir[pcount].not_traversed = TRUE;

    while( (f_dir_tree.dir[pcount].not_traversed == TRUE) && (pcount < f_dir_tree.count))
    {
        status = TraversePath (f_dir_tree.dir[pcount].path );

        f_dir_tree.dir[pcount].not_traversed = FALSE;

        pcount++ ;

    }

    memcpy(drive_size,&f_dir_tree.size,sizeof(MW_ULONG64));

#endif /* !FAT_SUPPORT*/

    return(status);

}

/*************************************************************************************
 *  Function Name : TraversePath
 *  Description   : This is an internal function used ONLY FOR ERTFS. It is called by
 *                  GetDirSize. The function traverses through the given path (on the
 *                  same level) and:
 *                  a. if a Dir is found, it will add the Dir path to the DIR_TREE
 *                     struct for subsequent traversals.
 *                  b. if a File is found, it will sum its size and store the value in'
 *                      the DIR_TREE structure.
 *
 *  Parameters    : INPUT: UBYTE *path     : Absolute path of directory (with drive name
 *                                          as expected by ERTFS)
 *
 *
 *  Returns       : STATUS
 *************************************************************************************/

STATUS TraversePath (UBYTE *path)
{

    STATUS status = NOT_OK;

#ifdef FAT_SUPPORT

    DROBJ *directory;
    DROBJ *entry;
    UBYTE dir_name[OFS_USBFS_MAX_FILENAME_SIZE];
    UBYTE dir_path[OFS_USBFS_MAX_ABSOLUTE_PATH_LENGTH];
    USHORT count;

    directory = pc_fndnode((char *)path);
    if (!directory)
    {
        OFS_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"TraversePath","FAILED scanning directory : %s",dir_path));

        return(status);
    }

    entry = pc_get_inode(0,directory, (byte *)"*", (byte *)"*",TRUE);
    if (entry)
    {
        do
        {
            /* Scan it if it is a directory and not "." or ".." */
            if (entry->finode->fattribute & ADIRENT)
            {
                if ( !pc_isdot(entry->finode->fname, entry->finode->fext) &&
                     !pc_isdotdot(entry->finode->fname, entry->finode->fext) )
                {
                    /*we found a subdir path so fill directory tree struct*/
                    pc_mfile((byte *)dir_name, (byte *)entry->finode->fname, (byte *)entry->finode->fext);
                    pc_mpath((byte *)dir_path, (byte *)path, (byte *)dir_name);

                    count = f_dir_tree.count - 1 ; /*(because array count starts from zero)*/
                    f_dir_tree.count ++;

                    memcpy(f_dir_tree.dir[count].path,dir_path,OFS_USBFS_MAX_ABSOLUTE_PATH_LENGTH);
                    f_dir_tree.dir[count].not_traversed = TRUE;

                }
            }
            else  if (!(entry->finode->fattribute & (AVOLUME | ADIRENT) ))
            {
                /*we found a file : add its size*/
                f_dir_tree.size.data[0]  += entry->finode->fsize;
            }
        }
        while (pc_get_inode(entry , directory, (byte *)"*", (byte *)"*",TRUE));

        pc_freeobj(entry);
        pc_freeobj(directory);
    }

    status = OK;

#endif /* !FAT_SUPPORT*/

    return(status);

}

/*************************************************************************************
 *  Function Name : ConvertERTFSTimeToNDSTime
 *  Description   : This is an internal function used ONLY FOR ERTFS to convert the
 *                  ERTFS time to NDS time format.
 *                  [Note: refer pc_getsysdate() for ERTFS time storage format.]
 *                  In this func, the ERTFS time-date format is first reversed, then
 *                  converted to NDS time
 *
 *
 *  Parameters    : INPUT: ULONG mod_date : date in ERTFS format
 *                         ULONG mod_time : time in ERTFS format
 *
 *                  OUTPUT: NDS_TIME *nds_time:
 *                                         : NDS time in MJD and MUTC
 *
 *  Returns       : --
 *************************************************************************************/
void ConvertERTFSTimeToNDSTime(ULONG mod_date, ULONG mod_time, NDS_TIME *nds_time)
{

#ifdef FAT_SUPPORT

    ULONG hour;
    ULONG min;
    ULONG sec;
    USHORT year;
    UBYTE month;
    UBYTE day;

    day = mod_date & 0x1f;
    mod_date = mod_date >> 5;
    month = mod_date & 0xF;
    mod_date = mod_date >> 4;
    year = mod_date;
    year += 80; /* because ERTFS time is from 1980 and MJD is from 1900*/
    month -= 1; /* because month for MJD starts from 0*/

    sec = mod_time & 0x1f;
    mod_time = mod_time >> 5;
    min = mod_time & 0x3f;
    mod_time = mod_time >> 6;
    hour = mod_time;

    nds_time->mutc = ((hour * 3600)
                  + (min  * 60)
                  + (sec));

    YMDToMjd(&(nds_time->mjd),year,month,day);

#endif

}

/*************************************************************************************
 *  Function Name : GetObjectAttributes
 *  Description   : This is an internal function used ONLY FOR ERTFS.
 *                  It takes input filepath and returns file attibute structure
 *                  OFS_OBJECT_ATTRIBUTES
 *
 *  Parameters    : INPUT: UBYTE *pfilepath : Absolute path of file (where drive name
 *                                          is as expected by ERTFS)
 *
 *                  OUTPUT: OFS_OBJECT_ATTRIBUTES *ObjAttrib:
 *                                         : pointer to file object structure whose
 *                                          value will be filled by the function
 *
 *  Returns       : STATUS
 *************************************************************************************/
STATUS GetObjectAttributes(UBYTE *pfilepath, OFS_OBJECT_ATTRIBUTES *ObjAttrib)
{

    STATUS status = NOT_OK;
    NDS_TIME nds_time;

#ifdef FAT_SUPPORT
    STAT obj_stat;

    /*set all values to default 0*/
    memset(ObjAttrib,0,sizeof(OFS_OBJECT_ATTRIBUTES));

    status = (STATUS) pc_stat((char *)pfilepath, &obj_stat);
    if (status == OK)
    {
        /*SIZE*/
        ObjAttrib->object_size.data[0] = obj_stat.st_size;

        /*MODIFED TIME*/
        ConvertERTFSTimeToNDSTime(obj_stat.st_mtime.date,obj_stat.st_mtime.time,&nds_time);
        ObjAttrib->last_modified.mjd = nds_time.mjd;
        ObjAttrib->last_modified.mutc= nds_time.mutc;

        /*FORMAT*/
        if(obj_stat.fattribute & (ADIRENT|AVOLUME))
        {
            status = ERR_OFS_OBJ_NOT_FOUND;
        }
        else if(obj_stat.fattribute & AHIDDEN)
        {
            ObjAttrib->objformat = OFS_OBJECT_TYPE_HIDDEN_FILE;
        }
        else
        {
            ObjAttrib->objformat = OFS_OBJECT_TYPE_FILE;
        }

        /*MODE*/
        if (obj_stat.fattribute & ARDONLY)
        {
            ObjAttrib->mode = READ_ONLY;
        }
        else
        {
            ObjAttrib->mode = READ_WRITE;
        }

    }
    else
    {
        status = ERR_OFS_OBJ_NOT_FOUND;
        OFS_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetObjectAttributes","ERROR- pc_stat on path failed! status = %d",status));
    }

#endif

    return status;

}
/*************************************************************************************
 *  Function Name : GetDirAttributes
 *  Description   : This is an internal function used ONLY FOR ERTFS.
 *                  It takes input dir path and returns dir attibute structure
 *                  OFS_DIR_ATTRIBUTES
 *
 *  Parameters    : INPUT: UBYTE *pdirPath : Absolute path of file (where drive name
 *                                          is as expected by ERTFS)
 *
 *                  OUTPUT: OFS_DIR_ATTRIBUTES *DirAttributes:
 *                                         : pointer to dir object structure whose
 *                                          value will be filled by the function
 *
 *  Returns       : STATUS
 *************************************************************************************/
STATUS GetDirAttributes(UBYTE *pdirPath, OFS_DIR_ATTRIBUTES *dir_attributes)
{

    STATUS status = NOT_OK;

#ifdef FAT_SUPPORT

      DROBJ *dir_obj;
      LONG free_size_drive = 0;
      MW_LONG64 blocks_total = {{0}};
      MW_LONG64 blocks_free = {{0}};
      STAT dir_stat;
      BOOLEAN is_root;
      DDRIVE *drive_structure;
      SHORT drive_number;
      NDS_TIME nds_time;
      MW_ULONG64 drive_size = {{0}};

      ULONG dir_count = 0;
      ULONG file_count = 0;
      ULONG hidden_count = 0;

      /*set all values to default 0*/
      memset(dir_attributes,0,sizeof(OFS_DIR_ATTRIBUTES));

      dir_obj = pc_fndnode((char *)pdirPath);
      if (!dir_obj )
      {
            OFS_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetDirAttributes","FAILED accessing directory : %s",pdirPath));

            return(status);
      }

      is_root = pc_isroot(dir_obj);

      /*DRIVE CAPACITY*/
      /*calc of drive size :
      =[(total num of clusters) * (num of sectors per cluster) * (size of sector)]
      = [(DDRIVE.maxfindex-1) * DDRIVE.secpalloc * DDRIVE.bytspsector] */

      drive_number = (short) check_drive((char *)pdirPath);
      if (drive_number < 0)
      {
          status = ERR_OFS_INVALID_PATH;
      }
      else
      {
          drive_structure = pc_drno2dr(drive_number);
          dir_attributes->drive_attr.drive_capacity.data[0] = ((drive_structure->maxfindex -1) * (drive_structure->secpalloc) * (drive_structure->bytspsector));
          status = OK;
      }

      /*DRIVE FREE SIZE*/
      free_size_drive = pc_free((char *)pdirPath, (ULONG*)&blocks_total, (ULONG*)&blocks_free);
      dir_attributes->drive_attr.drive_free_size.data[0] = (ULONG)free_size_drive ;

      if(!is_root)
      {

          /*DIRECTORY SIZE*/
          status = GetDirSize(pdirPath,&drive_size);
          if (status == OK)
          {
              dir_attributes->size_of_directory.data[0] = drive_size.data[0];
              dir_attributes->size_of_directory.data[1] = drive_size.data[1];
          }

          /*MODIFIED TIME*/
          status = pc_stat((char *)pdirPath, &dir_stat);

          if(status == OK)
          {
              ConvertERTFSTimeToNDSTime(dir_stat.st_mtime.date,dir_stat.st_mtime.time,&nds_time);
              dir_attributes->last_modified.mjd = nds_time.mjd;
              dir_attributes->last_modified.mutc= nds_time.mutc;
          }
          else
          {
              status = ERR_OFS_OBJ_NOT_FOUND;
              OFS_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetDirAttributes","ERROR- pc_stat on path failed! status = %d",status));
          }

          /*Get number of items in directory*/
        tc_strcat((char *)pdirPath,"\\*.*"); /*concatenate with *.* as matching pattern for pc_gfirst to get all the files/directories */

          status = OfsItemCountInDir (pdirPath,&dir_count,&file_count,&hidden_count);
          if(status == OK)
          {
                  dir_attributes->nr_of_subdirs = dir_count ;
                  dir_attributes->nr_of_hidden_files = hidden_count;
                  dir_attributes->total_nr_of_files = (hidden_count + file_count);

          }
      }

#endif

    return status;
}
/*************************************************************************************
 *  Function Name : ERTFS_InputPathConversion
 *  Description   : This is an internal function used ONLY FOR ERTFS.
 *                  It takes absolute input path as sent by the application to the ERTFS
 *                  USB APIs and converts it to a format as understood by the ERTFS
 *                  functions. It does the following things:
 *
 *                  a) Converts input path to uppercase.This is because most (not all)
 *                  ERTFS functions recognize input only in uppercase.
 *
 *                  b) Converts application drive name to ERTFS drive name.
 *                  eg: E:/ (send by Application) is actually  A:/ for ERTFS
 *
 *  Parameters    : INOUT: UBYTE *path : Absolute input path given by the application.
 *                                      It will be converted as mentioned above after
 *                                      which it can be given as input to ERTFS functions.
 *
 *
 *  Returns       : --
 *************************************************************************************/
void ERTFS_InputPathConversion(UBYTE *path)
{

#ifdef FAT_SUPPORT

    UBYTE new_path[OFS_USBFS_MAX_ABSOLUTE_PATH_LENGTH];

    if(path != NULL)
    {
        pc_str2upper((char *)new_path,(char *)path);

        /*lookup table to proper drive name conversion*/
        new_path[0] = 'A' + (new_path[0] - 'E');

        memcpy((void *)path,(const void *)new_path,tc_strlen((const BYTE*)path));

        OFS_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                "ERTFS_InputPathConversion",
                "Input path to ERTFS : %s",path));
    }
    else
    {
        OFS_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                "ERTFS_InputPathConversion",
                "INPUT PATH NULL!"));
    }

#endif
}

#ifdef LINUX_FS_ENABLE
STATUS OfsGetLinuxObjectAttributes(UBYTE *pfilepath, OFS_OBJECT_ATTRIBUTES *pobjectattr)
{
    STATUS status = NOT_OK;
    LONG ret_status = 0;
    struct stat obj_stat = {0};

    /* Get entry's information. */
    ret_status = (ULONG)stat((char *)pfilepath, &obj_stat);

    if (ret_status >= 0)
    {
        /*set all values to default 0*/
        memset(pobjectattr,0,sizeof(OFS_OBJECT_ATTRIBUTES));
        pobjectattr->object_size.data[0] = obj_stat.st_size;
        status = OK;
        OFS_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"OfsGetObjectAttributes",
                            "Object_size = %lu", pobjectattr->object_size.data[0]));
    }
    else
    {
        /* An error occurred, the reason is in errno */
        OFS_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"OfsGetObjectAttributes",
            "Failed getting stat file '%s' : %s\n", pfilepath, strerror(errno)));
        status = ERR_OFS_OBJ_NOT_FOUND;
    }

    return status;
}
#endif /* LINUX_FS_ENABLE */
/*lint -e628 */
#endif /* defined(LINUX_FS_ENABLE) || defined(FAT_SUPPORT)*/

