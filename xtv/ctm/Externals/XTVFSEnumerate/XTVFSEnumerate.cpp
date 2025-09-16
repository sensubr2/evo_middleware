#include "stdafx.h"

using namespace NDS_NS;

const char XTVFSEnumerate::CONTENT_EXTENSION1[] = "STR";
const char XTVFSEnumerate::CONTENT_EXTENSION2[] = "str";
char XTVFSEnumerate::filenames_[MAX_FILES_IN_DIRECTORY][IP_DEFS_MAX_HTTP_URL_LEN];
unsigned int XTVFSEnumerate::counter_;
unsigned int XTVFSEnumerate::iterCounter_;
bool XTVFSEnumerate::isErrorOccur_;

int XTVFSEnumerate::XTVFSEnumerate_FileEnum(char *path, xtvfsStatusObject *pstat) {
	if (MAX_FILES_IN_DIRECTORY > counter_+1)
		strcpy(filenames_[counter_++], path);
	else isErrorOccur_ = true;
	return 0;
}

void XTVFSEnumerate::clear() {
	isErrorOccur_ = false;
	counter_ = 0;
	iterCounter_ = 0;
	filenames_[0][0] = '\0';
}

bool XTVFSEnumerate::enumerate(char* dir) {
	clear();
	CHECK_STATUS_AND_RETURN(XTVFS_Enumerate(dir, XTVFS_MATCH_FILES, "*.*", 1, XTVFSEnumerate_FileEnum), 
		false);
	return true;
}

bool XTVFSEnumerate::next(char** path, IMPEXP_AssetFileType* type) {
	if (isErrorOccur_ || (counter_ == iterCounter_)) return false;
	*path = XTVFSEnumerate::filenames_[iterCounter_++];
	*type = isContentFile(*path) ? IMPEXP_CONTENT : IMPEXP_METADATA;
	return true;
}

bool XTVFSEnumerate::isContentFile(const char* filename) {
	if (strlen(filename) <= 3) return false;
	const char* extention = filename + strlen(filename) - 3;
	return !strncmp(extention, CONTENT_EXTENSION1 , 3) || !strncmp(extention, CONTENT_EXTENSION2 , 3);
}
