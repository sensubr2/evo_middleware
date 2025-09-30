#include "stdafx.h"

using namespace xArchiver;


TFTPAdapter::TFTPAdapter(const char* serverAddress, int serverPort) {
}

TFTPAdapter::~TFTPAdapter() {
}

bool TFTPAdapter::sendfile(const char* filename, const char* targetdir) {
	return true;
}

bool TFTPAdapter::recvfile(const char* filename, const char* sourcepath) {
	return true;
}

void TFTPAdapter::getTargetFilename(const char* filename, const char* targetdir, char* targetFilename) {
}

void TFTPAdapter::setProgressListener(TFTPProgressListener* listener) {

}
