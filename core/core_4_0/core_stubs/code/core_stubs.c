/************************************* stb_stubs.c ************************************/
#include "type.h"
#include "apitype.h"
#include "apiofs.h"
#include "apiinit.h"
#include "file.h"
#include "dsmevent.h"
#include "nwtype.h"
#include "nwapi.h"
#include "xtvtypes.h"



#ifdef ENABLE_MHC_SUPPORT
#include "stdint.h"
#include "stdbool.h"
#endif

#include "xtvtypes.h"
#include "ucos.h"
/* HDI includes */
#include "device.h"


/*API includes */
#include "apiinit.h"
#include "apisvm.h"

#ifdef ENABLE_MHC_SUPPORT
#include "apimhc.h"
#endif

/* Intermodule includes*/
#include "initcore.h"                           /* task priorities etc */
#include "coretask.h"                           /* tasks info */
#include "xt_t048.h"
#include "database.h"
#include "xconn.h"
#ifdef SW_WATCHDOG_SUPPORT
#include "sw_wdt.h"
#endif

#include "coresock.h"
#include "SocketClass.h"
#include "DnsMediator.h"
#include "TreckDnsResolution.h"

#ifdef DEBUG_OVER_IP_USED
#include "ipdebug.h"
#endif /* DEBUG_OVER_IP_USED */
#ifdef PLAYER_USED
#include "vcal.h"
#endif

#ifdef EITSC_FAST_LOAD
#include "dbconfig.h"
#endif

#ifdef PRODUCT
/* iEngine task startup routine */
extern void InitIEngineTask(void);
#endif



#define OK 0

#define NW_HOSTS_MAX_DOMAIN_NAME_LENGTH     (256)
#define NW_HOSTS_MAX_IP_ADDRESS_LENGTH      (32)
#define NW_HOSTS_MAX_ALIAS_NAME_LENGTH      (256)


OS_EVENT *IP_EV_QUEUE;
OS_EVENT *UTIL_EV_QUEUE;
OS_EVENT *APP_EV_QUEUE;


#if (defined (ENABLE_PDL_SUPPORT) || defined(ENABLE_DLNA_NAVIGATOR) || defined(ENABLE_HTTP_PLAYER))
extern void ServiceLayerInit (void);
#endif
/* Semaphores */
OS_EVENT *task_sync_sem;
OS_EVENT *driver_sync_sem;
OS_EVENT *run_core_sem;
OS_EVENT *run_test_sem;
/* removed subtitle_reset_sem since it is unused from CORE_4_0 beginning, no CQ. */
OS_EVENT *modem_sem;
OS_EVENT *gui_mem_sem; /* CQ 18374 - shared gui memory semaphore */
OS_EVENT *g_snmp_start_sem;
OS_EVENT *sems_semaphore;
OS_EVENT *g_nvram_sem;
/* ULive01282138-[Power Manager] Changes to support low power (<0.5W) in passive standby mode*/

/*
 * CQ765257, sdf_buffer is accessed by 3 task (PES, SDF & Subtitle) without having any protection
 * So introduced a lock to synchronize it and hence to avoid random subtitle loss.
 */
OS_EVENT *g_sdf_buffer_mutex;
/*** CQ762707 ***/
#ifndef AR_BACKWARD_COMPATIBILITY
OS_EVENT *video_plane_ctrl_sem;
#endif /* AR_BACKWARD_COMPATIBILITY */

#ifdef CDB_USED
OS_EVENT *cdb_sync_sem;
OS_EVENT *cdb_task_sync_sem;
#endif

#ifdef HUFF_MAN_NO_QUEUE
OS_EVENT *huff_sync_sem;
#endif

#ifdef PLAYER_USED
OS_EVENT *srm_sync_sem;
OS_EVENT *ticket_md_sync_sem;
OS_EVENT *client_sync_sem;
#endif

OS_EVENT *svm_ip_status_sem;

OS_EVENT *cb_sync_sem;
OS_EVENT *g_lnb22khzflag_mutex;

OS_EVENT *heap_mem_sem;

/* Now Onwards this is used for Xdebug and also Non XDebug */
OS_EVENT *core_xdebug_semaphore;

#ifdef ENABLE_MHSI_SUPPORT
OS_EVENT *mw_mhsi_semaphore;
#endif

#if defined (DEBUG_OVER_IP_USED)
	OS_EVENT *ipdebug_keylog_sem = NULL;
#if !defined (CDI)
OS_EVENT *ipdebug_eth_sem = NULL;
#endif /* !CDI */
#endif /* DEBUG_OVER_IP_USED */

#ifdef ENABLE_WIFI_SUPPORT
OS_EVENT *wifi_sync_sem;
#endif /* ENABLE_WIFI_SUPPORT */


enum st_status {ST_DISABLED = 0x00, ST_ENABLED = 0xAB};

enum st_status GetSelfTestStatus(void);

/***************************************************************************/
/* stack assignment */
/****************************************************************************/

/* changed stacks to ULONGs and size / 4 (note size doubled in header file */

/* System */
static ULONG TaskSvmStack[SVM_STACK_ARRAY_SIZE / 4];

/* XTV */
#ifdef ENABLE_XTV_SUPPORT
static ULONG TaskPlbStack[PLB_STACK_ARRAY_SIZE / 4];
static ULONG TaskRecStack[REC_STACK_ARRAY_SIZE / 4];
#endif

/* PSI */
static ULONG TaskDbmStack[DBM_STACK_ARRAY_SIZE / 4];

static ULONG TaskDbmWdgStack[DBM_WDG_STACK_ARRAY_SIZE / 4];

static ULONG TaskMemFreeStack[MEMFREE_STACK_ARRAY_SIZE / 4];

/* LOW SPEED DATA */
static ULONG TaskLsdStack[LSD_STACK_ARRAY_SIZE / 4];

/* DOWNLOAD */
static ULONG TaskDldStack[DLD_STACK_ARRAY_SIZE / 4];

/* TASK 63 */
static ULONG Task254Stack[T254_STACK_ARRAY_SIZE / 4];

/* SUBTITLE TASKS */
#ifdef ENABLE_SUBT_SUPPORT

static ULONG TaskSubStack[SUB_STACK_ARRAY_SIZE / 4];

static ULONG TaskSdfStack[SDF_STACK_ARRAY_SIZE / 4];

static ULONG TaskPesStack[PES_STACK_ARRAY_SIZE / 4];

#endif /* ENABLE_SUBT_SUPPORT */

#ifdef ENABLE_STB_TTXT_SUPPORT
static ULONG TaskTeletextStack[TTXT_STACK_ARRAY_SIZE / 4];
#endif /*ENABLE_STB_TTXT_SUPPORT*/

/* RTC TIMER TASK */
static ULONG TaskRtcStack[RTC_STACK_ARRAY_SIZE / 4];

static ULONG TaskModemStack[MDM_STACK_ARRAY_SIZE / 4];

static ULONG TaskHuffStack[HUFF_STACK_ARRAY_SIZE / 4];

#ifdef ENABLE_CRID_RESOLVER_SUPPORT
static ULONG TaskCRInterfaceStack[CRI_STACK_ARRAY_SIZE / 4];
static ULONG TaskCRSearchStack[CRS_STACK_ARRAY_SIZE / 4];
#endif /* ENABLE_CRID_RESOLVER_SUPPORT */


#ifdef GFXTASK_USED
/* GFX TASK */
static ULONG TaskGfxStack[GFX_STACK_ARRAY_SIZE / 4];
#endif

#ifdef GIFTASK_USED
static ULONG TaskGifStack[GIF_STACK_ARRAY_SIZE / 4];
OS_EVENT *GIF_EV_QUEUE;
#endif  /* GIFTASK_USED */

#ifdef CMM_USED
/* COMPACTING MEMORY MANAGER TASK */
static ULONG TaskCMMStack[CMM_STACK_ARRAY_SIZE / 4];
#endif

#ifdef OFS_USED
/* OBJECT FILE SYSTEM TASK */
static ULONG TaskOfsStack[OFS_STACK_ARRAY_SIZE / 4];
#endif

#ifdef FFS_USED
/*FLASH FILE SYSTEM TASK*/
static ULONG TaskFFSStack[FFS_STACK_ARRAY_SIZE / 4];
#endif

#ifdef DSMCC_USED
/* DSMCC TASK */
static ULONG TaskDsmStack[DSM_STACK_ARRAY_SIZE / 4];
#endif

#ifdef HTTPC_USED
/* HTTPC TASK */
static ULONG TaskHttStack[HTT_STACK_ARRAY_SIZE / 4];
#endif

#ifdef IP_STACK_USED
/* IP TASKS */
static ULONG TaskIpStack[IP_STACK_ARRAY_SIZE / 4];
static ULONG TaskSnmpStack[SNMP_STACK_ARRAY_SIZE / 4];
#endif

#ifdef CDB_USED
static ULONG CDBStack[CDB_STACK_ARRAY_SIZE / 4];
#endif

#ifdef GRAPHICS_DV3_USED
static ULONG TaskOSDRefreshStack[OSD_REFRESH_STACK_ARRAY_SIZE / 4];
#endif
#ifdef ENABLE_XTV_SUPPORT
static ULONG TaskTrgStack[TRG_STACK_ARRAY_SIZE / 4];
#endif /* ENABLE_XTV_SUPPORT */

#if defined (IP_VOD_PLAYER_USED) && !defined (CDI)
static ULONG PlayFromMemoryStack[PFM_STACK_ARRAY_SIZE / 4];
#endif
#ifdef PLAYER_USED
static ULONG PlayerStack[PLAYER_STACK_ARRAY_SIZE / 4];
#endif/*PLAYER_USED*/

#ifdef DEBUG_OVER_IP_USED
static ULONG TaskIpDebugStack[IPDEBUG_STACK_ARRAY_SIZE/ 4];
#endif

#ifdef ENABLE_SATCR_SUPPORT
  static ULONG SATCRStack[SATCR_STACK_ARRAY_SIZE / 4];
#endif /* ENABLE_SATCR_SUPPORT */

#ifdef IP_STACK_USED
static ULONG TaskUtilStack[UTIL_STACK_ARRAY_SIZE/ 4];
#endif /*IP_STACK_USED*/

#ifdef ENABLE_OOB_SUPPORT
static ULONG TaskOobStack[OOB_STACK_ARRAY_SIZE / 4];
extern OS_EVENT *OOB_EV_QUEUE;
#elif defined (IP_CMDC_SI_CLIENT)
static ULONG TaskCalStack[CAL_STACK_SIZE / 4];
extern OS_EVENT *CAL_EV_QUEUE;
#endif


#ifdef ENABLE_STATISTICSENGINE_SUPPORT
    extern int SE_OS_CreateProcess(void);
#endif

#if defined (ENABLE_EPG_DYNAMIC_ADS_SUPPORT)
extern void DLTASK_CreateOSTask(void);
#endif

/***************************************************************************/
/* queue area declaration */
/****************************************************************************/
/* System */
static void *svm_queue[SVMQ_SIZE];

/* XTV */
#ifdef ENABLE_XTV_SUPPORT
static void *plb_queue[PLBQ_SIZE];
static void *rec_queue[RECQ_SIZE];
#endif /* ENABLE_XTV_SUPPORT */

#ifdef ENABLE_CRID_RESOLVER_SUPPORT
static void *cri_queue[CRI_Q_SIZE];
static void *crs_queue[CRS_Q_SIZE];
#endif /* ENABLE_CRID_RESOLVER_SUPPORT */

/* User Interface */
static void *app_queue[APPQ_SIZE];

/* PSI */
static void *dbm_queue[DBMQ_SIZE];
static void *mfr_queue[MFRQ_SIZE];

/* LOW SPEED DATA */
static void *lsd_queue[LSDQ_SIZE];

/* Download task */
static void *dld_queue[DLDQ_SIZE];

/* Subtitle tasks */
#ifdef ENABLE_SUBT_SUPPORT
static void *sub_queue[SUBQ_SIZE];
static void *sdf_queue[SDFQ_SIZE];
static void *pes_queue[PESQ_SIZE];
#endif /* ENABLE_SUBT_SUPPORT */

#ifdef ENABLE_STB_TTXT_SUPPORT
/* Teletext queue */
static void *ttxt_queue[TTXTQ_SIZE];
#endif /*ENABLE_STB_TTXT_SUPPORT*/

/* modem queue */
static void *mdm_queue[MDMQ_SIZE];

/* huffman queue */
static void *huff_queue[HUFFQ_SIZE];

#ifdef GFXTASK_USED
/* Gfx queue */
static void *gfx_queue[GFXQ_SIZE];
#endif

#ifdef GIFTASK_USED
static void *gif_queue[GIFQ_SIZE];
#endif  /* GIFTASK_USED */

#ifdef OFS_USED
/* Object File System queue */
static void *ofs_queue[OFSQ_SIZE];
#endif

#ifdef DSMCC_USED
/* DSMCC queue */
static void *dsm_queue[DSMQ_SIZE];
#endif

#ifdef HTTPC_USED
/* HTTPC queue */
static void *htt_queue[HTTQ_SIZE];
#endif

#ifdef IP_STACK_USED
/* IP queue */
static void *ip_queue[IPQ_SIZE];
#endif

#ifdef GRAPHICS_DV3_USED
/* OSD wrapper queue */
static void *f_osd_queue[OSD_SIZE];
#endif

#ifdef ENABLE_XTV_SUPPORT
static void *trg_queue[TRGQ_SIZE];
#endif

#ifdef CDB_USED
/* compact database queue */
static void *cdb_queue[CDBQ_SIZE];
#endif

#ifdef FFS_USED
static void *ffs_queue[FFS_SIZE];
#endif

#if defined (IP_VOD_PLAYER_USED) && !defined (CDI)
/* PFM queue */
static void *pfm_queue[PFMQ_SIZE];
#endif /*IP_VOD_PLAYER_USED*/

#ifdef PLAYER_USED
/* Player Queue */
static void *player_queue[PLAYERQ_SIZE];
#endif /* PLAYER_USED */

#ifdef ENABLE_OOB_SUPPORT
static void *oob_queue[OOBQ_SIZE];
#else
#ifdef IP_CMDC_SI_CLIENT
static void *cal_queue[CALQ_SIZE];
#endif
#endif

#ifdef IP_STACK_USED
static void *util_queue[UTILQ_SIZE];
#endif /*IP_STACK_USED*/

#if defined ENABLE_OOB_SUPPORT || defined IP_CMDC_SI_CLIENT
extern void AsyncSIInitialise(void);
#endif

#ifdef ENABLE_SATCR_SUPPORT
static void *satcr_queue[SATCR_SIZE];
#endif /* ENABLE_SATCR_SUPPORT */

/*CQ 1128698*/
/* CQ 1288593 : UPNP manager is used for multiple feature switches so one common one
   used to enable it */
#ifdef ENABLE_UPNP_MANAGER
static void *upnp_mgr_queue[UPNP_MGRQ_SIZE];
#endif

#ifdef OQTP_USED
void OQTPInitialise();
#endif






















typedef enum
{
    SPEED_300 = 300,
}CONNECTION_SPEEDS;

typedef enum
{
   O_RDONLY = 0,
   O_WRONLY ,
   O_RDWR,
   O_NONE
}OPEN_MODE;

#if 0
typedef enum nw_status{
    NWS_OK = 0x00,
    NWS_NOT_OK,
    NWS_PARAMETER_ERROR,
    NWS_OVERFLOW
}NW_STATUS;
#endif

typedef enum
{
    LINE_NOT_IN_USE                 = 0,
    LINE_IN_USE_NOT_CONNECTED       = 1,
    LINE_IN_USE_CONNECTED           = 2,
    LINE_IN_USE_OTHER               = 3
}LINE_STATUSES;

/*! \brief   Error return codes */
typedef enum
{
    FFS_ERR_OK = 0,   /*!< Successful */

    FFS_ERR_END_OF_FILE = 1,  /*!< Attempt to write beyond end of file */

    FFS_ERR_FILE = 2,  /*!< Corrupt file */

    FFS_ERR_OUT_OF_SPACE = 3,  /*!< Out of storage space - write operation failed*/

    FFS_ERR_FILE_NOT_FOUND = 4,  /*!< File not found in volume */

    FFS_ERR_FLASH_FAILED = 5,  /*!<  Flash erase or program failure */

    FFS_ERR_PARAMETER = 6,  /*!< Invalid parameter passed to function */

    FFS_ERR_FILE_EXISTS = 7, /*!<  File already exists - on file creation */

    FFS_ERR_NOT_REQUIRED = 8,  /*!< Requested consolidation process is not required*/

    FFS_ERR_TIMEOUT = 9, /*!< Timeout */

    FFS_ERR_OK_CONSOLIDATED = 10,  /*!< Completed OK with a consolidation process */

    FFS_ERR_OPEN_MODE = 11, /*!< wrong open mode */

    FFS_ERR_NOT_SUPPORTED = 12, /*!< FFS is not supported */

    FFS_ERR_MAX_OPEN_FILES_REACHED = 13, /*!< Many files are opened */

    FFS_ERR_FILE_ALLREADY_OPENED = 14, /*!< File is allready opened */

    FFS_ERR_DIR_ALREADY_EXISTS = 15,  /*!< Directory already exists for the requested path */

    FFS_ERR_ACCESS_DENIED = 16,  /* !<  if there is no enough permission given to application to create the directory.*/

    FFS_ERR_DIR_PATH_NOT_FOUND = 17,  /* !< One of the directory / subdirectory in the given path name - is not found */

    FFS_ERR_NOT_A_DIR = 18, /* !< given pathname is not a directory */

    FFS_ERR_DIR_IS_NOT_EMPTY = 19, /* !< One or more files in the directory are not yet deleted */

    FFS_ERR_DIR_BUSY = 20 /* !< Directory is in use by application or system */


} FFS_ERROR;


#if 0
/* This structure will be used for performing operation wih LINUX hosts file. */
typedef struct hosts_file_entries
{
    char domain_name[NW_HOSTS_MAX_DOMAIN_NAME_LENGTH];/* This should be filled with domain name information. */
    char ip_address[NW_HOSTS_MAX_IP_ADDRESS_LENGTH];/* This should be filled with IP-address information. */
    char alias_name[NW_HOSTS_MAX_ALIAS_NAME_LENGTH];/* This should be filled with alias name information. */
}NW_HOSTS_FILE_ENTRIES;
#endif


/* Payload associated with srg acquisition */
typedef struct ofs_pl_dsmcc_srg_acquired
{
  ULONG carousel_id;
  UBYTE component_tag;
}OFS_PL_DSMCC_SRG_ACQUIRED;


/*Payload associated with OFS_EV_WRITE_OBJECT */
typedef struct ofs_pl_write_object
{
  OBJ_TAG   object_tag;
  UBYTE     *buffer;
  ULONG     length;
} OFS_PL_WRITE_OBJECT;

STATUS FMClose (FM_FILE *file_handle)
{
    return OK;
}

void FMInitFile (void)
{
    return;
}

STATUS FMOpen (const UBYTE *file_name, const UBYTE *file_open_mode, ULONG *file_size, FM_FILE *file_handle, UBYTE **p_p_obj_data)
{
    return 0;
}

STATUS FMRemove (const UBYTE *file_name)
{
    return 0;
}

STATUS FMGetFileSize(const UBYTE *file_name, ULONG *file_size)
{
    return 0;
}

STATUS FMRead (void *buffer, ULONG size, FM_FILE *file_handle, ULONG *length)
{
    return 0;
}

STATUS FMSeek (FM_FILE *file_handle, LONG *offset, int origin)
{
    return 0;
}

STATUS OfsCloseSourceArchiveFromFM(const UBYTE *object_name, USHORT indx)
{
    return 0;
}

STATUS OfsDsmccCloseObject(USHORT indx)
{
    return 0;
}

FFS_ERROR COREFFS_Close(const ULONG file_id)
{
    return 0;
}

void SVMARInitialise(void)
{
}

STATUS APIRegisterCompXDebug (const char *comp_name, UBYTE *comp_id, UBYTE enabled, ULONG default_levels, const char *version_string, void *unit_test_cb)
{
    return 0;
}

void XCInitIPAndMemoryFrontends(void)
{

}

int CA_Initialise(ULONG core_version, ULONG *ca_version)
{
	return 0;
}

void Core_RegisterComponentsToXdebug(void)
{
}

void CoreSetCommandLineArguments(ULONG argc, UBYTE** argv)
{
}

void InitPPPDriver(void)
{
	int i = 0;
}
/*CQ861259: PDL - asset download stuck at 0% ..*/
void SetEthernetInterfaceOpenStatus(BOOLEAN value)
{
	BOOLEAN i = value;
}

STATUS OpenRs232(IP_NETWK_IFACE *pCfg)
{
	return OK;
}

STATUS OpenCableModem(void)
{
  STATUS ret = OK;
  return ret;
}

void CoreGetOOBCfgParams(OOB_CONFIG_PARAM *oct_region_info)
{
}

void SetExtendedError(UBYTE area, UBYTE fault)
{
}

STATUS CloseEthernet(BOOLEAN forced_close)
{
    return OK;
}

STATUS ClosePPPInterface(void)
{
    return OK;
}

STATUS CloseCableModem(void)
{
    return OK;
}

CONNECTION_SPEEDS getModemSpeed(void)
{
  return SPEED_300;
}

unsigned long getMyIpAddress(void)
{
  unsigned long myIpAddress = 0;
  return (myIpAddress);
}

unsigned long getHisIpAddress(void)
{
  unsigned long hisIpAddress = 0;
  return (hisIpAddress);
}


STATUS ConnectIntPstn(IP_NETWK_IFACE *pCfg)
{
	return OK;
}
STATUS ConnectExtPstn(IP_NETWK_IFACE *pCfg)
{
	return OK;
}
STATUS OpenEthernet(BOOLEAN dhcp_enable)
{
	return OK;
}

FFS_ERROR COREFFS_Open(const UBYTE *filename,OPEN_MODE open_mode, const ULONG file_size,
                          const BOOLEAN create,  ULONG *file_id, const ULONG open_flag)
{
    return 0;
}

STATUS OfsConvertFileStatus (STATUS file_status)
{
    return 0;
}

STATUS OfsOpenFromFM(const UBYTE *object_name, UBYTE *open_mode, ULONG *size, USHORT index, UBYTE **file_base, BOOLEAN sync_post)
{
    return 0;
}

BOOLEAN IsIpAddressAcquired(void)
{
	return TRUE;
}

FFS_ERROR COREFFS_Read(const ULONG file_id, const ULONG offset,
                           UBYTE *data,  ULONG * length)
{
    return FFS_ERR_NOT_SUPPORTED;
}

void OfsProcessDsmccCarouselDisabled(void)
{
    return;
}

void OfsProcessDsmccCarouselUpdated(void)
{
    return;
}

void OfsProcessDsmccObjectAcquired (OFS_PL_DSMCC_OBJECT_ACQUIRED *payload)
{
    return;
}

void OfsProcessDsmccObjectNotAcquired(OFS_PL_DSMCC_OBJECT_NOT_ACQUIRED *payload)
{
    return;
}

FFS_ERROR COREFFS_Delete(const UBYTE *filename)
{

#if defined FFS_USED
    return FFS_Delete(filename);
#elif defined JFFS_USED
    return JFFS_Delete(filename);
#else
    return FFS_ERR_NOT_SUPPORTED;
#endif

}

STATUS GetExtendedError(UBYTE *area, UBYTE *fault)
{
    return OK;
}

HDI_STATUS HDIGetLineStatus (LINE_STATUSES *status_p)
{
    return OK;
}

STATUS OfsEnquireDsmccObjectVersion(UBYTE *object_name, ULONG *p_version)
{
    return OK;
}


STATUS OfsDsmccAcquireNamedObject (UBYTE *object_name, OBJ_TAG object_tag)
{
    return OK;
}

void OfsProcessDsmccSRGAcquired(OFS_PL_DSMCC_SRG_ACQUIRED *payload)
{
    return;
}

void OfsActionWriteObject(OFS_PL_WRITE_OBJECT *payload)
{
    return;
}

void OfsActionAtvefTrigger(UBYTE *payload)
{
    return;
}

void OfsProcessDsmccCarouselEnabled(OFS_PL_DSMCC_START_URL *payload)
{
    return;
}


NW_STATUS NWSetHostsEntry(NW_HOSTS_FILE_ENTRIES *hosts_entries,
                          NW_INT32_T hostsCount)
{
    return OK;
}

STATUS OfsReadAtvefTriggerPayload(TAG tag,
                                  UBYTE *ptr,
                                  UBYTE ptr_len)
{
    return OK;
}

STATUS OfsReadDsmccStartUrl(TAG tag, UBYTE *ptr, UBYTE ptr_len)
{
    return OK;
}

STATUS OfsOpenSourceArchiveFromFM(const UBYTE *object_name, UBYTE *open_mode, ULONG obj_size, USHORT index, UBYTE **obj_ptr)
{
    return OK;
}

NW_STATUS NWUpdateSocketStatus(NW_INT32_T socket_fd, NW_INT32_T flag)
{
	return OK;
}

NW_STATUS NWSocketCallbackRegister(NW_INT32_T socket_fd,
                                   NW_SOCKET_CALLBACK_FN_PTR callback,
                                   NW_INT32_T flags)
{
	return OK;
}


STATUS OfsGetDSMCCObjNameList(UBYTE *carousel_id_tag,
                              USHORT *no_of_objects,
                              OBJECT_REQUEST *object_request,
                              OBJ_NAME_LIST *obj_name_list,
                              BOOLEAN count_only_flag)
{
	return OK;
}

ULONG crc32(ULONG crc, const UBYTE *buf, ULONG len)
{
    return 0;
}


XSTATUS X48_TIME_Notify_Available(const XTIME *time)
{
	return XSTATUS_OK;
}

STATUS AMSMGR_NotifyTDTAvailable(void)
{
    STATUS status = NOT_OK;

    return status;
}

NW_STATUS NWSocketCallbackRegisterEx(NW_INT32_T socket_fd,
                                   NW_SOCKET_CALLBACK_PARAM_FN_PTR callback_param,
                                   NW_VOID_T *user_param_ptr,
                                   NW_INT32_T flags)
{
	return OK;
}

NW_STATUS NWSocketCallbackUnRegister(NW_INT32_T socket_fd)
{
	return OK;
}

#if 0
void OfsActionWriteObject(OFS_PL_WRITE_OBJECT *payload)
{
	return OK;
}
#endif

FFS_ERROR COREFFS_GetFileInfo(const UBYTE *filename, ULONG *file_id,
                                 ULONG *file_size)
{
	return OK;
}

STATUS OfsCreateDirectory(UBYTE *object_name)
{
	return OK;
}

STATUS OfsChangeDirectoryMode(UBYTE *pPath, OFS_FILESYS_MODE action)
{
	return OK;
}

FFS_ERROR COREFFS_GetFileSize(const ULONG file_id, ULONG *file_size)
{
	return OK;
}

STATUS OFSWrite (OBJ_TAG object_tag,
                   void *buffer,
                   ULONG bytes_to_write,
                   ULONG *bytes_written,
                   BOOLEAN sync_flag)

{
	return OK;
}

STATUS OfsRemoveDirectory(UBYTE *object_name)
{
	return OK;
}

STATUS OfsRenameDirectory(UBYTE *psrc, UBYTE *pdest)
{
	return OK;
}

USHORT GetEthernetInterfaceStatus(void)
{
      return 0;
}

int tfDhcpGetOptionData(int option, int vendor_specific_option, void *option_data, unsigned int *option_data_len)
{
     return 0;
}



void InitOSQueues(void)
{
#ifdef ENABLE_XTV_SUPPORT
  PLB_EV_QUEUE = OSQCreate(plb_queue, PLBQ_SIZE);
  REC_EV_QUEUE = OSQCreate(rec_queue, RECQ_SIZE);
#endif /* ENABLE_XTV_SUPPORT */
#ifdef ENABLE_CRID_RESOLVER_SUPPORT
  CRI_EV_QUEUE = OSQCreate(cri_queue, CRI_Q_SIZE);
  CRS_EV_QUEUE = OSQCreate(crs_queue, CRS_Q_SIZE);
#endif /* ENABLE_CRID_RESOLVER_SUPPORT */
  APP_EV_QUEUE = OSQCreate(app_queue, APPQ_SIZE);
#ifdef GFXTASK_USED
  GFX_EV_QUEUE = OSQCreate(gfx_queue, GFXQ_SIZE);
#endif

#ifdef GIFTASK_USED
  GIF_EV_QUEUE = OSQCreate(gif_queue, GIFQ_SIZE);
#endif

#ifdef OFS_USED
  OFS_EV_QUEUE = OSQCreate(ofs_queue, OFSQ_SIZE);
#endif

#ifdef DSMCC_USED
  DSM_EV_QUEUE = OSQCreate(dsm_queue, DSMQ_SIZE);
#endif

#ifdef HTTPC_USED
  HTT_EV_QUEUE = OSQCreate(htt_queue, HTTQ_SIZE);
#endif

#ifdef IP_STACK_USED
  IP_EV_QUEUE = OSQCreate(ip_queue, IPQ_SIZE);
#endif

#ifdef CDB_USED
  CDB_EV_QUEUE = OSQCreate(cdb_queue, CDBQ_SIZE);
#endif

#ifdef GRAPHICS_DV3_USED
  OSD_EV_QUEUE = OSQCreate(f_osd_queue, OSD_SIZE);
#endif

#ifdef ENABLE_XTV_SUPPORT
  TRG_EV_QUEUE = OSQCreate(trg_queue, TRGQ_SIZE);
#endif /* ENABLE_XTV_SUPPORT */

#ifdef FFS_USED
  FFS_EV_QUEUE = OSQCreate(ffs_queue, FFS_SIZE);
#endif

#if defined (IP_VOD_PLAYER_USED) && !defined (CDI)
  PFM_EV_QUEUE = OSQCreate(pfm_queue, PFMQ_SIZE);
#endif
#ifdef PLAYER_USED
  PLAYER_EV_QUEUE = OSQCreate(player_queue, PLAYERQ_SIZE);
#endif /* PLAYER_USED */

#ifdef ENABLE_OOB_SUPPORT
  OOB_EV_QUEUE = OSQCreate(oob_queue, OOBQ_SIZE);
#elif defined (IP_CMDC_SI_CLIENT)
  CAL_EV_QUEUE = OSQCreate(cal_queue, CALQ_SIZE);
#endif


#ifdef IP_STACK_USED
  UTIL_EV_QUEUE = OSQCreate(util_queue, UTILQ_SIZE);
#endif /*IP_STACK_USED*/

#ifdef ENABLE_SATCR_SUPPORT
  SATCR_EV_QUEUE = OSQCreate(satcr_queue, SATCR_SIZE);
#endif /* ENABLE_SATCR_SUPPORT */

/* CQ 1128698*/
/* CQ 1288593 : UPNP manager is used for multiple feature switches so one common one
   used to enable it */
#ifdef ENABLE_UPNP_MANAGER
  UPNP_MGR_EV_QUEUE = OSQCreate(upnp_mgr_queue, UPNP_MGRQ_SIZE);
#endif
}

void InitOSSems(void)
{
  task_sync_sem = OSSemCreate(1);
  driver_sync_sem = OSSemCreate(0);
  run_test_sem = OSSemCreate(0);
  run_core_sem = OSSemCreate(0);

#ifdef PLAYER_USED
  srm_sync_sem = OSSemCreate(0);
#endif /* PLAYER_USED */

  cb_sync_sem = OSSemCreate(0);
/* CQ 11879
 * CP 11-09-02
 * The modem semaphore was posted in the modem initialisation, this resulted
 * in the semaphore allowing two things to hold the semaphore at the same
 * time.  Changed the creation to be held on create so first post sets the
 * semaphore to be free, not setting it to allow two clients.
 */
  modem_sem = OSSemCreate(0);

/*
 * CQ765257, sdf_buffer is accessed by 3 task (PES, SDF & Subtitle) without having any protection
 * So introduced a lock to synchronize it and hence to avoid random subtitle loss.
 */
  g_sdf_buffer_mutex = OSSemCreate(1);

/* CQ18374 - Creation of shared gui heap semaphore */
  gui_mem_sem = OSSemCreate(1);

  /* Used to control when the SNMP task starts running. IP task posts it when
   * it is up and running.
   */
  g_snmp_start_sem = OSSemCreate(0);

 /*Create Semaphore to protect access to SEMS linked list*/
  sems_semaphore = OSSemCreate(1);
  g_nvram_sem = OSSemCreate(1);

#ifdef PLAYER_USED
  /* Used to prevent client calls client is closed */
  client_sync_sem = OSSemCreate(1);

  ticket_md_sync_sem = OSSemCreate(0);
#endif

#ifdef CDB_USED
  cdb_sync_sem = OSSemCreate(1);
  cdb_task_sync_sem = OSSemCreate(0);
#endif
#ifdef HUFF_MAN_NO_QUEUE
 huff_sync_sem = OSSemCreate(0);
#endif
  g_lnb22khzflag_mutex = OSSemCreate(1);

  core_xdebug_semaphore = OSSemCreate(1);

#ifdef ENABLE_MHSI_SUPPORT
  mw_mhsi_semaphore = OSSemCreate(0);
#endif

#if defined (DEBUG_OVER_IP_USED)
    ipdebug_keylog_sem = OSSemCreate(1);
#if !defined (CDI)
   ipdebug_eth_sem = OSSemCreate(0);
#endif
#endif /* DEBUG_OVER_IP_USED */

    svm_ip_status_sem = OSSemCreate(0);

    /* CQ754088 - Creating Semaphore to protect access to Heap
        memory as Heap memory APIs are called from different
        context.
     */
    heap_mem_sem = OSSemCreate(1);

    /*** CQ762707 ***/
    /* Video plane semaphore is created to avoid context switching while
       enabling/disabling from different contexts */
#ifndef AR_BACKWARD_COMPATIBILITY
    video_plane_ctrl_sem = OSSemCreate(1);
#endif /* AR_BACKWARD_COMPATIBILITY */

#ifdef ENABLE_WIFI_SUPPORT
    wifi_sync_sem = OSSemCreate(1);
#endif /* ENABLE_WIFI_SUPPORT */

}

void InitOSTasks(void)
{
  void *TaskAppStack;
  ULONG app_us_size;

#if (defined (NDS_VOD_CLIENT_USED ) || defined(BB_VOD_CLIENT_USED))
  /* VOD Client Initialisation */
  VCALInit();
#endif

  /* ULive00854217 */
#if defined ( SW_WATCHDOG_SUPPORT )
  SW_WDT_Init ( );
#endif  /* SW_WATCHDOG_SUPPORT */

#ifdef ENABLE_SATCR_SUPPORT
  OSAddTask(SATCRTask, SATCR_PRIORITY,
            SATCRStack, SATCR_STACK_SIZE);
#endif /* ENABLE_SATCR_SUPPORT */

#ifdef ENABLE_XTV_SUPPORT
  OSAddTask(PlaybackCoreTask, PLB_PRIORITY,
            TaskPlbStack, PLB_STACK_SIZE);

  OSAddTask(RecordCoreTask, REC_PRIORITY,
            TaskRecStack, REC_STACK_SIZE);
#endif /* ENABLE_XTV_SUPPORT */


  OSAddTask(RtcTask, RTC_PRIORITY,
            TaskRtcStack, RTC_STACK_SIZE);

#ifdef ENABLE_CRID_RESOLVER_SUPPORT
  OSAddTask(EventCRSearchTask, CRS_PRIORITY,
            TaskCRSearchStack, CRS_STACK_SIZE);

  OSAddTask(EventCRInterfaceTask, CRI_PRIORITY,
            TaskCRInterfaceStack, CRI_STACK_SIZE);
#endif /* ENABLE_CRID_RESOLVER_SUPPORT */

#if (defined (ENABLE_PDL_SUPPORT) || defined(ENABLE_DLNA_NAVIGATOR) || defined(ENABLE_HTTP_PLAYER))
  ServiceLayerInit ();
#endif

#ifdef GFXTASK_USED
  OSAddTask(GfxTask, GFX_PRIORITY,
            TaskGfxStack, GFX_STACK_SIZE);
#endif /* GFXTASK_USED */

#ifdef GIFTASK_USED
  OSAddTask(GifTask, GIF_PRIORITY,
            TaskGifStack, GIF_STACK_SIZE);
#endif  /* GIFTASK_USED */

#ifdef OFS_USED
  OSAddTask(OfsTask, OFS_PRIORITY,
            TaskOfsStack, OFS_STACK_SIZE);
#endif /* OFS_USED */

#ifdef CMM_USED
  OSAddTask(CMMTask, CMM_PRIORITY,
            TaskCMMStack, CMM_STACK_SIZE);
#endif /* CMM_USED */

#ifdef DSMCC_USED
  OSAddTask(DsmccTask, DSM_PRIORITY,
            TaskDsmStack, DSM_STACK_SIZE);
#endif /* END OF DSMCC_USED */

#ifdef HTTPC_USED
  OSAddTask(HttpcTask, HTT_PRIORITY,
            TaskHttStack, HTT_STACK_SIZE);
#endif /* END OF HTTPC_USED */

#ifdef ENABLE_XTV_SUPPORT
  OSAddTask(EventTriggerCoreTask, TRG_PRIORITY,
            TaskTrgStack, TRG_STACK_SIZE);
#endif /* ENABLE_XTV_SUPPORT */

#ifdef CDB_USED
  OSAddTask(CDBTask, CDB_TASK_PRIORITY,
            CDBStack, CDB_STACK_SIZE);
#endif

#ifdef GRAPHICS_DV3_USED
  OSAddTask(OSDRefreshTask, OSD_REFRESH_PRIORITY,
            TaskOSDRefreshStack, OSD_REFRESH_STACK_SIZE);
#endif

#ifdef DEBUG_OVER_IP_USED
    OSAddTask(IPDebugTask, IPDEBUG_PRIORITY,
            TaskIpDebugStack, IPDEBUG_STACK_SIZE);
#endif /* DEBUG_OVER_IP_USED */

#if defined ENABLE_OOB_SUPPORT || defined IP_CMDC_SI_CLIENT
AsyncSIInitialise();
#endif

#ifdef OQTP_USED
OQTPInitialise();
#endif

#ifdef FFS_USED
  OSAddTask(FFS_Task,FFS_PRIORITY,TaskFFSStack,FFS_STACK_SIZE);
#endif

#if defined (IP_VOD_PLAYER_USED) && !defined (CDI)
  OSAddTask(PlayFromMemoryTask, PFM_TASK_PRIORITY,
            PlayFromMemoryStack, PFM_STACK_SIZE);
#endif
#ifdef PLAYER_USED
  OSAddTask(PlayerTask, PLAYER_PRIORITY,
            PlayerStack, PLAYER_STACK_SIZE);
#endif /* PLAYER_USED */
#ifdef ENABLE_OOB_SUPPORT
OSAddTask(OobTask, OOB_PRIORITY,
            TaskOobStack, OOB_STACK_SIZE);
#elif defined (IP_CMDC_SI_CLIENT)
OSAddTask(CalTask, CAL_PRIORITY,
            TaskCalStack, CAL_STACK_SIZE);
#endif

/* CQ 1268598 Create the SDBM task */
#ifdef ENABLE_SERVICE_DB_MANAGER
    SDBMCORE_CreateOSTask();
#endif /* ENABLE_SERVICE_DB_MANAGER */

/*STATISTICSENGINE component will create a task for statisticsengine support This
change is done for Auto Favourites feature support*/
#ifdef ENABLE_STATISTICSENGINE_SUPPORT
    (void)SE_OS_CreateProcess();
#endif

/* CQ 892697 - NDS Dynamic Lite Implementation */
#if defined (ENABLE_EPG_DYNAMIC_ADS_SUPPORT)
    (void)DLTASK_CreateOSTask();
#endif

/* CQ:999926*/
#ifdef FEATURE_MCHAI_DEBUGGER
/* adding 2 tasks - JDWPTask (priority:196) and JDWPProcessTask (priority:197)
   for java debugger support */
   initJDWPTask();
#endif /* FEATURE_MCHAI_DEBUGGER */


    sal_lnx_register_socket_if();

}

/* Register Linux as the socket interface with SAL */
int sal_treck_register_socket_if(void)
{
    return 0;
}


#ifdef CORE_HTTP_LITE


#ifndef LLT_HARM_CORE

HDI_STATUS HDIWatchdogKick (void)
{
    return 0;
}

HDI_STATUS HDIWatchdogEnable (void)
{
    return 0;
}

void CoreDebug(const char *msg_str, ...)
{
#ifdef DEBUG_STRINGS_TO_RS232
    char error_buffer[256];
    va_list argptr;

    /* Time stamp */
    strcpy(error_buffer, "CORE: ");
    GetCurrentLocalTimeString(error_buffer + 6);

    /* Error message */
    va_start(argptr, msg_str);
    (void)Corevsnprintf(error_buffer + 21, (CORE_LOG_BUFFER_LENGTH - 21), msg_str, argptr);
    va_end(argptr);

    /* RS232 TX */
    SendRs232Info((UBYTE *)error_buffer);
#endif
}



HDI_STATUS HDIInit (ULONG *self_test_result_p)
{
    return 0;
}

XSTATUS XINIT_MWXTVServicesEnterRunStage(	XINIT_RUN_STAGE	run_stage,
											void			*reserved		 )
{
	return XSTATUS_OK;
}

#else

/*******************************************************************************
 *
 *  Function Name : GetSelfTestStatus
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/

enum st_status GetSelfTestStatus(void)
{
    return ST_DISABLED;
}
short HttpGetHostByNameAsync(BYTE* name,HTTP_ASYNC_DNS_QUERY* http_async_dns_query)
{
    return 0;
}

#endif /*LLT_HARM_CORE */

//typedef byte  * TRECK_PFBYTE;
typedef int   * TRECK_PFINT;
//typedef word  * TRECK_PFWORD;
typedef long  * TRECK_PFLONG;
//typedef dword * TRECK_PFDWORD;
typedef char  * TRECK_PFCHAR;
typedef void  * TRECK_PFVOID;
typedef const char  * TRECK_PFCCHAR;
//typedef const byte  * TRECK_PFCBYTE;
typedef const void  * TRECK_PFCVOID;
typedef const struct treck_timeval * TRECK_PCTIMEVAL;
typedef struct treck_fd_set * TRECK_PFDSET;
typedef const struct treck_sockaddr *TRECK_PCSOCKADDR;

#define MAX_DOMAIN_NAME_LEN  (255)

/* net path */
typedef struct _net_loc
{
  UBYTE host_id[MAX_DOMAIN_NAME_LEN]; /* server identity - either in form of domain name or ip address */
  USHORT port;                        /* connecting port */
  USHORT secure_port;                 /* connecting secure http port */
}NET_LOC;


int treck_getpeername(int sock_desc,PSOCKADDR addr,PFINT addrlen)
{
    return 0;
}

unsigned long treck_inet_addr(char *ip_address_dotted_string_ptr)
{
    return 0;
}

int treck_getsockopt(int sock_desc, int level, int option_name,
                      TRECK_PFCHAR option_value, TRECK_PFINT optionlen)
{
	    return 0;
}

extern int treck_select(int fd, TRECK_PFDSET fd_read, TRECK_PFDSET fd_write,
                      TRECK_PFDSET fexception,  TRECK_PCTIMEVAL timeout)
{
	    return 0;
}

int treck_setsockopt(int sock_desc, int level, int option_name,
                      TRECK_PFCCHAR option_value, int optionlen)
{
	    return 0;
}

int treck_send(int sock_desc, TRECK_PFCCHAR buffer, int buflen, int flags)
{
	    return 0;
}

extern int treck_connect(int sock_desc, TRECK_PCSOCKADDR addr, int addrlen)
{
	    return 0;
}

extern int treck_recv(int sock_desc, TRECK_PFCHAR  buffer, int buflen, int flags)
{
	    return 0;
}

int treck_socket(int family, int type, int protocol)
{
	    return 0;
}


#endif

