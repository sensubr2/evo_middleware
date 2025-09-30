#include "stdafx.h"

using namespace xArchiver;

static int posixFlagsToXTVFS(int posixFlags) {
	xtvfsMode retVal = 0;

	if (posixFlags & O_WRONLY)
		retVal = retVal | XFS_MODE_WR_ONLY;

	if (posixFlags & O_RDWR)
		retVal = retVal | XFS_MODE_RDWR;

	if (posixFlags & O_APPEND)
		retVal = retVal | XFS_MODE_APPEND;

	if (posixFlags & O_CREAT)
		retVal = retVal | XFS_MODE_CREATE;

	if (posixFlags & O_TRUNC)
		retVal = retVal | XFS_MODE_TRUNCATE;


	return retVal;
}


DFSFile::DFSFile(const char* fname, int flags)
: XFSFile(fname, posixFlagsToXTVFS(flags) | XFS_MODE_DFS) {
}

DFSFile::~DFSFile() {
}

int DFSFile::read(void *buffer, unsigned int count) {
	return XTVFS_Read(handle_, (char*) buffer, count);
}

int DFSFile::write(const void *buffer, unsigned int count) {
	return XTVFS_Write(handle_, (char*) buffer, count, (XTVFS_Trans)-1);
}

