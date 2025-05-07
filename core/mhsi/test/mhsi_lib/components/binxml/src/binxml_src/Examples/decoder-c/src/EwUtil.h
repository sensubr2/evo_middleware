/** Utilities for samples.
 * @file   EwUtil.h
 *******************************************************************************/

#ifndef EWUTIL_H
#define EWUTIL_H

/*******************************************************************************
 * Includes
 *******************************************************************************/
#ifdef WIN32    /* for 'mkdir' call  in createDir function */
	#include <direct.h>
#else
	#include <dirent.h>
#endif	


/*******************************************************************************
 * Defines
 *******************************************************************************/
/* max number of chars of a decoded leaf*/
#define LOCAL_STRING_BUFFER 5000



/*******************************************************************************
 * Functions
 *******************************************************************************/
#ifdef  __cplusplus
extern "C" {
#endif

    int streql(const char* src1, const char* src2);
    unsigned char* openAndLoadFileInBuffer(char *filename,unsigned int *piSize);
    void createDir(const char* szDirPath);
    char* strlwrascii(char* dst, char* src);
    int getFileSize(char* szFilename);
#ifdef  __cplusplus
}
#endif



#endif





