/******************************************************************************
	Copyright 	: NDS 2010. All rights reserved.
	Author 		: Ovidiu BELDIE
	Purpose 	: SNMP data model definitions
	Created		: 20/01/2010
******************************************************************************/
#include <stdio.h>
#include <string.h>
#include "utils.h"
#include "ber.h"
#include "snmp_data_m.h"
#include "snmp_main.h"
#include "pan_params.h"
#include "dcf.h"
#ifdef _TEST_
#include "CUnit/Basic.h"
#endif

#define SNMP_TRIGGER_VALUE_MAX_SIZE				8
#define OID_PREFIX 								".1.3.6.1.4.1.8797.4.4.1.2."
#define	OID_STR_MAX_SIZE						32
#define	SNMP_MAX_NB_THRESHOLD_VALS_PER_PARAM	2

#define MAX_MASK SNMP_AGG_PARAM_MASK(SNMP_AGG_MAX)
#define MIN_MASK SNMP_AGG_PARAM_MASK(SNMP_AGG_MIN)
#define AVG_MASK SNMP_AGG_PARAM_MASK(SNMP_AGG_AVG)

typedef struct param_struct {
	char* 	oid;
	int		id;
	char*	name;
	char	data_type;
	char	boot_trap; /* 1 if included in boot trap 0 otherwise */
}param_struct_t;

static char		s_oid_complete	[OID_STR_MAX_SIZE+1];

/**
 *
 */
static param_struct_t 	s_param_def_tab[] = {
//	 oid			id												name						data_type		boot_trap
	//identification
	{"2",  PAN_PARAM_S_FIRMWARE_VERSION,				"firmwareVersion",				 BER_OCTET_STR,  1},
	{"3",  PAN_PARAM_S_STB_IP,						  "stbIp",						   BER_OCTET_STR,  1},
	{"4",  PAN_PARAM_S_STB_NETMASK,					 "stbNetmask",					  BER_OCTET_STR,  1},
	{"5",  PAN_PARAM_S_GATEWAY_IP,					  "gatewayIp",					   BER_OCTET_STR,  1},
	{"6",  PAN_PARAM_S_DNS_IP,						  "dnsIp",						   BER_OCTET_STR,  1},
	{"8",  PAN_PARAM_S_SERIAL_NUMBER,				   "serialNumber",					BER_OCTET_STR,  1},
	{"9",  SNMP_VIRTAUL_PARAM_SEND_REASON,			  "trapSendReason",				  BER_OCTET_STR,  1},
	{"10", SNMP_VIRTAUL_PARAM_ERROR_CODE,			   "errorCode",					   BER_INTEGER,	1},
	{"11", SNMP_VIRTAUL_PARAM_ERROR_DESC,			   "errorDescription",				BER_OCTET_STR,  1},
	{"12", PAN_PARAM_S_DHCP_LEASE_TIMESTART,			"dhcpLeaseTimeStart",			  BER_OCTET_STR,  1},
	{"13", PAN_PARAM_S_DHCP_LEASE_TIMEEND,			  "dhcpLeaseTimeEnd",				BER_OCTET_STR,  1},
	{"14", PAN_PARAM_S_NTP_SERVER_IP,				   "ntpServerIp",					 BER_OCTET_STR,  0},
	{"15", PAN_PARAM_U_FPS_CURRENT,					 "fpsCurrent",					  BER_INTEGER,	0},
	{"16", PAN_PARAM_U_FPS_CURRENT|MIN_MASK,			"fpsMinimum",					  BER_INTEGER,	0},
	{"17", PAN_PARAM_U_FPS_CURRENT|AVG_MASK,			"fpsAverage",					  BER_INTEGER,	0},
	{"18", PAN_PARAM_U_FPS_CURRENT|MAX_MASK,					"fpsMaximum",					  BER_INTEGER,	0},
	{"19", PAN_PARAM_U_VIDEO_DEC_ERRORS_10S_CURRENT,	"videoDecErrors10sCurrent",			BER_INTEGER, 0},
	{"20", PAN_PARAM_U_VIDEO_DEC_ERRORS_10S_CURRENT|MIN_MASK, "videoDecErrors10sMinimum", BER_INTEGER, 0},
	{"21", PAN_PARAM_U_VIDEO_DEC_ERRORS_10S_CURRENT|AVG_MASK,	"videoDecErrors10sAverage",		BER_INTEGER,	0},
	{"22", PAN_PARAM_U_VIDEO_DEC_ERRORS_10S_CURRENT|MAX_MASK,	"videoDecErrors10sMaximum",		BER_INTEGER,	0},
	{"23", PAN_PARAM_U_VIDEO_DEC_ERRORS_60S_CURRENT,	"videoDecErrors60sCurrent",		BER_INTEGER,	0},
	{"24", PAN_PARAM_U_VIDEO_DEC_ERRORS_60S_CURRENT|MIN_MASK,	"videoDecErrors60sMinimum",		BER_INTEGER,	0},
	{"25", PAN_PARAM_U_VIDEO_DEC_ERRORS_60S_CURRENT|AVG_MASK,	"videoDecErrors60sAverage",		BER_INTEGER,	0},
	{"26", PAN_PARAM_U_VIDEO_DEC_ERRORS_60S_CURRENT|MAX_MASK,	"videoDecErrors60sMaximum",		BER_INTEGER,	0},
	{"27", PAN_PARAM_U_CPU_USAGE_CURRENT,				"cpuLoadCurrent",				  BER_INTEGER,	0},
	{"28", PAN_PARAM_U_CPU_USAGE_CURRENT|AVG_MASK,				"cpuLoadAverage",				  BER_INTEGER,	0},
	{"29", PAN_PARAM_U_CPU_USAGE_CURRENT|MIN_MASK,				"cpuLoadMinimum",				  BER_INTEGER,	0},
	{"30", PAN_PARAM_U_CPU_USAGE_CURRENT|MAX_MASK,				"cpuLoadMaximum",				  BER_INTEGER,	0},
	{"31", PAN_PARAM_U_MEM_USAGE_CURRENT,			   "memUsageCurrent",				 BER_INTEGER,	0},
	{"32", PAN_PARAM_U_MEM_USAGE_CURRENT|MIN_MASK,			   "memUsageMinimum",				 BER_INTEGER,	0},
	{"33", PAN_PARAM_U_MEM_USAGE_CURRENT|AVG_MASK,			   "memUsageAverage",				 BER_INTEGER,	0},
	{"34", PAN_PARAM_U_MEM_USAGE_CURRENT|MAX_MASK,			   "memUsageMaximum",				 BER_INTEGER,	0},
	{"35", PAN_PARAM_U_VIDEO_BUFFER_LEVEL_CURRENT,	  "videoBufferLevelCurrent",		 BER_INTEGER,	0},
	{"36", PAN_PARAM_U_VIDEO_BUFFER_LEVEL_CURRENT|MIN_MASK,	  "videoBufferLevelMinimum",		 BER_INTEGER,	0},
	{"37", PAN_PARAM_U_VIDEO_BUFFER_LEVEL_CURRENT|AVG_MASK,	  "videoBufferLevelAverage",		 BER_INTEGER,	0},
	{"38", PAN_PARAM_U_VIDEO_BUFFER_LEVEL_CURRENT|MAX_MASK,	  "videoBufferLevelMaximum",		 BER_INTEGER,	0},
	{"39", PAN_PARAM_U_AUDIO_BUFFER_LEVEL_CURRENT,	  "audioBufferLevelCurrent",		 BER_INTEGER,	0},
	{"40", PAN_PARAM_U_AUDIO_BUFFER_LEVEL_CURRENT|MIN_MASK,	  "audioBufferLevelMinimum",		 BER_INTEGER,	0},
	{"41", PAN_PARAM_U_AUDIO_BUFFER_LEVEL_CURRENT|AVG_MASK,	  "audioBufferLevelAverage",		 BER_INTEGER,	0},
	{"42", PAN_PARAM_U_AUDIO_BUFFER_LEVEL_CURRENT|MAX_MASK,	  "audioBufferLevelMaximum",		 BER_INTEGER,	0},
	{"43", PAN_PARAM_B_AUDIO_PRESENCE,				  "audioPresence",				   BER_INTEGER,	0},
	{"44", PAN_PARAM_U_HD_TEMPERATURE,				  "hdTemperature",				   BER_INTEGER,	1},
	{"45", PAN_PARAM_S_ACCOUNTID,					   "accountId",					   BER_OCTET_STR,  1},
	{"46", PAN_PARAM_S_CURRENT_TIME,					"currentTime",					 BER_OCTET_STR,  1},
	{"47", PAN_PARAM_S_TIME_OFFSET,					 "timeOffset",					  BER_OCTET_STR,  1},
	{"48", PAN_PARAM_S_STB_MODEL,					   "stbModel",						BER_OCTET_STR,  1},
	{"49", PAN_PARAM_S_STB_FIRMWARE_REV,				"stbFirmwareRev",				  BER_OCTET_STR,  1},
	{"50", PAN_PARAM_S_BOOT_LOADER_REV,				 "bootLoaderRev",				   BER_OCTET_STR,  1},
	{"51", PAN_PARAM_S_MACADDRESS,					  "currentMacAddress",			   BER_OCTET_STR,  1},
	{"52", PAN_PARAM_S_MACADDRESS_1,					"macAddress1",					 BER_OCTET_STR,  1},
	{"53", PAN_PARAM_S_MACADDRESS_2,					"macAddress2",					 BER_OCTET_STR,  1},
	{"54", PAN_PARAM_S_MACADDRESS_3,					"macAddress3",					 BER_OCTET_STR,  1},
	{"55", PAN_PARAM_S_MACADDRESS_4,					"macAddress4",					 BER_OCTET_STR,  1},
	{"56", PAN_PARAM_S_MACADDRESS_5,					"macAddress5",					 BER_OCTET_STR,  1},
	{"57", PAN_PARAM_U_CHASSIS_TEMPERATURE,			 "chassisTemperature",			  BER_INTEGER,	1},
	{"58", PAN_PARAM_U_CHASSIS_FAN_SPEED,			   "chassisFanSpeed",				 BER_INTEGER,	1},
	{"59", PAN_PARAM_U_TV_MODE_IN_USE,				  "tvModeInUse",					 BER_INTEGER,	0},
	{"60", PAN_PARAM_U_V_FACTOR,						"vFactor",						 BER_INTEGER,	0},
	{"61", PAN_PARAM_U_MOS_V,						   "mosV",							BER_INTEGER,	0},
	{"62", PAN_PARAM_U_MOS_A,						   "mosA",							BER_INTEGER,	0},
	{"63", PAN_PARAM_U_TS_SYNC_LOSS,					"tsSyncLoss",					  BER_INTEGER,	0},
	{"64", PAN_PARAM_B_PMT_ERROR,					   "pmtError",						BER_INTEGER,	0},
	{"65", PAN_PARAM_U_SYNC_BYTE_ERROR,				 "syncByteError",				   BER_INTEGER,	0},
	{"66", PAN_PARAM_U_PID_ERROR,					   "pidError",						BER_INTEGER,	0},
	{"67", PAN_PARAM_U_CONTINUITY_COUNT_ERROR_CURRENT|MAX_MASK,  "continuityCountErrorMaximum",	 BER_INTEGER,	0},
	{"68", PAN_PARAM_U_CONTINUITY_COUNT_ERROR_CURRENT|MIN_MASK,  "continuityCountErrorMinimum",	 BER_INTEGER,	0},
	{"69", PAN_PARAM_U_CONTINUITY_COUNT_ERROR_CURRENT|AVG_MASK,  "continuityCountErrorAvgerage",	BER_INTEGER,	0},
	{"70", PAN_PARAM_B_PAT_ERROR,					   "patError",						BER_INTEGER,	0},
	{"71", PAN_PARAM_U_TRANSPORT_ERROR,				 "transportError",				  BER_INTEGER,	0},
	{"72", PAN_PARAM_U_PCR_REPETITION_ERROR,			"pcrRepetitionError",			  BER_INTEGER,	0},
	{"73", PAN_PARAM_U_PCR_DISCONTINUITY_ERROR,		 "pcrDiscontinuityError",		   BER_INTEGER,	0},
	{"74", PAN_PARAM_U_PCR_ACCURACY_ERROR,			  "pcrAccuracyError",				BER_INTEGER,	0},
	{"75", PAN_PARAM_U_PTS_ERROR,					   "ptsErrorCatError",				BER_INTEGER,	0},
	{"76", PAN_PARAM_U_SI_REPETITION_ERROR,			 "siRepetitionError",			   BER_INTEGER,	0},
	{"77", PAN_PARAM_B_SDT_ACTUAL_ERROR,				"sdtActualError",				  BER_INTEGER,	0},
	{"78", PAN_PARAM_B_EIT_ACTUAL_ERROR,				"eitActualError",				  BER_INTEGER,	0},
	{"79", PAN_PARAM_B_RST_ERROR,					   "rstError",						BER_INTEGER,	0},
	{"80", PAN_PARAM_U_TDT_ERROR,					   "tdtError",						BER_INTEGER,	0},
	{"81", PAN_PARAM_U_SATTELITE_SIGNAL_POWER,		  "satteliteSignalPower",			BER_INTEGER,	0},
	{"82", PAN_PARAM_U_SATTELITE_SIGNALTO_NOISE_RATIO,  "satteliteSignalToNoiseRatio",	 BER_INTEGER,	0},
	{"83", PAN_PARAM_U_SATTELITE_BIT_ERROR_RATE,		"satteliteBitErrorRate",		   BER_INTEGER,	0},
	{"84", PAN_PARAM_U_HARD_DISK_CONNECTED,			 "hardDiskConnected",			   BER_INTEGER,	1},
	{"85", PAN_PARAM_U_HARD_DISK_USAGE,				 "hardDiskUsage",				   BER_INTEGER,	1},
	{"86", PAN_PARAM_B_DECRYPTION_PROBLEM,			  "decryptionProblem",			   BER_INTEGER,	0},
	{"87", PAN_PARAM_U_OUT_PUT_IN_USE,				  "outputInUse",					 BER_INTEGER,	0},
	{"88", PAN_PARAM_U_CURRENT_BIT_RATE,				"currentBitrate",				  BER_INTEGER,	1},
	{"89", PAN_PARAM_S_NDS_CHIPID,					  "ndsChipId",					   BER_OCTET_STR,  1},
	{"90", PAN_PARAM_S_NDS_KEY_NUMBER,				  "ndsKeyNumber",					BER_OCTET_STR,  0},
	{NULL, 0, NULL, 0, 0}
};

static int s_nbParamsDefined = 0;

/******************************************************************************
 * Public functions
 *****************************************************************************/
/**
 *
 */
void snmp_data_m_init(void){
	param_struct_t* 	oid_def	= s_param_def_tab;
	while(oid_def->oid){
		s_nbParamsDefined++;
		oid_def++;
	}
}

/**
 * @brief Gets the parameter's SNMP OID
 * @param [in] parameter identifier (used as default index in the table)
 * @return OID string
 */
char* snmp_data_m_get_oid(int index){
	strcpy(s_oid_complete, OID_PREFIX);
	strcat(s_oid_complete, s_param_def_tab[index].oid);
	return s_oid_complete;
}

/**
 * @brief Gets the parameter's name
 * @param [in] parameter identifier (used as default index in the table)
 * @return name string
 */
const char* snmp_data_m_get_name(int i)
{
	return s_param_def_tab[i].name;
}

/**
 * @brief Gets the parameter's data type's identifier
 * @param [in] parameter identifier (used as default index in the table)
 * @return parameter data type's identifier
 */
char snmp_data_m_get_data_type(int index){
	return s_param_def_tab[index].data_type;
}

/**
 * @brief Gets the number of parameters defined in the datamodel
 * @return the number of parameters defined in the datamodel
 */
int snmp_data_m_get_nb_params(void){
	return s_nbParamsDefined;
}

/**
 * @brief Searches a parameter name in the datamodel table
 * @param [in] param_name name of the parameter
 * @return index of the parameter or -1 if not found
 */
int snmp_data_m_find_param_id_by_name(char* param_name){
	param_struct_t*		param = s_param_def_tab;
	int	i = 0;

	while (param->oid){
		if (strcmp(param_name, param->name) == 0){
			return i;
		}
		param++;
		i++;
	}
	return -1;
}

/**
 * @brief Finds the index of a parameter in the datamodel table
 * @param [in] param_id ID of the parameter
 * @return index of the parameter or -1 if parameter not found
 * Unit tested
 */
int snmp_data_m_oid_get_param_index(int param_id){
	param_struct_t*		param;
	int	i = 0;

	param = s_param_def_tab;
	while (param->oid){
		if (param->id == param_id){
			return i;
		}
		i++;
		param++;
	}
	return -1;
}

int snmp_data_m_oid_get_param_id(int index){
	if((index >= 0) && (index < s_nbParamsDefined))
	{
		return s_param_def_tab[index].id;
	}

	return 0;
}

int snmp_data_m_param_in_boot_trap(int param_index){
	if((param_index >= 0) && (param_index < s_nbParamsDefined))
	{
		return (int)(s_param_def_tab[param_index].boot_trap);
	}

	return 0;
}

#ifdef _TEST_

/**
 *
 */
void test_oid_get_param_index(){
	int index;

	index = snmp_data_m_oid_get_param_index(PAN_PARAM_U_ERROR_CODE);
	CU_ASSERT_EQUAL(index, 20);

	index = snmp_data_m_oid_get_param_index(PAN_PARAM_S_SERIAL_NUMBER);
	CU_ASSERT_EQUAL(index, 17);

	index = snmp_data_m_oid_get_param_index(1000);
	CU_ASSERT_EQUAL(index, -1);
}

#endif // _TEST_

#ifdef NEW_MIB
1.3.6.1.4.1.8797.4.4.1.2.1 stbType
1.3.6.1.4.1.8797.4.4.1.2.2 firmwareVersion
1.3.6.1.4.1.8797.4.4.1.2.3 stbIp
1.3.6.1.4.1.8797.4.4.1.2.4 stbNetmask
1.3.6.1.4.1.8797.4.4.1.2.5 gatewayIp
1.3.6.1.4.1.8797.4.4.1.2.6 dnsIp
1.3.6.1.4.1.8797.4.4.1.2.7 macAddress
1.3.6.1.4.1.8797.4.4.1.2.8 serialNumber
1.3.6.1.4.1.8797.4.4.1.2.9 trapSendReason
1.3.6.1.4.1.8797.4.4.1.2.10 errorCode
1.3.6.1.4.1.8797.4.4.1.2.11 errorDescription
1.3.6.1.4.1.8797.4.4.1.2.12 dhcpLeaseTimeStart
1.3.6.1.4.1.8797.4.4.1.2.13 dhcpLeaseTimeEnd
1.3.6.1.4.1.8797.4.4.1.2.14 ntpServerIP
1.3.6.1.4.1.8797.4.4.1.2.15 fpsCurrent
1.3.6.1.4.1.8797.4.4.1.2.16 fpsMinimum
1.3.6.1.4.1.8797.4.4.1.2.17 fpsAverage
1.3.6.1.4.1.8797.4.4.1.2.18 fpsMaximum
1.3.6.1.4.1.8797.4.4.1.2.19 videoDecErrors10sCurrent
1.3.6.1.4.1.8797.4.4.1.2.20 videoDecErrors10sMinimum
1.3.6.1.4.1.8797.4.4.1.2.21 videoDecErrors10sAverage
1.3.6.1.4.1.8797.4.4.1.2.22 videoDecErrors10sMaximum
1.3.6.1.4.1.8797.4.4.1.2.23 videoDecErrors60sCurrent
1.3.6.1.4.1.8797.4.4.1.2.24 videoDecErrors60sMinimum
1.3.6.1.4.1.8797.4.4.1.2.25 videoDecErrors60sAverage
1.3.6.1.4.1.8797.4.4.1.2.26 videoDecErrors60sMaximum
1.3.6.1.4.1.8797.4.4.1.2.27 cpuLoadCurrent
1.3.6.1.4.1.8797.4.4.1.2.28 cpuLoadAverage
1.3.6.1.4.1.8797.4.4.1.2.29 cpuLoadMinimum
1.3.6.1.4.1.8797.4.4.1.2.30 cpuLoadMaximum
1.3.6.1.4.1.8797.4.4.1.2.31 memUsageCurrent
1.3.6.1.4.1.8797.4.4.1.2.32 memUsageMinimum
1.3.6.1.4.1.8797.4.4.1.2.33 memUsageAverage
1.3.6.1.4.1.8797.4.4.1.2.34 memUsageMaximum
1.3.6.1.4.1.8797.4.4.1.2.35 videoBufferLevelCurrent
1.3.6.1.4.1.8797.4.4.1.2.36 videoBufferLevelMinimum
1.3.6.1.4.1.8797.4.4.1.2.37 videoBufferLevelAverage
1.3.6.1.4.1.8797.4.4.1.2.38 videoBufferLevelMaximum
1.3.6.1.4.1.8797.4.4.1.2.39 audioBufferLevelCurrent
1.3.6.1.4.1.8797.4.4.1.2.40 audioBufferLevelMinimum
1.3.6.1.4.1.8797.4.4.1.2.41 audioBufferLevelAverage
1.3.6.1.4.1.8797.4.4.1.2.42 audioBufferLevelMaximum
1.3.6.1.4.1.8797.4.4.1.2.43 audioPresence
1.3.6.1.4.1.8797.4.4.1.2.44 hdTemperature
1.3.6.1.4.1.8797.4.4.1.2.45 accountId
1.3.6.1.4.1.8797.4.4.1.2.46 currentTime
1.3.6.1.4.1.8797.4.4.1.2.47 timeOffset
1.3.6.1.4.1.8797.4.4.1.2.48 stbModel
1.3.6.1.4.1.8797.4.4.1.2.49 stbFirmwareRev
1.3.6.1.4.1.8797.4.4.1.2.50 bootLoaderRev
1.3.6.1.4.1.8797.4.4.1.2.51 currentMacAddress
1.3.6.1.4.1.8797.4.4.1.2.52 macAdress1
1.3.6.1.4.1.8797.4.4.1.2.53 macAdress2
1.3.6.1.4.1.8797.4.4.1.2.54 macAdress3
1.3.6.1.4.1.8797.4.4.1.2.55 macAdress4
1.3.6.1.4.1.8797.4.4.1.2.56 macAdress5
1.3.6.1.4.1.8797.4.4.1.2.57 chassisTemperature
1.3.6.1.4.1.8797.4.4.1.2.58 chassisFanSpeed
1.3.6.1.4.1.8797.4.4.1.2.59 tvModeInUse
1.3.6.1.4.1.8797.4.4.1.2.60 vfactor
1.3.6.1.4.1.8797.4.4.1.2.61 mosV
1.3.6.1.4.1.8797.4.4.1.2.62 mosA
1.3.6.1.4.1.8797.4.4.1.2.63 tsSyncLoss
1.3.6.1.4.1.8797.4.4.1.2.64 pmtError
1.3.6.1.4.1.8797.4.4.1.2.65 syncByteError
1.3.6.1.4.1.8797.4.4.1.2.66 pidError
1.3.6.1.4.1.8797.4.4.1.2.67 continuityCountErrorMaximum
1.3.6.1.4.1.8797.4.4.1.2.68 continuityCountErrorMinimum
1.3.6.1.4.1.8797.4.4.1.2.69 continuityCountErrorAverage
1.3.6.1.4.1.8797.4.4.1.2.70 patError
1.3.6.1.4.1.8797.4.4.1.2.71 transportError
1.3.6.1.4.1.8797.4.4.1.2.72 pcrRepetitionError
1.3.6.1.4.1.8797.4.4.1.2.73 pcrDiscontinuityError
1.3.6.1.4.1.8797.4.4.1.2.74 pcrAccuracyError
1.3.6.1.4.1.8797.4.4.1.2.75 ptsErrorCatError
1.3.6.1.4.1.8797.4.4.1.2.76 siRepetitionError
1.3.6.1.4.1.8797.4.4.1.2.77 sdtActualError
1.3.6.1.4.1.8797.4.4.1.2.78 eitActualError
1.3.6.1.4.1.8797.4.4.1.2.79 rstError
1.3.6.1.4.1.8797.4.4.1.2.80 tdtError
1.3.6.1.4.1.8797.4.4.1.2.81 satteliteSignalPower
1.3.6.1.4.1.8797.4.4.1.2.82 satteliteSignalToNoiseRatio
1.3.6.1.4.1.8797.4.4.1.2.83 satteliteBitErrorRate
1.3.6.1.4.1.8797.4.4.1.2.84 hardDiskConnected
1.3.6.1.4.1.8797.4.4.1.2.85 hardDiskUsage
1.3.6.1.4.1.8797.4.4.1.2.86 decryptionProblem
1.3.6.1.4.1.8797.4.4.1.2.87 outputInUse
1.3.6.1.4.1.8797.4.4.1.2.88 currentBitrate
1.3.6.1.4.1.8797.4.4.1.2.89 ndsChipID
1.3.6.1.4.1.8797.4.4.1.2.90 ndsKeyNumber
#endif

