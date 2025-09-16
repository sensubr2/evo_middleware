/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details: Handles record related tasks

  ===========================================================================
  VSS file:    $Workfile: PvP_rec.c $    $Revision: 21 $
  VSS last change:    $Author: Ymirsky $    $Date: 6/29/04 5:48p $    $Modtime: 6/29/04 5:27p $

\*****************************************************************************/



/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */
#include "pvp_common.h"
#include "pvp_gen.h"
#include "pvp_fsm.h"
#include "pvp_rec.h"
#include "pvr_type2str.h"
#include "type2str.h"
#include "dbag.h"
#include "meta_srv.h"
#include "pvp_gen.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

XDEBUG_DEFINE_FILE("PVP_REC", PVR)


#ifndef UNUSED_ARG
#define UNUSED_ARG(a) {(void)(a);}
#endif
/*****************************************************************************\
  \Constants
\*****************************************************************************/


/*****************************************************************************\
  \Variables
\*****************************************************************************/


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
PRVFUNC void PANEL_MergeEventInfo(_out_ PANEL_EVENT_INFO *panel_event_info,
								  _in_  const XCONN_EVENT_INFO *event_info);
PRVFUNC void PANEL_ResetEventInfo(_out_ PANEL_EVENT_INFO *panel_event_info);
PRVFUNC XSTATUS PANEL_Build_CgmsA_Dbag(_out_ XUCHAR *pBag, _in_ _out_ int *pBag_len, _in_ XULONG info);

#ifdef PANEL_CONFIG_DEBUG_ON
#endif

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*
** API ret's
*/

/*===========================================================================*/
PUBFUNC XSTATUS PANEL_RecordConfigure
(
  _in_   XCONNID          con_id  ,
  _in_ 	 XLOCATOR         *src      ,
  _in_   XLOCATOR         *dest     ,
  _in_   XUCHAR           *rec_file_name,
  _in_  XULONG 			  Tuner_num,
  _out_  XCONNECTION      *rec_handle
)
{
	XDEBUG_DEFINE_FUNC("PANEL_RecordConfigure")

	XSTATUS			status = X_OK;
	XUSHORT			con_entry;
	XUSHORT         sharing_con_entry;
	XCONNECTION		sharing_xcon;

#ifdef XDEBUG_LEVEL_EAPI_ENABLED
	XUCHAR src_str [PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";   
	XUCHAR dest_str [PSCTYPE_MAX_LOCATOR_STRING_LEN] = ""; 
#endif /* XDEBUG_LEVEL_EAPI_ENABLED */


#ifdef XTVSER_FEATURE_BDL
	XBOOL Is_bdl=XFALSE;
#endif

	PANEL_Lock();

	XDEBUG_HIGH_REPORT_1(0u,"API call con_id(%d)", con_id);

	/* Get the sharing resource before the allocation so
	   we don't confuse the new connection with the shared one */
	sharing_con_entry = PANEL_GetSharingXConIndex(con_id, Tuner_num, src);

#ifdef PANEL_CONFIG_DEBUG_ON
	if (sharing_con_entry != CON_ENTRY_INVALID)
	{
		XDEBUG_HIGH_REPORT_1(0u,"Sharing xcon is : %d", cons[sharing_con_entry].xcon);
	}
	else
	{
		XDEBUG_HIGH_REPORT_0(0u,"No sharing xcon");
	}
#endif

	/*
	 Allocating an XCon entry in the cons array..
	 Note that handling and freeing of the
	 entry in the cons array is done through the state machine
	*/
	status = PANEL_AllocXConEntry(&con_entry);

	if (status == X_OK)
	{
		PANEL_InitEntry(con_entry);

		cons[con_entry].con_id					=	con_id;
		cons[con_entry].con_type				=   PANEL_XCON_TYPE_RECORD;
		cons[con_entry].Tuner_num				=	Tuner_num;

        if (XSTATUS_OK != XMW_LOCATOR_Copy(&(cons[con_entry].src_locator), src))
        {
            XDEBUG_FATAL_0(0u, "XMW_LOCATOR_Copy() failed");
        }

		cons[con_entry].specific.record.event_current_status = PANEL_EVENT_NOT_AVAILABLE;

		cons[con_entry].specific.record.event_current_event_info_available  = XFALSE;	/* Validity of event_current_event_info */
		cons[con_entry].specific.record.event_current_linked_info_available = XFALSE; /* validity of event_current_linked_info_available*/

		cons[con_entry].specific.record.event_new_event_arriving			= XFALSE; /* In the process of receiving a new event */
		cons[con_entry].specific.record.event_new_linked_info_available	= XFALSE; /* Validity of event_new_linked_info */

		cons[con_entry].specific.record.metadata_save_valid = XFALSE;

		strncpy((char*)cons[con_entry].specific.record.file_name, (char*)rec_file_name, XFILE_FULL_PATH_NAME_MAX_LEN);

		cons[con_entry].specific.record.is_mdi_closed 	= XTRUE;
		cons[con_entry].specific.record.is_stop_requested = XFALSE;
		cons[con_entry].specific.record.is_remux_solved = XFALSE;
		cons[con_entry].specific.record.is_connct_recvd	= XFALSE;

		#ifdef XTV_WAIT_FOR_MDI_CLOSE_CALLBACK
		cons[con_entry].specific.record.is_free_cb_received = XFALSE;
		#endif

#ifdef XTVSER_FEATURE_BDL
		XMW_LOCATOR_FILE_IsBDL((XLOCATOR_FILE *)dest, &Is_bdl);
		cons[con_entry].specific.record.is_BDL = Is_bdl;
#endif
        cons[con_entry].specific.record.is_fp_valid = XFALSE;
        cons[con_entry].specific.record.is_pr_valid = XFALSE;
		if (sharing_con_entry != CON_ENTRY_INVALID)
		{
			sharing_xcon = cons[sharing_con_entry].xcon;
		}
		else
		{
			sharing_xcon = XCONNECTION_INVALID;
		}

		TYPE2STR_EAPI_XLOCATOR(src, src_str);
		TYPE2STR_EAPI_XLOCATOR (dest, dest_str);

		XDEBUG_EXTBEFORE_5(0u, "XMW_CONN_Configure. con_id:%d, src:%s, dest:%s, sharing xcon:%u, recourse type:%u",
			con_id, src_str, dest_str, sharing_xcon, XRESOURCE_TYPE_TUNER);

		status = XMW_CONN_Configure (
			con_id,
			src,
			dest,
			&cons[con_entry].xcon,
			sharing_xcon,
			XRESOURCE_TYPE_TUNER
			);

        XDEBUG_EXTAFTER_2(0u, "XMW_CONN_Configure. status:%d, xcon:%u", status, cons[con_entry].xcon);

		if (status == X_OK || status == XSTATUS_ASYNCHRONOUS)
		{
			*rec_handle = cons[con_entry].xcon;

			/* Debug print out for Log analyzer (relates the XCON and the TUNER) */
			XDEBUG_HIGH_REPORT_2(0u,"con_id(%s) got xcon(%d)", TYPE2STR_XConnID(con_id), cons[con_entry].xcon);

			PANEL_Fsm(con_entry,PANEL_EVENT_USER_CONFIGURE, 0);

			/* If the configure succeeded immediatly, we need to
			   inform the state machine of this, simulating a configure
			   success
			*/
			if (status == X_OK)
			{
				PANEL_Fsm(con_entry, PANEL_EVENT_CONNECTED_OK, 0);
			}
		}
		else
		{
			/* configure failed -> no xconnection has been created,
			free the xcon entry */
			PANEL_FreeXConEntry(con_entry);
		}

	}
	else
	{
		XDEBUG_ASSERT_ZERO("cons full");
		status = XSTATUS_ERROR;
	}

	if (status == XSTATUS_ASYNCHRONOUS)
	{
		status = X_OK;
	}

	if (status != X_OK)
	{
		*rec_handle = 0;
	}

	XDEBUG_HIGH_REPORT_2(0u,"API ret xcon(%d) status(%d)", *rec_handle, status);

	PANEL_Unlock();

	return status;
}

/*===========================================================================*/
PUBFUNC void PANEL_CheckMdiFilesState (_in_ unsigned short con_entry)
{
	XDEBUG_DEFINE_FUNC("PANEL_CheckMdiFilesState")
#if 0
	META_STATUS meta_status = META_SUCCESS;
	XBOOL file_are_closed = XFALSE;
#endif
	XDEBUG_HIGH_REPORT_3(0u,"Before MetaSrvFilesClosedNotify. dir:%s, mode:%d, xcon:%u",
		cons[con_entry].specific.record.file_name, META_SRV_RECORD_MODE, cons[con_entry].xcon);




/* Following code needs to be removed/calling entire API should be avoided whilemaking the changes at main */
#if 0
	meta_status = MetaSrvFilesClosedNotify(PANEL_MdiCloseFilesCallback,
										   ((META_FILE_DIR)cons[con_entry].specific.record.file_name),
										   META_SRV_RECORD_MODE,
										   ((META_USER_COOKIE)cons[con_entry].xcon),
										   &file_are_closed);

	XDEBUG_HIGH_REPORT_2(0u,"After MetaSrvFilesClosedNotify. meta_status:%d, file_are_closed:%d",
		meta_status, file_are_closed);

	if (meta_status == META_SUCCESS) {
		cons[con_entry].specific.record.is_mdi_closed = file_are_closed;
	} else {
		cons[con_entry].specific.record.is_mdi_closed = XTRUE; /* if we got an error, we don't want to wait for MDI */        
	}									   
#endif
	
}
/*===========================================================================*/
PUBFUNC void PANEL_HandleInternalMdiClosedFile(_in_ XMSG * pMsg, 
											   _in_ unsigned short con_entry)
{
	XDEBUG_DEFINE_FUNC("PANEL_HandleInternalMdiClosedFile")

	UNUSED_ARG(*pMsg)

	XDEBUG_HIGH_REPORT_1(0u,"xcon:%u", cons[con_entry].xcon);

	cons[con_entry].specific.record.is_mdi_closed = XTRUE; 
    PANEL_Fsm(con_entry, PANEL_EVENT_MDI_CLOSED, pMsg);
}

/*===========================================================================*/
PUBFUNC XSTATUS PANEL_RecordGetRealStartTime (_in_  XCONNECTION rec_xcon,
											  _out_ XTIME *pReal_start_time)
{
	XDEBUG_DEFINE_FUNC("PANEL_RecordGetRealStartTime")

	unsigned short con_entry;
	XSTATUS status;

	PANEL_Lock();

	XDEBUG_HIGH_REPORT_1(0u,"API call xcon(%d)", rec_xcon);

	status = PANEL_GetEntryByXCon (rec_xcon,&con_entry);

	if (status == X_OK)
	{
		if (TDATE_Compare(cons[con_entry].actual_start_time, invalid_time) != 0)
		{
			*pReal_start_time = cons[con_entry].actual_start_time;
		}
		else
		{
			status = XSTATUS_NOT_AVAILABLE;
		}
	}
	else
	{
		XDEBUG_WARNING_1(0u,"Bad parameter xcon(%d)", rec_xcon);
	}

	if (status != X_OK)
	{
		*pReal_start_time = invalid_time;
	}

	XDEBUG_HIGH_REPORT_3(0u,"API ret returing time(%d) milli(%d) status(%d)", pReal_start_time->time, pReal_start_time->milli, status);

	PANEL_Unlock();
	return status;
}

/*===========================================================================*/
PUBFUNC XSTATUS PANEL_RecordGetRealEndTime(_in_  XCONNECTION rec_xcon,
											_out_ XTIME *pReal_end_time)
{
	XDEBUG_DEFINE_FUNC("PANEL_RecordGetRealEndTime")

	unsigned short con_entry;
	XSTATUS status;

	PANEL_Lock();

	XDEBUG_HIGH_REPORT_1(0u,"API call xcon(%d)", rec_xcon);

	status = PANEL_GetEntryByXCon (rec_xcon,&con_entry);

	if (status == X_OK)
	{
		if (TDATE_Compare(cons[con_entry].actual_end_time, invalid_time) != 0)
		{
			*pReal_end_time = cons[con_entry].actual_end_time;
		}
		else
		{
			status = XSTATUS_NOT_AVAILABLE;
		}
	}
	else
	{
		XDEBUG_WARNING_1(0u,"Bad parameter xcon(%d)", rec_xcon);
	}

	if (status != X_OK)
	{
		*pReal_end_time = invalid_time;
	}

	XDEBUG_HIGH_REPORT_3(0u,"API ret returing time(%d) milli(%d) status(%d)", pReal_end_time->time, pReal_end_time->milli, status);

	PANEL_Unlock();
	return status;
}


/*===========================================================================*/
PUBFUNC XSTATUS PANEL_RecordGetEventCurrentStatus (_in_  XCONNECTION	rec_xcon,
												 _out_ PANEL_EVENT_STATUS *pEvent_status)
{
	XDEBUG_DEFINE_FUNC("PANEL_RecordGetEventCurrentStatus")

	unsigned short con_entry;
	XSTATUS status;

	PANEL_Lock();

	XDEBUG_HIGH_REPORT_1(0u,"API call xcon(%d)", rec_xcon);

	status = PANEL_GetEntryByXCon (rec_xcon,&con_entry);

	if (status == X_OK)
	{
		*pEvent_status = cons[con_entry].specific.record.event_current_status;
	}
	else
	{
		*pEvent_status = PANEL_EVENT_UNDEF;
		XDEBUG_WARNING_1(0u,"Bad parameter xcon(%d)", rec_xcon);
	}


	XDEBUG_HIGH_REPORT_2(0u,"API ret eventStatus(%s) status(%d)",
					TYPE2STR_PanelEventStatus(*pEvent_status) , status);

	PANEL_Unlock();

	return status;
}


/*===========================================================================*/
PUBFUNC XSTATUS PANEL_RecordGetEventInfo(_in_  XCONNECTION rec_xcon,
										 _out_ PANEL_EVENT_INFO *pEventInfo)
{
	XDEBUG_DEFINE_FUNC("PANEL_RecordGetEventInfo")

	unsigned short con_entry;
	XSTATUS status;

	PANEL_Lock();

	XDEBUG_HIGH_REPORT_1(0u,"API call xcon(%d)", rec_xcon);

	status = PANEL_GetEntryByXCon (rec_xcon,&con_entry);

	if (status == X_OK)
	{
		if (cons[con_entry].specific.record.event_current_event_info_available)
		{
			*pEventInfo = cons[con_entry].specific.record.event_current_event_info;
		}
		else
		{
			pEventInfo->start_time = invalid_time;
			pEventInfo->is_cached_valid = XFALSE;
			pEventInfo->is_extended_valid = XFALSE;
			pEventInfo->duration = 0;
			status = XSTATUS_NOT_AVAILABLE;
		}
	}
	else
	{
		XDEBUG_WARNING_1(0u,"Bad parameter xcon(%d)", rec_xcon);
	}

	XDEBUG_HIGH_REPORT_1(0u,"API ret status(%d)", status);

	PANEL_Unlock();

	return status;
}

/*===========================================================================*/
PUBFUNC XSTATUS PANEL_RecordGetLinkedInfo(_in_  XCONNECTION	rec_xcon,
										  _out_ PANEL_EVENT_INFO *pLinkedEventInfo)
{
	XDEBUG_DEFINE_FUNC("PANEL_RecordGetLinkedInfo")

	unsigned short con_entry;
	XSTATUS status;

	PANEL_Lock();

	XDEBUG_HIGH_REPORT_1(0u,"API call xcon(%d)", rec_xcon);

	status = PANEL_GetEntryByXCon (rec_xcon,&con_entry);

	if (status == X_OK)
	{
		if (cons[con_entry].specific.record.event_current_linked_info_available)
		{
			*pLinkedEventInfo = cons[con_entry].specific.record.event_current_linked_info;
		}
		else
		{
			pLinkedEventInfo->start_time = invalid_time;
			pLinkedEventInfo->is_cached_valid = XFALSE;
			pLinkedEventInfo->is_extended_valid = XFALSE;
			pLinkedEventInfo->duration = 0;
			status = XSTATUS_NOT_AVAILABLE;
		}
	}
	else
	{
		XDEBUG_WARNING_1(0u,"Bad parameter xcon(%d)", rec_xcon);
	}

	XDEBUG_HIGH_REPORT_1(0u,"API ret status(%d)", status);

	PANEL_Unlock();

	return status;
}



/*
** Metadata related
*/

/*===========================================================================*/
PUBFUNC void PANEL_StoreStartRecordDataInterruption(_in_  META_CONTEXT           contextHandle,
													_in_  XCONNECTION            meta_xcon,
													_out_ char                  *pDataBuffer,
													_in_  unsigned int           bufferLength,
													_out_ unsigned int          *pDataLength)
{
	XDEBUG_DEFINE_FUNC("PANEL_StoreStartRecordDataInterruption")

    XSTATUS      stat;
	XUSHORT		 con_entry;
    PSC_BOOKMARK		type = E_PSC_BOOKMARK_NULL;

	PANEL_Lock();

	XDEBUG_HIGH_REPORT_1(0u,"called meta_xcon(%d)", meta_xcon);

    type=E_PSC_BOOKMARK_REACHED_INTERRUPTION;

	stat = PANEL_GetEntryByMetadataXCon(meta_xcon,&con_entry);

    if (stat == X_OK)
	{
		XDEBUG_HIGH_REPORT_1(0u,"found -> xcon(%d)", cons[con_entry].xcon);

        cons[con_entry].meta_context_handle = contextHandle;
		cons[con_entry].meta_context_handle_valid = XTRUE;

        *pDataLength=sizeof(type)+sizeof(cons[con_entry].last_stream_err);
        if (bufferLength < (*pDataLength))
		{
			XDEBUG_ASSERT_ZERO("Metadata did not supply a buffer big enough");
            stat=XSTATUS_ERROR;
        }
    }

	if (stat==X_OK)
	{
        memcpy(pDataBuffer,&type,sizeof(type));
        memcpy(pDataBuffer+sizeof(type),&(cons[con_entry].last_stream_err),sizeof(cons[con_entry].last_stream_err));
    }
	else
	{
        *pDataLength=0;
		XDEBUG_WARNING_1(0u,"Bad parameter meta_xcon(%d)", meta_xcon);
    }


	PANEL_Unlock();

    return ;
}

/*===========================================================================*/
PUBFUNC void PANEL_StoreStartRecordDataEvent(_in_  META_CONTEXT           contextHandle,
											 _in_  XCONNECTION            meta_xcon,
											 _out_ char                  *pDataBuffer,
											 _in_  unsigned int           bufferLength,
											 _out_ unsigned int          *pDataLength)
{
	XDEBUG_DEFINE_FUNC("PANEL_StoreStartRecordDataEvent")

    XSTATUS      status;
	XUSHORT		 con_entry;
	XUCHAR		dbag[CONTENT_INFO_DBAG_MAX_SIZE];		/* data bag for storing PR6 - CGMS-A bits */
	int			dbag_len = CONTENT_INFO_DBAG_MAX_SIZE;

	PANEL_Lock();

	XDEBUG_HIGH_REPORT_1(0u,"called meta_xcon(%d)", meta_xcon);

	/* initialize data to be written to 0, signaling no data to write */

	*pDataLength = 0;

	status = PANEL_GetEntryByMetadataXCon(meta_xcon,&con_entry);

    if (status == X_OK)
	{
		XDEBUG_HIGH_REPORT_1(0u,"found -> xcon(%d)", cons[con_entry].xcon);

        cons[con_entry].meta_context_handle = contextHandle;
		cons[con_entry].meta_context_handle_valid = XTRUE;

		/* Is there any saved information to store in metadata ? */
		if (cons[con_entry].specific.record.metadata_save_valid)
		{

			/* save cgms-a bits in dbag format */
			if (cons[con_entry].specific.record.metadata_save_type == E_PSC_BOOKMARK_REACHED_CONTENT_INFO) {


				status = PANEL_Build_CgmsA_Dbag(dbag, &dbag_len, cons[con_entry].specific.record.metadata_save_info);

				if (status == X_OK) {
					*pDataLength = sizeof(cons[con_entry].specific.record.metadata_save_type) +
									dbag_len;
				}
				else {
					XDEBUG_WARNING_1(0u,"error generating data bag for meta_xcon(%d)", meta_xcon);
					XDEBUG_ASSERT_ZERO("error generating data bag");
				}
			}
			else {
	        *pDataLength=sizeof(cons[con_entry].specific.record.metadata_save_type) +
						 sizeof(cons[con_entry].specific.record.metadata_save_info);
			}

			/* did metadata allocate a big enough buffer ? */
			if ((status == X_OK) && (bufferLength >= (*pDataLength)))
			{
				XDEBUG_HIGH_REPORT_1(0u,"xcon(%d) writing pending metadata info", cons[con_entry].xcon);

				memcpy(pDataBuffer,
						&cons[con_entry].specific.record.metadata_save_type,
						sizeof(cons[con_entry].specific.record.metadata_save_type));

				if (cons[con_entry].specific.record.metadata_save_type == E_PSC_BOOKMARK_REACHED_CONTENT_INFO) {
					memcpy(pDataBuffer+sizeof(cons[con_entry].specific.record.metadata_save_type),
						dbag,
						dbag_len);
				}
				else {
				memcpy(pDataBuffer+sizeof(cons[con_entry].specific.record.metadata_save_type),
					&cons[con_entry].specific.record.metadata_save_info,
					sizeof(cons[con_entry].specific.record.metadata_save_info));
				}

				/* empty the saved data */
				cons[con_entry].specific.record.metadata_save_valid = XFALSE;
			}
			else
			{
				XDEBUG_ASSERT_ZERO("Metadata did not supply a buffer big enough");

				/* signal not to write any data */
				*pDataLength=0;
			}
		}
		else
		{
			XDEBUG_HIGH_REPORT_1(0u,"xcon(%d) has no metadata pending data to write", cons[con_entry].xcon);
		}

    }
	else
	{
		XDEBUG_WARNING_1(0u,"Bad parameter meta_xcon(%d)", meta_xcon);
	}


	PANEL_Unlock();

    return ;
}

PUBFUNC XSTATUS PANEL_StoreMetadataBlob (
										_in_ 	XCONNECTION 	xcon,
										_in_	PSC_BOOKMARK	type,
										_in_	char            *pDataBuffer,
										_in_  	unsigned int    bufferLength,
										_in_    XBOOL   append_during_rec)
{
	XDEBUG_DEFINE_FUNC("PANEL_StoreMetadataBlob")
		
	XSTATUS     	status = XSTATUS_OK;
	XUSHORT    		con_entry;
	XCHAR			buffer[100] = { 0 };
	META_PACKET_NUM packet_num;
	XLONG 			packet_num_high=0xFFFFFFFF;
	XLONG 			packet_num_low=0xFFFFFFFF;
	META_STATUS	 	meta_status = META_FAILURE;
    char *idstring = NULL;
	
	XDEBUG_LOW_REPORT_3 (0u, "PANEL_StoreMetadataBlob> xcon:%d pDataBuffer:0x%08X bufferlength:%d", xcon, pDataBuffer, bufferLength );
	
	status = PANEL_GetEntryByXCon(xcon, &con_entry);

	if(status==XSTATUS_OK)
	{
		/* Make sure we have a valid meta_context_handle */
		if (cons[con_entry].meta_context_handle_valid)
		{
			memcpy(buffer,&type,sizeof(type));
			memcpy((buffer+sizeof(type)),pDataBuffer ,bufferLength);
			/*For XTRUE , Data is added along with recording packet but if XFALSE
			 it will added at first packet */
			if (append_during_rec == XTRUE)
			{
			XI64SetLong(&packet_num,packet_num_high,packet_num_low);
			}
			else
			{
			    XI64SetLong(&packet_num,0,0);
			}
            if(E_PSC_BOOKMARK_REACHED_PARENTAL_RATING == type)
            {
                idstring = PSC_PR_INFO;
            }
            else if (E_PSC_BOOKMARK_REACHED_NEW_FINGERPRINT == type)
            {
                idstring = PSC_FP_INFO;
            }
            else
            {
                idstring = PSC_CONTENT_INFO;
            }
#ifndef XTVSER_ENABLE_ANDROID_PLATFORM
			meta_status = MetaSrvStoreRecStartData(
									cons[con_entry].meta_context_handle,
									idstring,
									buffer,
									sizeof(type)+bufferLength,
									packet_num );
			
			if(meta_status==META_SUCCESS)
			{
				XDEBUG_LOW_REPORT_1(0u, "PANEL_StoreMetadataBlob> Metadata(type:%d) written succeessfully", type );
			}
			else
			{
				status = XSTATUS_ERROR;
				XDEBUG_LOW_REPORT_1 (0u, "PANEL_StoreMetadataBlob> failed to write meta data (meta_status:%d)", meta_status );	
			}
#endif
		}
		else
		{
			status = XSTATUS_ERROR;
			XDEBUG_LOW_REPORT_0 (0u, "PANEL_StoreMetadataBlob> invalid meta data handle" );
		}
	}
	else
	{
		XDEBUG_LOW_REPORT_1 (0u, "PANEL_StoreMetadataBlob> Failed to find xcon (status:%d)", status );
	}
	return status;
}

/*===========================================================================*/
PUBFUNC XSTATUS PANEL_StoreMetaData(_in_  XCONNECTION xcon,
									 _in_  PSC_BOOKMARK type,
									 _in_  XULONG info)
{
	XDEBUG_DEFINE_FUNC("PANEL_StoreMetaData")

	META_STATUS	 meta_status = META_FAILURE;
    XSTATUS      status;
    XUSHORT      con_entry;
    META_PACKET_NUM packet_num;
    char        buffer[10+CONTENT_INFO_DBAG_MAX_SIZE];
	XBOOL       data_stored = XFALSE;
	XUCHAR		dbag[CONTENT_INFO_DBAG_MAX_SIZE];		/* data bag for storing PR6 - CGMS-A bits */
	int			dbag_len = CONTENT_INFO_DBAG_MAX_SIZE;

    /* for 64 bit metadata */
	XLONG packet_num_high=0xFFFFFFFF;
	XLONG packet_num_low=0xFFFFFFFF;

	PANEL_Lock();

	XDEBUG_HIGH_REPORT_3(0u,"API call xcon(%d) type(%d) info(%d)", xcon, type, info);

	XI64SetLong(&packet_num,packet_num_high,packet_num_low);

	status = PANEL_GetEntryByXCon(xcon, &con_entry);

    if (status == X_OK) {

		/* Make sure we have a valid meta_context_handle */
		if (cons[con_entry].meta_context_handle_valid)
		{
			memset(buffer, 0, sizeof(buffer));
			memcpy(buffer,&type,sizeof(type));

			if (type == E_PSC_BOOKMARK_REACHED_CONTENT_INFO) {
				status = PANEL_Build_CgmsA_Dbag(dbag, &dbag_len, info);

				if (status == X_OK) {
					memcpy(buffer+sizeof(type),dbag ,dbag_len);
#ifndef XTVSER_ENABLE_ANDROID_PLATFORM
					meta_status = MetaSrvStoreRecStartData(cons[con_entry].meta_context_handle, 
									PSC_CONTENT_INFO, buffer, sizeof(type)+ dbag_len, packet_num);
#endif
				}
				else {
					XDEBUG_WARNING_1(0u,"xcon(%d), error with data bag generation", xcon);
					XDEBUG_ASSERT_ZERO("error generating data bag");
				}
			}
			else {
			memcpy(buffer+sizeof(type),&info,sizeof(info));
#ifndef XTVSER_ENABLE_ANDROID_PLATFORM
			meta_status = MetaSrvStoreRecStartData(cons[con_entry].meta_context_handle, PSC_REVIEW_BUFFER_ID, buffer, sizeof(type)+sizeof (info),packet_num);
#endif
			}

			if (meta_status == META_SUCCESS)
			{
				data_stored = XTRUE;
			}
			// else don't return error - maybe the meta_context was changed during a gap.
		}
		else
		{
			// don't return error, store the data till we get a valid meta_context
			XDEBUG_WARNING_1(0u,"xcon(%d), Invalid meta_context_handle", xcon);
		}

		/* if we haven't succeeded in storing the info, save it for when the metadata
		   calls us on metadata record start event */
		if ((!data_stored) && (status == X_OK))
		{
			/* Save the metadata info until metadata has a valid context */
			cons[con_entry].specific.record.metadata_save_type  = type;
			cons[con_entry].specific.record.metadata_save_info  = info;
			cons[con_entry].specific.record.metadata_save_valid = XTRUE;

			XDEBUG_HIGH_REPORT_1(0u,"xcon(%d) saving data for future store", xcon);
		}

    }
	else
	{
		XDEBUG_WARNING_1(0u,"Bad parameter xcon(%d)", xcon);
	}

	XDEBUG_HIGH_REPORT_1(0u,"API ret status(%d) ", status);

	PANEL_Unlock();

	return status;

}

/*===========================================================================*/
PUBFUNC XSTATUS PANEL_ResetMetaDataTimeBase(_in_ XUCHAR	*file_name,
											_out_ XULONG *TimeBaseOffset) /* not DUARATION because it's from MetaData*/
{
	XDEBUG_DEFINE_FUNC("PANEL_ResetMetaDataTimeBase")

	META_STATUS meta_status=META_SUCCESS;
	XI64		BaseOffset;
	XLONG		high=0;
	XSTATUS     status;

	/* Please note:
		This function is currently not semaphored.
		If any of the globals of the panel is used (like cons, etc)
		or any function that uses these globals are used,
		a semaphore should be used.
	*/

	XDEBUG_HIGH_REPORT_1(0u,"API call file_name(%s)", file_name);
#ifndef XTVSER_ENABLE_ANDROID_PLATFORM
	meta_status=MetaSrvResetTimeBase	((META_FILE_DIR)file_name, &BaseOffset);

	if (meta_status==META_SUCCESS)
	{
		XI64GetLong(&BaseOffset, &high, TimeBaseOffset);
		status = X_OK;
	}
	else
	{
		*TimeBaseOffset = 0;
		status = XSTATUS_ERROR;
	}
#endif
	XDEBUG_HIGH_REPORT_1(0u,"API ret status(%d)", status);

    return status;
}



/*
** 48 Notifications & related
*/


/*============================================================================================*/
XSTATUS X48_XCONN_EVENT_Notify_Status(	_in_ XCONNECTION 			xcon,
								  		_in_ XLOCATOR_EVENT  	   *pEvent_reference,
								  		_in_ XCONN_EVENT_STATUS 	event_status)
{
	XDEBUG_DEFINE_FUNC("X48_XCONN_EVENT_Notify_Status")

	unsigned short con_entry;
	XSTATUS status;

#ifdef XDEBUG_LEVEL_EAPI_ENABLED
	XUCHAR event_str [PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";   /* string representing destination */
#endif /* XDEBUG_LEVEL_EAPI_ENABLED */

	TYPE2STR_EAPI_XLOCATOR_EVENT(pEvent_reference, event_str);
	XDEBUG_EAPIENTER_3(0u, "xcon:%u, event:%s, event_status:%s",
		xcon, event_str, TYPE2STR_XConnEventStatus(event_status));

	PANEL_Lock();

	status = PANEL_GetEntryByXCon (xcon,&con_entry);

	if (status == X_OK)
	{
		switch (event_status)
		{
			case XCONN_EVENT_STATUS_ERROR_NO_INFO:
				/* If the current status was available, notify the user of the change */
				if (cons[con_entry].specific.record.event_current_status != PANEL_EVENT_NOT_AVAILABLE)
				{
					PANEL_NotifyEventAsync(con_entry, PANEL_MSG_RECORD_EVENT_UNAVAILABLE);
				}
				cons[con_entry].specific.record.event_current_status = PANEL_EVENT_NOT_AVAILABLE;
				cons[con_entry].specific.record.event_new_event_arriving = XFALSE;
				break;

			case XCONN_EVENT_STATUS_NEW_EVENT:
				/* Reset the all the 'event info's for the new event */
				PANEL_ResetEventInfo(&cons[con_entry].specific.record.event_new_linked_info);

				/* Jot down the event, and mark the fact that we have a new locator available */
				cons[con_entry].specific.record.event_new_event_arriving = XTRUE;
				cons[con_entry].specific.record.event_new_locator = *pEvent_reference;
				cons[con_entry].specific.record.event_new_linked_info_available = XFALSE;

				XDEBUG_HIGH_REPORT_0(0u,"Buffering new event");

				break;

			default:
			    XDEBUG_ASSERT_ZERO("X48_XCONN_EVENT_Notify_Status: Unknown event_status");
		}
	}
	else
	{
		XDEBUG_WARNING_1(0u,"Bad parameter xcon(%d)", xcon);
	}

	PANEL_Unlock();

	XDEBUG_EAPIEXIT_1(0u, "status:%d", X_OK);

	return X_OK;

}


/*============================================================================================*/
XSTATUS X48_XCONN_EVENT_Notify_Info(	_in_		XCONNECTION    connection,
										_in_ const	XCONN_EVENT_INFO* info)
{
	XDEBUG_DEFINE_FUNC("X48_XCONN_EVENT_Notify_Info")

	unsigned short con_entry;
	XSTATUS status;

	PANEL_Lock();

	XDEBUG_EAPIENTER_7(0u, "xcon:%u, start time:(time:%u, milli:%u), duration:%d, record_restrictions:%u"
		"mw_chached:0x%p, mw_extended:0x%p", connection, info->start_time.time, info->start_time.milli,
		info->duration, info->record_restrictions, info->cached, info->extended);

	status = PANEL_GetEntryByXCon (connection,&con_entry);

	/* Make sure we have a valid xcon and that we already received an EventNotifyStatus message */
	if (status == X_OK &&
		( cons[con_entry].specific.record.event_current_status != PANEL_EVENT_NOT_AVAILABLE ||
		  cons[con_entry].specific.record.event_new_event_arriving) )
	{

		cons[con_entry].specific.record.event_current_event_info_available = XTRUE;

		/* Check if we are in the process of receiving a new event (con_entry.e,
		   the X48_XCONN_EVENT_Notify_Status has been called lately, and the user has not
		   yet been notified */
		if (cons[con_entry].specific.record.event_new_event_arriving)
		{
			XDEBUG_HIGH_REPORT_1(0u,"Sending buffered new event %d", connection);

			PANEL_ResetEventInfo(&cons[con_entry].specific.record.event_current_event_info);

			/* Merge the new information */
			PANEL_MergeEventInfo (&cons[con_entry].specific.record.event_current_event_info, info);

			/* Copy the new locator to the Current */
			cons[con_entry].specific.record.event_current_event_info.event = cons[con_entry].specific.record.event_new_locator;

			/* Mark that we are done processing the new event */
			cons[con_entry].specific.record.event_new_event_arriving = XFALSE;

			/* Mark that the current event status -> is available */
			cons[con_entry].specific.record.event_current_status = PANEL_EVENT_AVAILABLE;

			PANEL_NotifyEventAsync(con_entry, PANEL_MSG_RECORD_EVENT_NEW);

			/* If there is new linked info, this is the time to copy it in to the Current
			   and notify the user about it */
			if (cons[con_entry].specific.record.event_new_linked_info_available)
			{
				cons[con_entry].specific.record.event_current_linked_info_available = XTRUE;
				cons[con_entry].specific.record.event_current_linked_info = cons[con_entry].specific.record.event_new_linked_info;

				cons[con_entry].specific.record.event_new_linked_info_available = XFALSE;

				PANEL_NotifyEventAsync(con_entry, PANEL_MSG_RECORD_EVENT_LINKED_AVAILABLE);
			}
			else
			{
				/* If there is no linked info for this new event mark the linked info as
				   not available */
				cons[con_entry].specific.record.event_current_linked_info_available = XFALSE;
			}
		}
		else
		{
			/* Merge the new information */
			PANEL_MergeEventInfo (&cons[con_entry].specific.record.event_current_event_info, info);

			/* not receiving a new event - just an update */
			PANEL_NotifyEventAsync(con_entry, PANEL_MSG_RECORD_EVENT_UPDATED);
		}
	}
	else
	{
		XDEBUG_HIGH_REPORT_0(0u,"Discarded event info due to wrong call sequence or unknown xcon");
	}

	PANEL_Unlock();

	XDEBUG_EAPIEXIT_1(0u, "status:%d", X_OK);
	return X_OK;
}


/*============================================================================================*/
XSTATUS X48_XCONN_EVENT_Notify_LinkedInfo(	_in_		XCONNECTION     connection,
											_in_ const	XLOCATOR_EVENT* linked_event,
											_in_ const	XCONN_EVENT_INFO*  event_info)
{
	XDEBUG_DEFINE_FUNC("X48_XCONN_EVENT_Notify_LinkedInfo")

	unsigned short con_entry;
	XSTATUS status;

#ifdef XDEBUG_LEVEL_EAPI_ENABLED
	XUCHAR xloc_str [PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";
#endif /* XDEBUG_LEVEL_EAPI_ENABLED */

	TYPE2STR_EAPI_XLOCATOR_EVENT(linked_event, xloc_str);
	XDEBUG_EAPIENTER_8(0u, "xcon:%u, event_loc:%s, start time:(time:%u, milli:%u), duration:%d, record_restrictions:%u"
		"mw_chached:0x%p, mw_extended:0x%p", connection, xloc_str, event_info->start_time.time, event_info->start_time.milli,
		event_info->duration, event_info->record_restrictions, event_info->cached, event_info->extended);

	PANEL_Lock();

	status = PANEL_GetEntryByXCon (connection,&con_entry);

	/* Make sure we have a valid xcon and that we already received an EventNotifyStatus message */
	if (status == X_OK &&
		( cons[con_entry].specific.record.event_current_status != PANEL_EVENT_NOT_AVAILABLE ||
		  cons[con_entry].specific.record.event_new_event_arriving) )
	{
		/* Check if we are in the process of receiving a new event (i.e,
		   the X48_XCONN_EVENT_Notify_Status has been called lately, and the user has not
		   yet been notified) */
		if (cons[con_entry].specific.record.event_new_event_arriving)
		{
			/* Copy the received new linked info -> it will not be available to the user yet */
			PANEL_MergeEventInfo(&cons[con_entry].specific.record.event_new_linked_info, event_info);
			cons[con_entry].specific.record.event_new_linked_info.event = *linked_event;

			/* Mark that we are done processing the new event */
			cons[con_entry].specific.record.event_new_linked_info_available = XTRUE;

			XDEBUG_HIGH_REPORT_0(0u,"Buffering linked event info");
		}
		else
		{
			/* Save the linked info as current */
			cons[con_entry].specific.record.event_current_linked_info_available = XTRUE;

			PANEL_MergeEventInfo(&cons[con_entry].specific.record.event_current_linked_info, event_info);
			cons[con_entry].specific.record.event_current_linked_info.event = *linked_event;

			PANEL_NotifyEventAsync(con_entry, PANEL_MSG_RECORD_EVENT_LINKED_AVAILABLE);
		}
	}
	else
	{
		XDEBUG_HIGH_REPORT_0(0u,"Discarded linked info due to wrong call sequence or unknown xcon");
	}

	PANEL_Unlock();

	XDEBUG_EAPIEXIT_1(0u, "status:%d", X_OK);
	return X_OK;
}

/*---------------------------------------------------------------------------*/
PRVFUNC void PANEL_MergeEventInfo(_out_ PANEL_EVENT_INFO *panel_event_info,
								  _in_  const XCONN_EVENT_INFO *event_info)
/*!<
  \Description: Merge the event info received from 48 in to the panel event info
  \Parameters:
      \- panel_event_info : The target of the merge
      \- event_info :		The source of the merge
  \Returns: None.
\*---------------------------------------------------------------------------*/
{
	panel_event_info->start_time = event_info->start_time;
	panel_event_info->duration   = event_info->duration;
    panel_event_info->record_restrictions = event_info->record_restrictions;
	if (event_info->cached)
	{
		panel_event_info->cached = *(event_info->cached);
		panel_event_info->is_cached_valid = XTRUE;
	}

	if (event_info->extended)
	{
		panel_event_info->extended = *(event_info->extended);
		panel_event_info->is_extended_valid = XTRUE;
	}
}


/*---------------------------------------------------------------------------*/
PRVFUNC void PANEL_ResetEventInfo(_out_ PANEL_EVENT_INFO *panel_event_info)
/*!<
  \Description: Resets the panel event info
  \Parameters:
      \- panel_event_info : The event info to be reset
  \Returns: None
\*---------------------------------------------------------------------------*/
{
	panel_event_info->is_cached_valid   = XFALSE;
	panel_event_info->is_extended_valid = XFALSE;
}


/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS PANEL_Build_CgmsA_Dbag(_out_ XUCHAR *pBag, _in_ _out_ int *pBag_len, _in_ XULONG info)
/*!<
  \Description: builds dbag for PR6-CGMS-A bits variable
  \Parameters:
      \- pBag : the data bag to be build
      \- pBag_len : in - maximum length of the data bag 
					out - pointer to returned actual data bag length
      \- indo: info to be saved in the data bag
  \Returns: None
\*---------------------------------------------------------------------------*/
{
	XSTATUS status;
	XULONG actual_length;  /* Temporary variable of the correct type for API call, below */

	/* create dbag */
	status = PVR_DBAG_Create(pBag, *pBag_len, CONTENT_INFO_DBAG_CURRENT_VERSION);

	/* set cgms-a bits in dbag*/
	if (status == X_OK) {
		status = PVR_DBAG_SetUintItem(pBag, CONTENT_INFO_DBAG_CGMS_A_TAG, info);
	}

	/* get dbag length */
	if (status == X_OK) {
		status =  PVR_DBAG_GetLen(pBag, &actual_length);
	}

	if (status == X_OK) {
		*pBag_len = (int) actual_length;
	}

	return status;
}

PUBFUNC XSTATUS PANEL_RecOnActive(_in_ XUSHORT con_entry)
/*!<
  \Description: the post the parental rating 
  \Parameters:
      \- con_entry : Record xconnection
   \Returns: X_OK
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC("PANEL_RecOnActive")
    XSTATUS stat=XSTATUS_OK;

    /* Request an initial offset value, to set up the polling if needed,
    don't care if succeeds or failes */
    if (cons[con_entry].specific.record.is_pr_valid)
    {
        XDEBUG_LOW_REPORT_2 (0u, "PARENTAL_RATING_INFO> has_been_active=%d "
        "parental_rating %d", cons[con_entry].has_been_active, cons[con_entry].specific.record.event_rating);
        if(cons[con_entry].has_been_active==XTRUE)
        {
            stat = PANEL_StoreMetadataBlob(
                            cons[con_entry].xcon,
                            E_PSC_BOOKMARK_REACHED_PARENTAL_RATING,
                            &cons[con_entry].specific.record.event_rating,
                            sizeof(cons[con_entry].specific.record.event_rating),
                            XTRUE);
        }
        else
        {
            stat = PANEL_StoreMetadataBlob(
                            cons[con_entry].xcon, 
                            E_PSC_BOOKMARK_REACHED_PARENTAL_RATING,
                            &cons[con_entry].specific.record.event_rating,
                            sizeof(cons[con_entry].specific.record.event_rating),
                            XFALSE);
        }
        cons[con_entry].specific.record.is_pr_valid = XFALSE;
        XDEBUG_LOW_REPORT_2 (0u, "PARENTAL_RATING_INFO> Store cache data storemetadatablob returns stat:%d "
           "parental_rating %d", stat, cons[con_entry].specific.record.event_rating); 
    }
    if (cons[con_entry].specific.record.is_fp_valid)
    {
        if(cons[con_entry].has_been_active==XTRUE)
        {
            stat = PANEL_StoreMetadataBlob(
                                cons[con_entry].xcon,
                                E_PSC_BOOKMARK_REACHED_NEW_FINGERPRINT,
                                &cons[con_entry].specific.record.fp_info,
                                sizeof(cons[con_entry].specific.record.fp_info),
                                XTRUE);
        }
        else
        {
            stat = PANEL_StoreMetadataBlob(
                                cons[con_entry].xcon,
                                E_PSC_BOOKMARK_REACHED_NEW_FINGERPRINT,
                                &cons[con_entry].specific.record.fp_info,
                                sizeof(cons[con_entry].specific.record.fp_info),
                                XFALSE);
        }
        stat = XSTATUS_OK;
        cons[con_entry].specific.record.is_fp_valid = XFALSE;
        XDEBUG_LOW_REPORT_2 (0u, "MY_DEBUG_FINGERPRINT> Store cache data storemetadatablob returns stat:%d "
            "last byte:%d",stat, cons[con_entry].specific.record.fp_info.region_data[9]);
    }
	return stat;
}



/*===========================================================================*/
PUBFUNC XSTATUS PANEL_RecordAllowRelease(_in_  XCONNECTION    xcon)
{
    XDEBUG_DEFINE_FUNC("PANEL_RecordAllowRelease")

    unsigned short con_entry;
    XSTATUS status;

    PANEL_Lock();

    XDEBUG_HIGH_REPORT_1(0u,"API call xcon(%d)", xcon);

    status = PANEL_GetEntryByXCon(xcon,&con_entry);

    if (status == X_OK)
    {
        PANEL_Fsm(con_entry, PANEL_EVENT_USER_ALLOW_RELEASE, 0);
    }
    else
    {
        XDEBUG_WARNING_1(0u,"Bad parameter xcon(%d)", xcon);
    }

    XDEBUG_HIGH_REPORT_1(0u,"API ret(%d)", status);

    PANEL_Unlock();

    return status;
}

