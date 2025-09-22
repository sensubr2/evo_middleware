#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include "xtvtypes.h"
#include "porting.h"
#include "type.h"
#include "hditype.h"
#include "hdidemux.h"
#include "hx_vcr.h"
#include "hdievent.h"
#include "ucos.h"
#ifndef DSS_PLATFORM
#include "playlist_engine.h"
#else /*TODO fix this once API is brought together*/
#include "ple_api.h"
#define E_SPLICING_TYPE_CLEAR_AD CLEAR_AD
#define E_SPLICING_TYPE_RETURN_TO_BROADCAST RETURN_TO_BROADCAST
#define E_SPLICING_TYPE_RETURN_TO_BROADCAST_NEW_PMT RETURN_TO_BROADCAST_NEW_PMT
#endif // ! DSS_PLATFORM
#include "xdebug.h"
#include "xtvlite.h"
#include "xlTask.h"
/* the PMT was stored during record */
// #define XTVSER_CONFIG_PROJECT_HARM_CORE

/* reference - from hdidemux header
#define ESD_VIDEO              (0x02)
#define ESD_AUDIO              (0x04)  
#define ESD_SUBTITLE           (0x06)
#define ESD_TELETEXT           (0x07)
#define ESD_DSMCC_OBJ_CAROUSEL (0x08) 
#define ESD_AUDIO_AC3          (0x09)
#define ESD_AUDIO_DOLBY_PLUS   (0x0A)
#define ESD_VIDEO_HD           (0x0B)
#define ESD_VIDEO_MPEG4        (0x0C)
#define ESD_AUDIO_MPEG4        (0x0D)
#define ESD_PCR                (0xFF)*/

#define HARM_PMT_MAGIC_STRING "Harm Pmt Magic String"

typedef struct _SPLICE_PMT_PARAMS
{
    XCONNECTION xconnection;
    XCONNECTION subXconnection;
    SPLICING_TYPE splicing_type;
    USHORT length;
    UBYTE *pPmt;
    void *pPrivate_Data;
} SPLICE_PMT_PARAMS;



typedef struct _HARM_PMT
{
    char        magic_string[sizeof(HARM_PMT_MAGIC_STRING)];
    XUSHORT	video_pid;
    XUSHORT	audio_pid;
    XUSHORT	pcr_pid;
    XUSHORT     ecm_pid;
} HARM_PMT;


typedef struct dsm_service_ref
{
    ULONG    service_id;             /*!< DTV Channel Object ID */
    UBYTE    transport_stream_id;    /*!< DTV Transponder       */
    USHORT   original_network_id;    /*!< DTV Network           */
}DSM_SERVICE_REF;

typedef DSM_SERVICE_REF SERVICE_REF;

typedef struct
{
    SERVICE_REF service_ref;
    USHORT  end_of_section;
    USHORT  end_of_program_info;
}EDT_HEADER;

#ifndef XL_MAX_PIDS
#define XL_MAX_PIDS		32
#endif

#ifndef DSS_PLATFORM
#ifdef XTVSER_FEATURE_XADS
#define HDISetConsumerPidsXt HDISetConsumerPidsLite
#define PLE_PMTProcessingComplete HDIPMTProcessingComplete
#endif /* XTVSER_FEATURE_XADS */
typedef HDI_STATUS PLE_STATUS;
#define COREDriverDebug printf
#endif

static ESDESC			cached_pids[XL_MAX_PIDS];
static int				num_cached_pids = 0;
static int SetHdiPids(DEVICE_NO demux, ESDESC *pids, int pidCount);


static UBYTE RetrieveByteFromTable(const UBYTE *inbytes, USHORT *bytes_processed)
{
    UBYTE outval;
    outval = inbytes[bytes_processed[0]];
    bytes_processed[0] += 1u;
    return (outval);
}

static USHORT RetrieveShortFromTable(const UBYTE *inbytes, USHORT *bytes_processed)
{
    USHORT outval;
    outval = (USHORT)(((USHORT)inbytes[bytes_processed[0]]) << 8) + 
            (USHORT)(inbytes[bytes_processed[0] + 1u]);
    bytes_processed[0] += 2u;
    return (outval);
}

static ULONG RetrieveLongFromTable(const UBYTE *inbytes, USHORT *bytes_processed)
{
    ULONG outval;
    outval = ((ULONG)inbytes[bytes_processed[0]] << 24) +
             ((ULONG)inbytes[bytes_processed[0] + 1u] << 16) +   
             ((ULONG)inbytes[bytes_processed[0] + 2u] << 8) +   
             ((ULONG)inbytes[bytes_processed[0] + 3u]);
    bytes_processed[0] += 4u;
    return (outval);
}

static void ExtractEdtHeader(const UBYTE *p_table,
                             USHORT *bytes_processed,
                             EDT_HEADER *p_edthead)
{
    bytes_processed[0] += 1u; /* ignore table_id */
    p_edthead->end_of_section = RetrieveShortFromTable(p_table, bytes_processed);
    p_edthead->end_of_section = p_edthead->end_of_section + bytes_processed[0];
    bytes_processed[0] += 1u; /* ignore version_number */
    p_edthead->service_ref.service_id = RetrieveLongFromTable(p_table, bytes_processed); 
    p_edthead->service_ref.transport_stream_id = RetrieveByteFromTable(p_table, bytes_processed); 
    p_edthead->service_ref.original_network_id = RetrieveShortFromTable(p_table, bytes_processed); 
    p_edthead->end_of_program_info = RetrieveShortFromTable(p_table, bytes_processed); 
    p_edthead->end_of_program_info = p_edthead->end_of_program_info + bytes_processed[0];     
}
static void ProcessEsHeader(const UBYTE *p_table,
                            ESDESC *pid, 
                            USHORT *bytes_processed,
                            USHORT *end_of_es_info)
{
  USHORT es_info_length;

  pid->es_pid = RetrieveShortFromTable(p_table, bytes_processed);
  es_info_length = RetrieveShortFromTable(p_table, bytes_processed);
  end_of_es_info[0] = bytes_processed[0] + es_info_length;

}
typedef struct _HARM_DSS_PMT
{
    unsigned short video_pid;
    unsigned short audio_pid;
} HARM_DSS_PMT;

static void EdtExtractEsDesc(const UBYTE *p_table, int length, ESDESC *pid, UBYTE req_stream_type)
{
    USHORT bytes_processed = 0u;
    USHORT end_of_es_info;
    UBYTE stream_type;
    ESDESC temp_es_pid;
    EDT_HEADER edthead;

    if((length > strlen(HARM_TEST_CHAIN_PMT_STRING)) &&
       (strncmp(p_table, HARM_TEST_CHAIN_PMT_STRING, strlen(HARM_TEST_CHAIN_PMT_STRING)) == 0))
    {
#ifdef MOR_PLATFORM		
			XL_ParsePmtComponent(p_table, req_stream_type, pid); 
#endif //TODO bring it in from xtvlite
    }
    else if (length == sizeof(HARM_DSS_PMT))
	{
		COREDriverDebug("EdtExtractEsDesc(): Parsing XappLow stored PMT");
    /* used hard coded pids */
    if (req_stream_type == ESD_VIDEO)
    {
	pid->es_pid = ((HARM_DSS_PMT*)p_table)->video_pid;
	COREDriverDebug("EdtExtractEsDesc(): video_pid = %d", pid->es_pid);
    }
    else if (req_stream_type == ESD_AUDIO)
    {
	pid->es_pid = ((HARM_DSS_PMT*)p_table)->audio_pid;
	COREDriverDebug("EdtExtractEsDesc(): audio_pid = %d", pid->es_pid);
    }  
	else
    {
	pid->es_pid = 0xFFFF;
	COREDriverDebug("EdtExtractEsDesc(): bad stream type = %d", req_stream_type);
    }
		//else - fail
	pid->type = req_stream_type;
    return;
	}
    else if (length == sizeof(HARM_PMT))
    {
	/* implemented by JU@NDS */
	HARM_PMT play_pmt;

	memcpy(&play_pmt, p_table, sizeof(HARM_PMT));
	if (strncmp(play_pmt.magic_string, HARM_PMT_MAGIC_STRING, sizeof(HARM_PMT_MAGIC_STRING)) == 0)
	{
	    if (req_stream_type == ESD_VIDEO)
	    {
		pid->es_pid = play_pmt.video_pid;
		pid->type = req_stream_type;
	    }
	    else if (req_stream_type == ESD_AUDIO)
	    {
		pid->es_pid = play_pmt.audio_pid;
		pid->type = req_stream_type;
	    }
	    else		
	    {
		pid->es_pid = 0xFFFF;
		COREDriverDebug("EdtExtractEsDesc(): bad stream type = %d", req_stream_type);
	    }

	}
    }
    else
    {
	COREDriverDebug("EdtExtractEsDesc(): Parsing FullStack stored PMT");
	/*TODO: organize the looping here properly - may be in CoreGetPidsFromEdt level*/
	bytes_processed = 0u;

    pid->es_pid = 0xFFFF;

    ExtractEdtHeader(p_table, &bytes_processed, &edthead);
    bytes_processed = edthead.end_of_program_info;

    while ((bytes_processed < edthead.end_of_section) &&
           (pid->es_pid == 0xFFFF))   
    {
        stream_type = RetrieveByteFromTable(p_table, &bytes_processed);
        ProcessEsHeader(p_table, &temp_es_pid, &bytes_processed, &end_of_es_info);
        if (stream_type == req_stream_type)
        {
            pid->es_pid = temp_es_pid.es_pid;
				pid->type = stream_type;
        }

        bytes_processed = end_of_es_info;
    }
    }
}

void CachePids(ESDESC *pids, int pidCount)
{
	int i;
	for (i=0; i<pidCount; ++i)
	{
		cached_pids[i] = pids[i];	
	}
	num_cached_pids = pidCount;
}

void GetCachedPids(ESDESC *pids, int *pidCount)
{
	int i;
	for (i=0; i<num_cached_pids; ++i)
	{
		 pids[i] = cached_pids[i];	
	}
	*pidCount = num_cached_pids;
}

int SetHdiPids(DEVICE_NO demux, ESDESC *pids, int pidCount)
{
	int i, status = 0;
	for (i=0; i<pidCount; ++i)
	{      
#ifndef LLT_OTT
		if (HDISetConsumerPidsXt(demux, 1, pids+i)!=0)
		{
			status = 1;
		}
#endif
	}
	return status;
}

#define CONTROL_FLAG_DEMUX_CONFIG 1 /* HDISetConsumerPidsXt or not */
#define CONTROL_FLAG_AV_STOP 2 /*HDIStopVide/AudioXt or not*/
#define CONTROL_FLAG_CA_ACTION 4
#define CONTROL_FLAG_IAPP_ACTION 8 /*??*/
#define CONTROL_FLAG_THIS_OR_CACHED 0x10 
#define CONTROL_FLAG_CACHE_THIS 0x20
#define CONTROL_FLAG_REQ_PCR_RECOVERY 0x40

static int CoreGetPidsFromEdt(UBYTE* pEdt, int length, ESDESC *pPids)
{
	
    /* get playback audio and video pid from edt (pmt) */
    EdtExtractEsDesc(pEdt, length, &pPids[0], ESD_VIDEO); 
/*     XDEBUG_ASSERT(corePid.es_pid != PLE_ILLEGAL_PID); /\* make sure Ad is MPEG2 SD *\/ */

    EdtExtractEsDesc(pEdt, length, &pPids[1], ESD_AUDIO);
/*     XDEBUG_ASSERT(corePid.es_pid != PLE_ILLEGAL_PID); /\* make sure Ad is MPEG2 SD *\/ */
	 
	 return 2;
	/* EdtExtractEsDesc(pEdt, length, &corePid, ESD_PCR);*/
/*     XDEBUG_ASSERT(corePid.es_pid != PLE_ILLEGAL_PID); /\* make sure Ad is MPEG2 SD *\/ */
    /*pPids->pcrPid = corePid.es_pid;*/
    
}


/*****************************************************************************/
/*                                                                           */
/*  COREPmtTransferXt - Test version replacing Core version corehdi.c        */
/*                                                                           */
/*****************************************************************************/


HDI_STATUS COREPmtTransferXt(XCONNECTION xconnection,
                             		USHORT data_length,
                             		UBYTE *PmtData)
{
	XUSHORT			numPids;
	ESDESC       pPids[XL_MAX_PIDS];
	DEVICE_NO           demux, producer, consumer;
  PRODUCER_DEV_TYPE   prod_dev_type;
  CONSUMER_DEV_TYPE   cons_dev_type;
	HDI_STATUS           	status;
	  COREDriverDebug("COREPmtTransferXt(xconn=%u)",xconnection);
	status = COREResolveXconnectionXt( xconnection, 
									   &demux, 
									   &prod_dev_type, 
									   &producer, 
									   &cons_dev_type, 
									   &consumer );
	if(status != OK ) 
	{
		COREDriverDebug("HDISetConsumerPidsXt failed: COREResolveXconnectionXt %d status %d\n", 
						xconnection, status);
		return status;
	}
	  numPids = CoreGetPidsFromEdt(PmtData, data_length, pPids);

/* Yael - This is called when the first playback PMT is raised. The pids for this playback
   are taken from the harmonizer GUI (maybe this should be changed
   I removed the call, maybe it is used in DSS for something ? */

/*		status = SetHdiPids(demux, pPids, numPids);*/
		if (status != OK)
		{
			//report an error
			COREDriverDebug("HDISetConsumerPidsXt failed %d\n", status);
		}
		CachePids(pPids, numPids);

    return (status);
	}

/* ple_api.h ****************************************************************/
/*the PLE calls this new function when it needs to send the PMT.*/
/*main_asset xconnection - real xconnection of the live or playback.
pUserData a pointer for later use by the PLE, the core need to get it and to send it back on:
PLE_PMTProcessingComplete with xconnection and pUserData */

void clearCachedPids(void)
{
	num_cached_pids = 0;
}

void cacheLiveVideoPid(USHORT pid)
{
	if (num_cached_pids<XL_MAX_PIDS)
	{
		cached_pids[num_cached_pids].es_pid = pid;
		cached_pids[num_cached_pids].type = ESD_VIDEO;
		num_cached_pids++;
	}
}
void cacheLiveAudioPid(USHORT pid)
{
	if (num_cached_pids<XL_MAX_PIDS)
	{
		cached_pids[num_cached_pids].es_pid = pid;
		cached_pids[num_cached_pids].type = ESD_AUDIO;
		num_cached_pids++;
	}
}


#ifdef XTVSER_FEATURE_XADS 
#ifdef DSS_PLATFORM
PLE_STATUS CoreSplicePMTTransfer(XCONNECTION xconnection, 
										SPLICING_TYPE splicing_type, 
										USHORT length, 
										UBYTE *pPmt,
										void *pPrivate_Data)
{
	HDI_STATUS 	status = 0; 
	static XUSHORT			numPids = 0;
	ESDESC       pPids[XL_MAX_PIDS];
	DEVICE_NO           demux, producer, consumer;
	PRODUCER_DEV_TYPE   prod_dev_type;
  	CONSUMER_DEV_TYPE   cons_dev_type;
	
	status = COREResolveXconnectionXt( xconnection, 
									   &demux, 
									   &prod_dev_type, 
									   &producer, 
									   &cons_dev_type, 
									   &consumer );
	if(status != OK ) 
	{
		COREDriverDebug("HDISetConsumerPidsXt failed: COREResolveXconnectionXt %d status %d\n", 
						xconnection, status);
		return status;
	}
	/* todo sanitize*/
	switch (splicing_type)
	{
	    case E_SPLICING_TYPE_CLEAR_AD:
			numPids = CoreGetPidsFromEdt(pPmt, length, pPids);
			status = SetHdiPids(demux, pPids, numPids);
			if (status != OK)
			{
				//report an error
				COREDriverDebug("CLEAR_AD: set PIDs failed %d\n", status);
			};
			break;
		case E_SPLICING_TYPE_RETURN_TO_BROADCAST:
				status = SetHdiPids(demux, cached_pids, num_cached_pids);
				if (status != OK)
			{
				//report an error
				COREDriverDebug("RETURN_TO_BROADCAST: set PIDs failed %d\n", status);
			};
			break;
#ifndef DSS_PLATFORM			
	    case E_SPLICING_TYPE_RETURN_TO_BROADCAST_NEW_PMT:
			numPids = CoreGetPidsFromEdt(pPmt, length, pPids);
			status = SetHdiPids(demux, pPids, numPids);
			if (status != OK)
			{
				//report an error
				COREDriverDebug("RETURN_TO_BROADCAST_NEW_PMT: set PIDs failed %d\n", status);
			};
		break;
#endif		
		default:
			XDEBUG_ASSERT_ZERO("Unknown splice_type");
			break;
	}
	//
	if (status != OK)
	{
				//report an error
				COREDriverDebug("CoreSplicePMTTransfer: failed %d\n", status);
				return (PLE_STATUS)status;
	}
	PLE_PMTProcessingComplete(xconnection,
#ifndef DSS_PLATFORM	
													subXconnection,
#endif													
			      (status == OK)/*TODO realize boolean status/pmt is valid what is this?*/
												
													,pPrivate_Data);
}
#else
PLE_STATUS CoreSplicePMTTransfer(XCONNECTION xconnection, 
				 XCONNECTION subXconnection,
				 SPLICING_TYPE splicing_type, 
				 USHORT length, 
				 UBYTE *pPmt,
				 void *pPrivate_Data)

{
    XSTATUS status = XSTATUS_OK;
    int ret;
/*     pthread_t pmt_thread; */
/*     struct sched_param paramHigh = {(int)119}; */
/*     pthread_attr_t attrHigh; */
    SPLICE_PMT_PARAMS pmt_params_for_splice;

    /* save the parameters in a global data structuse and call the function in a task */

    pmt_params_for_splice.xconnection = xconnection;
    pmt_params_for_splice.subXconnection = subXconnection;
    pmt_params_for_splice.splicing_type = splicing_type;
    pmt_params_for_splice.length= length;
    pmt_params_for_splice.pPmt =pPmt;
    pmt_params_for_splice.pPrivate_Data =pPrivate_Data;

    COREDriverDebug("COREPmtTransferXt(xcon=%u, sub_xcon = %u), posting to XL_Task\n",
		    xconnection, subXconnection);

    OSQEasyPost(&pmt_params_for_splice, sizeof(pmt_params_for_splice),
		XL_EV_QUEUE,XL_API, XL_TASK, (ULONG)XL_MESSAGE_HANDLE_SPLICE_PMT);

//    status = OSAddTask(CoreSplicePMTTransferTask, 255, DummyStack1, DUMMY_STACK_SIZE);
/*     pthread_attr_init(&attrHigh); */
/*     pthread_attr_setschedpolicy( &attrHigh, SCHED_RR); */
/*     pthread_attr_setschedparam(&attrHigh, &paramHigh); */

/*     ret = pthread_create(&pmt_thread, */
/* 		       &attrHigh, */
/* 		       CoreSplicePMTTransferTask, (void *)&pmt_params_for_splice.pPrivate_Data); */


    return status;
}



void CoreHandleSplicePMTTransfer(SPLICE_PMT_PARAMS *p_pmt_params_for_splice)
{
/* get the global parameters */
    XCONNECTION 	 xconnection 	= p_pmt_params_for_splice->xconnection; 
    XCONNECTION 	 subXconnection = p_pmt_params_for_splice->subXconnection;
    SPLICING_TYPE 	 splicing_type 	= p_pmt_params_for_splice->splicing_type;
    USHORT 		 length 	= p_pmt_params_for_splice->length;
    UBYTE 		*pPmt 		= p_pmt_params_for_splice->pPmt;
    void 		*pPrivate_Data	= p_pmt_params_for_splice->pPrivate_Data;

    HDI_STATUS 	status = 0; 
    static XUSHORT			numPids = 0;
    ESDESC       pPids[XL_MAX_PIDS];
    DEVICE_NO           demux, producer, consumer;
    PRODUCER_DEV_TYPE   prod_dev_type;
    CONSUMER_DEV_TYPE   cons_dev_type;
	

    COREDriverDebug("\nCoreHandleSplicePMTTransferTask(xcon=%u, sub_xcon = %u), handling pmt\n",
		    xconnection, subXconnection);
	


    status = COREResolveXconnectionXt( xconnection, 
				       &demux, 
				       &prod_dev_type, 
				       &producer, 
				       &cons_dev_type, 
				       &consumer );
    if(status != OK ) 
    {
	COREDriverDebug("HDISetConsumerPidsXt failed: COREResolveXconnectionXt %d status %d\n", 
			xconnection, status);
	return status;
    }
    /* todo sanitize*/
    switch (splicing_type)
    {
	case E_SPLICING_TYPE_CLEAR_AD:
	    numPids = CoreGetPidsFromEdt(pPmt, length, pPids);
	    status = SetHdiPids(demux, pPids, numPids);
	    if (status != OK)
	    {
		//report an error
		COREDriverDebug("CLEAR_AD: set PIDs failed %d\n", status);
	    };
	    break;
	case E_SPLICING_TYPE_RETURN_TO_BROADCAST:
	    status = SetHdiPids(demux, cached_pids, num_cached_pids);
	    if (status != OK)
	    {
		//report an error
		COREDriverDebug("RETURN_TO_BROADCAST: set PIDs failed %d\n", status);
	    };
	    break;
#ifndef DSS_PLATFORM			
	case E_SPLICING_TYPE_RETURN_TO_BROADCAST_NEW_PMT:
	    numPids = CoreGetPidsFromEdt(pPmt, length, pPids);
	    status = SetHdiPids(demux, pPids, numPids);
	    if (status != OK)
	    {
		//report an error
		COREDriverDebug("RETURN_TO_BROADCAST_NEW_PMT: set PIDs failed %d\n", status);
	    };
	    break;
#endif		
	default:
	    XDEBUG_ASSERT_ZERO("Unknown splice_type");
	    break;
    }
    //
    if (status != OK)
    {
	//report an error
	COREDriverDebug("CoreSplicePMTTransfer: failed %d\n", status);
	return (PLE_STATUS)status;
    }
    PLE_PMTProcessingComplete(xconnection,
#ifndef DSS_PLATFORM	
			      subXconnection,
#endif													
			      (status == OK)/*TODO realize boolean status/pmt is valid what is this?*/
				  
			      ,pPrivate_Data);
	
	
}

#endif // DSS_PLATOFRM

#endif /* XTVSER_FEATURE_XADS */

