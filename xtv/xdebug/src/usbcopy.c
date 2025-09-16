
/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================

  ===========================================================================


\*****************************************************************************/
/* For	HDI projects, this whole file should not get compiled*/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include <stdio.h>
#include <stdlib.h>


#ifdef XTVSER_USB_FILE_COPY_ENABLED_FROM_HDD
	#ifndef XTVSER_CONFIG_USBCOPY_DEVICE
	#error "Please define XTVSER_CONFIG_USBCOPY_DEVICE if you enable FEATURE_USBCOPY !!!"
#endif												/*XTVSER_CONFIG_USBCOPY_DEVICE*/

/* system include files*/
#include <sys/types.h>
#include <unistd.h>
#include <sys/mount.h>
#include <linux/fs.h>
#include <sys/stat.h>
#include <fcntl.h>

/* project include files */
#include "xtvfsapi.h"
#include "xdebug_ng.h"
#include "xdbg_fs.h"
#include "diskprint.h"
#include "xt_t048.h"


/*****************************************************************************\
  \Definitions
  \*****************************************************************************/

XDEBUG_DEFINE_FILE("usbcopy.c", XDBG)


/* Stores the Hardisk content information */
/*#define HDD_CONTENT_FILENAME = "HDD_FileList.txt"*/
//#define XDBG_BUF_SIZE 512*64
/* With this buffer it takes 29 sec */
//#define XDBG_BUF_SIZE (1024*512)
#define MAX_PATH_LEN 200
#define XDBG_BUF_SIZE 				(1024*1024)
#define MAX_XDEBUG_FILES 			MAX_DISK_FILES
#define MAX_SIZE_XDEBUG_FILENAME 	(20)
#define MAX_SIZE_TARGET_FILENAME 	(50)
#define USB_LOG_LENGTH 				(100)

PUBFUNC XSTATUS copy_xdebuglog2usb(void);

#endif


#ifdef XTVSER_USB_FILE_COPY_ENABLED_FROM_HDD


/*---------------------------------------------------------------------------*/
/* Dumping all the Xdebug logs to the USB stick if present */
/* Search for files from the HDD open each file and start collecting it and pass it to an
open file in the usb */
/* Step1: Creating a file in the USB Stick */
/*---------------------------------------------------------------------------*/

PUBFUNC XSTATUS copy_xdebuglog2usb(void)
{

    XDEBUG_DEFINE_FUNC(copy_xdebuglog2usb)

	unsigned int bytes_read;
#ifdef XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT
        SAM_STATUS  status;
#else
	XTVFSSTATUS status;
#endif
	int mntRetn = 0;
	int CopyLogCount = 0;			 /* 1 -> DBG_1.LOG onwards */

	char SrcFileName[MAX_SIZE_XDEBUG_FILENAME] = {'\0'};
	char TargetFileName[MAX_SIZE_TARGET_FILENAME] = {'\0'};

	int AbleToMount = 0;

	static const char USBMountPoint[] = XTVSER_CONFIG_USBCOPY_DEVICE;

#ifdef	XTVSER_USB_FILE_COPY_ENABLE_LED_WHILE_COPYING
	XLED_REQUEST	  led_request;
#endif					/*XTVSER_USB_FILE_COPY_ENABLE_LED_WHILE_COPYING*/

	XDEBUG_LOW_REPORT_0(0u, "Trying to mount USB to /mnt/flash directory");
	XDEBUG_LOW_REPORT_2(0u, "USBMountPoint = %s  XTVSER_CONFIG_USBCOPY_DEVICE = %s", USBMountPoint, XTVSER_CONFIG_USBCOPY_DEVICE);

	mntRetn = mount(USBMountPoint,"/mnt/flash/","vfat",MS_MGC_VAL,NULL);

	if (mntRetn == 0)
	{
		/* USB mount success*/
		AbleToMount = 1;
	}
	else
	{
		XDEBUG_ERROR_1(0u,"USB mount failed at location %s",USBMountPoint);
		return XSTATUS_ERROR;
	}


	/* Copy the D2D Logs -----------------*/
	if (AbleToMount == 1)
	{
		/* check if we can mount else we dont proceed @todo*/

#ifdef	XTVSER_USB_FILE_COPY_ENABLE_LED_WHILE_COPYING

		led_request.mode = E_XLED_OP_MODE_ON;
		led_request.led_id = XLED_ID_RECORD;
		XMW_LED_Request(led_request);
#endif								/*XTVSER_USB_FILE_COPY_ENABLE_LED_WHILE_COPYING*/

		while (CopyLogCount <= MAX_XDEBUG_FILES)
		{
#ifdef XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT
#ifdef ENABLE_LP64_SUPPORT
                        XLONG d_handle;
#else
                        samFileHandle d_handle;
#endif
#else
			xtvfsFile d_handle;
#endif
			char bufferitoa[10] = {'\0'};

			memset(SrcFileName,'\0',MAX_SIZE_XDEBUG_FILENAME -1);

			/* create new xdeug file names to check DBG_0.LOG, DBG_1.LOG .... DBG_50.LOG*/
			strcpy(SrcFileName,"DBG_");
			sprintf(bufferitoa, "%d", CopyLogCount);
			strcat(SrcFileName,bufferitoa);
			strcat(SrcFileName,".LOG");
			CopyLogCount++;

			/* try reading the log file */
#ifdef XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT
                        status = SAM_Open(XDEBUG_SAM_CLIENT_ID,SrcFileName,SAM_MODE_RD_ONLY,NULL,&d_handle);
			if (SAM_OK == status)
#else
			status = XFS_Open(SrcFileName,XFS_MODE_RD_ONLY,NULL,&d_handle);
			if (XTVFS_SUCCEED == status)
#endif
			{

				/* File is present */
				FILE *targetFile = NULL;
				unsigned int bytes_read_total = 0;
				static char buffer[XDBG_BUF_SIZE] = {'\0'};	// pradeepas: THIS is made as static for DBS 7335 as auto was resulting in stack corruption.
				/* create target file*/
				memset(TargetFileName,'\0',MAX_SIZE_TARGET_FILENAME -1);

				strcpy(TargetFileName,"/mnt/flash/");

				strcat(TargetFileName,SrcFileName);


#ifdef	XTVSER_USB_FILE_COPY_ENABLE_LED_WHILE_COPYING
				led_request.mode = E_XLED_OP_MODE_ON;
				led_request.led_id = XLED_ID_RECORD;
				XMW_LED_Request(led_request);
#endif
				if((targetFile = fopen(TargetFileName,"w")) == NULL)
				{
					XDEBUG_ERROR_1(0u,"Fopen failed for TargetFileName %s",TargetFileName);
#ifdef XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT
                                        SAM_Close(XDEBUG_SAM_CLIENT_ID,d_handle);
#else
					XTVFS_Close(d_handle);
#endif


#ifdef	XTVSER_USB_FILE_COPY_ENABLE_LED_WHILE_COPYING
					led_request.mode = E_XLED_OP_MODE_OFF;
					led_request.led_id = XLED_ID_RECORD;
					XMW_LED_Request(led_request);
#endif				/*XTVSER_USB_FILE_COPY_ENABLE_LED_WHILE_COPYING*/

					XDEBUG_LOW_REPORT_0(0u, "Trying to Unmount USB  from /mnt/flash");
					umount("/mnt/flash");/*Return value not checked.TODO*/

					return(XSTATUS_ERROR);
				}
#ifdef XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT
                               while((SAM_OK == SAM_Read(XDEBUG_SAM_CLIENT_ID, d_handle, buffer,XDBG_BUF_SIZE, &bytes_read)) && (bytes_read > 0))
#else
				while((bytes_read = XTVFS_Read(d_handle,buffer,XDBG_BUF_SIZE)) >0)
#endif
				{
					bytes_read_total += bytes_read;
					fwrite(buffer, 1, bytes_read, targetFile);
				}
				XDEBUG_LOW_REPORT_3(0,"Copied file from %s to %s of toal bytes = %d ",SrcFileName,TargetFileName,bytes_read_total);

				fclose(targetFile);


			}
			else
			{
				XDEBUG_LOW_REPORT_1(0,"Xdebug File %s not present to copy to USB \n",SrcFileName);
			}


#ifdef XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT
                       SAM_Close( XDEBUG_SAM_CLIENT_ID, d_handle);
#else
			XTVFS_Close(d_handle);
#endif
#ifdef	XTVSER_USB_FILE_COPY_ENABLE_LED_WHILE_COPYING
			led_request.mode = E_XLED_OP_MODE_OFF;
			led_request.led_id = XLED_ID_RECORD;
			XMW_LED_Request(led_request);
#endif

		}


#ifdef	XTVSER_USB_FILE_COPY_ENABLE_LED_WHILE_COPYING
		led_request.mode = E_XLED_OP_MODE_OFF;
		led_request.led_id = XLED_ID_RECORD;
		XMW_LED_Request(led_request);
#endif

#if 0   /* if the program needs to exit after copying */
		printf( " ++++ Exiting Application. Please restart (power OFF/ON) the STB with USB Plugged Out for normal scenario+++++ \r\n");
		umount("/mnt/flash");
		exit(0);
#endif

	XDEBUG_LOW_REPORT_0(0u, "USB Unmounted from /mnt/flash");
	umount("/mnt/flash"); /*Return value of umount to be checked*/

	XDEBUG_LOW_REPORT_0(0u, "USB COPY COMPLETED");


	}

	return XSTATUS_OK;

}//copy_xdebuglog




#endif // #ifdef XTVSER_USB_FILE_COPY_ENABLED_FROM_HDD


