/*****************************************************************************
*  Copyright (c) 2001  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in DigiMedia Vision Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Xtv
*  Task/Module Name    : SI Enquiry for PMT storage
*  File Name           : pmt_plbk.c - PMT playback
*  Author              : Chris Power
*  Originated          : 22/8/01
*
*  Description         : This file contains the implementation of
*                      : COREPmtTransferXt and its support functions.
*                      : This allows allow the playback of a recorded of PMT,
*                      : this files functions are designed to be called by
*                      : the service monitor.
*                      : It is also contain the "Action" function which is
*                      : is executed when the arrival of a new Play PMT is
*                      : notified to the Service Monitor.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.15  $$Author:   umeshns  $$Date:   Jul 13 2007 14:50:30  $
*
******************************************************************************/

/* ANSI includes */
#include <string.h>
#ifdef ENABLE_MHC_SUPPORT
#include "stdint.h"
#include "stdbool.h"
#endif

/* General includes */
#include "type.h"
#include "xtvtypes.h"
#include "ucos.h"

/* HDI includes */
#include "device.h"
#include "hditype.h"
#include "hdidemux.h"
#include "hdivideo.h"
#include "hdifront.h"
#include "hx_vcr.h"

/* API includes */
#include "apitype.h"
#include "apisvm.h"
#include "apihdtv.h"
#include "apixdbg.h"
#include "apisienq.h"
#ifdef ENABLE_MHC_SUPPORT
#include "apimhc.h"
#endif
#include "apicontext.h"


/* Intermodule includes*/
#include "api_cmm.h"
#include "cmi_cmm.h"
#include "coretask.h"
#include "database.h"
#include "xt_t048.h"
#include "sienq.h"
#include "tv_core.h"
#include "ca_core.h"
#include "mhcmwif.h"
#include "dbmevent.h"
#include "xconn.h"
#include "enqutils.h"
#include "coredbg.h"

/* Intramodule includes*/
#include "pmt_rcpb.h"
#include "svmcmpnt.h"
#include "intevent.h"
#include "svmxconn.h"
#include "res_mang.h"

/*******************************************************************************
	INTERNAL VARIABLES
*******************************************************************************/

#define TABLE_ID_PMT          ( 0x02 )
#define TABLE_ID_EITPF_ACTUAL ( 0x4E )

/* PMT playback control */
typedef struct pmt_playback_control
{
    MEMORY_TAG primary_pmt_tag;         /* holds a tag to the pmt that the SVM will use */
    MEMORY_TAG secondary_pmt_tag;       /* holds a tag to a secondary newer pmt, this will replace the primary_pmt when the SVM unlocks it */
    XCONNECTION xconnection;            /* X-Connection of this PMT */
    USHORT locked;                      /* TRUE = Locked, FALSE = Unlocked set by the LockPmtPlayBuff() and UnlockPmtPlayBuff() functions */
    UBYTE pmt_version;                 /* To check Version change in saved PMTs from playback file */
#ifdef STORE_EITPF_DURING_RECORD
    UBYTE eitpf_version;
    MEMORY_TAG primary_eitpf_tag;      /* holds a CMI tag where the EIT-PF section data is stored. */
    MEMORY_TAG secondary_eitpf_tag;   /* Used when there is a version change & primary tag is locked. */
    USHORT eitpf_locked;
#endif
}PMT_PLAYBACK_CONTROL;

/* create a pmt control structure for each xconnection */
PMT_PLAYBACK_CONTROL f_pmt_playback_control[MAX_OPEN_XCONNECTIONS];


/*******************************************************************************
	INTERNAL FUNCTION PROTOTYPES
*******************************************************************************/

static PMT_PLAYBACK_CONTROL *FindPlaybackControl(XCONNECTION xconnection);



/*******************************************************************************
 *
 *  Function Name : COREPmtTransferXt
 *  Description   : This function is called by hardware drivers to inform the
 *                : Core that a new recorded PMT is available, because the PMT
 *                : may be in use by the SVM, the new PMT can be copied to
 *                : either a primary CMM tag (if the PMT is not in use) or a
 *                : secondary CMM tag (if the PMT is in use), then later swapped
 *                : to the primary CMM tag.
 *
 *  Parameters    : XCONNECTION xconnection
 *                : UBYTE *pmt_data
 *                : USHORT pmt_data_length
 *  Changes       :
 *  Returns       : HDI_STATUS
 *
 ******************************************************************************/
HDI_STATUS COREPmtTransferXt(XCONNECTION xconnection, USHORT data_length, UBYTE *PmtData)
{
    PMT_PLAYBACK_CONTROL *playback_control;
    HDI_STATUS status = ERROR;
    SVM_PL_NEW_PLAYBACK_PMT payload;
    UBYTE version = 0;
    UBYTE table_id = 0x00;
    USHORT section_length = 0;
    USHORT parsed_length = 0;
    UBYTE *section_pointer = NULL;

    XCONN_LEVEL3_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "COREPmtTransferXt",
                       "XCONN_DBG - at[%u] COREPmtTransferXt", OSTimeGet() ));
    /* check the pmt_data pointer */
    if(PmtData != NULL)
    {
        /* locate the instance of playback control for this xconnection */
        if((playback_control = FindPlaybackControl(xconnection)) != NULL)
        {
            /* The below while loop is added to take care of parsing
             * more than one table - PMT & EIT-PF. TO know how the
             * storing is happening, refer to SaveRecMetaDataToDisk()
             * in pmt_recd.c. The while loop is meaningfully required
             * when STORE_EITPF_DURING_RECORD is enabled, since it
             * stores EIT-PF in HDD along with PMT. Else, this while
             * loop is just dummy.
             */
            while ( parsed_length < data_length )
            {
                table_id = PmtData[parsed_length];
                section_pointer = &(PmtData[parsed_length]);
                section_length = GET_SECTION_LENGTH( section_pointer );
                section_length += 3; /* to account for table id & section length */
                version = GET_VERSION_NUMBER( section_pointer );

                if ( table_id == TABLE_ID_PMT )
                {
                    /* Process new PMT only if there is a version change */
                    if (playback_control->pmt_version != version)
                    {
                        /* Store last PMT version processed on this X connection */
                        playback_control->pmt_version = version;
                        XCONN_LEVEL1_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE,"COREPmtTransferXt",
                                          "Process PMT, Version - %u, X - %u", version, xconnection));

                        if(playback_control->locked == 0)
                        {
                            /* nothing is using the primary_pmt_tag, so we can
                               copy the new PMT straight to the primary tag */
                            status = CopyCorePmtBuffer(&playback_control->primary_pmt_tag,
                                                       section_pointer,
                                                       section_length);
                        }
                        else
                        {
                            /* we must copy the new PMT to the secondary_pmt_tag
                               as the first is being used */
                            status = CopyCorePmtBuffer(&playback_control->secondary_pmt_tag,
                                                       section_pointer,
                                                       section_length);
                        }

                        /* Set payload information */
                        payload.xconnection = xconnection;

                        /* Note: we don't post the events directly because when this function
                        is called first time, the file can be asigned to a pending xconnection
                        and in this case the events should be stored in a buffer to be sent later
                        when the xconnection changes to active*/

                        /* post an event back to the SVM task telling it there is
                           a new PMT available, NOTE: that the SVM task needs to
                           unlock the current PMT to use the new PMT */
                        if(XCSendEventFromProducer(
                            xconnection,
                            &payload, sizeof(SVM_PL_NEW_PLAYBACK_PMT), SVM_EV_QUEUE,
                            OSGetTaskID(), SVM_TASK,
                            SVM_EV_NEW_PLAYBACK_PMT, 1, 0) != OK)
                        {
                            status = ERROR;
                        }

                        /* Send event also to the DBM, which is managing the notifications
                        of table arrival to other modules outside the Core, for example: CASM */
                        if(XCSendEventFromProducer(
                            xconnection,
                            &payload, sizeof(DBM_PL_NEW_PLAYBACK_PMT), DBM_EV_QUEUE,
                            OSGetTaskID(), DBM_TASK,
                            DBM_EV_NEW_PLAYBACK_PMT, 1, 0) != OK)
                        {
                            status = ERROR;
                        }
                       }
                    else
                    {
                        XCONN_LEVEL1_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE,"COREPmtTransferXt",
                                           "Ignore PMT, Version - %u, X - %u", version, xconnection));
                    }
                }
#ifdef STORE_EITPF_DURING_RECORD
                else if ( table_id == TABLE_ID_EITPF_ACTUAL )
                {
                    if (playback_control->eitpf_version != version )
                    {
                        playback_control->eitpf_version = version;
                        XCONN_LEVEL1_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE,"COREPmtTransferXt",
                                           "Process EITPF, Version - %u, X - %u",
                                           version, xconnection));

                        if(playback_control->eitpf_locked == 0)
                        {
                            /* nothing is using the primary_eitpf_tag, so we can
                               copy the new PMT straight to the primary tag */
                            status = CopyCorePmtBuffer(&playback_control->primary_eitpf_tag,
                                                       section_pointer,
                                                       section_length);

                        }
                        else
                        {
                            /* we must copy the new PMT to the secondary_eitpf_tag
                               as the first is being used */
                            status = CopyCorePmtBuffer(&playback_control->secondary_eitpf_tag,
                                                       section_pointer,
                                                       section_length);
                        }
                    }
                    else
                    {
                        XCONN_LEVEL1_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE,"COREPmtTransferXt",
                                           "Ignore EIT-PF, Version - %u, X - %u", version, xconnection));
                    }
                }
#endif
                else
                {
                    XCONN_LEVEL1_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE,"COREPmtTransferXt",
                                       "Unknown Table" ));
                }

                parsed_length += section_length;
            }
        }
    }

    return(status);
}

/*******************************************************************************
 *
 *  Function Name : CopyCorePmtBuffer
 *  Description   : This function will copy data from a buffer (p_new_pmt) to
 *                : the memory tag dest_tag, then unlock the associated buffer.
 *
 *  Parameters    : MEMORY_TAG *dest_tag        IN
 *                : UBYTE *p_new_pmt            IN
 *                : USHORT new_pmt_length       IN
 *  Chenges       : dest_tag
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS CopyCorePmtBuffer(MEMORY_TAG *dest_tag, UBYTE *p_new_pmt, USHORT new_pmt_length)
{
    UBYTE *p_dest_buffer;

    /* if the current memory pointer exists release it */
    if(*dest_tag != NULL)
    {
        CMIMemoryRelease(dest_tag);
    }

    /* create a new buffer for the new pmt data */
    if(CMIMemoryRequest(dest_tag,
                        0,
                        new_pmt_length) == OK)
    {
        if(CMIMemoryLock(*dest_tag, (void **)&p_dest_buffer) == OK)
        {
            /* copy the data from the HW buffer */
            memcpy(p_dest_buffer,
                   p_new_pmt,
                   new_pmt_length);

            /* unlock the memory, we donot need to use it */
            CMIMemoryUnlock(*dest_tag);

            return(OK);
        }
        else
        {
            /* lock has failed, return ERROR */
            CMIMemoryRelease(dest_tag);
        }
    }
    return(ERROR);
}


/*******************************************************************************
 *
 *  Function Name : LockPmtPlayBuff
 *  Description   : This function will retrieve a pointer to a partial PMT data,
 *                : it must be followed by a call to UnluckPmtPlayBuffer once
 *                : the buffer is nolonger needed
 *
 *  Parameters    : XCONNECTION xconnection
 *  Changes       :
 *  Returns       : UBYTE*
 *
 ******************************************************************************/
STATUS LockPmtPlayBuff(XCONNECTION xconnection, UBYTE **p_pmt)
{
    PMT_PLAYBACK_CONTROL *playback_control = FindPlaybackControl(xconnection);

    if(playback_control != NULL)
    {
        if(CMIMemoryLock(playback_control->primary_pmt_tag, (void **)p_pmt) == OK)
        {
            playback_control->locked++;
            return(OK);
        }
    }
    *p_pmt = NULL;
    return(NOT_OK);
}


/*******************************************************************************
 *
 *  Function Name : UnlockPmtPlayBuff
 *  Description   : This function will unlock the buffer associated with a
 *                : partial pmt, it will also switch pmt buffers if a newer PMT
 *                : exists for this xconnection, and the PMT is totaly locked.
 *                : If a new PMT is actiuvated, an event will be posted to the
 *                : SVM task (i.e. itself).
 *
 *  Parameters    : XCONNECTION xconnection
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS UnlockPmtPlayBuff(XCONNECTION xconnection)
{
    PMT_PLAYBACK_CONTROL *playback_control = FindPlaybackControl(xconnection);
    STATUS status = ERROR;

    if(playback_control != NULL)
    {
        /* unlock the memory used for this buffer */
        if(CMIMemoryUnlock(playback_control->primary_pmt_tag) == OK)
        {
            /* decrment the lock counter */
            playback_control->locked--;
            status = OK;
        }

        /* if the playback control is unlocked but
           is marked for destruction call the xconnection
           destruction routine */
        if(playback_control->locked == INSTANCE_VOID_MASK)
        {
            XconnectionDestroyedPlaybackPmt(xconnection);
            return(OK);
        }

        /* is there a new PMT waiting to be used? */
        if((playback_control->locked == 0) &&
           (playback_control->secondary_pmt_tag != NULL))
        {
            /* release the primary PMT buffer */
            CMIMemoryRelease(&playback_control->primary_pmt_tag);

            /* flip in the secondary buffer */
            playback_control->primary_pmt_tag = playback_control->secondary_pmt_tag;

            /* set the secondary buffer to NULL to assure it
               is not used again till it is reinitialised */
            playback_control->secondary_pmt_tag = NULL;
            status = OK;
        }

    }
    return(status);
}


/*******************************************************************************
 *
 *  Function Name : FindPlaybackControl
 *  Description   : This function will search the file scope array of
 *                : PMT_PLAYBACK_CONTROL structures and return a pointer to the
 *                : control structure for this xconnection, if no array element
 *                : exists for this xconnection it will return NULL
 *
 *  Parameters    : XCONNECTION xconnection
 *  Changes       :
 *  Returns       : PMT_PLAYBACK_CONTROL*
 *
 ******************************************************************************/
static PMT_PLAYBACK_CONTROL *FindPlaybackControl(XCONNECTION xconnection)
{
    USHORT i;

    /* search the array for an instance for this xconnection */
    for(i = 0; i < MAX_OPEN_XCONNECTIONS; i++)
    {
        if(f_pmt_playback_control[i].xconnection == xconnection)
        {
            /* return a pointer to this array element */
            return(&f_pmt_playback_control[i]);
        }
    }

    /* we have not found an array instance for this xconnection
       somthing is wrong, this should never happen, this means
       that some one has not freed the memory when the xconnection
       was destroyed */
    return(NULL);
}


/*******************************************************************************
 *
 *  Function Name : XconnectionCreatedPlaybackPmt
 *  Description   : This function will initialise an instance in the playback
 *                : control array for this xconnection
 *
 *  Parameters    : void
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
void XconnectionCreatedPlaybackPmt(XCONNECTION xconnection)
{
    USHORT i;

    /* do a quick check that the xconnection does not already exist */
    for(i = 0; i < MAX_OPEN_XCONNECTIONS; i++)
    {
        if(f_pmt_playback_control[i].xconnection == xconnection)
            return;
    }

    /* search the array for an instance for this xconnection */
    for(i = 0; i < MAX_OPEN_XCONNECTIONS; i++)
    {
        if(f_pmt_playback_control[i].xconnection == NONE_X_CONNECTION)
        {
            /* initialise the array elements to their defaults */
            f_pmt_playback_control[i].pmt_version = INVALID_PMT_VERSION;
            f_pmt_playback_control[i].locked = 0;
            f_pmt_playback_control[i].xconnection = xconnection;
            f_pmt_playback_control[i].primary_pmt_tag = NULL;
            f_pmt_playback_control[i].secondary_pmt_tag = NULL;
#ifdef STORE_EITPF_DURING_RECORD
            f_pmt_playback_control[i].primary_eitpf_tag = NULL;
            f_pmt_playback_control[i].secondary_eitpf_tag = NULL;
            f_pmt_playback_control[i].eitpf_locked = 0;
            f_pmt_playback_control[i].eitpf_version = INVALID_PMT_VERSION;
#endif
            /* return a pointer to this array element */
            return;
        }
    }
}


/*******************************************************************************
 *
 *  Function Name : XconnectionDestroyedPlaybackPmt
 *  Description   : This function will destroy the instance in the playback
 *                : control array for this xconnection
 *
 *  Parameters    : void
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
void XconnectionDestroyedPlaybackPmt(XCONNECTION xconnection)
{
    USHORT i;

    /* do a quick check that the xconnection does not already exist */
    for(i = 0; i < MAX_OPEN_XCONNECTIONS; i++)
    {
        if(f_pmt_playback_control[i].xconnection == xconnection)
        {
            if(f_pmt_playback_control[i].locked == 0)
            {
                f_pmt_playback_control[i].xconnection = NONE_X_CONNECTION;

                /* release any memory associated with the pmt_tag's */
                if(f_pmt_playback_control[i].primary_pmt_tag != NULL)
                    CMIMemoryRelease(&f_pmt_playback_control[i].primary_pmt_tag);

                if(f_pmt_playback_control[i].secondary_pmt_tag != NULL)
                    CMIMemoryRelease(&f_pmt_playback_control[i].secondary_pmt_tag);

                f_pmt_playback_control[i].primary_pmt_tag = NULL;
                f_pmt_playback_control[i].secondary_pmt_tag = NULL;
#ifdef STORE_EITPF_DURING_RECORD
                if(f_pmt_playback_control[i].primary_eitpf_tag != NULL)
                {
                    CMIMemoryRelease(&f_pmt_playback_control[i].primary_eitpf_tag);
                }

                if(f_pmt_playback_control[i].secondary_eitpf_tag != NULL)
                {
                    CMIMemoryRelease(&f_pmt_playback_control[i].secondary_eitpf_tag);
                }

                f_pmt_playback_control[i].primary_eitpf_tag = NULL;
                f_pmt_playback_control[i].secondary_eitpf_tag = NULL;
#endif
            }
            else
            {
                /* mark the instance as void using highest bit of
                   locked USHORT, this is never likely to be set
                   during normal operation */
                f_pmt_playback_control[i].locked |= INSTANCE_VOID_MASK;
            }
        }
    }
}


/*******************************************************************************
 *
 *  Function Name : InitialisePmtPlaybackArray
 *  Description   : This function will initialise the array of playback controls
 *
 *  Parameters    : void
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
void InitialisePmtPlaybackArray(void)
{
    USHORT i;

    for(i = 0; i < MAX_OPEN_XCONNECTIONS; i++)
    {
        f_pmt_playback_control[i].locked = 0;
        f_pmt_playback_control[i].pmt_version = INVALID_PMT_VERSION;
        f_pmt_playback_control[i].xconnection = NONE_X_CONNECTION;
        f_pmt_playback_control[i].primary_pmt_tag = NULL;
        f_pmt_playback_control[i].secondary_pmt_tag = NULL;
#ifdef STORE_EITPF_DURING_RECORD
        f_pmt_playback_control[i].primary_eitpf_tag = NULL;
        f_pmt_playback_control[i].secondary_eitpf_tag = NULL;
        f_pmt_playback_control[i].eitpf_locked = 0;
        f_pmt_playback_control[i].eitpf_version = INVALID_PMT_VERSION;
#endif
    }
}


/*******************************************************************************
 *
 *  Function Name : ActionNewPlayPmt
 *  Description   : This function is executed when a new PMT is detected in
 *                  playback. It notifies to the consumer that a new PMT
 *                  needs to be processed.
 *
 *  Parameters    : payload (see SVM_PL_NEW_PLAYBACK_PMT)
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS ActionNewPlayPmt(void * payload)
{
    XCONNECTION xconnection;
    CORE_CONNECTION *pcc;
    STATUS status = NOT_OK;
    CONSUMER_CLASS *cons_class;

    XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionNewPlayPmt","XCONN_DBG - at[%u] ActionNewPlayPmt", OSTimeGet() ));
    /* Extract xconnection from payload */
    xconnection = ((SVM_PL_NEW_PLAYBACK_PMT*)payload)->xconnection;

    /* Get CORE_CONNECTION pointer */
    if (XCGetCoreConnection(xconnection, &pcc) == OK)
    {
        /* Update the service_id */
        ExtractPlaybackServiceId(&pcc->tuned_service_id, xconnection);

        /* Notify the arrival to the consumer */
        if(OK == RESGetConsumerClass(pcc->pcons->cons_device.dev_type, &cons_class))
        {
            (*(cons_class->cons_notify_new_pmt))(pcc->pcons);
        }

        status = OK;
    }

    return(status);
}

/*******************************************************************************
 *
 *  Function Name : LockPlaybackEitPf
 *  Description   : This function locks the section pointer stored in CMI.
 *                  This is the pointer to EIT-PF section obtained from hard
 *                  disk that is stored during the recording of event.
 *  Parameters    :
 *  Changes       :
 *  Returns       : OK
 *                  NOT_OK
 *
 ******************************************************************************/
STATUS LockPlaybackEitPf(XCONNECTION xconnection, UBYTE **section_data)
{
    STATUS status = NOT_OK;
#ifdef STORE_EITPF_DURING_RECORD
    PMT_PLAYBACK_CONTROL *playback_control = FindPlaybackControl(xconnection);

    *section_data = NULL;

    if ( ( playback_control != NULL ) &&
         ( playback_control->primary_eitpf_tag != NULL ) )
    {
        if(CMIMemoryLock(playback_control->primary_eitpf_tag, (void **)section_data) == OK)
        {
            playback_control->eitpf_locked++;
            status = OK;
        }
    }

    STORE_EITPF_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "LockPlaybackEitPf",
                      "xconnection:%d; status:%d", xconnection, status ));
#endif
    return ( status );
}

/*******************************************************************************
 *
 *  Function Name : UnlockPlaybackEitPf
 *  Description   : This function unlocks CMI pointer.
 *                  If there was a version change when locked, the new tag would
 *                  have been stored in secondary tag. So swap both & free the old
 *                  primary tag.
 *  Parameters    : xconnection
 *  Changes       :
 *  Returns       : OK
 *                  NOT_OK
 *
 ******************************************************************************/
STATUS UnlockPlaybackEitPf( XCONNECTION xconnection )
{
    STATUS status = NOT_OK;
#ifdef STORE_EITPF_DURING_RECORD
    PMT_PLAYBACK_CONTROL *playback_control = FindPlaybackControl(xconnection);

    if ( playback_control != NULL )
    {
        if ( CMIMemoryUnlock(playback_control->primary_eitpf_tag) == OK )
        {
            playback_control->eitpf_locked--;
            status = OK;
        }

        if ( ( playback_control->eitpf_locked == 0 ) &&
             ( playback_control->secondary_eitpf_tag != NULL) )
        {
            if ( CMIMemoryRelease(&playback_control->primary_eitpf_tag) != OK )
            {
                STORE_EITPF_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "UnlockPlaybackEitPf",
                                  "CMIMemoryRelease failed." ));
            }

            playback_control->primary_eitpf_tag = playback_control->secondary_eitpf_tag;

            playback_control->secondary_eitpf_tag = NULL;
        }
    }

    STORE_EITPF_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE, "UnlockPlaybackEitPf",
                      "xconnection:%d; status:%d; locked:%d",
                      xconnection, status, playback_control->eitpf_locked ));
#endif
    return ( status );
}

