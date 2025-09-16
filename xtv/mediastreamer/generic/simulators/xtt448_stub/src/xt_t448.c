#include <stdio.h>
#include <sys/time.h>
#include <string.h>
#include <stdint.h>
#include <assert.h>
#include "xcon.h"
#include "xtvtypes.h"
#include "videodecoder.h"
#include "xt_t048.h"

/*<<<<<<<<<<<<<<<<<<<<<<<<< XT_T448 STUB  >>>>>>>>>>>>>>>>>>>>>>>>>>>>>>*/

XSTREAM_TRANSPORT_TYPE GetTransportType(const TEST_PMT_DATA *p_pmt)
{
    return XSTREAM_TRANSPORT_TYPE_MPEG2;
}

XSTREAM_ENCODING_TYPE GetEncodingType(const TEST_PMT_DATA *p_pmt)
{
    switch(p_pmt->video_type)
    {
	case VIDEO_DECODER_ENCODED_FORMAT_MPEG1:
	    return XSTREAM_ENCODING_TYPE_VIDEO_ISO_11172_2;
	case VIDEO_DECODER_ENCODED_FORMAT_MPEG2:
	    return XSTREAM_ENCODING_TYPE_VIDEO_H262;	    
	case VIDEO_DECODER_ENCODED_FORMAT_MPEG4_AVC:
	    return XSTREAM_ENCODING_TYPE_VIDEO_H264; 
	    break;	   
	    
	default:
	    assert("unsupported stream type");
	    break;
    }
    
    return XSTREAM_ENCODING_TYPE_UNDEF;
}

XSTREAM_DEFINITION_TYPE GetDefinitionType(const TEST_PMT_DATA *p_pmt)
{
    switch(p_pmt->video_type)
    {
	case VIDEO_DECODER_ENCODED_FORMAT_MPEG1:
	case VIDEO_DECODER_ENCODED_FORMAT_MPEG2:
	    return XSTREAM_DEFINITION_TYPE_VIDEO_SD;
	    break;
	    
	case VIDEO_DECODER_ENCODED_FORMAT_MPEG4_AVC:
	    return XSTREAM_DEFINITION_TYPE_VIDEO_HD; 
	    break;	   

	default:
	    assert("unsupported stream type");
	    break;
    }
    
    return XSTREAM_DEFINITION_TYPE_UNDEF;
}

XSTREAM_SYSTEM_TYPE GetStreamType(const TEST_PMT_DATA *p_pmt)
{
    /* currently we only support plain mpeg2 (dvb standard) not atsc and dss */
    return XSTREAM_SYSTEM_TYPE_DVB;
}

/*===========================================================================*/
XSTATUS XMW_CONN_GetStreamComponentInfo (_in_   XCONNECTION                  connection,
                                         _in_   MW_STREAM_COMPONENT_REF     *pComponent_ref,
                                         _out_  XBOOL                       *pIs_running,
                                         _out_  XSTREAM_COMPONENT_INFO      *pComponent_info)
{
    const TEST_PMT_DATA *p_pmt;
    
    /* get pmt */
    p_pmt = XCON_GetPmt(connection);

    switch(pComponent_ref->stream_type)
    {
	case MW_XSTREAM_VIDEO_T:
	    *pIs_running = XTRUE;
	    
	    pComponent_info->stream_info.transport_type = GetTransportType(p_pmt);
	    pComponent_info->stream_info.system_type = GetStreamType(p_pmt);
 	    pComponent_info->stream_info.stream_data.reserved = 0;

	    pComponent_info->encoding_type = GetEncodingType(p_pmt);
	    pComponent_info->definition_type = GetDefinitionType(p_pmt);
	    pComponent_info->pid = p_pmt->v_tpid;
	    pComponent_info->component_data.stream_pid = p_pmt->v_tpid;
	    break;
        
	case MW_XSTREAM_PCR_T:
	    *pIs_running = XFALSE;
	    
	    pComponent_info->stream_info.transport_type = GetTransportType(p_pmt);
	    pComponent_info->stream_info.system_type = GetStreamType(p_pmt);	    
	    pComponent_info->stream_info.stream_data.reserved = 0;
	    
	    pComponent_info->encoding_type =
		XSTREAM_ENCODING_TYPE_UNDEF;
	    pComponent_info->definition_type =
		XSTREAM_DEFINITION_TYPE_UNDEF;
	    pComponent_info->pid = p_pmt->v_tpid;
	    pComponent_info->component_data.stream_pid = p_pmt->v_tpid;
	    break;

	default:
	    break;
    }

    return XSTATUS_OK;
}

/*===========================================================================*/
XSTATUS XMW_TIME_GetCurrent(_out_ XTIME *pTime)
{
    struct timeval tv;
    
    gettimeofday(&tv, 0);

    pTime->time = tv.tv_sec;   
    pTime->milli = tv.tv_sec*1000 + tv.tv_usec/1000;

    return XSTATUS_OK;
}

/*===========================================================================*/
XSTATUS XMW_CONN_GetFromTag(_in_   XCONNECTION     tag,
			    _out_  XCONNECTION     *pConnectionHandle)
{
    *pConnectionHandle = tag;    

    return XSTATUS_OK;
}


/*===========================================================================*/
XSTATUS XMW_TIME_ConvertToLocal (_in_ XTIME utc_time,
				 _out_ XTIME *pLocal_time /* \XRPC OUT */ )
{
    *pLocal_time = utc_time;
    return XSTATUS_OK;
}


void XMW_Printf (_in_ XUCHAR*	string)
{
    printf((char*)string);
}

