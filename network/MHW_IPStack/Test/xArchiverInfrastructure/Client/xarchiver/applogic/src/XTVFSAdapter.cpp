#include "stdafx.h"
#include "XTVFSAdapter.h"

using namespace xArchiver;

#define CHECK_STATUS_AND_RETURN(st) if (0 != (st)) return false 
const char CONTENT_EXTENSION1[] = "STR";
const char CONTENT_EXTENSION2[] = "str";

char XTVFSAdapter::filenames_[MAX_DIRECTORY_FILES][MAX_PATH_LENGTH];
unsigned int XTVFSAdapter::counter_;
unsigned int XTVFSAdapter::iterCounter_;
bool XTVFSAdapter::isErrorOccur_;

int XTVFSAdapter::XTVFSAdapter_FileEnum(char *path, xtvfsStatusObject *pstat) {
	if (isContentFile(path)) {
		strcpy(filenames_[0], path);
	} else {
		if (MAX_DIRECTORY_FILES > counter_+1)
			strcpy(filenames_[++counter_], path);
		else isErrorOccur_ = true;
	}
	return 0;
}	

bool XTVFSAdapter::changeDirectory(char* dir) {
	init();
	CHECK_STATUS_AND_RETURN(XTVFS_Enumerate(dir, XTVFS_MATCH_FILES, "*.*", 1, XTVFSAdapter_FileEnum));
	return true;
}

bool XTVFSAdapter::getContentFilename(char** contentFilename) {
	if (isErrorOccur_ || ('\0' == filenames_[0][0])) return false;
	*contentFilename = filenames_[0];
	return true;
}

bool XTVFSAdapter::getNextMetadataFilename(char** metadataFilename) {
	if (isErrorOccur_ || (counter_ == iterCounter_)) return false;
	*metadataFilename = XTVFSAdapter::filenames_[++iterCounter_];
	return true;
}

bool XTVFSAdapter::isContentFile(const char* filename) {
	if (strlen(filename) <= 3) return false;
	const char* extention = filename + strlen(filename) - 3;
	return !_strnicmp(extention, CONTENT_EXTENSION1 , 3) || 
		!_strnicmp(extention, CONTENT_EXTENSION2 , 3);
}

void XTVFSAdapter::init() {
	isErrorOccur_ = false;
	counter_ = 0;
	iterCounter_ = 0;
	filenames_[0][0] = '\0';
}

static bool openFileHelper(char* filename, tFileHandle* handle, int mode) {
	int fh = open(filename, mode);
	if (fh >= 0) {
		*handle = fh;
		return true;
	} else {
		return false;
	}
}

bool XTVFSAdapter::openFile(char* filename, tFileHandle* handle) {
	return openFileHelper(filename, handle, O_RDWR);
}

bool XTVFSAdapter::openCreateFile(char* filename, tFileHandle* handle) {
	return openFileHelper(filename, handle, O_RDWR | O_CREAT | O_TRUNC);
}

bool XTVFSAdapter::closeFile(tFileHandle handle) {
	return (0 == close(handle));
}

