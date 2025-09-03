#include "ucos.h"           /* OSQPostToCore */
#include "type.h"
#include "xtvtypes.h"
#include "hditype.h"

#if (BSPCFG_COMP_CA_INCLUDED == 1)
#include "hdica.h"
#endif

#include "hdisectn.h"
#include "hdievent.h"
#include "hdidemux_impl.h"
#include "hdisectn_impl.h"

#include "berr.h"
#include "bkni.h"
#include "bcmastm.h"

#include "diagout.h"

BDBG_MODULE(hdidemux);

static DEMUX_Context gDemuxContext;

static BOOLEAN DEMUX_P_IsAudioPidType(UBYTE type);
static BOOLEAN DEMUX_P_IsVideoPidType(UBYTE type);
static HDI_STATUS DEMUX_P_HandleDecoderPids(DemuxConnection *pDemux, UBYTE no_components, ESDESC *pid_list);
static HDI_STATUS DEMUX_P_HdiTypeToNexus(UBYTE type, ULONG *codec);
static BOOLEAN DEMUX_P_IsPidValid(DEVICE_NO device_no, USHORT scidpid, UBYTE PidType);
static BOOLEAN DEMUX_P_ClearPidCheckStart(DemuxConnection *pDemux, UBYTE PidType);

#ifdef _DEBUG
#define DBG_MSG_DEMUX(X)            NEXUS_SHIM_MSG(X)
#define DBG_WRN_DEMUX(X)            NEXUS_SHIM_WRN(X)
#define DBG_ERR_DEMUX(X)            NEXUS_SHIM_ERR(X)
#else
#define DBG_MSG_DEMUX(X)
#define DBG_WRN_DEMUX(X)
#define DBG_ERR_DEMUX(X)
#endif //_DEBUG

void ConfigureParserbandWithInputband(DemuxConnection *pDemux,
									  NEXUS_ParserBand	NexusParserband,
									  void 				*frontend_handle)
{
	NEXUS_Error 					error				= NEXUS_UNKNOWN;
	NEXUS_ParserBandSettings		parserBandSettings	= {0};
	NEXUS_FrontendHandle			frontend 			= (NEXUS_FrontendHandle)frontend_handle;
	NEXUS_FrontendUserParameters	userParams 			= {0};

	pDemux->uParserBand = NEXUS_ParserBand_Open(NexusParserband);

#if defined (NSK2_NEXUS) || (FEATURE_MEDIACAS_SUPPORT)
    NEXUS_Platform_SetSharedHandle(pDemux->uParserBand, true);
#endif

    DBG_MSG_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "parserBand:0x%X FEH:0x%X",pDemux->uParserBand,frontend_handle));

	NEXUS_ParserBand_GetSettings(pDemux->uParserBand, &parserBandSettings);

	error = NEXUS_Frontend_GetUserParameters(frontend, &userParams);

	if(userParams.isMtsif)
	{
		parserBandSettings.sourceType				= NEXUS_ParserBandSourceType_eMtsif;
		parserBandSettings.sourceTypeSettings.mtsif = NEXUS_Frontend_GetConnector(frontend);
		parserBandSettings.transportType			= NEXUS_TransportType_eTs;
	}
	else
	{
		parserBandSettings.sourceType					= NEXUS_ParserBandSourceType_eInputBand;
		parserBandSettings.sourceTypeSettings.inputBand = (NEXUS_InputBand)userParams.param1;
		parserBandSettings.transportType				= NEXUS_TransportType_eTs;
	}
	error = NEXUS_ParserBand_SetSettings(pDemux->uParserBand, &parserBandSettings);

	DBG_MSG_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "error %d, parserBand 0x%X 0x%X", error, pDemux->uParserBand, parserBandSettings.sourceTypeSettings.mtsif));
}

void* GetFrontendHandleForAssociatedInputband(ULONG uInputBand);

HDI_STATUS DEMUX_Init(void)
{
	int 						i		 	= 0;
	DemuxConnection 			*pDemux		= NULL;
	NEXUS_Error					err			= NEXUS_UNKNOWN;
	NEXUS_PidChannelSettings	pidChannelSettings	= {0};
	NEXUS_SimpleStcChannelHandle	hStcChannel;
	void 						*frontend_handle	= NULL;

    BKNI_Memset(&gDemuxContext, 0, sizeof(gDemuxContext));

    GetDemuxConfig(&gDemuxContext.pDemuxConfig);

    DBG_MSG_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "%d Demux Devices", gDemuxContext.pDemuxConfig->uNumberOfDemuxConnection));

	/*Only one STC channel can be used for all demux devices*/
	{
		NEXUS_SimpleStcChannelSettings	stStcSettings;

		NEXUS_SimpleStcChannel_GetDefaultSettings(&stStcSettings);

		stStcSettings.mode = NEXUS_StcChannelMode_ePcr;
	    if (true == stStcSettings.astm)
	    {
	        stStcSettings.modeSettings.Auto.behavior = NEXUS_StcChannelAutoModeBehavior_eAudioMaster;
	    }
	    hStcChannel = NEXUS_SimpleStcChannel_Create(&stStcSettings);
	}

    for(i = 0; i < gDemuxContext.pDemuxConfig->uNumberOfDemuxConnection; i++)
    {
        pDemux = &(gDemuxContext.astDemux[i]);

       	GetDemuxConnectionConfig(&pDemux->pDemuxConnectionConfig, i);

        pDemux->uInputBand	= pDemux->pDemuxConnectionConfig->uInputBand;
        pDemux->uParserBand = pDemux->pDemuxConnectionConfig->uParserBand; // this will be updated in ConfigureParserbandWithInputband
        pDemux->uIcamBand 	= pDemux->pDemuxConnectionConfig->uIcamBand;
        pDemux->prod_type 	= pDemux->pDemuxConnectionConfig->prod_type;
        pDemux->prod_dev 	= pDemux->pDemuxConnectionConfig->prod_dev;

		frontend_handle = GetFrontendHandleForAssociatedInputband(pDemux->pDemuxConnectionConfig->uInputBand);

		if(frontend_handle == NULL)
		{
			DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "frontend_handle is NULL for the given InputBand"));
			return NOT_OK;
		}
		ConfigureParserbandWithInputband(pDemux,
										 pDemux->pDemuxConnectionConfig->uParserBand,
										 frontend_handle);

        /* Need to coordinate num filters with hdisectn... */
        pDemux->cap.capability = pDemux->pDemuxConnectionConfig->uCapability;

        /* This assumes data (PES) filters are controlled by the DMC_PIDFILTER capability */
        if(pDemux->pDemuxConnectionConfig->uCapability & DMC_PIDFILTER)
        {
            pDemux->cap.num_data_filters = DEMUX_NUM_OF_SUPPORTED_DATA_FILTERS;
        }
        else
        {
            pDemux->cap.num_data_filters = 0;
        }

        /* This assumes section filters are controlled by the DMC_SECTFILTER capability */
        if(pDemux->pDemuxConnectionConfig->uCapability & DMC_SECTFILTER)
        {
            pDemux->cap.num_section_filters = DEMUX_NUM_OF_SUPPORTED_SECTION_FILTERS;
        }
        else
        {
            pDemux->cap.num_section_filters = 0;
        }

		pDemux->stcChannel = hStcChannel;
		//BCMASTM_SetStcChannel(pDemux->stcChannel);

        /* Inform the NDS Core of the capabilities of each demultiplexer */
		{
			DEMUX_CAPABILITY_EX 		stcapabilties_ex	= {0};
			DemuxInfo  				 	stdemux_info		= {0};
			DEMUX_GROUP_CAPABILITIES 	stdemux_group_caps 	= {0};

			stcapabilties_ex.capability				= pDemux->cap.capability;
			stcapabilties_ex.num_data_filters		= pDemux->cap.num_data_filters;
			stcapabilties_ex.num_section_filters	= pDemux->cap.num_section_filters;

			stcapabilties_ex.rf_frontends[0]		= 0;
			stcapabilties_ex.memory_frontends[0]	= INVALID_DEVICE;
			stcapabilties_ex.ip_frontends[0]		= INVALID_DEVICE;
			stcapabilties_ex.decoders[0]			= 0;

			stcapabilties_ex.rf_frontends[1]		= INVALID_DEVICE;
			stcapabilties_ex.memory_frontends[1]	= INVALID_DEVICE;
			stcapabilties_ex.ip_frontends[1]		= INVALID_DEVICE;
			stcapabilties_ex.decoders[1]			= INVALID_DEVICE;

			stdemux_info.demux_no					= i;
			stdemux_info.capabilties_ex				= &stcapabilties_ex;

			stdemux_group_caps.num_section_filters	= pDemux->cap.num_section_filters;
			stdemux_group_caps.num_demuxes			= gDemuxContext.pDemuxConfig->uNumberOfDemuxConnection;
			stdemux_group_caps.demux_info			= &stdemux_info;

        	CORESetDemuxGroupCapabilities(1, &stdemux_group_caps);

        	DBG_MSG_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "%d Demux Devices", gDemuxContext.pDemuxConfig->uNumberOfDemuxConnection));
        }
    } /* end of for-loop */
	return OK;
}

/****************************************************************************
    Configure a demux route
****************************************************************************/
HDI_STATUS HDISHIM_DemuxRouteXt(DEVICE_NO			demux_device,
							XCONNECTION 		xconnection,
							PRODUCER_DEV_TYPE	prod_type,
        					DEVICE_NO 			prod_device,
        					CONSUMER_DEV_TYPE 	cons_type,
        					DEVICE_NO 			cons_device)
{
    int 			i		= 0;
    HDI_STATUS 		status	= OK;
    DemuxConnection	*pDemux	= NULL;

    DBG_MSG_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "demux:%ld xconn:0x%lx prod:(t=%d,d=%ld) cons:(t=%d,d=%ld)",
    					demux_device, xconnection, prod_type, prod_device, cons_type, cons_device));

    /* validate demux_device */
    if (demux_device >= gDemuxContext.pDemuxConfig->uNumberOfDemuxConnection)
    {
    	DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "HARDWARE_RESTRICTION %d", HARDWARE_RESTRICTION));
        return (HARDWARE_RESTRICTION);
    }

    pDemux = &gDemuxContext.astDemux[demux_device];

    /* Print warning if this xconnection is used on another demux */
    for(i = 0; i < gDemuxContext.pDemuxConfig->uNumberOfDemuxConnection; i++)
    {
        if((i != demux_device) && (pDemux->bIsRouted) && (pDemux->xconn == xconnection))
        {
            DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "Duplicate xconnections on demux %d and %ld", i, demux_device));
        }
    }

    /* Mapping of demux device to producer type/number is fixed and
       is set during initialization, so values must match here.
    */
    if((prod_type != pDemux->prod_type) || (prod_device != pDemux->prod_dev))
    {
        DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "Producer type/number is invalid for demux device %ld", demux_device));
        return PARAMETER_ERROR;
    }

    pDemux->xconn		= xconnection;
    pDemux->cons_type 	= cons_type;
    pDemux->cons_dev 	= cons_device;
    pDemux->bIsRouted 	= TRUE;
    pDemux->bIsClosed 	= FALSE;
    pDemux->no_comp 	= 0;

	/* Fix this up. We don't need to know the number of tuners, we just need to know if the prod_dev is valid */
    switch (pDemux->prod_type)
    {
	    case PDT_SATFRONTEND:
	    {
	        if(!BCMSatIsDeviceValid(pDemux->prod_dev))
	        {
	            return HARDWARE_RESTRICTION;
	        }
        }
        break;

    case PDT_CABLEFRONTEND:
        {
	        if(!BCMCableIsDeviceValid(pDemux->prod_dev))
	        {
	            return HARDWARE_RESTRICTION;
	        }
        }
        break;

        case PDT_DTTVFRONTEND:
    case PDT_FILE:
    default:
        return HARDWARE_RESTRICTION;
    }

	/* If present call the routing callback. We do not use the context */
    if(gDemuxContext.demuxRouteCallback.callback)
    {
    	DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "Validate this api - ayappanc"));
        gDemuxContext.demuxRouteCallback.callback(gDemuxContext.demuxRouteCallback.context, demux_device);
    }
    return status;
}


/****************************************************************************
    Tear down a demux route
****************************************************************************/
HDI_STATUS HDISHIM_DemuxUnrouteXt(DEVICE_NO demux_device, XCONNECTION xconnection)
{
    DemuxConnection				*pDemux		= NULL;
	NEXUS_StcChannelSettings	stcSettings = {0};

    DBG_MSG_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "%ld", demux_device));
    xconnection = xconnection;

    /* validate device_no */
    if(demux_device >= gDemuxContext.pDemuxConfig->uNumberOfDemuxConnection)
    {
    	DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "demux_device greater [%d] than no of devices [%d]", demux_device, gDemuxContext.pDemuxConfig->uNumberOfDemuxConnection));
        return (PARAMETER_ERROR);
    }

    pDemux = &(gDemuxContext.astDemux[demux_device]);

	//BCMASTM_Stop(BCMAstm_DecoderControl_Force);

	if(!DEMUX_P_ClearPidCheckStart(pDemux, ESD_AUDIO))
	{
		if (pDemux->audioPidChannel)
		{
	        NEXUS_PidChannel_Close(pDemux->audioPidChannel);
	        pDemux->audioPidChannel = NULL;
	    }
	}
	else
	{
		/*This case should not happend but qctool script has this call sequnce*/
		DBG_WRN_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_WARNING, "HDI spec tells that audio decoder should be stopped before HDIDemuxUnrouteXt() is called"));
		DBG_WRN_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_WARNING, "Because audio decoder is started, audio PID will not be cleared by HDIDemuxUnrouteXt()"));
		DBG_WRN_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_WARNING, "Please stop audio decoder in APP before calling  HDIDemuxUnrouteXt()"));
	}

	if(!DEMUX_P_ClearPidCheckStart(pDemux, ESD_VIDEO))
	{
	    if (pDemux->videoPidChannel)
	    {
	        NEXUS_PidChannel_Close(pDemux->videoPidChannel);
	        pDemux->videoPidChannel = NULL;
	    }
	}
	else
	{
		/*This case should not happend but qctool script has this call sequnce*/
		DBG_WRN_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_WARNING, "HDI spec tells that Video decoder should be stopped before HDIDemuxUnrouteXt() is called"));
		DBG_WRN_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_WARNING, "Because video decoder is started, video PID will not be cleared by HDIDemuxUnrouteXt()"));
		DBG_WRN_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_WARNING, "Please stop vudio decoder in APP before calling  HDIDemuxUnrouteXt()"));
	}

    if(pDemux->pcrPidChannel)
    {
    	NEXUS_SimpleStcChannelSettings stcSettings;

		/* Set Pidchannel into STC handle*/
		NEXUS_SimpleStcChannel_GetSettings(pDemux->stcChannel, &stcSettings);
		stcSettings.modeSettings.pcr.pidChannel = NULL;
		NEXUS_SimpleStcChannel_SetSettings(pDemux->stcChannel, &stcSettings);

        NEXUS_PidChannel_Close(pDemux->pcrPidChannel);
        pDemux->pcrPidChannel = NULL;
    }

	pDemux->TeletextPidSet = false;
	DeallocateTeletextFilterXt(demux_device);

	/* Mark demux as unrouted */
	pDemux->bIsRouted	= FALSE;
	pDemux->xconn		= 0xffffffff;

	/* If present call the unrouting callback */
    if(gDemuxContext.demuxUnrouteCallback.callback)
    {
    	DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "Validate this api - ayappanc"));
        gDemuxContext.demuxUnrouteCallback.callback(gDemuxContext.demuxUnrouteCallback.context, demux_device);
    }
    return OK;
}

/****************************************************************************
****************************************************************************/
HDI_STATUS HDISHIM_SetConsumerPidsXt(DEVICE_NO demux_device, XCONNECTION xconnection, UBYTE no_components, ESDESC *pid_list)
{
    int 			i			= 0;
    HDI_STATUS 		hdiStatus	= OK;
    DemuxConnection	*pDemux		= NULL;
    xconnection = xconnection;

    for(i = 0; i<no_components; i++)
    {
        char *type;

        switch (pid_list[i].type)
        {
            case ESD_VIDEO:
            	type = "VIDEO";
            break;

            case ESD_VIDEO_HD:
            	type = "VIDEO_HD";
            break;

            case ESD_VIDEO_MPEG4:
            	type = "VIDEO_MPEG4";
            break;

            case ESD_AUDIO:
            	type = "AUDIO";
            break;

            case ESD_AUDIO_AC3:
            	type = "AUDIO_AC3";
            break;

            case ESD_AUDIO_DOLBY_PLUS:
            	type = "AUDIO_DOLBY_PLUS";
            break;

            case ESD_AUDIO_MPEG4:
            	type = "AUDIO_MPEG4";
            break;

            case ESD_AUDIO_MPEG4_HE_AAC:
            	type = "AUDIO_MPEG4_HE_AAC";
            break;

            case ESD_AUDIO_MPEG4_HE_AAC_V2:
            	type = "AUDIO_MPEG4_HE_AAC_V2";
            break;

            case ESD_AUDIO_MPEG2_AAC:
            	type = "AUDIO_MPEG2_AAC";
            break;

            case ESD_SUBTITLE:
            	type = "SUBTITLE";
            break;

            case ESD_TELETEXT:
            	type = "TELETEXT";
            	DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "returning: pid_list[i].type %d TELETEXT", pid_list[i].type));
            	return FEATURE_NOT_IMPLEMENTED;
            break;

            case ESD_DSMCC_OBJ_CAROUSEL:
            	type = "DSMCC_OBJ_CAROUSEL";
            break;

            case ESD_PCR:
            	type = "PCR";
            break;

            case ESD_VIDEO_HEVC:
            	type = "VIDEO_HEVC";
            break;

            default:
                DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "default: pid_list[i].type %d", pid_list[i].type));
                /* If any of the PIDs in the list is of type unknown, bail out */
                return PARAMETER_ERROR;
        }
        DBG_MSG_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "demux: %ld pid: %d(0x%x) type: %s", demux_device, pid_list[i].es_pid, pid_list[i].es_pid, type));
    }

    /* validate device_no */
    if (demux_device >= gDemuxContext.pDemuxConfig->uNumberOfDemuxConnection)
    {
    	DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "demux_device greater [%d] than no of devices [%d]", demux_device, gDemuxContext.pDemuxConfig->uNumberOfDemuxConnection));
        return PARAMETER_ERROR;
    }

    pDemux = &gDemuxContext.astDemux[demux_device];

    /* validate xconnection */
    if (pDemux->bIsRouted == FALSE)
    {
    	DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "demux connection not routed %d", NO_XCONNECTION));
        return (NO_XCONNECTION);
    }

    if (no_components == 0)
    {
    	DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "invalid parameter"));
        /* Nothing to do */
        return OK;
    }

	/* Make sure pid values are valid */
	for (i=0; i<no_components; i++)
	{
		if(pid_list[i].es_pid == ESD_CLEAR_PID)
		{
			if(DEMUX_P_ClearPidCheckStart(pDemux, pid_list[i].type) == true)
			{
				DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "device is already active"));
				return COMPONENT_ACTIVE;
			}
		}
		else
		{
			if(DEMUX_P_IsPidValid(demux_device, pid_list[i].es_pid, pid_list[i].type) == FALSE)
			{
				DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "parameter error"));
				return PARAMETER_ERROR;
			}
		}
	}

	DBG_WRN_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_WARNING, "cons_type %d", pDemux->cons_type));

    switch (pDemux->cons_type)
    {
        case CDT_DECODER:
            hdiStatus = DEMUX_P_HandleDecoderPids(pDemux, no_components, pid_list);
		break;

        case CDT_FILE:
            /* No File PIDs for this box */
            hdiStatus = FEATURE_NOT_SUPPORTED;
        break;

        default:
            hdiStatus = PARAMETER_ERROR;
    }

    DBG_MSG_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "hdiStatus %d", hdiStatus));

    return hdiStatus;
}

/****************************************************************************
    Enable PCR recovery
****************************************************************************/
HDI_STATUS HDIEnablePcrRecoveryXt(DEVICE_NO demux_device)
{
    DemuxConnection				*pDemux		= NULL;
    NEXUS_StcChannelSettings	stcSettings	= {0};

    DBG_MSG_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "%ld", demux_device));

    /* validate device_no */
    if(demux_device >= gDemuxContext.pDemuxConfig->uNumberOfDemuxConnection)
    {
    	DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "demux_device greater [%d] than no of devices [%d]", demux_device, gDemuxContext.pDemuxConfig->uNumberOfDemuxConnection));
        return PARAMETER_ERROR;
    }

    pDemux = &gDemuxContext.astDemux[demux_device];

    if(pDemux->bPcrRecovery == TRUE)
    {
    	DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "bPcrRecovery already enabled"));
        return OK;
    }

    if(pDemux->pcrPidChannel == NULL)
    {
        DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "PID channel is not allocated"));
        return (NO_PID);
    }

    {
    	NEXUS_SimpleStcChannelSettings stcSettings;

		/* Set Pidchannel into STC handle*/
		NEXUS_SimpleStcChannel_GetSettings(pDemux->stcChannel, &stcSettings);
    stcSettings.modeSettings.pcr.pidChannel = pDemux->pcrPidChannel;
		NEXUS_SimpleStcChannel_SetSettings(pDemux->stcChannel, &stcSettings);

    //BCMASTM_SetStcChannel(pDemux->stcChannel);
    pDemux->bPcrRecovery = TRUE;
    }

    return OK;
}

/****************************************************************************
    Disable PCR recovery
****************************************************************************/
HDI_STATUS HDIDisablePcrRecoveryXt(DEVICE_NO demux_device)
{
    DemuxConnection				*pDemux		= NULL;
    NEXUS_StcChannelSettings	stcSettings	= {0};

    DBG_MSG_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "%ld", demux_device));

    /* validate device_no */
    if (demux_device >= gDemuxContext.pDemuxConfig->uNumberOfDemuxConnection)
    {
    	DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "demux_device greater [%d] than no of devices [%d]", demux_device, gDemuxContext.pDemuxConfig->uNumberOfDemuxConnection));
        return (PARAMETER_ERROR);
    }

    pDemux = &gDemuxContext.astDemux[demux_device];

    if (pDemux->bPcrRecovery == FALSE)
    {
    	DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "bPcrRecovery already disabled"));
        return OK;
    }

	{
		NEXUS_SimpleStcChannelSettings stcSettings;

		/* Set Pidchannel into STC handle*/
		NEXUS_SimpleStcChannel_GetSettings(pDemux->stcChannel, &stcSettings);
    	stcSettings.modeSettings.pcr.pidChannel = NULL;
		NEXUS_SimpleStcChannel_SetSettings(pDemux->stcChannel, &stcSettings);

    	//BCMASTM_SetStcChannel(NULL);
    	pDemux->bPcrRecovery = FALSE;
	}

    return OK;
}

/****************************************************************************
    Return the current PCR value
****************************************************************************/
HDI_STATUS HDIGetPcrXt(DEVICE_NO demux_device, PCR *pcr_p)
{
    DemuxConnection 		*pDemux			= NULL;
    NEXUS_TimebaseStatus	timebaseStatus	= {0};

    DBG_MSG_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "%ld", demux_device));

    /* validate device_no */
    if (demux_device >= gDemuxContext.pDemuxConfig->uNumberOfDemuxConnection)
    {
    	DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "demux_device greater [%d] than no of devices [%d]", demux_device, gDemuxContext.pDemuxConfig->uNumberOfDemuxConnection));
        return (PARAMETER_ERROR);
    }

    if(pcr_p == NULL)
    {
    	DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "invalid parameter"));
        return (PARAMETER_ERROR);
    }

    pDemux = &gDemuxContext.astDemux[demux_device];

    if(pDemux->bPcrRecovery == FALSE)
    {
    	DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "NO_PCR %d", NO_PCR));
        return (NO_PCR);
    }

    /* Clear out the PCR value */
    BKNI_Memset(pcr_p, 0x00, sizeof(*pcr_p));

    /* lastValue has value pcr(1st~33bit) but it's enough to present timestamp at most case*/
    NEXUS_Timebase_GetStatus(NEXUS_Timebase_e0, &timebaseStatus);

    if (timebaseStatus.pcrValid)
    {
        pcr_p->pcr_value[0] = (timebaseStatus.lastValue & 0xff00007f)<<1; 	/*lastValue (1st~7th) -> pcr_value (2nd~8th) and pcr_value(1st) = 0*/
        pcr_p->pcr_value[1] = (timebaseStatus.lastValue & 0x00007f80)>>7; 	/*lastValue (8th~15th) -> pcr_value (9th~16th)*/
        pcr_p->pcr_value[2] = (timebaseStatus.lastValue & 0x007f8000)>>15; 	/*lastValue (16th~23rd) -> pcr_value (17th~24th)*/
        pcr_p->pcr_value[3] = (timebaseStatus.lastValue & 0x7f800000)>>23; 	/*lastValue (24tht~31st) -> pcr_value (25th~32nd)*/
	 	pcr_p->pcr_value[4] = (timebaseStatus.lastValue & 0x80000000)>>31; 	/*lastValue (32nd) -> pcr_value (33rd)*/
    }
    return OK;
}

/****************************************************************************
    Enable the a/v decoder
****************************************************************************/
HDI_STATUS HDIEnableDecoderXt(XCONNECTION xconn, DEVICE_NO decoder)
{
    HDI_STATUS hdiStatus;

    /* Qualify the decoder number first */
    if (BCMVIDEO_IsValidAVDevice(decoder) != OK)
    {
    	DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "invalid parameter"));
        return (PARAMETER_ERROR);
    }

    hdiStatus = AUDIO_EnableDecoder(xconn, decoder);
    if (hdiStatus)
    {
    	DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "error %d", hdiStatus));
        return (hdiStatus);
    }
    hdiStatus = BCMVIDEO_EnableDecoder(xconn, decoder);
    if (hdiStatus)
    {
    	DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "error %d", hdiStatus));
        return (hdiStatus);
    }

#ifndef NEXUS_BCM_HDI_TWEAK
    hdiStatus = BCMSTILL_EnableDecoder(xconn, decoder);
    if (hdiStatus)
    {
        return (hdiStatus);
    }
#endif //!NEXUS_BCM_HDI_TWEAK
	return OK;
}

/****************************************************************************
    Disable the a/v decoder
****************************************************************************/
HDI_STATUS HDIDisableDecoderXt(DEVICE_NO decoder)
{
    HDI_STATUS hdiStatus;

    /* Qualify the decoder number first */
    if (BCMVIDEO_IsValidAVDevice(decoder) != OK)
    {
    	DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "PARAMETER_ERROR %d", PARAMETER_ERROR));
        return (PARAMETER_ERROR);
    }

    hdiStatus = BCMVIDEO_DisableDecoder(decoder);
    if(hdiStatus)
    {
    	DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "hdiStatus %d", hdiStatus));
        return (hdiStatus);
    }

    hdiStatus = AUDIO_DisableDecoder(decoder);
    if (hdiStatus)
    {
    	DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "hdiStatus %d", hdiStatus));
        return (hdiStatus);
    }

#ifndef NEXUS_BCM_HDI_TWEAK
    hdiStatus = BCMSTILL_DisableDecoder(decoder);
    if(hdiStatus)
    {
    	DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "hdiStatus %d", hdiStatus));
        return (hdiStatus);
    }
#else
	printf("%d %s>>%s()\n", __LINE__, __FILE__, __FUNCTION__);
#endif //!NEXUS_BCM_HDI_TWEAK

    return OK;
}

/****************************************************************************
    Send this over to the sectn driver to handle filters
****************************************************************************/
HDI_STATUS HDIAllocatePesFilterXt(DEVICE_NO device_no, UBYTE pes_data_filter_id)
{
    return AllocatePesFilterXt(device_no, pes_data_filter_id, false);
}

/****************************************************************************
    Send this over to the sectn driver
****************************************************************************/
HDI_STATUS HDIConfigurePesFilterXt(DEVICE_NO device_no, UBYTE pes_data_filter_id,
                                   USHORT filter_qualifier, USHORT pid)
{
    return ConfigurePesFilterXt(device_no,
                                   pes_data_filter_id,
                                   filter_qualifier,
                                   pid, NULL, NULL, 0, false);
}

/****************************************************************************
    Send this over to the sectn driver
****************************************************************************/
HDI_STATUS HDIDisablePesFilterXt(DEVICE_NO device_no, UBYTE pes_data_filter_id)
{
    return DisablePesFilterXt(device_no, pes_data_filter_id, false);
}

/****************************************************************************
    Send this over to the sectn driver
****************************************************************************/
HDI_STATUS HDIDeallocatePesFilterXt(DEVICE_NO device_no, UBYTE pes_data_filter_id)
{
    return DeallocatePesFilterXt(device_no, pes_data_filter_id, false);
}

/****************************************************************************
    About Encryption for record, etc.
****************************************************************************/
HDI_STATUS HDISetEncryptionMode(DEVICE_NO demux_device, SCRAMBLE_MODE mode)
{
	return (FEATURE_NOT_IMPLEMENTED);
}

/****************************************************************************
****************************************************************************/
HDI_STATUS DEMUXGetDeviceNo(XCONNECTION xconnection, DEVICE_NO * pDevice)
{
    ULONG 			i		= 0;
    DemuxConnection	*pDemux = NULL;

    for(i=0; i < gDemuxContext.pDemuxConfig->uNumberOfDemuxConnection; i++)
    {
        pDemux = &gDemuxContext.astDemux[i];
        if((xconnection == pDemux->xconn) && pDemux->bIsRouted)
        {
            break;
        }
    }

    *pDevice = i;
    if(*pDevice == gDemuxContext.pDemuxConfig->uNumberOfDemuxConnection)
    {
        return NOT_OK;
    }
    return OK;
}

/****************************************************************************
****************************************************************************/
ULONG DemuxGetNumDevices(void)
{
    return gDemuxContext.pDemuxConfig->uNumberOfDemuxConnection;
}

/****************************************************************************
    GetAudioPid return the current audio pid and type.
    xconnection: XCONNECTION
    type: returns audio PID type (AC3, MPEG, DD+, etc)
    pid: returns pid.
****************************************************************************/
BOOLEAN DEMUXGetAudioPid(XCONNECTION xconnection, USHORT *pCount, tDemuxPidStruct *pDemuxPid )
{
    ULONG 			i			= 0;
    ESDESC 			*tmplist	= NULL;
    DEVICE_NO 		device_no	= 0;
    DemuxConnection	*pDemux		= NULL;
    USHORT  		Count 		= 0;
    BOOLEAN 		RetValue	= 0;

    if (DEMUXGetDeviceNo(xconnection, &device_no) != OK)
    {
        DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "Wrong xconn: 0x%lx", xconnection));
        return FALSE;
    }

    pDemux = &gDemuxContext.astDemux[device_no];

    tmplist = pDemux->pid_list;
    for(i=0; i<pDemux->no_comp; i++)
    {
        if (DEMUX_P_IsAudioPidType(tmplist->type))
        {
            pDemuxPid[Count].Pid	= tmplist->es_pid;
            pDemuxPid[Count].Type 	= tmplist->type;
            pDemuxPid[Count].PidCh 	= pDemux->PidCh[i];
            Count++;
        }
        tmplist++;
    }
    *pCount = Count;

    if(Count != 0)
    {
        RetValue = TRUE;
    }
    else
    {
        RetValue = FALSE;
	}
    DBG_MSG_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "Audio Pid count = %d", Count));

    return RetValue;
}

/****************************************************************************
    Get the ParserBand associated with this xconnection
****************************************************************************/
ULONG DemuxGetCompBand(XCONNECTION xconnection)
{
    DEVICE_NO 		device_no	= 0;
    DemuxConnection	*pDemux		= NULL;

    if(DEMUXGetDeviceNo(xconnection, &device_no) != OK)
    {
        DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "Wrong xconn: 0x%lx", xconnection));
        return FALSE;
    }
    pDemux = &(gDemuxContext.astDemux[device_no]);

    return pDemux->uParserBand;
}

/****************************************************************************
    Get the InputBand associated with this xconnection
****************************************************************************/
ULONG DEMUXGetCompInputBand(XCONNECTION xconnection)
{
    DEVICE_NO 		device_no	= 0;
    DemuxConnection	*pDemux		= NULL;

    if(DEMUXGetDeviceNo(xconnection, &device_no) != OK)
    {
        DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "Wrong xconn: 0x%lx", xconnection));
        return FALSE;
    }

    pDemux = &(gDemuxContext.astDemux[device_no]);

    return pDemux->uInputBand;
}

/****************************************************************************
    Get the XCONNECTION associated with a demux device
****************************************************************************/
HDI_STATUS DemuxGetXconn(DEVICE_NO demux_no, XCONNECTION *xconn)
{
    if (demux_no >= gDemuxContext.pDemuxConfig->uNumberOfDemuxConnection)
    {
        return NOT_OK;
    }

    if (gDemuxContext.astDemux[demux_no].bIsRouted == FALSE)
    {
        return NOT_OK;
    }
    *xconn = gDemuxContext.astDemux[demux_no].xconn;

    return OK;
}

/****************************************************************************
    Get the max number of data & section filters
****************************************************************************/
HDI_STATUS DemuxGetMaxFilters(DEVICE_NO demux_no, UBYTE * pNumDataFilters, UBYTE * pNumSectFilters)
{
    DemuxConnection *pDemux = NULL;

    if (demux_no >= gDemuxContext.pDemuxConfig->uNumberOfDemuxConnection)
    {
        return NOT_OK;
    }

    pDemux = &(gDemuxContext.astDemux[demux_no]);

    *pNumDataFilters = pDemux->cap.num_data_filters;
    *pNumSectFilters = pDemux->cap.num_section_filters;

    return OK;
}

/****************************************************************************
    Tell caller if this demux is currently routed
****************************************************************************/
HDI_STATUS DEMUXIsRouted(DEVICE_NO demux_no)
{
    if (demux_no >= gDemuxContext.pDemuxConfig->uNumberOfDemuxConnection)
    {
        return NOT_OK;
    }

    if (gDemuxContext.astDemux[demux_no].bIsRouted == FALSE)
    {
        return NOT_OK;
    }
    return OK;
}

/****************************************************************************
    In order to route a CI device, we need to send the FE xpt data to the
    remux and receive the decrypted data on IB4P (InputBand 4 Parallel).
****************************************************************************/
HDI_STATUS DEMUXRouteCiSlot(DEVICE_NO tuner)
{
	int 			i		= 0;
	BERR_Code 		rc 		= OK;
	DemuxConnection	*pDemux	= NULL;
	DemuxRemuxCfg 		*pRemux = &gDemuxContext.remuxCfg;

	NEXUS_Error 				err;
	NEXUS_RemuxSettings 		remuxSettings;
	NEXUS_ParserBandSettings	settings;

	/* Based on the tuner, we need to get the IB, PB and PidChannel */

	/* The HDICi interface doesn't supply any information about the
	active demux device. We need to look through our static config
	table and hope to find a match on the device number
	*/
	pDemux = gDemuxContext.astDemux;
	for(i = 0; i<gDemuxContext.pDemuxConfig->uNumberOfDemuxConnection; i++, pDemux++)
	{
		if (pDemux->prod_dev == tuner)
		{
			break;
		}
	}

	if(i == gDemuxContext.pDemuxConfig->uNumberOfDemuxConnection)
	{
		DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "Tuner %d is not founded", tuner));
		return PARAMETER_ERROR;
	}

	if(pDemux->bCiRouted != FALSE)
	{
		DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "Tuner %d already routed", tuner));
		return PARAMETER_ERROR;
	}

	NEXUS_Remux_GetDefaultSettings(&remuxSettings);
	remuxSettings.outputClock			= NEXUS_RemuxClock_e54Mhz;
	remuxSettings.remuxClockIBSrc 		= pDemux->uInputBand;
	remuxSettings.parallelOutput 		= TRUE;

	/* Hope this setting will work like allpass mode*/
	remuxSettings.bypass 				= TRUE;
	remuxSettings.byteSync				= TRUE;
	remuxSettings.pcrCorrectionEnabled	= FALSE;
	remuxSettings.pcrCorrectionOffset 	= 0;

	pRemux->hRemux = NEXUS_Remux_Open(gDemuxContext.pDemuxConfig->uRemuxIndex, &remuxSettings);

	if(pRemux->hRemux == NULL)
	{
		DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "NEXUS_Remux_Open returns error"));
		return NOT_OK;
	}

	err = NEXUS_Remux_AddPidChannel(pRemux->hRemux, pRemux->hAllpassPidchannel);
	if(err != NEXUS_SUCCESS)
	{
		DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "NEXUS_Remux_AddPidChannel returns error"));
		return NOT_OK;
	}

	NEXUS_ParserBand_GetSettings(pRemux->uAllpassParserband, &settings);
	settings.sourceTypeSettings.inputBand = pDemux->uInputBand;
	settings.allPass = true;
	err = NEXUS_ParserBand_SetSettings(pRemux->uAllpassParserband, &settings);
	if(err != NEXUS_SUCCESS)
	{
		DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "NEXUS_ParserBand_SetSettings(parser number =%d) returns error", pRemux->uAllpassParserband));
		return NOT_OK;
	}

	/* Now that we've routed the CI device, we need to tell our demux
	device that data is coming from somewhere else.
	*/
	pDemux->bCiRouted = TRUE;
	pDemux->uOrgInputBand = pDemux->uInputBand;
	pDemux->uInputBand = pRemux->uPpktInputband;

	NEXUS_ParserBand_GetSettings(pDemux->uParserBand, &settings);
	settings.sourceType = NEXUS_ParserBandSourceType_eInputBand;
	settings.sourceTypeSettings.inputBand = pDemux->uInputBand;
	/*settings.sourceType = NEXUS_ParserBandSourceType_eRemux;*/
	/*settings.sourceTypeSettings.remux = pRemux->hRemux;	*/
	err = NEXUS_ParserBand_SetSettings(pDemux->uParserBand, &settings);
	if(err != NEXUS_SUCCESS)
	{
		DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "NEXUS_ParserBand_SetSettings(parser number =%d) returns error", pDemux->uParserBand));
		return NOT_OK;
	}

	err = NEXUS_Remux_Start(pRemux->hRemux);
	if(err != NEXUS_SUCCESS)
	{
		DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "NEXUS_Remux_Start returns error"));
		return NOT_OK;
	}
    return rc;
}

/****************************************************************************
****************************************************************************/
HDI_STATUS DEMUXUnRouteCiSlot(DEVICE_NO tuner)
{
	int 			i		= 0;
	BERR_Code 		rc 		= OK;
	DemuxConnection	*pDemux	= NULL;
	DemuxRemuxCfg 	*pRemux = &gDemuxContext.remuxCfg;

	NEXUS_Error 				err;
	NEXUS_ParserBandSettings	settings;


	/* The HDICi interface doesn't supply any information about the
	active demux device. We need to look through our static config
	table and hope to find a match on the device number
	*/
	pDemux = gDemuxContext.astDemux;
	for(i = 0; i<gDemuxContext.pDemuxConfig->uNumberOfDemuxConnection; i++, pDemux++)
	{
		if (pDemux->prod_dev == tuner)
		{
			break;
		}
	}

	if (i == gDemuxContext.pDemuxConfig->uNumberOfDemuxConnection) {
		DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "Tuner %d is not founded", tuner));
		return PARAMETER_ERROR;
	}

	pDemux = &gDemuxContext.astDemux[i];

	if (pDemux->bCiRouted != TRUE)
	{
		/* Trying to unroute a device that wasn't routed */
		DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "Tuner %d not routed", tuner));
		return PARAMETER_ERROR;
	}

	NEXUS_Remux_Stop(pRemux->hRemux);

	pDemux->bCiRouted = FALSE;
	pDemux->uInputBand = pDemux->uOrgInputBand;

	NEXUS_ParserBand_GetSettings(pDemux->uParserBand, &settings);
	settings.sourceType						= NEXUS_ParserBandSourceType_eInputBand;
	settings.sourceTypeSettings.inputBand 	= pDemux->uInputBand;

	err = NEXUS_ParserBand_SetSettings(pDemux->uParserBand, &settings);

	if(err != NEXUS_SUCCESS)
	{
		DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "NEXUS_ParserBand_SetSettings(parser number =%d) returns error", pDemux->uParserBand));
		return NOT_OK;
	}

	NEXUS_ParserBand_GetSettings(pRemux->uAllpassParserband, &settings);
	settings.allPass = false;
	err = NEXUS_ParserBand_SetSettings(pRemux->uAllpassParserband, &settings);
	if(err != NEXUS_SUCCESS)
	{
		DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "NEXUS_ParserBand_SetSettings(parser number =%d) returns error", pRemux->uAllpassParserband));
		return NOT_OK;
	}

	err = NEXUS_Remux_RemovePidChannel(pRemux->hRemux, pRemux->hAllpassPidchannel);
	if(err != NEXUS_SUCCESS)
	{
		DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "NEXUS_Remux_RemovePidChannel returns error"));
		return NOT_OK;
	}
	NEXUS_Remux_Close(pRemux->hRemux);

	return rc;
}

/****************************************************************************
****************************************************************************/
BERR_Code DEMUXGetParserBandFromDemux(DEVICE_NO demux_no, ULONG *parser_band)
{
    BERR_Code  RetCode = BERR_SUCCESS;

    if (demux_no > gDemuxContext.pDemuxConfig->uNumberOfDemuxConnection)
    {
        return BERR_UNKNOWN;
    }
    *parser_band = gDemuxContext.astDemux[demux_no].uParserBand;

    return RetCode;
}

/****************************************************************************
****************************************************************************/
BERR_Code DEMUXGetTunerFromDemux(DEVICE_NO demux_no, ULONG *tunerNum)
{
    BERR_Code  RetCode = BERR_SUCCESS;

    /* Right now tuner = input band */
    *tunerNum = gDemuxContext.astDemux[demux_no].uInputBand;

    return RetCode;
}


/****************************************************************************
****************************************************************************/
BERR_Code DEMUXGetIcamBandFromDemux(DEVICE_NO demux_no, ULONG *icam_band)
{
    BERR_Code  RetCode = BERR_SUCCESS;

    if (demux_no > gDemuxContext.pDemuxConfig->uNumberOfDemuxConnection)
    {
        return BERR_UNKNOWN;
    }
    *icam_band = gDemuxContext.astDemux[demux_no].uIcamBand;

    return RetCode;
}
/****************************************************************************
****************************************************************************/
HDI_STATUS DEMUX_RegisterVideoCallback(DEMUX_Callback callback, void *context, int param)
{
    gDemuxContext.videoCallback.callback	= callback;
    gDemuxContext.videoCallback.context 	= context;
    gDemuxContext.videoCallback.param 		= param;

    return OK;
}

/****************************************************************************
****************************************************************************/
HDI_STATUS DEMUX_RegisterAudioCallback(DEMUX_Callback callback, void *context, int param)
{
    gDemuxContext.audioCallback.callback	= callback;
    gDemuxContext.audioCallback.context 	= context;
    gDemuxContext.audioCallback.param		= param;

    return OK;
}


/****************************************************************************
****************************************************************************/
HDI_STATUS
DEMUX_RegisterTeletextCallback(DEMUX_Callback callback, void *context, int param)
{
    gDemuxContext.teletextCallback.callback	= callback;
    gDemuxContext.teletextCallback.context 	= context;
    gDemuxContext.teletextCallback.param 	= param;

    return OK;
}

/****************************************************************************
****************************************************************************/
HDI_STATUS
DEMUX_RegisterDemuxRouteCallback(DEMUX_Callback callback, void *context)
{
    gDemuxContext.demuxRouteCallback.callback 	= callback;
    gDemuxContext.demuxRouteCallback.context 	= context;

    return OK;
}


/****************************************************************************
****************************************************************************/
HDI_STATUS DEMUX_RegisterDemuxUnrouteCallback(DEMUX_Callback callback, void *context)
{
    gDemuxContext.demuxUnrouteCallback.callback = callback;
    gDemuxContext.demuxUnrouteCallback.context	= context;

    return OK;
}

/****************************************************************************
****************************************************************************/
HDI_STATUS DEMUX_GetDemuxStatus(XCONNECTION xconn, DEMUX_DemuxStatus *pStatus)
{
    DEVICE_NO 		demuxNo	= 0;
    DemuxConnection	*pDemux	= NULL;

    if (DEMUXGetDeviceNo(xconn, &demuxNo) != OK)
    {
    	DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "Invalid xconn Number %d", xconn));
        return (NOT_OK);
    }
    pDemux = &(gDemuxContext.astDemux[demuxNo]);

    pStatus->videoPidChannel    = pDemux->videoPidChannel;
    pStatus->audioPidChannel	= pDemux->audioPidChannel;
    pStatus->pcrPidChannel 		= pDemux->pcrPidChannel;
	pStatus->TeletextPidSet 	= pDemux->TeletextPidSet;

    /* TSM mode*/
    if(pDemux->bPcrRecovery == TRUE && pDemux->pcrPidChannel)
    {
		pStatus->stcChannel = pDemux->stcChannel;
    }
    else
    {
    	 /* Vsync mode*/
        pStatus->stcChannel = NULL;
    }
    //pStatus->stcChannel = pDemux->stcChannel; TBD
    DEMUX_P_HdiTypeToNexus(pDemux->videoPid.type, (ULONG *)&pStatus->videoCodec);
    DEMUX_P_HdiTypeToNexus(pDemux->audioPid.type, (ULONG *)&pStatus->audioCodec);

    return OK;
}

/****************************************************************************
****************************************************************************/
static HDI_STATUS DEMUX_P_HdiTypeToNexus(UBYTE type, ULONG *codec)
{
    *codec = 0;

    switch(type)
    {
        case ESD_VIDEO:
        	*codec = NEXUS_VideoCodec_eMpeg2;
        break;

        case ESD_VIDEO_HD:
        	*codec = NEXUS_VideoCodec_eMpeg2;
        break;

        case ESD_VIDEO_MPEG4:
        	*codec = NEXUS_VideoCodec_eH264;
        break;

        case ESD_VIDEO_HEVC:
        	*codec = NEXUS_VideoCodec_eH265;
        break;

        case ESD_AUDIO:
        	*codec = NEXUS_AudioCodec_eMpeg;
        break;

        case ESD_AUDIO_AC3:
        	*codec = NEXUS_AudioCodec_eAc3;
        break;

        case ESD_AUDIO_DOLBY_PLUS:
        	*codec = NEXUS_AudioCodec_eAc3Plus;
        break;

        case ESD_AUDIO_MPEG4:
        	*codec = NEXUS_AudioCodec_eAacLoas;
        break;

        case ESD_AUDIO_MPEG4_HE_AAC:
        	*codec = NEXUS_AudioCodec_eAacPlus;
        break;

        case ESD_AUDIO_MPEG4_HE_AAC_V2:
        	*codec = NEXUS_AudioCodec_eAacPlus;
        break;

        case ESD_AUDIO_MPEG2_AAC:
        	*codec = NEXUS_AudioCodec_eAac;
        break;

        case ESD_SUBTITLE:
        case ESD_TELETEXT:
        case ESD_DSMCC_OBJ_CAROUSEL:
        case ESD_PCR:
        default:
            /* If any of the PIDs in the list is of type unknown, bail out */
            return PARAMETER_ERROR;
    }
    return OK;
}

/****************************************************************************
****************************************************************************/
static HDI_STATUS DEMUX_P_HandleDecoderPids(DemuxConnection *pDemux, UBYTE no_components, ESDESC *pid_list)
{
	int 						i					= 0;
	ESDESC 						*pNewPidDesc		= NULL;
	BOOLEAN 					bVideoChanged 		= FALSE;
	BOOLEAN 					bAudioChanged 		= FALSE;
	NEXUS_PidChannelSettings 	pidChannelSettings	= {0};
	NEXUS_SimpleStcChannelSettings	stcSettings		= {0};

	/* for decoder type, audio/video/pcr pid should only keep one for every type
		For each PID in our new pid_list, see if we can find a match in the demux device's existing PID list.
		If so, replace the one we found. If not, add the new PID to the end of our list. */
	for(i = 0; i < no_components; i++)
	{
		pNewPidDesc = &pid_list[i];

		if(DEMUX_P_IsAudioPidType(pNewPidDesc->type))
		{
			/* If already set, remove the old channel before adding a new one. */
			if (pDemux->audioPidChannel != NULL)
			{
				NEXUS_PidChannel_Close(pDemux->audioPidChannel);
				pDemux->audioPidChannel =NULL;
			}

			pDemux->audioPid = *pNewPidDesc;
			if(pNewPidDesc->es_pid != ESD_CLEAR_PID)
			{
				NEXUS_PidChannel_GetDefaultSettings(&pidChannelSettings);
				pidChannelSettings.requireMessageBuffer = false;
				pDemux->audioPidChannel = NEXUS_PidChannel_Open(pDemux->uParserBand, pNewPidDesc->es_pid, &pidChannelSettings);
				/* Tell the audio driver that things have changed */
				bAudioChanged = TRUE;
#if defined (NSK2_NEXUS) || (FEATURE_MEDIACAS_SUPPORT)
                NEXUS_Platform_SetSharedHandle(pDemux->audioPidChannel, true);
#endif

			}
		}

		if(DEMUX_P_IsVideoPidType(pNewPidDesc->type))
		{
			/* If already set, remove the old channel before adding a new one. */
			if(pDemux->videoPidChannel != NULL)
			{
				NEXUS_PidChannel_Close(pDemux->videoPidChannel);
				pDemux->videoPidChannel = NULL;
			}
			pDemux->videoPid = *pNewPidDesc;
			if(pNewPidDesc->es_pid != ESD_CLEAR_PID)
			{
				NEXUS_PidChannel_GetDefaultSettings(&pidChannelSettings);
				pidChannelSettings.requireMessageBuffer = false;
				pDemux->videoPidChannel = NEXUS_PidChannel_Open(pDemux->uParserBand, pNewPidDesc->es_pid, &pidChannelSettings);

				/* Tell the video driver that things have changed */
				bVideoChanged = TRUE;
#if defined (NSK2_NEXUS) || (FEATURE_MEDIACAS_SUPPORT)
                NEXUS_Platform_SetSharedHandle(pDemux->videoPidChannel, true);
#endif
			}
		}

		if(pNewPidDesc->type == ESD_PCR)
		{
			/* If already set, remove the old channel before adding a new one. */
			if (pDemux->pcrPidChannel != NULL)
			{
				/* Set Pidchannel into STC handle*/
				NEXUS_SimpleStcChannel_GetSettings(pDemux->stcChannel, &stcSettings);
				stcSettings.modeSettings.pcr.pidChannel = NULL;
				NEXUS_SimpleStcChannel_SetSettings(pDemux->stcChannel, &stcSettings);

				NEXUS_PidChannel_Close(pDemux->pcrPidChannel);
				pDemux->pcrPidChannel = NULL;
			}

			pDemux->pcrPid = *pNewPidDesc;
			if(pNewPidDesc->es_pid != ESD_CLEAR_PID)
			{
				NEXUS_PidChannel_GetDefaultSettings(&pidChannelSettings);
				pidChannelSettings.requireMessageBuffer = false;
				pDemux->pcrPidChannel = NEXUS_PidChannel_Open(pDemux->uParserBand, pNewPidDesc->es_pid, &pidChannelSettings);

				/* Set Pidchannel into STC handle*/
				NEXUS_SimpleStcChannel_GetSettings(pDemux->stcChannel,&stcSettings);
				stcSettings.modeSettings.pcr.pidChannel = pDemux->pcrPidChannel;
				NEXUS_SimpleStcChannel_SetSettings(pDemux->stcChannel,&stcSettings);
				/* Don't need to tell anyone PCR has changed */
			}
		}

		if(0 && pNewPidDesc->type == ESD_TELETEXT)
		{
			DeallocateTeletextFilterXt(pDemux->demux_dev);
			pDemux->TeletextPidSet = false;

			if(pNewPidDesc->es_pid != ESD_CLEAR_PID)
			{
				/* Allocate a teletext filter. If it already in use that is ok. */
				AllocateTeltextFilter(pDemux->demux_dev);

				/* Configure the Teletext filter filter. */
				ConfigureTeltextFilter(pDemux->demux_dev,
											pNewPidDesc->es_pid,
											gDemuxContext.teletextCallback.callback,
											gDemuxContext.teletextCallback.context,
											gDemuxContext.teletextCallback.param);
				pDemux->TeletextPidSet = true;
			}
		}

	} /* end of for-loop */

	if(bVideoChanged && gDemuxContext.videoCallback.callback)
	{
		DBG_MSG_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "bVideoChanged"));
		gDemuxContext.videoCallback.callback(gDemuxContext.videoCallback.context, gDemuxContext.videoCallback.param);
		DBG_MSG_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "bVideoChanged"));
	}

	if(bAudioChanged && gDemuxContext.audioCallback.callback)
	{
		DBG_MSG_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "bAudioChanged"));
		gDemuxContext.audioCallback.callback(gDemuxContext.audioCallback.context, gDemuxContext.audioCallback.param);
		DBG_MSG_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "bAudioChanged"));
	}

#ifndef NEXUS_BCM_HDI_TWEAK
	if(bVideoChanged && BCMVIDEO_IsDecoderStarted())
	{
		//BCMASTM_Stop(BCMAstm_DecoderControl_Force);
		//BCMASTM_Start(BCMAstm_DecoderControl_Video);
	}
	else if(bAudioChanged && !pDemux->videoPidChannel && BCMAUDIO_IsDecoderStarted())
	{
		//BCMASTM_Stop(BCMAstm_DecoderControl_Force);
		//BCMASTM_Start(BCMAstm_DecoderControl_Audio);
	}
#endif //!NEXUS_BCM_HDI_TWEAK
	return OK;
}

/****************************************************************************
****************************************************************************/
static BOOLEAN DEMUX_P_IsAudioPidType(UBYTE type)
{
    BOOLEAN bIsAudio = FALSE;

    switch (type)
    {
        case ESD_AUDIO:
        case ESD_AUDIO_AC3:
        case ESD_AUDIO_DOLBY_PLUS:
        case ESD_AUDIO_MPEG4:
        case ESD_AUDIO_MPEG4_HE_AAC:
        case ESD_AUDIO_MPEG4_HE_AAC_V2:
        case ESD_AUDIO_MPEG2_AAC:
            bIsAudio = TRUE;
    	break;

        default:
            break;
    }
    DBG_MSG_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "type %d, bIsAudio 0x%X", type, bIsAudio));

    return bIsAudio;
}

/****************************************************************************
****************************************************************************/
static BOOLEAN DEMUX_P_IsVideoPidType(UBYTE type)
{
    BOOLEAN bIsVideo = FALSE;

    switch (type)
    {
        case ESD_VIDEO:
        case ESD_VIDEO_MPEG4:
        case ESD_VIDEO_HD:
        case ESD_VIDEO_MPEG4_HD:
        case ESD_VIDEO_HEVC:
            bIsVideo = TRUE;
        break;

        default:
        	break;
    }
	DBG_MSG_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "type %d, bIsVideo 0x%X", type, bIsVideo));
    return bIsVideo;
}

/****************************************************************************
    From Table 2-3 (page 41) of ITU-T H.222.0 MPEG2 xpt spec

    Value           Description
    0x0000          Program Association Table
    0x0001          Conditional Access Table
    0x0002          Transport Stream Description Table
    0x0003          IPMP Control Information Table
 0x0004-0x000F      Reserved
 0x0010-0x1FFE      May be assigned as network_PID, Program_map_PID,
                    elementary_PID, or for other purposes
    0x1FFF          NULL packet

NOTE - The tranport packets with PID values 0x0000, 0x0001, and 0x0010-0x1FFE
       are allowed to carry a PCR
****************************************************************************/
static BOOLEAN DEMUX_P_IsPidValid(DEVICE_NO device_no, USHORT scidpid, UBYTE PidType)
{
    BOOLEAN RetVal = FALSE;

    if(PidType == ESD_PCR)
    {
        if((scidpid < 0x0002) || ((scidpid >= MIN_PID_VALUE) && (scidpid <= MAX_PID_VALUE)))
        {
            RetVal = TRUE;
        }
        return RetVal;
    }

    if((DEMUX_P_IsAudioPidType(PidType)) || (DEMUX_P_IsVideoPidType(PidType)))
    {
        if ((scidpid >= MIN_AUDIO_VIDEO_PID_VALUE) && (scidpid <= MAX_AUDIO_VIDEO_PID_VALUE))
        {
            RetVal = TRUE;
        }
        return RetVal;
    }

    if (PidType == ESD_TELETEXT)
    {
        if ((scidpid >= MIN_TT_PID_VALUE) && (scidpid <= MAX_PID_VALUE))
        {
            RetVal = TRUE;
        }
        return RetVal;
    }

    /* Okay, not PCR and not Audio or Video (elementary stream). I guess as
       long as it's not NULL we're okay
    */
    RetVal = FALSE;
    if((scidpid >= MIN_PID_VALUE) && (scidpid <= MAX_PID_VALUE))
    {
        RetVal = TRUE;
    }
    else
    {
        DBG_ERR_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "DEMUX_P_IsPidValid :: Fail!"));
    }
    return RetVal;
}

/****************************************************************************
****************************************************************************/
static BOOLEAN DEMUX_P_ClearPidCheckStart(DemuxConnection *pDemux, UBYTE PidType)
{
	BOOLEAN bIsRunning = FALSE;

	switch(PidType)
	{
		case ESD_VIDEO:
		case ESD_VIDEO_MPEG4:
		case ESD_VIDEO_HD:
		case ESD_VIDEO_MPEG4_HD:
		{
			bIsRunning = BCMVIDEO_IsDecoderStarted();
		}
		break;

		case ESD_AUDIO:
		case ESD_AUDIO_AC3:
		case ESD_AUDIO_DOLBY_PLUS:
		case ESD_AUDIO_MPEG4:
		case ESD_AUDIO_MPEG4_HE_AAC:
		case ESD_AUDIO_MPEG4_HE_AAC_V2:
		case ESD_AUDIO_MPEG2_AAC:
		{
#ifndef NEXUS_BCM_HDI_TWEAK
			bIsRunning = BCMAUDIO_IsDecoderStarted();
#endif //!NEXUS_BCM_HDI_TWEAK
		}
		break;

		case ESD_TELETEXT:
			bIsRunning = BCMVIDEO_IsTeletextEnabled();
		break;

		case ESD_PCR:
			bIsRunning = pDemux->bPcrRecovery;
		default:
			break;
	}
	return bIsRunning;
}

#if defined (NSK2_NEXUS) || (FEATURE_MEDIACAS_SUPPORT)
/******************************************************************************
 *
 *  Function Name : HDISHIM_GetParserBand
 *
 *  Description   : Returns the Nexus Parser Band corresponding to xconnection
 *
 *  Parameters    : XCONNECTION xconn
.*
 *  Changes       : NONE.
 *
 *  Returns       : ULONG
 *
 ******************************************************************************/
ULONG HDISHIM_GetParserBand(XCONNECTION xconn)
{
    DEVICE_NO demux_device_no = 0;
    ULONG parser_band = INVALID_PARSER_BAND;

    if (OK == DEMUXGetDeviceNo(xconn, &demux_device_no))
    {
        parser_band = gDemuxContext.astDemux[demux_device_no].uParserBand;
    }
    return parser_band;

}
/******************************************************************************
 *
 *  Function Name : HDISHIM_GetPidChannel
 *
 *  Description   : Returns the Nexus Pid Channel corresponding to the ES pid
 *
 *  Parameters    : XCONNECTION xconn
 *                  USHORT es_pid
 *                  UBYTE hdi_es_type
.*
 *  Changes       : NONE.
 *
 *  Returns       : NEXUS_PidChannelHandle
 *
 ******************************************************************************/
NEXUS_PidChannelHandle HDISHIM_GetPidChannel(XCONNECTION xconn,USHORT es_pid,UBYTE hdi_es_type)
{
    NEXUS_PidChannelHandle pid_channel_hdl = NULL;
    HDI_STATUS hdiStatus = NOT_OK;
    DEVICE_NO demux_device;
    DemuxConnection *pDemux = NULL;

    DBG_MSG_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "xconn[%d] es_pid[%d] hdi_es_type[%d]", xconn,es_pid,hdi_es_type));

    if((DEMUX_P_IsPidValid(demux_device, es_pid, hdi_es_type)) && (OK == DEMUXGetDeviceNo( xconn, &demux_device)))
    {
        DBG_MSG_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "demux_device[%d] ", demux_device));
        pDemux = &gDemuxContext.astDemux[demux_device];
        if((DEMUX_P_IsVideoPidType(hdi_es_type)) && (es_pid == pDemux->videoPid.es_pid))
        {
            pid_channel_hdl = pDemux->videoPidChannel;
        }
        else if((DEMUX_P_IsAudioPidType(hdi_es_type)) && (es_pid == pDemux->audioPid.es_pid))
        {
            pid_channel_hdl = pDemux->audioPidChannel;
        }
    }
    DBG_MSG_DEMUX((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "pid_channel_hdl[0x%x]", pid_channel_hdl));
    return pid_channel_hdl;
}
#endif
