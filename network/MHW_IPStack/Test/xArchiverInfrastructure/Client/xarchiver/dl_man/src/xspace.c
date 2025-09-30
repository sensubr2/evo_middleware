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
*  Task/Module Name    :  xSpace
*  File Name           :  xspace.c
*  Author              :  Yigal Ben-natan
*  Originated          :  22/06/04
*  Description         :
******************************************************************************/
#include "PSCSer_common.h"
#include "xgeneral.h"
#include "tftp.h"
#include <xtvfsapi.h>
#include "dl_man.h"
#include "xspace.h"

typedef struct file_data_
{
    char name[10];
    int len;
    char event_name[20]
} file_data;


static XBOOL getnew_work = XFALSE ;
static XCATHANDLE getnew_cat_handle ;
static unsigned long new_total_amount = 0;
/*Extern */
extern unsigned long recvfile_amount ;
extern unsigned long sendfile_amount ;

/*Recieve a get new file  request and keep the relevant parameters*/
XSTATUS DLM_RestoreNewFile(XCATHANDLE cat_handle)
{
    getnew_cat_handle=cat_handle;
    getnew_work = XTRUE ;
}

XSTATUS DLM_NewFilePercentage(int *per)
{
    if(getnew_work)
    {
        *per =  (recvfile_amount /(new_total_amount/100));
    }
    else
        *per = 0 ;
    return 0;
}

/*Functions that expose internal working status information */
XCATHANDLE GetXspaceCatHanlde(void)
{
    return getnew_cat_handle;
}
XBOOL XSPACE_Work2Do(void)
{
    return getnew_work;
}

/*The actual function to get the files */
XSTATUS DLM_RestoreNewFileActual(XCATHANDLE cat_handle)
{
    xtvfsFile record_file_handle, filehandle;
    char data_filename[]="DLM\\file_d.dat";
    char filename[20];
    char dir_name[20];
    char full_dir_name[20]="/hdd0/";
    char pure_fn[20]="videos/";
    char contentdirname[30];

    XPROGHANDLE xproghandle = XPROGHANDLE_ILLEGAL;
    MW_EVENT_REF                mw_event_ref;
    XLOCATOR                    event_locator;
    XTIME                       event_time    = XTIME_ZERO;
    XDURATION                   event_duration = 200*MILI_PER_MIN;
    XDURATION                   real_duration = 200*MILI_PER_MIN;
    ot_fnode        root_fnode;
    ot_fnode        new_fnode;

    int stat,ret_size;
    file_data tftp_file_data;

    /*Getting the information files about the file to get */
    stat= XTVFS_Open(data_filename, XFS_MODE_DFS | XFS_MODE_CREATE | XFS_MODE_RDWR, 0 , &record_file_handle);
    printf ("file_d.dat open for read-write =  %i\n", stat );
    recvfile(record_file_handle, "file_d.dat" , "octet" , 0 , XFALSE);
    XTVFS_Close(record_file_handle);

    /*Extract the file information*/
    ret_size = XTVFS_Read(record_file_handle, &tftp_file_data ,sizeof(tftp_file_data) );
    printf ("recdump_handle %d bytes readen = %s %d %s\n", ret_size, tftp_file_data.name ,tftp_file_data.len, tftp_file_data.event_name );
    new_total_amount = tftp_file_data.len ;
    o_strcpy(dir_name, tftp_file_data.name);
    o_strcpy(&(full_dir_name[6]), tftp_file_data.name);
    printf ("dir_name =   %s %s \n",  dir_name , full_dir_name );

    /*Creating a directory for the content to restore */
    //stat = XTVFS_MkDir(dir_name);
    //printf ("stat of making dir  %i\n", stat );
    stat = o_file_open(full_dir_name, OTV_O_CREAT | OTV_O_STREAM , OTV_WORLD_READ_WRITE_PERMISSION, 0xffffffff);
    /*MAKE_FILE_NODE( root_fnode, HDD0_FILESYS_ID, 1 );
    MAKE_FILE_NODE( new_fnode, HDD0_FILESYS_ID, 2 ); */
    /*stat = OfwDirectoryWriteEntry(root_fnode,
                                     2,
                                     dir_name,
                                     new_fnode);*/

    printf ("stat of making dir  %i\n", stat );

    /*Building a DB entry */
    mw_event_ref.service_ref.channel_key = 2;
    mw_event_ref.service_ref.svl_id = 2; /* This is the unique BSkyB's system SVL TODO - define it in a general location */
    mw_event_ref.event_id = 10;
    printf ("stat of creating locator %i\n", stat );

    stat = XMW_LOCATOR_MakeEvent(XTRUE, mw_event_ref, &event_locator);
    stat = XCATALOG_AddItem(cat_handle,
                                    &xproghandle,
                                    &event_locator.type.event,
                                    &event_time,
                                    event_duration,
                                    F_XBOOKING_STRATEGY_RECORD);
    printf ("stat of adding item  %i\n", stat );
    /*XCATALOG_SetPropBool(cat_handle, xproghandle, E_XCATALOG_PROP_SCHEDULE_INFO_AVAILABLE, XTRUE);*/
    stat=XCATALOG_SetPropString (cat_handle, xproghandle, E_XCATALOG_PROP_EVENT_NAME, tftp_file_data.event_name);
    stat=CATALOG_SetPropNumberInternal (cat_handle, xproghandle,E_XCATALOG_PROP_EVENT_STATUS,(XULONG)E_XEVENT_STAT_RECORDED,XTRUE);
    stat=CATALOG_SetPropNumberInternal (cat_handle, xproghandle,E_XCATALOG_PROP_INTERNAL_RECORD_STATUS,(XULONG )E_INTERNAL_REC_RECORDED,XTRUE);
    stat=CATALOG_SetPropNumberInternal (cat_handle, xproghandle,E_XCATALOG_PROP_DURATION_REAL,(XULONG)real_duration,XTRUE);
    stat = XCATALOG_SetPropString(cat_handle, xproghandle, E_XCATALOG_PROP_FILE_NAME, dir_name);
    XCATALOG_SetPropString(cat_handle, xproghandle, E_XCATALOG_PROP_FILE_NAME, contentdirname);
    stat=XCATALOG_FinishProcess (cat_handle, xproghandle, XTRUE);

    /*Getting all the content and MD files */
    o_memset (filename, 0 , sizeof(filename));
    o_strcpy(filename,dir_name);

    o_strcat(filename, "\\META_MAN.XMD");
    o_memset(pure_fn , 0 , sizeof(pure_fn));
    o_sprintf(pure_fn, "videos/");
    o_strcat(pure_fn,"META_MAN.XMD");
    printf ("open_file dfs wil start  %s\n", filename);
    if (XTVFS_Open(filename, XFS_MODE_DFS | XFS_MODE_CREATE | XFS_MODE_RDWR, 0 , &filehandle) != XTVFS_SUCCEED) {
            printf ("open_file dfs failed %s\n", filename);
    }
    printf ("going to get  %s\n", pure_fn);
    recvfile(filehandle, pure_fn, "octet",1 ,XFALSE);
    printf ("total recieved %i \n" , recvfile_amount);
    XTVFS_Close(filehandle);

    o_memset (filename, 0 , sizeof(filename));
    o_strcpy(filename,dir_name);
    o_strcat(filename, "\\META_MAN.XMA");
    o_memset(pure_fn , 0 , sizeof(pure_fn));
    o_sprintf(pure_fn, "videos/");
    o_strcat(pure_fn,"META_MAN.XMA");
    printf ("open_file dfs wil start  %s\n", filename);
    if (XTVFS_Open(filename, XFS_MODE_DFS | XFS_MODE_CREATE | XFS_MODE_RDWR, 0 , &filehandle) != XTVFS_SUCCEED){
            printf ("open_file dfs failed %s\n", filename);
    }
    printf ("going to get  %s\n", pure_fn);
    recvfile(filehandle, pure_fn, "octet",1 ,0);
    printf ("total recieved %i \n" , recvfile_amount);
    XTVFS_Close(filehandle);

    o_memset (filename, 0 , sizeof(filename));
    o_strcpy(filename,dir_name);
    o_strcat(filename, "\\META_MAN.XMV");
    o_memset(pure_fn , 0 , sizeof(pure_fn));
    o_sprintf(pure_fn, "videos/");
    o_strcat(pure_fn,"META_MAN.XMV");
    printf ("open_file dfs wil start  %s\n", filename);
    if (XTVFS_Open(filename, XFS_MODE_DFS | XFS_MODE_CREATE | XFS_MODE_RDWR, 0 , &filehandle) != XTVFS_SUCCEED) {
            printf ("open_file dfs failed %s\n", filename);
    }
    printf ("going to get  %s\n", pure_fn);
    recvfile(filehandle, pure_fn, "octet",1 ,0);
    printf ("total recieved %i \n" , recvfile_amount);
    XTVFS_Close(filehandle);

    o_memset (filename, 0 , sizeof(filename));
    o_strcpy(filename,dir_name);
    o_strcat(filename, "\\META_MAN.XMI");
    o_memset(pure_fn , 0 , sizeof(pure_fn));
    o_sprintf(pure_fn, "videos/");
    o_strcat(pure_fn,"META_MAN.XMI");
    printf ("open_file dfs wil start  %s\n", filename);
    if (XTVFS_Open(filename, XFS_MODE_DFS | XFS_MODE_CREATE | XFS_MODE_RDWR, 0 , &filehandle) != XTVFS_SUCCEED){
            printf ("open_file dfs failed %s\n", filename);
    }
    printf ("going to get  %s\n", pure_fn);
    recvfile(filehandle, pure_fn, "octet",1 ,0);
    printf ("total recieved %i \n" , recvfile_amount);
    XTVFS_Close(filehandle);

    o_memset (filename, 0 , sizeof(filename));
    o_strcpy(filename,dir_name);
    o_strcat(filename, "\\");
    o_strcat(filename,dir_name);
    o_strcat(filename,".str");
    o_memset(pure_fn , 0 , sizeof(pure_fn));
    o_sprintf(pure_fn, "videos/");
    o_strcat(pure_fn,dir_name);
    o_strcat(pure_fn,".str");
    printf ("open_file vfs wil start  %s\n", filename);
    if (XTVFS_Open(filename, XFS_MODE_VFS | XFS_MODE_CREATE | XFS_MODE_RDWR, 0 , &filehandle) != XTVFS_SUCCEED) {
            printf ("open_file dfs failed %s\n", filename);
    }
    printf ("going to get  %s\n", pure_fn);
    recvfile(filehandle, pure_fn, "octet",1 ,1);
    printf ("total recieved %i \n" , recvfile_amount);
    XTVFS_Close(filehandle);

    XTVFS_Close(record_file_handle);
/*2. get and save all the files*/
/*Add a record*/
    getnew_work = XFALSE ;
    new_total_amount = 0 ;

    return 0;
}
