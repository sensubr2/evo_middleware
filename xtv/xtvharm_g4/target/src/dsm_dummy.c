/**/

#include "xporting.h" /*for OS functions and status*/
#include "xdebug_ng.h"
#include "so_types.h"
#ifndef DSS_PLATFORM
#include "playlist_engine.h"
typedef XSTATUS PLE_STATUS;
#include <errno.h> /* for errno */
#else
#include "ple_api.h"
#endif
#include "xtvfsapi.h"
#include "xtvliteh.h"
#include "devmgr.h"
#include "meta_def.h"
#include "meta_ext_rasp.h"
#include "meta_ext_rasp_int.h"
#include "plo_api.h"
#include "ple_config.h"
#include "meta_srv.h" // for MetaSrvGetDuration	
//#include "xtvlite.h" // for TARGET_MAX_FILENAME
//TODO re-arrange debug prints
#ifndef DSS_PLATFORM
#define COREDriverDebug printf
#endif



#define IS_LEGAL_SO_INDEX(i) ((i > ILLEGAL_ARRAY_INDEX) && (i < MAX_SO))
#define IS_LEGAL_PL_INDEX(i) ((i > ILLEGAL_ARRAY_INDEX) && (i < MAX_PL))

#define MAX_PATH  (256)
#define READ_CLUSTERS   10240
#define MAX_LINE_SIZE   3000
#define MIN_LINE_SIZE   1
#define MEM_POOL_SIZE   MAX_SO_ENTRIES*MAX_PL

#ifdef DSS_PLATFORM 
#define SD_RASP_TYPE_DSS 1           //TODO CLEAN
#else
#define SD_RASP_TYPE_PCR
#endif
/* defines for DSS parsing. imported from meta_nrt.c */
#define PAYLOAD_LENGTH       188
#define DSS_PAYLOAD_LENGTH   130
#define DSS_PTS_ADB_LENGTH   8 /* shouldn't be 9? */

#define PLHDR_PREFIX_PF_MSK 	0x8000
#define	PLHDR_PREFIX_BB_MSK	    0x4000
#define	PLHDR_PREFIX_CF_MSK		0x2000
#define	PLHDR_PREFIX_CS_MSK		0x1000
#define	PLHDR_PREFIX_SCID_MSK	0x0FFF
#define	PLHDR_MFCFFAFID_MF_MSK	0x80
#define	PLHDR_MFCFFAFID_CFF_MSK	0x40
#define	PLHDR_MFCFFAFID_AFID_TC	0x04
#define LATENCY 30000
#ifdef XDEBUG_LEVEL_FATAL_ENABLE
#undef XDEBUG_LEVEL_FATAL_ENABLE
#endif
#ifdef DSS_PLATFORM // todo SUBSTITTUTION_MODES_SUPPORT
typedef struct PLO_ActionTable_{
	DSM_AD_INSERTION_MODE  dsm_mode;
	SO_STATE               so_state;
	PL_ENTRY_ACTION        pl_action;
}PLO_ActionTable;
#endif

XDEBUG_DEFINE_FILE(__FILE__,HARM)
/* declare external function foung in xconn.h */
/*extern XCONNECTION SVM_XCGetLiveXconnectionValue(void);*/
/*****************************************************************************\
	\Variables
\*****************************************************************************/
/* current size of mem_pool is 84byte * 200 = 16800bytes */
static SO_ENTRY mem_pool[MEM_POOL_SIZE]; 

void * SOSem = XNULL;
static XULONG SOSemCurrTask = 0xffffffff;
static int SOSemCounter = 0;

static SO_OBJECT SOArray[MAX_SO];
static int             SOCount = 0;
static XBOOL           SO_Initialized = XFALSE;
static PL_OBJECT PLArray[MAX_PL];
static int             PLCount = 0;
static XBOOL           PLO_Initialized = XFALSE;
META_EXT_RASP_HANDLE				gRaspHandle = 0;
static XBOOL			endTimeUpdated = XFALSE;
static XULONG		   rbItemEndTime = 0;
#ifdef DSS_PLATFORM // todo SUBSTITTUTION_MODES_SUPPORT
DSM_AD_INSERTION_MODE g_substitution_mode = DSM_SUBSTITUTION_MODE;
#endif
static XULONG watchout_pts = 0;
static int watchout_flag = 1;
/* META_TIME rec_init_time = 0; */
/* META_TIME rec_duration = 0; */
XULONG rec_start_pts = 0, rec_end_pts = 0, total_ms;
/*****************************************************************************\
	\Functions prototypes
\*****************************************************************************/
PLE_STATUS CoreReturnedToBroadcast(XCONNECTION xcon)
{}
PUBFUNC XSTATUS SO_Unlock(void);
PUBFUNC XSTATUS SO_Lock(void);
PUBFUNC DSM_STATUS DsmUtils_CopyFile(DSM_FileName *src_file, DSM_FileName *target_file);
PRVFUNC int GetSOIndexFromSOHandle (_in_ SO_HANDLE so_handle);
PRVFUNC void AllocateNewSOHandle(_out_ SO_HANDLE *so_handle);
PUBFUNC DSM_STATUS DsmUtils_ResetChannel(DSM_Channel_Id *schannel_id);
PUBFUNC DSM_STATUS DsmUtils_ResetFile(DSM_FileName *file);
PUBFUNC DSM_STATUS DsmUtils_CopyChannel(DSM_Channel_Id *source_channel,DSM_Channel_Id *target_channel);
/*===========================================================================*/
PRVFUNC void XLIndexPortRaspEventsCb(META_EXT_RASP_HANDLE			rasp_handle,
META_EXT_RASP_EVENT_TYPE		rasp_event_type,
META_EXT_RASP_EVENT_INFO		rasp_event_info,
META_EXT_RASP_USER_COOKIE	cookie);
PUBFUNC const SO_ENTRY * SO_GetEntry(_in_ SO_HANDLE so_handle,
_in_ SO_ENTRY_ID entry_id);
PRVFUNC void XLIndexPortRaspFreeListenerCb(META_EXT_RASP_HANDLE		raspHandle,
META_EXT_RASP_USER_COOKIE	cookie);
XULONG are_we_set(XULONG pts,  XULONG *real_need_pts);

/*****************************************************************************\
	\Functions
\*****************************************************************************/
PUBFUNC XSTATUS MEMPOOL_Init (void)
{
	XDEBUG_DEFINE_FUNC(MEMPOOL_Init)

	/*int i;*/
	
	memset(mem_pool,0,(sizeof(SO_ENTRY))*MEM_POOL_SIZE);
	/*for (i=0; i < MEM_POOL_SIZE; i++)
	{
		mem_pool[i].private_data.is_mem_allocated = XFALSE;
		mem_pool[i].private_data.index_in_mem_pool = i;
	}*/
	return XSTATUS_OK;
}

/*===========================================================================*/
PUBFUNC SO_ENTRY * MEMPOOL_AllocateNode (void)
{
	XDEBUG_DEFINE_FUNC(MEMPOOL_AllocateNode)

	int i;
	
	for (i=0; i <MEM_POOL_SIZE; i++)
	{
		if (mem_pool[i].private_data.is_mem_allocated == XFALSE)
		{
			mem_pool[i].private_data.is_mem_allocated = XTRUE;
			mem_pool[i].private_data.index_in_mem_pool = i;
			XDEBUG_LOW_REPORT_1(0u,"Allocate node in index %d", i);
			break;
		}
	}
	
	if (i == MEM_POOL_SIZE)
	{ 
		XDEBUG_WARNING_0(0u, "Allocation failed. did not found a free node in mem pool");
		return XNULL;
	}

	return (&mem_pool[i]);
}

/*===========================================================================*/
PUBFUNC XSTATUS MEMPOOL_DeallocateNode (_in_ SO_ENTRY *entry)
{
	XDEBUG_DEFINE_FUNC(MEMPOOL_DeallocateNode)

	XSTATUS status = XSTATUS_OK;
	int index = ILLEGAL_ARRAY_INDEX;
	
	index = entry->private_data.index_in_mem_pool;
	if ( (index > ILLEGAL_ARRAY_INDEX) && (index < MEM_POOL_SIZE) )
	{
		memset(&mem_pool[index],0,sizeof(SO_ENTRY));
		mem_pool[index].private_data.is_mem_allocated = XFALSE;
		mem_pool[index].entry_id = ILLEGAL_SO_ENTRY;
	}
	else
	{
		XDEBUG_ERROR_1(0u, "Invalid entry index %d", index);
		XDEBUG_ASSERT_ZERO("Invalid entry index");
		status = X_ERROR;
	}

	return status;
}

/*===========================================================================*/
PUBFUNC XSTATUS SO_Init(void)
{
	XDEBUG_DEFINE_FUNC(SO_Init)

		XSTATUS status = X_ERROR;
	int i;

	XDEBUG_LOW_REPORT_0( 0u,"Start.");

	if (SO_Initialized != XFALSE)
	{
		XDEBUG_ERROR_0( 0u,"SO already initialized.");
		XERR_GO(0);
	}

	SO_Initialized = XTRUE;
	if (X_NDS_OS_CreateSemaphore ( &SOSem, 1 ) != X_NDS_OS_STATUS_OK)
	{
		XDEBUG_ERROR_0( 0u,"Failed to create SOSem.");
		XERR_GO(0);
	}
	MEMPOOL_Init();

	/* Initialize global data structure */
	for (i = 0 ; i < MAX_SO ; i++)
	{
		/*SOArray[i].so_size = 0;
		SOArray[i].so_handle = ILLEGAL_SO_HANDLE;*/
		memset(&SOArray[i], 0, sizeof (SO_OBJECT));
	}

	SOCount = 0;
	status = XSTATUS_OK;

	XDEBUG_EXIT_POINT;
	return status;
}

PUBFUNC XSTATUS SO_Create(_in_ SO_TYPE_LOCATOR* so_locator, _out_ SO_HANDLE *so_handle)
{
	XDEBUG_DEFINE_FUNC(SO_Create)

		XSTATUS status = XSTATUS_OK;
	int i;

	XDEBUG_LOW_REPORT_1( 0u,"Start.so_type =%d",so_locator->so_type);

	XERR_OK_GO(SO_Lock());

	*so_handle = ILLEGAL_SO_HANDLE;
	/* for testing */
	if 	(SOCount > 5)
	{
		XDEBUG_ERROR_2( 0u,"current so num %d, max so num %d",SOCount , MAX_SO);
		//DsmcPvr_PrintConnectionsTable(XFALSE,0);
	}
	/*---*/


	if ((SOCount == MAX_SO) || (so_handle == XNULL) || (SO_Initialized == XFALSE))
	{
		status = X_ERROR;
		XDEBUG_ERROR_3( 0u,"Cannot create so. current so num %d, max so num %d, so init %d",
			SOCount, MAX_SO, SO_Initialized);
		XERR_GO(0);
	}
	else
	{
		/* find next free entry */		
		for (i = 0 ; i < MAX_SO ; i++)
		{
			if (SOArray[i].so_handle == ILLEGAL_SO_HANDLE)
			{
				break;
			}
		}
		SOArray[i].so_locator.so_type = SO_INVALID;
		SOArray[i].so_size = 0;
		SOArray[i].ref_count = 0;
		SOArray[i].top_offset = SO_UNLIMITED_FILE_SIZE;/*ILLEGAL_OFFSET;*/
		SOArray[i].tail_offset = 0;/*ILLEGAL_OFFSET;*/
		SOArray[i].pHead = XNULL;
		SOArray[i].pTail = XNULL;
		SOArray[i].so_locator.so_type |= so_locator->so_type;
		switch(so_locator->so_type)
		{
		case SO_LIVE:
			DsmUtils_CopyChannel(&(so_locator->dsm_channel), &(SOArray[i].so_locator.dsm_channel));
			DsmUtils_ResetFile(&(SOArray[i].so_locator.dsm_file));
			break;
		case SO_PLAY:
			DsmUtils_CopyFile(&(so_locator->dsm_file), &(SOArray[i].so_locator.dsm_file));
			DsmUtils_ResetChannel(&(SOArray[i].so_locator.dsm_channel));
			break;
		case SO_RECORD:
			DsmUtils_CopyChannel(&(so_locator->dsm_channel), &(SOArray[i].so_locator.dsm_channel));
			DsmUtils_CopyFile(&(so_locator->dsm_file), &(SOArray[i].so_locator.dsm_file));
			break;
		default:
			XDEBUG_ERROR_1( 0u,"Illegal so_type %d", so_locator->so_type);
			XDEBUG_ASSERT_ZERO("Illegal so_type");
			status = X_ERROR;
			XERR_GO(0);
			break;
		}
		AllocateNewSOHandle(so_handle); 
		SOArray[i].so_handle = (*so_handle);
		SOCount++;

		XDEBUG_LOW_REPORT_2( 0u,"SO created. so_handle %d, num of SOs %d", *so_handle, SOCount);
	}

	XDEBUG_EXIT_POINT;
	SO_Unlock();
	return status;
}

/*===========================================================================*/
PUBFUNC XSTATUS SO_Delete(_in_ SO_HANDLE so_handle)
{
	XDEBUG_DEFINE_FUNC(SO_Delete)

		XSTATUS status = XSTATUS_OK;
	SO_ENTRY *pNode = XNULL;
	SO_ENTRY *pTmpNode = XNULL;
	int i = ILLEGAL_ARRAY_INDEX;

	XDEBUG_LOW_REPORT_1(0u, "SO_Delete Start.so_handle =%d",so_handle);

	XERR_OK_GO(SO_Lock());

	i = GetSOIndexFromSOHandle (so_handle);
	if ((so_handle > ILLEGAL_SO_HANDLE) && (IS_LEGAL_SO_INDEX (i)))
	{
		pNode = SOArray[i].pHead;
		while (pNode != XNULL)
		{
			pTmpNode = pNode;
			pNode =  pNode->private_data.pNext;
			status = MEMPOOL_DeallocateNode (pTmpNode);
			if (status !=0) 
			{
				XDEBUG_ERROR_1( 0u,"failed to delete entry_id %d", pTmpNode->entry_id);
				break;
			}      
		}
		SOArray[i].so_handle = ILLEGAL_SO_HANDLE;
		SOArray[i].so_size = 0;
		SOCount--;
		XDEBUG_LOW_REPORT_2( 0u,"SO deleted. so_handle %d, num of SOs %d", so_handle, SOCount);
	}
	else
	{
		status = X_ERROR;
		XDEBUG_ERROR_1( 0u,"invalid so_handle %d", so_handle);
	}

	XDEBUG_EXIT_POINT;
	SO_Unlock();
	return status;
}


PUBFUNC XSTATUS SO_Unlock(void)
{
	XDEBUG_DEFINE_FUNC(SO_Unlock)

	int os_stat = X_NDS_OS_STATUS_OK;
	XSTATUS status = XSTATUS_OK;

	if (SOSem != XNULL)
	{
		XDEBUG_ASSERT( SOSemCounter > 0 );
		SOSemCounter--;
		if (SOSemCounter == 0)
		{
			os_stat = X_NDS_OS_ReleaseSemaphore(SOSem);
			SOSemCurrTask = 0xffffffff;
			if(X_NDS_OS_STATUS_OK != os_stat)
			{
				status = X_ERROR;
			}
			else
			{
				status = XSTATUS_OK;
			}
		}
	}

	XDEBUG_ASSERT(status==XSTATUS_OK);
	return status;
}

PUBFUNC XSTATUS SO_AddEntry(_in_  SO_HANDLE so_handle,
							_in_  const SO_ENTRY *so_entry,
							_out_ SO_ENTRY_ID *entry_id)
{
	XDEBUG_DEFINE_FUNC(SO_AddEntry)

	XSTATUS status = XSTATUS_OK;
	XULONG file_duration = ILLEGAL_DURATION;

	int size ;
	SO_ENTRY *pNode;
	SO_OBJECT *so;
	XULONG duration;
	int i = ILLEGAL_ARRAY_INDEX;
	XUCHAR dir_name [SO_MAX_FILE_NAME]="";

	XDEBUG_LOW_REPORT_1( 0u,"Start.so_handle =%d",so_handle);

	XERR_OK_GO(SO_Lock());

	i = GetSOIndexFromSOHandle (so_handle);
	if ((so_handle > ILLEGAL_SO_HANDLE) && (IS_LEGAL_SO_INDEX (i)) && (so_entry != XNULL))
	{
		so = &SOArray[i];
		size = so->so_size;

		if (size < MAX_SO_ENTRIES)
		{
			pNode = MEMPOOL_AllocateNode ();

			XDEBUG_ASSERT(pNode != XNULL);
			if (pNode == XNULL)
			{
				status = X_ERROR;
				XDEBUG_ERROR_0( 0u,"Failed to allocate new node. Add entry failed");
				XERR_GO(0);
			}

			/* copy entry data into entry in array */
			pNode->item_type = so_entry->item_type;
			pNode->avail_id = so_entry->avail_id;
			pNode->in_time_offset = so_entry->in_time_offset;
			pNode->out_time_offset = so_entry->out_time_offset;
			pNode->in_pts = so_entry->in_pts;
			pNode->out_pts = so_entry->out_pts;
			pNode->adUCRID = so_entry->adUCRID;
			pNode->duration = so_entry->duration;
			pNode->entry_id = pNode->private_data.index_in_mem_pool;

			if (strncmp(so_entry->p_filename, "", SO_MAX_FILE_NAME) != 0)
			{
				strncpy (dir_name, so_entry->p_filename,SO_MAX_FILE_NAME);
				strncpy (pNode->p_filename, so_entry->p_filename,SO_MAX_FILE_NAME);
				//sprintf (pNode->p_filename, "%s\\STREAM.STR", pNode->p_filename); // XAppLow dont use dir but the whole path
			}
			else
			{
				strncpy (pNode->p_filename, RB_FILENAME, SO_MAX_FILE_NAME);
			}

			*entry_id = pNode->entry_id;


			pNode->private_data.pNext = XNULL;
			pNode->private_data.pPrev = XNULL;

			/* add it to tail of list */
			if (so->pHead == XNULL)
			{
				/* list is empty - head and tail point to first node */
				so->pHead = pNode;
				so->pTail = pNode;
			}
			else
			{
				so->pTail->private_data.pNext = pNode;
				pNode->private_data.pPrev = so->pTail;
				so->pTail = pNode;
			}     
			so->so_size++;

			/* if the end time is not defined get the time from XPVR */
			if (so_entry->item_type == E_SO_ITEM_TYPE_PLAYBACK)
			{
				if (so_entry->out_time_offset == OFFSET_INIT_VAL && 
					so_entry->in_time_offset == OFFSET_INIT_VAL)
				{
					//status = XPVR_GetFileDurationByFileName (dir_name, &file_duration);
					XDEBUG_ERROR_1( 0u,"No offsets and no duration for entry %d", so_entry->entry_id);
					/*if (status == XSTATUS_OK)
					{
						pNode->in_time_offset = 0;
						pNode->out_time_offset = file_duration;
					}
					else
					{
						XDEBUG_ASSERT_ZERO("Could not get duration from xpvr");
						status = X_ERROR;
					}*/

				}
				
				/*if (pNode->out_time_offset != SO_UNLIMITED_FILE_SIZE) 
					duration = pNode->out_time_offset - pNode->in_time_offset;
				else
					duration = SO_UNLIMITED_FILE_SIZE;*/
				duration = so_entry->duration;
				if (so->so_locator.so_type == SO_PLAY)
				{
					if (size == 0)
					{
						pNode->accumulative_time_offset = duration;
					}
					else
					{
						if (pNode->private_data.pPrev->accumulative_time_offset == SO_UNLIMITED_FILE_SIZE) 
						{
							pNode->accumulative_time_offset = SO_UNLIMITED_FILE_SIZE;
						}
						else {
							pNode->accumulative_time_offset =  pNode->private_data.pPrev->accumulative_time_offset + duration; 
						}
					}
				}
				else
				{
					/* set the accumulative_time_offset = duration since in live\record SO we do not have 
					the out time offset in the stage when inserting playback item. This will be updated
					according to the index out of the live record entry in a later stage
					*/
					pNode->accumulative_time_offset = duration;
				}
			}
			else
			{
				if (so->so_locator.so_type & SO_PLAY)
					pNode->item_type = E_SO_ITEM_TYPE_PLAYBACK;
				pNode->accumulative_time_offset = SO_UNLIMITED_FILE_SIZE;
				pNode->out_time_offset = SO_UNLIMITED_FILE_SIZE;
			}
			XDEBUG_HIGH_REPORT_6(0u,"Added entry: id=%d, type = %s, file_name=%s, in_to=(%ld), out_to(%ld), accumulative(%ld) ",
									pNode->entry_id, pNode->item_type == E_SO_ITEM_TYPE_LIVE?"LIVE":"PLAY", pNode->p_filename,
									pNode->in_time_offset, pNode->out_time_offset, pNode->accumulative_time_offset);
			XDEBUG_HIGH_REPORT_5(0u, "in_pts(%lu), out_pts(%lu), duration=(%ld), adUCRID=(%ld), so_size now=(%d)",
									pNode->in_pts.low, pNode->out_pts.low, pNode->duration, pNode->adUCRID, so->so_size);

		}
		else
		{
			XDEBUG_ERROR_1( 0u,"SO is full, it already has %d entries", size);
			XDEBUG_ASSERT_ZERO("Can't add entry, so is full");
			status = X_ERROR;
		}
	}
	else
	{
		XDEBUG_ERROR_1( 0u,"invalid so_handle %d", so_handle);
		XDEBUG_ASSERT_ZERO("Invalid so_handle");
		status = X_ERROR;
	}

	XDEBUG_EXIT_POINT;
	SO_Unlock();
	return status;
}


/*===========================================================================*/
PUBFUNC XSTATUS SO_Lock(void)
{
	XDEBUG_DEFINE_FUNC(SO_Lock)

	int os_stat = X_NDS_OS_STATUS_OK;
	XSTATUS status = XSTATUS_OK;
	XULONG currTask = 0;

	if(SOSem != XNULL)
	{
		currTask = X_NDS_OS_Get_Task_Handle();
		if ((SOSemCounter == 0) || (SOSemCurrTask != currTask))
		{
			os_stat = X_NDS_OS_RequestSemaphore(SOSem);
			SOSemCurrTask = currTask;
			if(X_NDS_OS_STATUS_OK != os_stat)
			{
				status = X_ERROR;
			}
			else
			{
				status = XSTATUS_OK;
			}
			XDEBUG_ASSERT(status==XSTATUS_OK);

		}
		SOSemCounter++;
	}
	return status;
}
/*===========================================================================*/
/*===========================================================================*/
PUBFUNC XSTATUS SO_GetType(_in_ SO_HANDLE so_handle,
_out_ XUSHORT *so_type)
{
	XDEBUG_DEFINE_FUNC(SO_GetType)
	
	XSTATUS status = XSTATUS_OK;
	int i = ILLEGAL_ARRAY_INDEX;

	XDEBUG_LOW_REPORT_1(0u,  "SO_GetType Start.so_handle = %d",so_handle);  

	XERR_OK_GO(SO_Lock());

	i = GetSOIndexFromSOHandle (so_handle);
	if ((so_handle > ILLEGAL_SO_HANDLE) && (IS_LEGAL_SO_INDEX (i)))
	{
		*so_type = SOArray[i].so_locator.so_type;
		XDEBUG_LOW_REPORT_1(0u,  "so_type= %d",*so_type);
	}
	else
	{
		XDEBUG_ERROR_1(0u, "invalid so_handle %d", so_handle);
		XDEBUG_ASSERT_ZERO("Invalid so_handle");
		status = X_ERROR;
	}
	
	XDEBUG_EXIT_POINT;
	SO_Unlock();
	return status;
}


/*===========================================================================*/
PUBFUNC XSTATUS SO_RelativePositionToAbsolute(_in_ SO_HANDLE so_handle,
_in_ SO_ENTRY_ID entry_id,
_in_ XULONG entry_offset,
_out_ XULONG *absolute_offset)
{
	XDEBUG_DEFINE_FUNC(SO_RelativePositionToAbsolute)

		XSTATUS status = XSTATUS_OK;
	SO_OBJECT *so;
	SO_ENTRY *pNode = XNULL;
	int i = ILLEGAL_ARRAY_INDEX;

	XDEBUG_LOW_REPORT_3( 0u,"Start.so_handle =%d, entry_id =%d, relative time offset =%ld",
		so_handle, entry_id, entry_offset);

	XERR_OK_GO(SO_Lock());

	i = GetSOIndexFromSOHandle (so_handle);
	/* make sure handle is valid */
	if ((so_handle > ILLEGAL_SO_HANDLE) && 
		(IS_LEGAL_SO_INDEX (i)))
	{
		so = &SOArray[i];
		pNode = (SO_ENTRY*)SO_GetEntry (so_handle, entry_id);

		if (pNode != XNULL)
		{    
			/* check if relative offset is out of bounds */
			/*TBD - check if given relative offset is in boundries of pNode i.e., rel_offset > pNode duration */
			if ((pNode->accumulative_time_offset != SO_UNLIMITED_FILE_SIZE) && (entry_offset > pNode->accumulative_time_offset))
			{
				XDEBUG_WARNING_4(0u, "so_handle = %ld entry offset %ld is out of limits of entry. offset of entry %d is %ld",
					so_handle, entry_offset, entry_id, pNode->accumulative_time_offset);

				/*TBD - assert was removed since PLE gives relative offset bigger then entry's limit. This should be solved 
				when moving to new driver (M4). In the meantime, return max limit for requested entry.  */
				/*XDEBUG_ASSERT_ZERO("relative offset out of entry's limits");
				status = X_ERROR;*/
				*absolute_offset = pNode->accumulative_time_offset;
			}
			else /* offset is inside the entry limits */
			{
				/* in case it is the first entry absolute and relative are the same*/
				if (pNode == so->pHead)
				{
		      *absolute_offset = entry_offset 
#ifdef DSS_PLATFORM
					+ so->tail_offset
#endif
					;
				}
				else
				{
					*absolute_offset = pNode->private_data.pPrev->accumulative_time_offset + entry_offset;
				}

				XDEBUG_LOW_REPORT_3(0u, "entry id (%d), relative offset (%ld), absolute offset (%ld)",
					entry_id,entry_offset,*absolute_offset);
			}
		}
		else
		{
			XDEBUG_ERROR_1( 0u,"Did not found entry id %d in so", entry_id);
			XDEBUG_ASSERT_ZERO("Invalid entry id");
			status = X_ERROR;
		}
	}
	else
	{
		XDEBUG_ERROR_1( 0u,"invalid so_handle %d", so_handle);
		XDEBUG_ASSERT_ZERO("Invalid so_handle");
		status = X_ERROR;
	}

	XDEBUG_EXIT_POINT;
	SO_Unlock();
	return status;  
}

PUBFUNC XSTATUS SO_GetFileName(_in_ SO_HANDLE so_handle, _out_ DSM_FileName *file_name)
{
	XDEBUG_DEFINE_FUNC(SO_GetFileName)
	
	XSTATUS status = XSTATUS_OK;
	int i = ILLEGAL_ARRAY_INDEX;

	XDEBUG_LOW_REPORT_1(0u,  "SO_GetFileName Start.so_handle =%d, ",so_handle);

	XERR_OK_GO(SO_Lock());

	i = GetSOIndexFromSOHandle (so_handle);
	if ((so_handle > ILLEGAL_SO_HANDLE) && (IS_LEGAL_SO_INDEX (i)))
	{
		DsmUtils_CopyFile(&(SOArray[i].so_locator.dsm_file), file_name);
	}
	else
	{
		XDEBUG_ERROR_1(0u, "invalid so_handle %d", so_handle);
		XDEBUG_ASSERT_ZERO("Invalid so_handle");
		status = X_ERROR;
	}

	XDEBUG_EXIT_POINT;
	SO_Unlock();
	return status;
}

PUBFUNC XSTATUS SO_UpdateTop(_in_ SO_HANDLE so_handle, _in_ XULONG top_offset)
{
	XDEBUG_DEFINE_FUNC(SO_UpdateTop)
	
	XSTATUS status = XSTATUS_OK;
	int i = ILLEGAL_ARRAY_INDEX;

	XDEBUG_LOW_REPORT_1(0u,  "SO_UpdateTop Start.so_handle =%d",so_handle);

	XERR_OK_GO(SO_Lock());

	i = GetSOIndexFromSOHandle (so_handle);
	if ((so_handle > ILLEGAL_SO_HANDLE) && (IS_LEGAL_SO_INDEX (i)))
	{
		SOArray[i].top_offset = top_offset;
		XDEBUG_LOW_REPORT_2(0u,  "New top offset for so_handle %ld is %d",so_handle, SOArray[i].top_offset);
	}
	else
	{
		XDEBUG_ERROR_1(0u, "invalid so_handle %d", so_handle);
		XDEBUG_ASSERT_ZERO("Invalid so_handle");
		status = X_ERROR;
	}

	XDEBUG_EXIT_POINT;
	SO_Unlock();
	return status;
}
PUBFUNC XSTATUS SO_UpdateRefCount(_in_ SO_HANDLE so_handle, _in_ REF_COUNT_ACTION act)
{
	XDEBUG_DEFINE_FUNC(SO_UpdateRefCount)
	
	XSTATUS status = XSTATUS_OK;
	int i = ILLEGAL_ARRAY_INDEX;

	XDEBUG_LOW_REPORT_1(0u,  "SO_UpdateRefCount Start.so_handle =%d",so_handle);

	XERR_OK_GO(SO_Lock());

	i = GetSOIndexFromSOHandle (so_handle);
	if ((so_handle > ILLEGAL_SO_HANDLE) && (IS_LEGAL_SO_INDEX (i)))
	{
		if (act == E_ACT_ADD)
		SOArray[i].ref_count++;
		else if (act == E_ACT_SUB)
		SOArray[i].ref_count--;

		XDEBUG_LOW_REPORT_2(0u,  "New ref count for so_handle %ld is %d",so_handle, SOArray[i].ref_count);
		/* delete the SO in case ref count turns to 0 */
		if(SOArray[i].ref_count == 0)
		{
			SO_Delete(so_handle);
		}
	}
	else
	{
		XDEBUG_ERROR_1(0u, "invalid so_handle %d", so_handle);
		XDEBUG_ASSERT_ZERO("Invalid so_handle");
		status = X_ERROR;
	}

	XDEBUG_EXIT_POINT;
	SO_Unlock();
	return status;
}


/*===========================================================================*/
PUBFUNC XSTATUS SO_UpdateEntryPTS(_in_ SO_HANDLE so_handle,
_in_ SO_ENTRY_ID entry_id,
_in_ const SO_PTS *in_pts,
_in_ const SO_PTS *out_pts,
_in_ UPDATE_PTS_TYPE update_type)
{
	XDEBUG_DEFINE_FUNC(SO_UpdateEntryPTS)
	
	XSTATUS status = XSTATUS_OK;
	SO_ENTRY *pNode = XNULL;
	int i = ILLEGAL_ARRAY_INDEX;


	XDEBUG_HIGH_REPORT_5(0u,  "SO_UpdateEntryPTS Start.so_handle = %d, "
	"entry id = %d, update_type = %d, in_pts = %u, out_pts = %u",
	so_handle, entry_id, update_type, in_pts->low, out_pts->low);

	XERR_OK_GO(SO_Lock());

	i = GetSOIndexFromSOHandle (so_handle);
	if ((so_handle > ILLEGAL_SO_HANDLE) && (IS_LEGAL_SO_INDEX (i)))
	{
		pNode = (SO_ENTRY*)SO_GetEntry (so_handle, entry_id);
		if (pNode != XNULL)
		{	
			if (update_type & E_UPDATE_OUT)
			{
				XDEBUG_HIGH_REPORT_2(0u,  "out_pts = (%lu,%lu)", out_pts->high, out_pts->low);
				pNode->out_pts.high = out_pts->high;
				pNode->out_pts.low = out_pts->low;
			}
			if (update_type & E_UPDATE_IN)
			{
				XDEBUG_HIGH_REPORT_2(0u, "in_pts = (%lu,%lu)", in_pts->high ,in_pts->low);
				pNode->in_pts.high = in_pts->high;
				pNode->in_pts.low = in_pts->low;
			}

		}
		else
		{
			XDEBUG_ERROR_1(0u, "Did not found entry id %d in so", entry_id);
			XDEBUG_ASSERT_ZERO("Invalid entry id");
			status = X_ERROR;
		}
	}
	else
	{
		XDEBUG_ERROR_1(0u, "invalid so_handle %d", so_handle);
		XDEBUG_ASSERT_ZERO("Invalid so_handle");
		status = X_ERROR;
	}

	XDEBUG_EXIT_POINT;
	SO_Unlock();
	return status;
}


PUBFUNC XSTATUS SO_UpdateEntryTime(_in_ SO_HANDLE so_handle,
_in_ SO_ENTRY_ID entry_id,
_in_ XULONG start_time,
_in_ XULONG end_time)
{
	XDEBUG_DEFINE_FUNC(SO_UpdateEntryTime)
	
	XSTATUS status = XSTATUS_OK;
	SO_ENTRY *pNode = XNULL;
	int i = ILLEGAL_ARRAY_INDEX;
	XULONG duration;
	XLONG timediff;


	XDEBUG_HIGH_REPORT_4(0u,"SO_UpdateEntryTime Start.so_handle = %d, entry id = %d, start_time = %d, end_time = %d",
	so_handle, entry_id, start_time, end_time);

	XERR_OK_GO(SO_Lock());

	i = GetSOIndexFromSOHandle (so_handle);
	if ((so_handle > ILLEGAL_SO_HANDLE) && (IS_LEGAL_SO_INDEX (i)))
	{
		pNode = (SO_ENTRY*)SO_GetEntry (so_handle, entry_id);
		if (pNode != XNULL)
		{	
			/* set new time */
			pNode->in_time_offset = start_time;
			pNode->out_time_offset = end_time;
			
			if (end_time == SO_UNLIMITED_FILE_SIZE || end_time == ILLEGAL_END_TIME)
			{
				XDEBUG_ASSERT(pNode == SOArray[i].pTail);
				pNode->accumulative_time_offset = SO_UNLIMITED_FILE_SIZE;
				XDEBUG_HIGH_REPORT_3(0u, "Setting entry_id %d to offset %d (%s)",
				entry_id, pNode->accumulative_time_offset, "SO_UNLIMITED_FILE_SIZE");

			}
			else
			{
				pNode->duration = end_time - start_time;
				if (pNode->private_data.pPrev){
					pNode->accumulative_time_offset = pNode->private_data.pPrev->accumulative_time_offset;
				}
				else
				{
					pNode->accumulative_time_offset = pNode->duration;
				}
				/* recalculate offset array */
				while (pNode != XNULL && (pNode = pNode->private_data.pNext)!=XNULL)
				{
					/*XDEBUG_HIGH_REPORT_2(0u, "Time offset for entry id %d : %ld",				pNode->entry_id, pNode->accumulative_time_offset);*/
					pNode->accumulative_time_offset = pNode->private_data.pPrev->accumulative_time_offset + pNode->duration;
					XDEBUG_HIGH_REPORT_2(0u, "Time offset for entry id %d updated:new offset %ld",
						pNode->entry_id, pNode->accumulative_time_offset);
					;
				}	
			}

		}
		else
		{
			XDEBUG_ERROR_1( 0u,"Did not found entry id %d in so", entry_id);
			XDEBUG_ASSERT_ZERO("Invalid entry id");
			status = X_ERROR;
		}
	}
	else
	{
		XDEBUG_ERROR_1( 0u,"invalid so_handle %d", so_handle);
		XDEBUG_ASSERT_ZERO("Invalid so_handle");
		status = X_ERROR;
	}

	XDEBUG_EXIT_POINT;
	SO_Unlock();
	return status;
}
/*===========================================================================*/
PUBFUNC XSTATUS SO_UpdateSOType(_in_ SO_HANDLE so_handle, _in_ XUSHORT so_type, XBOOL set_on)
{
	XDEBUG_DEFINE_FUNC(SO_UpdateSOType)
	
	XSTATUS status = XSTATUS_OK;
	int i = ILLEGAL_ARRAY_INDEX;

	XDEBUG_LOW_REPORT_3(0u,"Start.so_handle =%d, so_type =%d, set_on =%d",so_handle, so_type, set_on);

	XERR_OK_GO(SO_Lock());

	i = GetSOIndexFromSOHandle (so_handle);
	if ((so_handle > ILLEGAL_SO_HANDLE) && (IS_LEGAL_SO_INDEX (i)))
	{
		if (set_on == XTRUE)
		SOArray[i].so_locator.so_type |= so_type;
		else
		SOArray[i].so_locator.so_type &= ~so_type;

		XDEBUG_LOW_REPORT_2(0u, "New type for so_handle %ld is %d",so_handle, SOArray[i].so_locator.so_type);
	}
	else
	{
		XDEBUG_ERROR_1(0u, "invalid so_handle %d", so_handle);
		XDEBUG_ASSERT_ZERO("Invalid so_handle");
		status = X_ERROR;
	}

	XDEBUG_EXIT_POINT;
	SO_Unlock();
	return status;
}



/*===========================================================================*/
PUBFUNC XSTATUS SO_AbsolutePositionToRelative(_in_ SO_HANDLE so_handle,
_in_ SO_REF_POINT ref_point,
_in_ XULONG absolute_time_offset,
_out_ SO_ENTRY_ID *entry_id,
_out_ XULONG *entry_offset)
{
  XDEBUG_DEFINE_FUNC(SO_AbsolutePositionToRelative)
    
  XSTATUS status = XSTATUS_OK;
  SO_OBJECT *so;
  SO_ENTRY *pNode = XNULL;
  int i = ILLEGAL_ARRAY_INDEX;
	XULONG max_so_time_offset = ILLEGAL_OFFSET;
	XUSHORT so_type = SO_INVALID;
	DSM_FileName file_name;
	///XDURATION file_duration = ILLEGAL_DURATION;

  XDEBUG_HIGH_REPORT_3( 0u,"Start.so_handle =%d, ref_point =%d, absolute time offset =%ld",
                       so_handle, ref_point, absolute_time_offset);

  XERR_OK_GO(SO_Lock());

  i = GetSOIndexFromSOHandle (so_handle);
  /* make sure handle is valid */
  if ((so_handle > ILLEGAL_SO_HANDLE) && 
      (IS_LEGAL_SO_INDEX (i)))

  {
	  so = &SOArray[i];
    /* check if there are items in so */
    if (so->so_size > 0)
    {
			max_so_time_offset = so->pTail->accumulative_time_offset;
			XERR_OK_GO (SO_GetType(so_handle, &so_type));
			/* take current file duration as max so time offset */
			if (so_type & SO_RECORD && (SO_UNLIMITED_FILE_SIZE == so->pTail->out_time_offset))
			{
				XERR_OK_GO(SO_GetFileName(so_handle, &file_name));			
				XDEBUG_HIGH_REPORT_1( 0u,"RB ongoing! max offset currently %d", total_ms);
				max_so_time_offset =  total_ms;
			}
			if (ref_point == E_SO_REF_POINT_END)
			{		
				if ((so_type == SO_LIVE) && (max_so_time_offset == SO_UNLIMITED_FILE_SIZE))
				{
					XDEBUG_ASSERT_ZERO("It is wrong to request ref point end on exclusive live SO");
					*entry_id = ILLEGAL_SO_ENTRY;
					*entry_offset = ILLEGAL_OFFSET;
					status = X_ERROR;
					XERR_GO(0);
				}
				/* update time offset to be from beginning */
				absolute_time_offset =  max_so_time_offset - absolute_time_offset;
			}
			if (absolute_time_offset > max_so_time_offset)
	    {
	      /* make sure that offset is in boundaries */
	      XDEBUG_WARNING_2(0u, "Offset (%ld) is out of so range, trimming to EOF (%ld)", 
                         absolute_time_offset, max_so_time_offset);
	      /* entry is last entry */
        *entry_id = so->pTail->entry_id;
	      /* offset is end of last entry, in order to reach end of file */
	      (*entry_offset) = so->pTail->out_time_offset - so->pTail->in_time_offset;
	    }
			else if (absolute_time_offset < so->tail_offset)
	    {	
				/* make sure that offset is in boundaries */
				XDEBUG_WARNING_2(0u, "Offset (%ld) is out of so range, trimming to BOF (%ld)", 
					absolute_time_offset, so->tail_offset);
				/* entry is last entry */
				*entry_id = so->pHead->entry_id;
				/* offset is begining of first entry, in order to reach begining of file */
				(*entry_offset) = so->tail_offset;
					}
			else /* offset is inside so */
			{
	      /* start counting from the beginning */
        pNode = so->pHead;
        while (pNode != XNULL)
        {
          if (absolute_time_offset <= pNode->accumulative_time_offset)
          {
            XDEBUG_HIGH_REPORT_2( 0u,"Found entry %d with offset %ld",pNode->entry_id, pNode->accumulative_time_offset);
            break;
          }
          pNode = pNode->private_data.pNext;
        }
	      
	      (*entry_id) = pNode->entry_id;
	      if (pNode == so->pHead)
	      {
					(*entry_offset) = absolute_time_offset - so->tail_offset;
	      }
	      else
	      {
		      (*entry_offset) = absolute_time_offset - pNode->private_data.pPrev->accumulative_time_offset;
	      }
			}
        /* add start time to the offset */
/*seems there is a difference in behaviour: in Generic, you add the in offset by all means and not on ads only as here (DTV)*/				

				if(pNode->adUCRID != ILLEGAL_AD_ID)
				{
        (*entry_offset) += pNode->in_time_offset;

			XDEBUG_HIGH_REPORT_3(0u, "Absolute time offset (%ld), entry (%d), relative offset (%ld)",
		                      absolute_time_offset,(*entry_id),(*entry_offset));
    }
	}
    else
    {
      XDEBUG_WARNING_1( 0u,"no entries in so. so_handle %ld", so_handle);
      status = X_ERROR;
    }
  }
  else
  {
    XDEBUG_ERROR_1( 0u,"invalid so_handle %d", so_handle);
    XDEBUG_ASSERT_ZERO("Invalid so_handle");
    status = X_ERROR;
  }
  
  XDEBUG_EXIT_POINT;
  SO_Unlock();
  return status;
}
/*===========================================================================*/

PUBFUNC XSTATUS SO_DeleteEntry(_in_ SO_HANDLE so_handle,
_in_ SO_ENTRY_ID entry_id)
{
	XDEBUG_DEFINE_FUNC(SO_DeleteEntry)
	
	XSTATUS status = XSTATUS_OK;
	const SO_ENTRY *pNode = XNULL;
	SO_ENTRY *pTmpNode = XNULL;
	SO_OBJECT *so;
	int i = ILLEGAL_ARRAY_INDEX;
	
	XDEBUG_LOW_REPORT_2(0u, "SO_DeleteEntry Start.so_handle =%d, entry_id =%d",so_handle, entry_id);
	
	XERR_OK_GO(SO_Lock());

	i = GetSOIndexFromSOHandle (so_handle);
	if ((so_handle > ILLEGAL_SO_HANDLE) && (IS_LEGAL_SO_INDEX (i)))
	{
		so = &SOArray[i];
		pNode = SO_GetEntry (so_handle, entry_id);
		if (pNode != XNULL)
		{
			if (so->pHead == so->pTail)
			{
				/* only one elemnt in so */
				so->pHead = XNULL;
				so->pTail = XNULL;
			}
			else if (so->pHead == pNode)
			{
				/* removing head of list */
				so->pHead = so->pHead->private_data.pNext;
				so->pHead->private_data.pPrev = XNULL;

			}
			else if (so->pTail == pNode)
			{
				/* removing tail of so */
				so->pTail = so->pTail->private_data.pPrev;
				so->pTail->private_data.pNext = XNULL;
			}
			else
			{
				/* removing from middle of so */
				pTmpNode = pNode->private_data.pPrev;
				pTmpNode->private_data.pNext = pNode->private_data.pNext;
				pTmpNode = pNode->private_data.pNext;
				pTmpNode->private_data.pPrev = pNode->private_data.pPrev;
			}
			status = MEMPOOL_DeallocateNode((SO_ENTRY *)pNode);
			so->so_size--;
			XDEBUG_LOW_REPORT_2(0u, "Entry id %d deleted from so. so_size=%d", 
			entry_id, so->so_size);
		}
		else
		{
			XDEBUG_ERROR_1(0u, "Did not found entry id %d in so", entry_id);
			XDEBUG_ASSERT_ZERO("Invalid entry id");
			status = X_ERROR;
		}
	}
	else
	{
		XDEBUG_ERROR_1(0u, "invalid so_handle %d", so_handle);
		XDEBUG_ASSERT_ZERO("Invalid so_handle");
		status = X_ERROR;
	}

	XDEBUG_EXIT_POINT;
	SO_Unlock();
	return status;
}

/*===========================================================================*/
PUBFUNC const SO_ENTRY * SO_GetEntry(_in_ SO_HANDLE so_handle,
_in_ SO_ENTRY_ID entry_id)
{
	XDEBUG_DEFINE_FUNC(SO_GetEntry)
	
	SO_ENTRY *pNode = XNULL;
	int i = ILLEGAL_ARRAY_INDEX;
	
	XDEBUG_LOW_REPORT_2(0u, "SO_GetEntry Start.so_handle =%d, entry_id =%d",so_handle, entry_id);
	
	XERR_OK_GO(SO_Lock());

	i = GetSOIndexFromSOHandle (so_handle);
	if ((so_handle > ILLEGAL_SO_HANDLE) && (IS_LEGAL_SO_INDEX (i)))
	{
		pNode = SOArray[i].pHead;
		while (pNode != XNULL)
		{
			if (pNode->entry_id == entry_id)
			{
				XDEBUG_LOW_REPORT_1(0u, "Entry id %d found in so",entry_id);
				break;
			}
			pNode =  pNode->private_data.pNext;   
		}
	}
	else
	{
		XDEBUG_ERROR_1(0u, "invalid so_handle %d", so_handle);
		XDEBUG_ASSERT_ZERO("Invalid so_handle");
	}

	XDEBUG_EXIT_POINT;
	SO_Unlock();
	return pNode;
}

/*===========================================================================*/
PUBFUNC XSTATUS SO_GetEntryCount(_in_ SO_HANDLE so_handle , 
_out_ XUSHORT *entry_count)
{
	XDEBUG_DEFINE_FUNC(SO_GetEntryCount)
	
	XSTATUS status = XSTATUS_OK;
	int i = ILLEGAL_ARRAY_INDEX;

	XDEBUG_LOW_REPORT_1(0u, "SO_GetEntryCount Start.so_handle =%d",so_handle);

	XERR_OK_GO(SO_Lock());

	i = GetSOIndexFromSOHandle (so_handle);
	if ((so_handle > ILLEGAL_SO_HANDLE) && (IS_LEGAL_SO_INDEX (i)))
	{
		*entry_count = SOArray[i].so_size;
		XDEBUG_LOW_REPORT_1(0u, "Entry count=%d",*entry_count);
	}
	else
	{
		XDEBUG_ERROR_1(0u, "invalid so_handle %d", so_handle);
		XDEBUG_ASSERT_ZERO("Invalid so_handle");
		status = X_ERROR;
	}

	XDEBUG_EXIT_POINT;
	SO_Unlock();
	return status;
}

/*===========================================================================*/
PUBFUNC const SO_ENTRY * SO_GetFirstEntry(_in_ SO_HANDLE so_handle)
{
	XDEBUG_DEFINE_FUNC(SO_GetFirstEntry)
	
	SO_ENTRY *pNode = XNULL;
	int i = ILLEGAL_ARRAY_INDEX;

	

	XERR_OK_GO(SO_Lock());

	i = GetSOIndexFromSOHandle (so_handle);
	if ((so_handle > ILLEGAL_SO_HANDLE) && (IS_LEGAL_SO_INDEX (i)))
	{
		if (SOArray[i].pHead != XNULL)
		pNode = SOArray[i].pHead;

	}
	else
	{
		XDEBUG_ERROR_1(0u, "invalid so_handle %d", so_handle);
		XDEBUG_ASSERT_ZERO("Invalid so_handle");
	}
	XDEBUG_EXIT_POINT;
	SO_Unlock();
	XDEBUG_LOW_REPORT_2(0u, "SO_GetFirstEntry so_handle =%d returning entry_id %d",so_handle, pNode->entry_id);
	return pNode;
}

/*===========================================================================*/
PUBFUNC const SO_ENTRY * SO_GetLastEntry(_in_ SO_HANDLE so_handle)
{
	XDEBUG_DEFINE_FUNC(SO_GetLastEntry)

	SO_ENTRY *pNode = XNULL;
	int i = ILLEGAL_ARRAY_INDEX;

	XERR_OK_GO(SO_Lock());

	i = GetSOIndexFromSOHandle (so_handle);
	if ((so_handle > ILLEGAL_SO_HANDLE) && (IS_LEGAL_SO_INDEX (i)))
	{
		if (SOArray[i].pTail != XNULL)
		pNode = SOArray[i].pTail;
	}
	else
	{
		XDEBUG_ERROR_1(0u, "invalid so_handle %d", so_handle);
		XDEBUG_ASSERT_ZERO("Invalid so_handle");
	}

	XDEBUG_EXIT_POINT;
	SO_Unlock();
	XDEBUG_LOW_REPORT_2(0u, "SO_GetLastEntry so_handle =%d returning entry_id %d",so_handle, pNode->entry_id);
	return pNode;
}

/*===========================================================================*/
PUBFUNC const SO_ENTRY * SO_GetNextEntry(_in_ SO_HANDLE so_handle,
_in_ SO_ENTRY_ID entry_id)
{
	XDEBUG_DEFINE_FUNC(SO_GetNextEntry)
	
	const SO_ENTRY *pNode = XNULL;
	SO_ENTRY *pNextNode = XNULL;

	XDEBUG_LOW_REPORT_2(0u,"Start.so_handle =%d, entry_id =%d",so_handle, entry_id);

	XERR_OK_GO(SO_Lock());

	if (so_handle > ILLEGAL_SO_HANDLE)
	{
		pNode = SO_GetEntry (so_handle, entry_id);
		if (pNode != XNULL && pNode->private_data.pNext != XNULL)
		{
			pNextNode = pNode->private_data.pNext;
		}
	}
	else
	{
		XDEBUG_ERROR_1(0u, "invalid so_handle %d", so_handle);
		XDEBUG_ASSERT_ZERO("Invalid so_handle");
	}

	XDEBUG_EXIT_POINT;
	SO_Unlock();
	return pNextNode;
}

/*===========================================================================*/
PUBFUNC const SO_ENTRY * SO_GetPrevEntry(_in_ SO_HANDLE so_handle,
_in_ SO_ENTRY_ID entry_id)
{
	XDEBUG_DEFINE_FUNC(SO_GetPrevEntry)

	SO_ENTRY *pPrevNode = XNULL;
	const SO_ENTRY *pNode = XNULL;

	XDEBUG_LOW_REPORT_2(0u, "Start.so_handle =%d, entry_id =%d",so_handle, entry_id);

	XERR_OK_GO(SO_Lock());

	if (so_handle > ILLEGAL_SO_HANDLE)
	{
		pNode = SO_GetEntry (so_handle, entry_id);
		if (pNode != XNULL && pNode->private_data.pPrev != XNULL)
		{
			pPrevNode = pNode->private_data.pPrev;
		}
	}
	else
	{
		XDEBUG_ERROR_1(0u, "invalid so_handle %d", so_handle);
		XDEBUG_ASSERT_ZERO("Invalid so_handle");
	}

	XDEBUG_EXIT_POINT;
	SO_Unlock();
	return pPrevNode;
}

/*===========================================================================*/

PUBFUNC XSTATUS SO_UpdateTail(_in_ SO_HANDLE so_handle, _in_ XULONG tail_offset)
{
	XDEBUG_DEFINE_FUNC(SO_UpdateTail)
	
	XSTATUS status = XSTATUS_OK;
	int i = ILLEGAL_ARRAY_INDEX;

	XDEBUG_LOW_REPORT_1(0u, "Start.so_handle =%d",so_handle);

	XERR_OK_GO(SO_Lock());

	i = GetSOIndexFromSOHandle (so_handle);
	if ((so_handle > ILLEGAL_SO_HANDLE) && (IS_LEGAL_SO_INDEX (i)))
	{
		SOArray[i].tail_offset = tail_offset;
		XDEBUG_HIGH_REPORT_2(0u,"New tail offset for so_handle %ld is %d",so_handle, SOArray[i].tail_offset);
	}
	else
	{
		XDEBUG_ERROR_1( 0u,"invalid so_handle %d", so_handle);
		XDEBUG_ASSERT_ZERO("Invalid so_handle");
		status = X_ERROR;
	}

	XDEBUG_EXIT_POINT;
	SO_Unlock();
	return status;
}
#ifdef DSS_PLATFORM // todo SUBSTITTUTION_MODES_SUPPORT
/*===========================================================================*/
PUBFUNC SO_STATE SO_GetSoState (_in_ SO_HANDLE so_handle,
                                 _in_ SO_ENTRY_ID entry_id)
{
	XDEBUG_DEFINE_FUNC(SO_GetSoState)

	SO_STATE so_state = E_SO_STATE_FATAL_ERROR;
	const SO_ENTRY *so_entry = XNULL;

	so_entry = SO_GetEntry(so_handle, entry_id);

	if(so_entry != XNULL)
		so_state = so_entry->private_data.so_state;

	return so_state;
}

/*===========================================================================*/

PUBFUNC XSTATUS SO_UpdateSoState(_in_ SO_HANDLE so_handle,
                                    _in_ SO_ENTRY_ID entry_id,
                                    _in_ SO_STATE so_state)
{
	XDEBUG_DEFINE_FUNC(SO_UpdateAvailState)

	XSTATUS status = XSTATUS_OK;
	SO_ENTRY *pNode = XNULL;
	int i = ILLEGAL_ARRAY_INDEX;
	
	XDEBUG_LOW_REPORT_3( 0u,"Start.so_handle = %d, entry id = %d, so state = %d",
		so_handle, entry_id, so_state);

	XERR_OK_GO(SO_Lock());

	pNode = (SO_ENTRY*)SO_GetEntry (so_handle, entry_id);
	pNode->private_data.so_state = so_state;
	
	XDEBUG_EXIT_POINT;
	SO_Unlock();
	XDEBUG_LOW_REPORT_1( 0u,"End.so_handle = %d",so_handle);
	
	return status;
}
#endif

/*===========================================================================*/
PUBFUNC void SO_PrintSO(_in_ SO_HANDLE so_handle)
{
	XDEBUG_DEFINE_FUNC(SO_PrintSO)

		const SO_ENTRY *pNode = XNULL;
	int i = ILLEGAL_ARRAY_INDEX;

	XERR_OK_GO(SO_Lock());

	i = GetSOIndexFromSOHandle (so_handle);
	if ((so_handle > ILLEGAL_SO_HANDLE) && (IS_LEGAL_SO_INDEX (i)))
	{
		XDEBUG_LOW_REPORT_8(0u, " *** General so data: so_handle %ld, so_size %d, top %ld, tail %ld, ref count %d, ch_key %d, file name %s, so_type %d*** ", 
			so_handle, SOArray[i].so_size, SOArray[i].top_offset, SOArray[i].tail_offset,
			SOArray[i].ref_count, SOArray[i].so_locator.dsm_channel.channel_id, 
			SOArray[i].so_locator.dsm_file.file_name, SOArray[i].so_locator.so_type);

		if (SOArray[i].so_size > 0)
		{
			pNode = SOArray[i].pHead;
			while (pNode != XNULL)
			{
				/*XDEBUG_LOW_REPORT_0(0u, "______________________________________________________________________________");
				XDEBUG_LOW_REPORT_0(0u, "|id|typ| filename |    in_pts  |  out_pts   |  s_time  |  e_time  |  offset  |");
				XDEBUG_LOW_REPORT_0(0u, "|__|___|__________|____________|____________|__________|__________|__________|");


				XDEBUG_LOW_REPORT_10(0u, "|%2d|%1d  |%10s|%10lu,%1lu|%10lu,%1lu|%10lu|%10lu|%10lu|"
				,pNode->entry_id
				,pNode->type
				,pNode->type == PLAYLIST_ITEM_TYPE_MW_LIVE?"LIVE":pNode->p_filename
				,pNode->in_pts.low
				,pNode->in_pts.high
				,pNode->out_pts.low
				,pNode->out_pts.high
				,pNode->in_time_offset
				,pNode->out_time_offset
				,pNode->accumulative_time_offset);
				XDEBUG_LOW_REPORT_0(0u, "|__|___|__________|____________|____________|__________|__________|__________|");*/

				XDEBUG_LOW_REPORT_10(0u, "entry_id=%d, file_name=%s, in_pts=(%lu,%lu), out_pts=(%lu,%lu), in_to=%lu, out_to=%lu, acc_to=%lu, adUCRID=%d"                        
					,pNode->entry_id
					,pNode->item_type == E_SO_ITEM_TYPE_LIVE?"LIVE":(char*)pNode->p_filename
					,pNode->in_pts.high
					,pNode->in_pts.low
					,pNode->out_pts.high
					,pNode->out_pts.low
					,pNode->in_time_offset
					,pNode->out_time_offset
					,pNode->accumulative_time_offset
					,pNode->adUCRID);

				pNode = pNode->private_data.pNext;
			}

		}
		else
		{
			XDEBUG_LOW_REPORT_1(0u, "No entries in so %ld", so_handle);
		}
	}
	else
	{
		XDEBUG_ERROR_1( 0u,"invalid so_handle %d", so_handle);
		XDEBUG_ASSERT_ZERO("Invalid so_handle");
	}

	XDEBUG_EXIT_POINT;
	SO_Unlock();
	return ;
}
/*===========================================================================*/

/*===========================================================================*/

PUBFUNC DSM_STATUS DsmUtils_CopyFile(DSM_FileName *src_file, DSM_FileName *target_file)
{
	XDEBUG_DEFINE_FUNC(DsmUtils_CopyFile)

	XDEBUG_LOW_REPORT_1(0u, "Start. file =%s",src_file->file_name);

	strncpy(target_file->file_name, src_file->file_name, TARGET_MAX_FILE_NAME);

	return DSM_STATUS_OK;
}


PRVFUNC int GetSOIndexFromSOHandle (_in_ SO_HANDLE so_handle)
{
	XDEBUG_DEFINE_FUNC(GetSOIndexFromSOHandle)

	int idx = ILLEGAL_ARRAY_INDEX;
	int i;

	for (i=0; i < MAX_SO; i++)
	{
		if (SOArray[i].so_handle == so_handle)
		{
			idx = i;
			break;
		}
	}
	
	return idx;
}


PUBFUNC XSTATUS PLO_Init(void)
{
	XDEBUG_DEFINE_FUNC(PLO_Init)
	
	XSTATUS status = X_ERROR;
	int i;
	
	if (PLO_Initialized != XFALSE)
	{
		XDEBUG_ERROR_0(0u, "SOSER already initialized.");
		XERR_GO(0);
	}
	if (X_NDS_OS_CreateSemaphore ( &SOSem, 1 ) != X_NDS_OS_STATUS_OK)
	{
		XDEBUG_ERROR_0(0u, "Failed to create SOSem.");
		XERR_GO(0);
	}
	SO_Init(); 
	PLO_Initialized = XTRUE;

	/* Initialize global data structure */
	for (i = 0 ; i < MAX_PL ; i++)
	{
		memset(&PLArray[i], 0, sizeof (PL_OBJECT));
	}

	PLCount = 0;
	status = XSTATUS_OK;
	
	XDEBUG_EXIT_POINT;
	return status;
}

/*===========================================================================*/
PUBFUNC XSTATUS PLO_Lock(void)
{
	XDEBUG_DEFINE_FUNC(PLO_Lock)
	XSTATUS status = XSTATUS_OK;

	int os_stat = X_NDS_OS_STATUS_OK;
	XULONG currTask = 0;

	if(SOSem != XNULL)
	{
		currTask = X_NDS_OS_Get_Task_Handle();
		if ((SOSemCounter == 0) || (SOSemCurrTask != currTask))
		{
			os_stat = X_NDS_OS_RequestSemaphore(SOSem);
			SOSemCurrTask = currTask;
			if(X_NDS_OS_STATUS_OK != os_stat)
			{
				status = X_ERROR;
			}
			else
			{
				status = XSTATUS_OK;
			}
			XDEBUG_ASSERT(status==XSTATUS_OK);

		}
		SOSemCounter++;
	}
	return status;
}

PRVFUNC int GetPLIndexFromPLID (_in_ PL_ID pl_id)
{
	XDEBUG_DEFINE_FUNC(GetPLIndexFromPLID)

	int idx = ILLEGAL_ARRAY_INDEX;
	int i;

	for (i=0; i < MAX_PL; i++)
	{
		if (PLArray[i].pl_id == pl_id)
		{
			idx = i;
			break;
		}
	}
	
	return idx;
}

PUBFUNC XSTATUS PLO_GetSoHandleFromPlId(_in_ PL_ID pl_id,
_out_ SO_HANDLE *so_handle)
{
	XDEBUG_DEFINE_FUNC(PLO_GetSoHandleFromPlId)

	int i = ILLEGAL_ARRAY_INDEX;
	XSTATUS status = XSTATUS_OK;
	
	*so_handle = ILLEGAL_SO_HANDLE;
	XERR_OK_GO(PLO_Lock());

	for (i=0; i < MAX_PL; i++)
	{
		if (PLArray[i].pl_id == pl_id)
		{
			*so_handle = PLArray[i].so_handle;
			break;
		}
	}
	if (*so_handle == ILLEGAL_SO_HANDLE)
	{
		XDEBUG_ERROR_1(0u, "Can't find so_handle for pl_id %d", pl_id);
		status = X_ERROR;
	}

	XDEBUG_EXIT_POINT;
	PLO_Unlock();
	return status;

}


/*===========================================================================*/

PUBFUNC XSTATUS PLO_SetPlaylistType(_in_ PL_ID pl_id,
_in_ PL_TYPE pl_type)
{
	XDEBUG_DEFINE_FUNC(PLO_GetPlaylistType)
	
	XSTATUS status = XSTATUS_OK;
	int i = ILLEGAL_ARRAY_INDEX;

	XDEBUG_LOW_REPORT_1(0u, "Start.pl_id = %d",pl_id);  

	XERR_OK_GO(PLO_Lock());

	i = GetPLIndexFromPLID (pl_id);
	if ((pl_id > ILLEGAL_PL_ID) && (IS_LEGAL_PL_INDEX (i)))
	{
		PLArray[i].pl_type = pl_type;
		XDEBUG_HIGH_REPORT_2(0u,  "pl_id= %d pl_type= %d",pl_id, pl_type);
	}
	else
	{
		XDEBUG_ERROR_1(0u, "invalid pl_id %d", pl_id);
		XDEBUG_ASSERT_ZERO("Invalid pl_id");
		status = X_ERROR;
	}
	
	XDEBUG_EXIT_POINT;
	PLO_Unlock();
	return status;
}

PUBFUNC XSTATUS PLO_GetPlaylistType(_in_ PL_ID pl_id,
_out_ PL_TYPE *pl_type)
{
	XDEBUG_DEFINE_FUNC(PLO_GetPlaylistType)
	
	XSTATUS status = XSTATUS_OK;
	int i = ILLEGAL_ARRAY_INDEX;

	XDEBUG_LOW_REPORT_1(0u, "Start.pl_id = %d",pl_id);  

	XERR_OK_GO(PLO_Lock());

	i = GetPLIndexFromPLID (pl_id);
	if ((pl_id > ILLEGAL_PL_ID) && (IS_LEGAL_PL_INDEX (i)))
	{
		*pl_type = PLArray[i].pl_type;
		XDEBUG_ERROR_1(0u,  "pl_type= %d",*pl_type);
	}
	else
	{
		XDEBUG_ERROR_1(0u, "invalid pl_id %d", pl_id);
		XDEBUG_ASSERT_ZERO("Invalid pl_id");
		status = X_ERROR;
	}
	
	XDEBUG_EXIT_POINT;
	PLO_Unlock();
	return status;
}



/*===========================================================================*/

PUBFUNC XSTATUS PLO_RelativePositionToAbsolute(_in_ PL_ID pl_id,
_in_ SO_ENTRY_ID entry_id,
_in_ XULONG entry_offset,
_out_ XULONG *absolute_offset)
{
	XDEBUG_DEFINE_FUNC(PLO_RelativePositionToAbsolute)
	
	XSTATUS status = XSTATUS_OK;
	int i = ILLEGAL_ARRAY_INDEX;

	XDEBUG_HIGH_REPORT_3(0u, "Start.pl_id =%d, entry_id =%d, entry_offset =%d",
	pl_id, entry_id, entry_offset);  

	XERR_OK_GO(PLO_Lock());

	i = GetPLIndexFromPLID (pl_id);
	if ((pl_id > ILLEGAL_PL_ID) && (IS_LEGAL_PL_INDEX (i)))
	{
		status = SO_RelativePositionToAbsolute (PLArray[i].so_handle,
		entry_id,
		entry_offset,
		absolute_offset);
	}
	else
	{
		XDEBUG_ERROR_1(0u, "invalid pl_id %d", pl_id);
		XDEBUG_ASSERT_ZERO("Invalid pl_id");
		status = X_ERROR;
	}
	
	XDEBUG_EXIT_POINT;
	PLO_Unlock();
	return status;
}

/*===========================================================================*/

PUBFUNC XSTATUS PLO_Unlock(void)
{
	XDEBUG_DEFINE_FUNC(PLO_Unlock)
	
	XSTATUS status = XSTATUS_OK;
	int os_stat = X_NDS_OS_STATUS_OK;


	if (SOSem != XNULL)
	{
		XDEBUG_ASSERT( SOSemCounter > 0 );
		SOSemCounter--;
		if (SOSemCounter == 0)
		{
			os_stat = X_NDS_OS_ReleaseSemaphore(SOSem);
			SOSemCurrTask = 0xffffffff;
			if(X_NDS_OS_STATUS_OK != os_stat)
			{
				status = X_ERROR;
			}
			else
			{
				status = XSTATUS_OK;
			}
		}
	}

	XDEBUG_ASSERT(status==XSTATUS_OK);
	return status;
}


/*---------------------------------------------------------------------------*/
PRVFUNC void AllocateNewPLId(_out_ PL_ID *pl_id)
{
	XDEBUG_DEFINE_FUNC(AllocateNewPLId)
	
	static PL_ID  pl_counter = 1;
	
	*pl_id = pl_counter;
	
	pl_counter++;             /* increment the xconn counter */
	if (pl_counter >= PL_MAX_ID_NUMBER)
	pl_counter = 1;
}

/*---------------------------------------------------------------------------*/
PRVFUNC void AllocateNewSOHandle(_out_ SO_HANDLE *so_handle)
{
	XDEBUG_DEFINE_FUNC(AllocateNewSOHandle)
	
	static SO_HANDLE  so_counter = 1;
	
	*so_handle = so_counter;
	
	so_counter++;             /* increment the xconn counter */
	if (so_counter >= SO_MAX_HANDLE_NUMBER)
	so_counter = 1;
}

/*===========================================================================*/

PUBFUNC DSM_STATUS DsmUtils_ResetFile(DSM_FileName *file)
{
	XDEBUG_DEFINE_FUNC(DsmUtils_ResetFile)

	XDEBUG_LOW_REPORT_0(0u, "Start");

	memset(file->file_name,0,TARGET_MAX_FILE_NAME);
	
	return DSM_STATUS_OK;
}

/*===========================================================================*/

PUBFUNC XSTATUS PLO_AbsolutePositionToRelative(_in_ PL_ID pl_id,
_in_ SO_REF_POINT ref_point,
_in_ XULONG absolute_time_offset,
_out_ SO_ENTRY_ID *entry_id,
_out_ XULONG *entry_offset)
{
	XDEBUG_DEFINE_FUNC(PLO_AbsolutePositionToRelative)
	
	XSTATUS status = XSTATUS_OK;
	int i = ILLEGAL_ARRAY_INDEX;

	XDEBUG_LOW_REPORT_1(0u, "Start.pl_id = %d",pl_id);  

	XERR_OK_GO(PLO_Lock());

	i = GetPLIndexFromPLID (pl_id);
	if ((pl_id > ILLEGAL_PL_ID) && (IS_LEGAL_PL_INDEX (i)))
	{
		status = SO_AbsolutePositionToRelative (PLArray[i].so_handle,
		ref_point,
		absolute_time_offset,
		entry_id,
		entry_offset);
	}
	else
	{
		XDEBUG_ERROR_1(0u, "invalid pl_id %d", pl_id);
		XDEBUG_ASSERT_ZERO("Invalid pl_id");
		status = X_ERROR;
	}
	
	XDEBUG_EXIT_POINT;
	PLO_Unlock();
	return status;
}


/*===========================================================================*/
PUBFUNC XSTATUS PLO_CreatePlaylist(_in_ SO_HANDLE so_handle, PL_TYPE pl_type, _out_ PL_ID *pl_id)
{
	XDEBUG_DEFINE_FUNC(PLO_CreatePlaylist)

	XSTATUS status = XSTATUS_OK;
	XUSHORT so_type = SO_INVALID;
	XBOOL set_on = XTRUE;
	int i;
	DSM_FileName file_name;
	//XDURATION file_duration = XDURATION_NULL;

	XDEBUG_LOW_REPORT_2(0u, "PLO_CreatePlaylist Start.so_handle =%d, pl type =%d",so_handle, pl_type);

	XERR_OK_GO(PLO_Lock());

	*pl_id = ILLEGAL_PL_ID;

	if ((PLCount == MAX_PL) || (pl_id == XNULL) || (PLO_Initialized == XFALSE))
	{
		status = X_ERROR;
		XDEBUG_ERROR_3(0u, "Cannot create playlist. current pl num %d, max pl num %d, soser init %d",
		PLCount, MAX_PL, PLO_Initialized);
		XERR_GO(0);
	}
	else
	{
		/* find next free entry */		
		for (i = 0 ; i < MAX_PL ; i++)
		{
			if (PLArray[i].pl_id == ILLEGAL_PL_ID)
			{
				break;
			}
		}

		PLArray[i].so_handle = so_handle;
		PLArray[i].pl_type = pl_type;
		AllocateNewPLId(pl_id); 
		PLArray[i].pl_id = (*pl_id);
		PLCount++;
		XERR_OK_GO(SO_UpdateRefCount(so_handle, E_ACT_ADD));
		if (pl_type == E_PL_LIVE)
		{
			so_type = SO_LIVE;
		}
		else if (pl_type == E_PL_PLAY)
		{
			so_type = SO_PLAY;
		}
		XERR_OK_GO(SO_UpdateSOType(so_handle, so_type, set_on));
		
		XERR_OK_GO(SO_GetType(so_handle, &so_type));
		if (so_type & SO_RECORD)
		{
			/* update top with file duration */
			XERR_OK_GO(SO_GetFileName (so_handle, &file_name));
			/*     XERR_OK_GO(XPVR_GetFileDurationByFileName (file_name.file_name, &file_duration)); */
			//XERR_OK_GO(SO_UpdateTop(so_handle, file_duration));

		}



		XDEBUG_HIGH_REPORT_2(0u, "Playlist created. pl_id %d, num of PLs %d", *pl_id, PLCount);
	}

	XDEBUG_EXIT_POINT;
	PLO_Unlock();
	return status;
}

/*===========================================================================*/
PUBFUNC XSTATUS PLO_DeletePlaylist(_in_ PL_ID pl_id)
{
	XDEBUG_DEFINE_FUNC(PLO_DeletePlaylist)
	
	XSTATUS status = XSTATUS_OK;
	int i = ILLEGAL_ARRAY_INDEX;
	XUSHORT so_type = SO_INVALID;
	XBOOL set_on = XFALSE;
	
	XDEBUG_LOW_REPORT_1(0u, "Start.pl_id =%d",pl_id);

	XERR_OK_GO(PLO_Lock());

	i = GetPLIndexFromPLID (pl_id);
	if ((pl_id > ILLEGAL_PL_ID) && (IS_LEGAL_PL_INDEX (i)))
	{

		if (PLArray[i].pl_type == E_PL_LIVE)
		so_type = SO_LIVE;
		else if (PLArray[i].pl_type == E_PL_PLAY)
		so_type = SO_PLAY;
		XERR_OK_GO(SO_UpdateSOType(PLArray[i].so_handle, so_type, set_on));
		XERR_OK_GO(SO_UpdateRefCount(PLArray[i].so_handle, E_ACT_SUB));

		PLArray[i].pl_id = ILLEGAL_PL_ID;
		PLArray[i].so_handle = ILLEGAL_SO_HANDLE;
		PLArray[i].pl_type = E_PL_INVALID;
		PLCount--;
		XDEBUG_HIGH_REPORT_2(0u, "Playlist deleted. pl_id %d, num of PLs %d", pl_id, PLCount);
	}
	else
	{
		status = X_ERROR;
		XDEBUG_ERROR_1(0u, "invalid pl_id %d", pl_id);
	}

	XDEBUG_EXIT_POINT;
	PLO_Unlock();
	return status;
}


/*===========================================================================*/
PUBFUNC const SO_ENTRY * PLO_GetEntry(_in_ PL_ID pl_id,
_in_ SO_ENTRY_ID entry_id)
{
	XDEBUG_DEFINE_FUNC(PLO_GetEntry)

	int i = ILLEGAL_ARRAY_INDEX;
	const SO_ENTRY * so_entry = XNULL;
	
	XERR_OK_GO(PLO_Lock());

	i = GetPLIndexFromPLID (pl_id);
	if ((pl_id > ILLEGAL_PL_ID) && (IS_LEGAL_PL_INDEX (i)))
	{
		so_entry = SO_GetEntry(PLArray[i].so_handle, entry_id);
	}
	else
	{
		XDEBUG_ERROR_1(0u, "invalid pl_id %d", pl_id);
		XDEBUG_ASSERT_ZERO("Invalid pl_id");
	}

	XDEBUG_EXIT_POINT;
	PLO_Unlock();
	return so_entry;
}

/*===========================================================================*/
PUBFUNC XSTATUS PLO_GetEntryCount(_in_ PL_ID pl_id , 
_out_ XUSHORT *entry_count)
{
	XDEBUG_DEFINE_FUNC(PLO_GetEntryCount)

	int i = ILLEGAL_ARRAY_INDEX;
	XSTATUS status = XSTATUS_OK;
	
	XERR_OK_GO(PLO_Lock());

	i = GetPLIndexFromPLID (pl_id);
	if ((pl_id > ILLEGAL_PL_ID) && (IS_LEGAL_PL_INDEX (i)))
	{
		status = SO_GetEntryCount(PLArray[i].so_handle, entry_count);
	}
	else
	{
		XDEBUG_ERROR_1(0u, "invalid pl_id %d", pl_id);
		XDEBUG_ASSERT_ZERO("Invalid pl_id");
	}

	XDEBUG_EXIT_POINT;
	PLO_Unlock();
	return status;
}

/*===========================================================================*/
PUBFUNC const SO_ENTRY * PLO_GetFirstEntry(_in_ PL_ID pl_id)
{
	XDEBUG_DEFINE_FUNC(PLO_GetFirstEntry)

	int i = ILLEGAL_ARRAY_INDEX;
	const SO_ENTRY * so_entry = XNULL;
	
	XERR_OK_GO(PLO_Lock());

	i = GetPLIndexFromPLID (pl_id);
	if ((pl_id > ILLEGAL_PL_ID) && (IS_LEGAL_PL_INDEX (i)))
	{
		so_entry = SO_GetFirstEntry(PLArray[i].so_handle);
	}
	else
	{
		XDEBUG_ERROR_1(0u, "invalid pl_id %d", pl_id);
		XDEBUG_ASSERT_ZERO("Invalid pl_id");
	}

	XDEBUG_EXIT_POINT;
	PLO_Unlock();
	return so_entry;
}

/*===========================================================================*/
PUBFUNC const SO_ENTRY * PLO_GetLastEntry(_in_ PL_ID pl_id)
{
	XDEBUG_DEFINE_FUNC(PLO_GetLastEntry)

	int i = ILLEGAL_ARRAY_INDEX;
	const SO_ENTRY * so_entry = XNULL;
	
	XERR_OK_GO(PLO_Lock());

	i = GetPLIndexFromPLID (pl_id);
	if ((pl_id > ILLEGAL_PL_ID) && (IS_LEGAL_PL_INDEX (i)))
	{
		so_entry = SO_GetLastEntry(PLArray[i].so_handle);
	}
	else
	{
		XDEBUG_ERROR_1(0u, "invalid pl_id %d", pl_id);
		XDEBUG_ASSERT_ZERO("Invalid pl_id");
	}

	XDEBUG_EXIT_POINT;
	PLO_Unlock();
	return so_entry;
}

/*===========================================================================*/
PUBFUNC const SO_ENTRY * PLO_GetNextEntry(_in_ PL_ID pl_id,
_in_ SO_ENTRY_ID entry_id)
{
	XDEBUG_DEFINE_FUNC(PLO_GetNextEntry)

	int i = ILLEGAL_ARRAY_INDEX;
	const SO_ENTRY * so_entry = XNULL;
	
	XERR_OK_GO(PLO_Lock());

	i = GetPLIndexFromPLID (pl_id);
	if ((pl_id > ILLEGAL_PL_ID) && (IS_LEGAL_PL_INDEX (i)))
	{
		so_entry = SO_GetNextEntry(PLArray[i].so_handle, entry_id);
	}
	else
	{
		XDEBUG_ERROR_1(0u, "invalid pl_id %d", pl_id);
		XDEBUG_ASSERT_ZERO("Invalid pl_id");
	}

	XDEBUG_EXIT_POINT;
	PLO_Unlock();
	return so_entry;
}

/*===========================================================================*/
PUBFUNC const SO_ENTRY * PLO_GetPrevEntry(_in_ PL_ID pl_id,
_in_ SO_ENTRY_ID entry_id)
{
	XDEBUG_DEFINE_FUNC(PLO_GetPrevEntry)

	int i = ILLEGAL_ARRAY_INDEX;
	const SO_ENTRY * so_entry = XNULL;
	
	XERR_OK_GO(PLO_Lock());

	i = GetPLIndexFromPLID (pl_id);
	if ((pl_id > ILLEGAL_PL_ID) && (IS_LEGAL_PL_INDEX (i)))
	{
		so_entry = SO_GetPrevEntry(PLArray[i].so_handle, entry_id);
	}
	else
	{
		XDEBUG_ERROR_1(0u, "invalid pl_id %d", pl_id);
		XDEBUG_ASSERT_ZERO("Invalid pl_id");
	}

	XDEBUG_EXIT_POINT;
	PLO_Unlock();
	return so_entry;
}

PUBFUNC void PLO_updateEndOffset(_in_ XLONG ptsTime)
{
	XDEBUG_DEFINE_FUNC(PLO_updateEndOffset)
	if (endTimeUpdated == XFALSE)
	{
		rbItemEndTime = (XULONG)ptsTime;
		endTimeUpdated = XTRUE;
		XDEBUG_HIGH_REPORT_1(0u, "PLO_updateEndOffset : set rbItemEndTime=%d",ptsTime);
	}
	return;
}

PUBFUNC void PLO_PrintPlaylist(_in_ PL_ID pl_id)
{
    XDEBUG_DEFINE_FUNC(PLO_PrintPlaylist)

	int i = ILLEGAL_ARRAY_INDEX;
  
    XERR_OK_GO(PLO_Lock());

    if (pl_id == ILLEGAL_PL_ID)
    {
	XDEBUG_ASSERT_ZERO("Illegal pl_id");
	XERR_GO(0);
    }

    i = GetPLIndexFromPLID (pl_id);
    if ((pl_id > ILLEGAL_PL_ID) && (IS_LEGAL_PL_INDEX (i)))
    {
	XDEBUG_LOW_REPORT_3(0u, " *** Playlist data: pl_id %ld, pl_type %d, so_handle %d *** ", 
			    pl_id, PLArray[i].pl_type, PLArray[i].so_handle);

    }
    else
    {
	XDEBUG_ERROR_1( 0u,"invalid pl_id %d", pl_id);
    }

    XDEBUG_EXIT_POINT;
    PLO_Unlock();
    return;
}


PUBFUNC DSM_STATUS DsmUtils_ResetChannel(DSM_Channel_Id *schannel_id)
{
	XDEBUG_DEFINE_FUNC(DsmUtils_ResetChannel)

	XDEBUG_LOW_REPORT_0(0u, "Start");

	schannel_id->channel_id = DSM_INVALID_CHANNEL_ID;
	schannel_id->transponder_id = DSM_INVALID_TRANSPONDER_ID;
	schannel_id->network_id = DSM_INVALID_NETWORK_ID;
	
	return DSM_STATUS_OK;
}


PUBFUNC DSM_STATUS DsmUtils_CopyChannel(DSM_Channel_Id *source_channel,DSM_Channel_Id *target_channel)
{
	XDEBUG_DEFINE_FUNC(DsmUtils_CopyChannel)

	XDEBUG_LOW_REPORT_3(0u, "Start.id =%d, ts_id =%d, net_id =%d.", 
	source_channel->channel_id, source_channel->transponder_id, source_channel->network_id);

	target_channel->channel_id = source_channel->channel_id;
	target_channel->transponder_id = source_channel->transponder_id;
	target_channel->network_id = source_channel->network_id;

	return DSM_STATUS_OK;
}

/*===========================================================================*/
PRVFUNC DSM_STATUS Dsmc_UpdateSoOnIndexOut(SO_HANDLE so_handle, XULONG time_offset_out)
{
	XDEBUG_DEFINE_FUNC(Dsmc_UpdateSoOnIndexOut)
		
		const SO_ENTRY *so_entry = NULL;
	XSTATUS stat             = XSTATUS_ERROR;
	DSM_STATUS dsm_stat      = DSM_STATUS_OK;
	
	XDEBUG_LOW_REPORT_1( 0u,"Start.Updating time_offset_out in entry before ad data. so_handle = %d", so_handle);
	
	so_entry = SO_GetLastEntry(so_handle);    
	XERR_GO(so_entry != NULL);
	
	while (so_entry != NULL)
	{
		/* search for entry with out pts which is not ad*/
		if ((IS_PTS_INITIALIZED(so_entry->out_pts)) && (so_entry->adUCRID == ILLEGAL_AD_ID))
			break;
		else
		{
			if(so_entry->adUCRID != ILLEGAL_AD_ID)
			{
#ifdef DSS_PLATFORM // todo SUBSTITTUTION_MODES_SUPPORT
			   stat = SO_UpdateSoState(so_handle, so_entry->entry_id, E_SO_STATE_STARTED); 
#endif
			}
			so_entry = SO_GetPrevEntry(so_handle, so_entry->entry_id);
	}
	}
	
	stat = SO_UpdateEntryTime(so_handle, so_entry->entry_id, so_entry->in_time_offset, time_offset_out);  
	XERR_GO(stat == XSTATUS_OK);
	
	XDEBUG_EXIT_POINT;
	SO_PrintSO(so_handle);
	if(stat != XSTATUS_OK)
	{
		dsm_stat = DSM_STATUS_ERROR;
	}
	
	XDEBUG_LOW_REPORT_1( 0u,"Ended. stat =%d",dsm_stat);
	return dsm_stat;
}
/*===========================================================================
/ 
/===========================================================================*/
PRVFUNC DSM_STATUS Dsmc_UpdateSoOnIndexIn(SO_HANDLE so_handle, XULONG time_offset_in)
{
	XDEBUG_DEFINE_FUNC(Dsmc_UpdateSoOnIndexIn)
		
		const SO_ENTRY *so_entry = NULL;
	XSTATUS stat             = XSTATUS_ERROR;
	DSM_STATUS dsm_stat      = DSM_STATUS_OK;
	
	XDEBUG_LOW_REPORT_1( 0u,"Start.Updating time_offset_in in entry after ad data. so_handle = %d", so_handle);
	
	so_entry = SO_GetLastEntry(so_handle);    
	XERR_GO(so_entry != NULL);
	
	while (so_entry != NULL)
	{
		if ((IS_PTS_INITIALIZED(so_entry->in_pts)) && (so_entry->adUCRID == ILLEGAL_AD_ID))
			break;
		else
			so_entry = SO_GetPrevEntry(so_handle, so_entry->entry_id);
	}
	
	XERR_GO(so_entry != NULL);

	stat = SO_UpdateEntryTime(so_handle, so_entry->entry_id, time_offset_in, so_entry->out_time_offset);  
	XERR_GO(stat == XSTATUS_OK);


	while (so_entry != NULL)
	{
		so_entry = SO_GetPrevEntry(so_handle, so_entry->entry_id);
		if (so_entry->adUCRID == ILLEGAL_AD_ID)
			break;
		else
		{
#ifdef DSS_PLATFORM // todo SUBSTITTUTION_MODES_SUPPORT
			stat =  SO_UpdateSoState(so_handle, so_entry->entry_id, E_SO_STATE_COMPLETED);
#endif
		}
	}

		
	XDEBUG_EXIT_POINT;
	SO_PrintSO(so_handle);
	if(stat != XSTATUS_OK)
	{
		dsm_stat = DSM_STATUS_ERROR;
	}
	
	XDEBUG_LOW_REPORT_1( 0u,"Ended. stat =%d",dsm_stat);
	return dsm_stat;
}


/*---------------------------------------------------------------------------*/
PRVFUNC char *SkipWhitespace(_in_ char *string_begin)
{
	while ((*string_begin != '\0') && isspace(*string_begin))
	{
		string_begin++;
	}
	
	return string_begin;
}


/*---------------------------------------------------------------------------*/
PRVFUNC char *GetVal(_in_  const char *str,
_in_  const char *var,
_out_ int *p_val_len)
{
	XDEBUG_DEFINE_FUNC(GetVal)
	
	char *temp;
	char *p_val = XNULL;
	char assign_char 	 = '=';
	char val_open_quote  = '(';
	char val_close_quote = ')';

	temp = strstr(str, var); /* search for var in string */
	if (temp != XNULL)
	{
		p_val = temp+strlen(var);
		p_val = SkipWhitespace(p_val); /* get to assignment operator */
		if (*p_val != assign_char)
		{
			XDEBUG_ERROR_2(0u, "missing assignment char `%c' after variable %s",
			assign_char, var);
			p_val = XNULL;
			XERR_GO(0);
			/*XERR_RAISE(p_val, XNULL);*/
		}

		p_val = SkipWhitespace(p_val+1);  /* get to quote character */
		if (*p_val != val_open_quote)
		{
			XDEBUG_ERROR_2(0u, "missing opening quote `%c' before value of %s",
			val_open_quote, var);
			p_val = XNULL;
			XERR_GO(0);
			/*XERR_RAISE(p_val, XNULL);*/
		}
		(p_val)++;   /* advance to first char of value (after quote)*/
		temp = strchr(p_val, val_close_quote);
		if (temp == XNULL)
		{
			XDEBUG_ERROR_2(0u, "missing closing quote `%c' after value of %s",
			val_close_quote, var);
			p_val = XNULL;
			XERR_GO(0);
			/*XERR_RAISE(p_val, XNULL);*/
		}
		*p_val_len = temp - p_val;   /* length of variable */	    
	}

	XDEBUG_EXIT_POINT;
	return p_val;
}

/*===========================================================================*/
PRVFUNC XSTATUS ReadLineToBuf(char *file_str, int *next_item_offset, XBOOL *is_eof)
{
	XDEBUG_DEFINE_FUNC(ReadLineToBuf)
	int   i = 0;
	*next_item_offset = 0;
	*is_eof = XFALSE;

	while(i < MAX_LINE_SIZE)
	{
		if (file_str[i] == '\n')
		{
			file_str[i] = '\0';      
			//++i;
			break;
		}  
		//if (file_str[i] == '\r')
			//++i; //CRLF gets us messed
		if(file_str[i] == (char)EOF)
		{
			file_str[i] = '\0';
			*is_eof = XTRUE;
			break;
		}
        ++i;

	}
    ++i;
	if(i < MIN_LINE_SIZE)
	{
		i = 0;
	}    
	if(file_str[i] == (char)EOF)
	{
		file_str[i] = '\0';
		*is_eof = XTRUE;
	}

	*next_item_offset = i;
	XDEBUG_LOW_REPORT_1(0u, "%s", file_str);
	return XSTATUS_OK;
}


/* original version modified heavily, be careful
* 
*
*
*
*
*
*/
PUBFUNC XSTATUS PLO_CreateFromFile(_in_ const char * playlist_filename,
																	_in_out_ PL_ID *ppl_id,
																	_in_ XBOOL create_new_playlist)
{
	XDEBUG_DEFINE_FUNC(PLO_CreateFromFile)

	SO_ENTRY entry;
	PL_ID pl_id;
	int val_len, tmp_len, file_handle;
	char *p_val, *p_temp, *p;
	XLONG val;
	static unsigned int dummy_ucrid = 0;
	char file_str[READ_CLUSTERS];
	char *p_file_str = &file_str;

#ifndef WIN32
#ifdef MOR_PLATFORM
	char dir_and_file [MAX_PATH] = "/NDS/config/";
#else /* not MOR, currently only DSS */
	char dir_and_file [MAX_PATH] = "\\CONFIG\\";
#endif /* MOR_PLATFORM */
#else  /* WIN32 */
	char dir_and_file [MAX_PATH] ="./";
#endif
	XSTATUS status = XSTATUS_OK;
	SO_ENTRY_ID entry_id = ILLEGAL_SO_ENTRY;
	char pl_type_str[20];
	PL_TYPE pl_type = E_PL_INVALID, ex_pl_type = E_PL_INVALID;
	XBOOL play_list_created = XFALSE;
	XBOOL is_eof_reached = XFALSE;
	int i = ILLEGAL_ARRAY_INDEX;
	int       read_offset = 0;
	int       read_size = 0;
	int entry_count = 0;
	SO_HANDLE so_handle = ILLEGAL_SO_HANDLE;
	SO_TYPE_LOCATOR so_locator;
	XI64      file_size = {0,0};
	META_FILE_DIR			directoryHandle;
	META_TIME			   duration;
	META_STATUS meta_status;
	unsigned int high, low;
	XDEBUG_HIGH_REPORT_3(0u, "PLO_CreateFromFile Start playlist_filename = %s, pl_id received = %u, create_new_playlist = %d",
											playlist_filename, *ppl_id, create_new_playlist);

	XERR_OK_GO(PLO_Lock());

	/*check validity of the given playlist handle and get the entry to update*/
	if (create_new_playlist == XFALSE)
	{
		i = GetPLIndexFromPLID (*ppl_id);
		if ((*ppl_id == ILLEGAL_PL_ID) || 
				!(IS_LEGAL_PL_INDEX (i)))
		{
			status = X_ERROR;
			XDEBUG_ERROR_1(0u, "Illegal pl_id input to an existing playlist %d", *ppl_id);
			XERR_GO(0);
		}
		else
		{
			XDEBUG_HIGH_REPORT_1(0u, "Will update entry instead of adding on handle %d", *ppl_id);
			pl_id = *ppl_id;
			status = PLO_GetPlaylistType(pl_id, &ex_pl_type);
			if (X_OK!=status || ex_pl_type==E_PL_INVALID)
			{
				XDEBUG_ERROR_1(0u, "Failed getting type for existing playlist %d (%s) or type invalid", pl_id);
				XERR_GO(0);
			} 
			status = PLO_GetSoHandleFromPlId(pl_id, &so_handle);
			if (X_OK!=status)
			{
				XDEBUG_ERROR_1(0u, "Failed getting so_handle for existing playlist %d (%s)", pl_id);
				XERR_GO(0);
			}
			PLO_GetEntryCount(pl_id, &entry_count);
			XDEBUG_ASSERT(entry_count>0);
			if (entry_count>1)
			{
				entry = *(PLO_GetLastEntry(pl_id)); // have it but be careful
			}
			else
			{
				entry = *(PLO_GetFirstEntry(pl_id)); // have it but be careful				
			}
			entry_id = entry.entry_id;
		}
	}

	/* create file name */
	strcat (dir_and_file, playlist_filename);
	XDEBUG_HIGH_REPORT_1(0u, "Processing playlist file: %s", dir_and_file);
	/* open the file  */
#ifdef MOR_PLATFORM
	file_handle = open(dir_and_file, 0);
#else /* not MOR, currently only DSS */
	status = XTVFS_Open(dir_and_file, XFS_MODE_RD_ONLY, &file_size, &file_handle);
	if (status != XTVFS_SUCCEED)
	{
	    file_handle = -1;
	}
#endif /* MOR_PLATFORM */
	if (file_handle >= 0)
	{
		memset(p_file_str, '\0', READ_CLUSTERS);

#ifdef MOR_PLATFORM
		/* read (hopefully) whole file into buffer. Is this checked? */
		read_size = read(file_handle, p_file_str, READ_CLUSTERS);
		if (read_size <= 0)
		{
		    XDEBUG_ERROR_2(0u, "Failed to read file '%d', errno = %s",
				   status, MS_PORT_ErrnumToString(errno));
		XERR_GO(0);
	}
#else /* not MOR, currently only DSS */
	status = XTVFS_ReadEx(file_handle, p_file_str, READ_CLUSTERS, &read_size);
	if(((status != XTVFS_SUCCEED) && (status != XTVFS_E_EOF)) || (read_size > READ_CLUSTERS))
	{
		XDEBUG_ERROR_1(0u, "Failed to read file '%d'", status);
		XERR_GO(0);
	}
#endif /* MOR_PLATFORM */
		if (read_size == READ_CLUSTERS)
		{
		    XDEBUG_ERROR_1(0u, "read %d (READ_CLUSTERS) bytes, but did not reach EOF",
				   status);
		    XERR_GO(0);
		}		    		

	status = XSTATUS_OK;
	p_file_str[read_size] = (char)EOF;     
	while((status == XSTATUS_OK) && (is_eof_reached == XFALSE))
	{
		p_file_str += (char)read_offset;
		status = ReadLineToBuf(p_file_str, &read_offset, &is_eof_reached);
		if(read_offset <= 0)
		{
			XDEBUG_WARNING_0(0u, "EOF reached");
			break;
		}
			/* ignore from comment to end of line */
			p_temp = strchr(p_file_str, '#');
			if (p_temp != XNULL) /* found comment */
			{
				*p_temp = '\0'; /* nullify string */
			}
			
			if (play_list_created == XFALSE)
			{
				/* get the playlist type*/
				p_val = GetVal(p_file_str, "pl_type", &val_len);
				if (p_val == XNULL)
				{    
					XDEBUG_ERROR_1(0u, "file should start with 'pl_type' : '%s'", file_str);
					continue;
				}
				strncpy(pl_type_str, p_val, val_len);
				pl_type_str[val_len] = '\0';
				if ((strcmp(pl_type_str, "TYPE_LIVE") == 0) && ex_pl_type!=E_PL_PLAY)
				{
						pl_type = E_PL_LIVE;	 
				}
				else
				{
						pl_type = E_PL_PLAY;
				}
									
				/* create playlist if asked to */
				if (create_new_playlist == XTRUE)
				{
					if (pl_type == E_PL_LIVE)
					{
						so_locator.so_type = SO_LIVE;
						DsmUtils_ResetChannel(&so_locator.dsm_channel);
						strncpy((char*)so_locator.dsm_file.file_name, LIVE_FILENAME, TARGET_MAX_FILE_NAME);
					}
					else if (pl_type == E_PL_PLAY)
					{
						so_locator.so_type = SO_PLAY;
						strncpy((char*)so_locator.dsm_file.file_name, "TEST_SO", TARGET_MAX_FILE_NAME); //TODO not to do that
					}

					status = SO_Create(&so_locator, &so_handle);
					if (status != XSTATUS_OK)
					{
						XDEBUG_ERROR_0(0u, "Error could not create so");
						break;
					}
					/* initialize the playlist */
					status = PLO_CreatePlaylist(so_handle, pl_type, ppl_id);

					if (status != XSTATUS_OK)
					{
						XDEBUG_ERROR_0(0u, "Error could not create playlist");
						break;
					}
					//ex_pl_type = pl_type;
					pl_id = *ppl_id;
					PLE_TEST_SetGlobalHandle(pl_id);
				}
				play_list_created = XTRUE;			
				continue;
			}
			
			
			/* start parsing playlist entry */
			p_val = GetVal(p_file_str, "file_name", &val_len);
			if (p_val == XNULL)
			{
				XDEBUG_WARNING_1(0u, "Ignoring line without 'file_name' : '%s'", p_file_str);
				continue;
			}


			if (entry_id!=ILLEGAL_SO_ENTRY) /* we already had located the entry to start working on, the legal possibilities are:
						it's a  play type entry with pb playlist						
						it's a RB pb entry with live playlist
						it's a live entry with live playlist 
					
			*/
			{
				if (entry.item_type==E_SO_ITEM_TYPE_PLAYBACK)
				{
					XDEBUG_ASSERT(pl_type == E_PL_PLAY);			
				}
			}
			else { // it's a fresh entry
				if (strncmp(p_val, LIVE_FILENAME, 4)==0){ // a Live one - modify it's name? or do it in SO_Add
					strncpy(entry.p_filename, RB_FILENAME, RB_FILENAME_SIZE);
					entry.p_filename[RB_FILENAME_SIZE] = '\0';
				}
				else {
					strncpy(entry.p_filename, p_val, val_len);
					entry.p_filename[val_len] = '\0';
				}
			}

			if ((strncmp(entry.p_filename, RB_FILENAME, RB_FILENAME_SIZE) == 0) && pl_type!=E_PL_PLAY)
			{
				entry.item_type = E_SO_ITEM_TYPE_LIVE;	  
			}
			else
			{
				entry.item_type = E_SO_ITEM_TYPE_PLAYBACK;
			}

			p_val = GetVal(p_file_str, "start_offset", &val_len);
			if (p_val == XNULL)
			{
				entry.in_time_offset = 0;
			}
			else
			{
				val = strtoul(p_val, &p_temp, 10);
				entry.in_time_offset = val;
			}

			p_val = GetVal(p_file_str, "end_offset", &val_len);
			if (p_val == XNULL)
			{
				entry.out_time_offset = ILLEGAL_OFFSET;
				entry.duration = ILLEGAL_DURATION;
			}
			else
			{
				val = strtoul(p_val, &p_temp, 10);
				if (val==-1)
				{
					val = ILLEGAL_OFFSET; //0xFFFFFFFFSO_UNLIMITED_FILE_SIZE 0xFFFFFFFE; 
					entry.duration = ILLEGAL_DURATION;
				}
				else {
					if ((entry.item_type==E_SO_ITEM_TYPE_PLAYBACK) && strncmp(entry.p_filename, RB_FILENAME, RB_FILENAME_SIZE))
					{
						entry.duration = val - entry.in_time_offset;
					}				
				}
				entry.out_time_offset = val;
			}

			p_val = GetVal(p_file_str, "start_pts", &val_len);
			if (p_val == XNULL)
			{
			    entry.in_pts.high = PTS_NOT_INITIALIZED_LOW; // instead of 0;
			    entry.in_pts.low = PTS_NOT_INITIALIZED_HIGH; // was 0;
			}
			else
			{
				val = strtoul(p_val, &p_temp, 10);
				/* val is a 32 bit number, need to convert to 33 bit PTS */
				/*entry.in_pts.high = ((val>>31) & 0x1);
					entry.in_pts.low = ((val<<1) & 0xFFFFFFFE);*/
				entry.in_pts.high = 0; entry.in_pts.low = val;
			}

			p_val = GetVal(p_file_str, "end_pts", &val_len);
			if (p_val == XNULL)
			{
				entry.out_pts.high = PTS_NOT_INITIALIZED_HIGH;
				entry.out_pts.low = PTS_NOT_INITIALIZED_LOW;
			}
			else
			{
				val = strtoul(p_val, &p_temp, 10);
				entry.out_pts.high = 0; entry.out_pts.low = val;
			}		

//			p_val = GetVal(p_file_str, "type", &val_len);
//			if (p_val)
//				entry.adUCRID = ++dummy_ucrid;
//			else 
//				entry.adUCRID = ILLEGAL_AD_ID; // this is how PLE recognizes main asset
//			p_val = GetVal(p_file_str, "duration", &val_len);
#ifdef MOR_PLATFORM
			p_val = GetVal(p_file_str, "ad_id", &val_len);
			if (p_val == XNULL)
			{
			    if (entry.item_type != E_SO_ITEM_TYPE_LIVE)
			    {
				XDEBUG_ASSERT_ZERO("each playback playlist entry, must have an ad_id");
			    }
			    entry.adUCRID = ILLEGAL_AD_ID;
			}
			else
			{    
			    val = strtoul(p_val, &p_temp, 16);
			    entry.adUCRID = val;
			    /* and ad_id of 0 means that it's the main asset */
			}
#else /* not MOR, currently only DSS */
			p_val = GetVal(p_file_str, "type", &val_len);
			
			if (pl_type == E_PL_PLAY)
			{
			    if (p_val == XNULL)
				entry.adUCRID = ILLEGAL_AD_ID; // this is how PLE recognizes main asset
			    else
				entry.adUCRID = ++dummy_ucrid;
			}
#endif /* MOR_PLATFORM */
			if (E_SO_ITEM_TYPE_LIVE != entry.item_type && NULL==p_val)
			{
				//entry.duration = ILLEGAL_DURATION;
				XDEBUG_WARNING_1(0u, "Note no duration on non-live entry : '%s'", p_file_str);
				if ((ILLEGAL_OFFSET==entry.out_time_offset || 
						SO_UNLIMITED_FILE_SIZE==entry.out_time_offset ||
						OFFSET_INIT_VAL==entry.out_time_offset) &&
						strncmp(entry.p_filename, RB_FILENAME, 2))
				{
					strncpy(dir_and_file, entry.p_filename, MAX_PATH);
					p = (strrchr(dir_and_file,(char)'\\'));
					*p = 0; //qnd TODO check
					//META_STATUS MetaSrvGetDuration	(META_FILE_DIR			directoryHandle,		 META_TIME			   *pDuration);
					meta_status = MetaSrvGetDuration( (META_FILE_DIR)dir_and_file, &duration);
					XI64GetLong( &duration, &high, &low);
					if (meta_status!=0 || (int)low<=0) {
						XDEBUG_ASSERT_ZERO("Non-existing out_offset, can't get duration!");
					}
					//TODO this is thw whole duration!!!! we need to subtract evrything before this item to get its particular length
					// either make it in add_entry or collect durations here 
					entry.duration = low - entry.in_time_offset;
					XDEBUG_LOW_REPORT_4(0u, "Non-existing out_offset, got duration from MDI for %s: [%d]%d, proper duration %d",
																	dir_and_file, high, low, entry.duration);
				}
				// done above already entry.duration = entry.out_time_offset - entry.in_time_offset;
			}
			else 
			{
			    if (!p_val) // MOR doesn't defend me here (:)
				val = 0;
			    else
				val = strtoul(p_val, &p_temp, 10);
				entry.duration = val;
			}
			/* add entry */
			if (entry_id!=ILLEGAL_SO_ENTRY && create_new_playlist == XFALSE)
			{ // 1st/last entry of existing playlist - don't add - update!
				
				SO_UpdateEntryPTS(so_handle, entry.entry_id, &entry.in_pts, &entry.out_pts, E_UPDATE_OUT);
				if (0!=entry.out_time_offset)
				{		SO_UpdateEntryTime(so_handle, entry.entry_id, entry.in_time_offset, entry.out_time_offset);}
				
				//PLE_PlaylistUpdateGlobalRunHandle);
			}
			else 
			{
				status = SO_AddEntry(so_handle, &entry, &entry_id);				
			}
			entry_id = ILLEGAL_SO_ENTRY;
		}
	}
#ifdef MOR_PLATFORM
		close (file_handle);
#else /* not MOR, currently only DSS */
		XTVFS_Close (file_handle); //close (file_handle);
#endif /* MOR_PLATFORM */		
		
		
		//PLE_PlaylistUpdate(*pGlobalCurrentHandle);
		if (create_new_playlist!=XTRUE)
		{
			PLE_PlaylistUpdate(pl_id);
		}

	XDEBUG_EXIT_POINT;
	
	PLO_Unlock();
	return status;
}

/*!<
	\Description: Wrapper to SOSER_GetLiveEntry. This function returns the entry that live should
								start with. It may be actual live entry or a playback entry. In addition, a 
								time offset is returned to help PLE with start playback point. If time is not
								relevant - e.g., in case of non shared live - ILLEGAL_DURATION will be returned.
	\Parameters: 
								pl_id - playlist ID.
								live_entry - pointer to the SO entry that live should start with.
								initial_time_offset - timeoffset to start playback with.
	\Returns: XSTATUS_OK on success, XSTATUE_ERROR other wise.    
\*===========================================================================*/
PUBFUNC XSTATUS PLO_GetLiveEntry(_in_ PL_ID pl_id,
_out_ const SO_ENTRY **live_entry,
_out_ XDURATION *initial_time_offset)
{
	/*PUBFUNC XSTATUS SO_AbsolutePositionToRelative(_in_ SO_HANDLE so_handle,_in_ SO_REF_POINT ref_point,_in_ XULONG absolute_time_offset,_out_ SO_ENTRY_ID *entry_id,_out_ XULONG *entry_offset)*/
	XSTATUS xstatus;
	//XULONG eid;            
	SO_HANDLE so_handle = ILLEGAL_SO_HANDLE;
	SO_ENTRY_ID eid;
	SO_ENTRY *pSoEntry;
	XDEBUG_ASSERT(pl_id!=ILLEGAL_PL_ID);
	xstatus = PLO_GetSoHandleFromPlId(pl_id, &so_handle);
	XDEBUG_ASSERT(xstatus==XSTATUS_OK&&so_handle!=ILLEGAL_SO_HANDLE);
	xstatus = SO_AbsolutePositionToRelative(so_handle, 0, total_ms, &eid, (XULONG*)initial_time_offset);
	XDEBUG_ASSERT(xstatus==XSTATUS_OK);
	pSoEntry = SO_GetEntry(so_handle, eid); 
	*live_entry = pSoEntry;
	/*PLO_GetLiveEntry(pleContext.playlistHandle,	&pCurrItem->playListItem, &pCurrItem->itemOffset);*/
	return xstatus;
}
#ifdef DSS_PLATFORM // todo SUBSTITTUTION_MODES_SUPPORT
/*===========================================================================*/
PUBFUNC DSM_AD_INSERTION_MODE PLO_GetPlaylistDsmMode(_in_ PL_ID pl_id)
                                      
{
	XDEBUG_DEFINE_FUNC(PLO_GetPlaylistStatus)

	int i = ILLEGAL_ARRAY_INDEX;
    XSTATUS status = XSTATUS_OK;
	DSM_AD_INSERTION_MODE pl_dsmMode = DSM_GetMode();
	
   	i = GetPLIndexFromPLID (pl_id);

	if ((pl_id > ILLEGAL_PL_ID) && (IS_LEGAL_PL_INDEX (i)))
	{
		pl_dsmMode = PLArray[i].dsm_mode;
	}
    	
	return pl_dsmMode;
}



/*===========================================================================*/
PUBFUNC PL_ENTRY_ACTION PLO_GetEntryAction( _in_ PL_ID       pl_id,
										   _in_ SO_ENTRY_ID entry_id)
{
	XDEBUG_DEFINE_FUNC(PLO_GetEntryAction)
		
	PL_ENTRY_ACTION pl_entry_action = E_PL_ACTION_PLAY;
	const SO_ENTRY * so_entry = XNULL;
	DSM_AD_INSERTION_MODE mode = DSM_SUBSTITUTION_MODE;
	XSTATUS status = XSTATUS_OK;
	PL_TYPE pl_type = E_PL_INVALID;
	SO_STATE so_entry_state = E_SO_STATE_COMPLETED;
	SO_HANDLE so_handle = ILLEGAL_SO_HANDLE;
	int i = 0;
	PLO_ActionTable *pl_action_table;


	 PLO_ActionTable playAction[] = {
	{DSM_SUBSTITUTION_MODE, E_SO_STATE_ADDED,            E_PL_ACTION_PLAY}, // qnd from NO_PLAY meanwhile
	{DSM_SUBSTITUTION_MODE, E_SO_STATE_STARTED,          E_PL_ACTION_PLAY},
	{DSM_SUBSTITUTION_MODE, E_SO_STATE_COMPLETED,        E_PL_ACTION_PLAY},
	{DSM_SUBSTITUTION_MODE, E_SO_STATE_RECORD_INTERRUPT, E_PL_ACTION_NO_PLAY},
	{DSM_SUBSTITUTION_MODE, E_SO_STATE_FATAL_ERROR,      E_PL_ACTION_NO_PLAY},
	{DSM_DTV_SKIP_MODE,     E_SO_STATE_ADDED,            E_PL_ACTION_NO_PLAY},
	{DSM_DTV_SKIP_MODE,     E_SO_STATE_STARTED,          E_PL_ACTION_NO_PLAY},
	{DSM_DTV_SKIP_MODE,     E_SO_STATE_COMPLETED,        E_PL_ACTION_SKIP},
	{DSM_DTV_SKIP_MODE,     E_SO_STATE_RECORD_INTERRUPT, E_PL_ACTION_NO_PLAY},
	{DSM_DTV_SKIP_MODE,     E_SO_STATE_FATAL_ERROR,      E_PL_ACTION_NO_PLAY},
	{DSM_DTV_NO_TRICK_MODE, E_SO_STATE_ADDED,            E_PL_ACTION_NO_PLAY},
	{DSM_DTV_NO_TRICK_MODE, E_SO_STATE_STARTED,          E_PL_ACTION_NO_TRICK},
	{DSM_DTV_NO_TRICK_MODE, E_SO_STATE_COMPLETED,        E_PL_ACTION_NO_TRICK},
	{DSM_DTV_NO_TRICK_MODE, E_SO_STATE_RECORD_INTERRUPT, E_PL_ACTION_NO_PLAY},
	{DSM_DTV_NO_TRICK_MODE, E_SO_STATE_FATAL_ERROR,      E_PL_ACTION_NO_PLAY},
	{DSM_DTV_LAST_MODE    , E_SO_STATE_FATAL_ERROR,      E_PL_ACTION_NO_PLAY}
		
};


PLO_ActionTable liveAction[] = {
	{DSM_SUBSTITUTION_MODE, E_SO_STATE_ADDED,            E_PL_ACTION_PLAY},
	{DSM_SUBSTITUTION_MODE, E_SO_STATE_STARTED,          E_PL_ACTION_PLAY},
	{DSM_SUBSTITUTION_MODE, E_SO_STATE_COMPLETED,        E_PL_ACTION_PLAY},
	{DSM_SUBSTITUTION_MODE, E_SO_STATE_RECORD_INTERRUPT, E_PL_ACTION_PLAY},
	{DSM_SUBSTITUTION_MODE, E_SO_STATE_FATAL_ERROR,      E_PL_ACTION_NO_PLAY},
	{DSM_DTV_SKIP_MODE,     E_SO_STATE_ADDED,            E_PL_ACTION_NO_PLAY},
	{DSM_DTV_SKIP_MODE,     E_SO_STATE_STARTED,          E_PL_ACTION_NO_PLAY},
	{DSM_DTV_SKIP_MODE,     E_SO_STATE_COMPLETED,        E_PL_ACTION_NO_PLAY},
	{DSM_DTV_SKIP_MODE,     E_SO_STATE_RECORD_INTERRUPT, E_PL_ACTION_NO_PLAY},
	{DSM_DTV_SKIP_MODE,     E_SO_STATE_FATAL_ERROR,      E_PL_ACTION_NO_PLAY},
	{DSM_DTV_NO_TRICK_MODE, E_SO_STATE_ADDED,            E_PL_ACTION_PLAY},
	{DSM_DTV_NO_TRICK_MODE, E_SO_STATE_STARTED,          E_PL_ACTION_PLAY},
	{DSM_DTV_NO_TRICK_MODE, E_SO_STATE_COMPLETED,        E_PL_ACTION_PLAY},
	{DSM_DTV_NO_TRICK_MODE, E_SO_STATE_RECORD_INTERRUPT, E_PL_ACTION_PLAY},
	{DSM_DTV_NO_TRICK_MODE, E_SO_STATE_FATAL_ERROR,      E_PL_ACTION_NO_PLAY},
	{DSM_DTV_LAST_MODE    , E_SO_STATE_FATAL_ERROR,      E_PL_ACTION_NO_PLAY}
};

    /* In error case the function return E_PL_ACTION_PLAY */

    so_entry = PLO_GetEntry(pl_id, entry_id);

	if(so_entry == XNULL)                     XERR_GO(0);  
	if (so_entry->adUCRID == ILLEGAL_AD_ID)   XERR_GO(0);  
	
	status = PLO_GetPlaylistType(pl_id, &pl_type);    XERR_GO(status == XSTATUS_OK);
	mode   = PLO_GetPlaylistDsmMode(pl_id);
	status = PLO_GetSoHandleFromPlId(pl_id, &so_handle); 	XERR_GO(status == XSTATUS_OK);
	so_entry_state = SO_GetSoState(so_handle, entry_id);


	if(pl_type == E_PL_PLAY) pl_action_table = playAction;
	if(pl_type == E_PL_LIVE) pl_action_table = liveAction;

	i= 0;

	while (pl_action_table[i].dsm_mode != DSM_DTV_LAST_MODE)
	{
			if((pl_action_table[i].dsm_mode == mode) && (pl_action_table[i].so_state == so_entry_state ))
		{
				pl_entry_action = pl_action_table[i].pl_action;
		break;
		}

			i++;
	}

 
 
	XDEBUG_EXIT_POINT;
	
	return pl_entry_action;
}
#endif //DSS_PLATFORM // todo SUBSTITTUTION_MODES_SUPPORT



//META_STATUS META_EXT_RASP_UnRegisterRaspListeners(gRaspHandle);
/*===========================================================================*/
PUBFUNC META_STATUS XLIndexPortRaspRegisterCb(
/* in parameters */
XCONNECTION							xconHandle,
META_EXT_RASP_HANDLE				raspHandle,
META_PACKET_NUM						recordInitilPkt,
META_TIME                           recordInitilTime,
XULONG								maxPidsArraySize,
/* out parameters */
META_EXT_RASP_EVENT_CONF			*aRequestedRaspEvents,
XULONG								*pPidsActualArraySize,
META_EXT_RASP_EVENT_LISTENER		*pRaspEventListener,
META_EXT_RASP_FREE_LISTENER			*pRaspFreeListener, 
META_EXT_RASP_USER_COOKIE			*pCookie)
{

	XDEBUG_DEFINE_FUNC(XLIndexPortRaspRegisterCb)

	XSTATUS                  stat     = XSTATUS_OK;
	//SD_MW_PORT_STREAM_INFO   video_component_info;
	// SD_REQUEST  req;
	XH_PROGRAM_DESCRIPTOR	xhProgramDescriptor;
	/* get video pid from MW */
	/*stat = SD_MW_PORT_GetStreamComponentInfo(
		xconHandle,
		SD_MW_PORT_STREAM_TYPE_VIDEO,
		&video_component_info);*/
	int i = 0;
	stat = DEVMGR_GetXConProgramDescriptor(xconHandle, &xhProgramDescriptor);		
	if (stat != X_OK)
	{
		*pPidsActualArraySize = 0;
		XDEBUG_WARNING_2(0u, "xcon:%d no video. not configuring RASP. stat:%u" , xconHandle, stat);
		XERR_GO_S(0);
	}
	
	/*XDEBUG_ASSERT(video_component_info.is_running == XTRUE);*/
	XDEBUG_ASSERT(maxPidsArraySize >= 1);

	*pPidsActualArraySize = 1;
	for(i = 0; i < xhProgramDescriptor.numPids; i++)
	{
		if (xhProgramDescriptor.pidList[i].pidType ==	XL_PID_TYPE_VIDEO){
			aRequestedRaspEvents[0].pid = (META_EXT_RASP_PID)xhProgramDescriptor.pidList[i].pid;
			break;			
		}
	}
	XDEBUG_ASSERT(aRequestedRaspEvents[0].pid>0);
	aRequestedRaspEvents[0].raspEventType = META_EXT_RASP_EVENT_TYPE_RASP;

#ifdef SD_RASP_TYPE_MPEG
	aRequestedRaspEvents[0].raspEventMask = META_EXT_RASP_SPLICING_POINT_FLAG;
#else 
#ifdef SD_RASP_TYPE_PCR
	aRequestedRaspEvents[0].raspEventMask = META_EXT_RASP_PCR_FLAG;
#else
#ifdef SD_RASP_TYPE_DSS
	aRequestedRaspEvents[0].raspEventMask = META_EXT_RASP_TIME_CODE;
#else
#error undefined RASP_TYPE
#endif
#endif
#endif
	aRequestedRaspEvents[0].payloadMask = aRequestedRaspEvents[0].raspEventMask;
	*pRaspEventListener = XLIndexPortRaspEventsCb;
	*pRaspFreeListener = XLIndexPortRaspFreeListenerCb; // eor
	watchout_flag = 1;
	*pCookie = xconHandle;

	/* call Reactor to add an entry in table */
	// req.tag = E_SD_REQ_RASP_CONFIG;
	// req.params.rasp_config.xcon = xconHandle;
	// req.params.rasp_config.initial_packet = recordInitilPkt;
/* 	rec_init_time = recordInitilTime; */
/* 	XDEBUG_HIGH_REPORT_1(0u,"Recording initial time: 0x%08x", rec_init_time); */
	//SD_REACTOR_CallMeNow(ReactorCallback, XNULL, &req, sizeof(req));

	XDEBUG_LOW_REPORT_5(0u, "New record. mask:0x%x, payload mask:%#x, xcon:%u, initial time:%s, pid:%u",
	aRequestedRaspEvents[0].raspEventMask, aRequestedRaspEvents[0].payloadMask,
	xconHandle, XI64ToChar(&recordInitilTime),
	aRequestedRaspEvents[0].pid);
	if (!gRaspHandle){
		gRaspHandle = raspHandle;
	}
	XDEBUG_EXIT_POINT;
	return META_SUCCESS;	
}
/*===========================================================================*/

/*===========================================================================*/
PRVFUNC void XLIndexPortRaspEventsCb(META_EXT_RASP_HANDLE			rasp_handle,
META_EXT_RASP_EVENT_TYPE		rasp_event_type,
META_EXT_RASP_EVENT_INFO		rasp_event_info,
META_EXT_RASP_USER_COOKIE	cookie)
{
	XDEBUG_DEFINE_FUNC(XLIndexPortRaspEventsCb)
#ifdef SD_RASP_TYPE_MPEG

	SD_REQUEST  req;
    char spliceCountdown = -1;
    int spliceCountdownPosition = 0;
    XLONG time_high = 0;
    XULONG time_low = 0;

    XDEBUG_ASSERT(rasp_event_info.raspEventDescriptor & META_EXT_RASP_SPLICING_POINT_FLAG);

    XDEBUG_LOW_REPORT_2(0u,"New Rasp event. xcon:%u, time:%s",  (XCONNECTION)cookie, XI64ToChar(&rasp_event_info.time));
    if (watchout_flag) {
	XDEBUG_LOW_REPORT_5(0u, "New Rasp event. xcon: %u, time: %s, pcr: %u, type: %u, event: %u",  
			    (XCONNECTION)cookie, XI64ToChar(&rasp_event_info.time), rasp_event_info.pcr32, rasp_event_type, rasp_event_info.raspEventDescriptor);
    }

    /* parse MPEG packet and adaptation_field() for splice countdown */
    /* See ISO/IEC 13818-1 : 2000 (E) Table 2-6 - Transport Stream adptation field 
       Table 2-2 - Transport packet of this Recommendation | International Standard */

    XDEBUG_LOW_REPORT_0(0u,"MPEG packet payload------>");
    //SD_DEBUG_PRINT_BUFFER(rasp_event_info.pPacketPayload, rasp_event_info.payloadLength, 1024, HIGH_REPORT);

    spliceCountdownPosition = SD_IDNEX_PORT_MPEG_HEADER_LENGTH;

    XDEBUG_ASSERT(rasp_event_info.payloadLength > (SD_IDNEX_PORT_MPEG_HEADER_LENGTH-1));

    XDEBUG_ASSERT(rasp_event_info.pPacketPayload[SD_IDNEX_PORT_MPEG_HEADER_LENGTH-1] & SD_IDNEX_PORT_SPLICE_FLAG);
    
    if (rasp_event_info.pPacketPayload[SD_IDNEX_PORT_MPEG_HEADER_LENGTH-1] & SD_IDNEX_PORT_PCR_FLAG) {
	spliceCountdownPosition += SD_IDNEX_PORT_PCR_LENGTH;
    }
    
    if (rasp_event_info.pPacketPayload[SD_IDNEX_PORT_MPEG_HEADER_LENGTH-1] & SD_IDNEX_PORT_OPCR_FLAG) {
	spliceCountdownPosition += SD_IDNEX_PORT_OPCR_LENGTH;
    }

    XDEBUG_ASSERT(rasp_event_info.payloadLength > spliceCountdownPosition);
    
    spliceCountdown = rasp_event_info.pPacketPayload[spliceCountdownPosition];

    XDEBUG_LOW_REPORT_1(0u,"splice countdown:%d", spliceCountdown);
    XI64GetLong(&rasp_event_info.time, &time_high, &time_low);
    if (spliceCountdown == 0) {
	if (watchout_flag) {
		watchout_flag = 0;
		XDEBUG_HIGH_REPORT_2(0u, "are_we_set: we are, will set offset = %u", time_low);
		PLE_TEST_UpdateRbPlaylistStart(PTS_NOT_INITIALIZED_LOW, time_low);
	}
    }
    total_ms = time_low;

    /* change context to reactor thread */
    //req.tag = E_SD_REQ_RASP_EVENT;
    //req.params.rasp_event.xcon = (XCONNECTION)cookie;
    //req.params.rasp_event.time = rasp_event_info.time;

    //SD_REACTOR_CallMeNow(ReactorCallback, XNULL, &req, sizeof(req));


    return;

#else 
#ifdef SD_RASP_TYPE_PCR
    XI64 pcr;
    XULONG pcr32 = 0, time_high, time_low;
    XULONG real_need_pts = 0, watch_offset=0;
    XDEBUG_ASSERT(rasp_event_info.raspEventDescriptor & META_EXT_RASP_PCR_FLAG);

    /* because of payload bug, we take the high 32 bits from the rasp struct
       instead of 33 bits from payload. Payload code can be found in DSD 3.0.13 */
    pcr32 = rasp_event_info.pcr32;
    
    XI64SetLong(&pcr, 0, pcr32);
    XI64ShiftL(&pcr, &pcr, 1);


/*    if (XTRUE == SdIndexPortIsInterestingEvent((XCONNECTION)cookie, pcr, "RASP")) {

	req.tag = E_SD_REQ_RASP_EVENT;
	req.params.rasp_event.xcon = (XCONNECTION)cookie;
	req.params.rasp_event.time = rasp_event_info.time;
	req.params.rasp_event.detected_pts = pcr;

	SD_REACTOR_CallMeNow(ReactorCallback, XNULL, &req, sizeof(req));
    }
*/
    XI64GetLong(&rasp_event_info.time, &time_high, &time_low);
    if (watchout_flag)
    {
	if (watch_offset = are_we_set(pcr32, &real_need_pts))
	{
	    watchout_flag = 0;
	    XDEBUG_HIGH_REPORT_2(0u, "are_we_set: we are, pts = %u, will set offset = %u", real_need_pts, time_low-watch_offset);
	    PLE_TEST_UpdateRbPlaylistStart(real_need_pts, time_low-watch_offset);	    
	}
    }
    rec_end_pts = pcr32;
    total_ms = time_low;
    return;
#else
#ifdef SD_RASP_TYPE_DSS

	/* All this code was copied from MDI DTV meta_nrt.c, and formated to this module */
	XI64 pts;
	unsigned char *p_tail, *p_current;
	int afs = 0; /* length of one Aux Data Group */
	XUCHAR mfCffAfid = 0;
	XULONG pts32 = 0, real_need_pts = 0, watch_offset=0;
	XLONG time_high = 0;
	XULONG time_low = 0;
	p_tail = rasp_event_info.pPacketPayload + rasp_event_info.payloadLength;
	p_current = rasp_event_info.pPacketPayload;
	//SD_REQUEST  req;
	if (watchout_flag) {
		XDEBUG_LOW_REPORT_5(0u, "New Rasp event. xcon: %u, time: %s, pcr: %u, type: %u, event: %u",  
			(XCONNECTION)cookie, XI64ToChar(&rasp_event_info.time), rasp_event_info.pcr32, rasp_event_type, rasp_event_info.raspEventDescriptor);
	}
	XDEBUG_ASSERT(rasp_event_info.raspEventDescriptor & META_EXT_RASP_TIME_CODE);

	/*XDEBUG_HIGH_REPORT_0(0u,"DSS packet payload (20 first)----->");
		SD_DEBUG_PRINT_BUFFER(rasp_event_info.pPacketPayload, rasp_event_info.payloadLength, 20, HIGH_REPORT);*/

	/* prefix. not checking errors */
	p_current += 2;

	/* CC-HD byte */
	XDEBUG_ASSERT(*p_current == 0);
	p_current += 1;

	/* Loop Aux packets, look for time code */
	while (p_tail - p_current > 2) { /* 2 is to have enough for mfCffAfid and afs */

		mfCffAfid = *(p_current++);
		afs	= *(p_current++);

		/* if we have a non-valid ADG (Aux Data Group) exit */
		if (!(mfCffAfid & PLHDR_MFCFFAFID_CFF_MSK))
		{
			break;
		}

		XDEBUG_ASSERT(afs <= p_tail - p_current);

		/* If this Auxiliary Data Group isn't for a Time Code, advance to the next one. */
		if (mfCffAfid != (PLHDR_MFCFFAFID_MF_MSK | PLHDR_MFCFFAFID_CFF_MSK | PLHDR_MFCFFAFID_AFID_TC))
		{
			p_current += afs;
			XDEBUG_HIGH_REPORT_1(0u,"Found Aux which is not Time Code. Skipping %d bytes", afs);
		} else {

			/* Time code found! Time Code ADB structure
								+----------------+----------+-----------------+-----------+--------+
								| Syntax Version | Reserved | Drop Frame Flag | Time Code |  PTS   |
								|    8 bit       |  7 bit   |      1 bit      |   24 bit  | 32 bit |
								+----------------+----------+-----------------+-----------+--------+  */

			/* ADB size should be the right length */
			XDEBUG_ASSERT(afs >= DSS_PTS_ADB_LENGTH);

			/* syntax version */
			XDEBUG_ASSERT(*p_current == 1);

			/* get the PTS, endian safe */
			pts32 = p_current[5];
			pts32 = (pts32 << 8) + p_current[6];
			pts32 = (pts32 << 8) + p_current[7];
			pts32 = (pts32 << 8) + p_current[8];
			XI64GetLong(&rasp_event_info.time, &time_high, &time_low);
			
			pts32 /= 300;
			if (!rec_start_pts)
			{
				rec_start_pts = pts32;
			}
			XDEBUG_LOW_REPORT_2(0u, "XLIndexPortRaspEventsCb: PTS received: 0x%08x, rasp_event_info.time: %u", 
			pts32, time_low);			
			if (watchout_flag) {
				
				if (watch_offset = are_we_set(pts32, &real_need_pts)) // yes, it is assign
				{
					watchout_flag = 0;
					XDEBUG_HIGH_REPORT_2(0u, "are_we_set: we are, pts = %u, will set offset = %u", real_need_pts, time_low-watch_offset);
					PLE_TEST_UpdateRbPlaylistStart(real_need_pts, time_low-watch_offset);
				}
			}
			rec_end_pts = pts32;
			total_ms = time_low;
			XI64SetLong(&pts, 0, pts32);

			/* check if this is the PTS we were looking for */
			/*COMEHERE	if (XTRUE == SdIndexPortIsInterestingEvent((XCONNECTION)cookie, pts, "RASP")) {

				req.tag = E_SD_REQ_RASP_EVENT;
				req.params.rasp_event.xcon = (XCONNECTION)cookie;
				req.params.rasp_event.time = rasp_event_info.time;
				req.params.rasp_event.detected_pts = pts;

				SD_REACTOR_CallMeNow(ReactorCallback, XNULL, &req, sizeof(req));
			}*/
			break; /* we found the Time Code ADG, we can exit */
		}
	} /* while more ADB */
	return;

#else
#error undefined RASP_TYPE
#endif
#endif
#endif
}
/*===========================================================================*/
/*===========================================================================*/
PRVFUNC void XLIndexPortRaspFreeListenerCb(META_EXT_RASP_HANDLE		raspHandle,
META_EXT_RASP_USER_COOKIE	cookie)
{
	XDEBUG_DEFINE_FUNC(SdIndexPortRaspFreeListenerCb)
	META_STATUS meta_stat = 0;
	//SD_REQUEST  req;

	//XDEBUG_LOW_REPORT_1(0u,  "rasp free cb. xcon:%u", (XCONNECTION)cookie);

	//req.tag = E_SD_REQ_RASP_FREE;
	//req.params.rasp_free.xcon = (XCONNECTION)cookie;
	
	//SD_REACTOR_CallMeNow(ReactorCallback, XNULL, &req, sizeof(req));
	/*the stuff below doesn't seem to work, will get total_ms externally to this function by running rasp events rather than getting the ending value*/
	//meta_status = MetaSrvGetDuration	((META_FILE_DIR)"RB1\\STREAM.STR", &rec_duration);
	//XI64GetLong(&rec_duration, &longlong[0], &longlong[1]);
	//XDEBUG_HIGH_REPORT_2(0u, "XLIndexPortRaspFreeListenerCb: Got duration = %u (status %d)", longlong[1], meta_status);
	/**/
	
	//if (!longlong[1]) {//WORKAROUND????
		//total_ms = (rec_end_pts - rec_start_pts)/90;
		//COREDriverDebug("XLIndexPortRaspFreeListenerCb: WO calc duration = %u", total_ms);
	//}
	//else	{
	//	total_ms = longlong[1];
	//}
	PLE_TEST_UpdateRbPlaylistEnd(rec_end_pts, total_ms);
	watchout_flag = 0;

		
	//todo CLENAUP
	
}

/*===========================================================================*/
XULONG are_we_set(XULONG pts, XULONG *real_need_pts)
{
    XDEBUG_DEFINE_FUNC(are_we_set)
	PL_ID pl_id = ILLEGAL_PL_ID;
	SO_ENTRY first_entry ;
	PLE_TEST_GetGlobalHandle(&pl_id);
	XDEBUG_ASSERT(pl_id!=ILLEGAL_PL_ID);
	first_entry = *(PLO_GetFirstEntry(pl_id));	

	//todo assert
	//COREDriverDebug("are_we_set: pts = %u, looking for %u", pts, first_entry.out_pts.low);

	*real_need_pts = first_entry.out_pts.low;
	if (PTS_NOT_INITIALIZED_LOW==*real_need_pts)
	{
		return 0;
	}
	if ( pts>=*real_need_pts )
	{
		XDEBUG_HIGH_REPORT_2(0u, "are_we_set: we are!  pts = %u, looking for %u", pts, *real_need_pts);
		return ((pts-*real_need_pts)/90+1);
	}
	return 0;
}

/*===========================================================================*/
#ifdef DSS_PLATFORM // todo SUBSTITTUTION_MODES_SUPPORT
void DSM_SetMode(DSM_AD_INSERTION_MODE mode)
{
	XDEBUG_DEFINE_FUNC(DSM_SetMode)

	if((mode != DSM_SUBSTITUTION_MODE) &&
		(mode != DSM_NO_SUBSTITUTION_MODE) &&
		(mode != DSM_DTV_NO_TRICK_MODE) &&
		(mode != DSM_DTV_SKIP_MODE))
	{
		XDEBUG_ERROR_1(0u,"Invalid substitution mode = %d", mode);
		return;
	}

	g_substitution_mode = mode;
	return;;
}

/*===========================================================================
/ 
/===========================================================================*/
PUBFUNC DSM_AD_INSERTION_MODE DSM_GetMode(void)
{
	XDEBUG_DEFINE_FUNC(DSM_GetMode)

    return g_substitution_mode;
}
#endif
