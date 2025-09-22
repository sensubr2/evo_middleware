#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include "xtvtypes.h"
#include "porting.h"
#include "harmonizer.h"
#include "xcom.h"
#include "rasp.h"
#include "harmutil.h"
#include "xhdebug.h"

/*****************************************************************************\
  \Global Variables
\*****************************************************************************/
XULONG raspMaxPayloadSize;
XULONG raspLastPacket;

#define	_GROUP_ID_            XDEBUG_G_HARM
#define	_FILE_NAME_           "harmutil.c"

/*===========================================================================*/
XSTATUS SendMsg2PC(XULONG app_id,XULONG length,XULONG add1,XULONG add2,XUCHAR *data)
{
	static XULONG	counter;
	XSTATUS			status;
    XUCHAR          comMsg[sizeof(HARM_MSG)];

	/* convert it from a HARM_MSG structure to a buffer */
	ltoc(app_id,	&comMsg[ 0]);
	ltoc(length, 	&comMsg[ 4]);
	ltoc(add1, 		&comMsg[ 8]);
	ltoc(add2, 		&comMsg[12]);
	ltoc(counter++,	&comMsg[16]);
	memcpy((void*)&comMsg[20], (void*)&data[0], length);

	status = XCOM_Send( comMsg );

	return status;
}

/*===========================================================================*/
XULONG ctol(char *arg, int length)
{
    XULONG ret_value = 0;
    XUCHAR i;

    for  ( i = 0; i < length; i++ )
		ret_value = (ret_value * 256) + (arg[i] & 0x000000ff);

    return ret_value;
}

/*===========================================================================*/
XULONG cutol(XUCHAR *arg, int length)
{
    XULONG ret_value = 0;
    XUCHAR i;

    for  ( i = 0; i < length; i++ )
		ret_value = (ret_value * 256) + (arg[i] & 0x000000ff);

    return ret_value;
}

/*===========================================================================*/
void ltoc(XULONG in, XUCHAR *out)
{
    XUCHAR ret[4];

    if (out == NULL)
        return;

    ret[3] = (XUCHAR) (in & 0x000000FF);
    ret[2] = (XUCHAR) ((in) >> 8);
    ret[1] = (XUCHAR) ((in) >> 16);
    ret[0] = (XUCHAR) ((in) >> 24);
	memcpy (out, ret, 4);

	return;
}

/*============================================================================*\
  \Function : stoc
  \Description: Fill an int number to a string.
  \Parameters: 
     in : The input integer num to be filled up.
	 out : The string that'll get the number into.
  \Returns: None - 
\*============================================================================*/
void stoc(XUSHORT in, XUCHAR *out)
{
    XUCHAR ret[4];

    if (out == NULL)
        return;

    ret[1] = (XUCHAR) (in & 0x000000FF);
    ret[0] = (XUCHAR) ((in) >> 8);
	memcpy (out, ret, 2);

	return;
}

/*---------------------------------------------------------------------------*/
XSTATUS GetStreamData	(XUCHAR *data,
						 XL_STREAM_CONFIG		*streamConfig)
/*!<
  \Description: Parsing function, which takes data from host and returns.
				stream configuration structure
  \Parameters:
		data 				: the data buffer.                  _in_
		*streamConfig		: stream configuration structure.   _out_
  \Returns:
		XH_OK if succes or other if failed
\*---------------------------------------------------------------------------*/
{
	unsigned offset = 0;
    XULONG len;
    /* For the sake of unit-test, the function will be stubbed to
     * give default values, instead of actually parsing a message */
/*
    streamConfig->coding = XL_ENCODING_MPEG2_SD;
    streamConfig->transport = XL_TRANSPORT_DSS;
    streamConfig->tuningConfig.frequency = 139600000L;
    streamConfig->tuningConfig.polarity = XL_POLARITY_HORIZONTAL;
    streamConfig->tuningConfig.FEC = XL_FEC_7_8;

#if  ((defined(DSS_PLATFORM))||(defined(DVB_PLATFORM)))
    raspMaxPayloadSize = MAX_PAYLOAD_SIZE;
    raspLastPacket = LAST_PACKET_ID;
#endif
*/

    len = cutol (data, 4);

    offset += 4;

    if (len < STREAM_CONFIG_SIZE)                       /* 6 times 4 bytes fields */
	{
              XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "GetStreamData: The host didn't send XL_STREAM_CONFIG info, incompatible versions???");
		return X_ERROR;
	}

	streamConfig->coding                   = (XL_ENCODING_TYPE) cutol(data+offset, 4);
	offset += 4;
	streamConfig->transport                = (XL_TRANSPORT_TYPE)cutol(data+offset, 4);
	offset += 4;
	streamConfig->tuningConfig.frequency   = (XULONG)           cutol(data+offset, 4);
	offset += 4;
	streamConfig->tuningConfig.polarity    = (XL_POLARITY)      cutol(data+offset, 4);
	offset += 4;
	streamConfig->tuningConfig.FEC         = (XL_FEC_RATES)     cutol(data+offset, 4);
	offset += 4;
	streamConfig->tuningConfig.symbol_rate = (XULONG)           cutol(data+offset, 4);
	offset += 4;
    streamConfig->audioType                = (XL_AUDIO_TYPE)    cutol(data+offset, 4);
	offset += 4;


    if ( streamConfig->transport == XL_TRANSPORT_DSS)
    {
        raspMaxPayloadSize = DSS_MAX_PAYLOAD_SIZE;
        raspLastPacket = DSS_LAST_PACKET_ID;
    }
    else
    {
        raspMaxPayloadSize = DVB_MAX_PAYLOAD_SIZE;
        raspLastPacket = DVB_LAST_PACKET_ID;
    }
    return X_OK;
}

