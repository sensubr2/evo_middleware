#include "stdafx.h"
#include "XTVFSAdapter.h"

using namespace xArchiver;

#define CHECK_STATUS_AND_RETURN(st) if (0 != (st)) return false 

//struct sockaddr_in tftpServerSocket;
int TFTPAdapter::socket_ = -1;

TFTPAdapter::TFTPAdapter(const char* serverAddress, int serverPort) {
	if (-1 == socket_) {
		socket_ = Connection::createAsyncUdpSocket();
		set_socket(socket_);
	}

	strcpy(tftpAddr_, serverAddress);
	tftpPort_ = serverPort;
    
	set_tftp_server(tftpAddr_, tftpPort_);
}

TFTPAdapter::~TFTPAdapter() {
}

bool TFTPAdapter::sendfile(const char* filename, const char* targetpath) {
	tFileHandle filehandle;
	if (!XTVFSAdapter::openFile((char *)filename, &filehandle)) return false;

	set_tftp_server(tftpAddr_, tftpPort_);
	tftp_sendfile(filehandle, (char *)targetpath, "octet");

	if (!XTVFSAdapter::closeFile(filehandle))  return false;
	return true;
}

bool TFTPAdapter::recvfile(const char* filename, const char* sourcepath) {
	tFileHandle filehandle;
	if (!XTVFSAdapter::openCreateFile((char *)filename, &filehandle)) return false;

	set_tftp_server(tftpAddr_, tftpPort_);
	tftp_recvfile(filehandle, (char *)sourcepath, "octet");

	if (!XTVFSAdapter::closeFile(filehandle))  return false;
	return true;
}
		
void TFTPAdapter::getTargetFilename(const char* filename, const char* targetdir, char* targetFilename) {
	const char* filenameOnly = strrchr(filename, XTVFSAdapter::PATH_DELIMITER);
	strcpy(targetFilename, targetdir);
	if (NULL == filenameOnly) 
		filenameOnly = filename;
	else filenameOnly++;
	int length = strlen(targetFilename);
	if (XTVFSAdapter::PATH_DELIMITER != targetFilename[length-1]) {
		targetFilename[length] = XTVFSAdapter::PATH_DELIMITER;
		targetFilename[length+1] = '\0';
	}
	strcat(targetFilename, filenameOnly);
}

extern "C" void TFTPcallback(unsigned long bytes_sent, char* user_data) {
	TFTPProgressListener* l((TFTPProgressListener*)user_data);
	l->notify(bytes_sent);
}

void TFTPAdapter::setProgressListener(TFTPProgressListener* listener) {
	listener_ = listener;
	if (listener_) {
		set_progress_callback(TFTPcallback, (char*)listener);
	} else {
		set_progress_callback(NULL, NULL);
	}
}
