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
*  File Name           :  NatTransportStream.h                                *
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
*  $Revision:   1.8  $$Author:   pramodk  $$Date:   Jul 05 2007 21:53:40  $ *
*                                                                             *
******************************************************************************/

#ifndef _NAT_TRANSPORTSTREAM_H_
#define _NAT_TRANSPORTSTREAM_H_

/* JNI Structures corresponding to the Java Objects */

#define JNI_SATELLITE_TRANSPONDER               (0)
#define JNI_CABLE_TRANSPONDER                   (1)
#define JNI_TERRESTRIAL_TRANSPONDER				(2)
#define JNI_SC_SATELLITE_TRANSPONDER			(3)
#define JNI_SC_CABLE_TRANSPONDER				(4)
#define JNI_IP_TRANSPONDER						(5)
#define JNI_TERRESTRIAL2_TRANSPONDER            (7)
#define JNI_ATSC_TERRESTRIAL_TRANSPONDER        (9)
#define JNI_CLIENT_MAX_SATELLITE_NAME           (20)


/* Tranport stream structure represents TransportStream Object in Java Layer */
/*typedef struct
    _JNI_TRANSPORT_STREAM
    {
        jobject  jDeliveryDescriptor;
        jstring  jTransportStreamName;
        jint     jTransportStreamType;
		jint     jTsIndex;
    } JNI_TRANSPORT_STREAM;*/

typedef struct
    _JNI_TRANSPORT_STREAM
    {
        jobject  deliveryDesc;
        jstring  transportStreamName;
        jint     transportStreamType;
        jint     tsIndex;
    } JNI_TRANSPORT_STREAM;

#ifndef FEATURE_STANDARD_JNI
typedef JNI_TRANSPORT_STREAM* JNI_TRANSPORT_STREAM_REF;
#else
typedef jobject JNI_TRANSPORT_STREAM_REF;
#endif


/* Satellite Delivery Descriptor structure representing the DeliveryDesc Object */
/*
typedef struct
    _JNI_SATELLITE_DELIVERY
    {
        jlong    jFrequency;
        jlong    jSymbolRate;
        jint     jModulation;
        jint     jFECInner;
        jint     jOrbitalPosition;
        jint     jWestEastFlag;
        jint     jPolarisation;
    } JNI_SATELLITE_DELIVERY;*/

typedef struct
    _JNI_SATELLITE_DELIVERY
    {
        jlong    frequency;
        jlong    symbolRate;
        jint     modulationType;
        jint     FECInnerRate;
        jint     orbitalPosition;
        jint     westEastFlag;
        jint     polarisationType;
    } JNI_SATELLITE_DELIVERY;

#ifndef FEATURE_STANDARD_JNI
typedef JNI_SATELLITE_DELIVERY* JNI_SATELLITE_DELIVERY_REF;
#else
typedef jobject JNI_SATELLITE_DELIVERY_REF;
#endif

/* Cable Delivery Descriptor structure representing the DeliveryDesc Object*/
/*
typedef struct
    _JNI_CABLE_DELIVERY
    {
        jlong    jFrequency;
        jlong    jSymbolRate;
        jint     jModulation;
        jint     jFECInner;
        jint     jFECOuter;
    } JNI_CABLE_DELIVERY;*/

typedef struct
    _JNI_CABLE_DELIVERY
    {
        jlong    frequency;
        jlong    symbolRate;
        jint     modulationType;
        jint     FECInnerRate;
        jint     FECOuterRate;
    } JNI_CABLE_DELIVERY;

#ifndef FEATURE_STANDARD_JNI
typedef JNI_CABLE_DELIVERY* JNI_CABLE_DELIVERY_REF;
#else
typedef jobject JNI_CABLE_DELIVERY_REF;
#endif

/* IP Delivery Descriptor structure representing the DeliveryDesc Object*/
/*typedef struct
    _JNI_IP_DELIVERY
    {
        jobject jIPDescriptor;
        jint    jStreamType;
        jbyte   jDescriptorMask;
    } JNI_IP_DELIVERY;*/

typedef struct
    _JNI_IP_DELIVERY
    {
        jobject ipDescriptor;
        jint    streamType;
        jbyte   descriptorType;
    } JNI_IP_DELIVERY;

#ifndef FEATURE_STANDARD_JNI
typedef JNI_IP_DELIVERY* JNI_IP_DELIVERY_REF;
#else
typedef jobject JNI_IP_DELIVERY_REF;
#endif


/* Terrestrial Delivery Descriptor structure representing the DeliveryDesc Object */
/*typedef struct
    _JNI_TERRESTRIAL_DELIVERY
    {
        jlong   jFrequency;
        jint    jBandwidth;
        jint    jHeirarchyInfo;
        jint    jHighCodeRate;
        jint    jLowCodeRate;
        jint    jConstellation;
        jint    jTransMode;
        jint    jGuardInterval;
        jint    jOtherFreqFlag;

    } JNI_TERRESTRIAL_DELIVERY;*/

typedef struct
    _JNI_TERRESTRIAL_DELIVERY
    {
        jlong   frequency;
        jint    bandwidth;
        jint    hierarchyInfo;
        jint    highCodeRate;
        jint    lowCodeRate;
        jint    constellation;
        jint    transMode;
        jint    guardInterval;
        jint    otherFreqFlag;

    } JNI_TERRESTRIAL_DELIVERY;

#ifndef FEATURE_STANDARD_JNI
typedef JNI_TERRESTRIAL_DELIVERY* JNI_TERRESTRIAL_DELIVERY_REF;
#else
typedef jobject JNI_TERRESTRIAL_DELIVERY_REF;
#endif

/* Terrestrial 2 Delivery Descriptor structure representing the DeliveryDesc Object */
typedef struct
    _JNI_TERRESTRIAL2_DELIVERY
    {
        jlong    frequency;
        jint     bandwidth;
        jint     inputMode;
        jint     guardInterval;
        jint     transMode;
        jint     otherFreqFlag;
        jint     plpId;

    } JNI_TERRESTRIAL2_DELIVERY;

#ifndef FEATURE_STANDARD_JNI
typedef JNI_TERRESTRIAL2_DELIVERY* JNI_TERRESTRIAL2_DELIVERY_REF;
#else
typedef jobject JNI_TERRESTRIAL2_DELIVERY_REF;
#endif

typedef struct
    _JNI_ATSC_TERRESTRIAL_DELIVERY
    {
        jlong   frequency;
        jint    modulation;
    } JNI_ATSC_TERRESTRIAL_DELIVERY;

#ifndef FEATURE_STANDARD_JNI
typedef JNI_ATSC_TERRESTRIAL_DELIVERY* JNI_ATSC_TERRESTRIAL_DELIVERY_REF;
#else
typedef jobject JNI_ATSC_TERRESTRIAL_DELIVERY_REF;
#endif

/*
typedef struct
    _JNI_IPDESCRIPTOR_ADDRESS
    {
        jbyteArray  jInetAddressDestination;
        jint        jDestinationPort;
        jint        jDestProtocol;
    }JNI_IPDESCRIPTOR_ADDRESS;

typedef struct
    _JNI_IPDESCRIPTOR_NAME
    {
        jbyteArray  jHostName;
        jint        jPortNo;
    }JNI_IPDESCRIPTOR_NAME;
*/

typedef struct
    _JNI_IPDESCRIPTOR_ADDRESS
    {
        jbyteArray  inetAddress;
        jint        port;
        jint        addProtocol;
    }JNI_IPDESCRIPTOR_ADDRESS;

#ifndef FEATURE_STANDARD_JNI
typedef JNI_IPDESCRIPTOR_ADDRESS* JNI_IPDESCRIPTOR_ADDRESS_REF;
#else
typedef jobject JNI_IPDESCRIPTOR_ADDRESS_REF;
#endif

typedef struct
    _JNI_IPDESCRIPTOR_NAME
    {
        jbyteArray  hostName;
        jint        portNumber;
    }JNI_IPDESCRIPTOR_NAME;

#ifndef FEATURE_STANDARD_JNI
typedef JNI_IPDESCRIPTOR_NAME* JNI_IPDESCRIPTOR_NAME_REF;
#else
typedef jobject JNI_IPDESCRIPTOR_NAME_REF;
#endif


/* LNB Configuration settings structure represents LNBConfig Object*/
/*typedef struct
    _JNI_LNB_CONFIG
    {
        jint     jLowerOscillatorFrequency;
        jint     jUpperOscillatorFrequency;
        jint     jSwitchPoint;
        jint     jPolarisationMode;
        jboolean jInvertModulation;
    } JNI_LNB_CONFIG;*/

typedef struct
    _JNI_LNB_CONFIG
    {
        jintArray lnbOscillatorFrequency;
        jint     switchPoint;
        jint     polarisationMode;
        jint    lnbType;
        jboolean invertModulation;
    } JNI_LNB_CONFIG;

#ifndef FEATURE_STANDARD_JNI
typedef JNI_LNB_CONFIG* JNI_LNB_CONFIG_REF;
#else
typedef jobject JNI_LNB_CONFIG_REF;
#endif


/* SATCR Configuration settings structure represents SATCRConfig Object*/
typedef struct
    _JNI_SATCR_CONFIG
    {
        jint     jTunerId;
        jint     jUserBand;
        jint     jUserBandFrequency;
     } JNI_SATCR_CONFIG;

/*typedef struct
    _JNI_NETWORK_CONFIG
    {
        jobject jObjTransportStream     ;
        jstring jNetworkName            ;
        jint    jNetworkId              ;
        jint    jNumOfTS                ;
        jint    jIsHomeNw;
    } JNI_NETWORK_CONFIG;*/

typedef struct
    _JNI_NETWORK_CONFIG
    {
        jobject transportStream     ;
        jstring networkName            ;
        jint    networkId              ;
        jint    numOfTransportStream                ;
        jint    isHomeNw;
    } JNI_NETWORK_CONFIG;

#ifndef FEATURE_STANDARD_JNI
typedef JNI_NETWORK_CONFIG* JNI_NETWORK_CONFIG_REF;
#else
typedef jobject JNI_NETWORK_CONFIG_REF;
#endif

typedef struct
    _JNI_DISEQC_CONFIG
    {
        jint    diSeqcMode         ;
    } JNI_DISEQC_CONFIG;

#ifndef FEATURE_STANDARD_JNI
typedef JNI_DISEQC_CONFIG* JNI_DISEQC_CONFIG_REF;
#else
typedef jobject JNI_DISEQC_CONFIG_REF;
#endif

typedef struct
    _JNI_SATELLITE_NETWORK_INFO
    {
        jobject diseqcConfig    ;
        jobject networkConfig   ;
        jobject lnbConfig       ;
        jint    networkInfoIndex   ;
		jint    numOfTrasportStream;
    } JNI_SATELLITE_NETWORK_INFO;

#ifndef FEATURE_STANDARD_JNI
typedef JNI_SATELLITE_NETWORK_INFO* JNI_SATELLITE_NETWORK_INFO_REF;
#else
typedef jobject JNI_SATELLITE_NETWORK_INFO_REF;
#endif

/*typedef struct
    _JNI_CABLE_NETWORK_INFO_
    {
        jobjectArray    jSymRate    ;
        jobjectArray    jModulation ;
        jlong           jStartFreq  ;
        jlong           jEndFreq    ;
        jlong           jStepFreq   ;
        jint            jFECInner   ;
        jint            jFECOuter   ;
    }JNI_CABLE_NETWORK_INFO;*/

typedef struct
    _JNI_CABLE_NETWORK_INFO_
    {
        jobjectArray    symRate    ;
        jobjectArray    modulation ;
        jlong           startFreq  ;
        jlong           endFreq    ;
        jlong           stepFreq   ;
        jint            FECInnerRate   ;
        jint            FECOuterRate   ;
    }JNI_CABLE_NETWORK_INFO;

#ifndef FEATURE_STANDARD_JNI
typedef JNI_CABLE_NETWORK_INFO* JNI_CABLE_NETWORK_INFO_REF;
#else
typedef jobject JNI_CABLE_NETWORK_INFO_REF;
#endif

/*typedef struct
    _JNI_PRESET_CABLE_NETWORK_INFO_
    {
        jobject jObjTransportStream;
        jint      jNetworkId;
        jint      jNumOfTrasportStream;
    }JNI_PRESET_CABLE_NETWORK_INFO;*/

typedef struct
    _JNI_PRESET_CABLE_NETWORK_INFO_
    {
        jobject transportStream;
        jint      networkId;
        jint      numOfTrasportStream;
    }JNI_PRESET_CABLE_NETWORK_INFO;

#ifndef FEATURE_STANDARD_JNI
typedef JNI_PRESET_CABLE_NETWORK_INFO* JNI_PRESET_CABLE_NETWORK_INFO_REF;
#else
typedef jobject JNI_PRESET_CABLE_NETWORK_INFO_REF;
#endif

typedef struct
    _JNI_IP_NETWORK_INFO_
    {
        jobject     transportStream;
        jint        numOfTrasportStream;
    }JNI_IP_NETWORK_INFO;

#ifndef FEATURE_STANDARD_JNI
typedef JNI_IP_NETWORK_INFO* JNI_IP_NETWORK_INFO_REF;
#else
typedef jobject JNI_IP_NETWORK_INFO_REF;
#endif

/*
typedef struct
    _JNI_TERRESTRIAL_NETWORK_INFO_
    {
        jintArray   jTransmissionMode;
        jintArray   jConstellation;
        jintArray   jCodeRateHigh;
        jintArray   jGuardInterval;
        jintArray   jBandwidth;
        jintArray   jHierarchy;
        jintArray   jCodeRateLow;
        jintArray   jOtherFreqFlag;
        jlong       jStartFreq;
        jlong       jEndFreq;
        jlong       jStepFreq;

    } JNI_TERRESTRIAL_NETWORK_INFO;*/

typedef struct
    _JNI_TERRESTRIAL_NETWORK_INFO_
    {
        jintArray   transmissionMode;
        jintArray   constellation;
        jintArray   codeRateHigh;          /* FEC rate */
        jintArray   guardInterval;
        jintArray   bandwidth;
        jintArray   hierarchy;
        jintArray   codeRateLow;
        jintArray   otherFreqFlag;
        jlong       startFreq;
        jlong       endFreq;
        jlong       stepFreq;

    } JNI_TERRESTRIAL_NETWORK_INFO;

#ifndef FEATURE_STANDARD_JNI
typedef JNI_TERRESTRIAL_NETWORK_INFO* JNI_TERRESTRIAL_NETWORK_INFO_REF;
#else
typedef jobject JNI_TERRESTRIAL_NETWORK_INFO_REF;
#endif

typedef struct
    _JNI_ISDB_TERRESTRIAL_NETWORK_INFO_
    {
        jintArray   transmissionMode;
        jintArray   guardInterval;
        jlong       startFreq;
        jlong       endFreq;
        jlong       stepFreq;

    } JNI_ISDB_TERRESTRIAL_NETWORK_INFO;

#ifndef FEATURE_STANDARD_JNI
typedef JNI_ISDB_TERRESTRIAL_NETWORK_INFO* JNI_ISDB_TERRESTRIAL_NETWORK_INFO_REF;
#else
typedef jobject JNI_ISDB_TERRESTRIAL_NETWORK_INFO_REF;
#endif

typedef struct
    _JNI_ATSC_TERRESTRIAL_NETWORK_INFO_
    {
        jlong       startFreq;
        jlong       endFreq;
        jlong       stepFreq;
        jint        modulation;
    } JNI_ATSC_TERRESTRIAL_NETWORK_INFO;

#ifndef FEATURE_STANDARD_JNI
typedef JNI_ATSC_TERRESTRIAL_NETWORK_INFO* JNI_ATSC_TERRESTRIAL_NETWORK_INFO_REF;
#else
typedef jobject JNI_ATSC_TERRESTRIAL_NETWORK_INFO_REF;
#endif

typedef struct
    _JNI_NETWORK_INFO
    {
        jint    networkInfoType   ;
        union{
            JNI_CABLE_NETWORK_INFO          cable_network_info;
            JNI_SATELLITE_NETWORK_INFO  satellite_network_info;
            JNI_PRESET_CABLE_NETWORK_INFO preset_cable_network_info;
            JNI_TERRESTRIAL_NETWORK_INFO    terrestrial_network_info;
            JNI_ISDB_TERRESTRIAL_NETWORK_INFO isdb_terrestrial_network_info;
            JNI_ATSC_TERRESTRIAL_NETWORK_INFO atsc_ter_nw_info;
            JNI_IP_NETWORK_INFO  ip_network_info;
        }nw_info;
    } JNI_NETWORK_INFO;

#ifndef FEATURE_STANDARD_JNI
typedef JNI_NETWORK_INFO* JNI_NETWORK_INFO_REF;
#else
typedef jobject JNI_NETWORK_INFO_REF;
#endif

/*
typedef struct _JNI_NETWORK_SEARCH_FILTER
{
    jintArray ts_sources;
    jint jSearchType;
    jint jSearchMode;
    jint jNetworkType;
} JNI_NETWORK_SEARCH_FILTER;*/

typedef struct _JNI_NETWORK_SEARCH_FILTER
{
    jintArray tsSources;
    jint searchType;
    jint searchMode;
    jint networkType;
    jint scanType;
    jint homeNetworkEntryPointIndex;
    jint stopScanOnTSFound;
    jint signalMonitoringRequired;      /* because of MCHAI padding boolean is used as jint in native */
} JNI_NETWORK_SEARCH_FILTER;
#ifndef FEATURE_STANDARD_JNI
typedef JNI_NETWORK_SEARCH_FILTER* JNI_NETWORK_SEARCH_FILTER_REF;
#else
typedef jobject JNI_NETWORK_SEARCH_FILTER_REF;
#endif

typedef struct _JNI_TRANSPORT_STREAM_FILTER
{
    jobject frontEndParam;
    jint frontEndType;
} JNI_TRANSPORT_STREAM_FILTER;

#ifndef FEATURE_STANDARD_JNI
typedef JNI_TRANSPORT_STREAM_FILTER* JNI_TRANSPORT_STREAM_FILTER_REF;
#else
typedef jobject JNI_TRANSPORT_STREAM_FILTER_REF;
#endif

typedef struct _JNI_SATELITTE_FRONTEND_PARAM
{
    jint retrievalSource;
    jint networkId;
} JNI_SATELITTE_FRONTEND_PARAM;

#ifndef FEATURE_STANDARD_JNI
typedef JNI_SATELITTE_FRONTEND_PARAM* JNI_SATELITTE_FRONTEND_PARAM_REF;
#else
typedef jobject JNI_SATELITTE_FRONTEND_PARAM_REF;
#endif

typedef struct _JNI_IP_FRONTEND_PARAM
{
    jint retrievalSource;
} JNI_IP_FRONTEND_PARAM;

#ifndef FEATURE_STANDARD_JNI
typedef JNI_IP_FRONTEND_PARAM* JNI_IP_FRONTEND_PARAM_REF;
#else
typedef jobject JNI_IP_FRONTEND_PARAM_REF;
#endif

typedef struct _JNI_SIGNAL_INFORMATION_EVENT
{
    jint bitErrorRate;      /* Bit error rate */
    jint signalStrength;    /* Signal strength */
    jint signalQuality;     /* signal quality */
    jint carrierNoiseRatio; /* SNR value */
    jint signalSource;      /* Signal Source, stream/tuner/frontend */
    jint transportStreamId;      /* Transport_Stream ID */
} JNI_SIGNAL_INFORMATION_EVENT;

#ifndef FEATURE_STANDARD_JNI
typedef JNI_SIGNAL_INFORMATION_EVENT* JNI_SIGNAL_INFORMATION_EVENT_REF;
#else
typedef jobject JNI_SIGNAL_INFORMATION_EVENT_REF;
#endif

STATUS
    DeSerialiseTransportStreamFilter(NatEnv *env, jobject jTsFilter,TRANSPORT_STREAM_FILTER *ts_filter_params);

STATUS
    SerialiseDeliveryDescriptor(NatEnv* env, jobject jObjSatDeliveryDesc,
        DELIVERY_DESC* delivery_desc);

STATUS
    SerialiseSatelliteDelivery(NatEnv* env, jobject jObjSatDeliveryDesc,
        SATELLITE_DELIVERY* sat_delivery_desc);

STATUS
    DeSerialiseSatelliteDelivery(NatEnv* env, jobject jObjSatDeliveryDesc,
        SATELLITE_DELIVERY* sat_delivery_desc);

STATUS
    SerialiseCableDelivery(NatEnv* env, jobject jObjCabDeliveryDesc,
        CABLE_DELIVERY* cab_delivery_desc);

STATUS
    DeSerialiseCableDelivery(NatEnv* env, jobject jObjCabDeliveryDesc,
        CABLE_DELIVERY* cab_delivery_desc);

STATUS
    DeSerialiseTransportStream (NatEnv* env, jobject jObjTransportStream,
        TRANSPORT_STREAM* transport_stream);

STATUS
    SerialiseDiseqCConfig(_in_ NatEnv *env, DISEQC_MODE *diseqc,
        jobject jObjDiseqc);

STATUS
    DeSerialiseDiseqCConfig(_in_ NatEnv *env, DISEQC_MODE *diseqc,
        jobject jObjDiseqc);

STATUS
    SerialiseNetworkConfig(NatEnv *env, NETWORK_CONFIG *network_config,
        jobject jObjNetworkConfig);
STATUS
    DeSerialiseNetworkConfig(NatEnv *env, NETWORK_CONFIG *network_config,
        jobject jObjNetworkConfig);
STATUS
    SerialiseNetworkInfo(NatEnv* env, NETWORK_INFO* network_info,
        jobject jObjNetworkInfo);
STATUS
    DeSerialiseNetworkInfo(NatEnv* env, NETWORK_INFO* network_info,
        jobject jObjNetworkInfo);
STATUS
    SerialiseLNBConfig(NatEnv* env, LNB_CONFIG_EX* lnb_config,
        jobject jObjLNBConfig);
STATUS
    DeSerialiseLNBConfig(NatEnv* env, LNB_CONFIG_EX* lnb_config,
        jobject jObjLNBConfig);

STATUS
	SerialiseIPDeliveryFromTSObj(NatEnv *env, jobject jObjTransportStream,
		IP_DELIVERY* ip_delivery_desc);

STATUS
	SerialiseIPDeliveryFromNetworkConfigObj(NatEnv *env, jobject jObjNetworkConfig,
		IP_DELIVERY* ip_delivery_desc);

STATUS
	SerialiseIPDeliveryFromNetworkInfoObj(NatEnv *env, jobject jObjNetworkInfo,
		IP_DELIVERY* ip_delivery_desc);

STATUS
	SerialiseIPDeliveryFromIPDelObj(NatEnv *env, jobject jObjIPDeliveryDesc,
		IP_DELIVERY* ip_delivery_desc);


STATUS
	DeSerialiseIPDelivery(NatEnv* env, jobject jObjIPDeliveryDesc,
		IP_DELIVERY* ip_delivery_desc);

STATUS
    SerialiseTerrestrialDelivery(NatEnv *env, jobject jObjTerDeliveryDesc,
            TERRESTRIAL_DELIVERY* ter_delivery_desc);
STATUS
    DeSerialiseTerrestrialDelivery(NatEnv *env, jobject jObjTerDeliveryDesc,
            TERRESTRIAL_DELIVERY* ter_delivery_desc);

STATUS
    SerialiseTerrestrial2Delivery(NatEnv *env, jobject jObjTerDeliveryDesc,
                                                     T2_TERRESTRIAL_DELIVERY* ter2_delivery_desc);

STATUS
    DeSerialiseTerrestrial2Delivery(NatEnv *env, jobject jObjTerDeliveryDesc,
                                                         T2_TERRESTRIAL_DELIVERY* ter2_delivery_desc);

#define NATTRANSPORTSTREAM_natSetSignalLockCallback                         \
        Java_com_nds_core_epg_system_transportstream_TransportStreamManagerImpl_natSetSignalLockCallback

#define NATTRANSPORTSTREAM_natSetSignalQualityCallback                      \
        Java_com_nds_core_epg_system_transportstream_TransportStreamManagerImpl_natSetSignalQualityCallback

#define NATTRANSPORTSTREAM_natSetSignalQualityExCallback                      \
        Java_com_nds_core_epg_system_transportstream_TransportStreamManagerImpl_natSetSignalQualityExCallback

#define NATTRANSPORTSTREAM_natSetSignalInformationCallback                      \
        Java_com_nds_core_epg_system_transportstream_TransportStreamManagerImpl_natSetSignalInformationCallback

#define NATTRANSPORTSTREAM_natSetNetworkScanCallback            \
        Java_com_nds_core_epg_system_transportstream_TransportStreamManagerImpl_natSetNetworkScanCallback

#define NATTRANSPORTSTREAM_natGetClientNetworkConfig                        \
        Java_com_nds_core_epg_system_transportstream_NetworkConfigImpl_natGetClientNetworkConfig

#define NATTRANSPORTSTREAM_natGetClientNetworkConfigByCountry \
    Java_com_nds_core_epg_system_transportstream_NetworkConfigImpl_natGetClientNetworkConfigByCountry

#define NATTRANSPORTSTREAM_natGetClientNetworkConfigListSize                \
        Java_com_nds_core_epg_system_transportstream_NetworkConfigListImpl_natGetClientNetworkConfigListSize

#define NATTRANSPORTSTREAM_natGetClientNetworkConfigListSizeByCountry \
    Java_com_nds_core_epg_system_transportstream_NetworkConfigListImpl_natGetClientNetworkConfigListSizeByCountry

#define NATTRANSPORTSTREAM_natGetClientNetworkDeliveryDescriptorTypeEx      \
        Java_com_nds_core_epg_system_transportstream_NetworkConfigImpl_natGetClientNetworkDeliveryDescriptorTypeEx

#define NATTRANSPORTSTREAM_natStopNetworkSearch                 \
        Java_com_nds_core_epg_system_transportstream_TransportStreamManagerImpl_natStopNetworkSearch

#define NATTRANSPORTSTREAM_natStartHomeNetworkAutoSearch                 \
        Java_com_nds_core_epg_system_transportstream_TransportStreamManagerImpl_natStartHomeNetworkAutoSearch

#define NATTRANSPORTSTREAM_natStartNetworkScan			\
		Java_com_nds_core_epg_system_transportstream_TransportStreamManagerImpl_natStartNetworkScan

#define NATTRANSPORTSTREAM_natStartNetworkScanOnNIT			\
		Java_com_nds_core_epg_system_transportstream_TransportStreamManagerImpl_natStartNetworkScanOnNIT

#define NATTRANSPORTSTREAM_natGetClientNetworkTransportStreamListSize       \
        Java_com_nds_core_epg_system_transportstream_TransportStreamListImpl_natGetClientNetworkTransportStreamListSize

#define NATTRANSPORTSTREAM_natGetClientNetworkDeliveryDescriptorType        \
        Java_com_nds_core_epg_system_transportstream_TransportStreamListImpl_natGetClientNetworkDeliveryDescriptorType

#define NATTRANSPORTSTREAM_natGetClientNetworkDeliveryDescriptor            \
        Java_com_nds_core_epg_system_transportstream_TransportStreamListImpl_natGetClientNetworkDeliveryDescriptor

#define NATTRANSPORTSTREAM_natGetClientNetworkTransportStream               \
        Java_com_nds_core_epg_system_transportstream_TransportStreamListImpl_natGetClientNetworkTransportStream

#define NATTRANSPORTSTREAM_natGetTunerStatus                                \
        Java_com_nds_core_epg_system_transportstream_TransportStreamManagerImpl_natGetTunerStatus

#define NATTRANSPORTSTREAM_natGetCurrentTunerStatus                                \
        Java_com_nds_core_epg_system_transportstream_TransportStreamManagerImpl_natGetCurrentTunerStatus

#define NATTRANSPORTSTREAM_natTuneToTransportStream                         \
        Java_com_nds_core_epg_system_transportstream_TransportStreamManagerImpl_natTuneToTransportStream

#define NATTRANSPORTSTREAM_natTuneToLNBConfig                               \
        Java_com_nds_core_epg_system_transportstream_TransportStreamManagerImpl_natTuneToLNBConfig

#define NATTRANSPORTSTREAM_natTuneToDiSeqcConfig                            \
        Java_com_nds_core_epg_system_transportstream_TransportStreamManagerImpl_natTuneToDiSeqcConfig

#define NATTRANSPORTSTREAM_natTuneToNetworkInfo                             \
        Java_com_nds_core_epg_system_transportstream_TransportStreamManagerImpl_natTuneToNetworkInfo

#define NATTRANSPORTSTREAM_natEnableSignalQualityMonitoring                 \
        Java_com_nds_core_epg_system_transportstream_TransportStreamManagerImpl_natEnableSignalQualityMonitoring

#define NATTRANSPORTSTREAM_natEnableSignalQualityExMonitoring                 \
        Java_com_nds_core_epg_system_transportstream_TransportStreamManagerImpl_natEnableSignalQualityExMonitoring

#define NATTRANSPORTSTREAM_natCheckSignalSourceMask				\
        Java_com_nds_core_epg_system_transportstream_TransportStreamManagerImpl_natCheckSignalSourceMask

#define NATTRANSPORTSTREAM_natEnableSignalInformationMonitoring				\
		Java_com_nds_core_epg_system_transportstream_TransportStreamManagerImpl_natEnableSignalInformationMonitoring

#define NATTRANSPORTSTREAM_natDisableSignalInformationMonitoring				\
		Java_com_nds_core_epg_system_transportstream_TransportStreamManagerImpl_natDisableSignalInformationMonitoring

/************* Network ID and Network Name *****************/

#define NATTRANSPORTSTREAM_natGetNetworkName                \
        Java_com_nds_core_epg_system_transportstream_TransportStreamManagerImpl_natGetNetworkName

#define NATTRANSPORTSTREAM_natGetSatelliteName                 \
        Java_com_nds_core_epg_system_transportstream_TransportStreamManagerImpl_natGetSatelliteName

#define NATPERSISTENTSTORE_natCreateUserbandConfigListCache		\
		Java_com_nds_core_epg_system_transportstream_UserBandConfigListImpl_natCreateUserbandConfigListCache

#define NATTRANSPORTSTREAM_natGetActiveDeliveryDescriptor		\
		Java_com_nds_core_epg_system_transportstream_ActiveTransportStreamInfoImpl_natGetActiveDeliveryDescriptor

#define NATTRANSPORTSTREAM_natGetIPDescriptorInfo		\
		Java_com_nds_core_epg_system_transportstream_ActiveTransportStreamInfoImpl_natGetIPDescriptorInfo

#define NATTRANSPORTSTREAM_natGetActiveTransportStreamInfo		\
		Java_com_nds_core_epg_system_transportstream_ActiveTransportStreamInfoImpl_natGetActiveTransportStreamInfo

#define NATTRANSPORTSTREAM_natIsHomeTransponderActive		\
		Java_com_nds_core_epg_system_transportstream_ActiveTransportStreamInfoImpl_natIsHomeTransponderActive

#define NATTRANSPORTSTREAM_natGetDeliveryDescFromTransportStream	\
		Java_com_nds_core_epg_system_transportstream_TransportStreamManagerImpl_natGetDeliveryDescFromTransportStream

#define NATTRANSPORTSTREAM_natGetTSBufferLevel	\
		Java_com_nds_core_epg_system_transportstream_TransportStreamManagerImpl_natGetTSBufferLevel

#define NATTRANSPORTSTREAM_natSetTSBufferThresholdCallback	\
		Java_com_nds_core_epg_system_transportstream_TransportStreamManagerImpl_natSetTSBufferThresholdCallback

#define NATTRANSPORTSTREAM_natIsHomeNetworkFound		\
		Java_com_nds_core_epg_system_transportstream_TransportStreamManagerImpl_natIsHomeNetworkFound

#define NATTRANSPORTSTREAM_natIsNetworkScanInProgress		\
		Java_com_nds_core_epg_system_transportstream_TransportStreamManagerImpl_natIsNetworkScanInProgress

#define NATTRANSPORTSTREAM_natIsServiceFoundInLastScan    \
        Java_com_nds_core_epg_system_transportstream_TransportStreamManagerImpl_natIsServiceFoundInLastScan

#define NATTRANSPORTSTREAM_natAddSupplementaryNetworkInformation		\
		Java_com_nds_core_epg_system_transportstream_TransportStreamManagerImpl_natAddSupplementaryNetworkInformation

#define NATTRANSPORTSTREAM_natRegisterHomeTSForSIMonitoring   \
		Java_com_nds_core_epg_system_transportstream_TransportStreamManagerImpl_natRegisterHomeTSForSIMonitoring

#if 0
#define NATTRANSPORTSTREAM_natGetHomeTSServiceLocator   \
        Java_com_nds_core_epg_system_transportstream_TransportStreamManagerImpl_natGetHomeTSServiceLocator
#endif

/************* IP *****************/

#define NATTRANSPORTSTREAM_natGetIPDescriptorType			\
		Java_com_nds_core_epg_system_transportstream_IPDeliveryDescriptorImpl_natGetIPDescriptorType

#define NATTRANSPORTSTREAM_natGetMaxHostNameSize			\
		Java_com_nds_epg_system_transportstream_IPHostNameDescriptor_natGetMaxHostNameSize

#define NATTRANSPORTSTREAM_natGetRegioncode			\
		Java_com_nds_core_epg_system_transportstream_TransportStreamManagerImpl_natGetRegioncode


#define NATTRANSPORTSTREAM_natGetFrontEndType \
    Java_com_nds_core_epg_system_transportstream_TransportStreamManagerImpl_natGetFrontEndType

#define NATTRANSPORTSTREAM_natGetDescriptorInfo \
		Java_com_nds_core_TransportStreamUtil_natGetDescriptorInfo

#define NATTRANSPORTSTREAM_natSetDeliveryParameters \
		Java_com_nds_core_TransportStreamUtil_natSetDeliveryParameters

#define NATTRANSPORTSTREAM_natClearDeliveryParameters \
		Java_com_nds_core_TransportStreamUtil_natClearDeliveryParameters

#define NATTRANSPORTSTREAM_natGetFilteredTransportStreamListSize     \
        Java_com_nds_core_epg_system_transportstream_TransportStreamListImpl_natGetFilteredTransportStreamListSize

#define NATTRANSPORTSTREAM_natGetFilteredTransportStream     \
        Java_com_nds_core_epg_system_transportstream_TransportStreamListImpl_natGetFilteredTransportStream

#define NATTRANSPORTSTREAM_natGetDeliveryTagAtIndex \
        Java_com_nds_core_epg_system_transportstream_TransportStreamListImpl_natGetDeliveryTagAtIndex

#ifdef FEATURE_SWM_SUPPORT
#define NATTRANSPORTSTREAM_natStartSwmDetection \
    Java_com_nds_core_epg_system_transportstream_TransportStreamManagerImpl_natStartSwmDetection

#define NATTRANSPORTSTREAM_natStopSwmDetection \
    Java_com_nds_core_epg_system_transportstream_TransportStreamManagerImpl_natStopSwmDetection

#define NATTRANSPORTSTREAM_natSetSwmStatusCallback \
    Java_com_nds_core_epg_system_transportstream_TransportStreamManagerImpl_natSetSwmStatusCallback
#endif /* FEATURE_SWM_SUPPORT */

#ifdef FEATURE_HYBRID_SINGLE_BOQUET_WITH_MULTICAST
#define NATTRANSPORTSTREAM_natRegisterSecondaryTransportStream \
    Java_com_nds_core_epg_system_transportstream_TransportStreamManagerImpl_natRegisterSecondaryTransportStream
#endif /* FEATURE_HYBRID_SINGLE_BOQUET_WITH_MULTICAST */

#define NATTRANSPORTSTREAM_natGetSearchSignalInformation \
    Java_com_nds_core_epg_system_transportstream_TransportStreamManagerImpl_natGetSearchSignalInformation

#define NATTRANSPORTSTREAM_natGetSearchTSLockStatus \
    Java_com_nds_core_epg_system_transportstream_TransportStreamManagerImpl_natGetSearchTSLockStatus

#define NATTRANSPORTSTREAM_natGetSearchIPDescriptorInfo \
    Java_com_nds_core_epg_system_transportstream_TransportStreamManagerImpl_natGetSearchIPDescriptorInfo

#define NATTRANSPORTSTREAM_natGetSearchDeliveryDescTag \
    Java_com_nds_core_epg_system_transportstream_TransportStreamManagerImpl_natGetSearchDeliveryDescTag

#define NATTRANSPORTSTREAM_natGetSearchDeliveryDesc \
    Java_com_nds_core_epg_system_transportstream_TransportStreamManagerImpl_natGetSearchDeliveryDesc

#define NATTRANSPORTSTREAM_natStartNetworkPortMapping \
    Java_com_nds_core_epg_system_transportstream_TransportStreamManagerImpl_natStartNetworkPortMapping

#define NATTRANSPORTSTREAM_natGetNetworkPortMappedInfo \
    Java_com_nds_core_epg_system_transportstream_TransportStreamManagerImpl_natGetNetworkPortMappedInfo

#define NATTRANSPORTSTREAM_natGetNetworkPortMappedCount \
    Java_com_nds_core_epg_system_transportstream_TransportStreamManagerImpl_natGetNetworkPortMappedCount

#endif

