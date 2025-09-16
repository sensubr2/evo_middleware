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
 * @file   ms_es_filter_proxy_to_fosh.c
 * @author Noam Marom
 * @date   Tue May  1 11:16:03 2007
 * 
 * @brief  Implements the ES filter proxy through Fusion.
 *         Since in Fusion this is not yet supported - all functions return
 *         error
 * 
 */


/*****************************************************************************\
  \Include files
\*****************************************************************************/

#include "ms_es_filter_proxy.h" 
#include "ms_xdebug.h"
#include "ms_types.h"
#include "xtvtypes.h"
#include "fosh_ms_es_filter_proxy.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/* XDEBUG file id - for filtering of debug output for this source file */
XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_MS_ES_FILTER_PROXY_FILE_ID, 
			"FOSH_MS_ES_FILTER_PROXY");

/*****************************************************************************\
  \Private Functions prototypes
\*****************************************************************************/

/*****************************************************************************\
  \Public functions implementation 
\*****************************************************************************/

/*===========================================================================*/
int MS_ES_FILTER_PROXY_StartVideo(XCONNECTION connection)
{
    if (FOSH_MS_FILTER_PROXY_StartVideo(connection) == XSTATUS_OK)
	{
		return 0;
	}
	return -1;
}

/*===========================================================================*/
int MS_ES_FILTER_PROXY_StopVideo(XCONNECTION connection)
{
	if (FOSH_MS_FILTER_PROXY_StopVideo(connection) == XSTATUS_OK)
	{
		return 0;
	}
	return -1;
}

/*===========================================================================*/
int MS_ES_FILTER_PROXY_StartAudio(XCONNECTION connection)
{
	if (FOSH_MS_FILTER_PROXY_StartAudio(connection) == XSTATUS_OK)
	{
		return 0;
	}
	return -1;
}


/*===========================================================================*/
int MS_ES_FILTER_PROXY_StopAudio(XCONNECTION connection)
{
	if (FOSH_MS_FILTER_PROXY_StopAudio(connection) == XSTATUS_OK)
	{
		return 0;
	}
	return -1;
}


int MS_PROXY_GetPids(XCONNECTION connection, uint32_t maxPidsToInsert, uint32_t *actualNumOfPids, uint32_t *pidsArray)
{	
// no need to be invoked.
	return -1;

}

