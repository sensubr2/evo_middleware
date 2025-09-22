#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include "XtvTypes.h"
#include "Harmonizer.h"
#include "xtvlite.h"
#include "Rasp.h"
#include "porting.h"
#include "HarmUtil.h"
#include "XHDebug.h"
#include "ndstypes.h"
#include "Ca_meta.h"

#include "xtvtypes.h"

#if defined(A3_PLATFORM) || defined(DSS_PLATFORM)
  #include "dit282.h"
#elif defined(DVB_PLATFORM)
  #include "cahdiver.h"
  //#include "tv_core.h"
  //#include "CA_PSC.h"
#endif

/*===========================================================================*/
XSTATUS SendMsg2PC(XULONG app_id,XULONG length,XULONG add1,XULONG add2,XUCHAR *data)
{
	XH_Print(0, DBG_MOD_GEN, DBG_NORM, "PC RASP Simulator: SendMsg2PC app_id=%d,add1=%d,add2=%d,data=%s\n",app_id,add1,add2,data);

	return X_OK;
}

/*===========================================================================*/
unsigned long ctol(char *arg, int length)
{
    unsigned long ret_value = 0;
    unsigned short i;

    for  ( i = 0; i < length; i++ )
		ret_value = (ret_value * 256) + (arg[i] & 0x000000ff);

    return ret_value;
}

/*===========================================================================*/
void ltoc(unsigned long in, unsigned char *out)
{
    unsigned char ret[4];

    if (out == NULL)
        return;

    ret[3] = (unsigned char) in & 0x000000FF;
    ret[2] = (unsigned char) ((in) >> 8);
    ret[1] = (unsigned char) ((in) >> 16);
    ret[0] = (unsigned char) ((in) >> 24);
	memcpy (out, ret, 4);

	return;
}

/*===========================================================================*/
void stoc(unsigned short in, unsigned char *out)
{
    unsigned char ret[2];

    if (out == NULL)
        return;

    ret[1] = (unsigned char) in & 0x000000FF;
    ret[0] = (unsigned char) ((in) >> 8);
	memcpy (out, ret, 4);

	return;
}

/*---------------------------------------------------------------------------*/
XSTATUS GetStreamData(XUCHAR            *data,
                          XL_STREAM_CONFIG  *streamConfig)
/*!<
  \Description: Parsing function, which takes data from host and returns.
                stream configuration structure
  \Parameters:
        data                : the data buffer.                  _in_
        *streamConfig       : stream configuration structure.   _out_
  \Returns:
        XH_OK if succes or other if failed
\*---------------------------------------------------------------------------*/
{
    unsigned offset = 0;
    XULONG Len;
//    /* For the sake of unit-test, the function will be stubbed to
//     * give default values, instead of actually parsing a message */
//    streamConfig->coding = XL_ENCODING_MPEG2_SD;
//    streamConfig->transport = XL_TRANSPORT_DSS;
//    streamConfig->tuningConfig.frequency = 139600000L;
//    streamConfig->tuningConfig.polarity = XL_POLARITY_HORIZONTAL;
//    streamConfig->tuningConfig.FEC = XL_FEC_7_8;

	
    Len = ctol (data, 4);

    offset += 4;

    if (Len < STREAM_CONFIG_SIZE)              /* 6 times 4 bytes fields */
    {
        XH_Print(NOLOG, DBG_MOD_RASP, DBG_ERR, "GetStreamData: The host didn't send XL_STREAM_CONFIG info, incompatible versions???");
        return X_ERROR;
    }

    streamConfig->coding = (XL_ENCODING_TYPE)ctol(data+offset, 4);
    offset += 4;
    streamConfig->transport = (XL_TRANSPORT_TYPE)ctol(data+offset, 4);
    offset += 4;
    streamConfig->tuningConfig.frequency = (XULONG)ctol(data+offset, 4);
    offset += 4;
    streamConfig->tuningConfig.polarity = (XL_POLARITY)ctol(data+offset, 4);
    offset += 4;
    streamConfig->tuningConfig.FEC = (XL_FEC_RATES)ctol(data+offset, 4);
    offset += 4;
	streamConfig->tuningConfig.symbol_rate = (XULONG)ctol(data+offset, 4);
    offset += 4;
	streamConfig->audioType = (XULONG)ctol(data+offset, 4);
    offset += 4;


    return X_OK;
}

#ifndef _ENGINE_H_INC
XSTATUS SetStreamData(XUCHAR *data, XL_STREAM_CONFIG *streamConfig, XULONG buffer_size)
{
	return UtilSetStreamData(data,streamConfig,buffer_size);
}
#endif

/*---------------------------------------------------------------------------*/
XSTATUS UtilSetStreamData(XUCHAR           *data, 
						  XL_STREAM_CONFIG *streamConfig, 
						  XULONG           buffer_size)
{
/*!<
  \Description: serializes stream data to a buffer.
                
  \Parameters:
        data                : the data buffer.                  _out_
        *streamConfig       : stream configuration structure.   _in_
		buffer_size         : alowed size for serialization     _in_
  \Returns:
        X_OK if succes or other if failed
\*---------------------------------------------------------------------------*/

	/* buffer needed :
	4 bytes * 6 fields = 24 bytes
	*/
	XULONG len = STREAM_CONFIG_SIZE;
	unsigned offset = 0;

	if (buffer_size < len)
		return X_ERROR;

	ltoc(len, data);
    offset += 4;

	ltoc((XULONG)streamConfig->coding, data + offset);
	offset += 4;

	ltoc((XULONG)streamConfig->transport, data + offset);
	offset += 4;

	ltoc((XULONG)streamConfig->tuningConfig.frequency, data + offset);
	offset += 4;

	ltoc((XULONG)streamConfig->tuningConfig.polarity, data + offset);
	offset += 4;

	ltoc((XULONG)streamConfig->tuningConfig.FEC, data + offset);
	offset += 4;

	ltoc((XULONG)streamConfig->tuningConfig.symbol_rate, data + offset);
	offset += 4;

	ltoc((XULONG)streamConfig->audioType, data + offset);
	offset += 4;

	return X_OK;
}


XULONG Invert_Endean_Long(XULONG Long_Val)
{/* This function will return the inverted Endian value for the input.
	It is to enable overcomming the endean problem */
	XULONG Temp;

	Temp =  ((Long_Val & 0xFF000000) >> 24);
	Temp |= ((Long_Val & 0x00FF0000) >> 8);
	Temp |= ((Long_Val & 0x0000FF00) << 8);
	Temp |= ((Long_Val & 0x000000FF) << 24);

	return(Temp);
}
/*
NDS_STATUS DSSX_SecondaryScramblingKey (NDS_ULONG x_connection,
                                        NDS_BYTE operation,
                                        NDS_BYTE* key_ptr)
{
	return X_OK;
}
*/
