
/*****************************************************************************
*  Copyright (c) 2010  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :    File Manager
*  Task/Module Name    :    FILE
*  File Name           :    FMSim.c
*  Author              :
*  Originated          :
*
*  Description         :    File Manger simulation for STBS
*                      :
*
******************************************************************************
*
*  Modification History
*  --------------------
*  Issue    Author   Date     Time     Comment
*  $Revision:   1.3  $$Author:   TAYLORST  $$Date:   Sep 25 2000 17:31:08  $
*
******************************************************************************/



#include <stdio.h>
/* ANSI include */
#include <string.h>

#ifdef MHDK_STBS
#include <dirent.h>
#include <unistd.h>
#endif

/* General includes */
#include "type.h"
#if API >= 40
#include "xtvtypes.h"
#include "xt_t048.h" /* Needed for API_4_0 version of rtc.h */
#endif
/* API includes */
#include "apitype.h"
#include "apixdbg.h"
#include "apirtc.h"

/* Intermodule includes */
#include "coredbg.h"
/* function declaraions */
#include "file.h"


#define MAX_RES_BIN_FILES (100)        /* Max number of bin files that is supported in the simulator file folder */
#define _MAX_PATH  (1024)

#ifndef STBS_EPG_PATH
#define STBS_EPG_PATH "/NDS/file"
#endif

#ifndef IAPP_FOLDER_PATH 
#define IAPP_FOLDER_PATH   "/mnt/iAppLoc"
#endif

#ifndef ADD 
#define ADD   "/mnt"
#endif

#ifndef DSMCC_URL_SCHEMA
#define DSMCC_URL_SCHEMA        "dsm___///"
#endif

#ifndef MHDK_STBS  
/*Local defines*/
#ifndef FLASH_DIRECTORY
#define FLASH_DIRECTORY         "\\html"
#endif
#ifndef DSMCC_DIRECTORY
#define DSMCC_DIRECTORY         "\\dsmcc"
#endif
#ifndef RAMFILE_DIRECTORY
#define RAMFILE_DIRECTORY       "\\file\\"
#endif
#ifndef NO_SCHEME
#define NO_SCHEME               (0)
#endif
#ifndef FILE_SCHEME
#define FILE_SCHEME             (1)
#endif
#ifndef DSMCC_SCHEME
#define DSMCC_SCHEME            (2)
#endif
#ifndef RAM_SCHEME
#define RAM_SCHEME              (3)
#endif
#endif /*MHDK_STBS*/

static char FileSysRootDir[_MAX_PATH];
static char EPG_path[_MAX_PATH] = STBS_EPG_PATH;
#ifdef MHDK_STBS
static char add[_MAX_PATH] = ADD;
#endif
/* Contains all the EPG resource file names and the corresponding RAM tag pointers. */
FAT filesys[MAX_RES_BIN_FILES] = { 0 };

#ifndef MHDK_STBS  
static void ConvertToDos (const UBYTE *object_name, UBYTE *file_name, UBYTE scheme);
#endif

STATUS SYSTEM_Remove(const UBYTE *object_name)
{
#ifdef MHDK_STBS
    if (strncmp(object_name,DSMCC_URL_SCHEMA,strlen(DSMCC_URL_SCHEMA)) == 0)
    /* dsmcc caching. Do not remove the file. */
    return (OK);
else
    return unlink(object_name);
#else
    remove (object_name);
#endif
/*Other OS calls to be added in #else here */
}

#ifdef MHDK_STBS
FAT* GetFATFile(const UBYTE *file_name)
{
    int lastIndex = 0, fLen =0, i = 0;
    char exactFileName[1024];
    BOOLEAN bFound = FALSE;
    for(i =0; i< MAX_RES_BIN_FILES; i++)
    {
        if (filesys[i].filename == NULL)
        {
            bFound = FALSE;
            break;
        }
        sprintf(exactFileName,"%s/%s", FileSysRootDir, &filesys[i].filename[1]);
        if (strcmp(exactFileName, file_name) == 0)
        {
            if (filesys[i].file_start != NULL)
            {
                bFound = TRUE;
            }
            else
            {
                bFound = FALSE;
            }
            break;
        }
    }
    if (bFound)
    {
        return &filesys[i];
    }
    else
    {
        return NULL;
    }
}
#endif /* MHDK_STBS */
/********************************************************************/
/************************** FMWrite   *******************************/
/********************************************************************/
STATUS FMWrite (const void *buffer, ULONG size, FM_FILE *file_handle, ULONG *length)
{
    /*Not (yet) supported*/
    return (ERROR);
}


/********************************************************************/
/************************** FMRemove   ******************************/
/********************************************************************/
STATUS FMRemove (const UBYTE *object_name)
{
   UBYTE file_name [_MAX_PATH + 1];
   char *remove_obj_name;

   FM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "FMRemove", " object_name: %s",object_name));

   remove_obj_name = (char *)object_name;

#ifndef MHDK_STBS   
   /* convert file name pass in RAM_SCHEME so \\File added to path */
   ConvertToDos (object_name, file_name, RAM_SCHEME);
   remove_obj_name = (char *)file_name;
#endif   
   
   SYSTEM_Remove((UBYTE *)remove_obj_name);
   
   return (OK);
}

#ifdef MHDK_STBS
/* formulate "object_name" according to "file_name" */
void FormulateFilePath(const UBYTE *object_name,UBYTE  *file_name)
{
    ULONG len =0,count = 0;
    char * pch;
    /*Check if the path has a '///mnt/iAppLoc' or '///iAppLoc'*/
    if(!((*(object_name+3)== 'i')
        && (*(object_name+4)=='A')
        && (*(object_name+5)=='p')
        && (*(object_name+6)=='p') 
        && (*(object_name+7)=='L')
        && (*(object_name+8)=='o')
        && (*(object_name+9)=='c')))
    /* if the path has 'mnt/iAppLoc' then enter the loop  */
    {
        /* If the URL consists of "/mnt/iAppLoc", consider it as a interactive application.*/
        pch = strstr(object_name,IAPP_FOLDER_PATH );
        if( NULL != pch)
        {
            strcpy ((char *)file_name, (const char *)pch);
        }
        else
        {
            strcpy ((char *)file_name, (const char *)FileSysRootDir);
            strcat((char *)file_name, (const char *)object_name);
        }
    }
    /* if the path has '/iAppLoc' then formulate the file path(file_name) as below.  */
    else 
    {
        object_name = strstr(object_name, "/iAppLoc" );
        strcpy( (char *)file_name , (const char *)add );
        strcat( (char *)file_name , (const char *)object_name);
    }
    FM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "FormulateFilePath", " object_name: %s file_name: %s",object_name,file_name));
}
#endif

/********************************************************************/
/************************** FMOpen   ********************************/
/********************************************************************/

STATUS FMOpen (const UBYTE *object_name, const UBYTE *open_mode, ULONG *obj_size, FM_FILE *file_handle, UBYTE **p_p_obj_data)
{
    UBYTE file_name [_MAX_PATH + 1];
    UBYTE mode [4];
    STATUS status = ERR_FILE_NOT_FOUND;
    FILE *dos_file_tag;
#ifdef MHDK_STBS
    FAT *existingFile = NULL;
#endif

    /* add byte mode to open */
    strcpy ((char *)mode, (const char *)open_mode);
    strcat ((char *)mode, (const char *)"b");

    if (mode[0]=='w')
    {
        /* temp measure - don't create actual file in filesystem for writable files */
        file_handle->ram_tag = (MEMORY_TAG)APIPseudoMalloc(*obj_size + 1);
        /* If allocated OK */
        if (file_handle->ram_tag != NULL)
        {
            /*This is where the object lives, to be returned to caller*/
            *p_p_obj_data = file_handle->ram_tag;
            status = OK;
        }
    }
    else
    {

#ifdef MHDK_STBS
        if (strncmp(object_name,DSMCC_URL_SCHEMA,strlen(DSMCC_URL_SCHEMA)) == 0)
        {
            // dsmcc caching. Change the open mode to read only.
            sprintf(mode,"rb");
        }
        /* formulate "object_name" according to "file_name" */
        FormulateFilePath(object_name,file_name);
#else
        ConvertToDos (object_name, file_name, (UBYTE)(mode[0]=='w' ? RAM_SCHEME : FILE_SCHEME));
#endif

        /*Open file from the mounted location*/
        dos_file_tag = fopen ((const char *)file_name, (const char *)mode);

        /*If opened successfully*/
        if(dos_file_tag != NULL)
        {
            /*If open mode is for read - i.e. file not to be created!*/
            if(open_mode[0] == 'r')
            {
                /* find the size of the file by seeking to the end and telling the size */
                fseek (dos_file_tag, 0, SEEK_END);
                *obj_size = (ULONG)ftell (dos_file_tag);
            }

            /*Allocate some dynamic memory for the object
                        and store abs ptr so we can free it when object is closed*/
#ifndef MHDK_STBS
            file_handle->ram_tag = (MEMORY_TAG)APIPseudoMalloc(*obj_size + 1);
#else 
            existingFile = GetFATFile(file_name);

            if (existingFile == NULL)
            {
                file_handle->ram_tag = (MEMORY_TAG)APIPseudoMalloc(*obj_size + 1);
            }
            else
            {
                file_handle->ram_tag = existingFile->file_start;
            }
#endif
            /* If allocated OK */
            if (file_handle->ram_tag != NULL)
            {
                if(open_mode[0] == 'r')
                {
                    /* reset the pointers for the read */
                    fseek (dos_file_tag, 0, SEEK_SET);

                    /*copy object to newly allocated memory*/
                    if(fread ((void*)file_handle->ram_tag, *obj_size, 1, dos_file_tag) == 1)
                    {
                        /*This is where the object lives, to be returned to caller*/
                        *p_p_obj_data = file_handle->ram_tag;

                        status = OK;
                    }
                }
                else
                {
                    /*This is where the object lives, to be returned to caller*/
                    *p_p_obj_data = file_handle->ram_tag;
                    status = OK;
                }

                /*close the DOS file*/
                fclose(dos_file_tag);
            }
        }
    }
    return (status);
}

#ifdef MHDK_STBS
/* Read all the EPG resource binaries and store it in a file system */
STATUS FMReadResourceBinaryforSTBS()
{
    ULONG count=0;
    STATUS  status      = ERROR;
    FM_FILE file_handle = { 0 };

    /* A Structure which holds the file name and related parameters
     in a Folder */
    struct dirent *dirEntry;
    /* Pointer to a directory system*/
    DIR *dp;

    /* OpenDir, ReadDir - should be mapped to SYSTEM_API calls. struct dirent, DIR should be mapped to local SYSTEM_STRUCTURES */
    dp = opendir(FileSysRootDir);
    if(dp == NULL)
    {
        FM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "FMReadResourceBinaryforSTBS", "Unable to open %s directory",FileSysRootDir ));
    }
    else
    {
        while((dirEntry = readdir(dp)))
        {
            if((NULL != strstr(dirEntry->d_name,".bin")) ||(NULL != strstr(dirEntry->d_name,".properties") ))
            {
                filesys[count].filename = (UBYTE *)malloc(_MAX_PATH);
                strcpy((char *)filesys[count].filename,(const char *)"/");
                strcat((char *)filesys[count].filename, (const char *)dirEntry->d_name);
                /* Stores all EPG resource file names and the corresponding RAM tag
                pointers present in the file folder.*/
                status = FMOpen (filesys[count].filename,
                                    "r",
                                    (ULONG *)&(filesys[count].file_length),
                                    &file_handle,
                                    &(filesys[count].file_start));
                if(status != OK)
                    FM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "FMReadResourceBinaryforSTBS", "Unable to open %s", dirEntry->d_name));
            
                count++;

            }
        }
    }
}

/*  This is to set the resident file system for STBS. This will be called only from STBS module.
    STBS can configure the desired EPG and resident applications by using this function           */
void setResidentFS(char *defaultFS)
{
    char *temp_EPG_path;

    /* Set the EPG location */
    if(strlen(defaultFS) > 1)
    {
        temp_EPG_path = strstr(EPG_path,"file");
        *temp_EPG_path='\0';
        strcat((char *)EPG_path,(const char *)defaultFS);
    }

}

BOOLEAN isFileInFAT(MEMORY_TAG ram_tag)
{
    int i = 0;
    BOOLEAN bTaginFilesys = FALSE;
    for(i =0; i< MAX_RES_BIN_FILES; i++)
    {
        if (filesys[i].filename != NULL)
        {
            if (filesys[i].file_start == ram_tag)
            {
                /* Do not release the memory */
                bTaginFilesys = TRUE;
                break;
            }
        }
    }
    return bTaginFilesys;
}

#endif


/********************************************************************/
/************************** FMInit   ********************************/
/********************************************************************/
STATUS FMInit (const FAT *flash_files)
{
    /* EPG location(file) should be read from a configuration file.*/

    strcpy((char *)FileSysRootDir,(const char *)EPG_path);

#ifdef MHDK_STBS
    /* Read all the EPG resource binaries and store it in a file system */
    FMReadResourceBinaryforSTBS();
#endif

   /* For Windows, GetCurrentDirectory() to be called to update FileSysRootDir, here */

    return (OK);
}


/********************************************************************/
/************************** FMInitFile  *****************************/
/********************************************************************/
void FMInitFile (void)
{
    /*Do nothing*/
}


/********************************************************************/
/************************** FMClose   *******************************/
/********************************************************************/
STATUS FMClose (FM_FILE *file_handle)
{
#ifndef MHDK_STBS
    APIPseudoFree((void*)file_handle->ram_tag);
#else 
    if (!isFileInFAT(file_handle->ram_tag))
    {
        APIPseudoFree((void*)file_handle->ram_tag);
    }
#endif
    return (OK);
}

/********************************************************************/
/************************** FMCloseAll  *****************************/
/********************************************************************/
STATUS FMCloseAll (ULONG task_id)
{
    /*Not (yet) supported*/
    return (OK);
}

#ifndef MHDK_STBS  

/********************************************************************/
/************************** ConvertToDos  *****************************/
/********************************************************************/

static void ConvertToDos (const UBYTE *object_name, UBYTE *file_name, UBYTE scheme)
{
    size_t len;
    size_t count;
    
    if ((scheme==FILE_SCHEME)
        && (strlen(object_name)>3) 
        && (*object_name=='/')
        && (*(object_name+1)=='/')
        && (*(object_name+2)=='/'))
    {
        /* This is an absolute file URL e.g. file:///w:/epgsim/html/home.htm */
        strcpy(file_name, (object_name+3));
    }
    else
    {
        /* This is a relative URL - e.g. file:/home.htm */
        
        
        /* start with the base name */
        strcpy ((char *)file_name, (const char *)FileSysRootDir);
        
        /* add the scheme part */
        if (scheme == FILE_SCHEME)
            strcat ((char *)file_name, (const char *)FLASH_DIRECTORY);
        else if (scheme == DSMCC_SCHEME)
            strcat ((char *)file_name, (const char *)DSMCC_DIRECTORY);
        else
            strcat ((char *)file_name, (const char *)RAMFILE_DIRECTORY);
        
        /* add the rest */
        strcat ((char *)file_name, (const char *)object_name);
    }
    
    /* remove the crap at the end */
    len = strlen (file_name);
    
    for (count = 0; count <= len; count++)
    {
        /* if an http UBYTE in present remove it */
        if(file_name[count] == '#' ||
            file_name[count] == '?')
        {
            /* terminate string and exit loop */
            file_name[count] = 0;
            break;
        }
    }
    
    /* convert the / to \ */
    len = strlen (file_name);
    
    for (count = 0; count <= len; count++)
    {
        if (file_name[count] == '/' )
            file_name[count] = '\\';
    }
}

#endif /* MHDK_STBS */

