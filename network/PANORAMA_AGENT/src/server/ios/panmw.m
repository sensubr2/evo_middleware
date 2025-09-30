/*Copyright (c) NDS Limited 2009

P R O P R I E T A R Y & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
*/

#import <stdio.h>
#import <stdlib.h>
#import <string.h>
#import <assert.h>
#import <stdbool.h>
#import <sys/stat.h>
#import <libgen.h>

#import <Foundation/NSDate.h>

#import "pan_params.h"
#import "dcf.h"
#import "tr069_cfg.h"
#import "pan_conf.h"
#import "panmw.h"
#import <Foundation/Foundation.h>

/*=================================================================DEFINITIONS========================================================================*/

#define UNDEFINED [NSNumber numberWithInt :0]

#define MK_ATTR(attr, type, val)         {attr, { .dt = PAN_DATATYPE_##type , { .type = val }}}
#define MK_ATTR_S(attr, val)             MK_ATTR(attr, string, val)
#define MK_ATTR_U(attr, val)             MK_ATTR(attr, uint32, val)

#define ROOTFS_ATTR_INDEX               (0U)
#define STORAGE_DIR_ATTR_INDEX          (1U)
#define ACS_URL_ATTR_INDEX              (2U)
#define CFG_FILE_ATTR_INDEX             (3U)
#define TH_PRIO_ATTR_INDEX              (4U)
#define TH_STK_ATTR_INDEX               (5U)
#define ACS_USR_ATTR_INDEX              (6U)
#define ACS_PASSWD_ATTR_INDEX           (7U)
#define PER_INFORM_ATTR_INDEX           (8U)
#define PER_INFORM_INTERVAL_ATTR_INDEX  (9U)

/* Dictionary keys */

#define CURRENT_FIRST_INDEX             @"currentFirstIndex"
#define LAST_SENT_INDEX                 @"lastSentIndex"
#define NUM_INSTANCES                   @"numInstances"
#define LAST_TS 			            @"lastTS"
#define LAST_TS_COMMITABLE              @"lastTSCommitable"
#define INDEX_STAT_DIC 					@"indexStatDic"
#define EMPTY                           @"e"

typedef enum eParamType {
	PARAM_TYPE_START = 0,
	PARAM_TYPE_VAL,
	PARAM_TYPE_TS,
	PARAM_TYPE_N_INSTANCES,
	PARAM_TYPE_INDEX,
	PARAM_TYPE_END
}eParamType;


/*==============================================================FORWARD FUNCTION DEFINITIONS==========================================================*/

static int        initRootFs(char *fs_root);
static PANMW_STAT getParamInfo(PAN_PARAM param, eParamType *param_type, NSString  **statDicKey);

PANMW_STAT        PAN_Init(char *acs_url);
PANMW_STAT        PAN_Term(void);


/*==============================================================PRIVATE ATTRIBUTES====================================================================*/

/* Main statistics object */

/* Dictionary that keeps track of the lastSentIndex/lastTimeStamp for each param category (e.g. CHANNEL_CHANGE_DURATION) */
static NSDate *s_epoch; 

static bool s_bListCreate = false;

static PANMW_ATTRIB_T attr[] = { 
		MK_ATTR_S(PANMW_ATTR_CODE_S_ROOTFS, ""),
		MK_ATTR_S(PANMW_ATTR_CODE_S_FILES__DEFAULT_STORAGE_DIR, ""),
		MK_ATTR_S(PANMW_ATTR_CODE_S_CWMP_ACS__DEFAULT_URL, "http://10.62.14.241:4444"),
		MK_ATTR_S(PANMW_ATTR_CODE_S_CFG_FILE, ""),
		MK_ATTR_U(PANMW_ATTR_CODE_U_MAIN_THREAD__PRIORITY, 5), 
		MK_ATTR_U(PANMW_ATTR_CODE_U_MAIN_THREAD__STACKSIZE, 32768),
		MK_ATTR_S(PANMW_ATTR_CODE_S_CWMP_ACS__USERNAME, "user"),
		MK_ATTR_S(PANMW_ATTR_CODE_S_CWMP_ACS__PASSWORD, "pass"),
		MK_ATTR_U(PANMW_ATTR_CODE_U_CWMP__PERIODIC_INFORM_ENABLED, 1), 
		MK_ATTR_U(PANMW_ATTR_CODE_U_CWMP__PERIODIC_INFORM_INTERVAL, 30)
};  

static bool s_bInitDone = false;


/*================================================================PUBLIC ATTRIBUTES======================================================================*/


/*================================================================PRIVATE FUNCTIONS======================================================================*/




PANMW_STAT PAN_Init(char *acs_url)
{
	SYSTEM_STATUS status = PANMW_STAT_OK;
	NSAutoreleasePool * pool = [[NSAutoreleasePool alloc] init];
	NSArray *paths = NSSearchPathForDirectoriesInDomains(NSDocumentDirectory, NSUserDomainMask , YES);
	NSString *documentsDir = [paths objectAtIndex:0];
	char *fs_root = (char *)[documentsDir UTF8String];
	char nds_storage_dir[strlen(fs_root) + 14];
	struct stat st = {0};
	PANMW_ATTRIB_T at = {0};
	PANOS_DECLARE_FUNCTION("PAN_Init");
		
	if (!s_bInitDone) {
		/* Init this date with a very old date as a control date */
		s_epoch = [NSDate distantPast];

		/* Get the stat engine once for all */
		do {
			if (stat(fs_root, &st)) {
				status = PANMW_STAT_INVALID_ARGUMENTS;
				break;
			}


			if (initRootFs(fs_root)) {
				status = PANMW_STAT_ERR;
				break;
			}


			if (acs_url) {
				at.attrCode         =  PANMW_ATTR_CODE_S_CWMP_ACS__DEFAULT_URL;
				at.value.dt         = PAN_DATATYPE_string;
				at.value.ds.string  = acs_url;
				attr[ACS_URL_ATTR_INDEX] = at;
			}

			snprintf(nds_storage_dir, strlen(fs_root) + 13, "%s/pan/config",fs_root); 
			at.attrCode                  = PANMW_ATTR_CODE_S_FILES__DEFAULT_STORAGE_DIR;
			at.value.dt                  = PAN_DATATYPE_string;
			at.value.ds.string           = nds_storage_dir;
			attr[STORAGE_DIR_ATTR_INDEX] = at;

			/* Init PANORAMA */	
			status = PANMW_M2P_PanInit(attr, sizeof(attr)/sizeof(attr[0]));

		}while(0);

		s_bInitDone = true;
	}
	[pool drain];

	return status;
}

PANMW_STAT PAN_Term(void)
{
	return PANMW_STAT_OK;
}

PANMW_STAT PANMW_P2M_ParamListCreate(PANMW_REQ_H reqH, const PAN_PARAM *params, uint32_t numParams)
{
	PANOS_DECLARE_FUNCTION("PANMW_P2M_ParamListCreate");

	s_bListCreate = true;
	PANMW_M2P_ParamListCreate_Response(reqH, 0);
  
	return PANMW_STAT_OK;
}


PANMW_STAT PANMW_P2M_ParamListDestroy(PANMW_REQ_H reqH) 
{
	PANOS_DECLARE_FUNCTION("PANMW_P2M_ParamListDestroy");
	
	s_bListCreate = false;
	 
	return PANMW_STAT_OK;
}


PANMW_STAT PANMW_P2M_GetIndexRange(PAN_PARAM param, int32_t dimension, uint32_t *pFirstIndex, uint32_t *pNumInstances)
{
	return PANMW_STAT_OK;
}


PANMW_STAT PANMW_P2M_GetParam(PANMW_REQ_H reqH, PAN_PARAM param, const PAN_PARAM_IVECTOR_t iVec)
{
	PAN_PARAM_VAL paramVal = {0};
	SYSTEM_STATUS status = PANMW_STAT_OK;
	char buf[64];
		/* DeviceInfo values used for the Inform */
		if (PAN_PARAM_S_INFO_MANUFACTURER == param) {
			paramVal.string = "Apple Inc.";
		}
		if (PAN_PARAM_S_INFO_MANUFACTURER_OUI == param) {
			/* TODO: check if this the proper OUI for iPad */
			paramVal.string = "3451C9";
		}
		if (PAN_PARAM_S_INFO_PRODUCT_CLASS == param) {
			paramVal.string = "Tablet";
		}
		if(PAN_PARAM_S_INFO_SERIAL_NUMBER == param) {
			paramVal.string = "123456";
		}
	
		PANMW_M2P_GetParam_Response(reqH, &paramVal);
	return status;
}

PANMW_STAT PANMW_P2M_SetParam(PANMW_REQ_H reqH, PAN_PARAM param, const PAN_PARAM_IVECTOR_t iVec, const PAN_PARAM_VAL* pVal)
{
	return PANMW_STAT_OK;
}


PANMW_STAT PANMW_P2M_EnableValChangeNotification(PAN_PARAM param, const PAN_PARAM_IVECTOR_t iVec)
{
   return PANMW_STAT_NOT_SUPPORTED;
}		

void PANMW_P2M_DisableValChangeNotification(PAN_PARAM param, const PAN_PARAM_IVECTOR_t iVec)
{
}

PANMW_STAT PANMW_P2M_EnableDriverThreshold(PAN_PARAM param, const PAN_PARAM_IVECTOR_t iVec, PANMW_RELATION relation, const PAN_PARAM_VAL* pThresholdVal)
{
    return PANMW_STAT_NOT_SUPPORTED;
}

void PANMW_P2M_DisableDriverThreshold(PAN_PARAM param, const PAN_PARAM_IVECTOR_t iVec)
{
}

PANMW_STAT PANMW_P2M_GetNumInstances(PAN_PARAM param, int32_t dimension, int32_t *pNumInstances)
{
    return PANMW_STAT_NOT_SUPPORTED;
}



PANMW_STAT PANMW_P2M_Cmd(PANMW_REQ_H reqH, const char * cmd, const PANMW_CMD_ARG argv[], uint32_t argc)
{
	PANOS_DECLARE_FUNCTION("PANMW_P2M_Cmd");

	PANMW_M2P_Cmd_Response(reqH, "no command implemented, status is ok");
	return PANMW_STAT_OK;
}

PANMW_STAT PANMW_P2M_NotifyAttrValue(PANMW_ATTR_CODE_t attrCode, const PAN_ATTR_VAL *pValue)
{
	PANOS_DECLARE_FUNCTION("PANMW_P2M_NotifyAttrValue");
	return PANMW_STAT_OK;
}


static int initRootFs(char *fs_root)
{
	NSAutoreleasePool * pool = [[NSAutoreleasePool alloc] init];
	NSFileManager *fm = [[NSFileManager  alloc] init];
	int ret = 0;
	PANOS_DECLARE_FUNCTION("initRootFs");
	
	do {	
		if (![fm createDirectoryAtPath:[NSString stringWithFormat:@"%s/pan/config", fs_root] withIntermediateDirectories:YES attributes:nil error:nil]) {
			ret = -1;
			break;
		}
	}while(0);

	[fm release];
	[pool drain];

	return ret;
}	

