#include <stddef.h>
#include <string.h>
#include "system_common.h"
#include "sysinit_common.h"
#include "diag_log.h"
#include "nds/xstd.h"
#include "ndstypes.h"
#include "ca_fusion_meta.h"

#include "type.h"

typedef struct _META_PROXY_XCON_CONTEXT
{
    NDS_ULONG x_connection;
    NDS_ULONG context_handle;
    BOOLEAN is_fusion;
}META_PROXY_XCON_CONTEXT;

#define MAX_XCONS   5

META_PROXY_XCON_CONTEXT context_mapping[MAX_XCONS]={
                                                        {.x_connection =0,.context_handle =0,.is_fusion =FALSE},
                                                        {.x_connection =0,.context_handle =0,.is_fusion =FALSE},
                                                        {.x_connection =0,.context_handle =0,.is_fusion =FALSE},
                                                        {.x_connection =0,.context_handle =0,.is_fusion =FALSE},
                                                        {.x_connection =0,.context_handle =0,.is_fusion =FALSE}
                                                    };
BOOLEAN IsFusionXcon(NDS_ULONG	context_handle)
{
    int i;
    for(i=0;i<MAX_XCONS;i++)
    {
        if(context_mapping[i].context_handle == context_handle)
        {
            return(context_mapping[i].is_fusion);
        }
    }
}
int CAMETA_ReqCaComponentHandle	(NDS_ULONG				x_connection,
								 NDS_ULONG				operation,
								 NDS_USHORT				ecm_pid,
								 NDS_ULONG			   *context_handle)
{
    BOOLEAN isFusion = FALSE;
    int i;
    uint32_t status = (uint32_t)CAMETA_OK;
    isFusion = IsFusionRecording(x_connection);
    if(!isFusion)
    {
         status = EVO_CAMETA_ReqCaComponentHandle (x_connection,operation,
                             ecm_pid, context_handle);
    }
    else
    {
        status = FUSION_CAMETA_ReqCaComponentHandle (x_connection, operation, ecm_pid, context_handle);
    }
    for(i=0;i<MAX_XCONS;i++)
    {
        if((context_mapping[i].x_connection == x_connection)||(context_mapping[i].x_connection == 0))
        {
            context_mapping[i].x_connection = x_connection;
            context_mapping[i].context_handle = *context_handle;
            context_mapping[i].is_fusion = isFusion;

            break;
        }
    }
    return status;
}
int CAMETA_AddCaComponent	(NDS_ULONG				context_handle,
							 NDS_ULONG				operation,
							 NDS_USHORT				ecm_pid)
{
    BOOLEAN isFusion = IsFusionXcon(context_handle);
    if(!isFusion)
    {
        return(EVO_CAMETA_AddCaComponent (context_handle,operation,ecm_pid));
    }
    else
    {
        return(FUSION_CAMETA_AddCaComponent (context_handle, operation, ecm_pid));
    }
}
int CAMETA_RemoveCaComponent	(NDS_ULONG				context_handle,
                                        NDS_USHORT				ecm_pid)
{
    BOOLEAN isFusion = FALSE;
    int i;
    for(i=0;i<MAX_XCONS;i++)
    {
        if(context_mapping[i].context_handle == context_handle)
        {
            isFusion = context_mapping[i].is_fusion;
            /*cleanup done*/
            context_mapping[i].is_fusion = FALSE;
            context_mapping[i].context_handle = 0;
            context_mapping[i].x_connection = 0;
        }
    }
    if(!isFusion)
    {
        return(EVO_CAMETA_RemoveCaComponent (context_handle,ecm_pid));
    }
    else
    {
        return(FUSION_CAMETA_RemoveCaComponent (context_handle, ecm_pid));
    }

}
int CAMETA_AddStreamComponent	(NDS_ULONG				context_handle,
							 NDS_USHORT es_pid,
							 NDS_USHORT				ecm_pid)
{
    BOOLEAN isFusion = IsFusionXcon(context_handle);
    if(!isFusion)
    {
        return(EVO_CAMETA_AddStreamComponent (context_handle,es_pid,ecm_pid));
    }
    else
    {
        return(FUSION_CAMETA_AddStreamComponent (context_handle, es_pid, ecm_pid));
    }

}

int CAMETA_RemoveStreamComponent	(NDS_ULONG				context_handle,
							 NDS_USHORT es_pid,
							 NDS_USHORT				ecm_pid)
{
    BOOLEAN isFusion = IsFusionXcon(context_handle);
    if(!isFusion)
    {
        return(EVO_CAMETA_RemoveStreamComponent (context_handle,es_pid,ecm_pid));
    }
    else
    {
        return(FUSION_CAMETA_RemoveStreamComponent (context_handle, es_pid, ecm_pid));
    }

}

int CAMETA_ControlPacketProcessed (NDS_ULONG context_handle,
                                   NDS_USHORT ecm_pid,
                                   NDS_BYTE ecm_polarity,
                                   NDS_BYTE *tag, int tag_length,
                                   NDS_BYTE *index_info, int index_info_length,
                                   int cw_status)
{
    BOOLEAN isFusion = IsFusionXcon(context_handle);
        if(!isFusion)
        {
             return(EVO_CAMETA_ControlPacketProcessed (context_handle,ecm_pid,ecm_polarity,tag,
                tag_length,index_info,index_info_length,cw_status));
        }
        else
        {
            return(FUSION_CAMETA_ControlPacketProcessed (context_handle,ecm_pid,ecm_polarity,tag,
                tag_length,index_info,index_info_length,cw_status));
        }

}

int CAMETA_StoreControlPacket (NDS_ULONG context_handle,
                               NDS_BYTE *control_packet, int control_packet_length,
                               NDS_USHORT ecm_pid,
                               NDS_BYTE ecm_polarity,
                               NDS_BYTE *tag, int tag_length,
                               NDS_BYTE *index_info, int index_info_length)
{
    BOOLEAN isFusion = IsFusionXcon(context_handle);
        if(!isFusion)
        {
             return(EVO_CAMETA_StoreControlPacket (context_handle,control_packet,control_packet_length,
                ecm_pid,ecm_polarity,tag,tag_length,index_info,index_info_length));
        }
        else
        {
            return(FUSION_CAMETA_StoreControlPacket (context_handle,control_packet,control_packet_length,
                ecm_pid,ecm_polarity,tag,tag_length,index_info,index_info_length));
        }
}

int CAMETA_ControlFunction (NDS_ULONG context_handle,
                                        NDS_ULONG request_type,
                                        const CAMETA_REQUEST_PARAMS *request_params)
{
    BOOLEAN isFusion = IsFusionXcon(context_handle);
        if(!isFusion)
        {
             return(EVO_CAMETA_ControlFunction (context_handle,request_type,request_params));
        }
        else
        {
            return(FUSION_CAMETA_ControlFunction (context_handle,request_type,request_params));
        }
}

int CAMETA_GetControlPacket (NDS_ULONG context_handle, NDS_ULONG request_id,
                             NDS_USHORT ecm_pid,
                             NDS_BYTE *tag, int tag_length,
                             NDS_BYTE *index_info, int index_info_length,
                             int request_type)
{
    BOOLEAN isFusion = IsFusionXcon(context_handle);
        if(!isFusion)
        {
             return(EVO_CAMETA_GetControlPacket (context_handle,request_id,ecm_pid,tag,tag_length,
                                                    index_info,index_info_length,request_type));
        }
        else
        {
            return(FUSION_CAMETA_GetControlPacket (context_handle,request_id,ecm_pid,tag,tag_length,
                                                    index_info,index_info_length,request_type));
        }

}

int CAMETA_SendControlPackets (NDS_ULONG context_handle)
{
    BOOLEAN isFusion = IsFusionXcon(context_handle);
        if(!isFusion)
        {
             return(EVO_CAMETA_SendControlPackets (context_handle));
        }
        else
        {
            return(FUSION_CAMETA_SendControlPackets (context_handle));
        }
}
int CAMETA_ExtendedControlFunction (NDS_ULONG				context_handle,
								   NDS_ULONG				request_type,
								   void							*request_params,
								   NDS_ULONG					request_params_length,
								   NDS_BYTE				*additional_descriptors,
								   NDS_ULONG				additional_descriptors_length)
{
    BOOLEAN isFusion = IsFusionXcon(context_handle);
        if(!isFusion)
        {
             return(EVO_CAMETA_ExtendedControlFunction (context_handle,request_type,request_params,
                        request_params_length,additional_descriptors,additional_descriptors_length));
        }
        else
        {
            return(FUSION_CAMETA_ExtendedControlFunction (context_handle,request_type,request_params,
                        request_params_length,additional_descriptors,additional_descriptors_length));
        }
}

