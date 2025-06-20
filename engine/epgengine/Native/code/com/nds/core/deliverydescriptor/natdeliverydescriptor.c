/**********************************************************************
*           Copyright (c) 2006       : NDS - News Digital Systems                                            *
*                                                                                                                                          *
*            P R O P R I E T A R Y       C O N F I D E N T I A L                                                     *
**********************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.                            *
* without whose prior written permission its contents must not be published,                  *
* adapted or reproduced in any form or disclosed or issued to any third party.                 *
**********************************************************************
*                                                                                                                                         *
*  Project Name        :  VMEngine                                                                                        *
*  Task/Module Name    :  Native part of delivery descriptor Module                                  *
*  File Name           :  natdeliverydescriptor.c                                                                      *
*  Author              :  Ajith j                                                                                                   *
*  Description         :  Interface to deal with core deliverydescriptor                                   *
*                      :                                                                                                                  *
*                                                                                                                                          *
**********************************************************************/

/* System common headers */
#include "type.h"
#include "device.h"

#include "xtv1_037.h"

/* Middleware specefic headers */
#include "apitype.h"
#include "apiprov.h"
#include "apioig.h"
#include "apierror.h"
#include "apisvm.h"
#include "apidlddg.h"
#include "apigui.h"
#include "apisienq.h"
#include "apicagen.h"
#include "apimodem.h"
#include "apiinit.h"
#include "apiofs.h"
#include "api_ffs.h"
#include "locator.h"

/* Nvram */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* AppEngine specific headers */
#include "appbase.h"
#include "dvbsim.h"
#include "transportstream.h"
#include "storage.h"
#include "favourites.h"
#include "onsim.h"
#include "cablescan.h"
#include "stream.h"

/*Interactive Header Includes*/
#include "appip.h"

/* VMEngine specific headers */
#include "natdata.h"
#include "nat.h"
#include "nds_comm.h"
#include "jni.h"
#include "natutil.h"
#include "natdeliverydescriptor.h"
#include "applog.h"

NATEXPORT jbyte NATCALL NATDELIVERYDESCRIPTOR_natGetIPDescriptorType(NatEnv *env, jclass thisClass, jint jEntryPointIndex)
    {
        jbyte               jDescriptorType     = (jbyte)JNI_ERROR;
        STATUS              status              = ERROR ;
        DELIVERY_DESC       ip_del              = {0}   ;

        status = ENGAPIStorageGetDeliveryDescriptor((USHORT)jEntryPointIndex,
                            &ip_del, IP_FRONTEND);
        if((status == OK) && (ip_del.tag == IP_DELIVERY_TAG))
        {
            jDescriptorType = (jbyte)ip_del.network.ip.address_type;
        }

        return jDescriptorType;
    }

NATEXPORT jint NATCALL NATDELIVERYDESCRIPTOR_natGetMaxHostNameSize(NatEnv *env, jclass thisClass)
    {
        return (jint)MAX_HOST_NAME_LENGTH;
    }

