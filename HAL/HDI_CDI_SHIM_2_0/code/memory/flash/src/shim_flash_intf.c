/*****************************************************************************
*  Copyright (c) 2005  : NDS Ltd
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  MOR
*  Task/Module Name    :  HDI to CDI Conversion Layer
*  File Name           :  shim_flash_intf.c
*  Author              :  
*  Originated          :  
*
*  Description         :  C file for HDI flash
*
******************************************************************************
*
*  Modification History  (Ref. CVS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:     $$Date:    Jul 24 2006 14:13:56  $
*
****************************************************************************/
/*CQ=>ULive00762867:API's for creation and deletion of directories in flash-v1.46*/
/*CQ=>ULive00760544 - Modifications needed to support STBS platform - v1.59 */
/*CQ=> ULive00785487 - [STBS] Need support for the directory stucture of the mount point for the flash device in STBS v1.60 */
/*CQ=>ULive00857488-Compilation warnings are observed in SHIM v1.72 */
/*CQ=>ULive00884629-Segregation of interface entry/exit logs from internal entry exit logs v1.87*/
/*CQ=>ULive00783895 -Directory creation API does not ignore the multiple directory characters "/"  while calculating the absolute path name -v1.96*/
/*CQ=>ULive01274936 - Support in SHIM for getting the number of files and file list from flash v2.93,v2.96_CI_224*/
/*CQ=>ULive01137969 - USB tuner support handling v3.06_CI_234,v3.08_CI_237,v3.09_CI_238*/
/*CQ=>ULive01274936 - Support in SHIM for getting the number of files and file list from flash v3.10_CI_239 */
/*CQ=>ULive01717474 - Changes to support the functionality HDISHIM_FlashGetNoOfFiles() for STBS CI_330*/

#include <stdio.h>    
#include <string.h>   
#include <stdint.h>
#include <stdbool.h>
#include <sys/types.h>
#include <sys/stat.h>   /*for POSIX calls*/
#include <string.h>
#include <pthread.h>
#include <poll.h>
#include <errno.h>
#include <sys/select.h>
#include <stdarg.h>
#include <sys/mman.h>
#include <fcntl.h>    
#include <unistd.h>   
#include <stdlib.h>

#include "type.h"
#include "hditype.h"

#include "shimflash.h"
#include "shim_debug.h"
#include "swconfig.h"
#include <dirent.h>
#ifdef STBS
#include "non_posix.h"
#endif
#include <sys/stat.h>


/******************/
/*  LOCAL MACROS  */
/******************/

#define SYSTEM_CALL_FAILURE -1
#if (defined (STBS) || defined (ENABLE_VSTB_PROFILE))
#define FLASH_BASE_PATH "/NDS/mnt/flash/"
#define SHIM_LENGTH_OF_FLASH_BASE_PATH 15
#else
#define FLASH_BASE_PATH "/mnt/flash/"
#define SHIM_LENGTH_OF_FLASH_BASE_PATH 11
#endif


/*Enable this only for debugging the parsing*/
/* #define SHIM_DEBUG_DIR_PARSE */

#define FFS_DBG             SYSTEM_DBG

#define FFS_NTRY            SHIM_LOG_INTERNAL_ENTRY
#define FFS_XIT             SHIM_LOG_INTERNAL_EXIT
#define FFS_MSG             SHIM_LOG_DEBUG_HIGH
#define FFS_ERR             SHIM_LOG_ERROR

#define FFS_OPEN            open
#define FFS_CLOSE           close
#define FFS_READ            read

/*****************************/
/*DATA STUCTURE DECLARATION*/
/*****************************/
typedef struct tagdirnode
{
   char parsed;
   char name[FFS_MAX_NAME_LENGTH];
   unsigned char type;
}SHIM_DIRNODE;


/*************************/
/* VARIABLES DECLARATION*/
/************************/
char parentdir[FFS_MAX_NAME_LENGTH] = {'\0'};
char subdir[FFS_MAX_NAME_LENGTH - SHIM_LENGTH_OF_FLASH_BASE_PATH] = {'\0'};

HDISHIM_FILE_INFO *pfilelist = NULL;
unsigned long gCurrFileCount = 0;
unsigned long gtotalfiles = 0;
unsigned long gNoOfInstances = 0;
int filestartindex = 0;






/*************************/
/*  FUNCTION PROTOTYPES  */
/*************************/

BOOLEAN     isFileCreationNeeded(int open_mode);
HDI_STATUS  findErrorValue(int error);
HDI_STATUS DirectoryCreate_findErrorValue(int error);
HDI_STATUS DirectoryDelete_findErrorValue(int error);
HDI_STATUS SHIM_ValidatePathName(char* pathname);
//#ifndef STBS
HDI_STATUS SHIM_ParseDirectory (char *name,BOOLEAN IsStore);
HDI_STATUS  SHIM_FlashGetFileInfo(char * dirpath, ULONG * no_of_files, HDISHIM_FILE_INFO * filelist);
BOOLEAN SHIM_Isdirectory(char *name);
int SHIM_DirFilter(const struct dirent *dirp);
//#endif /* STBS */

/**************************/
/*  FUNCTION DEFINITIONS  */
/**************************/

BOOLEAN isFileCreationNeeded(int open_mode)
{
   BOOLEAN filecreation = FALSE;
   if(open_mode & O_CREAT){
      filecreation = TRUE;
   }
   return filecreation;
}

/****************************************************************************/
/*	FUNCTION	:	findErrorValue()									*/
/*	NOTES		:	None	.												*/
/*  INPUTS      :   errno     from the failed system call                                              */
/*  OUTPUTS      :  error value of HDI for the acquired error values from the system call*/                                                   
/*	Called By	:	SHIM													*/
/****************************************************************************/
HDI_STATUS findErrorValue(int error)
{
   switch(error){
      case ENODEV:
      case EPERM:
      case EACCES:
      case EINTR:
          return HDI_FFS_ERR_FLASH_FAILED;
      case EBADF:
      case ENOENT:
         return HDI_FFS_ERR_FILE_NOT_FOUND;
      case  ENOMEM:
      case  ENOSPC:       
         return HDI_FFS_ERR_OUT_OF_SPACE;
      case  EEXIST:
         return HDI_FFS_ERR_FILE_EXISTS;
      case EINVAL:
      case ESPIPE:         
      case EOVERFLOW:         
         return HDI_FFS_ERR_PARAMETER;
      case EFBIG:
         return HDI_FFS_ERR_END_OF_FILE;
      default:
            /*Default always send HDI_FFS_ERR_FLASH_FAILED*/
         return HDI_FFS_ERR_FLASH_FAILED;
   }
}

/****************************************************************************/
/*	FUNCTION	:	DirectoryCreate_findErrorValue()									*/
/*	NOTES		:	None	.												*/
/*  INPUTS      :   errno from the failed POSIX call                                        */
/*  OUTPUTS      :  error value of HDI for the acquired error values from the POSIX call*/                                                   
/*	Called By	:	SHIM													*/
/****************************************************************************/
HDI_STATUS DirectoryCreate_findErrorValue(int error)
{
   switch(error)
   {
     
      case EEXIST:   
          return HDI_FFS_ERR_DIR_CREATE_PATH_EXISTS;
      case EPERM:
      case EROFS:
      case EACCES:        
         return HDI_FFS_ERR_DIR_CREATE_NO_PERMISSION;
      case  ENOENT:     
      case  EFAULT:
      case  ENOTDIR:        
         return HDI_FFS_ERR_DIR_CREATE_PATH_NOT_FOUND;
      case  ENOMEM:
      case  ENOSPC:
         return HDI_FFS_ERR_DIR_CREATE_OUT_OF_SPACE;
      case ENAMETOOLONG:
      case ELOOP: 
         return HDI_FFS_ERR_DIR_CREATE_FAILED;
      default:
            /*Default always send HDI_FFS_ERR_DIR_CREATE_FAILED*/
         return HDI_FFS_ERR_DIR_CREATE_FAILED;
   }
}

/****************************************************************************/
/*	FUNCTION	:	DirectoryDelete_findErrorValue()									*/
/*	NOTES		:	None	.												*/
/*  INPUTS      :   errno   from the failed POSIX call                                                */
/*  OUTPUTS      :  error value of HDI for the acquired error values from the POSIX call*/                                                   
/*	Called By	:	SHIM													*/
/****************************************************************************/
HDI_STATUS DirectoryDelete_findErrorValue(int error)
{
   switch(error)
   {
      case ENOTDIR:
          return HDI_FFS_ERR_DIR_DELETE_NOT_DIRECTORY;
      case EPERM:
      case EACCES:
      case EROFS:        
         return HDI_FFS_ERR_DIR_DELETE_NO_PERMISSION;
      case  ENOENT:        
      case  EFAULT:       
         return HDI_FFS_ERR_DIR_DELETE_PATH_NOT_FOUND;
      case  EBUSY:
         return HDI_FFS_ERR_DIR_DELETE_DIR_BUSY ;
      case ENOTEMPTY:         
         return HDI_FFS_ERR_DIR_DELETE_NOT_EMPTY;
      case EINVAL:
      case ENOMEM:
      case ELOOP:
      case ENAMETOOLONG:                
        return HDI_FFS_ERR_DIR_DELETE_FAILED;
      default:
            /* Default always send HDI_FFS_ERR_DIR_DELETE_FAILED*/
         return HDI_FFS_ERR_DIR_DELETE_FAILED;
   }
}



/**************************************************/
/*  FUNCTION    :   HDISHIM_FlashFileOpen()       */
/*  NOTES       :   None                          */
/*  Called By   :   Core                          */
/**************************************************/
 HDI_STATUS HDISHIM_FlashFileOpen(  const UBYTE     *filename,
                                    int             open_mode, 
                                    const BOOLEAN   create,
                                    ULONG           *file_id, 
                                    const ULONG     perm)
{

   HDI_STATUS   retVal = NOT_OK; 
   int          fd     = 0;
   char         flashFileName[FFS_MAX_NAME_LENGTH];

   retVal=SHIM_ValidatePathName((char*)filename);
   if(retVal!=OK)
    {
         FFS_DBG(ALL_FEATURES,FFS_ERR,"SHIM_ValidatePathName failed thus not creating/opening the file");        
         
    }
   else
    {
           sprintf(flashFileName, "%s%s", FLASH_BASE_PATH, filename);
           FFS_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_ENTRY, "filename  = %s\n"
                             "open_mode = %d\n"
                             "create    = %s\n"
                             "perm      = %d\n", 
                             filename, open_mode, create?"TRUE":"FALSE", perm);

           if(NULL == file_id){
              FFS_DBG(ALL_FEATURES,FFS_ERR, "Null pointer to the File ID \n");      
              return PARAMETER_ERROR;
           }
           if(FALSE == create){
              /* File should already exist...So just try to open the file... 
                 If the mode is CREAT,then return error 
               */
              if(TRUE ==  isFileCreationNeeded(open_mode)){
                 FFS_DBG(ALL_FEATURES,FFS_ERR,"File creation request is passed over...Maybe File doesn't exist = %d\n",
                                open_mode);
                 return HDI_FFS_ERR_FILE_EXISTS;
              }
              else{
                 /* Try to open the file*/
                 fd = FFS_OPEN(flashFileName, open_mode);
                 if(SYSTEM_CALL_FAILURE == fd){
                    FFS_DBG(ALL_FEATURES,FFS_ERR,"Unable to open the file %s errorno = %d, open mode = %d\n",
                            filename, errno, open_mode);
                    retVal = findErrorValue(errno);
                    return retVal;
                 }
                 else{
                    *file_id = fd;
                    retVal = OK;
                 }
              }
                 
           }
           else{
              if(TRUE ==  isFileCreationNeeded(open_mode)){
                 /* Create and open the file */
                 fd = FFS_OPEN(flashFileName,open_mode,perm);
                 
                 if(SYSTEM_CALL_FAILURE == fd){
                    FFS_DBG(ALL_FEATURES,FFS_ERR,"Unable to open the file %s errorno = %d\n",filename,errno);
                    retVal = findErrorValue(errno);
                    return retVal;
                 }
                 else{
                    *file_id = fd;
                    retVal = OK;
                 }
              }
              else{
                 /*No need to create a file...just try to open it*/
                 fd = FFS_OPEN(flashFileName,open_mode);
                 if(SYSTEM_CALL_FAILURE == fd){
                    FFS_DBG(ALL_FEATURES,FFS_ERR,"Unable to open the file %s errorno = %d\n",filename,errno);
                    retVal = findErrorValue(errno);
                    return retVal;
                 }
                 else{
                    *file_id = fd;
                    retVal = OK;
                 }
              }
              
           }
    }
           
   FFS_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT, "returning %d", retVal);
   return retVal;
}                        


/**************************************************/
/*  FUNCTION    :   HDISHIM_FlashFileClose()      */
/*  NOTES       :   None                          */
/*  Called By   :   Core                          */
/**************************************************/
 HDI_STATUS HDISHIM_FlashFileClose(const ULONG file_id)
{
   HDI_STATUS   retVal  = OK;
   int          rv      = -1;

   FFS_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_ENTRY, "file_id = %d\n", file_id);
   
   if(0 == file_id){
      FFS_DBG(ALL_FEATURES,FFS_ERR,"Invalid filedescriptor\n");
      retVal = PARAMETER_ERROR;
   }
   else{
      rv = FFS_CLOSE(file_id);
      if(SYSTEM_CALL_FAILURE == rv){
         FFS_DBG(ALL_FEATURES,FFS_ERR,"Unable to close  the file errorno = %d\n",errno);
         retVal = findErrorValue(errno);
      }
   }
   
   FFS_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT, "returning %d", retVal);
   return retVal;
}

/**************************************************/
/*  FUNCTION    :   HDISHIM_FlashFileWrite()      */
/*  NOTES       :   None                          */
/*  Called By   :   Core                          */
/**************************************************/
 HDI_STATUS HDISHIM_FlashFileWrite( const ULONG file_id, 
                                    const ULONG offset,
                                    const UBYTE *data,
                                    const ULONG length,
                                    int         whence)
{
   HDI_STATUS retVal = OK;

   FFS_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_ENTRY, "file_id   = %d\n"
                     "offset    = %d\n"
                     "length    = %d\n"
                     "whence    = %d\n",
                     file_id, offset,length, whence);

   if(NULL == data || 0 == file_id){
      FFS_DBG(ALL_FEATURES,FFS_ERR, "Invalid filedescriptor or data to be written in Null \n");
      retVal = PARAMETER_ERROR;
   }
   else{
      /* Seek the position where we need to write the data*/
      if(SYSTEM_CALL_FAILURE == lseek(file_id,offset,whence)){
         FFS_DBG(ALL_FEATURES,FFS_ERR, "Unable to seek the required position errorno = %d\n",
                            errno);
         retVal = findErrorValue(errno);
      }
      else{
          if(SYSTEM_CALL_FAILURE == write(file_id,data,length)){
              FFS_DBG(ALL_FEATURES,FFS_ERR,"Unable to write to the required file errorno = %d\n",
                              errno);
              retVal = findErrorValue(errno);
          }
    	  else
    	  {
            FFS_DBG(ALL_FEATURES,FFS_MSG,"Successfully written ");	  
#ifndef STBS
		    sync();
#endif
	      }		  
      }
   }
   
   FFS_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT, "returning %d", retVal);
   return retVal;
}                                                

/**************************************************/
/*  FUNCTION    :   HDISHIM_FlashFileRead()       */
/*  NOTES       :   None                          */
/*  Called By   :   Core                          */
/**************************************************/
HDI_STATUS HDISHIM_FlashFileRead(const ULONG file_id, 
                                 const ULONG offset,
                                 UBYTE       *data,
                                 ULONG       *length,
                                 int         whence)
{
   HDI_STATUS retVal = OK;


   FFS_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_ENTRY, "file_id   = %d\n"
                     "offset    = %d\n"
                     "length    = %d\n"
                     "whence    = %d\n",
                     file_id, offset,length, whence);


   if(NULL == data || 0 == file_id){
      FFS_DBG(ALL_FEATURES,FFS_ERR,"Invalid filedescriptor or data to be written in Null \n");
      retVal = PARAMETER_ERROR;
   }
   else{
      /* Seek the position where we need to read the data*/
      if(SYSTEM_CALL_FAILURE == lseek(file_id,offset,whence)){
         FFS_DBG(ALL_FEATURES,FFS_ERR,"Unable to seek the required position errorno = %d\n",errno);
         retVal  = findErrorValue(errno);
      }
      else{
          *length = FFS_READ(file_id,data,*length);
         if( SYSTEM_CALL_FAILURE == *length ){
             FFS_DBG(ALL_FEATURES,FFS_ERR,"Unable to read to the required file errorno = %d\n",errno);
             retVal  = findErrorValue(errno);
         }
      }
   }
   
   FFS_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT, "returning %d", retVal);
   return retVal;
}                                                

/**************************************************/
/*  FUNCTION    :   HDISHIM_FlashFileDelete()     */
/*  NOTES       :   None                          */
/*  Called By   :   Core                          */
/**************************************************/
HDI_STATUS HDISHIM_FlashFileDelete(const UBYTE *filename)
{
   HDI_STATUS   retVal = OK;
   char         flashFileName[FFS_MAX_NAME_LENGTH];

   FFS_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_ENTRY, "filename = %s\n", filename);

   retVal=SHIM_ValidatePathName((char*)filename);
    if(retVal!=OK)
        {
             FFS_DBG(ALL_FEATURES,FFS_ERR,"SHIM_ValidatePathName failed");                               
        }
   else{
      sprintf(flashFileName, "%s%s", FLASH_BASE_PATH,filename);
      if(SYSTEM_CALL_FAILURE == unlink(flashFileName)){
         retVal = findErrorValue(errno);
         FFS_DBG(ALL_FEATURES,FFS_ERR, "Unable to del  the file %s errorno = %d\n",
            flashFileName,errno);
      }
	  else
	  {
        FFS_DBG(ALL_FEATURES,FFS_MSG,"Successfully deleted ");	  
#ifndef STBS
		sync();
#endif
	  }

   }

   FFS_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT, "returning %d", retVal);
   return retVal;
}

/**************************************************/
/*  FUNCTION    :   HDISHIM_FlashFileGetSize()    */
/*  NOTES       :   None                          */
/*  Called By   :   Core                          */
/**************************************************/
HDI_STATUS HDISHIM_FlashFileGetSize(const ULONG file_id, ULONG *file_size)
{
   HDI_STATUS retVal = OK;
   int offset1 = 0,offset2 =0;

   FFS_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_ENTRY, "file_id = %d\n", file_id);

   offset1 = lseek(file_id,0,SEEK_SET);
   if(SYSTEM_CALL_FAILURE == offset1){
      FFS_DBG(ALL_FEATURES,FFS_ERR,"Unable to seek the required position errorno = %d\n",errno);
      retVal = findErrorValue(errno);
   }
   else{
      offset2= lseek(file_id,0,SEEK_END);
      if(SYSTEM_CALL_FAILURE == offset2){
          FFS_DBG(ALL_FEATURES,FFS_ERR,"Unable to seek the required position errorno = %d\n",errno);
         retVal = findErrorValue(errno);
      }
      *file_size = (ULONG)offset2 - offset1;
   }
   
   FFS_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT, "returning %d", retVal);
   return retVal;
}

/****************************************************************************/
/*	FUNCTION	:	HDISHIM_FlashCreateDirectory()									*/
/*	NOTES		:	None	.												*/
/*  INPUTS      :   pathname of the directory to be created and its permissions                                                */
/*  OUTPUTS      : OK or  error value of HDI for the acquired error values from the POSIX call*/                                                   
/*	Called By	:	CORE													*/
/****************************************************************************/

HDI_STATUS HDISHIM_FlashCreateDirectory(char* pathname, int perm)
{   
        int rv;
        HDI_STATUS retval = OK;
        char flashdirname[FFS_MAX_NAME_LENGTH];  /*variable to hold the directory path to be created*/     

        retval=SHIM_ValidatePathName(pathname);
        if(retval!=OK)
            {               
                FFS_DBG(ALL_FEATURES,FFS_ERR,"SHIM_ValidatePathName failed thus not creating the directory",pathname);                                                                  
            }
        else
           {
                sprintf(flashdirname,"%s%s",FLASH_BASE_PATH,pathname);
                
                FFS_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_ENTRY,"directory name:%s",flashdirname);
                
                rv= mkdir(flashdirname,perm); /*POSIX call for directory creation*/       
                if(rv == -1)
                {          
                    retval=DirectoryCreate_findErrorValue(errno);
                    FFS_DBG(ALL_FEATURES,FFS_ERR," mkdir() failed with errno=%d retval : %d",errno,retval);
                }
                else
                {
                   FFS_DBG(ALL_FEATURES,FFS_MSG,"successfully created the directory %s",flashdirname);
                }
            }        
        FFS_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT,"Status %d ",retval); 
        return retval;
}


/****************************************************************************/
/*	FUNCTION	:	HDISHIM_FlashDeleteDirectory()									*/
/*	NOTES		:	None	.												*/
/*  INPUTS      :   pathname of the directory to be deleted                          */
/*  OUTPUTS      :  OK or error value of HDI for the acquired error values from the POSIX call*/                                                       
/*	Called By	:	CORE													*/
/****************************************************************************/

HDI_STATUS HDISHIM_FlashDeleteDirectory(char* pathname)    
{
        int rv;
        HDI_STATUS retval=OK;
        char flashdirname[FFS_MAX_NAME_LENGTH];/*variable to hold the directory path name to be deleted*/              
        
        retval=SHIM_ValidatePathName(pathname);
        if(retval!=OK)
            {
                 FFS_DBG(ALL_FEATURES,FFS_ERR,"SHIM_ValidatePathName failed thus not deleting any directory");                 

            }
        else
            {
                sprintf(flashdirname,"%s%s",FLASH_BASE_PATH,pathname);
                
                FFS_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_ENTRY,"directory name:%s ",flashdirname);
                
                rv= rmdir(flashdirname);/*POSIX call for directory deletion*/ 
                if(rv == -1)
                {           
                    
                    retval=DirectoryDelete_findErrorValue(errno);
                    FFS_DBG(ALL_FEATURES,FFS_ERR," rmdir() failed with errno=%d retval : %d",errno,retval);
                }
                else
                {
                    FFS_DBG(ALL_FEATURES,FFS_MSG,"successfully deleted the directory %s\n",flashdirname);
                }
            }                
        FFS_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT,"retval %d ",retval); 
        return retval;
        
}

/****************************************************************************/
/*	FUNCTION	:	SHIM_ValidatePathName()									*/
/*	NOTES		:	None	.												*/
/*  INPUTS      :   pathname of the file/directory to be created or deleted                          */
/*  OUTPUTS      :  OK or PARAMETER_ERROR*/                                                       
/*	Called By	:	SHIM													*/
/****************************************************************************/

HDI_STATUS SHIM_ValidatePathName(char* pathname)
{
    int pathnameIndex=0;/*index of the pathname to be parsed*/
    int pathnameIndexNext=0;/*next index of the pathname to be parsed*/
    HDI_STATUS retval=OK;

if(NULL == pathname)
    {
        FFS_DBG(ALL_FEATURES,FFS_ERR,"Null pointer to the pathname");      
        retval = PARAMETER_ERROR;
    }
else if(strlen(pathname)>(FFS_MAX_NAME_LENGTH-strlen(FLASH_BASE_PATH)))
    {
        FFS_DBG(ALL_FEATURES,FFS_ERR,"pathname too long to create/delete, name too long to print");      
        retval = PARAMETER_ERROR;
    }
else{
    for(pathnameIndex=0,pathnameIndexNext=pathnameIndex+1;pathnameIndex<strlen(pathname);pathnameIndex++,pathnameIndexNext++)
        {
            if((pathname[0]=='/') || (pathname[pathnameIndex]=='/' && pathname[pathnameIndexNext]==pathname[pathnameIndex]))
                {
                    FFS_DBG(ALL_FEATURES,FFS_ERR,"invalid pathname name %s ",pathname);
                    retval=PARAMETER_ERROR;
                    break;
                }                        
        }
    }
    return retval;
}

/****************************************************************************/
/*	FUNCTION	:	HDISHIM_FlashGetNoOfFiles()									*/
/*	NOTES		:	This api gives the 	number of files present in a directory											*/
/*  INPUTS      :   dirpath -path of directory to get the number of files from                          */
/*  OUTPUTS      :  no_of_files - number of files in present directory*/                                                       
/*	Called By	:	CORE													*/
/****************************************************************************/

HDI_STATUS HDISHIM_FlashGetNoOfFiles( char* dirpath,ULONG *no_of_files )
{
    HDI_STATUS retval=OK;

   
   FFS_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_ENTRY,"");


   if ( NULL == no_of_files )
   {
        FFS_DBG(ALL_FEATURES,FFS_ERR,"no_of_files  is NULL ");      
        retval = PARAMETER_ERROR;       
   }
   else
   {
      if ( NULL == dirpath )
      {
        FFS_DBG(ALL_FEATURES,FFS_MSG,"NULL is given for parsing");
      }
      else
      {
        FFS_DBG(ALL_FEATURES,FFS_MSG,"dirpath:%s is given for parsing",dirpath);      
      }
      
      retval =   SHIM_FlashGetFileInfo(dirpath,no_of_files,NULL);
     if (retval != OK) 
     {
        FFS_DBG(ALL_FEATURES,FFS_ERR,"SHIM_FlashGetFileInfo failed ");   
     }
     else
     {
        FFS_DBG(ALL_FEATURES,FFS_MSG,"SHIM_FlashGetFileInfo success no_of_files:%lu",*no_of_files);       
     }
   }


   FFS_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT,"Status %d ",retval); 

   return retval;
}


HDI_STATUS SHIM_FlashGetFileInfo( char* dirpath,ULONG *no_of_files,HDISHIM_FILE_INFO *filelist )
{
    int count = 0;
    HDI_STATUS retval = OK;
    BOOLEAN IsStore = FALSE;
    
    FFS_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"dirpath:%s  no_of_files:%d",dirpath,no_of_files); 
    /*The below values should be resetted before any parsing start*/
     gCurrFileCount = 0;
     gtotalfiles = 0;
     pfilelist = NULL;

      if ( NULL != filelist )
      {
         pfilelist = filelist;
         IsStore = TRUE;
      }
   
      /*If NULL is passed should consider as full flash parsing under the path /mnt/flash/ */
      if ( NULL == dirpath )
      {
          sprintf(parentdir,"%s",FLASH_BASE_PATH);

           while ( parentdir[count] != '\0'  )
           {
            ++count;
           }

           if(parentdir[count - 1] == '/')
           {
             parentdir[count - 1] = '\0';
           }
           filestartindex = SHIM_LENGTH_OF_FLASH_BASE_PATH;
           FFS_DBG(ALL_FEATURES,FFS_MSG,"The path under which the parsing happens is :%s\n",parentdir);           
           
           retval = SHIM_ParseDirectory(parentdir,IsStore);
           if ( OK != retval )
           {
               FFS_DBG(ALL_FEATURES,FFS_ERR,"SHIM_ParseDirectory failed for directory :%s\n",parentdir);               
           }
      }
      else
      {
           strcpy(subdir,dirpath);          

           while ( subdir[count] != '\0'  )
           {
            ++count;
           }

           if(subdir[count - 1] == '/')
           {
             subdir[count - 1] = '\0';
           }
           
           filestartindex = SHIM_LENGTH_OF_FLASH_BASE_PATH;
           sprintf(parentdir,"%s%s",FLASH_BASE_PATH,subdir);
           FFS_DBG(ALL_FEATURES,FFS_MSG,"The path under which the parsing happens is :%s\n",parentdir);           
           retval = SHIM_ParseDirectory(parentdir,IsStore);      
           if ( OK != retval )
           {
               FFS_DBG(ALL_FEATURES,FFS_ERR,"SHIM_ParseDirectory failed for directory :%s\n",parentdir);               
           }           
      }

      if (OK == retval)         
      {
         if ( NULL != no_of_files )
         {
            *no_of_files = gtotalfiles;
         }   

#ifdef SHIM_DEBUG_DIR_PARSE
            if (NULL != pfilelist)
            {
               FFS_DBG(ALL_FEATURES,FFS_MSG,"***Listing the active files***");            

               for(count = 0; count <gtotalfiles; ++count)
               {
                  FFS_DBG(ALL_FEATURES,FFS_MSG,"path:%s type:%d",pfilelist[count].name,pfilelist[count].type);
               }
            }            
#endif /* SHIM_DEBUG_DIR_PARSE */
      }

   FFS_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"Status %d ",retval); 

   return retval;
}



HDI_STATUS HDISHIM_FlashGetFiles( char* dirpath, HDISHIM_FILE_INFO *filelist,ULONG no_of_instances)
{
    HDI_STATUS retval=OK;

   
   FFS_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_ENTRY,"no_of_instances:%lu",no_of_instances); 


   if ( NULL == filelist )
   {
        FFS_DBG(ALL_FEATURES,FFS_ERR,"filelist  is NULL ");      
        retval = PARAMETER_ERROR;       
   }
   else
   {      
      if ( NULL == dirpath )
      {
        FFS_DBG(ALL_FEATURES,FFS_MSG,"NULL is given for parsing");
      }
      else
      {
        FFS_DBG(ALL_FEATURES,FFS_MSG,"dirpath:%s is given for parsing",dirpath);      
      }

      gNoOfInstances = no_of_instances;
      retval =   SHIM_FlashGetFileInfo(dirpath, NULL, filelist);
     if (retval != OK) 
     {
        FFS_DBG(ALL_FEATURES,FFS_ERR,"SHIM_FlashGetFileInfo failed");   
     }
     else
     {
        FFS_DBG(ALL_FEATURES,FFS_MSG,"SHIM_FlashGetFileInfo success");       
     }
   }


   FFS_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT,"Status %d ",retval); 

   return retval;   
   
}



HDI_STATUS SHIM_ParseDirectory (char *name,BOOLEAN IsStore)
{
  HDI_STATUS retval = OK;
  struct dirent **namelist;
  SHIM_DIRNODE *pnode = NULL;
  int nodes,count,templen = 0;
  char IsDir = FALSE;


   FFS_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"name:%s  IsStore:%d",name,IsStore); 


  nodes = scandir(name,&namelist,SHIM_DirFilter,alphasort);

  FFS_DBG(ALL_FEATURES,FFS_MSG,"nodes:%d ",nodes);

  if ( nodes > 0 )
  {
    pnode = malloc(nodes*sizeof(SHIM_DIRNODE));
    
    /*Store all the nodes of a particular directory*/
    if (NULL != pnode)
    {
        for (count = 0;count < nodes; ++count)
        {
         pnode[count].parsed  = FALSE;
         pnode[count].type = namelist[count]->d_type;
         /*Plus 3 is added (1 for / and two for the null character added by sprintf when forming the path ie "%s/%s")*/
         templen = strlen(name) + strlen(namelist[count]->d_name) + 3;
         if ( templen > FFS_MAX_NAME_LENGTH )
         {
            /*Don't break here since all namelist[count] should be freed*/
            FFS_DBG(ALL_FEATURES,FFS_ERR,"Length of the whole path %d exceeds 255 so not storing",templen);         
            retval = NOT_OK;
         }
         else
         {
            sprintf(pnode[count].name,"%s/%s",name,namelist[count]->d_name);
         }         
         free(namelist[count]);
        }
        free(namelist);

        if ( OK != retval )
        {
           /*Free the pnode for this level before returning*/
             free(pnode);
             pnode = NULL;            
            return retval;        
        }

#ifdef SHIM_DEBUG_DIR_PARSE
        for( count =0;count< nodes;++count )
        {
          FFS_DBG(ALL_FEATURES,FFS_MSG,"Name:%s type:%d\n",pnode[count].name,pnode[count].type);                  
        }
#endif /* SHIM_DEBUG_DIR_PARSE */

      /*Should parse every node seperately before retuning to the root*/

      for( count =0;count< nodes;++count )
        {
          FFS_DBG(ALL_FEATURES,FFS_MSG,"Entering node:%s\n",pnode[count].name);                  
          
          if (TRUE == IsStore)
          {
            if ( (gCurrFileCount + 1 ) > gNoOfInstances )
            {
               FFS_DBG(ALL_FEATURES,FFS_ERR,"Number of file present crosses(%lu) the allocated number of File Instances  gNoOfInstances:%lu\n",gCurrFileCount,gNoOfInstances);
               retval = NOT_OK;
               break;
            }
           sprintf(pfilelist[gCurrFileCount].name,"%s",&pnode[count].name[filestartindex]);
          }
          /*Parsing is needed only for Directoy*/
           if (SHIM_Isdirectory(pnode[count].name))
           {
               pnode[count].parsed = TRUE;
               IsDir = TRUE;
               if (TRUE == IsStore)
              {
                  pfilelist[gCurrFileCount].type = HDISHIM_TYPE_DIRECTORY;
               }
           }
           else
           {
               IsDir = FALSE;
               if (TRUE == IsStore)
               {
                  pfilelist[gCurrFileCount].type = HDISHIM_TYPE_FILE;
               }
           }
           
           if ( TRUE == IsStore)
           {
               ++gCurrFileCount;
               FFS_DBG(ALL_FEATURES,FFS_MSG,"gCurrFileCount:%d",gCurrFileCount);
           }
           
           if(TRUE == IsDir)
           {
               retval = SHIM_ParseDirectory(pnode[count].name,IsStore);
               if ( OK !=  retval )
               {
                  FFS_DBG(ALL_FEATURES,FFS_ERR,"SHIM_ParseDirectory failed for dir:%s\n",pnode[count].name);                  
               }
           }
        }
     /*When it reaches here the subdirectories of the passed directory are
      already parsed*/
      gtotalfiles += nodes;

     /*Free the pnode for this level before returning*/
       free(pnode);
       pnode = NULL;

    }
    else
    {
          FFS_DBG(ALL_FEATURES,FFS_ERR,"Failed to allocate memory for dir:%s\n",name);                      
          retval = NOT_OK;
    }
  }
  else if (nodes == -1)
  {      
      FFS_DBG(ALL_FEATURES,FFS_ERR,"scandir failed for unknown reason for directory:%s errno:%d\n",name,errno);
  }
  
   FFS_DBG(ALL_FEATURES,FFS_MSG,"Parsed the directory:%s\n",name);                      

   FFS_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"Status %d ",retval); 

   return retval;
}




int SHIM_DirFilter(const struct dirent *dirp)
{
   int retval;
   
   FFS_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"");

   if ((strcmp(dirp->d_name,".")== 0) ||
      strcmp(dirp->d_name,"..")==0 )
   {
      retval =  FALSE;
   }
   else
   {
      retval =   TRUE;
   } 
   
   FFS_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"retval %d ",retval); 
  return retval;
}



BOOLEAN SHIM_Isdirectory(char *name)
{
 struct stat statbuf;
 int status = -1;
 BOOLEAN retval;

FFS_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"name:%s",name); 


 status = stat(name,&statbuf);

  /*If failed to return directory also is considered as file*/ 
 if (status < 0 || !(S_ISDIR(statbuf.st_mode)))
 {   
  FFS_DBG(ALL_FEATURES,FFS_MSG,"Not a Directory");                    
  retval =  FALSE;
 }
 else
 {
  FFS_DBG(ALL_FEATURES,FFS_MSG,"It is a Directory");                    
  retval = TRUE;
 }

  FFS_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"retval %d ",retval); 
   
 return retval;
}

                                                                                                                                              


