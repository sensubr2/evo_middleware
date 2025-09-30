/*
  Copyright (c) NDS Limited 2010

  P R O P R I E T A R Y & C O N F I D E N T I A L

  The copyright of this code and related documentation together with
  any other associated intellectual property rights are vested in
  NDS Limited and may not be used except in accordance with the terms
  of the licence that you have entered into with NDS Limited.
  Use of this material without an express licence from NDS Limited
  shall be an infringement of copyright and any other intellectual
  property rights that may be incorporated with this material.
*/

/*
  Panorama run-time configuration handler implementation
*/

/*****************************************************************************\
  Include files
\*****************************************************************************/
#include <fcntl.h>
#include <unistd.h>
#include <ctype.h>
#include <string.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <stdio.h>

#include "pan_conf.h"
#include "pan_common.h"

#include "set.h"
#include "pan_mt.h"

#include "systemconfig.h"
#include "zlib.h"

/*****************************************************************************\
  Definitions
\*****************************************************************************/

set_t **PanConf = NULL;
#ifdef WIN32
#define PAN_SET_FILENAME "pan.set"
#else
#define PAN_SET_FILENAME "/pan.set"
#endif
#define PAN_PATH_LEN (256U)
#define PAN_CONF_MAX_LISTENERS (10U)

#define PAN_ATTR_FLAG_MW_WRITABLE   ((uint32_t)0x1U)
#define PAN_ATTR_FLAG_NOTIFY_MW	 ((uint32_t)0x2U)

#define PAN_CONF_DIRTY_BOOT_PATH "dirty_boot_flag"
#define PAN_CONF_DIRTY_BOOT_DIRTY "dirty"
#define PAN_CONF_DIRTY_BOOT_CLEAN "clean"

typedef struct PAN_ATTR_METADATA_Tag{
	PANMW_ATTR_CODE_t code;
	const char* section;
	const char* keyword;
	PAN_DATATYPE_t type;
	const char* name;
	uint32_t flags;
}PAN_ATTR_METADATA;

typedef struct SetAttrNotificationData_tag{
	PANMW_ATTR_CODE_t attrCode;
	bool enableFlag;
}SetAttrNotificationData;

typedef struct SetAttrValData_tag{
	PANMW_ATTR_CODE_t attrCode;
	PAN_ATTR_VAL val;
}SetAttrValData;

static panmwListener mwListener;

/* params should be given in UPPER CASE, the section/keywords are translated into
lower-case automatically */
#define MK_ATTR(s, k, T, Tcode) {PANMW_ATTR_CODE_##Tcode##_##s##__##k, #s, #k, PAN_DATATYPE_##T, "PANMW_ATTR_CODE_" #Tcode "_" #s "__" #k}
#define MK_ATTR_STR(s,k) MK_ATTR(s,k,string,S)
#define MK_ATTR_UINT(s,k) MK_ATTR(s,k,uint32,U)
#define MK_ATTR_BOOL(s,k) MK_ATTR(s,k,boolean,B)
#define sampler_capacity(samplername) {PANMW_ATTR_CODE_U_##samplername##__MAXITEMS, "sampler_capacities", #samplername, PAN_DATATYPE_uint32, "PANMW_ATTR_CODE_U_" #samplername "__MAXITEMS"}


static PAN_ATTR_METADATA attrMetaTable[] = {
	{PANMW_ATTR_CODE_S_CFG_FILE, NULL, NULL, PAN_DATATYPE_string, "PANMW_ATTR_CODE_S_CFG_FILE"},
	{PANMW_ATTR_CODE_S_ROOTFS, NULL, NULL, PAN_DATATYPE_string, "PANMW_ATTR_CODE_S_ROOTFS"},
	MK_ATTR_STR(GENERIC, CPE_PROFILE),
	MK_ATTR_STR(GENERIC, CPE_DESCRIPTION),
	MK_ATTR_STR(GENERIC, PRODUCT_CLASS),
	MK_ATTR_UINT(GENERIC, HARD_DISK_CONNECTED),
        MK_ATTR_STR(GENERIC, MANUFACTURER_OUI),
	MK_ATTR_UINT(MAIN_THREAD, PRIORITY),
	MK_ATTR_UINT(MAIN_THREAD, STACKSIZE),
	MK_ATTR_STR(CWMP_ACS, DEFAULT_URL),
	MK_ATTR_STR(CWMP_ACS, USERNAME),
	MK_ATTR_STR(CWMP_ACS, PASSWORD),
	MK_ATTR_STR(CWMP_ACS, CA_CERT_FILE),
	MK_ATTR_UINT(CWMP_ACS, DISCOVERY_RETRIES),
	MK_ATTR_UINT(CWMP_ACS, DISCOVERY_INTERVAL),
	MK_ATTR_UINT(CWMP, PERIODIC_INFORM_ENABLED),
	MK_ATTR_UINT(CWMP,PERIODIC_INFORM_INTERVAL),
	MK_ATTR_STR(CWMP, CONN_REQ_USERNAME),
	MK_ATTR_STR(CWMP, CONN_REQ_PASSWORD),
	MK_ATTR_STR(CWMP, CONN_REQ_REALM),
	MK_ATTR_UINT(CWMP, CONN_REQ_PORT),
	MK_ATTR_BOOL(CWMP, DISABLED),
	MK_ATTR_BOOL(CWMP, SUPPRESS_9002),
	MK_ATTR_UINT(SAMPLER, INTERVAL),
	MK_ATTR_UINT(SAMPLER, CAPACITY),
	MK_ATTR_UINT(SAMPLER, FLUSH_INTERVAL),
	MK_ATTR_STR(FILES, DEFAULT_STORAGE_DIR),
	MK_ATTR_STR(FILES, SAMPLER_STORAGE_DIR),
	MK_ATTR_STR(FILES, SNMP_CFG_FILE),
	{PANMW_ATTR_CODE_S_PROV_CODE, NULL, NULL, PAN_DATATYPE_string, "PANMW_ATTR_CODE_S_PROV_CODE"},
	{PANMW_ATTR_CODE_S_CWMP_ACS__ACTIVE_URL, NULL, NULL, PAN_DATATYPE_string, "PANMW_ATTR_CODE_S_CWMP_ACS__ACTIVE_URL", PAN_ATTR_FLAG_MW_WRITABLE},
	{PANMW_ATTR_CODE_S_CWMP_ACS__BROADCAST_DEFAULT_URL, NULL, NULL, PAN_DATATYPE_string, "PANMW_ATTR_CODE_S_CWMP_ACS__BROADCAST_DEFAULT_URL", PAN_ATTR_FLAG_MW_WRITABLE},
	{PANMW_ATTR_CODE_B_STARTUP__UNEXPECTED_SHUTDOWN, NULL, NULL, PAN_DATATYPE_boolean, "PANMW_ATTR_CODE_B_STARTUP__UNEXPECTED_SHUTDOWN", PAN_ATTR_FLAG_MW_WRITABLE},
	sampler_capacity(HD_SAMPLER),
	sampler_capacity(TUNER_SAMPLER),
	sampler_capacity(OSD_SAMPLER),
	sampler_capacity(VOD_FAILURES_SAMPLER),
	sampler_capacity(VOD_SUCCESSES_SAMPLER),
	sampler_capacity(FAILED_RECORDINGS_SAMPLER),
	sampler_capacity(PARTIAL_RECORDINGS_SAMPLER),
	sampler_capacity(RECORDED_EVENTS_SAMPLER),
	sampler_capacity(COUNTERS),
        sampler_capacity(PDL_SAMPLER),
        MK_ATTR_STR(GENERIC, DM_FILE_NAME),
	MK_ATTR_BOOL(GENERIC, USE_TMS),
	MK_ATTR_STR(PAN_SERVER_MEM_POOL, NAME),
	MK_ATTR_UINT(PAN_SERVER_MEM_POOL, SIZE),
	MK_ATTR_UINT(PAN_SERVER_MEM_POOL, FLAG),
        MK_ATTR_UINT(QOE_SAMPLER, LOGGING_INTERVAL),
        MK_ATTR_UINT(QOE_SAMPLER, LOGGING_INTERVAL_MIN_VAL),
        MK_ATTR_UINT(QOE_SAMPLER, LOGGING_INTERVAL_MAX_VAL),
        MK_ATTR_UINT(QOE_SAMPLER, FALLBACK_DURATION_MIN_VAL),
        MK_ATTR_UINT(QOE_SAMPLER, FALLBACK_DURATION_MAX_VAL),
	MK_ATTR_BOOL(GENERIC, SPECIFY_HTTP_PRIORITY),
	MK_ATTR_STR(GENERIC, DEVICE_SUMMARY),
	MK_ATTR_UINT(GENERIC, MAX_ENVELOPE_SIZE),
	{ PANMW_ATTR_CODE_S_BOOTLOG_MOUNT_FILE, "files", "bootlog_file_partition_file", PAN_DATATYPE_string, "PANMW_ATTR_CODE_S_BOOTLOG_MOUNT_FILE" },
	{ PANMW_ATTR_CODE_S_BOOTLOG_FILE_NAME, "files", "bootlog_file_name", PAN_DATATYPE_string, "PANMW_ATTR_CODE_S_BOOTLOG_FILE_NAME" },
	{ PANMW_ATTR_CODE_S_BOOTLOG_FULL_FILE_NAME, NULL, NULL, PAN_DATATYPE_string, "PANMW_ATTR_CODE_S_BOOTLOG_FULL_FILE_NAME" },
	{PANMW_ATTR_CODE_NULL}
};

static PAN_ATTR_VAL attrValTable[PANMW_ATTR_CODE_LAST];

static uLong s_writtenSetAdler32 = 0U;

static PAN_CONF_ATTR_ChangeListener listeners[PAN_CONF_MAX_LISTENERS];

static PAN_CONF_BOOT_TYPE_t s_lastBootType = PAN_CONF_BOOT_TYPE_UNDEF;

static struct PAN_CONF_PreInitData_Tag{
    const PAN_ATTRIB_T *attrib;
    uint32_t numAttrib;
    SYSTEMCONFIG_HANDLE fileH; 
} PAN_CONF_PreInitData = {
    .fileH = SYSTEMCONFIG_HANDLE_INVALID 
};

/*****************************************************************************\
  Functions prototypes
\*****************************************************************************/
static uint8_t* setFileToBuf(const char* filePath);
static void printSet(set_t** set);
static PAN_ATTR_VAL loadAttrFromFile(const PAN_ATTR_METADATA *pMeta,
				     SYSTEMCONFIG_HANDLE fileH, 
				     char* buf, uint32_t bufLen);
static SYSTEM_STATUS initSet(void);
static PAN_ATTR_METADATA* findAttrMeta(PANMW_ATTR_CODE_t attrC);
static void notifyListeners(PANMW_ATTR_CODE_t attrC);
static void mwChangeListener(PANMW_ATTR_CODE_t attrCode, const PAN_ATTR_VAL *pValue);
static void PANMW_M2P_SetAttrNotification_mt(void *data);
static void PANMW_M2P_SetAttrValue_mt(void *data);
static PAN_ATTR_VAL getAttrInitVal(const PAN_ATTR_METADATA *pAttrMetadata, const PAN_ATTRIB_T *attrib, uint32_t numAttrib,  
				   SYSTEMCONFIG_HANDLE fileH, char* buf, uint32_t bufLen);
static void TM_ChangeListener_handler(PANMW_ATTR_CODE_t attrCode, const PAN_ATTR_VAL *pValue);

/*****************************************************************************\
  Functions implementation
\*****************************************************************************/

SYSTEM_STATUS PAN_CONF_Init(const PAN_ATTRIB_T *attrib, uint32_t numAttrib)
{
	SYSTEM_STATUS	   status= PAN_STATUS_OK;
	PAN_ATTR_METADATA   *pAttrMetadata;
	SYSTEMCONFIG_HANDLE fileH = SYSTEMCONFIG_HANDLE_INVALID;
	char buf[64] = "";
	PAN_ATTR_VAL attrVal;
	FILE *bootlogPathFile = NULL;

	PANOS_DECLARE_FUNCTION("PAN_CONF_Init");

	memset(listeners, 0, sizeof(listeners));
	listeners[0]=TM_ChangeListener_handler;

	s_writtenSetAdler32 = 0U;

	memset(attrValTable, 0, sizeof(attrValTable));

	pAttrMetadata = findAttrMeta(PANMW_ATTR_CODE_S_CFG_FILE);

	attrVal = getAttrInitVal(pAttrMetadata, attrib, numAttrib, fileH /* NULL at this stage */, 
				 buf, sizeof(buf));
	
	status = SYSTEMCONFIG_OpenFile(attrVal.ds.string.buf, &fileH); E(status);	

	/* clear notification flag */
	for(pAttrMetadata = attrMetaTable; pAttrMetadata->code != PANMW_ATTR_CODE_NULL ; ++pAttrMetadata)
	{
	    pAttrMetadata->flags &= ~PAN_ATTR_FLAG_NOTIFY_MW;
	    attrVal = getAttrInitVal(pAttrMetadata, attrib, numAttrib, fileH, buf, sizeof(buf));
	    PAN_UTIL_aData_cpy(&attrValTable[pAttrMetadata->code], &attrVal);
	    PANOS_LOG_INFO("init args: attr=%s val=%s", pAttrMetadata->name, PAN_UTIL_aData_toString(&attrVal));
	}

	status = initSet(); E(status);

	PANOS_LOG_INFO("PanConf(%p):", PanConf);
	printSet(PanConf);

	status = PAN_CONF_ATTR_RegisterChangeListener(mwChangeListener); E(status);

	if (PAN_CONF_ATTR_Get(PANMW_ATTR_CODE_S_BOOTLOG_FILE_NAME) != NULL &&
			PAN_CONF_ATTR_Get(PANMW_ATTR_CODE_S_BOOTLOG_MOUNT_FILE) != NULL)
	{
		static char fullBootlogPath[MAX_CONF_PATH_LEN];
		PAN_ABSTRACT_DATA adata = { .dt = PAN_DATATYPE_string, .ds = { .string = { fullBootlogPath  , sizeof(fullBootlogPath)}}} ;
		bootlogPathFile = fopen(PAN_CONF_ATTR_Get(PANMW_ATTR_CODE_S_BOOTLOG_MOUNT_FILE)->ds.string.buf, "r");
		E_CND(bootlogPathFile!=NULL);
		E_CND(fgets(fullBootlogPath, sizeof(fullBootlogPath), bootlogPathFile) != NULL);	
		fclose(bootlogPathFile);
		while (fullBootlogPath[strlen(fullBootlogPath)]=='\r' || fullBootlogPath[strlen(fullBootlogPath)]=='\n')
		{
			fullBootlogPath[strlen(fullBootlogPath)]=0;
		}
		strncat(fullBootlogPath, "/", sizeof(fullBootlogPath)-strlen(fullBootlogPath));
		strncat(fullBootlogPath, PAN_CONF_ATTR_Get(PANMW_ATTR_CODE_S_BOOTLOG_FILE_NAME)->ds.string.buf, sizeof(fullBootlogPath)-strlen(fullBootlogPath));
		PAN_CONF_ATTR_Set(PANMW_ATTR_CODE_S_BOOTLOG_FULL_FILE_NAME, &adata);
	}

	status = PAN_STATUS_OK;
	
E_EXIT:
	if(bootlogPathFile != NULL)
        {
		fclose(bootlogPathFile);
        }
	if (fileH != SYSTEMCONFIG_HANDLE_INVALID)
	{
		(void)SYSTEMCONFIG_CloseFile(fileH);
	}

	if(PAN_STATUS_OK != status){
		PAN_CONF_Term();
	}

	return status;
}


void PAN_CONF_Term(void)
{
	SYSTEM_STATUS	   sysStat;
	const PAN_ATTR_METADATA *pMeta;

	PANOS_DECLARE_FUNCTION("PAN_CONF_Term");

	/* - saving persistance data for the last time */
	if(PanConf && *PanConf){
		/* -- Remove dirty flag*/
		set_set_path_str(PanConf, PAN_CONF_DIRTY_BOOT_PATH, PAN_CONF_DIRTY_BOOT_CLEAN);
		/* -- saving the set */
		sysStat = PAN_CONF_SaveConf();
		if(sysStat != PAN_STATUS_OK){
			PANOS_LOG_ERROR("Failed to save set at termination");
		}
		set_free(PanConf);
		*PanConf = NULL;
	}

	for(pMeta = attrMetaTable; pMeta->code != PANMW_ATTR_CODE_NULL ; ++pMeta){
		if(PAN_DATATYPE_string == pMeta->type){
			PAN_UTIL_aData_free(&attrValTable[pMeta->code]);
		}
	}
	
	s_lastBootType = PAN_CONF_BOOT_TYPE_UNDEF;

	return;
}

SYSTEM_STATUS PAN_CONF_SaveConf(void)
{
	SYSTEM_STATUS	   sysStat = PAN_STATUS_OK;
	char				filePath[PAN_PATH_LEN];
	int				 fd = -1;
	char*			   persistentBuf = NULL;
	size_t			  persistentBufLen;
	ssize_t			 nwritten;
	uLong adler;
	
	PANOS_DECLARE_FUNCTION("PAN_CONF_SaveConf");

	snprintf(filePath, PAN_PATH_LEN - 1, "%s" PAN_SET_FILENAME, PAN_CONF_ATTR_Get(PANMW_ATTR_CODE_S_FILES__DEFAULT_STORAGE_DIR)->ds.string.buf);

	/* write the set's persistent nodes to a buffer */
	persistentBuf = set_write_alloc(PanConf);
	if (!persistentBuf)
	{
		sysStat = PAN_STATUS_FAILURE;
		E_GO_ERR("Failed to serialize set");
	}
	persistentBufLen = strlen(persistentBuf)+1U; /* include the terminator */
	adler = adler32(0U, (uint8_t*) persistentBuf, (int32_t)persistentBufLen);
	PANOS_LOG_INFO("s_writtenSetAdler32=%u new adler=%u", s_writtenSetAdler32, adler);
	if(adler == s_writtenSetAdler32)
	{
		PANOS_LOG_INFO("saved conf is identical to existing");
	}
	else
	{
		PANOS_LOG_INFO("saving modified set:");
		printSet(PanConf);

/*lint --e(960) */		if ((fd = open(filePath, O_WRONLY|O_CREAT|O_TRUNC,S_IRUSR|S_IWUSR)) < 0)
		{
			PANOS_LOG_ERROR("Failed to open file. filePath=%s", filePath);
			sysStat = PAN_STATUS_FAILURE;
			E_GO_ERR("");
		}

		PANOS_LOG_INFO("fd = %d", fd);
		
		nwritten = write(fd, &adler, sizeof(adler));
		if (nwritten < sizeof(adler))
		{
			sysStat = PAN_STATUS_FAILURE;
			E_GO_ERR("Failed to write adler32");
		}

		nwritten = write(fd, persistentBuf, persistentBufLen);
		if (nwritten < (ssize_t)persistentBufLen)
		{
			sysStat = PAN_STATUS_FAILURE;
			E_GO_ERR("Failed to write set-buffer");
		}

		s_writtenSetAdler32 = adler;
		PANOS_LOG_INFO("new s_writtenSetAdler32=%u", s_writtenSetAdler32);
	}

	sysStat = PAN_STATUS_OK;

E_EXIT:
	if (fd >= 0)
	{
		if(fsync(fd) != 0){
			PANOS_LOG_ERROR("Failed to Sync file Fd =%d", fd);
		}
		(void)close(fd);
	}

	PANOS_VFree(persistentBuf);

	return sysStat;
}

const PAN_ATTR_VAL* PAN_CONF_ATTR_Get(PANMW_ATTR_CODE_t att)
{
	const PAN_ATTR_VAL *rv = NULL;
	if(PAN_DATATYPE_null != attrValTable[att].dt){
		rv = &attrValTable[att];
	}
	return rv;
}

SYSTEM_STATUS PAN_CONF_ATTR_Set(PANMW_ATTR_CODE_t attrCode, const PAN_ATTR_VAL *pValue)
{
	PANOS_DECLARE_FUNCTION("PAN_CONF_ATTR_Set");
	PANOS_LOG_ASSERT(attrCode < PANMW_ATTR_CODE_LAST);
	if(PAN_UTIL_aData_cmp(&(attrValTable[attrCode]), pValue)){
		PAN_UTIL_aData_free(&(attrValTable[attrCode]));
		PAN_UTIL_aData_cpy(&(attrValTable[attrCode]), pValue);
		notifyListeners(attrCode);
	}
	return PAN_STATUS_OK;
}

SYSTEM_STATUS PAN_CONF_ATTR_RegisterChangeListener(PAN_CONF_ATTR_ChangeListener listener)
{
	SYSTEM_STATUS status = PAN_STATUS_FAILURE;
	uint32_t idx;

	for(idx = 0U ; idx < PAN_CONF_MAX_LISTENERS ; idx++)
	{
		if(listeners[idx] == NULL){
			listeners[idx] = listener;
			status = PAN_STATUS_OK;
			break;
		}
	}
	return status;
}

SYSTEM_STATUS PAN_CONF_ATTR_LoadDefault(PANMW_ATTR_CODE_t att, char* pathInSet)
{
	SYSTEM_STATUS status = PAN_STATUS_OK;
	set_t **subSet = set_get(PanConf, pathInSet);
	const PAN_ATTR_VAL *pVal = PAN_CONF_ATTR_Get(att);
	PANOS_DECLARE_FUNCTION("PAN_CONF_ATTR_LoadDefault");

	if(!subSet)
	{
	E_SET(NULL != pVal, status, PAN_STATUS_FAILURE);

	switch(pVal->dt)
	{
		case PAN_DATATYPE_null:
		case PAN_DATATYPE_int32:
		case PAN_DATATYPE_dateTime:
		/* not supported */
		PANOS_LOG_ERROR("attr %s with unsupported type", PAN_CONF_GetAttrName(att));
		status = PAN_STATUS_FAILURE;
		E_GO;
		break;
		case PAN_DATATYPE_uint32:
		set_set_path_u32(PanConf, pathInSet, pVal->ds.uint32);
		break;
		case PAN_DATATYPE_boolean:
		set_set_path_u32(PanConf, pathInSet, (pVal->ds.boolean ? 1U : 0U));
		break;
		case PAN_DATATYPE_string:
		set_set_path_str(PanConf, pathInSet, pVal->ds.string.buf);
		break;
			default:
				/*unknown parameter type*/
			PANOS_LOG_ERROR("attr %s with unsupported type", PAN_CONF_GetAttrName(att));
				status = PAN_STATUS_FAILURE;
				E_GO;
				break;
	}
	}

	status = PAN_STATUS_OK;

E_EXIT:

	return status;
}

PAN_DATATYPE_t PAN_CONF_GetAttrType(PANMW_ATTR_CODE_t attrCode)
{
	PAN_DATATYPE_t rv = PAN_DATATYPE_null;
	const PAN_ATTR_METADATA *pAttrMetadata = findAttrMeta(attrCode);
	if(NULL != pAttrMetadata){
		rv = pAttrMetadata->type;
	}
	return rv;
}

const char* PAN_CONF_GetAttrName(PANMW_ATTR_CODE_t attrCode)
{
	const char* rv = NULL;
	const PAN_ATTR_METADATA *pAttrMetadata = findAttrMeta(attrCode);
	if(NULL != pAttrMetadata){
		rv = pAttrMetadata->name;
	}
	return rv;
}

SYSTEM_STATUS PAN_CONF_PreInit_Begin(const PAN_ATTRIB_T *attrib, uint32_t numAttrib)
{
    SYSTEM_STATUS status= PAN_STATUS_OK;
    PAN_ATTR_VAL attrVal;

    PANOS_DECLARE_FUNCTION("PAN_CONF_PreInit_Begin");

    PANOS_LOG_INFO("begin");

    PAN_CONF_PreInit_End();

    /* fileH is NULL at this stage */
    attrVal = getAttrInitVal(findAttrMeta(PANMW_ATTR_CODE_S_CFG_FILE), attrib, numAttrib, 
			     SYSTEMCONFIG_HANDLE_INVALID, NULL, 0U);
  
    /* TBD is failure at this stage considered fatal? Maybe pre-init can succeed without the 
       need to access the config file
    */
    status = SYSTEMCONFIG_OpenFile(attrVal.ds.string.buf, &(PAN_CONF_PreInitData.fileH)); E(status);

    PAN_CONF_PreInitData.attrib = attrib;
    PAN_CONF_PreInitData.numAttrib = numAttrib;

    status = PAN_STATUS_OK;

E_EXIT:

    if(PAN_STATUS_OK != status){
	PAN_CONF_PreInit_End();
    }

    PANOS_LOG_INFO("end");

    return status;
}

/** @brief Terminates a PreInit session
 */
void PAN_CONF_PreInit_End(void)
{
    if(SYSTEMCONFIG_HANDLE_INVALID != PAN_CONF_PreInitData.fileH){
	(void)SYSTEMCONFIG_CloseFile(PAN_CONF_PreInitData.fileH);
    }
    PAN_CONF_PreInitData.fileH = SYSTEMCONFIG_HANDLE_INVALID;
}

SYSTEM_STATUS PAN_CONF_PreInit_GetAttr(PANMW_ATTR_CODE_t attrCode, PAN_ATTR_VAL *pVal,
				       char* buf, uint32_t bufLen)
{
	SYSTEM_STATUS	   status= PAN_STATUS_OK;
	PAN_ATTR_METADATA   *pAttrMetadata;

	PANOS_DECLARE_FUNCTION("PAN_CONF_PreInit_GetAttr");

	pVal->dt = PAN_DATATYPE_null;

	pAttrMetadata = findAttrMeta(attrCode);

	*pVal = getAttrInitVal(pAttrMetadata, PAN_CONF_PreInitData.attrib, 
			       PAN_CONF_PreInitData.numAttrib, PAN_CONF_PreInitData.fileH, buf, bufLen);

	status = (PAN_DATATYPE_null != pVal->dt) ? PAN_STATUS_OK : PAN_STATUS_FAILURE;
	
	return status;
}

/* Reads the contents of set file into allocated buffer that should be freed by the caller */
static uint8_t* setFileToBuf(const char* filePath)
{
	SYSTEM_STATUS   sysStat = PAN_STATUS_OK;
	struct stat	 st;
	int			 fd=-1;
	ssize_t		 nread;
	uint8_t*		pBuf = NULL;
	size_t			buffSize = 0U;
        int file = 0;

	PANOS_DECLARE_FUNCTION("setFileToBuf");
	PANOS_LOG_INFO("filePath = <%s>", filePath);
        /*open the file*/
	memset(&st, 0, sizeof(st));
	if ((file = open(filePath, O_RDONLY)) == 0)
        {
            PANOS_LOG_WARN("Failed to open the file");
            sysStat = PAN_STATUS_FAILURE;
            E_GO;

        }
	/* find out the file size */
	if (fstat(file, &st) < 0)
	{
		PANOS_LOG_INFO("failed to get file size"); /* Info only, because expected on bootstrap */
		sysStat = PAN_STATUS_FAILURE;
		E_GO;
	}

	if ((fd = open(filePath, O_RDONLY)) < 0)
	{
		PANOS_LOG_ERROR("failed to open file");
		sysStat = PAN_STATUS_FAILURE;
		E_GO;
	}

	PANOS_LOG_INFO("file size = %ld", (long int) st.st_size);
	buffSize = ((size_t)st.st_size); /* config file isn't that big... */
	pBuf = (uint8_t*)PANOS_Alloc( ((uint32_t)buffSize) + 1U);
	if (!pBuf)
	{
		PANOS_LOG_ERROR("failed to alloc buffer");
		sysStat = PAN_STATUS_FAILURE;
		E_GO;
	}

	nread = (ssize_t) read(fd, pBuf,buffSize);
	if (nread < 0)
	{
		PANOS_LOG_ERROR("failed to read from file");
		sysStat = PAN_STATUS_FAILURE;
		E_GO;
	}

	PANOS_LOG_INFO("num of bytes read = %d", nread);

	*(pBuf + nread) = 0U;
	
	sysStat = PAN_STATUS_OK;

E_EXIT:

	if (fd >= 0 || file >= 0)
	{
		PANOS_LOG_INFO(" \n Closing pan.set in setFileToBuf\n");	
		(void)close(fd);
		(void)close(file);
	}

	if ((sysStat != PAN_STATUS_OK) && pBuf)
	{
		PANOS_VFree(pBuf);
		pBuf = NULL;
		s_lastBootType = PAN_CONF_BOOT_TYPE_FROM_RESET;
		PANOS_LOG_INFO("s_lastBootType = PAN_CONF_BOOT_TYPE_FROM_RESET");
	}

	return pBuf;
}

static void printSet(set_t** set)
{
	char *pStart, *pEnd;
	char termChar;
	char* buf = NULL;
	
	PANOS_DECLARE_FUNCTION("printSet");

	buf = set_write_alloc(set);
	E_CND(buf != NULL);
	
	pStart = (pEnd = buf);
	
	for ( ; *pEnd != '\0' ; pEnd++)
	{
		if(*pEnd == '\n')
		{
			termChar = *pEnd;
			*pEnd = '\0';
			/* pStart is not used as the string itself for the remote chance
			   it holds sequences like "%s" etc that will cause printf to look
			   for extra params */
			PANOS_LOG_INFO("%s", pStart);
			pStart = pEnd;
			/* if a line has been printed no point in reprinting the newline char */
			if(termChar == '\n')
			{
				pStart++;
			}
			*pEnd = termChar;
		}
	}

	PANOS_VFree(buf);

E_EXIT:

	/* just for the sake of the E_EXIT label */
	return;
}

static PAN_ATTR_VAL loadAttrFromFile(const PAN_ATTR_METADATA *pMeta,
				     SYSTEMCONFIG_HANDLE fileH, 
				     char* buf, uint32_t bufLen)
{
	SYSTEM_STATUS status = PAN_STATUS_OK;
	uint32_t localBufLen = bufLen;
	char section[64];
	char keyword[64];
	size_t idx;
	PAN_ATTR_VAL rv = PAN_UTIL_aDATA_INITIALIZER;

	PANOS_DECLARE_FUNCTION("loadAttrFromFile");

	E_CND_INFO(NULL != pMeta->section);
	E_CND_INFO(NULL != pMeta->keyword);

	strncpy_safe(section, pMeta->section, sizeof(section));
	for(idx = 0U ; section[idx]!='\0' ; ++idx){
		section[idx] = (char)tolower(section[idx]);
	}

	strncpy_safe(keyword, pMeta->keyword, sizeof(section));
	for(idx = 0U ; keyword[idx]!='\0' ; ++idx){
		keyword[idx] = (char)tolower(keyword[idx]);
	}

	switch(pMeta->type)
	{
	    case PAN_DATATYPE_null:
	    case PAN_DATATYPE_int32:
	    case PAN_DATATYPE_dateTime:
		/* not supported */
		PANOS_LOG_ERROR("attr %s with unsupported type", pMeta->name);
		status = PAN_STATUS_FAILURE;
		E_GO;
		break;
	    case PAN_DATATYPE_uint32:
		status = SYSTEMCONFIG_GetIntegerValue(fileH, section, keyword, &(rv.ds.uint32));
		break;
	    case PAN_DATATYPE_boolean:
		status = SYSTEMCONFIG_GetBooleanValue(fileH, section, keyword, &(rv.ds.boolean));
		break;
	    case PAN_DATATYPE_string:
		localBufLen = bufLen;
		status = SYSTEMCONFIG_GetStringValue(fileH, section, keyword, &localBufLen, buf);
		break;
	    default:
		/*unknown type*/
		PANOS_LOG_ERROR("attr %s with unsupported type", pMeta->name);
		status = PAN_STATUS_FAILURE;
		E_GO;
		break;
	}

	if(SYSTEMCONFIG_STATUS_OK != status){
		PANOS_LOG_INFO("err=%s fileH=0x%x failed to get %s.%s",
			SYSTEMCONFIG_GetStatusString(status), fileH, pMeta->section, pMeta->keyword);
		E_GO_INFO("");
	}

	rv.dt = pMeta->type;

	if(PAN_DATATYPE_string == pMeta->type){
	    /* need to append null terminator */
	    if(localBufLen == bufLen){
		E_CND(localBufLen > 0U);
		--localBufLen;
	    }
	    buf[localBufLen] = '\0';
	    rv.ds.string.buf = buf;
	}

	status = PAN_STATUS_OK;

E_EXIT:

	if(PAN_STATUS_OK != status){
	    rv.dt = PAN_DATATYPE_null;
	}

	return rv;
}

static SYSTEM_STATUS initSet(void)
{
	char path[PAN_PATH_LEN];
	SYSTEM_STATUS status = PAN_STATUS_OK;
	uint8_t *buf = NULL, *setStr=NULL;
	static set_t *setObj;
	set_t **set; /* for the dirty boot flag */
	const char* dirtyBootFlag = NULL;
	PAN_ATTR_VAL unexpectedShutdown;
	uLong computedAdler;
	ssize_t len;	
	PANOS_DECLARE_FUNCTION("initSet");

	snprintf(path, PAN_PATH_LEN - 1, "%s" PAN_SET_FILENAME, PAN_CONF_ATTR_Get(PANMW_ATTR_CODE_S_FILES__DEFAULT_STORAGE_DIR)->ds.string.buf);

	buf = setFileToBuf(path);
	if(buf){
		memcpy(&s_writtenSetAdler32, buf, sizeof(s_writtenSetAdler32));
		PANOS_LOG_INFO("s_writtenSetAdler32=%u", s_writtenSetAdler32);
		setStr = buf+sizeof(s_writtenSetAdler32);
		len = strlen((char*)setStr)+1;
		computedAdler = adler32(0U, setStr, len);
		if(s_writtenSetAdler32 != computedAdler){
			s_lastBootType = PAN_CONF_BOOT_TYPE_INTEGRITY_FAILED;
			PANOS_LOG_ERROR("integrity check failed for set file %s", path);
			PANOS_VFree(buf);
			buf = NULL;
			s_writtenSetAdler32 = 0U;
		}
	}

	setObj = set_read((char*)setStr);
	if(NULL == setObj)
	{
		PANOS_LOG_INFO("creating new set");
		setObj = set_alloc("conf");
	}
	E_SET(setObj != NULL, status, PAN_STATUS_FAILURE);
	PanConf = &setObj;
	status = PAN_STATUS_OK;
	/* Handling dirty flag from before boot, setting dirty flag */
	if (s_lastBootType == PAN_CONF_BOOT_TYPE_UNDEF)
	{
		set = set_set(PanConf, PAN_CONF_DIRTY_BOOT_PATH );
		dirtyBootFlag = set_son_get_str(set);
		if (dirtyBootFlag && (strncmp(dirtyBootFlag,PAN_CONF_DIRTY_BOOT_DIRTY,strlen(PAN_CONF_DIRTY_BOOT_DIRTY)) == 0))
		{
			s_lastBootType = PAN_CONF_BOOT_TYPE_DIRTY;
			PANOS_LOG_INFO("s_lastBootType = PAN_CONF_BOOT_TYPE_DIRTY");
		}
		else
		{
			s_lastBootType = PAN_CONF_BOOT_TYPE_CLEAN;
			PANOS_LOG_INFO("s_lastBootType = PAN_CONF_BOOT_TYPE_CLEAN");
		}
	}
	set_set_path_str(PanConf, PAN_CONF_DIRTY_BOOT_PATH, PAN_CONF_DIRTY_BOOT_DIRTY);
E_EXIT:
	PANOS_VFree(buf);
	/* - before returning, update unexpectedShutdown attribute */
	memset(&unexpectedShutdown,'\0',sizeof(PAN_ATTR_VAL));
	unexpectedShutdown.dt=PAN_DATATYPE_boolean;
	unexpectedShutdown.ds.boolean=(s_lastBootType==PAN_CONF_BOOT_TYPE_DIRTY || s_lastBootType==PAN_CONF_BOOT_TYPE_INTEGRITY_FAILED)?true:false;
	PAN_CONF_ATTR_Set(PANMW_ATTR_CODE_B_STARTUP__UNEXPECTED_SHUTDOWN, &unexpectedShutdown);
	return status;
}

static PAN_ATTR_METADATA* findAttrMeta(PANMW_ATTR_CODE_t attrC)
{
	PAN_ATTR_METADATA* rv;
	for(rv = attrMetaTable ; rv->code != PANMW_ATTR_CODE_NULL ; ++rv){
		if(rv->code == attrC){
			break;
		}
	}
	if(PANMW_ATTR_CODE_NULL == rv->code){
		rv = NULL;
	}
	return rv;
}

static void notifyListeners(PANMW_ATTR_CODE_t attrC)
{
	uint32_t idx;
	const PAN_ATTR_VAL *pVal = PAN_CONF_ATTR_Get(attrC);

	for(idx = 0U ; idx < PAN_CONF_MAX_LISTENERS ; idx++)
	{
		if(listeners[idx] != NULL){
			listeners[idx](attrC, pVal);
		}
		else{
			break;
		}
	}
}

static void mwChangeListener(PANMW_ATTR_CODE_t attrCode, const PAN_ATTR_VAL *pValue){
	PAN_ATTR_METADATA* pMeta = findAttrMeta(attrCode);
	PANOS_DECLARE_FUNCTION("mwChangeListener");
	if(pMeta->flags & PAN_ATTR_FLAG_NOTIFY_MW && mwListener!=NULL){
		PANOS_LOG_INFO("PANMW_P2M_NotifyAttrValue:attr=%s value=%s",
			pMeta->name, PAN_UTIL_aData_toString(pValue));
		(void)mwListener(attrCode, pValue);
	}
}

static void PANMW_M2P_SetAttrNotification_mt(void *data)
{
	SetAttrNotificationData funcData;
	PAN_ATTR_METADATA* pMeta;
	PANOS_DECLARE_FUNCTION("PANMW_M2P_SetAttrNotification_mt");
	memcpy(&funcData, data, sizeof(funcData));
	pMeta = findAttrMeta(funcData.attrCode);
	E_AB_CND(NULL != pMeta);
	pMeta->flags &= ~PAN_ATTR_FLAG_NOTIFY_MW;
	if(funcData.enableFlag)
	{
		pMeta->flags |= PAN_ATTR_FLAG_NOTIFY_MW;
		if(attrValTable[funcData.attrCode].dt != PAN_DATATYPE_null && mwListener!=NULL)
		{
			(void)mwListener(funcData.attrCode, &(attrValTable[funcData.attrCode]));
		}
	}
E_EXIT:
	return;
}

PANMW_STAT PANMW_M2P_SetAttrNotification(PANMW_ATTR_CODE_t attrCode, bool enableFlag)
{
	SetAttrNotificationData funcData;
	memset(&funcData, 0, sizeof(funcData));
	funcData.attrCode = attrCode;
	funcData.enableFlag =  enableFlag;
	PANOS_DECLARE_FUNCTION("PANMW_M2P_SetAttrNotification");
	PANOS_LOG_INFO("attrCode=%u flag=%d", attrCode, enableFlag);
	(void)PAN_MT_CallByVal(PANMW_M2P_SetAttrNotification_mt, &funcData, sizeof(funcData));
	return PANMW_STAT_OK;
}

static void PANMW_M2P_SetAttrValue_mt(void *data)
{
	SetAttrValData funcData;
	PAN_ATTR_METADATA* pMeta;
	PANOS_DECLARE_FUNCTION("PANMW_M2P_SetAttrValue_mt");

	memcpy(&funcData, data, sizeof(funcData));
	pMeta = findAttrMeta(funcData.attrCode);
	E_AB_CND((NULL != pMeta) && (funcData.attrCode<PANMW_ATTR_CODE_LAST));
	
	if(pMeta->flags & PAN_ATTR_FLAG_MW_WRITABLE){
		PAN_CONF_ATTR_Set(funcData.attrCode, &funcData.val);
	}
	else{
		PANOS_LOG_ERROR("MW does not have write permission for %s", pMeta->name);
	}

E_EXIT:

	PAN_UTIL_aData_free(&funcData.val);

	return;
}

PAN_STAT PAN_SetAttrValue(PAN_ATTR_CODE_t attrCode, const PAN_ABSTRACT_DATA *pValue)
{
	return (PAN_STAT)PANMW_M2P_SetAttrValue(attrCode, pValue);
}

PANMW_STAT PANMW_M2P_SetAttrValue(PANMW_ATTR_CODE_t attrCode, const PAN_ATTR_VAL *pValue)
{
	PANMW_STAT status = PANMW_STAT_OK;
	SetAttrValData data;
	memset(&data, 0, sizeof(data));
	PANOS_DECLARE_FUNCTION("PANMW_M2P_SetAttrValue");
	PANOS_LOG_INFO("attrCode=%u value=%s", attrCode, PAN_UTIL_aData_toString(pValue));
	data.attrCode = attrCode;
	PAN_UTIL_aData_cpy(&data.val, pValue);

	status = PAN_MT_CallByVal(PANMW_M2P_SetAttrValue_mt, &data, sizeof(data));E(status);

	status = PANMW_STAT_OK;

E_EXIT:

	if(PANMW_STAT_OK != status)
	{
		PAN_UTIL_aData_free(&data.val);
	}

	return status;
}

PAN_CONF_BOOT_TYPE_t PAN_CONF_GetBootType(void)
{
	return s_lastBootType;
}


static struct {
	PAN_ATTR_CODE_t code;
	PAN_AttrValueListener listener;
} TM_Handlers[20];

static int32_t findTMHandler(PAN_ATTR_CODE_t attrCode)
{
	int32_t i;
	PANOS_DECLARE_FUNCTION("findTMHandler");
	for (i = 0u; i < sizeof(TM_Handlers)/sizeof(TM_Handlers[0]); i++)
	{
		if(TM_Handlers[i].code==attrCode)
		{
			return i;
		}
	}
	return -1;
}

PAN_STAT PAN_SetAttrNotification(PAN_ATTR_CODE_t attrCode, PAN_AttrValueListener listener)
{
	int32_t i;
	PANOS_DECLARE_FUNCTION("PAN_SetAttrNotification");
	i = findTMHandler(attrCode);
	if (i==-1)
	{
		i = findTMHandler(PAN_ATTR_CODE_NULL);
		if (i==-1)
		{
			PANOS_LOG_ERROR("Out of space");
			return PAN_STAT_ERR;
		}
		TM_Handlers[i].code=attrCode;
	}
	TM_Handlers[i].listener=listener;
	return PAN_STAT_OK;
}

static void TM_ChangeListener_handler(PANMW_ATTR_CODE_t attrCode, const PAN_ATTR_VAL *pValue)
{
	int32_t i;
	i = findTMHandler(attrCode);
	if (i>-1)
	{
		TM_Handlers[i].listener(attrCode, pValue);
	}
}

SYSTEM_STATUS PAN_CONF_ATTR_RegisterPANMWChangeListener(panmwListener listener)
{
	mwListener=listener;
	return PAN_STATUS_OK;
}


static PAN_ATTR_VAL getAttrInitVal(const PAN_ATTR_METADATA *pAttrMetadata, const PAN_ATTRIB_T *attrib, uint32_t numAttrib,  
				   SYSTEMCONFIG_HANDLE fileH, char* buf, uint32_t bufLen)
{	
    PAN_ATTR_VAL rv = PAN_UTIL_aDATA_INITIALIZER;
    uint32_t idx = 0U;

    PANOS_DECLARE_FUNCTION("getAttrInitVal");

    /* first priority - find in init-attribs */
    for(idx = 0U ; idx < numAttrib ; ++idx)
    {
	if(attrib[idx].attrCode == pAttrMetadata->code){
	    PANOS_LOG_ASSERT(attrib[idx].value.dt == pAttrMetadata->type);
	    rv = attrib[idx].value;
	    PANOS_LOG_INFO("init-attrib:%s", pAttrMetadata->name);
	    break;
	}
    }

    /* second priority - read from config file */
    if(PAN_DATATYPE_null == rv.dt)
    {
	rv = loadAttrFromFile(pAttrMetadata, fileH, buf, bufLen);
	if(PAN_DATATYPE_null != rv.dt)
	{
	    PANOS_LOG_INFO("file-attrib:%s", pAttrMetadata->name);
	}
    }
 
    /* third priority - use default value */
    if(PAN_DATATYPE_null == rv.dt)
    {
	switch(pAttrMetadata->type)
	{
	    case PAN_DATATYPE_uint32:
		rv.ds.uint32 = 0U;
		break;
	    case PAN_DATATYPE_boolean:
		rv.ds.boolean = false;
		break;
	    case PAN_DATATYPE_string:
		rv.ds.string.buf = "";
		break;
	    case PAN_DATATYPE_null:
	    case PAN_DATATYPE_int32:
	    case PAN_DATATYPE_dateTime:
	    default:
		/*unknown type*/
		PANOS_LOG_ERROR("attr %s with unsupported type", pAttrMetadata->name);
		E_GO;
		break;
	}
	PANOS_LOG_INFO("default-attrib:%s", pAttrMetadata->name);
	rv.dt = pAttrMetadata->type;
    }

E_EXIT:

    return rv;
}
