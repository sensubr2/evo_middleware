#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "metaca_lrt.h"




int METACA_ControlFunction (NDS_ULONG					 context_handle,
                            NDS_ULONG					 request_type,
                            const CAMETA_REQUEST_PARAMS *request_params)
{
	return METACA_ControlFunction_Lrt ( context_handle,
										request_type,
										request_params);
}

int METACA_ControlPacketReady (NDS_ULONG	context_handle,
							   NDS_ULONG	request_id,
                               NDS_ULONG	request_status,
                               NDS_BYTE	   *control_packet,
							   int			control_packet_length,
                               NDS_USHORT	ecm_pid,
                               NDS_BYTE		ecm_polarity,
                               NDS_BYTE	   *tag,
							   int			tag_length,
                               NDS_BYTE    *index_info, 
							   int			index_info_length)
							   
{
	return METACA_ControlPacketReady_Lrt (context_handle,
										  request_id,
										  request_status,
			                              control_packet,
										  control_packet_length,
										  ecm_pid,
										  ecm_polarity,
										  tag,
										  tag_length,
		                                  index_info,
										  index_info_length);
}

int METACA_PrepareCW (NDS_ULONG		context_handle,
                      NDS_BYTE	   *control_packet, 
					  int			control_packet_length,
                      NDS_USHORT	ecm_pid,
                      NDS_BYTE		ecm_polarity,
                      NDS_BYTE	   *tag, 
					  int			tag_length,
                      NDS_BYTE	   *index_info, 
					  int			index_info_length)

{
	return METACA_PrepareCW_Lrt (   context_handle,
									control_packet,  
									control_packet_length,
									ecm_pid,
									ecm_polarity,
									tag,  
									tag_length,
									index_info, 
									index_info_length);
}

int METACA_ApplyCW (NDS_ULONG		context_handle,
					NDS_BYTE	   *control_packet,
                    int				control_packet_length,
					NDS_USHORT		ecm_pid,
                    NDS_BYTE		ecm_polarity,
                    NDS_BYTE	   *tag,
					int				tag_length,
                    NDS_BYTE       *index_info,
					int				index_info_length,
                    int				process_if_not_ready)
{ 
	return METACA_ApplyCW_Lrt ( context_handle,
								control_packet,
								control_packet_length, 
								ecm_pid,
								ecm_polarity,
								tag,
								tag_length,
								index_info, 
								index_info_length,
								process_if_not_ready);
}

int METACA_RecordGetFixedData (NDS_ULONG	x_connection,
                               NDS_ULONG	context_handle,
							   NDS_BYTE    *data,
							   int		   *data_length)
{
	return METACA_RecordGetFixedData_Lrt (x_connection,
										  context_handle,
										  data,
										  data_length);
}

int METACA_PlayGiveFixedData (NDS_ULONG		x_connection,
                              NDS_ULONG		context_handle,
							  NDS_BYTE     *data,
							  int			data_length,
                              NDS_BYTE     *tag, 
							  int			tag_length)
{
	return METACA_PlayGiveFixedData_Lrt ( x_connection,
										  context_handle,
										  data,
										  data_length,
										  tag, 
										  tag_length);
}

int METACA_ExtendedControlFunction (unsigned long			context_handle, 
								       unsigned long			request_type,
								       void						*request_params,
								       NDS_ULONG				request_params_length,
								       unsigned char			*additional_descriptors,
								       unsigned long			additional_descriptors_length)
{
	return METACA_ExtendedControlFunction_Lrt (	context_handle, 
												request_type,
												request_params,
												request_params_length,
												additional_descriptors,
												additional_descriptors_length);
}
