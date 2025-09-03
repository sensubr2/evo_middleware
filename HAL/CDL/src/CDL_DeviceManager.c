/********
*********************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  Description:
  ~~~~~~~~~~~~
  

  =======================================
\*****************************************************************************/

#include <stdio.h>
#include <string.h>

#include "CDL_Debug.h"
#include "CDL_DeviceManager.h"
#include "CDL_cdiCommon.h"
#include "CDL_DeviceString.c"


/* Data base */
typedef struct DeviceInfo_
{
	int device_type;
	int handle;
	int master_id;
	int id;
	int status;
	int isInConnection;
	char device_string[CDL_MAX_DEVICE_ENTRY];
}DeviceInfo;

typedef struct CONNECTION_
{
	int con;
	int connection_type;
	int num_of_devices;
	int use_device_entry[25];
}CONNECTION;

#define CDL_MAX_DEVICE_TABLE 200

static int			active_rec=0;
static int			media_connection_idx = 0;
static CONNECTION	connection[MAX_MEDIA_CONNECTION];
static DeviceInfo	device_table[CDL_MAX_DEVICE_TABLE];

static int CDL_PrepareDevices_Live(int MediaConnection);
static int CDL_PrepareDevices_Record(int MediaConnection);
static int CDL_PrepareDevices_Playback(int MediaConnection);
static int CDL_find_connection_idx(int con_handle);
static int CDL_SetDeviceEntry(int mediaConnection,int CDL_DeviceType,int *entry);
static int CDL_SetDeviceEntry_str(int mediaConnection,char* CDL_DeviceString,int *entry);
static int CDL_SetDeviceState(int mediaConnection,int CDL_DeviceType,int status,int handle,int id);
static int CDL_Get_device_string(int connection_idx,char* cdiDeviceEntry);
static int CDL_setTableRaw(char *string,int idx);
static void print_device_table();
static void print_connection_table();

/**************************************************************************************************/
/***				External CDL functions														***/
/**************************************************************************************************/

int CDL_DM_Init()
{
	int idx = 0;
	int second_idx = 0;
	int device_type_idx = 0;
	int num_of_device = 0;

	CDL_TRACE(CDL_NORM,"---- Start building Device table ---------------------------------\n");

	/*Init and prepare the device table*/
	while (device_type_idx != CDL_MAX_DEVICE_TABLE)
	{
		if(device_type_idx <= num_of_devices){
			CDL_setTableRaw(DeviceString[device_type_idx],device_type_idx);
		}
		else{
			CDL_setTableRaw(NULL,device_type_idx);
			device_table[device_type_idx].device_type = CDL_DEVICE_TYPE_LAST;
		}

		device_type_idx++;
	}
	print_device_table();

	CDL_TRACE(CDL_NORM,"---- Start building connection table ---------------------------------\n");
	/*Init and prepare the connection table*/
	for (idx = 0; idx < MAX_MEDIA_CONNECTION; idx++)
	{
	/*Initial the Connection to -1*/
		connection[idx].con = -1;
	/*Initial the entries to 0 */
		for(second_idx = 0; second_idx < 25;second_idx++)
		{
			connection[idx].use_device_entry[second_idx] = -1;
		}
	}
//	print_device_table();
}

int CDL_Resolve_connection(int connection_type,int scrambled, int* con_handle)
{
	int index;
	int status =0;

	/*find free entry in CONNECTION table*/
	for(index = 0; index<MAX_MEDIA_CONNECTION ; index++)
	{
	/*Insert the new con_handle in entry*/
		if(connection[index].con == (-1))
		{
			media_connection_idx = (media_connection_idx%(MAX_MEDIA_CONNECTION-1))+1;
			*con_handle = media_connection_idx;
			connection[index].con = media_connection_idx;
			connection[index].connection_type = connection_type;
			index = MAX_MEDIA_CONNECTION; /*Exit from loop*/
		}
	}

	switch(connection_type)
	{
	case E_CDL_CON_TYPE_LIVE:
		/*open live devices*/
		status = CDL_PrepareDevices_Live(media_connection_idx);
		break;
	case E_CDL_CON_TYPE_RECORD:
		/*open record devices*/
		status = CDL_PrepareDevices_Record(media_connection_idx);
		break;
	case E_CDL_CON_TYPE_PLAYBACK:
	case E_CDL_CON_TYPE_PLAYIP:
		/*open playback devices*/
		status = CDL_PrepareDevices_Playback(media_connection_idx);
		break;
	default:
		status = -1;
		break;
	}
	return status;
}





int CDL_OpenDevices(int mediaConnection)
{
	int idx;
	int con_idx =0;
	int handle;
	int CDL_DeviceType;
	char cdiDeviceString[CDL_MAX_DEVICE_ENTRY];

	/*find the mediaConnection in connection table*/
	if((con_idx = CDL_find_connection_idx(mediaConnection)) == (-1))
		return -1;

	/*for now it is only in 0 */
	for(idx=0; idx<connection[con_idx].num_of_devices; idx++)
	{
		/*Create device string*/
		if(	(device_table[connection[con_idx].use_device_entry[idx]].device_type == CDL_DEVICE_TYPE_DEMUX_CHUNK_INPUT) || \
			(device_table[connection[con_idx].use_device_entry[idx]].device_type == CDL_DEVICE_TYPE_DEMUX_OUTPUT))
		{
			continue;
		}
		/*if allready opened*/
		if(	device_table[connection[con_idx].use_device_entry[idx]].handle != (-1))
		{
			continue;
		}
		CDL_Get_device_string(connection[con_idx].use_device_entry[idx],cdiDeviceString);
		CDL_TRACE(CDL_NORM,"Open device string %s",cdiDeviceString);

		CDL_openDevice(cdiDeviceString,&handle);
		if(handle != (-1))
		{
			device_table[connection[con_idx].use_device_entry[idx]].handle = handle;
			device_table[connection[con_idx].use_device_entry[idx]].status = CDL_DEVICE_STATUS_OPEN;
		}
		else{
			return -1;
		}
	}
	print_device_table();
	return 0; 

}

int CDL_Override_ConDevice(int connection_handle, int DeviceType, int id)
{
	return 0;
}

int CDL_CloseDevices(int connection_handle)
{
	int con_idx;
	int idx;
	int CDL_DeviceType;
	int cdiDeviceHandle;
	char cdiDeviceString[CDL_MAX_DEVICE_ENTRY];

	/*find the mediaConnection in connection table*/
	if((con_idx = CDL_find_connection_idx(connection_handle)) == (-1))
		return -1;

	/*for now it is only in 0 */
	for(idx=0; idx<connection[con_idx].num_of_devices; idx++)
	{
		device_table[connection[con_idx].use_device_entry[idx]].isInConnection--;
		/*Create device string*/
		if(	(device_table[connection[con_idx].use_device_entry[idx]].device_type == CDL_DEVICE_TYPE_DEMUX_CHUNK_INPUT) || \
			(device_table[connection[con_idx].use_device_entry[idx]].device_type == CDL_DEVICE_TYPE_DEMUX_OUTPUT))
		{
			continue;
		}
		CDL_Get_device_string(connection[con_idx].use_device_entry[idx],cdiDeviceString);
		CDL_TRACE(CDL_NORM,"Close device string %s",cdiDeviceString);
		cdiDeviceHandle = device_table[connection[con_idx].use_device_entry[idx]].handle;
		
		if(device_table[connection[con_idx].use_device_entry[idx]].isInConnection == 0)
		{
			if(CDL_closeDevice(cdiDeviceHandle) != (-1))
			{
				device_table[connection[con_idx].use_device_entry[idx]].handle = -1;
				device_table[connection[con_idx].use_device_entry[idx]].status = CDL_DEVICE_STATUS_CLOSE;
			}
			else{
				return -1;
			}
		}
	}
	print_device_table();
	return 0;
}
int CDL_Terminate_connection(int connection_handle)
{
	int con_idx;
	char device_string[CDL_MAX_DEVICE_ENTRY];

	if((con_idx = CDL_find_connection_idx(connection_handle)) == (-1))
		return -1;
	/*If it record connection */
	if(connection[con_idx].connection_type == E_CDL_CON_TYPE_RECORD)
	{
		CDL_GetDevice_string(connection[con_idx].con,CDL_DEVICE_TYPE_TUNER,device_string);
		if(strstr(device_string,"tuner0")){/*and it is the first*/
		/*update the active rec*/
			active_rec = active_rec -1;
		}
		if(strstr(device_string,"tuner1")){/*and it is the second*/
		/*update the active rec*/
			active_rec = active_rec -1;
		}
	}

	connection[con_idx].con = -1;
	return 0;
}


/**************************************************************************************************/
/***				Internal CDL functions														***/
/**************************************************************************************************/

int CDL_GetDeviceHandle(int con_handle,int CDL_DeviceType, int indexed, int* dev_handle)
{
	int con_idx =0;
	int idx;

	/*find the mediaConnection in connection table*/
	if((con_idx = CDL_find_connection_idx(con_handle)) == (-1))
		return -1;

	/*for now it is only in 0 */
	for(idx=0; idx<connection[con_idx].num_of_devices; idx++)
	{
		if(device_table[connection[con_idx].use_device_entry[idx]].device_type == CDL_DeviceType)
		{
			if(indexed ==0)
			{
				*dev_handle = device_table[connection[con_idx].use_device_entry[idx]].handle;
				return 0;
			}
			else{
				indexed--;
			}

		}
	}
}

int CDL_GetDevice_string(int connection_handle, int CDL_DeviceType, char* dev_string)
{
	int con_idx =0;
	int idx;

	/*find the mediaConnection in connection table*/
	if((con_idx = CDL_find_connection_idx(connection_handle)) == (-1))
		return -1;

	/*for now it is only in 0 */
	for(idx=0; idx<connection[con_idx].num_of_devices; idx++)
	{
		if(device_table[connection[con_idx].use_device_entry[idx]].device_type == CDL_DeviceType)
		{
			CDL_Get_device_string(connection[con_idx].use_device_entry[idx],dev_string);
			return 0;
		}
	}

	return -1;
}

E_CDL_CON_TYPE CDL_get_connection_type (int con_handle)
{
	int idx;

	if ((idx = CDL_find_connection_idx(con_handle)) == -1)
		return -1;
	return connection[idx].connection_type;
}

int CDL_GetDeviceID(int mediaConnection,int CDL_DeviceType,int *cdiDeviceID)
{
	int con_idx =0;
	int idx;
	int indexed =0;
		
	if (CDL_DeviceType == CDL_DEVICE_TYPE_DEMUX_TPID_FILTER)
		indexed = *cdiDeviceID;/* Must move to function prototype */

	/*find the mediaConnection in connection table*/
	if((con_idx = CDL_find_connection_idx(mediaConnection)) == (-1))
		return -1;

	/*for now it is only in 0 */
	for(idx=0; idx<connection[con_idx].num_of_devices; idx++)
	{
		if(device_table[connection[con_idx].use_device_entry[idx]].device_type == CDL_DeviceType)
		{
			if(indexed ==0)
			{
				*cdiDeviceID = device_table[connection[con_idx].use_device_entry[idx]].id;
				return 0;
			}
			else{
				indexed--;
			}

		}
	}
}
/**************************************************************************************************/
/***				Private functions															***/
/**************************************************************************************************/
static int CDL_PrepareDevices_Live(int MediaConnection)
{
	int idx;
	int con_idx;
	int arr_of_devices[25] = {
		CDL_DEVICE_TYPE_LNB,
		CDL_DEVICE_TYPE_TUNER,
		CDL_DEVICE_TYPE_DEMUX_CONTROL,
		CDL_DEVICE_TYPE_DEMUX_TS_CHANNEL,
		CDL_DEVICE_TYPE_DEMUX_TPID_FILTER,
		CDL_DEVICE_TYPE_DEMUX_TPID_FILTER,
		CDL_DEVICE_TYPE_DEMUX_ELEMENTRY_FILTER,
		CDL_DEVICE_TYPE_DEMUX_ELEMENTRY_FILTER,
		CDL_DEVICE_TYPE_CLOCK_SYNC,
		CDL_DEVICE_TYPE_VIDEO_DECODER,
		CDL_DEVICE_TYPE_AUDIO_DECODER,
		CDL_DEVICE_TYPE_SURFACE,
		CDL_DEVICE_TYPE_VIEWPORT,
		CDL_DEVICE_TYPE_BLENDER,
		CDL_DEVICE_TYPE_DENC,
		CDL_DEVICE_TYPE_AUDIO_OUTPUT,
		CDL_DEVICE_TYPE_AV_MIXER,
		CDL_DEVICE_TYPE_HDMI,
		CDL_DEVICE_TYPE_HDDAC
	};

	con_idx = CDL_find_connection_idx(MediaConnection);
	connection[con_idx].num_of_devices = num_of_live_devices;

	for(idx = 0; idx<connection[con_idx].num_of_devices; idx++)
	{
		if(LiveString){
			CDL_SetDeviceEntry_str(MediaConnection,LiveString[idx],&(connection[con_idx].use_device_entry[idx]));
		}
		else{
			CDL_SetDeviceEntry(MediaConnection,arr_of_devices[idx],&(connection[con_idx].use_device_entry[idx]));
		}
	}
	print_connection_table();
	return 0;
}

static int CDL_PrepareDevices_Record(int MediaConnection)
{
	int idx;
	int con_idx;
	int status;
	char **current_record;
	int arr_of_devices[25] = {
		CDL_DEVICE_TYPE_LNB,
		CDL_DEVICE_TYPE_TUNER,
		CDL_DEVICE_TYPE_DEMUX_CONTROL,
		CDL_DEVICE_TYPE_DEMUX_TS_CHANNEL,
		CDL_DEVICE_TYPE_DEMUX_TPID_FILTER,
		CDL_DEVICE_TYPE_DEMUX_TPID_FILTER,
		CDL_DEVICE_TYPE_DEMUX_REMUX,
		CDL_DEVICE_TYPE_DEMUX_OUTPUT,
		CDL_DEVICE_TYPE_DEMUX_RASP
	};

	con_idx = CDL_find_connection_idx(MediaConnection);
	connection[con_idx].num_of_devices = num_of_rec_devices;

	if(!(active_rec && 0x01)){/*If record 1 is free*/
		active_rec = (active_rec | 0x01);/*updade active_rec*/
		/*The string is point to record 1*/
		current_record = RecordString1;
	}
	else if(active_rec && 0x02){/*If record 2 is free*/
		active_rec = (active_rec | 0x02);/*updade active_rec*/
		/*The string is point to record 2*/
		current_record = RecordString2;
	}
	else{
		return -1;
	}

	for(idx = 0; idx<connection[con_idx].num_of_devices; idx++)
	{
		if(current_record){
			status = CDL_SetDeviceEntry_str(MediaConnection,current_record[idx],&(connection[con_idx].use_device_entry[idx]));
		}
		else{
			status = CDL_SetDeviceEntry(MediaConnection,arr_of_devices[idx],&(connection[con_idx].use_device_entry[idx]));
		}
		if(status == -1)
			return status;
	}
	print_connection_table();
	return status;
}

static int CDL_PrepareDevices_Playback(int MediaConnection)
{
	int idx;
	int con_idx;
	int arr_of_devices[25] = {
		CDL_DEVICE_TYPE_DEMUX_CHUNK_INPUT,
		CDL_DEVICE_TYPE_DEMUX_CONTROL,
		CDL_DEVICE_TYPE_DEMUX_TS_CHANNEL,
		CDL_DEVICE_TYPE_DEMUX_TPID_FILTER,
		CDL_DEVICE_TYPE_DEMUX_TPID_FILTER,
		CDL_DEVICE_TYPE_DEMUX_ELEMENTRY_FILTER,
		CDL_DEVICE_TYPE_DEMUX_ELEMENTRY_FILTER,
		CDL_DEVICE_TYPE_CLOCK_SYNC,
		CDL_DEVICE_TYPE_VIDEO_DECODER,
		CDL_DEVICE_TYPE_AUDIO_DECODER,
		CDL_DEVICE_TYPE_SURFACE,
		CDL_DEVICE_TYPE_VIEWPORT,
		CDL_DEVICE_TYPE_BLENDER,
		CDL_DEVICE_TYPE_DENC,
		CDL_DEVICE_TYPE_AUDIO_OUTPUT,
		CDL_DEVICE_TYPE_AV_MIXER,
		CDL_DEVICE_TYPE_HDMI,
		CDL_DEVICE_TYPE_HDDAC
	};

	con_idx = CDL_find_connection_idx(MediaConnection);
	connection[con_idx].num_of_devices = num_of_play_devices;

	for(idx = 0; idx<connection[con_idx].num_of_devices; idx++)
	{
		if(PlaybackString){
			CDL_SetDeviceEntry_str(MediaConnection,PlaybackString[idx],&(connection[con_idx].use_device_entry[idx]));
		}
		else{
			CDL_SetDeviceEntry(MediaConnection,arr_of_devices[idx],&(connection[con_idx].use_device_entry[idx]));
		}
	}
	//print_connection_table();
	return 0;
}
static int CDL_find_connection_idx(int con_handle)
{
	int idx;

	for(idx=0; idx<MAX_MEDIA_CONNECTION; idx++)
	{
		if(connection[idx].con == con_handle)
			return idx;
	}
	return -1;
}

static int CDL_SetDeviceEntry(int mediaConnection,int CDL_DeviceType,int *entry)
{
	int idx = 0;

	/*Scan the device table*/
	while(device_table[idx].device_type != CDL_DEVICE_TYPE_LAST)
	{
		/*If the reqiered device was found*/
		/*TODO: and not opened allready*/
		if((device_table[idx].device_type == CDL_DeviceType) && (device_table[idx].isInConnection == 0))
		{
			device_table[idx].isInConnection++;
			*entry = idx;
			return 0;
		}
		idx++;
	}
	return -1;
}

static int CDL_SetDeviceEntry_str(int mediaConnection,char* CDL_DeviceString,int *entry)
{
	int idx = 0;

	/*Scan the device table*/
	while(device_table[idx].device_type != CDL_DEVICE_TYPE_LAST)
	{
		/*If the reqiered device was found*/
		/*TODO: and not opened allready*/
		if(!(strcmp(device_table[idx].device_string,CDL_DeviceString))) 
			if(!((device_table[idx].device_type == CDL_DEVICE_TYPE_DEMUX_ELEMENTRY_FILTER) && (device_table[idx].isInConnection != 0)))
			{
				device_table[idx].isInConnection++;
				*entry = idx;
				return 0;
			}
		idx++;
	}
	return -1;
}
static int CDL_SetDeviceState(int mediaConnection,int CDL_DeviceType,int status,int handle,int id)
{
	int device_idx = 0;

	/*Scan the device table*/
	while(device_table[device_idx].device_type != CDL_DEVICE_TYPE_LAST)
	{
		/*If the reqiered device was found*/
		if((device_table[device_idx].device_type == CDL_DeviceType) && \
			((id == (-1)) || (id == device_table[device_idx].id)))
		{
			device_table[device_idx].status = status;
			device_table[device_idx].handle = handle;
			/*update the connection table*/
			return 0;
		}
		device_idx++;
	}
}

static int CDL_Get_device_string(int connection_idx,char* cdiDeviceEntry)

{
	return strcpy(cdiDeviceEntry,device_table[connection_idx].device_string);
}

static int CDL_setTableRaw(char *string,int idx)
{
	device_table[idx].id = -1;
	device_table[idx].master_id = -1;
	device_table[idx].handle = -1;
	device_table[idx].status = CDL_DEVICE_STATUS_CLOSE;
	device_table[idx].isInConnection = 0;
	device_table[idx].device_type = -1;

	if(!string){
		*device_table[idx].device_string = NULL;
		return 0;
	}

	strcpy(device_table[idx].device_string,string);
	if(strstr(string,"lnb")){
		sscanf(string,CDL_DEVICE_ENTRY_LNB,&device_table[idx].id);
		device_table[idx].device_type = CDL_DEVICE_TYPE_LNB;
		return 0;
	}
	if(strstr(string,"tuner")){
		sscanf(string,CDL_DEVICE_ENTRY_FE_TUNER,&device_table[idx].id);
		device_table[idx].device_type = CDL_DEVICE_TYPE_TUNER;
		return 0;
	}
	if((strstr(string,"demux")) && (strstr(string,"control"))){
		sscanf(string,CDL_DEVICE_ENTRY_DEMUX_CONTROL,&device_table[idx].id);
		device_table[idx].device_type = CDL_DEVICE_TYPE_DEMUX_CONTROL;
		return 0;
	}
	if((strstr(string,"demux")) && (strstr(string,"tschannel"))){
		sscanf(string,CDL_DEVICE_ENTRY_DEMUX_TS_CHANNEL,&device_table[idx].master_id,&device_table[idx].id);
		device_table[idx].device_type = CDL_DEVICE_TYPE_DEMUX_TS_CHANNEL;
		return 0;
	}
	if((strstr(string,"demux")) && (strstr(string,"tpidfilter"))){
		sscanf(string,CDL_DEVICE_ENTRY_DEMUX_TPID_FILTER,&device_table[idx].master_id,&device_table[idx].id);
		device_table[idx].device_type = CDL_DEVICE_TYPE_DEMUX_TPID_FILTER;
		return 0;
	}
	if((strstr(string,"demux")) && (strstr(string,"descrambler"))){
		sscanf(string,CDL_DEVICE_ENTRY_DEMUX_DESCRAMBLER,&device_table[idx].id);
		device_table[idx].device_type = CDL_DEVICE_TYPE_DEMUX_DESCRAMBLER;
		return 0;
	}
	if((strstr(string,"demux")) && (strstr(string,"elementaryfilter"))){
		sscanf(string,CDL_DEVICE_ENTRY_DEMUX_ELEMENTRY_FILTER,&device_table[idx].id);
		device_table[idx].device_type = CDL_DEVICE_TYPE_DEMUX_ELEMENTRY_FILTER;
		return 0;
	}
	if((strstr(string,"demux")) && (strstr(string,"clockfilter"))){
		sscanf(string,CDL_DEVICE_ENTRY_DEMUX_CLOCK_FILTER,&device_table[idx].master_id,&device_table[idx].id);
		device_table[idx].device_type = CDL_DEVICE_TYPE_DEMUX_CLOCK_FILTER;
		return 0;
	}
	if((strstr(string,"demux")) && (strstr(string,"remux"))){
		sscanf(string,CDL_DEVICE_ENTRY_DEMUX_REMUX,&device_table[idx].master_id,&device_table[idx].id);
		device_table[idx].device_type = CDL_DEVICE_TYPE_DEMUX_REMUX;
		return 0;
	}
	if((strstr(string,"demux")) && (strstr(string,"rasp"))){
		sscanf(string,CDL_DEVICE_ENTRY_DEMUX_RASP,&device_table[idx].master_id,&device_table[idx].id);
		device_table[idx].device_type = CDL_DEVICE_TYPE_DEMUX_RASP;
		return 0;
	}
	if((strstr(string,"demux")) && (strstr(string,"output"))){
		sscanf(string,CDL_DEVICE_ENTRY_DEMUX_OUTPUT,&device_table[idx].master_id,&device_table[idx].id);
		device_table[idx].device_type = CDL_DEVICE_TYPE_DEMUX_OUTPUT;
		return 0;
	}
	if((strstr(string,"demux")) && (strstr(string,"chunkinput"))){
		sscanf(string,CDL_DEVICE_ENTRY_DEMUX_CHUNK_INPUT ,&device_table[idx].master_id,&device_table[idx].id);
		device_table[idx].device_type = CDL_DEVICE_TYPE_DEMUX_CHUNK_INPUT;
		return 0;
	}
	if((strstr(string,"demux")) && (strstr(string,"ecmcorruptor"))){
		sscanf(string,CDL_DEVICE_ENTRY_DEMUX_ECM_CORRUPTOR,&device_table[idx].master_id,&device_table[idx].id);
		device_table[idx].device_type = CDL_DEVICE_TYPE_DEMUX_ECM_CORRUPTOR;
		return 0;
	}
	if((strstr(string,"demux")) && (strstr(string,"icamemm"))){
		sscanf(string,CDL_DEVICE_ENTRY_DEMUX_ICAMEMM,&device_table[idx].id);
		device_table[idx].device_type = CDL_DEVICE_TYPE_DEMUX_ICAMEMM;
		return 0;
	}
	if((strstr(string,"demux")) && (strstr(string,"cwpfilter"))){
		sscanf(string,CDL_DEVICE_ENTRY_DEMUX_CWP_FILTER,&device_table[idx].id);
		device_table[idx].device_type = CDL_DEVICE_TYPE_DEMUX_CWP_FILTER;
		return 0;
	}
	if((strstr(string,"demux")) && (strstr(string,"a3ecmfilter"))){
		sscanf(string,CDL_DEVICE_ENTRY_DEMUX_A3_ECM_FILTER,&device_table[idx].id);
		device_table[idx].device_type = CDL_DEVICE_TYPE_DEMUX_A3_ECM_FILTER;
		return 0;
	}
	if((strstr(string,"demux")) && (strstr(string,"dma"))){
		sscanf(string,CDL_DEVICE_ENTRY_DEMUX_DMA,&device_table[idx].master_id,&device_table[idx].id);
		device_table[idx].device_type = CDL_DEVICE_TYPE_DEMUX_DMA;
		return 0;
	}
	if(strstr(string,"avchip")){
		sscanf(string,CDL_DEVICE_ENTRY_DEMUX_AV_CHIP,&device_table[idx].id);
		device_table[idx].device_type = CDL_DEVICE_TYPE_AV_CHIP;
		return 0;
	}
	if(strstr(string,"screader")){
		sscanf(string,CDL_DEVICE_ENTRY_DEMUX_SC_READER,&device_table[idx].master_id,&device_table[idx].id);
		device_table[idx].device_type = CDL_DEVICE_TYPE_SC_READER;
		return 0;
	}
	if((strstr(string,"secondaryscrambling")) && (strstr(string,"control"))){
		sscanf(string,CDL_DEVICE_ENTRY_SECONDARY_SCRAMBLING_CONTROL,&device_table[idx].id);
		device_table[idx].device_type = CDL_DEVICE_TYPE_SECONDARY_SCRAMBLER_CONTROL;
		return 0;
	}
	if((strstr(string,"secondaryscrambling")) && (strstr(string,"channel"))){
		sscanf(string,CDL_DEVICE_ENTRY_SECONDARY_SCRAMBLING_CHANNEL,&device_table[idx].master_id,&device_table[idx].id);
		device_table[idx].device_type = CDL_DEVICE_TYPE_SECONDARY_SCRAMBLER_CHANNEL;
		return 0;
	}
	if(strstr(string,"videodecoder")){
		sscanf(string,CDL_DEVICE_ENTRY_VIDEO_DECODER,&device_table[idx].id);
		device_table[idx].device_type = CDL_DEVICE_TYPE_VIDEO_DECODER;
		return 0;
	}
	if(strstr(string,"audiodecoder")){
		sscanf(string,CDL_DEVICE_ENTRY_AUDIO_DECODER,&device_table[idx].id);
		device_table[idx].device_type = CDL_DEVICE_TYPE_AUDIO_DECODER;
		return 0;
	}
	if(strstr(string,"clocksync")){
		sscanf(string,CDL_DEVICE_ENTRY_CLOCK_SYNC,&device_table[idx].id);
		device_table[idx].device_type = CDL_DEVICE_TYPE_CLOCK_SYNC;
		return 0;
	}
	if(strstr(string,"surface")){
		sscanf(string,CDL_DEVICE_ENTRY_SURFACE,&device_table[idx].id);
		device_table[idx].device_type = CDL_DEVICE_TYPE_SURFACE;
		return 0;
	}
	if(strstr(string,"viewport")){
		sscanf(string,CDL_DEVICE_ENTRY_VIEWPORT,&device_table[idx].id);
		device_table[idx].device_type = CDL_DEVICE_TYPE_VIEWPORT;
		return 0;
	}
	if(strstr(string,"blender")){
		sscanf(string,CDL_DEVICE_ENTRY_BLENDER,&device_table[idx].id);
		device_table[idx].device_type = CDL_DEVICE_TYPE_BLENDER;
		return 0;
	}
	if(strstr(string,"audiomixer")){
		sscanf(string,CDL_DEVICE_ENTRY_AUDIO_MIXER,&device_table[idx].id);
		device_table[idx].device_type = CDL_DEVICE_TYPE_AUDIO_MIXER;
		return 0;
	}
	if(strstr(string,"audiopostprocessor")){
		sscanf(string,CDL_DEVICE_ENTRY_AUDIO_POST_PROCESSOR,&device_table[idx].id);
		device_table[idx].device_type = CDL_DEVICE_TYPE_AUDIO_POST_PROCESSOR;
		return 0;
	}
	if((strstr(string,"avoutput")) && (strstr(string,"denc"))){
		sscanf(string,CDL_DEVICE_ENTRY_AV_OUTPUT_DENC,&device_table[idx].master_id,&device_table[idx].id);
		device_table[idx].device_type = CDL_DEVICE_TYPE_DENC;
		return 0;
	}
	if((strstr(string,"avoutput")) && (strstr(string,"hddac"))){
		sscanf(string,CDL_DEVICE_ENTRY_AV_OUTPUT_HDDAC,&device_table[idx].master_id,&device_table[idx].id);
		device_table[idx].device_type = CDL_DEVICE_TYPE_HDDAC;
		return 0;
	}
	if((strstr(string,"avoutput")) && (strstr(string,"audiooutput"))){
		sscanf(string,CDL_DEVICE_ENTRY_AV_OUTPUT_AUDIO_OUTPUT,&device_table[idx].master_id,&device_table[idx].id);
		device_table[idx].device_type = CDL_DEVICE_TYPE_AUDIO_OUTPUT;
		return 0;
	}
	if((strstr(string,"avoutput")) && (strstr(string,"avmixer"))){
		sscanf(string,CDL_DEVICE_ENTRY_AV_OUTPUT_AV_MIXER,&device_table[idx].master_id,&device_table[idx].id);
		device_table[idx].device_type = CDL_DEVICE_TYPE_AV_MIXER;
		return 0;
	}
	if((strstr(string,"avoutput")) && (strstr(string,"scart"))){
		sscanf(string,CDL_DEVICE_ENTRY_AV_OUTPUT_SCART,&device_table[idx].master_id,&device_table[idx].id);
		device_table[idx].device_type = CDL_DEVICE_TYPE_SCART;
		return 0;
	}
	if((strstr(string,"avoutput")) && (strstr(string,"remod"))){
		sscanf(string,CDL_DEVICE_ENTRY_AV_OUTPUT_REMOD,&device_table[idx].master_id,&device_table[idx].id);
		device_table[idx].device_type = CDL_DEVICE_TYPE_REMOD;
		return 0;
	}
	if((strstr(string,"avoutput")) && (strstr(string,"stereoaudiocinch"))){
		sscanf(string,CDL_DEVICE_ENTRY_AV_OUTPUT_STERIO_AUDIO_INCH,&device_table[idx].master_id,&device_table[idx].id);
		device_table[idx].device_type = CDL_DEVICE_TYPE_STEREO_AUDIO_INCH;
		return 0;
	}
	if((strstr(string,"avoutput")) && (strstr(string,"multichannelaudioinch"))){
		sscanf(string,CDL_DEVICE_ENTRY_AV_OUTPUT_MULTI_CHANNEL_AUDIO_INCH,&device_table[idx].master_id,&device_table[idx].id);
		device_table[idx].device_type = CDL_DEVICE_TYPE_MULTI_CHANNEL_AUDIO_INCH;
		return 0;
	}
	if((strstr(string,"avoutput")) && (strstr(string,"cvbscinch"))){
		sscanf(string,CDL_DEVICE_ENTRY_AV_OUTPUT_CVBS,&device_table[idx].master_id,&device_table[idx].id);
		device_table[idx].device_type = CDL_DEVICE_TYPE_CVBS;
		return 0;
	}
	if((strstr(string,"avoutput")) && (strstr(string,"yuvcinch"))){
		sscanf(string,CDL_DEVICE_ENTRY_AV_OUTPUT_YUV,&device_table[idx].master_id,&device_table[idx].id);
		device_table[idx].device_type = CDL_DEVICE_TYPE_YUV;
		return 0;
	}
	if((strstr(string,"avoutput")) && (strstr(string,"rgbcinch"))){
		sscanf(string,CDL_DEVICE_ENTRY_AV_OUTPUT_RGB,&device_table[idx].master_id,&device_table[idx].id);
		device_table[idx].device_type = CDL_DEVICE_TYPE_RGB;
		return 0;
	}
	if((strstr(string,"avoutput")) && (strstr(string,"ushiden"))){
		sscanf(string,CDL_DEVICE_ENTRY_AV_OUTPUT_USHIDEN,&device_table[idx].master_id,&device_table[idx].id);
		device_table[idx].device_type = CDL_DEVICE_TYPE_USHIDEN;
		return 0;
	}
	if((strstr(string,"digitaloutput")) && (strstr(string,"spdifformatter"))){
		sscanf(string,CDL_DEVICE_ENTRY_DIGITAL_OUTPUT_SPDIF,&device_table[idx].master_id,&device_table[idx].id);
		device_table[idx].device_type = CDL_DEVICE_TYPE_SPDIF;
		return 0;
	}
	if((strstr(string,"digitaloutput")) && (strstr(string,"hdmi"))){
		sscanf(string,CDL_DEVICE_ENTRY_DIGITAL_OUTPUT_HDMI,&device_table[idx].master_id,&device_table[idx].id);
		device_table[idx].device_type = CDL_DEVICE_TYPE_HDMI;
		return 0;
	}
	if((strstr(string,"digitaloutput")) && (strstr(string,"IEEE1394"))){
		sscanf(string,CDL_DEVICE_ENTRY_DIGITAL_OUTPUT_IEEE1394,&device_table[idx].master_id,&device_table[idx].id);
		device_table[idx].device_type = CDL_DEVICE_TYPE_IEEE1394;
		return 0;
	}
	printf("device string %s not found",string);
	return -1;
	
}



/**************************************************************************************************/
/***				Print functions																***/
/**************************************************************************************************/
static void print_device_table()
{
	int idx;
	CDL_TRACE(CDL_NORM,"---- Device table ---------------------------------\n");
	for (idx = 0; idx<CDL_MAX_DEVICE_TABLE; idx++)
	{
		CDL_TRACE(CDL_NORM,"%d\t|%d\t|%d\t|%d\t|%d\t|%d\t|%d\t|%s\n",idx,device_table[idx].device_type,device_table[idx].master_id,device_table[idx].id,device_table[idx].status,device_table[idx].isInConnection,device_table[idx].handle,device_table[idx].device_string);
	}
}

static void print_connection_table()
{
	int first_idx;
	int second_idx;

	CDL_TRACE(CDL_NORM,"---- Connection table ---------------------------------\n");
	for (first_idx = 0; first_idx<MAX_MEDIA_CONNECTION; first_idx++)
	{
		CDL_TRACE(CDL_NORM,"%d -> ",connection[first_idx].con);
		for(second_idx=0; second_idx<25; second_idx++)
		{
			CDL_TRACE(CDL_NORM,"%d ",connection[first_idx].use_device_entry[second_idx]);
		}
		CDL_TRACE(CDL_NORM,"\n");
	}
}
