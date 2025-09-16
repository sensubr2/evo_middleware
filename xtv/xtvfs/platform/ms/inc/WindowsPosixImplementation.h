/* For some obscure reason _MSC_VER is a must in order for the windows.h header file to compile.*/
#ifndef _WINDOWS_POSIX_IMPLEMENTATION_H
#define _WINDOWS_POSIX_IMPLEMENTATION_H
#ifdef _MSC_VER
#define _WIN32_WINNT 0x0501
#include <windows.h>
#define ULONG_PTR unsigned long *
#include <ntddscsi.h>
#include <time.h>
#endif

/* the following 6 codes are NOT the Linux values.
Theses values are stubs for Windows only */
#define O_RDWR 0x1
#define O_CREAT 0x2
#define O_DIRECT 0x4
#define S_IRWXU 0x1
#define S_IRWXG 0x2
#define S_IRWXO 0x4
/* the following 3 codes are NOT the Linux values.
Theses values are stubs for Windows only */
#define BLKGETSIZE 1   /* device total lba */
#define BLKSSZGET  2 /* sector size of the device*/
#define BLKGETSIZE64 3   /* device device size bytes */

/*  SEEK_SET is used in xtvhdlinux.c (compiled in linux), but is also defined in windows.h .
	That is why SEEK_SET is not defined in this file. 
	The same note goes for :
	*/

typedef		LONGLONG off_t ;
typedef		unsigned int ssize_t  ;
typedef unsigned long u64;
typedef long		__kernel_clock_t; 
typedef __kernel_clock_t	clock_t; 

/** @brief opens the device that is identified by the path name. 
		the other parameters are ignored.
		
	@param[in] path device identifier 
	@param[in] oflag ignored
	@param[in] mode ignored 
		
	@return 0 is ok, -1 otherwise
*/
int open(const char *path, int oflag, int mode) ;

/** @brief execute all kind of different activities, according to the request
	BLKGETSIZE - the size in sectors of the device
	BLKSSZGET   - returns the sector size of the device
	
	@param[in] fd the file descriptor that is associated with a device
	@param[in] request the type of request to execute
	@param[out/in] ptr a pointer to additional parameters
	
	@return always 0
*/
int ioctl(int wpi_handle, int request, void * ptr);

/** @brief closes the device that is associated to given file descriptor
	
	@param[in] fd the file descriptor that is associated with a device
	@return 0 is ok, -1 otherwise
*/
int close(int wpi_handle);

/** @brief does nothing
	
	@param[in] fd the file descriptor that is associated with a device
	@return always 0. 
*/
int fsync(int wpi_handle);

/** @brief moves the current position of the file descriptor
	
	@param[in] fd the file descriptor that is associated with a device
	@param[in] offset an offset in bytes into the file. 
	@param[in] flag ignored
	@return  the new byte offset of the current position 
*/
off_t lseek64(int wpi_handle, off_t offset, int flag);

/**
	@brief reads the specified number of bytes from the device
	
	@param[in] fd the file descriptor that is associated with a device
	@param[in] buffer the buffer to store the read data.
	@param[in] size_asked the size that is asked to be read from the device
	
	@return the number of bytes that were written to the device
*/
ssize_t read(int wpi_handle, void * buffer, ssize_t size_asked);

/**
	@brief writes the specified number of bytes to the device
	
	@param[in] fd the file descriptor that is associated with a device
	@param[in] buffer the buffer that contains the information to write
	@param[in] size_asked the size that is asked to be written to the device
	
	@return the number of bytes that were written to the device
*/
ssize_t write(int wpi_handle, void * buffer, ssize_t size_asked);


/**
	@brief execute a shell command
	
	@param[in] command - the command for execution  

	@return  -1 on error and the return status of the command otherwise.

	currently - do nothing 
*/
int system(const char *command);

#endif