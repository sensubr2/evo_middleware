#define WIN32_LEAN_AND_MEAN		// Exclude rarely-used stuff from Windows headers
#define _CRT_SECURE_NO_DEPRECATE
#define _SCL_SECURE_NO_DEPRECATE


// TODO: reference additional headers your program requires here

#include "XTVFSAdapter.hpp"
#include <xtvfsapi.h>

using namespace NDS_NS;

bool XTVFSAdapter::readFileToBuffer(char* path, char* buff, unsigned int length) {
	xtvfsFile handle;
	XTVFSSTATUS stat = XTVFS_Open(path, XFS_MODE_RDWR, 0, &handle);
	if (stat != XTVFS_SUCCEED) return false;

	unsigned int count  = XTVFS_Read(handle, buff, length);
	if (count != length) return false;

	stat =  XTVFS_Close(handle);
	if (stat != XTVFS_SUCCEED) return false;

	return true;
}

bool XTVFSAdapter::deleteFile(char* path) {
	XTVFSSTATUS stat = XTVFS_SUCCEED;
	stat = XTVFS_Delete(path);
	if (stat != XTVFS_SUCCEED) return false;
	return true;
}
