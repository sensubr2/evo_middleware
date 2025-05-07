
#include <stdafx.h>
#include "testcases.h"


#define  HDI_FFS_ERR_FLASH_FAILED           16
#define  HDI_FFS_ERR_FILE_NOT_FOUND         17
#define  HDI_FFS_ERR_OUT_OF_SPACE           18
#define  HDI_FFS_ERR_FILE_EXISTS            19
#define  HDI_FFS_ERR_PARAMETER              20
#define  HDI_FFS_ERR_END_OF_FILE            21

/*******SHIM  JFFS ERROR FOR DIRECTORY CREATION ********/
#define HDI_FFS_ERR_DIR_CREATE_PATH_EXISTS      27  /*pathname already exists (not necessarily as a directory)*/
#define HDI_FFS_ERR_DIR_CREATE_NO_PERMISSION    28  /*The parent directory does not allow write permission to the process*/
#define HDI_FFS_ERR_DIR_CREATE_PATH_NOT_FOUND   29  /*A directory component in pathname does not exist or is a dangling symbolic link*/
#define HDI_FFS_ERR_DIR_CREATE_OUT_OF_SPACE     30  /*The device containing pathname has no room for the new directory.*/
#define HDI_FFS_ERR_DIR_CREATE_FAILED           31  /*for all other return values*/

/*******SHIM  JFFS ERROR FOR DIRECTORY DELETION ********/
#define HDI_FFS_ERR_DIR_DELETE_NOT_DIRECTORY    32  /*pathname, or a component used as a directory in pathname, is not, in fact, a directory*/
#define HDI_FFS_ERR_DIR_DELETE_NO_PERMISSION    33  /*The filesystem containing pathname does not support the removal of directories */
#define HDI_FFS_ERR_DIR_DELETE_PATH_NOT_FOUND   34  /*A directory component in pathname does not exist or is a dangling symbolic link*/
#define HDI_FFS_ERR_DIR_DELETE_DIR_BUSY         35  /*pathname is currently in use by the system or some process that prevents its removal */
#define HDI_FFS_ERR_DIR_DELETE_NOT_EMPTY        36  /*directory to be deleted is not empty*/
#define HDI_FFS_ERR_DIR_DELETE_FAILED           37  /*for all other return values*/


/**************************************************/
/*  FUNCTION    :   HDISHIM_FlashFileOpen()       */
/*  NOTES       :   None                          */
/*  Called By   :   Core                          */
/**************************************************/

 STATUS HDISHIM_FlashFileOpen(  const UBYTE     *filename,
                                    int             open_mode, 
                                    const BOOLEAN   create,
                                    ULONG           *file_id, 
                                    const ULONG     perm)
{
    FILE * pFile;
    STATUS       retVal    = NOT_OK; 
    static int  fd        = 1000;
    char*        op_md    = "NO";

#if 0
    *file_id = fd;
    fd++;
#else
    if(create == TRUE)
    {
        if(open_mode == 1282)    
            op_md = "w+";        /*1282*/
        else
            op_md = "w";
    }
    else
    {        
        if(open_mode == O_RDWR)
            op_md = "r+";
        else
            op_md = "r";
    }

    pFile = fopen ((const char *)filename, op_md);
    if (pFile == NULL)
    {
        return HDI_FFS_ERR_FILE_NOT_FOUND; 
    }

    *file_id = (ULONG)pFile;
#endif
    return OK;
}

HDI_STATUS HDISHIM_FlashFileClose(const ULONG file_id)
{
    int status;
    
    status = fclose ((FILE *)file_id);
    
    if(status == OK)
        status = OK;
    else 
        status = NOT_OK;
    
    return status;
}

 HDI_STATUS HDISHIM_FlashFileWrite( const ULONG file_id, 
                                    const ULONG offset,
                                    const UBYTE *data,
                                    const ULONG length,
                                    int         whence)
{
    int ret;
    int status;
    int length_tmp = length + 1;
    fseek((FILE *)file_id,offset,SEEK_SET);
    ret = fwrite (data,1,length_tmp,(FILE *)file_id);
    
    if(ret == length_tmp)
        status = OK;
    else 
        status = NOT_OK;
    
    return status;
}

 HDI_STATUS HDISHIM_FlashFileRead(const ULONG file_id, 
                                 const ULONG offset,
                                 UBYTE       *data,
                                 ULONG       *length,
                                 int         whence)
{
    int ret;
    int status;
    long lSize;
    size_t result;  
    char * buffer;

    // obtain file size:
    fseek ((FILE *)file_id , offset , whence);
    //lSize = ftell ((FILE *)file_id);
    //rewind ((FILE *)file_id);

    
    // allocate memory to contain the whole file:
    buffer = (char *) malloc ((sizeof(char)*(200)));
    if (buffer == NULL) 
        status = NOT_OK;
    else
    {
    #if 0
        // copy the file into the buffer:
        result = fread (buffer,1,(*length+1),(FILE *)file_id);
        
        if (result != *length+1)
    #else

        buffer = fgets((char *)data, (*length+1), (FILE *)file_id);
            if(!strcmp((char *)data,buffer))            
    #endif
            status = OK;
        else
        {
            status = NOT_OK;
            //strcpy((char *)data,buffer);
        }

        //data = (UBYTE *)buffer;
    }

    return status;

}

HDI_STATUS HDISHIM_FlashFileDelete(const UBYTE *filename)
{
    STATUS status ;
    int i;
    i = remove((const char *)filename );

    if(i != 0)
        status = HDI_FFS_ERR_FILE_NOT_FOUND; 
    else
        status =OK;

    return status;
    
}

HDI_STATUS HDISHIM_FlashFileGetSize(const ULONG file_id, ULONG *file_size)
{
    HDI_STATUS retVal = OK;
    int offset1 = 0,offset2 =0;
    
    offset1 = fseek((FILE *)file_id,0,SEEK_SET);
    offset2 = fseek((FILE *)file_id,0,SEEK_END);
   //*file_size = (ULONG)offset2 - offset1;
   *file_size = 200;
    return retVal;
}

HDI_STATUS HDISHIM_FlashCreateDirectory(char* pathname, int perm)
{          
    return OK;
}

HDI_STATUS HDISHIM_FlashDeleteDirectory(char* pathname)    
{
    return OK;
}
