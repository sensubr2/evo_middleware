/*****************************************************************************
*  Copyright (c) 2004  : NDS - News Digital Systems
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in News Digital Systems Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  XTV
*  Task/Module Name    :  xarchive
*  File Name           :  xarc.c
*  Author              :  Yigal Ben-natan
*  Originated          :  22/06/04
*  Description         :
******************************************************************************/
#include "PSCSer_common.h"
#include "xgeneral.h"
#include "tftp.h"
#include "opentvx.h"
#include "dump_rec.h"
#include <xtvfsapi.h>
#include "dl_man.h"
#include "xarc.h"

#define MAX_FILES 12
#define HDD0_FILESYS_ID                 3


/*static varibles*/
static char dir_list[MAX_FILES][30];
static int file_counter = 0 ;
static XBOOL restore_work = XFALSE ;
static XBOOL backup_work = XFALSE ;
static XCATHANDLE backup_cat_handle;
static XPROGHANDLE backup_prog_handle;
static XBOOL gen_include_str_file;
static unsigned long restore_total_amount = 0;

/*Extern */
unsigned long recvfile_amount ;
unsigned long sendfile_amount ;

/*Static Functions*/
static int DLM_FileEnum(char *path,xtvfsStatusObject *pstat);

/*Recieve a Backup request and keep the relevant parameters*/
/*
XSTATUS DLM_BackupPlannerEntry(XCATHANDLE cat_handle, XPROGHANDLE prog_handle , XBOOL include_str_file)
{
    backup_work = XTRUE ;
    backup_cat_handle=cat_handle;
    backup_prog_handle=prog_handle;
    gen_include_str_file = include_str_file ;
    return 0;
}
*/
/*Recieve a Restore  request and keep the relevant parameters*/
/*
XSTATUS DLM_RestorePlannerEntry(void *ptr)
{
    restore_work = XTRUE ;
    return 0;
}
*/

/*
XSTATUS DLM_RestorePercentage(int *per)
{
    if(restore_work)
    {
        *per= (recvfile_amount /(restore_total_amount/100));
    }
    else
        *per = 0;
    return 0 ;

}
*/

/*Expose internal varibles to let DL manager know if work is required */
XBOOL Xarc_BackupWork2Do(void)
{
    return backup_work;
}
XBOOL Xarc_RestoreWork2Do(void)
{
    return restore_work;
}

/*The Actual backup operation function*/
XSTATUS DLM_BackupPlannerEntryActual( )
{
    xtvfsFile filehandle;
    int i;
    char filename1[]="DLM\\rec_dump.dat";
    char filename2[]="DLM\\dir_list.dat";
    int stat;
    char contentdirname[30];
    xtvfsFile record_file_handle1;
    xtvfsFile record_file_handle2;
    E_XCATALOG_DUMP dump_record;
    int ret_size;
    XI64 psize;
    XLONG phigh ;
    XULONG plow ;

    o_memset(dir_list, 0, sizeof(dir_list));

    /*Dump the record from  the DB to a structure and send it to a file */
    stat= XTVFS_Open(filename1, XFS_MODE_DFS | XFS_MODE_CREATE | XFS_MODE_RDWR, 0 , &record_file_handle1);
    printf ("recdump.dat open for read-write =  %i\n", stat);
    DLM_DumpRecord( backup_cat_handle,backup_prog_handle, &dump_record);
    ret_size = XTVFS_Write(record_file_handle1, (char *)&dump_record ,sizeof(dump_record) ,(XTVFS_Trans) (-1));
    /*possibility : Tftp it to the server*/

    //stat =  o_file_open("/hdd0/r19", OTV_O_CREAT | OTV_O_STREAM , OTV_OWNER_READ_WRITE_PERMISSION/*OTV_WORLD_READ_WRITE_PERMISSION*/, 0x7fffffff);
    //printf ("stat of creating 17 openTv file =  %i\n", stat);
    /*MAKE_FILE_NODE( root_fnode, HDD0_FILESYS_ID, 1 );
    MAKE_FILE_NODE( new_fnode, HDD0_FILESYS_ID, 2 );
    stat = OfwDirectoryWriteEntry(root_fnode,
                                     2,
                                     "r18",
                                     new_fnode);
    printf ("recdump.dat open for read-write =  %i\n", stat);*/



    /*Take the file name, make a list of all the files in the dir, and put it as a file in the backup server*/
    stat= XTVFS_Open(filename2, XFS_MODE_DFS | XFS_MODE_CREATE | XFS_MODE_RDWR, 0 , &record_file_handle2);
    printf ("recdump.dat open for read-write =  %i\n", stat);
    XCATALOG_GetPropString(backup_cat_handle, backup_prog_handle, E_XCATALOG_PROP_FILE_NAME, contentdirname);
    printf ("The content dir name =  %s\n", contentdirname);
    XTVFS_Enumerate(contentdirname, XTVFS_MATCH_FILES, "*.*",1,DLM_FileEnum);
    /*wait to get all the info*/
    X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec ()/2);
    /*Write the files names, also for zero names*/
    ret_size = XTVFS_Write(record_file_handle2, contentdirname ,20 ,(XTVFS_Trans) (-1));
    printf("ret_size of putting the name = %d %s \n", ret_size  , contentdirname);
    for (i=0; i <MAX_FILES ; i++)
    {
       ret_size = XTVFS_Write(record_file_handle2, dir_list[i] ,30 ,(XTVFS_Trans) (-1));
       printf ("recdump_handle %d bytes written  %s\n", ret_size, dir_list[i] );
    }
    /*possibility : Tftp it to the server*/

    /*Store all the files in the directory in the backup directory*/
    for (i=0; i< file_counter ; i++)
    {
       char server_fn[20]="backup/";
       int j=0;
       /*find extention*/
       char extention[4];
       char *path_ptr ;

       /*find extention*/
       path_ptr = &(dir_list[i]);
       while ( *path_ptr != '\0' && *path_ptr != '.')
        path_ptr++;

       if(*path_ptr == '.')
       {
        extention[0] =*(path_ptr+1);
        extention[1] =*(path_ptr+2);
        extention[2] =*(path_ptr+3);
       }
       extention[3] = '\0';
       printf ("our extention is %s\n", extention);

       if (O_strncmp(extention, "STR" , 3)== 0 ) /*STR file should be handled as VFS files*/
       {
            if (XTVFS_Open(dir_list[i], XFS_MODE_VFS | XFS_MODE_CREATE | XFS_MODE_RDWR, 0 , &filehandle) != XTVFS_SUCCEED)
                 printf ("open_file vfs failed %s\n", dir_list[i]);
       }
       else if (O_strncmp(extention, "EXT" , 3)!= 0 ) /*ext file is not used (should created fropm scratch during the resotre)*/
       {
            if (XTVFS_Open(dir_list[i], XFS_MODE_DFS | XFS_MODE_CREATE | XFS_MODE_RDWR, 0 , &filehandle) != XTVFS_SUCCEED)
                 printf ("open_file dfs failed %s\n", dir_list[i]);
       }

       XTVFS_GetSize(filehandle , &psize);
       XI64GetLong(&psize, &phigh, &plow);
       printf ("The size to be send %i %i\n", plow , phigh);

       /*we want to send it without the dir prefix*/
       while (dir_list[i][j] != '\\'  && dir_list[i][j] !='\0')
            j++;
       if(dir_list[i][j] == '\\')
            j++;
       else
            j=0 ;
       o_strcat(server_fn,&(dir_list[i][j]));
       printf ("going to send  %s\n", server_fn);
       /*Sending the file if required */
       if (O_strncmp(extention, "EXT" , 3)!= 0 )
         if (O_strncmp(extention, "STR" , 3)!= 0 || gen_include_str_file == XTRUE)
               sendfile(filehandle, server_fn, "octet",(O_strncmp(extention, "STR" , 3)== 0) );
       XTVFS_Close(filehandle);

       /*Storing the sent amount of str file */
       if (O_strncmp(extention, "STR" , 3)== 0)
       {
            restore_total_amount = sendfile_amount ;
            printf ("send was %u bytes\n", restore_total_amount);
       }
       /*XTVFS_Delete(dir_list[i]);*/

    } /*for*/

    XTVFS_Close(record_file_handle1);
    XTVFS_Close(record_file_handle2);
    backup_work = XFALSE ;
    file_counter = 0 ;

    /*Setting The entry to reflect the backup[ operation */
    /*stat=CATALOG_SetPropNumberInternal (backup_cat_handle, backup_prog_handle,E_XCATALOG_PROP_EVENT_STATUS,(XULONG)E_XEVENT_STAT_RECORDED,XTRUE);
    printf ("stat of setting status %i\n", stat );
    stat=CATALOG_SetPropNumberInternal (backup_cat_handle, backup_prog_handle,E_XCATALOG_PROP_INTERNAL_RECORD_STATUS,(XULONG )E_INTERNAL_REC_RECORDED,XTRUE);
    printf ("stat of setting internal status %i\n", stat ); */


/*4. put all the files */

    return XSTATUS_OK;
}

/*The Actual restore operation function*/
XSTATUS DLM_RestorePlannerEntryActual(void *ptr)
{
/*1. get the constant name file && and the files in dir constant file*/
    xtvfsFile record_file_handle1;
    xtvfsFile record_file_handle2;
    int i,k;
    char filename1[]="DLM\\rec_dump.dat";
    char filename2[]="DLM\\dir_list.dat";
    char pure_name[20] ;
    int stat,ret_size;
    E_XCATALOG_DUMP dump_record;
    XPROGHANDLE prog_handle;
    char full_dir_name[20]="/hdd0/";


    /*Get the list of the files we need to restore */
    o_memset(dir_list, 0, sizeof(dir_list));
    stat= XTVFS_Open(filename2, XFS_MODE_DFS | XFS_MODE_CREATE | XFS_MODE_RDWR, 0 , &record_file_handle2);
    printf ("recdump.dat open for read-write =  %i\n", stat);
    ret_size = XTVFS_Read(record_file_handle2, pure_name ,20 );
    printf("reading the name = %d %s\n", ret_size, pure_name);
    for (i=0; i < MAX_FILES ; i++)
    {
        ret_size = XTVFS_Read(record_file_handle2, dir_list[i] ,30 );
        printf ("recdump_handle %d bytes readen  %s\n", ret_size, dir_list[i] );
    }

    /*Restoring the DB record , and setting it again */
    stat= XTVFS_Open(filename1, XFS_MODE_DFS | XFS_MODE_CREATE | XFS_MODE_RDWR, 0 , &record_file_handle1);
    printf ("recdump.dat open for read-write =  %i\n", stat);
    ret_size = XTVFS_Read(record_file_handle1, &dump_record ,sizeof(dump_record) );
    DLM_BuildRecord(backup_cat_handle, &prog_handle, &dump_record, pure_name);
    o_strcpy(&(full_dir_name[6]), pure_name);
    stat =  o_file_open(full_dir_name, OTV_O_CREAT | OTV_O_STREAM , OTV_OWNER_READ_WRITE_PERMISSION/*OTV_WORLD_READ_WRITE_PERMISSION*/, 0x7fffffff);
    printf ("stat of creating openTv %s  file =  %i n", full_dir_name, stat);


    /*TODO : making A dir to get all the restored content file*/

    /*Start recieving the files */
    /*Do it in two passes , to foce the STR to be downloaded last */
    for(k=0; k<2;k++)
    {
        i=0;
        while(o_strlen(dir_list[i]) && i<MAX_FILES)
        {
            /*find extention*/
            char extention[4];
            char *path_ptr ;
            xtvfsFile filehandle;
            char server_fn[20]="backup/";
            int j= 0;


            printf ("trying to get %d %s\n",j, dir_list[i]);

            /*find extention*/
            path_ptr = &(dir_list[i]);
            while ( *path_ptr != '\0' && *path_ptr != '.')
                path_ptr++;

            if(*path_ptr == '.')
            {
                extention[0] =*(path_ptr+1);
                extention[1] =*(path_ptr+2);
                extention[2] =*(path_ptr+3);
            }
            extention[3] = '\0';
            printf ("going to open_file %s %s\n", dir_list[i], extention);

            if (O_strncmp(extention, "EXT" , 3)== 0 )
            {
               /*Don't get ext files , they should be created automatically when creating the str files */
                i++;
                continue;
            }
            if (O_strncmp(extention, "STR" , 3)== 0 )
            {
                if (k==0) {
                     i++;
                     continue;
                }
                if (XTVFS_Open(dir_list[i], XFS_MODE_VFS | XFS_MODE_CREATE | XFS_MODE_RDWR, 0 , &filehandle) != XTVFS_SUCCEED)
                    printf ("open_file vfs failed %s\n", dir_list[i]);
            }
            else
            {
                if (k==1){
                     i++;
                     continue;
                }
                if (XTVFS_Open(dir_list[i], XFS_MODE_DFS | XFS_MODE_CREATE | XFS_MODE_RDWR, 0 , &filehandle) != XTVFS_SUCCEED)
                    printf ("open_file dfs failed %s\n", dir_list[i]);
            }

            /*Setting the correct name in the tftp server*/
            while (dir_list[i][j] != '\\'  && dir_list[i][j] !='\0')
                 j++;
            if(dir_list[i][j] == '\\')
                 j++;
            o_strcat(server_fn,&(dir_list[i][j]));
            printf ("going to get from server %s\n", server_fn);


            /*recieve the files */
            recvfile(filehandle, server_fn, "octet",1 ,(O_strncmp(extention, "STR" , 3)== 0));
            XTVFS_Close(filehandle);

            printf ("total recieved %i \n" , recvfile_amount);
            /*Todo : check if the following code has any effect*/
            /*if (O_strncmp(extention, "STR" , 3)== 0 )
            {
                if (XTVFS_Open(dir_list[i], XFS_MODE_VFS | XFS_MODE_CREATE | XFS_MODE_RDWR, 0 , &filehandle) != XTVFS_SUCCEED)
                    printf ("open_file vfs2 failed %s\n", dir_list[i]);
            }
            else
            {
                if (XTVFS_Open(dir_list[i], XFS_MODE_DFS | XFS_MODE_CREATE | XFS_MODE_RDWR, 0 , &filehandle) != XTVFS_SUCCEED)
                    printf ("open_file dfs2 failed %s\n", dir_list[i]);
            } */
            XTVFS_Close(filehandle);
            i++;
        } /*while */
    }
    XTVFS_Close(record_file_handle1);
    XTVFS_Close(record_file_handle2);
/*2. get and save all the files*/
/*Add a record*/
    restore_work = XFALSE ;
   //   restore_total_amount = 0 ;

    return 0;
}

/*Gathering all the files in a specific directory*/
static int DLM_FileEnum(char *path,xtvfsStatusObject *pstat)
{

    o_strcpy(dir_list[file_counter], path);
    file_counter++ ;
    printf("getting a file =  %s\n", path);
    return 0;
}
