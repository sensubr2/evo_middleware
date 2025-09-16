#include <stdio.h>
#include "xtvfsapi.h"

XTVFSSTATUS XFS_Open(char *filename,xtvfsMode mode, XI64* pfilesize, xtvfsFile *handle) {
FILE *fp;

if (mode == 128) {
	if( fp = fopen (filename, "r") ) {
		fclose(fp);
		if ( (*handle = (xtvfsFile *) fopen(filename, "rb")) ) {
			return  XTVFS_SUCCEED;
		} else { 
			return XTVFS_ERROR;
		}
	} else {
		return XTVFS_ERROR;
	}
} else if(mode == 4228) {
	if ( (*handle = (xtvfsFile *) fopen(filename, "ab+")) ) {
			return  XTVFS_SUCCEED;
		} else { 
			return XTVFS_ERROR;
		}
}

}

//=====================================================================

XTVFSSTATUS XTVFS_Delete(char *fileName) {

	if ( remove(fileName) == -1 ) {
			return XTVFS_ERROR;
	}
	
	return XTVFS_SUCCEED;
}

//=====================================================================

XTVFSSTATUS XTVFS_Rename(char *oldFileName,char *newFileName) {

	if ( rename(oldFileName, newFileName) == 0) {
    		return XTVFS_SUCCEED;
	} else {
		return XTVFS_ERROR;
	}
}

//=====================================================================


XTVFSSTATUS XFS_IsDir ( char* path, Nboolean* b_dir ) {
	FILE *fp;
	if( (fp = fopen(path,"r")) == NULL) {
		return XTVFS_E_NOENT;
	}
	fclose(fp);
	return XTVFS_SUCCEED;
}

//=====================================================================

XTVFSSTATUS XTVFS_RequiredAlignment(XULONG* pReqAlign, XULONG* pSectorSize) {
	* pReqAlign = 32;
	* pSectorSize = 512;
	return XTVFS_SUCCEED;
}

//=====================================================================


XTVFSSTATUS XTVFS_GetSize(xtvfsFile handle,XI64 *size) {
	long this_size = 0;
	int i;
	this_size = ftell(handle);
	fseek(handle, 0, SEEK_END);
	size->DontUseIt[1]	=	0;
	size->DontUseIt[0]	=	(long)ftell(handle);
	i=fseek(handle, this_size, SEEK_SET);
	return XTVFS_SUCCEED;
}

//=====================================================================



int XTVFS_Write(xtvfsFile handle,char *buffer,int numbytes,XTVFS_Trans trans_handle) {
	return fwrite(buffer, 1, numbytes, handle);
}


//=====================================================================

XTVFSSTATUS XTVFS_GetLastError(void) {
	return XTVFS_SUCCEED;
}

//=====================================================================

int XTVFS_Read(xtvfsFile handle,char *buffer, int numbytes) {
	return fread(buffer, 1, numbytes, handle);
}

//=====================================================================


XTVFSSTATUS XTVFS_Close(xtvfsFile handle) {

if(handle != NULL) {
	if ( fclose( handle) == 0 ) {
		return XTVFS_SUCCEED;
	} else {
		return XTVFS_ERROR;
	}
}

return XTVFS_SUCCEED;
}

//=====================================================================


XTVFSSTATUS XTVFS_Flush(xtvfsFile handle) {
	if ( fflush( (FILE *) handle) == 0 ) {
		return XTVFS_SUCCEED;
	} else {
		return XTVFS_ERROR;
	}

}

//=====================================================================

XTVFSSTATUS XTVFS_Seek(xtvfsFile handle, XI64* offset, XFS_SEEK_MODE origin, XI64* newOffset) {
		if(fseek(handle, (long)offset->DontUseIt[0], SEEK_SET) == 0) {
			return XTVFS_SUCCEED;
		} else {
			return XTVFS_ERROR;
		}
	return XTVFS_ERROR;
}


//=====================================================================

XTVFSSTATUS XTVFS_GFirst( xtvfsStatusObject *statobj,char *pattern) {

	return XSTATUS_OK;
}

//=====================================================================

XTVFSSTATUS XTVFS_GDone(xtvfsStatusObject *statobj) {

	return XSTATUS_OK;
	
}

//=====================================================================

XTVFSSTATUS XTVFS_GNext(xtvfsStatusObject *statobj) {

	return XSTATUS_OK;

}

//=====================================================================





