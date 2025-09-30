#include "stdafx.h"

using namespace xArchiver;

XFSFile::XFSFile(const char* fname, xtvfsMode mode) 
: mode_(mode) {
	strcpy(filename_, fname);
}


XFSFile::~XFSFile() {
	close();
}

int XFSFile::open() {
	XTVFSSTATUS stat =  XTVFS_Open((char*)filename_, mode_, NULL, &handle_);
	if (stat != XTVFS_SUCCEED) {
		handle_ = -1;
		return -1;
	}
	return 0;
}

int XFSFile::close() {
	XTVFSSTATUS stat = XTVFS_Close(handle_);
	return (stat == XTVFS_SUCCEED) ? 0 : -1;
}

void XI64GetInt64(XI64* xi, __int64* i) {
	long high;
	unsigned long low;
	XI64GetLong(xi, &high, &low);
	*i = low;
}

void XI64SetInt64(XI64* xi, __int64* i) {
	long high = 0;
	unsigned long low = *i;
	XI64SetLong(xi, high, low);
}

__int64 XFSFile::lseek(__int64 offset, int origin) {

	XFS_SEEK_MODE xfs_origin;
	switch (origin) {
		case SEEK_SET:
			xfs_origin = XFS_SEEK_MODE_SET;
			break;
		case SEEK_CUR:
			xfs_origin = XFS_SEEK_MODE_CUR;
			break;
		case SEEK_END:
			xfs_origin = XFS_SEEK_MODE_END;
			break;
	}


	XI64 xiOffset;
	XI64SetInt64(&xiOffset, &offset);
	XI64 newoffset;

	XTVFSSTATUS stat = XTVFS_Seek(handle_, &xiOffset, xfs_origin, &newoffset);
	__int64 retval;
	if (stat == XTVFS_SUCCEED) {
		XI64GetInt64(&newoffset, &retval);
	} else {
		retval = -1;
	}
	return retval;
}

__int64 XFSFile::tell() {
	__int64 offset = 0;
	return lseek(offset, SEEK_CUR);
}

int XFSFile::eof() {
	return 0;
}
