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
 * @file   ms_es_filter_proxy_to_core.c
 * @author Gal Moshitch
 * @date   Tue May  1 11:15:40 2007
 *
 * @brief  Implements the ES filter proxy through NDS Core's shim
 *
 *
 */


/*****************************************************************************\
  \Include files
\*****************************************************************************/

#include "ms_es_filter_proxy.h"
#include "ms_types.h"
#include "type.h"
#include "hditype.h"
#include "drvdemux.h"


/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/*****************************************************************************\
  \Private Functions prototypes
\*****************************************************************************/

/*****************************************************************************\
  \Public functions implementation
\*****************************************************************************/

/*===========================================================================*/
int ES_FILTER_PROXY_StartVideo(XCONNECTION connection)
{
    if (Demux_StartStopVideoElementryFilter(connection, TRUE) == OK)
    {
	return 0;
    }
    return -1;
}

/*===========================================================================*/
int ES_FILTER_PROXY_StopVideo(XCONNECTION connection)
{
    if (Demux_StartStopVideoElementryFilter(connection, FALSE) == OK)
    {
	return 0;
    }
    return -1;
}

/*===========================================================================*/
int ES_FILTER_PROXY_StartAudio(XCONNECTION connection)
{
    if (Demux_StartStopAudioElementryFilter(connection, TRUE) == OK)
    {
	return 0;
    }
    return -1;
}

/*===========================================================================*/
int ES_FILTER_PROXY_StopAudio(XCONNECTION connection)
{
    if (Demux_StartStopAudioElementryFilter(connection, FALSE) == OK)
    {
	return 0;
    }
    return -1;

}

