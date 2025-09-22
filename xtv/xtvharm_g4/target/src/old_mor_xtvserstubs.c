#include <sys/time.h> /* for gettimeofday */
#include "xtvtypes.h"
#include "xhdebug.h"
#include "xt_t048.h"
#include "x37_xdevman.h"


#define	_GROUP_ID_			XDEBUG_G_HARM
#define	_FILE_NAME_			"xtvserstubs.c"

// control_process_win.c
#if 0
typedef struct _TIMER_STRUCT
{
	XULONG TimerID;
	MW_ALARM_CALLBACK pCBFunc;
}TIMER_STRUCT;

TIMER_STRUCT pTimers[20];
#endif
/* XTV services message */ // xtvser_common.h
typedef union XMESSAGE_INFO_ {
	XCHAR	c[8];
	XSHORT	s[4];
	XLONG	l[2];
	void* vfp[2];
} XMESSAGE_INFO ;

typedef struct XMSG_
{
	XUSHORT	msg_class;
	XUSHORT	type;
	XMESSAGE_INFO	info;
} XMSG;
// x27_common.h
/** @brief LED possible modes */
typedef enum XLED_MODE_{
	E_XLED_MODE_OFF = 0,  /*!< @brief Spin LEDs are off. */
	E_XLED_MODE_NORMAL,   /*!< @brief All LEDs are working. */
	E_XLED_MODE_DEMO, /*!< @brief Special mode for demonstrating LED operations. */
	/* Customer specific */

	E_XLED_MODE_LAST	 /* dummy - last enum value */
} XLED_MODE;

typedef void    *XCATHANDLE; // x32_ctlg.h

/* Handle to ppv manager database */
typedef XULONG PPVMAN_HANDLE;

/* properties of ppv event */
typedef enum _e_ppvman_props {
	E_PPVMAN_PROP_CA_SERV_DATA, /* CA record handle */
	E_PPVMAN_PROP_CA_SERV_DATA_LENGTH, /* CA record handle length */
	E_PPVMAN_PROP_EXPIRATION_TIME,   /* Event expiration time */
	E_PPVMAN_PROP_IS_VIEWED,       /* Whether event was viewed */
	E_PPVMAN_PROP_NUM_PROGRAMS,   /* number of programs in PSC DB for that event */
	E_PPVMAN_PROP_LAST
} E_PPVMAN_PROP;

#define	XLOCATOR_TAG_DECODER    		    XLOCATOR_TYPE_DECODER

#define	XLOCATOR_TAG_LIVE_DVB_SI		    1
#define	XLOCATOR_TAG_LIVE_DVB_SI_SERVICE    2
#define	XLOCATOR_TAG_LIVE_XSI			    3
#define	XLOCATOR_TAG_LIVE_XSI_SERVICE	    4

#define XLOCATOR_TAG_FILE_CIRCULAR_TRUNCATE   5
#define XLOCATOR_TAG_FILE_CIRCULAR_APPEND     6
#define XLOCATOR_TAG_FILE_LINEAR_TRUNCATE     7
#define XLOCATOR_TAG_FILE_LINEAR_APPEND       8

#define	XLOCATOR_TAG_LIVE_XSI_EPG_TX	    9
#define XLOCATOR_TAG_LIVE_XSI_SVLX			10

#define XLOCATOR_TAG_NULL                   11

#define XLOCATOR_TAG_XSI_SI_REQUEST     12
#define XLOCATOR_TAG_XSI_REQUEST_PLUS_TUNE_EPGDS  13

// variables for XDB debugging
XULONG		holding_thread = 0xFFFFFFFF;
XTIME		acquisition_time;

/* XT-T037 Stubs */
XSTATUS XPVR_SetPosition(
            _in_ XCONNECTION      play_handle,
            _in_ XPOSITION_OFFSET origin,
            _in_ XLONG            position_in_ms )
{
#ifdef WIN32
    DUMMY_USE(((void*)play_handle,
                       origin,PPVMAN
                       position_in_ms));
#endif

     XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_GEN, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "XPVR_SetPosition().");
	return X_OK;
}

PUBFUNC XSTATUS PPVMAN_FindByCaServiceId (XUCHAR *caServiceId _in_, PPVMAN_HANDLE *ppvManHandle _out_)
{

     XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_GEN, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "XPPVMAN_FindByCaServiceId");

	XSTATUS stat;  /* function return status */


	stat = X_OK;
}

PUBFUNC XSTATUS PPVMAN_GetPropData (PPVMAN_HANDLE ppvManHandle _in_, E_PPVMAN_PROP propNum _in_, XDATA *propVal _out_)
{
	XSTATUS stat;        /* function return status */
    XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_GEN, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "PPVMAN_GetPropData");

	return stat;
}

 PUBFUNC XSTATUS PPVMAN_FreeHandle (PPVMAN_HANDLE ppvManHandle _in_)
 {
	XSTATUS stat; /* function return status */
    XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_GEN, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "PPVMAN_FreeHandle");


	return stat;
 }

/* XT-T048 Stubs */
void XMW_Printf (_in_ XUCHAR*	string)
{
#ifndef USE_XDEBUG_LOG
    XHARMDBG(("%s",string));    
#else
    XDEBUG_FLD_LOG_1(XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG,"%s",string); 
#endif
	/* OBT 23/5/05 - This line cause EXCEPTION in TMM*/
/*    XH_Print(NOLOG, DBG_MOD_FS_MDI, DBG_NORM, string);*/
}

/*********************************************************************/
/* Function: XMW_WarmBoot                                             */
/*                                                                   */
/*    Description: Invokes a warm boot of the STB.                     */
/*  Returns: None                                                    */
/*  Parameters: None                                                 */
/*********************************************************************/
void XMW_WarmBoot(void)
{
    XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_GEN, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "HARMSTUB-XMW_WarmBoot");
}

PUBFUNC XSTATUS XMW_LOCATOR_ReadDecoder(_in_	const XLOCATOR	*decoder_locator,
										_out_	XULONG			*pDecoder_id)
{
	//XDEBUG_DEFINE_FUNC_INFO("XMW_LOCATOR_ReadDecoder");

    XSTATUS status = XSTATUS_OK;

	
    XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_GEN, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "HARMSTUB-XMW_LOCATOR_ReadDecoder");

    if (decoder_locator->type.decoder.tag == XLOCATOR_TYPE_DECODER)
	{
		*pDecoder_id = decoder_locator->type.decoder.decoder_id;
	}
	else
	{
	//	XDEBUG_ERR2_0("The xlocator is not a decoder locator\n");
		status = XSTATUS_PARAM_ERROR;
	}

	return (status);
}


PUBFUNC XSTATUS XMW_LOCATOR_ReadEvent(_in_	const XLOCATOR	*event_ref,
									  _out_ XBOOL     		*pValid_event_id,
                                      _out_ MW_EVENT_REF	*pMw_event_ref)
{
    XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_GEN, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "HARMSTUB-XMW_LOCATOR_ReadEvent");

	XSTATUS	status=XSTATUS_OK;
    *pValid_event_id=XFALSE;
/*

	XDEBUG_TRACE3_0("start. \n");
    if(XLOCATOR_EVENT_TAG(event_ref) == XLOCATOR_TAG_LIVE_XSI)    
	{
        *pValid_event_id=XTRUE;
	}
    else 
	{
		if( (XLOCATOR_EVENT_TAG(event_ref) != XLOCATOR_TAG_LIVE_XSI_SERVICE) &&
			(XLOCATOR_EVENT_TAG(event_ref) != XLOCATOR_TAG_LIVE_XSI_EPG_TX) &&
			(XLOCATOR_EVENT_TAG(event_ref) != XLOCATOR_TAG_LIVE_XSI_SVLX) )    
		{
			status=XSTATUS_PARAM_ERROR;
		}
	}

	pMw_event_ref->prog_object_id = event_ref->type.event.prog_object_id;
	pMw_event_ref->channel_object_id = event_ref->type.event.channel_object_id;
	pMw_event_ref->frequency_index = event_ref->type.event.frequency_index;
	pMw_event_ref->network = event_ref->type.event.network;
	pMw_event_ref->start_time.time = event_ref->type.event.start_time; */

	return (status);
}


PUBFUNC XSTATUS XMW_LOCATOR_EVENT_Read(_in_		const XLOCATOR_EVENT	*event_ref,
                                       _out_	XBOOL					*pValid_event_id,
                                       _out_	MW_EVENT_REF			*pMw_event_ref)
{
    XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_GEN, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "HARMSTUB-XMW_LOCATOR_EVENT_Read");

	XSTATUS	status=XSTATUS_OK;
    *pValid_event_id=XFALSE;
/*

	XDEBUG_TRACE3_0("start. \n");
	if(event_ref->tag == XLOCATOR_TAG_LIVE_XSI) 
	{
        *pValid_event_id=XTRUE;
		pMw_event_ref->channel_object_id = event_ref->channel_object_id;
	}
    else 
	{
		if(event_ref->tag != XLOCATOR_TAG_LIVE_XSI_SERVICE)    
		{
			status=XSTATUS_PARAM_ERROR;
		}
	}

    pMw_event_ref->prog_object_id = event_ref->prog_object_id;
    pMw_event_ref->channel_object_id = event_ref->channel_object_id;
    pMw_event_ref->frequency_index = event_ref->frequency_index;
    pMw_event_ref->network = event_ref->network;
    pMw_event_ref->start_time.time = event_ref->start_time; */

	return (status);
}


/*===========================================================================*/
XSTATUS XMW_LOCATOR_GetType(_in_ const XLOCATOR    *locator,
                                  _out_ XUCHAR      *pLocator_type)
{
	XSTATUS	status = XSTATUS_OK;
	XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_GEN, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "HARMSTUB-XMW_LOCATOR_GetType");
	*pLocator_type = locator->type.event.tag;

	return (status);
}

/*===========================================================================*/
XSTATUS XMW_TIME_ConvertToLocal (_in_ XTIME utc_time,
				 _out_ XTIME *pLocal_time /* \XRPC OUT */ )
{
	XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_GEN, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "HARMSTUB-XMW_TIME_ConvertToLocal");
    *pLocal_time = utc_time;
    return XSTATUS_OK;
}

XSTATUS XMW_TIME_GetCurrent(_out_ XTIME *pTime)
{
    struct timeval tv;
    
	XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_GEN, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "HARMSTUB-XMW_TIME_GetCurrent");
    gettimeofday(&tv, 0);

    pTime->time = tv.tv_sec;   
    pTime->milli = tv.tv_sec*1000 + tv.tv_usec/1000;

    return XSTATUS_OK;
}

XSTATUS XMW_ALARM_Query(_in_  MW_ALARM_TAG         alarm_tag,
						_out_ XDURATION           *remaining_time,
                        _out_ MW_ALARM_CALLBACK   **ppCb_function)
{
	int i =0;
	XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_GEN, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "HARMSTUB-XMW_ALARM_Query");
	//for(i=0; i<20;pTimers[i].TimerID=0xFFFFFFFF,pTimers[i].pCBFunc=XNULL,i++);

	for(i=0; i<20 && (alarm_tag != 0); i++)
	{
		//if(pTimers[i].TimerID == ((TIMER_STRUCT*)(alarm_tag))->TimerID)
		{
			*remaining_time	= 1;
	//		*ppCb_function=pTimers[i].pCBFunc;
			break;
		}	
	}
	return X_OK;
}

XSTATUS XMW_ALARM_Set(_in_ const XDURATION           time_offset,
					  _in_ MW_ALARM_CALLBACK   pCb_function,
					  _out_ MW_ALARM_TAG *pAlarm_tag)
{

	XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_GEN, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "HARMSTUB-XMW_ALARM_Set");
	return X_OK;
}

XSTATUS XMW_ALARM_Cancel(_in_ MW_ALARM_TAG alarm_tag)
{
	XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_GEN, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "HARMSTUB-XMW_ALARM_Cancel");
	return X_OK;
}



/*============================================================================*/
PUBFUNC XSTATUS DISKMON_SetDiskPower(_in_ XBOOL is_on)
{
	XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_GEN, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "HARMSTUB-DISKMON_SetDiskPower");
	return X_OK;
}

XSTATUS XMW_LED_Request(XLED_REQUEST  request)
{
    /* TODO - Need to modify this based on the new types */
    XSTATUS status = XSTATUS_OK;
	XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_GEN, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "HARMSTUB-XMW_LED_Request");
	return XSTATUS_OK;
}

/*===========================================================================*/
PUBFUNC XSTATUS DISKMON_WaitDiskPower(_in_ XBOOL is_on)
{
	XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_GEN, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "HARMSTUB-DISKMON_WaitDiskPower");
    XSTATUS stat = XSTATUS_OK;

    return stat;
}

XSTATUS XDEVMAN_GetDeviceInfo(XDEVMAN_LOGICAL_DEVICE_HANDLE hLDevice, 
							  XDEVMAN_LOGICAL_DEVICE_INFO* pDeviceInfo)
{
	XSTATUS status = X_OK;
	XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_GEN, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "HARMSTUB-XDEVMAN_GetDeviceInfo");
	return status;
}

XSTATUS XDEVMAN_RunProcess(XDEVMAN_LOGICAL_DEVICE_HANDLE hLDevice, 
						   XDEVMAN_PROCESS_INFO* pProcessInfo)
{
	XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_GEN, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "HARMSTUB-XDEVMAN_RunProcess");

	XSTATUS status = X_OK;
	return status;
}

XSTATUS XDEVMAN_GetConnectedDevices(XDEVMAN_LOGICAL_DEVICE_TYPE deviceType, 
									XDEVMAN_LOGICAL_DEVICE_HANDLE* phLDevices, 
									XUSHORT* pReturnedDevicesNum)
{
	XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_GEN, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "HARMSTUB-XDEVMAN_GetConnectedDevices");

	XSTATUS status = X_OK;	
	return status;
}

XSTATUS XDEVMAN_FindLogicalDeviceHandle(XDEVMAN_LOGICAL_DEVICE_SEARCH_INFO* pInfo, 
										XDEVMAN_LOGICAL_DEVICE_HANDLE* phLDevice)
{
	XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_GEN, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "HARMSTUB-XDEVMAN_FindLogicalDeviceHandle");
	
	XSTATUS status = X_OK;
	return status;
}


/*===========================================================================*/
PUBFUNC XSTATUS XSETUP_GetLedMode (
			_out_ XLED_MODE *pMode)
{
	XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_GEN, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "HARMSTUB-XSETUP_GetLedMode");

    XSTATUS ret_stat = X_OK;

    return ret_stat ;
}

PUBFUNC XSTATUS XSETUP_GetCleanUpProcessAttempts (
            _out_ XULONG *pAttempts)
{
	XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_GEN, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "HARMSTUB-XSETUP_GetCleanUpProcessAttempts");

    XSTATUS ret_stat = X_OK;
  
    return ret_stat ;
}

PUBFUNC XSTATUS XSETUP_GetDefaultAverageBitrate (
		_out_ XULONG *pBitrate)
{
	XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_GEN, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "HARMSTUB-XSETUP_GetDefaultAverageBitrate");

    XSTATUS ret_stat = X_OK;

    return ret_stat ;
}

/*===========================================================================*/
PUBFUNC XSTATUS XSETUP_GetDefaultMaxBitrate (
			_out_ XULONG *pBitrate)
{
	XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_GEN, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "HARMSTUB-XSETUP_GetDefaultMaxBitrate");

    XSTATUS ret_stat = X_OK;


    return ret_stat ;
}

PUBFUNC XSTATUS XSETUP_SetCleanUpProcessAttempts (
            _in_ XULONG attempts)
{
	XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_GEN, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "HARMSTUB-XSETUP_SetCleanUpProcessAttempts");

    XSTATUS ret_stat = X_OK;

    return ret_stat;
}

PUBFUNC XSTATUS XINIT_XTV_Term(void) {
	
	XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_GEN, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "HARMSTUB-XINIT_XTV_Term");

    XSTATUS    stat = X_OK;
	return stat;

}

PUBFUNC XSTATUS XINIT_XTV_PartTerm(void) {
	
	XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_GEN, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "HARMSTUB-XINIT_XTV_PartTerm");
	XSTATUS    stat = X_OK;

	return stat;

}

PUBFUNC XSTATUS XINIT_IsXTVTerminated(XBOOL *pIsTerm)
/*This function should be used within XUTIL_Lock*/
{
	XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_GEN, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "HARMSTUB-XINIT_IsXTVTerminated");

	XSTATUS stat = X_OK;
	
	return stat;
}

PUBFUNC  XSTATUS CATALOG_DeleteGhostFiles(XCATHANDLE cat_handle) 
{
	XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_GEN, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "HARMSTUB-CATALOG_DeleteGhostFiles");
    XSTATUS           stat = X_OK;
	return stat;
}

PUBFUNC XSTATUS CATALOG_DeleteFailedAndHideEventsFile (XCATHANDLE cat_handle _in_)
{
	XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_GEN, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "HARMSTUB-CATALOG_DeleteFailedAndHideEventsFile");

    XSTATUS stat = X_OK;			/*function status*/
        return stat;

}


PUBFUNC XSTATUS XCLIENT_NotifyEvent(_in_ XUSHORT event,
                                    _in_ XULONG id,
                                    _in_ XULONG msg_param,
                                    _in_ XULONG clientId)
{
	XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_GEN, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "HARMSTUB-CATALOG_XCLIENT_NotifyEvent");

    XSTATUS stat = X_OK;

    return stat;

}


/*---------------------------------------------------------------------------*/
PUBFUNC XSTATUS XTVServicesMWSendMsg (XMSG *msg)
/*!<
  \Description:
  \Parameters:
      \- msg :
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_GEN, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "HARMSTUB-XTVServicesMWSendMsg");

	XSTATUS stat = X_OK;
	return stat;
}

/*===========================================================================*/
XSTATUS PANEL_DeleteFile  (_in_  XCHAR* file_name)
{
	XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_GEN, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "HARMSTUB-PANEL_DeleteFile");

	XLOCATOR_FILE	file_locator;
	XSTATUS			status=X_OK;
#if 0
	XCDATA			xcdata_file_name;

	XDEBUG_TRACE2_1("API call file(%s)", file_name);

	xcdata_file_name.data = (unsigned char *)file_name;
	xcdata_file_name.length = strlen((char *)file_name);

    status = XMW_LOCATOR_FILE_Make(	&xcdata_file_name,
		XFILE_OPEN_MODE_LINEAR_APPEND,
									&file_locator);


	if (XDEBUG_CHECK1(status == X_OK))
	{
		status = XMW_PROGRAM_Delete(&file_locator);
	}

	/* Sara requested that the PANEL this hide error from the PSC */
	status = X_OK;

	XDEBUG_TRACE2_1("API ret status(%d)", status);
#endif
	return status;

}

/*---------------------------------------------------------------------------*/
PUBFUNC char *TYPE2STR_Xmsg( _in_ const XMSG *msg )
{
 	XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_GEN, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "HTYPE2STR_Xmsg");
   return "TYPE2STR_Xmsg-HARMONIZER STUB";
}





