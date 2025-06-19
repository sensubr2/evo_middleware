/******************************************************************************
*           Copyright (c) 2006       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  VMEngine                                            *
*  Task/Module Name    :  Native part of transport stream Module              *
*  File Name           :  NatTransportStream.c                                *
*  Author              :  Ramaraj Bijur                                       *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with EPG transport stream         *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   1.19  $$Author:   pramodk  $$Date:   Jul 05 2007 21:50:18  $ *
*                                                                             *
******************************************************************************/

/* System common headers */
#include "type.h"
#include "device.h"

#include "xtv1_037.h"

/* Middleware specefic headers */
#include "apitype.h"
#include "apioig.h"
#include "apierror.h"
#include "apisvm.h"
#include "apidlddg.h"
#include "apigui.h"
#include "apisienq.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apicagen.h"
#include "apimodem.h"
#include "apidld.h"
#include "api_ffs.h"
#include "apicontext.h"
#include "locator.h"

/* Navigator */
#include "navitypes.h"
#include "parambagtypes.h"
#include "parambagapi.h"
#include "naviapi.h"

/* Nvram Includes */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* Girgit */
#include "gimtypes.h"

/* AppEngine specific headers */
#include "appbase.h"
#include "dvbsim.h"
#include "transportstream.h"
#include "networksearch.h"
#include "system.h"
#include "storage.h"
#include "favourites.h"
#include "onsim.h"
#include "cablescan.h"
#include "stream.h"
#include "remotebook.h"
#include "streamstate.h"
#include "parental.h"
#include "videoguard.h"
#include "simonitoring.h"
#include "housekeeping.h"
#include "autofav.h"
#include "epgads.h"
#include "dlna.h"
#include "clientdef.h"

#if ((defined FEATURE_CABLE_VOD) || (defined FEATURE_IP_VOD))
#include "appvod.h"
#endif
/*Interactive Header Includes*/
#include "appip.h"

/* VMEngine specific headers */
#include "natdata.h"
#include "nat.h"
#include "nds_comm.h"
#include "jni.h"
#include "natlocator.h"
#include "natutil.h"
#include "nattransportstream.h"

/*For Logger*/
#include "applog.h"

#define EPGE_DBG(params)
#define EPGE_MAX_NUM_REGION_BYTE    (255)

/* Max size is 2 bytes for SO and Region code desc. */
#define EPGE_MAX_NUM_DESCRIPTOR_INFO (256)
#define EPGE_DVB_FORMAT_URL_LENGTH   (128)

/* Value based on Java file */
#define INVALID_DELIVERY_DESC_PARAMETER (-1)

void
    com_nds_core_epg_setup_shutdown( void );

/* Global variables */

/* Signal quality event callback members */
static  jobject     signalQualityCallbackObj    = 0     ;
static  NAT_METHOD    signalQualityCallbackMeth  = NULLVAL  ;

/* Signal Quality Extended event callback members */
static  jobject     signalQualityExCallbackObj    = 0     ;
static  NAT_METHOD    signalQualityExCallbackMeth  = NULLVAL  ;

/* Stream Signal Quality callback members */
static  jobject     streamSignalInformationCallbackObj    = 0     ;
static  NAT_METHOD    streamSignalInformationCallbackMeth  = NULLVAL  ;

/* Signal lock callback members */
static  jobject     signalLockCallbackObj   = 0     ;
static  NAT_METHOD    signalLockCallbackMeth = NULLVAL  ;

/*  Network Scan Status Listener callback */
static jobject      NetworkScanCallbackObj   = 0     ;
static NAT_METHOD     NetworkScanCallbackMeth = NULLVAL  ;

static STATUS
    DeSerialiseCableNetworkInfo (NatEnv* env, NETWORK_INFO *cable_network_config, JNI_NETWORK_INFO_REF jni_cable_network_config);

static jobject      f_TSBufferThresholdCallbackObj      = 0;
static NAT_METHOD     f_TSBufferThresholdCallbackMeth    = NULLVAL;

#ifdef FEATURE_SWM_SUPPORT
/* SWM detection callback members */
static jobject   f_SwmStatusCallbackObj = 0;
static NAT_METHOD f_SwmStatusCallbackMeth = NULL;
#endif /* FEATURE_SWM_SUPPORT */

static NatEnv *gEnv = NULL;

/* To store the network search parameters */
static NETWORK_SEARCH_TS_INFO      f_network_search_ts_information;             /* TS information */

/* Called When signal quality event needs to be notified to Java */
static void
    NotifyJava_SignalQualityEvent(_in_ USHORT tunerID, _in_ ULONG bit_error_rate,
        _in_ UBYTE signal_strength, _in_ UBYTE signal_quality);

/* Called When signal quality extended event needs to be notified to Java */
static void
    NotifyJava_SignalQualityExEvent(_in_ USHORT tunerID, _in_ ULONG bit_error_rate,
        _in_ UBYTE signal_strength, _in_ UBYTE signal_quality, _in_ USHORT carrier_noise_ratio,_in_ USHORT transport_stream_id);   /*CSCuy17200-changed the data type of CNR  to USHORT as value given by MW is in multiples of 10dB and can exceed 255*/

/* Called When signal lock needs to be notified to Java */
static void
    NotifyJava_SignalLockEvent(_in_ USHORT tunerID, _in_ USHORT isLocked);

/* Called when network serach status needs to be notified to Java */
static void
    NotifyJava_NetworkSearch(NETWORK_SEARCH_APP_RESULT* search_result);

static STATUS
	SerialiseIPDescriptorAddress(NatEnv *env, jobject jIpDescriptor,
		IP_DELIVERY *ip_address_desc);

static STATUS
	DeSerialiseIPDescriptorAddress(NatEnv *env, JNI_IPDESCRIPTOR_ADDRESS_REF jni_ipdescriptor_add,
		IP_DELIVERY *ip_address_desc);

static STATUS
	SerialiseIPDescriptorName(NatEnv *env, jobject jIpDescriptor,
		IP_DELIVERY* ip_delivery_desc);

static STATUS
	DeSerialiseIPDescriptorName(NatEnv *env, JNI_IPDESCRIPTOR_NAME_REF jni_ipdescriptor_name,
		IP_DELIVERY* ip_delivery_desc);

/* Called when TS Buffer threshold is reached and needs to be notified to Java */
static STATUS
    NotifyJava_TSBufferThresholdHandler(UBYTE threshold);


static jint GetActiveDeliveryTagInJNIFormat(void);

static STATUS GetIpDescInfo(NatEnv *env, jobject jAddrProtocol, jobject jAddrType, DELIVERY_DESC del_desc);

static STATUS DeSerialiseIPNetworkInfo (NatEnv* env,JNI_NETWORK_INFO_REF jni_ip_network_info,
    NETWORK_INFO *network_info);

static STATUS DeSerialiseNetworkSearchFilter(NatEnv *env, jobject jNwFilter,
    NETWORK_SEARCH_PARAM *search_param);

static STATUS
    FillSearchParameter(NatEnv* env, jobject jObjNetworkInfo, NETWORK_SEARCH_PARAM *search_param);

/* CJH will pass only frequency and other data will be INVALID_DELIVERY_DESC_PARAMETER(-1)
 * This API returns delivery descriptor is valid/Ininvalid
 */
static BOOLEAN IsValidDeliveryDescriptor(IP_DELIVERY_DESC_EX delivery_desc_ex);

static STATUS DeSerialiseCountryCode(void *env, COUNTRY_CODE* country_code,
    jstring jCountry);

#ifdef FEATURE_SWM_SUPPORT
static void SwmDetectionStatusCbShutdown(void);
void NotifyJava_SwmDetectionStatus(USHORT device, DEVICE_NO tuner_id, ULONG status, ULONG channel_frequency);
#endif

/* Serialisation and deserialisation functions */

STATUS
    SerialiseDeliveryDescriptor(NatEnv* env, jobject jObjDeliveryDescriptor,
        DELIVERY_DESC* delivery_desc)
    {
        STATUS              status          = ERROR     ;

        if(NULL != delivery_desc)
        {
            switch (delivery_desc->tag)
            {
                case SATELLITE_DELIVERY_TAG:
                    status = SerialiseSatelliteDelivery(env,jObjDeliveryDescriptor, &(delivery_desc->network.satellite));
                    break;

                case CABLE_DELIVERY_TAG:
                    status = SerialiseCableDelivery(env,jObjDeliveryDescriptor, &(delivery_desc->network.cable));
                    break;

                case IP_DELIVERY_TAG:
                    status = SerialiseIPDeliveryFromIPDelObj(env, jObjDeliveryDescriptor, &(delivery_desc->network.ip));
                    break;

                case TERRESTRIAL_DELIVERY_TAG:
                    status = SerialiseTerrestrialDelivery(env, jObjDeliveryDescriptor, &(delivery_desc->network.terrestrial));
                    break;

                case T2_TERRESTRIAL_DELIVERY_TAG:
                    status = SerialiseTerrestrial2Delivery(env, jObjDeliveryDescriptor, &(delivery_desc->network.t2_terrestrial));
                    break;

#ifdef FEATURE_ENABLE_THIRD_PARTY_ATSC_SCAN_SUPPORT
                case ATSC_TERRESTRIAL_DELIVERY_TAG:
                    status = SerialiseATSCTerrestrialDelivery(env, jObjDeliveryDescriptor, &(delivery_desc->network.atsc_terrestrial_delivery));
                    break;
#endif /* FEATURE_ENABLE_THIRD_PARTY_ATSC_SCAN_SUPPORT */

                default:
                    status = ERROR;
                    break;
            }
        }

        return status;
    }

STATUS
	SerialiseSatelliteDelivery(NatEnv *env, jobject jObjSatDeliveryDesc,
		SATELLITE_DELIVERY* sat_delivery_desc)
    {
        STATUS status = ERROR;
        JNI_SATELLITE_DELIVERY_REF jni_sat_delivery = NULLVAL;

        jni_sat_delivery = (JNI_SATELLITE_DELIVERY_REF)NAT_GET_OBJREF(env, jObjSatDeliveryDesc);
        if((sat_delivery_desc != NULL) && (jni_sat_delivery != NULLVAL))
        {
            NAT_SET_LONG_FROM_CINT(env, jni_sat_delivery, frequency, (u32)  sat_delivery_desc->frequency);
            NAT_SET_LONG_FROM_CINT(env, jni_sat_delivery, symbolRate, (u32)  sat_delivery_desc->symbol_rate);
            NAT_SET_INT(env, jni_sat_delivery, orbitalPosition, (jint) sat_delivery_desc->orbital_position);
            NAT_SET_INT(env, jni_sat_delivery, modulationType, (jint) sat_delivery_desc->modulation);
            NAT_SET_INT(env, jni_sat_delivery, FECInnerRate, (jint) sat_delivery_desc->FEC_inner);
            NAT_SET_INT(env, jni_sat_delivery, westEastFlag, (jint) sat_delivery_desc->west_east_flag);
            NAT_SET_INT(env, jni_sat_delivery, polarisationType, (jint) sat_delivery_desc->polarisation);
            status = OK;
        }
        return status;
    }

STATUS
	DeSerialiseSatelliteDelivery(NatEnv *env, jobject jObjSatDeliveryDesc,
		SATELLITE_DELIVERY* sat_delivery_desc)
    {
        STATUS status = ERROR;
        JNI_SATELLITE_DELIVERY_REF jni_sat_delivery = NULLVAL;

        jni_sat_delivery = (JNI_SATELLITE_DELIVERY_REF)NAT_GET_OBJREF(env, jObjSatDeliveryDesc);
        if((sat_delivery_desc != NULL) && (jni_sat_delivery != NULLVAL))
        {
            sat_delivery_desc->frequency        = (ULONG)NAT_GET_LONG_LO(NAT_GET_LONG(env, jni_sat_delivery, frequency));
            sat_delivery_desc->symbol_rate      = (ULONG)NAT_GET_LONG_LO(NAT_GET_LONG(env, jni_sat_delivery, symbolRate));
            sat_delivery_desc->orbital_position = (USHORT)NAT_GET_INT(env, jni_sat_delivery, orbitalPosition);
            sat_delivery_desc->modulation       = (UBYTE)NAT_GET_INT(env, jni_sat_delivery, modulationType);
            sat_delivery_desc->FEC_inner        = (UBYTE)NAT_GET_INT(env, jni_sat_delivery, FECInnerRate);
            sat_delivery_desc->west_east_flag   = (UBYTE)NAT_GET_INT(env, jni_sat_delivery, westEastFlag);
            sat_delivery_desc->polarisation     = (UBYTE)NAT_GET_INT(env, jni_sat_delivery, polarisationType);
            status = OK;
        }
        return status;
    }

STATUS DeSerialiseTransportStreamFilter(NatEnv *env, jobject jTsFilter, TRANSPORT_STREAM_FILTER *ts_filter_params)
{
    STATUS status = ERROR;
    JNI_TRANSPORT_STREAM_FILTER_REF jni_ts_filter = NULLVAL;
    JNI_SATELITTE_FRONTEND_PARAM_REF jni_sat_filter_param = NULLVAL;
    JNI_IP_FRONTEND_PARAM_REF jni_ip_filter_param = NULLVAL;

    jni_ts_filter = (JNI_TRANSPORT_STREAM_FILTER_REF)NAT_GET_OBJREF(env, jTsFilter);
    if (jni_ts_filter != NULLVAL)
    {
        ts_filter_params->frontend_type = NAT_GET_INT(env, jni_ts_filter, frontEndType);
        switch (ts_filter_params->frontend_type)
        {
            case IP_FRONTEND:
                jni_ip_filter_param = (JNI_IP_FRONTEND_PARAM_REF)NAT_GET_OBJREF(env,
                                          NAT_GET_OBJECT(env, jni_ts_filter, frontEndParam, NAT_SIG_JOBJ)
                                             );
                if (jni_ip_filter_param != NULLVAL)
                {
                    ts_filter_params->frontend_data.ip_data.retrieval_source =
                        NAT_GET_INT(env, jni_ip_filter_param, retrievalSource);
                }
                break;
            default:
                jni_sat_filter_param = (JNI_SATELITTE_FRONTEND_PARAM_REF)NAT_GET_OBJREF(env,
                                            NAT_GET_OBJECT(env, jni_ts_filter, frontEndParam, NAT_SIG_JOBJ)
                                                );
                if (jni_sat_filter_param != NULLVAL)
                {
                    ts_filter_params->frontend_data.sat_data.retrieval_source =
                        NAT_GET_INT(env, jni_sat_filter_param, retrievalSource);
                    ts_filter_params->frontend_data.sat_data.network_id =
                        NAT_GET_INT(env, jni_sat_filter_param, networkId);
                }
                break;
        }
        status = OK;
    }

    return status;
}

STATUS
	SerialiseCableDelivery(NatEnv *env, jobject jObjCabDeliveryDesc,
		CABLE_DELIVERY* cab_delivery_desc)
    {
        STATUS status = ERROR;
        JNI_CABLE_DELIVERY_REF jni_cab_delivery = NULLVAL;

        jni_cab_delivery = (JNI_CABLE_DELIVERY_REF)NAT_GET_OBJREF(env, jObjCabDeliveryDesc);
        if((cab_delivery_desc != NULL) && (jni_cab_delivery != NULLVAL))
        {
            NAT_SET_LONG_FROM_CINT(env, jni_cab_delivery, frequency, (u32)  cab_delivery_desc->frequency);
            NAT_SET_LONG_FROM_CINT(env, jni_cab_delivery, symbolRate, (u32)  cab_delivery_desc->symbol_rate);

            NAT_SET_INT(env, jni_cab_delivery, modulationType, (jint) cab_delivery_desc->modulation);
            NAT_SET_INT(env, jni_cab_delivery, FECInnerRate, (jint) cab_delivery_desc->FEC_inner);
            NAT_SET_INT(env, jni_cab_delivery, FECOuterRate, (jint) cab_delivery_desc->FEC_outer);
            status = OK;
        }
        return status;
    }

STATUS
	DeSerialiseCableDelivery(NatEnv *env, jobject jObjCabDeliveryDesc,
		CABLE_DELIVERY* cab_delivery_desc)
    {
        STATUS status = ERROR;
        JNI_CABLE_DELIVERY_REF jni_cab_delivery = NULLVAL;

        jni_cab_delivery = (JNI_CABLE_DELIVERY_REF)NAT_GET_OBJREF(env, jObjCabDeliveryDesc);
        if((cab_delivery_desc != NULL) && (jni_cab_delivery != NULLVAL))
        {
            cab_delivery_desc->frequency   = (ULONG)NAT_GET_LONG_LO(NAT_GET_LONG(env, jni_cab_delivery, frequency));
            cab_delivery_desc->symbol_rate = (ULONG)NAT_GET_LONG_LO(NAT_GET_LONG(env, jni_cab_delivery, symbolRate));
            cab_delivery_desc->modulation  = (UBYTE)NAT_GET_INT(env, jni_cab_delivery, modulationType);
            cab_delivery_desc->FEC_inner   = (UBYTE)NAT_GET_INT(env, jni_cab_delivery, FECInnerRate);
            cab_delivery_desc->FEC_outer   = (UBYTE)NAT_GET_INT(env, jni_cab_delivery, FECOuterRate);
            status = OK;
        }
        return status;
    }

STATUS
	SerialiseIPDeliveryFromIPDelObj(NatEnv *env, jobject jObjIPDeliveryDesc,
             IP_DELIVERY* ip_delivery_desc)
    {
        STATUS                      status                  = ERROR;

        JNI_IP_DELIVERY_REF                    jni_ip_delivery        = NULLVAL;

        jobject jIpDescriptor = 0;

        jni_ip_delivery = (JNI_IP_DELIVERY_REF)NAT_GET_OBJREF(env, jObjIPDeliveryDesc);
        if((ip_delivery_desc != NULL) && (jni_ip_delivery != NULLVAL))
        {

            NAT_SET_INT(env, jni_ip_delivery, streamType, ip_delivery_desc->stream_type);
            NAT_SET_BYTE(env, jni_ip_delivery, descriptorType, ip_delivery_desc->address_type);
            if(NAT_GET_BYTE(env, jni_ip_delivery, descriptorType)== ADDRESS_TYPE_IP_ADDRESS)
            {
                jIpDescriptor = NAT_GET_OBJECT(env, jni_ip_delivery, ipDescriptor, "Lcom/nds/epg/system/transportstream/IPDescriptor;");

                status = SerialiseIPDescriptorAddress(env, jIpDescriptor, ip_delivery_desc);

            }
            else if(NAT_GET_BYTE(env, jni_ip_delivery, descriptorType) == ADDRESS_TYPE_DOMAIN_NAME)
            {
                jIpDescriptor = NAT_GET_OBJECT(env, jni_ip_delivery, ipDescriptor, "Lcom/nds/epg/system/transportstream/IPDescriptor;");

                status = SerialiseIPDescriptorName(env, jIpDescriptor, ip_delivery_desc);
            }
        }
        return status;
    }


STATUS
	SerialiseIPDeliveryFromTSObj(NatEnv *env, jobject jObjTransportStream,
        IP_DELIVERY* ip_delivery_desc)
    {
        STATUS                      status                  = ERROR;
        JNI_IP_DELIVERY_REF jni_ip_delivery        = NULLVAL;
        JNI_TRANSPORT_STREAM_REF jni_transport_stream   = NULLVAL;
        jobject jIpDescriptor = 0;

        jni_transport_stream = (JNI_TRANSPORT_STREAM_REF)NAT_GET_OBJREF(env, jObjTransportStream);
        if (jni_transport_stream != NULL)
        {
        	jni_ip_delivery = (JNI_IP_DELIVERY_REF)NAT_GET_OBJREF(env, NAT_GET_OBJECT(env, jni_transport_stream, deliveryDesc, "Lcom/nds/epg/system/transportstream/DeliveryDescriptor"));
        }

        if ((ip_delivery_desc != NULL) && (jni_ip_delivery != NULL))
        {

            NAT_SET_INT(env, jni_ip_delivery, streamType, ip_delivery_desc->stream_type);
            NAT_SET_BYTE(env, jni_ip_delivery, descriptorType, ip_delivery_desc->address_type);
            jIpDescriptor = NAT_GET_OBJECT(env, jni_ip_delivery, ipDescriptor, "Lcom/nds/epg/system/transportstream/IPDescriptor;");

            if(ip_delivery_desc->address_type == ADDRESS_TYPE_IP_ADDRESS)
            {
                status = SerialiseIPDescriptorAddress(env, jIpDescriptor, ip_delivery_desc);
            }
            else if(ip_delivery_desc->address_type == ADDRESS_TYPE_DOMAIN_NAME)
            {
                status = SerialiseIPDescriptorName(env, jIpDescriptor, ip_delivery_desc);

            }
        }
        return status;
    }


STATUS
	SerialiseIPDeliveryFromNetworkConfigObj(NatEnv *env, jobject jObjNetworkConfig,
        IP_DELIVERY* ip_delivery_desc)
    {
        STATUS                      status                  = ERROR;
        JNI_IP_DELIVERY_REF                    jni_ip_delivery        = NULLVAL;
        JNI_TRANSPORT_STREAM_REF        jni_transport_stream   = NULLVAL;
        JNI_NETWORK_CONFIG_REF           jni_network_config     = NULLVAL;
        jobject jIpDescriptor = 0;

        jni_network_config = (JNI_NETWORK_CONFIG_REF) NAT_GET_OBJREF(env, jObjNetworkConfig);
        if (jni_network_config != NULL)
        {
        jni_transport_stream = (JNI_TRANSPORT_STREAM_REF)NAT_GET_OBJREF(env, NAT_GET_OBJECT(env, jni_network_config, transportStream, "Lcom/nds/epg/system/transportstream/TransportStream;"));
            if (jni_transport_stream != NULL)
            {
        		jni_ip_delivery = (JNI_IP_DELIVERY_REF)NAT_GET_OBJREF(env, NAT_GET_OBJECT(env, jni_transport_stream, deliveryDesc, "Lcom/nds/epg/system/transportstream/DeliveryDescriptor"));
            }
        }

        if((ip_delivery_desc != NULL) && (jni_ip_delivery != NULLVAL))
        {

            NAT_SET_INT(env, jni_ip_delivery, streamType, ip_delivery_desc->stream_type);
            NAT_SET_BYTE(env, jni_ip_delivery, descriptorType, ip_delivery_desc->address_type);
            if(NAT_GET_BYTE(env, jni_ip_delivery, descriptorType) == ADDRESS_TYPE_IP_ADDRESS)
            {
                jIpDescriptor = NAT_GET_OBJECT(env, jni_ip_delivery, ipDescriptor, "Lcom/nds/epg/system/transportstream/IPDescriptor;");

                status = SerialiseIPDescriptorAddress(env, jIpDescriptor, ip_delivery_desc);
            }
            else if(NAT_GET_BYTE(env, jni_ip_delivery, descriptorType) == ADDRESS_TYPE_DOMAIN_NAME)
            {
                jIpDescriptor = NAT_GET_OBJECT(env, jni_ip_delivery, ipDescriptor, "Lcom/nds/epg/system/transportstream/IPDescriptor;");

                status = SerialiseIPDescriptorName(env, jIpDescriptor, ip_delivery_desc);
            }
        }
        return status;
    }



STATUS
	SerialiseIPDeliveryFromNetworkInfoObj(NatEnv *env, jobject jObjNetworkInfo,
		IP_DELIVERY* ip_delivery_desc)
    {
        STATUS                      status                  = ERROR;
        JNI_IP_DELIVERY_REF                      jni_ip_delivery        = NULLVAL;
        JNI_TRANSPORT_STREAM_REF         jni_transport_stream   = NULLVAL;
        JNI_NETWORK_INFO_REF                 jni_network_info       = NULLVAL;
        JNI_PRESET_CABLE_NETWORK_INFO_REF jni_preset_cable_network_info = NULLVAL;
        jobject jIpDescriptor = 0;

        jni_network_info = (JNI_NETWORK_INFO_REF)NAT_GET_OBJREF(env, jObjNetworkInfo);
        if (jni_network_info != NULL)
        {
#ifdef FEATURE_STANDARD_JNI
            jni_preset_cable_network_info = jni_network_info;
#else
            jni_preset_cable_network_info = &jni_network_info->nw_info.preset_cable_network_info;
#endif
            jni_transport_stream = (JNI_TRANSPORT_STREAM_REF)NAT_GET_OBJREF(env, NAT_GET_OBJECT(env, jni_preset_cable_network_info, transportStream, "Lcom/nds/epg/system/transportstream/TransportStream;"));

            if (jni_transport_stream != NULL)
            {
        jni_ip_delivery = (JNI_IP_DELIVERY_REF)NAT_GET_OBJREF(env, NAT_GET_OBJECT(env, jni_transport_stream, deliveryDesc, "Lcom/nds/epg/system/transportstream/DeliveryDescriptor"));
            }
        }

        if((ip_delivery_desc != NULL) && (jni_ip_delivery != NULLVAL))
        {

            NAT_SET_INT(env, jni_ip_delivery, streamType, ip_delivery_desc->stream_type);
            NAT_SET_BYTE(env, jni_ip_delivery, descriptorType, ip_delivery_desc->address_type);
            jIpDescriptor = NAT_GET_OBJECT(env, jni_ip_delivery, ipDescriptor, "Lcom/nds/epg/system/transportstream/IPDescriptor;");

            if(ip_delivery_desc->address_type == ADDRESS_TYPE_IP_ADDRESS)
            {
                status = SerialiseIPDescriptorAddress(env, jIpDescriptor, ip_delivery_desc);
            }
            else if(ip_delivery_desc->address_type == ADDRESS_TYPE_DOMAIN_NAME)
            {
                status = SerialiseIPDescriptorName(env, jIpDescriptor, ip_delivery_desc);
            }
        }
        return status;
    }



STATUS
	DeSerialiseIPDelivery(NatEnv *env, jobject jObjIPDeliveryDesc,
		IP_DELIVERY* ip_delivery_desc)
    {
        STATUS 						status 					= ERROR;
        JNI_IP_DELIVERY_REF                    jni_ip_delivery        = NULLVAL;
        JNI_IPDESCRIPTOR_ADDRESS_REF jni_ipdescriptor_add   = NULLVAL;
        JNI_IPDESCRIPTOR_NAME_REF       jni_ipdescriptor_name  = NULLVAL;

        jni_ip_delivery = (JNI_IP_DELIVERY_REF)NAT_GET_OBJREF(env, jObjIPDeliveryDesc);
        if((ip_delivery_desc != NULL) && (jni_ip_delivery != NULLVAL))
        {

            ip_delivery_desc->stream_type       = (UBYTE)NAT_GET_INT(env, jni_ip_delivery, streamType);
            ip_delivery_desc->address_type      = NAT_GET_BYTE(env, jni_ip_delivery, descriptorType);
            if(NAT_GET_BYTE(env, jni_ip_delivery, descriptorType) == ADDRESS_TYPE_DOMAIN_NAME)
			{
				/* Do the name resolve */
                jni_ipdescriptor_name = (JNI_IPDESCRIPTOR_NAME_REF)NAT_GET_OBJREF(env, NAT_GET_OBJECT(env, jni_ip_delivery, ipDescriptor, "Lcom/nds/epg/system/transportstream/IPDescriptor;"));
                if(jni_ipdescriptor_name != NULLVAL)
				{
		            status = DeSerialiseIPDescriptorName(env, jni_ipdescriptor_name, ip_delivery_desc);
				}
			}
            else if(NAT_GET_BYTE(env, jni_ip_delivery, descriptorType) == ADDRESS_TYPE_IP_ADDRESS)
			{
                jni_ipdescriptor_add = (JNI_IPDESCRIPTOR_ADDRESS_REF)NAT_GET_OBJREF(env, NAT_GET_OBJECT(env, jni_ip_delivery, ipDescriptor, "Lcom/nds/epg/system/transportstream/IPDescriptor;"));
                if(jni_ipdescriptor_add != NULLVAL)
				{
		            status = DeSerialiseIPDescriptorAddress(env, jni_ipdescriptor_add, ip_delivery_desc);
				}
			}
        }

		return status;
    }

STATUS
    SerialiseTerrestrialDelivery(NatEnv *env, jobject jObjTerDeliveryDesc,
            TERRESTRIAL_DELIVERY* ter_delivery_desc)
    {
        STATUS status = ERROR;
        JNI_TERRESTRIAL_DELIVERY_REF jni_ter_delivery = NULLVAL;

        jni_ter_delivery = (JNI_TERRESTRIAL_DELIVERY_REF)NAT_GET_OBJREF(env, jObjTerDeliveryDesc);
        if((ter_delivery_desc != NULL) && (jni_ter_delivery != NULLVAL))
        {
            NAT_SET_LONG_FROM_CINT(env, jni_ter_delivery, frequency, (u32)  ter_delivery_desc->frequency);
            NAT_SET_INT(env, jni_ter_delivery, bandwidth, (jint) ter_delivery_desc->bandwidth);
            NAT_SET_INT(env, jni_ter_delivery, constellation, (jint) ter_delivery_desc->constellation);
            NAT_SET_INT(env, jni_ter_delivery, guardInterval, (jint) ter_delivery_desc->guard_interval);
            NAT_SET_INT(env, jni_ter_delivery, hierarchyInfo, (jint) ter_delivery_desc->hierarchy_info);
            NAT_SET_INT(env, jni_ter_delivery, highCodeRate, (jint) ter_delivery_desc->code_rate_hi);
            NAT_SET_INT(env, jni_ter_delivery, lowCodeRate, (jint) ter_delivery_desc->code_rate_lo);
            NAT_SET_INT(env, jni_ter_delivery, otherFreqFlag, (jint) ter_delivery_desc->other_frequency_flag);
            NAT_SET_INT(env, jni_ter_delivery, transMode, (jint) ter_delivery_desc->transmission_mode);
            status = OK;
        }
        return status;
    }

STATUS
     SerialiseTerrestrial2Delivery(NatEnv *env, jobject jObjTerDeliveryDesc,
             T2_TERRESTRIAL_DELIVERY* ter2_delivery_desc)
    {
        STATUS status = ERROR;
        JNI_TERRESTRIAL2_DELIVERY_REF jni_ter2_delivery = NULLVAL;

        jni_ter2_delivery = (JNI_TERRESTRIAL2_DELIVERY_REF)NAT_GET_OBJREF(env, jObjTerDeliveryDesc);
        if((ter2_delivery_desc != NULL) && (jni_ter2_delivery != NULLVAL))
        {
            NAT_SET_LONG_FROM_CINT(env, jni_ter2_delivery, frequency, (u32) ter2_delivery_desc->frequency);
            NAT_SET_INT(env, jni_ter2_delivery, bandwidth, (jint) ter2_delivery_desc->bandwidth);
            NAT_SET_INT(env, jni_ter2_delivery, plpId, (jint) ter2_delivery_desc->plp_id);
            NAT_SET_INT(env, jni_ter2_delivery, inputMode, (jint) ter2_delivery_desc->siso_miso);
            NAT_SET_INT(env, jni_ter2_delivery, guardInterval, (jint) ter2_delivery_desc->guard_interval);
            NAT_SET_INT(env, jni_ter2_delivery, transMode, (jint) ter2_delivery_desc->transmission_mode);
            NAT_SET_INT(env, jni_ter2_delivery, otherFreqFlag, (jint) ter2_delivery_desc->other_frequency_flag);
             status = OK;
         }
         return status;
     }

#ifdef FEATURE_ENABLE_THIRD_PARTY_ATSC_SCAN_SUPPORT
STATUS
    SerialiseATSCTerrestrialDelivery(NatEnv *env, jobject jObjAtscTerDeliveryDesc,
            ATSC_TERRESTRIAL_DELIVERY *atsc_terrestrial_desc)
    {
        STATUS                              status                  = ERROR;
        JNI_ATSC_TERRESTRIAL_DELIVERY_REF   jni_atsc_ter_delivery   = NULLVAL;

        jni_atsc_ter_delivery = (JNI_ATSC_TERRESTRIAL_DELIVERY_REF)NAT_GET_OBJREF(env, jObjAtscTerDeliveryDesc);
        if((atsc_terrestrial_desc != NULL) && (jni_atsc_ter_delivery != NULLVAL))
        {
            NAT_SET_LONG_FROM_CINT(env, jni_atsc_ter_delivery, frequency, (u32)  atsc_terrestrial_desc->frequency);
            NAT_SET_INT(env, jni_atsc_ter_delivery, modulation, (jint) atsc_terrestrial_desc->modulation);
            status = OK;
        }
        return status;
    }
#endif /* FEATURE_ENABLE_THIRD_PARTY_ATSC_SCAN_SUPPORT */

STATUS
    DeSerialiseTerrestrialDelivery(NatEnv *env, jobject jObjTerDeliveryDesc,
            TERRESTRIAL_DELIVERY* ter_delivery_desc)
    {
        STATUS status = ERROR;
        JNI_TERRESTRIAL_DELIVERY_REF jni_ter_delivery = NULLVAL;

        jni_ter_delivery = (JNI_TERRESTRIAL_DELIVERY_REF)NAT_GET_OBJREF(env, jObjTerDeliveryDesc);
        if((ter_delivery_desc != NULL) && (jni_ter_delivery != NULLVAL))
        {
            ter_delivery_desc->frequency            = (ULONG)NAT_GET_LONG_LO(NAT_GET_LONG(env, jni_ter_delivery, frequency));
            ter_delivery_desc->bandwidth            = (UBYTE)NAT_GET_INT(env, jni_ter_delivery, bandwidth);
            ter_delivery_desc->constellation        = (UBYTE)NAT_GET_INT(env, jni_ter_delivery, constellation);
            ter_delivery_desc->guard_interval       = (UBYTE)NAT_GET_INT(env, jni_ter_delivery, guardInterval);
            ter_delivery_desc->hierarchy_info       = (UBYTE)NAT_GET_INT(env, jni_ter_delivery, hierarchyInfo);
            ter_delivery_desc->code_rate_hi         = (UBYTE)NAT_GET_INT(env, jni_ter_delivery, highCodeRate);
            ter_delivery_desc->code_rate_lo         = (UBYTE)NAT_GET_INT(env, jni_ter_delivery, lowCodeRate);
            ter_delivery_desc->other_frequency_flag = (UBYTE)NAT_GET_INT(env, jni_ter_delivery, otherFreqFlag);
            ter_delivery_desc->transmission_mode    = (UBYTE)NAT_GET_INT(env, jni_ter_delivery, transMode);
            status = OK;
        }
        return status;
    }

STATUS
     DeSerialiseTerrestrial2Delivery(NatEnv *env, jobject jObjTerDeliveryDesc,
             T2_TERRESTRIAL_DELIVERY* ter2_delivery_desc)
    {
        STATUS status = ERROR;
        JNI_TERRESTRIAL2_DELIVERY_REF jni_ter2_delivery = NULLVAL;

        jni_ter2_delivery = (JNI_TERRESTRIAL2_DELIVERY_REF)NAT_GET_OBJREF(env, jObjTerDeliveryDesc);
        if((ter2_delivery_desc != NULL) && (jni_ter2_delivery != NULLVAL))
        {
            ter2_delivery_desc->frequency            = (ULONG)NAT_GET_LONG_LO(NAT_GET_LONG(env, jni_ter2_delivery, frequency));
            ter2_delivery_desc->bandwidth            = (UBYTE)NAT_GET_INT(env, jni_ter2_delivery, bandwidth);
            ter2_delivery_desc->plp_id               = (USHORT)NAT_GET_INT(env, jni_ter2_delivery, plpId);
            ter2_delivery_desc->siso_miso            = (UBYTE)NAT_GET_INT(env, jni_ter2_delivery, inputMode);
            ter2_delivery_desc->guard_interval       = (UBYTE)NAT_GET_INT(env, jni_ter2_delivery, guardInterval);
            ter2_delivery_desc->transmission_mode    = (UBYTE)NAT_GET_INT(env, jni_ter2_delivery, transMode);
            ter2_delivery_desc->other_frequency_flag = (UBYTE)NAT_GET_INT(env, jni_ter2_delivery, otherFreqFlag);
            status = OK;
        }
        return status;
    }

#ifdef FEATURE_ENABLE_THIRD_PARTY_ATSC_SCAN_SUPPORT
STATUS
     DeSerialiseATSCTerrestrialDelivery(NatEnv *env, jobject jObjAtscTerDeliveryDesc,
             ATSC_TERRESTRIAL_DELIVERY* atsc_terrestrial_desc)
    {
        STATUS                              status                  = ERROR;
        JNI_ATSC_TERRESTRIAL_DELIVERY_REF   jni_atsc_ter_delivery   = NULLVAL;

        jni_atsc_ter_delivery = (JNI_ATSC_TERRESTRIAL_DELIVERY_REF)NAT_GET_OBJREF(env, jObjAtscTerDeliveryDesc);
        if((atsc_terrestrial_desc != NULL) && (jni_atsc_ter_delivery != NULLVAL))
        {
            atsc_terrestrial_desc->frequency = (ULONG)NAT_GET_LONG_LO(NAT_GET_LONG(env, jni_atsc_ter_delivery, frequency));
            atsc_terrestrial_desc->modulation = (UBYTE)NAT_GET_INT(env, jni_atsc_ter_delivery, modulation);
            status = OK;
        }
        return status;
    }
#endif /* FEATURE_ENABLE_THIRD_PARTY_ATSC_SCAN_SUPPORT */

 static STATUS
	SerialiseTransportStreamFromTSobj (NatEnv *env, jobject jObjTransportStream,
        TRANSPORT_STREAM* transport_stream)
    {
        STATUS                  status                  = ERROR;
        SATELLITE_DELIVERY      *satalite_delivery      = NULL;
        CABLE_DELIVERY          *cable_delivery         = NULL;
        IP_DELIVERY             *ip_delivery            = NULL;
        TERRESTRIAL_DELIVERY    *ter_delivery           = NULL;
        T2_TERRESTRIAL_DELIVERY *ter2_delivery          = NULL;
        JNI_TRANSPORT_STREAM_REF jni_transport_stream   = NULLVAL;
        jstring jtempTransportStreamName                = 0;
        jni_transport_stream = (JNI_TRANSPORT_STREAM_REF)NAT_GET_OBJREF(env, jObjTransportStream);
        if((transport_stream != NULL) && (jni_transport_stream != NULLVAL))
        {
            jtempTransportStreamName = JavaStringFromCByteArray(env, (UBYTE *) transport_stream->ts_name);
            jni_transport_stream = (JNI_TRANSPORT_STREAM_REF)NAT_GET_OBJREF(env, jObjTransportStream);
            if (jni_transport_stream != NULL)
            {
            NAT_SET_OBJECT(env, jni_transport_stream, transportStreamName, "Ljava/lang/String;", jtempTransportStreamName);

                switch ((transport_stream->ts_delivery_descriptor).tag)
                {
                case SATELLITE_DELIVERY_TAG:
                    NAT_SET_INT(env, jni_transport_stream, transportStreamType, JNI_SATELLITE_TRANSPONDER);
                    satalite_delivery = &(transport_stream->ts_delivery_descriptor.network.satellite);
                    status = SerialiseSatelliteDelivery (env, NAT_GET_OBJECT(env, jni_transport_stream, deliveryDesc, "Lcom/nds/epg/system/transportstream/DeliveryDescriptor;"),
                        satalite_delivery);
                    break;

                case CABLE_DELIVERY_TAG:
                    NAT_SET_INT(env, jni_transport_stream, transportStreamType, JNI_CABLE_TRANSPONDER);
                    cable_delivery = &(transport_stream->ts_delivery_descriptor.network.cable);
                    status = SerialiseCableDelivery (env, NAT_GET_OBJECT(env, jni_transport_stream, deliveryDesc, "Lcom/nds/epg/system/transportstream/DeliveryDescriptor;"),
                        cable_delivery);
                    break;

                case IP_DELIVERY_TAG:
                    NAT_SET_INT(env, jni_transport_stream, transportStreamType, JNI_IP_TRANSPONDER);
                    ip_delivery = &(transport_stream->ts_delivery_descriptor.network.ip);
                    status = SerialiseIPDeliveryFromTSObj (env, jObjTransportStream, ip_delivery);
                    break;

                case TERRESTRIAL_DELIVERY_TAG:
                {
                    NAT_SET_INT(env, jni_transport_stream, transportStreamType, JNI_TERRESTRIAL_TRANSPONDER);
                    ter_delivery = &(transport_stream->ts_delivery_descriptor.network.terrestrial);
                    status = SerialiseTerrestrialDelivery (env, NAT_GET_OBJECT(env, jni_transport_stream, deliveryDesc, "Lcom/nds/epg/system/transportstream/DeliveryDescriptor;"),
                        ter_delivery);
                    break;
                }

                case T2_TERRESTRIAL_DELIVERY_TAG:
                    NAT_SET_INT(env, jni_transport_stream, transportStreamType, JNI_TERRESTRIAL2_TRANSPONDER);
                    ter2_delivery = &(transport_stream->ts_delivery_descriptor.network.t2_terrestrial);
                    status = SerialiseTerrestrial2Delivery (env, NAT_GET_OBJECT(env, jni_transport_stream, deliveryDesc,"Lcom/nds/epg/system/transportstream/DeliveryDescriptor;"),
                        ter2_delivery);
                    break;
                }
            }
        }

        return status;
    }

static STATUS
	SerialiseTransportStreamFromNetworkConfigObj (NatEnv *env, jobject jObjNetworkConfig,
        TRANSPORT_STREAM* transport_stream)
    {
        STATUS                  status = ERROR;
        SATELLITE_DELIVERY      *satalite_delivery      = NULL;
        CABLE_DELIVERY          *cable_delivery         = NULL;
        IP_DELIVERY             *ip_delivery            = NULL;
        JNI_TRANSPORT_STREAM_REF jni_transport_stream   = NULLVAL;
        JNI_NETWORK_CONFIG_REF jni_network_config     = NULLVAL;
        jstring jtempTransportStreamName = 0;
        jni_network_config = (JNI_NETWORK_CONFIG_REF) NAT_GET_OBJREF(env, jObjNetworkConfig);
        if (jni_network_config != NULL)
        {
        jni_transport_stream = (JNI_TRANSPORT_STREAM_REF)NAT_GET_OBJREF(env, NAT_GET_OBJECT(env, jni_network_config, transportStream, "Lcom/nds/epg/system/transportstream/TransportStream;"));
        if((transport_stream != NULL) && (jni_transport_stream != NULLVAL))
            {
                jtempTransportStreamName = JavaStringFromCByteArray(env, (UBYTE *) transport_stream->ts_name);
            jni_network_config = (JNI_NETWORK_CONFIG_REF) NAT_GET_OBJREF(env, jObjNetworkConfig);
                if (jni_network_config != NULL)
                {
            jni_transport_stream = (JNI_TRANSPORT_STREAM_REF)NAT_GET_OBJREF(env, NAT_GET_OBJECT(env, jni_network_config, transportStream, "Lcom/nds/epg/system/transportstream/TransportStream;"));
                    if (jni_transport_stream != NULL)
                    {
            NAT_SET_OBJECT(env, jni_transport_stream, transportStreamName, "Ljava/lang/String;", jtempTransportStreamName);

                        switch ((transport_stream->ts_delivery_descriptor).tag)
                        {
                        case SATELLITE_DELIVERY_TAG:
                            NAT_SET_INT(env, jni_transport_stream, transportStreamType, JNI_SATELLITE_TRANSPONDER);
                            satalite_delivery = &(transport_stream->ts_delivery_descriptor.network.satellite);
                            status = SerialiseSatelliteDelivery (env, NAT_GET_OBJECT(env, jni_transport_stream, deliveryDesc, "Lcom/nds/epg/system/transportstream/DeliveryDescriptor;"),
                                                                    satalite_delivery);
                            break;

                        case CABLE_DELIVERY_TAG:
                            NAT_SET_INT(env, jni_transport_stream, transportStreamType, JNI_CABLE_TRANSPONDER);
                            cable_delivery = &(transport_stream->ts_delivery_descriptor.network.cable);
                            status = SerialiseCableDelivery (env, NAT_GET_OBJECT(env, jni_transport_stream, deliveryDesc, "Lcom/nds/epg/system/transportstream/DeliveryDescriptor;"),
                                                                cable_delivery);
                            break;

                        case IP_DELIVERY_TAG:
                            NAT_SET_INT(env, jni_transport_stream, transportStreamType, JNI_IP_TRANSPONDER);
                            ip_delivery = &(transport_stream->ts_delivery_descriptor.network.ip);
                            status = SerialiseIPDeliveryFromNetworkConfigObj (env, jObjNetworkConfig,
                                                                        ip_delivery);
                            break;
                        }
                    }
                }
            }
        }

        return status;
    }


static STATUS
	SerialiseTransportStreamFromNetworkInfoObj (NatEnv *env, jobject jObjNetworkInfo,
        TRANSPORT_STREAM* transport_stream)
    {
        STATUS                  status = ERROR;
        SATELLITE_DELIVERY      *satalite_delivery      = NULL;
        CABLE_DELIVERY          *cable_delivery         = NULL;
        IP_DELIVERY             *ip_delivery            = NULL;
        JNI_TRANSPORT_STREAM_REF jni_transport_stream   = NULLVAL;
        JNI_NETWORK_INFO_REF         jni_network_info       = NULLVAL;
        jstring jtempTransportStreamName = 0;
        JNI_PRESET_CABLE_NETWORK_INFO_REF jni_preset_cable_network_info = NULLVAL;

        if(transport_stream != NULL)
        {
            jtempTransportStreamName = JavaStringFromCByteArray(env, (UBYTE *) transport_stream->ts_name);
            jni_network_info = (JNI_NETWORK_INFO_REF)NAT_GET_OBJREF(env, jObjNetworkInfo);
            if (jni_network_info != NULL)
            {
#ifdef FEATURE_STANDARD_JNI
                jni_preset_cable_network_info = jni_network_info;
#else
                jni_preset_cable_network_info = &jni_network_info->nw_info.preset_cable_network_info;
#endif
                jni_transport_stream = (JNI_TRANSPORT_STREAM_REF)NAT_GET_OBJREF(env, NAT_GET_OBJECT(env, jni_preset_cable_network_info, transportStream, "Lcom/nds/epg/system/transportstream/TransportStream;"));

                if (jni_transport_stream != NULL)
                {
                    NAT_SET_OBJECT(env, jni_transport_stream, transportStreamName, "Ljava/lang/String;", jtempTransportStreamName);

                    switch ((transport_stream->ts_delivery_descriptor).tag)
                    {
                    case SATELLITE_DELIVERY_TAG:
                        NAT_SET_INT(env, jni_transport_stream, transportStreamType, JNI_SATELLITE_TRANSPONDER);
                        satalite_delivery = &(transport_stream->ts_delivery_descriptor.network.satellite);
                        status = SerialiseSatelliteDelivery (env, NAT_GET_OBJECT(env, jni_transport_stream, deliveryDesc, "Lcom/nds/epg/system/transportstream/DeliveryDescriptor;"),
                                                                satalite_delivery);
                        break;

                    case CABLE_DELIVERY_TAG:
                        NAT_SET_INT(env, jni_transport_stream, transportStreamType, JNI_CABLE_TRANSPONDER);
                        cable_delivery = &(transport_stream->ts_delivery_descriptor.network.cable);
                        status = SerialiseCableDelivery (env, NAT_GET_OBJECT(env, jni_transport_stream, deliveryDesc, "Lcom/nds/epg/system/transportstream/DeliveryDescriptor;"),
                                                            cable_delivery);
                        break;

                    case IP_DELIVERY_TAG:
                        NAT_SET_INT(env, jni_transport_stream, transportStreamType, JNI_IP_TRANSPONDER);
                        ip_delivery = &(transport_stream->ts_delivery_descriptor.network.ip);
                        status = SerialiseIPDeliveryFromNetworkInfoObj (env, jObjNetworkInfo,
                                                                    ip_delivery);
                        break;
                    }
                }
            }
        }

        return status;
    }



STATUS DeSerialiseTransportStream (NatEnv *env, jobject jObjTransportStream, TRANSPORT_STREAM* transport_stream)
{
    STATUS status = ERROR;
    JNI_TRANSPORT_STREAM_REF jni_transport_stream   = NULLVAL;
    SATELLITE_DELIVERY      *satalite_delivery      = NULL;
    CABLE_DELIVERY          *cable_delivery         = NULL;
    IP_DELIVERY             *ip_delivery            = NULL;
    TERRESTRIAL_DELIVERY    *ter_delivery           = NULL;
    T2_TERRESTRIAL_DELIVERY  *t2_delivery           = NULL;
#ifdef FEATURE_ENABLE_THIRD_PARTY_ATSC_SCAN_SUPPORT
    ATSC_TERRESTRIAL_DELIVERY   *atsc_ter_delivery  = NULL;
#endif /* FEATURE_ENABLE_THIRD_PARTY_ATSC_SCAN_SUPPORT */

    jni_transport_stream = (JNI_TRANSPORT_STREAM_REF)NAT_GET_OBJREF(env, jObjTransportStream);
    if ((jni_transport_stream != NULLVAL) && (transport_stream != NULL))
    {
        transport_stream->ts_delivery_descriptor.tag = (UBYTE)NAT_GET_INT(env, jni_transport_stream, transportStreamType);

        JavaStringToCUBYTEArray(env, NAT_GET_OBJECT(env, jni_transport_stream, transportStreamName, "Ljava/lang/String;"),
        (UBYTE *) transport_stream->ts_name, EPGE_NV_MAX_SATELLITE_NAME);

        switch (NAT_GET_INT(env, jni_transport_stream, transportStreamType))
        {
            case JNI_SATELLITE_TRANSPONDER:
                satalite_delivery = &(transport_stream->ts_delivery_descriptor.network.satellite);
                status = DeSerialiseSatelliteDelivery (env, NAT_GET_OBJECT(env, jni_transport_stream, deliveryDesc, "Lcom/nds/epg/system/transportstream/DeliveryDescriptor;"),
                satalite_delivery);
                break;

            case JNI_CABLE_TRANSPONDER:
                cable_delivery = &(transport_stream->ts_delivery_descriptor.network.cable);
                status = DeSerialiseCableDelivery (env, NAT_GET_OBJECT(env, jni_transport_stream, deliveryDesc, "Lcom/nds/epg/system/transportstream/DeliveryDescriptor;"),
                cable_delivery);
                break;

            case IP_DELIVERY_TAG:
                ip_delivery = &(transport_stream->ts_delivery_descriptor.network.ip);
                status = DeSerialiseIPDelivery(env, NAT_GET_OBJECT(env, jni_transport_stream, deliveryDesc, "Lcom/nds/epg/system/transportstream/DeliveryDescriptor;"),
                ip_delivery);
                break;

            case JNI_TERRESTRIAL_TRANSPONDER:
                ter_delivery = &(transport_stream->ts_delivery_descriptor.network.terrestrial);
                status = DeSerialiseTerrestrialDelivery(env, NAT_GET_OBJECT(env, jni_transport_stream, deliveryDesc, "Lcom/nds/epg/system/transportstream/DeliveryDescriptor;"),
                ter_delivery);
                break;

            case JNI_TERRESTRIAL2_TRANSPONDER:
                t2_delivery = &(transport_stream->ts_delivery_descriptor.network.t2_terrestrial);
                status = DeSerialiseTerrestrial2Delivery(env, NAT_GET_OBJECT(env, jni_transport_stream, deliveryDesc, "Lcom/nds/epg/system/transportstream/DeliveryDescriptor;"),
                t2_delivery);
                break;

#ifdef FEATURE_ENABLE_THIRD_PARTY_ATSC_SCAN_SUPPORT
            case JNI_ATSC_TERRESTRIAL_TRANSPONDER:
                atsc_ter_delivery = &(transport_stream->ts_delivery_descriptor.network.atsc_terrestrial_delivery);
                status = DeSerialiseATSCTerrestrialDelivery(env, NAT_GET_OBJECT(env, jni_transport_stream, deliveryDesc, "Lcom/nds/epg/system/transportstream/DeliveryDescriptor;"),
                                                                atsc_ter_delivery);
                break;
#endif /* FEATURE_ENABLE_THIRD_PARTY_ATSC_SCAN_SUPPORT */
        }
    }
    return status;
}

STATUS
    SerialiseDiseqCConfig(_in_ NatEnv *env, DISEQC_MODE *diseqc, jobject jObjDiseqc)
    {
        STATUS                 status                  = ERROR ;
        JNI_DISEQC_CONFIG_REF jni_diseqc_config      = NULLVAL;

        jni_diseqc_config = (JNI_DISEQC_CONFIG_REF) NAT_GET_OBJREF(env,jObjDiseqc);
        if(jni_diseqc_config != NULLVAL)
        {
            NAT_SET_INT(env, jni_diseqc_config, diSeqcMode, *diseqc);
            status = OK;
        }

        return status;
    }

STATUS
    DeSerialiseDiseqCConfig(_in_ NatEnv *env, DISEQC_MODE *diseqc, jobject jObjDiseqc)
    {
        STATUS                 status                  = ERROR ;
        JNI_DISEQC_CONFIG_REF jni_diseqc_config      = NULLVAL;

        jni_diseqc_config = (JNI_DISEQC_CONFIG_REF) NAT_GET_OBJREF(env,jObjDiseqc);
        if((diseqc != NULL) && (jni_diseqc_config != NULLVAL))
        {
            *diseqc = NAT_GET_INT(env, jni_diseqc_config, diSeqcMode);
            status = OK;
        }

        return status;
    }

STATUS
    SerialiseNetworkConfig(NatEnv *env, NETWORK_CONFIG *network_config,
        jobject jObjNetworkConfig)
    {
        STATUS                      status                  = ERROR ;
        JNI_NETWORK_CONFIG_REF jni_network_config     = NULLVAL;
        jstring jtempNetworkName = 0;
        jni_network_config = (JNI_NETWORK_CONFIG_REF) NAT_GET_OBJREF(env,jObjNetworkConfig);

        if((jni_network_config != NULLVAL) && (network_config != NULL))
        {
            jtempNetworkName = JavaStringFromCByteArray(env, network_config->network_name);

            jni_network_config  = (JNI_NETWORK_CONFIG_REF) NAT_GET_OBJREF(env,jObjNetworkConfig);
            if (jni_network_config != NULL)
            {
            NAT_SET_OBJECT(env, jni_network_config, networkName, "Ljava/lang/String;", jtempNetworkName);
            NAT_SET_INT(env, jni_network_config, networkId, (jint) (network_config->network_id));
            NAT_SET_INT(env, jni_network_config, numOfTransportStream, (jint)(network_config->num_network_ts));

                switch(network_config->transport_stream.ts_delivery_descriptor.tag)
                {
                case SATELLITE_DELIVERY_TAG:
                    status = SerialiseTransportStreamFromNetworkConfigObj(env, jObjNetworkConfig,
                                           &(network_config->transport_stream));

                    jni_network_config = (JNI_NETWORK_CONFIG_REF) NAT_GET_OBJREF(env,jObjNetworkConfig);
                    if (jni_network_config != NULL)
                    {
                    NAT_SET_OBJECT(env, jni_network_config, networkName, "Ljava/lang/String;", jtempNetworkName);
                    NAT_SET_INT(env, jni_network_config, networkId, (jint) (network_config->network_id));

                    NAT_SET_INT(env, jni_network_config, numOfTransportStream, (jint)(network_config->num_network_ts));
                    NAT_SET_INT(env, jni_network_config, isHomeNw, (jint)network_config->is_home_nw);
                        break;
                    }
                default:
                    break;
                }
            }
        }
        return status;
    }

STATUS
    DeSerialiseNetworkConfig(NatEnv *env, NETWORK_CONFIG *network_config,
        jobject jObjNetworkConfig)
    {
        STATUS                      status          = ERROR ;
        CLIENT_NETWORK_INFO         data            = {{0}}   ;
        JNI_NETWORK_CONFIG_REF jni_network_config     = NULLVAL;

        jni_network_config = (JNI_NETWORK_CONFIG_REF) NAT_GET_OBJREF(env,jObjNetworkConfig);
        if((jni_network_config != NULLVAL) && (network_config != NULL))
        {
            network_config->network_id = (USHORT)NAT_GET_INT(env, jni_network_config, networkId);
            status = ENGAPIOnSimGetClientNetworkInfo(network_config->network_id, &data);
			if(status == OK)
			{
				APIStrnCpy(network_config->network_name, data.network_name, EPGE_NV_MAX_SATELLITE_NAME);
				network_config->num_network_ts = data.num_transponder;
			}
        }

        if(status == OK)
        {
            switch(data.tuning_data.tag)
            {
                case SATELLITE_DELIVERY_TAG:
                    status = DeSerialiseTransportStream(env,
                                                                                NAT_GET_OBJECT(env, jni_network_config, transportStream, "Lcom/nds/epg/system/transportstream/TransportStream;"),
                                                                                &(network_config->transport_stream));
                    break;
                default:
                    break;
            }
        }

        return status;
    }

/* Converts a LNB_CONFIG structure to a JNI_LNB_CONFIG structure. */
STATUS SerialiseLNBConfig(NatEnv *env, LNB_CONFIG_EX* lnb_config,
        jobject jObjLNBConfig)
    {
        STATUS          status              = ERROR ;
        JNI_LNB_CONFIG_REF jni_lnb_config     = NULLVAL;
        jintArray joscillatorFrequencyArray = 0;
        jintArray jTempOscillatorFrequencyArray = 0;

        jni_lnb_config = (JNI_LNB_CONFIG_REF)NAT_GET_OBJREF(env, jObjLNBConfig);
        if ((lnb_config != NULL) && (jni_lnb_config != NULLVAL))
        {
            joscillatorFrequencyArray = JavaIntArrayFromCShortArray(env, &lnb_config->lo1, 3);
            jTempOscillatorFrequencyArray = NAT_SET_PERSIST_OBJECT(env, joscillatorFrequencyArray);
            NAT_SET_OBJECT(env, jni_lnb_config, lnbOscillatorFrequency, "[I", joscillatorFrequencyArray);
            NAT_SET_BYTE(env, jni_lnb_config, lnbType, (jint)(lnb_config->lnb_type));
            NAT_SET_INT(env, jni_lnb_config, switchPoint, (jint)(lnb_config->sw_point));
            NAT_SET_BOOLEAN(env, jni_lnb_config, invertModulation, (jboolean)(lnb_config->invert));
            NAT_SET_INT(env, jni_lnb_config, polarisationMode, (jint)(lnb_config->polarisation_mode));
            NAT_CLEAR_PERSIST_OBJECT(env, jTempOscillatorFrequencyArray);
            status = OK;
        }
        return status;
    }

/* Converts a JNI_LNB_CONFIG structure to a LNB_CONFIG structure. */
STATUS
    DeSerialiseLNBConfig(NatEnv *env, LNB_CONFIG_EX* lnb_config,
        jobject jObjLNBConfig)
    {
        STATUS          status              = ERROR ;
        JNI_LNB_CONFIG_REF jni_lnb_config     = NULLVAL;
        jintArray joscillatorFrequencyArray = 0;
        jint *joscillatorFrequencyData = NULL;
        USHORT counter = 0;
        USHORT length = 0;

        jni_lnb_config = (JNI_LNB_CONFIG_REF)NAT_GET_OBJREF(env, jObjLNBConfig);
        if ((lnb_config != NULL) && (jni_lnb_config != NULLVAL))
        {
            joscillatorFrequencyArray = NAT_GET_OBJECT(env, jni_lnb_config, lnbOscillatorFrequency, "[I");
            if (joscillatorFrequencyArray != 0)
            {
                joscillatorFrequencyData = (jint*)NAT_GET_INTARRAY_ELEMENTS(env, joscillatorFrequencyArray);
            }
            if (joscillatorFrequencyData != NULL)
            {
                length = NAT_GET_ARRAY_LEN(env, NAT_GET_OBJECT(env, jni_lnb_config, lnbOscillatorFrequency, "[I"));
            }
            if(length != 0)
            {
                lnb_config->lo1  =   (USHORT)joscillatorFrequencyData[counter];
                counter++;
                length--;
            }
            if(length != 0)
            {
                 lnb_config->lo2 =   (USHORT)joscillatorFrequencyData[counter];
                counter++;
                length--;
            }
             if(length != 0)
            {
                 lnb_config->lo3 =   (USHORT)joscillatorFrequencyData[counter];
                counter++;
                length--;
            }
            lnb_config->lnb_type
                    = (USHORT)NAT_GET_INT(env, jni_lnb_config, lnbType);
            lnb_config->sw_point
                =   (USHORT)NAT_GET_INT(env, jni_lnb_config, switchPoint);
            lnb_config->invert
                =   (BOOLEAN)NAT_GET_BOOLEAN(env, jni_lnb_config, invertModulation);
            lnb_config->polarisation_mode
                =   (POLARISATION_MODES)NAT_GET_INT(env, jni_lnb_config, polarisationMode);
            lnb_config->lnb_22khz_tone = LNB_22KHZ_TONE_INVALID;

            status = OK;
        }
        return status;
    }

static STATUS
    SerialiseTerrestrialNetworkInfo(NatEnv* env, NETWORK_INFO *network_info, jobject jObjNetworkInfo)
    {
        STATUS                          status                  =   ERROR;
        JNI_NETWORK_INFO_REF jni_network_info        =   NULLVAL;
        JNI_TERRESTRIAL_NETWORK_INFO_REF jni_ter_nw_info         =   NULLVAL;

        TERRESTRIAL_NETWORK_INFO*       ter_nw_info             =   NULL;
        jintArray                       jTransMode              =   0;
        jintArray                       jTempTransMode          =   0;
        jintArray                       jConstel                =   0;
        jintArray                       jTempConstel            =   0;
        jintArray                       jCodeRateHigh           =   0;
        jintArray                       jTempCodeRateHigh       =   0;
        jintArray                       jGuardInterval          =   0;
        jintArray                       jTempGuardInterval      =   0;
        jintArray                       jBandwidth              =   0;
        jintArray                       jTempBandwidth          =   0;
        jintArray                       jHierarchy              =   0;
        jintArray                       jTempHierarchy          =   0;
        jintArray                       jCodeRateLow            =   0;
        jintArray                       jTempCodeRateLow        =   0;
        jintArray                       jOtherFreqFlag          =   0;

        if (network_info != NULL)
        {
            ter_nw_info = &network_info->network.terrestrial_network_info;

            jTransMode = JavaIntArrayFromCShortArray(env, ter_nw_info->trans_mode, EPGE_MAX_NUM_TRANS_MODE);
            jTempTransMode = NAT_SET_PERSIST_OBJECT(env, jTransMode);

            jConstel = JavaIntArrayFromCShortArray(env, ter_nw_info->constellation, EPGE_MAX_NUM_CONSTELLATION);
            jTempConstel = NAT_SET_PERSIST_OBJECT(env, jConstel);

            jCodeRateHigh = JavaIntArrayFromCShortArray(env, ter_nw_info->code_rate_high, EPGE_MAX_NUM_CODE_RATE);
            jTempCodeRateHigh = NAT_SET_PERSIST_OBJECT(env, jCodeRateHigh);

            jGuardInterval = JavaIntArrayFromCShortArray(env, ter_nw_info->guard_interval, EPGE_MAX_NUM_GUARD_INTERVAL);
            jTempGuardInterval = NAT_SET_PERSIST_OBJECT(env, jGuardInterval);

            jBandwidth = JavaIntArrayFromCShortArray(env, ter_nw_info->bandwidth, EPGE_MAX_NUM_TERRESTRIAL_PARAM);
            jTempBandwidth = NAT_SET_PERSIST_OBJECT(env, jBandwidth);

            jHierarchy = JavaIntArrayFromCShortArray(env, ter_nw_info->hierarchy, EPGE_MAX_NUM_TERRESTRIAL_PARAM);
            jTempHierarchy = NAT_SET_PERSIST_OBJECT(env, jHierarchy);

            jCodeRateLow = JavaIntArrayFromCShortArray(env, ter_nw_info->code_rate_low, EPGE_MAX_NUM_TERRESTRIAL_PARAM);
            jTempCodeRateLow = NAT_SET_PERSIST_OBJECT(env, jCodeRateLow);

            jOtherFreqFlag = JavaIntArrayFromCShortArray(env, ter_nw_info->other_freq_flag, EPGE_MAX_NUM_TERRESTRIAL_PARAM);

            /* De-refer the object pointer only after creating array as it may
               trigger heap compaction due to which pointer might get alterd */
            jni_network_info = (JNI_NETWORK_INFO_REF)NAT_GET_OBJREF(env, jObjNetworkInfo);
            if (jni_network_info != NULLVAL)
            {
#ifdef FEATURE_STANDARD_JNI
                jni_ter_nw_info = jni_network_info;
#else
                jni_ter_nw_info = &jni_network_info->nw_info.terrestrial_network_info;
#endif
                if (jni_ter_nw_info != NULLVAL)
                {
                    NAT_SET_LONG_FROM_CINT(env, jni_ter_nw_info, startFreq, ter_nw_info->start_freq);
                    NAT_SET_LONG_FROM_CINT(env, jni_ter_nw_info, endFreq, ter_nw_info->end_freq);
                    NAT_SET_LONG_FROM_CINT(env, jni_ter_nw_info, stepFreq, ter_nw_info->step_freq);

                    NAT_SET_OBJECT(env, jni_ter_nw_info, transmissionMode, "[I", jTransMode);
                    NAT_SET_OBJECT(env, jni_ter_nw_info, constellation, "[I", jConstel);
                    NAT_SET_OBJECT(env, jni_ter_nw_info, codeRateHigh, "[I", jCodeRateHigh);
                    NAT_SET_OBJECT(env, jni_ter_nw_info, guardInterval, "[I", jGuardInterval);
                    NAT_SET_OBJECT(env, jni_ter_nw_info, bandwidth, "[I", jBandwidth);
                    NAT_SET_OBJECT(env, jni_ter_nw_info, hierarchy, "[I", jHierarchy);
                    NAT_SET_OBJECT(env, jni_ter_nw_info, codeRateLow, "[I", jCodeRateLow);
                    NAT_SET_OBJECT(env, jni_ter_nw_info, otherFreqFlag, "[I", jOtherFreqFlag);

                    status = OK;
                }
            }
            NAT_CLEAR_PERSIST_OBJECT(env, jTempTransMode);
            NAT_CLEAR_PERSIST_OBJECT(env, jTempConstel);
            NAT_CLEAR_PERSIST_OBJECT(env, jTempCodeRateHigh);
            NAT_CLEAR_PERSIST_OBJECT(env, jTempGuardInterval);
            NAT_CLEAR_PERSIST_OBJECT(env, jTempBandwidth);
            NAT_CLEAR_PERSIST_OBJECT(env, jTempHierarchy);
            NAT_CLEAR_PERSIST_OBJECT(env, jTempCodeRateLow);
        }
        return status;
    }

static STATUS
    SerialiseIsdbTerrestrialNetworkInfo(NatEnv* env, NETWORK_INFO *network_info, jobject jObjNetworkInfo)
    {
        STATUS                                status               = ERROR;
        JNI_NETWORK_INFO_REF                  jni_network_info     = NULLVAL;
        JNI_ISDB_TERRESTRIAL_NETWORK_INFO_REF jni_isdb_ter_nw_info = NULLVAL;
        ISDB_TERRESTRIAL_NETWORK_INFO*        isdb_ter_nw_info     = NULL;
        jintArray                             jTransMode           = 0;
        jintArray                             jGuardInterval       = 0;
        jintArray                             jTempTransMode       = 0;

        if (network_info != NULL)
        {
            isdb_ter_nw_info = &network_info->network.isdb_terrestrial_network_info;

            jTransMode = JavaIntArrayFromCShortArray(env, isdb_ter_nw_info->trans_mode, EPGE_MAX_NUM_TRANS_MODE);
            jTempTransMode = NAT_SET_PERSIST_OBJECT(env, jTransMode);

            jGuardInterval = JavaIntArrayFromCShortArray(env, isdb_ter_nw_info->guard_interval, EPGE_MAX_NUM_GUARD_INTERVAL);

            /* De-refer the object pointer only after creating array as it may
               trigger heap compaction due to which pointer might get alterd */
            jni_network_info = (JNI_NETWORK_INFO_REF)NAT_GET_OBJREF(env, jObjNetworkInfo);
            if (jni_network_info != NULLVAL)
            {
#ifdef FEATURE_STANDARD_JNI
                jni_isdb_ter_nw_info = jni_network_info;
#else
                jni_isdb_ter_nw_info = &jni_network_info->nw_info.isdb_terrestrial_network_info;
#endif
                if (jni_isdb_ter_nw_info != NULLVAL)
                {
                    NAT_SET_LONG_FROM_CINT(env, jni_isdb_ter_nw_info, startFreq, isdb_ter_nw_info->start_freq);
                    NAT_SET_LONG_FROM_CINT(env, jni_isdb_ter_nw_info, endFreq, isdb_ter_nw_info->end_freq);
                    NAT_SET_LONG_FROM_CINT(env, jni_isdb_ter_nw_info, stepFreq, isdb_ter_nw_info->step_freq);

                    NAT_SET_OBJECT(env, jni_isdb_ter_nw_info, transmissionMode, "[I", jTransMode);
                    NAT_SET_OBJECT(env, jni_isdb_ter_nw_info, guardInterval, "[I", jGuardInterval);

                    status = OK;
                }
            }
            NAT_CLEAR_PERSIST_OBJECT(env, jTempTransMode);
        }
        return status;
    }

#ifdef FEATURE_ENABLE_THIRD_PARTY_ATSC_SCAN_SUPPORT
static STATUS
    SerialiseAtscTerrestrialNetworkInfo(NatEnv* env, NETWORK_INFO *network_info, jobject jObjNetworkInfo)
    {
        STATUS                                status               = ERROR;
        JNI_NETWORK_INFO_REF                  jni_network_info     = NULLVAL;
        JNI_ATSC_TERRESTRIAL_NETWORK_INFO_REF jni_atsc_ter_nw_info = NULLVAL;
        ATSC_TERRESTRIAL_NETWORK_INFO*        atsc_ter_nw_info     = NULL;

        if (network_info != NULL)
        {
            atsc_ter_nw_info = &network_info->network.atsc_terrestrial_network_info;

            jni_network_info = (JNI_NETWORK_INFO_REF)NAT_GET_OBJREF(env, jObjNetworkInfo);

            if (jni_network_info != NULLVAL)
            {
#ifdef FEATURE_STANDARD_JNI
                jni_atsc_ter_nw_info = jni_network_info;
#else
                jni_atsc_ter_nw_info = &jni_network_info->nw_info.atsc_ter_nw_info;
#endif
                if (jni_atsc_ter_nw_info != NULLVAL)
                {
                    NAT_SET_LONG_FROM_CINT(env, jni_atsc_ter_nw_info, startFreq, atsc_ter_nw_info->start_freq);
                    NAT_SET_LONG_FROM_CINT(env, jni_atsc_ter_nw_info, endFreq, atsc_ter_nw_info->end_freq);
                    NAT_SET_LONG_FROM_CINT(env, jni_atsc_ter_nw_info, stepFreq, atsc_ter_nw_info->step_freq);
                    NAT_SET_INT(env, jni_atsc_ter_nw_info, modulation, (jint) (atsc_ter_nw_info->modulation));

                    status = OK;
                }
            }
        }
        return status;
    }
#endif /* FEATURE_ENABLE_THIRD_PARTY_ATSC_SCAN_SUPPORT */


STATUS
    SerialiseNetworkInfo (NatEnv *env, NETWORK_INFO *network_info, jobject jObjNetworkInfo)
    {
        STATUS          status          = ERROR;

        JNI_NETWORK_INFO_REF jni_network_info   = NULLVAL;
        JNI_SATELLITE_NETWORK_INFO_REF jni_satellite_nw_info =  NULLVAL;
        JNI_PRESET_CABLE_NETWORK_INFO_REF jni_preset_cable_network_info = NULLVAL;

        jni_network_info = (JNI_NETWORK_INFO_REF)NAT_GET_OBJREF(env, jObjNetworkInfo);
        if ((jni_network_info != NULLVAL) && (network_info != NULL))
        {
            status = OK;
            NAT_SET_INT(env, jni_network_info, networkInfoType, network_info->network_info_type);
            switch(NAT_GET_INT(env, jni_network_info, networkInfoType))
            {
            case NETWORK_TYPE_SATELLITE:
                 {
#ifdef FEATURE_STANDARD_JNI
                    jni_satellite_nw_info = jni_network_info;
#else
                    jni_satellite_nw_info = &jni_network_info->nw_info.satellite_network_info;
#endif
                    SerialiseDiseqCConfig(env, &(network_info->network.satellite_network_info.diseqc_mode), NAT_GET_OBJECT(env, jni_satellite_nw_info, diseqcConfig, "Lcom/nds/core/epg/system/transportstream/DiSeqcConfigImpl;"));
                    SerialiseNetworkConfig(env, &(network_info->network.satellite_network_info.network_config), NAT_GET_OBJECT(env, jni_satellite_nw_info, networkConfig, "Lcom/nds/core/epg/system/transportstream/NetworkConfigImpl;"));
                    SerialiseLNBConfig(env, &(network_info->network.satellite_network_info.lnb_config), NAT_GET_OBJECT(env, jni_satellite_nw_info, lnbConfig, "Lcom/nds/core/epg/system/transportstream/LNBConfigImpl;"));
                    NAT_SET_INT(env, jni_satellite_nw_info, networkInfoIndex, network_info->network.satellite_network_info.info_index);
                 }
                 break;
            case NETWORK_TYPE_PRESET_CABLE:
                 {
                    SerialiseTransportStreamFromNetworkInfoObj(env, jObjNetworkInfo, &(network_info->network.preset_cable_network_info.network_config.transport_stream));
                        jni_network_info = (JNI_NETWORK_INFO_REF)NAT_GET_OBJREF(env, jObjNetworkInfo);
                    if (jni_network_info != NULL)
                    {
#ifdef FEATURE_STANDARD_JNI
                        jni_preset_cable_network_info = jni_network_info;
#else
                        jni_preset_cable_network_info = &jni_network_info->nw_info.preset_cable_network_info;
#endif
                        NAT_SET_INT(env, jni_preset_cable_network_info, networkId, (jint) (network_info->network.preset_cable_network_info.network_config.network_id));
                        NAT_SET_OBJECT(env, jni_preset_cable_network_info, transportStream, "Lcom/nds/epg/system/transportstream/TransportStream;", (jint)(network_info->network.preset_cable_network_info.network_config.num_network_ts));
                    }
                 }
                 break;

            case NETWORK_TYPE_TERRESTRIAL:
                 {
                    status = SerialiseTerrestrialNetworkInfo(env, network_info, jObjNetworkInfo);
                    break;
                 }

            case NETWORK_TYPE_ISDB_TERRESTRIAL:
                 {
                    status = SerialiseIsdbTerrestrialNetworkInfo(env, network_info, jObjNetworkInfo);
                    break;
                 }

            case NETWORK_TYPE_CABLE:
                    status = ERROR;
                    break;

#ifdef FEATURE_ENABLE_THIRD_PARTY_ATSC_SCAN_SUPPORT
            case NETWORK_TYPE_ATSC_TERRESTRIAL:
                status = SerialiseAtscTerrestrialNetworkInfo(env, network_info, jObjNetworkInfo);
                break;
#endif /* FEATURE_ENABLE_THIRD_PARTY_ATSC_SCAN_SUPPORT */

            default:
                    status = ERROR;
                    break;
            }
        }

        return status;
    }

/* This is a common function to de-serialize an array object and fill it in the
   terrestrial network information, first as per the size of the array, the
   elements will be filled and the remainig array will be filled with 0xffff as
   invalid parameter */
static void
    DeSerialiseTerrestrialInfoParameter(NatEnv* env, jintArray jArr, ULONG max_param, USHORT* ter_nw_param)
    {
        USHORT      array_len   =   0;
        jint*       jint_array  =   NULL;
        ULONG       param_index =   0;

        array_len = NAT_GET_ARRAY_LEN(env, jArr);

        jint_array = (jint*)NAT_GET_INTARRAY_ELEMENTS(env, jArr);

            if(array_len > max_param)
            {
                array_len = max_param;
            }
        if(jint_array != NULL)
        {
            for (param_index = 0; param_index < array_len; param_index++)
            {
                ter_nw_param[param_index] = (USHORT)jint_array[param_index];
            }
            NAT_RELEASE_INTARRAY_ELEMENTS(env, jArr, jint_array);
        }
            for (; param_index < max_param; param_index++)
            {
                ter_nw_param[param_index] = (USHORT)NETWORK_PARAM_INVALID;
            }
        }

static STATUS
    DeSerialiseTerrestrialNetworkInfo(NatEnv* env, JNI_NETWORK_INFO_REF jni_network_info, NETWORK_INFO *network_info)
    {
        STATUS                          status                  =   ERROR;
        JNI_TERRESTRIAL_NETWORK_INFO_REF jni_ter_nw_info         =   NULL;
        TERRESTRIAL_NETWORK_INFO*       ter_nw_info             =   NULL;

        if ((network_info != NULL) && (jni_network_info != NULLVAL))
        {
            if (NAT_GET_INT(env, jni_network_info, networkInfoType)== NETWORK_TYPE_TERRESTRIAL)
            {
#ifdef FEATURE_STANDARD_JNI
                jni_ter_nw_info = jni_network_info;
#else
                jni_ter_nw_info = &jni_network_info->nw_info.terrestrial_network_info;
#endif
                ter_nw_info = &network_info->network.terrestrial_network_info;

                if ((jni_ter_nw_info != NULLVAL) && (ter_nw_info != NULL))
                {
                    DeSerialiseTerrestrialInfoParameter(env, NAT_GET_OBJECT(env, jni_ter_nw_info, transmissionMode, "[I"), EPGE_MAX_NUM_TRANS_MODE, ter_nw_info->trans_mode);
                    DeSerialiseTerrestrialInfoParameter(env, NAT_GET_OBJECT(env, jni_ter_nw_info, constellation, "[I"), EPGE_MAX_NUM_CONSTELLATION, ter_nw_info->constellation);
                    DeSerialiseTerrestrialInfoParameter(env, NAT_GET_OBJECT(env, jni_ter_nw_info, codeRateHigh, "[I"), EPGE_MAX_NUM_CODE_RATE, ter_nw_info->code_rate_high);
                    DeSerialiseTerrestrialInfoParameter(env, NAT_GET_OBJECT(env, jni_ter_nw_info, guardInterval, "[I"), EPGE_MAX_NUM_GUARD_INTERVAL, ter_nw_info->guard_interval);
                    DeSerialiseTerrestrialInfoParameter(env, NAT_GET_OBJECT(env, jni_ter_nw_info, bandwidth, "[I"), EPGE_MAX_NUM_TERRESTRIAL_PARAM, ter_nw_info->bandwidth);
                    DeSerialiseTerrestrialInfoParameter(env, NAT_GET_OBJECT(env, jni_ter_nw_info, hierarchy, "[I"), EPGE_MAX_NUM_TERRESTRIAL_PARAM, ter_nw_info->hierarchy);
                    DeSerialiseTerrestrialInfoParameter(env, NAT_GET_OBJECT(env, jni_ter_nw_info, codeRateLow, "[I"), EPGE_MAX_NUM_TERRESTRIAL_PARAM, ter_nw_info->code_rate_low);
                    DeSerialiseTerrestrialInfoParameter(env, NAT_GET_OBJECT(env, jni_ter_nw_info, otherFreqFlag, "[I"), EPGE_MAX_NUM_TERRESTRIAL_PARAM, ter_nw_info->other_freq_flag);

                    ter_nw_info->end_freq      = NAT_GET_LONG_LO(NAT_GET_LONG(env, jni_ter_nw_info, endFreq));
                    ter_nw_info->start_freq    = NAT_GET_LONG_LO(NAT_GET_LONG(env, jni_ter_nw_info, startFreq));
                    ter_nw_info->step_freq     = NAT_GET_LONG_LO(NAT_GET_LONG(env, jni_ter_nw_info, stepFreq));

                    status = OK;
                }
            }
        }
        return status;
    }

static STATUS
    DeSerialiseIsdbTerrestrialNetworkInfo(NatEnv* env, JNI_NETWORK_INFO_REF jni_network_info, NETWORK_INFO *network_info)
    {
        STATUS                                status            = ERROR;
        JNI_ISDB_TERRESTRIAL_NETWORK_INFO_REF jni_isdbt_nw_info = NULL;
        ISDB_TERRESTRIAL_NETWORK_INFO*        isdbt_nw_info     = NULL;

        if ((network_info != NULL) && (jni_network_info != NULLVAL))
        {
            if (NAT_GET_INT(env, jni_network_info, networkInfoType)== NETWORK_TYPE_ISDB_TERRESTRIAL)
            {
#ifdef FEATURE_STANDARD_JNI
                jni_isdbt_nw_info = jni_network_info;
#else
                jni_isdbt_nw_info = &jni_network_info->nw_info.isdb_terrestrial_network_info;
#endif
                isdbt_nw_info = &network_info->network.isdb_terrestrial_network_info;

                if ((jni_isdbt_nw_info != NULLVAL) && (isdbt_nw_info != NULL))
                {
                    DeSerialiseTerrestrialInfoParameter(env, NAT_GET_OBJECT(env,jni_isdbt_nw_info, transmissionMode, "[I"), EPGE_MAX_NUM_TRANS_MODE, isdbt_nw_info->trans_mode);
                    DeSerialiseTerrestrialInfoParameter(env, NAT_GET_OBJECT(env, jni_isdbt_nw_info, guardInterval, "[I"), EPGE_MAX_NUM_GUARD_INTERVAL, isdbt_nw_info->guard_interval);
                    isdbt_nw_info->end_freq   = NAT_GET_LONG_LO(NAT_GET_LONG(env, jni_isdbt_nw_info, endFreq));
                    isdbt_nw_info->start_freq = NAT_GET_LONG_LO(NAT_GET_LONG(env, jni_isdbt_nw_info, startFreq));
                    isdbt_nw_info->step_freq  = NAT_GET_LONG_LO(NAT_GET_LONG(env, jni_isdbt_nw_info, stepFreq));
                    status = OK;
                }
            }
        }
        return status;
    }

#ifdef FEATURE_ENABLE_THIRD_PARTY_ATSC_SCAN_SUPPORT
static STATUS
    DeSerialiseAtscTerrestrialNetworkInfo(NatEnv* env, JNI_NETWORK_INFO_REF jni_network_info, NETWORK_INFO *network_info)
    {
        STATUS                                status            = ERROR;
        JNI_ATSC_TERRESTRIAL_NETWORK_INFO_REF jni_atsc_ter_nw_info = NULL;
        ATSC_TERRESTRIAL_NETWORK_INFO*        atsc_ter_nw_info     = NULL;

        if ((network_info != NULL) && (jni_network_info != NULLVAL))
        {
            if (NAT_GET_INT(env, jni_network_info, networkInfoType)== NETWORK_TYPE_ATSC_TERRESTRIAL)
            {
#ifdef FEATURE_STANDARD_JNI
                jni_atsc_ter_nw_info = jni_network_info;
#else
                jni_atsc_ter_nw_info = &jni_network_info->nw_info.atsc_ter_nw_info;
#endif
                atsc_ter_nw_info = &network_info->network.atsc_terrestrial_network_info;

                if ((jni_atsc_ter_nw_info != NULLVAL) && (atsc_ter_nw_info != NULL))
                {
                    atsc_ter_nw_info->end_freq   = NAT_GET_LONG_LO(NAT_GET_LONG(env, jni_atsc_ter_nw_info, endFreq));
                    atsc_ter_nw_info->start_freq = NAT_GET_LONG_LO(NAT_GET_LONG(env, jni_atsc_ter_nw_info, startFreq));
                    atsc_ter_nw_info->step_freq  = NAT_GET_LONG_LO(NAT_GET_LONG(env, jni_atsc_ter_nw_info, stepFreq));
                    atsc_ter_nw_info->modulation = NAT_GET_INT(env, jni_atsc_ter_nw_info, modulation);
                    status = OK;
                }
            }
        }
        return status;
    }
#endif /* FEATURE_ENABLE_THIRD_PARTY_ATSC_SCAN_SUPPORT */

static STATUS DeSerialiseIPNetworkInfo (NatEnv* env,JNI_NETWORK_INFO_REF jni_ip_network_info, NETWORK_INFO *network_info)
{
    STATUS  status = ERROR;
    IP_NETWORK_INFO *ip_network_info = NULL;
    JNI_IP_NETWORK_INFO_REF jni_ip_network_config = NULLVAL;

    if ((jni_ip_network_info != NULLVAL) && (NULL != network_info))
    {
        if (NAT_GET_INT(env, jni_ip_network_info, networkInfoType) == NETWORK_TYPE_IP)
        {
#ifdef FEATURE_STANDARD_JNI
            jni_ip_network_config = jni_ip_network_info;
#else
            jni_ip_network_config = &(jni_ip_network_info->nw_info.ip_network_info);
#endif

            ip_network_info = &(network_info->network.ip_network_info);

            if ((NULL != ip_network_info) && (NULLVAL!= jni_ip_network_config))
            {
                status = DeSerialiseTransportStream(env, NAT_GET_OBJECT(env, jni_ip_network_config, transportStream, "Lcom/nds/epg/system/transportstream/TransportStream;"),
                                &(ip_network_info->network_config.transport_stream));
            }
        }
    }
    return status;
}

static STATUS DeSerialiseCableNetworkInfo (NatEnv* env, NETWORK_INFO *cable_network_config,
    JNI_NETWORK_INFO_REF jni_network_info)
{
    STATUS  status = ERROR;
    USHORT  arr_len = 0;
    USHORT  d_index = 0;
    jlong       *temp = NULL;
    CABLE_NETWORK_INFO *cable_network_info = NULL;
    PRESET_CABLE_NETWORK_INFO *preset_cable_network_info = NULL;
    JNI_CABLE_NETWORK_INFO_REF jni_cable_network_config = NULLVAL;
    JNI_PRESET_CABLE_NETWORK_INFO_REF jni_preset_cable_network_info = NULLVAL;
    jobjectArray sym_rate = 0;
    jobjectArray nw_modulation = 0;

    if ((jni_network_info != NULLVAL) && (NULL != cable_network_config))
    {
        if (NAT_GET_INT(env, jni_network_info, networkInfoType) == NETWORK_TYPE_CABLE)
        {
#ifdef FEATURE_STANDARD_JNI
            jni_cable_network_config = jni_network_info;
#else
            jni_cable_network_config = &(jni_network_info->nw_info.cable_network_info);
#endif
            cable_network_info = &(cable_network_config->network.cable_network_info);

            sym_rate = NAT_GET_OBJECT(env, jni_cable_network_config, symRate, "[J");
            nw_modulation = NAT_GET_OBJECT(env, jni_cable_network_config, modulation, "[J");

            if ((NULL != cable_network_info) &&
                 (NULLVAL != jni_cable_network_config) &&
                 (sym_rate != 0) &&
                 (nw_modulation != 0))
            {
                arr_len = NAT_GET_ARRAY_LEN(env, sym_rate);
                temp    = (jlong*)NAT_GET_LONGARRAY_ELEMENTS(env, sym_rate);

                if (temp != NULL)
                {
                    if (arr_len > EPGE_MAX_NUM_SYM_RATE)
                    {
                        arr_len = EPGE_MAX_NUM_SYM_RATE;
                    }
                    cable_network_info->sym_rate_len = arr_len;
                    for (d_index = 0; d_index<arr_len; d_index++)
                    {
                        cable_network_info->sym_rate[d_index] = NAT_GET_LONG_LO(temp[d_index]);
                    }
                }

                arr_len = NAT_GET_ARRAY_LEN(env, nw_modulation);
                temp    = (jlong*)NAT_GET_LONGARRAY_ELEMENTS(env, nw_modulation);

                if (temp != NULL)
                {
                    if (arr_len > EPGE_MAX_NUM_MODULATION)
                    {
                        arr_len = EPGE_MAX_NUM_MODULATION;
                    }
                    cable_network_info->mod_len = arr_len;
                    for (d_index = 0; d_index<arr_len; d_index++)
                    {
                        cable_network_info->modulation[d_index] = NAT_GET_LONG_LO(temp[d_index]);
                    }
                }

                cable_network_info->end_freq      = NAT_GET_LONG_LO(NAT_GET_LONG(env, jni_cable_network_config, endFreq));
                cable_network_info->start_freq    = NAT_GET_LONG_LO(NAT_GET_LONG(env, jni_cable_network_config, startFreq));
                cable_network_info->step_freq     = NAT_GET_LONG_LO(NAT_GET_LONG(env, jni_cable_network_config, stepFreq));
                cable_network_info->FEC_outer     = (UBYTE)NAT_GET_INT(env, jni_cable_network_config, FECOuterRate);
                cable_network_info->FEC_inner     = (UBYTE)NAT_GET_INT(env, jni_cable_network_config, FECInnerRate);
                status = OK;
            }
        }
        else if (NAT_GET_INT(env, jni_network_info, networkInfoType) == NETWORK_TYPE_PRESET_CABLE)
        {
#ifdef FEATURE_STANDARD_JNI
            jni_preset_cable_network_info = jni_network_info;
#else
            jni_preset_cable_network_info = &(jni_network_info->nw_info.preset_cable_network_info);
#endif
            preset_cable_network_info = &(cable_network_config->network.preset_cable_network_info);
            if ((NULL != preset_cable_network_info) && (NULLVAL!= jni_preset_cable_network_info))
            {
                preset_cable_network_info->network_config.network_id = NAT_GET_INT(env, jni_preset_cable_network_info, networkId);
                status = DeSerialiseTransportStream(env, NAT_GET_OBJECT(env, jni_preset_cable_network_info, transportStream, "Lcom/nds/epg/system/transportstream/TransportStream;"),
                                &(preset_cable_network_info->network_config.transport_stream));

            }
        }
    }

    return status;
}

static STATUS FillSearchParameter(NatEnv* env, jobject jObjNetworkInfo, NETWORK_SEARCH_PARAM *search_param)
{
    STATUS  status = ERROR;
    JNI_NETWORK_INFO_REF jni_network_info = NULLVAL;
    JNI_NETWORK_CONFIG_REF jni_network_config = NULLVAL;
    JNI_TRANSPORT_STREAM_REF jni_transport_stream = NULLVAL;
    JNI_PRESET_CABLE_NETWORK_INFO_REF jni_preset_cable_network_info = NULLVAL;
    JNI_SATELLITE_NETWORK_INFO_REF jni_satellite_network_info = NULLVAL;
    JNI_IP_NETWORK_INFO_REF jni_ip_network_info = NULLVAL;

    jni_network_info = (JNI_NETWORK_INFO_REF)NAT_GET_OBJREF(env, jObjNetworkInfo);

    if ((jni_network_info != NULLVAL) && (search_param != NULL))
    {
        status = OK;
        switch(NAT_GET_INT(env, jni_network_info, networkInfoType))
        {
        case NETWORK_TYPE_SATELLITE:
#ifdef FEATURE_STANDARD_JNI
            jni_satellite_network_info = jni_network_info;
#else
            jni_satellite_network_info = &(jni_network_info->nw_info.satellite_network_info);
#endif
            jni_network_config = (JNI_NETWORK_CONFIG_REF) NAT_GET_OBJREF(env, NAT_GET_OBJECT(env, jni_satellite_network_info, networkConfig, "Lcom/nds/core/epg/system/transportstream/NetworkConfigImpl;"));

            if(NULLVAL != jni_network_config)
            {
                /*jni_transport_stream = (JNI_TRANSPORT_STREAM*)GET_OBJPTR(env, jni_network_config->transportStream);*/
                jni_transport_stream = (JNI_TRANSPORT_STREAM_REF)NAT_GET_OBJREF(env, NAT_GET_OBJECT(env, jni_network_config, transportStream, "Lcom/nds/epg/system/transportstream/TransportStream;"));
            }

            if(NULLVAL != jni_transport_stream)
            {
                /*search_param->start_ts_index = jni_transport_stream->tsIndex;*/
                search_param->start_ts_index = (USHORT)NAT_GET_INT(env, jni_transport_stream, tsIndex);

            }
            search_param->delivery_desc_num = (USHORT)NAT_GET_INT(env, jni_satellite_network_info, numOfTrasportStream);
            break;
        case NETWORK_TYPE_CABLE:
            search_param->start_ts_index = 0;
            break;

        case NETWORK_TYPE_PRESET_CABLE:
#ifdef FEATURE_STANDARD_JNI
            jni_preset_cable_network_info = jni_network_info;
#else
            jni_preset_cable_network_info = &(jni_network_info->nw_info.preset_cable_network_info);
#endif
            if(NULLVAL != jni_preset_cable_network_info)
            {
                jni_transport_stream = (JNI_TRANSPORT_STREAM_REF)NAT_GET_OBJREF(env, NAT_GET_OBJECT(env, jni_preset_cable_network_info, transportStream, "Lcom/nds/epg/system/transportstream/TransportStream;"));
            }
            if(NULLVAL!= jni_transport_stream)
            {
                /*search_param->start_ts_index = jni_transport_stream->tsIndex;*/
                search_param->start_ts_index = (USHORT)NAT_GET_INT(env, jni_transport_stream, tsIndex);
            }
            search_param->delivery_desc_num = (USHORT)NAT_GET_INT(env, jni_preset_cable_network_info, numOfTrasportStream);
            break;
        case NETWORK_TYPE_TERRESTRIAL:
        case NETWORK_TYPE_ISDB_TERRESTRIAL:
            search_param->start_ts_index = 0;
            break;

        case NETWORK_TYPE_IP:
#ifdef FEATURE_STANDARD_JNI
            jni_ip_network_info = jni_network_info;
#else
            jni_ip_network_info = &(jni_network_info->nw_info.ip_network_info);
#endif
            if(NULLVAL != jni_ip_network_info)
            {
                jni_transport_stream = (JNI_TRANSPORT_STREAM_REF)NAT_GET_OBJREF(env, NAT_GET_OBJECT(env, jni_ip_network_info, transportStream, "Lcom/nds/epg/system/transportstream/TransportStream;"));
            }
            search_param->delivery_desc_num = (USHORT)NAT_GET_INT(env, jni_ip_network_info, numOfTrasportStream);
            search_param->start_ts_index = 0;
            break;

        default:
            status = ERROR;
            break;
        }
    }

    return status;
}

STATUS DeSerialiseNetworkInfo (NatEnv *env, NETWORK_INFO *network_info, jobject jObjNetworkInfo)
{
    STATUS status = ERROR;
    JNI_NETWORK_INFO_REF jni_network_info = NULLVAL;
    JNI_SATELLITE_NETWORK_INFO_REF jni_satellite_info = NULLVAL;

    jni_network_info = (JNI_NETWORK_INFO_REF)NAT_GET_OBJREF(env, jObjNetworkInfo);
    if ((jni_network_info != NULLVAL) && (network_info != NULL))
    {
        network_info->network_info_type = (UBYTE)NAT_GET_INT(env, jni_network_info, networkInfoType);
        switch (network_info->network_info_type)
        {
        case NETWORK_TYPE_SATELLITE:
#ifdef FEATURE_STANDARD_JNI
            jni_satellite_info = jni_network_info;
#else
            jni_satellite_info = &jni_network_info->nw_info.satellite_network_info;
#endif
            DeSerialiseDiseqCConfig(env, &(network_info->network.satellite_network_info.diseqc_mode), NAT_GET_OBJECT(env, jni_satellite_info, diseqcConfig, "Lcom/nds/core/epg/system/transportstream/DiSeqcConfigImpl;"));
            DeSerialiseNetworkConfig(env, &(network_info->network.satellite_network_info.network_config), NAT_GET_OBJECT(env, jni_satellite_info, networkConfig, "Lcom/nds/core/epg/system/transportstream/NetworkConfigImpl;"));
            DeSerialiseLNBConfig(env, &(network_info->network.satellite_network_info.lnb_config), NAT_GET_OBJECT(env, jni_satellite_info, lnbConfig, "Lcom/nds/core/epg/system/transportstream/LNBConfigImpl;"));
            network_info->network.satellite_network_info.info_index = (USHORT)NAT_GET_INT(env, jni_satellite_info, networkInfoIndex);
            network_info->network.satellite_network_info.num_of_ts  = (USHORT)NAT_GET_INT(env, jni_satellite_info, numOfTrasportStream);
            status = OK;
            break;

        case NETWORK_TYPE_CABLE:
        case NETWORK_TYPE_PRESET_CABLE:
            status = DeSerialiseCableNetworkInfo(env, network_info, jni_network_info);
            status = OK; /* Added as part of legacy impl, remove after testing in cable projects */
            break;
        case NETWORK_TYPE_TERRESTRIAL:
            status = DeSerialiseTerrestrialNetworkInfo(env, jni_network_info, network_info);
            break;
        case NETWORK_TYPE_ISDB_TERRESTRIAL:
            status = DeSerialiseIsdbTerrestrialNetworkInfo(env, jni_network_info, network_info);
            break;

#ifdef FEATURE_ENABLE_THIRD_PARTY_ATSC_SCAN_SUPPORT
        case NETWORK_TYPE_ATSC_TERRESTRIAL:
            status = DeSerialiseAtscTerrestrialNetworkInfo(env, jni_network_info, network_info);
            break;
#endif /* FEATURE_ENABLE_THIRD_PARTY_ATSC_SCAN_SUPPORT */

        case NETWORK_TYPE_IP:
            status = DeSerialiseIPNetworkInfo(env, jni_network_info, network_info);
            break;

        default:
            status = ERROR;
            break;
        }
    }

        return status;
    }

/* CallBack and Notification registration functions */

/* Called When signal quality event needs to be notified to Java    */
static void
    NotifyJava_SignalQualityEvent(_in_ USHORT tunerID, _in_ ULONG bit_error_rate,
        _in_ UBYTE signal_strength, _in_ UBYTE signal_quality)
    {

        if ( signalQualityCallbackMeth != NULL )
        {
            CALL_VOID_METHOD_NPARAMS(gEnv, signalQualityCallbackMeth,
                           signalQualityCallbackObj,
                           0,   /* refs mask */
                           4,   /* num params */
                           (jint)tunerID,
                           (jint)bit_error_rate,
                           (jint)signal_strength,
                           (jint)signal_quality);

        }

    }

/* Called When signal quality extended event needs to be notified to Java    */
static void
    NotifyJava_SignalQualityExEvent(_in_ USHORT tunerID, _in_ ULONG bit_error_rate,
        _in_ UBYTE signal_strength, _in_ UBYTE signal_quality, _in_ USHORT carrier_noise_ratio, _in_ USHORT transport_stream_id)
    {

        if ( signalQualityExCallbackMeth != NULL )
        {
            CALL_VOID_METHOD_NPARAMS(gEnv, signalQualityExCallbackMeth,
                           signalQualityExCallbackObj,
                           0,   /* refs mask */
                           6,   /* num params */
                           (jint)tunerID,
                           (jint)bit_error_rate,
                           (jint)signal_strength,
                           (jint)signal_quality,
                           (jint)carrier_noise_ratio,
                           (jint)transport_stream_id);
        }

    }

/* Called When stream signal quality event needs to be notified to Java    */
static void
    NotifyJava_StreamSignalQualityEvent(_in_ ULONG signalSource, _in_ ULONG bit_error_rate,
        _in_ UBYTE signal_strength, _in_ UBYTE signal_quality, _in_ USHORT carrier_noise_ratio)
    {

        if ( streamSignalInformationCallbackMeth != NULL )
        {
            CALL_VOID_METHOD_NPARAMS(gEnv, streamSignalInformationCallbackMeth,
                           streamSignalInformationCallbackObj,
                           0,   /* refs mask */
                           5,   /* num params */
                           (jint)signalSource,
                           (jint)bit_error_rate,
                           (jint)signal_strength,
                           (jint)signal_quality,
                           (jint)carrier_noise_ratio);
        }

    }

/* Called When signal lock needs to be notified to Java */
static void
    NotifyJava_SignalLockEvent(_in_ USHORT tunerID, _in_ USHORT isLocked)
    {

        if ( signalLockCallbackMeth != NULL )
        {
            CALL_VOID_METHOD_NPARAMS(gEnv, signalLockCallbackMeth,
                           signalLockCallbackObj,
                           0,   /* refs mask */
                           2,   /* num params */
                           (jint)tunerID,
                           (jint)isLocked);
        }

    }

/* Called when other network serach status needs to be notified to Java */
static void
    NotifyJava_NetworkSearch(NETWORK_SEARCH_APP_RESULT* search_result)
    {
        if (NetworkScanCallbackMeth != NULL)
        {
            if(NETWORK_SEARCH_STATE_TS_SIGNAL_INFORMATION == search_result->search_status)
            {
                memcpy(&f_network_search_ts_information, &(search_result->ts_information), sizeof(NETWORK_SEARCH_TS_INFO));
            }

            CALL_VOID_METHOD_NPARAMS(gEnv, NetworkScanCallbackMeth,
                NetworkScanCallbackObj,
                0,   /* refs mask */
                8,   /* num params */
                (jint)search_result->search_status,
                (jint)search_result->search_type,
                (jint)search_result->loc->loc_type,
                (jint)search_result->loc->loc.srv_ref.service_id,
                (jint)search_result->loc->loc.srv_ref.transport_stream_id,
                (jint)search_result->loc->loc.srv_ref.original_network_id,
                (jint)search_result->max_ts,
                (jint)search_result->cur_ts);
        }
    }

#ifdef FEATURE_SWM_SUPPORT
void NotifyJava_SwmDetectionStatus(USHORT device, DEVICE_NO tuner_id, ULONG status, ULONG channel_frequency)
{
    if (f_SwmStatusCallbackMeth != NULLVAL)
    {
        CALL_VOID_METHOD_NPARAMS(gEnv, f_SwmStatusCallbackMeth,
            f_SwmStatusCallbackObj,
            0,
            4, /* num params */
            (jint) device,
            (jint) status,
            (jint) tuner_id,
            (jint) channel_frequency);
    }
}
#endif

static STATUS SerialiseIPDescriptorAddress(NatEnv *env,
    jobject jIpDescriptor, IP_DELIVERY *ip_address_desc)
{
    UBYTE                       inet4[IPv4_ADDRESS_LENGTH] = {0};
    /*IP_V6_ADDRESS             inet6                   = {{0}};*/
    JNI_IPDESCRIPTOR_ADDRESS_REF jni_ipdescriptor_add   = NULLVAL;
    jbyteArray inet_address = 0;

    jni_ipdescriptor_add = (JNI_IPDESCRIPTOR_ADDRESS_REF)NAT_GET_OBJREF(env, jIpDescriptor);
    if(jni_ipdescriptor_add != NULLVAL)
    {
        if (ip_address_desc->address.ip_address.type == IPV4_ADDRESS_TYPE)
        {
            inet4[0] = (UBYTE)((ip_address_desc->address.ip_address.address.IPv4_Address) & 0x000000FF);
            inet4[1] = (UBYTE)(((ip_address_desc->address.ip_address.address.IPv4_Address) & 0x0000FF00) >> 8);
            inet4[2] = (UBYTE)(((ip_address_desc->address.ip_address.address.IPv4_Address) & 0x00FF0000) >> 16);
            inet4[3] = (UBYTE)(((ip_address_desc->address.ip_address.address.IPv4_Address) & 0xFF000000) >> 24);

            inet_address = JavaByteArrayFromCDataArray(env, inet4, IPv4_ADDRESS_LENGTH);

            jni_ipdescriptor_add = (JNI_IPDESCRIPTOR_ADDRESS_REF)NAT_GET_OBJREF(env, jIpDescriptor);
            if(jni_ipdescriptor_add != NULLVAL)
            {
                NAT_SET_OBJECT(env, jni_ipdescriptor_add, inetAddress, "[B", inet_address);
            }
        }
        else if (ip_address_desc->address.ip_address.type == IPV6_ADDRESS_TYPE)
        {
            /* TODO: we need to provide IPV6 also*/
            /*memcpy(&inet6, &(ip_address_desc->dest_ip_info.address_type.ip_v6_address), sizeof(IP_V6_ADDRESS));
            jni_ipdescriptor_add->jInetAddressDestination = JavaByteArrayFromCByteArray(env, inet6.ip_address);*/
        }

        NAT_SET_INT(env, jni_ipdescriptor_add, port, ip_address_desc->port);
        NAT_SET_INT(env, jni_ipdescriptor_add, addProtocol, ip_address_desc->address.ip_address.type);

        return OK;
    }
    else
    {
        return ERROR;
    }
}

static STATUS DeSerialiseIPDescriptorAddress(NatEnv *env,
    JNI_IPDESCRIPTOR_ADDRESS_REF jni_ipdescriptor_add, IP_DELIVERY *ip_address_desc)
{
    UBYTE       cPtr[IPv4_ADDRESS_LENGTH]   = {0};
    USHORT      str_len = 0;

    str_len = (USHORT)NAT_GET_STRING_LEN(env, NAT_GET_OBJECT(env, jni_ipdescriptor_add, inetAddress, "[B"));

    if(NAT_GET_INT(env, jni_ipdescriptor_add, addProtocol) == IPV4_ADDRESS_TYPE)
    {
        JavaByteArrayToCUBYTEArray(env, NAT_GET_OBJECT(env, jni_ipdescriptor_add, inetAddress, "[B"), cPtr, IPv4_ADDRESS_LENGTH);
        ip_address_desc->address.ip_address.address.IPv4_Address  = cPtr[0] | (cPtr[1] << 8) | (cPtr[2] << 16) | (cPtr[3] << 24);
    }
    else if(NAT_GET_INT(env, jni_ipdescriptor_add, addProtocol) == IPV6_ADDRESS_TYPE)
    {
        /* TODO: we need to provide IPV6 also*/
        /*cPtr = &(ip_address_desc->dest_ip_info.address_type.ip_v6_address.ip_address[0]);*/
    }


    ip_address_desc->address.ip_address.type = (USHORT)NAT_GET_INT(env, jni_ipdescriptor_add, addProtocol);
    ip_address_desc->port = (USHORT)NAT_GET_INT(env, jni_ipdescriptor_add, port);
    return OK;
}

static STATUS
    SerialiseIPDescriptorName(NatEnv *env, jobject jIpDescriptor,
		IP_DELIVERY* ip_delivery_desc)
{
    UBYTE			*host_name 	= NULL	;
    USHORT			str_len 	= 0		;
    JNI_IPDESCRIPTOR_NAME_REF       jni_ipdescriptor_name  = NULLVAL;
    jbyteArray jbytearr_host_name = 0;



        host_name = (UBYTE *)&(ip_delivery_desc->address.host_name[0]);

        APIStrLen(host_name, &str_len);

    if(str_len >= (USHORT)MAX_HOST_NAME_LENGTH)
    {
        ip_delivery_desc->address.host_name[MAX_HOST_NAME_LENGTH-1] = 0x00;
    }

    jbytearr_host_name = JavaByteArrayFromCByteArray(env, ip_delivery_desc->address.host_name);

    jni_ipdescriptor_name = (JNI_IPDESCRIPTOR_NAME_REF)NAT_GET_OBJREF(env, jIpDescriptor);
    if(jni_ipdescriptor_name != NULLVAL)
    {
        NAT_SET_OBJECT(env, jni_ipdescriptor_name, hostName, "[B", jbytearr_host_name);
        NAT_SET_INT(env, jni_ipdescriptor_name, portNumber, ip_delivery_desc->port);

        return OK;
    }
    else
    {
        return ERROR;
    }
}

static STATUS
    DeSerialiseIPDescriptorName(NatEnv *env, JNI_IPDESCRIPTOR_NAME_REF jni_ipdescriptor_name,
		IP_DELIVERY* ip_delivery_desc)
	{
		UBYTE 			*cPtr	= NULL;

		cPtr = &(ip_delivery_desc->address.host_name[0]);
        JavaByteArrayToCUBYTEArray(env, NAT_GET_OBJECT(env, jni_ipdescriptor_name, hostName, "[B"), cPtr, MAX_HOST_NAME_LENGTH);

        ip_delivery_desc->port = (USHORT)NAT_GET_INT(env, jni_ipdescriptor_name, portNumber);

		return OK;
	}

static jint GetActiveDeliveryTagInJNIFormat(void)
{
    jint            jTsType         =   JNI_ERROR;
    STATUS          status          =   ERROR;
    DELIVERY_DESC   del_desc        =   {0};

    status = ENGAPITransportStreamGetActiveDeliveryDescriptor(&del_desc);
    if (status == OK)
    {
        switch (del_desc.tag)
        {
            case SATELLITE_DELIVERY_TAG:
                jTsType = JNI_SATELLITE_TRANSPONDER;
                break;

            case CABLE_DELIVERY_TAG:
                jTsType = JNI_CABLE_TRANSPONDER;
                break;

            case IP_DELIVERY_TAG:
                jTsType = JNI_IP_TRANSPONDER;
                break;

            case TERRESTRIAL_DELIVERY_TAG:
                jTsType = JNI_TERRESTRIAL_TRANSPONDER;
                break;

            case T2_TERRESTRIAL_DELIVERY_TAG:
                jTsType = JNI_TERRESTRIAL2_TRANSPONDER;
                break;

#ifdef FEATURE_ENABLE_THIRD_PARTY_ATSC_SCAN_SUPPORT
            case ATSC_TERRESTRIAL_DELIVERY_TAG:
                jTsType = JNI_ATSC_TERRESTRIAL_TRANSPONDER;
                break;
#endif /* FEATURE_ENABLE_THIRD_PARTY_ATSC_SCAN_SUPPORT */

            default:
                break;
        }
    }

    return jTsType;
}

static STATUS GetIpDescInfo(NatEnv *env, jobject jAddrProtocol, jobject jAddrType, DELIVERY_DESC del_desc)
    {
        NAT_INT_OBJREF jni_addrProtocol = NULLVAL;
        NAT_INT_OBJREF jni_addrType = NULLVAL;
        STATUS status = ERROR;

        if (del_desc.tag == IP_DELIVERY_TAG)
        {
            jni_addrProtocol = (NAT_INT_OBJREF)NAT_GET_OBJREF(env, jAddrProtocol);
            jni_addrType = (NAT_INT_OBJREF)NAT_GET_OBJREF(env, jAddrType);

            if ((jni_addrProtocol != NULLVAL) && (jni_addrType != NULLVAL))
            {
                status = OK;
                NAT_SET_INT(env, jni_addrProtocol, value, del_desc.network.ip.address.ip_address.type);
                NAT_SET_INT(env, jni_addrType, value, del_desc.network.ip.address_type);
            }
        }

        return status;
    }

static STATUS DeSerialiseNetworkSearchFilter(NatEnv *env, jobject jNwFilter,
    NETWORK_SEARCH_PARAM *search_param)
{
    STATUS status = ERROR;
    JNI_NETWORK_SEARCH_FILTER_REF  jni_nw_srch_filter = NULLVAL;
    jint *jint_array = NULL;
    USHORT ts_source_idx = 0;
    USHORT length = 0;

    jni_nw_srch_filter = (JNI_NETWORK_SEARCH_FILTER_REF)NAT_GET_OBJREF(env, jNwFilter);
    if (jni_nw_srch_filter != NULLVAL)
    {
        search_param->scan_type = NAT_GET_INT(env, jni_nw_srch_filter, searchType);
        search_param->scan_mode = NAT_GET_INT(env, jni_nw_srch_filter, searchMode);
        search_param->network_info_type = NAT_GET_INT(env, jni_nw_srch_filter, networkType);
        search_param->search_type = NAT_GET_INT(env, jni_nw_srch_filter, scanType);
        search_param->home_network_index = NAT_GET_INT(env, jni_nw_srch_filter, homeNetworkEntryPointIndex);
        search_param->stop_scan_on_ts_found = (BOOLEAN)NAT_GET_INT(env, jni_nw_srch_filter, stopScanOnTSFound);
        search_param->isSignalMonitorReq = (BOOLEAN)NAT_GET_INT(env, jni_nw_srch_filter, signalMonitoringRequired);
        if (NAT_GET_OBJECT(env, jni_nw_srch_filter, tsSources, "[I")!= 0)
        {
            jint_array = (jint *)NAT_GET_INTARRAY_ELEMENTS(env, NAT_GET_OBJECT(env, jni_nw_srch_filter, tsSources, "[I"));
            length = NAT_GET_ARRAY_LEN(env, NAT_GET_OBJECT(env, jni_nw_srch_filter, tsSources, "[I"));
            if (jint_array != NULL)
            {
                while (ts_source_idx < length)
                {
                    search_param->ts_sources[ts_source_idx] = jint_array[ts_source_idx];
                    ts_source_idx++;
                }

		NAT_RELEASE_INTARRAY_ELEMENTS(env, NAT_GET_OBJECT(env, jni_nw_srch_filter, tsSources, "[I"), jint_array);
            }
        }
        else
        {
            search_param->ts_sources[ts_source_idx] = TS_SOURCE_APPLICATION;
            ts_source_idx++;
        }


        /*Fill the reamaining unused TS sources in the array as invalid*/
        while (ts_source_idx < TS_SOURCE_MAX)
        {
            search_param->ts_sources[ts_source_idx] = TS_SOURCE_INVALID;
            ts_source_idx++;
        }
        status = OK;
    }

    return status;
}

/*Converts a JNI string to  structure to a COUNTRY_CODE structure.*/
static STATUS DeSerialiseCountryCode(void *env, COUNTRY_CODE* country_code,
    jstring jCountry)
{
    STATUS status = ERROR ;
    UBYTE country[COUNTRY_CODE_MAX_LENGTH+1] = {0};

    if (country_code != NULL)
    {
        JavaStringToCUBYTEArray(env, jCountry, (UBYTE *)country, COUNTRY_CODE_MAX_LENGTH);

        country_code->country[0] = country[0];
        country_code->country[1] = country[1];
        country_code->country[2] = country[2];
        status =OK;
    }
    return status;
}

/* Called by platform code on shutdown */
void
    com_nds_core_epg_setup_shutdown( void )
    {
         signalLockCallbackMeth = NULLVAL;
         signalLockCallbackObj  = 0;

         ENGAPITransportStreamShutdownSignalLockHandler();

         ENGAPITransportStreamRegisterSignalQualityHandler(NULL);
         signalQualityCallbackMeth = NULLVAL;
         signalQualityCallbackObj  = 0;

         ENGAPITransportStreamRegisterSignalQualityExHandler(NULL);
         signalQualityExCallbackMeth = NULLVAL;
         signalQualityExCallbackObj  = 0;

         ENGAPITransportStreamRegisterSignalInformationMonitoringHandler(NULL);
         streamSignalInformationCallbackMeth = NULLVAL;
         streamSignalInformationCallbackObj  = 0;
#ifdef FEATURE_SWM_SUPPORT
         SwmDetectionStatusCbShutdown();
#endif
         gEnv = NULL;
    }

/* JNI functions */

/*  Function for registering the callback for signal locking    */
NATEXPORT void NATCALL NATTRANSPORTSTREAM_natSetSignalLockCallback(NatEnv *env, jclass thisClass , jbyte jTunerID, jobject jSignalLockHandler)
    {
        i16 firstMethodIndx = 0;
        NAT_CLASSREF clsp       = NULLVAL;
        BOOLEAN monitor_status = FALSE;

        if (((env == NULL) || (jSignalLockHandler == 0)))
        {
            ENGAPITransportStreamRegisterSignalLockHandler((USHORT) jTunerID, NULL);
			monitor_status = ENGAPITransportStreamIsAnyTunerMonitorSignalLock( );
			if(monitor_status != TRUE)
            {
                if (signalLockCallbackObj)
                {
                    NAT_CLEAR_PERSIST_OBJECT(env, signalLockCallbackObj);
                    signalLockCallbackObj  = 0;
                }
                signalLockCallbackMeth = NULLVAL;
            }
        }
        else
        {
            clsp = NAT_GET_OBJCLASSREF(env, jSignalLockHandler);
			if(clsp != NULLVAL)
			{
	            signalLockCallbackObj       = jSignalLockHandler;
#ifndef FEATURE_STANDARD_JNI
	            firstMethodIndx = clsp->first_method_index;
#endif
	            signalLockCallbackMeth = NAT_GET_METHOD(env, clsp, firstMethodIndx, "signalLockEvent", "(II)V");
	            signalLockCallbackObj = NAT_SET_PERSIST_OBJECT(env, signalLockCallbackObj);
	            gEnv =env;
	            ENGAPITransportStreamRegisterSignalLockHandler((USHORT) jTunerID, NotifyJava_SignalLockEvent);
			}
			else
			{
				EPGE_DBG(("NATTRANSPORTSTREAM_natSetSignalLockCallback: Failed to set the call back"));
			}
        }

    }

/*  Function for registering the callback signal strength   */
NATEXPORT jint NATCALL NATTRANSPORTSTREAM_natSetSignalQualityCallback(NatEnv *env, jclass thisClass , jobject jSignalQualityHandler)
    {
        STATUS status = ERROR;
        NAT_CLASSREF clsp       = NULLVAL;
        i16 firstMethodIndx = 0;

        if ((env == NULL) || (jSignalQualityHandler == 0))
        {
            status = ENGAPITransportStreamRegisterSignalQualityHandler(NULL);
            if (signalQualityCallbackObj)
            {
                NAT_CLEAR_PERSIST_OBJECT(env, signalQualityCallbackObj);
                signalQualityCallbackObj  = 0;
            }
            signalQualityCallbackMeth = NULLVAL;

        }
        else
        {
            clsp = NAT_GET_OBJCLASSREF(env, jSignalQualityHandler);
			if(clsp != NULLVAL)
			{
	            signalQualityCallbackObj    = jSignalQualityHandler;
#ifndef FEATURE_STANDARD_JNI
	            firstMethodIndx = clsp->first_method_index;
#endif
	            signalQualityCallbackMeth = NAT_GET_METHOD(env, clsp, firstMethodIndx, "SignalStrengthHandlerEvent", "(IIII)V");
	            signalQualityCallbackObj = NAT_SET_PERSIST_OBJECT(env, signalQualityCallbackObj);
	            gEnv=env;
	            status = ENGAPITransportStreamRegisterSignalQualityHandler(NotifyJava_SignalQualityEvent);
			}
			else
			{
				EPGE_DBG(("NATTRANSPORTSTREAM_natSetSignalQualityCallback: Failed to set the call back"));;
			}
        }
        return status;
    }

/*  Function for registering the signal strength extended event callback  */
NATEXPORT jint NATCALL NATTRANSPORTSTREAM_natSetSignalQualityExCallback(NatEnv *env, jclass thisClass , jobject jSignalQualityHandler)
    {
        STATUS status = ERROR;
        NAT_CLASSREF clsp       = NULLVAL;
        i16 firstMethodIndx = 0;

        if ((env == NULL) || (jSignalQualityHandler == 0))
        {
            status = ENGAPITransportStreamRegisterSignalQualityExHandler(NULL);
            if (signalQualityExCallbackObj)
            {
                NAT_CLEAR_PERSIST_OBJECT(env, signalQualityExCallbackObj);
                signalQualityExCallbackObj  = 0;
            }
            signalQualityExCallbackMeth = NULLVAL;
        }
        else
        {
            clsp = NAT_GET_OBJCLASSREF(env, jSignalQualityHandler);
			if(clsp != NULLVAL)
			{
	            signalQualityExCallbackObj    = jSignalQualityHandler;
#ifndef FEATURE_STANDARD_JNI
	            firstMethodIndx = clsp->first_method_index;
#endif
	            signalQualityExCallbackMeth = NAT_GET_METHOD(env, clsp, firstMethodIndx, "SignalStrengthExHandlerEvent", "(IIIII)V");
	            signalQualityExCallbackObj = NAT_SET_PERSIST_OBJECT(env, signalQualityExCallbackObj);
	            gEnv=env;
	            status = ENGAPITransportStreamRegisterSignalQualityExHandler(NotifyJava_SignalQualityExEvent);
			}
			else
			{
				EPGE_DBG(("NATTRANSPORTSTREAM_natSetSignalQualityExCallback: Failed toe set "));
			}
        }
        return status;
    }

/*  Function for registering the Stream signal strength event callback  */
NATEXPORT jint NATCALL NATTRANSPORTSTREAM_natSetSignalInformationCallback(NatEnv *env, jclass thisClass ,jobject jSignalQualityHandler)
    {
        STATUS status = ERROR;
        NAT_CLASSREF clsp       = NULLVAL;
        i16 firstMethodIndx = 0;

        if ((env == NULL) || (jSignalQualityHandler == 0))
        {
            status = ENGAPITransportStreamRegisterSignalInformationMonitoringHandler(NULL);
            if (streamSignalInformationCallbackObj)
            {
                NAT_CLEAR_PERSIST_OBJECT(env, streamSignalInformationCallbackObj);
                streamSignalInformationCallbackObj  = 0;
            }
            streamSignalInformationCallbackMeth = NULLVAL;

        }
        else
        {
            clsp = NAT_GET_OBJCLASSREF(env, jSignalQualityHandler);
			if(clsp != NULLVAL)
			{
	            streamSignalInformationCallbackObj      = jSignalQualityHandler;
#ifndef FEATURE_STANDARD_JNI
	            firstMethodIndx = clsp->first_method_index;
#endif
	            streamSignalInformationCallbackMeth = NAT_GET_METHOD(env, clsp, firstMethodIndx, "signalInformationHandlerEvent", "(IIIIII)V");
	            streamSignalInformationCallbackObj = NAT_SET_PERSIST_OBJECT(env, streamSignalInformationCallbackObj);
	            gEnv =env;
	            status = ENGAPITransportStreamRegisterSignalInformationMonitoringHandler(NotifyJava_StreamSignalQualityEvent);
			}
			else
			{
				EPGE_DBG(("NATTRANSPORTSTREAM_natSetSignalInformationCallback: Failed to set Call back"));
			}
        }
        return status;
    }

NATEXPORT jint NATCALL NATTRANSPORTSTREAM_natSetNetworkScanCallback(NatEnv *env,
    jclass thisClass, jobject jNetworkScamHandler)
{
    i16 firstMethodIndx = 0;
    if (jNetworkScamHandler == 0)
    {
        NetworkScanCallbackMeth = NULLVAL;
        NetworkScanCallbackObj  = 0;
        ENGAPINetworkSearchRegisterSearchHandler(NULL);
    }
    else
    {
        NAT_CLASSREF clsp = NAT_GET_OBJCLASSREF(env, jNetworkScamHandler);
        if(clsp != NULLVAL)
        {
            NetworkScanCallbackObj = jNetworkScamHandler;
#ifndef FEATURE_STANDARD_JNI
            firstMethodIndx = clsp->first_method_index;
#endif
            NetworkScanCallbackMeth = NAT_GET_METHOD(env, clsp, firstMethodIndx, "notifyServiceSearchStatus", "(IIIIIIII)V");
            gEnv = env;

            /* Initialising all global variables to default values here */
            memset(&f_network_search_ts_information,0,sizeof(SIGNAL_INFORMATION_EVENT));
            f_network_search_ts_information.lock_status = TUNER_NOT_LOCKED;

            ENGAPINetworkSearchRegisterSearchHandler(NotifyJava_NetworkSearch);
        }
        else
        {
            EPGE_DBG(("NATTRANSPORTSTREAM_natSetNetworkScanCallback: Failed to set the call back"));
        }
    }
    return JNI_OK;
}

/* Get TransportStreamList Size */
NATEXPORT jint NATCALL NATTRANSPORTSTREAM_natGetClientNetworkTransportStreamListSize(NatEnv *env, jclass thisClass, jint jNetworkId )
    {
        jint                retval      = JNI_ERROR     ;
        STATUS              status      = ERROR         ;
        CLIENT_NETWORK_INFO data        = {{0}}           ;

        status = ENGAPIOnSimGetClientNetworkInfo((USHORT)jNetworkId, &data);
        if(status == OK)
        {
            retval = (jint)(data.num_transponder);
        }

        return retval;
    }

/* Gets the transport stream type, SATELLITE or CABLE BOX */
NATEXPORT jint NATCALL NATTRANSPORTSTREAM_natGetClientNetworkDeliveryDescriptorType(NatEnv *env, jclass thisClass, jint jNetworkId, jint jTsIndex)
    {
        jint                retValue    = JNI_ERROR     ;
        STATUS              status      = ERROR         ;
        CLIENT_NETWORK_INFO data        = {{0}}           ;

        status = ENGAPIOnSimGetClientNetworkInfo((USHORT)jNetworkId, &data);
        if(status == OK)
        {
            retValue = (jint)(data.ts_list[jTsIndex].ts_delivery_descriptor.tag);
        }

        return retValue;
    }

NATEXPORT jint NATCALL NATTRANSPORTSTREAM_natGetClientNetworkDeliveryDescriptorTypeEx(NatEnv *env, jclass thisClass, jint jNetworkId, jint jTsIndex)
    {
        return NATTRANSPORTSTREAM_natGetClientNetworkDeliveryDescriptorType(env, 0, jNetworkId, jTsIndex);
    }

/* Gets the delivery Descriptor at the given index from the NVRAM Persistent store*/
NATEXPORT jint NATCALL NATTRANSPORTSTREAM_natGetClientNetworkDeliveryDescriptor(NatEnv *env, jclass thisClass, jint jNetworkId, jint jTsIndex,
        jobject jObjDeliverDescriptor)
    {
        jint                retval      = JNI_ERROR     ;
        STATUS              status      = ERROR         ;
        CLIENT_NETWORK_INFO data        = {{0}}           ;

        DELIVERY_DESC       *dd         = NULL;

        if(jObjDeliverDescriptor != 0)
        {
            status = ENGAPIOnSimGetClientNetworkInfo((USHORT)jNetworkId, &data);
        }

        if(status == OK)
        {
            dd = &(data.ts_list[jTsIndex].ts_delivery_descriptor);
            switch(dd->tag)
            {
                case JNI_SATELLITE_TRANSPONDER:
                    status = SerialiseSatelliteDelivery(env, jObjDeliverDescriptor, &(dd->network.satellite));
                    break;
            }
        }

        if( status == OK)
        {
            retval = JNI_OK;
        }

        return retval;
    }

/* Gets the TransportStream Object from the NVRAM Persistent storage */
NATEXPORT jint NATCALL NATTRANSPORTSTREAM_natGetClientNetworkTransportStream(NatEnv *env, jclass thisClass ,jint jNetworkId,
        jint jTsIndex, jobject jObjTransportStream)
    {
        jint                retval      = JNI_ERROR     ;
        STATUS              status      = ERROR         ;
        CLIENT_NETWORK_INFO data        = {{0}}           ;


        TRANSPORT_STREAM        *ts         = NULL;

        if(jObjTransportStream != 0)
        {
            status = ENGAPIOnSimGetClientNetworkInfo((USHORT)jNetworkId, &data);
        }

        if(status == OK)
        {
            ts = &(data.ts_list[jTsIndex]);
            status = SerialiseTransportStreamFromTSobj(env, jObjTransportStream, ts);
        }

        if( status == OK)
        {
            retval = JNI_OK;
        }

        return retval;
    }

/* Gets the lock status of the given tuner to the given TransportStreamObject */
NATEXPORT jint NATCALL NATTRANSPORTSTREAM_natGetTunerStatus(NatEnv *env, jclass thisClass , jbyte jTunerID)
    {
        STATUS          status          =   ERROR;
        jint            return_status   =   (jint)TUNING_STATUS_NOT_AVAILABLE;
        TUNING_STATUS   tuning_status   =   TUNING_STATUS_NOT_AVAILABLE;

        status = ENGAPITransportStreamGetTuningStatus((DEVICE_NO) jTunerID, &tuning_status);

        if(status == OK)
        {
            return_status = (jint)tuning_status;
        }

        return return_status;
    }

/* Gets the current lock status to the given TransportStreamObject */
NATEXPORT jint NATCALL NATTRANSPORTSTREAM_natGetCurrentTunerStatus(NatEnv *env, jclass thisClass)
    {
        STATUS          status          =   ERROR;
        jint            return_status   =   (jint)TUNING_STATUS_NOT_AVAILABLE;
        TUNING_STATUS   tuning_status   =   TUNING_STATUS_NOT_AVAILABLE;

        status = ENGAPITransportStreamGetCurrentTuningStatus((DEVICE_NO) (TUNER_0), &tuning_status);

        if(status == OK)
        {
            return_status = (jint)tuning_status;
        }

        return return_status;
    }

/* Tunes the given tuner to the given transportStream Object */
NATEXPORT jint NATCALL NATTRANSPORTSTREAM_natTuneToTransportStream(NatEnv *env, jclass thisClass , jbyte jTunerID, jobject jObjTransportStream)
    {
        jint                    jRet                    = JNI_ERROR     ;
        STATUS                  status                  = ERROR         ;
        TRANSPORT_STREAM        transport_stream        = {{0}}           ;

        if(jObjTransportStream != 0)
        {
            status = DeSerialiseTransportStream (env, jObjTransportStream, &transport_stream);
        }

        if (status == OK)
        {
            status = ENGAPITransportStreamTuneToTransportStream((USHORT) jTunerID, &transport_stream);
        }

        if(status == OK)
        {
            jRet = JNI_OK;
        }
        else if((status == ILLEGAL_PARAMETER) ||(status == ILLEGAL_FEATURE))
        {
            jRet = JNI_PARAM_ERROR;
        }
        else
        {
            jRet = JNI_ERROR;
        }

       return jRet;
    }

#ifdef FEATURE_HYBRID_SINGLE_BOQUET_WITH_MULTICAST
NATEXPORT jint NATCALL NATTRANSPORTSTREAM_natRegisterSecondaryTransportStream(NatEnv *env, jclass thisClass , jobject jObjTransportStream)
    {
        jint                    jRet                    = JNI_ERROR;
        STATUS                  status                  = ERROR;
        TRANSPORT_STREAM        transport_stream        = {{0}};

        if(jObjTransportStream != 0)
        {
            status = DeSerialiseTransportStream (env, jObjTransportStream, &transport_stream);
        }

        if (status == OK)
        {
            status = ENGAPITransportStreamRegisterSecondaryTransportStream(&transport_stream);
        }

        if(status == OK)
        {
            jRet = JNI_OK;
        }

       return jRet;
    }
#endif /* FEATURE_HYBRID_SINGLE_BOQUET_WITH_MULTICAST */

NATEXPORT jint NATCALL NATTRANSPORTSTREAM_natTuneToLNBConfig(NatEnv *env, jclass thisClass , jbyte jTunerID, jobject jObjLnbConfig)
    {
        jint        jRet                = JNI_ERROR     ;
        STATUS      status              = ERROR         ;
        LNB_CONFIG_EX lnb_config          = {0}           ;

        if(jObjLnbConfig != 0)
        {
            status = DeSerialiseLNBConfig(env, &lnb_config, jObjLnbConfig);
            if(status == OK)
            {
                status = ENGAPITransportStreamTuneToLNBConfig((USHORT) jTunerID, &lnb_config);
            }
        }

        if(status == OK)
        {
            jRet = JNI_OK;
        }

        return jRet;
    }
NATEXPORT jint NATCALL NATTRANSPORTSTREAM_natTuneToDiSeqcConfig(NatEnv *env, jclass thisClass , jbyte jTunerID, jobject jObjDiSeqcConfig)
    {
        jint        jRet                = JNI_ERROR     ;
        STATUS      status              = ERROR         ;
        DISEQC_MODE diseqc_config       = DISEQC_MODE_A           ;

        if(jObjDiSeqcConfig != 0)
        {
            status = DeSerialiseDiseqCConfig(env, &diseqc_config, jObjDiSeqcConfig);
            if(status == OK)
            {
                status = ENGAPITransportStreamTuneToDiSeqcConfig((USHORT) jTunerID, &diseqc_config);
            }
        }

        if(status == OK)
        {
            jRet = JNI_OK;
        }

        return jRet;
    }
NATEXPORT jint NATCALL NATTRANSPORTSTREAM_natTuneToNetworkInfo(NatEnv *env, jclass thisClass , jbyte jTunerID, jobject jObjNetworkInfo)
    {
        jint jRet = JNI_ERROR;
        STATUS status = ERROR;
        NETWORK_INFO network_info = {0, {{{{{0}}}}}};

        if(jObjNetworkInfo != 0)
        {
            status = DeSerialiseNetworkInfo(env, &network_info, jObjNetworkInfo);
            if(status == OK)
            {
                status = ENGAPITransportStreamTuneToNetworkInfo((USHORT) jTunerID, &network_info);
            }
        }

        if(status == OK)
        {
            jRet = JNI_OK;
        }

        return jRet;
    }

/* Enable or disable signal quality monitoring */
NATEXPORT jint NATCALL NATTRANSPORTSTREAM_natEnableSignalQualityMonitoring(NatEnv *env, jclass thisClass , jbyte jTunerID, jboolean jEnable)
    {
        STATUS  status      = ERROR;
        jint    retval      = JNI_ERROR;
        BOOLEAN isMonitored = FALSE;
        BOOLEAN isEnabled   = FALSE;

        status = ENGAPITransportStreamIsSignalQualityMonitored((USHORT) jTunerID, &isMonitored);

        if(status == OK)
        {
            isEnabled = (BOOLEAN)jEnable;
            if(isMonitored != isEnabled)
            {
                status = ENGAPITransportStreamEnableSignalQualityMonitoring((USHORT) jTunerID,
                                                                        (BOOLEAN) jEnable);
            }
        }

        if(status == OK)
        {
            retval  = JNI_OK;
        }

        return retval;
    }

/* Enable or disable signal quality extended event monitoring */
NATEXPORT jint NATCALL NATTRANSPORTSTREAM_natEnableSignalQualityExMonitoring(NatEnv *env, jclass thisClass , jbyte jTunerID, jboolean jEnable)
    {
        STATUS  status      = ERROR;
        jint    retval      = JNI_ERROR;
        BOOLEAN isMonitored = FALSE;
        BOOLEAN isEnabled   = FALSE;

        status = ENGAPITransportStreamIsSignalQualityExMonitored((USHORT) jTunerID, &isMonitored);

        if(status == OK)
        {
            isEnabled = (BOOLEAN)jEnable;
            if(isMonitored != isEnabled)
            {
                status = ENGAPITransportStreamEnableSignalQualityExMonitoring((USHORT) jTunerID,
                                                                        (BOOLEAN) jEnable);
            }
        }

        if(status == OK)
        {
            retval  = JNI_OK;
        }

        return retval;
    }

/* Enable or disable Stream signal quality extended event monitoring */
NATEXPORT jint NATCALL NATTRANSPORTSTREAM_natCheckSignalSourceMask(NatEnv *env, jclass thisClass , jint jSignalSourceMask)
    {
        STATUS  status      = ERROR;
        jint    retval      = JNI_ERROR;

        status = ENGAPITransportStreamCheckSignalSourceMask((ULONG)jSignalSourceMask);
        if(status == OK)
        {
            retval  = JNI_OK;
        }

        return retval;
    }


NATEXPORT jint NATCALL NATTRANSPORTSTREAM_natEnableSignalInformationMonitoring(NatEnv *env,
    jclass thisClass , jint jSignalSource, jint jSignalMonType, jobject jSignalMonParam)
{
    STATUS status = ERROR;
    SIGNAL_MONITOR_PARAM signal_mon_param = {SIGNAL_MONITOR_TYPE_NONE};

    if (env != NULL)
    {
        if(jSignalMonType == SIGNAL_MONITOR_TYPE_NONE)
        {
            status = OK;
        }
        else if((jSignalMonParam != 0) && (jSignalMonType == SIGNAL_MONITOR_TYPE_LOCATOR))
        {
            signal_mon_param.signal_monitor_type = SIGNAL_MONITOR_TYPE_LOCATOR;

            status = NATLOCATOR_DeSerialiseLocatorToEngineLocator(env, jSignalMonParam,
                &signal_mon_param.signal_monitor_param.locator);
        }
    }

    if (status == OK)
    {
        status = ENGAPITransportStreamEnableSignalInformationMonitoring((ULONG)jSignalSource,
            &signal_mon_param);
    }

    return (status == OK) ? JNI_OK : JNI_ERROR;
}

NATEXPORT jint NATCALL NATTRANSPORTSTREAM_natDisableSignalInformationMonitoring(NatEnv *env, jclass thisClass , jint jSignalSource)
{
    STATUS  status      = ERROR;

    if (env != NULL)
    {
        status = ENGAPITransportStreamDisableSignalInformationMonitoring((ULONG)jSignalSource);
    }

    return (status == OK) ? JNI_OK : JNI_ERROR;
}

NATEXPORT jint NATCALL NATTRANSPORTSTREAM_natGetClientNetworkConfigListSize(NatEnv *env, jclass thisClass)
    {
        jint				jRet	= JNI_ERROR;

        jRet = ENGAPITransportStreamGetClientNetworkConfigListSize();

        return jRet;
    }

NATEXPORT jint NATCALL NATTRANSPORTSTREAM_natGetClientNetworkConfigListSizeByCountry(
    NatEnv *env, jclass thisClass, jstring jCountry)
{
    jint jRet = JNI_ERROR;
    STATUS status = ERROR;
    COUNTRY_CODE country_code = {{0}};

    if ((env != NULL) && (jCountry != 0))
    {
        status = DeSerialiseCountryCode(env, &country_code, jCountry);
        if (status == OK)
        {
            jRet = ENGAPITransportStreamGetClientNetworkConfigListSizeByCountry(country_code);
        }
    }
    return jRet;
}

NATEXPORT jint NATCALL NATTRANSPORTSTREAM_natStartNetworkScanOnNIT(NatEnv *env,
    jclass thisClass, jobject jNwFilter, jint jNwType, jboolean flush)
{
    jint                    jRet                = JNI_ERROR;
    STATUS                  status              = OK;
    NETWORK_INFO            network_info        = {0};
    NETWORK_SEARCH_PARAM    search_param	    = {0};

    status = DeSerialiseNetworkSearchFilter(env, jNwFilter, &search_param);
    if (status == OK)
    {
        search_param.search_type = NETWORK_SEARCH_TYPE_OTHER;
        search_param.network_info_type = (NETWORK_TYPE)jNwType;
        search_param.search_source = NETWORK_SEARCH_SOURCE_NIT;

        network_info.network_info_type = (NETWORK_TYPE)jNwType;
        status = ENGAPINetworkSearchStartSearch(&search_param, &network_info,
            search_param.start_ts_index, (BOOLEAN)flush);
    }

    if (status == OK)
    {
        jRet = JNI_OK;
    }

    return jRet;
}

NATEXPORT jint NATCALL NATTRANSPORTSTREAM_natStartNetworkScan(NatEnv *env, jclass thisClass,
    jobjectArray jObjFilter, jobjectArray jObjNetworkInfo, jboolean flush)
{
    jint                    jRet                = JNI_ERROR;
    STATUS                  status              = ERROR;
    NETWORK_INFO            network_info[SAFE_ARRAY_SIZE(EPGE_NV_MAX_NETWORK_INFO)] = {{0}};
    NETWORK_SEARCH_PARAM    search_param[SAFE_ARRAY_SIZE(EPGE_NV_MAX_NETWORK_INFO)] = {{0}};
    USHORT array_length = 0;
    USHORT idx = 0;
    jobject jObjNwInfo = 0;
    jobject jObjNwFilter = 0;

    array_length = NAT_GET_ARRAY_LEN(env, jObjNetworkInfo);

    for(idx = 0; idx < array_length; idx++)
    {
        jObjNwInfo = 0;

        jObjNwInfo = NAT_GET_OBJECTARRAY_ELEMENT(env, jObjNetworkInfo, idx);
        if ((jObjNwInfo != 0) && (network_info != NULL))
        {
            status = DeSerialiseNetworkInfo (env, &network_info[idx], jObjNwInfo);

            if (status == OK)
            {
                status = ERROR;
                jObjNwFilter = 0;
                jObjNwFilter = NAT_GET_OBJECTARRAY_ELEMENT(env, jObjFilter, idx);

                if (jObjNwFilter != 0)
                {
                    status = DeSerialiseNetworkSearchFilter(env, jObjNwFilter, &search_param[idx]);
                }

                if (status == OK)
                {
                    if (search_param[idx].search_type != NETWORK_SEARCH_TYPE_HOME)
                    {
                        /* To support backward compatibility if application is not setting any search_type,
                            then search_type is NETWORK_SEARCH_TYPE_OTHER by default. */
                        search_param[idx].search_type = NETWORK_SEARCH_TYPE_OTHER;
                    }
                    search_param[idx].search_source = NETWORK_SEARCH_SOURCE_APP;
                    search_param[idx].is_primary = TRUE;

                    FillSearchParameter(env, jObjNwInfo, &search_param[idx]);
               }
            }
        }
    }
    if (status == OK)
    {
        status = ENGAPINetworkSearchStartScan(search_param, network_info,
            (BOOLEAN)flush, array_length);
    }

    if (status == OK)
    {
        jRet = JNI_OK;
    }

    return jRet;
}

NATEXPORT jint NATCALL NATTRANSPORTSTREAM_natStartNetworkPortMapping(NatEnv *env, jclass thisClass,
    jobjectArray jObjFilter, jobjectArray jObjNetworkInfo, jboolean flush)
{
    jint                    jRet                = JNI_ERROR;
    STATUS                  status              = ERROR;
    NETWORK_INFO            network_info[SAFE_ARRAY_SIZE(EPGE_NV_MAX_NETWORK_INFO)] = {{0}};
    NETWORK_SEARCH_PARAM    search_param[SAFE_ARRAY_SIZE(EPGE_NV_MAX_NETWORK_INFO)] = {{0}};
    USHORT array_length = 0;
    USHORT idx = 0;
    jobject jObjNwInfo = 0;
    jobject jObjNwFilter = 0;

    array_length = NAT_GET_ARRAY_LEN(env, jObjNetworkInfo);

    for(idx = 0; idx < array_length; idx++)
    {
        jObjNwInfo = 0;

        jObjNwInfo = NAT_GET_OBJECTARRAY_ELEMENT(env, jObjNetworkInfo, idx);
        if ((jObjNwInfo != 0) && (network_info != NULL))
        {
            status = DeSerialiseNetworkInfo (env, &network_info[idx], jObjNwInfo);

            if (status == OK)
            {
                status = ERROR;
                jObjNwFilter = 0;
                jObjNwFilter = NAT_GET_OBJECTARRAY_ELEMENT(env, jObjFilter, idx);

                if (jObjNwFilter != 0)
                {
                    status = DeSerialiseNetworkSearchFilter(env, jObjNwFilter, &search_param[idx]);
                }

                if (status == OK)
                {
                    if (search_param[idx].search_type != NETWORK_SEARCH_TYPE_HOME)
                    {
                        /* To support backward compatibility if application is not setting any search_type,
                            then search_type is NETWORK_SEARCH_TYPE_OTHER by default. */
                        search_param[idx].search_type = NETWORK_SEARCH_TYPE_OTHER;
                    }
                    search_param[idx].search_source = NETWORK_SEARCH_SOURCE_APP;
                    search_param[idx].is_primary = TRUE;

                    FillSearchParameter(env, jObjNwInfo, &search_param[idx]);
               }
            }
        }
    }
    if (status == OK)
    {
        status = ENGAPINetworkSearchStartMapping(search_param, network_info,
            (BOOLEAN)flush);
    }

    if (status == OK)
    {
        jRet = JNI_OK;
    }

    return jRet;
}

/* Gets the Network to port mapped count */
NATEXPORT jint NATCALL NATTRANSPORTSTREAM_natGetNetworkPortMappedCount(NatEnv *env, jclass thisClass)
{
    return (jint) ENGAPINetworkSearchGetMappedCount();
}

/* Gets the NetworkInfo Settings, which is output of ENGAPINetworkSearchStartMapping */
NATEXPORT jint NATCALL NATTRANSPORTSTREAM_natGetNetworkPortMappedInfo(NatEnv *env, jclass thisClass ,jint jIndex, jobject jObjNetworkInfo)
{
    jint                jRet                = JNI_ERROR ;
    STATUS              status              = ERROR     ;
    NETWORK_INFO        network_info        = {0, {{{{{0}}}}}};
    JNI_NETWORK_INFO_REF jni_network_info   = NULLVAL;

    jni_network_info = (JNI_NETWORK_INFO_REF)NAT_GET_OBJREF(env, jObjNetworkInfo);
    if(jni_network_info != NULLVAL)
    {
        network_info.network_info_type = (UBYTE)NAT_GET_INT(env, jni_network_info, networkInfoType);
        switch(network_info.network_info_type)
        {
            case NETWORK_TYPE_SATELLITE:
                status = ENGAPINetworkSearchGetMappedInfo((USHORT)jIndex, &network_info);
                if(status == OK)
                {
                    status = SerialiseNetworkInfo(env, &network_info, jObjNetworkInfo);
                }
                break;

            default:
                break;
        }

        if (status == OK)
        {
            jRet = JNI_OK;
        }
    }

    return jRet;
}

NATEXPORT jint NATCALL NATTRANSPORTSTREAM_natStartHomeNetworkAutoSearch(NatEnv *env, jclass thisClass, jint jIndex)
    {
        jint                    jRet = JNI_ERROR;
        STATUS                  status = ERROR;
        NETWORK_SEARCH_PARAM    search_param = {0};
        USHORT ts_source_idx       = 0;

        search_param.scan_type              = NETWORK_SEARCH_SCAN_TYPE_AUTO;
        search_param.scan_mode              = NETWORK_SEARCH_SCAN_MODE_ALL;
        search_param.search_type            = NETWORK_SEARCH_TYPE_HOME;
        search_param.delivery_desc_num      = 0;
        search_param.stop_scan_on_ts_found  = TRUE; /* For Search, we need to stop scan on TS found */
        search_param.ts_sources[ts_source_idx] = TS_SOURCE_HOME_TS;
        ts_source_idx++;

         /*Fill the reamaining unused TS sources in the array as invalid*/
         while (ts_source_idx < TS_SOURCE_MAX)
         {
            search_param.ts_sources[ts_source_idx] = TS_SOURCE_INVALID;
            ts_source_idx++;
         }

        status = ENGAPINetworkSearchStartSearch(&search_param,(NETWORK_INFO *)NULL, (UBYTE)jIndex,(BOOLEAN)FALSE);

            if (status == OK)
            {
                jRet = JNI_OK;
            }
        return jRet;
    }


NATEXPORT jint NATCALL NATTRANSPORTSTREAM_natStopNetworkSearch(NatEnv *env, jclass thisClass)
    {
        jint        jRet        = JNI_ERROR ;
        STATUS      status      = ERROR     ;

        status = ENGAPINetworkSearchStopSearch();
        if(status == OK)
        {
            jRet = JNI_OK;
        }

        return jRet;
    }

NATEXPORT jint NATCALL NATTRANSPORTSTREAM_natGetClientNetworkConfig(NatEnv *env, jclass thisClass, jint jNetworkId, jint jIndex, jobject jObjNetworkConfig)
    {
        jint                jRet                = JNI_ERROR ;
        STATUS              status              = ERROR     ;
        NETWORK_CONFIG      net_config          = {{{0}}}   ;

        if (jObjNetworkConfig != 0)
        {
            status = ENGAPIOnSimGetClientNetworkConfigByIndex((USHORT)jIndex, &net_config);
        }

        if (status == OK)
        {
            status = SerialiseNetworkConfig (env, &net_config, jObjNetworkConfig);
        }

        if (status == OK)
        {
            jRet = JNI_OK;
        }

        return jRet;

    }

NATEXPORT jint NATCALL NATTRANSPORTSTREAM_natGetClientNetworkConfigByCountry(
    NatEnv *env, jclass thisClass, jstring jCountry, jint jIndex, jobject jObjNetworkConfig)
{
    STATUS status = ERROR;
    COUNTRY_CODE country_code = {{0}};
    NETWORK_CONFIG net_config = {{{0}}};

    if ((env != NULL) && (jCountry != 0) && (jObjNetworkConfig != 0))
    {
        status = DeSerialiseCountryCode(env, &country_code, jCountry);

        status |= ENGAPIOnSimGetClientNetworkConfigByCountry(country_code,
            (USHORT)jIndex, &net_config);

        if (status == OK)
        {
            status = SerialiseNetworkConfig (env, &net_config, jObjNetworkConfig);
        }
    }
    return ((status == OK) ? JNI_OK : JNI_ERROR);
}

/* Gets the name of the network from NIT */
NATEXPORT jstring NATCALL NATTRANSPORTSTREAM_natGetNetworkName(NatEnv *env, jclass thisClass)
    {
        jstring retval  =   0;
        STATUS  status  =   ERROR;

        UBYTE   networkName[EPGE_NV_MAX_SATELLITE_NAME] = {0};

        status = ENGAPITransportStreamGetNetworkName(networkName);

        if(status == OK)
        {
            retval = JavaStringFromCByteArray(env, (UBYTE*)networkName);
        }
        return  retval;
    }

/* Gets the name of the Satellite with given tuning data, from Client data*/
NATEXPORT jstring NATCALL NATTRANSPORTSTREAM_natGetSatelliteName(NatEnv *env, jclass thisClass, jobject jObjSatDeliveryDesc)
    {
        STATUS  status      =   ERROR;
        jstring     satelliteName  =   0;
        DELIVERY_DESC sat_tuning_data = {0};

        UBYTE   satellite_name[EPGE_NV_MAX_SATELLITE_NAME] = {0};

        if(jObjSatDeliveryDesc != 0)
        {
            status = DeSerialiseSatelliteDelivery(env, jObjSatDeliveryDesc, &(sat_tuning_data.network.satellite));
        }

        if(status == OK)
        {
            status = ENGAPITransportStreamGetSatelliteName(sat_tuning_data, satellite_name);
            if(status == OK)
            {
                satelliteName = JavaStringFromCByteArray(env, satellite_name);
            }
        }

        return  satelliteName;
    }

/* Gets the size of the SatCR config list */
NATEXPORT jint NATCALL NATPERSISTENTSTORE_natCreateUserbandConfigListCache(NatEnv *env, jclass thisClass, jint satcrDevice, jint satcrIndex)
    {
        jint    jRet				= JNI_ERROR ;
        STATUS  status				= ERROR     ;
        USHORT  num_satcr_config	= 0         ;

        status = ENGAPITransportStreamGetTotalSATCRConfig(&num_satcr_config, (UBYTE)satcrDevice, (USHORT)satcrIndex);
        if(status == OK)
        {
            jRet = num_satcr_config;
        }
        return jRet;
    }

/* Gets the active Transponder id during bootup */
NATEXPORT jint NATCALL NATTRANSPORTSTREAM_natGetActiveTransportStreamInfo(NatEnv *env,
        jclass thisClass,jobject jNetworkID,jobject jTransponderID, jobject jTsType)
{
    STATUS          status          = ERROR;
    LOCATOR         locator         = {0};
    jint            jRet            = JNI_ERROR;
    NAT_INT_OBJREF     jni_netid      = NULLVAL;
    NAT_INT_OBJREF     jni_tsid       = NULLVAL;
    NAT_INT_OBJREF     jni_tsType     = NULLVAL;


    status = ENGAPITransportStreamGetCurrentServiceLocator(&locator);

    if(status == OK)
    {
        jni_netid = (NAT_INT_OBJREF)NAT_GET_OBJREF(env, jNetworkID);
        jni_tsid = (NAT_INT_OBJREF)NAT_GET_OBJREF(env, jTransponderID);
        jni_tsType = (NAT_INT_OBJREF)NAT_GET_OBJREF(env, jTsType);
        if ((jni_tsid != NULLVAL) && (jni_netid != NULLVAL) && (jni_tsType != NULLVAL))
        {
            NAT_SET_INT(env, jni_tsid, value, (jint)locator.loc.srv_ref.transport_stream_id);
            NAT_SET_INT(env, jni_netid, value, (jint)locator.loc.srv_ref.original_network_id);
            NAT_SET_INT(env, jni_tsType, value, GetActiveDeliveryTagInJNIFormat());
            jRet = JNI_OK;
        }
    }
    return jRet;
}

/* Gets the delivery descriptor */
NATEXPORT jint NATCALL NATTRANSPORTSTREAM_natGetActiveDeliveryDescriptor(NatEnv *env,
                jclass thisClass, jint jTsType, jobject jObjDeliveryDescriptor)
    {
        jint                jRet            = JNI_ERROR ;
        STATUS              status          = ERROR     ;
        DELIVERY_DESC       del_desc        = {0}  ;

        status = ENGAPITransportStreamGetActiveDeliveryDescriptor(&del_desc);
        if (status == OK)
        {
            status = SerialiseDeliveryDescriptor(env,jObjDeliveryDescriptor, &del_desc);
        }
        jRet = (jint)status;
        return jRet;
    }

/* Gets the IP delivery descriptor info (descriptor type and address protocol)*/
NATEXPORT jint NATCALL NATTRANSPORTSTREAM_natGetIPDescriptorInfo(
    NatEnv *env, jclass thisClass, jobject jAddProtocol, jobject jDescType)
{
    STATUS status = ERROR;
    DELIVERY_DESC del_desc = {0};

    status = ENGAPITransportStreamGetActiveDeliveryDescriptor(&del_desc);

    if(status == OK)
        {
        status = GetIpDescInfo(env, jAddProtocol, jDescType, del_desc);
    }

    return ((status == OK) ? JNI_OK : JNI_ERROR);
}

NATEXPORT jboolean NATCALL NATTRANSPORTSTREAM_natIsHomeTransponderActive(NatEnv *env, jclass thisClass)
	{
		BOOLEAN 		new_ts_running 	= FALSE;
		BOOLEAN 		home_ts_running = TRUE;

		new_ts_running = ENGAPINetworkSearchIsHometransponderActive();

		if(new_ts_running == TRUE)
		{
			home_ts_running = FALSE;
		}

		return home_ts_running;
	}

NATEXPORT jbyte NATCALL NATTRANSPORTSTREAM_natGetIPDescriptorType(NatEnv *env, jclass thisClass, jint jEntryPointIndex)
	{
		jbyte				jDescriptorType		= (jbyte)JNI_ERROR;
		STATUS 				status 				= ERROR	;
		DELIVERY_DESC     	ip_del 				= {0}	;

		status = ENGAPIStorageGetDeliveryDescriptor((USHORT)jEntryPointIndex,
                            &ip_del, IP_FRONTEND);
		if((status == OK) && (ip_del.tag == IP_DELIVERY_TAG))
		{
			jDescriptorType = (jbyte)ip_del.network.ip.address_type;
		}

		return jDescriptorType;
	}

NATEXPORT jint NATCALL NATTRANSPORTSTREAM_natGetMaxHostNameSize(NatEnv *env, jclass thisClass)
	{
		return (jint)MAX_HOST_NAME_LENGTH;
	}

NATEXPORT jint NATCALL NATTRANSPORTSTREAM_natGetDeliveryDescFromTransportStream(NatEnv *env, jclass thisClass, jint network_id,
						jint transport_stream_id, jobject jObjDeliveryDescriptor)
{
	jint				jRet		   = JNI_ERROR ;
	STATUS				status		   = ERROR     ;
	DELIVERY_DESC 		del_desc       = {0}  ;
	USHORT				entry_point    = SATELLITE_DELIVERY_TAG;
	SERVICE_REF			svc_ref		   = {0};

	entry_point = ENGAPITransportStreamGetEntryPointType();
	svc_ref.service_id			= 0;
	svc_ref.original_network_id = (USHORT) network_id;
	svc_ref.transport_stream_id = (USHORT) transport_stream_id;

	switch(entry_point)
	{
		case SATELLITE_DELIVERY_TAG:
			del_desc.tag = SAT_DELIVERY_SYSTEM;
			status = ENGAPITransportStreamGetDeliveryDescriptorFromServiceRef(&svc_ref, &del_desc);
			if (status == OK)
			{
				status = SerialiseSatelliteDelivery(env,jObjDeliveryDescriptor, &(del_desc.network.satellite));
			}
			break;

		case CABLE_DELIVERY_TAG:
			del_desc.tag = CABLE_DELIVERY_SYSTEM;
			status = ENGAPITransportStreamGetDeliveryDescriptorFromServiceRef(&svc_ref, &del_desc);
			if (status == OK)
			{
				status = SerialiseCableDelivery(env,jObjDeliveryDescriptor, &(del_desc.network.cable));
			}
			break;
        case TERRESTRIAL_DELIVERY_TAG:
        {
            del_desc.tag = TERRESTRIAL_DELIVERY_TAG;
            status = ENGAPITransportStreamGetDeliveryDescriptorFromServiceRef(&svc_ref, &del_desc);
            if (status == OK)
            {
                status = SerialiseTerrestrialDelivery(env, jObjDeliveryDescriptor, &del_desc.network.terrestrial);
            }
            break;
        }
        case T2_TERRESTRIAL_DELIVERY_TAG:
        {
            del_desc.tag = T2_TERRESTRIAL_DELIVERY_TAG;
            status = ENGAPITransportStreamGetDeliveryDescriptorFromServiceRef(&svc_ref, &del_desc);
            if (status == OK)
            {
                status = SerialiseTerrestrial2Delivery(env, jObjDeliveryDescriptor, &del_desc.network.t2_terrestrial);
            }
            break;
        }

		default:
			status = ERROR;
			break;
	}
	jRet = (jint)status;

    return jRet;
}

NATEXPORT jint NATCALL NATTRANSPORTSTREAM_natGetTSBufferLevel(NatEnv *env, jclass thisClass)
{
	jint bufferLevel = 0;
	bufferLevel = (jint)ENGAPITransportStreamGetTSBufferLevel();

    	return bufferLevel;
}

static STATUS
    NotifyJava_TSBufferThresholdHandler(UBYTE threshold)
    {

        /* make sure there are listeners */
        if ( f_TSBufferThresholdCallbackMeth != NULLVAL )
        {
            /* Call the callback method of the object registered earlier */
            CALL_VOID_METHOD_NPARAMS(gEnv,
                                         f_TSBufferThresholdCallbackMeth,
                                         f_TSBufferThresholdCallbackObj,
                                         0,    /* refs mask */
										 1,
                                         threshold);
        }

        return OK;
    }

NATEXPORT void NATCALL NATTRANSPORTSTREAM_natSetTSBufferThresholdCallback(NatEnv *env, jclass thisClass, jobject jObjtsBufferThresholdHandler)
    {
        i16 firstMethodIndx = 0;
        NAT_CLASSREF clsp = NULLVAL;
        if ((env == NULL) || (jObjtsBufferThresholdHandler == 0))
        {
            ENGAPISystemRegisterTSBufferThresholdNotificationHandler(NULL);
		if(f_TSBufferThresholdCallbackObj != 0)
       	{
            NAT_CLEAR_PERSIST_OBJECT(env, f_TSBufferThresholdCallbackObj);
		}
            f_TSBufferThresholdCallbackObj                = 0;
			f_TSBufferThresholdCallbackMeth             = NULLVAL;
        }
        else
        {
            clsp = NAT_GET_OBJCLASSREF(env, jObjtsBufferThresholdHandler);
			if(clsp !=NULLVAL)
			{
	            f_TSBufferThresholdCallbackObj            = jObjtsBufferThresholdHandler;
#ifndef FEATURE_STANDARD_JNI
	            firstMethodIndx = clsp->first_method_index;
#endif
	            f_TSBufferThresholdCallbackMeth = NAT_GET_METHOD(env, clsp, firstMethodIndx, "notifyTSBufferThresholdReached", "(B)V");
	            f_TSBufferThresholdCallbackObj = NAT_SET_PERSIST_OBJECT(env, f_TSBufferThresholdCallbackObj);
	            gEnv = env;
	            ENGAPISystemRegisterTSBufferThresholdNotificationHandler(NotifyJava_TSBufferThresholdHandler);
			}
			else
			{
				EPGE_DBG(("NATTRANSPORTSTREAM_natSetTSBufferThresholdCallback: Failed to Set the call back"));
			}
        }
    }
NATEXPORT jint NATCALL NATTRANSPORTSTREAM_natIsHomeNetworkFound(NatEnv *env, jclass thisClass)
	{
	    jint 		jRet			 = JNI_ERROR;
	    BOOLEAN 	is_home_status 	 = FALSE;
	    STATUS 		status		 	 = ERROR;

	    status = ENGAPINetworkSearchIsHomeNetworkFound(&is_home_status);
	    if((status == OK) && (is_home_status == TRUE))
	    {
	        jRet = JNI_OK;
	    }

	    return jRet;
	}

/* ULive01477240:As there is no reference made to this function, the same has been commented */
#if 0
NATEXPORT jint NATCALL NATTRANSPORTSTREAM_natGetHomeTSServiceLocator(NatEnv *env, jclass thisClass,
                    jobject jObjDVBSvcLocator)
{
    jint    jRet   = JNI_ERROR;
    LOCATOR loc    = {0};
    STATUS  status = ERROR;

    status = ENGAPICableScanGetHomeTSServiceRef(&loc);
    if (status == OK)
    {
        status = NATLOCATOR_SerialiseLocatorFromEngineLocator(env, jObjDVBSvcLocator, &loc);
    }
    if (status == OK)
    {
        jRet = JNI_OK;
    }
    return jRet;
}
#endif

NATEXPORT jint NATCALL NATTRANSPORTSTREAM_natIsNetworkScanInProgress(NatEnv *env, jclass thisclass)
	{
	    jint 		jRet			               = JNI_ERROR;
	    BOOLEAN 	is_scan_in_progress 	 = FALSE;
	    STATUS 	status      		 	 = ERROR;

	    status = ENGAPINetworkSearchIsNetworkScanInProgress(&is_scan_in_progress);
	    if(is_scan_in_progress == TRUE)
            {
                jRet = JNI_OK;
            }

	    return jRet;
	}

NATEXPORT jint NATCALL NATTRANSPORTSTREAM_natAddSupplementaryNetworkInformation(NatEnv *env, jclass thisClass)
	{
		jint 	jRet			         = JNI_ERROR;
	    STATUS 	status      		 	 = ERROR;

		status = ENGAPIOnSimChangeNetworkDomain(PRESENT_NETWORK_DOMAIN_FTA);
		if(status == OK)
		{
			jRet = JNI_OK;
		}

		return jRet;
	}


NATEXPORT jint NATCALL NATTRANSPORTSTREAM_natRegisterHomeTSForSIMonitoring(NatEnv *env, jclass thisClass)
{
		jint 	jRet			         = JNI_ERROR;
	    STATUS 	status      		 	 = ERROR;

		status = ENGAPIRegisterHomeTSForSIMonitoring();
		if (status == OK)
		{
			jRet = JNI_OK;
		}

		return jRet;
}


/* Gets the region code from core descriptor. */
NATEXPORT jbyteArray NATCALL NATTRANSPORTSTREAM_natGetRegioncode(NatEnv *env, jclass thisClass, jint jtableID, jint jdescriptorTag)
	{
		STATUS      status         	= ERROR;
        UBYTE       *region_byte   	= NULL ;
        jbyteArray	jRegionCode  	= (jbyteArray)NULL;
		USHORT 		num_bytes	    = EPGE_MAX_NUM_REGION_BYTE;

		if (env != NULL )
		{
			region_byte = (UBYTE *)APIMalloc(sizeof(UBYTE)* EPGE_MAX_NUM_REGION_BYTE);
            if (region_byte != NULL)
            {
                status = ENGAPITransportStreamGetDescriptorInfo((int)jtableID, (int)jdescriptorTag, region_byte,&num_bytes);
                if (status == OK)
                {
    				/* Create Java Byte Array for holding region ID */
                    jRegionCode = JavaByteArrayFromCDataArray (env, (UBYTE *)region_byte, num_bytes);
    			}
                APIFree(region_byte);
            }
		}

		return jRegionCode;
	}

/* Method gets the front end from the NVRAM first if that call fails then it returns the
configured(Client.h) front end value.And in case multiple front ends(ex:IP & SAT) are
stored in NVRAM then it returns front end other than IP(if IP is there else LSB of
NVRAM_FRONT_END_TYPE ) */
NATEXPORT jint NATCALL NATTRANSPORTSTREAM_natGetFrontEndType(
    NatEnv *env, jclass thisClass)
{
    jint jRet = JNI_ERROR;
    STATUS status = ERROR;
    ULONG front_end_type = 0;

    if (env != NULL)
    {
        status = ENGAPITransportStreamGetPrimaryFrontEndType(&front_end_type);
        if(status == OK)
        {
            jRet = front_end_type;
        }
    }
    return jRet;
}

NATEXPORT jboolean NATCALL NATTRANSPORTSTREAM_natIsServiceFoundInLastScan(NatEnv *env, jclass thisClass)
{
   return (jboolean) ENGAPINetworkSearchIsServiceFoundInLastScan();
}

/* Gets the Descriptor information */
NATEXPORT jbyteArray NATCALL NATTRANSPORTSTREAM_natGetDescriptorInfo(NatEnv *env, jclass thisClass, jint jtableID, jint jdescriptorTag)
{
    UBYTE       descriptor_info[EPGE_MAX_NUM_DESCRIPTOR_INFO] = {0};
    jbyteArray  jDescriptor_info = 0;
    USHORT      num_bytes = EPGE_MAX_NUM_DESCRIPTOR_INFO;

    if (env != NULL)
    {
        if (OK == ENGAPITransportStreamGetDescriptorInfo((int)jtableID, (int)jdescriptorTag, descriptor_info,&num_bytes))
        {
            /* Create Java Byte Array for holding descriptor information */
            jDescriptor_info = JavaByteArrayFromCDataArray(env, (UBYTE *)descriptor_info, num_bytes);
        }
    }

    return jDescriptor_info;
}

NATEXPORT jint NATCALL NATTRANSPORTSTREAM_natSetDeliveryParameters(NatEnv *env, jclass thisClass,
         jobject jdeliveryDesc, jbyteArray jurl,  jint jstreamType, jint jdescriptorType)
{
    jint jRet                               = JNI_ERROR;
    IP_DELIVERY_DESC_EX delivery_desc_ex    = {0};
    UBYTE url[EPGE_DVB_FORMAT_URL_LENGTH]   = {0};
    SERVICE_REF service_ref                 = {0};
    STATUS status                           = ERROR;

    if ((env != NULL) && (jdeliveryDesc != 0) && (jurl != 0))
    {
        JavaByteArrayToCUBYTEArray(env, jurl, url, EPGE_DVB_FORMAT_URL_LENGTH);

        /* DVB HEX FORMAT : dvb://A1.0.3E9 */
        sscanf((char *)url + 6, "%hx.%hx.%hx", &service_ref.original_network_id, &service_ref.transport_stream_id, &service_ref.service_id);

        switch (jdescriptorType)
        {
            case JNI_CABLE_TRANSPONDER:
            {
                status = DeSerialiseCableDelivery(env, jdeliveryDesc, &delivery_desc_ex.delivery_prop.cable_plbk_property.network.cable);
                delivery_desc_ex.del_type = CABLE_PLAYBACK;
                delivery_desc_ex.delivery_prop.cable_plbk_property.tag = CABLE_DELIVERY_TAG;

                if (IsValidDeliveryDescriptor(delivery_desc_ex) == FALSE)
                {
                    status = ENGAPITransportStreamGetDeliveryDescFromFreq(&delivery_desc_ex.delivery_prop.cable_plbk_property);
                }
            }
            break;

            default: /* Need to support IP Playback and Live tune for Sat and Ter */
            break;
        }

        if(status == OK)
        {
            status = ERROR;

            switch (jstreamType)
            {
#if ((defined FEATURE_CABLE_VOD) || (defined FEATURE_IP_VOD))
                case STREAM_TYPE_PLAYBACK:
                {
                    status = ENGAPIAppVodSetNWFPlbDeliveryParameters(&service_ref, &delivery_desc_ex);
                }
                break;
#endif

                default:
                break;
            }
        }
    }

    if (status == OK)
    {
        jRet = JNI_OK;
    }

    return jRet;
}

NATEXPORT jint NATCALL NATTRANSPORTSTREAM_natClearDeliveryParameters(NatEnv *env, jclass thisClass, jbyteArray jurl,  jint jstreamType)
{
    jint jRet                               = JNI_ERROR;
    UBYTE url[EPGE_DVB_FORMAT_URL_LENGTH]   = {0};
    SERVICE_REF service_ref                 = {0};
    STATUS status                           = ERROR;

    if ((env != NULL) && (jurl != 0))
    {
        JavaByteArrayToCUBYTEArray(env, jurl, url, EPGE_DVB_FORMAT_URL_LENGTH);

        /* DVB HEX FORMAT : dvb://A1.0.3E9 */
        sscanf((char *)url + 6, "%hx.%hx.%hx", &service_ref.original_network_id, &service_ref.transport_stream_id, &service_ref.service_id);

        switch (jstreamType)
        {
#if ((defined FEATURE_CABLE_VOD) || (defined FEATURE_IP_VOD))
            case STREAM_TYPE_PLAYBACK:
            {
                status = ENGAPIAppVodClearNWFPlbDeliveryParameters(&service_ref);
            }
            break;
#endif
            default:
            break;
        }

        if (status == OK)
        {
            jRet = JNI_OK;
        }
    }

    return jRet;
}

#ifdef FEATURE_SWM_SUPPORT
NATEXPORT void NATCALL NATTRANSPORTSTREAM_natStartSwmDetection(NatEnv *env, jclass thisClass)
{
    ENGAPITransportStreamStartSwmDetection();
}

NATEXPORT void NATCALL NATTRANSPORTSTREAM_natStopSwmDetection(NatEnv *env, jclass thisClass)
{
    ENGAPITransportStreamStopSwmDetection();
}

/* callback setting function for the subscription expiration notification */
NATEXPORT void NATCALL NATTRANSPORTSTREAM_natSetSwmStatusCallback(NatEnv *env, jclass thisClass, jobject callbackObject)
{
    NAT_CLASSREF clsp = NULLVAL;
    int meth_index = 0;

    if ((env == NULL) || (callbackObject == 0))
    {
        ENGAPITransportStreamRegisterSwmDetectionHandler(NULL);
        if (f_SwmStatusCallbackObj != 0)
        {
            NAT_CLEAR_PERSIST_OBJECT(env, f_SwmStatusCallbackObj);
            f_SwmStatusCallbackObj = 0;
        }
        f_SwmStatusCallbackMeth = NULL;
    }
    else
    {
        clsp = NAT_GET_OBJCLASSREF(env, callbackObject);
        if (clsp != NULLVAL)
        {
#ifndef FEATURE_STANDARD_JNI
            meth_index = clsp->first_method_index;
#endif
            f_SwmStatusCallbackObj = callbackObject;
            f_SwmStatusCallbackMeth = NAT_GET_METHOD(env, clsp, meth_index, "swmStatusNotification", "(IIII)V");
            f_SwmStatusCallbackObj = NAT_SET_PERSIST_OBJECT(env, f_SwmStatusCallbackObj);
            ENGAPITransportStreamRegisterSwmDetectionHandler(NotifyJava_SwmDetectionStatus);
        }
    }
}

#endif /* FEATURE_SWM_SUPPORT */

static BOOLEAN IsValidDeliveryDescriptor(IP_DELIVERY_DESC_EX delivery_desc_ex)
{
    BOOLEAN is_valid = FALSE;

    if ((delivery_desc_ex.del_type == CABLE_PLAYBACK) &&
        (delivery_desc_ex.delivery_prop.cable_plbk_property.network.cable.modulation != (UBYTE)INVALID_DELIVERY_DESC_PARAMETER) &&
        (delivery_desc_ex.delivery_prop.cable_plbk_property.network.cable.symbol_rate!= (ULONG)INVALID_DELIVERY_DESC_PARAMETER))
    {
        is_valid = TRUE;
    }

    return is_valid;
}

#ifdef FEATURE_SWM_SUPPORT
static void SwmDetectionStatusCbShutdown(void)
{
    f_SwmStatusCallbackMeth = NULL;
    f_SwmStatusCallbackObj = 0;
    ENGAPITransportStreamRegisterSwmDetectionHandler(NULL);
}
#endif

/* Get TransportStreamList Size */
NATEXPORT jint NATCALL NATTRANSPORTSTREAM_natGetFilteredTransportStreamListSize(NatEnv *env, jclass thisClass, jobject jTsFilter)
{
    jint retval = JNI_ERROR;
    USHORT size = 0;
    STATUS status = ERROR;
    TRANSPORT_STREAM_FILTER ts_filter_params;

    memset(&ts_filter_params,0,sizeof(TRANSPORT_STREAM_FILTER));

    if (jTsFilter != 0)
    {
        status = DeSerialiseTransportStreamFilter(env, jTsFilter, &ts_filter_params);
        if(status == OK)
        {
            status = ENGAPITransportStreamGetFilteredTransportStreamListSize(&ts_filter_params, &size);
        }
    }

    if (status == OK)
    {
        retval = size;
    }

    EPGE_DBG(("NATTRANSPORTSTREAM_natGetFilteredNetworkTransportStreamListSize: Size of transport Stream :[%d]", retval));

    return retval;
}

/* Gets the TransportStream Object based on the Filters */
NATEXPORT jint NATCALL NATTRANSPORTSTREAM_natGetFilteredTransportStream(NatEnv *env,
        jclass thisClass, jint jIndex, jobject jTsFilter,
        jobject jObjTransportStream)
{
    STATUS              status          =   ERROR;
    jint                retval          =   JNI_ERROR;
    TRANSPORT_STREAM        transport_stream;
    TRANSPORT_STREAM_FILTER ts_filter_params;

    memset(&ts_filter_params,0,sizeof(TRANSPORT_STREAM_FILTER));
    memset(&transport_stream,0,sizeof(TRANSPORT_STREAM));

    if((jObjTransportStream!=0)&& (jTsFilter != 0))
    {
        status = DeSerialiseTransportStreamFilter(env, jTsFilter,&ts_filter_params);
        if(status == OK)
        {
            status = ENGAPITransportStreamGetFilteredTransportStream((USHORT) jIndex, &ts_filter_params, &transport_stream);
        }
        if( status == OK)
        {
            status = SerialiseTransportStreamFromTSobj(env, jObjTransportStream, &transport_stream);
        }
    }

    if(status == OK)
    {
        retval = JNI_OK;
    }

    return retval;
}

NATEXPORT jint NATCALL NATTRANSPORTSTREAM_natGetDeliveryTagAtIndex(NatEnv* env, jclass thisClass, jint jIndex)
{
    jint jRet          = JNI_ERROR;
    STATUS status      = ERROR;
    UBYTE delivery_tag = 0;

    status = ENGAPIStorageGetDeliveryTagAtIndex((USHORT)jIndex, &delivery_tag);

    if(status == OK)
    {
        jRet = delivery_tag;
    }

    return jRet;

}

NATEXPORT jint NATCALL NATTRANSPORTSTREAM_natGetSearchSignalInformation(NatEnv* env, jclass thisClass, jobject jSignalInformation)
{
    STATUS                              status               = ERROR;
    jint                                jRet                = JNI_ERROR;
    JNI_SIGNAL_INFORMATION_EVENT_REF    j_signal_information = NULLVAL;

    if ((NULL != env) && (0 != jSignalInformation))
    {
        j_signal_information = (JNI_SIGNAL_INFORMATION_EVENT_REF)NAT_GET_OBJREF(env, jSignalInformation);
        if (NULLVAL != j_signal_information)
        {
            jRet = JNI_OK;
            NAT_SET_INT(env, j_signal_information, bitErrorRate, f_network_search_ts_information.signal_information.bitErrorRate);
            NAT_SET_INT(env, j_signal_information, signalStrength, f_network_search_ts_information.signal_information.signalStrength);
            NAT_SET_INT(env, j_signal_information, signalQuality, f_network_search_ts_information.signal_information.signalQuality);
            NAT_SET_INT(env, j_signal_information, carrierNoiseRatio, f_network_search_ts_information.signal_information.carrierNoiseRatio);
        }
        EPGE_DBG(("NATTRANSPORTSTREAM_natGetSearchSignalInformation: bitErrorRate[%d] signalStrength[%d] signalQuality[%d] carrierNoiseRatio[%d]",
                f_network_search_ts_information.signal_information.bitErrorRate,
                f_network_search_ts_information.signal_information.signalStrength,
                f_network_search_ts_information.signal_information.signalQuality,
                f_network_search_ts_information.signal_information.carrierNoiseRatio));

        /* Reset to default values */
        memset(&f_network_search_ts_information.signal_information, 0, sizeof(SIGNAL_INFORMATION_EVENT));

    }
    return jRet;
}

NATEXPORT jint NATCALL NATTRANSPORTSTREAM_natGetSearchTSLockStatus(NatEnv* env, jclass thisClass)
{
    jint jLockStatus        = JNI_ERROR;
    STATUS status           = ERROR;

    if (NULL != env)
    {
        /* As of now we consider lock status and tables acquired together as signal locked,
            Later we need to pass table acquistion status to application. That time we need to pass both
            parameters seperately */
        if((f_network_search_ts_information.lock_status == TUNER_LOCKED) &&
           (f_network_search_ts_information.tables_acquired))
        {
            jLockStatus = (jint)TUNER_LOCKED;
        }
        else
        {
            jLockStatus= (jint)TUNER_NOT_LOCKED;
        }

        /* Reset to default values */
        f_network_search_ts_information.lock_status = TUNER_NOT_LOCKED;
        f_network_search_ts_information.tables_acquired = 0x00;
    }

    return jLockStatus;
}

/* Gets the current scan entry point IP delivery descriptor info (descriptor type and address protocol)*/
NATEXPORT jint NATCALL NATTRANSPORTSTREAM_natGetSearchIPDescriptorInfo(
    NatEnv *env, jclass thisClass, jobject jAddrProtocol, jobject jAddrType)
{
    STATUS status = ERROR;

    status = GetIpDescInfo(env, jAddrProtocol, jAddrType, (f_network_search_ts_information.delivery_desc));

    return ((status == OK) ? JNI_OK : JNI_ERROR);
}

/* Gets the current scan entry point delivery descriptor  tag*/
NATEXPORT jint NATCALL NATTRANSPORTSTREAM_natGetSearchDeliveryDescTag(NatEnv *env,
                jclass thisClass)
    {
        jint     jSearchDeliveryDescTag     = JNI_ERROR;

        if (NULL != env)
        {
            jSearchDeliveryDescTag = (jint)(f_network_search_ts_information.delivery_desc.tag);
        }

        return jSearchDeliveryDescTag;
    }

/* Gets the current scan entry point delivery descriptor */
NATEXPORT jint NATCALL NATTRANSPORTSTREAM_natGetSearchDeliveryDesc(NatEnv *env,
                jclass thisClass, jobject jObjSearchDeliveryDesc)
    {
        STATUS              status          = ERROR     ;

        if (NULL != env)
        {
           status = SerialiseDeliveryDescriptor(env,jObjSearchDeliveryDesc, &(f_network_search_ts_information.delivery_desc));

            /* Reset to default values because after each entry point notification only epg should read and
            should not acess this data if notification is not given.*/
            memset(&(f_network_search_ts_information.delivery_desc), 0, sizeof(DELIVERY_DESC));
        }

        return ((status == OK) ? JNI_OK : JNI_ERROR);
    }

