/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
 
  ===========================================================================
  Description:
  ~~~~~~~~~~~~
  XtvLite level interface is an adaptation layer for NDS XTV system drivers testing.
  It provides a simple complication-free interface to the play/record drivers.
  and should be implemented by the platform manufacturer.

  Created by Shlomi Rosenberg Dec 2003

  This XTVLite is for working with NDS core version 4.2
  ===========================================================================
\*****************************************************************************/


/*****************************************************************************\
  \Include files
\*****************************************************************************/
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include "type.h"
#include "xtvtypes.h"
#include "xdebug_ng.h"
#include "xtvlite.h"
#include "xtvliteh.h"

#include "porting.h"
#include "hditype.h"
#include "hdidemux.h"
#include "hx_vcr.h"
#include "hdievent.h"
#include "ucos.h"
#include "plo_api.h"
#include "ple_api.h"
#include "playrecord.h" // for PlayStop & LiveStart shortcut
//#include "rasp.h"
//#include "rasptest.h"
#include "meta_def.h"
#include "meta_ext_rasp.h"
#include "meta_ext_rasp_int.h"
#include "sig_dummy.h"
#include "xlTask.h"

#include "ple_config.h" //for RB_FILENAME
/*****************************************************************************\
  \Definitions
\*****************************************************************************/

#define LOCK_TIMEOUT    5
#define TEST_POLARIZATION   HORIZONTAL

#define CHANNEL_370_FREQ 109100000 /* 109064000 */
#define CHANNEL_111_FREQ 100300000

#ifndef TEST_FREQUENCY
#define TEST_FREQUENCY		114900000
#endif
#define TEST_FEC_RATE		FEC_6_7




#define HDISetPlaySpeedXt(fileTag, speed) PLE_SetSpeed((fileTag), (speed))
#define HDISetPlayPositionXt(producer, seekMode, position) PLE_SetPosition((producer), (seekMode), (position))


#define HDISetConsumerPidsXt( demux, pidCount, pids ) PLE_SetConsumerPIDs((demux), (pidCount), (pids))

XDEBUG_DEFINE_FILE(__FILE__,HARM)
/*****************************************************************************\
  \Constants
\*****************************************************************************/
/* version string_for WHAT.COM */
static const char *HelloString = "@(#)"MODULE_NAME":"MODULE_VER" "__DATE__" " __TIME__;


/*****************************************************************************\
  \Variables
\*****************************************************************************/
/* DIRECTV Tuning Parameters Structures */
static DIGITAL_TUNE_REQUEST DigitalTuneRequest, StoreTuneRequest;
static DIRECTV_TUNE_REQUEST DirectvTuneRequest;
static int rec_tuned_tuner = 0, live_tuned_tuner = 0;
/* Counter for each tune request */
static ULONG TuneRequestCounter = 100;
/* Indicate if a locked event has been received */
static volatile BOOLEAN LockedEventReceived = FALSE;
#define AUDIO_AVAILIBLE 0x01
#define VIDEO_AVAILIBLE 0x02
static  XUCHAR PlaybackAVFlags;
XULONG tag = 0; //shortcut for xlTask to getPosition from ple
extern unsigned int XADSDemux;
static PL_ID playlist_handle = ILLEGAL_PL_ID;
extern XULONG total_ms, rec_start_pts, rec_end_pts; //dsm_dummy.c
extern META_EXT_RASP_HANDLE				gRaspHandle;
//static PL_ID rb_playlist_handle = GlobalRBHandle;
/*****************************************************************************\
  \Local Function prototypes
\*****************************************************************************/

extern void CachePids(ESDESC *pids, int pidCount); // in pmtparser.c

static POLARISATION XL_MapPolarity(XL_POLARITY xl_pol)
{
	switch (xl_pol)
	{
	case XL_POLARITY_VERTICAL:	return (VERTICAL);
	case XL_POLARITY_HORIZONTAL:return (HORIZONTAL);
	case XL_POLARITY_LHCP:		return (LHCP);
	case XL_POLARITY_RHCP:		return (RHCP);
	default:					return (LHCP);	/* we have to default to something!! */ 
	}
}

static FEC_RATES XL_MapFEC(XL_FEC_RATES xl_fec)
{
	switch (xl_fec)
	{
	case XL_FEC_1_2: return (FEC_1_2);
    case XL_FEC_2_3: return (FEC_2_3);
    case XL_FEC_3_4: return (FEC_3_4);
    case XL_FEC_5_6: return (FEC_5_6);
    case XL_FEC_7_8: return (FEC_7_8);
    case XL_FEC_6_7: return (FEC_6_7);
	case XL_FEC_NONE:return (FEC_NONE);
    default:		 return (TEST_FEC_RATE);
	}
}
/*****************************************************************************\
  \public Function implementation
\*****************************************************************************/
extern void XTV_Harm_trace(const char *format,...);

#define XTV_Harm_trace COREDriverDebug /* XTV_Harm_trace x */

/* added this for xads, so that we can record the PMT */

typedef struct _HARM_DSS_PMT
{
    unsigned short video_pid;
    unsigned short audio_pid;
} HARM_DSS_PMT;

/*===========================================================================*/
XL_STATUS XL_Init ( void )
{
	XDEBUG_DEFINE_FUNC(XL_Init)
	XUCHAR          temp_comp_id;
	META_STATUS meta_stat = 0;
	PLO_Init();
	PLE_TEST_Init();
	PLE_Init(); 
	XLInitOsResources();
	XLTimerInitOsResources();
	//RaspTestInit();
	//SO_Init();
	//SD_init() ?
	//MetaExtRaspInit(); done in MdiInit by HARMONIZER_Init
	meta_stat = META_EXT_RASP_RegisterConfigListener(XLIndexPortRaspRegisterCb);
	if (meta_stat != META_SUCCESS) {
				XTV_Harm_trace("XL_RecordOpen: META_EXT_RASP_RegisterConfigListener failed with code %d! \n", meta_stat);    
				//return XL_ERROR;
	}
	
	(void) XDEBUG_RegisterComp("XFS", &temp_comp_id, XTRUE, EXTRA_DEBUG | XDEBUG_BIT_ID(XDEBUG_LEVEL_ALL_OLD), NULL, XDEBUG_UNIT_TEST_NONE);
	XH_DebugSetLevel(1,XDEBUG_LEVEL_FATAL);
	XH_DebugSetLevel(2,XDEBUG_LEVEL_FATAL);
	XDEBUG_HIGH_REPORT_1(0u, "XL initialization info: %s", HelloString);
   return XL_OK;
}

/*===========================================================================*/
XL_STATUS XL_RecordOpen(    XCONNECTION             xCon,
                            XULONG                  tuner,
                            XUCHAR                  *fileName,
                            XULONG                  *fileTag,
                            XULONG                  demux,
							XUSHORT			numPids,
                        	XL_PID			*xlPidList,
							XBOOL			isAppend )
{
    ESDESC          pids[XL_MAX_PIDS];
    int             pidCount;
    XULONG          timeOut = 0;
	FILE_OPEN_MODE	openMode;
    POLARISATION	polarity;
	XL_STREAM_CONFIG stream_config; /*ilya upgrade*/
	//META_STATUS meta_stat = 0;
    XTV_Harm_trace("XL_RecordOpen(xCon=%d,tuner=%d,fileName=\"%s\",demux=%d).\n", xCon, tuner, fileName, demux);
		
    /* Set tuning parameters */
    DigitalTuneRequest.mode  = DIRECTV_SATELLITE;
    DigitalTuneRequest.digital_type.directv_request = &DirectvTuneRequest;
    DirectvTuneRequest.advanced_modulation_p     = NULL;
/*ilya upgrade*/
	if( HARMONIZER_GetXConStreamConfig(xCon, &stream_config) != XL_OK)
    {
        XTV_Harm_trace("XL_RecordOpen: HARMONIZER_GetXConStreamConfig failed! \n");    
        return XL_ERROR;
    }
	DirectvTuneRequest.Frequency    = (stream_config.tuningConfig.frequency)?stream_config.tuningConfig.frequency:TEST_FREQUENCY;
	DirectvTuneRequest.code_rate    = (stream_config.tuningConfig.FEC) ? XL_MapFEC(stream_config.tuningConfig.FEC) : TEST_FEC_RATE;
   /*end ilya upgrade for now*/
	//if (!tuners[tuner])
		
	
    /* Configure a tuner, and assosiate to the xCon */
    if( HDIActivateRfFrontEndXt( xCon, SATELLITE, tuner ) != OK ) {
        XTV_Harm_trace("XL_RecordOpen: HDIActivateRfFrontEndXt(xCon=%d, STELLITE, tuner=%d) failed!\n", xCon, tuner );
        return XL_ERROR;
    }
  	polarity = (stream_config.tuningConfig.polarity) ? XL_MapPolarity(stream_config.tuningConfig.polarity) : TEST_POLARIZATION; 
    /* Lock the tuner according to the tuning parameters */
    if( HDISetLnbPolarisationXt( SATELLITE, tuner, polarity ) != OK ) {
        XTV_Harm_trace("XL_RecordOpen: HDISetLnbPolarisationXt(tuner=%d, pol=%d) failed! %s\n", tuner, polarity);
        HDIDeactivateRfFrontEndXt( xCon, SATELLITE, tuner );
        return XL_ERROR;
    }

		TuneRequestCounter++;
    DirectvTuneRequest.tune_request = (TAG)TuneRequestCounter;
    LockedEventReceived				= FALSE;

    XTV_Harm_trace("XL_RecordOpen: Locking to tuner %d...\n", tuner );
    if ( HDIRequestDigitalLockXt( tuner, &DigitalTuneRequest ) != OK ) {
        XTV_Harm_trace("XL_RecordOpen: HDIRequestDigitalLockXt(tuner=%d, freq=%d) failed! %s\n", tuner, DirectvTuneRequest.Frequency );
        HDIDeactivateRfFrontEndXt( xCon, SATELLITE, tuner );
        return XL_ERROR;
    }

    /* Wait for a tuner Lock, cannot use HDIRequestSatStatusXt for non-DVB satellite */
	while ((LockedEventReceived != TRUE) && (timeOut < LOCK_TIMEOUT) ) {
        NDS_OS_Time_Delay (NDS_OS_Time_Tick_Per_Sec());
        timeOut++;
    }

	if (timeOut >= LOCK_TIMEOUT) {
        XTV_Harm_trace("XL_RecordOpen: Tuner lock timeout !!! (tuner=%d)\n", tuner );
        XTV_Harm_trace("XL_RecordOpen: Tuner %d is NOT LOCKED\n", tuner );
        HDIDeactivateRfFrontEndXt( xCon, SATELLITE, tuner );
				rec_tuned_tuner = 0;
        return XL_ERROR;
    }
		XTV_Harm_trace("XL_RecordOpen: Tuner %d is LOCKED\n", tuner );
		rec_tuned_tuner = 1;
		StoreTuneRequest = DigitalTuneRequest;


    /* Normally the producer and consumer are configured before the demux is routed.
     However, when recording, the file is not opened until after the call to HDIDemuxRoutXt.
     This allows the file to be opened and closed without destroying the Xconnection
     when a loss of signal occurs. */
	 if( HDIDemuxRouteXt( demux, xCon, PDT_SATFRONTEND, tuner, CDT_FILE, 0) != OK ) 
	
	{
        XTV_Harm_trace("XL_RecordOpen: HDIDemuxRouteXt(demux=%d,xCon=%d,tuner=%d,fileTag=%d) failed!\n", demux, xCon, tuner, fileTag );
        HDIDeactivateRfFrontEndXt( xCon, SATELLITE, tuner );
				rec_tuned_tuner = 0;
        HDICloseFileXt( (TAG)fileTag );
        return XL_ERROR;
    }

    /* Now we open the recording */
	openMode = (isAppend)? FILE_LINEAR_APPEND : FILE_LINEAR_NEW;
    if( HDIOpenRecordXt( xCon, fileName, openMode, (TAG*)fileTag ) != OK ) {
        XTV_Harm_trace("XL_RecordOpen: HDIOpenRecordXt(xCon=%d, fileName=\"%s\") failed!\n", xCon, fileName );
        HDIDeactivateRfFrontEndXt( xCon, SATELLITE, tuner );
				rec_tuned_tuner = 0;
        HDIDemuxUnrouteXt( demux );
        return XL_ERROR;
    }

    /* And finally set the pids for this recording */
	for( pidCount = 0; pidCount < numPids; pidCount++) {
		/* Pid */
	    pids[pidCount].es_pid = xlPidList[pidCount].pid;
		/* Pid Type */
		switch(xlPidList[pidCount].pidType) {
			case XL_PID_TYPE_VIDEO :
				pids[pidCount].type = ESD_VIDEO;
				break;
			case XL_PID_TYPE_AUDIO :
				pids[pidCount].type = ESD_AUDIO;
				break;
			case XL_PID_TYPE_PCR :
				pids[pidCount].type = ESD_PCR;
				break;
			case XL_PID_TYPE_DATA :
				pids[pidCount].type = ESD_DSMCC_OBJ_CAROUSEL;
				break;
        }
    }

    /* All this PIDS are set in a single call to HDISetConsumerPidsXt. This is
     * different to a Live or Playback XConnection when each PID is set with
     * individual calls to HDISetConsumerPidsXt.                                 */
#undef HDISetConsumerPidsXt
    if( HDISetConsumerPidsXt( demux, pidCount, pids ) != OK ) {
        XTV_Harm_trace("XL_RecordOpen: HDISetConsumerPidsXt(demux=%d, pidCount=%d) failed! %s\n", demux, pidCount );
        HDIDeactivateRfFrontEndXt( xCon, SATELLITE, tuner );
				rec_tuned_tuner = 0;
        HDICloseFileXt( (TAG)fileTag );
        HDIDemuxUnrouteXt( demux );
        return XL_ERROR;
    }
#define HDISetConsumerPidsXt( demux, pidCount, pids ) PLE_SetConsumerPIDs((demux), (pidCount), (pids))
    {
	HARM_DSS_PMT pmt;
	
	for( pidCount = 0; pidCount < numPids; pidCount++)
	{
	    /* Pid Type */
	    switch(xlPidList[pidCount].pidType) {
		case XL_PID_TYPE_VIDEO :
		    pids[pidCount].type = ESD_VIDEO;
		    pmt.video_pid = xlPidList[pidCount].pid;
		    break;
		case XL_PID_TYPE_AUDIO :
		    pids[pidCount].type = ESD_AUDIO;
		    pmt.audio_pid = xlPidList[pidCount].pid;
		    break;
	    }
	}
	

	/* store the PMT pids so we can playback with harm */    
	if (HDISavePmtDataXt(xCon, sizeof(pmt), (UBYTE*)&pmt) != OK)
	{
	    XTV_Harm_trace("XL_RecordOpen: HDISavePmtDataXtp(xcon=%d, length=%d, p_pmt = %p) failed! %s\n",
			   xCon, sizeof(pmt), &pmt);
	    HDIDeactivateRfFrontEndXt( xCon, SATELLITE, tuner );
			rec_tuned_tuner = 0;
	    HDICloseFileXt( (TAG)fileTag );
	    HDIDemuxUnrouteXt( demux );
	    return XL_ERROR;
	}
    }
		if (1)/*strstr(fileName, "RB")!=0*/
		//it is asymmetric with regard to hdi start/stop record
		//we need it before start and also got to shut it down before stop
		{//this is a RB rec., let's register for RASP events on it
				// meta_stat = META_EXT_RASP_RegisterConfigListener(XLIndexPortRaspRegisterCb);
				// if (meta_stat != META_SUCCESS) {
					// XTV_Harm_trace("XL_RecordOpen: META_EXT_RASP_RegisterConfigListener failed with code %d! \n", meta_stat);    
					// return XL_ERROR;
				// }
				//and build a playlist
		}
		
    return X_OK;
}

/*===========================================================================*/
XL_STATUS XL_RecordClose(XCONNECTION xCon)
{
    DEVICE_NO           demux, producer, consumer;
    PRODUCER_DEV_TYPE   prod_dev_type;
    CONSUMER_DEV_TYPE   cons_dev_type;

    XTV_Harm_trace("XL_RecordClose(xCon=%d).\n", xCon);
		
    /* Get all the device detailes for this xConnection */
    if( COREResolveXconnectionXt(xCon, &demux, &prod_dev_type, &producer, &cons_dev_type, &consumer ) != OK ) {
        XTV_Harm_trace("XL_RecordClose: COREResolveXconnectionXt(xCon=%d) failed!\n", xCon );
        return X_ERROR;
    }

    /* Unrout the demux we used for this recording */

	if( HDIDemuxUnrouteXt( demux ) != OK ) 
	{
        XTV_Harm_trace("XL_RecordClose: PLE_DemuxUnRoute(demux=%d) failed!\n", demux );
        return XL_ERROR;
  }
		//if (rec_tuned_tuner) 
		{
    /* Deactivate the tuner we recorded from */
			if( HDIDeactivateRfFrontEndXt( xCon, SATELLITE, producer ) != OK ) {
					XTV_Harm_trace("XL_RecordClose: HDIDeactivateRfFrontEndXt(xCon=%d, tuner=%d) failed!\n", xCon, producer );
					return XL_ERROR;
			}
		}
    /* Close the recorded file */
    if( HDICloseFileXt( (TAG)consumer ) != OK ) {
        XTV_Harm_trace("XL_RecordClose: HDICloseFileXt(fileTag=%d) failed! %s\n", producer );
        return XL_ERROR;
    }
		
    return XL_OK;
}

/*===========================================================================*/
XL_STATUS XL_RecordStart(XCONNECTION xCon)
{
    HDI_STATUS          hdiStat;
    DEVICE_NO           demux, producer, consumer;
    PRODUCER_DEV_TYPE   prod_dev_type;
    CONSUMER_DEV_TYPE   cons_dev_type;
		
    XTV_Harm_trace("XL_RecordStart(xCon=%d).\n", xCon);

    hdiStat = COREResolveXconnectionXt( xCon, &demux, &prod_dev_type, &producer, &cons_dev_type, &consumer );
    if( hdiStat != OK ) {
        XTV_Harm_trace("XL_RecordStart: COREResolveXconnectionXt(xCon=%d) failed!\n", xCon );
        return XL_ERROR;
    }

    hdiStat = HDIStartRecordXt( (TAG)consumer );
    if( hdiStat != OK ) {
        XTV_Harm_trace("XL_RecordStart: HDIStartRecordXt(fileTag=%d) failed!\n", consumer );
        return XL_ERROR;
    }
		
    return XL_OK;
}

/*===========================================================================*/
XL_STATUS XL_RecordStop(XCONNECTION xCon)
{
    DEVICE_NO           demux, producer, consumer;
    PRODUCER_DEV_TYPE   prod_dev_type;
    CONSUMER_DEV_TYPE   cons_dev_type;
		META_STATUS meta_stat = 0;
    XTV_Harm_trace("XL_RecordStop(xCon=%d).\n", xCon);
		meta_stat = META_EXT_RASP_UnRegisterRaspListeners(gRaspHandle);
		if (meta_stat != META_SUCCESS) {
					XTV_Harm_trace( "XL_RecordOpen: META_EXT_RASP_UnRegisterRaspListeners failed with code %d! \n", meta_stat);    
					//return XL_ERROR;
		}
    /* Get all the device detailes for this xConnection */
    if( COREResolveXconnectionXt(xCon, &demux, &prod_dev_type, &producer, &cons_dev_type, &consumer ) != OK ) {
        XTV_Harm_trace("XL_RecordStop: COREResolveXconnectionXt(xCon=%d) failed!\n", xCon );
        return X_ERROR;
    }

    /* Stop the recording */
    if( HDIStopRecordXt( (TAG)consumer ) != OK ) {
        XTV_Harm_trace("XL_RecordStop: HDIStopRecordXt(fileTag=%d) failed!\n", consumer );
        return X_ERROR;
    }

    return XL_OK;
}

/*===========================================================================*/
XL_STATUS XL_PlayOpen(  XCONNECTION             xCon,
                        XUCHAR                  *fileName,
                        XULONG                  *fileTag,
                        XULONG                  decoder,
                        XULONG                  demux,
						XUSHORT			numPids,
                       	XL_PID			*xlPidList )
{
   
  TAG     PlayFileTag;
	XSTATUS 		status = XSTATUS_OK;
	SO_ENTRY  *pitem;
	XLONG          speed = 1000;
	XLONG          position = 0;
  XL_SEEK_MODE    seekMode = XL_SEEK_START;
	 


	/*we need the real name of the main asset, even if it's not the first item in this playlist*/
	//PLE_TEST_GetGlobalHandle(&playlist_handle); // for any PB we should have handle in advance NOT ANYMORE!! CHECK VALUE!!
	//TODO CLEANDISUP!!!
	PLE_TEST_GetPLID(xCon, &playlist_handle);
	if (ILLEGAL_PL_ID==playlist_handle) {
		PLE_TEST_GetInitialPlaylist(&playlist_handle, E_PL_PLAY, fileName);
		PLE_TEST_Store(xCon, playlist_handle);
	}
	XTV_Harm_trace("XL_PlayOpen(xCon=%d,fileName=\"%s\",decoder=%d,demux=%d) playlist_handle=%d\n", 
				xCon, fileName, decoder, demux, playlist_handle);  
	XDEBUG_ASSERT(playlist_handle!=ILLEGAL_PL_ID);
	//if (strncmp(fileName, "PL", 2)==0) //it's not the real file, let's find out
	{ 
		pitem = PLO_GetFirstEntry(playlist_handle);  // i know you know he knows this is ugly thay changed the api datway
		XDEBUG_ASSERT(pitem);
		while (pitem && (pitem->item_type != E_SO_ITEM_TYPE_PLAYBACK))
		{
				pitem = PLO_GetNextEntry(playlist_handle, pitem->entry_id); // i know you know
		}
	}

	/*quick hack for RB file PB*/
	if (strstr(pitem->p_filename, RB_FILENAME)!=0)
	{	
		speed = 0; //should be unnecessary now as it is passed by gui in startplay message
		seekMode = XL_SEEK_END;
	}
	if (PLE_OpenPlay(xCon, pitem->p_filename, seekMode, position, speed, (TAG *) &PlayFileTag )!=OK)
	{
        XTV_Harm_trace("XL_PlayOpen: HDIOpenPlayXt(xCon=%d, fileName=\"%s\") failed!\n", xCon, fileName );
        return XL_ERROR;
  }

  if( HDIEnableDecoderXt( xCon, decoder ) != OK ) {
      XTV_Harm_trace("XL_PlayOpen: HDIEnableDecoderXt(xConn=%d, decoder=%d) failed!\n", xCon, decoder );
      HDICloseFileXt( PlayFileTag );
      return XL_ERROR;
  }
	PLE_DisablePCRRecovery(demux);
    /* Now after both source (tuner), and destination (file) are opened,   we route the demux */
	if( PLE_DemuxRoute( demux, xCon, PDT_FILE, 0, CDT_DECODER, decoder) != OK ) 
	{
        XTV_Harm_trace("XL_PlayOpen: HDIDemuxRouteXt(demux=%d,xCon=%d,fileTag=0x%08x,decoder=%d) failed!\n", demux, xCon, PlayFileTag, decoder );
        HDICloseFileXt( PlayFileTag );
        HDIDisableDecoderXt( decoder );
        return XL_ERROR;
  }
    /* And finally set the pids for this playback */
    PlaybackAVFlags = 0;
/*
	for( i = 0; i < numPids; i++) {
		
        pids[0].es_pid = xlPidList[i].pid;
	
		switch(xlPidList[i].pidType) {
			case XL_PID_TYPE_VIDEO :
                pids[0].type    = ESD_VIDEO;
                PlaybackAVFlags |= VIDEO_AVAILIBLE;
				break;
			case XL_PID_TYPE_AUDIO :
                pids[0].type    = ESD_AUDIO;
                PlaybackAVFlags |= AUDIO_AVAILIBLE;
				break;
			case XL_PID_TYPE_PCR :
				pids[0].type = ESD_PCR;
				break;
			case XL_PID_TYPE_DATA :
				pids[0].type = ESD_DSMCC_OBJ_CAROUSEL;
				break;
        }
        if( HDISetConsumerPidsXt( demux, 1, pids ) != OK ) {
            XTV_Harm_trace("XL_PlayOpen: HDISetConsumerPidsXt(demux=%d, Vpid=%d) for failed!\n", demux, pids[0].es_pid );
            HDICloseFileXt( PlayFileTag );
            HDIDisableDecoderXt( decoder );
            return XL_ERROR;
        }
    }
    if ( HDISetPlaySpeedXt(PlayFileTag, (XLONG)1000 ) != OK) {
        XTV_Harm_trace("XL_PlayOpen: HDISetPlaySpeedXt(fileTag=0x%08x,speed=%d) failed!\n", PlayFileTag, 1000 );
        return XL_ERROR;
    }
*/
    /* Playing from disk we use frame stop mode - it looks better */
    (void) HDISetDefaultStopModeXt(FZ_FRAME);

    tag = (XULONG)PlayFileTag;

    return XL_OK;
}

/*===========================================================================*/
XL_STATUS XL_PlayClose(XCONNECTION xCon)
{
    DEVICE_NO           demux, producer, consumer;
    PRODUCER_DEV_TYPE   prod_dev_type;
    CONSUMER_DEV_TYPE   cons_dev_type;

    XTV_Harm_trace("XL_PlayClose(xCon=%d).\n", xCon);

    /* Get all the device detailes for this xConnection */
    if( COREResolveXconnectionXt(xCon, &demux, &prod_dev_type, &producer, &cons_dev_type, &consumer ) != OK ) {
        XTV_Harm_trace("XL_PlayClose: COREResolveXconnectionXt(xCon=%d) failed!\n", xCon );
        return XL_ERROR;
    }

	if( PLE_DemuxUnRoute( demux ) != OK )
	{
			XTV_Harm_trace("XL_PlayClose: PLE_DemuxUnRoute(demux=%d) failed!\n", demux );
			return X_ERROR;
	}
	
	 /* Close the recorded file 
    if( HDICloseFileXt( (TAG)producer ) != OK ) {
        XTV_Harm_trace("XL_PlayClose: HDICloseFileXt(fileTag=%d) failed!\n", producer );
        return X_ERROR;
    }
	*/
    
    /* Disable the decoder we we used for playback */
    if( HDIDisableDecoderXt( consumer ) != OK ) {
        XTV_Harm_trace("XL_PlayClose: HDIDisableDecoderXt(decoder=%d) failed!\n", consumer );
        return X_ERROR;
    }
		tag = 0;
    return XL_OK;
}

/*===========================================================================*/
XL_STATUS XL_PlayStart(XCONNECTION xCon)
{
    DEVICE_NO           demux, producer, consumer;
    PRODUCER_DEV_TYPE   prod_dev_type;
    CONSUMER_DEV_TYPE   cons_dev_type;

    XTV_Harm_trace("XL_PlayStart(xCon=%d).\n", xCon);

    /* Get all the device detailes for this xConnection */
    if( COREResolveXconnectionXt(xCon, &demux, &prod_dev_type, &producer, &cons_dev_type, &consumer ) != OK ) {
        XTV_Harm_trace( "XL_PlayStart: COREResolveXconnectionXt(xCon=%d) failed!\n", xCon );
        return XL_ERROR;
    }
		
		if (HDISetAudioFormatXt(consumer, HDI_SPDIF, HDI_MPEG_PCM_FORMAT) == FEATURE_NOT_SUPPORTED)
    {
				XTV_Harm_trace("XL_PlayStart: HDISetAudioFormatXt(decoder=%d, HDI_SPDIF, HDI_MPEG_PCM_FORMAT) = FEATURE_NOT_SUPPORTED !\n", consumer );
        if (HDISetIEC958AudioSourceXt(consumer, DECODED_PCM) != OK) {
					XTV_Harm_trace("XL_LiveStart: HDISetIEC958AudioSourceXt(decoder=%d) failed!\n", consumer );
					return XL_ERROR;
				}
    }
		
    /* Start the playback */
		if( PLE_StartPlay((TAG)producer, playlist_handle  ) != OK )
		{
        XTV_Harm_trace( "XL_PlayStart: PLE_StartPlay(producer=%d, playlist_handle=%d) failed!\n", producer, playlist_handle );
        return XL_ERROR;
    }

    /* Normally the system would wait for an OK from CA point of view
     * before starting audio and video */

    /* Start streaming Video to the decoder */
  
	
    if( PLE_StartVideo( consumer ) != OK )
	{
            XTV_Harm_trace("XL_PlayStart: PLE_StartVideo(decoder=%d) failed!\n", consumer );
            return XL_ERROR;
    }


    /* Start streaming Audio to the decoder */
	
	if (PLE_StartAudio( consumer ) != OK ) 
	{
            XTV_Harm_trace("XL_PlayStart: PLE_StartAudio() failed!\n");
            return XL_ERROR;
    }
        
        if( HDISetAudioMute(FALSE))
        {
            XTV_Harm_trace("XL_PlayStart: HDISetAudioMute() failed!\n");
        }

        if( HDIEnableVideoXt(consumer, TRUE))
        {
            XTV_Harm_trace("XL_PlayStart: HDIEnableVideoXt() failed!\n");
        }

        if( HDIEnableVideoPlaneXt(consumer, TRUE))
        {
            XTV_Harm_trace("XL_PlayStart: HDIEnableVideoPlaneXt() failed!\n");
        }
			return XL_OK;
}

/*===========================================================================*/
XL_STATUS XL_PlayStop(XCONNECTION xCon)
{
    DEVICE_NO           demux, producer, consumer;
    PRODUCER_DEV_TYPE   prod_dev_type;
    CONSUMER_DEV_TYPE   cons_dev_type;

    XTV_Harm_trace("XL_PlayStop(xCon=%d).\n", xCon);

    /* Get all the device detailes for this xConnection */
    if( COREResolveXconnectionXt(xCon, &demux, &prod_dev_type, &producer, &cons_dev_type, &consumer ) != OK ) {
        XTV_Harm_trace("XL_PlayStop: COREResolveXconnectionXt(xCon=%d) failed!\n", xCon );
        return XL_ERROR;
    }

    /* Stop decoding video */
   
		if( PLE_StopVideo( consumer, FZ_FRAME ) != OK )

		{
            XTV_Harm_trace("XL_PlayStop: PLE_StopVideo(decoder=%d) failed!\n", consumer );
            return XL_ERROR;
        }
   

    /* Stop decoding audio */

		if (PLE_StopAudio( consumer ) != OK ) 
		{
            XTV_Harm_trace("XL_PlayStop: PLE_StopAudio(decoder=%d) failed!\n", consumer );
            return XL_ERROR;
        }
   
    /* Stop playback */
	if (PLE_ClosePlay(xCon) != OK)
	{
		XTV_Harm_trace("XL_PlayStop: PLE_ClosePlay(xCon=%d) failed!\n", xCon );
	}

    /*if( HDIStopPlayXt( (TAG)producer ) != OK ) {
        XTV_Harm_trace("XL_PlayStop: HDIStopPlayXt(fileTag=%d) failed!\n", producer );
        return XL_ERROR;
    }*/
    return XL_OK;
}

/*===========================================================================*/
XL_STATUS XL_PlaySetPosition(   XCONNECTION     xCon,
                                XLONG          position,
                                XL_SEEK_MODE    seekMode)
{
    HDI_STATUS          hdiStat;
    DEVICE_NO           demux, producer, consumer;
    PRODUCER_DEV_TYPE   prod_dev_type;
    CONSUMER_DEV_TYPE   cons_dev_type;

    XTV_Harm_trace("XL_PlaySetPosition(xCon=%d,position=%d,seekMode=%d).\n", xCon, position, seekMode);

    /* Get all the device detailes for this xConnection */
    if( COREResolveXconnectionXt( xCon, &demux, &prod_dev_type, &producer, &cons_dev_type, &consumer ) != OK ) {
        XTV_Harm_trace("XL_PlaySetPosition: COREResolveXconnectionXt(xCon=%d) failed!\n", xCon );
        return XL_ERROR;
    }

    switch (seekMode) {
    case XL_SEEK_START :
    case XL_SEEK_CURRENT :
        hdiStat = HDISetPlayPositionXt( (TAG)producer, seekMode, position );
        break;
    case XL_SEEK_END :
        hdiStat = HDISetPlayPositionXt( (TAG)producer, seekMode, -position );
        break;
		default:
				 XTV_Harm_trace("XL_PlaySetPosition: Param Error(SeekMode=%d, Position=%d) failed!\n",seekMode, position );
        return XL_ERROR;
    } /* switch */

    /* seekMode should be Begin, End, or Current */
    if(hdiStat  != OK ) {
        XTV_Harm_trace("XL_PlaySetPosition: HDISetPlayPositionXt(fileTag=%d, mode=%d, position=%d) failed!\n",
                       producer, seekMode, position );
        return XL_ERROR;
    }

    return X_OK;
}

/*===========================================================================*/
XL_STATUS XL_PlaySetSpeed(  XCONNECTION     xCon,
                            XLONG          speed)
{

    HDI_STATUS          hdiStat;
    DEVICE_NO           demux, producer, consumer;
    PRODUCER_DEV_TYPE   prod_dev_type;
    CONSUMER_DEV_TYPE   cons_dev_type;


    XTV_Harm_trace("XL_PlaySetSpeed(xCon=%d,speed=%d).\n", xCon, speed);

    /* Get all the device detailes for this xConnection */
    if( COREResolveXconnectionXt( xCon, &demux, &prod_dev_type, &producer, &cons_dev_type, &consumer ) != OK ) {
        XTV_Harm_trace("XL_PlaySetSpeed: COREResolveXconnectionXt(xConn=%d) failed!\n", xCon );
        return XL_ERROR;
    }
		/*frame advance hack*/
		if ((1==speed)||(-1==speed))
		{
			if (speed==1)
			{
				hdiStat = PLE_DecodeNextFrame((TAG)producer);
				if( hdiStat != OK ) {
					XTV_Harm_trace("XL_PlaySetSpeed: PLE_DecodeNextFrame(fileTag=%d) failed!\n", producer);
					return XL_ERROR;
				}
			}
			else
			{
				hdiStat = PLE_DecodePrevFrame((TAG)producer);
				if( hdiStat != OK ) {
					XTV_Harm_trace("XL_PlaySetSpeed: PLE_DecodePrevFrame(fileTag=%d) failed!\n", producer );
					return XL_ERROR;
				}
			}
			return XL_OK;
		}
    hdiStat = HDISetPlaySpeedXt( (TAG)producer, (XLONG)speed );

    if( hdiStat != OK ) {
        XTV_Harm_trace("XL_PlaySetSpeed: HDISetPlaySpeedXt(fileTag=%d, speed=%d) failed!\n", producer, speed );
        return XL_ERROR;
    }

    return XL_OK;
}

/*===========================================================================*/
XL_STATUS XL_LiveOpen(  XCONNECTION     xCon,
                        XULONG          tuner,
                        XULONG          decoder,
                        XULONG          demux,
					    XUSHORT			numPids,
                        XL_PID			*xlPidList)
{
    ESDESC          pids[XL_MAX_PIDS];
    ESDESC          pcrPid;
    int             pidCount;
    XULONG          timeOut = 0;
	XL_STREAM_CONFIG stream_config; /*ilya upgrade*/
    POLARISATION	polarity;

	XCONNECTION     pbXcon = xCon + PLAYBACK_XCON_OFFSET;
	XULONG 			pbDemux = XADSDemux;

    XTV_Harm_trace("XL_LiveOpen(xCon=%d,tuner=%d,decoder=%d,demux=%d).\n", xCon, tuner, decoder, demux);

    /* Set tuning parameters */

			DigitalTuneRequest.mode  = DIRECTV_SATELLITE;
			DigitalTuneRequest.digital_type.directv_request = &DirectvTuneRequest;
			DirectvTuneRequest.advanced_modulation_p     = NULL;
	/*ilya upgrade*/
			if( HARMONIZER_GetXConStreamConfig(xCon, &stream_config) != XL_OK)
			{
					XTV_Harm_trace("XL_LiveOpen: HARMONIZER_GetXConStreamConfig failed! \n");    
					return XL_ERROR;
			}
		DirectvTuneRequest.Frequency    = (stream_config.tuningConfig.frequency)?stream_config.tuningConfig.frequency:TEST_FREQUENCY;
		DirectvTuneRequest.code_rate    = (stream_config.tuningConfig.FEC) ? XL_MapFEC(stream_config.tuningConfig.FEC) : TEST_FEC_RATE;

			/* Configure a tuner, and assosiate to the xCon */
			if( HDIActivateRfFrontEndXt( xCon, SATELLITE, tuner ) != OK ) {
					XTV_Harm_trace("XL_LiveOpen: HDIActivateRfFrontEndXt(xCon=%d, STELLITE, tuner=%d) failed!\n", xCon, tuner );
					return XL_ERROR;
			}

			polarity = (stream_config.tuningConfig.polarity) ? XL_MapPolarity(stream_config.tuningConfig.polarity) : TEST_POLARIZATION;
			/* Lock the tuner according to the tuning parameters */
			if( HDISetLnbPolarisationXt( SATELLITE, tuner, polarity ) != OK ) {
					XTV_Harm_trace("XL_LiveOpen: HDISetLnbPolarisationXt(tuner=%d, pol=%d) failed! %s\n", tuner, polarity);
					HDIDeactivateRfFrontEndXt( xCon, SATELLITE, tuner );
					live_tuned_tuner = 0;
					return XL_ERROR;
			}

			TuneRequestCounter++;
			DirectvTuneRequest.tune_request = (TAG)TuneRequestCounter;
			LockedEventReceived				= FALSE;
			XTV_Harm_trace("XL_LiveOpen: Locking to tuner %d...\n", tuner );
			if ( HDIRequestDigitalLockXt( tuner, &DigitalTuneRequest ) != OK ) {
					XTV_Harm_trace("XL_LiveOpen: HDIRequestDigitalLockXt(tuner=%d, freq=%d) failed! %s\n", tuner, DirectvTuneRequest.Frequency );
					HDIDeactivateRfFrontEndXt( xCon, SATELLITE, tuner );
					live_tuned_tuner = 0;
					return XL_ERROR;
			}

			/* Wait for a tuner Lock, cannot use HDIRequestSatStatusXt for non-DVB satellite */
		while ((LockedEventReceived != TRUE) && (timeOut < LOCK_TIMEOUT) ) {
					NDS_OS_Time_Delay (NDS_OS_Time_Tick_Per_Sec());
					timeOut++;
			}

		if (timeOut >= LOCK_TIMEOUT) {
					XTV_Harm_trace("XL_LiveOpen: Tuner lock timeout !!! (tuner=%d)\n", tuner );
					XTV_Harm_trace("XL_LiveOpen: Tuner %d is NOT LOCKED\n", tuner );
					HDIDeactivateRfFrontEndXt( xCon, SATELLITE, tuner );
					live_tuned_tuner = 0;
					return XL_ERROR;
			}
			
			XTV_Harm_trace("XL_LiveOpen: Tuner %d is LOCKED\n", tuner );
			live_tuned_tuner = 1;
			StoreTuneRequest = DigitalTuneRequest;
		
    /* Enable the decoder and assosiate it to the xConnection */
    if( HDIEnableDecoderXt( xCon, decoder ) != OK ) {
        XTV_Harm_trace("XL_LiveOpen: HDIEnableDecoderXt(xConn=%d, decoder=%d) failed!\n", xCon, decoder );
        HDIDeactivateRfFrontEndXt( xCon, SATELLITE, tuner );
        return XL_ERROR;
    }

    /* Now after both source (tuner), and destination (decoder) are opened
     * we route the demux */
	PLE_TEST_GetPLID(xCon, &playlist_handle);
	if (ILLEGAL_PL_ID==playlist_handle) {
		PLE_TEST_GetInitialPlaylist(&playlist_handle, E_PL_LIVE, "LIVE");
		PLE_TEST_Store(xCon, playlist_handle);
	}
	
	
	PLE_DisablePCRRecovery(demux);
	if 
	( PLE_DemuxRoute( demux, xCon, PDT_SATFRONTEND, tuner, CDT_DECODER, decoder) != OK ) 
	{
        XTV_Harm_trace("XL_LiveOpen: PLE_DemuxRoute(demux=%d,xCon=%d,tuner=%d,decoder=%d) failed!\n", demux, xCon, tuner, decoder );
        HDIDeactivateRfFrontEndXt( xCon, SATELLITE, tuner );
				live_tuned_tuner = 0;
        HDIDisableDecoderXt( decoder );
        return XL_ERROR;
    }
		PLE_DisablePCRRecovery(pbDemux);
		if ( PLE_DemuxRoute( pbDemux, pbXcon, PDT_FILE, 0xFFFF, CDT_UNSPECIFIED, 0xFFFF) != OK)
		{
        XTV_Harm_trace("XL_LiveOpen: HDIDemuxRouteXt(demux=%d,xCon=%d) for playback failed!\n", pbDemux, pbXcon);
				PLE_DemuxUnRoute(demux);
        return XL_ERROR;
    }
    /* And finally set the pids for this playback */
    PlaybackAVFlags = 0;
	for( pidCount = 0; pidCount < numPids; pidCount++) {
		/* Pid */
        pids[pidCount].es_pid = xlPidList[pidCount].pid;
		/* Pid Type */
		switch(xlPidList[pidCount].pidType) {
			case XL_PID_TYPE_VIDEO :
			    pids[pidCount].type    = ESD_VIDEO;
			    pcrPid.es_pid   = xlPidList[pidCount].pid;
			    PlaybackAVFlags |= VIDEO_AVAILIBLE;
			    /* inform PLE of the live video pid */
				break;
		    case XL_PID_TYPE_AUDIO :
				pids[pidCount].type    = ESD_AUDIO;
				PlaybackAVFlags |= AUDIO_AVAILIBLE;
				if(!(PlaybackAVFlags & VIDEO_AVAILIBLE))
					pcrPid.es_pid = xlPidList[pidCount].pid;
				/* inform PLE of the live audio pid */
				break;
			case XL_PID_TYPE_PCR :
				pids[pidCount].type = ESD_PCR;
				//PLE_LivePcrPid ???
				break;
			case XL_PID_TYPE_DATA :
				pids[pidCount].type = ESD_DSMCC_OBJ_CAROUSEL;
				break;
        }
        if( HDISetConsumerPidsXt( demux, 1, pids + pidCount ) != OK ) {
            XTV_Harm_trace("XL_LiveOpen: HDISetConsumerPidsXt(demux=%d, pid=%d) failed!\n", demux, pids[0].es_pid );
            HDIDemuxUnrouteXt( demux );
            HDIDisableDecoderXt( decoder );
            HDIDeactivateRfFrontEndXt( xCon, SATELLITE, tuner );
						live_tuned_tuner = 0;
            return XL_ERROR;
        }
    }

    /* Add the PCR */
	pcrPid.type = ESD_PCR;
    if( HDISetConsumerPidsXt( demux, 1, &pcrPid ) != OK ) /*NB NEW_PLE define above*/{
        XTV_Harm_trace("XL_LiveOpen: HDISetConsumerPidsXt(demux=%d, pid=%d) failed!\n", demux, pids[0].es_pid );
        PLE_DemuxUnRoute(demux);
		#ifndef TMM
				PLE_DemuxUnRoute(pbDemux);			
		#endif
        HDIDisableDecoderXt( decoder );
        HDIDeactivateRfFrontEndXt( xCon, SATELLITE, tuner );
				live_tuned_tuner = 0;
        return XL_ERROR;
    }

	CachePids(pids, numPids);
#ifndef TMM
	PLE_EnablePCRRecovery(pbDemux);
#endif
	if( HDIEnablePcrRecoveryXt(demux))
	{
        XTV_Harm_trace("XL_LiveOpen: HDIEnablePcrRecoveryXt() failed!\n");
        return XL_ERROR;
	}
	if (PLE_StartLive(xCon,pbXcon, playlist_handle)!=OK)
	{
			XTV_Harm_trace("XL_LiveOpen: PLE_StartLive(xCon=%d, playlist_handle=%d) failed!\n", xCon, playlist_handle );	
        PLE_DemuxUnRoute(demux);
		#ifndef TMM
				PLE_DemuxUnRoute(pbDemux);
		#endif
				HDIDemuxUnrouteXt( demux );
        HDIDisableDecoderXt( decoder );
        HDIDeactivateRfFrontEndXt( xCon, SATELLITE, tuner );
				live_tuned_tuner = 0;
        return XL_ERROR;
	}
    /* Playing from live we use black stop mode */
    (void) HDISetDefaultStopModeXt(FZ_FRAME); //ilya changed back from FZ_BLACK FZ_FRAME

    return X_OK;
}

/*===========================================================================*/
XL_STATUS XL_LiveClose(XCONNECTION xCon)
{
    DEVICE_NO           demux, producer, consumer;
    PRODUCER_DEV_TYPE   prod_dev_type;
    CONSUMER_DEV_TYPE   cons_dev_type;
		XULONG pbDemux = XADSDemux;
		SO_HANDLE so_handle = ILLEGAL_SO_HANDLE;
		XSTATUS status = XSTATUS_OK;
    XTV_Harm_trace("XL_LiveClose(xCon=%d).\n", xCon);

    /* Get all the device detailes for this xConnection */
    if( COREResolveXconnectionXt(xCon, &demux, &prod_dev_type, &producer, &cons_dev_type, &consumer ) != OK ) {
        XTV_Harm_trace("XL_LiveClose: COREResolveXconnectionXt(xCon=%d) failed!\n", xCon );
        return XL_ERROR;
    }

    /* Unrout the demux we used for this recording */

	if( (PLE_DemuxUnRoute( demux   ) != OK ) || 
	    (PLE_DemuxUnRoute( pbDemux ) != OK )) //fixme
	{
        XTV_Harm_trace("XL_LiveClose: PLE_DemuxUnRoute(demux=%d, pbDemux=%d) failed!\n", demux, pbDemux );
        return X_ERROR;
    }
		//if (live_tuned_tuner) 
		{
    /* Deactivate the tuner providing the Live stream */
			if( HDIDeactivateRfFrontEndXt( xCon, SATELLITE, producer ) != OK ) {
					XTV_Harm_trace("XL_LiveClose: HDIDeactivateRfFrontEndXt(xCon=%d, tuner=%d) failed!\n", xCon, producer );
					return XL_ERROR;
			}
			live_tuned_tuner = 0;
		}
    /* Disable the decoder use for Live viewing */
    if( HDIDisableDecoderXt( consumer ) != OK ) {
        XTV_Harm_trace("XL_LiveClose: HDIDisableDecoderXt(decoder=%d) failed!\n", consumer );
        return X_ERROR;
    }
		
    return XL_OK;
}

/*===========================================================================*/
XL_STATUS XL_LiveStart(XCONNECTION xCon)
{
    DEVICE_NO           demux, producer, consumer;
    PRODUCER_DEV_TYPE   prod_dev_type;
    CONSUMER_DEV_TYPE   cons_dev_type;

    XTV_Harm_trace("XL_LiveStart(xCon=%d).\n", xCon);

    /* Get all the device detailes for this xConnection */
    if( COREResolveXconnectionXt(xCon, &demux, &prod_dev_type, &producer, &cons_dev_type, &consumer ) != OK ) {
        XTV_Harm_trace("XL_LiveStart: COREResolveXconnectionXt(xCon=%d) failed!\n", xCon );
        return XL_ERROR;
    }
    if (HDISetAudioFormatXt(consumer, HDI_SPDIF, HDI_MPEG_PCM_FORMAT) == FEATURE_NOT_SUPPORTED)
    {
				XTV_Harm_trace("XL_LiveStart: HDISetAudioFormatXt(decoder=%d, HDI_SPDIF, HDI_MPEG_PCM_FORMAT) = FEATURE_NOT_SUPPORTED !\n", consumer );
        if (HDISetIEC958AudioSourceXt(consumer, DECODED_PCM) != OK) {
					XTV_Harm_trace("XL_LiveStart: HDISetIEC958AudioSourceXt(decoder=%d) failed!\n", consumer );
					return XL_ERROR;
				}
    }

    /* Normally the system would wait for an OK from CA point of view
     * before starting audio and video */

    /* Start streaming Video to the decoder */
    if(PlaybackAVFlags & VIDEO_AVAILIBLE) {
		if( PLE_StartVideo( consumer ) != OK )
		{
            XTV_Harm_trace("XL_LiveStart: HDIStartVideoXt(decoder=%d) failed!\n", consumer );
            return XL_ERROR;
        }
    }

    /* Start streaming Audio to the decoder */
    if(PlaybackAVFlags & AUDIO_AVAILIBLE) {

		if (PLE_StartAudio( consumer ) != OK ) 

		{
            XTV_Harm_trace("XL_LiveStart: HDIStartAudioXt() failed!\n");
            return XL_ERROR;
        }

        if( HDISetAudioMute(FALSE))
        {
            XTV_Harm_trace("XL_LiveStart: HDISetAudioMute() failed!\n");
        }
    }

    if(PlaybackAVFlags & VIDEO_AVAILIBLE) {
        if( HDIEnableVideoXt(consumer, TRUE))
        {
            XTV_Harm_trace("XL_LiveStart: HDIEnableVideoXt() failed!\n");
            return XL_ERROR;
        }

        if( HDIEnableVideoPlaneXt(consumer, TRUE))
        {
            XTV_Harm_trace("XL_LiveStart: HDIEnableVideoPlaneXt() failed!\n");
            return XL_ERROR;
        }
    }

    return XL_OK;
}

/*===========================================================================*/
XL_STATUS XL_LiveStop(XCONNECTION xCon)
{
    DEVICE_NO           demux, producer, consumer;
    PRODUCER_DEV_TYPE   prod_dev_type;
    CONSUMER_DEV_TYPE   cons_dev_type;

    XTV_Harm_trace("XL_LiveStop(xCon=%d).\n", xCon);

    /* Get all the device detailes for this xConnection */
    if( COREResolveXconnectionXt(xCon, &demux, &prod_dev_type, &producer, &cons_dev_type, &consumer ) != OK ) {
        XTV_Harm_trace("XL_LiveStop: COREResolveXconnectionXt(xCon=%d) failed!\n", xCon );
        return XL_ERROR;
    }

    /* Stop decoding video */
		if( PLE_StopVideo( consumer, FZ_FRAME ) != OK ) //ilya changed  from FZ_BLACK for the sake of pause
	{
        XTV_Harm_trace("XL_LiveStop: HDIStopVideoXt(decoder=%d) failed!\n", consumer );
        return XL_ERROR;
    }
    /* Stop decoding audio */
		if (PLE_StopAudio( consumer ) != OK ) 
	{
        XTV_Harm_trace("XL_LiveStop: HDIStopAudioXt(decoder=%d) failed!\n", consumer );
        return XL_ERROR;
    }

		if (PLE_StopLive(xCon) != OK)
	{
		XTV_Harm_trace("XL_PlayStop: PLE_StopLive(xCon=%d) failed!\n", xCon );
	}
    if( HDIDisablePcrRecoveryXt(demux))
	{
        XTV_Harm_trace("XL_LiveStop: HDIDisablePcrRecoveryXt() failed!\n");
        return XL_ERROR;
	}

    return XL_OK;
}

/*===========================================================================*/
void XL_PrintVersion()
{
    XTV_Harm_trace("%s\n", HelloString );
}

XSTATUS XM_C2L(XCONNECTION xCon)
{
	XTV_Harm_trace("C2L !!! %u", xCon);
	PlayStop(xCon);
	//TODO TODO
	//XTV_Harm_trace("resetting handle to %d for Live", playlist_handle);
	LiveStart(NULL);
	return XSTATUS_OK;
}
PLE_STATUS CORE_OSQPost(XCONNECTION  xconn,
                                               PLE_CORE_EVENT pleCoreEvent,
                                                void   *payload)
{
    return PLE_STATUS_OK;
}

/*#if (defined(_QC_PLAY_RECORD_) || defined(_QC_RASP_) || defined(_QC_FS_))*/
/*****************************************************************************/
/*                                                                           */
/*  OSQPostToCore - Test version replacing Core version from corehdi.c       */
/*                                                                           */
/*****************************************************************************/
OS_STATUS OSQPostToCore(ULONG event, void *payload,
                        USHORT payload_size)						
{
    /* Catch DIGITAL_TUNE events from HDI drivers */
	HDI_PL_FILE_ERROR_XT *file_payload;
	XCONNECTION xCon;
	PL_ID pl_id = ILLEGAL_PL_ID;
	static unsigned int video_stopped = 0, eof_reached = 0;
	static XCONNECTION eof_xcon = (XCONNECTION)0;
    switch (event)
    {
    /* generic (digital) front end */
    case HDI_EV_DIGITAL_TUNE_FRONT_END_NOT_LOCKED_XT:
        LockedEventReceived = FALSE;
        XTV_Harm_trace("OSQPostToCore: Recieved HDI_EV_DIGITAL_TUNE_FRONT_END_NOT_LOCKED_XT\n");
        break;
    case HDI_EV_DIGITAL_TUNE_FRONT_END_LOCKED_XT:
        LockedEventReceived = TRUE;
        XTV_Harm_trace("OSQPostToCore: Recieved HDI_EV_DIGITAL_TUNE_FRONT_END_LOCKED_XT\n");
        break;
    case HDI_EV_FILE_ERROR_XT:
				file_payload = (HDI_PL_FILE_ERROR_XT*)payload;
				xCon = file_payload->xconnection;
				XTV_Harm_trace("OSQPostToCore: ***********************************************");
				XTV_Harm_trace("OSQPostToCore: Recieved HDI_EV_FILE_ERROR_XT on xCon %u\n", xCon);				
				switch(file_payload->error) 
				{
				case FILE_EOF :
							XTV_Harm_trace("OSQPostToCore: ***********************************************\n");
							XTV_Harm_trace("OSQPostToCore: **            END OF FILE                    **\n");
							XTV_Harm_trace("OSQPostToCore: ***********************************************\n");
							if (!(xCon&0x80000000))
							{ // this is main xcon event
								PLE_TEST_GetPLID(xCon, &pl_id);
								XDEBUG_ASSERT(pl_id!=ILLEGAL_PL_ID);
								if (PLE_TEST_IsRB(pl_id)) {
									XTV_Harm_trace("OSQPostToCore: EOF in RB PB!!!");
									XTV_Harm_trace("OSQPostToCore: no post to PLE");
									if (video_stopped) {
										OSQEasyPost(&file_payload->xconnection,	sizeof(file_payload->xconnection), 	XL_EV_QUEUE,	XL_API,	XL_TASK,	(ULONG)XL_MESSAGE_RB_PB_EOF);
										video_stopped = 0;
										eof_reached = 0;
									}
									else {
										eof_reached = 1;
										eof_xcon = file_payload->xconnection;
										//video_stopped = 0;
									}
								}
								return OS_NO_ERR;
							}
							break;
				case FILE_START_OF_FILE :
							XTV_Harm_trace("OSQPostToCore: ***********************************************\n");
							XTV_Harm_trace("OSQPostToCore: **            BEGIN OF FILE                  **\n");
							XTV_Harm_trace("OSQPostToCore: ***********************************************\n");
							break;
				}
				XTV_Harm_trace("OSQPostToCore: post as is to PLE");
				//PLE_OSQPost(file_payload->xconnection, file_payload->error);
				PLE_OSQPost(event, payload, payload_size);
				break;
		case HDI_EV_VIDEO_STATUS_CHANGED_XT :
							XTV_Harm_trace("OSQPostToCore: ***********************************************\n");
							XTV_Harm_trace("OSQPostToCore: **   HDI_EV_VIDEO_STATUS_CHANGED_XT    !!!   **\n");
							XTV_Harm_trace("OSQPostToCore: ***********************************************\n");
							if (((HDI_PL_VIDEO_STATUS_CHANGED_XT *)payload)->video_state.state != VIDEO_RUNNING)
							{
								XTV_Harm_trace("OSQPostToCore: *********VIDEO NOT RUNNING***************\n");
								if (eof_reached) {
										OSQEasyPost(&eof_xcon,	sizeof(eof_xcon), 	XL_EV_QUEUE,	XL_API,	XL_TASK,	(ULONG)XL_MESSAGE_RB_PB_EOF);
										eof_reached = 0;
										video_stopped = 0;
									}
									else {
										//eof_reached = 0;
										video_stopped = 1;
									}
							}
							else
							{
								XTV_Harm_trace("OSQPostToCore: *********VIDEO yes RUNNING***************\n");
								video_stopped = 0;
								eof_reached = 0;
							}
						PLE_OSQPost(event, payload, payload_size);
			break;
    /* Data has successfully been Demux injected */
    case HDI_EV_DATA_INJECTION_COMPLETE_XT:
    /* Data has not successfully been Demux injected */
    case HDI_EV_DATA_INJECTION_FAILED_XT:
    /* Data is not being passed to the Demux quick enough */
    case HDI_EV_DATA_INJECTION_UNDERRUN_XT:			
    default:
        break;
    }
		XTV_Harm_trace("OSQPostToCore: ***********************************************");
    return OS_NO_ERR;
}

/*===========================================================================*/
XL_STATUS XL_PlaylistLoad(XUCHAR *filename)
{
	XL_STATUS xl_status = XL_OK;
	PL_ID pl_id = ILLEGAL_PL_ID;
	PLE_TEST_GetGlobalHandle(&pl_id);
	//XDEBUG_ASSERT( (pGlobalCurrentHandle==NULL) || (pGlobalCurrentHandle==&GlobalRunHandle) );
	xl_status = PLO_CreateFromFile(filename, &pl_id, pl_id==ILLEGAL_PL_ID);
	{
		if (xl_status!=XL_OK) {
			XTV_Harm_trace("PLO_CreateFromFile (filename = %s, handle = %d, create_new = %d)", 
						filename, pl_id, (int)(pl_id==ILLEGAL_PL_ID));
		}
	}
	return xl_status;
}

//#endif defined(_QC_PLAY_RECORD_) || defined(_QC_RASP_) || defined(_QC_FS_))

