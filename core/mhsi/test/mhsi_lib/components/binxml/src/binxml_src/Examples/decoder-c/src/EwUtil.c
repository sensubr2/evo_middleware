#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef WIN32
	#include <sys/stat.h>
#else
 #ifdef LINUX
 	#include <sys/stat.h> 
 #endif
#endif

#include "EwUtil.h"



/**---------------------------------------------------------------------------.
 * Case insensitive ASCII string comparison 
 * @param src1 : first string
 * @param src2 : second string
 * @return int  : 1 if strings are equal, 0 otherwise.
 **/
int streql(const char* src1, const char* src2){
	int i = 0;
	int len = strlen(src1);
	unsigned char s1,s2;
	while (src1[i]) {
		if (src1[i] != src2[i]){
			if (src1[i]>64 && src1[i]<91)
				s1= src1[i] + 32;
			else
				s1 = src1[i];
			if (src2[i]>64 && src2[i]<91)
				s2 = src2[i] + 32;
			else
				s2 = src2[i];
			if (s1 != s2)
				return 0;
		};
		i++;
	}
	return 1;
}


	

/**---------------------------------------------------------------------------.
 * Returns the size of a file in bytes.
 * @param filename : full file path and name
 * @return int  : size of the file in bytes. -1 if error.
 **/
int getFileSize(char* filename) {
	#ifdef WIN32
		struct _stat stat;
		int size;
		int result=_stat(filename, &stat);
		if (result == 0){
			size=stat.st_size;
			return size;
		}
		else
			return -1;
	#elif _WIN32_WCE
		int size;
 		FILE* file = fopen(filename, "r");
		if (file) {
			fseek(file, 0, SEEK_END);
 			size = ftell(file);
 			fclose(file);
 			return size;
 		}
		else {
 			return -1;
		}
	#else
	 #ifdef LINUX
	  	int size;
 		FILE* file = fopen(filename, "r");
 		if (file) {
 			fseek(file, 0, SEEK_END);
 			size = ftell(file);
 			fclose(file);
 			return size;
 		}
 		else
 			return -1;
 	 #else
 	 	printf("Platform is not supported.\n");
		return -1;
 	 #endif
	#endif
}


/**---------------------------------------------------------------------------.
 * Allocates a buffer and fills it with the file content pointed by filename.
 * @param *filename : name of the file
 * @param *piSize : will be filled with the allocated buffer size
 * @return unsigned char*  : the buffer, which must be free'd by function user.
 **/
unsigned char* openAndLoadFileInBuffer(char *filename,unsigned int *piSize) {
	unsigned char *buffer = 0;
	*piSize = getFileSize(filename);
	if ((int)*piSize > 0) {
		buffer = (unsigned char *)malloc(*piSize + 1);

		if (buffer) {
			FILE *fInput=fopen(filename,"rb");
			if (fInput) {
				fread(buffer,1, *piSize, fInput);
				fclose(fInput);
				return buffer;
			}
			free(buffer);
		};
		return 0;
	}
    else{
        *piSize = 0;
		return buffer;
    }

}




/**---------------------------------------------------------------------------.
 * Creates a directory - cross platform Windows/Linux
 * @param szDirPath : directory path to create
 **/
void createDir(const char* szDirPath) {
#ifdef WIN32
	mkdir(szDirPath);
#else
	mkdir(szDirPath, S_IRWXU);
#endif
}



/**---------------------------------------------------------------------------.
 * ASCII String lower-case transformation
 * @param dst : the destination string, must be preallocated of the same size as 'src' string
 * @param src : string to convert
 * @return char*  : converted string. Redundant for convenience. 
 **/
char* strlwrascii(char* dst, char* src) {
	int i;
	int len = strlen(src);
	for (i = 0; i < len; i++)
		if (src[i]>64 && src[i]<91)
			dst[i] = src[i] + 32;
		else
			dst[i] = src[i];
	dst[len] = 0;
	return dst;
}
