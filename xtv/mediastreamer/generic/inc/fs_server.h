/*****************************************************************************\
  Copyright (C) 2005  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Purpose: File System Server H file 

  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $
  
\*****************************************************************************/

#ifndef _FS_SERVER_H_
#define _FS_SERVER_H_


/*****************************************************************************\
  \Include files
\*****************************************************************************/

/* system include files */

/* project include files */
#ifdef XTVSER_FEATURE_SAM
#include "sam.h"
#endif

#include "xtvfsapi.h"       /* for XTVFS system calls */ 
#include "ms_types.h"
#include "ms_utils.hpp" /* for 'XI64Hi' and 'XI64Low' functions use */      
#include "ms_port_vfs.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/*
  FS Server status options:
    
  E_FSSERVER_STATUS_SUCCESS
  Operation succeeded and no error was returned
        
  E_FSSERVER_STATUS_EOF
  End of file was reached
          
  E_FSSERVER_STATUS_BOF
  Beginning of file was reached
          
  E_FSSERVER_STATUS_ERROR
  Operation failed
          
  E_FSSERVER_STATUS_INVALID_FILE_HANDLE_ERROR
  Invalid file handle
          
  E_FSSERVER_STATUS_FILE_IO_ERROR
  File I/O error, possibly because the disk is full
  or due to DMA failure
          
  E_FSSERVER_STATUS_FILE_NOT_FOUND_ERROR
  File is not found or the path to file is not found    
          
  E_FSSERVER_STATUS_INVALID_ALIGNMENT
  File alignment does not meet the required alignment   
          
  E_FSSERVER_STATUS_NEGATIVE_FILE_PTR
  Seek to negative file pointer attempted
          
  E_FSSERVER_STATUS_INVALID_ARGUMENT
  Wrong function parameters

  E_FSSERVER_STATUS_PERMISSION_DENIED
  File permission denied  
*/
typedef enum _FSSERVER_STATUS
{
    E_FSSERVER_STATUS_INVALID = 0,
    
    E_FSSERVER_STATUS_SUCCESS,
    E_FSSERVER_STATUS_EOF,
    E_FSSERVER_STATUS_BOF,
    E_FSSERVER_STATUS_ERROR,
    E_FSSERVER_STATUS_INVALID_FILE_HANDLE_ERROR,
    E_FSSERVER_STATUS_FILE_IO_ERROR,
    E_FSSERVER_STATUS_FILE_NOT_FOUND_ERROR,
    E_FSSERVER_STATUS_INVALID_ALIGNMENT,
    E_FSSERVER_STATUS_NEGATIVE_FILE_PTR,
    E_FSSERVER_STATUS_INVALID_ARGUMENT,
    E_FSSERVER_STATUS_PERMISSION_DENIED,
    E_FSSERVER_STATUS_NO_SPACE,
    E_FSSERVER_STATUS_FILE_ALREADY_OPENED,
    
    /* related to accessing nfs server */
    E_FSSERVER_STATUS_SERVER_ACCESS_DENIED,
    E_FSSERVER_STATUS_SERVER_BUSY,
    E_FSSERVER_STATUS_SERVER_NOT_AVAILABLE,
    E_FSSERVER_STATUS_IP_LOST_CONNECTION,
    E_FSSERVER_STATUS_IP_REQUEST_TIMEOUT,
    E_FSSERVER_STATUS_IP_CONNECTION_FAILED,
    
    E_FSSERVER_STATUS_LAST
} FSSERVER_STATUS;

#ifdef XTVSER_FEATURE_SAM
typedef samFileHandle FSSERVER_FILE_HANDLE;
#else
typedef xtvfsFile FSSERVER_FILE_HANDLE;
#endif

/* type of FS server request */
typedef enum _FSSERVER_REQUEST_TYPE
{
    E_FSSERVER_REQUEST_TYPE_INVALID = 0,
    E_FSSERVER_REQUEST_TYPE_TRUNCATE_BY_DISK_ALIGNMENT,
    E_FSSERVER_REQUEST_TYPE_EXTENDED_READ,
    E_FSSERVER_REQUEST_TYPE_EXTENDED_WRITE,
    E_FSSERVER_REQUEST_TYPE_OPEN,
    E_FSSERVER_REQUEST_TYPE_CLOSE,
    E_FSSERVER_REQUEST_TYPE_GET_FILE_SIZE,    
    E_FSSERVER_REQUEST_TYPE_GET_SAFE_OFFSET,
    E_FSSERVER_REQUEST_TYPE_REPORT_END_RECORD,
    E_FSSERVER_REQUEST_TYPE_REPORT_SEGMENTED_DOWNLOAD_STATE,
    E_FSSERVER_REQUEST_TYPE_TERMINATE_SERVER,   				 
    E_FSSERVER_REQUEST_TYPE_LAST
} FSSERVER_REQUEST_TYPE;

/* 
   FS SERVER handle to file. 
   Holds handles both to file on disk
   and to session of VFS.
*/
typedef struct _FSSERVER_FILE_INFO
{
    /* handle to either XTVFS or SAM file */
    FSSERVER_FILE_HANDLE          file_handle; 

    /* path and name
       (also saved in item, except for Fusion playback) */
    char                  file_name[MS_VFS_MAX_PATH_SIZE];

    /* handle to MS VFS session */
    MS_VFS_SESSION_HANDLE vfs_session_handle;

} FSSERVER_FILE_INFO;

typedef struct _FSSERVER_RESPONSE_EXTENDED_READ
{
    /* seek return status */
    FSSERVER_STATUS seek_stat;   
        
    /*
      new offset (relative to file start) that the file 
      was repositioned to
      (if seek was toggled off => new_offset value is 0)
    */
    XI64 new_offset;
      
    /*
      read return value, possible values:
      - upon successful completion => non-negative integer indicating the 
      number of bytes actually read from file
      - otherwise => -1 (Error - obtain details from read_stat)
        
      (if read was toggled off => read_nbytes value is 0)
    */
    int read_nbytes;
  
    /* read return status */
    FSSERVER_STATUS read_stat;
        
    /*
      read (into auxiliary buffer) return value, possible values:
      - upon successful completion => non-negative integer indicating the 
      number of bytes actually read from file
      - otherwise => -1 (Error - obtain details from read_aux_stat)
            
      (if read into auxiliary buffer was toggled off => read_nbytes_aux value is 0)
    */
    int read_nbytes_aux; 
    
    /* read (into auxiliary buffer) return status */
    FSSERVER_STATUS read_aux_stat;

    /*
      returned start and end bytes, the boundaries of virtual 
      file. possible values:
      - upon successful completion => non-negative byte, indicate the start/end
      of virtual file for playback.
      - otherwise => -1 (error - obtain details from get_boundaries_stat
    */
    XI64 vfile_start_byte;
    XI64 vfile_end_byte;

    /* get boundaries return status */
    FSSERVER_STATUS get_boundaries_stat;

} FSSERVER_RESPONSE_EXTENDED_READ;

typedef struct _FSSERVER_RESPONSE_EXTENDED_WRITE
{
    /* seek return status */
    FSSERVER_STATUS seek_stat;   
        
    /*
      new offset (relative to file start) that the file 
      was repositioned to
      (if seek was toggled off => new_offset value is 0)
    */
    XI64 new_offset;

    /*
      write return value, possible values:
      - upon successful completion => non-negative integer indicating the
      number of bytes actually written to the 
      file
                                            
      - otherwise => -1 (Error - obtain details from write_stat)
    */
    int write_nbytes;
    
    /* write return status */
    FSSERVER_STATUS write_stat;
        
    /*
      write (from auxiliary buffer) return value, possible values:
      - upon successful completion => non-negative integer indicating the
      number of bytes actually written to the 
      file
      - otherwise => -1 (Error - obtain details from write_aux_stat)
            
      (if write from auxiliary buffer was toggled off => write_nbytes_aux value
      is 0)
    */    
    int write_nbytes_aux; 
    
    /* write (from auxiliary buffer) return status */
    FSSERVER_STATUS write_aux_stat;

} FSSERVER_RESPONSE_EXTENDED_WRITE;

typedef struct _FSSERVER_RESPONSE_TRUNCATE
{   
    /* truncate return status */
    FSSERVER_STATUS trucnate_stat;
} FSSERVER_RESPONSE_TRUNCATE;

typedef struct _FSSERVER_RESPONSE_OPEN
{   
    /* open return status, it is successfull only if get_size and 
     get alignment are also successfull */
    FSSERVER_STATUS open_stat;
    
    /* opened file size in bytes */
    XI64 file_size;
    
    /* opened file sector size in bytes */
    XULONG disk_sector_size;
    
    /* opened file required alignment size in bytes */
    XULONG disk_required_alignment;
} FSSERVER_RESPONSE_OPEN;

typedef struct _FSSERVER_RESPONSE_CLOSE
{
    /* close return status */    
    FSSERVER_STATUS close_stat; 
} FSSERVER_RESPONSE_CLOSE;

typedef struct _FSSERVER_RESPONSE_SET_SIZE
{
    /* set size return status */    
    FSSERVER_STATUS set_size_stat; 
    /* size of file, valid only if status was
       E_FSSERVER_STATUS_SUCCESS */
    XI64            size;
} FSSERVER_RESPONSE_SET_SIZE;

typedef struct _FSSERVER_RESPONSE_GET_SIZE
{
    /* set size return status */    
    FSSERVER_STATUS size_stat; 
    
    /* size of file, valid only if status was E_FSSERVER_STATUS_SUCCESS */
    XI64            size;
} FSSERVER_RESPONSE_GET_SIZE;

typedef struct _FSSERVER_RESPONSE_REPORT_END
{
    /* report end return status */    
    FSSERVER_STATUS report_end_stat; 
} FSSERVER_RESPONSE_REPORT_END;

/* 
   FS server response to FS server client 
   (parameter to notify function) 
*/
typedef struct _FSSERVER_CLIENT_RESPONSE
{
    FSSERVER_REQUEST_TYPE request_type;    
     
    /* 
       Pointer to GIGO data passed by FS server client
       (like FS server client name, etc.)
    */
    void *p_user_data; 
   
    union
    {
        FSSERVER_RESPONSE_EXTENDED_READ 	response_ext_read;
        FSSERVER_RESPONSE_EXTENDED_WRITE 	response_ext_write;
        FSSERVER_RESPONSE_OPEN 			response_open;
        FSSERVER_RESPONSE_CLOSE 		response_close;
        FSSERVER_RESPONSE_SET_SIZE 		response_set_size;
        FSSERVER_RESPONSE_GET_SIZE              response_get_size; 
        FSSERVER_RESPONSE_REPORT_END 		response_report_end;
	FSSERVER_RESPONSE_TRUNCATE              response_truncate; 
    } 
    response;
} FSSERVER_CLIENT_RESPONSE;

/* 
   callback function pointer signature;
   the callback function is called (in event_mgr context) 
   when the FS server request is completed by the FS  
*/
typedef void (*FSSRequestDoneNfyFunc)(_in_ FSSERVER_CLIENT_RESPONSE *response);

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC MS_STATUS FS_SERVER_Init(void);
 /*!<
  \Description: Initialize the FS server
  \Temporal Properties: Synchronous, Long
  \Returns: MS_STATUS_OK if ok, other if error
  \*===========================================================================*/
/*===========================================================================*/
PUBFUNC void FS_SERVER_TruncateByDiskAlignment(
    _in_ FSSRequestDoneNfyFunc 	 nfy_func,
    _in_ void 			*p_user_data,
    _in_ const char 		*p_file_name,
    _in_ XI64                    file_size_on_disk);
 /** 
 * @brief truncates a stream file 
 *  
 * @param nfy_func     callback function 
 * @param p_user_data  cookie  - this value will be returned to the user in the callback . 
 * @param p_file_name  file name. The string must be valid for the duration
 *                     of this aysnc get size call.
 * @param file_size_on_disk file size to set on the disk
 * 
 * @temporal asynchronous, long 
 *
 \*===========================================================================*/
/*===========================================================================*/
PUBFUNC void FS_SERVER_GetSafeOffset(_in_ FSSRequestDoneNfyFunc nfy_func,
				     _in_ const char           *p_file_name,
				     _in_ void                 *p_user_data);
 /** 
 * @brief retrieve the file size from XTVFS asynchronously 
 *  
 * @param nfy_func     callback function 
 * @param p_file_name  file name. The string must be valid for the duration
 *                     of this aysnc get size call.
 * @param p_user_data  cookie  - pointer to this . 
 * 
 * @temporal asynchronous, long 
 *
 \*===========================================================================*/

/*===========================================================================*/
PUBFUNC void FS_SERVER_ExtendedRead(
    _in_ FSSRequestDoneNfyFunc nfy_func,
    _in_ void *p_user_data,
    _in_ FSSERVER_FILE_INFO *p_handle,
    _in_ XI64 *p_offset,
    _in_ MS_SEEK_MODE origin,
    _out_ char *p_dest_buf,
    _in_ int nbytes,
    _out_ char *p_dest_aux_buf,
    _in_ int nbytes_aux,
    _in_ XBOOL is_boundaries_required);
/*!<
  \Description: Executes seek (repositions to a specific offset in the file
  relative to a certain origin which is determind by the origin parameter) 
  followed by double read from the file (nbytes bytes read and 
  nbytes_aux bytes read) into the buffers (possibly a cyclic buffer) 
  pointed to by p_dest_buf and p_dest_aux_buf; Each one of the actions 
  mentioned above (seek, 1st read and 2nd read) could be toggled off by 
  setting the appropriate parameter to zero (p_offset, nbytes and 
  nbytes_aux respectively)
  
  Note: fs_Server DOES NOT do deep copy the pointer arguments (note that 
  p_offset is not copied), therefore caller must ensure that the memory
  pointed by parameter will not change during exectution

  \Parameters:
  \- nfy_func : The function to be called (in event_mgr context) 
  when the actions described above are completed by the FS
  \- p_user_data : Pointer to GIGO data (like FS server client name, etc.)

  \- handle : The file identifier associated with the file to read from
  \- p_offset : Pointer to the position (relative to origin) to reposition
  to in the file
  ***************************************
  * if zero => seek is not executed !!! *
  ***************************************             
  \- origin : The origin from which to reposition, possible values:
                
  SEEK_SET 
  offset relative to file begining
                    
  SEEK_CUR
  offset relative to file current position
                    
  SEEK_END
  offset relative to end of file
                    
  \- p_dest_buf : read data destination buffer 
  \- nbytes : number of bytes to read from file into p_dest_buf;
  *******************************************
  * if zero => 1st read is not executed !!! *
  *******************************************    
  \- p_dest_aux_buf : read data destination auxiliary buffer 
  \- nbytes_aux : number of bytes to read from file into p_dest_aux_buf;
  *******************************************
  * if zero => 2nd read is not executed !!! *
  *******************************************      
  \Temporal Properties: Asynchronous, Immediate
  \*===========================================================================*/

/*===========================================================================*/
PUBFUNC void FS_SERVER_ExtendedWrite(
    _in_ FSSRequestDoneNfyFunc nfy_func,
    _in_ void *p_user_data,
    _in_ const FSSERVER_FILE_INFO *p_handle,
    _in_ XI64 *p_offset,
    _in_ MS_SEEK_MODE origin,
    _in_ char *p_src_buf,
    _in_ int nbytes,
    _in_ char *p_src_aux_buf,
    _in_ int nbytes_aux,
    _in_ XBOOL is_last_quantum);
/*!<
  \Description: Execute double write from (possibly a cyclic buffer) two buffers  
  (nbytes bytes write and nbytes_aux bytes write) pointed to by p_src_buf 
  and p_src_aux_buf to the file;The 2nd write action could be toggled off 
  by setting the nbytes_aux parameter to zero; The 1st write action is 
  mandatory and could not be toggled off

  Note: fs_Server DOES NOT do deep copy the pointer arguments (note that 
  p_offset is not copied), therefore caller must ensure that the memory
  pointed by parameter will not change during exectution

  \Parameters:
  \- nfy_func : the function to be called (in event_mgr context) 
  when the actions described above are completed by the FS
  \- p_user_data : Pointer to GIGO data (like FS server client name, etc.)

  \- handle : The file identifier associated with the file to write to
  \- p_src_buf : write data source buffer 
  \- nbytes : number of bytes to write from p_src_buf to file   
  \- p_src_aux_buf : write data source auxiliary buffer 
  \- nbytes_aux : number of bytes to write from p_src_aux_buf to file;
  ********************************************
  * if zero => 2nd write is not executed !!! *
  ********************************************     
  \Temporal Properties: Asynchronous, Immediate
  \*===========================================================================*/

/*===========================================================================*/
PUBFUNC void FS_SERVER_Open(
    _in_ FSSRequestDoneNfyFunc 	 nfy_func,
    _in_ void 			*p_user_data,
    _in_ const char 		*p_filename,
    _in_ FSSERVER_FILE_INFO 	*p_fs_handle,
    _in_ xtvfsMode 		 mode);
/*!<
  \Description: Opens a file according to a specified mode
  \Parameters:
  \- nfy_func : The function to be called (in event_mgr context) 
  when the action described above is completed by the FS
  \- p_user_data : Pointer to GIGO data (like FS server client name, etc.)

  \- p_filename : The name of the recoeded file to open.
  The filename can have a maximum 8 characters; Its extension
  can have a maximum of 3 characters (i.e. compliant with DOS
  8.3 standard).
  The filename is not case sensitive.
  Only video files have the extension .str

  \- p_fs_handle : Pointer to the file identifier of the opened file to be used for
      FS_SERVER_ExtendedRead, FS_SERVER_ExtendedWrite and
      FS_SERVER_Close. On success the struct will be filled with valid info
    
  \- mode : Designates the Open modes, which define the capabilities of the 
  file being opened:
              
  The mode is expresed as XTVFS mode which is chosen to be the "neutral" system. 
  However it may be interpretted into SAM mode in the case where the build is 
  configured to use SAM API instead of XTVFS API. In case where such interpretation
  does not exist (becuase SAM has not defined an equivalent value), an assert will
  be triggered and the function should fail.

              
  XFS_MODE_READ
  All next calls to FS_SERVER_Open for this file should be with
  XFS_MODE_RD_ONLY flag.  This mode is only relevant for file creation
              
  XFS_MODE_WRITE
  Default mode.  Next calls to FS_SERVER_Open for this file could be
  with XFS_MODE_WR_ONLY or XFS_MODE_RDWR flag.  This mode is only 
  relevant for file creation
                
  XFS_MODE_CREATE
  Create the file if it does not exist
                
  XFS_MODE_APPEND
  Open the file for appending; all sequential calls to
  FS_SERVER_ExtendedWrite will write to the end of the file.
  This mode does not prevent moving the file pointer to the beginning
  of the file with the FS_SERVER_ExtendedRead function           
                
  XFS_MODE_WR_ONLY
  Open the file for write only
                
  XFS_MODE_RD_ONLY
  Open the file for read only                       
                
  XFS_MODE_RDWR
  Allow read and write access on this file
                             
  XFS_MODE_VFS
  This is a video file (VFS)
                
  XFS_MODE_DFS
  This is a data file (DFS)           
                
  XFS_MODE_TRUNCATE
  Erase the contents of the file being opened
                
  A note about modes:
  -  Modes XFS_MODE_WR_ONLY and XFS_MODE_RD_ONLY, XFS_MODE_DFS and
  XFS_MODE_VFS, XFS_MODE_APPEND and XFS_MODE_TRUNCATE are mutually
  exclusive

  \Temporal Properties: Asynchronous, Immediate
  \*===========================================================================*/

/*===========================================================================*/
PUBFUNC void FS_SERVER_Close(
    _in_ FSSRequestDoneNfyFunc nfy_func,
    _in_ void *p_user_data,
    _in_ FSSERVER_FILE_INFO *p_handle);
/*!<
  \Description: Closes a file associated with the specified handle
  \Parameters:
  \- nfy_func : The function to be called (in event_mgr context) 
  when the action described above is completed by the FS
  \- p_user_data : Pointer to GIGO data (like FS server client name, etc.)

  \- handle : The file identifier     
  \Temporal Properties: Asynchronous, Immediate
  \*===========================================================================*/

/*===========================================================================*/
PUBFUNC void FS_SERVER_GetSize(_in_ FSSRequestDoneNfyFunc  nfy_func,
			       _in_ const char            *p_file_name,			       
			       _in_ void 		  *p_user_data); 
/** 
 * @brief retrieve the file size from XTVFS asynchronously 
 *  
 * @param nfy_func     callback function 
 * @param p_file_name  file name. The string must be valid for the duration
 *                     of this aysnc get size call.
 * @param p_user_data  cookie  - pointer to this . 
 * 
 * @temporal asynchronous, long 
 *
 \*===========================================================================*/

/*===========================================================================*/
PUBFUNC FSSERVER_STATUS FS_SERVER_GetSizeImmediate(_in_ const char            *p_file_name,
						   _out_ XI64          *p_file_size);
/**
 * @brief retrieve the file size from XTVFS or SAM synchronously
 *
 * @note this is an obscene function. It is used from the event manager and is
 * violating the principles of not making long calls from that thread.
 * However it was decided to add this function as "temporary" since equivalent call 
 * to XTVFS was already implemented and since the introduction of SAM it was necessary
 * to concentrate the calls under a single interface.
 *
 * @param p_file_name  file name. The string must be valid for the duration
 *                     of this  get size call.
 * @param p_file_size  returned file size
 *
 * @temporal synchronous, long
 *
 \*===========================================================================*/

/*===========================================================================*/
PUBFUNC void FS_SERVER_ReportEndRecord(
    _in_ FSSRequestDoneNfyFunc nfy_func,
    _in_ void                 *p_user_data,
    _in_ FSSERVER_FILE_INFO   *p_handle,
    _in_ XI64                  last_recorded_byte,
    _in_ XI64                  last_recorded_time);
/*!<
  \Description: Report end record file to VFS.
  \Parameters:
  \- nfy_func : The function to be called (in event_mgr context) 
  when the action described above is completed by the FS
  \- p_user_data : Pointer to GIGO data (like FS server client name, etc.)
  \- p_handle : The file identifier     
  \Temporal Properties: Asynchronous, Immediate
  \*===========================================================================*/

/*===========================================================================*/
PUBFUNC void FS_SERVER_ReportVfsSegmentedDownloadState(
    _in_ FSSRequestDoneNfyFunc nfy_func,
    _in_ void                 *p_user_data,
    _in_ FSSERVER_FILE_INFO   *p_handle,
    _in_ XBOOL                 is_start);
/*!<
  \Description: Report end segmented download to VFS
  \Parameters:
  \- nfy_func : The function to be called (in event_mgr context) 
  when the action described above is completed by the FS
  \- p_user_data : Pointer to GIGO data (like FS server client name, etc.)
  \- p_handle : The file identifier     
  \- is_start : Indicates if this is a start command or an end command
  \Temporal Properties: Asynchronous, Immediate
  \*===========================================================================*/

/*===========================================================================*/
PUBFUNC void FS_SERVER_Term(void);
/*!<
  \Description: Terminates the FS server and deallocates all resources
  \Temporal Properties: Asynchronous, Immediate
  \*===========================================================================*/

#endif  /* _FS_SERVER_H_ */


