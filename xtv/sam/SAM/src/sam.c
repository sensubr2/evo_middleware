/*****************************************************************************\
Copyright (C) 2011  : NDS Ltd.

P R O P R I E T A R Y        C O N F I D E N T I A L

The copyright of this document is vested in NDS Ltd. without whose prior
written permission its contents must not be published,adapted
or reproduced in any form or disclosed or issued to any third party.

===========================================================================

\*****************************************************************************\
\Include files
\*****************************************************************************/
#include "xdebug_ng.h"
#include "sam.h"
#include "sam_common.h"
#include "sam_task.h"
#include "xtvfsapi.h"
#include "xporting.h"
#include "sam_config.h"
#include "sam_session.h"
#include "xstring.h"
#include <string.h>
#include <fcntl.h>
#include <stdio.h>
#include "xtvtypes_new_xi64.h"
#include "sam_2_ara.h"
#include "sam_2_lnx.h"
#include "sam_fs.h"
#include "x37_xdevman.h"
#ifdef XTVSER_FEATURE_ARA_CLIENT
#ifdef WIN32
#include "../test/cunit/inc/ara_stubs.h"
#else
#include "xtvfs_2_ara_api.h"
#endif
#endif
#ifdef XTVSER_FEATURE_ARA_SERVER
#include "ara_2_xtvfs_api.h"
#endif

#ifndef SAM_CUNIT_SUPPORT
#include "systemconfig.h"
#endif
#ifdef XTVSER_FEATURE_USE_TMPFS
#include <sys/statvfs.h>
#endif

#include "meta_def.h"
#include "meta_srv.h"


/*****************************************************************************\
\Definitions
\*****************************************************************************/


XDEBUG_DEFINE_FILE("sam.c",SAM)

/*****************************************************************************\
\Constants
\*****************************************************************************/

extern XBOOL sam_task_initialised;
extern XBOOL sam_quota_initialised;
extern void *s_ClientSem[MAX_CLIENTS] ;
extern SAM_CLIENT_DATA client_master[];
extern SAM_DEVICE_LIST deviceList[MAX_DEVICE_SUPPORTED];
static SAM_CB_CLIENT_LIST sam_register_client_list [MAX_CLIENTS_SUPPORTED];

typedef struct _SAM_FILE_SYSTEM_OPEN_FlAGS
{
    XLONG ReadFlag;
    XLONG WriteFlag;
    XLONG CreateFlag;
    XLONG AppendFlag;

    XLONG ReadOnlyFlag;
    XLONG WriteOnlyFlag;
    XLONG ReadWrtieFlag;

    XLONG DFSModeFlag;
    XLONG VFSModerFlag;
    XLONG TruncateFlag;
}SAM_FILE_SYSTEM_OPEN_FlAGS;

typedef struct _SAM_FILE_SYSTEM_SEEK_MODES
{
    XLONG SeekModeSet;
    XLONG SeekModeCur;
    XLONG SeekModeEnd;
    XLONG SeekModeSetAfterEnd;
} SAM_FILE_SYSTEM_SEEK_MODES;

/*Fot quota maintanence*/
typedef enum _SAM_QUOTA_ALLOCATIONTYPE_
{
    BASED_ON_CLUSTER    ,       /*!< @brief   interms of 32k*/
    BASED_ON_PERCENTAGE ,       /*!< @brief   */
}SAM_QUOTA_ALLOCATION_TYPE;



/*Quota based maintenance*/

SAM_QUOTA_LIST SamqQuotaList[MAX_QUOTA_PARTITION ];
SAM_CONFIGURATION_DATA SamQuotaConfiguration;





typedef  XLONG ( *Sam_fsopen)(XCHAR *path, XLONG flags,XI64 *pfilesize, XLONG* fileHandle );
typedef  XLONG ( *Sam_fsclose)(XLONG fd);
typedef  XLONG ( *Sam_fswrite)(XLONG fd,  XCHAR * buffer, XLONG length_bytes,XLONG * bytes_write);
typedef  XLONG ( *Sam_fsread)(XLONG fd,  XCHAR * buffer, XLONG length_bytes,XLONG * bytes_read);
typedef  XLONG ( *Sam_fsseek)(XLONG fd, XI64 *offset,XLONG seek_mode,XI64 * new_offset);
typedef  XLONG ( *Sam_fsrename)(XCHAR *filename, XCHAR *newfile);
typedef  XLONG ( *Sam_fsdelete)(XCHAR *filename);
typedef  XLONG ( *Sam_fsmkdir)(XCHAR *path);
typedef  XLONG ( *Sam_fsrmdir)(XCHAR *path);
typedef  XLONG ( *Sam_fsisdir)(  XCHAR * dir_path, XBOOL *is_dir);
typedef  XLONG ( *Sam_fsgetsize)(XLONG fd, XI64 *size);
typedef  XLONG ( *Sam_fsgetdirsize)(XCHAR *DirectoryPath,XI64 *DirSize);
/*TODO:Need to check*/
typedef     XLONG ( *Sam_fssetoffset)( XLONG OpenMode);
typedef     XLONG ( *Sam_fsstat)( XCHAR * path, SAMXTVFSFileStatus * fileStat);
typedef     XLONG ( *Sam_fstruncate)(XLONG fd, XI64 * new_size);
typedef     XLONG ( *Sam_fssetsize)(XLONG fd, XI64 * new_size);
typedef     XLONG ( *Sam_fsfiledivide)(XLONG fd, XULONG  size,XCHAR *filename);
typedef     XLONG ( *Sam_fsfileflush)(XLONG fd );
typedef  XLONG ( *Sam_fsgfirst)( xtvfsStatusObject *statobj,XCHAR *pattern);
typedef  XLONG ( *Sam_fsgnext)(xtvfsStatusObject *statobj);
typedef  XLONG ( *Sam_fsgdone)(xtvfsStatusObject *statobj);
typedef  XLONG ( *Sam_fsenumerate)( XCHAR * root_search,XLONG match_flags,XCHAR * match_pattern,XLONG maxdepth,XLONG context,XTVENUMCB pxtvenumcb );
typedef  XLONG ( *Sam_fsenumerateEx)( XCHAR * root_search,XLONG match_flags,XCHAR * match_pattern,XLONG maxdepth,SAMENUMCB psamenumcb);
typedef  XLONG ( *Sam_fsgetminoffset)(  XLONG fd,XI64*  pnumbytes);
typedef  XLONG ( *Sam_fsdiskfreespace)(char * pPartPath,XTVFSSpaceInfo * diskInfo);
typedef  XLONG ( *Sam_fsfreecontiguousblocks)(XLONG sam_handle, XI64 * pnumbytes,LBA * lba,XTVFSDMACB pdmacompletecb);
typedef  XLONG ( *Sam_fsgetdirsizerecursive)(XCHAR * DirectoryPath,XI64 * DirSize);

typedef  XLONG (*Sam_fsNotSupported)(void *arg,...);

typedef struct _SAM_FILE_SYSTEM_OBJECT
{
    XSHORT              DriverId;
    XSTRING             DriverName;
    XBOOL               IsInitialised;

    Sam_fsopen          fsopen;
    Sam_fsclose         fsclose;
    Sam_fswrite         fswrite;
    Sam_fsread          fsread;
    Sam_fsseek          fsseek;
    Sam_fsrename        fsrename;
    Sam_fsdelete        fsdelete;
    Sam_fsmkdir         fsmkdir;
    Sam_fsrmdir         fsrmdir;
    Sam_fsisdir         fsisdir;
    Sam_fsgetsize       fsgetsize;
    Sam_fsgetdirsize    fsgetdirsize;
    Sam_fssetoffset     fssetoffset;
    Sam_fsstat          fsstat;
    Sam_fstruncate      fstruncate;
    Sam_fssetsize       fssetsize;
    Sam_fsfiledivide    fsfiledivide;
    Sam_fsfileflush     fsfileflush;
    Sam_fsgfirst        fsgfirst;
    Sam_fsgnext         fsgnext;
    Sam_fsgdone         fsgdone;
    Sam_fsenumerate     fsenumerate;
    Sam_fsenumerateEx   fsenumerateEx;
    Sam_fsgetminoffset  fsgetminoffset;
    Sam_fsdiskfreespace         fsdiskfreespace;
    Sam_fsfreecontiguousblocks  fsfreecontiguousblocks;
    Sam_fsgetdirsizerecursive   fsgetdirsizerecursive;


    /*The flags are separately deinfined so as to work with different values that they may accept*/
    SAM_FILE_SYSTEM_OPEN_FlAGS fsflags;
    SAM_FILE_SYSTEM_SEEK_MODES fsseekmodes;

    XULONG                      openedFilesCount;
    XLONG                       fsIndex;

}SAM_FILE_SYSTEM_OBJECT;


/*****************************************************************************\
  \C API - Function bodies
\*****************************************************************************/

#ifndef SAM_CUNIT_SUPPORT
PRVFUNC XLONG LoadSAMconfigurationFile(void);
PRVFUNC XLONG SamClientInfoInit(SYSTEMCONFIG_HANDLE config_handle,XCHAR*sectionname,XLONG client);
#endif

PRVFUNC XLONG GetSamPartitionSize(SAM_QUOTA_PARTITION quotatype,XLONG QuotaPercent );


PRVFUNC XLONG CheckClientPath(XLONG client_id, const XCHAR * file_path);
PRVFUNC XLONG WaitOnSem(_in_ XLONG client_id);
PRVFUNC XLONG GetOpenFlag(SAM_FILE_SYSTEM_OBJECT * fileObj,XLONG flags );
/*PRVFUNC XLONG GetSeekFlag( SAM_FILE_SYSTEM_OBJECT * fileObj,XLONG flags );*/
PRVFUNC void CreateXtvfsFileObjects( SAM_FILE_SYSTEM_OBJECT *XtvfsFileObject);

PRVFUNC void  SamAddFileCount( SAM_FILE_SYSTEM_OBJECT *fileObj);
PRVFUNC void SamReduceFileCount( SAM_FILE_SYSTEM_OBJECT *fileObj );
PRVFUNC void NotifyCBfunction(XLONG event,void *payload);
PRVFUNC XLONG GetFSIndexFromPath(XCHAR* path );
XULONG SamGetFileCount( SAM_FILE_SYSTEM_OBJECT *fileObj);
PRVFUNC void SAM_AddAraDevice (void);
PRVFUNC void SAM_AddXtvfsDevice(void);


#ifdef XTVSER_FEATURE_ARA_CLIENT
PRVFUNC void CreateAraFileObjects( SAM_FILE_SYSTEM_OBJECT *AraFileObject);
#endif

PRVFUNC void CreateLnxFileObjects( SAM_FILE_SYSTEM_OBJECT *LnxFileObject);
PRVFUNC XLONG InitializeQuotaInfo(void);
PRVFUNC XLONG CalculateQuotaSize(void);
PRVFUNC XLONG CheckUserClientQuotaSize(void);
PRVFUNC XBOOL CheckQuotaClientSupported(XLONG Partitiontype);

PRVFUNC XLONG CalculateClientQuotaSizeByPercentage( XLONG ClientNo );
PRVFUNC XLONG CalculateClientQuotaSizeByCluster( XLONG ClientNo );

#ifdef ENABLE_MIGRATION_OF_FUSION_TO_IVP
PRVFUNC XLONG HandleFusionFileOpen(_in_ XLONG client_id,
                                   _in_ XCHAR * samname,
                                   _in_  XLONG flags,
                                   _out_ XI64 * pfileSize,
                                   _out_ XLONG * sam_handle);
#endif

#ifdef XTVSER_FEATURE_USE_TMPFS
PRVFUNC void ConvertToTmpfsPath(char* file_path);
PRVFUNC XLONG SamTmpfsDiskFreeSpace(char * pPartPath,XTVFSSpaceInfo * diskInfo);
PRVFUNC void CreateTmpfsFileObjects( SAM_FILE_SYSTEM_OBJECT *LnxFileObject);
#endif

PRVFUNC void stringCopyWithSize(char * destination, const char * source, int size);
PRVFUNC XSTATUS GetRecDir (char *recName, char *fullPath);
PRVFUNC unsigned long XtvCurrentTime();

static SAM_FILE_SYSTEM_OBJECT registeredFileDrivers[MAXIMUM_FILESYSTEM_SAM_OBJECT];

#define clustersize             ( 32*1024 )
#define MAX_SAM_FILEPATH_LENGTH 100

#define SAM_CONFIG_FILE "sam.cfg"

#define INIT_SAM_CLIENT_INFO 1
#define INIT_SAM_QUOATA_INFO 2



/*****************************************************************************\
\Functions bodies
\*****************************************************************************/

PUBFUNC SAM_STATUS SAM_IsInitialised(void)
{
    return IsInitialised_Sam();
}
/*=========================================================================*/
PRVFUNC XLONG WaitOnSem(_in_ XLONG client_id)
{
    XLONG status;
    status = X_NDS_OS_RequestSemaphore(s_ClientSem[client_id]);
    return status;
}
/*=========================================================================*/

PRVFUNC void SAM_AddAraDevice (void)
{

    XLONG i = 0;
XDEBUG_DEFINE_FUNC(SAM_AddAraDevice)
    for(i =0 ; i < MAX_DEVICE_SUPPORTED ;i++)
    {
        if(deviceList[i].IsInitialised != XTRUE)
        {
            deviceList[i].devicehandle = 0;
            strcpy(deviceList[i].mountPath,"ara:");
            deviceList[i].caps = 0;
            deviceList[i].FsType = ARA;
            deviceList[i].fsObject = SAM_ARA_OBJECT;
            deviceList[i].IsInitialised = XTRUE;
            break;
        }
    }
}
/*=========================================================================*/
PRVFUNC void SAM_AddXtvfsDevice(void)
{
    XLONG i = 0;
XDEBUG_DEFINE_FUNC(SAM_AddXtvfsDevice)
/*TODO: Add devman registration and get bind letter from there to add to below structure*/
    for(i =0 ; i < MAX_DEVICE_SUPPORTED ;i++)
    {
        if(deviceList[i].IsInitialised != XTRUE)
        {
            deviceList[i].devicehandle = XTVFS_DEVICE_HANDLE;
            strcpy(deviceList[i].mountPath,"A:");/*TODO: Look at above comment*/
            deviceList[i].caps = 0;
            deviceList[i].FsType = XTVFS;
            deviceList[i].fsObject = SAM_XTVFS_OBJECT;
            deviceList[i].IsInitialised = XTRUE;
            break;
        }
    }
}
/*=========================================================================*/
/*Need two implementations . one for legacy and one for EXTx*/
#ifdef XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT
PRVFUNC XLONG GetFSIndexFromPath(XCHAR* path )
{
    XLONG i = 0;
    XLONG len =0;

    if(NULL == path)
    {
        return SAM_INVALID_OBJECT;
    }

    for(i =0; i< MAX_DEVICE_SUPPORTED; i++)
    {
        if (deviceList[i].IsInitialised == XTRUE)
        {
            len=strlen(deviceList[i].mountPath);
            if(0 == (strncmp(deviceList[i].mountPath,path,len)))
            /*Rohit : check This strlen proper error checking*/
            {
                return deviceList[i].fsObject;
            }
        }
    }
    return SAM_INVALID_OBJECT;
}
#else
PRVFUNC XLONG GetFSIndexFromPath(XCHAR* path )
{
    XLONG fsIndex = -1;

    if( *path == 'a' && *(path+1) == 'r' && *(path+2) == 'a')
    {
        fsIndex= SAM_ARA_OBJECT;
        /* return &registeredFileDrivers[SAM_ARA_OBJECT]*/;
    }
    else
    {
        fsIndex =  SAM_XTVFS_OBJECT;
    }

    return fsIndex;
}

#endif
/*=========================================================================*/

PRVFUNC SAM_FILE_SYSTEM_OBJECT * GetFileObject(XLONG fsIndex )
{
    if (SAM_INVALID_OBJECT == fsIndex )
    {
        return NULL;
    }
    return &registeredFileDrivers[ fsIndex ];

}
/*=========================================================================*/

PUBFUNC XLONG SAM_InternalInit( XLONG InitMode )
{
    XLONG status = SAM_OK;

    XDEBUG_DEFINE_FUNC(SAM_InternalInit)

    XDEBUG_APIENTER_1(0u,"SAM_InternalInit MODE %d",InitMode);

    if( SAM_LIVE_MODE == InitMode )
    {
        status = SamInitSessions();
        status = RegisterSamDevman();

#ifdef XTVSER_FEATURE_ARA_CLIENT
        CreateAraFileObjects( &registeredFileDrivers[ SAM_ARA_OBJECT ]  );
        status = AracInit( );
        XDEBUG_LOW_REPORT_1(0u,"Arac init STATUS:%d",status  );
        if(status != X_ERROR)
        {
            SAM_AddAraDevice();
            XDEBUG_LOW_REPORT_0(0u,"ARA Device added:");
        }

#endif
        CreateXtvfsFileObjects( &registeredFileDrivers[ SAM_XTVFS_OBJECT ]);

#ifdef XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT
        CreateLnxFileObjects( &registeredFileDrivers[ SAM_LINUX_OBJECT ]); // to do move under if def
#endif

#ifdef XTVSER_FEATURE_USE_TMPFS
        CreateTmpfsFileObjects( &registeredFileDrivers[ SAM_TMPFS_OBJECT ]);
#endif

#ifndef SAM_CUNIT_SUPPORT
        status  = LoadSAMconfigurationFile();

        if( 0 != status )
        {
            XDEBUG_LOW_REPORT_1(0u,"LoadSAMconfigurationFile failed Err:%d",status  );
            XDEBUG_ASSERT_ZERO("This should not occur");
        }
#else
        SAM_QuotaInit();
#endif

    }
    else if( SAM_PVR_MODE == InitMode )
    {
/*Commented as because we are not using Add device structure to get file system handle TO DO:check if SAM_AddXtvfsDevice is reuired or not*/
/* #ifndef XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT
        SAM_AddXtvfsDevice();
#endif */
#ifdef XTVSER_FEATURE_ARA_SERVER
        status = ArasInit( );
#endif
        if ( 0 == status )
        {

#ifndef SAM_CUNIT_SUPPORT

        status  = InitializeQuotaInfo();

        if( 0 != status )
        {
            XDEBUG_LOW_REPORT_1(0u,"InitializeQuotaInfo failed Err:%d",status   );
            XDEBUG_ASSERT_ZERO("This should not occur");
        }
#else
        GetMaxQuotaSize();
        SamQuotaConfiguration.quota_type=3; /*Support both quota XTVFS=1, EXT2=2 */
#endif


#if defined (XTVSER_FEATURE_SAM_QUOTA_ONLY) || defined (XTVSER_FEATURE_SAM_TASK)

            status = SamQuotaOnlyInit();
            if( 0 != status )
            {
                XDEBUG_LOW_REPORT_1(0u,"SAM Quota Init failed Err:%d",status  );
            }
#endif

#ifdef XTVSER_FEATURE_SAM_TASK

            status = SamTaskSpecificInit();

            if( 0 == status )
            {
                status = SamTaskInit();

                if( 0 != status )
                {
                    XDEBUG_LOW_REPORT_1(0u,"SAM Task Init failed Err:%d",status  );
                }
            }
            else
            {
                XDEBUG_LOW_REPORT_1(0u,"SAM Task element creation failed Err:%d",status  );
            }
#endif
    }
    else
    {
            XDEBUG_LOW_REPORT_1(0u,"Failed to Init ARA Server Err:%d",status  );
            status = -1;
        }
    }
    /* Newly Added mode for SAM SAFE Termination Support*/
    else if(SAM_LIMITED_INIT_MODE == InitMode)
    {
#ifndef XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT
        SAM_AddXtvfsDevice();
#endif
#if defined (XTVSER_FEATURE_SAM_QUOTA_ONLY) || defined (XTVSER_FEATURE_SAM_TASK)
        status = SamQuotaOnlyInit();
        if( SAM_ERROR == status )
        {
            XDEBUG_LOW_REPORT_1(0u,"SAM Quota Init failed Err:%d",status  );
        }
#endif
#ifdef XTVSER_FEATURE_SAM_TASK
        status = SamTaskLimitedInit();
        if( SAM_ERROR == status )
        {
            XDEBUG_LOW_REPORT_1(0u,"SAM Task element creation failed Err:%d",status  );
        }
#endif
    }
    else
    {
        XDEBUG_LOW_REPORT_1(0u,"Invalid Init Mode:%d", InitMode );
        status = -1;
    }
    return status;
}
/*=========================================================================*/
#ifdef XTVSER_FEATURE_ARA_CLIENT
PRVFUNC void CreateAraFileObjects( SAM_FILE_SYSTEM_OBJECT *AraFileObject)
{
    AraFileObject->fsopen = SamArafsOpen;
    AraFileObject->fsclose = SamArafsClose;
    AraFileObject->fswrite = SamArafsWrite;
    AraFileObject->fsread = SamArafsRead;
    AraFileObject->fsseek = SamArafsSeek;
    AraFileObject->fsrename = SamArafsRename;
    AraFileObject->fsdelete = SamArafsDelete;
    AraFileObject->fsmkdir = SamArafsMkdir;
    AraFileObject->fsrmdir = SamArafsRmdir;
    AraFileObject->fsisdir = SamArafsIsdir;
    AraFileObject->fsgetsize = SamArafsGetSize;
    AraFileObject->fsgetdirsize = SamArafsGetDirSize;
    AraFileObject->fssetoffset = SamArafsSetOffset;
    AraFileObject->fsstat = SamArafsStat;

    AraFileObject->fstruncate=SamArafsNotSupported;
    AraFileObject->fssetsize=SamArafsNotSupported;
    AraFileObject->fsfiledivide=SamArafsNotSupported;
    AraFileObject->fsfileflush=SamArafsNotSupported;
    AraFileObject->fsgfirst = SamArafsNotSupported;
    AraFileObject->fsgnext = SamArafsNotSupported;
    AraFileObject->fsgdone = SamArafsNotSupported;
    AraFileObject->fsenumerate= SamArafsNotSupported;
    AraFileObject->fsenumerateEx= SamArafsNotSupported;
    AraFileObject->fsgetminoffset= SamArafsNotSupported;
    AraFileObject->fsdiskfreespace= SamArafsNotSupported;
    AraFileObject->fsfreecontiguousblocks= SamArafsNotSupported;
    AraFileObject->fsgetdirsizerecursive =SamArafsNotSupported;


    AraFileObject->fsflags.ReadFlag = XFS_MODE_READ ;
    AraFileObject->fsflags.WriteFlag = XFS_MODE_WRITE;
    AraFileObject->fsflags.CreateFlag = XFS_MODE_CREATE;
    AraFileObject->fsflags.AppendFlag = XFS_MODE_APPEND;
    AraFileObject->fsflags.ReadOnlyFlag = XFS_MODE_RD_ONLY;
    AraFileObject->fsflags.WriteOnlyFlag = XFS_MODE_WR_ONLY;
    AraFileObject->fsflags.ReadWrtieFlag = XFS_MODE_RDWR;
    AraFileObject->fsflags.DFSModeFlag = XFS_MODE_DFS;
    AraFileObject->fsflags.VFSModerFlag = XFS_MODE_VFS;
    AraFileObject->fsflags.TruncateFlag = XFS_MODE_TRUNCATE;

    AraFileObject->fsseekmodes.SeekModeSet = XFS_SEEK_MODE_SET;
    AraFileObject->fsseekmodes.SeekModeCur = XFS_SEEK_MODE_CUR;
    AraFileObject->fsseekmodes.SeekModeEnd = XFS_SEEK_MODE_END;

#ifdef XTVSER_FEATURE_HDD_EXTENDER
    AraFileObject->fsseekmodes.SeekModeSetAfterEnd = XFS_SEEK_MODE_SET_AFTER_END_NO_ALLOC;
#endif /*XTVSER_FEATURE_HDD_EXTENDER*/

    AraFileObject-> IsInitialised = XTRUE;
    AraFileObject-> fsIndex = SAM_ARA_OBJECT;
}
#endif

/*=========================================================================*/

PRVFUNC void CreateXtvfsFileObjects( SAM_FILE_SYSTEM_OBJECT *XtvfsFileObject)
{

    XtvfsFileObject->fsopen = SamXtvfsOpen;
    XtvfsFileObject->fsclose = SamXtvfsClose;
    XtvfsFileObject->fswrite = SamXtvfsWrite;
    XtvfsFileObject->fsread = SamXtvfsRead;
    XtvfsFileObject->fsseek = SamXtvfsSeek;
    XtvfsFileObject->fsrename = SamXtvfsRename;
    XtvfsFileObject->fsdelete = SamXtvfsDelete;
    XtvfsFileObject->fsmkdir = SamXtvfsMkdir;
    XtvfsFileObject->fsrmdir = SamXtvfsRmdir;
    XtvfsFileObject->fsisdir = SamXtvfsIsdir;
    XtvfsFileObject->fsgetsize = SamXtvfsGetSize;
    XtvfsFileObject->fsgetdirsize = SamXtvfsGetDirSize;
    XtvfsFileObject->fssetoffset = SamXtvfsNotSupported;
    XtvfsFileObject->fsstat     = SamXtvfsStat;
    XtvfsFileObject->fstruncate = SamXtvfsTruncate;
    XtvfsFileObject->fssetsize=SamXtvfsSetsize;
    XtvfsFileObject->fsfiledivide=SamXtvfsFileDivide;
    XtvfsFileObject->fsfileflush=SamXtvfsFileFlush;
    XtvfsFileObject->fsgfirst =SamXtvfsGfirst;
    XtvfsFileObject->fsgnext = SamXtvfsGnext;
    XtvfsFileObject->fsgdone = SamXtvfsGdone;
    XtvfsFileObject->fsenumerate= SamXtvfsEnumerate;
    XtvfsFileObject->fsenumerateEx= SamXtvfsNotSupported;
    XtvfsFileObject->fsgetminoffset= SamXtvfsGetMinOffset;
    XtvfsFileObject->fsdiskfreespace= SamXtvfsDiskFreeSpace;
    XtvfsFileObject->fsfreecontiguousblocks= SamXtvfsFreeContiguousBlocks;
    XtvfsFileObject->fsgetdirsizerecursive=SamXtvfsGetDirSizeRecursive;

    XtvfsFileObject->fsflags.ReadFlag = XFS_MODE_READ ;
    XtvfsFileObject->fsflags.WriteFlag = XFS_MODE_WRITE;
    XtvfsFileObject->fsflags.CreateFlag = XFS_MODE_CREATE;
    XtvfsFileObject->fsflags.AppendFlag = XFS_MODE_APPEND;
    XtvfsFileObject->fsflags.ReadOnlyFlag = XFS_MODE_RD_ONLY;
    XtvfsFileObject->fsflags.WriteOnlyFlag = XFS_MODE_WR_ONLY;
    XtvfsFileObject->fsflags.ReadWrtieFlag = XFS_MODE_RDWR;
    XtvfsFileObject->fsflags.DFSModeFlag = XFS_MODE_DFS;
    XtvfsFileObject->fsflags.VFSModerFlag = XFS_MODE_VFS;
    XtvfsFileObject->fsflags.TruncateFlag = XFS_MODE_TRUNCATE;

    XtvfsFileObject->fsseekmodes.SeekModeSet = XFS_SEEK_MODE_SET;
    XtvfsFileObject->fsseekmodes.SeekModeCur = XFS_SEEK_MODE_CUR;
    XtvfsFileObject->fsseekmodes.SeekModeEnd = XFS_SEEK_MODE_END;

#ifdef XTVSER_FEATURE_HDD_EXTENDER
    XtvfsFileObject->fsseekmodes.SeekModeSetAfterEnd = XFS_SEEK_MODE_SET_AFTER_END_NO_ALLOC;
#endif /* XTVSER_FEATURE_HDD_EXTENDER */



    XtvfsFileObject-> IsInitialised = XTRUE;
    XtvfsFileObject-> fsIndex = SAM_XTVFS_OBJECT;
}

/*=========================================================================*/

PRVFUNC void CreateLnxFileObjects( SAM_FILE_SYSTEM_OBJECT *LnxFileObject)
{

    LnxFileObject->fsopen = SamLnxfsOpen;
    LnxFileObject->fsclose = SamLnxfsClose;
    LnxFileObject->fswrite = SamLnxfsWrite;
    LnxFileObject->fsread = SamLnxfsRead;
    LnxFileObject->fsseek = SamLnxfsSeek;
    LnxFileObject->fsrename = SamLnxfsRename;
    LnxFileObject->fsdelete = SamLnxfsDelete;
    LnxFileObject->fsmkdir = SamLnxfsMkdir;
    LnxFileObject->fsrmdir = SamLnxfsDelete; /* In linux it is same API to delete file and Directory*/
    LnxFileObject->fsisdir = SamLnxfsIsdir;
    LnxFileObject->fsgetsize = SamLnxfsGetSize;
    LnxFileObject->fsgetdirsize = SamLnxfsGetDirSize;
    LnxFileObject->fssetoffset = SamLnxfsNotSupported;
    LnxFileObject->fsstat   = SamLnxfsStat;
    LnxFileObject->fstruncate = SamLnxfsNotSupported;
    LnxFileObject->fssetsize=SamLnxfsNotSupported;
    LnxFileObject->fsfiledivide=SamLnxfsNotSupported;
    LnxFileObject->fsfileflush=SamLnxfsFileFlush;
    LnxFileObject->fsgfirst =SamLnxfsNotSupported;
    LnxFileObject->fsgnext = SamLnxfsNotSupported;
    LnxFileObject->fsgdone = SamLnxfsNotSupported;
    LnxFileObject->fsenumerate= SamLnxfsNotSupported;
    LnxFileObject->fsenumerateEx= SamLnxfsEnumerateEx;
    LnxFileObject->fsgetminoffset= SamLnxfsNotSupported;
    LnxFileObject->fsdiskfreespace= SamLnxfsNotSupported;
    LnxFileObject->fsfreecontiguousblocks= SamLnxfsNotSupported;
    LnxFileObject->fsgetdirsizerecursive=SamLnxfsNotSupported;


    LnxFileObject->fsflags.ReadFlag = INVALID_FLAG ;
    LnxFileObject->fsflags.WriteFlag = INVALID_FLAG;
    LnxFileObject->fsflags.CreateFlag = O_CREAT;
    LnxFileObject->fsflags.AppendFlag = O_APPEND;
    LnxFileObject->fsflags.ReadOnlyFlag = O_RDONLY;
    LnxFileObject->fsflags.WriteOnlyFlag = O_WRONLY;
    LnxFileObject->fsflags.ReadWrtieFlag = O_RDWR;
    LnxFileObject->fsflags.DFSModeFlag = INVALID_FLAG;
    LnxFileObject->fsflags.VFSModerFlag = INVALID_FLAG;
    LnxFileObject->fsflags.TruncateFlag = O_TRUNC;

    LnxFileObject->fsseekmodes.SeekModeSet = SEEK_SET;
    LnxFileObject->fsseekmodes.SeekModeCur = SEEK_CUR;
    LnxFileObject->fsseekmodes.SeekModeEnd = SEEK_END;

#ifdef XTVSER_FEATURE_HDD_EXTENDER
    LnxFileObject->fsseekmodes.SeekModeSetAfterEnd = INVALID_FLAG;
#endif /* XTVSER_FEATURE_HDD_EXTENDER */



    LnxFileObject-> IsInitialised = XTRUE;
    LnxFileObject-> fsIndex = SAM_LINUX_OBJECT;
}

#ifdef XTVSER_FEATURE_USE_TMPFS
PRVFUNC void CreateTmpfsFileObjects( SAM_FILE_SYSTEM_OBJECT *LnxFileObject)
{

    LnxFileObject->fsopen = SamLnxfsOpen;
    LnxFileObject->fsclose = SamLnxfsClose;
    LnxFileObject->fswrite = SamLnxfsWrite;
    LnxFileObject->fsread = SamLnxfsRead;
    LnxFileObject->fsseek = SamLnxfsSeek;
    LnxFileObject->fsrename = SamLnxfsRename;
    LnxFileObject->fsdelete = SamLnxfsDelete;
    LnxFileObject->fsmkdir = SamLnxfsMkdir;
    LnxFileObject->fsrmdir = SamLnxfsDelete; /* In linux it is same API to delete file and Directory*/
    LnxFileObject->fsisdir = SamLnxfsIsdir;
    LnxFileObject->fsgetsize = SamLnxfsGetSize;
    LnxFileObject->fsgetdirsize = SamLnxfsGetDirSize;
    LnxFileObject->fssetoffset = SamLnxfsNotSupported;
    LnxFileObject->fsstat   = SamLnxfsStat;
    LnxFileObject->fstruncate = SamLnxfsNotSupported;
    LnxFileObject->fssetsize=SamLnxfsNotSupported;
    LnxFileObject->fsfiledivide=SamLnxfsNotSupported;
    LnxFileObject->fsfileflush=SamLnxfsFileFlush;
    LnxFileObject->fsgfirst =SamLnxfsNotSupported;
    LnxFileObject->fsgnext = SamLnxfsNotSupported;
    LnxFileObject->fsgdone = SamLnxfsNotSupported;
    LnxFileObject->fsenumerate= SamLnxfsNotSupported;
    LnxFileObject->fsenumerateEx= SamLnxfsEnumerateEx;
    LnxFileObject->fsgetminoffset= SamLnxfsNotSupported;
    LnxFileObject->fsdiskfreespace= SamTmpfsDiskFreeSpace;
    LnxFileObject->fsfreecontiguousblocks= SamLnxfsNotSupported;
    LnxFileObject->fsgetdirsizerecursive=SamLnxfsNotSupported;


    LnxFileObject->fsflags.ReadFlag = 0 ;
    LnxFileObject->fsflags.WriteFlag = 0;
    LnxFileObject->fsflags.CreateFlag = O_CREAT;
    LnxFileObject->fsflags.AppendFlag = O_APPEND;
    LnxFileObject->fsflags.ReadOnlyFlag = O_RDONLY;
    LnxFileObject->fsflags.WriteOnlyFlag = O_WRONLY;
    LnxFileObject->fsflags.ReadWrtieFlag = O_RDWR;
    LnxFileObject->fsflags.DFSModeFlag = 0;
    LnxFileObject->fsflags.VFSModerFlag = 0;
    LnxFileObject->fsflags.TruncateFlag = O_TRUNC;

    LnxFileObject->fsseekmodes.SeekModeSet = SEEK_SET;
    LnxFileObject->fsseekmodes.SeekModeCur = SEEK_CUR;
    LnxFileObject->fsseekmodes.SeekModeEnd = SEEK_END;

#ifdef XTVSER_FEATURE_HDD_EXTENDER
    LnxFileObject->fsseekmodes.SeekModeSetAfterEnd = INVALID_FLAG;
#endif /* XTVSER_FEATURE_HDD_EXTENDER */



    LnxFileObject-> IsInitialised = XTRUE;
    LnxFileObject-> fsIndex = SAM_TMPFS_OBJECT;
}

/*=========================================================================*/

/*******************************************************************************
 *
 *  Function Name     : ConvertToTmpfsPath
 *  Description          : Converting back slash to forward slash in given filepath
 *  Parameters          : file_path
 *  Returns               : void
 ******************************************************************************/

PRVFUNC void ConvertToTmpfsPath(char* file_path)
{
    int loop_count = 0;

    if(file_path != NULL)
    {
        while(file_path[loop_count]!='\0')
        {
            if( file_path[loop_count] == '\\')
            {
                file_path[loop_count] = '/';
            }
            ++loop_count;
        }
   }
}

PRVFUNC XLONG SamTmpfsDiskFreeSpace(char * pPartPath,XTVFSSpaceInfo * diskInfo)
{
    SAM_STATUS return_status = SAM_OK;
    int ret;
    struct statvfs buf;

    ret = statvfs(SamqQuotaList[TMPFS_PARTITION].mountPath,&buf);

    if (ret != -1)
    {
        XI64SetLong(&(diskInfo->diskfreespace), 0, buf.f_bsize*buf.f_bavail);
        XI64SetLong(&(diskInfo->disktotalspace), 0, (buf.f_blocks*buf.f_frsize));
    }
    else
    {
        return_status = SAM_ERROR;
    }

    return return_status;
}

#endif

PRVFUNC XLONG GetOpenFlag(SAM_FILE_SYSTEM_OBJECT * fileObj,XLONG flags )
{
    XLONG OpenMode = 0;

    if(SAM_MODE_FIRST >= flags || SAM_MODE_LAST <= flags)
    {
        return INVALID_FLAG;
    }


    if( flags& SAM_MODE_READ )
    {
        OpenMode |= fileObj->fsflags.ReadFlag;
    }
    if( flags& SAM_MODE_WRITE )
    {
        OpenMode |= fileObj->fsflags.WriteFlag;
    }
    if( flags& SAM_MODE_CREATE )
    {
        OpenMode |= fileObj->fsflags.CreateFlag;
    }

    if( flags& SAM_MODE_APPEND )
    {
        OpenMode |= fileObj->fsflags.AppendFlag;
    }

    if( flags& SAM_MODE_WR_ONLY )
    {
        OpenMode |= fileObj->fsflags.WriteOnlyFlag;
    }
    if( flags& SAM_MODE_RD_ONLY )
    {
        OpenMode |= fileObj->fsflags.ReadOnlyFlag;
    }
    if( flags& SAM_MODE_RDWR )
    {
        OpenMode |= fileObj->fsflags.ReadWrtieFlag;
    }
    if( flags& SAM_MODE_VFS )
    {
        OpenMode |= fileObj->fsflags.VFSModerFlag;
    }
    if( flags& SAM_MODE_DFS )
    {
        OpenMode |= fileObj->fsflags.DFSModeFlag;
    }if( flags& SAM_MODE_TRUNCATE )
    {
        OpenMode |= fileObj->fsflags.TruncateFlag;
    }

    /*TODO:Need to check and add the remaining flags to support*/

    return  OpenMode;
}

/*=========================================================================*/

PRVFUNC XLONG GetSeekMode( SAM_FILE_SYSTEM_OBJECT * fileObj,XLONG flags )
{
    XLONG SeekMode;

    switch( flags )
    {
        case SAM_SEEK_MODE_SET:
        {
            SeekMode = fileObj->fsseekmodes.SeekModeSet;
        }
            break;
        case SAM_SEEK_MODE_CUR:
        {
            SeekMode = fileObj->fsseekmodes.SeekModeCur;
        }
            break;

        case SAM_SEEK_MODE_END:
        {
            SeekMode = fileObj->fsseekmodes.SeekModeEnd;
        }
            break;

        case SAM_SEEK_MODE_SET_AFTER_END_NO_ALLOC:
        {
            SeekMode = fileObj->fsseekmodes.SeekModeSetAfterEnd;
        }
            break;

        default:
        {
            SeekMode = -1;
        }
    }

    return SeekMode;
}

/*=========================================================================*/
PRVFUNC void  SamAddFileCount( SAM_FILE_SYSTEM_OBJECT *fileObj)
{
    XDEBUG_DEFINE_FUNC(SamAddFileCount)
        ++fileObj->openedFilesCount;
}

PRVFUNC void SamReduceFileCount( SAM_FILE_SYSTEM_OBJECT *fileObj )
{
    XDEBUG_DEFINE_FUNC(SamReduceFileCount)

    if (  0 != fileObj->openedFilesCount  )
    {
        --fileObj->openedFilesCount;
    }
    else
    {
        /*This should not happen*/
        XDEBUG_LOW_REPORT_1(0u,"Invalid Input Object:%d Count:%d",fileObj );
    }
}

/*=========================================================================*/

XULONG SamGetFileCount( SAM_FILE_SYSTEM_OBJECT *fileObj)
{
    XDEBUG_DEFINE_FUNC(SamGetFileCount)
        return fileObj->openedFilesCount;

}

/*=========================================================================*/

PRVFUNC void samGetFolderName(_in_ XCHAR * samname,_out_  XCHAR * folderName)
{
    XDEBUG_DEFINE_FUNC(samGetFolderName)

   char *dirPtr = NULL,
        *charPtr,
        *tempPtr;

    if ( ( NULL != samname )
            &&(NULL != folderName ) )
    {
        tempPtr = (char*)samname;

        while( 1 )
        {
            charPtr = strchr((char*)tempPtr,'\\');

            if( NULL == charPtr )
            {
                break;
            }
            else
            {
                dirPtr = tempPtr;
                tempPtr = ( charPtr + 1);
            }
        }

        if( NULL !=dirPtr )
        {
            strncpy( (char*)folderName,dirPtr,( tempPtr-dirPtr-1 ) );
        }
    }
    else
    {
        XDEBUG_LOW_REPORT_2(0u,"samName:%d folder:%d",samname,folderName );
    }
}

/*=========================================================================*/

PUBFUNC SAM_STATUS SAM_Open(_in_ XLONG client_id,_in_   XCHAR * samname,_in_  XLONG flags,_out_ XI64 * pfileSize, _out_ XLONG * sam_handle)
{
    XDEBUG_DEFINE_FUNC(SAM_Open)

    SAM_TASK_MESSAGE    message;
    XLONG               status = 0;
    XLONG               session_handle;
    XLONG               file_handle;
    XLONG               OpenFlag;
    XLONG               fsIndex;
    SAM_OPEN_SESSION    *session;
    SAM_STATUS          return_status;
    SAM_FILE_SYSTEM_OBJECT * fileObj;
    int str_operation_ret_status = SAM_OK;
    XCHAR   path[MAX_SAM_FILEPATH_LENGTH] = "\0";

    XDEBUG_APIENTER_1(0u, "client_id =%d ",client_id);

    status = SAM_ERROR;
    return_status = SAM_ERROR;

    CHECK_SAM_INIT("SAM_Open")

    if(client_id <= 0 || client_id > MAX_CLIENTS)
    {
        XDEBUG_LOW_REPORT_1(0u,"Invalid client_id = %d ",client_id);
        *sam_handle = SAM_INVALID_FILE_HANDLE;
        return SAM_INVALID_CLIENT;
    }

    /* NULL samname is an indication to create a temporary file
     * when 'SAM_MODE_TEMPORARY' flag is supplied.
     * The current implementation is only done for 'EXT2_PARTITION'
     * filesystem and verified for 'SAM_QUOTA_CLIENT'*/
    if(!samname
        && (!(flags & SAM_MODE_TEMPORARY)
        || EXT2_PARTITION != client_master[client_id-1].client_filesystem
        || client_master[client_id-1].clientClass != SAM_QUOTA_CLIENT))
    {
        XDEBUG_LOW_REPORT_0(0u,"NULL samname is invalid.");
        *sam_handle = SAM_INVALID_FILE_HANDLE;
        return SAM_INVALID_PATH;
    }
    if(client_master[client_id-1].clientClass == SAM_PVR_CLIENT)
    {
        fsIndex     = GetFSIndexFromPath( samname );/*TODO:Need to add a error handling*/
        fileObj     = GetFileObject ( fsIndex);
                strcpy(path,samname);

#ifdef XTVSER_FEATURE_USE_TMPFS
                if(TMPFS_PARTITION == client_master[client_id-1].client_filesystem)
            {
                ConvertToTmpfsPath(samname);
                    getxtvfsfilename(path,client_id,samname,0);
                    fileObj     = GetFileObject ( SAM_TMPFS_OBJECT);
            }
#endif
        if (  ( NULL != fileObj  )&&(  XTRUE == fileObj -> IsInitialised ) )
        {

            status = SamGetSession( &session,&session_handle,client_id );
            if(  0 == status )
            {
                OpenFlag    = GetOpenFlag( fileObj, flags);

                if(INVALID_FLAG == OpenFlag)
                {
                    return SAM_INVALID_FLAGS;
                }

                /*TODO:Need to check the error handling*/
                if ( fileObj -> fsIndex == SAM_XTVFS_OBJECT )
                {
                    XULONG fileCount;

                    fileCount = SamGetFileCount( fileObj );

                    if ( 0 == fileCount )
                    {
                        XULONG samDevHandle;

                        /*TODO:Need to check the invalid devman handle*/

                        samDevHandle =  GetSamDevmanHandle();

                        if( XDEVMAN_ILLEGAL_HANDLE != samDevHandle  )
                        {
                            status = SetDevPowerState(samDevHandle,XTRUE);
                            if ( 0 !=  status )
                            {
                                XDEBUG_LOW_REPORT_1(0u,"SetDevPowerState failed:%d",status );
                            }
                        }
                        else
                        {
                            XDEBUG_LOW_REPORT_1(0u,"Invalid Deviceman handle:%d",samDevHandle);
                        }
                    }
                }

                if ( 0 == status )
                {
                    status = fileObj->fsopen(path, OpenFlag,pfileSize, &file_handle );

                    if ( SAM_OK == status  )
                    {
                        SamSetSessionFileHandle( session_handle, file_handle,0);
                        SamSetSessionFileObject( session_handle, (XLONG*)fileObj);

                        *sam_handle = session_handle;

                        SamAddFileCount( fileObj );
                    }
                    else
                {
                        SamReleaseSession( session_handle );
                }
            }
            }
            else
            {
                XDEBUG_LOW_REPORT_1(0u,"GetSession failed[%d]",client_id);

                *sam_handle = SAM_INVALID_FILE_HANDLE;
                status = SAM_NO_FREE_SESSIONS;
            }

        }
        else
        {
            XDEBUG_LOW_REPORT_0(0u,"Object is not initialized or path is invalid");

            *sam_handle = SAM_INVALID_FILE_HANDLE;
            status = SAM_NOT_INITIALISED;
        }
        return status;
    }
    if(client_master[client_id-1].clientClass != SAM_PRIVLIDGED_CLIENT )
    {
        if ( CheckClientPath(client_id, samname) )
        {
            XDEBUG_LOW_REPORT_2(0u,"Invalid Path client_id = %d samname = %s ",client_id,samname);
            *sam_handle = SAM_INVALID_FILE_HANDLE;
            return SAM_INVALID_PATH;
        }
    }
#ifdef ENABLE_MIGRATION_OF_FUSION_TO_IVP
    if(
        (SAM_OK == strcmp_s((const char*)samname, SAM_TEMP_STRING_LENGTH_16B, (const char*)PCAT_DB_NAME, &str_operation_ret_status)
            && (!str_operation_ret_status))
        || (SAM_OK == strcmp_s((const char*)samname, SAM_TEMP_STRING_LENGTH_16B, (const char*)MFS_DB_NAME, &str_operation_ret_status)
            && (!str_operation_ret_status))
        || (SAM_OK == strcmp_s((const char*)samname, SAM_TEMP_STRING_LENGTH_16B, (const char*)BACKUP_PCAT_DB_NAME, &str_operation_ret_status)
            && (!str_operation_ret_status))
        || (SAM_OK == strcmp_s((const char*)samname, SAM_TEMP_STRING_LENGTH_16B, (const char*)BACKUP_MFS_DB_NAME, &str_operation_ret_status)
            && (!str_operation_ret_status))
      )
    {
        status = HandleFusionFileOpen(client_id,samname,flags,pfileSize,sam_handle);
        return status;
    }
#endif
    if((flags & XFS_MODE_VFS))
    {
        XDEBUG_LOW_REPORT_1(0u,"Invalid flags %d", flags);
        return SAM_INVALID_FLAGS;
    }
    message.client_id = client_id;
    message.opendata.samname = samname;
    message.opendata.flags = flags;
    message.opendata.sam_handle = sam_handle;
    message.opendata.status = &return_status;
    message.type = SAM_TASK_REQUEST_OPEN;


    if(client_master[client_id-1].clientClass == SAM_QUOTA_CLIENT )
    {
        if(!sam_quota_initialised)
        {
            XDEBUG_LOW_REPORT_0(0u, "Sam quota not initialized" );
            return SAM_ERROR;
        }
        status = SamHandleReq(&message);
        return status;
    }

    if(!sam_task_initialised)
    {
        XDEBUG_LOW_REPORT_0(0u, "Sam task not initialized" );
        return SAM_ERROR;
    }

    status = SamInternalCallTask(message);/*handle message posting error*/
    if(status)
    {
        XDEBUG_LOW_REPORT_1(0u, "Mesasge posting failure. status = %d",status);
        return SAM_ERROR;
    }
    status = WaitOnSem(client_id);

    XDEBUG_APIEXIT_1(0u,"status = %d", status);

    return return_status;
}

/*=========================================================================*/

PUBFUNC SAM_STATUS SAM_Close(_in_ XLONG client_id,_in_  XLONG  sam_handle)

{
    XDEBUG_DEFINE_FUNC(SAM_Close)
    XLONG                   status=0;
    SAM_TASK_MESSAGE        message;
    SAM_STATUS              return_status= SAM_OK;
    SAM_FILE_SYSTEM_OBJECT * fileObj;
    XLONG  file_handle;
    XSHORT filetype;


    CHECK_SAM_INIT("SAM_Close")

    CHECK_SAM_VALID_CLIENT(client_id)

    CHECK_SAM_VALID_HANDLE(sam_handle)


    if(client_master[client_id-1].clientClass == SAM_PVR_CLIENT)
    {


        status = SamGetSessionFileHandle( sam_handle,client_id,&file_handle,&filetype );

        if ( 0 == status )
        {
            fileObj = (SAM_FILE_SYSTEM_OBJECT*)SamGetSessionFileObject( sam_handle );
                /*TODO:Need to check the return type*/
                status = fileObj->fsclose( file_handle );


                if ( -1 == status  )
                {
                    return_status  = SAM_ERROR;
                }
                else
                {

                    SamReduceFileCount( fileObj );
                    SamReleaseSession( sam_handle );


                    if ( fileObj -> fsIndex == SAM_XTVFS_OBJECT )
                    {
                        XULONG fileCount;

                        fileCount = SamGetFileCount( fileObj );

                        if ( 0 == fileCount )
                        {
                            XULONG samDevHandle;

                            /*TODO:Need to check the invalid devman handle*/

                            samDevHandle =  GetSamDevmanHandle();

                            if( XDEVMAN_ILLEGAL_HANDLE != samDevHandle  )
                            {
                                status = SetDevPowerState(samDevHandle,XFALSE );

                                if ( 0 !=  status )
                                {
                                    XDEBUG_LOW_REPORT_1(0u,"SetDevPowerState failed:%d",status );
                                }
                            }
                            else
                            {
                                XDEBUG_LOW_REPORT_1(0u,"Invalid Deviceman handle:%d",samDevHandle);
                            }
                        }
                    }



                }
        }
        else
        {
            return_status = SAM_ERROR;
        }
        return return_status;
    }

    XDEBUG_APIENTER_2(0u,"client_id = %d sam_handle = %d",client_id,sam_handle);
    message.client_id= client_id;
    message.closedata.sam_handle = sam_handle;
    message.closedata.status = &return_status;
    message.type = SAM_TASK_REQUEST_CLOSE;


    if(client_master[client_id-1].clientClass == SAM_QUOTA_CLIENT )
    {
        if(!sam_quota_initialised)
        {
            XDEBUG_LOW_REPORT_0(0u, "Sam quota not initialized" );
            return SAM_ERROR;
        }
        status = SamHandleReq(&message);
        return status;
    }

    if(!sam_task_initialised)
    {
        XDEBUG_LOW_REPORT_0(0u, "Sam task not initialized" );
        return SAM_ERROR;
    }

    status = SamInternalCallTask(message);/*handle message posting error*/
    if(status)
    {
        XDEBUG_LOW_REPORT_1(0u, "Mesasge posting failure. status = %d",status);
        return SAM_ERROR;
    }
    status = WaitOnSem(client_id);


    XDEBUG_APIEXIT_1(0u,"status = %d", return_status);

    return return_status;
}

/*=========================================================================*/

PUBFUNC SAM_STATUS SAM_Read(_in_ XLONG client_id,_in_ XLONG sam_handle,_in_   XCHAR * readbuffer, _in_ XLONG length_bytes,_out_ XLONG * bytes_read)

{
    XDEBUG_DEFINE_FUNC(SAM_Read)
    SAM_TASK_MESSAGE        message;
    XLONG                   status;
    SAM_STATUS              return_status;
    SAM_FILE_SYSTEM_OBJECT  *fileObj;
    XLONG                   file_handle;

    return_status = SAM_ERROR;

    CHECK_SAM_INIT("SAM_Read")

    CHECK_SAM_VALID_CLIENT(client_id)

    CHECK_SAM_VALID_HANDLE(sam_handle)


    if(client_master[client_id-1].clientClass == SAM_PVR_CLIENT)
    {


        return_status = SamGetSessionFileHandle( sam_handle,client_id,&file_handle,NULL );

        if (  0 == return_status )
        {
            fileObj = (SAM_FILE_SYSTEM_OBJECT*)SamGetSessionFileObject( sam_handle );
                /*TODO:Need to add the corresponding api */
                return_status = fileObj->fsread( file_handle,readbuffer,length_bytes,bytes_read );
                if ( -1 == return_status  )
                {
                    return_status  = SAM_ERROR;
                }
        }
        else
        {
            return_status = SAM_ERROR;
        }
        return return_status;
    }


    message.client_id = client_id;
    message.readdata.sam_handle = sam_handle;
    message.readdata.readbuffer = readbuffer;
    message.readdata.bytes_read = bytes_read;
    message.readdata.status = &return_status;
    message.readdata.length_bytes = length_bytes;
    message.type = SAM_TASK_REQUEST_READ;

    if(client_master[client_id-1].clientClass == SAM_QUOTA_CLIENT )
    {
        if(!sam_quota_initialised)
        {
            XDEBUG_LOW_REPORT_0(0u, "Sam quota not initialized" );
            return SAM_ERROR;
        }
        status = SamHandleReq(&message);
        return status;
    }

    if(!sam_task_initialised)
    {
        XDEBUG_LOW_REPORT_0(0u, "Sam task not initialized" );
        return SAM_ERROR;
    }

    status = SamInternalCallTask(message);/*handle message posting error*/
    if(status)
    {
        XDEBUG_LOW_REPORT_1(0u, "Mesasge posting failure. status = %d",status);
        return SAM_ERROR;
    }
    status = WaitOnSem(client_id);
    XDEBUG_LOW_REPORT_2(0u,"X_NDS_OS_RequestSemaphore returned return_status = %d ",status,return_status);

    return return_status;
}
/*=========================================================================*/

PUBFUNC SAM_STATUS SAM_Write(_in_ XLONG client_id,_in_ XLONG sam_handle,_in_   XCHAR * writebuffer,_in_  XLONG length_bytes,_out_ XLONG * bytes_written)

{
    XDEBUG_DEFINE_FUNC(SAM_Write)
    SAM_TASK_MESSAGE        message;
    XLONG                   status;
    SAM_STATUS           return_status;
    SAM_FILE_SYSTEM_OBJECT  *fileObj;
    XLONG                   file_handle;

    return_status = SAM_ERROR;

    CHECK_SAM_INIT("SAM_Write")

    CHECK_SAM_VALID_CLIENT(client_id)

    CHECK_SAM_VALID_HANDLE(sam_handle)

    if(client_master[client_id-1].clientClass == SAM_PVR_CLIENT)
    {

        XDEBUG_LOW_REPORT_0(0u,"SAM_Write");
        XDEBUG_LOW_REPORT_1(0u,"session handle = %d ",sam_handle);

        return_status = SamGetSessionFileHandle( sam_handle,client_id,&file_handle,NULL );

        if (  0 == return_status )
        {
            fileObj = (SAM_FILE_SYSTEM_OBJECT*)SamGetSessionFileObject( sam_handle );


                /*TODO:Need to add the corresponding api */
                XDEBUG_LOW_REPORT_2(0u,"handle = %d %d",file_handle,length_bytes);
                return_status  = fileObj->fswrite( file_handle,writebuffer,length_bytes,bytes_written );
                XDEBUG_LOW_REPORT_1(0u,"SAM Write Returned status= %d ",return_status);
                if ( -1 == return_status  )
                {
                    return_status  = SAM_ERROR;
                }


        }
        else
        {
        XDEBUG_LOW_REPORT_0(0u,"SAM_Write returned error");
            return_status = SAM_ERROR;
        }

        return return_status;
    }

    message.client_id = client_id;
    message.writedata.sam_handle = sam_handle;
    message.writedata.writebuffer = writebuffer;
    message.writedata.bytes_written = bytes_written;
    message.writedata.status = &return_status;
    message.writedata.length_bytes = length_bytes;
    message.type = SAM_TASK_REQUEST_WRITE;

    if(client_master[client_id-1].clientClass == SAM_QUOTA_CLIENT )
    {
        if(!sam_quota_initialised)
        {
            XDEBUG_LOW_REPORT_0(0u, "Sam quota not initialized" );
            return SAM_ERROR;
        }
        status = SamHandleReq(&message);
        return status;
    }

    if(!sam_task_initialised)
    {
        XDEBUG_LOW_REPORT_0(0u, "Sam task not initialized" );
        return SAM_ERROR;
    }


    status = SamInternalCallTask(message);/*handle message posting error*/

    if( status )
    {
        XDEBUG_LOW_REPORT_1(0u, "Mesasge posting failure. status = %d",status);
        return SAM_ERROR;
    }

    status = WaitOnSem(client_id);
        XDEBUG_LOW_REPORT_2(0u,"X_NDS_OS_RequestSemaphore returned return_status = %d ",status,return_status);


    return return_status;

}

/*=========================================================================*/

PUBFUNC SAM_STATUS SAM_Rename(_in_ XLONG client_id, _in_  XCHAR * old_samname, _in_  XCHAR * new_samname)

{
/*check client_path for both old and new name*/
    XDEBUG_DEFINE_FUNC(SAM_Rename)
    SAM_TASK_MESSAGE    message;
    SAM_STATUS      return_status;
    XLONG               status = 1;
            SAM_FILE_SYSTEM_OBJECT  *fileObj;
        XLONG                   old_fsindex,
                                new_fsindex;
        XCHAR new_sam_path[MAX_SAM_FILEPATH_LENGTH] = "\0";
        XCHAR old_sam_path[MAX_SAM_FILEPATH_LENGTH] = "\0";

    return_status = SAM_ERROR;

    CHECK_SAM_INIT("SAM_Rename")

    CHECK_SAM_VALID_CLIENT(client_id)

#ifdef XTVSER_FEATURE_USE_TMPFS
       if(TMPFS_PARTITION == client_master[client_id-1].client_filesystem)
        {
            if(client_master[client_id-1].clientClass == SAM_PVR_CLIENT)
            {
                ConvertToTmpfsPath(old_samname);
                getxtvfsfilename(old_sam_path,client_id,old_samname,0);
                ConvertToTmpfsPath(new_samname);
                getxtvfsfilename(new_sam_path,client_id,new_samname,0);
                fileObj = GetFileObject ( SAM_TMPFS_OBJECT);
                if (  ( NULL != fileObj  )&&(  XTRUE == fileObj -> IsInitialised ) )
                {
                    return_status = fileObj->fsrename(old_sam_path,new_sam_path);
                }
                return return_status;
            }
        }
#endif

    if(client_master[client_id-1].clientClass == SAM_PVR_CLIENT)
    {


        old_fsindex = GetFSIndexFromPath( old_samname );
        new_fsindex = GetFSIndexFromPath( new_samname );

        if ( old_fsindex == new_fsindex )
        {
            fileObj     = GetFileObject ( new_fsindex );

            if (  ( NULL != fileObj  )
                    &&( XTRUE == fileObj -> IsInitialised ) )
            {
            /*TODO:Need check the return type */
            return_status  = fileObj->fsrename( old_samname,new_samname );

            if ( -1 == return_status  )
            {
                return_status  = SAM_ERROR;
            }
        }
        else
        {
                XDEBUG_LOW_REPORT_1(0u, "Invalid Input fileObj:%d",fileObj );
                return_status  = SAM_ERROR;
            }

        }
        else
        {
            return_status = SAM_INVALID_PATH;
        }
        return return_status;
    }

    message.client_id = client_id;
    message.renamedata.old_samname = old_samname;
    message.renamedata.new_samname = new_samname;
    message.renamedata.status = &return_status;
    message.type = SAM_TASK_REQUEST_RENAME;
    XDEBUG_LOW_REPORT_3(0u,"Rename clientid = %d, OLD_NAME = %s NEW_NAME = %s",client_id, old_samname, new_samname);


    if(client_master[client_id-1].clientClass == SAM_QUOTA_CLIENT )
    {
        if(!sam_quota_initialised)
        {
            XDEBUG_LOW_REPORT_0(0u, "Sam quota not initialized" );
            return SAM_ERROR;
        }
        status = SamHandleReq(&message);
        return status;
    }

    if(!sam_task_initialised)
    {
        XDEBUG_LOW_REPORT_0(0u, "Sam task not initialized" );
        return SAM_ERROR;
    }
    status = SamInternalCallTask(message);/*handle message posting error*/
        if(status)
        {
            XDEBUG_LOW_REPORT_1(0u, "Mesasge posting failure. status = %d",status);
        }
        status = WaitOnSem(client_id);
    if(status)
        {
            XDEBUG_LOW_REPORT_1(0u,"Waiton semaphore returned error. stat = %d",status);
        }
    XDEBUG_LOW_REPORT_1(0u,"Returned status = %d",return_status);
    return return_status;
}

/*=========================================================================*/

PUBFUNC SAM_STATUS SAM_MkDir(_in_ XLONG client_id,_in_  XCHAR * directory_name)

{

    XDEBUG_DEFINE_FUNC(SAM_MkDir)

    SAM_TASK_MESSAGE    message;
    SAM_STATUS      return_status;
    XLONG               status = 1;
            SAM_FILE_SYSTEM_OBJECT  *fileObj;
        XLONG                   fs_index;
        XCHAR path[MAX_SAM_FILEPATH_LENGTH] = "\0";

    return_status = SAM_ERROR;


    CHECK_SAM_INIT("SAM_Mkdir")

    CHECK_SAM_VALID_CLIENT(client_id)

    if(client_master[client_id-1].clientClass != SAM_PRIVLIDGED_CLIENT && client_master[client_id-1].clientClass != SAM_PVR_CLIENT)
    {
        if(CheckClientPath(client_id, directory_name))
        {
                XDEBUG_LOW_REPORT_2(0u,"Invalid Path client_id = %d directory_name = %s ",client_id,directory_name);
                return SAM_INVALID_PATH;
        }
    }

    if(client_master[client_id-1].clientClass == SAM_PVR_CLIENT)
    {


        fs_index    = GetFSIndexFromPath( directory_name );
        fileObj     = GetFileObject ( fs_index);
                strcpy(path,directory_name);
#ifdef XTVSER_FEATURE_USE_TMPFS
                if(TMPFS_PARTITION == client_master[client_id-1].client_filesystem)
            {
                ConvertToTmpfsPath(directory_name);
                    getxtvfsfilename(path,client_id,directory_name,0);
                    fileObj = GetFileObject ( SAM_TMPFS_OBJECT);
            }
#endif

        if (  ( NULL != fileObj  )
                &&(  XTRUE== fileObj -> IsInitialised ) )
        {
        /*TODO:Need check the return type */
        return_status  = fileObj->fsmkdir( path );

        if ( -1 == return_status  )
        {
            return_status  = SAM_ERROR;
        }
        }
        else
        {
            return_status  = SAM_ERROR;
        }

        return return_status;
    }


    message.client_id = client_id;
    message.mkdirdata.dirname = directory_name;
    message.mkdirdata.status = &return_status;

    message.type = SAM_TASK_REQUEST_MKDIR;
    XDEBUG_LOW_REPORT_1(0u,"Directory = %s",directory_name);


    if(client_master[client_id-1].clientClass == SAM_QUOTA_CLIENT )
    {
        if(!sam_quota_initialised)
        {
            XDEBUG_LOW_REPORT_0(0u, "Sam quota not initialized" );
            return SAM_ERROR;
        }
        status = SamHandleReq(&message);
        return status;
    }

    if(!sam_task_initialised)
    {
        XDEBUG_LOW_REPORT_0(0u, "Sam task not initialized" );
        return SAM_ERROR;
    }

    status = SamInternalCallTask(message);/*handle message posting error*/
    if(status)
    {
        XDEBUG_LOW_REPORT_1(0u, "Mesasge posting failure. status = %d",status);
        return SAM_ERROR;
    }
    status = WaitOnSem(client_id);
    if(status)
    {
        XDEBUG_LOW_REPORT_1(0u,"Waiton semaphore returned error. stat = %d",status);
    }
    XDEBUG_LOW_REPORT_1(0u,"Returned status = %d",return_status);
    return return_status;
}
/*=========================================================================*/


static SAM_STATUS RmDir(_in_ XLONG client_id,_in_  XCHAR * directory_name,_in_ XLONG event)
{
    XDEBUG_DEFINE_FUNC(SAM_RmDir)
    SAM_TASK_MESSAGE    message;
    SAM_STATUS      return_status;
    XLONG               status = 1;
    SAM_FILE_SYSTEM_OBJECT  *fileObj;
    XLONG                   fs_index;
        XCHAR path[MAX_SAM_FILEPATH_LENGTH] = "\0";

    return_status = SAM_ERROR;


    CHECK_SAM_INIT("SAM_RmDir")

    CHECK_SAM_VALID_CLIENT(client_id)

    if(client_master[client_id-1].clientClass != SAM_PRIVLIDGED_CLIENT && client_master[client_id-1].clientClass != SAM_PVR_CLIENT)
    {
        if(CheckClientPath(client_id, directory_name))
        {
                XDEBUG_LOW_REPORT_2(0u,"Invalid Path client_id = %d directory_name = %s ",client_id,directory_name);
                return SAM_INVALID_PATH;
        }
    }

    if( client_master[client_id-1].clientClass == SAM_PVR_CLIENT)
    {


        fs_index    = GetFSIndexFromPath( directory_name );
        fileObj     = GetFileObject ( fs_index);
                strcpy(path,directory_name);
#ifdef XTVSER_FEATURE_USE_TMPFS
                if(TMPFS_PARTITION == client_master[client_id-1].client_filesystem)
            {
                ConvertToTmpfsPath(directory_name);
                    getxtvfsfilename(path,client_id,directory_name,0);
                    fileObj = GetFileObject ( SAM_TMPFS_OBJECT);
            }
#endif

        if (  ( NULL != fileObj  )
                &&( XTRUE == fileObj -> IsInitialised ) )
        {
        /*TODO:Need check the return type */
        return_status  = fileObj->fsrmdir( path );

        if ( -1 == return_status  )
        {
            return_status  = SAM_ERROR;
        }
        }
        else
        {
            return_status  = SAM_ERROR;
        }

        return return_status;
    }


    message.client_id = client_id;
    message.rmdirdata.dirname = directory_name;
    message.rmdirdata.status = &return_status;

    message.type = event;
    XDEBUG_LOW_REPORT_1(0u,"Directory = %s",directory_name);

    if(client_master[client_id-1].clientClass == SAM_QUOTA_CLIENT )
    {
        if(!sam_quota_initialised)
        {
            XDEBUG_LOW_REPORT_0(0u, "Sam quota not initialized" );
            return SAM_ERROR;
        }
        status = SamHandleReq(&message);
        return status;
    }


    if(!sam_task_initialised)
    {
        XDEBUG_LOW_REPORT_0(0u, "Sam task not initialized" );
        return SAM_ERROR;
    }

    status = SamInternalCallTask(message);/*handle message posting error*/

    if(status)
    {
        XDEBUG_LOW_REPORT_1(0u, "Mesasge posting failure. status = %d",status);
        return SAM_ERROR;
    }

    status = WaitOnSem(client_id);

    if(status)
    {
        XDEBUG_LOW_REPORT_1(0u,"Waiton semaphore returned error. stat = %d",status);
    }
    XDEBUG_LOW_REPORT_1(0u,"Returned status = %d",return_status);
    return return_status;
}

PUBFUNC SAM_STATUS SAM_RmDirOnly(_in_ XLONG client_id,_in_  XCHAR * directory_name)

/*Ill chekc how lonng it takes for different levels like /A/B/C/D/E and den decide on */
/*check directory_name for path*/

{
    return RmDir(client_id, directory_name, SAM_TASK_REQUEST_ONLY_RMDIR);;
}

PUBFUNC SAM_STATUS SAM_RmDir(_in_ XLONG client_id,_in_  XCHAR * directory_name)

/*Ill chekc how lonng it takes for different levels like /A/B/C/D/E and den decide on */
/*check directory_name for path*/
{
    return RmDir(client_id, directory_name, SAM_TASK_REQUEST_RMDIR);
}

/*=========================================================================*/
PUBFUNC SAM_STATUS SAM_RmDirAsync(
                                    _in_    XLONG           client_id,
                                    _in_    XCHAR *         directory_name,
                                    _in_    Sam_RmDirCb     callback,
                                    _in_    SAMRmDirPL*         payload)

/*Ill chekc how lonng it takes for different levels like /A/B/C/D/E and den decide on */
/*check directory_name for path*/

{
    XDEBUG_DEFINE_FUNC(SAM_RmDirAsync)
    SAM_TASK_MESSAGE    message;
    XLONG               status = 1;


    CHECK_SAM_INIT("SAM_RmDirAsync")

    CHECK_SAM_VALID_CLIENT(client_id)

    if(!sam_task_initialised) /*We cannot have asynchronous deletion without the task. */
    {
        XDEBUG_LOW_REPORT_0(0u, "Sam task not initialized" );
        return SAM_NOT_INITIALISED;
    }

    if(client_master[client_id-1].clientClass != SAM_PRIVLIDGED_CLIENT && client_master[client_id-1].clientClass != SAM_PVR_CLIENT)
    {
        if(CheckClientPath(client_id, directory_name))
        {
                XDEBUG_LOW_REPORT_2(0u,"Invalid Path client_id = %d directory_name = %s ",client_id,directory_name);
                return SAM_INVALID_PATH;
        }
    }
    if(client_master[client_id-1].clientClass == SAM_PVR_CLIENT || client_master[client_id-1].clientClass == SAM_PRIVLIDGED_CLIENT )
    {
        XDEBUG_LOW_REPORT_1(0u,"Asnc deletion not supported for this client = %d ",client_id);
        return SAM_NOT_SUPPORTED; /*TODO: Currently there is no support for async deletion for these clients. Can be added later*/
    }
    message.client_id = client_id;
    strcpy((char *)message.rmdirasyncdata.dirname,(char *)directory_name);

    message.rmdirasyncdata.callback = callback;
    message.rmdirasyncdata.payload = payload;
    message.type = SAM_TASK_REQUEST_RMDIR_ASYNC;
    XDEBUG_LOW_REPORT_1(0u,"Directory = %s",directory_name);

    status = SamInternalCallTask(message);/*handle message posting error*/
    if(status)
    {
        XDEBUG_LOW_REPORT_1(0u, "Mesasge posting failure. status = %d",status);
        return SAM_ERROR;
    }

    return SAM_OK;
}
/*=========================================================================*/


PUBFUNC SAM_STATUS SAM_DeleteAll(_in_ XLONG client_id)

{
    XDEBUG_DEFINE_FUNC(SAM_DeleteAll)
    SAM_TASK_MESSAGE    message;
    SAM_STATUS      return_status;
    XLONG               status = 1;

    return_status = SAM_ERROR;

    CHECK_SAM_INIT("SAM_DeleteAll")

    CHECK_SAM_VALID_CLIENT(client_id)

    /*TODO:Need to analyse*/
    message.client_id = client_id;
    message.deletealldata.status = &return_status;
    message.type = SAM_TASK_REQUEST_DELETEALL;


    if(client_master[client_id-1].clientClass == SAM_QUOTA_CLIENT )
    {
        if(!sam_quota_initialised)
        {
            XDEBUG_LOW_REPORT_0(0u, "Sam quota not initialized" );
            return SAM_ERROR;
        }
        status = SamHandleReq(&message);
        return status;
    }

    if(!sam_task_initialised)
    {
        XDEBUG_LOW_REPORT_0(0u, "Sam task not initialized" );
        return SAM_ERROR;
    }

    status = SamInternalCallTask(message);/*handle message posting error*/
    if(status)
    {
        XDEBUG_LOW_REPORT_1(0u, "Mesasge posting failure. status = %d",status);
        return SAM_ERROR;
    }
    status = WaitOnSem(client_id);
    if(status)
    {
        XDEBUG_LOW_REPORT_1(0u,"Waiton semaphore returned error. stat = %d",status);
    }
    XDEBUG_LOW_REPORT_1(0u,"Returned status = %d",return_status);
    return return_status;
}
/*=========================================================================*/

PUBFUNC SAM_STATUS SAM_IsDir(_in_ XLONG client_id,_in_   XCHAR * directory_name,_out_  XBOOL * IsDir)

{
    /*check directory_name for path*/
    XDEBUG_DEFINE_FUNC(SAM_IsDir)
    SAM_TASK_MESSAGE    message;
    SAM_STATUS      return_status;
    XLONG               status;
    SAM_FILE_SYSTEM_OBJECT  *fileObj = NULL;
    XLONG                   fs_index = 0;
    XULONG samDevHandle;
    XCHAR path[MAX_SAM_FILEPATH_LENGTH] = "\0";

    status = SAM_OK;
    return_status = SAM_ERROR;
    *IsDir = XFALSE;

    CHECK_SAM_INIT("SAM_IsDir")

    XDEBUG_LOW_REPORT_2(0u,"client_id = %d directory_name = %s ",client_id,directory_name);


    CHECK_SAM_VALID_CLIENT(client_id)

    if(directory_name == NULL )
        {
            return SAM_ERROR;
        }

    /*if(strnlen(directory_name,4)< 3 )
        {
        return SAM_ERROR;

        }*/

#ifdef XTVSER_FEATURE_USE_TMPFS
        if(TMPFS_PARTITION == client_master[client_id-1].client_filesystem)
        {
            if(client_master[client_id-1].clientClass == SAM_PVR_CLIENT)
            {
                ConvertToTmpfsPath(directory_name);
                getxtvfsfilename(path,client_id,directory_name,0);
                fileObj = GetFileObject ( SAM_TMPFS_OBJECT);
                if (  ( NULL != fileObj  )&&(  XTRUE == fileObj -> IsInitialised ) )
                {
            return_status = fileObj->fsisdir(path,IsDir);
                }
                return return_status;
            }
        }
#endif

    if(client_master[client_id-1].clientClass != SAM_PRIVLIDGED_CLIENT && client_master[client_id-1].clientClass != SAM_PVR_CLIENT)
    {
        if(CheckClientPath(client_id, directory_name))
        {
                XDEBUG_LOW_REPORT_2(0u,"Invalid Path client_id = %d directory_name = %s ",client_id,directory_name);
                return SAM_INVALID_PATH;
        }
    }
    if( client_master[client_id-1].clientClass == SAM_PVR_CLIENT)
    {

        fs_index    = GetFSIndexFromPath( directory_name );
        fileObj     = GetFileObject ( fs_index);

        if (  ( NULL != fileObj  )
                &&(  XTRUE == fileObj -> IsInitialised ))
        {

            /* Power state need to be set for local playback & should be avoided for remote playback. */
            if( fileObj -> fsIndex != SAM_ARA_OBJECT )
            {

                XDEBUG_LOW_REPORT_1(0u,"SAM object : %d ",fileObj -> fsIndex);

                /*TODO:Need to check the invalid devman handle*/

                samDevHandle =  GetSamDevmanHandle();

                if( XDEVMAN_ILLEGAL_HANDLE != samDevHandle  )
                {
                    /*TODO:We need to do the same in some other functons also like rename*/
                    status = SetDevPowerState(samDevHandle,XTRUE);
                    if ( 0 !=  status )
                    {
                        XDEBUG_LOW_REPORT_1(0u,"SetDevPowerState failed:%d",status );
                    }
                }
                else
                {
                    XDEBUG_LOW_REPORT_1(0u,"Invalid Deviceman handle:%d",samDevHandle);
                    status = SAM_ERROR;

                }

            }
            else
            {
                XDEBUG_LOW_REPORT_0(0u,"ARA object.");
            }

            if(SAM_OK == status)
            {
                /*TODO:Need check the return type */
                return_status  = fileObj->fsisdir( directory_name,IsDir );

                if ( -1 == return_status  )
                {
                    return_status  = SAM_ERROR;
                }
            }
            else
            {
                return_status  = SAM_ERROR;
            }
        }
        else
        {
            return_status  = SAM_ERROR;
        }

        return return_status;
    }

    message.client_id = client_id;
    message.isdirdata.dirname = directory_name;
    message.isdirdata.isdir = IsDir;
    message.isdirdata.status = &return_status;
    message.type = SAM_TASK_REQUEST_ISDIR;
    XDEBUG_LOW_REPORT_1(0u,"Directory = %s",directory_name);


    if(client_master[client_id-1].clientClass == SAM_QUOTA_CLIENT )
    {
        if(!sam_quota_initialised)
        {
            XDEBUG_LOW_REPORT_0(0u, "Sam quota not initialized" );
            return SAM_ERROR;
        }
        status = SamHandleReq(&message);
        return status;
    }

    if(!sam_task_initialised)
    {
        XDEBUG_LOW_REPORT_0(0u, "Sam task not initialized" );
        return SAM_ERROR;
    }
    status = SamInternalCallTask(message);/*handle message posting error*/
    if(status)
    {
        XDEBUG_LOW_REPORT_1(0u, "Mesasge posting failure. status = %d",status);
        return SAM_ERROR;
    }
    status = WaitOnSem(client_id);
    if(status)
    {
        XDEBUG_LOW_REPORT_1(0u,"Waiton semaphore returned error. stat = %d",status);
    }
    XDEBUG_LOW_REPORT_1(0u,"Returned status = %d",return_status);
    return return_status;
}
/*=========================================================================*/

PUBFUNC SAM_STATUS SAM_GetSize(_in_ XLONG client_id,_in_ XLONG sam_handle,_out_  XI64 * sam_size)

{
    XDEBUG_DEFINE_FUNC(SAM_GetSize)
    SAM_TASK_MESSAGE    message;
    SAM_STATUS      return_status;
    XLONG               status;
    SAM_FILE_SYSTEM_OBJECT  *fileObj;
    XLONG                   file_handle;

    status = 0;

    return_status = SAM_ERROR;

    CHECK_SAM_INIT("SAM_Getsize")

    CHECK_SAM_VALID_CLIENT(client_id)

    CHECK_SAM_VALID_HANDLE(sam_handle)


    if(client_master[client_id-1].clientClass == SAM_PVR_CLIENT)
    {


        return_status = SamGetSessionFileHandle( sam_handle,client_id,&file_handle,NULL );

        if (  0 == return_status )
        {
            fileObj = (SAM_FILE_SYSTEM_OBJECT*)SamGetSessionFileObject( sam_handle );

                /*TODO:Need check the return type */

                return_status = fileObj->fsgetsize( file_handle,sam_size);

                if ( -1 == return_status  )
                {
                    return_status  = SAM_ERROR;
                }

        }
        else
        {
            return_status = SAM_ERROR;
        }

        return return_status;
    }


    message.client_id = client_id;
    message.getsizedata.sam_handle = sam_handle;
    message.getsizedata.sam_size = sam_size;
    message.getsizedata.status = &return_status;
    message.type = SAM_TASK_REQUEST_GETSIZE;
    XDEBUG_LOW_REPORT_1(0u,"Handle = %d",sam_handle);


    if(client_master[client_id-1].clientClass == SAM_QUOTA_CLIENT )
    {
        if(!sam_quota_initialised)
        {
            XDEBUG_LOW_REPORT_0(0u, "Sam quota not initialized" );
            return SAM_ERROR;
        }
        status = SamHandleReq(&message);
        return status;
    }

    if(!sam_task_initialised)
    {
        XDEBUG_LOW_REPORT_0(0u, "Sam task not initialized" );
        return SAM_ERROR;
    }

    status = SamInternalCallTask(message);/*handle message posting error*/
    if(status)
    {
        XDEBUG_LOW_REPORT_1(0u, "Mesasge posting failure. status = %d",status);
        return SAM_ERROR;
    }
    status = WaitOnSem(client_id);
    if(status)
    {
        XDEBUG_LOW_REPORT_1(0u,"Waiton semaphore returned error. stat = %d",status);
    }
    XDEBUG_LOW_REPORT_1(0u,"Returned status = %d",return_status);
    return return_status;
}
/*=========================================================================*/

PUBFUNC SAM_STATUS SAM_Seek(_in_ XLONG client_id,_in_ XLONG sam_handle, _in_ XI64 * offset, _in_ SAM_SEEK_MODE seek_mode, _out_ XI64 * new_offset)
{
    XDEBUG_DEFINE_FUNC(SAM_Seek)
    SAM_TASK_MESSAGE    message;
    SAM_STATUS          return_status;
    XLONG               status;
    XLONG               SeekVal;
    SAM_FILE_SYSTEM_OBJECT  *fileObj;
    XLONG                   file_handle;

    status = 0;
    return_status = SAM_ERROR;

    CHECK_SAM_INIT("SAM_Seek")

    CHECK_SAM_VALID_CLIENT(client_id)

    CHECK_SAM_VALID_HANDLE(sam_handle)


    if(seek_mode < 0 || seek_mode >= SAM_SEEK_MODE_INVALID)
    {
        XDEBUG_LOW_REPORT_1(0u,"Invalid seek mode = %d ",seek_mode);
        return SAM_INVALID_MODE;
    }

    if(client_master[client_id-1].clientClass == SAM_PVR_CLIENT)
    {


        return_status = SamGetSessionFileHandle( sam_handle,client_id,&file_handle,NULL );

        if (  0 == return_status )
        {
            fileObj = (SAM_FILE_SYSTEM_OBJECT*)SamGetSessionFileObject( sam_handle );

                SeekVal = GetSeekMode( fileObj,seek_mode );

                /*TODO:Need check the return type */
                 return_status = fileObj->fsseek( file_handle,offset, SeekVal,new_offset);
                if ( -1 == return_status  )
                {
                    return_status  = SAM_ERROR;
                }

        }
        else
        {
            return_status = SAM_ERROR;
        }

        return return_status;
    }


    message.client_id = client_id;
    message.seekdata.sam_handle = sam_handle;
    message.seekdata.offset = offset;
    message.seekdata.seek_mode = seek_mode;
    message.seekdata.new_offset = new_offset;
    message.seekdata.status = &return_status;
    message.type = SAM_TASK_REQUEST_SEEK;


    if(client_master[client_id-1].clientClass == SAM_QUOTA_CLIENT )
    {
        if(!sam_quota_initialised)
        {
            XDEBUG_LOW_REPORT_0(0u, "Sam quota not initialized" );
            return SAM_ERROR;
        }
        status = SamHandleReq(&message);
        return status;
    }

    if(!sam_task_initialised)
    {
        XDEBUG_LOW_REPORT_0(0u, "Sam task not initialized" );
        return SAM_ERROR;
    }


    status = SamInternalCallTask(message);/*handle message posting error*/
    if(status)
    {
        XDEBUG_LOW_REPORT_1(0u, "Mesasge posting failure. status = %d",status);
        return SAM_ERROR;
    }
    status = WaitOnSem(client_id);
    if(status)
    {
        XDEBUG_LOW_REPORT_1(0u,"Waiton semaphore returned error. stat = %d",status);
    }
    XDEBUG_LOW_REPORT_1(0u,"Returned status = %d",return_status);
    return return_status;
}
/*=========================================================================*/
PUBFUNC SAM_STATUS SAM_PSeek(_in_ XLONG client_id,_in_ XLONG sam_handle, _in_ XI64 * offset, _in_ SAM_SEEK_MODE seek_mode, _out_ XI64 * new_offset)

{
    XDEBUG_DEFINE_FUNC(SAM_PSeek)
    SAM_TASK_MESSAGE    message;
    SAM_STATUS      return_status;
    XLONG               status;
    SAM_FILE_SYSTEM_OBJECT  *fileObj;
    XLONG                   file_handle;

    status = 0;
    return_status = SAM_ERROR;

    CHECK_SAM_INIT("SAM_PSeek")

    CHECK_SAM_VALID_CLIENT(client_id)

    CHECK_SAM_VALID_HANDLE(sam_handle)

    if(seek_mode < 0 || seek_mode >= SAM_SEEK_MODE_INVALID)
    {
        XDEBUG_LOW_REPORT_1(0u,"Invalid seek mode = %d ",seek_mode);
        return SAM_INVALID_MODE;
    }

    if(client_master[client_id-1].clientClass == SAM_PVR_CLIENT)
    {


        return_status = SamGetSessionFileHandle( sam_handle,client_id,&file_handle,NULL );

        if (  0 == return_status )
        {
            fileObj = (SAM_FILE_SYSTEM_OBJECT*)SamGetSessionFileObject( sam_handle );

            if (  ( NULL != fileObj  )
                    &&(  XTRUE == fileObj -> IsInitialised ) )
            {
                XLONG SeekVal;

                SeekVal = GetSeekMode( fileObj,seek_mode );

                /*TODO:Need check the return type */
                 return_status = fileObj->fsseek( file_handle,offset, SeekVal,new_offset);
                if ( -1 == return_status  )
                {
                    return_status  = SAM_ERROR;
                }
            }
            else
            {
                return_status = SAM_ERROR;
            }
        }
        else
        {
            return_status = SAM_ERROR;
        }

        return return_status;
    }


    message.client_id = client_id;
    message.seekdata.sam_handle = sam_handle;
    message.seekdata.offset = offset;
    message.seekdata.seek_mode = seek_mode;
    message.seekdata.new_offset = new_offset;
    message.seekdata.status = &return_status;
    message.type = SAM_TASK_REQUEST_PSEEK;


    if(client_master[client_id-1].clientClass == SAM_QUOTA_CLIENT )
    {
        if(!sam_quota_initialised)
        {
            XDEBUG_LOW_REPORT_0(0u, "Sam quota not initialized" );
            return SAM_ERROR;
        }
        status = SamHandleReq(&message);
        return status;
    }

    if(!sam_task_initialised)
    {
        XDEBUG_LOW_REPORT_0(0u, "Sam task not initialized" );
        return SAM_ERROR;
    }

    status = SamInternalCallTask(message);/*handle message posting error*/
    if(status)
    {
        XDEBUG_LOW_REPORT_1(0u, "Mesasge posting failure. status = %d",status);
        return SAM_ERROR;
    }
    status = WaitOnSem(client_id);
    if(status)
    {
        XDEBUG_LOW_REPORT_1(0u,"Waiton semaphore returned error. stat = %d",status);
    }
    XDEBUG_LOW_REPORT_1(0u,"Returned status = %d",return_status);
    return return_status;
}
/*=========================================================================*/

PUBFUNC SAM_STATUS SAM_Tell(_in_ XLONG client_id,_in_ XLONG sam_handle,_out_  XI64 * new_offset)
{
    XDEBUG_DEFINE_FUNC(SAM_Tell)
    SAM_TASK_MESSAGE    message;
    SAM_STATUS      return_status;
    XLONG               status;
    SAM_FILE_SYSTEM_OBJECT  *fileObj;
    XLONG                   file_handle;

    status = 0;
    return_status = SAM_ERROR;

    CHECK_SAM_INIT("SAM_Tell")

    CHECK_SAM_VALID_CLIENT(client_id)

    CHECK_SAM_VALID_HANDLE(sam_handle)

    if(client_master[client_id-1].clientClass == SAM_PVR_CLIENT)
    {


        return_status = SamGetSessionFileHandle( sam_handle,client_id,&file_handle,NULL );

        if (  0 == return_status )
        {
            fileObj = (SAM_FILE_SYSTEM_OBJECT*)SamGetSessionFileObject( sam_handle );

                /*TODO:Need to check the support*/
/*              return_status = fileObj->fstell( file_handle,new_offset);*/

                if ( -1 == return_status  )
                {
                    return_status  = SAM_ERROR;
                }

        }
        else
        {
            return_status = SAM_ERROR;
        }

        return return_status;
    }


    message.client_id = client_id;
    message.telldata.sam_handle = sam_handle;
    message.telldata.new_offset = new_offset;
    message.telldata.status = &return_status;
    message.type = SAM_TASK_REQUEST_TELL;


    if(client_master[client_id-1].clientClass == SAM_QUOTA_CLIENT )
    {
        if(!sam_quota_initialised)
        {
            XDEBUG_LOW_REPORT_0(0u, "Sam quota not initialized" );
            return SAM_ERROR;
        }
        status = SamHandleReq(&message);
        return status;
    }

    if(!sam_task_initialised)
    {
        XDEBUG_LOW_REPORT_0(0u, "Sam task not initialized" );
        return SAM_ERROR;
    }

    status = SamInternalCallTask(message);/*handle message posting error*/
    if(status)
    {
        XDEBUG_LOW_REPORT_1(0u, "Mesasge posting failure. status = %d",status);
        return SAM_ERROR;
    }
    status = WaitOnSem(client_id);
    if(status)
    {
        XDEBUG_LOW_REPORT_1(0u,"Waiton semaphore returned error. stat = %d",status);
    }
    XDEBUG_LOW_REPORT_1(0u,"Returned status = %d",return_status);
    return return_status;
}
/*=========================================================================*/

PUBFUNC SAM_STATUS SAM_Truncate(_in_ XLONG client_id,_in_ XLONG sam_handle, _in_ XI64 * new_size)

{
    XDEBUG_DEFINE_FUNC(SAM_Truncate)
    SAM_TASK_MESSAGE    message;
    SAM_STATUS      return_status;
    XLONG               status;
    SAM_FILE_SYSTEM_OBJECT  *fileObj;
    XLONG                   file_handle;

    status = 0;
    return_status = SAM_ERROR;

    CHECK_SAM_INIT("SAM_Truncate")

    CHECK_SAM_VALID_CLIENT(client_id)

    CHECK_SAM_VALID_HANDLE(sam_handle)


    if(client_master[client_id-1].clientClass == SAM_PVR_CLIENT)
    {


        return_status = SamGetSessionFileHandle( sam_handle,client_id,&file_handle,NULL );

        if (  0 == return_status )
        {
            fileObj = (SAM_FILE_SYSTEM_OBJECT*)SamGetSessionFileObject( sam_handle );

                /*TODO:Need check the return type */
                return_status  = fileObj->fstruncate( file_handle,new_size);

                if ( -1 == return_status  )
                {
                    return_status  = SAM_ERROR;
                }

        }
        else
        {
            return_status = SAM_ERROR;
        }

        return return_status;
    }
    message.client_id = client_id;
    message.truncdata.sam_handle = sam_handle;
    message.truncdata.new_size = new_size;
    message.truncdata.status = &return_status;
    message.type = SAM_TASK_REQUEST_TRUNCATE;


    if(client_master[client_id-1].clientClass == SAM_QUOTA_CLIENT )
    {
        if(!sam_quota_initialised)
        {
            XDEBUG_LOW_REPORT_0(0u, "Sam quota not initialized" );
            return SAM_ERROR;
        }
        status = SamHandleReq(&message);
        return status;
    }

    if(!sam_task_initialised)
    {
        XDEBUG_LOW_REPORT_0(0u, "Sam task not initialized" );
        return SAM_ERROR;
    }

    status = SamInternalCallTask(message);/*handle message posting error*/
    if(status)
    {
        XDEBUG_LOW_REPORT_1(0u, "Mesasge posting failure. status = %d",status);
        return SAM_ERROR;
    }
    status = WaitOnSem(client_id);
    if(status)
    {
        XDEBUG_LOW_REPORT_1(0u,"Waiton semaphore returned error. stat = %d",status);
    }
    XDEBUG_LOW_REPORT_1(0u,"Returned status = %d",return_status);
    return return_status;
}
/*=========================================================================*/

PUBFUNC SAM_STATUS SAM_Delete(_in_ XLONG client_id, _in_  XCHAR * samname)

{
    XDEBUG_DEFINE_FUNC(SAM_Delete)
    SAM_TASK_MESSAGE    message;
    SAM_STATUS      return_status;
    XLONG               status;
    SAM_FILE_SYSTEM_OBJECT  *fileObj;
    XLONG                   fs_index;
        XCHAR path[MAX_SAM_FILEPATH_LENGTH] = "\0";

    status = 0;
    return_status = SAM_ERROR;

    CHECK_SAM_INIT("SAM_Delete")

    CHECK_SAM_VALID_CLIENT(client_id)

    if(client_master[client_id-1].clientClass != SAM_PRIVLIDGED_CLIENT && client_master[client_id-1].clientClass != SAM_PVR_CLIENT)
    {
        if(CheckClientPath(client_id, samname))
        {
                XDEBUG_LOW_REPORT_2(0u,"Invalid Path client_id = %d samname = %s ",client_id,samname);
                return SAM_INVALID_PATH;
        }
    }

        strcpy(path,samname);

    if( client_master[client_id-1].clientClass == SAM_PVR_CLIENT)
    {


        fs_index    = GetFSIndexFromPath( samname );
        fileObj     = GetFileObject ( fs_index);

#ifdef XTVSER_FEATURE_USE_TMPFS
        if(TMPFS_PARTITION == client_master[client_id-1].client_filesystem)
        {
            ConvertToTmpfsPath(samname);
            getxtvfsfilename(path,client_id,samname,0);
            fileObj = GetFileObject ( SAM_TMPFS_OBJECT);
        }
#endif

        if (  ( NULL != fileObj  )
                &&(  XTRUE == fileObj -> IsInitialised ) )
        {
        /*TODO:Need check the return type */
        return_status  = fileObj->fsdelete( path );

        if ( -1 == return_status  )
        {
            return_status  = SAM_ERROR;
        }
        }
        else
        {
            return_status  = SAM_ERROR;
        }

        return return_status;
    }


    message.client_id = client_id;
    message.deletedata.samname = samname;/*check path*/
    message.deletedata.status = &return_status;
    message.type = SAM_TASK_REQUEST_DELETE;


    if(client_master[client_id-1].clientClass == SAM_QUOTA_CLIENT )
    {
        if(!sam_quota_initialised)
        {
            XDEBUG_LOW_REPORT_0(0u, "Sam quota not initialized" );
            return SAM_ERROR;
        }
        status = SamHandleReq(&message);
        return status;
    }

    if(!sam_task_initialised)
    {
        XDEBUG_LOW_REPORT_0(0u, "Sam task not initialized" );
        return SAM_ERROR;
    }

    status = SamInternalCallTask(message);/*handle message posting error*/
    if(status)
    {
        XDEBUG_LOW_REPORT_1(0u, "Mesasge posting failure. status = %d",status);
        return SAM_ERROR;
    }
    status = WaitOnSem(client_id);
    if(status)
    {
        XDEBUG_LOW_REPORT_1(0u,"Waiton semaphore returned error. stat = %d",status);
    }
    XDEBUG_LOW_REPORT_1(0u,"Returned status = %d",return_status);
    return return_status;
}
/*=========================================================================*/

PUBFUNC SAM_STATUS SAM_GetQuota(_in_ XLONG client_id,_out_  XI64 * quota)

{
    XDEBUG_DEFINE_FUNC(SAM_GetQuota)

    CHECK_SAM_INIT("SAM_GetQuota")

    CHECK_SAM_VALID_CLIENT(client_id)

    XI64Set(quota,&client_master[client_id - 1].max_quota_size);

    return XSTATUS_OK;
}
/*=========================================================================*/

PUBFUNC SAM_STATUS SAM_GetUsedSize(_in_ XLONG client_id,_out_  XI64 * used_size)

{
    XDEBUG_DEFINE_FUNC(SAM_GetUsedSize)

    CHECK_SAM_INIT("SAM_GetUsedSize")

    CHECK_SAM_VALID_CLIENT(client_id)

    XI64Set(used_size,&client_master[client_id - 1].quota_size_used);

    return XSTATUS_OK;
}
/*=========================================================================*/

PUBFUNC SAM_STATUS SAM_Stat(_in_ XLONG client_id, _in_  XCHAR * samName,_out_ SAMXTVFSFileStatus * fileStat)
{
    XDEBUG_DEFINE_FUNC(SAM_Stat)
    SAM_TASK_MESSAGE    message;
    SAM_STATUS      return_status;
    XLONG               status;
    SAM_FILE_SYSTEM_OBJECT  *fileObj;
    XLONG                   fs_index;
        XCHAR path[MAX_SAM_FILEPATH_LENGTH] = "\0";


    status = 0;
    return_status = SAM_ERROR;

    CHECK_SAM_INIT("SAM_Stat")

    CHECK_SAM_VALID_CLIENT(client_id)

    if(client_master[client_id-1].clientClass != SAM_PRIVLIDGED_CLIENT && client_master[client_id-1].clientClass != SAM_PVR_CLIENT)
    {
        if(CheckClientPath(client_id, samName))
        {
                XDEBUG_LOW_REPORT_2(0u,"Invalid Path client_id = %d samName = %s ",client_id,samName);
                return SAM_INVALID_PATH;
        }
    }
    if( client_master[client_id-1].clientClass == SAM_PVR_CLIENT)
    {


        fs_index    = GetFSIndexFromPath( samName );
        fileObj     = GetFileObject ( fs_index);

                strcpy(path,samName);

#ifdef XTVSER_FEATURE_USE_TMPFS
                if(TMPFS_PARTITION == client_master[client_id-1].client_filesystem)
            {
                ConvertToTmpfsPath(samName);
                    getxtvfsfilename(path,client_id,samName,0);
                    fileObj = GetFileObject ( SAM_TMPFS_OBJECT);
            }
#endif

        if (  ( NULL != fileObj  )
                &&(  XTRUE == fileObj -> IsInitialised ) )
        {
        /*TODO:Need check the return type */
        return_status  = fileObj->fsstat( path,fileStat );

        if ( -1 == return_status  )
        {
            return_status  = SAM_ERROR;
        }
               }
        return return_status;
    }

    message.client_id = client_id;
    message.statdata.status = &return_status;
    message.statdata.samname = samName;
    message.statdata.fileStat = fileStat;
    message.type = SAM_TASK_REQUEST_STAT;


    if(client_master[client_id-1].clientClass == SAM_QUOTA_CLIENT )
    {
        if(!sam_quota_initialised)
        {
            XDEBUG_LOW_REPORT_0(0u, "Sam quota not initialized" );
            return SAM_ERROR;
        }
        status = SamHandleReq(&message);
        return status;
    }

    if(!sam_task_initialised)
    {
        XDEBUG_LOW_REPORT_0(0u, "Sam task not initialized" );
        return SAM_ERROR;
    }
    status = SamInternalCallTask(message);/*handle message posting error*/
    if(status)
    {
        XDEBUG_LOW_REPORT_1(0u, "Mesasge posting failure. status = %d",status);
        return SAM_ERROR;
    }
    status = WaitOnSem(client_id);
    if(status)
    {
        XDEBUG_LOW_REPORT_1(0u,"Waiton semaphore returned error. stat = %d",status);
    }
    XDEBUG_LOW_REPORT_1(0u,"Returned status = %d",return_status);
    return return_status;

}
/*=========================================================================*/
/*Checks if the file requested by the client does not reside in its own directory or not*/
#define XSTRING_strcpy strcpy
#define XSTRING_strlen strlen
#define XSTRING_strncmp strncmp

PRVFUNC XLONG CheckClientPath(XLONG client_id, const XCHAR * file_path)
{
    XCHAR               path[200];
    char                *a;
    char                *b;
    char                *point;
    XLONG               count = 0;
    XUCHAR              dir[8];
    XCHAR               samroot[] = "//sam";
    /*Below code only checking XTVFS format.This needs to be removed/modifed in future*/
#if 0
    IntegertoChar((XULONG)client_id,dir);
    XSTRING_strcpy((char *)path,(char *)file_path);
    point = (char *)path;

    /*Sanity check*/
    if(strchr((char *)path,'/') || strchr((char *)path,' '))
    {
        return 1;
    }
    /**/
    if(*point != '\\' )
        {
        a=point;
        point = a+1;
        b = strchr((char *)point,'\\');
        if(b == NULL)
            {

            return 0;
            }
        else if(b-a == 1 && *(b-1)=='.')
            {
            count += 0;
            }
        else if
            (b-a == 2 && (!XSTRING_strncmp((char *)(a),"..",2)))
            {
            count += -1;
            }
        else
            {
            count += 1;
            }
        point = b;
        }

    while (*point != '\0')
        {
        a = strchr((char *)point,'\\');
        point++;
        b = strchr((char *)point,'\\');
        if(b == NULL){

            if(count < 0 ){

                return 1;
                }
            else
                {
                    if(*(a+1) == '\0')
                    {

                        return 1;
                    }
                }
            return 0;
            }
        if(b-a == 1)
            {

            return 1;
            }
        else if( ( b-a == 2) & (*(b-1)=='.'))
            {
            count += 0;
            }
        else if ((b-a == 3) & (!XSTRING_strncmp((char *)(a+1),"..",2)))
            {
            count += -1;
            if(count < -2)
                {

                return 1;
                }
            }
        else
            {
            if(count == -1 && XSTRING_strncmp((char *)dir, (char *)(a+1), XSTRING_strlen((char *)dir)))
                {
                    return 1;
                }
            if(count == -2 && XSTRING_strncmp((char *)samroot,(char *) a , XSTRING_strlen((char *)samroot)))
                {
            return 1;
            }
            count += 1;
            }
        point = b;
        }
#endif
    return 0;
}
/*=========================================================================*/

PUBFUNC SAM_STATUS SAM_SetSize(_in_ XLONG client_id,_in_ XLONG sam_handle,_in_ XI64 * new_size)
{
    XDEBUG_DEFINE_FUNC(SAM_SetSize)
    SAM_STATUS              return_status;
    SAM_FILE_SYSTEM_OBJECT  *fileObj;
    XLONG                   file_handle;

    return_status = SAM_ERROR;

    CHECK_SAM_INIT("SAM_SetSize")

    CHECK_SAM_VALID_CLIENT(client_id)

    CHECK_SAM_VALID_HANDLE(sam_handle)


    if(client_master[client_id-1].clientClass == SAM_PVR_CLIENT)
    {


        return_status = SamGetSessionFileHandle( sam_handle,client_id,&file_handle,NULL );

        if (  0 == return_status )
        {
            fileObj = (SAM_FILE_SYSTEM_OBJECT*)SamGetSessionFileObject( sam_handle );


                /*TODO:Need to add the corresponding api */
                return_status  = fileObj->fssetsize( file_handle,new_size);

                if ( -1 == return_status  )
                {
                    return_status  = SAM_ERROR;
                }
        }
        else
        {
            return_status = SAM_ERROR;
        }
        return return_status;
    }

    return SAM_ERROR;

}



PUBFUNC SAM_STATUS SAM_FileDivide(_in_ XLONG client_id,_in_ XLONG sam_handle,
                                  _in_ XULONG size, _in_ XCHAR *newFileName)
{
    XDEBUG_DEFINE_FUNC(SAM_FileDivide)
    SAM_STATUS              return_status;
    SAM_FILE_SYSTEM_OBJECT  *fileObj;
    XLONG                   file_handle;

    return_status = SAM_ERROR;

    CHECK_SAM_INIT("SAM_FileDivide")

    CHECK_SAM_VALID_CLIENT(client_id)

    CHECK_SAM_VALID_HANDLE(sam_handle)


    if(client_master[client_id-1].clientClass == SAM_PVR_CLIENT)
    {


        return_status = SamGetSessionFileHandle( sam_handle,client_id,&file_handle,NULL );

        if (  0 == return_status )
        {
            fileObj = (SAM_FILE_SYSTEM_OBJECT*)SamGetSessionFileObject( sam_handle );


                /*TODO:Need to add the corresponding api */
                return_status  = fileObj->fsfiledivide( file_handle,size,newFileName);

                if ( -1 == return_status  )
                {
                    return_status  = SAM_ERROR;
                }
        }
        else
        {
            return_status = SAM_ERROR;
        }
        return return_status;
    }

    return SAM_ERROR;

}




PUBFUNC SAM_STATUS SAM_Flush(_in_ XLONG client_id,_in_ XLONG sam_handle)
{
    XDEBUG_DEFINE_FUNC(SAM_Flush)

    SAM_TASK_MESSAGE        message;
    SAM_STATUS              return_status;
    SAM_FILE_SYSTEM_OBJECT  *fileObj;
    XLONG                   file_handle;

    return_status = SAM_ERROR;

    CHECK_SAM_INIT("SAM_Flush")

    CHECK_SAM_VALID_CLIENT(client_id)

    CHECK_SAM_VALID_HANDLE(sam_handle)

#ifdef XTVSER_FEATURE_USE_TMPFS
        if(TMPFS_PARTITION == client_master[client_id-1].client_filesystem)
        {
            if(client_master[client_id-1].clientClass == SAM_PVR_CLIENT)
            {
                fileObj = GetFileObject ( SAM_TMPFS_OBJECT);
                if (  ( NULL != fileObj  )&&(  XTRUE == fileObj -> IsInitialised ) )
                {
                     /*FileFlush is not supported*/
                    return_status = SAM_OK;
                    return return_status;
                }

            }
        }
#endif

    if(client_master[client_id-1].clientClass == SAM_PVR_CLIENT)
    {


        return_status = SamGetSessionFileHandle( sam_handle,client_id,&file_handle,NULL );

        if (  0 == return_status )
        {
            fileObj = (SAM_FILE_SYSTEM_OBJECT*)SamGetSessionFileObject( sam_handle );


                /*TODO:Need to add the corresponding api */
                return_status  = fileObj->fsfileflush( file_handle);

                if ( -1 == return_status  )
                {
                    return_status  = SAM_ERROR;
                }

        }
        else
        {

            return_status = SAM_ERROR;
        }
        return return_status;
    }

    message.client_id = client_id;
    message.fileflush.sam_handle = sam_handle;
    message.fileflush.status = &return_status;
    message.type = SAM_TASK_REQUEST_FILEFLUSH;

    if(client_master[client_id-1].clientClass == SAM_QUOTA_CLIENT )
    {
        if(!sam_quota_initialised)
        {
            XDEBUG_LOW_REPORT_0(0u, "Sam quota not initialized" );
            return SAM_ERROR;
        }
        return_status = SamHandleReq(&message);
        return return_status;
    }

    return SAM_ERROR;

}



PUBFUNC SAM_STATUS SAM_GetMinOffset(_in_ XLONG client_id,_in_ XLONG sam_handle,XI64*    pnumbytes)
{
    XDEBUG_DEFINE_FUNC(SAM_GetMinOffset)

    SAM_STATUS              return_status;
    SAM_FILE_SYSTEM_OBJECT  *fileObj;
    XLONG                   file_handle;

    return_status = SAM_ERROR;

    CHECK_SAM_INIT("SAM_GetMinOffset")

    CHECK_SAM_VALID_CLIENT(client_id)

    CHECK_SAM_VALID_HANDLE(sam_handle)


    if(client_master[client_id-1].clientClass == SAM_PVR_CLIENT)
    {


        return_status = SamGetSessionFileHandle( sam_handle,client_id,&file_handle,NULL );

        if (  0 == return_status )
        {
            fileObj = (SAM_FILE_SYSTEM_OBJECT*)SamGetSessionFileObject( sam_handle );


                /*TODO:Need to add the corresponding api */
                return_status  = fileObj->fsgetminoffset( file_handle,pnumbytes);

                if ( -1 == return_status  )
                {
                    return_status  = SAM_ERROR;
                }

        }
        else
        {

            return_status = SAM_ERROR;
        }
        return return_status;
    }
    return SAM_ERROR;
}


PUBFUNC SAM_STATUS SAM_GetLastError(void)
{
    /*TODO:Need to check*/
#ifndef XTVSER_FEATURE_USE_TMPFS
    return XTVFS_GetLastError();
#else
    return SAM_OK;
#endif
}

PUBFUNC SAM_STATUS SAM_GetDirSize(_in_ XLONG client_id,_in_  XCHAR * directory_name, _out_ XI64 * dir_size)
{
XDEBUG_DEFINE_FUNC(SAM_GetDirSize)

    SAM_STATUS              return_status;
    SAM_FILE_SYSTEM_OBJECT  *fileObj;
    XLONG                   fs_index;
        XCHAR path[MAX_SAM_FILEPATH_LENGTH] = "\0";

    return_status = SAM_ERROR;

    CHECK_SAM_INIT("SAM_GetDirSize")

    CHECK_SAM_VALID_CLIENT(client_id)


    if(client_master[client_id-1].clientClass == SAM_PVR_CLIENT)
    {
        fs_index    = GetFSIndexFromPath( directory_name );
        fileObj     = GetFileObject ( fs_index);
                strcpy(path,directory_name);
#ifdef XTVSER_FEATURE_USE_TMPFS
                if(TMPFS_PARTITION == client_master[client_id-1].client_filesystem)
            {
                ConvertToTmpfsPath(directory_name);
                    getxtvfsfilename(path,client_id,directory_name,0);
                    fileObj = GetFileObject ( SAM_TMPFS_OBJECT);
            }
#endif

        if (  ( NULL != fileObj  )&&(  XTRUE == fileObj -> IsInitialised ) )
        {
            /*TODO:Need check the return type */

        return_status  = fileObj->fsgetdirsize( path,dir_size );

        if ( -1 == return_status  )
        {
            return_status  = SAM_ERROR;
        }
        }
        else
        {
            return_status = SAM_NOT_INITIALISED;
        }
    }
    return return_status;
}

PUBFUNC SAM_STATUS SAM_Enumerate( _in_  XLONG client_id,_in_  XCHAR * root_search,XLONG match_flags,_in_  XCHAR * match_pattern,_in_  XLONG maxdepth,_in_  XLONG context,_in_   XTVENUMCB pxtvenumcb )
{
    XDEBUG_DEFINE_FUNC(SAM_Enumerate)

    SAM_STATUS              return_status;
    SAM_FILE_SYSTEM_OBJECT  *fileObj;
    XLONG                   fs_index;
    fs_index    = GetFSIndexFromPath( root_search );
    fileObj     = GetFileObject ( fs_index);

    return_status = SAM_ERROR;

    CHECK_SAM_INIT("SAM_Enumerate")

    CHECK_SAM_VALID_CLIENT(client_id)

    if((client_master[client_id-1].clientClass == SAM_PVR_CLIENT)
        || (client_master[client_id-1].clientClass == SAM_QUOTA_CLIENT))
    {
        /*TODO:Need check the return type */
        return_status  = fileObj->fsenumerate( root_search,match_flags,match_pattern,maxdepth,context,pxtvenumcb );

        if ( -1 == return_status  )
        {
            return_status  = SAM_ERROR;
        }

        return return_status;
    }
    return SAM_ERROR;
}

PUBFUNC SAM_STATUS Sam_EnumerateEx(XLONG client_id,XCHAR * root_search,XLONG match_flags,XCHAR * match_pattern,_in_  XLONG maxdepth,SAMENUMCB psamenumcb )
{

    XDEBUG_DEFINE_FUNC(SAM_EnumerateEx)

    SAM_STATUS              return_status = SAM_ERROR;
    SAM_FILE_SYSTEM_OBJECT  *fileObj;
    XLONG                   fs_index;

    CHECK_SAM_INIT("SAM_EnumerateEx")

    CHECK_SAM_VALID_CLIENT(client_id)

    CHECK_IF_ARG_IS_NOT_VALID_STRING(root_search)

    CHECK_IF_ARG_IS_NOT_NULL(psamenumcb)


    fs_index    = GetFSIndexFromPath( root_search );
    fileObj     = GetFileObject ( fs_index);

    if((client_master[client_id-1].clientClass == SAM_PVR_CLIENT)
        || (client_master[client_id-1].clientClass == SAM_QUOTA_CLIENT))
    {
        /*TODO:Need check the return type */
        return_status  = fileObj->fsenumerateEx( root_search,match_flags,match_pattern,maxdepth,psamenumcb);
    }
    return return_status;
}

PUBFUNC SAM_STATUS SAM_GFirst( _in_  XLONG client_id,xtvfsStatusObject *statobj,XCHAR *pattern)
{
    XDEBUG_DEFINE_FUNC(SAM_GFirst)

    SAM_STATUS              return_status;
    SAM_FILE_SYSTEM_OBJECT  *fileObj;
    XLONG                   fs_index;

    return_status = SAM_ERROR;

    CHECK_SAM_INIT("SAM_GFirst")

    CHECK_SAM_VALID_CLIENT(client_id)

    if(client_master[client_id-1].clientClass == SAM_PVR_CLIENT)
    {
        fs_index    = SAM_XTVFS_OBJECT;
        fileObj     = GetFileObject ( fs_index);

        /*TODO:Need check the return type */
        return_status  = fileObj->fsgfirst( statobj,pattern );

        if ( -1 == return_status  )
        {
            return_status  = SAM_ERROR;
        }

        return return_status;
    }
    return SAM_ERROR;
}



PUBFUNC SAM_STATUS SAM_GNext( _in_  XLONG client_id,xtvfsStatusObject *statobj)
{
    XDEBUG_DEFINE_FUNC(SAM_GNext)

    SAM_STATUS              return_status;
    SAM_FILE_SYSTEM_OBJECT  *fileObj;
    XLONG                   fs_index;

    return_status = SAM_ERROR;


    CHECK_SAM_INIT("SAM_GNext")

    CHECK_SAM_VALID_CLIENT(client_id)

    if(client_master[client_id-1].clientClass == SAM_PVR_CLIENT)
    {
        fs_index    = SAM_XTVFS_OBJECT;
        fileObj     = GetFileObject ( fs_index);

        /*TODO:Need check the return type */
        return_status  = fileObj->fsgnext( statobj );

        if ( -1 == return_status  )
        {
            return_status  = SAM_ERROR;
        }

        return return_status;
    }
    return SAM_ERROR;
}

PUBFUNC SAM_STATUS SAM_GDone( _in_  XLONG client_id,xtvfsStatusObject *statobj)
{
    XDEBUG_DEFINE_FUNC(SAM_GDone)

    SAM_STATUS              return_status;
    SAM_FILE_SYSTEM_OBJECT  *fileObj;
    XLONG                   fs_index;

    return_status = SAM_ERROR;


    CHECK_SAM_INIT("SAM_GDone")

    CHECK_SAM_VALID_CLIENT(client_id)

    if(client_master[client_id-1].clientClass == SAM_PVR_CLIENT)
    {
        fs_index    = SAM_XTVFS_OBJECT;
        fileObj     = GetFileObject ( fs_index);

        /*TODO:Need check the return type */
        return_status  = fileObj->fsgdone( statobj );

        if ( -1 == return_status  )
        {
            return_status  = SAM_ERROR;
        }

        return return_status;
    }
    return SAM_ERROR;
}


XSTATUS SAM_RegisterEvents(XLONG client_id, SAM_NotifyEventCB CBfunc,XLONG events)
{
    XDEBUG_DEFINE_FUNC(SAM_RegisterEvents)
    XLONG status = SAM_ERROR;
    XLONG i = 0;

    CHECK_SAM_VALID_CLIENT(client_id)

    for(i=0; i <= MAX_CLIENTS_SUPPORTED ; i++)
    {
        if(INVALID_CLIENT_ID == sam_register_client_list[i].client_id )
        {
            sam_register_client_list[i].client_id = client_id;
            sam_register_client_list[i].callbackfunction = CBfunc;
            sam_register_client_list[i].events = events;
            status = SAM_OK;
            break;
        }
    }
    return status;
}
SAM_STATUS SAM_DiskFreeSpace(XLONG client_id,
                char*           pPartPath,
                XTVFSSpaceInfo* diskInfo
                )
{

    XDEBUG_DEFINE_FUNC(SAM_DiskFreeSpace)
    SAM_FILE_SYSTEM_OBJECT  *fileObj;
    XLONG                   fs_index;
    SAM_STATUS return_status = SAM_ERROR;

    CHECK_SAM_INIT("SAM_DiskFreeSpace")

    CHECK_SAM_VALID_CLIENT(client_id)
    if(client_master[client_id-1].clientClass == SAM_PVR_CLIENT)
    {
        /*
        * Following code will be replaced by appropriate code
        * from once storage helper is ready
        *
        */
#ifdef XTVSER_ENABLE_ANDROID_PLATFORM
        fs_index = SAM_LINUX_OBJECT;
        XI64SetLong(&(diskInfo->diskfreespace), 0, (3*1000*1000*1000));  
        XI64SetLong(&(diskInfo->disktotalspace), 0, (3*1000*1000*1000));  
        return SAM_OK;
#else
        fs_index    = SAM_XTVFS_OBJECT;
#endif
        fileObj     = GetFileObject ( fs_index);
#ifdef XTVSER_FEATURE_USE_TMPFS
                fileObj     = GetFileObject ( SAM_TMPFS_OBJECT );
#endif
        /*TODO:Need check the return type */
        return_status  = fileObj->fsdiskfreespace( pPartPath,diskInfo );
    }
    return return_status;
}
SAM_STATUS SAM_XFSGetFreeContiguousBlocks (
                XLONG           client_id,
                XLONG           sam_handle,
                XI64*           pnumbytes,
                LBA*            lba,
                XTVFSDMACB      pdmacompletecb
                )
{

XDEBUG_DEFINE_FUNC(SAM_XFSGetFreeContiguousBlocks)

    XLONG                   fs_index;
    SAM_STATUS return_status = SAM_ERROR;
    XLONG file_handle;
    SAM_FILE_SYSTEM_OBJECT  *fileObj;
    CHECK_SAM_INIT("SAM_XFSGetFreeContiguousBlocks")

    CHECK_SAM_VALID_CLIENT(client_id)
    CHECK_SAM_VALID_HANDLE(sam_handle)

    if(client_master[client_id-1].clientClass == SAM_PVR_CLIENT)
    {
        return_status = SamGetSessionFileHandle( sam_handle,client_id,&file_handle,NULL );
        if(0 == return_status)
        {
            fs_index    = SAM_XTVFS_OBJECT;
            fileObj     = GetFileObject ( fs_index);

            /*TODO:Need check the return type */
            return_status  = fileObj->fsfreecontiguousblocks( file_handle,pnumbytes,lba,pdmacompletecb);
        }
    }
    return return_status;
}



XSTATUS SAM_UnRegisterEvents( XLONG client_id )
{
    XDEBUG_DEFINE_FUNC(SAM_UnRegisterEvents)
    XLONG status = SAM_ERROR;
    XLONG i = 0;

    CHECK_SAM_VALID_CLIENT(client_id)

    for(i=0; i <= MAX_CLIENTS_SUPPORTED ; i++)
    {
        if(sam_register_client_list[i].client_id == client_id)
        {
            sam_register_client_list[i].client_id = INVALID_CLIENT_ID;
            sam_register_client_list[i].callbackfunction = NULL;
            sam_register_client_list[i].events = 0;
            status = SAM_OK;
            break;
        }
    }

    return status;
}

#ifdef ENABLE_SAM_TRUNCATE_TESTCASES

static char test_buffer[2*4096];
#define ALIGN_4K (0xFFFU)
#define VOD_DLD_ALIGN_UP_4K(size)    ((((uint32_t)size) + ALIGN_4K) & ~ALIGN_4K)

static SAM_STATUS HandleTruncate(XLONG sam_handle, uint32_t sectors_to_be_written, uint32_t truncate_sector_offset)
{
    SAM_STATUS stat;
    int  idx = 0;
    XLONG   bytes_written;
    XI64      file_size;
    XI64      new_size;
    const int num_of_sectors_in_cluster = 376; /* 1540096/512 = 376 */

    XDEBUG_DEFINE_FUNC(HandleTruncate)

    for (idx = 0; idx < sectors_to_be_written; idx++)
    {
        memset(VOD_DLD_ALIGN_UP_4K(&test_buffer[0]), idx, 4096);
        if (SAM_OK != (stat = SAM_Write(1, sam_handle, VOD_DLD_ALIGN_UP_4K(&test_buffer[0]), 4096, &bytes_written)))
        {
            XDEBUG_LOW_REPORT_1(0u, "SAM_Write failed stat:%d", stat);
            break;
        }
    }

    if (SAM_OK == stat)
    {
        XI64SetLong(&new_size, 0, (truncate_sector_offset*4096));

        if (SAM_OK != (stat = SAM_Truncate(1, sam_handle, &new_size)))
        {
            XDEBUG_LOW_REPORT_1(0u, "SAM_Truncate failed stat:%d", stat);
        }
        else if (SAM_OK != (stat = SAM_GetSize(1, sam_handle, &file_size)))
        {
            XDEBUG_LOW_REPORT_1(0u, "SAM_GetSize failed stat:%d", stat);
        }
        else if (!XI64Equal(&file_size, &new_size))
        {
            XDEBUG_LOW_REPORT_0(0u, "Current file size not same as truncate file size..!!");
            stat = SAM_ERROR;
        }
    }

    return (stat);
}

/* 1. Write 1/2 of the cluster size.
     2. file size = 1/2 of cluster size.
     3. allocated size = 2 clusters.
     4. Truncate the file to 1/4 of the cluster size.
     5. Allocated clusters = 2 but file size is changed to 1/4 of the cluster size.
     6. write 2 more clusters.
     7. file size = 2 clusters + 1/4th of the cluster size.
     8. allocated size = 4 clusters.
     9. Truncate the file to 1/4 of the cluster size.
     10. Allocated clusters = 1 and file size is changed to 1/4 of the cluster size.
*/
static void SamTruncateTestCase1(void)
{
       SAM_STATUS       stat;
       XCHAR              file_name[] = {"A:\\TEST\\VIDEODAT.STR"};
       XLONG                 mode;
       XLONG              handle;
       XLONG                 bytes_written;
       XI64                    file_size;
       XI64                    new_size;
       int                        idx = 0;
       const int num_of_sectors_in_cluster = 376;

      XDEBUG_DEFINE_FUNC(SamTruncateTestCase1)

       mode = SAM_MODE_WRITE | SAM_MODE_CREATE | SAM_MODE_RDWR | SAM_MODE_VFS;

       if (SAM_OK != (stat = SAM_Open(1,  file_name, mode, &file_size, &handle)))
       {
           XDEBUG_LOW_REPORT_1(0u, "SAM_Open failed stat:%d", stat);
           return;
       }

       /* Write 1/2 of the cluster size.
            1. file size = 1/2 of cluster size.
            2. allocated size = 2 clisters.
            3. Truncate the file to 1/4 of the cluster size.
       */
       if (SAM_OK == (stat = HandleTruncate(handle, num_of_sectors_in_cluster/2, num_of_sectors_in_cluster/4)))
    {
           /* Written 2 clusters + 1/4 of the cluster size.
              1. file size = 2 clusters + 1/4th of the cluster size.
              2. allocated size = 4 clusters.
              3. Truncate the file to 1/4 of the cluster size.
           */
           if (SAM_OK != (stat = HandleTruncate(handle, num_of_sectors_in_cluster*2, num_of_sectors_in_cluster/4)))
           {
               XDEBUG_LOW_REPORT_1(0u, "HandleTruncate failed stat:%d", stat);
           }
      }
      else
      {
          XDEBUG_LOW_REPORT_1(0u, "HandleTruncate failed stat:%d", stat);
      }

      for (idx = 0; idx < 2*num_of_sectors_in_cluster; idx++)
      {
          memset(VOD_DLD_ALIGN_UP_4K(&test_buffer[0]), idx, 4096);
          if (SAM_OK != (stat = SAM_Write(1, handle, VOD_DLD_ALIGN_UP_4K(&test_buffer[0]), 4096, &bytes_written)))
          {
              XDEBUG_LOW_REPORT_1(0u, "SAM_Write failed stat:%d", stat);
              break;
          }
      }

      XI64SetLong(&new_size, 0, (((num_of_sectors_in_cluster*2) + num_of_sectors_in_cluster/4) * 4096));

      if (SAM_OK != (stat = SAM_GetSize(1, handle, &file_size)))
      {
          XDEBUG_LOW_REPORT_1(0u, "SAM_GetSize failed stat:%d", stat);
      }
      else if (!XI64Equal(&file_size, &new_size))
      {
          XDEBUG_LOW_REPORT_0(0u, "File size is not same as truncate size...!!");
          stat = SAM_ERROR;
      }

      if (SAM_OK != SAM_Close(1, handle))
      {
          XDEBUG_LOW_REPORT_0(0u, "SAM_Close failed...!!");
      }

      if (SAM_OK != SAM_Delete(1, file_name))
      {
          XDEBUG_LOW_REPORT_0(0u, "SAM_Delete failed...!!");
      }

      if (SAM_OK != stat)
      {
          XDEBUG_LOW_REPORT_0(0u, " failed...!!");
      }
      else
      {
          XDEBUG_LOW_REPORT_0(0u, " passed...!!");
      }
}

/* 1. Write 1.5 clusters
     2. file size = 1.5 cluster size.
     3. allocated size = 2 clusters.
     4. Truncate the file to 1 + 1/4 cluster size.
     5. Allocated clusters = 2 but file size is changed to 1+1/4 cluster size.
     6. write 2 more clusters
     7. file size = 3 clusters + 1/4th of the cluster size.
     8. allocated size = 4 clusters.
     9. Truncate the file to 1/4 of the cluster size.
     10. Allocated clusters = 1 and file size is changed to 1/4 of the cluster size.
*/
static void SamTruncateTestCase2(void)
{
       SAM_STATUS       stat;
       XCHAR              file_name[] = {"A:\\TEST\\AUDIODAT.STR"};
       XLONG                 mode;
       XLONG              handle;
       XLONG                 bytes_written;
       XI64                    file_size;
       XI64                    new_size;
       int                        idx = 0;
       const int num_of_sectors_in_cluster = 376;

       XDEBUG_DEFINE_FUNC(SamTruncateTestCase2)

       mode = SAM_MODE_WRITE | SAM_MODE_CREATE | SAM_MODE_RDWR | SAM_MODE_VFS;

       if (SAM_OK != (stat = SAM_Open(1,  file_name, mode, &file_size, &handle)))
       {
           XDEBUG_LOW_REPORT_1(0u, "SAM_Open failed stat:%d", stat);
           return;
       }

       /* Write 1.5 cluster
            1. file size = 1.5 cluster size.
            2. allocated size = 2 clisters.
            3. Truncate the file to 1 + 1/4 cluster size.
       */
       if (SAM_OK == (stat = HandleTruncate(handle, (num_of_sectors_in_cluster + num_of_sectors_in_cluster/2), (num_of_sectors_in_cluster + num_of_sectors_in_cluster/4))))
    {
           /* Write 2 more clusters.
              1. file size = 3 clusters + 1/4th of the cluster size.
              2. allocated size = 4 clusters.
              3. Truncate the file to 1 + 1/4th of the cluster size.
           */
           if (SAM_OK != (stat = HandleTruncate(handle, num_of_sectors_in_cluster*2, (num_of_sectors_in_cluster + num_of_sectors_in_cluster/4))))
           {
               XDEBUG_LOW_REPORT_1(0u, "HandleTruncate failed stat:%d", stat);
           }
      }
      else
      {
          XDEBUG_LOW_REPORT_1(0u, "HandleTruncate failed stat:%d", stat);
      }

      for (idx = 0; idx < 2*num_of_sectors_in_cluster; idx++)
      {
          memset(VOD_DLD_ALIGN_UP_4K(&test_buffer[0]), idx, 4096);
          if (SAM_OK != (stat = SAM_Write(1, handle, VOD_DLD_ALIGN_UP_4K(&test_buffer[0]), 4096, &bytes_written)))
          {
              XDEBUG_LOW_REPORT_1(0u, "SAM_Write failed stat:%d", stat);
              break;
          }
      }

      XI64SetLong(&new_size, 0, (((num_of_sectors_in_cluster*3) + num_of_sectors_in_cluster/4) * 4096));
      if (SAM_OK != (stat = SAM_GetSize(1, handle, &file_size)))
      {
          XDEBUG_LOW_REPORT_1(0u, "SAM_GetSize failed stat:%d", stat);
      }
      else if (!XI64Equal(&file_size, &new_size))
      {
          XDEBUG_LOW_REPORT_0(0u, " file size is not same as truncate size...!!");
          stat = SAM_ERROR;
      }

      if (SAM_OK != SAM_Close(1, handle))
      {
          XDEBUG_LOW_REPORT_0(0u, " SAM_Close failed...!!");
      }

      if (SAM_OK != SAM_Delete(1, file_name))
      {
          XDEBUG_LOW_REPORT_0(0u, " SAM_Delete failed...!!");
      }

      if (SAM_OK != stat)
      {
          XDEBUG_LOW_REPORT_0(0u, " failed...!!");
      }
      else
      {
          XDEBUG_LOW_REPORT_0(0u, " passed...!!");
      }
}

/* 1. Write 1.5 clusters
     2. file size = 1.5 cluster size.
     3. allocated size = 2 clusters.
     4. Truncate the file 1/4 cluster size.
     5. Allocated clusters = 1 and file size is changed to 1/4 of the cluster size.
     6. write 2 more clusters
     7. file size = 2 clusters + 1/4th of the cluster size.
     8. allocated size = 4 clusters.
     9. Truncate the file to 1/4 of the cluster size.
     10. Allocated clusters = 1 and file size is changed to 1/4 of the cluster size.
*/
static void SamTruncateTestCase3(void)
{
       SAM_STATUS       stat;
       XCHAR              file_name[] = {"A:\\TEST\\SUBSDAT.STR"};
       XLONG                 mode;
       XLONG              handle;
       XLONG                 bytes_written;
       XI64                    file_size;
       XI64                    new_size;
       int                        idx = 0;
       const int num_of_sectors_in_cluster = 376;

       XDEBUG_DEFINE_FUNC(SamTruncateTestCase3)

       mode = SAM_MODE_WRITE | SAM_MODE_CREATE | SAM_MODE_RDWR | SAM_MODE_VFS;

       if (SAM_OK != (stat = SAM_Open(1,  file_name, mode, &file_size, &handle)))
       {
           XDEBUG_LOW_REPORT_1(0u, "SAM_Open failed stat:%d", stat);
           return;
       }

       /* Write 1.5 cluster.
           1. file size = 1.5 cluster size.
           2. allocated size = 2 clisters.
           3. Truncate the file to 1/4 of the cluster size.
       */
       if (SAM_OK == (stat = HandleTruncate(handle, ((num_of_sectors_in_cluster/2) + num_of_sectors_in_cluster), num_of_sectors_in_cluster/4)))
    {
          /* Write 2 clusters + 1/4 of the cluster size.
              1. file size = 2 clusters + 1/4th of the cluster size.
              2. allocated size = 4 clusters.
              3. Truncate the file to 1/4 of the cluster size.
          */
          if (SAM_OK != (stat = HandleTruncate(handle, num_of_sectors_in_cluster*2, num_of_sectors_in_cluster/4)))
          {
               XDEBUG_LOW_REPORT_1(0u, "HandleTruncate failed stat:%d", stat);
          }
      }
      else
      {
           XDEBUG_LOW_REPORT_1(0u, "HandleTruncate failed stat:%d", stat);
      }

      for (idx = 0; idx < 2*num_of_sectors_in_cluster; idx++)
      {
          memset(VOD_DLD_ALIGN_UP_4K(&test_buffer[0]), idx, 4096);
          if (SAM_OK != (stat = SAM_Write(1, handle, VOD_DLD_ALIGN_UP_4K(&test_buffer[0]), 4096, &bytes_written)))
          {
              XDEBUG_LOW_REPORT_1(0u, "SAM_Write failed stat:%d", stat);
              break;
          }
      }

      XI64SetLong(&new_size, 0, (((num_of_sectors_in_cluster*2) + num_of_sectors_in_cluster/4) * 4096));
      if (SAM_OK != (stat = SAM_GetSize(1, handle, &file_size)))
      {
          XDEBUG_LOW_REPORT_1(0u, "SAM_GetSize failed stat:%d", stat);
      }
      else if (!XI64Equal(&file_size, &new_size))
      {
          XDEBUG_LOW_REPORT_0(0u, "file size is not same as truncate size");
          stat = SAM_ERROR;
      }

      if (SAM_OK != SAM_Close(1, handle))
      {
          XDEBUG_LOW_REPORT_0(0u, "SAM_Close failed...!!");
      }

      if (SAM_OK != SAM_Delete(1, file_name))
      {
          XDEBUG_LOW_REPORT_0(0u, "SAM_Delete failed...!!");
      }

      if (SAM_OK != stat)
      {
          XDEBUG_LOW_REPORT_0(0u, " failed...!!");
      }
      else
      {
          XDEBUG_LOW_REPORT_0(0u, " passed...!!");
      }
}

/* 1. Write 2.5 clusters
     2. file size = 2.5 cluster size.
     3. allocated size = 4 clisters.
     4. Truncate the file 1/4 cluster size.
     5. Allocated clusters = 1 and file size is changed to 1/4 of the cluster size.
     6. write 2 more clusters
     7. file size = 2 clusters + 1/4th of the cluster size.
     8. allocated size = 3 clusters.
     9. Truncate the file to 1/4 of the cluster size.
     10. Allocated clusters = 1 and file size is changed to 1/4 of the cluster size.
*/
static void SamTruncateTestCase4(void)
{
       SAM_STATUS         stat;
       XCHAR              file_name[] = {"A:\\TEST\\VIDEODAT.STR"};
       XLONG                 mode;
       XLONG              handle;
       XLONG                 bytes_written;
       XI64                    file_size;
       XI64                    new_size;
       int                        idx = 0;
       const int num_of_sectors_in_cluster = 376;

       XDEBUG_DEFINE_FUNC(SamTruncateTestCase4)


       mode = SAM_MODE_WRITE | SAM_MODE_CREATE | SAM_MODE_RDWR | SAM_MODE_VFS;

       if (SAM_OK != (stat = SAM_Open(1,  file_name, mode, &file_size, &handle)))
       {
           XDEBUG_LOW_REPORT_1(0u, "SAM_Open failed stat:%d", stat);
           return;
       }

       /* Write 2.5 cluster.
           1. file size = 2.5 cluster size.
           2. allocated size = 4 clusters.
           3. Truncate the file to 1/4 of the cluster size.
       */
       if (SAM_OK == (stat = HandleTruncate(handle, ((num_of_sectors_in_cluster/2) + 2*num_of_sectors_in_cluster), num_of_sectors_in_cluster/4)))
    {
          /* Write 2 clusters + 1/4 of the cluster size.
              1. file size = 2 clusters + 1/4th of the cluster size.
              2. allocated size = 3 clusters.
              3. Truncate the file to 1/4 of the cluster size.
          */
          if (SAM_OK != (stat = HandleTruncate(handle, num_of_sectors_in_cluster*2, num_of_sectors_in_cluster/4)))
          {
               XDEBUG_LOW_REPORT_1(0u, "HandleTruncate failed stat:%d", stat);
          }
      }
      else
      {
           XDEBUG_LOW_REPORT_1(0u, "HandleTruncate failed stat:%d", stat);
      }

      for (idx = 0; idx < 2*num_of_sectors_in_cluster; idx++)
      {
          memset(VOD_DLD_ALIGN_UP_4K(&test_buffer[0]), idx, 4096);
          if (SAM_OK != (stat = SAM_Write(1, handle, VOD_DLD_ALIGN_UP_4K(&test_buffer[0]), 4096, &bytes_written)))
          {
              XDEBUG_LOW_REPORT_1(0u, "SAM_Write failed stat:%d", stat);
              break;
          }
      }

      XI64SetLong(&new_size, 0, (((num_of_sectors_in_cluster*2) + num_of_sectors_in_cluster/4) * 4096));
      if (SAM_OK != (stat = SAM_GetSize(1, handle, &file_size)))
      {
          XDEBUG_LOW_REPORT_1(0u, "SAM_GetSize failed stat:%d", stat);
      }
      else if (!XI64Equal(&file_size, &new_size))
      {
          XDEBUG_LOW_REPORT_0(0u, "File size is not same as truncate size");
          stat = SAM_ERROR;
      }

      if (SAM_OK != SAM_Close(1, handle))
      {
          XDEBUG_LOW_REPORT_0(0u, "SAM_Close failed...!!");
      }

      if (SAM_OK != SAM_Delete(1, file_name))
      {
          XDEBUG_LOW_REPORT_0(0u, "SAM_Delete failed...!!");
      }

      if (SAM_OK != stat)
      {
          XDEBUG_LOW_REPORT_0(0u, "failed...!!");
      }
      else
      {
          XDEBUG_LOW_REPORT_0(0u, "passed...!!");
      }
}


void SAM_TruncateTestCase(void)
{
    XDEBUG_DEFINE_FUNC(SAM_TruncateTestCase)

    /* Create TEST directory */
    if (SAM_OK == SAM_MkDir(1, (XCHAR*)"A:\\TEST"))
    {
        SamTruncateTestCase1();
        SamTruncateTestCase2();
        SamTruncateTestCase3();
        SamTruncateTestCase4();

        /* Delete TEST directory */
        (void)SAM_RmDir(1, (XCHAR*)"A:\\TEST");
    }
    else
    {
          XDEBUG_LOW_REPORT_0(0u, "SAM_MkDir(A:\TEST) failed...!!");
    }
}

#endif


PRVFUNC void NotifyCBfunction(XLONG event, void *payload)
{

    XLONG i = 0;
    for(i=0; i <= MAX_CLIENTS_SUPPORTED ; i++)
    {
        if( (INVALID_CLIENT_ID != sam_register_client_list[i].client_id) && (sam_register_client_list[i].events & event))
        {
            sam_register_client_list[i].callbackfunction(event,payload);

        }
    }
}


XLONG SAM_SetDevicePowerState(void)
{
    XDEBUG_DEFINE_FUNC(SAM_SetDevicePowerState)

    XULONG samDevHandle;
    XLONG status = SAM_ERROR;

    samDevHandle =  GetSamDevmanHandle();

    if( XDEVMAN_ILLEGAL_HANDLE != samDevHandle  )
    {

        status = SetDevPowerState(samDevHandle,XTRUE);
        if ( 0 !=  status )
        {
            XDEBUG_LOW_REPORT_1(0u,"SetDevPowerState failed:%d",status );
        }
    }
    else
    {
        XDEBUG_LOW_REPORT_1(0u,"Invalid Deviceman handle:%d",samDevHandle);
        status = SAM_ERROR;

    }

    return status;
}

PUBFUNC SAM_STATUS SAM_GetDirSizeRecursive(_in_ XLONG client_id,_in_  XCHAR * directory_name, _out_ XI64 * dir_size)
{
    XDEBUG_DEFINE_FUNC(SAM_GetDirSizeRecursive)

    SAM_STATUS              return_status;
    SAM_FILE_SYSTEM_OBJECT  *fileObj;
    XLONG                   fs_index;

    return_status = SAM_ERROR;

    CHECK_SAM_INIT("SAM_GetDirSizeRecursive")

    CHECK_SAM_VALID_CLIENT(client_id)


    if(client_master[client_id-1].clientClass == SAM_PVR_CLIENT)
    {
        fs_index    = GetFSIndexFromPath( directory_name );
        fileObj     = GetFileObject ( fs_index);
        if (  ( NULL != fileObj  )&&(  XTRUE == fileObj -> IsInitialised ) )
        {
            /*TODO:Need check the return type */

            return_status  = fileObj->fsgetdirsizerecursive( directory_name,dir_size );

            if ( -1 == return_status  )
            {
                return_status  = SAM_ERROR;
            }
        }
        else
        {
            return_status = SAM_NOT_INITIALISED;
        }
    }
    return return_status;
}

#ifdef ENABLE_MIGRATION_OF_FUSION_TO_IVP
PUBFUNC XLONG GetFusionFullFileName(_in_ XCHAR * file_name,_out_ XCHAR * full_file_name)
{
    XDEBUG_DEFINE_FUNC(GetFusionFullFileName)

    XLONG status = SAM_ERROR;
    int str_operation_ret_status = SAM_OK;

    if(SAM_OK != (status = (strcpy_s(full_file_name, SAM_TEMP_STRING_LENGTH_16B,
                (const char *)FUSION_FSN_DATA_ROOT))))
    {
        XDEBUG_LOW_REPORT_0(0u,"string copy failed \n");
    }
    else if(SAM_OK != (status = (strncat_s(full_file_name,MAX_FUSION_DB_PATH_LENGTH,
                (const char *)BACKSLASH_DELIMITER,SAM_TEMP_STRING_LENGTH_1B))))
    {
        XDEBUG_LOW_REPORT_0(0u,"string concatenation failed \n");
    }
    else
    {
        status = SAM_OK;
    }

    if(status == SAM_OK)
    {
        if((SAM_OK == strcmp_s((const char*)file_name, SAM_TEMP_STRING_LENGTH_16B, (const char*)BACKUP_PCAT_DB_NAME, &str_operation_ret_status)
                && (!str_operation_ret_status))
            || (SAM_OK == strcmp_s((const char*)file_name, SAM_TEMP_STRING_LENGTH_16B, (const char*)BACKUP_MFS_DB_NAME, &str_operation_ret_status)
                && (!str_operation_ret_status)))
        {
            if(SAM_OK != (status = (strncat_s(full_file_name,MAX_FUSION_DB_PATH_LENGTH,
                        (const char *)FUSION_BACKUP_FOLDER,SAM_TEMP_STRING_LENGTH_16B))))
            {
                XDEBUG_LOW_REPORT_0(0u,"string concatenation failed \n");
            }
            else if(SAM_OK != (status = (strncat_s(full_file_name,MAX_FUSION_DB_PATH_LENGTH,
                        (const char *)BACKSLASH_DELIMITER,SAM_TEMP_STRING_LENGTH_1B))))
            {
                XDEBUG_LOW_REPORT_0(0u,"string concatenation failed \n");
            }
            else
            {
                status = SAM_OK;
            }
        }
    }

    if(status == SAM_OK)
    {
        if(SAM_OK != (status = (strncat_s(full_file_name,MAX_FUSION_DB_PATH_LENGTH,(const char *)file_name,
                                    strnlen_s((const char*)file_name,SAM_TEMP_STRING_LENGTH_16B)))))
        {
            XDEBUG_LOW_REPORT_0(0u,"string concatenation failed \n");
        }
        else
        {
            status = SAM_OK;
        }
    }

    XDEBUG_LOW_REPORT_2(0u,"full_file_name:%s status:%d\n",full_file_name,status);
    return status;
}

PRVFUNC XLONG HandleFusionFileOpen(_in_ XLONG client_id,
                                   _in_ XCHAR * file_name,
                                   _in_  XLONG flags,
                                   _out_ XI64 * pfileSize,
                                   _out_ XLONG * sam_handle)
{
    XDEBUG_DEFINE_FUNC(HandleFusionFileOpen)
    XLONG               status = SAM_ERROR;
    XCHAR               path[200] = "\0";
    XLONG               session_handle,open_file_handle;
    SAM_OPEN_SESSION *  session;
    XI64                filesize,fileoffset,filePos;

    if(SamGetSession(&session,&session_handle,client_id))
    {
        XDEBUG_LOW_REPORT_0(0u,"No Free sessions ");
        status = SAM_NO_FREE_SESSIONS;
    }
    else if(GetFusionFullFileName(file_name,path))
    {
        XDEBUG_LOW_REPORT_0(0u,"Getting file path failed ");
        SamReleaseSession(session_handle);
    }
    else
    {
        XDEBUG_LOW_REPORT_1(0u,"path [%s] ",path);
        status = SamXtvfsOpen(path,flags|XFS_MODE_DFS,&filesize,&open_file_handle);
        if(status)
        {
            XDEBUG_LOW_REPORT_0(0u,"SamXtvfsOpen failed ");
            SamReleaseSession(session_handle);
        }
        else
        {
            session->flags = flags;
            XI64SetLong(&filePos,0,0);
            status = SamXtvfsGetSize(open_file_handle, &filesize);
            if(status)
            {
                XDEBUG_LOW_REPORT_1(0u,"SamXtvfsGetSize failed with status = %ld",status);
            }
            SamSetSessionFileSize(session_handle, filesize);
            * pfileSize = filesize;
            XI64SetLong(&filePos,0,0);
            SamSetSessionFilePosition(session_handle,filePos);
            SamSetSessionFileHandle(session_handle, open_file_handle,0);
            XI64SetLong(&fileoffset,0,0);
            SamSetSessionFileOffset(session_handle,fileoffset);
            XI64SetLong(&(session->add_offset), 0,0);
            XI64SetLong(&(session->curr_offset), 0,0);
            SamSetSessionFolderName(session_handle,FUSION_FSN_DATA_ROOT);
            *sam_handle = session_handle;
        }
    }
    XDEBUG_LOW_REPORT_2(0u,"status = %ld session_handle = %ld",status,session_handle);
    return status;
}
#endif

/*In Live mode*/
#ifndef SAM_CUNIT_SUPPORT

PRVFUNC XLONG LoadSAMconfigurationFile(void)
{
    XDEBUG_DEFINE_FUNC(LoadSAMconfigurationFile)


    XCHAR                   sectionname[32] = "\0";
    SYSTEMCONFIG_HANDLE     config_handle   =   SYSTEMCONFIG_HANDLE_INVALID;
    XLONG                   status          =   SAM_ERROR,
                            ClientCount;

    XDEBUG_LOW_REPORT_0(0u,"PRABHA File OPen");

    status = SYSTEMCONFIG_OpenFile(SAM_CONFIG_FILE,&config_handle);

    if (!SYSTEM_STATUS_IS_OK(status))
    {
        XDEBUG_LOW_REPORT_1(0u,"CFG File open failed %x",status);
    }
    else if( SYSTEMCONFIG_GetIntegerValue(config_handle,
        (const char *)"CLIENT_CONFIG", /*Section Nmae*/
        "allocated_method",/*Prefix name*/
        (uint32_t*)&SamQuotaConfiguration.allocate_method) != SYSTEMCONFIG_STATUS_OK)
    {
        XDEBUG_LOW_REPORT_0(0u,"CFG File read[allocated_method] failed");
    }

    else if( SYSTEMCONFIG_GetIntegerValue(config_handle,
        (const char *)"CLIENT_CONFIG", /*Section Nmae*/
        "no_of_clients_supported",/*Prefix name*/
        (uint32_t*)&SamQuotaConfiguration.supported_clients) != SYSTEMCONFIG_STATUS_OK)
    {
            XDEBUG_LOW_REPORT_0(0u,"CFG File read[no_of_clients_supported] failed");
    }

    else if( SYSTEMCONFIG_GetIntegerValue(config_handle,
        (const char *)"CLIENT_CONFIG", /*Section Nmae*/
        "quota_type",/*Prefix name*/
        (uint32_t*)&SamQuotaConfiguration.quota_type) != SYSTEMCONFIG_STATUS_OK)
    {
        XDEBUG_LOW_REPORT_0(0u,"CFG File read[no_of_clients_supported] failed");
    }
    else if( SYSTEMCONFIG_GetIntegerValue(config_handle,
        (const char *)"CLIENT_CONFIG", /*Section Nmae*/
        "quota_percent",/*Prefix name*/
        (uint32_t*)&SamQuotaConfiguration.quota_percent) != SYSTEMCONFIG_STATUS_OK)
    {
        XDEBUG_LOW_REPORT_0(0u,"CFG File read[no_of_clients_supported] failed");
    }
    else
    {
        XDEBUG_LOW_REPORT_0(0u,"PRABHA File OPen in mIDdle");


        if ( ( SamQuotaConfiguration.supported_clients > 0 ) &&( MAX_CLIENTS >= SamQuotaConfiguration.supported_clients ))
        {
            for( ClientCount = 0;ClientCount< SamQuotaConfiguration.supported_clients;ClientCount++)
            {
                sprintf(sectionname,"CLIENT_%d",(ClientCount+1));

                status = SamClientInfoInit(config_handle,sectionname,ClientCount);

                if( SAM_OK != status )
                {
                    XDEBUG_LOW_REPORT_1(0u,"SamClientInfoInit failed %s",status);
                            break;
                }
            }
        }
        else
        {
            XDEBUG_LOW_REPORT_1(0u,"Invalid clients/MAX clients  supported",SamQuotaConfiguration.supported_clients);
        }
    }
    return status;
}


PRVFUNC XLONG SamClientInfoInit(SYSTEMCONFIG_HANDLE config_handle,XCHAR*sectionname,XLONG client)
{
    XDEBUG_DEFINE_FUNC(SamClientInfoInit)

    XLONG status =SAM_ERROR;


    if( SYSTEMCONFIG_GetIntegerValue(config_handle,sectionname, "clientid",(uint32_t*)&client_master[client].clientid) == SYSTEMCONFIG_STATUS_OK)
                        {
        if( SYSTEMCONFIG_GetIntegerValue(config_handle,sectionname,"priority",(uint32_t*)&client_master[client].priority) == SYSTEMCONFIG_STATUS_OK)
        {
            if( SYSTEMCONFIG_GetIntegerValue(config_handle,sectionname,"clientClass",(uint32_t*)&client_master[client].clientClass) == SYSTEMCONFIG_STATUS_OK)
            {
                if( SYSTEMCONFIG_GetIntegerValue(config_handle,sectionname,"quota_allocated",(uint32_t*)&client_master[client].quota_allocated) == SYSTEMCONFIG_STATUS_OK)
                {
                    if( SYSTEMCONFIG_GetIntegerValue(config_handle,sectionname,"additional_quota_allocated",(uint32_t*)&client_master[client].additional_quota_allocated) == SYSTEMCONFIG_STATUS_OK)
                    {
                        if( SYSTEMCONFIG_GetIntegerValue(config_handle,sectionname,"client_filesystem",(uint32_t*)&client_master[client].client_filesystem) == SYSTEMCONFIG_STATUS_OK)
                        {
                            status = SAM_OK;
                        }
                    }
                }
            }
        }
    }

    if( status )
    {
        XDEBUG_LOW_REPORT_1(0u,"SamClientInfoInit failed %s",status);
    }
    return status;
}

#endif
PRVFUNC XLONG InitializeQuotaInfo()
{
    XLONG quota_type,status;

    XDEBUG_DEFINE_FUNC(InitializeQuotaInfo)

    quota_type= SamQuotaConfiguration.quota_type;

    if( quota_type & XTVFS_QUOTA)
    {
        /*Initialze XTVFS quota list*/
        GetSamPartitionSize( XTVFS_PARTITION,SamQuotaConfiguration.quota_percent );
    }
    if( quota_type & EXT2_QUOTA)
    {
        /*Initialze EXT2 quota list*/
        GetSamPartitionSize( EXT2_PARTITION,SamQuotaConfiguration.quota_percent );
    }
#ifdef XTVSER_FEATURE_USE_TMPFS
    if( quota_type & TMPFS_QUOTA)
    {
        /*Initialze EXT2 quota list*/
        GetSamPartitionSize( TMPFS_PARTITION,SamQuotaConfiguration.quota_percent );
    }
#endif
#ifndef XTVSER_ENABLE_ANDROID_PLATFORM

    status = CalculateQuotaSize()
    ;
#endif

    return status;
}


PRVFUNC XLONG CalculateQuotaSize()
{
    XDEBUG_DEFINE_FUNC(CalculateQuotaSize)

    XLONG ClientCount;
    XLONG status;

    for( ClientCount = 0;ClientCount< SamQuotaConfiguration.supported_clients;ClientCount++)
    {
        if ( BASED_ON_PERCENTAGE  == SamQuotaConfiguration.allocate_method )
        {
            status = CalculateClientQuotaSizeByPercentage(ClientCount );
        }
        else if ( BASED_ON_CLUSTER == SamQuotaConfiguration.allocate_method )
        {
            status = CalculateClientQuotaSizeByCluster(ClientCount);
        }
    }

    status = CheckUserClientQuotaSize();

    return status;

}

PRVFUNC XLONG CheckUserClientQuotaSize(void)
{
    XDEBUG_DEFINE_FUNC(CheckUserClientQuotaSize)

    XLONG   loopCount,
            status = SAM_OK;
    XBOOL res;

    for (loopCount=0;loopCount<MAX_QUOTA_PARTITION;++loopCount )
    {
        res = CheckQuotaClientSupported(loopCount);

        if( res )
        {
            /*Check the user size meets the actual quota size*/
            if ( ( XI64GE(&SamqQuotaList[loopCount].MaxPatritionSize,&SamqQuotaList[loopCount].TotalUserQuoataAllocated))
                &&( XI64GE(&SamqQuotaList[loopCount].MaxPartitionAdditionalSize,&SamqQuotaList[loopCount].TotalUserAdditionalQuoataAllocated)))
            {
                XDEBUG_LOW_REPORT_1(0u,"TotalUserQuoataAllocated %s ",XI64ToChar(&SamqQuotaList[loopCount].TotalUserQuoataAllocated ));
                XDEBUG_LOW_REPORT_1(0u,"TotalUserAdditionalQuoataAllocated quota:%s",XI64ToChar(&SamqQuotaList[loopCount].TotalUserAdditionalQuoataAllocated ));
            }
            else
            {
                    XDEBUG_LOW_REPORT_1(0u,"MaxPatritionSize %ld",SamqQuotaList[loopCount].MaxPatritionSize);
                    XDEBUG_LOW_REPORT_1(0u,"MaxPartitionAdditionalSize %ld",SamqQuotaList[loopCount].MaxPartitionAdditionalSize);
                    XDEBUG_LOW_REPORT_1(0u,"TotalUserQuoataAllocated %s",XI64ToChar(&SamqQuotaList[loopCount].TotalUserQuoataAllocated ));
                    XDEBUG_LOW_REPORT_1(0u,"TotalUserAdditionalQuoataAllocated quota:%s",XI64ToChar(&SamqQuotaList[loopCount].TotalUserAdditionalQuoataAllocated));
                status = SAM_ERROR;
                break;
            }
        }
        else
        {
            XDEBUG_LOW_REPORT_0(0u,"QUOTA Not supported EXIT\n");
        }
    }

    return status;
}

PRVFUNC XBOOL CheckQuotaClientSupported(XLONG Partitiontype)
{

    XDEBUG_DEFINE_FUNC(CheckQuotaClientSupported)
    XBOOL IsSupported;

    switch (Partitiontype)
    {
        case XTVFS_PARTITION:
        {
            IsSupported = ( SamQuotaConfiguration.quota_type & XTVFS_QUOTA);
        }
            break;
        case EXT2_PARTITION:
        {
            IsSupported =( SamQuotaConfiguration.quota_type & EXT2_QUOTA);
        }
            break;
#ifdef XTVSER_FEATURE_USE_TMPFS
        case TMPFS_PARTITION:
        {
            IsSupported =( SamQuotaConfiguration.quota_type & TMPFS_QUOTA);
        }
            break;
#endif
        default:
        {
            IsSupported = XFALSE;
            XDEBUG_LOW_REPORT_1(0u,"*** Not supported:%d",Partitiontype);
        }
    }
    return IsSupported;
}

PRVFUNC XLONG CalculateClientQuotaSizeByPercentage( XLONG ClientNo )
{
    XDEBUG_DEFINE_FUNC(CalculateClientQuotaSizeByPercentage)

    XI64    Mask64,
            tempadditional64;
    XLONG   quotatype,
            SizeHigh,Count,
            SizeLow;

    XI64SetLong(&Mask64,0,100);
    XI64SetLong(&tempadditional64,0,0);

    quotatype = client_master[ClientNo].client_filesystem; /*It Contains Filesystem Info XTVFS_QUOTA or EXT2 QUOTA*/

    /*Calculate percentage*/
    XI64Mul(&client_master[ClientNo].max_quota_size,&SamqQuotaList[quotatype].MaxPatritionSize,&client_master[ClientNo].quota_allocated);
    XI64Div(&client_master[ClientNo].max_quota_size,
            &client_master[ClientNo].max_quota_size,
            &Mask64);

    if( 0 < client_master[ClientNo].additional_quota_allocated ) /*additional percent*/
    {
        XI64Mul(&tempadditional64,&SamqQuotaList[quotatype].MaxPartitionAdditionalSize,&client_master[ClientNo].additional_quota_allocated );
                                    XI64Div(&tempadditional64,&tempadditional64,&Mask64);
    }

    XDEBUG_LOW_REPORT_1(0u,"quota_size %s ",XI64ToChar(&client_master[ClientNo].max_quota_size));
                                XDEBUG_LOW_REPORT_1(0u,"Addlition quota:%s",XI64ToChar(&tempadditional64));

    /* store user quota nand additional quota separately for total clients usage*/
    XI64Add(&SamqQuotaList[quotatype].TotalUserQuoataAllocated,
            &SamqQuotaList[quotatype].TotalUserQuoataAllocated,
            &client_master[ClientNo].max_quota_size);

    XI64Add(&SamqQuotaList[quotatype].TotalUserAdditionalQuoataAllocated,
            &SamqQuotaList[quotatype].TotalUserAdditionalQuoataAllocated,
            &tempadditional64);

    /*Add max quota and addition quota */
    XI64Add(&client_master[ClientNo].max_quota_size,&client_master[ClientNo].max_quota_size,&tempadditional64);

    XDEBUG_LOW_REPORT_1(0u,"Before Aligned max_quota_size %s",XI64ToChar(&client_master[ClientNo].max_quota_size));
    XDEBUG_LOW_REPORT_1(0u,"Before Aligned Percent:%d",client_master[ClientNo].quota_allocated );

    XI64GetLong(&client_master[ClientNo].max_quota_size,&SizeHigh,&SizeLow);

                                Count  = SizeLow/clustersize;
                                SizeLow = Count * clustersize;

    XI64SetLong(&client_master[ClientNo].max_quota_size,SizeHigh,SizeLow);

    XDEBUG_LOW_REPORT_2(0u,"After Aligned max_quota_size %s Percent:%d",XI64ToChar(&client_master[ClientNo].max_quota_size),client_master[ClientNo].quota_allocated );

    return SAM_OK;

}

PRVFUNC XLONG CalculateClientQuotaSizeByCluster( XLONG ClientNo )
{

    XDEBUG_DEFINE_FUNC(CalculateClientQuotaSizeByCluster)

    XI64    SectorAlign64,
            tempadditional64;
    XLONG   quotatype;

    quotatype = client_master[ClientNo].client_filesystem;

    XI64SetLong(&SectorAlign64,0,32768);
    XI64SetLong(&tempadditional64,0,0);


    XI64SetLong(&tempadditional64,0,client_master[ClientNo].quota_allocated );

    XI64Mul(&client_master[ClientNo].max_quota_size,&tempadditional64,&SectorAlign64 );


    if( 0 < client_master[ClientNo].additional_quota_allocated ) /*additional percent*/
    {
        client_master[ClientNo].additional_quota_allocated = (client_master[ClientNo].additional_quota_allocated * 98 )/100;
    }

    XDEBUG_LOW_REPORT_1(0u,"Afteradditional_quota_allocated %d",client_master[ClientNo].additional_quota_allocated);

    XI64SetLong(&tempadditional64,0,client_master[ClientNo].additional_quota_allocated );
    XI64Mul(&tempadditional64,&tempadditional64,&SectorAlign64 );

    /* store user quota nand additional quota separately for total clients usage*/
    XI64Add(&SamqQuotaList[quotatype].TotalUserQuoataAllocated,
            &SamqQuotaList[quotatype].TotalUserQuoataAllocated,
            &client_master[ClientNo].max_quota_size);

    XI64Add(&SamqQuotaList[quotatype].TotalUserAdditionalQuoataAllocated,
            &SamqQuotaList[quotatype].TotalUserAdditionalQuoataAllocated,
            &tempadditional64);

    /*Add max quota and addition quota */
    XI64Add(&client_master[ClientNo].max_quota_size,&client_master[ClientNo].max_quota_size,&tempadditional64);


    XDEBUG_LOW_REPORT_1(0u,"TotalUserQuoataAllocated %s",XI64ToChar(&SamqQuotaList[quotatype].TotalUserQuoataAllocated));

    return SAM_OK;
}


/*This should be caled FS by FS */
PRVFUNC XLONG GetSamPartitionSize(SAM_QUOTA_PARTITION quotatype,XLONG QuotaPercent )
{
    XCHAR                   PartPath[SAM_DEVICE_PATH_LENGTH];
    XTVFSSpaceInfo          diskInfo;
    XDEVMAN_LOGICAL_DEVICE_HANDLE hDevmandHandle;
    XLONG                   pAadditionalConstSize;
    XLONG                   status          =   SAM_OK,
                            SizeHigh = 0;
    XULONG                  SizeLow = 0,
                            SizeInKB =0;
    XI64                    Mask64,
                            SamPtnSize,
                            additional64,
                            additionalMask;

    XDEBUG_DEFINE_FUNC(GetSamPartitionSize)

    XDEBUG_LOW_REPORT_1(0u,"quotatype %d",quotatype);
    status = SamGetDeviceInfo(PartPath,quotatype,&hDevmandHandle);

    if( SAM_OK == status )
    {
        XI64SetLong(&additional64,0,0);

        strcpy( SamqQuotaList[quotatype].mountPath,PartPath );


        if ( XTVFS_PARTITION == quotatype  )
    {
            XDEBUG_LOW_REPORT_1(0u," XTVFS_PARTITION %d",XTVFS_PARTITION);

        status = SamXtvfsGetDPtnSize(   PartPath,
                                        &diskInfo, /*Data Partition size*/
                                        &pAadditionalConstSize );/*Totaladditional size*/
        if  ( SAM_OK == status)
        {
            XI64GetLong(&diskInfo.disktotalspace,&SizeHigh,&SizeLow);

            XDEBUG_LOW_REPORT_3(0u,"GetMaxQuotaSize DiskSize low:%lu high:%d pAadditionalConstSize:%d",SizeLow,SizeHigh,pAadditionalConstSize);

            XI64SetLong(&Mask64,0,100);
            XI64SetLong(&additional64,0,pAadditionalConstSize);
            XI64SetLong(&additionalMask,0,980000);

            XI64Mul(&additional64,&additional64,&additionalMask);
                XI64Sub(&SamPtnSize,&diskInfo.disktotalspace,&additional64); /*Its in bytes*/

                XDEBUG_LOW_REPORT_1(0u,"SAM PARTITION SIZE%s",XI64ToChar(&SamPtnSize));
            }
            else
            {
                XDEBUG_LOW_REPORT_1(0u,"SamXtvfsGetDPtnSize failed %s",status);
            }
        }
        else if ( (EXT2_PARTITION == quotatype) || (TMPFS_PARTITION == quotatype))
        {
            status = XDEVMAN_GetDeviceSize( hDevmandHandle, &SizeInKB);

            XDEBUG_LOW_REPORT_1(0u,"EXT2 PATITION SIZE  %d\n",SizeInKB);

            if  ( SAM_OK == status)
            {
                /*There is no additional size support in ext2*/
                XI64SetLong(&additionalMask,0,1024);
                XI64SetLong(&Mask64,0,SizeInKB);

                XI64Mul(&SamPtnSize,&Mask64,&additionalMask); /*Its in bytes*/

                XDEBUG_LOW_REPORT_1(0u,"SAM PARTITION SIZE%s",XI64ToChar(&SamPtnSize));
            }
            else
            {
                XDEBUG_LOW_REPORT_1(0u,"SamXtvfsGetDPtnSize failed %d",status);
            }
        }

        if  ( SAM_OK == status)
        {
            QuotaPercent = QuotaPercent/10;

            /*Cofigure sam partition based on the user percentage*/
            XI64SetLong(&additionalMask,0,QuotaPercent);
            XI64Mul(&SamPtnSize,&SamPtnSize,&additionalMask); /*multiply 3*/

            XI64SetLong(&additionalMask,0,10);
            XI64Div(&SamPtnSize,&SamPtnSize,&additionalMask); /*div 10 => SAM partition size (30% of DATA partition)*/

            XI64Set(&SamqQuotaList[quotatype].MaxPatritionSize, &SamPtnSize);

            /*Additional size not supported in ext2*/
            XI64Set(&SamqQuotaList[quotatype].MaxPartitionAdditionalSize, &additional64);

            XDEBUG_LOW_REPORT_1(0u,"SAM PARTITION MAX SIZE %s\n",XI64ToChar(&SamqQuotaList[quotatype].MaxPatritionSize));


        }
    }
    else
    {
        XDEBUG_LOW_REPORT_1(0u,"SamGetDeviceInfo failed %d",status);
    }
    return status;
}

SAM_STATUS SAM_GetRecDuration (_in_ XLONG client_id, char *recName, unsigned long *recDuration)
{
    XI64           recDuration64;
    XSTATUS        stat;
    long           high;
    char           fullDirPath[FILENAMESIZE];
    unsigned long  start_time = XtvCurrentTime();
    XDEBUG_DEFINE_FUNC(XTVMA_GetRecDuration);

    CHECK_SAM_VALID_CLIENT(client_id)

    if(client_master[client_id-1].clientClass == SAM_PVR_CLIENT)
    {
        XDEBUG_LOW_REPORT_1 (0U,"Started, recName = %s\n",recName);
        *recDuration = 0;
        /* Translate the recording names to directory name */
        stat = GetRecDir (recName, fullDirPath);
        if (X_OK != stat) {
            XDEBUG_ERROR_1 (0U,"GetRecDir failed, recName = %s !!!!!\n",recName);
            return stat;
        }
#ifndef XTVSER_ENABLE_ANDROID_PLATFORM
        stat = MetaSrvGetDuration((META_FILE_DIR)fullDirPath, &recDuration64);
        if(stat != META_SUCCESS){
            XDEBUG_ERROR_2 (0U,"MetaSrvGetDuration failed, fullDirPath = %s, stat = %d !!!!!\n",fullDirPath,stat);
            return X_ERROR;
        }
#endif
        XI64GetLong(&recDuration64, &high, recDuration);
        if (high !=0)
            XDEBUG_WARNING_1 (0U,"Worng conversion from XI64 to unsigned long, high = %ld !!!\n",high);
        XDEBUG_LOW_REPORT_4 (0U,"Finished, recName = %s, recDuration64 = %s, recDuration = %lu, MD action time = %lu\n",
            recName, XI64ToChar(&recDuration64),*recDuration,XtvCurrentTime()-start_time);

    }
    return X_OK;
}

PRVFUNC void stringCopyWithSize(char * destination, const char * source, int size)
{
    strncpy (destination, source, size);
    if((size > 0) && (size <= (int)strlen(source))){
        destination[ size - 1 ] = '\0';
    }
}

PRVFUNC XSTATUS GetRecDir (char *recName, char *fullPath)
{
    XDEBUG_DEFINE_FUNC(GetRecDir);
    stringCopyWithSize(fullPath,recName,(int)(FILENAMESIZE/3));
    return X_OK;
}

PRVFUNC unsigned long XtvCurrentTime()
{
    return ( ((unsigned long) X_NDS_OS_Get_Time_In_Ticks() * 1000 )/ X_NDS_OS_Time_Tick_Per_Sec() );
}



