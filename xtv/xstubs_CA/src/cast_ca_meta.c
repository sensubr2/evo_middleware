/*****************************************************************************\
  Copyright (C) 2007  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Implementation details: 

  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $
  
\*****************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include <stdio.h>
#include <string.h>

/* project include files */
#include "xdebug_ng.h" 
#include "ndstypes.h"
#include "ca_meta.h" 

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

XDEBUG_DEFINE_FILE(__FILE__, CAST)


/*****************************************************************************\
  \Constants
\*****************************************************************************/


/*****************************************************************************\
  \Variables
\*****************************************************************************/

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*****************************************************************************/
/***********************		API functions	  	   ***********************/
/*****************************************************************************/

/*===========================================================================*/
int METACA_ControlPacketReady (NDS_ULONG context_handle, NDS_ULONG request_id,
                               NDS_ULONG request_status,
                               NDS_BYTE *control_packet, int control_packet_length,
                               NDS_USHORT ecm_pid,
                               NDS_BYTE ecm_polarity,
                               NDS_BYTE *tag, int tag_length,
                               NDS_BYTE *index_info, int index_info_length)
{
	XDEBUG_DEFINE_FUNC(METACA_ControlPacketReady)
	XDEBUG_ASSERT_ZERO("Not supported");
	return (0);
}

/*===========================================================================*/
int METACA_ControlFunction (NDS_ULONG context_handle,
                            NDS_ULONG request_type,
                            const CAMETA_REQUEST_PARAMS *request_params)
{
	XDEBUG_DEFINE_FUNC(METACA_ControlFunction)
	XDEBUG_ASSERT_ZERO("Not supported");
	return (0);
}

/*===========================================================================*/
int METACA_PrepareCW (NDS_ULONG context_handle,
                      NDS_BYTE *control_packet, int control_packet_length,
                      NDS_USHORT ecm_pid,
                      NDS_BYTE ecm_polarity,
                      NDS_BYTE *tag, int tag_length,
                      NDS_BYTE *index_info, int index_info_length)
{
	XDEBUG_DEFINE_FUNC(METACA_PrepareCW)
	XDEBUG_ASSERT_ZERO("Not supported");
	return (0);
}

/*===========================================================================*/
int METACA_ApplyCW (NDS_ULONG context_handle, NDS_BYTE *control_packet,
                    int control_packet_length, NDS_USHORT ecm_pid,
                    NDS_BYTE ecm_polarity,
                    NDS_BYTE *tag, int tag_length,
                    NDS_BYTE *index_info, int index_info_length,
                    int process_if_not_ready)
{
	XDEBUG_DEFINE_FUNC(METACA_ApplyCW)
	XDEBUG_ASSERT_ZERO("Not supported");
	return (0);
}

/*===========================================================================*/
int METACA_RecordGetFixedData (NDS_ULONG x_connection,
                               NDS_ULONG context_handle,
							   NDS_BYTE *data, int *data_length)
{
	XDEBUG_DEFINE_FUNC(METACA_RecordGetFixedData)
	XDEBUG_ASSERT_ZERO("Not supported");
	return (0);
}

/*===========================================================================*/
int METACA_PlayGiveFixedData (NDS_ULONG x_connection,
                              NDS_ULONG context_handle,
							  NDS_BYTE *data, int data_length,
                              NDS_BYTE *tag, int tag_length)
{
	XDEBUG_DEFINE_FUNC(METACA_PlayGiveFixedData)
	XDEBUG_ASSERT_ZERO("Not supported");
	return (0);
}
