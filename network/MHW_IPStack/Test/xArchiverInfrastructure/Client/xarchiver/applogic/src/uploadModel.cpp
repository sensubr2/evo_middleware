#include "stdafx.h"
#include "uploadModel.h"
#include <xarch_config.h>

using namespace xArchiver;

#define CHECK_TRUE(x) do { if (!(x)) return; } while(0)

static const int PROGRESS_STEP = 5;

UploadModel::UploadModel() : 
uploadCompListener_(NULL), downloadCompListener_(NULL), sid_(0xFFFF), op_(OP_CANCEL), activeCatalogHandle_(0), activeProgramHandle_(0) {
	localFolder_[0] = 0;
}


bool UploadModel::uploadFile(const char* fileName, const char* serverPath, const char* serverAddr, unsigned short serverPort) {
	TFTPAdapter tftp(serverAddr, serverPort);
	TransferMonitor listener(PROGRESS_STEP, activeCatalogHandle_, activeProgramHandle_); 
	tftp.setProgressListener(&listener);
	return tftp.sendfile(fileName, serverPath);
}

const char* getFilenameFromPath(const char* path, const char* separator) {
	const char* filePart = path;
	const char* delim;
	int sepLen = strlen(separator);

	while(delim = strstr(filePart, separator))
		filePart = delim + sepLen;

	return filePart;
}

bool UploadModel::downloadFile(const char* fileName, 
							   const char* serverPath, 
							   const char* serverAddr, 
							   unsigned short serverPort,
							   TransferMonitor* pListener) {
	TFTPAdapter tftp((char*)serverAddr, serverPort);
	tftp.setProgressListener(pListener);
	return tftp.recvfile((char*)fileName, (char*)serverPath);
}


void UploadModel::setActiveEntry(unsigned long catalogHandle, unsigned short programHandle)
{
	activeCatalogHandle_ = catalogHandle;
	activeProgramHandle_ = programHandle;
}

static bool getConnectionInfo(Message& msg, 
							  char* serverAddrStr, 
							  unsigned short& serverPort,
							  const char** serverFolder) {
	unsigned long serverAddr;
	if (!msg.getULongProp(PROP_SERVER_ADDR, serverAddr))
		return false;

	//TODO: redo properly!!!
	char* pServerAddr = (char*)&serverAddr;
	sprintf(serverAddrStr, "%d.%d.%d.%d", pServerAddr[0], pServerAddr[1], pServerAddr[2], pServerAddr[3]);

	if (!msg.getUShortProp(PROP_SERVER_PORT, serverPort))
		return false;

	if (!msg.getStringProp(PROP_SERVER_FOLDER, (const unsigned char*&)*serverFolder))
			return false;

	return true;
}

void UploadModel::startChunkUpload(Message& msg) {
	//TODO: error handling
	XTVFSAdapter::changeDirectory((char*)localFolder_);

	char* contentFileName;
	XTVFSAdapter::getContentFilename(&contentFileName);

	char serverAddrStr[20];
	unsigned short serverPort;
	const char* serverFolder;
	getConnectionInfo(msg, serverAddrStr, serverPort, &serverFolder);

	//TODO: restore when VFS Posix IO support is ready
	//uploadFile(contentFileName, (char*)serverFolder, serverAddrStr, serverPort);

	if (uploadCompListener_) 
		uploadCompListener_->notify(this);
}

void UploadModel::startChunkDownload(Message& msg) {
	char serverAddrStr[20];
	unsigned short serverPort;
	const char* srvPath;
	getConnectionInfo(msg, serverAddrStr, serverPort, &srvPath);
	char localPath[XTVFSAdapter::MAX_PATH_LENGTH];

	XTVFSAdapter::changeDirectory((char*)localFolder_);
	char* contentFilename;
	XTVFSAdapter::getContentFilename(&contentFilename);
	sprintf(localPath, "%s", contentFilename);
	
	unsigned long fileSize = 0;
	PscAdapter::getFileSize((tXCatalogHandle)activeCatalogHandle_, activeProgramHandle_, &fileSize);
	TransferMonitor *pListener = new TransferMonitor(fileSize, PROGRESS_STEP, activeCatalogHandle_, activeProgramHandle_); 

	//TODO: restore when VFS Posix IO support is ready
	//downloadFile(localPath, srvPath, serverAddrStr, serverPort, pListener);

	delete pListener;

	if (downloadCompListener_) 
		downloadCompListener_->notify(this);
}

void UploadModel::startMetadataUpload(Message& msg) {
	//TODO: error handling
	CHECK_TRUE(XTVFSAdapter::changeDirectory((char*)localFolder_));

	char serverAddrStr[20];
	unsigned short serverPort;
	const char* serverFolder;
	getConnectionInfo(msg, serverAddrStr, serverPort, &serverFolder);
	char tftpPath[255];

	char* metadataFileName;
	while(XTVFSAdapter::getNextMetadataFilename(&metadataFileName)) {
		const char* fileName = getFilenameFromPath(metadataFileName, "\\");
		sprintf(tftpPath, "%s\\%s", serverFolder, fileName);
		CHECK_TRUE(uploadFile(metadataFileName, tftpPath, serverAddrStr, serverPort));
	}

	if (uploadCompListener_) 
		uploadCompListener_->notify(this);
}


void UploadModel::startMetadataDownload(Message& msg) {
	char serverAddrStr[20];
	unsigned short serverPort;
	const char* srvPath;
	getConnectionInfo(msg, serverAddrStr, serverPort, &srvPath);
	char localPath[XTVFSAdapter::MAX_PATH_LENGTH];

	const char* fileName = getFilenameFromPath((const char*)srvPath, "\\");
	sprintf(localPath, "%s%c%s", localFolder_, XTVFSAdapter::PATH_DELIMITER, fileName);

	downloadFile(localPath, srvPath, serverAddrStr, serverPort, NULL);

	if (downloadCompListener_) 
		downloadCompListener_->notify(this);
}



void UploadModel::setUploadCompletionListener(CompletionListener* l) {
	uploadCompListener_ = l;
}

void UploadModel::setDownloadCompletionListener(CompletionListener* l) {
	downloadCompListener_ = l;
}

void UploadModel::setSessionID(tSessionID sid) {
	sid_ = sid;
}

tSessionID UploadModel::getSessionID() {
	return sid_;
}


bool UploadModel::setLocalFolder(const unsigned char* folder) {
	if (!folder) return false;
	if (strlen((const char*)folder) > MAX_PATH_LENGTH) return false;
	strcpy((char*)localFolder_, (const char*)folder);
	return true;
}

const unsigned char* UploadModel::getLocalFolder() {
	return localFolder_;
}

void UploadModel::setOperation(ModelOperation op) {
	op_ = op;
	switch(op_) {
	case OP_UPLOAD:
		setPSCStatus(E_UPLOADING);
		break;
	case OP_DOWNLOAD:
		setPSCStatus(E_DOWNLOADING);
		break;
	}
}

void UploadModel::setPSCStatus(unsigned short status)
{
	EpgMessageCode msgCode = E_PROGRESS_UPDATE;
	switch (status) {
		case E_DOWNLOADING:
			msgCode = E_START_DOWNLOAD;
			break;
		case E_UPLOADING:
			msgCode = E_START_UPLOAD;
			break;
		case E_ARCH_LOCAL:
			unsigned short prevStatus;
			PscAdapter::getArchiveStatus((tXCatalogHandle)activeCatalogHandle_ ,activeProgramHandle_ ,&prevStatus);
			switch (prevStatus) {
			case E_DOWNLOADING:
				msgCode = E_FINISH_DOWNLOAD;
				break;
			case E_UPLOADING:
				msgCode = E_FINISH_UPLOAD;
				break;
			}
	}
	PscAdapter::setArchiveStatus((tXCatalogHandle)activeCatalogHandle_ ,activeProgramHandle_ ,status, msgCode);
}

unsigned long serialHash(char* s) {
	static const int HASH_SIZE = 4;
	char retVal[HASH_SIZE];
	memset(retVal, 0, sizeof(retVal));

	for(int pos = 0; *s; ++s, pos = (++pos) % HASH_SIZE) {
		retVal[pos] ^= *s;
	}
	unsigned long longVal = 0;
	memcpy(&longVal, retVal, HASH_SIZE);
	return longVal;
}

unsigned long UploadModel::getClientID() {
	static unsigned long clientID = 0;
	if (!clientID) {
		char buff[64];
		memset(buff, 0, sizeof(buff));
		XSTATUS st = XHddLowGetSerialNumber(0, buff);
		if (XSTATUS_OK != st) return 0;
		clientID = serialHash(buff);
	}
	return clientID; 
}


void UploadModel::getContentID(unsigned short serviceKey, 
						 unsigned long nominalTime,
						 unsigned char* buff) {
	 sprintf((char*)buff, "%X_%X", serviceKey, nominalTime);
}
