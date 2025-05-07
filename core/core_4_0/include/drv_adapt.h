/************************************************************
*  Copyright (c) 1995  : DMV - DigiMedia Vision
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in DigiMedia Vision Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name             : CORE
*  Task/Module Name    : SYSTEM
*  File Name                  :  drv_adapt.h
*  Author                      :    prathima
*  Originated                 :
*
*  Description                :  Header file
*
*
******************************************************************************/
#ifndef _DRV_ADAPT_H
#define _DRV_ADAPT_H

STATUS DemuxRoute (DEVICE_NO demux_device,
                                             XCONNECTION xconnection,
                                             PRODUCER_DEV_TYPE prod_type,
                                             DEVICE_NO prod_device,
                                             CONSUMER_DEV_TYPE cons_type,
                                             DEVICE_NO cons_device);

 STATUS DemuxUnroute (DEVICE_NO demux_device, XCONNECTION xconnection);
 
STATUS SetConsumerPids (DEVICE_NO device_no,
                                                   XCONNECTION xconnection, 
                                                   UBYTE num_components, 
                                                   ESDESC *es_desc);

STATUS RequestSectionAcquisition ( DEVICE_NO device_no,
                                                                    XCONNECTION xconnection,
                                                                    SUB_TABLE_PARAMS   *sub_table_params,
                                                                    ACQUISITION_PARAMS *acquisition_params,
                                                                    USHORT  event_qualifier,
                                                                    TAG request_tag,
                                                                    TAG  *acquisition_tag);

STATUS SetTTMLSubtitleConsumerPid (XCONNECTION xconnection,
                                                  USHORT pid);

#endif /* DRV_ADAPT_H*/
