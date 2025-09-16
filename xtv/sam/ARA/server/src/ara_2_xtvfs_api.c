
#include "xtvfs_2_ara_api.h"
#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <errno.h>
#include "stdlib.h"
#include "xtvtypes.h"
#include "ara_2_xtvfs_api.h"

#ifdef ARA_CUNIT_SUPPORT
#include "../../../sam/export/sam.h"
#else
#include "sam.h"
#endif

#ifndef WIN32
#include <unistd.h>
#endif

#define ARA_SAM_CLIENT_ID 3
XDEBUG_DEFINE_FILE("Ara_2_xtvfs_api.c",ARAC)


extern XULONG xtvfs_read_data;
extern XULONG xtvfs_write_data;

PRVFUNC XSTATUS AraGetDeviceInfo(char *partpath);


PUBFUNC void ConvertAraToXtvfsPath(_in_ const XSTRING araPath, _out_ XSTRING xtvfsPath)
{
	char * charPtr,*tempPtr;
	char	PartPath[3];

	memset(PartPath,0,3);

	AraGetDeviceInfo(PartPath);

	strcpy((char*)xtvfsPath,PartPath);

	xtvfsPath+=strlen(PartPath);
	strcpy((char*)xtvfsPath,"\\");
	++xtvfsPath;

	charPtr = strstr((char*)araPath,"//");
	charPtr += 2;

	tempPtr = (char*)charPtr;
	charPtr = strstr(charPtr,"/pvr");

	if(NULL != charPtr)
	{
		charPtr += strlen("/pvr");
	}
	else
	{
		charPtr = strchr(tempPtr,'/');
	}
	strcpy((char*)xtvfsPath,charPtr+1);
}

PRVFUNC XSTATUS AraGetDeviceInfo(char *partpath)
{
    XDEBUG_DEFINE_FUNC(AraGetDeviceInfo)

	XSTATUS 						status = ARA_ERROR,retval;
	XDEVMAN_LOGICAL_DEVICE_HANDLE	phLDevices[XDEVMAN_MAX_DEVICES];
	XLONG							DeviceNumber;
	XUSHORT 						nReturnedDevicesNum = 0;
	XDEVMAN_LOGICAL_DEVICE_INFO 	deviceInfo;

#ifndef ARA_CUNIT_SUPPORT	

	status = XDEVMAN_GetConnectedDevices(E_XDEVMAN_LOGICAL_DEVICE_TYPE_ALL, 
							 			phLDevices, 
							 			&nReturnedDevicesNum); 
	XERR_GO(XSTATUS_OK == status);

	for(DeviceNumber = 0; DeviceNumber<nReturnedDevicesNum && status == XSTATUS_OK; DeviceNumber++)		 
	{
		retval = XDEVMAN_GetDeviceInfo(phLDevices[DeviceNumber], &deviceInfo);

		if((retval == XSTATUS_OK) && ((deviceInfo.nCapabilitiesFlags & XDEVMAN_LD_CAPABILITY_PVR) != 0))
		{
			strncpy(	partpath,
						(char*)deviceInfo.deviceSpec.diskInfo.driveLetter,
						2);

			partpath[2]='\0';
			status = ARA_OK;
			break;
		}
	}

#else
	status = ARA_OK;

#endif

XDEBUG_EXIT_POINT;
	return status;

}

PUBFUNC XLONG SysOpen(client_request *creq, client_request *reply)
{
	XDEBUG_DEFINE_FUNC(SysOpen)

	XLONG fd;
	XCHAR XtvfsFileName[32];
	XI64 fileSize;

	XDEBUG_APIENTER_2(0u,"SysOpen CReq[%d],Reply[%d]",creq,reply); 

	memset(reply, 0, sizeof(client_request));

	strcpy((char*)reply->creq.fdata.file_name, (char*)creq->creq.fdata.file_name);
	strcpy((char*)reply->creq.fdata.new_name, (char*)creq->creq.fdata.new_name);
	reply->cmd = OPEN_REPLY;
	reply->seq_num = creq->seq_num;

#ifdef DEBUG

	XDEBUG_LOW_REPORT_3(0u,"-->araS:%d Opening file :%s in mode :0x%x\n", 
		creq->seq_num, creq->creq.fdata.file_name, (XLONG)creq->creq.fdata.mode);
#endif
	ConvertAraToXtvfsPath((XSTRING)creq->creq.fdata.file_name ,(XSTRING)XtvfsFileName);

	if((reply->creq.fdata.retval = SAM_Open(ARA_SAM_CLIENT_ID,XtvfsFileName, creq->creq.fdata.mode,&fileSize,&fd)) != XTVFS_SUCCEED)
	{
		reply->creq.fdata.ret_errno = reply->creq.fdata.retval; 
		
		XDEBUG_LOW_REPORT_4(0u,"-->araS: *** ERROR IN OPENING *** file :%s in mode :0x%x, fd:%d, retval :0x%x\n",
				creq->creq.fdata.file_name, (XLONG)creq->creq.fdata.mode, fd, reply->creq.fdata.retval);
	}
	else
		XDEBUG_LOW_REPORT_4(0u,"-->araS: *** SUCCESS IN OPENING *** file :%s in mode :%x fd :0x%x retval :%d\n", creq->creq.fdata.file_name, 
																												(XLONG)creq->creq.fdata.mode, 
																												fd, 
																												reply->creq.fdata.retval);
	
	reply->creq.fdata.rfd = fd;
	reply->creq.fdata.fsize= fileSize;
	
	XI64SetLong(&reply->creq.fdata.offset, 0, 0); 

	if (reply->creq.fdata.retval == XTVFS_SUCCEED)
		SAM_GetSize(ARA_SAM_CLIENT_ID,fd, &reply->creq.fdata.fsize);

	return fd;
}

PUBFUNC XLONG SysRead(client_request *creq, client_request *reply, XCHAR *out_buff)
{
	XDEBUG_DEFINE_FUNC(SysRead)

	XI64 offset;
	XLONG bytes_read;
	XDEBUG_APIENTER_3(0u,"SysRead CReq[%d],Reply[%d] OutBuff[%d]",creq,reply,out_buff); 


	memset(reply, 0, sizeof(client_request));
	memset(out_buff, 0, sizeof(creq->creq.fdata.len));

	strcpy((char*)reply->creq.fdata.file_name,(char*)creq->creq.fdata.file_name);
	strcpy((char*)reply->creq.fdata.new_name,(char*) creq->creq.fdata.new_name);
	reply->cmd = READ_REPLY;
	reply->creq.fdata.mode = creq->creq.fdata.mode;
	reply->creq.fdata.offset = creq->creq.fdata.offset;
	reply->creq.fdata.rfd = creq->creq.fdata.rfd;
	reply->seq_num = creq->seq_num;

#ifdef DEBUG

	XDEBUG_LOW_REPORT_5(0u,"-->araS: SysRead %d bytes in %s file, fd 0x%x from offset %s and mode 0x%x\n", 
																				creq->creq.fdata.len, 
																				creq->creq.fdata.file_name,
																				creq->creq.fdata.rfd, 
																				XI64ToChar(&(creq->creq.fdata.offset)),
																				(XLONG)creq->creq.fdata.mode);

#endif

	reply->creq.fdata.retval = SAM_Read(ARA_SAM_CLIENT_ID,creq->creq.fdata.rfd, out_buff, creq->creq.fdata.len,&bytes_read);
	reply->creq.fdata.len = bytes_read;
	
	creq->creq.fdata.len = bytes_read;
	
#if 0
	if (reply->creq.fdata.retval < 0)
	{
		reply->creq.fdata.ret_errno = -1;

		XDEBUG_LOW_REPORT_2(0u,"-->araS: Error in reading file :%s retval :0x%x CLOSING FILE\n",
										reply->creq.fdata.file_name, reply->creq.fdata.retval);

		SAM_Close(ARA_SAM_CLIENT_ID,creq->creq.fdata.rfd);
		reply->creq.fdata.rfd = -1;
		return reply->creq.fdata.retval;
	}
#endif /* 0 */

	XI64SetLong(&offset, 0, reply->creq.fdata.len); 
	XI64Add(&reply->creq.fdata.offset, &reply->creq.fdata.offset, &offset); 

	XDEBUG_LOW_REPORT_3(0u,"-->araS: READ_REPLY %d bytes in %s file current offset is %s\n", 
			reply->creq.fdata.len, reply->creq.fdata.file_name, XI64ToChar(&reply->creq.fdata.offset));



	xtvfs_read_data = xtvfs_read_data + reply->creq.fdata.retval;
	return reply->creq.fdata.retval;
}	

PUBFUNC XLONG SysWrite(client_request *creq, XCHAR *payload, XLONG len, client_request *reply)
{
	XDEBUG_DEFINE_FUNC(SysWrite)

	XI64 offset;
	XLONG bytes_write=0;

	XDEBUG_APIENTER_4(0u,"SysWrite CReq[%d],Reply[%d] PayLoad[%d] Len[%d]",creq,reply,payload,len); 

	memset(reply, 0, sizeof(client_request));

	strcpy((char*)reply->creq.fdata.file_name,(char*)creq->creq.fdata.file_name);
	strcpy((char*)reply->creq.fdata.new_name,(char*)creq->creq.fdata.new_name);
	
	reply->creq.fdata.mode = creq->creq.fdata.mode;
	reply->cmd = WRITE_REPLY;
	reply->creq.fdata.offset = creq->creq.fdata.offset;
	reply->seq_num = creq->seq_num;

#ifdef DEBUG

	XDEBUG_LOW_REPORT_5(0u,"-->araS: SysWrite %d bytes in %s file, fd :0x%x from offset %s and mode 0x%x\n", 
			creq->creq.fdata.len,
			creq->creq.fdata.file_name, 
			creq->creq.fdata.rfd,
			XI64ToChar(&creq->creq.fdata.offset),
			XFS_MODE_WRITE);
#endif

	reply->creq.fdata.ret_errno = reply->creq.fdata.retval = SAM_Write(ARA_SAM_CLIENT_ID,creq->creq.fdata.rfd, payload, len, &bytes_write);

	reply->creq.fdata.len = bytes_write;
#if 0

	if ( reply->creq.fdata.retval < 0)
	{
		XDEBUG_LOW_REPORT_2(0u,"-->araS: Error in writing file :%s retval :0x%x CLOSING FILE\n", reply->creq.fdata.file_name, reply->creq.fdata.retval);

		SAM_Close(ARA_SAM_CLIENT_ID,creq->creq.fdata.rfd);
		reply->creq.fdata.rfd = -1;
		return reply->creq.fdata.retval;
	}
#endif /* 0 */

	XI64SetLong(&offset, 0, reply->creq.fdata.retval); 
	XI64Add(&reply->creq.fdata.offset, &reply->creq.fdata.offset, &offset); 

	XDEBUG_LOW_REPORT_4(0u,"-->araS: WROTE %d bytes in %s file current offset is %s and mode 0x%x\n", 
			reply->creq.fdata.retval,
			reply->creq.fdata.file_name, 
			XI64ToChar(&reply->creq.fdata.offset),
			XFS_MODE_WRITE);

	xtvfs_write_data = xtvfs_write_data + reply->creq.fdata.retval;
	return reply->creq.fdata.retval;
}	

PUBFUNC XLONG SysDelete(client_request *creq, client_request *reply)
{
	XDEBUG_DEFINE_FUNC(SysDelete)
		XCHAR XtvfsFileName[32];

	XDEBUG_APIENTER_2(0u,"SysDelete CReq[%d],Reply[%d]",creq,reply ); 

	memset(reply, 0, sizeof(client_request));

	strcpy((char*)reply->creq.fdata.file_name,(char*)creq->creq.fdata.file_name);
	reply->cmd = DELETE_REPLY;
	reply->seq_num = creq->seq_num;

#ifdef DEBUG
	XDEBUG_LOW_REPORT_2(0u,"-->araS:%d Deleting file :%s\n", creq->seq_num, creq->creq.fdata.file_name);
#endif
	ConvertAraToXtvfsPath((XSTRING)creq->creq.fdata.file_name ,(XSTRING)XtvfsFileName);

	reply->creq.fdata.retval = SAM_Delete(ARA_SAM_CLIENT_ID,XtvfsFileName);

	if(reply->creq.fdata.retval != XTVFS_SUCCEED)
		XDEBUG_LOW_REPORT_2(0u,"-->araS: *** ERROR IN DELETING *** file :%s, retval :0x%x\n", creq->creq.fdata.file_name, reply->creq.fdata.retval);

	else
		XDEBUG_LOW_REPORT_2(0u,"-->araS: *** SUCCESS IN DELETING *** file :%s, retval :0x%x\n", creq->creq.fdata.file_name, reply->creq.fdata.retval);

	return reply->creq.fdata.retval;
}

PUBFUNC XLONG SysRename(client_request *creq, client_request *reply)
{
	XDEBUG_DEFINE_FUNC(SysRename)
	XCHAR XtvfsOldFileName[64];
	XCHAR XtvfsNewFileName[64];
	XDEBUG_APIENTER_2(0u,"SysRename CReq[%d],Reply[%d]",creq,reply ); 

	memset(reply, 0, sizeof(client_request));

	strcpy((char*)reply->creq.fdata.file_name, (char*)creq->creq.fdata.file_name);
	strcpy((char*)reply->creq.fdata.new_name, (char*)creq->creq.fdata.new_name);
	reply->cmd = RENAME_REPLY;
	reply->seq_num = creq->seq_num;

#ifdef DEBUG
	XDEBUG_LOW_REPORT_3(0u,"-->araS:%d Renaming file :%s to %s\n",creq->seq_num, creq->creq.fdata.file_name, creq->creq.fdata.new_name);
#endif
	ConvertAraToXtvfsPath((XSTRING)creq->creq.fdata.file_name ,(XSTRING)XtvfsOldFileName);
	ConvertAraToXtvfsPath((XSTRING)creq->creq.fdata.new_name ,(XSTRING)XtvfsNewFileName);


	reply->creq.fdata.retval = SAM_Rename(ARA_SAM_CLIENT_ID,XtvfsOldFileName,XtvfsNewFileName);

	if(reply->creq.fdata.retval != XTVFS_SUCCEED)
		XDEBUG_LOW_REPORT_3(0u,"-->araS: *** ERROR IN RENAMING *** file :%s to file :%s, retval :0x%x\n", creq->creq.fdata.file_name, creq->creq.fdata.new_name, reply->creq.fdata.retval);
	else
		XDEBUG_LOW_REPORT_3(0u,"-->araS: *** SUCCESS IN RENAMING *** file :%s to file :%s, retval :0x%x\n", creq->creq.fdata.file_name, creq->creq.fdata.new_name, reply->creq.fdata.retval);

	return reply->creq.fdata.retval;
}


PUBFUNC XLONG SysClose(client_request *creq, client_request *reply)
{
	XDEBUG_DEFINE_FUNC(SysClose)


	XDEBUG_APIENTER_2(0u,"SysClose CReq[%d],Reply[%d]",creq,reply ); 


#ifdef DEBUG
	XDEBUG_LOW_REPORT_2(0u,"-->araS: SysClose %s file, fd 0x%x\n", creq->creq.fdata.file_name, creq->creq.fdata.rfd);
#endif

	reply->creq.fdata.retval = SAM_Close(ARA_SAM_CLIENT_ID,creq->creq.fdata.rfd);
	reply->cmd = CLOSE_REPLY;
	reply->seq_num = creq->seq_num;

	if (reply->creq.fdata.retval != XTVFS_SUCCEED)
	{
		XDEBUG_LOW_REPORT_2(0u,"-->araS: Error in closing file :%s retval :0x%x\n", reply->creq.fdata.file_name, reply->creq.fdata.retval);

		reply->creq.fdata.rfd = -1;
		return reply->creq.fdata.retval;
	}

	XDEBUG_LOW_REPORT_1(0u,"-->araS: *** SUCCESS IN CLOSING *** file :%s\n", creq->creq.fdata.file_name);

	return reply->creq.fdata.retval;
}

PUBFUNC XLONG SysFlush(client_request *creq, client_request *reply)
{
	XDEBUG_DEFINE_FUNC(SysFlush)

	XDEBUG_APIENTER_2(0u,"SysFlush CReq[%d],Reply[%d]",creq,reply ); 

#ifdef DEBUG
	XDEBUG_LOW_REPORT_2(0u,"-->araS: SysClose %s file, fd 0x%x\n", creq->creq.fdata.file_name, creq->creq.fdata.rfd);
#endif

	reply->creq.fdata.retval = SAM_Flush(ARA_SAM_CLIENT_ID,creq->creq.fdata.rfd);
	reply->cmd = FLUSH_REPLY;
	reply->seq_num = creq->seq_num;

	if (reply->creq.fdata.retval != XTVFS_SUCCEED)
	{
		XDEBUG_LOW_REPORT_2(0u,"-->araS: Error in FLUSHING file :%s retval :0x%x\n", reply->creq.fdata.file_name, reply->creq.fdata.retval);

		reply->creq.fdata.rfd = -1;
		return reply->creq.fdata.retval;
	}

	XDEBUG_LOW_REPORT_3(0u,"-->araS: *** SUCCESS IN FLUSH *** file :%s retval :%d, rfd :0x%x\n", creq->creq.fdata.file_name, reply->creq.fdata.retval, creq->creq.fdata.rfd);
	return reply->creq.fdata.retval;
}

PUBFUNC XLONG SysLseek(client_request *creq, client_request *reply)
{
	XDEBUG_DEFINE_FUNC(SysLseek)


	XDEBUG_APIENTER_2(0u,"SysLseek CReq[%d],Reply[%d]",creq,reply ); 

#ifdef DEBUG
	XDEBUG_LOW_REPORT_2(0u,"-->araS: SysLseek %s file, fd 0x%x\n", creq->creq.fdata.file_name, creq->creq.fdata.rfd);
#endif

	memcpy(reply, creq, sizeof(client_request));
	reply->cmd = LSEEK_REPLY;
	reply->creq.fdata.rfd = creq->creq.fdata.rfd;
	reply->seq_num = creq->seq_num;

	reply->creq.fdata.retval = SAM_Seek(ARA_SAM_CLIENT_ID,creq->creq.fdata.rfd, &creq->creq.fdata.offset, creq->creq.fdata.whence, &reply->creq.fdata.newoffset);

	if (reply->creq.fdata.retval != XTVFS_SUCCEED)
	{
		XDEBUG_LOW_REPORT_2(0u,"-->araS: Error in lseek file :%s retval :0x%x\n", reply->creq.fdata.file_name, reply->creq.fdata.retval);

		reply->creq.fdata.rfd = -1;
		return reply->creq.fdata.retval;
	}

	XDEBUG_LOW_REPORT_3(0u,"-->araS: lseek success fd :%d, retval :%d, current offset :%s\n", reply->creq.fdata.rfd, reply->creq.fdata.retval, XI64ToChar(&reply->creq.fdata.newoffset));

	return reply->creq.fdata.retval;
}

PUBFUNC XLONG SysGetsize(client_request *creq, client_request *reply)
{
	XDEBUG_DEFINE_FUNC(SysGetsize)


	XDEBUG_APIENTER_2(0u,"SysGetsize CReq[%d],Reply[%d]",creq,reply ); 

#ifdef DEBUG
	XDEBUG_LOW_REPORT_2(0u,"-->araS: SysGetsize %s file, fd 0x%x\n", creq->creq.fdata.file_name, creq->creq.fdata.rfd);
#endif

	reply->creq.fdata.retval = SAM_GetSize(ARA_SAM_CLIENT_ID,creq->creq.fdata.rfd, &reply->creq.fdata.fsize);
	reply->creq.fdata.rfd = creq->creq.fdata.rfd;
	reply->cmd = GET_SIZE_REPLY;
	reply->seq_num = creq->seq_num;

	if (reply->creq.fdata.retval != XTVFS_SUCCEED)
	{
		XDEBUG_LOW_REPORT_2(0u,"-->araS: Error in GET SIZE file :%s retval :0x%x\n", reply->creq.fdata.file_name, reply->creq.fdata.retval);
		return reply->creq.fdata.retval;
	}

	XDEBUG_LOW_REPORT_3(0u,"-->araS: getsize success fd :%d, retval :%d, current offset :%s\n", reply->creq.fdata.rfd, reply->creq.fdata.retval, XI64ToChar(&reply->creq.fdata.newoffset));

	return reply->creq.fdata.retval;
}

PUBFUNC XLONG SysGetStat(client_request *creq, client_request *reply)
{
	XDEBUG_DEFINE_FUNC(SysGetStat)
	XCHAR XtvfsFileName[32];
	XDEBUG_APIENTER_2(0u,"SysGetStat CReq[%d],Reply[%d]",creq,reply ); 

	memset(reply, 0, sizeof(client_request));
 
	strcpy((char*)reply->creq.fstat.file_name,(char*) creq->creq.fdata.file_name);
	reply->cmd = GET_STAT_REPLY;
	reply->seq_num = creq->seq_num;

#ifdef DEBUG
	XDEBUG_LOW_REPORT_2(0u,"-->araS:%d GET_STAT file :%s\n", creq->seq_num, creq->creq.fdata.file_name);
#endif
	ConvertAraToXtvfsPath((XSTRING)reply->creq.fstat.file_name ,(XSTRING)XtvfsFileName);

{
	SAMXTVFSFileStatus filestat;

	reply->creq.fdata.retval = SAM_Stat(ARA_SAM_CLIENT_ID,XtvfsFileName, &filestat);
	
	XI64Set(&(reply->creq.fstat.file_stat.st_size),&filestat.st_size);
	reply->creq.fstat.file_stat.st_blksize = filestat.st_blksize;
	reply->creq.fstat.file_stat.st_blocks = filestat.st_blocks;
}


	if(reply->creq.fstat.retval != XTVFS_SUCCEED)
		XDEBUG_LOW_REPORT_2(0u,"-->araS: *** ERROR IN GET_STAT*** file :%s, retval :0x%x\n", reply->creq.fstat.file_name, reply->creq.fstat.retval);

	else
		XDEBUG_LOW_REPORT_3(0u,"-->araS: *** SUCCESS IN GET_STAT *** file :%s, retval :0x%x size :%s\n", reply->creq.fstat.file_name,
																										reply->creq.fstat.retval,
																										XI64ToChar(&(reply->creq.fstat.file_stat.st_size)));
	return reply->creq.fstat.retval;
}

PUBFUNC XLONG SysIsDir(client_request *creq, client_request *reply)
{
	XDEBUG_DEFINE_FUNC(SysIsDir)
	XCHAR XtvfsFileName[32];
	XDEBUG_APIENTER_2(0u,"SysIsDir CReq[%d],Reply[%d]",creq,reply ); 

	memset(reply, 0, sizeof(client_request));

	strcpy((char*)reply->creq.fdata.file_name, (char*)creq->creq.fdata.file_name);
	reply->cmd = ISDIR_REPLY;
	reply->seq_num = creq->seq_num;

#ifdef DEBUG
	XDEBUG_LOW_REPORT_2(0u,"-->araS:%d ISDIR path :%s\n", creq->seq_num, creq->creq.fdata.file_name);
#endif
	ConvertAraToXtvfsPath((XSTRING)creq->creq.fdata.file_name ,(XSTRING)XtvfsFileName);
	reply->creq.fdata.ret_errno = SAM_IsDir(ARA_SAM_CLIENT_ID,XtvfsFileName,(XBOOL*) &(reply->creq.fdata.retval));

	if(reply->creq.fdata.ret_errno != XTVFS_SUCCEED)
		XDEBUG_LOW_REPORT_2(0u,"-->araS: *** ERROR IN ISDIR *** path :%s, retval :0x%x\n", creq->creq.fdata.file_name, reply->creq.fdata.ret_errno);
	else
		XDEBUG_LOW_REPORT_2(0u,"-->araS: *** SUCCESS IN ISDIR *** path :%s, retval :0x%x\n", creq->creq.fdata.file_name, reply->creq.fdata.retval);

	return reply->creq.fdata.retval;
}

PUBFUNC XLONG SysGetDirSize(client_request *creq, client_request *reply)
{
	XDEBUG_DEFINE_FUNC(SysGetDirSize)
	XCHAR	XtvfsFileName[32];

	XDEBUG_APIENTER_2(0u,"SysGetDirSize CReq[%d],Reply[%d]",creq,reply ); 

	memset(reply, 0, sizeof(client_request));

	strcpy((char*)reply->creq.fdata.file_name, (char*)creq->creq.fdata.file_name);
	reply->cmd = GET_DIR_SIZE_REPLY;
	reply->seq_num = creq->seq_num;

#ifdef DEBUG
	XDEBUG_LOW_REPORT_2(0u,"-->araS:%d get_dir_size dirpath:%s\n", creq->seq_num, creq->creq.fdata.file_name);
#endif
	ConvertAraToXtvfsPath((XSTRING)creq->creq.fdata.file_name ,(XSTRING)XtvfsFileName);
	reply->creq.fdata.ret_errno = SAM_GetDirSize(ARA_SAM_CLIENT_ID,XtvfsFileName, &(reply->creq.fdata.fsize));

	if(reply->creq.fdata.ret_errno != XTVFS_SUCCEED)
		XDEBUG_LOW_REPORT_2(0u,"-->araS: *** ERROR IN GET DIR SIZE *** path :%s, retval :0x%x\n", creq->creq.fdata.file_name, reply->creq.fdata.ret_errno);
	else
		XDEBUG_LOW_REPORT_2(0u,"-->araS: *** SUCCESS IN GET DIR SIZE *** path :%s, retval :%s\n", creq->creq.fdata.file_name, XI64ToChar(&(creq->creq.fdata.fsize)));

	return reply->creq.fdata.ret_errno;
}

PUBFUNC XLONG SysRmDir(client_request *creq, client_request *reply)
{
	XDEBUG_DEFINE_FUNC(SysRmDir)
	XCHAR	XtvfsFileName[32];

	XDEBUG_APIENTER_2(0u,"SysRmDir CReq[%d],Reply[%d]",creq,reply ); 

	memset(reply, 0, sizeof(client_request));

	strcpy((char*)reply->creq.fdata.file_name, (char*)creq->creq.fdata.file_name);
	reply->cmd = RM_DIR_REPLY;
	reply->seq_num = creq->seq_num;

#ifdef DEBUG
	XDEBUG_LOW_REPORT_2(0u,"-->araS:%d RMDIR path :%s\n", creq->seq_num, creq->creq.fdata.file_name);
#endif
	ConvertAraToXtvfsPath((XSTRING)creq->creq.fdata.file_name ,(XSTRING)XtvfsFileName);

	reply->creq.fdata.retval = SAM_RmDir(ARA_SAM_CLIENT_ID,XtvfsFileName);

	if(reply->creq.fdata.retval != XTVFS_SUCCEED)
		XDEBUG_LOW_REPORT_2(0u,"-->araS: *** ERROR IN RMDIR *** path :%s, retval :0x%x\n", creq->creq.fdata.file_name, reply->creq.fdata.retval);
	else
		XDEBUG_LOW_REPORT_2(0u,"-->araS: *** SUCCESS IN RMDIR *** path :%s, retval :0x%x\n", creq->creq.fdata.file_name, reply->creq.fdata.retval);

	return reply->creq.fdata.retval;
}

PUBFUNC XLONG SysMkDir(client_request *creq, client_request *reply)
{
	XDEBUG_DEFINE_FUNC(SysMkDir)
	XCHAR	XtvfsFileName[32];

	XDEBUG_APIENTER_2(0u,"SysMkDir CReq[%d],Reply[%d]",creq,reply ); 

	memset(reply, 0, sizeof(client_request));

	strcpy((char*)reply->creq.fdata.file_name, (char*)creq->creq.fdata.file_name);
	reply->cmd = MK_DIR_REPLY;
	reply->seq_num = creq->seq_num;

#ifdef DEBUG
	XDEBUG_LOW_REPORT_2(0u,"-->araS:%d MKDIR path :%s\n", creq->seq_num, creq->creq.fdata.file_name);
#endif
	ConvertAraToXtvfsPath((XSTRING)creq->creq.fdata.file_name ,(XSTRING)XtvfsFileName);

	reply->creq.fdata.retval = SAM_MkDir(ARA_SAM_CLIENT_ID,XtvfsFileName);

	if(reply->creq.fdata.retval != XTVFS_SUCCEED)
	{
		XDEBUG_LOW_REPORT_2(0u,"-->araS: *** ERROR IN MKDIR *** path :%s, retval :0x%x\n", 
			creq->creq.fdata.file_name, reply->creq.fdata.retval);
	}
	else
	{
		XDEBUG_LOW_REPORT_2(0u,"-->araS: *** SUCCESS IN MKDIR *** path :%s, retval :0x%x\n", 
			creq->creq.fdata.file_name, reply->creq.fdata.retval);
	}

	return reply->creq.fdata.retval;
}


PUBFUNC XLONG SysGetCwd(client_request *creq, client_request *reply)
{
	XDEBUG_DEFINE_FUNC(SysGetCwd)

	XCHAR XtvfsFileName[32];

	XDEBUG_APIENTER_2(0u,"SysGetCwd CReq[%d],Reply[%d]",creq,reply ); 

	memset(reply, 0, sizeof(client_request));

	strcpy((char*)reply->creq.fdata.file_name,(char*) creq->creq.fdata.file_name);
	reply->cmd = GET_CWD_REPLY;
	reply->seq_num = creq->seq_num;

#ifdef DEBUG
	XDEBUG_LOW_REPORT_2(0u,"-->araS:%d GET_CWD path :%s\n", creq->seq_num, creq->creq.fdata.file_name);
#endif
	ConvertAraToXtvfsPath((XSTRING)creq->creq.fdata.file_name ,(XSTRING)XtvfsFileName);

	reply->creq.fdata.retval = XTVFS_getCWD((char*)XtvfsFileName);

	if(reply->creq.fdata.retval != XTVFS_SUCCEED)
	{
		XDEBUG_LOW_REPORT_2(0u,"-->araS: *** ERROR IN GET_CWD *** path :%s, retval :0x%x\n", 
			creq->creq.fdata.file_name, reply->creq.fdata.retval);
	}
	else
	{
		XDEBUG_LOW_REPORT_2(0u,"-->araS: *** SUCCESS IN GET_CWD *** path :%s, retval :0x%x\n", 
			creq->creq.fdata.file_name, reply->creq.fdata.retval);
	}

	return reply->creq.fdata.retval;
}

#if 0
PUBFUNC XLONG SysGetFirst(client_request *creq, client_request *reply)
{
	XDEBUG_DEFINE_FUNC(SysGetFirst)

	XDEBUG_APIENTER_2(0u,"SysGetFirst CReq[%d],Reply[%d]",creq,reply ); 

	memset(reply, 0, sizeof(client_request));

	strcpy((char*)reply->creq.ddata.pattern,(char*)creq->creq.ddata.pattern);
	reply->cmd = GET_FIRST_REPLY;
	reply->seq_num = creq->seq_num;

#ifdef DEBUG
	XDEBUG_LOW_REPORT_2(0u,"-->araS:%d GET_FIRST path :%s\n", creq->seq_num, creq->creq.ddata.pattern);
#endif

	reply->creq.ddata.retval = XTVFS_GFirst(&(creq->creq.ddata.statobj), (char*)creq->creq.ddata.pattern);

	reply->creq.ddata.statobj = creq->creq.ddata.statobj;

	if(reply->creq.ddata.retval != XTVFS_SUCCEED)
	{
		XDEBUG_LOW_REPORT_2(0u,"-->araS: *** ERROR IN GET_FIRST *** pattern :%s, retval :0x%x\n", 
			creq->creq.ddata.pattern, reply->creq.ddata.retval);
	}
	else
	{
		XDEBUG_LOW_REPORT_2(0u,"-->araS: *** SUCCESS IN GET_FIRST *** pattern :%s, retval :0x%x\n", 
			creq->creq.ddata.pattern, reply->creq.ddata.retval);
	}

	return reply->creq.ddata.retval;
}

PUBFUNC XLONG SysGetNext(client_request *creq, client_request *reply)
{
	XDEBUG_DEFINE_FUNC(SysGetNext)


	XDEBUG_APIENTER_2(0u,"SysGetNext CReq[%d],Reply[%d]",creq,reply ); 

	memset(reply, 0, sizeof(client_request));

	reply->cmd = GET_NEXT_REPLY;
	reply->seq_num = creq->seq_num;

#ifdef DEBUG
	XDEBUG_LOW_REPORT_1(0u,"-->araS:%d GET_NEXT path\n", creq->seq_num);
#endif

	//TODO Analyze the functions
	reply->creq.ddata.retval = XTVFS_GNext(&(creq->creq.ddata.statobj));

	reply->creq.ddata.statobj = creq->creq.ddata.statobj;

	if(reply->creq.ddata.retval != XTVFS_SUCCEED)
	{
		XDEBUG_LOW_REPORT_1(0u,"-->araS: *** ERROR IN GET_NEXT *** retval :0x%x\n", reply->creq.ddata.retval);
	}
	else
	{
		XDEBUG_LOW_REPORT_1(0u,"-->araS: *** SUCCESS IN GET_NEXT *** retval :0x%x\n", reply->creq.ddata.retval);
	}

	return reply->creq.ddata.retval;
}

PUBFUNC XLONG SysGetDone(client_request *creq, client_request *reply)
{
	XDEBUG_DEFINE_FUNC(SysGetDone)

	XDEBUG_APIENTER_2(0u,"SysGetDone CReq[%d],Reply[%d]",creq,reply ); 

	memset(reply, 0, sizeof(client_request));

	reply->cmd = GET_DONE_REPLY;
	reply->seq_num = creq->seq_num;

#ifdef DEBUG
	XDEBUG_LOW_REPORT_1(0u,"-->araS:%d GET_DONE path\n", creq->seq_num);

#endif

	//TODO Analyze the functions
	reply->creq.ddata.retval = XTVFS_GDone(&(creq->creq.ddata.statobj));

	reply->creq.ddata.statobj = creq->creq.ddata.statobj;

	if(reply->creq.ddata.retval != XTVFS_SUCCEED)
	{
		XDEBUG_LOW_REPORT_1(0u,"-->araS: *** ERROR IN GET_DONE *** retval :0x%x\n", reply->creq.ddata.retval);
	}
	else
	{
		XDEBUG_LOW_REPORT_1(0u,"-->araS: *** SUCCESS IN GET_DONE *** retval :0x%x\n", reply->creq.ddata.retval);
	}

	return reply->creq.ddata.retval;
}
#endif /* 0 */



XLONG CheckIsStreamDir(XCHAR *path,XLONG *IsStreamDir)
{
	char TempPath[200],temp2[200],*charPtr;
	XLONG status= ARA_OK,len;
	XBOOL is_dir;
	
	XDEBUG_DEFINE_FUNC(CheckIsStreamDir)

	if ( NULL != path )
	{
		/*Convert ara path into xtvfs path*/
		ConvertAraToXtvfsPath((XSTRING)path,(XSTRING)TempPath);

		charPtr = strrchr((char*)TempPath,'\\');

		if( NULL != charPtr)
		{
			/*Length to copy*/
			len = (charPtr - (char*)TempPath);
			strncpy( (char*)temp2,(char*)TempPath,len);/*Need to check strncpy returns some junk*/
			temp2[len] = '\0';
		}
		else
		{
			/*only one dir*/
			strcpy( (char*)temp2,(char*)TempPath);
		}
			
		strcat((char*)temp2,"\\stream.str");

		if(XTVFS_E_NOENT == SAM_IsDir(ARA_SAM_CLIENT_ID,(XCHAR*)TempPath,&is_dir)) /* if file does not exist it is probably being created*/
		{
			/*Not  a streaming directory*/	
			*IsStreamDir = XFALSE;
		}
		else
		{
			/*streaming directory*/
			*IsStreamDir = XTRUE; 		
		}
	}
	else
	{
	
		XDEBUG_LOW_REPORT_0(0u,"Invalid Path");
		status= ARA_INVALID_PATH;
	}
	return status;
}

XLONG AraSetDeviceState()
{
	XLONG status= ARA_OK;
	status= SAM_SetDevicePowerState();

	return status;


}


