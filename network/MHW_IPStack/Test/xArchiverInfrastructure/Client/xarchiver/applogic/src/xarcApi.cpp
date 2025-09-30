#include "stdafx.h"
//#include "pscadapter.h"
using namespace xArchiver;

static const char REMOTE_ADDR[]="127.0.0.1";
static const char LOCAL_ADDR[]="127.0.0.1";
static const char TCP_FILE_TRANSFER_SERVER[]="10.63.25.3";
static const int TCP_FILE_TRANSFER_PORT=1500;

static const unsigned short REMOTE_PORT = CLIENT_HANDSHAKE_PORT;
static const unsigned short LOCAL_PORT = 0;

enum EPG_OP_CODE {
	OP_DELETE_LOCAL_COPY = 127
};

static XSTATUS BackupResorePlannerEntry(XCATHANDLE cat_handle, XPROGHANDLE prog_handle,XBOOL doBackup);
static XSTATUS DeleteLocalCopy(XCATHANDLE cat_handle, XPROGHANDLE prog_handle);


XSTATUS DLM_BackupPlannerEntry(XCATHANDLE cat_handle, 
							   XPROGHANDLE prog_handle,
							   XBOOL doBackup) 
{
	unsigned char dir[300];
	tFileHandle fileHandle;

	if(PscAdapter::getDirectory(cat_handle,prog_handle,dir))
		o_printf("Current dir %s\n",dir);
	else
		o_printf("Get current dir failed");

	char * localFileName;
	if(XTVFSAdapter::changeDirectory((char*)dir))
		o_printf("Changed directory successed\n");
	else
		o_printf("Change directory failed\n");

	if(XTVFSAdapter::getNextMetadataFilename(&localFileName))
		o_printf("meta data file name %s \r\n" , localFileName);
	else
		o_printf("Get next metadata failded");

	/*if(XTVFSAdapter::openCreateFile("temp.tmp",&fileHandle))
	{
		o_printf("File handle : %d \n",fileHandle);

		int res = write(fileHandle,"misha",5);

		o_printf("wrote %d chars",res);

		XTVFSAdapter::closeFile(fileHandle);
		
	}
	else
		o_printf("File creation failed!");*/

	IFileTransfer * tcpTransfer = new TcpFileTransfer();

	o_printf("Starting file play...\n");
	

	char destFileName[] = "test2.zip";
	char destNewFileName[] = "local.tmp";

	o_printf("Sendig request for file named : %s on server...\n Will be saved on stb with name : %s\n", destFileName,localFileName);

	if(tcpTransfer->recieveFile(destFileName,localFileName,TCP_FILE_TRANSFER_SERVER,TCP_FILE_TRANSFER_PORT))
	{
		o_printf("Operation successfull!!!!\n");

		o_printf("Trying to send file back to server , dest file will be : %s \n" ,destNewFileName );

		if(tcpTransfer->sendFile(localFileName,destNewFileName,TCP_FILE_TRANSFER_SERVER,TCP_FILE_TRANSFER_PORT))
			o_printf("Both operations were successfully finished!\n");
		else
			o_printf("sendFile operation failed!!\n" );

	}
	else
		o_printf("Operation faild!!!!\n");

	o_printf("End file play");
	
	delete tcpTransfer;

	return 1;
}


static XSTATUS BackupResorePlannerEntry(XCATHANDLE cat_handle, XPROGHANDLE prog_handle,XBOOL doBackup) {
	UploadDetails details;
	unsigned char directory[XTVFSAdapter::MAX_PATH_LENGTH];

	static ConnPoint localCP(LOCAL_ADDR, LOCAL_PORT);
	static ConnPoint remoteCP(REMOTE_ADDR, REMOTE_PORT);
	static Connection conn(localCP, remoteCP, NULL);

	//Get from PSC upload details
	if (!PscAdapter::getUploadDetails(cat_handle, prog_handle, details)) return XSTATUS_ERROR;
	Message msgUpReq(details.clientId, (doBackup) ? MSG_UPLOAD_TRIGGER : MSG_DOWNLOAD_TRIGGER);
	msgUpReq.setUShortProp(PROP_CLIENT_REQ, 1); //Meir: [Hardcoded] must be changed at UploadReqCont
	msgUpReq.setULongProp(PROP_NOMINAL_TIME, details.nominalTime);
	msgUpReq.setUShortProp(PROP_SERVICE_KEY, details.serviceKey);
	msgUpReq.setUShortProp(PROP_START_GUARD_TIME, details.startGuardTime);
	msgUpReq.setUShortProp(PROP_END_GUARD_TIME, details.endGuardTime);
	msgUpReq.setStringProp(PROP_REC_TITLE, Message::strDuplicate(details.title));
	msgUpReq.setULongProp(PROP_CATALOG_HANDLE, (unsigned long)cat_handle);
	msgUpReq.setUShortProp(PROP_PROGRAM_HANDLE, (unsigned short)prog_handle);

	//Get from PSC directory path
	if (!PscAdapter::getDirectory(cat_handle, prog_handle, directory)) return XSTATUS_ERROR;
	PscAdapter::setProgress(cat_handle, prog_handle, 0);

	msgUpReq.setStringProp(PROP_LOCAL_FOLDER, Message::strDuplicate(directory));

	if (!conn.sendMessage(msgUpReq)) {
		printf("conn.sendMessage...ERROR\n");
		return XSTATUS_ERROR;
	}
	return XSTATUS_OK;
}


static bool truncateFile(char* fname) {
	tFileHandle handle;
	if (!XTVFSAdapter::openCreateFile(fname, &handle))
		return false;

	if (!XTVFSAdapter::closeFile(handle))
		return false;

	return true;
}

static XSTATUS DeleteLocalCopy(XCATHANDLE cat_handle, XPROGHANDLE prog_handle) {
	unsigned char directory[XTVFSAdapter::MAX_PATH_LENGTH]; 
	
	if (!PscAdapter::getDirectory(cat_handle, prog_handle, directory))
		return XSTATUS_ERROR;

	if (!XTVFSAdapter::changeDirectory((char*)directory))
		return XSTATUS_ERROR;

	char* contentFileName;
	if (!XTVFSAdapter::getContentFilename(&contentFileName))
		return XSTATUS_ERROR;

	//if (!truncateFile(contentFileName))
	//	return XSTATUS_ERROR;

	char* mdFileName;
	while(XTVFSAdapter::getNextMetadataFilename(&mdFileName)) {
		if (!truncateFile(mdFileName))	return XSTATUS_ERROR;		
	}

	if (!PscAdapter::setOpCode(cat_handle, prog_handle, 0))
		return XSTATUS_ERROR;

	if (!PscAdapter::setArchiveStatus(cat_handle, prog_handle, E_ARCH_REMOTE, E_PROGRESS_UPDATE))
		return XSTATUS_ERROR;
	
	return XSTATUS_OK;
}



XSTATUS DLM_RestorePlannerEntry(void *ptr)
{
	//Get from PSC download details

	//Get from PSC directory path ??
	return XSTATUS_OK;
}

XSTATUS DLM_RestorePercentage(int *per)
{
	*per = 10;
	return XSTATUS_OK;
}

