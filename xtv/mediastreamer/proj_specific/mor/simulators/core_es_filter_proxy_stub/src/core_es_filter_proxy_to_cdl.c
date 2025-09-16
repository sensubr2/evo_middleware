/* 
   Copyright (c) NDS Limited 2005 
   P R O P R I E T A R Y  & C O N F I D E N T I A L 
   The copyright of this code and related documentation together with 
   any other associated intellectual property rights are vested in 
   NDS Limited and may not be used except in accordance with the terms 
   of the licence that you have entered into with NDS Limited. 
   Use of this material without an express licence from NDS Limited 
   shall be an infringement of copyright and any other intellectual 
   property rights that may be incorporated with this material. 
*/

/**
 * 
 * @file   core_es_filter_proxy.c
 * @author Gal Moshitch
 * @date   Tue May  1 09:27:00 2007
 * 
 * @brief  Implements core's ES filter proxy by calling CDL
 * 
 */

#include "xtvtypes.h"
#include "CDL_external_api.h"


int Demux_StartStopAudioElementryFilter(XCONNECTION xconn, unsigned char start)
{
    int res;
    
    if (start)
    {
	res = CDL_StartAudioESFilter(xconn);
    }
    else
    {
	res = CDL_StopAudioESFilter(xconn);
    }
    if (res == 0)
    {
	return 0;
    }
    else
    {
	return 1;
    }
}

int Demux_StartStopVideoElementryFilter(XCONNECTION xconn ,unsigned char start)
{
    int res;
    
    if (start)
    {
	res = CDL_StartVideoESFilter(xconn);
    }
    else
    {
	res = CDL_StopVideoESFilter(xconn);
    }    
    if (res == 0)
    {
	return 0;
    }
    else
    {
	return 1;
    }
}
