/*****************************************************************************
*  Copyright (c) 2009  : NDS Ltd
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name         :  Fusion 1 (F1)
*  Task/Module Name     :  HDI to CDI Conversion Layer
*  File Name            :  shim_watermark.c
*  Author               :  vedhanayagamg
*  Originated           :  06/Aug/2013
*
******************************************************************************
*
*  Modification History  (Ref. CVS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:   vedhanayagamg $$Date:   06 08 2013   $*
******************************************************************************/
/*
CQ(s) Fixed:
------------
CQ=> ULive01738313 - Watermarking feature support - CI_0418_01
CQ=>ULive01946572 - Changes to call COREGetLocalTime() API in order to set the timestamp for watermarking- CI _ 445,446
*/
#include <stdio.h>
#include <sys/time.h>
#include <time.h>

#include "ucos.h"
#include "shim_debug.h"
#include "hdidebug.h"
#include "hditype.h"

#include "xtvtypes.h"
#include "hdivideo.h"
#include "hdishim_av.h"

#ifdef SHIM_CONFIG_FEATURE_WATERMARKING
#include "shim_decoder.h"
#include "watermarkingcontrol.h"
#include "watermarkingchannel.h"
#include "watermarking_tables.h"
#include "shim_watermark.h"
#include "shim_videodecoder.h"
#include "shim_audiodecoder.h"
#endif

#ifdef SHIM_ENABLE_XDEBUG_SUPPORT
#include "xdebug_ng.h"
#endif

#ifdef SHIM_ENABLE_XDEBUG_SUPPORT
XDEBUG_DEFINE_VAR(WATERMARKING_SHIM)
XDEBUG_DEFINE_FILE("shim_watermark.c", WATERMARKING_SHIM)
static const char *shim_ver = "WATERMARKING_SHIM 2.0";
SHIM_XDebugLog(watermarking,WATERMARKING_SHIM)
#endif


#ifdef SHIM_CONFIG_FEATURE_WATERMARKING
#ifndef SHIM_CONFIG_NUMBER_OF_WATERMARKING_GROUP
#define SHIM_CONFIG_NUMBER_OF_WATERMARKING_GROUP 				(1)
#endif /* SHIM_CONFIG_NUMBER_OF_WATERMARKING_GROUP */

//add the below in drvinit.h
#define WATERMARKING_DEVICE             	DRIVER_BASE"watermarking"
#define WATERMARKING_CONTROL_DEVICE     	"/control"
#define WATERMARKING_CHANNEL_DEVICE         "/channel"

/* Decoder devices */
#define WATERMARK_TARGET_DEVICE_AUDIO_DECODER_NAME  "audiodecoder"
#define WATERMARK_TARGET_DEVICE_VIDEO_DECODER_NAME  "videodecoder"


SHIM_WATERMARK_PAYLOAD gstPayloadForWatermarking;
WATERMARK_TARGET_DEVICE_TYPE gtargetDeviceType;

typedef struct _shim_watermarking_channel_connection{
	ConnectionName  connectionName;		/* the device name that a Watermark channel device can attached to */
}SHIM_WATERMARKING_CHANNEL_CONNECTION;

typedef struct _shim_watermarking_channel_info{
    int                 fd;				/* watermarking channel device fd */
	SHIM_WATERMARKING_CHANNEL_CONNECTION *pstChannelConnection;
	WATERMARK_TARGET_DEVICE_TYPE attachedTargetDeviceType;
	UBYTE  isDeviceAttached;
	UBYTE  attachedTargetDeviceNum;
}SHIM_WATERMARKING_CHANNEL_INFO;

typedef struct _shim_watermarking_control_info{
    int         fd;				/* watermarking control device fd */
    UBYTE   numChannels;		/* number of Watermark channel devices in this Watermarking device group */
    UBYTE   numTables;			/* number of tables supported by Watermark channel device in this Watermarking device group */
    UBYTE   numConnections;		/* number of possible target devices that each Watermark channel device in this group can attached to */
    ULONG  videoEncodedFormats;		/* indicates the encoded video formats supported by the devices in this watermarking group */
    ULONG  audioEncodedFormats;		/* indicates the encoded audio formats supported by the devices in this watermarking group */
    WatermarkingControlCapsEx 	capsEx;
    WatermarkingControlTableInfo  	*pstTable;
    SHIM_WATERMARKING_CHANNEL_INFO  *pstChannel;//WatermarkingChannelAttach
}SHIM_WATERMARKING_CONTROL_INFO;

static SHIM_WATERMARKING_CONTROL_INFO gWatermarkingControl[SHIM_CONFIG_NUMBER_OF_WATERMARKING_GROUP];

extern SHIM_DECODER_CONTEXT gSHIMDecoderContext[];
extern int COREGetLocalTime(struct tm *ansi_time);
static HDI_STATUS SHIM_WatermarkingGetCapability(UBYTE deviceNum);
static HDI_STATUS SHIM_WatermarkingFindChannel(DEVICE_NO decoder_no,
												WATERMARK_TARGET_DEVICE_TYPE targetDeviceType,
												UBYTE *controlDevNum,
												UBYTE *channelNum,
												UBYTE *connectionNum,
												UBYTE *strMatch);

static HDI_STATUS SHIM_WatermarkingFindAttachedChannel(DEVICE_NO decoder_no,
												WATERMARK_TARGET_DEVICE_TYPE targetDeviceType,
												UBYTE *controlDevNum,
												UBYTE *channelNum,
												UBYTE *connectionNum,
												UBYTE *isAttached);
static HDI_STATUS SHIM_WatermarkingStartStopControl(UBYTE deviceNum, UBYTE channelNum, BOOLEAN enabled);


HDI_STATUS SHIM_WatermarkingSetup(void)
{
	int deviceNum;
	char driver_path[NDS_MAX_DEV_LENGTH];

	WATERMARKING_DBG(COMPONENT_WATERMARKING,SHIM_LOG_INTERNAL_ENTRY,"NUMBER_OF_WATERMARKING_GROUP: %d", SHIM_CONFIG_NUMBER_OF_WATERMARKING_GROUP);

	for (deviceNum = 0; deviceNum < SHIM_CONFIG_NUMBER_OF_WATERMARKING_GROUP; deviceNum++)
	{
		gWatermarkingControl[deviceNum].fd	= -1;
		gWatermarkingControl[deviceNum].numChannels	= 0;
		gWatermarkingControl[deviceNum].numTables	= 0;
		gWatermarkingControl[deviceNum].numConnections	= 0;
		gWatermarkingControl[deviceNum].videoEncodedFormats	= 0;
		gWatermarkingControl[deviceNum].audioEncodedFormats	= 0;
		gWatermarkingControl[deviceNum].pstTable = NULL;
		gWatermarkingControl[deviceNum].pstChannel = NULL;

		sprintf(driver_path, "%s%u%s", WATERMARKING_DEVICE, deviceNum,WATERMARKING_CONTROL_DEVICE);
		gWatermarkingControl[deviceNum].fd = WATERMARKING_OPEN(driver_path, O_RDWR);

		if(gWatermarkingControl[deviceNum].fd == -1)
		{
			WATERMARKING_DBG(COMPONENT_WATERMARKING, SHIM_LOG_ERROR,
		                "open FAILED driver_path %s errno = %d", driver_path, errno);

			return NOT_OK;
		}

	    WATERMARKING_DBG(COMPONENT_WATERMARKING,SHIM_LOG_DEBUG_HIGH,"driver_path[%s] fd[%d]",driver_path,	gWatermarkingControl[deviceNum].fd);

	    if (SHIM_WatermarkingGetCapability(deviceNum) == NOT_OK)
		{
			WATERMARKING_DBG(COMPONENT_WATERMARKING, SHIM_LOG_ERROR,"GetCapability FAILED" );

			return NOT_OK;
		}
	}

#ifdef SHIM_CONFIG_WATERMARKING_TARGET_DEVICE_TYPE
    gtargetDeviceType = SHIM_CONFIG_WATERMARKING_TARGET_DEVICE_TYPE;
#else
    gtargetDeviceType = WATERMARK_TARGET_DEVICE_VIDEO;
#endif	/* !SHIM_CONFIG_WATERMARKING_TARGET_DEVICE_TYPE */

    gstPayloadForWatermarking.low = 0;
    gstPayloadForWatermarking.high = 0;

    WATERMARKING_DBG(COMPONENT_WATERMARKING,SHIM_LOG_INTERNAL_EXIT,"");
    return OK;
}

static HDI_STATUS SHIM_WatermarkingGetCapability(UBYTE deviceNum)
{
    char driver_path[NDS_MAX_DEV_LENGTH];
    HDI_STATUS HdiStatus=OK;
    uint32_t version;
    ULONG functionalityMask = 0;
    uint8_t tableCount, channelCount, connectionCount;
    WatermarkingControlTableInfo tableInfo;
    ConnectionName  connectionName;
    char device[NDS_MAX_DEV_LENGTH];
    char *strFound;
    int retVal;

    WATERMARKING_DBG(COMPONENT_WATERMARKING,SHIM_LOG_INTERNAL_ENTRY,"For deviceNum %d",deviceNum);

    do
    {
		retVal = WATERMARKING_IOCTL(gWatermarkingControl[deviceNum].fd,WATERMARKING_CONTROL_GET_CAPS_EX_VERSIONS,&version);
        if(retVal == -1)
        {
            WATERMARKING_DBG(COMPONENT_WATERMARKING,SHIM_LOG_ERROR,"*** WATERMARKING_CONTROL_GET_CAPS_EX_VERSIONS failed for deviceNum %d",deviceNum);
            close(gWatermarkingControl[deviceNum].fd);
            gWatermarkingControl[deviceNum].fd=-1;
            HdiStatus=NOT_OK;
            break;
        }

        WATERMARKING_DBG(COMPONENT_WATERMARKING,SHIM_LOG_DEBUG_HIGH," deviceNum %d supports capablity version=%d",deviceNum,version);

        if(version==WATERMARKING_CONTROL_CAP_V0)
        {
            gWatermarkingControl[deviceNum].capsEx.version=WATERMARKING_CONTROL_CAP_V0;
            gWatermarkingControl[deviceNum].capsEx.capabilitySize=sizeof(WatermarkingControlCapsV0);
        }
        else
        {
            WATERMARKING_DBG(COMPONENT_WATERMARKING,SHIM_LOG_ERROR,"Invalid capability version %#x for deviceNum=%d ",version,deviceNum );
            HdiStatus=NOT_OK;
            break;
        }

        gWatermarkingControl[deviceNum].capsEx.capability = malloc(gWatermarkingControl[deviceNum].capsEx.capabilitySize);

        if(!gWatermarkingControl[deviceNum].capsEx.capability)
        {
            WATERMARKING_DBG(COMPONENT_WATERMARKING,SHIM_LOG_ERROR,"***Failed to allocate memory for deviceNum %d to extract capabilities",deviceNum);
            HdiStatus=NOT_OK;
            break;
        }

		retVal =  WATERMARKING_IOCTL(gWatermarkingControl[deviceNum].fd,
            		WATERMARKING_CONTROL_GET_CAPS_EX,
            		&gWatermarkingControl[deviceNum].capsEx);

        if(retVal == -1)
        {
            WATERMARKING_DBG(COMPONENT_WATERMARKING,SHIM_LOG_DEBUG_HIGH,"***WATERMARKING_CONTROL_GET_CAPS_EX failed for deviceNum %d",deviceNum);
            HdiStatus=NOT_OK;
            break;
        }

        if(version==WATERMARKING_CONTROL_CAP_V0)
        {
            functionalityMask = ((WatermarkingControlCapsV0*)(gWatermarkingControl[deviceNum].capsEx.capability))->features;
            gWatermarkingControl[deviceNum].numChannels = ((WatermarkingControlCapsV0*)(gWatermarkingControl[deviceNum].capsEx.capability))->numChannels;
            gWatermarkingControl[deviceNum].numTables = ((WatermarkingControlCapsV0*)(gWatermarkingControl[deviceNum].capsEx.capability))->numTables;
            gWatermarkingControl[deviceNum].numConnections = ((WatermarkingControlCapsV0*)(gWatermarkingControl[deviceNum].capsEx.capability))->numConnections;
            gWatermarkingControl[deviceNum].videoEncodedFormats = ((WatermarkingControlCapsV0*)(gWatermarkingControl[deviceNum].capsEx.capability))->videoEncodedFormats;
            gWatermarkingControl[deviceNum].audioEncodedFormats = ((WatermarkingControlCapsV0*)(gWatermarkingControl[deviceNum].capsEx.capability))->audioEncodedFormats;
        }

        WATERMARKING_DBG(COMPONENT_WATERMARKING,SHIM_LOG_DEBUG_HIGH,
            		"features=0x%x, numChannels= 0x%x numTables=%d numConnections:%d videoEncodedFormats:%d audioEncodedFormats:%d",
                    functionalityMask,
                    gWatermarkingControl[deviceNum].numChannels,
                    gWatermarkingControl[deviceNum].numTables,
                    gWatermarkingControl[deviceNum].numConnections,
                    gWatermarkingControl[deviceNum].videoEncodedFormats,
                    gWatermarkingControl[deviceNum].audioEncodedFormats);

	gWatermarkingControl[deviceNum].pstChannel =
        			(SHIM_WATERMARKING_CHANNEL_INFO*) malloc (gWatermarkingControl[deviceNum].numChannels * sizeof(SHIM_WATERMARKING_CHANNEL_INFO));

	if (gWatermarkingControl[deviceNum].pstChannel == NULL)
       {
	        WATERMARKING_DBG(COMPONENT_WATERMARKING,SHIM_LOG_FATAL,
	            		"no memory! size needed[%d]", (gWatermarkingControl[deviceNum].numChannels * sizeof(SHIM_WATERMARKING_CHANNEL_INFO)));
       }

	gWatermarkingControl[deviceNum].pstTable =
        			(WatermarkingControlTableInfo*) malloc (gWatermarkingControl[deviceNum].numTables * sizeof(WatermarkingControlTableInfo));

	if (gWatermarkingControl[deviceNum].pstTable == NULL)
       {
	        WATERMARKING_DBG(COMPONENT_WATERMARKING,SHIM_LOG_FATAL,
	            		"no memory! size needed[%d]", (gWatermarkingControl[deviceNum].numTables * sizeof(WatermarkingControlTableInfo)));
       }

       WATERMARKING_DBG(COMPONENT_WATERMARKING,SHIM_LOG_DEBUG_HIGH,"memory allocated for channels and tables");

	for(tableCount = 0; tableCount < gWatermarkingControl[deviceNum].numTables; tableCount++ )
	{
		tableInfo.tableIndex 	= tableCount;

		retVal = WATERMARKING_IOCTL(gWatermarkingControl[deviceNum].fd,
	            		WATERMARKING_CONTROL_GET_TABLE_INFORMATION, /* CDI doc has WATERMARKING_CONTROL_GET_TABLE_INFO */
	            		&tableInfo);
		if(retVal == -1)
		{
			WATERMARKING_DBG(COMPONENT_WATERMARKING,SHIM_LOG_ERROR,"***WATERMARKING_CONTROL_GET_TABLE_INFORMATION failed");
			HdiStatus=NOT_OK;
			break;
		}

		gWatermarkingControl[deviceNum].pstTable[tableCount].tableIndex  = tableInfo.tableIndex;
		gWatermarkingControl[deviceNum].pstTable[tableCount].tableTypeID = tableInfo.tableTypeID; /* WATERMARKING_TABLETYPE_PAYLOAD or WATERMARKING_TABLETYPE_TIMESTAMP */
		gWatermarkingControl[deviceNum].pstTable[tableCount].size 	= tableInfo.size;

       	WATERMARKING_DBG(COMPONENT_WATERMARKING,SHIM_LOG_DEBUG_HIGH,"table info: index[%d] type[%d] size[%d]",
			tableInfo.tableIndex,
			tableInfo.tableTypeID,
			tableInfo.size);
	}

	for(channelCount = 0; channelCount < gWatermarkingControl[deviceNum].numChannels; channelCount++ )
	{
		gWatermarkingControl[deviceNum].pstChannel[channelCount].isDeviceAttached = FALSE;
		gWatermarkingControl[deviceNum].pstChannel[channelCount].attachedTargetDeviceType	= WATERMARK_TARGET_DEVICE_NONE;
	}

	for(channelCount = 0; channelCount < gWatermarkingControl[deviceNum].numChannels; channelCount++ )
	{
		sprintf(driver_path, "%s%u%s", WATERMARKING_DEVICE, deviceNum,WATERMARKING_CHANNEL_DEVICE);

		gWatermarkingControl[deviceNum].pstChannel[channelCount].fd = WATERMARKING_OPEN(driver_path, O_RDWR);

		if(gWatermarkingControl[deviceNum].pstChannel[channelCount].fd == -1)
		{
			WATERMARKING_DBG(COMPONENT_WATERMARKING, SHIM_LOG_ERROR,
		                "open FAILED driver_path %s errno = %d", driver_path, errno);

			return NOT_OK;
		}

		WATERMARKING_DBG(COMPONENT_WATERMARKING, SHIM_LOG_DEBUG_HIGH,"deviceNum:%d channelCount:%d fd[%d]",
			deviceNum, channelCount, gWatermarkingControl[deviceNum].pstChannel[channelCount].fd);

		gWatermarkingControl[deviceNum].pstChannel[channelCount].pstChannelConnection =
			(SHIM_WATERMARKING_CHANNEL_CONNECTION*) malloc (gWatermarkingControl[deviceNum].numConnections * sizeof(SHIM_WATERMARKING_CHANNEL_CONNECTION));

		if (gWatermarkingControl[deviceNum].pstChannel[channelCount].pstChannelConnection == NULL)
	       {
		        WATERMARKING_DBG(COMPONENT_WATERMARKING,SHIM_LOG_FATAL,
		           "no memory! size needed[%d]", (gWatermarkingControl[deviceNum].numConnections * sizeof(SHIM_WATERMARKING_CHANNEL_CONNECTION)));
	       }

		for(connectionCount = 0; connectionCount < gWatermarkingControl[deviceNum].numConnections; connectionCount++ )
		{
			connectionName.device.length = NDS_MAX_DEV_LENGTH;
			connectionName.device.name = device;
	        connectionName.connectionIndex = connectionCount;

			retVal = WATERMARKING_IOCTL(gWatermarkingControl[deviceNum].fd,
		            		WATERMARKING_CONTROL_GET_CONNECTION_NAME,
		            		&connectionName);

		        if(retVal == -1)
		        {
		            WATERMARKING_DBG(COMPONENT_WATERMARKING,SHIM_LOG_DEBUG_HIGH,"***WATERMARKING_CONTROL_GET_CONNECTION_NAME failed for deviceNum %d",deviceNum);
		            HdiStatus=NOT_OK;
		            break;
		        }

			gWatermarkingControl[deviceNum].pstChannel[channelCount].pstChannelConnection[connectionCount].connectionName.device.name = (char*) malloc (NDS_MAX_DEV_LENGTH);

			if (gWatermarkingControl[deviceNum].pstChannel[channelCount].pstChannelConnection[connectionCount].connectionName.device.name == NULL)
		       {
			        WATERMARKING_DBG(COMPONENT_WATERMARKING,SHIM_LOG_FATAL,
			            		"no memory! size needed[%d]", NDS_MAX_DEV_LENGTH);
		       }

			memcpy(
				gWatermarkingControl[deviceNum].pstChannel[channelCount].pstChannelConnection[connectionCount].connectionName.device.name,
				connectionName.device.name,
				connectionName.device.length);

	       	WATERMARKING_DBG(COMPONENT_WATERMARKING,SHIM_LOG_DEBUG_HIGH,"connectionName:[%s] [%s][%d]",
				gWatermarkingControl[deviceNum].pstChannel[channelCount].pstChannelConnection[connectionCount].connectionName.device.name,
				connectionName.device.name,
				connectionName.device.length);

			strFound = strstr(gWatermarkingControl[deviceNum].pstChannel[channelCount].pstChannelConnection[connectionCount].connectionName.device.name,WATERMARK_TARGET_DEVICE_VIDEO_DECODER_NAME);

	        if (strFound == NULL)
			{
				strFound = strstr(gWatermarkingControl[deviceNum].pstChannel[channelCount].pstChannelConnection[connectionCount].connectionName.device.name, WATERMARK_TARGET_DEVICE_AUDIO_DECODER_NAME);

		        if (strFound == NULL)
				{
					WATERMARKING_DBG(COMPONENT_WATERMARKING,SHIM_LOG_ERROR,"channel connection is invalid");
				}
	            else
				{
	       			WATERMARKING_DBG(COMPONENT_WATERMARKING,SHIM_LOG_DEBUG_HIGH,"channel connection is audio decoder");
				}
			}
			else
			{
	       		WATERMARKING_DBG(COMPONENT_WATERMARKING,SHIM_LOG_DEBUG_HIGH,"channel connection is video decoder");
			}

			gWatermarkingControl[deviceNum].pstChannel[channelCount].pstChannelConnection[connectionCount].connectionName.device.length=connectionName.device.length;
		}
	}
    }while(FALSE);

    WATERMARKING_DBG(COMPONENT_WATERMARKING,SHIM_LOG_INTERNAL_EXIT,"HdiStatus=%u",HdiStatus);
    return HdiStatus;
}

static HDI_STATUS SHIM_WatermarkingFindChannel(DEVICE_NO decoder_no,
												WATERMARK_TARGET_DEVICE_TYPE targetDeviceType,
												UBYTE *controlDevNum,
												UBYTE *channelNum,
												UBYTE *connectionNum,
												UBYTE *strMatch)
{
	char decoderName[NDS_MAX_DEV_LENGTH];
	UBYTE deviceNum;
    UBYTE channelCount, connectionCount;
    char *strFound;
	HDI_STATUS HdiStatus=NOT_OK;

	WATERMARKING_DBG(COMPONENT_WATERMARKING,SHIM_LOG_INTERNAL_ENTRY,"AV decoder_no: %d targetDeviceType[%d]", decoder_no, targetDeviceType);

	switch(targetDeviceType)
	{
		case WATERMARK_TARGET_DEVICE_VIDEO:
			sprintf(decoderName, "%s%lu", WATERMARK_TARGET_DEVICE_VIDEO_DECODER_NAME, decoder_no);
			break;

		case WATERMARK_TARGET_DEVICE_AUDIO:
			sprintf(decoderName, "%s%lu", WATERMARK_TARGET_DEVICE_AUDIO_DECODER_NAME, decoder_no);
			break;

        default:
            WATERMARKING_DBG(COMPONENT_WATERMARKING,SHIM_LOG_ERROR,"channel device not found");
            return NOT_OK;
	}

	for (deviceNum = 0; deviceNum < SHIM_CONFIG_NUMBER_OF_WATERMARKING_GROUP; deviceNum++)
	{
		for(channelCount = 0; channelCount < gWatermarkingControl[deviceNum].numChannels; channelCount++)
		{
			if(gWatermarkingControl[deviceNum].pstChannel[channelCount].isDeviceAttached == TRUE)
			{
				WATERMARKING_DBG(COMPONENT_WATERMARKING,SHIM_LOG_ERROR,"channel is already attached! deviceNum[%d] channelNum[%d]", deviceNum, channelCount);
				continue;
			}

			for(connectionCount = 0; connectionCount < gWatermarkingControl[deviceNum].numConnections; connectionCount++)
			{
				strFound = strstr(gWatermarkingControl[deviceNum].pstChannel[channelCount].pstChannelConnection[connectionCount].connectionName.device.name, decoderName);

				if (strFound != NULL)
				{
					*controlDevNum = deviceNum;
					*channelNum = channelCount;
					*connectionNum = connectionCount;
					*strMatch = TRUE;

					WATERMARKING_DBG(COMPONENT_WATERMARKING,SHIM_LOG_DEBUG_HIGH,"controlDevNum[%d] channelNum[%d] connectionNum[%d] strMatch[%d]", *controlDevNum,*channelNum,*connectionNum,*strMatch);

					HdiStatus=OK;
					break;
				}
			}
		}
	}

	if(HdiStatus != OK)
	{
		*strMatch = FALSE;
	}

	WATERMARKING_DBG(COMPONENT_WATERMARKING,SHIM_LOG_INTERNAL_EXIT,"Status:%d", HdiStatus);

	return HdiStatus;
}


void SHIM_WatermarkingAttachTarget(DEVICE_NO decoder_no,
										WATERMARK_TARGET_DEVICE_TYPE targetDeviceType,
										USHORT esPid,
										ULONG  encodedFormats)
{
	char device[NDS_MAX_DEV_LENGTH];
	UBYTE deviceNum;
	UBYTE channelNum;
	UBYTE connectionNum;
	UBYTE connectionDeviceFound;
	WatermarkingChannelAttach attachTarget;
	int retVal;

	HDI_STATUS HdiStatus=OK;

	WATERMARKING_DBG(COMPONENT_WATERMARKING,SHIM_LOG_INTERNAL_ENTRY,"AV decoder_no: %d encodedFormats[%d]", decoder_no, encodedFormats);

	attachTarget.device.length = NDS_MAX_DEV_LENGTH;
	attachTarget.device.name = device;

 	HdiStatus = SHIM_WatermarkingFindChannel(decoder_no,
									targetDeviceType,
									&deviceNum,
									&channelNum,
									&connectionNum,
									&connectionDeviceFound);

    if (HdiStatus == OK && connectionDeviceFound == TRUE)
	{
		if ( (gWatermarkingControl[deviceNum].videoEncodedFormats & encodedFormats) == 0 )
		{
	        	WATERMARKING_DBG(COMPONENT_WATERMARKING,SHIM_LOG_WARNING,"channel device not supporting encoded format[%d]",encodedFormats);
		}

		switch(targetDeviceType)
		{
			case WATERMARK_TARGET_DEVICE_VIDEO:
				WATERMARKING_DBG(COMPONENT_WATERMARKING,SHIM_LOG_DEBUG_HIGH,"target device :VIDEO"); //gVideoDecoder[decoder_no].devName
	            attachTarget.tpid = (uint32_t)esPid;
	            attachTarget.encodedFormat = (uint32_t)encodedFormats;
				break;

			case WATERMARK_TARGET_DEVICE_AUDIO:
				WATERMARKING_DBG(COMPONENT_WATERMARKING,SHIM_LOG_DEBUG_HIGH,"target device :AUDIO"); //gAudioDecoder[decoder_no].devName
	            attachTarget.tpid = (uint32_t)esPid;
	            attachTarget.encodedFormat = (uint32_t)encodedFormats;
				break;

			default:
				WATERMARKING_DBG(COMPONENT_WATERMARKING,SHIM_LOG_ERROR,"target device invalid");
				 return;
		}

		memcpy(
			attachTarget.device.name,
			gWatermarkingControl[deviceNum].pstChannel[channelNum].pstChannelConnection[connectionNum].connectionName.device.name,
			gWatermarkingControl[deviceNum].pstChannel[channelNum].pstChannelConnection[connectionNum].connectionName.device.length);

		attachTarget.device.length = gWatermarkingControl[deviceNum].pstChannel[channelNum].pstChannelConnection[connectionNum].connectionName.device.length;

		WATERMARKING_DBG(COMPONENT_WATERMARKING,SHIM_LOG_ERROR,"target device :%s[%d] fd[%d]",
			attachTarget.device.name,
			attachTarget.device.length,
			gWatermarkingControl[deviceNum].pstChannel[channelNum].fd);

		  retVal = WATERMARKING_IOCTL(gWatermarkingControl[deviceNum].pstChannel[channelNum].fd,
	            		WATERMARKING_CHANNEL_ATTACH_TARGET,
	            		&attachTarget);

		if(retVal ==-1)
	       {
	        WATERMARKING_DBG(COMPONENT_WATERMARKING,SHIM_LOG_ERROR,"***WATERMARKING_CHANNEL_ATTACH_TARGET failed");
			HdiStatus=NOT_OK;
		}
		else
		{
			gWatermarkingControl[deviceNum].pstChannel[channelNum].isDeviceAttached = TRUE;
			gWatermarkingControl[deviceNum].pstChannel[channelNum].attachedTargetDeviceType	= targetDeviceType;
			gWatermarkingControl[deviceNum].pstChannel[channelNum].attachedTargetDeviceNum	= decoder_no;
		}
	}
	else
	{
		WATERMARKING_DBG(COMPONENT_WATERMARKING,SHIM_LOG_ERROR,"channel device not found");
		return;
	}

    WATERMARKING_DBG(COMPONENT_WATERMARKING,SHIM_LOG_INTERNAL_EXIT,"Status:%d", HdiStatus);
    return;
}

static HDI_STATUS SHIM_WatermarkingFindAttachedChannel(DEVICE_NO decoder_no,
												WATERMARK_TARGET_DEVICE_TYPE targetDeviceType,
												UBYTE *controlDevNum,
												UBYTE *channelNum,
												UBYTE *connectionNum,
												UBYTE *strMatch)
{
	char decoderName[NDS_MAX_DEV_LENGTH];
	UBYTE deviceNum;
    UBYTE channelCount, connectionCount;
    char *strFound;
	HDI_STATUS HdiStatus=NOT_OK;

	WATERMARKING_DBG(COMPONENT_WATERMARKING,SHIM_LOG_INTERNAL_ENTRY,"AV decoder_no: %d targetDeviceType[%d]", decoder_no, targetDeviceType);

	switch(targetDeviceType)
	{
		case WATERMARK_TARGET_DEVICE_VIDEO:
			sprintf(decoderName, "%s%lu", WATERMARK_TARGET_DEVICE_VIDEO_DECODER_NAME, decoder_no);
			break;

		case WATERMARK_TARGET_DEVICE_AUDIO:
			sprintf(decoderName, "%s%lu", WATERMARK_TARGET_DEVICE_AUDIO_DECODER_NAME, decoder_no);
			break;
		default:
			WATERMARKING_DBG(COMPONENT_WATERMARKING,SHIM_LOG_ERROR,"channel device not found");
			return HdiStatus;
	}

	for (deviceNum = 0; deviceNum < SHIM_CONFIG_NUMBER_OF_WATERMARKING_GROUP; deviceNum++)
	{
		for(channelCount = 0; channelCount < gWatermarkingControl[deviceNum].numChannels; channelCount++)
		{
			if( gWatermarkingControl[deviceNum].pstChannel
				&& gWatermarkingControl[deviceNum].pstChannel[channelCount].isDeviceAttached == TRUE
				&& gWatermarkingControl[deviceNum].pstChannel[channelCount].attachedTargetDeviceType == targetDeviceType
				&& gWatermarkingControl[deviceNum].pstChannel[channelCount].attachedTargetDeviceNum == decoder_no)
			{
				for(connectionCount = 0; connectionCount < gWatermarkingControl[deviceNum].numConnections; connectionCount++)
				{
					strFound = strstr(gWatermarkingControl[deviceNum].pstChannel[channelCount].pstChannelConnection[connectionCount].connectionName.device.name, decoderName);

					if (strFound != NULL)
					{
						*controlDevNum = deviceNum;
						*channelNum = channelCount;
						*connectionNum = connectionCount;
						*strMatch = TRUE;

						WATERMARKING_DBG(COMPONENT_WATERMARKING,SHIM_LOG_DEBUG_HIGH,"controlDevNum[%d] channelNum[%d] connectionNum[%d] strMatch[%d]", *controlDevNum,*channelNum,*connectionNum, *strMatch);

						HdiStatus=OK;
						break;
					}
				}
			}
			else
			{
				continue;
			}
		}
	}

	if(HdiStatus != OK)
	{
		*strMatch = FALSE;
	}

	WATERMARKING_DBG(COMPONENT_WATERMARKING,SHIM_LOG_INTERNAL_EXIT,"Status:%d", HdiStatus);
	return HdiStatus;
}

void SHIM_WatermarkingDetachTarget(DEVICE_NO decoder_no, WATERMARK_TARGET_DEVICE_TYPE targetDeviceType)
{
	UBYTE deviceNum;
	UBYTE channelNum;
	UBYTE connectionNum;
	UBYTE connectionDeviceFound;
	HDI_STATUS HdiStatus=OK;
	int retVal;

    WATERMARKING_DBG(COMPONENT_WATERMARKING,SHIM_LOG_INTERNAL_ENTRY,"AV decoder_no: %d", decoder_no);

 	HdiStatus = SHIM_WatermarkingFindAttachedChannel(decoder_no,
									targetDeviceType,
									&deviceNum,
									&channelNum,
									&connectionNum,
									&connectionDeviceFound);

    if (HdiStatus == OK && connectionDeviceFound == TRUE)
	{
		retVal = WATERMARKING_IOCTL(gWatermarkingControl[deviceNum].pstChannel[channelNum].fd,
								WATERMARKING_CHANNEL_DETACH_TARGET,
								NULL);
		if(retVal ==-1)
		{
			WATERMARKING_DBG(COMPONENT_WATERMARKING,SHIM_LOG_ERROR,"***WATERMARKING_CHANNEL_DETACH_TARGET failed for deviceNum %d",deviceNum);
			return;
		}
		gWatermarkingControl[deviceNum].pstChannel[channelNum].isDeviceAttached = FALSE;
	}
	else
	{
		WATERMARKING_DBG(COMPONENT_WATERMARKING,SHIM_LOG_ERROR,"channel device not found");
		return;
	}

    WATERMARKING_DBG(COMPONENT_WATERMARKING,SHIM_LOG_INTERNAL_EXIT,"Status:%d", HdiStatus);
	return;
}


HDI_STATUS SHIM_WatermarkingStartStopControl(UBYTE deviceNum, UBYTE channelNum, BOOLEAN enabled)
{
	WatermarkingChannelWriteTable tableInfo;
	Table01WatermarkPayload payload;
	Table02WatermarkTimestamp timeStamp;

//	time_t rawtime;
//	struct tm * ptm;
    struct tm  ptm_core;
	int retVal;

    WATERMARKING_DBG(COMPONENT_WATERMARKING,SHIM_LOG_INTERNAL_ENTRY,"AV decoder_no: %d", deviceNum);

	if((gWatermarkingControl[deviceNum].pstChannel[channelNum].fd == -1)
		||(FALSE == gWatermarkingControl[deviceNum].pstChannel[channelNum].isDeviceAttached) )
	{
		WATERMARKING_DBG(COMPONENT_WATERMARKING,SHIM_LOG_ERROR,"device not present! fd[%d] isDeviceAttached[%d]",
			gWatermarkingControl[deviceNum].pstChannel[channelNum].fd,
			gWatermarkingControl[deviceNum].pstChannel[channelNum].isDeviceAttached);

		return NOT_OK;
	}

	if(enabled == TRUE)
	{
		if(gstPayloadForWatermarking.low == 0
			&& gstPayloadForWatermarking.high == 0)
		{
			WATERMARKING_DBG(COMPONENT_WATERMARKING,SHIM_LOG_ERROR,"payload not set!hence applying only timestamp as a payload");
		}
		else
		{
			payload.high = (uint8_t ) gstPayloadForWatermarking.high;
			payload.low  = (uint32_t) gstPayloadForWatermarking.low;

			tableInfo.tableTypeID = WATERMARKING_TABLETYPE_PAYLOAD;
			tableInfo.size = sizeof(Table01WatermarkPayload);
			tableInfo.buffer = &payload;

			retVal = WATERMARKING_IOCTL(gWatermarkingControl[deviceNum].pstChannel[channelNum].fd,
					WATERMARKING_CHANNEL_WRITE_TABLE,
					&tableInfo);
			WATERMARKING_DBG(COMPONENT_WATERMARKING,SHIM_LOG_DEBUG_HIGH,"***ioctl WATERMARKING_CHANNEL_WRITE_TABLE for payload");
			if(retVal ==-1)
			{
				WATERMARKING_DBG(COMPONENT_WATERMARKING,SHIM_LOG_ERROR,
					"***WATERMARKING_CHANNEL_WRITE_TABLE :WATERMARKING_TABLETYPE_PAYLOAD failed for deviceNum %d",deviceNum);
				return NOT_OK;
			}
		}

        COREGetLocalTime(&ptm_core);
        if(ptm_core.tm_year == 0)
        {
			timeStamp.timestamp = 0;
		}
		else
		{
        	timeStamp.timestamp = mktime(&ptm_core);
		}
        WATERMARKING_DBG(COMPONENT_WATERMARKING,SHIM_LOG_DEBUG_HIGH,"DATE:  %02d: %02d: %04d\t", ptm_core.tm_mday, ptm_core.tm_mon, ptm_core.tm_year+1900);
        WATERMARKING_DBG(COMPONENT_WATERMARKING,SHIM_LOG_DEBUG_HIGH,"TIME: %02d: %02d: %02d\n", ptm_core.tm_hour, ptm_core.tm_min, ptm_core.tm_sec);
        WATERMARKING_DBG(COMPONENT_WATERMARKING,SHIM_LOG_DEBUG_HIGH,"Timestamp: %x\n", timeStamp.timestamp);
        //time ( &rawtime );
        //timeStamp.timestamp = mktime(ptm);

		tableInfo.tableTypeID = WATERMARKING_TABLETYPE_TIMESTAMP;
		tableInfo.size = sizeof(Table02WatermarkTimestamp);
		tableInfo.buffer = &timeStamp;

		retVal = WATERMARKING_IOCTL(gWatermarkingControl[deviceNum].pstChannel[channelNum].fd,
				WATERMARKING_CHANNEL_WRITE_TABLE,
				&tableInfo);
		WATERMARKING_DBG(COMPONENT_WATERMARKING,SHIM_LOG_DEBUG_HIGH,"***ioctl WATERMARKING_CHANNEL_WRITE_TABLE for timestamp");
		if(retVal == -1)
		{
			WATERMARKING_DBG(COMPONENT_WATERMARKING,SHIM_LOG_ERROR,
				"***WATERMARKING_CHANNEL_WRITE_TABLE : WATERMARKING_TABLETYPE_TIMESTAMP failed for deviceNum %d",deviceNum);
			return NOT_OK;
		}

		retVal = WATERMARKING_IOCTL(gWatermarkingControl[deviceNum].pstChannel[channelNum].fd,WATERMARKING_CHANNEL_START,NULL);
		if(retVal ==-1)
		{
			WATERMARKING_DBG(COMPONENT_WATERMARKING,SHIM_LOG_ERROR,"***WATERMARKING_CHANNEL_START failed ");
			return NOT_OK;
		}
	}
	else
	{
		retVal = WATERMARKING_IOCTL(gWatermarkingControl[deviceNum].pstChannel[channelNum].fd,WATERMARKING_CHANNEL_STOP,NULL);
		if(retVal ==-1)
		{
			WATERMARKING_DBG(COMPONENT_WATERMARKING,SHIM_LOG_ERROR,"***WATERMARKING_CHANNEL_STOP failed");
			return NOT_OK;
		}
	}

    	WATERMARKING_DBG(COMPONENT_WATERMARKING,SHIM_LOG_INTERNAL_EXIT,"");
	return OK;
}
#endif /* FEATURE_CIVOLUTION_WATERMARKING_SUPPORT */

/******************************************************************************
* Function:     HDISHIM_EnableWatermarkingContent
* Parameters :
 *              decoder - [In] Identifies the logical decoder number.
*               enabled - [In] indicates whether or not the watermarking content shall be enabled
* Returns:      HDI_STATUS
*               OK/NOT_OK/FEATURE_NOT_SUPPORTED/PARAMETER_ERROR
* Description:  This function allows to control whether or not the watermarking content shall be enabled
 ******************************************************************************/
HDI_STATUS HDISHIM_EnableWatermarkingContent(DEVICE_NO decoder, BOOLEAN enabled)
{
	HDI_STATUS retVal = OK;

    WATERMARKING_DBG(COMPONENT_WATERMARKING,SHIM_LOG_INTERFACE_ENTRY,"decoder[%d] enabled[%d]", decoder,enabled);

#ifdef SHIM_CONFIG_FEATURE_WATERMARKING
	DEVICE_NO tmpVideoDecoder, tmpAudioDecoder,decoder_no;
	UBYTE deviceNum;
	UBYTE channelNum;
	UBYTE connectionNum;
	UBYTE connectionDeviceFound;

	if (!IS_VALID_LOGICAL_DECODER(decoder))
	{
		WATERMARKING_DBG(COMPONENT_WATERMARKING,SHIM_LOG_ERROR,"Invalid decoder id passed %d",(int)decoder);
		return PARAMETER_ERROR;
	}

	tmpVideoDecoder	= gSHIMDecoderContext[decoder].decoderContext.VideoDecoderNr;
	tmpAudioDecoder	= gSHIMDecoderContext[decoder].decoderContext.AudioDecoderNr;

	if (gtargetDeviceType == WATERMARK_TARGET_DEVICE_AUDIO_VIDEO)
	{
 		retVal = SHIM_WatermarkingFindAttachedChannel(tmpVideoDecoder,
									 WATERMARK_TARGET_DEVICE_VIDEO,
									&deviceNum,
									&channelNum,
									&connectionNum,
									&connectionDeviceFound);

		if(retVal != OK)
		{
            		WATERMARKING_DBG(COMPONENT_WATERMARKING,SHIM_LOG_ERROR,"target device should be attached before");
			return NOT_OK;
		}

		retVal = SHIM_WatermarkingStartStopControl(deviceNum, channelNum, enabled);

		if(retVal != OK)
		{
			WATERMARKING_DBG(COMPONENT_WATERMARKING,SHIM_LOG_ERROR,"SHIM_WatermarkingStartStopControl failed");
			return NOT_OK;
		}

 		retVal = SHIM_WatermarkingFindAttachedChannel(tmpAudioDecoder,
									 WATERMARK_TARGET_DEVICE_AUDIO,
									&deviceNum,
									&channelNum,
									&connectionNum,
									&connectionDeviceFound);

		if(retVal != OK)
		{
            		WATERMARKING_DBG(COMPONENT_WATERMARKING,SHIM_LOG_ERROR,"target device should be attached before");
			return NOT_OK;
		}

		retVal = SHIM_WatermarkingStartStopControl(deviceNum, channelNum, enabled);

		if(retVal != OK)
		{
			WATERMARKING_DBG(COMPONENT_WATERMARKING,SHIM_LOG_ERROR,"SHIM_WatermarkingStartStopControl failed");
			return NOT_OK;
		}
	}
	else
	{
		if(gtargetDeviceType == WATERMARK_TARGET_DEVICE_AUDIO)
		{
			decoder_no = tmpAudioDecoder;
		}
		else if (gtargetDeviceType == WATERMARK_TARGET_DEVICE_VIDEO)
		{
			decoder_no = tmpVideoDecoder;
		}
		else
		{
			WATERMARKING_DBG(COMPONENT_WATERMARKING,SHIM_LOG_ERROR,"channel device not found");
			return NOT_OK;
		}

 		retVal = SHIM_WatermarkingFindAttachedChannel(decoder_no,
									 gtargetDeviceType,
									&deviceNum,
									&channelNum,
									&connectionNum,
									&connectionDeviceFound);

		if(retVal != OK)
		{
            		WATERMARKING_DBG(COMPONENT_WATERMARKING,SHIM_LOG_ERROR,"target device should be attached before");
			return NOT_OK;
		}

		retVal = SHIM_WatermarkingStartStopControl(deviceNum, channelNum, enabled);
		if(retVal != OK)
		{
			WATERMARKING_DBG(COMPONENT_WATERMARKING,SHIM_LOG_ERROR,"SHIM_WatermarkingStartStopControl failed");
			return NOT_OK;
		}
	}
#else
	retVal = FEATURE_NOT_SUPPORTED;
#endif /* SHIM_CONFIG_FEATURE_WATERMARKING */

    	WATERMARKING_DBG(COMPONENT_WATERMARKING,SHIM_LOG_INTERFACE_EXIT,"status: %d", retVal);
	return retVal;
}

/*******************************************************************************
*
* Function Name : HDISHIM_SetWatermarkingPayload
* Description   : This function allows to set the smartcard id. SHIM will take this as a payload for watermarking.
* Parameters    : pstPayload: [In] SmartCard id to set as payload for watermarking
* Returns:       HDI_STATUS
*                OK/NOT_OK
******************************************************************************/
HDI_STATUS HDISHIM_SetWatermarkingPayload(SHIM_WATERMARK_PAYLOAD* pstPayload)
{
	HDI_STATUS retVal = OK;
    	WATERMARKING_DBG(COMPONENT_WATERMARKING,SHIM_LOG_INTERFACE_ENTRY,"");

#ifdef SHIM_CONFIG_FEATURE_WATERMARKING
	if(pstPayload == NULL)
	{
		retVal = PARAMETER_ERROR;
	}
	else
	{
		gstPayloadForWatermarking.low = pstPayload->low;
		gstPayloadForWatermarking.high = pstPayload->high;
	}
#else
	retVal = FEATURE_NOT_SUPPORTED;
#endif /* SHIM_CONFIG_FEATURE_WATERMARKING */

    WATERMARKING_DBG(COMPONENT_WATERMARKING,SHIM_LOG_INTERFACE_EXIT,"status: %d", retVal);
	return retVal;
}
