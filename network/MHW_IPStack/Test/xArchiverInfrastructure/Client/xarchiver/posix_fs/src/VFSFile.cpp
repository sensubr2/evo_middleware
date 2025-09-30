#include "stdafx.h"

using namespace xArchiver;

VFSFile::VFSFile(const char* fname, int flags)
: XFSFile(fname, XFS_MODE_RDWR | XFS_MODE_VFS) {
}

VFSFile::~VFSFile() {
}

int VFSFile::read(void *buffer, unsigned int count) {
	return XTVFS_Read(handle_, (char*) buffer, count);
}

int VFSFile::write(const void *buffer, unsigned int count) {
	return XTVFS_Write(handle_, (char*) buffer, count, (XTVFS_Trans)-1);
}

