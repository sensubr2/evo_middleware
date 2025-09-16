#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "optv_lrt.h"
#include "meta_def.h"
#include "cameta_lrt.h"
#include "meta_utl.h"
#include "meta_rpl.h"
#include "xtvtypes.h"

#define XTV_STANDARD		/* required by (some versions of) xtvfsapi.h */

#include "xtvfsapi.h"


int CAMETA_GetIndexingScheme_Lrt (int *MaxTagLen,
                                  int *MaxIndexLength)

{
	return CAMETA_GetIndexingScheme (MaxTagLen,
                                     MaxIndexLength);
}

int CAMETA_ReqCaComponentHandle_Lrt (NDS_ULONG	x_connection,
									 NDS_ULONG	operation,
									 NDS_USHORT ecm_pid,
									 NDS_ULONG *context_handle)

{
	return  CAMETA_ReqCaComponentHandle (x_connection,
										 operation,
										 ecm_pid,
										 context_handle);
}

int CAMETA_AddCaComponent_Lrt ( NDS_ULONG context_handle,
								NDS_ULONG operation,
                                NDS_USHORT ecm_pid)
{
	return CAMETA_AddCaComponent (context_handle,
                                  operation,
								  ecm_pid);
}


int CAMETA_AddStreamComponent_Lrt (NDS_ULONG context_handle,
								   NDS_USHORT es_pid,
								   NDS_USHORT ecm_pid)
{
     return CAMETA_AddStreamComponent (context_handle,
									   es_pid,
									   ecm_pid);
}


int CAMETA_RemoveStreamComponent_Lrt (NDS_ULONG context_handle, 
									  NDS_USHORT es_pid, 
									  NDS_USHORT ecm_pid)

{
	return  CAMETA_RemoveStreamComponent ( context_handle,
										   es_pid,
										   ecm_pid);
}


int CAMETA_RemoveCaComponent_Lrt (NDS_ULONG  context_handle,
								  NDS_USHORT ecm_pid)

{
	return CAMETA_RemoveCaComponent (context_handle,
									 ecm_pid);
}


int CAMETA_ControlFunction_Lrt (NDS_ULONG					 context_handle,
								NDS_ULONG					 request_type,
								const CAMETA_REQUEST_PARAMS *request_params)

{
		return CAMETA_ControlFunction (context_handle,
									   request_type,
									   request_params);
}


int CAMETA_StoreControlPacket_Lrt (NDS_ULONG		context_handle,
								   NDS_BYTE		   *control_packet, 
								   int				control_packet_length,
								   NDS_USHORT		ecm_pid,
								   NDS_BYTE			ecm_polarity,
								   NDS_BYTE		   *tag, 
								   int				tag_length,
								   NDS_BYTE		   *index_info, 
								   int				index_info_length)
{
	static int indexInfo = 0;
	
	indexInfo++;
	return CAMETA_StoreControlPacket (context_handle,
									  control_packet,  
									  control_packet_length,
									  ecm_pid,
									  ecm_polarity,
									  tag,
									  tag_length,
									  (NDS_BYTE*)&indexInfo,  
									  sizeof(int));
}



int CAMETA_GetControlPacket_Lrt (NDS_ULONG		context_handle,
								 NDS_ULONG		request_id,
								 NDS_USHORT		ecm_pid,
								 NDS_BYTE      *tag,
								 int			tag_length,
								 NDS_BYTE      *index_info,
								 int			index_info_length,
								 int			request_type)
{
		return CAMETA_GetControlPacket (context_handle,
										request_id,
										ecm_pid,
										tag,
										tag_length,
										index_info,
										index_info_length,
			                            request_type);
}


int CAMETA_ControlPacketProcessed_Lrt(	NDS_ULONG	context_handle,
										NDS_USHORT	ecm_pid,
										NDS_BYTE	ecm_polarity,
										NDS_BYTE   *tag,
										int			tag_length,
										NDS_BYTE   *index_info,
										int			index_info_length,
										int			cw_status)

{
	return CAMETA_ControlPacketProcessed (context_handle,
										  ecm_pid,
										  ecm_polarity,
										  tag,
										  tag_length,
										  index_info,
										  index_info_length,
										  cw_status);
}


int CAMETA_SendControlPackets_Lrt (NDS_ULONG	context_handle)

{
	return CAMETA_SendControlPackets (context_handle);
}

