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

#import "cox_log.h"

#import "CanaryStatisticsProvider.h"

/*=================================================================DEFINITIONS========================================================================*/

#define UNDEFINED [NSNumber numberWithInt :0]

#define MK_ATTR_S(attr, val)             {attr, { .dt = PAN_DATATYPE_string , { .string.buf = val }}}
#define MK_ATTR_U(attr, val)             {attr, { .dt = PAN_DATATYPE_uint32 , { .uint32 = val }}}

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
#define CANARY_STAT_DIC 			    @"canaryStatDic"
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

PANMW_STAT        PAN_IosInit(char *acs_url);
PANMW_STAT        PAN_IosTerm(void);

/* To get the UID of the device */
extern void  PANMW_MISC_GetUID(char *buf, unsigned int size); /* misc.m */

/*==============================================================PRIVATE ATTRIBUTES====================================================================*/

/* Main statistics object */
static id s_canaryEngine;

/* Dictionary that keeps track of the lastSentIndex/lastTimeStamp for each param category (e.g. CHANNEL_CHANGE_DURATION) */
static NSMutableDictionary *s_paramValDic;

static NSDate *s_epoch; 

static bool s_bListCreate = false;

static PANMW_ATTRIB_T attr[] = { 
		MK_ATTR_S(PANMW_ATTR_CODE_S_ROOTFS, ""),
		MK_ATTR_S(PANMW_ATTR_CODE_S_FILES__DEFAULT_STORAGE_DIR, ""),
		MK_ATTR_S(PANMW_ATTR_CODE_S_CWMP_ACS__DEFAULT_URL, "http://10.62.14.241:4444"),
		MK_ATTR_S(PANMW_ATTR_CODE_S_CFG_FILE, ""),
		MK_ATTR_U(PANMW_ATTR_CODE_U_MAIN_THREAD__PRIORITY, 5), 
		MK_ATTR_U(PANMW_ATTR_CODE_U_SYSTEMUTIL_THREAD__PAN_SERVER_STACKSIZE, 32768),
		MK_ATTR_S(PANMW_ATTR_CODE_S_CWMP_ACS__USERNAME, "user"),
		MK_ATTR_S(PANMW_ATTR_CODE_S_CWMP_ACS__PASSWORD, "pass"),
		MK_ATTR_U(PANMW_ATTR_CODE_U_CWMP__PERIODIC_INFORM_ENABLED, 1), 
		MK_ATTR_U(PANMW_ATTR_CODE_U_CWMP__PERIODIC_INFORM_INTERVAL, 30)
};  

static bool s_bInitDone = false;


/*================================================================PUBLIC ATTRIBUTES======================================================================*/


/*================================================================PRIVATE FUNCTIONS======================================================================*/



static PANMW_STAT getParamInfo(PAN_PARAM param, eParamType *param_type, NSString **statDicKey)
{
	SYSTEM_STATUS status = PANMW_STAT_OK;

	switch (param) {
		case PAN_PARAM_U_HISTORY_APP_CRASHES_LAST_READ:
			*statDicKey = APP_CRASHES;
			*param_type = PARAM_TYPE_INDEX;
			break;
		case PAN_PARAM_D_HISTORY_APP_CRASHES_LOG_i_TIME:
			*statDicKey = APP_CRASHES;
			*param_type = PARAM_TYPE_TS;
			break;
		case PAN_PARAM_U_HISTORY_BIT_RATE_LAST_READ:
			*statDicKey = BIT_RATE;
			*param_type = PARAM_TYPE_INDEX;
			break;
		case PAN_PARAM_D_HISTORY_BIT_RATE_LOG_i_TIME:
			*statDicKey = BIT_RATE;
			*param_type = PARAM_TYPE_TS;
			break;
		case PAN_PARAM_U_HISTORY_BIT_RATE_LOG_i_VALUE:
			*statDicKey = BIT_RATE;
			*param_type = PARAM_TYPE_VAL;
			break;
		case PAN_PARAM_U_HISTORY_CATALOG_RETRIEVAL_DURATION_LAST_READ:
			*statDicKey = CATALOG_RETRIEVAL_DURAITON;
			*param_type = PARAM_TYPE_INDEX;
			break;
		case PAN_PARAM_D_HISTORY_CATALOG_RETRIEVAL_DURATION_LOG_i_TIME:
			*statDicKey = CATALOG_RETRIEVAL_DURAITON;
			*param_type = PARAM_TYPE_TS;
			break;
		case PAN_PARAM_U_HISTORY_CATALOG_RETRIEVAL_DURATION_LOG_i_VALUE:
			*statDicKey = CATALOG_RETRIEVAL_DURAITON;
			*param_type = PARAM_TYPE_VAL;
			break;
		case PAN_PARAM_U_HISTORY_CDN_ERRORS_LAST_READ:
			*statDicKey = CDN_ERRORS;
			*param_type = PARAM_TYPE_INDEX;
			break;
		case PAN_PARAM_D_HISTORY_CDN_ERRORS_LOG_i_TIME:
			*statDicKey = CDN_ERRORS;
			*param_type = PARAM_TYPE_TS;
			break;
		case PAN_PARAM_U_HISTORY_CH_CH_LAST_READ:
			*statDicKey = CHANNEL_CHANGE_DURATION;
			*param_type = PARAM_TYPE_INDEX;
			break;
		case PAN_PARAM_D_HISTORY_CH_CH_LOG_i_TIME:
			*statDicKey = CHANNEL_CHANGE_DURATION;
			*param_type = PARAM_TYPE_TS;
			break;
		case PAN_PARAM_U_HISTORY_CH_CH_LOG_i_VALUE:
			*statDicKey = CHANNEL_CHANGE_DURATION;
			*param_type = PARAM_TYPE_VAL;
			break;
		case PAN_PARAM_U_HISTORY_CONCURRENCY_ERRORS_LAST_READ:
			*statDicKey = CONCURRENCY_ERRORS;
			*param_type = PARAM_TYPE_INDEX;
			break;
		case PAN_PARAM_D_HISTORY_CONCURRENCY_ERRORS_LOG_i_TIME:
			*statDicKey = CONCURRENCY_ERRORS;
			*param_type = PARAM_TYPE_TS;
			break;
		case PAN_PARAM_U_HISTORY_D3_MODEM_CHECK_ERRORS_LAST_READ:
			*statDicKey = D3MODEM_CHECK_ERRORS;
			*param_type = PARAM_TYPE_INDEX;
			break;
		case PAN_PARAM_D_HISTORY_D3_MODEM_CHECK_ERRORS_LOG_i_TIME:
			*statDicKey = D3MODEM_CHECK_ERRORS;
			*param_type = PARAM_TYPE_TS;
			break;
		case PAN_PARAM_U_HISTORY_DROPPED_FRAMES_LAST_READ:
			*statDicKey = DROPPED_FRAMES;
			*param_type = PARAM_TYPE_INDEX;
			break;
		case PAN_PARAM_D_HISTORY_DROPPED_FRAMES_LOG_i_TIME:
			*statDicKey = DROPPED_FRAMES;
			*param_type = PARAM_TYPE_TS;
			break;
		case PAN_PARAM_U_HISTORY_DROPPED_FRAMES_LOG_i_VALUE:
			*statDicKey = DROPPED_FRAMES;
			*param_type = PARAM_TYPE_VAL;
			break;
		case PAN_PARAM_U_HISTORY_ERRORS_STAT_LAST_READ:
			*statDicKey = ERROR_STATS;
			*param_type = PARAM_TYPE_INDEX;
			break;
		case PAN_PARAM_D_HISTORY_ERRORS_STAT_LOG_i_TIME:
			*statDicKey = ERROR_STATS;
			*param_type = PARAM_TYPE_TS;
			break;
		case PAN_PARAM_S_HISTORY_ERRORS_STAT_LOG_i_VALUE:
			*statDicKey = ERROR_STATS;
			*param_type = PARAM_TYPE_VAL;
			break;
		case PAN_PARAM_U_HISTORY_IN_HOME_ERRORS_LAST_READ:
			*statDicKey = IN_HOME_ERRORS;
			*param_type = PARAM_TYPE_INDEX;
			break;
		case PAN_PARAM_D_HISTORY_IN_HOME_ERRORS_LOG_i_TIME:
			*statDicKey = IN_HOME_ERRORS;
			*param_type = PARAM_TYPE_TS;
			break;
		case PAN_PARAM_U_HISTORY_LAUNCH_DURATION_LAST_READ:
			*statDicKey = LAUNCH_DURATION;
			*param_type = PARAM_TYPE_INDEX;
			break;
		case PAN_PARAM_D_HISTORY_LAUNCH_DURATION_LOG_i_TIME:
			*statDicKey = LAUNCH_DURATION;
			*param_type = PARAM_TYPE_TS;
			break;
		case PAN_PARAM_U_HISTORY_LAUNCH_DURATION_LOG_i_VALUE:
			*statDicKey = LAUNCH_DURATION;
			*param_type = PARAM_TYPE_VAL;
			break;
		case PAN_PARAM_U_HISTORY_LOGIN_DURATION_LAST_READ:
			*statDicKey = LOGIN_DURATION;
			*param_type = PARAM_TYPE_INDEX;
			break;
		case PAN_PARAM_D_HISTORY_LOGIN_DURATION_LOG_i_TIME:
			*statDicKey = LOGIN_DURATION;
			*param_type = PARAM_TYPE_TS;
			break;
		case PAN_PARAM_U_HISTORY_LOGIN_DURATION_LOG_i_VALUE:
			*statDicKey = LOGIN_DURATION;
			*param_type = PARAM_TYPE_VAL;
			break;
		case PAN_PARAM_D_HISTORY_MB_TRANSFERED_LOG_i_TIME:
			*statDicKey = MB_TRANSFERED;
			*param_type = PARAM_TYPE_TS;
			break;
		case PAN_PARAM_U_HISTORY_MB_TRANSFERED_LOG_i_VALUE:
			*statDicKey = MB_TRANSFERED;
			*param_type = PARAM_TYPE_VAL;
			break;
		case PAN_PARAM_U_HISTORY_MB_TRANSFERED_LAST_READ:
			*statDicKey = MB_TRANSFERED;
			*param_type = PARAM_TYPE_INDEX;
			break;
		case PAN_PARAM_U_HISTORY_SEGMENT_DOWNLOADED_LAST_READ:
			*statDicKey = SEGMENTS_DOWNLOADED;
			*param_type = PARAM_TYPE_INDEX;
			break;
		case PAN_PARAM_D_HISTORY_SEGMENT_DOWNLOADED_LOG_i_TIME:
			*statDicKey = SEGMENTS_DOWNLOADED;
			*param_type = PARAM_TYPE_TS;
			break;
		case PAN_PARAM_U_HISTORY_SEGMENT_DOWNLOADED_LOG_i_VALUE:
			*statDicKey = SEGMENTS_DOWNLOADED;
			*param_type = PARAM_TYPE_VAL;
			break;
		case PAN_PARAM_U_HISTORY_STALLS_LAST_READ:
			*statDicKey = STALLS;
			*param_type = PARAM_TYPE_INDEX;
			break;
		case PAN_PARAM_D_HISTORY_STALLS_LOG_i_TIME:
			*statDicKey = STALLS;
			*param_type = PARAM_TYPE_TS;
			break;
		case PAN_PARAM_U_HISTORY_STALLS_LOG_i_VALUE:
			*statDicKey = STALLS;
			*param_type = PARAM_TYPE_VAL;
			break;
		default:
			status = PANMW_STAT_ERR;
			break;
	}
	return status;	
}


static int initRootFs(char *fs_root)
{
	NSAutoreleasePool * pool = [[NSAutoreleasePool alloc] init];
	NSFileManager *fm = [[NSFileManager  alloc] init];
	int ret = 0;
	PANOS_DECLARE_FUNCTION("initRootFs");
	
	do {	
		if (![fm createDirectoryAtPath:[NSString stringWithFormat:@"%s/pan/config", fs_root] withIntermediateDirectories:YES attributes:nil error:nil]) {
			DBG_PRINT_F("Cannot create directory %s/pan/config", fs_root);
			ret = -1;
			break;
		}
	}while(0);

	[fm release];
	[pool drain];

	return ret;
}	

/*===============================================================PUBLIC FUNCTIONS======================================================================*/



/* ACS <-> CPE exchange principles:dd some parameters from management server objects - TBD
 * ================================
 *
 * The DM at hand is only multi-instance: every parameter has a dimension higher than 1.
 * The ACS asks values only in wildcard fashion:
 * e.g. : Device.X_NDS_COM_Obj.Monitor.Stalls.Value.
 *
 * The values are accessible through dictionaries provided by the iAO application: one dictionary per 
 * parameter that contains the value of interest at different sampling time.
 * The only way to access the values from these dictionaries is though the timestamp key.
 * The ACS from its side is only communicating using indexes.
 * 
 * So the exchange will be as follow in order to cope with this situation:
 *
 * On reception of GetVal from the ACS, the implementation will call the function 
 * PANMW_P2M_GetIndexRange() to get the range of indexes the CPE will operate on.
 * 
 * For each parameter, the CPE is maintaining 3 values: 
 * lastTS, lastSentIndex, lastTSCommitable; on call to PANMW_P2M_GetIndexRange(),
 * the adapter checks the value of lastTS for the asked parameter and search in the 
 * statistic dictionary all the samples later than this value. Let N be the number of
 * of samples more recent than lastTS, and let TSn be the timestamp associated to the last
 * sample among this group of N samples. The adapter saves TSn in lastTSCommitable.
 * The adapter returns the range for this parameter by incrementing lastSentIndex for the lower bound,
 * and by adding N to the lowest bound for the higher bound, i.e the range is 
 * (lowerBound = lastSentIndex + 1, higherBound = lowerBound + N = lastSentIndex + 1 + N)
 * 
 * Once PANMW_P2M_GetIndexRange() has returned the range, the implementation sequenciatially calls to 
 * PANMW_P2M_GetParam() in the range that has just be returned, e.g. if the range is (200, 502) and the 
 * parameter is Device.X_NDS_COM_Obj.Monitor.Stalls.Value, then the sequence of asked parameter is :
 * Device.X_NDS_COM_Obj.Monitor.Stalls.Value.200, Device.X_NDS_COM_Obj.Monitor.Stalls.Value.201....Device.X_NDS_COM_Obj.Monitor.Stalls.Value.502.
 *
 * Once the ACS has received all the values, the ACS is calling to SetVal on the LastIndex parameter -in our example Device.X_NDS_COM_Obj.Monitor.SetVal.LastIndex-, 
 * and sets its value to the last value index received, i.e. here 502.
 * This triggers a call to PANMW_P2M_SetParam(). On this call the adapter "commit" the value in lastTSCommitable into lastTS and update the value in lastSentIndex to 502.
 * 
 * If the ACS does not call immediately to SetVal and rather again calls GetVal 'Device.X_NDS_COM_Obj.Monitor.Stalls.Value', then the adapter checks if lastTSCommitable is not empty
 * (i.e. is not set to an UNDEFINED value that means 'no ongoing transaction'), if it is not empty, then its value is discarded and set back to UNDEFINED.
 * In other words, the ACS sequence:
 *   1) GetVal <param.val.{i}>
 *   2) SetVal <param.val.LastIndex>
 * defines a transaction. 1) is starting the transaction (T1) and 2) is closing it. If 1) is run again before 2) (i.e. a new transaction is started, T2),
 * then the previous transaction T1 is cancelled and everything happens like if T1 has never occured. T2 is the new transaction and the values that will be returned
 * will be the same than the one transmitted during T1 unless the statistic dictionary has been updated in the meantime. In the latter case, the range transmitted might be
 * different, but it is unlikeky. 
 * Atomicity is only ensured during the process of getting the values i.e. GetIndexRange, GetParam.
 */



PANMW_STAT PAN_IosInit(char *acs_url)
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
	DBG_ENTER();
		
	if (!s_bInitDone) {
		/* Init this date with a very old date as a control date */
		s_epoch = [NSDate distantPast];

		/* Get the stat engine once for all */
		s_canaryEngine = getCanaryEngine();  /* Declared in CanaryStatisticsProvider.h */
		/* Check once for all if the engine is responding to the expected methods */
		do {
			if (stat(fs_root, &st)) {
				DBG_PRINT_F("no such directory %s", fs_root);
				status = PANMW_STAT_INVALID_ARGUMENTS;
				break;
			}

			DBG_PRINT_I("Root directory is %s", fs_root);

			if (initRootFs(fs_root)) {
				DBG_PRINT_F("Cannot create PAN internal directories");
				status = PANMW_STAT_ERR;
				break;
			}

			if(NO == [s_canaryEngine respondsToSelector:@selector(getAllStatistics)]){
				DBG_PRINT_F("getCanaryEngine() returned an invalid object; does not respond to getAllStatistics()");
				status = PANMW_STAT_ERR;
				break;
			}
			s_paramValDic = [[NSMutableDictionary alloc] init];

			/* We suppose keys are always available and immutable so it is ok to read it
			 * without taking the lock.
			 */
			[s_canaryEngine lock];
			for (NSString *key in [[s_canaryEngine  getAllStatistics] allKeys]) {
				NSMutableDictionary *aDic = [[NSMutableDictionary alloc] init];

				[aDic setObject:UNDEFINED forKey:CURRENT_FIRST_INDEX];
				[aDic setObject:UNDEFINED forKey:LAST_SENT_INDEX];
				[aDic setObject:UNDEFINED forKey:NUM_INSTANCES];
				[aDic setObject:s_epoch forKey:LAST_TS];
				[aDic setObject:s_epoch forKey:LAST_TS_COMMITABLE];
				[aDic setObject:[[NSMutableDictionary alloc] init] forKey:INDEX_STAT_DIC];
				/* Indicate that we don't any canaryStatDic in memory */
				[aDic setObject:EMPTY forKey:CANARY_STAT_DIC];
				[s_paramValDic setObject:aDic forKey:key];

				[aDic release];
			}
			[s_canaryEngine unlock];

			if (acs_url) {
				DBG_PRINT_I("ACS url overloaded by user, address is : %s", acs_url);
				at.attrCode         =  PANMW_ATTR_CODE_S_CWMP_ACS__DEFAULT_URL;
				at.value.dt         = PAN_DATATYPE_string;
				at.value.ds.string.buf  = acs_url;
				attr[ACS_URL_ATTR_INDEX] = at;
			}

			snprintf(nds_storage_dir, strlen(fs_root) + 13, "%s/pan/config",fs_root); 
			at.attrCode                  = PANMW_ATTR_CODE_S_FILES__DEFAULT_STORAGE_DIR;
			at.value.dt                  = PAN_DATATYPE_string;
			at.value.ds.string.buf           = nds_storage_dir;
			attr[STORAGE_DIR_ATTR_INDEX] = at;

			/* Init PANORAMA */	
			status = PANMW_M2P_PanInit(attr, sizeof(attr)/sizeof(attr[0]));

		}while(0);

		s_bInitDone = true;
	}
	[pool drain];

	DBG_EXIT();
	return status;
}

PANMW_STAT PAN_IosTerm(void)
{
	if (s_bInitDone) {
		[s_paramValDic removeAllObjects];

		(void)PANMW_M2P_PanTerm();
		s_bInitDone = false;
	}

	return PANMW_STAT_OK;
}

PANMW_STAT PANMW_P2M_GetIndexRange(PAN_PARAM param, int32_t dimension, uint32_t *pFirstIndex, uint32_t *pNumInstances)
{
	NSAutoreleasePool * pool = [[NSAutoreleasePool alloc] init];
	SYSTEM_STATUS status = PANMW_STAT_OK;
	NSString * dictStatKey = NULL;
	NSDictionary *canaryDic = NULL;
	NSMutableDictionary *paramValDic = NULL;
	int i = 0;
	PANOS_DECLARE_FUNCTION("PANMW_P2M_GetIndexRange");
	eParamType ptype = PARAM_TYPE_START;
	DBG_ENTER();

	*pNumInstances = 0;

	do {
		NSDictionary *thisParamStatDic;

		/* get the statistics dictionary maintained by iAO */
		canaryDic = [s_canaryEngine getAllStatistics];
		/* TODO: check which value is returned in case of failure; for now assume 'nil' */
		if (nil == canaryDic) {
			DBG_PRINT_E("[s_canaryEngine getAllStatistics] failed");
			status = PANMW_STAT_FAILED_TO_RETRIVE_DATA;
			break;
		}
		
		status = getParamInfo(param, &ptype, &dictStatKey);
		if (!SYSTEM_STATUS_IS_OK(status)) {
			DBG_PRINT_E("Unknow parameter (PAN_PARAM_VALUE: %d)", param);
			break;
		}
		/* get the dictionary that holds the ts/index values for that parameter */
		paramValDic = [s_paramValDic objectForKey:dictStatKey];

		/* We received an INFORM:
		 * If this is opening a new TR069 session then we don't have any statistics dictionary in memory,
		 * if this is an INFORM due to a failure, any previous requests from the ACS can be discarded.
		 * So we can safely remove the "canaryDic" entry when we receive an INFORM.
		 */
		if (!s_bListCreate) {
			[paramValDic setObject:EMPTY forKey:@"canaryDic"];
		}
		/* We don't have any canaryStatDic in memory, thus, this is the start of a new transaction */	
		if	([EMPTY class] == [[paramValDic objectForKey:CANARY_STAT_DIC] class]) {
			[s_canaryEngine lock];
			/* Get the dictionary for the requested parameter and copy it */
			[paramValDic setObject:[NSDictionary dictionaryWithDictionary:[canaryDic objectForKey:dictStatKey]] forKey:CANARY_STAT_DIC];
			[s_canaryEngine unlock];
		}
	 	/* convenience variable to hold the canaryDic for that parameter */	
		thisParamStatDic = [paramValDic objectForKey:CANARY_STAT_DIC];

		/* got the stat and the ts/index dictionaries, check if this first boot/factory reset or not */

		/* Set the index to 1, will overriden if a valid lastTS in found */
		*pFirstIndex = 1U;
		if  (YES == [[paramValDic objectForKey:LAST_TS] isEqualToDate:s_epoch]) {
			char *lastTS = NULL;
			char pathInSet[64] = {0};

			/* Either this is the first time the CPE boots or this happens after 
			 * a reboot. If this is a reboot, the values must exist in the set.
			 * Check that first. If no value is found, then return a range between (1, len(thisParamStatDic)).
			 */

			/* Building the set path to "lastTS" */
			[[NSString stringWithFormat:@"adapter/%@/lastTS", dictStatKey] getCString:pathInSet maxLength:63 encoding:NSASCIIStringEncoding];
			lastTS = set_get_path_str(PanConf, pathInSet);
			if (lastTS) {
				/* if we have a valid value for the lastTS, try to get the lastSentIndex */
				[[NSString stringWithFormat:@"adapter/%@/lastSentIndex", dictStatKey] getCString:pathInSet maxLength:63 encoding:NSASCIIStringEncoding];
				[paramValDic setObject:[NSNumber numberWithInteger:set_get_path_u32(PanConf, pathInSet)] forKey:LAST_SENT_INDEX];

				/* check the validity of the index found in the set */
				if ([paramValDic objectForKey:LAST_SENT_INDEX] > 0) {
					NSDateFormatter *dformatter = [[NSDateFormatter alloc] init];
					[dformatter setDateFormat:@"MM/dd/yyyy hh:mm:ss"];
					*pFirstIndex = (uint32_t)[[paramValDic objectForKey:LAST_SENT_INDEX] intValue] + 1; /* increment by one the LastSentIndex */
					/* since 'lastSentIndex' is valid, we have a valid pair (lastTS, lastSentIndex) finish loading their value in the dic */
					[paramValDic setObject:[dformatter dateFromString:[NSString stringWithFormat:@"%s",lastTS]] forKey:LAST_TS];
					[dformatter release];
				}
			}
		}
		else {
			*pFirstIndex = (uint32_t)([[paramValDic objectForKey:LAST_SENT_INDEX] intValue] + 1);
		}
		i = *pFirstIndex;

		/* Store the current first index, will be needed in GetParam to check the asked index */
		[paramValDic setObject:[NSNumber numberWithInt:*pFirstIndex] forKey:CURRENT_FIRST_INDEX];

		/* for each value associate an integer index, we assume that the value in the dictionary are sorted  by date*/ 
		for (NSDate *date in [thisParamStatDic allKeys]) {
			/* This index represent the first index we store, i.e. the index of the first value whose TS is greater than lastTS */
			int startIndex = 1;

			/* if the TS of the sample is later than the latest we have, then store the value */
			if (NSOrderedAscending == [[paramValDic objectForKey:LAST_TS] compare:date]) { 
				/* Map to key i the value of the timestamp */
				[[paramValDic objectForKey:INDEX_STAT_DIC] setObject:date forKey:[NSString stringWithFormat:@"%d",i++]];
			}
			else {
				startIndex ++;
			}
		}
		/* store the number of instances */
		*pNumInstances = i - *pFirstIndex;
		[paramValDic setObject:[NSNumber numberWithInt:*pNumInstances] forKey:NUM_INSTANCES];
	}while(0);

	/* If the ListCreate has not been called, so this calls was made in order to build the INFORM XML
	 * in this case we don't keep the dictionary in memory.
	 */
	if (!s_bListCreate) {
		[paramValDic setObject:EMPTY forKey:CANARY_STAT_DIC]; 
	}

	[pool drain];

	DBG_EXIT();
	return status;
}


PANMW_STAT PANMW_P2M_GetParam(PANMW_REQ_H reqH, PAN_PARAM param, const PAN_PARAM_IVECTOR_t iVec)
{
	PAN_PARAM_VAL paramVal = {0};
	SYSTEM_STATUS status = PANMW_STAT_OK;
	uint32_t currentFirstIndex = 0, nInstances = 0;
	NSString *dictStatKey = NULL, *ns_str = NULL;
	NSNumber *ns_num = NULL;
	NSDate *ns_date = NULL;
	eParamType ptype = PARAM_TYPE_START;
	bool singleParam;
	char buf[64] = {0};
	NSAutoreleasePool * pool = [[NSAutoreleasePool alloc] init];
	PANOS_DECLARE_FUNCTION("PANMW_P2M_GetParam");
	DBG_ENTER();
	
	if (!s_bListCreate)
	{
		uint32_t tmp;
		singleParam=true;
		s_bListCreate=true;
		PANMW_P2M_GetIndexRange(param, 0, &tmp, &tmp);
	}
	else
	{
		singleParam=false;
	}

	do {
		NSDictionary *thisParamStatDic, *paramValDic;

		/* DeviceInfo values used for the Inform */
		if (PAN_PARAM_S_INFO_MANUFACTURER == param) {
			paramVal.string.buf = "Apple Inc.";
			break;
		}
		if (PAN_PARAM_S_INFO_MANUFACTURER_OUI == param) {
			/* TODO: check if this the proper OUI for iPad */
			paramVal.string.buf = "3451C9";
			break;
		}
		if (PAN_PARAM_S_INFO_PRODUCT_CLASS == param) {
			paramVal.string.buf = "Tablet";
			break;
		}
		if(PAN_PARAM_S_INFO_SERIAL_NUMBER == param) {
			PANMW_MISC_GetUID(buf, 63U);
			paramVal.string.buf = buf;
			break;
		}

		status = getParamInfo(param, &ptype, &dictStatKey);
		if (!SYSTEM_STATUS_IS_OK(status)) {
			DBG_PRINT_E("Cannot find to which dictionary param %d belongs to", param);
			status = PANMW_STAT_INVALID_ARGUMENTS;
			break;
		}
		/* Get the proper values dictionary for the parameter */
		paramValDic = [s_paramValDic objectForKey:dictStatKey];
		thisParamStatDic = [paramValDic objectForKey:CANARY_STAT_DIC];

		ns_num = [paramValDic objectForKey:NUM_INSTANCES];
		nInstances = (uint32_t)[ns_num intValue];
		currentFirstIndex = (uint32_t)[[paramValDic objectForKey:CURRENT_FIRST_INDEX] intValue];
	
		switch (ptype) {
			case PARAM_TYPE_VAL:
			case PARAM_TYPE_TS:
				/* break through */
				if ((iVec[0] > currentFirstIndex + nInstances) || (iVec[0] < currentFirstIndex)) {
					DBG_PRINT_E("Index %d out of range (%d-%d)", iVec[0], currentFirstIndex, currentFirstIndex + nInstances); 
					status = PANMW_STAT_INVALID_INSTANCE_NUMBER;
					break;
				}
				ns_date = [[paramValDic objectForKey:INDEX_STAT_DIC] objectForKey:[NSString stringWithFormat:@"%d",iVec[0]]];
				if (PARAM_TYPE_VAL == ptype) {
					if (PAN_PARAM_S_HISTORY_ERRORS_STAT_LOG_i_VALUE != param) {
						ns_num = [thisParamStatDic objectForKey:ns_date];
						paramVal.uint32 = (uint32_t)[ns_num intValue];
					}
					else {
						ns_str = [thisParamStatDic objectForKey:ns_date];
						/* TODO check the length with ns_str and allocate memory accordingly */
						[ns_str  getCString:buf maxLength:63 encoding:NSASCIIStringEncoding];
						paramVal.string.buf = buf;
					}
				}
				if (PARAM_TYPE_TS == ptype) {
					paramVal.dateTime = (time_t)[ns_date timeIntervalSince1970];
				}
				break;
			case PARAM_TYPE_INDEX:
				ns_num = [paramValDic objectForKey:LAST_SENT_INDEX];
				paramVal.uint32 = (uint32_t)[ns_num intValue];
				break;
			default:
				/* should never happen */
				DBG_PRINT_F("*Panic, should never happen*");
				status = PANMW_STAT_ERR;
				break;
		}
	}while(0);

	if (singleParam)
	{
		s_bListCreate=false;
	}

	if (!SYSTEM_STATUS_IS_OK(status)) {
		PANMW_M2P_Failure_Response(reqH, status);
	}
	else {
		PANMW_M2P_GetParam_Response(reqH, &paramVal);
	}

	[pool drain];

	DBG_EXIT();
	return status;
}

PANMW_STAT PANMW_P2M_SetParam(PANMW_REQ_H reqH, PAN_PARAM param, const PAN_PARAM_IVECTOR_t iVec, const PAN_PARAM_VAL* pVal)
{
	 NSString *  dictStatKey = NULL;
	 eParamType ptype = PARAM_TYPE_START;
	 NSNumber *ns_num = NULL;
	 NSMutableDictionary *paramValDic = NULL;
     NSAutoreleasePool * pool = [[NSAutoreleasePool alloc] init];
	 SYSTEM_STATUS status = PANMW_STAT_OK;
	PANOS_DECLARE_FUNCTION("PANMW_P2M_SetParam");
     DBG_ENTER();

	 do {
		 status = getParamInfo(param, &ptype, &dictStatKey);
		 if (!SYSTEM_STATUS_IS_OK(status)) {
			 status = PANMW_STAT_INVALID_ARGUMENTS;
			 break;
		 }
		 paramValDic = [s_paramValDic objectForKey:dictStatKey];

		 switch (ptype) {
			 case PARAM_TYPE_INDEX:
		 		 [paramValDic setObject:[NSNumber numberWithInt:pVal->uint32] forKey:LAST_SENT_INDEX];
				 break;
			 default:
				 /* should never happen */
				 DBG_PRINT_E("parameter %d is not writable", param);
				 status = PANMW_STAT_INVALID_ARGUMENTS;
				 break;
		 }
	 }while(0);

	if (!SYSTEM_STATUS_IS_OK(status)) {
		PANMW_M2P_Failure_Response(reqH, status);
	}
	else {
		char pathInSet[64] = {0}, val[32] = {0};
		NSDateFormatter *dateFormatter = [[NSDateFormatter alloc] init];

		[dateFormatter setDateFormat:@"MM/dd/yyyy hh:mm:ss"];

		/* Commit the lastTSCommitable value to lastTS; delete the indexStatDic */

		/* In the set first */
		/* commit lastTS value */
		[[NSString stringWithFormat:@"adapter/%@/lastTS", dictStatKey] getCString:pathInSet maxLength:63 encoding:NSASCIIStringEncoding];
		/* Set a C buffer for the value */
		[[dateFormatter stringFromDate:[paramValDic objectForKey:LAST_TS_COMMITABLE]] getCString:val maxLength:31 encoding:NSASCIIStringEncoding];
		/* commit in the set */
		(void)set_set_path_str(PanConf, pathInSet, val);
		[dateFormatter release];

		/* commit lastSentIndex */
		[[NSString stringWithFormat:@"adapter/%@/lastSentIndex", dictStatKey] getCString:pathInSet maxLength:63 encoding:NSASCIIStringEncoding];
		ns_num = [paramValDic objectForKey:LAST_SENT_INDEX];
		(void)set_set_path_u32(PanConf, pathInSet, (uint32_t)[ns_num intValue]);

		/* Commit the values in the dictionary now */
         [paramValDic setObject:[paramValDic objectForKey:LAST_TS_COMMITABLE] forKey:LAST_TS];
		/* Erase any value in the indexStatDic since the transaction has ended successfully */
		 [[paramValDic objectForKey:INDEX_STAT_DIC] removeAllObjects];
		 /* reset the canaryStatDic entry to EMPTY (empty) */
		 [paramValDic setObject:EMPTY forKey:CANARY_STAT_DIC];

		PANMW_M2P_SetParam_Response(reqH);
	}

	[pool drain];

	DBG_EXIT();
	return status;
}


PANMW_STAT PANMW_P2M_EnableValChangeNotification(PAN_PARAM param, const PAN_PARAM_IVECTOR_t iVec)
{
	PANOS_DECLARE_FUNCTION("PANMW_P2M_EnableValChangeNotification");
   DBG_ENTER();
   
   DBG_EXIT();
   return PANMW_STAT_NOT_SUPPORTED;
}		

void PANMW_P2M_DisableValChangeNotification(PAN_PARAM param, const PAN_PARAM_IVECTOR_t iVec)
{
	PANOS_DECLARE_FUNCTION("PANMW_P2M_DisableValChangeNotification");
    DBG_ENTER();
   
    DBG_EXIT();
}

PANMW_STAT PANMW_P2M_EnableDriverThreshold(PAN_PARAM param, const PAN_PARAM_IVECTOR_t iVec, PANMW_RELATION relation, const PAN_PARAM_VAL* pThresholdVal)
{
	PANOS_DECLARE_FUNCTION("PANMW_P2M_EnableDriverThreshold");
     DBG_ENTER();
   
     DBG_EXIT();
    return PANMW_STAT_NOT_SUPPORTED;
}

void PANMW_P2M_DisableDriverThreshold(PAN_PARAM param, const PAN_PARAM_IVECTOR_t iVec)
{
	PANOS_DECLARE_FUNCTION("PANMW_P2M_DisableDriverThreshold");
	DBG_ENTER();
   
    DBG_EXIT();
}

PANMW_STAT PANMW_P2M_GetNumInstances(PAN_PARAM param, int32_t dimension, int32_t *pNumInstances)
{
	PANOS_DECLARE_FUNCTION("PANMW_P2M_GetNumInstances");
	DBG_ENTER();
   
    DBG_EXIT();

    return PANMW_STAT_NOT_SUPPORTED;
}



PANMW_STAT PANMW_P2M_Cmd(PANMW_REQ_H reqH, const char * cmd, const PANMW_CMD_ARG argv[], uint32_t argc)
{
    uint32_t i = 0U;
	PANOS_DECLARE_FUNCTION("PANMW_P2M_Cmd");
    DBG_ENTER();

	DBG_PRINT_I("cmd=%s", cmd);
	for(i = 0U ; i < argc ; i++)
	{
		DBG_PRINT_I("argv[%u]: <%s, %s>", i, argv[i].name, argv[i].value);
	}

	PANMW_M2P_Cmd_Response(reqH, "no command implemented, status is ok");
	DBG_EXIT();
	return PANMW_STAT_OK;
}






PANMW_STAT PANMW_P2M_NotifyAttrValue(PANMW_ATTR_CODE_t attrCode, const PAN_ATTR_VAL *pValue)
{
	PANOS_DECLARE_FUNCTION("PANMW_P2M_NotifyAttrValue");
	DBG_ENTER();
   
    DBG_EXIT();
	return PANMW_STAT_OK;
}



