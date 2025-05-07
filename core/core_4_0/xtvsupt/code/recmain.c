/*****************************************************************************
*  Copyright (c) 2001  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  Core4
*  Task/Module Name    :  XTV. Record
*  File Name           :  recmain.c
*  Author              :  Lee Edwards
*  Originated          :  15/10/03
*
*  Description         :  Functions to deal with Record
*                         issues and call the drivers.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.8  $$Author:   dharmendrap  $$Date:   Jul 04 2007 15:04:56  $
*
******************************************************************************/

/* ANSI includes */
#include <string.h>

/* General includes */
#include "type.h"
#include "xtvtypes.h"
#include "ucos.h"

/* HDI includes */
#include "device.h"
#include "hditype.h"
#include "hdidemux.h"
#include "hx_vcr.h"
#ifdef CDI
#include "hdishim_pvr.h"
#endif


/* API includes */
#include "apitype.h"
#include "apisvm.h"
#include "apixdbg.h"
#include "api_cmm.h"

/* Intermodule includes*/
#include "xtvfsapi.h"
#include "tv_core.h"
#include "database.h"
#include "xt_t048.h"
#include "xconn.h"
#include "xtvmaapi.h"
#include "enqutils.h"
#include "coredbg.h"
#include "dvb.h"
#include "cmi_cmm.h"
#ifdef ENABLE_BDL_SUPPORT
#include "cnpmon_core.h"
#endif
#ifdef SAM_API_SUPPORT
#include "sam.h"
#endif

/* Intramodule includes*/
#include "recevent.h"
#include "recmain.h"

#include "shim_ip.h"

/* This is defined all over the place! */
static char video_file[]="stream.str";

#ifdef XTVSER_ENABLE_ANDROID_PLATFORM
#define FILE_NAME_PREFIX    ""
#else
#define FILE_NAME_PREFIX    "\\"
#endif

#ifdef SAM_API_SUPPORT
#define XMW_SAM_CLIENT_ID (1)
#endif


typedef struct record_file
{
    XCONNECTION     xconnection;
    UBYTE           file_name[MAX_EVENT_FILE_NAME];
    TAG             file_tag;
    BOOLEAN drm_protected;
} RECORD_FILE;

/*MetaSavePMT fix*/
typedef struct recorded_pmt
{
    XCONNECTION     xconnection;
    MEMORY_TAG      pmt_tag;
    BOOLEAN         is_metadata_copied;
#ifdef STORE_EITPF_DURING_RECORD
    MEMORY_TAG      eitpf_tag;
    UBYTE           saved_eitpf_version;
#endif
    UBYTE           saved_pmt_version;
} RECORDED_PMT;


RECORDED_PMT recorded_pmt[XC_MAX_NUM_RECORD_XCONN];
RECORD_FILE record_files[XC_MAX_NUM_RECORD_FILES];

static STATUS GetRecFileByXconnection(XCONNECTION xconnection, RECORD_FILE **record_file);
static STATUS IsRecXconnMetaDataCopiedToHDD(XCONNECTION xconnection, BOOLEAN *p_metadata_copy_flag);

#ifdef ENABLE_BDL_SUPPORT
static void CoreSkipRecordRequest( XCONNECTION xcon, XI64 *last_written_offset, XI64 *last_buffered_offset );
#endif

/****************************************************************************
 *
 *  Function Name : InitRecordStructures
 *  Description   : Initialise record_files array slots as not used.
 *
 *  Parameters    : None
 *  Changes       : record_files
 *  Returns       : None
 *
 ******************************************************************************/
void InitRecordStructures(void)
{
    int i;

    for (i = 0; i < XC_MAX_NUM_RECORD_FILES; i++)
    {
        record_files[i].xconnection = XCONNECTION_INVALID;
        record_files[i].file_tag = NULL;
        record_files[i].drm_protected = FALSE;
    }
    for (i = 0; i < XC_MAX_NUM_RECORD_XCONN; i++)
    {
        recorded_pmt[i].xconnection = XCONNECTION_INVALID;
        recorded_pmt[i].saved_pmt_version = INVALID_PMT_VERSION;
#ifdef STORE_EITPF_DURING_RECORD
        recorded_pmt[i].saved_eitpf_version = INVALID_PMT_VERSION;
        recorded_pmt[i].eitpf_tag           = NULL;
#endif
        recorded_pmt[i].pmt_tag             = NULL;
        recorded_pmt[i].is_metadata_copied = FALSE;
    }
}

/****************************************************************************
 *
 *  Function Name : ActionDeleteFile
 *  Description   : Deletes file given in payload, called from PSC
 *
 *  Parameters    : payload - contains filename to delete
 *  Changes       :
 *  Returns       : OK if successful
 *
 ******************************************************************************/
STATUS ActionDeleteFile(void *payload)
{
    char path[MAX_EVENT_FILE_NAME + 5];
    XLOCATOR_FILE *file = ((REC_PL_PROGRAM_DELETE*)payload)->file;
    STATUS status;

    /*strcpy(path, "a:\\");*/
    strncpy(path, (char*)file->file_name, MAX_EVENT_FILE_NAME);
    path[MAX_EVENT_FILE_NAME-1]='\0';

#ifdef SAM_API_SUPPORT
    status = SAM_RmDir(XMW_SAM_CLIENT_ID, path);
#else
    status = XTVMA_DeleteRec(path);
#endif
    return(status);
}

/*******************************************************************************
 *
 *  Function Name : ActionOpenRecord
 *  Description   : Open the file for recording. We are ignoring the open mode
 *     passed by the PSC for now. If a future version of the PSC uses this
 *     parameter properly, the Core could use the value given in the XLOCATOR
 *     to pass the open mode into the drivers. For now we are making the
 *     decission based on the existence of the directory or not in the HDD.
 *
 *  Parameters    : PAYLOAD *payload - contains xconnection
 *
 *  Changes       : None
 *
 *  Returns       : OK
 *                  NOT_OK
 *
 ******************************************************************************/
STATUS ActionOpenRecord(void *payload)
{
    XCONNECTION xconnection = ((REC_PL_OPEN_RECORD*)payload)->xconnection;
    RECORD_FILE *rec_file;
    HDI_STATUS hdi_status = NOT_OK;
#ifndef XTVSER_ENABLE_ANDROID_PLATFORM
    char file_name[MAX_EVENT_FILE_NAME + sizeof(video_file) + 4];
#else
    char file_name[MAX_EVENT_FILE_NAME + 4];
#endif /* XTVSER_ENABLE_ANDROID_PLATFORM */
    Nboolean b_dir;
    XTVFSSTATUS xtvfs_status;
    UBYTE file_locator_tag;
#ifdef ENABLE_BDL_SUPPORT    
    UBYTE *p_file_name = NULL;  
#endif
    SHIM_OPEN_PARAMS open_rec_params;

    if (GetRecFileByXconnection(xconnection, &rec_file) == OK)
    {
        /* Create path with the name given by the PSC */
        strcpy(file_name, (char *)rec_file->file_name);

        if(XCGetConsumerLocatorTag(xconnection, &file_locator_tag) == OK)
        {

#ifdef ENABLE_BDL_SUPPORT
            if(XLOCATOR_TYPE_FILE_BDL == file_locator_tag)
            {
                BDL_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ActionOpenRecord", "BDL Record case"));

#ifndef CDI
                /* For HDI, we add the video file name */
                strcat(file_name, FILE_NAME_PREFIX);
#ifndef XTVSER_ENABLE_ANDROID_PLATFORM
                strcat(file_name, video_file);
#endif /* XTVSER_ENABLE_ANDROID_PLATFORM */
                p_file_name = (UBYTE *)file_name;

#endif
                /*Inform CNPMON about the BDL recording start, with CNPMON interface ,*/
                (void)CNPMON_StartConnection(xconnection,XCON_TYPE_LOCAL_BDL_RECORD,(XUCHAR *)file_name);

                open_rec_params.open_params.rec_params.disk_path = p_file_name;
                open_rec_params.open_params.rec_params.content_encryption_type = ((rec_file->drm_protected==XTRUE) ? SHIM_ENCRYPTION_TYPE_DRM : SHIM_ENCRYPTION_TYPE_CA);
                open_rec_params.open_params.rec_params.open_mode = FILE_LINEAR_APPEND;

                hdi_status = HDISHIM_OpenRecordXt(xconnection, &open_rec_params, &rec_file->file_tag);

                if (hdi_status != OK)
                {
                    open_rec_params.open_params.rec_params.open_mode = FILE_LINEAR_NEW;

                    hdi_status = HDISHIM_OpenRecordXt(xconnection, &open_rec_params, &rec_file->file_tag);
                 }
            }
            else
#endif /* ENABLE_BDL_SUPPORT */
            {
#ifdef SAM_API_SUPPORT
                xtvfs_status = SAM_IsDir(XMW_SAM_CLIENT_ID,(XCHAR *)file_name, (XBOOL *)&b_dir);
#else
                xtvfs_status = XTVFS_IsDir(file_name, &b_dir);
#endif    

                /* If directory exists, open file to append */
                if ((xtvfs_status == XTVFS_SUCCEED) && (b_dir == TRUE))
                {
                    /* Add video file name */
                    strcat(file_name, FILE_NAME_PREFIX);
#ifndef XTVSER_ENABLE_ANDROID_PLATFORM
                    strcat(file_name, video_file);
#endif /* XTVSER_ENABLE_ANDROID_PLATFORM */

                    open_rec_params.open_params.rec_params.disk_path = file_name;
                    open_rec_params.open_params.rec_params.content_encryption_type = ((rec_file->drm_protected==XTRUE) ? SHIM_ENCRYPTION_TYPE_DRM : SHIM_ENCRYPTION_TYPE_CA);
                    open_rec_params.open_params.rec_params.open_mode = FILE_LINEAR_APPEND;

                    hdi_status = HDISHIM_OpenRecordXt(xconnection, &open_rec_params, &rec_file->file_tag);

                    if (hdi_status != OK)
                    {
                        open_rec_params.open_params.rec_params.open_mode = FILE_LINEAR_NEW;

                        hdi_status = HDISHIM_OpenRecordXt(xconnection, &open_rec_params, &rec_file->file_tag);
                    }
                }
                else /* Otherwise, create directory and file */
                {
#ifdef SAM_API_SUPPORT
                    xtvfs_status = SAM_MkDir(XMW_SAM_CLIENT_ID,(XCHAR *)file_name);
#else
                    xtvfs_status = XTVFS_MkDir(file_name);
#endif    

                    if (xtvfs_status == XTVFS_SUCCEED)
                    {
                        /* Add video file name */
                        strcat(file_name, FILE_NAME_PREFIX);
#ifndef XTVSER_ENABLE_ANDROID_PLATFORM
                        strcat(file_name, video_file);
#endif /* XTVSER_ENABLE_ANDROID_PLATFORM */
                        open_rec_params.open_params.rec_params.disk_path = file_name;
                        open_rec_params.open_params.rec_params.content_encryption_type = ((rec_file->drm_protected==XTRUE) ? SHIM_ENCRYPTION_TYPE_DRM : SHIM_ENCRYPTION_TYPE_CA);
                        open_rec_params.open_params.rec_params.open_mode = FILE_LINEAR_NEW;

                        hdi_status = HDISHIM_OpenRecordXt(xconnection, &open_rec_params, &rec_file->file_tag);
                    }
                }
            }
        }
    }
    else
    {
        XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionOpenRecord","XCONN_DBG - at[%u] GetRecFileByXconnection failed", OSTimeGet() ));
    }

    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionOpenRecord", "Returns %d for xconn %d",hdi_status,xconnection));
    return((STATUS)((hdi_status == OK) ? OK : NOT_OK));
}

/*****************************************************************************
 *
 *  Function Name : ActionStartRecord
 *  Description   : Starts recording using record_file for given xconnection
 *
 *  Parameters    : void *payload
 *
 *  Changes       : None
 *  Returns       : OK
 *                  NOT_OK
 *
 ******************************************************************************/
STATUS ActionStartRecord(void *payload)
{
    RECORD_FILE *rec_file;
    STATUS status = NOT_OK;
    BOOLEAN is_metadata_copied = FALSE;

    if (GetRecFileByXconnection(((REC_PL_START_RECORD*)payload)->xconnection, &rec_file) == OK)
    {
        if((OK == IsRecXconnMetaDataCopiedToHDD(((REC_PL_START_RECORD*)payload)->xconnection,
                                                 &is_metadata_copied)) &&
           (FALSE == is_metadata_copied))
        {
            status = SaveRecMetaDataToDisk(((REC_PL_START_RECORD*)payload)->xconnection);
        }

        status = HDIStartRecordXt(rec_file->file_tag);

        /* CQ 96052 -If HDIStartRecordXt() returns NOT_OK, HDIStopRecordXt() is not called. Due to this
         RASP and recording APIs are not stopped. */
        if (status != OK)
        {
            HDIStopRecordXt(rec_file->file_tag);
        }
    }

    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionStartRecord", "Returns %d for xconn %d",status,((REC_PL_START_RECORD*)payload)->xconnection));
    return (status);
}

/*****************************************************************************
 *
 *  Function Name : ActionStopRecord
 *  Description   : Stops recording using record_file for given xconnection
 *
 *  Parameters    : void *payload
 *
 *  Changes       : None
 *  Returns       : OK
 *                  NOT_OK
 *
 ******************************************************************************/
STATUS ActionStopRecord(void *payload)
{
    RECORD_FILE *rec_file;
    STATUS status = NOT_OK;

    if (GetRecFileByXconnection(((REC_PL_START_RECORD*)payload)->xconnection, &rec_file) == OK)
    {
        status = HDIStopRecordXt(rec_file->file_tag);
    }

    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionStopRecord", "Returns %d for xconn %d",status,((REC_PL_START_RECORD*)payload)->xconnection));
    return (status);
}

/*****************************************************************************
 *
 *  Function Name : ActionCloseRecordFile
 *  Description   : Closes file using record_file for given xconnection
 *
 *  Parameters    : void *payload
 *
 *  Changes       : None
 *  Returns       : OK
 *                  NOT_OK
 *
 ******************************************************************************/
STATUS ActionCloseRecordFile(void *payload)
{
    RECORD_FILE *rec_file;
    STATUS status = NOT_OK;

    if (GetRecFileByXconnection(((REC_PL_CLOSE_FILE*)payload)->xconnection, &rec_file) == OK)
    {
        status = HDICloseFileXt(rec_file->file_tag);

#ifdef ENABLE_BDL_SUPPORT
       (void)CNPMON_StopConnection(((REC_PL_CLOSE_FILE*)payload)->xconnection);
#endif

        rec_file->xconnection = XCONNECTION_INVALID;
        rec_file->file_tag = NULL;
    }
    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionCloseRecordFile", "Returns %d for xconn %d",status,((REC_PL_CLOSE_FILE*)payload)->xconnection));
    return (status);
}

/*****************************************************************************
 *
 *  Function Name : ActionResetRemux
 *  Description   : Stops the remux device and prepares it for start again
 *
 *  Parameters    : void *payload
 *
 *  Changes       : None
 *  Returns       : OK
 *                  NOT_OK
 *
 ******************************************************************************/

#if (defined(ENABLE_BDL_SUPPORT) && defined(CDI))

STATUS ActionResetRemux(void *payload)
{
    RECORD_FILE *rec_file = NULL;
    STATUS status = NOT_OK;
    UBYTE file_locator_tag;
    HDISHIM_PL_REMUX_RESET *pld = (HDISHIM_PL_REMUX_RESET *)payload;

    if((TRUE == XCIsXconnRunning(pld->xconnection)) &&
        (OK == GetRecFileByXconnection(pld->xconnection, &rec_file)))      /*Serialise the xconnection, Do reset remux only if xconn running*/
    {
        if(XCGetConsumerLocatorTag(pld->xconnection, &file_locator_tag) == OK)
        {
            if(XLOCATOR_TYPE_FILE_BDL == file_locator_tag)
            {
                BDL_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ActionResetRemux", "BDL Record case"));
                status = HDIStopRecordXt(rec_file->file_tag);
                status = HDISHIMFreeRecordXt(rec_file->file_tag);                  /*This is the series of SHIM calls (Stop,Free,Prepare,Start) for resetting the remux*/
                status = HDISHIMPrepareRecordXt(rec_file->file_tag);
                status = HDIStartRecordXt(rec_file->file_tag);        
            } 
        }
    }

    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionResetRemux", "Returns %d for xconn %d",status,((REC_PL_START_RECORD*)payload)->xconnection));
    return (status);
}

#endif


/****************************************************************************
 *
 *  Function Name : RecGetRecordFile
 *  Description   : Gets a slot for xconnection given and stores file_name on
 *                  it.
 *
 *  Parameters    : IN:  xconnection,  *file_name, drm_protected
 *                  OUT: none
 *  Changes       : playback_files
 *  Returns       : OK: file structure initialised
 *                  NOT_OK: no empty slots
 *
 ******************************************************************************/
STATUS RecGetRecordFile(XCONNECTION xconnection, UBYTE *file_name, BOOLEAN drm_protected)
{
	int i;
	STATUS status = NOT_OK;

	for (i = 0; i < XC_MAX_NUM_RECORD_FILES; i++)
	{
		if ((record_files[i].xconnection == xconnection))
		{
			memcpy(record_files[i].file_name, file_name, MAX_EVENT_FILE_NAME);
			record_files[i].drm_protected = drm_protected;
			status = OK;
			break;
		}
	}

	if(NOT_OK == status)
	{
		for (i = 0; i < XC_MAX_NUM_RECORD_FILES; i++)
		{
			if ((record_files[i].xconnection == XCONNECTION_INVALID))
			{
				record_files[i].xconnection = xconnection;
				memcpy(record_files[i].file_name, file_name, MAX_EVENT_FILE_NAME);
				record_files[i].drm_protected = drm_protected;
				status = OK;
				break;
			}
		}
	}

	return(status);
}

/****************************************************************************
 *
 *  Function Name : GetRecFileByXconnection
 *  Description   : Returns record_file structure for given xconnection.
 *
 *  Parameters    : IN:  xconnection
 *                  OUT: **record_file
 *  Changes       : None
 *  Returns       : OK:
 *                  NOT_OK: no record_file for given xconnection
 *
 ******************************************************************************/
STATUS GetRecFileByXconnection(XCONNECTION xconnection, RECORD_FILE **record_file)
{
    STATUS status = NOT_OK;
    int i;

    for (i = 0; i < XC_MAX_NUM_RECORD_FILES; i++)
    {
        if (record_files[i].xconnection == xconnection)
        {
            *record_file = record_files + i;
            status = OK;
            break;
        }
    }
    return(status);
}


/****************************************************************************
 *
 *  Function Name : GetRecPMTVersionByXconnection
 *  Description   : Returns version of PMT saved for given xconnection.
 *
 *  Parameters    : IN: xconnection
 *                      OUT: *pmt_version
 *  Changes       : None
 *  Returns       : OK:
 *                  NOT_OK: no match for given xconnection
 *
 ******************************************************************************/
STATUS GetRecPMTVersionByXconnection(XCONNECTION xconnection, UBYTE* pmt_version)
{
    STATUS status = NOT_OK;
    int i;

    for (i = 0; i < XC_MAX_NUM_RECORD_XCONN; i++)
    {
        if (recorded_pmt[i].xconnection == xconnection)
        {
            *pmt_version = recorded_pmt[i].saved_pmt_version;
            status = OK;
            break;
        }
    }

    XCONN_LEVEL1_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE,"GetRecPMTVersionByXconnection", 
                       "XCONN:%u PMT:%x status:%d",xconnection, *pmt_version, status ));

    return(status);
}

/****************************************************************************
 *
 *  Function Name : SetRecPMTVersionByXconnection
 *  Description   : Sets version of PMT saved for given xconnection.
 *
 *  Parameters    : IN: xconnection, pmt_version
 *  Changes       : saved_pmt_version
 *  Returns       : OK:
 *                  NOT_OK: no match for given xconnection
 *
 ******************************************************************************/

STATUS SetRecPMTVersionByXconnection(XCONNECTION xconnection, UBYTE pmt_version)
{
    STATUS status = NOT_OK;
    int i;
    
    XCONN_LEVEL1_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE,"SetRecPMTVersionByXconnection", 
                       "XCONN:%u PMT:%x",xconnection,pmt_version));
                       
    for (i = 0; i < XC_MAX_NUM_RECORD_XCONN; i++)
    {
        if (recorded_pmt[i].xconnection == xconnection)
        {
            recorded_pmt[i].saved_pmt_version = pmt_version;
            status = OK;
            break;
        }
    }
    return(status);
}

/****************************************************************************
 *
 *  Function Name : SetRecXconnection
 *  Description   : Stores xconnection no & initialises save PMT version in recorded_pmt[] .
 *
 *  Parameters    : IN: xconnection
 *  Changes       : recorded_pmt
 *  Returns       : OK:
 *                  NOT_OK: no slot available for the xconnection in recorded_pmt[] .
 *
 ******************************************************************************/

STATUS SetRecXconnection(XCONNECTION xconnection)
{
    int i;
    STATUS status = NOT_OK;

    for (i = 0; i < XC_MAX_NUM_RECORD_XCONN; i++)
    {
        if (recorded_pmt[i].xconnection == XCONNECTION_INVALID)
        {
            recorded_pmt[i].xconnection = xconnection;
         recorded_pmt[i].saved_pmt_version = INVALID_PMT_VERSION;
            recorded_pmt[i].pmt_tag             = NULL;
            recorded_pmt[i].is_metadata_copied = FALSE;
#ifdef STORE_EITPF_DURING_RECORD
            recorded_pmt[i].saved_eitpf_version = INVALID_PMT_VERSION;
            recorded_pmt[i].eitpf_tag           = NULL;
#endif
            status = OK;
            break;
        }
    }

    return(status);
}

/****************************************************************************
 *
 *  Function Name : ClearRecXconnection
 *  Description   : Clears xconnection no & saved PMT version in recorded_pmt[] .
 *
 *  Parameters    : IN: xconnection
 *  Changes       : recorded_pmt
 *  Returns       : OK:
 *                  NOT_OK: no match available for the xconnection in recorded_pmt[] .
 *
 ******************************************************************************/

STATUS ClearRecXconnection(XCONNECTION xconnection)
{
    int i;
    STATUS status = NOT_OK;

    for (i = 0; i < XC_MAX_NUM_RECORD_XCONN; i++)
    {
        if (recorded_pmt[i].xconnection == xconnection)
        {
            recorded_pmt[i].xconnection = XCONNECTION_INVALID;
         recorded_pmt[i].saved_pmt_version = INVALID_PMT_VERSION;
#ifdef STORE_EITPF_DURING_RECORD
            recorded_pmt[i].saved_eitpf_version = INVALID_PMT_VERSION;
            
            if ( recorded_pmt[i].eitpf_tag != NULL )
            {
                XCONN_LEVEL1_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE,"ClearRecXconnection", 
                                   "XCONN:%u EIT-PF:%x",xconnection, recorded_pmt[i].eitpf_tag ));
                       
                (void)CMIMemoryRelease(&(recorded_pmt[i].eitpf_tag));
                recorded_pmt[i].eitpf_tag = NULL;
            }
#endif
            if ( recorded_pmt[i].pmt_tag != NULL )
            {
                XCONN_LEVEL1_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE,"ClearRecXconnection", 
                                   "XCONN:%u PMT:%x",xconnection, recorded_pmt[i].pmt_tag ));
                (void)CMIMemoryRelease(&(recorded_pmt[i].pmt_tag));
                recorded_pmt[i].pmt_tag = NULL;
            }
            recorded_pmt[i].is_metadata_copied = FALSE;
            status = OK;
            break;
        }
    }

    return(status);
}

/****************************************************************************
 *
 *  Function Name : GetRecPmtTagByXconnection
 *  Description   : Gets the stored PMT tag for the given xconnection
 *
 *  Parameters    : IN: xconnection
 *  Changes       : recorded_pmt
 *  Returns       : OK:
 *                  NOT_OK: no slot available for the xconnection in recorded_pmt[] .
 *
 ******************************************************************************/
STATUS GetRecPmtTagByXconnection(XCONNECTION xconnection, void** tag )
{
    int i;
    STATUS status = NOT_OK;

    for (i = 0; i < XC_MAX_NUM_RECORD_XCONN; i++)
    {
        if (recorded_pmt[i].xconnection == xconnection)
        {
            *tag = recorded_pmt[i].pmt_tag;
            status = OK;
            break;
        }
    }

    XCONN_LEVEL1_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE,"GetRecPmtTagByXconnection", 
                       "XCONN:%u PMT:%x status:%d",xconnection, *tag, status ));

    return(status);
}

/****************************************************************************
 *
 *  Function Name : SetRecPmtTagByXconnection
 *  Description   : Sets the PMT tag for the given xconnection
 *
 *  Parameters    : IN: xconnection
 *  Changes       : recorded_pmt
 *  Returns       : OK:
 *                  NOT_OK: no slot available for the xconnection in recorded_pmt[] .
 *
 ******************************************************************************/
STATUS SetRecPmtTagByXconnection(XCONNECTION xconnection, void* tag )
{
    int i;
    STATUS status = NOT_OK;

    XCONN_LEVEL3_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE,"SetRecPmtTagByXconnection", 
                       "XCONN:%u PMT:%x",xconnection, tag ));

    for (i = 0; i < XC_MAX_NUM_RECORD_XCONN; i++)
    {
        if (recorded_pmt[i].xconnection == xconnection)
        {
            if ( recorded_pmt[i].pmt_tag != NULL )
            {
                XCONN_LEVEL1_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE,"SetRecPmtTagByXconnection", 
                       "Freed: XCONN:%u; PMT:%x",xconnection, recorded_pmt[i].pmt_tag ));
                (void)CMIMemoryRelease ( &(recorded_pmt[i].pmt_tag) );
            }
            recorded_pmt[i].pmt_tag = (MEMORY_TAG)tag;
            status = OK;
            break;
        }
    }

    return(status);
}

/****************************************************************************
 *
 *  Function Name : IsRecXconnMetaDataCopiedToHDD
 *  Description   : This function provides metadata copy flag information if 
 *                  recording xconnection is active.
 *
 *  Parameters    : IN: xconnection
 *  Changes       : OUT p_metadata_copy_flag
 *  Returns       : OK:
 *                  NOT_OK: no slot available for the xconnection in recorded_pmt[].
 *
 ******************************************************************************/
static STATUS IsRecXconnMetaDataCopiedToHDD(XCONNECTION xconnection, BOOLEAN *p_metadata_copy_flag)
{
    STATUS status = NOT_OK;
    int i;
    
    XCONN_LEVEL3_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE,"IsRecXconnMetaDataCopiedToHDD", 
                       "XCONN:%u",xconnection));

    if(NULL != p_metadata_copy_flag)
    {
        *p_metadata_copy_flag = FALSE;
        for (i = 0; i < XC_MAX_NUM_RECORD_XCONN; i++)
        {
            if (recorded_pmt[i].xconnection == xconnection)
            {
                *p_metadata_copy_flag = recorded_pmt[i].is_metadata_copied;
                status = OK;
                break;
            }
        }
        XCONN_LEVEL3_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE,"IsRecXconnMetaDataCopiedToHDD", 
                           "index:%u md_copy :%lu",i, *p_metadata_copy_flag ));
    }

    return(status);
}

/****************************************************************************
 *
 *  Function Name : UpdateRecMetadataCopyFlag
 *  Description   : This function updates metadata copy flag information if 
 *                  recording xconnection is active.
 *
 *  Parameters    : IN: xconnection
 *  Changes       : IN metadata_copy_flag
 *  Returns       : OK:
 *                  NOT_OK: no slot available for the xconnection in recorded_pmt[].
 *
 ******************************************************************************/
STATUS UpdateRecMetadataCopyFlag(XCONNECTION xconnection, BOOLEAN metadata_copy_flag)
{
    int i;
    STATUS status = NOT_OK;

    XCONN_LEVEL3_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE,"UpdateRecPMTCopiedToHDDFlag", 
                       "XCONN:%u md_copy:%lu",xconnection, metadata_copy_flag ));

    for (i = 0; i < XC_MAX_NUM_RECORD_XCONN; i++)
    {
        if (recorded_pmt[i].xconnection == xconnection)
        {
            recorded_pmt[i].is_metadata_copied = metadata_copy_flag;
            status = OK;
            break;
        }
    }

    return(status);
}

/*******************************************************************************
 *
 *  Function Name : SaveRecMetaDataToDisk
 *  Description   : This function is responsible to store the PMT & EIT-PF data
 *                  for the recording xconnection. The data tags are stored as 
 *                  & when EIT-PF & PMT tables arrive, separately.
 *                  This function is called from both the places blindly.
 *                  In turn, this function validate what to store.
 *                  1. If only EIT is available, it will NOT store.
 *                  2. If only PMT is available, it will store.
 *                  3. If both are available, it will store both.
 *
 *  Parameters    : xconnection
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS SaveRecMetaDataToDisk( XCONNECTION xconnection )
{
    STATUS status = NOT_OK;
    UBYTE *pmt_data = NULL;
    UBYTE *complete_data = NULL;
    MEMORY_TAG pmt_tag = NULL;
    USHORT pmt_length = 0;
    USHORT complete_length = 0;
#ifdef STORE_EITPF_DURING_RECORD
    UBYTE *eitpf_data = NULL;
    MEMORY_TAG eitpf_tag = NULL;
    MEMORY_TAG final_tag = NULL;
    USHORT eitpf_length = 0;
#endif /* STORE_EITPF_DURING_RECORD */

    XCONN_LEVEL3_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "SaveRecMetaDataToDisk",
                      "Entry: xconn:%d", xconnection ));

    do
    {
        if ( ( GetRecPmtTagByXconnection( xconnection, ((void**)&pmt_tag) ) != OK ) ||
             ( pmt_tag == NULL ) )
        {
            XCONN_LEVEL3_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "SaveRecMetaDataToDisk",
                              "GetRecPmtTagByXconnection failed: xconn:%d", xconnection ));
            break;
        }

        if ( CMIMemoryLock(pmt_tag, (void**)&pmt_data ) != OK )
        {
            XCONN_LEVEL3_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "SaveRecMetaDataToDisk",
                              "CMIMemoryLock failed for PMT tag; xconn:%d", xconnection ));
            break;
        }

        pmt_length = GET_SECTION_LENGTH(pmt_data);
        pmt_length += 3; /* To account for table_id & section length fields */ 

#ifndef STORE_EITPF_DURING_RECORD
        complete_data = pmt_data;
        complete_length = pmt_length;
        XCONN_LEVEL3_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "SaveRecMetaDataToDisk",
                          "HDISavePmtDataXt called with length:%d for xconn:%d",
                          complete_length, xconnection));
#else
        if ( ( GetRecEitPfTagByXconnection( xconnection, ((void**)&eitpf_tag) ) == OK ) &&
             ( eitpf_tag != NULL ) )
        {
            if ( CMIMemoryLock(eitpf_tag, (void**)&eitpf_data ) != OK )
            {
                STORE_EITPF_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "SaveRecMetaDataToDisk",
                                  "CMIMemoryLock failed for EIT-PF tag; xconn:%d", xconnection ));
            }
            else
            {        
                eitpf_length += GET_SECTION_LENGTH(eitpf_data);
                eitpf_length += 3; /* To account for table_id & section length fields */ 
            }
        }
        else
        {
            STORE_EITPF_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "SaveRecMetaDataToDisk",
                              "GetRecEitPfTagByXconnection failed: xconn:%d", xconnection ));
        }

        if ( CMIMemoryRequest( &final_tag, NO_DISCARD, ( pmt_length + eitpf_length ) ) != OK )
        {
            STORE_EITPF_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "SaveRecMetaDataToDisk",
                              "CMIMemoryRequest Failed to copy overall data" ));
            (void)CMIMemoryUnlock(pmt_tag);
            if ( eitpf_length > 0 )
            {
                (void)CMIMemoryUnlock(eitpf_tag);
            }
            break;
        }

        if ( CMIMemoryLock(final_tag, (void**)&complete_data) != OK )
        {
            STORE_EITPF_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "SaveRecMetaDataToDisk",
                              "CMIMemoryLock Failed to copy overall data" ));
            (void)CMIMemoryUnlock(pmt_tag);
            if ( eitpf_length > 0 )
            {
                (void)CMIMemoryUnlock(eitpf_tag);
            }
            
            (void)CMIMemoryRelease( &final_tag );
            break;
        }

        /* Copy PMT data to the final buffer */
        memcpy( &complete_data[complete_length], &pmt_data[0], pmt_length );
        complete_length += pmt_length;

        /* Copy EIT-PF data to the final buffer, if available. */
        if ((NULL != eitpf_data) && (eitpf_length > 0))
        {
            memcpy( &complete_data[complete_length], &eitpf_data[0], eitpf_length );
            complete_length += eitpf_length;/* copy the EIT-PF data to final buffer immediately after PMT. */
        }
        STORE_EITPF_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "SaveRecMetaDataToDisk",
                          "HDISavePmtDataXt called with length:%d for xconn:%d(%d %d)",
                          complete_length, xconnection, pmt_length, eitpf_length ));
#endif /* !STORE_EITPF_DURING_RECORD */

        status = HDISavePmtDataXt( xconnection, complete_length, complete_data );

        if(OK == status)
        {

            (void)UpdateRecMetadataCopyFlag(xconnection, TRUE);
        }

        CMIMemoryUnlock(pmt_tag);
#ifdef STORE_EITPF_DURING_RECORD
        if ( eitpf_length > 0 )
        {
            CMIMemoryUnlock(eitpf_tag);
        }
        CMIMemoryUnlock( final_tag );
        CMIMemoryRelease( &final_tag );
#endif /* STORE_EITPF_DURING_RECORD */
    } while ( FALSE );

    XCONN_LEVEL3_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "SaveRecMetaDataToDisk",
                      "Exit: status:%d", status ));
                      
    return ( status );
}

#ifdef STORE_EITPF_DURING_RECORD
/****************************************************************************
 *
 *  Function Name : GetRecEitPfVersionByXconnection
 *  Description   : Returns version of EIT-PF saved for given xconnection.
 *
 *  Parameters    : IN: xconnection
 *                  OUT: *pmt_version
 *  Changes       : None
 *  Returns       : OK:
 *                  NOT_OK
 *
 ******************************************************************************/
STATUS GetRecEitPfVersionByXconnection(XCONNECTION xconnection, UBYTE* version)
{
    STATUS status = NOT_OK;
    int i;

    for (i = 0; i < XC_MAX_NUM_RECORD_XCONN; i++)
    {
        if (recorded_pmt[i].xconnection == xconnection)
        {
            *version = recorded_pmt[i].saved_eitpf_version;
            status = OK;
            break;
        }
    }

    XCONN_LEVEL1_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE,"GetRecEitPfVersionByXconnection", 
                       "XCONN:%u EIT-PF:%x status:%d",xconnection, *version, status ));
    return(status);
}

/****************************************************************************
 *
 *  Function Name : SetRecEitPfVersionByXconnection
 *  Description   : Sets version of EIT-PF saved for given xconnection.
 *
 *  Parameters    : IN: xconnection, pmt_version
 *  Changes       : saved_pmt_version
 *  Returns       : OK:
 *                  NOT_OK: no match for given xconnection
 *
 ******************************************************************************/

STATUS SetRecEitPfVersionByXconnection(XCONNECTION xconnection, UBYTE version)
{
    STATUS status = NOT_OK;
    int i;
    
    XCONN_LEVEL1_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE,"SetRecEitPfVersionByXconnection", 
                       "XCONN:%u EIT-PF:%x",xconnection, version ));

    for (i = 0; i < XC_MAX_NUM_RECORD_XCONN; i++)
    {
        if (recorded_pmt[i].xconnection == xconnection)
        {
            recorded_pmt[i].saved_eitpf_version = version;
            status = OK;
            break;
        }
    }
    return(status);
}

/****************************************************************************
 *
 *  Function Name : GetRecEitPfTagByXconnection
 *  Description   : Gets the stored EIT-PF tag for the given xconnection
 *
 *  Parameters    : IN: xconnection
 *  Changes       : 
 *  Returns       : OK
 *                  NOT_OK
 *
 ******************************************************************************/

STATUS GetRecEitPfTagByXconnection(XCONNECTION xconnection, void** tag )
{
    int i;
    STATUS status = NOT_OK;

    for (i = 0; i < XC_MAX_NUM_RECORD_XCONN; i++)
    {
        if (recorded_pmt[i].xconnection == xconnection)
        {
            *tag = recorded_pmt[i].eitpf_tag;
            status = OK;
            break;
        }
    }

    XCONN_LEVEL1_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE,"GetRecEitPfTagByXconnection", 
                       "XCONN:%u EIT-PF:%x status:%d",xconnection, *tag, status ));

    return(status);
}

/****************************************************************************
 *
 *  Function Name : SetRecEitPfTagByXconnection
 *  Description   : Sets the EIT-PF tag for the given xconnection
 *
 *  Parameters    : IN: xconnection
 *  Changes       : recorded_pmt
 *  Returns       : OK:
 *                  NOT_OK: no slot available for the xconnection in recorded_pmt[] .
 *
 ******************************************************************************/

STATUS SetRecEitPfTagByXconnection(XCONNECTION xconnection, void* tag )
{
    int i;
    STATUS status = NOT_OK;

    XCONN_LEVEL1_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE,"SetRecEitPfTagByXconnection", 
                       "XCONN:%u EIT-PF:%x",xconnection, tag ));

    for (i = 0; i < XC_MAX_NUM_RECORD_XCONN; i++)
    {
        if (recorded_pmt[i].xconnection == xconnection)
        {
            if ( recorded_pmt[i].eitpf_tag != NULL )
            {
                XCONN_LEVEL1_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE,"SetRecEitPfTagByXconnection", 
                       "Freed: XCONN:%u; EIT-PF:%x",xconnection, recorded_pmt[i].eitpf_tag ));
                (void)CMIMemoryRelease( &(recorded_pmt[i].eitpf_tag ) );
            }
            
            recorded_pmt[i].eitpf_tag = (MEMORY_TAG)tag;
            status = OK;
            break;
        }
    }

    return(status);
}
#endif

#ifdef ENABLE_BDL_SUPPORT
/*******************************************************************************
 *
 *  Function Name : CoreSkipRecordRequest
 *  Description   : Core callback function for CNPMON to instruct core that
 *                  there is an allignement mismatch in the BDL recording.
 *                  The same is informed to drivers via an HDI function to
 *                  to skip the recording.
 *
 *  Parameters    :
 *                  XCONNECTION xcon,
 *                  XI64 *last_written_offset,
 *                  XI64 *last_buffered_offset
 *  Changes       :
 *                  None
 *  Returns       :
 *                  void
 *
 ******************************************************************************/

static void CoreSkipRecordRequest(XCONNECTION xcon,XI64 *last_written_offset,XI64 *last_buffered_offset)
{
    RECORD_FILE *rec_file = NULL;
    STATUS status = NOT_OK;
    ULONG last_wr_offset_32 = 0;     /* offset in packets of the last packet written to disk */
    ULONG last_bfr_offset_32 = 0;    /* offset of the last packet buffered */
    XI64 packet_size;

    if (GetRecFileByXconnection(xcon, &rec_file) == OK)
    {
        if((rec_file != NULL) && (last_written_offset != NULL) && (last_buffered_offset!=NULL))
        {
            status = HDISkipRecordXt(rec_file->file_tag,&last_wr_offset_32,&last_bfr_offset_32);

            XI64SetLong(last_written_offset, 0, last_wr_offset_32);
            XI64SetLong(&packet_size, 0, TS_PACKET_SIZE);
            XI64Mul(last_written_offset, last_written_offset, &packet_size);

            XI64SetLong(last_buffered_offset, 0, last_bfr_offset_32);
            XI64Mul(last_buffered_offset, last_buffered_offset, &packet_size);

        }
    }

    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CoreSkipRecordRequest", "XCONN:%u status:%x",xcon,status));

}

/*******************************************************************************
 *
 *  Function Name : RegisterSkipRecordRequest
 *  Description   : Function to register the callback function with CNPMON for
 *                  skip record due to misallignemnt.
 *
 *  Parameters    : void
 *
 *  Changes       :
 *                  None
 *  Returns       :
 *                  void
 *
 ******************************************************************************/

void RegisterCnpmonSkipRecordRequest(void)
{
    (void)CNPMON_RegSkipRecordRequest(CoreSkipRecordRequest);
}
#endif

