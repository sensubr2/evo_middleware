/*
    Copyright (c) NDS Limited 2006

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/

/******************************************************************************\
  \Include files
\******************************************************************************/
#include <string.h>
#include "mfs_low.h"
#include "mfs_low_internal.h"
#include "mfs_storage.h"
#include "mfs_algebra.h"
#include "msm_mfs_internal.h"
#include "mfs_common.h"
#include "meta_mfs.h"
#include "msm_dli_mfs.h"
#include "xtvfsapi.h"
#include "mfs_util.h"
#include "mfs_gc.h"

#include "porting.h"

/* Do not put any includes after #include "MFS_cunit_switch.h" */
#ifdef MFS_ENABLE_MOCK
#include "MFS_cunit_switch.h"
#endif

XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_MFS_LOW_FILE_ID, "MFS_LOW");

/******************************************************************************\
  \Constants
\******************************************************************************/

/* This is the maximum number of active session in session descriptor array. */
static uint32_t g_MaxOpenSessions;


typedef struct MFS_LOW_SESSION_DESCRIPTOR_
{
    XI64                                FSReqRangeStart;
    XI64                                FSReqRangeEnd;
    MFS_LOW_SESSION_HANDLE              sessionHandle;
    MFS_STORAGE_ENTITY_ID               entityId;      /* shrec or vfile Id (depends on session type */
    MFS_STORAGE_DB_CONTEXT_ID           dbConId; /* the DB context ID */
    MFS_LOW_FILE_NAME                   fileName;
    XUCHAR                              sessionClients; /*Bit mask of clients that open that session (MDI, XTVFS)*/

    /* Caching related data */
    XBOOL                               isResponseCacheValid;  /* Indicates if last returned values are valid */
    XBOOL                               isDbCacheValid;  /* Indicates if segment cache is valid */
    int                                 segNum;        /* cached num of elements in segments array */
    MFS_STORAGE_SHREC_SEGMENT_DATA      *segments;  /* cached segments */
    XI64                                startTime, endTime, startByte, endByte;  /* last returned values */
}MFS_LOW_SESSION_DESCRIPTOR;


#define REQUEST_MFS_LOW_SEMAPHORE(semStatus, sysStatus)                               \
        do                                                                            \
        {                                                                             \
            (semStatus) = NDS_OS_RequestSemaphore(mfs_low_semaphore);                 \
            if ((semStatus) != NDS_OS_STATUS_OK)                                      \
            {                                                                         \
                XDEBUG_ERR1_1("request semaphore failed with status=%d",(semStatus)); \
                (sysStatus) = MSM_MFS_STATUS_ERROR;                                   \
            }                                                                         \
        }while(0)

#define RELEASE_MFS_LOW_SEMAPHORE(semStatus)                                          \
    do                                                                                \
    {                                                                                 \
        if ((semStatus) == NDS_OS_STATUS_OK)                                          \
        {                                                                             \
            (semStatus) = NDS_OS_ReleaseSemaphore(mfs_low_semaphore);                 \
            if ((semStatus) != NDS_OS_STATUS_OK)                                      \
            {                                                                         \
                XDEBUG_ERR1_1("release semaphore failed with status=%d",(semStatus)); \
            }                                                                         \
        }                                                                             \
    }while(0)


/******************************************************************************\
 \LOCAL FUNCTION PROTOTYPES
\******************************************************************************/
static SYSTEM_STATUS MFSLO_GetSessionHandleByName(_in_ const MFS_LOW_FILE_NAME file_name,
                                                  _in_ MFS_LOW_FILE_TYPE file_type,
                                                  _out_ XBOOL* bIs_found,
                                                  _out_ MFS_LOW_SESSION_HANDLE* session_handle );

static SYSTEM_STATUS MFSLO_CloseSession(_in_ const MFS_LOW_SESSION_DESCRIPTOR*    pSessionDesc);

static SYSTEM_STATUS MFSLO_AllocateSessionDescriptor(_in_ const MFS_LOW_FILE_NAME file_name,
                                                     _out_ MFS_LOW_SESSION_DESCRIPTOR** ppSession_desc);

static SYSTEM_STATUS MFSLO_DeallocateSessionDescriptor(_in_ MFS_LOW_SESSION_HANDLE session_handle);

static SYSTEM_STATUS MFSLO_GetSessionDescByHandle(_in_ MFS_LOW_SESSION_HANDLE session_handle,
                                                  _out_ MFS_LOW_SESSION_DESCRIPTOR** ppSession_desc);

static SYSTEM_STATUS MFSLO_GetOrAssignSessionDescByHandle(_in_ MFS_LOW_SESSION_HANDLE session_handle,
                                                  _out_ MFS_LOW_SESSION_DESCRIPTOR** ppSession_desc);

static SYSTEM_STATUS MFSLO_GetSessionDescByFileId(_in_ MFS_STORAGE_DB_CONTEXT_ID            dbConId,
                                                  _in_ MFS_STORAGE_ENTITY_ID                entityId,
                                                  _out_ MFS_LOW_SESSION_DESCRIPTOR        **ppSession_desc);

static SYSTEM_STATUS MFSLO_GetSessionDescByName(_in_ const MFS_LOW_FILE_NAME file_name,
                                                _out_ MFS_LOW_SESSION_DESCRIPTOR** ppSession_desc);

static SYSTEM_STATUS MFSLO_InitDesc( MFS_LOW_SESSION_DESCRIPTOR *pSessionDesc);


static SYSTEM_STATUS MFSLO_UpdateSegmentCache(MFS_LOW_SESSION_DESCRIPTOR *session,
                                              MFS_STORAGE_ENTITY_ID shrecId);

static SYSTEM_STATUS MFSLO_GetBoundaries(MFS_LOW_SESSION_DESCRIPTOR *session,
                                         XI64                      positionBytes,
                                         XI64                    *pStartByte,
                                         XI64                    *pStartTime,
                                         XI64                    *pEndByte,
                                         XI64                    *pEndTime);


/******************************************************************************\
 \MODULE-LEVEL DATA
\******************************************************************************/

/* Array of session descriptors. */
static MFS_LOW_SESSION_DESCRIPTOR  *mfsLowDescArray;

/* Semaphore for global variables */
static void *mfs_low_semaphore;

/*Last allocated handle*/
static XULONG   LastUsedHandle;

static XBOOL    isInitialized = XFALSE;

#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)

/** @brief the strings of the different clients (for debugging only)
*/
static char *MFS_LOW_CLIENT_ID_STR[] =
{
    "INVALID",
    "MDI",
    "FS"
};

/** @brief the strings of the types of files (for debugging).
*/
static char *MFS_LOW_FILE_TYPE_STR[] =
{
    "INVALID",
    "SHREC",
    "VFILE",
    "DATA"
};
#endif


/******************************************************************************\
  \Functions bodies
\******************************************************************************/

/*----------------------------------------------------------------------------*\
  mfs_low.h functions
\*----------------------------------------------------------------------------*/


/*===========================================================================*/
SYSTEM_STATUS MFS_LOW_MGMT_OpenSession(const MFS_LOW_FILE_NAME  file_name,
                                       MFS_LOW_CLIENT_ID        client_id,
                                       MFS_LOW_SESSION_TYPE    *pSession_type,
                                       MFS_LOW_SESSION_HANDLE  *pSession_handle)
{
    SYSTEM_STATUS                       sysStatus = MSM_MFS_STATUS_OK;
    MFS_LOW_FILE_TYPE                   fileType = MFS_LOW_FILE_TYPE_INVALID;
    int                                 semStatus;
    XBOOL                               bIsfound = XFALSE;
    MFS_LOW_SESSION_DESCRIPTOR         *pSessionDesc;
    MFS_STORAGE_ENTITY_ID               shrecId;
    MFS_STORAGE_ENTITY_ID               entityId;
    MFS_STORAGE_DB_CONTEXT_ID           dbConId;
    MSM_MFS_INTERNAL_ENTITY_TYPE        entityType = MSM_MFS_INTERNAL_ENTITY_TYPE_INVALID;

    /* MR:  this is used to call MFS_High at the end of the function */
    XBOOL needToCall_EntityInUse = XFALSE;

    XDEBUG_DEFINE_FUNC_INFO("MFS_LOW_MGMT_OpenSession");

    XDEBUG_TRACE1_2("starting: file_name=%s, client=%s",
        file_name,  MFS_LOW_CLIENT_ID_STR[client_id]);

    REQUEST_MFS_LOW_SEMAPHORE(semStatus, sysStatus);

    /* Validate Parameters*/
    if ((NULL == pSession_handle) || (NULL == pSession_type))
    {
        sysStatus = MSM_MFS_STATUS_ERROR;
        XDEBUG_ERR2_0("NULL Pointer");
    }
    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
         /*if not shrec nor vfile don't open session*/
        sysStatus = MSM_MFS_INTERNAL_getIdAndFileTypeByName(file_name, &entityId, &dbConId, &shrecId, &fileType);
        XDEBUG_IF_ERROR_1(sysStatus, "MSM_MFS_INTERNAL_getIdAndFileTypeByName failed for name=%s", file_name);
    }
    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        if ((fileType != MFS_LOW_FILE_TYPE_SHREC) && (fileType != MFS_LOW_FILE_TYPE_VFILE))
        {
            XDEBUG_ERR1_0("file_name is not SHREC nor Vfile");
            sysStatus = MSM_MFS_STATUS_INVALID_NAME;
        }
        else
        {
            sysStatus = MFSLO_GetSessionHandleByName(file_name, fileType, &bIsfound, pSession_handle);
            XDEBUG_IF_ERROR_2(sysStatus, "MFSLO_GetSessionHandleByName failed for name=%s, fileType=%d", file_name, fileType);
        }
        XDEBUG_ERR1_1("fileType : %d",fileType);
        switch (fileType) /*set entity type based on the file type */
        {
        case MFS_LOW_FILE_TYPE_VFILE:
            entityType = MSM_MFS_INTERNAL_ENTITY_TYPE_VFILE;
            break;
        case MFS_LOW_FILE_TYPE_SHREC:
            entityType = MSM_MFS_INTERNAL_ENTITY_TYPE_SHREC;
            break;
        default:
            entityType = MSM_MFS_INTERNAL_ENTITY_TYPE_INVALID;
            break;
        }
    }
    XDEBUG_ERR1_1("sysStatus : %d",sysStatus);
    if ( SYSTEM_STATUS_IS_OK(sysStatus))
    {
        if (XFALSE == bIsfound)
        {
            /*Session Handle not found - allocate new session descriptor & vhandle*/
            sysStatus = MFSLO_AllocateSessionDescriptor(file_name, &pSessionDesc);
            XDEBUG_IF_ERROR_2(sysStatus, "MFSLO_AllocateSessionDescriptor failed for name=%s", file_name, fileType);

            if(SYSTEM_STATUS_IS_OK(sysStatus))
            {
                /*update the return parameter with the session Handle*/
                *pSession_handle = pSessionDesc->sessionHandle;

                /*update fileId and dbConId in the session descriptor*/
                pSessionDesc->entityId = entityId;
                pSessionDesc->dbConId = dbConId;

                /*notify mfs_storage that we start using the entity*/
                sysStatus = MFS_STORAGE_StartUsingEntity(dbConId, entityId, entityType);
                XDEBUG_IF_ERROR_2(sysStatus, "StartUsingEntity failed for name=%s (status=%d)", file_name, sysStatus);

                /* print vfile data*/
#ifdef MFS_DEBUG
                /* Get the vfile data and print it */
                if (fileType == MFS_LOW_FILE_TYPE_VFILE)
                {
                    SYSTEM_STATUS               tempStatus;
                    MFS_STORAGE_VFILE_DATA      vfileData;

                    tempStatus = MFS_STORAGE_GetVfileData(dbConId, entityId,&vfileData);
                    if (SYSTEM_STATUS_IS_OK(tempStatus))
                    {
                        tempStatus = MFS_STORAGE_PrintVfileDataHeader();
                        XDEBUG_IF_WARN_0(tempStatus, "MFS_STORAGE_PrintVfileDataHeader failed !");
                    }
                    if (SYSTEM_STATUS_IS_OK(tempStatus))
                    {
                        tempStatus = MFS_STORAGE_PrintVfileData(&vfileData);
                        XDEBUG_IF_WARN_1(tempStatus, "MFS_STORAGE_PrintVfileData failed for vfileId=%#x !", vfileData.vfileId);
                    }
                }
#endif /* MFS_DEBUG */
            }
        }
        else
        {
            sysStatus = MFSLO_GetSessionDescByHandle(*pSession_handle, &pSessionDesc);
            XDEBUG_IF_ERROR_1(sysStatus, "MFSLO_GetSessionDescByHandle failed for session=%d !", *pSession_handle);
        }

        if(SYSTEM_STATUS_IS_OK(sysStatus))
        {
            /*set client flag in the decriptor*/
            pSessionDesc->sessionClients = ((pSessionDesc->sessionClients) | (XUCHAR)client_id);

            /* Mark that we need to call MSM_MFS_INTERNAL_entityInUse at the end */
            needToCall_EntityInUse = XTRUE;
        }
    }

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        if (fileType == MFS_LOW_FILE_TYPE_SHREC)
        {
            *pSession_type = MFS_LOW_SESSION_TYPE_RECORDING;
        }
        else
        {
            *pSession_type = MFS_LOW_SESSION_TYPE_PLAYBACK;
        }
    }
    XDEBUG_ERR1_2("pSession_type : %d,needToCall_EntityInUse: %d",*pSession_type,needToCall_EntityInUse);
    RELEASE_MFS_LOW_SEMAPHORE(semStatus);

#if 0
    if (needToCall_EntityInUse == XTRUE)
    {
        sysStatus = MSM_MFS_INTERNAL_entityInUse(pSessionDesc->dbConId, pSessionDesc->entityId, entityType);
        XDEBUG_IF_ERROR_2(sysStatus, "MSM_MFS_INTERNAL_entityInUse failed for entityId=%#x, dbConId=%d",
            pSessionDesc->entityId, pSessionDesc->dbConId);
    }
#else
    XDEBUG_ERR1_0("FUSION_MIGRATION: commented for now");
#endif

    return (sysStatus);
}



/*===========================================================================*/
SYSTEM_STATUS MFS_LOW_MGMT_CloseSession(MFS_LOW_SESSION_HANDLE     session_handle,
                                        MFS_LOW_CLIENT_ID          client_id)
{
    SYSTEM_STATUS                        sysStatus = MSM_MFS_STATUS_OK;
    int                                  semStatus;
    MFS_LOW_SESSION_DESCRIPTOR          *pSessionDescriptor;
    MFS_STORAGE_ENTITY_ID                entityId = 0U;
    MFS_STORAGE_DB_CONTEXT_ID            dbConId = 0;
    MSM_MFS_INTERNAL_ENTITY_TYPE         entityType = MSM_MFS_INTERNAL_ENTITY_TYPE_INVALID;

    /* MR:  this is used to call MFS_High at the end of the function */
    XBOOL                           needToCall_releaseUseEntity = XFALSE;

    XDEBUG_DEFINE_FUNC_INFO("MFS_LOW_MGMT_CloseSession");
    XDEBUG_TRACE1_2("Starting with session_handle=%d, client=%s ", session_handle, MFS_LOW_CLIENT_ID_STR[client_id]);

    REQUEST_MFS_LOW_SEMAPHORE(semStatus, sysStatus);

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSLO_GetSessionDescByHandle(session_handle, &pSessionDescriptor);
        XDEBUG_IF_ERROR_1(sysStatus, "MFSLO_GetSessionDescByHandle failed for sessionHandle=%d", session_handle);
    }

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        pSessionDescriptor->sessionClients = pSessionDescriptor->sessionClients ^ (XUCHAR)client_id; /*this will remove only the relevant client*/
        XDEBUG_TRACE2_1("client removed remain client in session=%#x", pSessionDescriptor->sessionClients);

        if ((XUCHAR)MFS_LOW_CLIENT_ID_INVALID == pSessionDescriptor->sessionClients)
        {

            needToCall_releaseUseEntity = XTRUE;

            entityId = pSessionDescriptor->entityId;
            dbConId = pSessionDescriptor->dbConId;

            sysStatus = MFSLO_CloseSession((const MFS_LOW_SESSION_DESCRIPTOR *)pSessionDescriptor);
            XDEBUG_IF_ERROR_2(sysStatus, "MFSLO_CloseSession failed for sessionHandle=%d, dbConId=%d",
                    session_handle, pSessionDescriptor->dbConId);
        }
    }

    RELEASE_MFS_LOW_SEMAPHORE(semStatus);

#if 0
    if (needToCall_releaseUseEntity == XTRUE)
    {
        /* get shrec or vfile entity type based on the ID as it is not in the SESSION_DESCRIPTOR */
        sysStatus = MFS_STORAGE_GetEntityTypeById(entityId, &entityType);

        sysStatus = MSM_MFS_INTERNAL_releaseUseEntity(dbConId, entityId, entityType);
        XDEBUG_IF_WARN_2(sysStatus, "MSM_MFS_INTERNAL_releaseUseEntity failed for entityId=%#x, dbConId=%d",
            entityId, dbConId);
    }
#else
XDEBUG_ERR1_0("FUSION_MIGRATION: commented for now");
#endif

    return (sysStatus);
}


/*===========================================================================*/
SYSTEM_STATUS MFS_LOW_MGMT_Report_Running(SYSTEMLOCATOR_Handle   shrec_locator)
{
    SYSTEM_STATUS                        sysStatus = MSM_MFS_STATUS_OK;
    int                                  semStatus;
    MFS_STORAGE_ENTITY_ID                shrecId;
    MFS_LOW_SESSION_DESCRIPTOR          *pSessionDesc;
    MFS_STORAGE_DB_CONTEXT_ID            dbConId;
    XI64                                 invalid64;

    XDEBUG_DEFINE_FUNC_INFO("MFS_LOW_MGMT_Report_Running");
    XDEBUG_TRACE1_1(" starts for shrecLoc=%d", shrec_locator);

    REQUEST_MFS_LOW_SEMAPHORE(semStatus, sysStatus);

    sysStatus =  MFSUTIL_GetShrecIdByShrecLocator (shrec_locator, &shrecId);
    XDEBUG_IF_ERROR_1(sysStatus, "MFSUTIL_GetShrecIdByShrecLocator failed with shrec_locator=%d", shrec_locator);

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSUTIL_GetDbConIdByShrecLocator (shrec_locator, &dbConId);
        XDEBUG_IF_ERROR_1(sysStatus, "MFSUTIL_GetDbConIdByShrecLocator failed with shrec_locator=%d", shrec_locator);
    }

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        XDEBUG_TRACE1_2("starts for shrec ID: %d, dbConId=%d",shrecId, dbConId);
        sysStatus =  MFSLO_GetSessionDescByFileId(dbConId, shrecId, &pSessionDesc);
        XDEBUG_IF_ERROR_2(sysStatus, " MFSLO_GetSessionDescByFileId failed for shrecId=%#x, dbConId=%d",
            shrecId, dbConId);
    }

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        MFSUTIL_SetInvalid64(&invalid64);
        sysStatus = MFSUTIL_SetShrecEnd(dbConId, shrecId, &invalid64, &invalid64);
        XDEBUG_IF_ERROR_0(sysStatus, "MFSUTIL_SetShrecEnd failed");
    }

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSUTIL_SetShrecStatus(dbConId, shrecId, MFS_STORAGE_ENTITY_STATUS_RECORDING);
        XDEBUG_IF_ERROR_0(sysStatus, "MFSUTIL_SetShrecStatus(RECORDING) failed");
    }

    RELEASE_MFS_LOW_SEMAPHORE(semStatus);

    return (sysStatus);
}

/*===========================================================================*/
SYSTEM_STATUS  MFS_LOW_MGMT_Report_End (MFS_LOW_SESSION_HANDLE    session_handle,
                                        XI64                      endByte,
                                        XI64                      endTime)
{
    SYSTEM_STATUS                   sysStatus = MSM_MFS_STATUS_OK;
    XDEBUG_DEFINE_FUNC_INFO("MFS_LOW_MGMT_Report_End");
#if 0
    int                             semStatus = NDS_OS_STATUS_OK;
    META_STATUS                     metaStatus = META_SUCCESS;
    MFS_LOW_SESSION_DESCRIPTOR     *pSessionDesc;
    MFS_LOW_FILE_PATH               dirPath;
    MFS_LOW_POSITION                mdiCurPos;
#ifdef MFS_XDEBUG
    MFS_HEX64                       buff,buff2;
#endif
    XI64                           packetSize;
    XI64                           temp64;
    XBOOL                          saveMDIindex = XTRUE;
    MFS_STORAGE_ENTITY_ID          entityId     = MFS_STORAGE_ENTITY_ID_INVALID;
    MFS_STORAGE_DB_CONTEXT_ID      dbConId      = MFS_STORAGE_DB_CONTEXT_ID_INVALID;
    XBOOL                          curPosEqualsEndByte;
    XBOOL                          curPosEqualsZero;

    XDEBUG_DEFINE_FUNC_INFO("MFS_LOW_MGMT_Report_End");

    REQUEST_MFS_LOW_SEMAPHORE(semStatus, sysStatus);

    /* The packet size is hardcoded for the moment */
    XI64SetLong(&packetSize, 0, 188U);
    XI64SetLong(&temp64, 0, 0U);

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSLO_GetSessionDescByHandle(session_handle, &pSessionDesc);
        XDEBUG_IF_ERROR_1(sysStatus, "MFSLO_GetSessionDescByHandle failed for sessionHandle=%d", session_handle);
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        entityId = pSessionDesc->entityId;
        dbConId = pSessionDesc->dbConId;

        XDEBUG_TRACE1_4("sessionHandle=%d, shrecId=%#x, endByte=%s, endTime=%s",
            session_handle, entityId,
            MFS_UTIL_XI64ToChar(&endByte, buff),
            MFS_UTIL_XI64ToChar(&endTime, buff2));

        sysStatus = MFSUTIL_GetPfileDirByShrecId(dbConId, entityId, dirPath);
        XDEBUG_IF_ERROR_2(sysStatus, "MFSUTIL_GetPfileDirByShrecId failed for entityId=%#x, dbConId=%d",
            entityId, dbConId);
    }

    /* This is the fix of CQ143609.
       The semaphore has to be released before calling MDI
       (in the past it was done at the end of the function).
       The problem was that MS called in parallel MDI to perform
       a conversion and MFS to report the end.
       From his side MDI locked the context semaphore and
       called MFS LOW which tried to lock the MFS Low semaphore.
       From his side (report_end) MFS locked the MFS Low semaphore
       and called MDI which tried to lock the context semaphore.
   */
    pSessionDesc = NULL; /* Set NULL so it is not used outside lock */
    RELEASE_MFS_LOW_SEMAPHORE(semStatus);

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        metaStatus = MetaMfsGetCurrentRecordPosition((META_FILE_DIR)dirPath, saveMDIindex, &mdiCurPos.time64, &mdiCurPos.offset);

        if(metaStatus != META_SUCCESS)
        {
            XDEBUG_ERR2_1("Failed to get MDI current recording position for dir %s", dirPath);
            sysStatus = MSM_MFS_STATUS_ERROR;
        }
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        /* check that the offset that MDI returned is the same than the offset
           that MS passed in the call.
        */
        if (!XI64Equal(&mdiCurPos.time64, &endTime))
        {
                XDEBUG_ERR2_2("MDI end time is different than MS: mdiTime=%s, msTime=%s !",
                MFS_UTIL_XI64ToChar(&mdiCurPos.time64, buff),
                MFS_UTIL_XI64ToChar(&endTime, buff2));
        }

        /* The MS offset should be = to MDI offset + 1 packet,
           unless in the case that they report 0 (signal loss for example). */

        curPosEqualsEndByte = XI64Equal(&mdiCurPos.offset, &endByte);
        curPosEqualsZero    = XI64Equal0(&mdiCurPos.offset);

        if (curPosEqualsEndByte && curPosEqualsZero)
        {
                XDEBUG_WARN2_2("MS end offset and MDI end offseta are 0: mdiBytes=%s, msBytes=%s !",
                MFS_UTIL_XI64ToChar(&mdiCurPos.offset, buff),
                MFS_UTIL_XI64ToChar(&endByte, buff2));
        }
        else
        {
            XI64Add(&temp64, &mdiCurPos.offset, &packetSize);
            if (!XI64Equal(&temp64, &endByte))
            {
                XDEBUG_ERR2_2("MS end offset != MDI end offset + 1 packet: mdiBytes=%s, msBytes=%s !",
                    MFS_UTIL_XI64ToChar(&mdiCurPos.offset, buff),
                    MFS_UTIL_XI64ToChar(&endByte, buff2));
            }
        }

    }
    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSUTIL_SetShrecEnd(dbConId, entityId, &mdiCurPos.time64, &mdiCurPos.offset);
        XDEBUG_IF_ERROR_2(sysStatus, "MFSUTIL_SetShrecEnd failed, id=%#x, dbConId=%d", entityId, dbConId);
    }
#else
    XDEBUG_ERR1_1("FUSION MIGRATION: %s not supported\n",__func__);
#endif
    return (sysStatus);
}

/*===========================================================================*/
SYSTEM_STATUS  MFS_LOW_MGMT_Truncate  (SYSTEMLOCATOR_Handle      shrec_locator,
                                       XI64                      endByte,
                                       XI64                      endTime)
{
    SYSTEM_STATUS                         sysStatus;
    MFS_STORAGE_ENTITY_ID                 shrecId;
    MFS_STORAGE_DB_CONTEXT_ID             dbConId;
    MFS_STORAGE_SHREC_DATA                shrecData;
    XI64                                  shrecEndOffset;
    XI64                                  shrecEndTime;
    XI64                                  zero64;
    XBOOL                                 bContinueHandling = XTRUE;
    XBOOL                                 endByteGreaterZero;
    XBOOL                                 endTimeGreaterZero;
    XBOOL                                 endByteGreaterShrecEndOffset;
    XBOOL                                 endTimeGreaterShrecEndTime;
#ifdef MFS_XDEBUG
    MFS_HEX64                             buff, buff2, buff3, buff4;
#endif

    XDEBUG_DEFINE_FUNC_INFO("MFS_LOW_MGMT_Truncate");

    sysStatus = MFSUTIL_GetShrecIdByShrecLocator (shrec_locator,&shrecId);
    XDEBUG_IF_ERROR_0(sysStatus, "MFSUTIL_GetShrecIdByShrecLocator failed");

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSUTIL_GetDbConIdByShrecLocator (shrec_locator, &dbConId);
        XDEBUG_IF_ERROR_0(sysStatus, "MFSUTIL_GetDbConIdByShrecLocator failed");
    }

    /* check the case that the truncate point is before shrec start.
    In this case, mark the shrec fully truncated, print a warning
    since such a case should not happen and do nothing else.
    */
    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        XDEBUG_TRACE1_4("starting shrecId=%#x, dbConId=%d, byteOffset=%s, endTime=%s",
                shrecId, dbConId,
                MFS_UTIL_XI64ToChar(&endByte, buff),
                MFS_UTIL_XI64ToChar(&endTime, buff2));

        XI64SetLong(&zero64, 0, 0U);

        endByteGreaterZero = XI64GR(&endByte, &zero64);
        endTimeGreaterZero  = XI64GR(&endTime, &zero64);

        if (!endByteGreaterZero || !endTimeGreaterZero)
        {
            if (!endByteGreaterZero && !endTimeGreaterZero)
            {
                 XDEBUG_WARN1_3(" truncate point before shrec start: shrecId=%#x, endByte=%s, endTime=%s",
                    shrecId,
                    MFS_UTIL_XI64ToChar(&endByte, buff),
                    MFS_UTIL_XI64ToChar(&endTime, buff2));
            }
            else
            {
                XDEBUG_ERR2_3(" truncate offset and time doesn't match, one before shrec start: shrecId=%#x, endByte=%s, endTime=%s",
                    shrecId,
                    MFS_UTIL_XI64ToChar(&endByte, buff),
                    MFS_UTIL_XI64ToChar(&endTime, buff2));
            }

            sysStatus = MFSUTIL_SetShrecStatus(dbConId, shrecId, MFS_STORAGE_ENTITY_STATUS_FULLY_TRUNCATED);
            XDEBUG_IF_ERROR_0(sysStatus, "MFSUTIL_SetShrecStatus failed");

            sysStatus = MFS_STORAGE_SetStatusShrecVfiles (dbConId, shrecId, MFS_STORAGE_ENTITY_STATUS_FULLY_TRUNCATED);
            XDEBUG_IF_ERROR_1(sysStatus, " MFS_STORAGE_SetStatusShrecVfiles failed for shrecId %#x", shrecId);

            bContinueHandling = XFALSE;
        }
    }

    /* get the shrec end in order to check if it's greater than the truncate offset.
    If not this is an error.
    */
    if(SYSTEM_STATUS_IS_OK(sysStatus) && (bContinueHandling == XTRUE))
    {
        sysStatus = MFS_STORAGE_GetShrecData(dbConId, shrecId, &shrecData);
        XDEBUG_IF_ERROR_1(sysStatus, " MFS_STORAGE_GetShrecData failed for shrecId=%#x", shrecId);
    }
    if(SYSTEM_STATUS_IS_OK(sysStatus) && (bContinueHandling == XTRUE))
    {
        XI64Set(&shrecEndTime, &(shrecData.shrecMdiEndTime));
        XI64Set(&shrecEndOffset, &(shrecData.shrecMdiEndBytes));

        /* if the shrec end is really lower than the truncation point
        there is no need to truncate the shrec and so just print a warning
        and do nothing else.
        */
        endByteGreaterShrecEndOffset = XI64GE(&endByte, &shrecEndOffset);
        endTimeGreaterShrecEndTime   = XI64GE(&endTime, &shrecEndTime);

        if (endByteGreaterShrecEndOffset && endTimeGreaterShrecEndTime)
        {
            XDEBUG_WARN1_6("Truncation isn't needed (shrecId=%#x, dbConId=%d): endByte=%s, shrecEndOffset=%s, endTime=%s, shrecEndTime=%s",
                shrecId, dbConId,
                MFS_UTIL_XI64ToChar(&endByte, buff),
                MFS_UTIL_XI64ToChar(&shrecEndOffset, buff2),
                MFS_UTIL_XI64ToChar(&endTime, buff3),
                MFS_UTIL_XI64ToChar(&shrecEndTime, buff4));

            bContinueHandling = XFALSE;
        }
    }

    if(SYSTEM_STATUS_IS_OK(sysStatus) && (bContinueHandling == XTRUE))
    {
        sysStatus = MFSUTIL_TruncateShrec(dbConId, shrecId, endByte, endTime);
    }


    return (sysStatus);
}

/*===========================================================================*/
SYSTEM_STATUS  MFS_LOW_SRVS_GetPFile_Directory_ByName(const MFS_LOW_FILE_NAME file_name,
                                                      MFS_LOW_FILE_PATH       dir_path)
{
    SYSTEM_STATUS                           sysStatus = MSM_MFS_STATUS_OK;
    MFS_STORAGE_ENTITY_ID                   fileId;
    MFS_STORAGE_ENTITY_ID                   shrecId;
    MFS_STORAGE_DB_CONTEXT_ID               dbConId;
    MFS_LOW_FILE_TYPE                       fileType;

    XDEBUG_DEFINE_FUNC_INFO("MFS_LOW_SRVS_GetPFile_Directory_ByName");
    XDEBUG_TRACE1_1("starting file_name=%s", file_name);

    if (NULL == dir_path)
    {
        sysStatus = MSM_MFS_STATUS_ERROR;
        XDEBUG_ERR2_0("NULL Pointer");
    }

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MSM_MFS_INTERNAL_getIdAndFileTypeByName(file_name,&fileId, &dbConId, &shrecId, &fileType);

        if(!SYSTEM_STATUS_IS_OK(sysStatus))
        {
            sysStatus = MSM_MFS_STATUS_INVALID_NAME;
            XDEBUG_ERR2_1("MSM_MFS_INTERNAL_getIdAndFileTypeByName failed for fileName=%s", file_name);
        }

        else
        {
            if((fileType != MFS_LOW_FILE_TYPE_VFILE) && (fileType != MFS_LOW_FILE_TYPE_SHREC))
            {
                XDEBUG_ERR2_1("File is not vfile nor shrec fileType=%s", MFS_LOW_FILE_TYPE_STR[fileType]);
                sysStatus = MSM_MFS_STATUS_INVALID_NAME;
            }
        }
    }

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSUTIL_GetPfileDirByShrecId(dbConId, shrecId, dir_path);
        XDEBUG_IF_ERROR_1(sysStatus, "MFSUTIL_GetPfileDirByShrecId failed for shrecId=%#x", shrecId);
    }

    return (sysStatus);
}


/*===========================================================================*/
SYSTEM_STATUS  MFS_LOW_SRVS_GetPFile_Directory_ByHandle(MFS_LOW_SESSION_HANDLE   session_handle,
                                                        MFS_LOW_FILE_PATH        dir_path)
{
    SYSTEM_STATUS                   sysStatus = MSM_MFS_STATUS_OK;
    MFS_LOW_SESSION_DESCRIPTOR     *pSessionDesc;

    XDEBUG_DEFINE_FUNC_INFO("MFS_LOW_SRVS_GetPFile_Directory_ByHandle");
    XDEBUG_TRACE1_1("starting with session_handle=%d", session_handle);

    if (NULL == dir_path)
    {
        sysStatus = MSM_MFS_STATUS_ERROR;
        XDEBUG_ERR2_0("NULL Pointer");
    }
    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSLO_GetSessionDescByHandle(session_handle, &pSessionDesc);
        XDEBUG_IF_ERROR_1(sysStatus, "MFSLO_GetSessionDescByHandle failed for sessionHandle=%d", session_handle);
    }

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFS_LOW_SRVS_GetPFile_Directory_ByName(pSessionDesc->fileName, dir_path);
        XDEBUG_IF_ERROR_1(sysStatus, "MFS_LOW_SRVS_GetPFile_Directory_ByName failed for fileName=%s", pSessionDesc->fileName);
    }

    return (sysStatus);
}



/*===========================================================================*/
SYSTEM_STATUS  MFS_LOW_SRVS_GetPFile_StreamFile_ByName(const MFS_LOW_FILE_NAME file_name,
                                                       MFS_LOW_FILE_PATH       file_path)
{
    SYSTEM_STATUS                           sysStatus = MSM_MFS_STATUS_OK;
    MFS_STORAGE_ENTITY_ID                   fileId;
    MFS_STORAGE_ENTITY_ID                   shrecId;
    MFS_LOW_FILE_TYPE                       fileType;
    MFS_STORAGE_DB_CONTEXT_ID               dbConId;

    XDEBUG_DEFINE_FUNC_INFO("MFS_LOW_SRVS_GetPFile_StreamFile_ByName");
    XDEBUG_TRACE1_1("starting file_name=%s", file_name);

    if (NULL == file_path)
    {
        sysStatus = MSM_MFS_STATUS_ERROR;
        XDEBUG_ERR2_0("NULL Pointer");
    }

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MSM_MFS_INTERNAL_getIdAndFileTypeByName(file_name,&fileId, &dbConId, &shrecId, &fileType);

        if(!SYSTEM_STATUS_IS_OK(sysStatus))
        {
            XDEBUG_ERR2_1("MSM_MFS_INTERNAL_getIdAndFileTypeByName failed for fileName=%s", file_name);
            sysStatus = MSM_MFS_STATUS_INVALID_NAME;
        }

        else
        {
            if ((fileType != MFS_LOW_FILE_TYPE_VFILE) && (fileType != MFS_LOW_FILE_TYPE_SHREC))
            {
                XDEBUG_ERR2_1("File is not vfile nor shrec fileType=%s", MFS_LOW_FILE_TYPE_STR[fileType]);
                sysStatus = MSM_MFS_STATUS_INVALID_NAME;
            }
        }
    }

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSUTIL_GetPfileStreamFileByShrecId(dbConId, shrecId, file_path);
        XDEBUG_IF_ERROR_2(sysStatus, "MFSUTIL_GetPfileStreamFileByShrecId failed for shrecId=%#x, dbConId=%d",
            shrecId, dbConId);
    }


    return (sysStatus);
}


/*===========================================================================*/
SYSTEM_STATUS  MFS_LOW_SRVS_GetPFile_StreamFile_ByHandle(MFS_LOW_SESSION_HANDLE    session_handle,
                                                         MFS_LOW_FILE_PATH         file_path)
{
    SYSTEM_STATUS                   sysStatus = MSM_MFS_STATUS_OK;
    MFS_LOW_SESSION_DESCRIPTOR      *pSessionDesc;

    XDEBUG_DEFINE_FUNC_INFO("MFS_LOW_SRVS_GetPFile_StreamFile_ByHandle");
    XDEBUG_TRACE1_1("starting with session_handle=%d", session_handle);

    if (NULL == file_path)
    {
        sysStatus = MSM_MFS_STATUS_ERROR;
        XDEBUG_ERR2_0("NULL Pointer");
    }
    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSLO_GetSessionDescByHandle(session_handle, &pSessionDesc);
        XDEBUG_IF_ERROR_1(sysStatus, "MFSLO_GetSessionDescByHandle failed for sessionHandle=%d", session_handle);
    }

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFS_LOW_SRVS_GetPFile_StreamFile_ByName(pSessionDesc->fileName, file_path);
        XDEBUG_IF_ERROR_1(sysStatus, "MFS_LOW_SRVS_GetPFile_StreamFile_ByName failed for fileName=%s", pSessionDesc->fileName);
    }

    return (sysStatus);
}


/*===========================================================================*/
SYSTEM_STATUS  MFS_LOW_SRVS_CheckName(const MFS_LOW_FILE_NAME  file_name,
                                      MFS_LOW_FILE_TYPE       *pFile_type)
{
    SYSTEM_STATUS   sysStatus = MSM_MFS_STATUS_OK;

    XDEBUG_DEFINE_FUNC_INFO("MFS_LOW_SRVS_CheckName");
    XDEBUG_TRACE1_1("starting with file name=%s", file_name);

    if (NULL == pFile_type)
    {
        sysStatus = MSM_MFS_STATUS_ERROR;
        XDEBUG_ERR2_0("NULL Pointer");
    }

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSUTIL_GetFileTypeByName(file_name, pFile_type);
        XDEBUG_IF_ERROR_1(sysStatus, "MFSUTIL_GetFileTypeByName failed for fileName=%s", file_name);
    }

    return (sysStatus);
}


/*===========================================================================*/
SYSTEM_STATUS  MFS_LOW_SRVS_Get_Boundaries_BySession(MFS_LOW_SESSION_HANDLE    session_handle,
                                                     XI64                      positionBytes,
                                                     XI64                    *pStartByte,
                                                     XI64                    *pStartTime,
                                                     XI64                    *pEndByte,
                                                     XI64                    *pEndTime)
{
    SYSTEM_STATUS                    sysStatus = MSM_MFS_STATUS_OK;
    int                              semStatus;
    MFS_LOW_SESSION_DESCRIPTOR      *pSessionDesc;
    XBOOL                            isUsingCache = XFALSE;
#ifdef MFS_XDEBUG
    MFS_HEX64                        buff, buff1, buff2, buff3, buff4;
#endif

    XBOOL positionBytesInvalid;
    XBOOL positionBytesGreaterStartBytes;
    XBOOL positionBytesLessEndBytes;

    XDEBUG_DEFINE_FUNC_INFO("MFS_LOW_SRVS_Get_Boundaries_BySession");
    XDEBUG_TRACE1_2("session_handle=%d, pos=%s",
        session_handle,
        MFS_UTIL_XI64ToChar(&positionBytes, buff));

    REQUEST_MFS_LOW_SEMAPHORE(semStatus, sysStatus);

    if ((pStartByte == NULL) || (pStartTime == NULL) || (pEndByte == NULL) || (pEndTime == NULL))
    {
        XDEBUG_ERR2_0("NULL out parameter");
        sysStatus = MSM_MFS_STATUS_ERROR;
    }

    /*this function only handles vfile since it is only for playback*/
    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSLO_GetSessionDescByHandle(session_handle, &pSessionDesc);
        XDEBUG_IF_ERROR_1(sysStatus, "MFSLO_GetSessionDescByHandle failed with sessionHandle=%d", session_handle);
    }

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        positionBytesInvalid           = MFSUTIL_IsInvalid64(positionBytes);
        positionBytesGreaterStartBytes = XI64GE(&positionBytes, &pSessionDesc->startByte);
        positionBytesLessEndBytes      = XI64GE(&pSessionDesc->endByte, &positionBytes);

        if ((pSessionDesc->isResponseCacheValid == XTRUE) && (positionBytesInvalid == XFALSE) && positionBytesGreaterStartBytes && positionBytesLessEndBytes)
        {
            *pStartByte = pSessionDesc->startByte;
            *pStartTime = pSessionDesc->startTime;
            *pEndByte = pSessionDesc->endByte;
            *pEndTime = pSessionDesc->endTime;

            isUsingCache = XTRUE;
        }

        if ((isUsingCache != XTRUE))
        {
            sysStatus = MFSLO_GetBoundaries(pSessionDesc, positionBytes, pStartByte, pStartTime, pEndByte, pEndTime);
            XDEBUG_IF_ERROR_1(sysStatus, "MFSLO_GetBoundaries failed with entityId=%#x", pSessionDesc->entityId);

            if (SYSTEM_STATUS_IS_OK(sysStatus))
            {
                if (positionBytesInvalid == XFALSE)
                {
                    pSessionDesc->startByte = *pStartByte;
                    pSessionDesc->startTime = *pStartTime;
                    pSessionDesc->endByte = *pEndByte;
                    pSessionDesc->endTime = *pEndTime;

                    pSessionDesc->isResponseCacheValid = XTRUE;
                }
            }
        }
    }



    XDEBUG_TRACE1_5(" returned boundaries for pos=%s: startTime=%s, endTime=%s, startBytes=%s, endBytes=%s",
        MFS_UTIL_XI64ToChar(&positionBytes, buff),
        MFS_UTIL_XI64ToChar(pStartTime, buff1),
        MFS_UTIL_XI64ToChar(pEndTime, buff2),
        MFS_UTIL_XI64ToChar(pStartByte, buff3),
        MFS_UTIL_XI64ToChar(pEndByte, buff4));

    RELEASE_MFS_LOW_SEMAPHORE(semStatus);

    return (sysStatus);
}

/*===========================================================================*/
SYSTEM_STATUS  MFS_LOW_SRVS_Request_To_Use_Range(MFS_LOW_SESSION_HANDLE   session_handle,
                                                  XI64                    req_start_off,
                                                  XI64                    req_end_off,
                                                  MFS_LOW_REQUEST_STATUS *pReq_status,
                                                  XI64                   *pStart_reserved_part,
                                                  XI64                   *pEnd_reserved_part,
                                                  XI64                   *pStart_bound,
                                                  XI64                   *pEnd_bound)
{
    SYSTEM_STATUS                    sysStatus = MSM_MFS_STATUS_OK;
    int                              semStatus = NDS_OS_STATUS_OK;
    MFS_LOW_SESSION_DESCRIPTOR      *pSessionDesc;
    MSM_MFS_INTERNAL_ENTITY_TYPE     entityType;
    MFS_STORAGE_VFILE_DATA           vfileData;
    MFS_STORAGE_SHREC_SEGMENT_DATA  *segs = NULL;
    int                              nearReqStartSegIndex, vstartSegIndex, vendSegIndex;
    XBOOL                            bRangeReserved = XFALSE, isCompleteHole = XFALSE;
    XI64                             vStartContent, vEndContent, fixedReqStart, fixedReqEnd;

#ifdef MFS_XDEBUG
    MFS_HEX64                        buff, buff1, buff2, buff3, buff4, buff5;
#endif
    XBOOL                            segStartBytesGreaterFixedRegStart;
    XBOOL                            segStartBytesGreaterFixedRegEnd;
    XBOOL                            startReservedPartEqualSegStartBytes;
    XBOOL                            startReservedPartEqualMdiStartBytes;
    XBOOL                            endReservedPartEqualSegEndBytes;
    XBOOL                            endReservedPartEqualMdiEndBytes;

    XDEBUG_DEFINE_FUNC_INFO("MFS_LOW_SRVS_Request_To_Use_Range");

    XDEBUG_TRACE1_3("starting.. session_handle=%d, req_start_off=%s, re_end_off=%s",
        session_handle,
        MFS_UTIL_XI64ToChar(&req_start_off, buff),
        MFS_UTIL_XI64ToChar(&req_end_off, buff2));

    REQUEST_MFS_LOW_SEMAPHORE(semStatus, sysStatus);

    if ((NULL == pReq_status) || (NULL == pStart_reserved_part) ||
        (NULL == pEnd_reserved_part) || (NULL == pStart_bound) || (NULL == pEnd_bound))
    {
        XDEBUG_ERR2_0("NULL pointer");
        sysStatus = MSM_MFS_STATUS_ERROR;
    }

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSLO_GetSessionDescByHandle(session_handle, &pSessionDesc);
        XDEBUG_IF_ERROR_1(sysStatus, "MFSLO_GetSessionDescByHandle failed for sessionHandle=%d", session_handle);
    }

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFS_STORAGE_GetEntityTypeById(pSessionDesc->entityId, &entityType);
        XDEBUG_IF_ERROR_1(sysStatus, "MFS_STORAGE_GetEntityTypeById failed for entityId=%#x", pSessionDesc->entityId);
    }
    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        if(MSM_MFS_INTERNAL_ENTITY_TYPE_VFILE != entityType)
        {
            /* Error when try to call this func for SHREC */
            XDEBUG_ERR2_0("Not valid for shrec");
            sysStatus = MSM_MFS_STATUS_INVALID_SESSION_HANDLE;
        }
    }

    /* get the vfile data in order to know the vfile boundaries
     */
    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFS_STORAGE_GetVfileData(pSessionDesc->dbConId, pSessionDesc->entityId, &vfileData);
        XDEBUG_IF_ERROR_1(sysStatus, " MFS_STORAGE_GetVfileData failed for vfileId=%d",
                       pSessionDesc->entityId);
    }

    /* Bring the list of shrec segments */
    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSLO_UpdateSegmentCache(pSessionDesc, vfileData.vfileShrecId);
        XDEBUG_IF_ERROR_0(sysStatus, "MFSLO_UpdateSegmentCache failed");

        segs = pSessionDesc->segments;
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSUTIL_VfileIsCompleteHole (&vfileData, pSessionDesc->segNum, segs, &isCompleteHole);
        XDEBUG_IF_ERROR_1(sysStatus, " MFSUTIL_VfileIsCompleteHole failed for vfileId=%#x",
                        vfileData.vfileId);
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        if (isCompleteHole == XTRUE)
        {
            XDEBUG_ERR2_1(" the vfile %#x is completely a hole !", vfileData.vfileId);
            sysStatus = MSM_MFS_STATUS_ERROR;
        }
    }

    /* Get the real boundaries of the content in the vfile. */
    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSUTIL_GetVfileContentBoundaries (&vfileData, pSessionDesc->segNum, segs,
            &vStartContent, &vEndContent, NULL, NULL, &vstartSegIndex, &vendSegIndex);
        XDEBUG_IF_ERROR_2(sysStatus, " MFSUTIL_GetVfileContentBoundaries failed for vfileId=%#x, numSegs=%d",
            vfileData.vfileId,
            pSessionDesc->segNum);
    }

    *pReq_status = MFS_LOW_REQUEST_STATUS_INVALID;

    /* Check if the requested range is before the start of content */
    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        if (XI64GE(&vStartContent, &req_end_off))
        {
            XI64Set(pStart_reserved_part, &vStartContent);
            XI64Set(pEnd_reserved_part, &vStartContent);

            XI64Set(pStart_bound, &vStartContent);

            /* Set the end boundary of the segment to the minimum between
               vEndContent and the end of the segment
            */
            XI64Set(pEnd_bound, MIN64(&vEndContent, &segs[vstartSegIndex].segEndBytes));

            *pReq_status = (*pReq_status | MFS_LOW_REQUEST_STATUS_BOF);
            XDEBUG_TRACE1_0("Set BOF");

            bRangeReserved = XTRUE;
        }
    }

    /* Check if the requested range is after the end of content */
    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        if (XI64GE(&req_start_off, &vEndContent) && (bRangeReserved == XFALSE))
        {
            XI64Set(pStart_reserved_part, &vEndContent);
            XI64Set(pEnd_reserved_part, &vEndContent);

            XI64Set(pEnd_bound, &vEndContent);

            /* Set the start boundary of the segment to the maximum between
               vStartContent and the start of the segment
            */
            XI64Set(pStart_bound, MAX64(&vStartContent, &segs[vendSegIndex].segStartBytes));

            *pReq_status = (*pReq_status | MFS_LOW_REQUEST_STATUS_EOF);
            XDEBUG_TRACE1_0("Set EOF");

            bRangeReserved = XTRUE;
        }
    }


    /* if the requested range isn't completely outside the vfile content, check that if a part is outside
       and fix the request if this is the case. Find also what is the index, in the segments array,
       of the segment which contains or is immediatly after the requested start offset.
     */
    if (SYSTEM_STATUS_IS_OK(sysStatus) && (bRangeReserved == XFALSE))
    {
        if (XI64GE(&vStartContent, &req_start_off))
        {
            XI64Set(&fixedReqStart, &vStartContent);
            nearReqStartSegIndex = vstartSegIndex;
        }
        else
        {
            XI64Set(&fixedReqStart, &req_start_off);

            sysStatus = MFSUTIL_CheckPositionBytesInShrecSegments(pSessionDesc->segNum, segs, fixedReqStart, NULL, &nearReqStartSegIndex);
            XDEBUG_IF_ERROR_2(sysStatus, " MFSUTIL_CheckPositionBytesInShrecSegments for shrecId=%#x, position=%s (bytes)",
                           vfileData.vfileShrecId,
                           MFS_UTIL_XI64ToChar(&fixedReqStart, buff));
        }

        XI64Set(&fixedReqEnd, MIN64(&req_end_off, &vEndContent));
    }

    /* There are 2 options: either the request is completely in a hole
       or at least partially in a valid segment.
    */
    if ( SYSTEM_STATUS_IS_OK(sysStatus) && (bRangeReserved == XFALSE))
    {
        segStartBytesGreaterFixedRegStart = XI64GR(&segs[nearReqStartSegIndex].segStartBytes, &fixedReqStart);
        segStartBytesGreaterFixedRegEnd   = XI64GE(&segs[nearReqStartSegIndex].segStartBytes, &fixedReqEnd);

        if (segStartBytesGreaterFixedRegStart && segStartBytesGreaterFixedRegEnd)
        {
            /* we can be sure that the is a segment before nearReqStartSeg since
               the request is completly into  the vfile content. So there is at least one segment
               and if there is a hole there is at least one segment after the first one */
            XI64Set(pStart_reserved_part, &segs[nearReqStartSegIndex-1].segEndBytes);
            XI64Set(pEnd_reserved_part, &segs[nearReqStartSegIndex-1].segEndBytes);
            *pReq_status = (*pReq_status | MFS_LOW_REQUEST_STATUS_EOF);
            XDEBUG_TRACE1_0("Set EOF");

            /*Set the returned boundaries with the segment boundaries if the boundaries are
              into the vfile content boundaries, otherwise set the returned boundaries with
              the vfile content boundaries
             */
            XI64Set(pStart_bound, MAX64(&vStartContent, &segs[nearReqStartSegIndex-1].segStartBytes));
            XI64Set(pEnd_bound, MIN64(&vEndContent, &segs[nearReqStartSegIndex-1].segEndBytes));
        }
        else
        {
            XI64Set(pStart_reserved_part, MAX64(&fixedReqStart, &segs[nearReqStartSegIndex].segStartBytes));
            XI64Set(pEnd_reserved_part, MIN64(&fixedReqEnd, &segs[nearReqStartSegIndex].segEndBytes));

            startReservedPartEqualSegStartBytes = XI64Equal(pStart_reserved_part, &segs[nearReqStartSegIndex].segStartBytes);
            startReservedPartEqualMdiStartBytes = XI64Equal(pStart_reserved_part, &vfileData.vfileMdiStartBytes);

            if(startReservedPartEqualSegStartBytes || startReservedPartEqualMdiStartBytes)
            {
                *pReq_status = (*pReq_status | MFS_LOW_REQUEST_STATUS_BOF);
                XDEBUG_TRACE1_0("Set BOF");
            }

            endReservedPartEqualSegEndBytes = XI64Equal(pEnd_reserved_part, &segs[nearReqStartSegIndex].segEndBytes);
            endReservedPartEqualMdiEndBytes = XI64Equal(pEnd_reserved_part, &vfileData.vfileMdiEndBytes);

            if(endReservedPartEqualSegEndBytes || endReservedPartEqualMdiEndBytes)
            {
                *pReq_status = (*pReq_status | MFS_LOW_REQUEST_STATUS_EOF);
                XDEBUG_TRACE1_0("Set EOF");
            }

            XI64Set(pStart_bound, MAX64(&vStartContent, &segs[nearReqStartSegIndex].segStartBytes));
            XI64Set(pEnd_bound, MIN64(&vEndContent, &segs[nearReqStartSegIndex].segEndBytes));
        }
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        XDEBUG_TRACE1_8("returned for session=%d, reqStart=%s, reqEnd=%s: status=%d, startRes=%s, endRes=%s, startBound=%s, endBound=%s",
            session_handle,
            MFS_UTIL_XI64ToChar(&req_start_off, buff),
            MFS_UTIL_XI64ToChar(&req_end_off, buff1),
            *pReq_status,
            MFS_UTIL_XI64ToChar(pStart_reserved_part, buff2),
            MFS_UTIL_XI64ToChar(pEnd_reserved_part, buff3),
            MFS_UTIL_XI64ToChar(pStart_bound, buff4),
            MFS_UTIL_XI64ToChar(pEnd_bound, buff5));

        /* Store the reserved area to block trim operations */
        XI64Set(&pSessionDesc->FSReqRangeStart, pStart_reserved_part);
        XI64Set(&pSessionDesc->FSReqRangeEnd, pEnd_reserved_part);
    }

    RELEASE_MFS_LOW_SEMAPHORE(semStatus);

    return (sysStatus);
}

/*===========================================================================*/
SYSTEM_STATUS  MFS_LOW_SRVS_Get_Span  (SYSTEMLOCATOR_Handle        vfile_locator,
                                       XI64                        positionTime,
                                       XBOOL                      *pIsGc,
                                       XI64                       *pStartTime,
                                       XI64                       *pEndTime,
                                       MFS_LOW_REQUEST_STATUS     *pReq_status)
{
    XDEBUG_DEFINE_FUNC_INFO("MFS_LOW_SRVS_Get_Span");
    XDEBUG_TRACE1_1("start for vfile locator=%#x", vfile_locator);

    return MFS_LOW_SRVS_Get_SpanEx(vfile_locator, positionTime, XFALSE, pIsGc, NULL, pStartTime, NULL, pEndTime, pReq_status);
}

/*===========================================================================*/
SYSTEM_STATUS  MFS_LOW_SRVS_Get_Span_InBytes( SYSTEMLOCATOR_Handle        vfile_locator,
                                              XI64                        positionBytes,
                                              XBOOL                      *pIsGc,
                                              XI64                       *pStartBytes,
                                              XI64                       *pEndBytes,
                                              MFS_LOW_REQUEST_STATUS     *pReq_status)
{
    XDEBUG_DEFINE_FUNC_INFO("MFS_LOW_SRVS_Get_Span_InBytes");
    XDEBUG_TRACE1_1("start for vfile locator=%#x", vfile_locator);

    return MFS_LOW_SRVS_Get_SpanEx(vfile_locator, positionBytes, XTRUE, pIsGc, pStartBytes, NULL, pEndBytes, NULL, pReq_status);
}

/* This function is called by MediaStreamer */
/*===========================================================================*/
SYSTEM_STATUS  MFS_LOW_SRVS_GetEndContentBySession   (MFS_LOW_SESSION_HANDLE     session_handle,
                                                      XI64                      *pEndBytes)
{
    SYSTEM_STATUS                   sysStatus = MSM_MFS_STATUS_OK;
    MFS_LOW_SESSION_DESCRIPTOR     *pSessionDesc;

    XDEBUG_DEFINE_FUNC_INFO("MFS_LOW_SRVS_GetEndContentBySession");
    XDEBUG_TRACE1_1("start for session=%d", session_handle);

    sysStatus = MFSLO_GetSessionDescByHandle(session_handle, &pSessionDesc);
    XDEBUG_IF_ERROR_1(sysStatus, "MFSLO_GetSessionDescByHandle failed with sessionHandle=%d", session_handle);

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFS_ALGEBRA_GetEndContent (pSessionDesc->dbConId, pSessionDesc->entityId, NULL, NULL, pEndBytes);
        XDEBUG_IF_ERROR_2(sysStatus, "MFS_ALGEBRA_GetEndContent failed with entityId=%#x, dbConId=%d",
            pSessionDesc->entityId, pSessionDesc->dbConId);
    }

    return (sysStatus);
}

/*===========================================================================*/
SYSTEM_STATUS  MFS_LOW_SRV_GetEndContentByShrecLoc (SYSTEMLOCATOR_Handle         shrec_locator,
                                                    XBOOL                       *pShrec_changed,
                                                    XI64                        *pTime,
                                                    XI64                        *pOffset)
{
    SYSTEM_STATUS                       sysStatus = MSM_MFS_STATUS_OK;
    MFS_STORAGE_ENTITY_ID               shrecId;
    MFS_STORAGE_DB_CONTEXT_ID           dbConId;

    XDEBUG_DEFINE_FUNC_INFO("MFS_LOW_SRV_GetEndContentByShrecLoc");
    XDEBUG_TRACE1_1("start for shrecId=%#x", shrec_locator);

    sysStatus = MFSUTIL_GetShrecIdByShrecLocator (shrec_locator, &shrecId);
    XDEBUG_IF_ERROR_1(sysStatus, "MFSUTIL_GetShrecIdByShrecLocator failed with shrec_locator=%d", shrec_locator);

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSUTIL_GetDbConIdByShrecLocator (shrec_locator, &dbConId);
        XDEBUG_IF_ERROR_1(sysStatus, "MFSUTIL_GetDbConIdByShrecLocator failed with shrec_locator=%d", shrec_locator);
    }

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSGC_GetEndContent(dbConId, shrecId, pShrec_changed, pTime, pOffset);
        XDEBUG_IF_ERROR_2(sysStatus, "MFSGC_GetEndContent failed with shrecId=%#x, dbConId=%d",
            shrecId, dbConId);
    }

    return (sysStatus);
}

/*===========================================================================*/
SYSTEM_STATUS  MFS_LOW_SRV_Shrec_IsAppend (SYSTEMLOCATOR_Handle             shrec_locator,
                                           XBOOL                           *pIsAppend)
{
    SYSTEM_STATUS    sysStatus = MSM_MFS_STATUS_OK;

    XDEBUG_DEFINE_FUNC_INFO("MFS_LOW_SRV_Shrec_IsAppend");

    sysStatus = MSM_MFS_INTERNAL_shrecIsAppend(shrec_locator, pIsAppend);
    XDEBUG_IF_ERROR_1(sysStatus, "MSM_MFS_INTERNAL_shrecIsAppend failed with shrec_locator=%d", shrec_locator);

    return (sysStatus);
}

/*===========================================================================*/
SYSTEM_STATUS MFS_LOW_SRVS_IsLegacy (MFS_LOW_SESSION_HANDLE  session_handle,
                                     XBOOL                  *pIsLegacy)
{
    SYSTEM_STATUS                    sysStatus = MSM_MFS_STATUS_OK;
    MFS_LOW_SESSION_DESCRIPTOR      *pSessionDesc;
    MSM_MFS_INTERNAL_ENTITY_TYPE     entityType;
    MFS_STORAGE_SHREC_DATA           shrecData;
    MFS_STORAGE_ENTITY_ID            shrecId;

    XDEBUG_DEFINE_FUNC_INFO("MFS_LOW_SRVS_IsLegacy");

    sysStatus = MFSLO_GetSessionDescByHandle(session_handle, &pSessionDesc);
    XDEBUG_IF_ERROR_1(sysStatus, "MFSLO_GetSessionDescByHandle failed with sessionHandle=%d", session_handle);

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFS_STORAGE_GetEntityTypeById(pSessionDesc->entityId, &entityType);
        XDEBUG_IF_ERROR_1(sysStatus, "MFS_STORAGE_GetEntityTypeById failed for id=%#x", pSessionDesc->entityId);
    }

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        if(entityType != MSM_MFS_INTERNAL_ENTITY_TYPE_VFILE)
        {
            XDEBUG_WARN1_0("Called with shrec, should be use in playback only !!!");
            shrecId = pSessionDesc->entityId;
        }
        else
        {
            sysStatus = MFSUTIL_GetVfileShrecId(pSessionDesc->dbConId, pSessionDesc->entityId, &shrecId);
            XDEBUG_IF_ERROR_1(sysStatus, "MFSUTIL_GetVfileShrecId failed for id=%#x", pSessionDesc->entityId);
        }
    }

    /* get the vfile data in order to know the vfile boundaries
     */
    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFS_STORAGE_GetShrecData(pSessionDesc->dbConId, shrecId, &shrecData);
        XDEBUG_IF_ERROR_1(sysStatus, " MFS_STORAGE_GetShrecData failed for shrecId=%d",
            shrecId);
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        if(shrecData.shrecType == MFS_SHREC_TYPE_LEGACY)
        {
            *pIsLegacy = XTRUE;
        }
        else
        {
            *pIsLegacy = XFALSE;
        }
    }

    return(sysStatus);
}

/*----------------------------------------------------------------------------*\
  mfs_low_internal.h functions
\*----------------------------------------------------------------------------*/

/*===========================================================================*/
SYSTEM_STATUS MFS_LOW_INTERNAL_Init(void)
{
    SYSTEM_STATUS   sysStatus = MSM_MFS_STATUS_OK;
    uint32_t             i;

    XDEBUG_DEFINE_FUNC_INFO("MFS_LOW_INTERNAL_Init");
    XDEBUG_TRACE1_0("Start");

    if (isInitialized == XFALSE)
    {
        if (NDS_OS_CreateSemaphore (&mfs_low_semaphore, 1) != NDS_OS_STATUS_OK)
        {
            sysStatus = MSM_MFS_STATUS_ERROR;
        }
        if (SYSTEM_STATUS_IS_OK(sysStatus)) /* alloc mfsLowDescArray */
        {
            g_MaxOpenSessions = MFS_UTIL_GetDataCfg()->max_open_sessions;
            sysStatus = MFSMemAlloc(sizeof(MFS_LOW_SESSION_DESCRIPTOR) * g_MaxOpenSessions, (void**)&mfsLowDescArray);
        }
        if (SYSTEM_STATUS_IS_OK(sysStatus)) /* alloc mfsLowDescArray */
        {
            for (i = 0U; i < g_MaxOpenSessions; i++)
            {
                sysStatus = MFSLO_InitDesc (&(mfsLowDescArray[i]));
                XDEBUG_IF_ERROR_1(sysStatus, "MFSLO_InitDesc failed (i=#%d)!", i);
            }

            LastUsedHandle = 0U;

            isInitialized = XTRUE;
        }
        else
        {
            XDEBUG_ERR1_1("Failed upon MFSMemAlloc, mfsLowDescArray is not allocated [ status=%d ]",sysStatus);
        }
    }
    else
    {
        XDEBUG_WARN1_0("Already init");
    }

    return (sysStatus);
}


/*===========================================================================*/
SYSTEM_STATUS MFS_LOW_INTERNAL_Term(void)
{
    XDEBUG_DEFINE_FUNC_INFO("MFS_LOW_INTERNAL_Term");
    XDEBUG_TRACE1_0("Start");

    NDS_OS_DestroySemaphore (mfs_low_semaphore);
    if (mfsLowDescArray != NULL)
    {
        MFSMemFree((void**)(&mfsLowDescArray)); /* free any allocated storage */
        mfsLowDescArray = NULL;

    }
    isInitialized = XFALSE;

    return (MSM_MFS_STATUS_OK);
}



/*===========================================================================*/
SYSTEM_STATUS MFS_LOW_INTERNAL_GetMdiCurrentRecordPosition(MFS_STORAGE_DB_CONTEXT_ID             dbConId,
                                                           const MFS_STORAGE_SHREC_DATA         *pShrecData,
                                                           XBOOL                                 bStoreMdiIndex,
                                                           MFS_LOW_POSITION                     *current_position,
                                                           XBOOL                                 bReqTime)
{
    SYSTEM_STATUS                   sysStatus = MSM_MFS_STATUS_OK;
    META_STATUS                     metaStatus;
    MFS_LOW_FILE_PATH               dirPath;
    MFS_LOW_FILE_PATH               streamPath;
    XTVFSFileStatus                 file_info;
    XTVFSSTATUS                     fsStatus;
    XI64                            tempOffset;
#ifdef MFS_XDEBUG
    MFS_HEX64                       buff1, buff2;
#endif

    XDEBUG_DEFINE_FUNC_INFO("MFS_LOW_INTERNAL_GetMdiCurrentRecordPosition");

    XDEBUG_TRACE1_2("shrecId = %#x Shrec type=%d", pShrecData->shrecId, pShrecData->shrecType);

    if (NULL == current_position)
    {
        sysStatus = MSM_MFS_STATUS_ERROR;
        XDEBUG_ERR2_0("NULL Pointer");
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSUTIL_GetDirPathFromDBPath (dbConId, (const XCHAR  *)pShrecData->pfilePath, (XCHAR*)dirPath);
        XDEBUG_IF_ERROR_2(sysStatus, "MFSUTIL_GetDirPathFromDBPath failed for path=%s, dbConId=%d",
            pShrecData->pfilePath, dbConId);
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        XDEBUG_ERR1_1(" [DURDBG]Calculate  end time based on current recording position: shrec typ[%d]", pShrecData->shrecType);

        /* since this is a version for PDL, don't call MDI, call FS instead */
        switch (pShrecData->shrecType)
        {
        case MFS_SHREC_TYPE_REGULAR:
            metaStatus = MetaMfsGetCurrentRecordPosition((META_FILE_DIR)dirPath,
                                                            bStoreMdiIndex,
                                                            &current_position->time64,
                                                            &current_position->offset);
            XDEBUG_TRACE1_0(" MetaMfsGetCurrentRecordPosition returned");
            if (META_SUCCESS != metaStatus)
            {
                sysStatus = MSM_MFS_STATUS_ERROR;
            }
            break;

        case MFS_SHREC_TYPE_SSDL:

#if 0
            sysStatus = DliMfsGetCurrentDownloadPosition( (char*)dirPath, bStoreMdiIndex,
                                                          &current_position->time64,
                                                          &current_position->offset);
            if (SYSTEM_STATUS_IS_OK(sysStatus))
            {
                XDEBUG_TRACE1_3("DliMfsGetCurrentDownloadPosition status=%#x time=%s offset=%s", sysStatus,
                    MFS_UTIL_XI64ToChar(&current_position->time64, buff1),
                    MFS_UTIL_XI64ToChar(&current_position->offset, buff2));

                sysStatus = MSM_MFS_STATUS_OK;
            }
            else
            {
                XDEBUG_ERR2_1("DliMfsGetCurrentDownloadPosition failed with status %#x", sysStatus);
                sysStatus = MSM_MFS_STATUS_ERROR;
            }
            break;
#endif
        case MFS_SHREC_TYPE_STREAM_ONLY:
        default: /* PDL, BDL & LEGACY shrecs */
            {
                sysStatus = MFSUTIL_GetFullPathFromDBPath (dbConId, (const XCHAR  *)pShrecData->pfilePath,
                                                            sizeof(MFS_LOW_FILE_PATH),
                                                           (XCHAR *)streamPath);
                XDEBUG_IF_ERROR_1(sysStatus, "MFSUTIL_GetFullPathFromDBPath failed for path=%s",
                            pShrecData->pfilePath);

                if (SYSTEM_STATUS_IS_OK(sysStatus))
                {
                    fsStatus = (XTVFSSTATUS)XTVFS_stat((char *)streamPath, &file_info);

                    if (XTVFS_SUCCEED == fsStatus) /* got file size */
                    {
                        current_position->offset = file_info.st_size;
                        MFSUTIL_SetInvalid64(&current_position->time64);

                        /* MFS_SHREC_TYPE_STREAM_ONLY don't support time */
                        if ((pShrecData->shrecType != MFS_SHREC_TYPE_STREAM_ONLY) && (XFALSE != bReqTime)) /* if time is requested attempt to get it if available */
                        {
                            /* if shrec successfully imported, time is available */
                            if (MFS_STORAGE_ENTITY_STATUS_IMPORT_SUCCESS == pShrecData->shrecStatus)
                            {
                                metaStatus = MetaMfsConvertBytesToTime ((META_FILE_DIR)dirPath,
                                    current_position->offset,
                                    &current_position->time64);

                                if ((META_SUCCESS != metaStatus) && (META_WARN_AFTER_END != metaStatus))
                                {
                                    sysStatus = MSM_MFS_STATUS_ERROR;
                                }
                                if (META_WARN_AFTER_END == metaStatus)
                                {
                                    XI64Set(&tempOffset, &(current_position->offset));

                                    metaStatus = MetaMfsConvertTimeToBytes((META_FILE_DIR)dirPath,
                                        current_position->time64,
                                        &current_position->offset);

                                    XDEBUG_WARN1_2("Stream file size (%s) is longer than metadata (%s) for PDL/BDL shrec",
                                            MFS_UTIL_XI64ToChar(&tempOffset, buff1),
                                            MFS_UTIL_XI64ToChar(&current_position->offset, buff2));

                                    if (META_SUCCESS != metaStatus)
                                    {
                                        sysStatus = MSM_MFS_STATUS_ERROR;
                                        XDEBUG_ERR2_1("MetaMfsConvertTimeToBytes failed with status %x", metaStatus);
                                    }
                                }
                            }
                            else /* import not completed, time unavailable */
                            {
                                sysStatus = MSM_MFS_STATUS_RECORD_NOT_STARTED;
                                XDEBUG_ERR2_3("Import is not completed for shrecId=%#x, Status=%d, Type=%d",
                                    pShrecData->shrecId, pShrecData->shrecStatus, pShrecData->shrecType);
                            }
                        }
                    }
                    else /* file error */
                    {
                        XDEBUG_ERR2_2("XTVFS_stat failed for file %s with stat %d", streamPath, fsStatus);
                        if (XTVFS_E_NOENT == fsStatus) /* if file not found */
                        {
                            /* if not yet imported successfully and just the size but not the time was requested */
                            if ((MFS_STORAGE_ENTITY_STATUS_IMPORT_SUCCESS != pShrecData->shrecStatus) &&
                                (XFALSE == bReqTime))
                            {
                                /* only size was requested, so return status OK and size as 0 bytes. */
                                XI64SetLong(&current_position->offset, 0L, 0UL);
                                MFSUTIL_SetInvalid64(&current_position->time64);
                                sysStatus = MSM_MFS_STATUS_OK;
                            }
                            else
                            {
                                /* return rec not started error as file size and time is unavailable */
                                sysStatus = MSM_MFS_STATUS_RECORD_NOT_STARTED;
                            }
                        }
                        else /* some other file error */
                        {
                            sysStatus = MSM_MFS_STATUS_ERROR;
                        }
                    }
                }

                break;
            }
        }
    }
    return sysStatus;
}

/*===========================================================================*/
SYSTEM_STATUS MFS_LOW_INTERNAL_GetMdiRecordingBoundaries (const uint8_t               *pDirPath,
                                                          MFS_LOW_POSITION            *pStartPosition,
                                                          MFS_LOW_POSITION            *pEndPosition)
{
    SYSTEM_STATUS                       sysStatus = MSM_MFS_STATUS_OK;
    META_STATUS                         metaStatus = META_SUCCESS;

    XDEBUG_DEFINE_FUNC_INFO("MFS_LOW_INTERNAL_GetMdiRecordingBoundaries");
    XDEBUG_TRACE1_1("start for path: %s", pDirPath);

#ifdef LEGACY_MIGRATION

    metaStatus = MetaMfsGetByteAndTimeStartEnd ((META_FILE_DIR) pDirPath,
                                                &(pStartPosition->time64),
                                                &(pEndPosition->time64),
                                                &(pStartPosition->offset),
                                                &(pEndPosition->offset));

#else
    MFSUTIL_SetInvalid64(&(pStartPosition->time64));
    MFSUTIL_SetInvalid64(&(pEndPosition->time64));
    MFSUTIL_SetInvalid64(&(pStartPosition->offset));
    MFSUTIL_SetInvalid64(&(pEndPosition->offset));

    XDEBUG_WARN1_0(" wasn't supposed to be called, for migration only !");
#endif

    if(metaStatus != META_SUCCESS)
    {
        sysStatus = MSM_MFS_STATUS_ERROR;
        XDEBUG_ERR2_1(" MetaMfsGetByteAndTimeStartEnd failed, metaStatus=%d", metaStatus);
    }

    return(sysStatus);
}


/*===========================================================================*/
SYSTEM_STATUS MFS_LOW_INTERNAL_Check_Offset_Reserved(MFS_STORAGE_DB_CONTEXT_ID  dbConId,
                                                     MFS_STORAGE_ENTITY_ID      vfile_id,
                                                     XI64                       start_byte_offset,
                                                     XI64                       end_byte_offset,
                                                     XBOOL                     *isReserved)
{
    SYSTEM_STATUS                       sysStatus = MSM_MFS_STATUS_OK;
    int                                 semStatus;
    MFS_LOW_SESSION_DESCRIPTOR         *pSessionDesc;
#ifdef MFS_XDEBUG
    MFS_HEX64                           buff1, buff2;
#endif

    XDEBUG_DEFINE_FUNC_INFO("MFS_LOW_INTERNAL_Check_Offset_Reserved");

    REQUEST_MFS_LOW_SEMAPHORE(semStatus, sysStatus);

    if (NULL == isReserved)
    {
        XDEBUG_ERR2_0("NULL Pointer");
        sysStatus = MSM_MFS_STATUS_ERROR;
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSLO_GetSessionDescByFileId(dbConId, vfile_id, &pSessionDesc);
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        *isReserved = MFSUTIL_IsIntersected(&start_byte_offset, &end_byte_offset,
            &(pSessionDesc->FSReqRangeStart), &(pSessionDesc->FSReqRangeEnd));
    } else
    {
        *isReserved = XFALSE;
        sysStatus = MSM_MFS_STATUS_OK;
    }

    XDEBUG_TRACE1_5("vfileId=%#x, dbConId=%d, startOffset=%s, endOffset=%s, isReserved=%d",
        vfile_id, dbConId, MFS_UTIL_XI64ToChar(&start_byte_offset, buff1),
        MFS_UTIL_XI64ToChar(&end_byte_offset, buff2),*isReserved);

    RELEASE_MFS_LOW_SEMAPHORE(semStatus);

    return (sysStatus);
}

/*===========================================================================*/
SYSTEM_STATUS MFS_LOW_INTERNAL_Delete_ShrecFiles(MFS_STORAGE_DB_CONTEXT_ID          dbConId,
                                                 MFS_STORAGE_ENTITY_ID              shrec_id)
{
    SYSTEM_STATUS               sysStatus = MSM_MFS_STATUS_OK;
    XTVFSSTATUS                 fsStatus;
    int                         semStatus;
    MFS_LOW_SESSION_DESCRIPTOR  *pSessiondesc;
    MFS_LOW_FILE_PATH           dirPath;
    MFS_STORAGE_SHREC_DATA      shrecData;

    XDEBUG_DEFINE_FUNC_INFO("MFS_LOW_INTERNAL_Delete_ShrecFiles");
    XDEBUG_TRACE1_1("Start.. shrec_id=%#x", shrec_id);

    REQUEST_MFS_LOW_SEMAPHORE(semStatus, sysStatus);

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSLO_GetSessionDescByFileId(dbConId, shrec_id, &pSessiondesc);

        if (SYSTEM_STATUS_IS_OK(sysStatus)) /*Still have open session return error*/
        {
            XDEBUG_ERR2_1("Session still open files will not deleted (shrecId=%#x)",
                shrec_id);
            sysStatus = MSM_MFS_STATUS_ERROR;
        }
        else if (sysStatus == MSM_MFS_STATUS_INVALID_SESSION_HANDLE)
        {
            /* there is no more session open, continue. */
            sysStatus = MSM_MFS_STATUS_OK;
        }
        else
        {
            XDEBUG_ERR2_2(" MFSLO_GetSessionDescByFileId failed for shrecId=%#x, dbConId=%d",
                shrec_id, dbConId);
            sysStatus = MSM_MFS_STATUS_ERROR;
        }
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFS_STORAGE_GetShrecData(dbConId, shrec_id, &shrecData);
        XDEBUG_IF_WARN_2(sysStatus, " MFS_STORAGE_GetShrecData for shrecId=%#x, dbConId=%d", shrec_id, dbConId);
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSUTIL_GetDirPathFromDBPath (dbConId, shrecData.pfilePath, dirPath);

        XDEBUG_IF_ERROR_2(sysStatus, "MFSUTIL_GetDirPathFromDBPath failed for dbPath=%s, dbConId=%d",
            shrecData.pfilePath, dbConId);
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        /* XTVSFS_RmDir is recursive. So, no need to delete
           before the MDI files and the stream file. */
        fsStatus = XTVFS_RmDir((char*)dirPath);

        if (fsStatus == XTVFS_SUCCEED)
        {
            XDEBUG_TRACE1_1("directory removed (dirPath=%s) ", dirPath);
        }
        else
        {
            XDEBUG_ERR2_2("failed to remove dir %s, status=%d", dirPath, fsStatus);
            sysStatus = MSM_MFS_STATUS_ERROR;
        }
    }

    RELEASE_MFS_LOW_SEMAPHORE(semStatus);

    return (sysStatus);
}

/*===========================================================================*/
SYSTEM_STATUS MFS_LOW_INTERNAL_CheckCloseSessionOfDeactDisk (MFS_STORAGE_DB_CONTEXT_ID          dbConId)
{
    SYSTEM_STATUS                   sysStatus = MSM_MFS_STATUS_OK;
    int                             semStatus;
    MFS_LOW_SESSION_DESCRIPTOR     *pSessionDescriptor;
    MFS_STORAGE_ENTITY_ID           entityId = 0U;
    uint32_t                        i=0U;
    MSM_MFS_INTERNAL_ENTITY_TYPE    entityType = MSM_MFS_INTERNAL_ENTITY_TYPE_INVALID;

    XDEBUG_DEFINE_FUNC_INFO("MFS_LOW_INTERNAL_CheckCloseSessionOfDeactDisk");
    XDEBUG_TRACE1_1("dbConId=%d", dbConId);

    for(i=0U; i < g_MaxOpenSessions; i++)
    {
        REQUEST_MFS_LOW_SEMAPHORE(semStatus, sysStatus);

        /* if managed to acquire the semaphore, continue. */
        if(SYSTEM_STATUS_IS_OK(sysStatus))
        {
            if (    (mfsLowDescArray[i].sessionHandle != MFS_LOW_SESSION_HANDLE_ILLEGAL)
                 && (mfsLowDescArray[i].dbConId == dbConId))
            {
                XDEBUG_WARN1_2(" Session (handle=%#x) is still open for dbConId=%d ! Close it !",
                                mfsLowDescArray[i].sessionHandle, dbConId);

                pSessionDescriptor = &(mfsLowDescArray[i]);

                entityId = pSessionDescriptor->entityId;
                dbConId = pSessionDescriptor->dbConId;

                sysStatus = MFSLO_CloseSession((const MFS_LOW_SESSION_DESCRIPTOR *)pSessionDescriptor);
                XDEBUG_IF_ERROR_2(sysStatus, "MFSLO_CloseSession failed for sessionHandle=%d, dbConId=%d",
                        pSessionDescriptor->sessionHandle, pSessionDescriptor->dbConId);

                RELEASE_MFS_LOW_SEMAPHORE(semStatus);

                /* get shrec or vfile entity type based on the ID as it is not in the SESSION_DESCRIPTOR */
                sysStatus = MFS_STORAGE_GetEntityTypeById(entityId, &entityType);

                /* the semaphore should be released before calling MFS High. */
                sysStatus = MSM_MFS_INTERNAL_releaseUseEntity(dbConId, entityId, entityType);
                XDEBUG_IF_WARN_2(sysStatus, "MSM_MFS_INTERNAL_releaseUseEntity failed for entityId=%#x, dbConId=%d",
                        entityId, dbConId);


            }
            else
            {
                RELEASE_MFS_LOW_SEMAPHORE(semStatus);
                i++;
            }
        }
    }

    return sysStatus;
}

/******************************************************************************\
  \LOCAL FUNCTIONS
\******************************************************************************/


static SYSTEM_STATUS MFSLO_AllocateSessionDescriptor(_in_  const MFS_LOW_FILE_NAME        file_name,
                                                     _out_ MFS_LOW_SESSION_DESCRIPTOR   **ppSession_desc)
{
    SYSTEM_STATUS       sysStatus = MSM_MFS_STATUS_OK;

    XDEBUG_DEFINE_FUNC_INFO("MFSLO_AllocateSessionDescriptor");
    XDEBUG_TRACE1_1("Start.. file_name=%s", file_name);

    if (NULL == ppSession_desc)
    {
        XDEBUG_ERR2_0("NULL Pointer");
        sysStatus = MSM_MFS_STATUS_ERROR;
    }

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        /*Find free Place*/
        sysStatus = MFSLO_GetOrAssignSessionDescByHandle(MFS_LOW_SESSION_HANDLE_ILLEGAL, ppSession_desc);

        if(SYSTEM_STATUS_IS_OK(sysStatus))
        {
            strcpy((char*)(*ppSession_desc)->fileName, (const char*)file_name);
            (*ppSession_desc)->sessionHandle = ++LastUsedHandle;
        }
        else
        {
            XDEBUG_ERR2_1("Max Session reached, can't allocate new session (file_name=%s)", file_name);
            sysStatus = MSM_MFS_STATUS_MAX_SESSION_REACHED;
        }
    }

    return (sysStatus);
}


static SYSTEM_STATUS MFSLO_DeallocateSessionDescriptor(_in_ MFS_LOW_SESSION_HANDLE session_handle)
{
    SYSTEM_STATUS                sysStatus;
    MFS_LOW_SESSION_DESCRIPTOR  *pSessionDesc;

    XDEBUG_DEFINE_FUNC_INFO("MFSLO_DeallocateSessionDescriptor");
    XDEBUG_TRACE1_1("Start.. session_handle= %d",session_handle);

    sysStatus = MFSLO_GetSessionDescByHandle(session_handle, &pSessionDesc);
    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        if (pSessionDesc->segNum > 0)
        {
            MFSMemFree((void**)(&pSessionDesc->segments));
            pSessionDesc->segNum = 0;
        }
        sysStatus = MFSLO_InitDesc(pSessionDesc);
        XDEBUG_IF_ERROR_2(sysStatus, "MFSLO_InitDesc failed for sessionHandle=%d, entityId=%#x",
                          pSessionDesc->sessionHandle,
                          pSessionDesc->entityId);
    }
    else
    {
        XDEBUG_ERR2_1("Session Handle %d not found can't deallocate", session_handle);
        sysStatus = MSM_MFS_STATUS_INVALID_SESSION_HANDLE;
    }

    return (sysStatus);
}

static SYSTEM_STATUS MFSLO_CloseSession(_in_ const MFS_LOW_SESSION_DESCRIPTOR*    pSessionDesc)
{
    SYSTEM_STATUS                        sysStatus = MSM_MFS_STATUS_OK;
    MFS_STORAGE_ENTITY_ID                entityId;
    MFS_STORAGE_DB_CONTEXT_ID            dbConId;
    MSM_MFS_INTERNAL_ENTITY_TYPE         entityType = MSM_MFS_INTERNAL_ENTITY_TYPE_INVALID;

    XDEBUG_DEFINE_FUNC_INFO("MFSLO_CloseSession");
    XDEBUG_TRACE1_2("session_handle= %d, dbConId=%d",
        pSessionDesc->sessionHandle, pSessionDesc->dbConId);

    entityId = pSessionDesc->entityId;
    dbConId = pSessionDesc->dbConId;
    sysStatus = MFSLO_DeallocateSessionDescriptor(pSessionDesc->sessionHandle);
    XDEBUG_IF_WARN_1(sysStatus, "MFSLO_DeallocateSessionDescriptor failed for sessionHandle=%d",pSessionDesc->sessionHandle);

    /* get shrec or vfile entity type based on the ID as it is not in the SESSION_DESCRIPTOR */
    sysStatus = MFS_STORAGE_GetEntityTypeById(entityId, &entityType);

    sysStatus = MFS_STORAGE_EndUsingEntity(dbConId, entityId, entityType);
    XDEBUG_IF_WARN_2(sysStatus, "MFS_STORAGE_EndUsingEntity failed for entityId=%#x, dbConId=%d",
        entityId, dbConId);

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        if (entityType == MSM_MFS_INTERNAL_ENTITY_TYPE_SHREC)
        {
            sysStatus = MFSUTIL_SetShrecStatus(dbConId, entityId, MFS_STORAGE_ENTITY_STATUS_NOT_AFFECTED);
            XDEBUG_IF_ERROR_0(sysStatus, "MFSUTIL_SetShrecStatus(NOT_AFFECTED) failed");
        }
    }

    return sysStatus;
}

static SYSTEM_STATUS MFSLO_GetSessionDescByHandle(_in_  MFS_LOW_SESSION_HANDLE session_handle,
                                                  _out_ MFS_LOW_SESSION_DESCRIPTOR** ppSession_desc)
{
    SYSTEM_STATUS       sysStatus = MSM_MFS_STATUS_OK;

    XDEBUG_DEFINE_FUNC_INFO("MFSLO_GetSessionDescByHandle");
    XDEBUG_TRACE3_1("Start.. session_handle=%#x", session_handle);

    if (MFS_LOW_SESSION_HANDLE_ILLEGAL == session_handle)
    {
        XDEBUG_ERR2_0("Illegal Handle");
        sysStatus = MSM_MFS_STATUS_INVALID_SESSION_HANDLE;
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSLO_GetOrAssignSessionDescByHandle(session_handle, ppSession_desc);
    }

    return (sysStatus);
}

static SYSTEM_STATUS MFSLO_GetOrAssignSessionDescByHandle(_in_  MFS_LOW_SESSION_HANDLE session_handle,
                                                        _out_ MFS_LOW_SESSION_DESCRIPTOR** ppSession_desc)
{
    SYSTEM_STATUS       sysStatus = MSM_MFS_STATUS_OK;
    uint32_t                 i = 0U;
    XBOOL               bIsFound = XFALSE;

    XDEBUG_DEFINE_FUNC_INFO("MFSLO_GetOrAssignSessionDescByHandle");
    XDEBUG_TRACE3_1(" Start.. session_handle=%#x", session_handle);

    if (NULL == ppSession_desc)
    {
        XDEBUG_ERR2_0("NULL Pointer");
        sysStatus = MSM_MFS_STATUS_ERROR;
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        do
        {
            if (mfsLowDescArray[i].sessionHandle == session_handle)
            {
                *ppSession_desc = &(mfsLowDescArray[i]);
                bIsFound = XTRUE;

                XDEBUG_TRACE2_2("Session (handle=%#x) found in element=%d", session_handle, i);
            }
            else
            {
                i++;
            }
        } while ( (i< g_MaxOpenSessions) && (bIsFound == XFALSE));

        if (bIsFound == XFALSE)
        {
            XDEBUG_WARN1_1("Session handle(%#x) not found", session_handle);
            sysStatus = MSM_MFS_STATUS_INVALID_SESSION_HANDLE;
        }
    }

    return (sysStatus);
}



static SYSTEM_STATUS MFSLO_GetSessionDescByFileId(_in_ MFS_STORAGE_DB_CONTEXT_ID            dbConId,
                                                  _in_ MFS_STORAGE_ENTITY_ID                entityId,
                                                  _out_ MFS_LOW_SESSION_DESCRIPTOR        **ppSession_desc)
{
    SYSTEM_STATUS           sysStatus = MSM_MFS_STATUS_OK;
    uint32_t                i = 0U;
    XBOOL                   bIsFound = XFALSE;

    XDEBUG_DEFINE_FUNC_INFO("MFSLO_GetSessionDescByFileId");

    XDEBUG_TRACE1_1("Start. EntityId=%#x", entityId);

    if (NULL == ppSession_desc)
    {
        XDEBUG_ERR2_0("NULL Pointer");
        sysStatus = MSM_MFS_STATUS_ERROR;
    }

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        do
        {
            if (   (mfsLowDescArray[i].entityId == entityId)
                && (mfsLowDescArray[i].dbConId == dbConId))
            {
                *ppSession_desc = &(mfsLowDescArray[i]);
                bIsFound = XTRUE;

                XDEBUG_TRACE1_1("Session found in element=%d",i);
            }
            else
            {
                i++;
            }
        } while( (i< g_MaxOpenSessions) && (bIsFound == XFALSE));

        if (bIsFound == XFALSE)
        {
            XDEBUG_TRACE1_2("Session not found for entityId=%d, dbConId=%d",
                entityId, dbConId);
            sysStatus = MSM_MFS_STATUS_INVALID_SESSION_HANDLE;
        }
    }
    return (sysStatus);
}

static SYSTEM_STATUS MFSLO_GetSessionDescByName(_in_ const MFS_LOW_FILE_NAME file_name,
                                                _out_ MFS_LOW_SESSION_DESCRIPTOR** ppSession_desc)
{
    SYSTEM_STATUS       sysStatus = MSM_MFS_STATUS_OK;
    uint32_t            i = 0U;
    XBOOL               bIsFound = XFALSE;

    XDEBUG_DEFINE_FUNC_INFO("MFSLO_GetSessionDescByName");
    XDEBUG_TRACE1_1("Start.. file_name=%s", file_name);

    if (NULL == ppSession_desc)
    {
        XDEBUG_ERR2_0("NULL Pointer");
        sysStatus = MSM_MFS_STATUS_ERROR;
    }

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        do
        {
            if (!(strcmp((char*)mfsLowDescArray[i].fileName, (char*)file_name )))
            {
                *ppSession_desc = &(mfsLowDescArray[i]);
                bIsFound = XTRUE;

                XDEBUG_TRACE1_2("Name (%s) found in element=%d", file_name, i);
            }
            else
            {
                i++;
            }
        } while( (i< g_MaxOpenSessions) && (bIsFound == XFALSE));

        if (bIsFound == XFALSE)
        {
            XDEBUG_TRACE1_1("Name (%s) not found", file_name);
            sysStatus = MSM_MFS_STATUS_INVALID_NAME;
        }
    }
    return (sysStatus);
}

static SYSTEM_STATUS MFSLO_GetSessionHandleByName(_in_ const MFS_LOW_FILE_NAME file_name,
                                                  _in_ MFS_LOW_FILE_TYPE file_type,
                                                  _out_ XBOOL* bIs_found,
                                                  _out_ MFS_LOW_SESSION_HANDLE* session_handle )
{

    SYSTEM_STATUS                        sysStatus = MSM_MFS_STATUS_OK;
    MFS_LOW_SESSION_DESCRIPTOR          *pSessionDesc = NULL ;

    XDEBUG_DEFINE_FUNC_INFO("MFSLO_GetSessionHandleByName");
    XDEBUG_TRACE1_2("Start file_name=%s, file_type=%s", file_name, MFS_LOW_FILE_TYPE_STR[file_type]);

    if (NULL == bIs_found)
    {
        XDEBUG_ERR2_0(" bIs_found is a NULL Pointer");
        sysStatus = MSM_MFS_STATUS_ERROR;
    }

    if (NULL == session_handle)
    {
        XDEBUG_ERR2_0(" session_handle is a NULL Pointer");
        sysStatus = MSM_MFS_STATUS_ERROR;
    }

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSLO_GetSessionDescByName(file_name, &pSessionDesc);
    }
    if (sysStatus == MSM_MFS_STATUS_INVALID_NAME)
    {
        *bIs_found = XFALSE;
        XDEBUG_TRACE1_1(" MFSLO_GetSessionDescByName failed for fileName=%s",file_name);
        sysStatus = MSM_MFS_STATUS_OK;
    }
    else
    {
        *session_handle = pSessionDesc->sessionHandle;
        *bIs_found = XTRUE;
    }

    return (sysStatus);
}


static SYSTEM_STATUS MFSLO_InitDesc( MFS_LOW_SESSION_DESCRIPTOR *pSessionDesc)
{
    SYSTEM_STATUS  sysStatus = MSM_MFS_STATUS_OK;

    XDEBUG_DEFINE_FUNC_INFO("MFSLO_InitDesc");

    if (NULL == pSessionDesc)
    {
        XDEBUG_ERR2_0(" pSessionDesc is a NULL pointer !");
        sysStatus = MSM_MFS_STATUS_ERROR;
    }
    else
    {
        pSessionDesc->entityId              = MFS_STORAGE_ENTITY_ID_INVALID;
        pSessionDesc->dbConId               = MFS_STORAGE_DB_CONTEXT_ID_INVALID;
        pSessionDesc->sessionClients        = (XUCHAR)MFS_LOW_CLIENT_ID_INVALID;
        pSessionDesc->sessionHandle         = MFS_LOW_SESSION_HANDLE_ILLEGAL;
        pSessionDesc->isDbCacheValid        = XFALSE;
        pSessionDesc->isResponseCacheValid  = XFALSE;
        pSessionDesc->segNum                = 0;
        pSessionDesc->segments              = NULL;
        strcpy((char*)pSessionDesc->fileName, "");
        MFSUTIL_SetInvalid64(&(pSessionDesc->FSReqRangeEnd));
        MFSUTIL_SetInvalid64(&(pSessionDesc->FSReqRangeStart));
        XI64SetLong(&pSessionDesc->startTime, 0, 0U);
        XI64SetLong(&pSessionDesc->endTime, 0, 0U);
        XI64SetLong(&pSessionDesc->startByte, 0, 0U);
        XI64SetLong(&pSessionDesc->endByte, 0, 0U);
    }

    return (sysStatus);
}


void MFS_LOW_INTERNAL_NotifyVfileChanged(MFS_STORAGE_DB_CONTEXT_ID          dbConId,
                                         MFS_STORAGE_ENTITY_ID              vfileId)
{
    SYSTEM_STATUS status = MSM_MFS_STATUS_OK;
    MFS_LOW_SESSION_DESCRIPTOR *pSession;
    XDEBUG_DEFINE_FUNC_INFO("NotifyVfileChanged");

    status = MFSLO_GetSessionDescByFileId(dbConId, vfileId, &pSession);
    XDEBUG_IF_ERROR_1(status, "Session not found for vfileId=%#x", vfileId);

    if (SYSTEM_STATUS_IS_OK(status))
    {
        pSession->isDbCacheValid = XFALSE;
        pSession->isResponseCacheValid = XFALSE;
        XDEBUG_TRACE1_1("Invalidating cache status for vfileId=%#x", vfileId);
    }
}

static SYSTEM_STATUS MFSLO_UpdateSegmentCache(MFS_LOW_SESSION_DESCRIPTOR *session, MFS_STORAGE_ENTITY_ID shrecId)
{
    SYSTEM_STATUS status = MSM_MFS_STATUS_OK;
    XBOOL         isAllocated = XFALSE;
    XDEBUG_DEFINE_FUNC_INFO("MFSLO_UpdateSegmentCache");

    if (session->isDbCacheValid != XTRUE)
    {
        if (session->segNum > 0)
        {
            MFSMemFree((void**)(&session->segments));
            session->segNum = 0;
        }
        status = MFSUTIL_AllocateShrecSegmentsArray(session->dbConId, shrecId,
            &session->segments, &session->segNum, &isAllocated);
        XDEBUG_IF_ERROR_1(status, "MFSUTIL_AllocateShrecSegmentsArray failed for shrecId=%#x",
            shrecId);

        if (SYSTEM_STATUS_IS_OK(status))
        {
            session->isDbCacheValid = XTRUE;
        }
    }

    return status;
}

static SYSTEM_STATUS MFSLO_GetBoundaries(MFS_LOW_SESSION_DESCRIPTOR *session,
                                          XI64                     positionBytes,
                                          XI64                    *pStartByte,
                                          XI64                    *pStartTime,
                                          XI64                    *pEndByte,
                                          XI64                    *pEndTime)
{
    SYSTEM_STATUS                   status = MSM_MFS_STATUS_OK;
    MSM_MFS_INTERNAL_ENTITY_TYPE    entityType = MSM_MFS_INTERNAL_ENTITY_TYPE_INVALID;
    int                             segmentIndex;
    MFS_STORAGE_SHREC_SEGMENT_DATA  *segs = NULL;
    XBOOL                           boundFound = XFALSE, isGc = XFALSE;
    MFS_STORAGE_VFILE_DATA          vfileData;
#ifdef MFS_XDEBUG
    MFS_HEX64                       buff, buff1, buff2, buff3, buff4;
#endif
    XBOOL                           startBytesGreaterPosition;
    XBOOL                           postionBytesGreaterEnd;

    XDEBUG_DEFINE_FUNC_INFO("MFSLO_GetBoundaries");

    /* get shrec or vfile entity type based on the ID as it is not in the SESSION_DESCRIPTOR */
    status = MFS_STORAGE_GetEntityTypeById(session->entityId, &entityType);
    XDEBUG_IF_ERROR_1(status, "MFS_STORAGE_GetEntityTypeById failed with entityId=%#x", session->entityId);

    if(SYSTEM_STATUS_IS_OK(status) && (entityType != MSM_MFS_INTERNAL_ENTITY_TYPE_VFILE))
    {
        XDEBUG_ERR2_0("Called with shrec");
        status = MSM_MFS_STATUS_INVALID_SESSION_HANDLE;
    }

    /* get the vfile data in order to know the vfile boundaries
    */
    if (SYSTEM_STATUS_IS_OK(status))
    {
        status = MFS_STORAGE_GetVfileData(session->dbConId, session->entityId, &vfileData);
        XDEBUG_IF_ERROR_1(status, " MFS_STORAGE_GetVfileData failed for vfileId=%d",
            session->entityId);
    }

    /* first of all, check that the position in the vfile. */
    if (SYSTEM_STATUS_IS_OK(status))
    {
        if (MFSUTIL_IsInvalid64(positionBytes) != XTRUE)
        {
            startBytesGreaterPosition = XI64GR(&vfileData.vfileMdiStartBytes, &positionBytes);
            postionBytesGreaterEnd    = XI64GR(&positionBytes, &vfileData.vfileMdiEndBytes);

            if (startBytesGreaterPosition || postionBytesGreaterEnd)
            {
                XDEBUG_ERR2_3(" the given position isn't in the played vfile: pos=%s, vStart=%s, vEnd=%s",
                    MFS_UTIL_XI64ToChar(&positionBytes, buff),
                    MFS_UTIL_XI64ToChar(&vfileData.vfileMdiStartBytes, buff2),
                    MFS_UTIL_XI64ToChar(&vfileData.vfileMdiEndBytes, buff3));

                status = MSM_MFS_STATUS_OUT_OF_VFILE_BOUND;
            }
        }
        else
        {
            /* Check if the specified position is an invalid value. If yes, return the
            vfile content boundaries.  This is a requirement from the MDI team. */

            status = MFSLO_UpdateSegmentCache(session, vfileData.vfileShrecId);
            XDEBUG_IF_ERROR_0(status, "MFSLO_UpdateSegmentCache failed");

            /* get the real boundaries of the content into the vfile
            (there could be holes immediatly after/before the vstart/vend)
            */
            if (SYSTEM_STATUS_IS_OK(status))
            {
                status = MFSUTIL_GetVfileContentBoundaries (&vfileData, session->segNum, session->segments,
                    pStartByte, pEndByte,
                    pStartTime, pEndTime,
                    NULL, NULL);
                XDEBUG_IF_ERROR_2(status, "MFSUTIL_GetVfileContentBoundaries for vfileId=%#x, numSegs=%d",
                    vfileData.vfileId, session->segNum);
            }

            boundFound = XTRUE;

            if (SYSTEM_STATUS_IS_OK(status))
            {
                XDEBUG_TRACE1_5(" returned the vfile content boundaries (pos=%s): startByte=%s, endBytes=%s, startTime=%s, endTime=%s",
                    MFS_UTIL_XI64ToChar(&positionBytes, buff),
                    MFS_UTIL_XI64ToChar(pStartByte, buff1),
                    MFS_UTIL_XI64ToChar(pEndByte, buff2),
                    MFS_UTIL_XI64ToChar(pStartTime, buff3),
                    MFS_UTIL_XI64ToChar(pEndTime, buff4));
            }
        }
    }

    if (boundFound == XFALSE)
    {
        /* Bring the list of shrec segments */
        if (SYSTEM_STATUS_IS_OK(status))
        {
            status = MFSLO_UpdateSegmentCache(session, vfileData.vfileShrecId);
            XDEBUG_IF_ERROR_0(status, "MFSLO_UpdateSegmentCache failed");

            segs = session->segments;
        }

        /* Check if the position is in a GC hole or in a valid segment.
        If the position is in a hole, return an error status.
        If the position in in a valid segment, the segmentIndex which is returned
        is of the relevant segment.
        */
        if (SYSTEM_STATUS_IS_OK(status))
        {
            status = MFSUTIL_CheckPositionBytesInShrecSegments(session->segNum, session->segments, positionBytes, &isGc, &segmentIndex);
            XDEBUG_IF_ERROR_2(status, " MFSUTIL_CheckPositionBytesInShrecSegments for shrecId=%#x, position=%s (bytes)",
                vfileData.vfileShrecId,
                MFS_UTIL_XI64ToChar(&positionBytes, buff));
        }

        if (SYSTEM_STATUS_IS_OK(status) && (isGc == XTRUE))
        {
            XDEBUG_ERR2_2(" vfileId=%#x, the given position is in a GC hole. offset=%s (bytes)",
                session->entityId,
                MFS_UTIL_XI64ToChar(&positionBytes, buff));

            status = MSM_MFS_STATUS_OUT_OF_VFILE_BOUND;
        }

        if (SYSTEM_STATUS_IS_OK(status))
        {
            /* return the boundaries of the segment and
               check that it is into the vfile boundaries
            */
            XI64Set(pStartTime, MAX64(&segs[segmentIndex].segStartTime, &vfileData.vfileMdiStartTime));
            XI64Set(pStartByte, MAX64(&segs[segmentIndex].segStartBytes, &vfileData.vfileMdiStartBytes));

            XI64Set(pEndTime, MIN64(&vfileData.vfileMdiEndTime, &segs[segmentIndex].segEndTime));
            XI64Set(pEndByte, MIN64(&vfileData.vfileMdiEndBytes, &segs[segmentIndex].segEndBytes));
        }
    }

    XDEBUG_TRACE1_5(" returned boundaries for pos=%s: startTime=%s, endTime=%s, startBytes=%s, endBytes=%s",
        MFS_UTIL_XI64ToChar(&positionBytes, buff),
        MFS_UTIL_XI64ToChar(pStartTime, buff1),
        MFS_UTIL_XI64ToChar(pEndTime, buff2),
        MFS_UTIL_XI64ToChar(pStartByte, buff3),
        MFS_UTIL_XI64ToChar(pEndByte, buff4));

    return status;
}


SYSTEM_STATUS MFS_LOW_SmoothStreamingDownloadStarted(MFS_LOW_SESSION_HANDLE session_handle)
{
    SYSTEM_STATUS                   sysStatus     = MSM_MFS_STATUS_OK;
    int                             semStatus     = NDS_OS_STATUS_OK;
    MFS_LOW_SESSION_DESCRIPTOR      *pSessionDesc = NULL;
    MFS_STORAGE_ENTITY_ID           vfileId       = MFS_STORAGE_ENTITY_ID_INVALID;
    MFS_STORAGE_DB_CONTEXT_ID       dbConId       = MFS_STORAGE_DB_CONTEXT_ID_INVALID;
    MSM_MFS_INTERNAL_ENTITY_TYPE    entityType    = MSM_MFS_INTERNAL_ENTITY_TYPE_INVALID;
    XI64                            invalid64, zero64;
    MFS_STORAGE_VFILE_DATA          vfileData;

    XDEBUG_DEFINE_FUNC_INFO("MFS_LOW_SmoothStreamingDownloadStarted");

    REQUEST_MFS_LOW_SEMAPHORE(semStatus, sysStatus);

    MFSUTIL_SetInvalid64(&invalid64);
    XI64SetLong(&zero64, 0, 0U);

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSLO_GetSessionDescByHandle(session_handle, &pSessionDesc);
        XDEBUG_IF_ERROR_1(sysStatus, "MFSLO_GetSessionDescByHandle failed for sessionHandle=%d", session_handle);
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        XDEBUG_TRACE1_2("sessionHandle=%d, shrecId=%#x", session_handle, pSessionDesc->entityId);
        sysStatus = MFS_STORAGE_GetEntityTypeById(pSessionDesc->entityId, &entityType);
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        if (MSM_MFS_INTERNAL_ENTITY_TYPE_VFILE == entityType)
        {
            vfileId = pSessionDesc->entityId;
            dbConId = pSessionDesc->dbConId;
        }
        else
        {
            XDEBUG_ERR2_2("Entity type not supported entityId=%#x, entityType=%d", pSessionDesc->entityId, entityType);
            sysStatus = MSM_MFS_STATUS_NOT_SUPPORTED;
        }
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFS_STORAGE_GetVfileData(dbConId, vfileId, &vfileData);
        XDEBUG_IF_ERROR_2(sysStatus, "MFS_STORAGE_GetVfileData failed for vfileId=%#x dbConId=%d",
            vfileId, dbConId);
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus)) /* set shrec end to invalid */
    {
        sysStatus = MFSUTIL_SetShrecEnd(dbConId, vfileData.vfileShrecId, &invalid64, &invalid64);
        XDEBUG_IF_ERROR_0(sysStatus, "MFSUTIL_SetShrecEnd failed");
    }

    /* if never started downloading change vfile start to zero */
    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        if (XTRUE == MFSUTIL_IsInvalid64(vfileData.vfileMdiStartBytes))
        {
            sysStatus = MFSUTIL_SetVfileStart(dbConId, vfileId, &zero64, &zero64);
            XDEBUG_IF_ERROR_0(sysStatus, "MFSUTIL_SetVfileStart failed");
        }
    }

    /* if needed set vfile end to invalid */
    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        if (XFALSE == MFSUTIL_IsInvalid64(vfileData.vfileMdiEndBytes))
        {
            sysStatus = MFSUTIL_SetVfileEnd(dbConId, vfileId, &invalid64, &invalid64);
            XDEBUG_IF_ERROR_0(sysStatus, "MFSUTIL_SetShrecEnd failed");
        }
    }

    RELEASE_MFS_LOW_SEMAPHORE(semStatus);

    return (sysStatus);
}

SYSTEM_STATUS MFS_LOW_SmoothStreamingDownloadStopped(MFS_LOW_SESSION_HANDLE session_handle)
{
    SYSTEM_STATUS                   sysStatus     = MSM_MFS_STATUS_OK;
    int                             semStatus     = NDS_OS_STATUS_OK;
    MFS_LOW_SESSION_DESCRIPTOR      *pSessionDesc = NULL;
    MFS_STORAGE_ENTITY_ID           vfileId       = MFS_STORAGE_ENTITY_ID_INVALID;
    MFS_STORAGE_DB_CONTEXT_ID       dbConId       = MFS_STORAGE_DB_CONTEXT_ID_INVALID;
    MSM_MFS_INTERNAL_ENTITY_TYPE    entityType    = MSM_MFS_INTERNAL_ENTITY_TYPE_INVALID;
    MFS_STORAGE_VFILE_DATA          vfileData;
    MFS_STORAGE_SHREC_DATA          shrecData;

    XDEBUG_DEFINE_FUNC_INFO("MFS_LOW_SmoothStreamingDownloadStopped");

    REQUEST_MFS_LOW_SEMAPHORE(semStatus, sysStatus);

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSLO_GetSessionDescByHandle(session_handle, &pSessionDesc);
        XDEBUG_IF_ERROR_1(sysStatus, "MFSLO_GetSessionDescByHandle failed for sessionHandle=%d", session_handle);
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        XDEBUG_TRACE1_2("sessionHandle=%d, shrecId=%#x", session_handle, pSessionDesc->entityId);
        sysStatus = MFS_STORAGE_GetEntityTypeById(pSessionDesc->entityId, &entityType);
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        if (MSM_MFS_INTERNAL_ENTITY_TYPE_VFILE == entityType)
        {
            vfileId = pSessionDesc->entityId;
            dbConId = pSessionDesc->dbConId;
        }
        else
        {
            XDEBUG_ERR2_2("Entity type not supported entityId=%#x, entityType=%d", pSessionDesc->entityId, entityType);
            sysStatus = MSM_MFS_STATUS_NOT_SUPPORTED;
        }
    }

    pSessionDesc = NULL; /* finish with session pointer - don't use outside lock */
    RELEASE_MFS_LOW_SEMAPHORE(semStatus); /* release session lock before calling external MDI/DLI APIs */

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFS_STORAGE_GetVfileData(dbConId, vfileId, &vfileData);
        XDEBUG_IF_ERROR_2(sysStatus, "MFS_STORAGE_GetVfileData failed for vfileId=%#x dbConId=%d",
            vfileId, dbConId);
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFS_STORAGE_GetShrecData(dbConId, vfileData.vfileShrecId, &shrecData);
        XDEBUG_IF_ERROR_2(sysStatus, "MFS_STORAGE_GetShrecData failed for ShrecId=%#x dbConId=%d",
            vfileData.vfileShrecId, dbConId);
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        if (XTRUE == MFSUTIL_IsInvalid64(vfileData.vfileMdiStartBytes))
        {
            XDEBUG_ERR2_4("Download has not started for vfileId=%#x shrecId=%#x, Status=%d, Type=%d",
                vfileId, shrecData.shrecId, shrecData.shrecStatus, shrecData.shrecType);
            sysStatus = MSM_MFS_STATUS_RECORD_NOT_STARTED; /* never started */
        }
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        /* Set the Shrec and Vfile end. */
        sysStatus = MFSUTIL_SetEndPosition(dbConId, vfileData.vfileShrecId, vfileId, &shrecData, XTRUE);
    }

    return (sysStatus);
}

/*===========================================================================*/
SYSTEM_STATUS  MFS_LOW_SRVS_Get_SpanEx(SYSTEMLOCATOR_Handle        vfile_locator,
                                       XI64                        position,
                                       XBOOL                       isPosInBytes,
                                       XBOOL                      *pIsGc,
                                       XI64                       *pStartBytes,
                                       XI64                       *pStartTime,
                                       XI64                       *pEndBytes,
                                       XI64                       *pEndTime,
                                       MFS_LOW_REQUEST_STATUS     *pReq_status)
{
    SYSTEM_STATUS                        sysStatus = MSM_MFS_STATUS_OK;
    int                                  semStatus = NDS_OS_STATUS_OK;
    MFS_STORAGE_ENTITY_ID                vfileId;
    MFS_STORAGE_DB_CONTEXT_ID            dbConId;
    MFS_STORAGE_VFILE_DATA               vfileData;

    XDEBUG_DEFINE_FUNC_INFO("MFS_LOW_SRVS_Get_SpanEx");
    XDEBUG_TRACE1_0("Start");

    REQUEST_MFS_LOW_SEMAPHORE(semStatus, sysStatus);

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSUTIL_GetVfileIdByVfileLocator (vfile_locator, &vfileId);
        XDEBUG_IF_ERROR_1(sysStatus, "MFSUTIL_GetVfileIdByVfileLocator failed for vfile locator=%#x", vfile_locator);
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSUTIL_GetDbConIdByVfileLocator (vfile_locator, &dbConId);
        XDEBUG_IF_ERROR_1(sysStatus, "MFSUTIL_GetDbConIdByVfileLocator failed for vfile locator=%#x", vfile_locator);
    }

    /* get the vfile data in order to know the vfile boundaries */
    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFS_STORAGE_GetVfileData(dbConId, vfileId, &vfileData);
        XDEBUG_IF_ERROR_2(sysStatus, "MFS_STORAGE_GetVfileData failed for vfileId=%d, dbConId=%d", vfileId, dbConId);
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFS_LOW_INTERNAL_Get_SpanEx(dbConId, &vfileData, position, isPosInBytes, pIsGc,
                                 pStartBytes, pStartTime, pEndBytes, pEndTime, pReq_status);
    }

    RELEASE_MFS_LOW_SEMAPHORE(semStatus);

    return sysStatus;
}

/*===========================================================================*/
/* Note: Also called from MSM_MFS  */
SYSTEM_STATUS MFS_LOW_INTERNAL_Get_SpanEx( MFS_STORAGE_DB_CONTEXT_ID       dbConId,
                                           const MFS_STORAGE_VFILE_DATA    *pVfileData,
                                           XI64                            position,
                                           XBOOL                           isPosInBytes,
                                           XBOOL                           *pIsGc,
                                           XI64                            *pStartBytes,
                                           XI64                            *pStartTime,
                                           XI64                            *pEndBytes,
                                           XI64                            *pEndTime,
                                           MFS_LOW_REQUEST_STATUS          *pReq_status)
{
    SYSTEM_STATUS                        sysStatus = MSM_MFS_STATUS_OK;
    int                                  numSegs;
    MFS_STORAGE_SHREC_SEGMENT_DATA      *pShrecSegData = NULL;
    XBOOL                                bBuffAllocated = XFALSE;
    int                                  segmentIndex;
    XBOOL                                isGc = XFALSE;
    XI64                                 startTime;
    XI64                                 endTime;
    XI64                                 startBytes;
    XI64                                 endBytes;
    MFS_LOW_REQUEST_STATUS               reqStatus = MFS_LOW_REQUEST_STATUS_INVALID;
    XI64                                 vStartContent;
    XI64                                 vEndContent;
    int                                  vstartSegIndex;
    int                                  vendSegIndex;
#ifdef MFS_XDEBUG
    MFS_HEX64                            buff, buff1, buff2, buff3, buff4;
#endif
    XBOOL                                startTimeGreaterPostion;
    XBOOL                                positionGreaterEndTime;
    XBOOL                                startBytesGreaterPosition;
    XBOOL                                positionGreaterEndBytes;

    XDEBUG_DEFINE_FUNC_INFO("MFS_LOW_INTERNAL_Get_SpanEx");
    XDEBUG_TRACE1_0("Start");

    XDEBUG_TRACE1_4("vfileId=%#x, dbConId=%d, position=%s %s", pVfileData->vfileId, dbConId, MFS_UTIL_XI64ToChar(&position, buff), ((isPosInBytes) ? "bytes" : "msec"));

    /* first of all, check that the position in the vfile. */
    if (XFALSE == isPosInBytes)
    {
        startTimeGreaterPostion  = XI64GR(&pVfileData->vfileMdiStartTime, &position);
        positionGreaterEndTime = XI64GR(&position, &pVfileData->vfileMdiEndTime);

        /*  ---------xxxxxxxxxxxxx-------- */
        /* Check if the position is inside the xxxxxxxxx area. */
        if (startTimeGreaterPostion || positionGreaterEndTime)
        {
            XDEBUG_TRACE1_3("given time position is outside of played vfile: pos=%s, vStart=%s, vEnd=%s",
                MFS_UTIL_XI64ToChar(&position, buff),
                MFS_UTIL_XI64ToChar(&pVfileData->vfileMdiStartTime, buff1),
                MFS_UTIL_XI64ToChar(&pVfileData->vfileMdiEndTime, buff2));

            sysStatus = MSM_MFS_STATUS_OUT_OF_VFILE_BOUND;
        }
    }
    else
    {
        startBytesGreaterPosition = XI64GR(&pVfileData->vfileMdiStartBytes, &position);
        positionGreaterEndBytes   = XI64GR(&position, &pVfileData->vfileMdiEndBytes);

        /*  ---------xxxxxxxxxxxxx-------- */
        /* Check if the position is inside the xxxxxxxxx area. */
        if (startBytesGreaterPosition || positionGreaterEndBytes)
        {
            XDEBUG_TRACE1_3("given byte position is outside of played vfile: pos=%s, vStart=%s, vEnd=%s",
                MFS_UTIL_XI64ToChar(&position, buff),
                MFS_UTIL_XI64ToChar(&pVfileData->vfileMdiStartBytes, buff1),
                MFS_UTIL_XI64ToChar(&pVfileData->vfileMdiEndBytes, buff2));

            sysStatus = MSM_MFS_STATUS_OUT_OF_VFILE_BOUND;
        }
    }


    /* Bring the list of shrec segments */
    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSUTIL_AllocateShrecSegmentsArray(dbConId, pVfileData->vfileShrecId,
                                                      &pShrecSegData,
                                                      &numSegs,
                                                      &bBuffAllocated);
        XDEBUG_IF_ERROR_2(sysStatus, "MFSUTIL_AllocateShrecSegmentsArray failed for shrecId=%#x, dbConId=%d",
                       pVfileData->vfileShrecId, dbConId);
    }

    /* get the real boundaries of the content into the vfile
      (there could be holes immediatly after/before the vstart/vend)
    */
    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSUTIL_GetVfileContentBoundaries (pVfileData, numSegs, pShrecSegData,
                                                       &vStartContent, &vEndContent,
                                                       NULL, NULL,
                                                       &vstartSegIndex, &vendSegIndex);
        XDEBUG_IF_ERROR_2(sysStatus, "MFSUTIL_GetVfileContentBoundaries for vfileId=%#x, numSegs=%d", pVfileData->vfileId, numSegs);
    }

    /* Check if the position is in a GC hole or in a valid segment.
       If the position is in a hole, the segmentIndex which is returned
       is the valid segment which is immediatly after the hole.
       If the position in in a valid segment, the segmentIndex which is returned
       is of the relevant segment.
    */
    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        if (XFALSE == isPosInBytes)
        {
            sysStatus = MFSUTIL_CheckPositionTimeInShrecSegments(numSegs, pShrecSegData, position, &isGc, &segmentIndex);
            XDEBUG_IF_ERROR_2(sysStatus, "MFSUTIL_CheckPositionTimeInShrecSegments for shrecId=%#x, position=%s (msecs)",
                           pVfileData->vfileShrecId, MFS_UTIL_XI64ToChar(&position, buff));
        }
        else
        {
            sysStatus = MFSUTIL_CheckPositionBytesInShrecSegments(numSegs, pShrecSegData, position, &isGc, &segmentIndex);
            XDEBUG_IF_ERROR_2(sysStatus, "MFSUTIL_CheckPositionBytesInShrecSegments for shrecId=%#x, position=%s (bytes)",
                           pVfileData->vfileShrecId, MFS_UTIL_XI64ToChar(&position, buff));
        }
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        if (isGc == XTRUE)
        {
            /* if the valid segment which is immediatly after the hole isn't the first one
               so the boundaries of the hole are the end of the previous valid segment and
               the start of the next valid segment.
            */
            if (segmentIndex > 0)
            {
                startBytes = pShrecSegData[segmentIndex-1].segEndBytes;
                startTime = pShrecSegData[segmentIndex-1].segEndTime;
            }
            else
            {
                /* if this is the first segment in the shrec at all,
                   it means that the hole in which the position is
                   contained begins from the shrec start which is 0 by definition.
                */
                XI64SetLong(&startBytes, 0, 0U);
                XI64SetLong(&startTime, 0, 0U);
            }

            endBytes = pShrecSegData[segmentIndex].segStartBytes;
            endTime = pShrecSegData[segmentIndex].segStartTime;
        }
        else /* isGC = XFALSE */
        {
            startBytes = pShrecSegData[segmentIndex].segStartBytes;
            startTime = pShrecSegData[segmentIndex].segStartTime;

            endBytes = pShrecSegData[segmentIndex].segEndBytes;
            endTime = pShrecSegData[segmentIndex].segEndTime;
        }

        /* Check that start and end are in the vfile boundaries.
           if not, change it in order to be in the vfile.
        */
        reqStatus = MFS_LOW_REQUEST_STATUS_INVALID;

        if (XI64GE(&pVfileData->vfileMdiStartBytes, &startBytes))
        {
            XI64Set(&startBytes, &pVfileData->vfileMdiStartBytes);

            reqStatus = MFS_LOW_REQUEST_STATUS_BOF;
            XDEBUG_TRACE1_0("Set BOF (bytes)");
        }

        if (XI64GE(&pVfileData->vfileMdiStartTime, &startTime))
        {
            XI64Set(&startTime, &pVfileData->vfileMdiStartTime);

            reqStatus = MFS_LOW_REQUEST_STATUS_BOF;
            XDEBUG_TRACE1_0("Set BOF (time)");
        }

        if (XI64GE(&endBytes, &pVfileData->vfileMdiEndBytes))
        {
            XI64Set(&endBytes, &pVfileData->vfileMdiEndBytes);

            reqStatus = (reqStatus | MFS_LOW_REQUEST_STATUS_EOF);
            XDEBUG_TRACE1_0("Set EOF (bytes)");
        }

        if (XI64GE(&endTime, &pVfileData->vfileMdiEndTime))
        {
            XI64Set(&endTime, &pVfileData->vfileMdiEndTime);

            reqStatus = (reqStatus | MFS_LOW_REQUEST_STATUS_EOF);
            XDEBUG_TRACE1_0("Set EOF (time)");
        }
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        if (pIsGc != NULL)
        {
            *pIsGc = isGc;
        }

        if (pStartBytes != NULL)
        {
            XI64Set(pStartBytes, &startBytes);
        }

        if (pStartTime != NULL)
        {
            XI64Set(pStartTime, &startTime);
        }

        if (pEndBytes != NULL)
        {
            XI64Set(pEndBytes, &endBytes);
        }

        if (pEndTime != NULL)
        {
            XI64Set(pEndTime, &endTime);
        }

        if (pReq_status != NULL)
        {
            *pReq_status = reqStatus;
        }
    }

    XDEBUG_TRACE1_9("returned for vfileId=%#x, position=%s %s: status=%d, isGC=%d, startBytes=%s, startTime=%s, endBytes=%s, endTime=%s",
        pVfileData->vfileId,
        MFS_UTIL_XI64ToChar(&position, buff),
        ((isPosInBytes) ? "bytes" : "msec"),
        ((pReq_status) ? *pReq_status : reqStatus),
        ((pIsGc) ? *pIsGc : isGc),
        ((pStartBytes) ? MFS_UTIL_XI64ToChar(pStartBytes, buff1) : MFS_UTIL_XI64ToChar(&startBytes, buff1)),
        ((pStartTime) ? MFS_UTIL_XI64ToChar(pStartTime, buff2) : MFS_UTIL_XI64ToChar(&startTime, buff2)),
        ((pEndBytes) ? MFS_UTIL_XI64ToChar(pEndBytes, buff3) : MFS_UTIL_XI64ToChar(&endBytes, buff3)),
        ((pEndTime) ? MFS_UTIL_XI64ToChar(pEndTime, buff4) : MFS_UTIL_XI64ToChar(&endTime, buff4)));


    /* if there was an allocation, free it */
    if (bBuffAllocated == XTRUE)
    {
        MFSMemFree ((void**)(&pShrecSegData));
    }

    return (sysStatus);
}



