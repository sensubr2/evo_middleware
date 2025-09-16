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
#include "n3t009.h" 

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
NDS_STATUS  CaApi_GetCaEventPayloadLength (unsigned long event_id, unsigned long payload_handle,
                                           int *data_length)
{
	*data_length = 0;
	return (XSTATUS_OK);
}

/*===========================================================================*/
NDS_STATUS  CaApi_GetCaEventPayload (unsigned long event_id, unsigned long payload_handle,
                                     int buf_size, int *data_length, unsigned char *data_buffer)
{
	*data_length = 0;
	data_buffer[0] = '\0';
	return (XSTATUS_OK);
}

/*===========================================================================*/
NDS_STATUS  CaApi_ReadRegionBytes (unsigned char action, int region_block, int *number_of_region_blocks,
                                   int *region_block_length, unsigned char *region_data)
{
	*number_of_region_blocks = 0;
	*region_block_length = 0;
	region_data[0] = '\0';
	return (XSTATUS_OK);
}

/*===========================================================================*/
NDS_STATUS  CaApi_PurchaseAction (unsigned char *app_id, unsigned char *data_source, unsigned char *service,
                                  unsigned char *stream_reference, unsigned char *purchase_info,
                                  unsigned char *fecm_key, unsigned char *fecm, unsigned char *auxiliary_data)
{
	return (XSTATUS_OK);
}

/*===========================================================================*/
NDS_STATUS  CaApi_CancelPurchase (unsigned char *card_id, unsigned char *ippv_record_handle_descriptor)
{
	return (XSTATUS_OK);
}

