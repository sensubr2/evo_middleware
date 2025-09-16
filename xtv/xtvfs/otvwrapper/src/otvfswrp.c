/*****************************************************************************\
   Copyright (c) Cisco Systems, Inc. 2014- 
  P R O P R I E T A R Y & C O N F I D E N T I A L
  The copyright of this code and related documentation together with
  any other associated intellectual property rights are vested in
  Cisco and may not be used except in accordance with the terms
  of the licence that you have entered into with Cisco.
  Use of this material without an express licence from Cisco
  shall be an infringement of copyright and any other intellectual
  property rights that may be incorporated with this material.
  ===========================================================================
    FILENAME:	otvfswrp.c
	PURPOSE:	Provide a wrapper to the XTVFS for OTV file driver.
	AUTHOR: 	AL, Szak
	Date:		7/29/04

Notes :
At this time and until stated otherwise following constraints
will apply (10-MAY-2000):

1.  There can be a maximum of 254 files or directories or mixture
	of both in total.

2.	There can be a maximum of one level of directory off the
	the root. i.e. No directory other than the root can have a
	subdirectory.

3. 	The design is based on the premise that all OTV File System
	library calls are blocking. So, all related calls in this
	module will be run in sequence. If this changes then results
	may become unpredicatable.

\****************************************************************/


/****************************************************************/
/*                      INCLUDE FILES                           */
/****************************************************************/
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "xtvdisk.h"
#include "opentvx.h"
#include "ofssync.h"
#include "xtvporting.h"
#include "meta_def.h"
#include "meta_srv.h"
#include "fsmap.h"
#include "otvwapi.h"
#include "ofw_common.h"
#include "xtvfs_xdebug.h"
/*****************************************************************************\
  \Definitions
\*****************************************************************************/

XDEBUG_DEFINE_FILE("otvfswrp.c",XFS)

/****************************************************************/
/*                      MACROS/DEFINES                          */
/****************************************************************/
extern const int g_XTVFS_PacketSize ;
extern const int g_StreamAllocationUnit;
extern const char *otvfswrap_ver_version_str;
extern const char *MdmOfwFacade_ver_version_str;

#define BIT_PER_BYTE (8)
#define BYTE_PER_KILO_BYTE (1024)

#define BIT_PER_KILO_BYTE (BIT_PER_BYTE*BYTE_PER_KILO_BYTE)

/* 20/9/07 Danny: There is a known bug that can cause the size of the file to be twice as needed. It does not interrupt regular operation
   So, only if size is lower than needed then abort, else it is probably OK due to known bug
   When bug fix, need to omit the corrective code */
#define KNOWN_SIZE_BUG 1  /* to be ommited when bug will be fixed */


/* I am not ready to get rid of butes in XTVFSAPI.h yet SZ */
/* #define XTVFS_DEFINE_BYTE */
#include "xtvfs.h"

#define ASSERT( a ) assert(a)
/* #define ASSERT( a ) */

#define MAX_TABLE_SIZE		1024
#define NODE_TABLE_SIZE		(MAX_TABLE_SIZE * sizeof(MMAC_NODE))
#define TABLE_NAME			"OTVERT.MAP"
#define BACKUP_TABLE_NAME 	"OTVERT2.MAP"

#define FS_NAME				"FS_PROTO"
#define DISK_NAME			"DISK_0"

#define AVAILABLE_NODE		0xffff

#define DIRECTORY_STREAM_FLAG		(DIRECTORY_FLAG | STREAM_FLAG)

/* disk sector size */
#define DISK_SECTOR_SIZE	(512)

/* write requests */
#define WRITE_MAIN_FILE	(1)    /* Indicates that the main file should be updated (written to). */
#define WRITE_BACK_FILE	(2)    /* Indicates that the backup file should be updated (written to). */
#define WRITE_BOTH_FILES	(WRITE_BACK_FILE | WRITE_MAIN_FILE)

/* Minimum time out for OTV wrapper init ( time limitation for InitialiseFsMap function) */
#define OTVW_MIN_TO      3 /* Sec */

/****************************************************************/
/*                      MODULE CONFIGURATION                    */
/****************************************************************/

/****************************************************************/
/*                          CONSTANTS                           */
/****************************************************************/

/* OTVW states in text (used for debug mainly) */
static const char s_StateName_Undef[]   = "UNDEF !!!!!";
static const char s_StateName_Working[] = "WORKING";
static const char s_StateName_INI[]     = "INIT_NOT_INITIALISED";
static const char s_StateName_IIP[]     = "INIT_IN_PROCESS";
static const char s_StateName_IF[]      = "INIT_FAILED";
static const char s_StateName_ITO[]     = "INIT_TIMED_OUT";
static const char s_StateName_SIP[]     = "SHUTDOWN_IN_PROCESS";
static const char s_StateName_FE[]      = "FATAL_ERROR";
static const char s_StateName_MC[]      = "MAX_COUNT !!!!!";
static const char s_StateName_ERROR[]   = "Unknown state or Internal error !!!!!";

/****************************************************************/
/*                          VARIABLES                           */
/****************************************************************/

/* semaphore for table protection */
static void * tableSem = (void *)-1;

file_sys			otvFileSystem;	/* used to register functions with otv */
static char			s_NodeTableBuffer[NODE_TABLE_SIZE + 511];
static MMAC_NODE	*nodeTable = 0; /* [MAX_TABLE_SIZE];  our 'node' list */
static int			s_RootTable[MAX_TABLE_SIZE];

/* Define a chunk size that is still dividable by 512 and record size.
     Currently MMAC_NODE size is 84, so the number below is 10752 */
#define SELECTED_CHUNK_SIZE (sizeof(MMAC_NODE) * 128)

#ifdef DUAL_TV
/* for slave init this param is required */
static ot_fnode		s_root_fnode = (ot_fnode)(-1);
#define DD_STATIC
#else  /* DUAL_TV */
#define DD_STATIC		static
#endif

/* Indication if XDAT mode or not */
static XBOOL s_isXDAT = XFALSE;

static ot_fnode file_sys_id;

static OTVW_STATE s_OtvwState = OTVW_STATE_INIT_NOT_INITIALISED;
static unsigned long s_OTVW_Init_Duration = 0; /* mSec */
static unsigned long s_TO_EndTime = 0, s_TO_StartTime = 0;

/****************************************************************/
/*                      FORWARD DECLARATIONS                    */
/****************************************************************/

DD_STATIC size_t otv_file_sys_info(ot_fnode file,
								enum file_sys_info code,
								size_t length,
								void *buffer);

DD_STATIC int otv_file_set_data_length(ot_fnode address, u_int64* data_length);
DD_STATIC ot_fnode otv_directory_get_parent(ot_fnode dir_node);
DD_STATIC size_t otv_directory_get_size(ot_fnode dir_node);
DD_STATIC size_t otv_directory_free_entry(ot_fnode dir_node,
									   size_t entry_number);

DD_STATIC int otv_file_read_attr(ot_fnode file_node,
							  ot_file_attr *attr);

DD_STATIC int otv_file_get_data_length(ot_fnode address,
									u_int64 *data_length);
DD_STATIC size_t otv_file_read_data(ot_fnode address,
								 u_int64 *offset,
								 size_t	length,
								 voidF buffer);

DD_STATIC size_t otv_file_write_data(ot_fnode address,
								  u_int64 *offset,
								  size_t length,
								  voidF buffer);

DD_STATIC void	otv_file_sync_data(ot_fnode address);
DD_STATIC int otv_file_sys_garbage_collect(void *private_data,
										int	level);

DD_STATIC int otv_file_get_duration(ot_fnode address);


static long GetTableEntry(ot_fnode fnode, MMAC_NODE *node);
static long AllocateFileEntry(ot_fnode parent, ssize_t *slot);
static void WriteTableToDisk(void);
static unsigned long DelTree(ot_fnode dir_node);
static int find_dir_entry (ot_fnode dir_node,
						   size_t   entry_number);


int OtvRecoverFiles(void);
int OtvCloseFile(void);
static int OtvOpenFile(void);
static int OtvReadFile(int required_length, int b_back_just_created);
static int OtvWriteFile(xtvfsFile handle, int required_length);
static int OtvOpenOneFile(char *filename, xtvfsFile *pHandle);
static int OtvTryFixFiles(void);
static int OtvTryFixChunkSectorbySector(XULONG offset, int chunk_size);
static int OtvReadPortionAndTryFix(XULONG offsetInFile, int size);
static int OtvProcessFiles(void);
static void OtvwSetState(OTVW_STATE state);
static void OtvwSetInitTimeout (int enable_TO);
static int OtvwTimeIsOver(void);
static void SetOtvwInitDuration (unsigned long duration);


/* #define MAX_RB_COUNT 4 */
#define MAX_RB_COUNT 7

typedef struct rb
{
	ot_fnode	Fnode;
	xtvfsFile	Handle;
}
RB;



#define ROOT 1

static xtvfsFile s_TableHandle = (xtvfsFile)INVALID_HANDLE;
static xtvfsFile s_TableBackupHandle = (xtvfsFile)INVALID_HANDLE;
/****************************************************************/
/*                          FUNCTIONS                           */
/****************************************************************/
#ifdef DUAL_TV
/* this parameter is required for slave init */
ot_fnode otv_get_root(void)
{
	return s_root_fnode;
}
#endif	/* DUAL_TV */

int OfwMyNode(ot_fnode node)
{
	int my_node = (int)NODE(node);
	if(my_node <= 1)
		my_node = ROOT;
	return my_node;
}

MMAC_NODE * OfwNodeGet(int i)
{
	return &nodeTable[i];
}

static void RootTableAdd(int n, int node)
{
	int i;
	for (i = nodeTable[1].fileCount - 1; i > n ; i--)
		s_RootTable[i] = s_RootTable[i-1];
	s_RootTable[n] = node;
}


/* Scan table, print table content, build rootTable and update file count if needed in table*/
void OtvFsDump(void)
{
	XDEBUG_DEFINE_FUNC(OtvFsDump) /* automatically added */ 
	int i, j ;
	size_t k = 0 ; 
	XDBG_Printf(" \n   i  |parent|  type  | expir | dir \\ name ");
	for(i = 2; i < MAX_TABLE_SIZE; i++) {
		if(nodeTable[i].fileType==AVAILABLE_NODE)
			continue;
		j = (int)OfwMyNode(nodeTable[i].parentNode);
		XDBG_Printf(" \n %4d | %4d | 0x%4x | 0x%x |",
					i, j, nodeTable[i].fileType, nodeTable[i].attrib.expiration_date);
		if(j >= MAX_TABLE_SIZE) {
			XDBG_Printf(" %s ", nodeTable[i].fileName);
			XDEBUG_WARNING_0(0u," Wrong parent node !!!");
			continue;
		}
		XDBG_Printf(" %s \\ %s | %d ", nodeTable[j].dirName, nodeTable[i].fileName);
		if(j <= 1) {
			RootTableAdd(k, i);
			k++;
		}
	}
	if(k != nodeTable[1].fileCount) {
		XDEBUG_ERROR_2(0u, "OtvFsDump: k = %u!= nodeTable[1].fileCount =%u, fixed !!!!!",
					k, nodeTable[1].fileCount);
		nodeTable[1].fileCount = k;
	}
	XDBG_Printf(" \n ");
}

static void RootTableDelete(int n)
{
	size_t i;
	XDBG_Printf(" SZ@NDS: RootTableDelete(%d) - %d, rest %d \n", n, s_RootTable[n], nodeTable[1].fileCount-1);
	for (i = (size_t) n; (i + 1) < nodeTable[1].fileCount; i++)
		s_RootTable[i] = s_RootTable[i+1];
	s_RootTable[nodeTable[1].fileCount-1] = 0;
}

static int CalcDirIndex(int root, int node)
{
	int index, i;
	assert(node < MAX_TABLE_SIZE);
	/*	assert(NODE(nodeTable[root].parentNode) == root); */
	for(index = 0, i = 2; i <= node; i++) {
		if(nodeTable[i].fileType == AVAILABLE_NODE)
			continue;
		if(OfwMyNode(nodeTable[i].parentNode) == root)
			index++;
	}
	return index - 1;
}

static int FindInRoot(int root, int node)
{
	int n;
	root = OfwMyNode(root);
	assert(root == ROOT);
	n = CalcDirIndex(root, node);
	return n;
}


static int RootTableDeleteNode(int root, int node)
{
	int n;
	n = FindInRoot(root, node);
	if(n >= 0) {
		assert(s_RootTable[n] == node);
		RootTableDelete(n);
	}
	return n >= 0;
}

static void RootTableAddNode(int root, int node)
{
	int n;
	n = FindInRoot(root, node);
	assert(n >= 0);
	RootTableAdd(n, node);
}

static void DeleteDir(int i, int j, char* path)
{
	int res;
	XDBG_Printf("\n SZ@NDS:  i   |parent|  type  | attr | dir \\ name");
	XDBG_Printf("\n SZ@NDS: %4d | %4d | 0x%4x | 0x%x |",
				i, j, nodeTable[i].fileType, nodeTable[i].attrib);
	XDBG_Printf(" %s is not on disk, clear from table", path);
	res = RootTableDeleteNode(j, i);
	nodeTable[i].fileType=AVAILABLE_NODE;
	if(res) {
		assert(nodeTable[1].fileCount > 0);
		if(nodeTable[1].fileCount > 0){
			nodeTable[1].fileCount--;
		}
	}
}

/*
	Checks existent of OTV files on disk, if not - delete it from OTV table
	Return: 1 - OK
			0 - Table was changed
*/
int OtvFsCheck(void)
{
	XDEBUG_DEFINE_FUNC(OtvFsCheck) /* automatically added */ 
	int				i, j, len, lendir;
	char			path[30];
	XTVFSSTATUS		stat, stat1;
	XTVFSFileStatus info;
	int				res = 1;
	unsigned int	root_children = 0;
	xtvfsStatusObject statobj;

	for(i = 2; i < MAX_TABLE_SIZE; i++) {
		if(nodeTable[i].fileType==AVAILABLE_NODE)
			continue;
		j = (int)OfwMyNode(nodeTable[i].parentNode);
		if(j >= MAX_TABLE_SIZE) {
			XDBG_Printf(" %s ", nodeTable[i].fileName);
			XDEBUG_WARNING_0(0u," !!!Wrong parent node - deleted!!!");
			nodeTable[i].fileType=AVAILABLE_NODE;
			assert(nodeTable[1].fileCount > 0);
			if(nodeTable[1].fileCount > 0){
				nodeTable[1].fileCount--;
			}
			continue;
		} else if (j <= 1) {
			root_children++;
		}
		strcpy(path,nodeTable[j].dirName);
		strcat(path,"\\");
		strcat(path,nodeTable[i].fileName);
		lendir = strlen(path);
		stat = XTVFS_stat(path, &info);
		if(stat) {
			root_children--;
			DeleteDir(i, j, path);
			res = 0;
		} else {
			strcat(path,"\\");
			strcat(path,nodeTable[i].fileName);
			len = strlen(path);
			strcat(path,".STR");
			/*		stat = XTVFS_stat(path, &info); */
			stat = XTVFS_GFirst(&statobj, path);
			strcpy(&path[len + 1], "EXT");
			stat1 = XTVFS_stat(path, &info);
			if(stat1){ path[len + 3] = 'N';
				stat1 = XTVFS_stat(path, &info); 
			} 
			if(stat1) {
				if(stat) {
					path[lendir] = 0;
					DeleteDir(i, j, path);
					root_children--;
				} else
					RestoreExt(path);
			} else {
				XTVFS_GDone(&statobj);
				if(stat) {
					DeleteDir(i, j, path);		/* better to restore Str, but error is improbable */
					root_children--;
				}
			}
		}
	}
	if(root_children != nodeTable[1].fileCount) {
		XDEBUG_ERROR_2(0u, "SZ@NDS OtvFsCheck:nodeTable[1].fileCount = %u != root_children = %u, Fixed !!!!!",
					nodeTable[1].fileCount, root_children);
		nodeTable[1].fileCount = root_children;
	}
	XDBG_Printf(" \n ");
	return res;
}
/*
	check that all directories on disk exist in OTV table,
	delete from disk non-existent in table
	(we suggest, that OpenTV is THE ONLY source of directories on disk)
*/

static int FsOtvEnum(char *path,xtvfsStatusObject *pstat)
{
	int	i;

	for(i = 2; i < MAX_TABLE_SIZE; i++) {
		if(nodeTable[i].fileType==AVAILABLE_NODE)
			continue;
		if(!strcmp(pstat->lfname, nodeTable[i].fileName))
			return XTVFS_SUCCEED;				/* found */
	}
	XDBG_Printf("\n SZ@NDS: %s is not in table, clear from disk", path);
	pc_deltree(path, ILLEGAL_CONTEXT);
	return XTVFS_SUCCEED;
}

int FsOtvCheck(void)
{
	int				res = 1;

	XTVFS_Enumerate("\\", XTVFS_MATCH_DIR, "*",0,FsOtvEnum);
	XDBG_Printf(" \n ");


	return res;
}

unsigned long OtvWrapSemInit(void)
{
	unsigned long stat;
	XDEBUG_DEFINE_FUNC(OtvWrapSemInit);
	if(tableSem != (void *)-1)
		return 0;
	stat = X_NDS_OS_CreateSemaphore(&tableSem,1);
	XERR_GO(X_NDS_OS_STATUS_OK == stat);
XDEBUG_EXIT_POINT
	return stat;
}


static void OtvShutdown(char* drive, XTVFS_EVENT event)
{
	ARGSUSED_PVOID((PFVOID) drive) ; 
	ARGSUSED_PVOID((PFVOID) event) ; 
	OtvwSetState (OTVW_STATE_SHUTDOWN_IN_PROCESS);
	OtvCloseFile();
	OtvwSetState (OTVW_STATE_INIT_NOT_INITIALISED);
}
/******************************************************************/
int InitialiseFsMap(int file_id)
/*
* Inputs : file_id  - File identifiyer
* Outputs :	none
* Return Codes : 0 success
*				 -1 error
* Description : Initialises internal structures, creates and initialise
*				table and disk backup of table.
*    	The implementation following this gudelines:
*	1. If main file is OK, it is written to backup file. The motivation is as follows:
*			    a. Make sure that both are the same, instead of reading and compare
*			    b. Referesh the backup file
*	2. If there is bad sector in main file, it is recovered from backup file is possiable.
*	    Then main file is read again and data is written back to the backup file
*****************************************************************/
{
	XDEBUG_DEFINE_FUNC(InitialiseFsMap) /* automatically added */ 
	int err = -1;    /* used to hold function error status, init to error value  */
	int retval;  /* used to check return value from called functions */
	unsigned long retval_long ; 

	/*	xtvfsFile id; */
	/*  XTVFSSpaceInfo diskInfo; */
	int i;
	unsigned long start_time, end_time;

#ifdef DEBUG
	XDBG_Printf(" SZ@NDS  InitialiseFsMap START, file_id = %d \n", file_id);
#endif

	OtvwSetState (OTVW_STATE_INIT_IN_PROCESS);
	/* Start OTV wrapper timeout to the time left */
	OtvwSetInitTimeout(1);

	/* Take time to measure the init duration */
	start_time = X_NDS_OS_Get_Time_In_Ticks();

	/* init XDAT status to fail. Will be updated to pass if success */
	XDAT_LOG_SetTestResult (E_XDAT_TEST_XTVFS_OTVERT_MAP, XDAT_STATUS_FAIL,0);
	XTVFS_Report_XDAT(E_XDAT_TEST_XTVFS_OTVERT_MAP, E_XDAT_LOG_LEVEL_TRACE ," Started");

	/* Check if XDAT mode and store indication */
	XDAT_ENGINE_IsTestRelevant(E_XDAT_TEST_XTVFS_OTVERT_MAP, &s_isXDAT);

	nodeTable = (MMAC_NODE*)XtvfsAlignBuffer(0,s_NodeTableBuffer);

	retval_long = OtvWrapSemInit();
	XERR_GO(!retval_long);  		/* can not initialize semaphor */

	/* does the disk file for the table exist */
	X_NDS_OS_RequestSemaphore(tableSem);    /* lock it */
	/*-----------------9/4/00 11:05AM-------------------
	 * Save file_id        SZ
	 * --------------------------------------------------*/
	file_sys_id = (ot_fnode) file_id;

	XDBG_Printf(" SZ@NDS  InitialiseFsMap version ");
	XDBG_Printf(" %s \n", otvfswrap_ver_version_str);
	XDBG_Printf(" \n");
	XDBG_Printf(" %s \n", MdmOfwFacade_ver_version_str);

	/* open, read (and write if need) table files */
	err = OtvProcessFiles();
	X_NDS_OS_ReleaseSemaphore(tableSem);
	if (err == -1) {
		retval = OtvCloseFile();
		if (retval == -1) {
			XDEBUG_ERROR_0(0u," XTVFS:  InitialiseFsMap: Error while closing files !!!!!");
			XTVFS_Report_XDAT(E_XDAT_TEST_XTVFS_OTVERT_MAP, E_XDAT_LOG_LEVEL_WARN ," Error while closing files !!!!!");
		}
	}
	XTVFS_ObserverRegister("A:", XTVFS_EVENT_UMOUNT, OtvShutdown, &i);
XDEBUG_EXIT_POINT
	/* Update OTV Wrapper state */
	if( OTVW_STATE_INIT_TIMED_OUT != s_OtvwState ){
		OtvwSetState((0 == err) ? OTVW_STATE_WORKING : OTVW_STATE_INIT_FAILED);
	}
	/* Take time, and add it to the total XTVFS init duration */
	end_time = X_NDS_OS_Get_Time_In_Ticks();
	SetOtvwInitDuration ( (end_time-start_time) * 1000 / X_NDS_OS_Time_Tick_Per_Sec() );
	return err;
}


/*****************************************************************
*
* Function Name   ert_fs_map_init
*
*
* Inputs :
*		pathname - mount point, used in o_file_sys_mount
*
*
* Outputs :
*			none
*
* Return Codes :
*
*			 0 on success
*			-1 on error
*
*
* Description : Fills in the function table so it is ready to be
*				registered with otv.
*
* Precondition: InitialiseFsMap was succesfully called.
*
* Possible problem: platform with wrong order of functions call.
*
*****************************************************************/
int ert_fs_map_init(char* pathname)
{
	XDEBUG_DEFINE_FUNC(ert_fs_map_init) /* automatically added */ 
	ot_fnode		root_fnode;
	ot_file_attr*	root_attr;
	int				ret = 0;
	if( OTVW_STATE_WORKING != s_OtvwState ){
		XDEBUG_ERROR_1(0u, "@NDS ert_fs_map_init failed: s_OtvwState = %s != OTVW_STATE_WORKING!!!!!",
					OTVW_GetStateName(s_OtvwState));
		return -1;
	}
	otvFileSystem.file_sys_info				= otv_file_sys_info;
	otvFileSystem.directory_get_parent		= otv_directory_get_parent;
	otvFileSystem.directory_get_size		= otv_directory_get_size;
	otvFileSystem.directory_alloc_entry		= OfwDirectoryAllocEntry;
	otvFileSystem.directory_free_entry		= otv_directory_free_entry;
	otvFileSystem.directory_read_entry		= OfwDirectoryReadEntry;
	otvFileSystem.directory_write_entry		= OfwDirectoryWriteEntry;
	otvFileSystem.file_alloc_attr			= OfwFileAllocAttr;
	otvFileSystem.file_free_attr			= OfwFileFreeAttr;
	otvFileSystem.file_read_attr			= otv_file_read_attr;
	otvFileSystem.file_write_attr			= OfwFileWriteAttr;
	otvFileSystem.file_get_data_length		= otv_file_get_data_length;
	otvFileSystem.file_set_data_length		= otv_file_set_data_length;
	otvFileSystem.file_read_data			= otv_file_read_data;
	otvFileSystem.file_write_data			= otv_file_write_data;
	otvFileSystem.file_sync_data			= otv_file_sync_data;
	otvFileSystem.file_sys_garbage_collect	= otv_file_sys_garbage_collect;
	otvFileSystem.file_get_duration			= otv_file_get_duration;
	otvFileSystem.file_chop					= OfwFileChop;
	otvFileSystem.file_chop_and_save		= OfwFileChopSave;
	/* pass null pointer  - conf call with OTV 8may00 */
	otvFileSystem.private_data				= (void*)NULL;

	MAKE_FILE_NODE( root_fnode, file_sys_id, 1 );

	/* otvFileSystem.mount_point */
	memcpy(&otvFileSystem.mount_point, &root_fnode, sizeof(ot_fnode));

#ifdef DUAL_TV
	/* for slave init process */
	memcpy(&s_root_fnode, &root_fnode, sizeof(ot_fnode));
#endif

	/* root node's attributes */
	root_attr = &nodeTable[1].attrib;


	/* root_attr points to the attributes field of the root node,
	   this function sets those values according to OpenTv requirments.*/
	o_file_sys_root_attr_init(root_attr);/* should be executed at all platforms, except slave instance */

	/* mount it */
	ret = o_file_sys_mount(pathname,
						   root_fnode,    /* the root file node */
						   &otvFileSystem);	/* pointer to file system function table */
	if(ret != 0) {
		XDEBUG_ERROR_1(0u,"SZ@NDS ert_fs_map_init: failed to mount. ret = 0x%x!!!!!", ret);
	}
	return ret;
}

/****************************************************************/
/*                        PRIVATE  FUNCTIONS                    */
/****************************************************************/
/*-----------------6/16/2001 11:07AM----------------
 * find  entry_number  entry in directory dir_node
 * --------------------------------------------------*/
static int find_dir_entry (ot_fnode dir_node,
						   size_t   entry_number) {
	int dir_index;
	int index, ret = 0;
	size_t entry = entry_number;
	XDEBUG_DEFINE_FUNC(find_dir_entry);

	/* note entry number is same as fnode in our flat world */
	dir_index =  OfwMyNode(dir_node);

	XERR_GO(dir_index < MAX_TABLE_SIZE);

	for (index = 2; index < MAX_TABLE_SIZE; index++) {
		if ((index != dir_index)                            &&
				(nodeTable [index].fileType != AVAILABLE_NODE)) {
			if (OfwMyNode(nodeTable [index].parentNode) == dir_index) {
				if (entry_number == 0) {
					break;
				}

				entry_number--;
			}
		}
	}

	XERR_GO(index < MAX_TABLE_SIZE);
	XERR_AB(index == s_RootTable[entry]);

	ret = index;
	XDEBUG_EXIT_POINT
	return (ret);
}
/*****************************************************************
*
* Function Name : otv_file_sys_info
*
*
* Inputs :
*			ot_fnode - the file identifier
*			code	 - the action to perform
*			length	 - the maximum amount of data to return
*
* Outputs :
*			buffer	 - the buffer in which to place the returned data
*
*
* Return Codes :
*			size_t   - 0 for error
*					 - !=0 for the size of data returned
*
 * SZ:
 * For  code = FILE_SYSTEM_TOTAL_STORAGE and FILE_SYSTEM_FREE_STORAGE
 * returned data is function return value.
 * buffer will not be changed
 *
* Description : Returns information about the file system based on the
*				code supplied
*
*****************************************************************/
DD_STATIC size_t  otv_file_sys_info( ot_fnode 	file,
								  enum 		file_sys_info code,
								  size_t 	length,
								  void 		*buffer
								) {
	unsigned long index;
	XTVFSSpaceInfo diskInfo;
	long  high;
	unsigned long low;
	long *pLong;
	/*	size_t len;					*/
	size_t amount;

	amount = 0;
	/* this is not used as there is only the one file system at present */
	/*	index = NODE(file) & 0xff; */
	index = OfwMyNode(file) ;
#ifdef DEBUG

	XDBG_Printf(" SZ@NDS  otv_file_sys_info started: index = %d, code = %d \n", index, code);

#endif

	if(index >= MAX_TABLE_SIZE) {
#ifdef DEBUG
		XDBG_Printf(" SZ@NDS  otv_file_sys_info warning: index = %d >= MAX_TABLE_SIZE\n", index);
#endif
		/*            return 0;  */
	}


	switch(code) {
	case FILE_SYSTEM_NAME:
		if((buffer != NULL) && (length > 0)) {
			strncpy(buffer,FS_NAME,length);
		}
		break;

	case PHYSICAL_DISK_NAME:
		if((buffer != NULL) && (length > 0)) {
			strncpy(buffer,DISK_NAME,length);
		}
		break;

	case FILE_SYSTEM_TOTAL_STORAGE:
		XTVFS_DiskFreeSpace("a:", &diskInfo);
		XI64GetLong(&diskInfo.disktotalspace, &high, &low);
		amount = (size_t)(high? 0xFFFFFFFF : low);
		break;
	case FILE_SYSTEM_FREE_STORAGE:
		XTVFS_DiskFreeSpace("a:", &diskInfo);
		XI64GetLong(&diskInfo.diskfreespace, &high, &low);
		amount = (size_t)(high? 0xFFFFFFFF : low);
		break;
	case FILE_SYSTEM_TOTAL_STORAGE_64:
		XTVFS_DiskFreeSpace("a:", &diskInfo);
		XI64GetLong(&diskInfo.disktotalspace, &high, &low);
		pLong=buffer;
		pLong[0]=high;
		pLong[1]=low;

		amount = 1;  /* Success code */
		break;
	case FILE_SYSTEM_FREE_STORAGE_64:
		XTVFS_DiskFreeSpace("a:", &diskInfo);
		XI64GetLong(&diskInfo.diskfreespace, &high, &low);
		pLong=buffer;
		pLong[0]=high;
		pLong[1]=low;
		amount = 1;  /* Success code */
		break;

	case FILE_SYSTEM_MINIMAL_GARBAGE_AMOUNT:
		/* not especially relevant at the moment */
		amount = 0;
		break;

	case FILE_SYSTEM_MAXIMAL_GARBAGE_AMOUNT:
		/* not especially relevant at the moment */
		amount = 0;
		break;

	case FILE_ALLOCATION_MODE:
		break;

	case FILE_MINI_ALLOC_SIZE:
		/* sector size ? */
		/* make a #define later, if it isn't already */
		amount = DISK_SECTOR_SIZE;
		break;

	case DISK_TYPE:
		amount = RAM; /* actually it should be HARD but not yet defined */
		break;

	case DISK_ACCESS_TYPE:
		amount = SECTOR;
		break;

	case DISK_STORAGE_TYPE:
		amount = PERMANENT;
		break;

	case FILE_SYSTEM_TYPE:
		amount = REGULAR_N_STREAM_FILE_SYSTEM;
		break;

	default:
		/* error condition */
#ifdef DEBUG

		XDBG_Printf(" SZ@NDS  otv_file_sys_info failed - returend defualt value\n");
#endif

		memset(buffer, 0, length);
		amount = 0;
		break;
	}

#ifdef DEBUG
	XDBG_Printf(" SZ@NDS  otv_file_sys_info returend %d\n", amount);
#endif

	return amount;
}


/*****************************************************************
*
* Function Name :  otv_file_set_data_length
*
*
* Inputs :
*		 ot_fnode address 		- file ident
*		 u_int64* data_length	- pointer to 64 bit storage for length
*
* Outputs :
*		  u_int64* data_length	- pointer to 64 bit storage for length
*									  updated by call
*
* Return Codes :
*			   int 0 for success
*				  -1 for error
*
* Description : Extend the length of a file. Note that a value of 0 can
*				be called to delete a file.
*
*****************************************************************/
DD_STATIC int otv_file_set_data_length(ot_fnode address, u_int64* data_length) {
	long index;
	MMAC_NODE *node;
	MMAC_NODE *parentNode;
	XTVFSSpaceInfo diskInfo;
	int err = 0;
	XTVFSSTATUS mmac_err;
	xtvfsFile id;
	char path[240];
	long  high;
	unsigned long low;

	/*    index = NODE(address) & 0xff;   */
#ifdef DEBUG

	XDBG_Printf(" SZ@NDS  otv_file_set_data_length address = 0x%x data_length = (%s)\n", address, XI64ToChar((XI64 *)data_length));
#endif

	index = OfwMyNode(address);
	if(index >= MAX_TABLE_SIZE) {
#ifdef DEBUG
		XDBG_Printf(" SZ@NDS  otv_file_set_data_length failed: index = %d >= MAX_TABLE_SIZE\n", index);
#endif

		return -1;
	}
	node = &nodeTable[index];

#ifdef DEBUG

	XDBG_Printf("\n SZ@NDS: otv_file_set_data_length" );
	if(node->dirName && node->fileName)
		XDBG_Printf(" %s / %s \n", node->dirName, node->fileName);
#endif

	if(node->fileType == AVAILABLE_NODE) {
#ifdef DEBUG
		XDBG_Printf("\n SZ@NDS: otv_file_set_data_length : illegal node" );
#endif

		return 0;
	}
	X_NDS_OS_RequestSemaphore(tableSem);

	/* make a data_length of zero a special case */
	if((data_length->low == 0) && (data_length->high == 0)) {
		/* Find parent to get name of subdirectory */
		/*       index = (NODE(node->parentNode)) & 0xff; */
		index = (OfwMyNode(node->parentNode)) ;
		if(index >= MAX_TABLE_SIZE) {
#ifdef DEBUG
			XDBG_Printf(" SZ@NDS  otv_file_set_data_length to 0: failed: index = %d >= MAX_TABLE_SIZE\n", index);
#endif

			X_NDS_OS_ReleaseSemaphore(tableSem);
			return -1;
		}
		parentNode = &nodeTable[index];
		/*DIRECTORY ASSUMED ! - but ok since ->DirName=="" if off the root */
		/* get the path for the node */
		stringCopyWithSize(path,parentNode->dirName, OTV_MAX_FILE_NAME_LENGTH);
		strcat(path,"\\");
		strncat(path,node->fileName, OTV_MAX_FILE_NAME_LENGTH);

		mmac_err = XFS_Open(path,XFS_MODE_WR_ONLY | XFS_MODE_TRUNCATE,0,&id);
		if(mmac_err == XTVFS_SUCCEED) {
			/* by closing now we have a file of 0 length. */
			XTVFS_Close(id);
			/* update our record */
			node->dataFileSize.high = 0;
			node->dataFileSize.low  = 0;
		} else {
#ifdef DEBUG
			XDBG_Printf(" SZ@NDS  otv_file_set_data_length failed - XFS_Open failed\n");
#endif

		}
	} else {

		/* since otv will only allocate space as required, we can store this */
		/* for later interrogation and rely on the 'real' file system to extend */
		/* the file as necessary when the real write takes place - probably should */
		/* check space on drive first */

		XTVFS_DiskFreeSpace("a:", &diskInfo);
		XI64GetLong(&diskInfo.diskfreespace, &high, &low);
		if((unsigned long)high > data_length->high) {/* space available */
			node->dataFileSize.high = data_length->high;
			node->dataFileSize.low  = data_length->low;
			/* don't update the return value as success */
			/* force table update */
			WriteTableToDisk();
		} else if((unsigned long)high == data_length->high) {
			/* hi word the same so test low word */
			if(low > data_length->low) {		/* ok, enough room */
				/* Increment the data not just write */
				node->dataFileSize.high += data_length->high;
				node->dataFileSize.low  += data_length->low;
				/* don't update the return value as success */
				/* force table update */
				WriteTableToDisk();
			} else {				/* no room */
				err = -1;
#ifdef DEBUG

				XDBG_Printf(" SZ@NDS  otv_file_set_data_length failed - no room 1\n");
#endif
				/* update the return value as fail */
				data_length->high = 0;
				data_length->low = 0;
			}
		} else {			/* no room */
#ifdef DEBUG

			XDBG_Printf(" SZ@NDS  otv_file_set_data_length failed - no room 2\n");
#endif

			err = -1;
			/* update the return value as fail */
			data_length->high = 0;
			data_length->low = 0;
		}
		/* ffr  08-17-2000  Don't forget to release the semaphore. */
	}

	X_NDS_OS_ReleaseSemaphore(tableSem);

#ifdef DEBUG

	XDBG_Printf(" SZ@NDS  otv_file_set_data_length returned %d\n", err);
#endif

	return err;
}


/*****************************************************************
*
* Function Name : otv_directory_get_parent
*
*
* Inputs :
*			ot_fnode - the directory identifier for which the parent will
*					   be found
*
* Outputs :
*			none
*
* Return Codes :
*
*			ot_fnode - the parent identifier.
*					   ILLEGAL_NODE if invalid input
*
* Description : : Returns the parent of the input identifier. i.e. returns the
*				otv file node of the parent.
*				Note, this is one of the items maintained in our table.
*
*****************************************************************/
DD_STATIC ot_fnode otv_directory_get_parent(ot_fnode dir_node) {
	MMAC_NODE node;
	long err;
	unsigned int ui_parent ; 
	ot_fnode parent;

	X_NDS_OS_RequestSemaphore(tableSem);

	err = GetTableEntry(dir_node, &node);
	/* ffr / Soheyl  08-16-2000  Don't return the same node again */
	if ((err == 0)                     &&
			(dir_node != node.parentNode)) {
		/* success */
		MAKE_FILE_NODE(ui_parent, (unsigned int)(file_sys_id),OfwMyNode(node.parentNode));
		parent = (ot_fnode) ui_parent ; 
#ifdef DEBUG

		XDBG_Printf("\n SZ@NDS  otv_directory_get_parent succeed:");
		if(node.dirName)
			XDBG_Printf("  %s\n", node.dirName);
#endif

	} else {
		/* error */
#ifdef DEBUG

		XDBG_Printf(" SZ@NDS  otv_directory_get_parent failed - ILLEGAL_NODE\n");
#endif

		MAKE_FILE_NODE(parent,file_sys_id,ILLEGAL_NODE);
	}

	X_NDS_OS_ReleaseSemaphore(tableSem);
	return parent;
}



/*****************************************************************
*
* Function Name : otv_directory_get_size
*
*
* Inputs : dir_node - the directory identifier
*
* Outputs :
*		   None
*
* Return Codes :
*				The number of entries in the directory ( >=0 )
*				NOTE : 0 also signifies an error ?
*
* Description : Returns the number of entries in the specified directory
*
*****************************************************************/
DD_STATIC size_t otv_directory_get_size(ot_fnode dir_node) {
	long err;
	MMAC_NODE node;
	size_t size;

	X_NDS_OS_RequestSemaphore(tableSem);

	err = GetTableEntry(dir_node, &node);
	if(err == 0) {
		size = node.fileCount;
	} else {
		size = 0;
	}
	X_NDS_OS_ReleaseSemaphore(tableSem);
#ifdef DEBUG

	XDBG_Printf("\n SZ@NDS  otv_directory_get_size  %d", size);
	if(node.dirName)
		XDBG_Printf(" : %s \n", node.dirName);
#endif

	return size;
}



/*****************************************************************
*
* Function Name : OfwDirectoryAllocEntry
*
*
* Inputs :
*			dir_node - ident of the dirctory to which the entry is to
*					   be added.
*
* Outputs :
*			None
*
* Return Codes
*		   ssize_t - offset of entry into the file descriptor array (in slots).
*					 -1 on error.
*
* Description : Adds a new entry (file) to a directory.
*
*****************************************************************/
ssize_t OfwDirectoryAllocEntry(ot_fnode dir_node) {
	long err;
	ssize_t slot;

	/* make thread safe */
	X_NDS_OS_RequestSemaphore(tableSem);

	err = AllocateFileEntry(dir_node, &slot);
	if(err != 0) {
		/* error */
#ifdef DEBUG

		XDBG_Printf(" SZ@NDS  OfwDirectoryAllocEntry failed\n");
#endif

		slot = -1;
	}
#ifdef DEBUG
	XDBG_Printf(" SZ@NDS  OfwDirectoryAllocEntry succeed\n");
#endif

	/* allow acess again */
	X_NDS_OS_ReleaseSemaphore(tableSem);

	return slot;
}



/*****************************************************************
*
* Function Name : otv_directory_free_entry
*
*
* Inputs :
*			dir_node 	 - the directory identifier
*			entry_number - the entry number to free
*
* Outputs :
*			none
*
* Return Codes :
*
*			size_t - the number of entries remaining in the directory
*
* Description : remove a file from a directory also remove physically
*				from disk
*
*****************************************************************/
DD_STATIC size_t otv_directory_free_entry(ot_fnode dir_node,
									   size_t entry_number) {
	int index;
	/*	ot_fnode parent; */
	MMAC_NODE *parentNode ;
	size_t     entries ;
#ifdef DEBUG
    MMAC_NODE *node;
#endif

	index = (int)OfwMyNode(dir_node);
	/*    (index) &= 0xff; */
#ifdef DEBUG

	XDBG_Printf(" SZ@NDS  otv_directory_free_entry started: index = %d, entry_number = %d \n",
				index, entry_number);
#endif

	if(index >= MAX_TABLE_SIZE) {
#ifdef DEBUG
		XDBG_Printf(" SZ@NDS  otv_directory_free_entry failed: index = %d >= MAX_TABLE_SIZE\n", index);
#endif

		return 0;
	}
	parentNode = &nodeTable[index];
	entries = parentNode->fileCount;
	X_NDS_OS_RequestSemaphore(tableSem);

	/* note entry number is same as fnode in out flat world */
	/* ffr / Soheyl  08-17-2000  Search for the correct entry */
	index = find_dir_entry (dir_node, entry_number);
	if(index < 2) {
		XDBG_Printf(" SZ@NDS: otv_directory_free_entry: index = %d < 2", index);
	}

#ifdef DEBUG
	node = &nodeTable[index];
	XDBG_Printf(" SZ@NDS: otv_directory_free_entry, index = %d ", index);
	if(node->dirName && node->fileName)
		XDBG_Printf(" %s / %s\n ", node->dirName, node->fileName);
#endif

	X_NDS_OS_ReleaseSemaphore(tableSem);
#ifdef DEBUG
	XDBG_Printf(" SZ@NDS  otv_directory_free_entry: call OfwFileFreeAttr(%d) in place of OTV \n", index);
#endif

	OfwFileFreeAttr(index);
#ifdef DEBUG

	XDBG_Printf(" SZ@NDS  otv_directory_free_entry returned: %d \n", entries);
#endif

	return entries;
}

/*****************************************************************
*
* Function Name : OfwDirectoryReadEntry
*
*
* Inputs :
*			dir_none     - the ident for the directory
*			entry_number - the entry number within the directory
*			name         - the buffer to receive name
*
* Outputs :
*		   none
*
* Return Codes :
*
*				ot_fnode - the ident of the file
*
* Description : get a file name and node(file ident) from a directory
*
*****************************************************************/
ot_fnode OfwDirectoryReadEntry(ot_fnode dir_node,
		size_t entry_number,
		charF name) {
	int idx;
	unsigned int ui_fnode ; 
	ot_fnode fnode;

	MAKE_FILE_NODE(fnode,file_sys_id,ILLEGAL_NODE);

	X_NDS_OS_RequestSemaphore(tableSem);

	/* ffr / Soheyl  08-17-2000  Search for the correct entry */
	idx = find_dir_entry (dir_node, entry_number);
	if(idx) {
		/* ffr / Soheyl  08-16-2000  If name is a NULL then don't copy the name */
		if (name != NULL) {
			strncpy(name,nodeTable [idx].fileName, OTV_MAX_FILE_NAME_LENGTH);
		}

		/* make a file node to return */
		MAKE_FILE_NODE(ui_fnode, (unsigned int) file_sys_id,idx);
		fnode = (ot_fnode) ui_fnode ; 
	}
#ifdef XTVFS_FULL_DEBUG
	XDBG_Printf(" SZ@NDS  OfwDirectoryReadEntry  0x%x", fnode);
	if(name)
		XDBG_Printf("  %s ", name);
	XDBG_Printf("\n");
#endif

	X_NDS_OS_ReleaseSemaphore(tableSem);
	return fnode;
}

/*****************************************************************
*
* Function Name : OfwDirectoryWriteEntry
*
*
* Inputs :
*			dir_node - the directory ident
*			entry 	 - the slot within the directory
*			name	 - buffer containing the file name (15 bytes + '\0')
*			file_node- the ident to write
*
* Outputs :
*			none
*
* Return Codes :
*
*			int - returns -1 on error.
*
* Description : write a file name and ident (node) into a directory entry
*
*****************************************************************/
int OfwDirectoryWriteEntry(ot_fnode dir_node,
									 size_t entry_number,
									 charF name,
									 ot_fnode file_node) {
	/* for this model entry_number and file_node are inter-changable */
	/* also dir_node is not required as either of the previous two can */
	/* uniquely identify the file */

	int index, parent_index;
	MMAC_NODE *node;
	xtvfsFile id;
	XTVFSSTATUS mmac_err = XTVFS_SUCCEED;
    int err = 0;
	char path[160];
	MMAC_NODE *parentNode;

	X_NDS_OS_RequestSemaphore(tableSem);
	ARGSUSED_INT((int) entry_number) ; 
	index = OfwMyNode(file_node) ;
#ifdef DEBUG
	XDBG_Printf(" SZ@NDS  OfwDirectoryWriteEntry %s, index = %d : \n", name, index);
#endif

	if(index >= MAX_TABLE_SIZE) {
#ifdef DEBUG
		XDBG_Printf(" SZ@NDS  OfwDirectoryWriteEntry failed: index = %d >= MAX_TABLE_SIZE\n", index);
#endif

		X_NDS_OS_ReleaseSemaphore(tableSem);
		return -1;
	}
	/* point the bit of table we want */
	node = &nodeTable[index];

	/* write the file name and create the file on disk */
	strncpy(node->fileName, name, OTV_MAX_FILE_NAME_LENGTH);       /* copy name into table */


	/* ensure upper case due to file system feature - pg 04may00 */
	/* lower case file names can be passed to the file system but */
	/* they are written to disk in upper case. If the file is referenced */
	/* in lower case (ie open it at a later time) a file not found error */
	/* will result */

	/* Switch it OFF !!!
	FileNameToUpper(node->fileName);
	*/

	/* now create the file on disk */
	/* Check the directory name and create the file in the directory */
	/*  index = NODE(node->parentNode) & 0xff;  */
	parent_index = OfwMyNode(node->parentNode) ;
	if(parent_index >= MAX_TABLE_SIZE) {
#ifdef DEBUG
		XDBG_Printf(" SZ@NDS  OfwDirectoryWriteEntry failed: index(parentNode) = %d >= MAX_TABLE_SIZE\n", parent_index);
#endif

		X_NDS_OS_ReleaseSemaphore(tableSem);
		return -1;
	}
	assert(parent_index != index);
	parentNode = &nodeTable[parent_index];
	stringCopyWithSize(path,parentNode->dirName, OTV_MAX_FILE_NAME_LENGTH);
	strcat(path,"\\");
	strncat(path,node->fileName, OTV_MAX_FILE_NAME_LENGTH);
#ifdef DEBUG

	XDBG_Printf(" SZ@NDS  OfwDirectoryWriteEntry %s \n", path);
#endif

	/* check if it is a STREAM */
	if(node->fileType & (DIRECTORY_FLAG | STREAM_FLAG)) {
		mmac_err = XTVFS_MkDir(path);
		if(mmac_err) {
			XTVFSFileStatus info;
			mmac_err = XTVFS_stat(path,	&info);
			/* This case should be handled somehow*/
		}
		strncpy(node->dirName,name, OTV_MAX_FILE_NAME_LENGTH);       /* copy directory name into table */
	} else {
		mmac_err = XFS_Open(path,XFS_MODE_WR_ONLY | XFS_MODE_CREATE,0,&id);
		XTVFS_Close(id);
	}
	if((mmac_err != XTVFS_SUCCEED) && (mmac_err != XTVFS_E_EXIST)) {
		/* error creating file */
#ifdef DEBUG

		XDBG_Printf(" SZ@NDS  OfwDirectoryWriteEntry failed - error creating file/directory \n");
#endif

		err = -1;
	} else {
		/* now update the file count for the directory */
		/*		index = (NODE(dir_node)) & 0xff;  */
		parent_index = (OfwMyNode(dir_node)) ;
		if(parent_index >= MAX_TABLE_SIZE) {
#ifdef DEBUG
			XDBG_Printf(" SZ@NDS  OfwDirectoryWriteEntry failed: index(dir_node) = %d >= MAX_TABLE_SIZE\n", parent_index);
#endif

			X_NDS_OS_ReleaseSemaphore(tableSem);
			return -1;
		}
		parentNode = &nodeTable[parent_index];
		parentNode->fileCount++;
		RootTableAddNode(parent_index, index);
#ifdef DEBUG

		XDBG_Printf("SZ@NDS  OfwDirectoryWriteEntry: Parent = %d, fileCount = %d \n", parent_index, node->fileCount);
#endif

		/* successful return code */
		err = 0;
		WriteTableToDisk();
	}

	X_NDS_OS_ReleaseSemaphore(tableSem);
#ifdef DEBUG

	XDBG_Printf(" SZ@NDS  OfwDirectoryWriteEntry succeed:\n");
#endif

	return err;
}


/*****************************************************************
*
* Function Name : OfwFileAllocAttr
*
*
* Inputs : relative - the ident of the directory in which the attribute
*					  structure/file is to go.
*
* Outputs :
*		   none.
*
* Return Codes:
*			   ot_fnode - the ident of the file
*
* Description : Allocate space to store a file attribute structure.
*				Immediately before this call should have been a call to
*				directory_alloc_entry().
*
*****************************************************************/
ot_fnode OfwFileAllocAttr(ot_fnode relative) {
	unsigned int ui_fnode ; 
	ot_fnode fnode;
	int i;
	int index;
	MMAC_NODE *Node;

	ARGSUSED_INT( (int) relative); 
#ifdef DEBUG
	XDBG_Printf(" SZ@NDS  OfwFileAllocAttr  \n");
#endif

	MAKE_FILE_NODE(fnode,file_sys_id,0);
	/* since directory_alloc_entry() has just been called, we */
	/* can look for our reserved flag */
	i = 2;
	while((i<MAX_TABLE_SIZE) && (nodeTable[i].resv==0)) {
		i++;
	}
	if(i == MAX_TABLE_SIZE) {
		/* Oops, never found it */
		SET_NODE(fnode, ILLEGAL_NODE);
#ifdef DEBUG

		XDBG_Printf(" SZ@NDS  OfwFileAllocAttr failed  \n");
#endif

	} else {
		ui_fnode = (unsigned int) fnode ; 
		SET_NODE(ui_fnode, i);
		fnode = (ot_fnode) ui_fnode; 
		

		/* now clear the reserved flag */
		/*    index = (NODE(fnode)) & 0xff; */
		index = (OfwMyNode(fnode)) ;
		if(index >= MAX_TABLE_SIZE) {
#ifdef DEBUG
			XDBG_Printf(" SZ@NDS  OfwFileAllocAttr failed: index(dir_node) = %d >= MAX_TABLE_SIZE\n", index);
#endif

			SET_NODE(fnode, ILLEGAL_NODE);
		} else {
#ifdef DEBUG
			XDBG_Printf(" SZ@NDS  OfwFileAllocAttr succeed index = %d \n", index);
#endif

		}

		Node = &nodeTable[index];
		Node->resv = 0;
	}
#ifdef DEBUG
	XDBG_Printf(" SZ@NDS  OfwFileAllocAttr returned 0x%x \n", fnode);
#endif

	return fnode;
}

/*****************************************************************
*
* Function Name : OfwFileFreeAttr
*
*
* Inputs :
*			ot_fnode - the ident of the attribute file/entry
*
* Outputs:
*		  none
*
* Return Codes:
*
*			   none
*
* Description : remove an attribute entry from the table
*
*****************************************************************/
void	OfwFileFreeAttr(ot_fnode file_node) {
	int parent_index;
	int index;
	MMAC_NODE *Node;
	XTVFSSTATUS mmac_err = XTVFS_SUCCEED;
	char path[240];
	MMAC_NODE *parentNode;
#if defined(TIME_STAMP) || defined(DEBUG)
	unsigned long  time;
	XULONG FTIME_ =  XtvCurrentTime();
	XDBG_Printf("\n SZ@NDS OfwFileFreeAttr in:\t %d\n", FTIME_);
#endif

	X_NDS_OS_RequestSemaphore(tableSem);
	/* note entry number is same as fnode in out flat world */
	/*  index = (NODE(file_node)) & 0xff;  */
	index = (OfwMyNode(file_node)) ;
	assert(index > 1);
 #if defined(TIME_STAMP) || defined(DEBUG)
    time = XtvCurrentTime();
 #endif

#ifdef DEBUG
	XDBG_Printf(" SZ@NDS  OfwFileFreeAttr started: index = %d \n", index);
#endif

	if(index >= MAX_TABLE_SIZE) {
#ifdef DEBUG
		XDBG_Printf(" SZ@NDS  OfwFileFreeAttr failed: index = %d >= MAX_TABLE_SIZE\n", index);
#endif

		X_NDS_OS_ReleaseSemaphore(tableSem);
		return ;
	}
	Node = &nodeTable[index];
	if(Node->fileType == AVAILABLE_NODE) {
		X_NDS_OS_ReleaseSemaphore(tableSem);
#ifdef DEBUG

		XDBG_Printf("\n SZ@NDS: OfwFileFreeAttr : illegal node" );
#endif

		return ;
	}
	parent_index = (OfwMyNode(Node->parentNode)) ;
	if(parent_index >= MAX_TABLE_SIZE) {
#ifdef DEBUG
		XDBG_Printf(" SZ@NDS  OfwFileFreeAttr failed: index(parent) = %d >= MAX_TABLE_SIZE\n", parent_index);
#endif

		X_NDS_OS_ReleaseSemaphore(tableSem);
		return ;
	}
	parentNode = &nodeTable[parent_index];

#ifdef DEBUG

	XDBG_Printf("\n SZ@NDS: OfwFileFreeAttr %s / %s", Node->dirName, Node->fileName);
	if(Node->dirName && Node->fileName)
		XDBG_Printf(" %s / %s", Node->dirName, Node->fileName);
#endif

	/* NOTE if the attribute is a directory then remove the directory. */
	/* after checking the directory is empty! */
	if(Node->attrib.permissions & DIRECTORY_FLAG) {
		if(Node->fileCount == 0) {
			mmac_err = XTVFS_RmDir(Node->dirName);
		} else {
			/* directory not empty - so empty it */
			/* only if directory AND stream ? */
			DelTree(file_node);
		}
		Node->dirName[0] = 0;
	} else {
		/* Find parent to get name of subdirectory */
		/*        index = (NODE(Node->parentNode)) & 0xff; */
		char name[80];
		stringCopyWithSize(path,parentNode->dirName, OTV_MAX_FILE_NAME_LENGTH);
		strcat(path,"\\");
		strncat(path,Node->fileName, OTV_MAX_FILE_NAME_LENGTH);
		/* an ordinary file (or stream?) node */
		/* remove the file from disk */
#ifdef DEBUG

		XDBG_Printf("\n SZ@NDS: OfwFileFreeAttr ");
		if(path)
			XDBG_Printf("path = %s", path);
		XDBG_Printf("\n");
#endif

		if (Node->fileType & STREAM_FLAG) {
			stringCopyWithSize(name, path, OTV_MAX_FILE_NAME_LENGTH);
			strcat(name,"\\");
			strncat(name, Node->fileName, OTV_MAX_FILE_NAME_LENGTH);
			strcat(name,".STR");
			XTVFS_Delete(name);
			mmac_err = XTVFS_RmDir(path);
		} else {
			XTVFS_Delete(path);
		}
		if((!mmac_err) || (mmac_err == XTVFS_E_NOENT)) {
			/* free the attribute */
			memset(&Node->attrib,0,sizeof(ot_file_attr));
			/* clear the file type back to available */
			MAKE_FILE_NODE(Node->parentNode,file_sys_id,ILLEGAL_NODE);
		}

	}
	if((!mmac_err) || (mmac_err == XTVFS_E_NOENT)) {
		if(parentNode->fileCount == 0) {
			assert(parentNode->fileCount > 0);
		} else {
			RootTableDeleteNode(parent_index, index);
			parentNode->fileCount--;
		}
		Node->fileType = AVAILABLE_NODE;
		Node->fileName[0] = 0;
	}
#ifdef DEBUG
	XDBG_Printf(" SZ@NDS  OfwFileFreeAttr finished, parent = %d, fileCount = %d\n", parent_index, parentNode->fileCount);
#endif
	/* write the updates */
	WriteTableToDisk();

	X_NDS_OS_ReleaseSemaphore(tableSem);
#if defined(TIME_STAMP) || defined(DEBUG)
	FTIME_ =  XtvCurrentTime();
	XDBG_Printf("\n SZ@NDS OfwFileFreeAttr out:\t %d\n", FTIME_);
	time = FTIME_ - time;
	XDBG_Printf("SZ@NDS OfwFileFreeAttr %s : %d msec  \n", path, time);
#endif
}


#ifdef DEBUG
 static void PrintAttribute(ot_file_attr *attr) {
  #ifdef XTVFS_FULL_DEBUG
	XDBG_Printf("SZ@NDS:owner_id = 0x%x",	attr->owner_id);
	XDBG_Printf("group_id = 0x%x",			attr->group_id);
	XDBG_Printf("creation_date = 0x%x\n",	attr->creation_date);
	XDBG_Printf("last_modified = 0x%x",		attr->last_modified);
	XDBG_Printf("expiration_date = 0x%x",	attr->expiration_date);
	XDBG_Printf("permissions = 0x%x",		attr->permissions);
#else
	ARGSUSED_PVOID((PFVOID) attr) ;
  #endif
 }
#endif    /* #ifdef DEBUG */


/*****************************************************************
*
* Function Name : otv_file_read_attr
*
*
* Inputs :
*			ot_fnode file_node - the file ident
*			ot_file_attr *attr - pointer to store for read attribute
*
*
*
* Outputs :
			ot_file_attr *attr - update buffer with attribute info
*
* Return Codes :
*
*			int - success return 0
*				  fail return    -1
*
* Description : read a files attribute. Use the table to find the files
*				file descriptor info and
*				return the data in the supplied (attribute) structure.
*
*****************************************************************/
DD_STATIC int otv_file_read_attr(ot_fnode file_node,ot_file_attr *attr) {
	MMAC_NODE *node;
	unsigned long index;

	/*  index = (NODE(file_node)) & 0xff; */
	index = (OfwMyNode(file_node));
	if(index >= MAX_TABLE_SIZE) {
#ifdef DEBUG
		XDBG_Printf(" SZ@NDS  otv_file_read_attr failed: index = %d >= MAX_TABLE_SIZE\n", index);
#endif

		return -1;
	}
	node = &nodeTable[index];
#ifdef DEBUG

	XDBG_Printf(" SZ@NDS  otv_file_read_attr succeed: file_node = %d, index = %d \n",file_node, index);
	PrintAttribute(&node->attrib);
#endif

	X_NDS_OS_RequestSemaphore(tableSem);
	memcpy(attr, &node->attrib, sizeof(ot_file_attr));
#ifdef OTV_WORKAROUND

	if(node->attrib.owner_id != 1) {
		XDEBUG_ERROR_1(0u, "SZ@NDS  otv_file_read_attr node->attrib.owner_id = %lu != 1 !!!!!", node->attrib.owner_id);
		assert(node->attrib.owner_id == 1);
		node->attrib.owner_id = 1;
	}
#endif
	X_NDS_OS_ReleaseSemaphore(tableSem);
	return 0;
}


/*****************************************************************
*
* Function Name : OfwFileWriteAttr
*
*
* Inputs :
*			file_node    - the file's ident
*			at_file_attr - pointer to buffer containg the attribute data
*
* Outputs :
*			none
*
* Return Codes:
*
*			int - success return 0
*				  fail return	 -1
*
* Description : Write a files attribute info. The alloc function will
*				have been called earlier. Therefore we need to use the supplied
*				node to identify the file descriptor.
*
*****************************************************************/
int OfwFileWriteAttr(ot_fnode file_node,ot_file_attr *attr) {
	unsigned long index;
	MMAC_NODE *node;
	/*  I8 DirNameBuff[9]; */
	/*  XTVFSSTATUS mmac_err; */
	MMAC_NODE *parentNode;
	char path[240]="";
	int b_is_dir;
	XTVFSSTATUS stat;
	XDEBUG_DEFINE_FUNC(OfwFileWriteAttr);

	X_NDS_OS_RequestSemaphore(tableSem);

	/* point the bit of table we want */
	/*  index = (NODE(file_node)) & 0xff; */
	index = (OfwMyNode(file_node));
	if(index >= MAX_TABLE_SIZE) {
#ifdef DEBUG
		XDBG_Printf(" SZ@NDS  OfwFileWriteAttr failed: index() = %d >= MAX_TABLE_SIZE\n", index);
#endif

		X_NDS_OS_ReleaseSemaphore(tableSem);
		return -1;
	}

#ifdef DEBUG
	XDBG_Printf(" SZ@NDS  OfwFileWriteAttr succeed: file_node = %d index = %d ", file_node, index);
	PrintAttribute(attr);
#endif

	node = &nodeTable[index];
	/* write the attribute info */
#ifdef OTV_WORKAROUND

	if(attr->owner_id != 1) {
		XDEBUG_ERROR_1(0u, "SZ@NDS  OfwFileWriteAttr attr->owner_id = %lu != 1 !!!!!", attr->owner_id);
		assert(attr->owner_id == 1);
		attr->owner_id = 1;
	}
#endif
	memcpy(&node->attrib,attr,sizeof(ot_file_attr));

	/* check the permissions flag of the attribute and update our local */
	/* version of events */
	node->fileType = ((unsigned long) node->attrib.permissions) & DIRECTORY_STREAM_FLAG;
	index = OfwMyNode(node->parentNode);
	parentNode = &nodeTable[index];
	/*	parentNode->fileCount++; */
#ifdef DEBUG

	XDBG_Printf(" Parent = %d, fileCount = %d \n", index, parentNode->fileCount);
#endif

	/* if it is a directory, create the directory with a unique name */
	if((node->fileType & (DIRECTORY_FLAG | STREAM_FLAG)) && node->fileName[0]) {
		stringCopyWithSize(path,parentNode->dirName, OTV_MAX_FILE_NAME_LENGTH);
		strcat(path,"\\");
		strncat(path,node->fileName, OTV_MAX_FILE_NAME_LENGTH);
		stat = XFS_IsDir(path, &b_is_dir);
		if(!stat){
			XDEBUG_ERROR_3(0u," SZ@NDS  OfwFileWriteAttr: !!!!! path = %s,  fileName = %s != 0 !!!!!, b_is_dir = %d ",
						path, node->fileName, b_is_dir);
		}
		/* write the directory name into the table */
		strncpy(node->dirName,path, OTV_MAX_FILE_NAME_LENGTH);
		if(strcmp(&node->dirName[1], node->fileName)) {
			XDEBUG_ERROR_2(0u," SZ@NDS  OfwFileWriteAttr: !!!!! dirName = %s != fileName = %s",
						node->dirName, node->fileName);
		}

	}
	WriteTableToDisk();

	X_NDS_OS_ReleaseSemaphore(tableSem);
	return 0;
}


/*****************************************************************
*
* Function Name : otv_file_get_data_length
*
*
* Inputs :
*			ot_fnode address - the ident of the file whose length is requested
*			u_int64 *data_length - pointer to store result
*
* Outputs :
*			u_int64 *data_length - updated with length
*
* Return Codes :
*
*			int - success 0
*				  fail -1
*
* Description : Return the length of the data file identified by the
*				input parameter.
*
*****************************************************************/
DD_STATIC int otv_file_get_data_length(ot_fnode address,
									u_int64 *data_length) {
	MMAC_NODE *node;
	unsigned long index,low;
	int err = 0;
	long high;
	XI64 DirSize;
	char DirectoryPath[20];

	FnodeToName(address, DirectoryPath);
#ifdef DEBUG

	XDBG_Printf(" SZ@NDS  otv_file_get_data_length address = 0x%x name = (%s)\n", address, DirectoryPath);
#endif

	X_NDS_OS_RequestSemaphore(tableSem);
	/*  index = (NODE(address)) & 0xff; */
	index = (OfwMyNode(address)) ;
	if(index >= MAX_TABLE_SIZE) {
#ifdef DEBUG
		XDBG_Printf(" SZ@NDS  otv_file_get_data_length failed: index(parentNode) = %d >= MAX_TABLE_SIZE\n", index);
#endif

		X_NDS_OS_ReleaseSemaphore(tableSem);
		return -1;
	}
	node = &nodeTable[index];

	/* make sure fnode is allocated and not a directory */
	if(node->fileType == AVAILABLE_NODE) {
#ifdef DEBUG
		XDBG_Printf(" SZ@NDS  otv_file_get_data_length failed - flags error\n");
#endif

		err = -1;
/*
	} else if(node->attrib.permissions & DIRECTORY_FLAG) {
		data_length->high = 0;
		data_length->low = (u_int32)node->fileCount * sizeof(DOSINODE);
*/
	} else if((node->fileType & STREAM_FLAG) || (node->attrib.permissions & DIRECTORY_FLAG)) {
		if(!XTVFS_GetDirSize(DirectoryPath,&DirSize)) {
			XI64GetLong(&DirSize,&high,&low);
			data_length->high = high;
			data_length->low = low;
#ifdef DEBUG

			XDBG_Printf("SZ@NDS XTVFS_GetDirSize  %s  [%d][%u]\n",DirectoryPath,high,low);
#endif

		} else {
			data_length->high = node->dataFileSize.high;
			data_length->low = node->dataFileSize.low;
		}
	} else {
		data_length->high = node->dataFileSize.high;
		data_length->low = node->dataFileSize.low;
	}
#ifdef DEBUG
	/*  if(!err) */
	XDBG_Printf("\nSZ@NDS otv_file_get_data_length  %s  [%d][%u], err = %d\n",
				DirectoryPath,data_length->high, data_length->low, err);
#endif

	X_NDS_OS_ReleaseSemaphore(tableSem);
	return err;
}

/* static int otv_file_get_data_length_fname(char *file_name,u_int64 *data_length)
   {
    ot_fnode *fnode;
    FnameToNode(file_name,fnode);
    return(otv_file_get_data_length(fnode,data_length));
   }
*/

/*****************************************************************
*
* Function Name : otv_file_read_data
*
*
* Inputs :
*			ot_fnode address  - the files identifier
*			u_int64 *offset - the offset into the file to read from
*			size_t length     - the amount of data read
*			voidF buffer      - pointer to store for data read
* Outputs :
*			voidF buffer  - pointer to a buffer in which to place the data read
*					  		from disk.
* Return Codes :
*
*			size_t  - the actual number of bytes read, 0 on error.
*
* Description : Using the id supplied, look up the file descriptor, open the
*				file use lseek to move the pointer to the required point
*				read the data into the buffer and close the file. Note that
*				repeated accesses will result in repeated file open/seek/close
*				cycles (performance penalty?).
*
*****************************************************************/
DD_STATIC size_t otv_file_read_data(ot_fnode address,
								 u_int64 *offset,
								 size_t	length,
								 voidF buffer) {
	MMAC_NODE *node;
	unsigned long index;
	size_t size;
	XTVFSSTATUS mmac_err;
	xtvfsFile id;
	XI64 SeekOffset, new_offset;
	unsigned long dataLen;
	char path[160];
	MMAC_NODE *parentNode;

	X_NDS_OS_RequestSemaphore(tableSem);

	/*  index = (NODE(address)) & 0xff; */
	index = (OfwMyNode(address)) ;
	if(index >= MAX_TABLE_SIZE) {
#ifdef DEBUG
		XDBG_Printf(" SZ@NDS  otv_file_read_data failed: index = %d >= MAX_TABLE_SIZE\n", index);
#endif

		X_NDS_OS_ReleaseSemaphore(tableSem);
		return 0;
	}
	node = &nodeTable[index];
#ifdef DEBUG

	XDBG_Printf("\n SZ@NDS  otv_file_read_data ");
	if(node->fileName)
		XDBG_Printf(" %s\n", node->fileName);
#endif

	/* Find parent to get name of subdirectory */
	/*  index = NODE(node->parentNode) & 0xff; */
	index = OfwMyNode(node->parentNode);
	if(index >= MAX_TABLE_SIZE) {
#ifdef DEBUG
		XDBG_Printf(" SZ@NDS  otv_file_read_data failed: index(parentNode) = %d >= MAX_TABLE_SIZE\n", index);
#endif

		X_NDS_OS_ReleaseSemaphore(tableSem);
		return 0;
	}
	parentNode = &nodeTable[index];
	/*DIRECTORY ASSUMED ! - but ok since ->DirName=="" if off the root */
	stringCopyWithSize(path,parentNode->dirName, OTV_MAX_FILE_NAME_LENGTH);
	strcat(path,"\\");
	strncat(path,node->fileName, OTV_MAX_FILE_NAME_LENGTH);

	mmac_err = XFS_Open(path, XFS_MODE_RD_ONLY,0, &id);
	if(mmac_err != XTVFS_SUCCEED) {
		/* couldn't open file, write length of 0 is an error */
#ifdef DEBUG

		XDBG_Printf(" SZ@NDS  otv_file_read_data failed - couldn't open file\n");
#endif

		size = 0;
	} else {
		/* Open ok, so use the offset to seek into the file */

		/* OTV seek offset is unsigned 64, but MMAC_FS is signed 32 */
		/* have to cast to long, so lets home in the short term they don't */
		/* want to offset too far into the file ! */
		XI64SetLong(&SeekOffset, offset->high, offset->low);

		XTVFS_Seek(id, &SeekOffset, XFS_SEEK_MODE_SET, &new_offset);


		/* read the data at the file pointer position into the buffer */
		dataLen = length;
		size = XTVFS_Read(id, buffer, (int)dataLen);

		XTVFS_Close(id);
	}

	X_NDS_OS_ReleaseSemaphore(tableSem);
#ifdef DEBUG

	XDBG_Printf(" SZ@NDS  otv_file_read_data return %d\n", size);
#endif

	return size;
}


/*****************************************************************
*
* Function Name : otv_file_write_data
*
* Inputs :
*			ot_fnode address  - the files identifier
*			u_int64 *offset - offset into the file
*			size_t length     - amount of data to copy
*			voidF buffer      - pointer to the buffer where the data comes from
*
* Outputs :
*			none
*
* Return Codes :
*
*			size_t  - The number of bytes actually written
*					- returns 0 on error.
*
* Description : Write data to a (ident supplied) file. The ident passed will
*				be used to reference the file name from the table.
*				The file is opened as it should exist (if not written before then
*				it should be a zero length file).
*
*****************************************************************/
DD_STATIC size_t otv_file_write_data(ot_fnode address,
								  u_int64 *offset,
								  size_t length,
								  voidF buffer) {
	MMAC_NODE *Node;
	unsigned long index;
	size_t size;
	XTVFSSTATUS mmac_err;
	xtvfsFile id;
	XI64 SeekOffset, newOffset;
	unsigned long dataLen;
	char path[160];
	MMAC_NODE *parentNode;

	X_NDS_OS_RequestSemaphore(tableSem);

	/*  index = (NODE(address)) & 0xff; */
	index = (OfwMyNode(address)) ;
	if(index >= MAX_TABLE_SIZE) {
#ifdef DEBUG
		XDBG_Printf(" SZ@NDS  otv_file_write_data failed: index = %d >= MAX_TABLE_SIZE\n", index);
#endif

		X_NDS_OS_ReleaseSemaphore(tableSem);
		return 0;
	}
	Node = &nodeTable[index];
#ifdef DEBUG

	XDBG_Printf("\n SZ@NDS  otv_file_write_data ");
	if(Node->fileName)
		XDBG_Printf(": %s", Node->fileName);
	XDBG_Printf("\n");
#endif

	/* make sure buffer not null and size>0 and offset not null and fnode legal */
	if((NODE(Node->myNode) != ILLEGAL_NODE) &&
			(offset != NULL) &&
			(length > 0) &&
			(buffer != NULL)) {

		/* Find parent to get name of subdirectory */
		/*    index = NODE(Node->parentNode) & 0xff; */
		index = OfwMyNode(Node->parentNode);
		if(index >= MAX_TABLE_SIZE) {
#ifdef DEBUG
			XDBG_Printf(" SZ@NDS  otv_file_write_data failed: index(parent) = %d >= MAX_TABLE_SIZE\n", index);
#endif

			X_NDS_OS_ReleaseSemaphore(tableSem);
			return 0;
		}
		parentNode = &nodeTable[index];
		/*DIRECTORY ASSUMED ! - but ok since ->DirName=="" if off the root */
		stringCopyWithSize(path,parentNode->dirName, OTV_MAX_FILE_NAME_LENGTH);
		strcat(path,"\\");
		strncat(path,Node->fileName, OTV_MAX_FILE_NAME_LENGTH);

		mmac_err = XFS_Open(path, XFS_MODE_WR_ONLY,0, &id);
		if(mmac_err != XTVFS_SUCCEED) {
			/* couldn't open file, write length of 0 is an error */
#ifdef DEBUG

			XDBG_Printf(" SZ@NDS  otv_file_write_data failed - couldn't open file\n");
#endif

			size = 0;
		} else {
			/* Open ok, so use the offset to seek into the file */

			/* OTV seek offset is unsigned 64, but MMAC_FS is signed 32 */
			/* have to cast to long, so lets hope in the short term they don't */
			/* want to offset too far into the file ! */
			XI64SetLong(&SeekOffset, offset->high, offset->low);

			XTVFS_Seek(id, &SeekOffset, XFS_SEEK_MODE_SET, &newOffset);

			/* write the data at the file pointer position */
			dataLen = length;

			size = XTVFS_Write(id, (char*)buffer, (int)dataLen,(XTVFS_Trans)0);

			XTVFS_Close(id);

			/* force a table update */
			WriteTableToDisk();
		}
	} else {
#ifdef DEBUG
		XDBG_Printf(" SZ@NDS  otv_file_write_data failed - couldn't open file\n");
#endif

		size = 0;
	}

	X_NDS_OS_ReleaseSemaphore(tableSem);
#ifdef DEBUG

	XDBG_Printf(" SZ@NDS  otv_file_write_data return%d\n", size);
#endif

	return size;
}


/*****************************************************************
*
* Function Name : otv_file_sync_data
*
* Inputs : address - the file identifier of the file to commit to disk.
*
* Outputs :
*		   none
*
* Return Codes :
*
*		   none.
*
* Description : Forces a buffer flush on the relevant file.
*				However, all our changes to the table are immediatly
*				written and since all files are closed immediately
*				after access, then this doesn't do anything.
*
*****************************************************************/
DD_STATIC void	otv_file_sync_data(ot_fnode address) {
	/* nothing to do with this at present */
	ARGSUSED_PVOID((PFVOID) address); 
}


/*****************************************************************
*
* Function Name : otv_file_sys_garbage_collect
*
*
* Inputs:
*		 void *private_data - pointer to data.
*		 int	level       - clean up level
*
* Outputs :
*		   None
*
* Return Codes:
*		       int - SUCCESS 0
*					 ERROR  -1
*
* Description : Not Relevant
*
*****************************************************************/
DD_STATIC int otv_file_sys_garbage_collect(void *private_data,int	level) {
	/* nothing to do with this at present */
	ARGSUSED_PVOID(private_data) ; 
	ARGSUSED_INT(level) ; 
	return 0;
}

/* META_STATUS MetaSrvGetDuration	(META_FILE_DIR			directoryHandle,
								 META_TIME			   *pDuration);  */

/*****************************************************************
*
* Function Name : otv_file_get_duration
*
*
* Inputs :
*		  ot_fnode address : the (stream) file ident
* Outputs :
*		  None
*
* Return Codes:
*		  int - the duration in milliseconds
*
* Description : Returns the play duration in milliseconds of the
*				(stream) file.
*
*****************************************************************/
DD_STATIC int otv_file_get_duration(ot_fnode address) {
	long		high;

	META_STATUS stat;

	unsigned long duration = 0;
	char DirectoryPath[20];

	FnodeToName(address, DirectoryPath);
#ifdef DEBUG
	XDBG_Printf(" SZ@NDS  otv_file_get_duration: DirectoryPath = %s\n", DirectoryPath);
#endif
	{
		XI64 duration64;
		stat = MetaSrvGetDuration((META_FILE_DIR)DirectoryPath, &duration64);
		if(stat != META_SUCCESS)
		{
#ifdef DEBUG
			XDBG_Printf(" SZ@NDS  otv_file_get_duration: MetaSrvGetDuration returned 0x%x\n", stat);
#endif

			return -1;
		}
		XI64GetLong(&duration64, &high, &duration);
	}
#ifdef DEBUG

	XDBG_Printf(" SZ@NDS  otv_file_get_duration: duration = %d\n", duration);
#endif

	return (int)duration;
}

/*****************************************************************
*
* Function Name		GetTableEntry
*
*
* Inputs :
*			fnode - The fnode passed by OpenTV
*
*
* Outputs :
*			node  - the file information obtained from the table
*
* Return Codes :
*
*			int   -	Success returns 0
*					Error not found 1
*					Error Bad Param 2
*					Error general   3
*
* Description : From the supplied fnode, search the table and find
*				the relevant entry for our file system. Copy this to
*				the memory pointed to by the node parameter.
*				Supply a suitable return value.
*
*****************************************************************/
static long GetTableEntry(ot_fnode fnode, MMAC_NODE *node) {
	unsigned long index;
	long err = 0;

	/* for this limit to 256 possible entries */
	/*    index = (NODE(fnode)) & 0xff; */
	index = (OfwMyNode(fnode));
	if(index >= MAX_TABLE_SIZE) {
#ifdef DEBUG
		XDBG_Printf(" SZ@NDS  GetTableEntry failed: index = %d >= MAX_TABLE_SIZE\n", index);
#endif

		return 2;
	}
	memcpy(node, &nodeTable[index],sizeof(MMAC_NODE));
#ifdef DEBUG

	XDBG_Printf(" SZ@NDS  GetTableEntry succeed: fnode = %d index = %d ", fnode, index);
#endif

	return err;
}


/*****************************************************************
*
* Function Name		AllocateFileEntry
*
*
* Inputs :
*			parent - the parent fnode (i.e the directory the file goes in)
*
*
* Outputs :
*			slot - The slot (another fnode) that will be used by OpenTV (the file ident)
*
* Return Codes :
*
*			int   -	Error return -1
*					OK return 0
*
* Description : A new table entry is found and its parent is is added to
*				to table. A null attribute file could also be created at
*				this time.
*				Do check that the fnode supplied is a directory.
*				Update the file count for that directory.
*
*****************************************************************/
static long AllocateFileEntry(ot_fnode parent, ssize_t *slot) {
	MMAC_NODE *parentNode;
	MMAC_NODE *childNode;
	unsigned int ui_fnode; 
	int index;
	long err = 0;
	/*	u_int32 handle;
	  XTVFSSTATUS mmac_err;
	  I8 string[16]; */
	int i;
	/*	u_int32 length; */

	/* for this limit to MAX_TABLE_SIZE possible entries */
	/*   index = NODE(parent) & 0xff;  */
	index = OfwMyNode(parent);
	if(index >= MAX_TABLE_SIZE) {
#ifdef DEBUG
		XDBG_Printf(" SZ@NDS  AllocateFileEntry failed: index = %d >= MAX_TABLE_SIZE\n", index);
#endif

		return -1;
	}

#ifdef DEBUG
	XDBG_Printf(" SZ@NDS  AllocateFileEntry : parent =%d index = %d \n", parent, index);
#endif
	/* get the entry */
	parentNode = &nodeTable[index];

	/*  check the dir flag */
	if(parentNode->attrib.permissions & DIRECTORY_FLAG) {
		/* it is a directory  - need a free slot */
		/* find another free entry in the (flat) table and link to this */
		i = 2;
		while((i<MAX_TABLE_SIZE) && (nodeTable[i].fileType!=AVAILABLE_NODE)) {
			i++;
		}
		if(i == MAX_TABLE_SIZE) {
			/* no free entries */
#ifdef DEBUG

			XDBG_Printf(" SZ@NDS  AllocateFileEntry failed - no free entries\n");
#endif

			err = -1;
		} else {
			/* free entry found  - link them */
			childNode = &nodeTable[i];

			MAKE_FILE_NODE(ui_fnode, (unsigned int) file_sys_id, index);
			childNode->parentNode = ui_fnode ; 
			MAKE_FILE_NODE(ui_fnode, (unsigned int) file_sys_id, i);
			childNode->myNode = ui_fnode ; 
			*slot = (ssize_t)i;			/* this is the number returned to otv */
			/* mark as reserved for our use */
			childNode->resv = 1;

			WriteTableToDisk();
		}
	} else {
		/* not a directory  */
		/* check if were we're pointing is free */
		parentNode = &nodeTable[index];
		if(parentNode->fileType != AVAILABLE_NODE) {
			/* its not a directory and its not free - not possible */
#ifdef DEBUG

			XDBG_Printf(" SZ@NDS  AllocateFileEntry failed - its not a directory and its not free - not possible\n");
#endif

			err = -1;
		}
	}

#ifdef DEBUG
	XDBG_Printf(" SZ@NDS  AllocateFileEntry return %d\n", err);
#endif

	return err;
}



/*****************************************************************
*
* Function Name : WriteTableToDisk
*
*
* Inputs :
*			none
*
* Outputs :
*			none
*
* Return Codes :
*
*			none
*
* Description : Save the look up tabel to disk. Writes 2 copies.
*
*****************************************************************/
static void WriteTableToDisk(void) {
	int length;
	int stat;
	XDEBUG_DEFINE_FUNC(WriteTableToDisk); 
	/* this shouldn't be called except by a function that has already */
	/* locked the table by acquiring the semaphore */
	/* now for the real one  - open only don't create as it will already exist */
	/* also we are going to over-write the existing contents so don't use append flag */
	length = NODE_TABLE_SIZE;
	stat = OtvWriteFile(s_TableHandle, length);
	if (stat != 0) {
		XDEBUG_ERROR_0(0u," XTVFS: WriteTableToDisk: write to main file failed!!!!!");
	}
	/* now write backup if functional */
	if(s_TableBackupHandle == (xtvfsFile)INVALID_HANDLE){
		XDEBUG_ERROR_0(0u," XTVFS: WriteTableToDisk: back file does not exist!!!!!");
		return;
	}
	stat = OtvWriteFile(s_TableBackupHandle, length);
	if (stat != 0) {
		XDEBUG_ERROR_0(0u," XTVFS: WriteTableToDisk: write to backup file failed!!!!!");
	}
	/*    XTVFS_Close(id); */
	/*
		}
	  else
	  {
	#ifdef DEBUG
		    XDBG_Printf(" SZ@NDS  WriteTableToDisk failed - couldn't open file\n");
	#endif

	  }
	*/
	/* At this time there isn't a method for reporting a file system error */
	/* in the event we fail to write the table entry */
	/* This will need to be addressed at some point (soon) */


}



/*****************************************************************
*
* Function Name : 		FnodeToName
*
*
* Inputs :
*			fnode  - the file node identifier
*			attrib - pointer to storage for the attribute info.
*			path   - pointer to storage for the path name.
*
* Outputs :
*			attrib - attribute information
*			path   - the path name
*
* Return Codes :
*
*			int    - success = 0
*					 error	 = -1
*
*
* Description :  This is the access function for the outside world
*				 to obtain a file name (no path as flat) from the
*				 supplied fnode. Additionally the attribute info
*				 is also supplied.
*
*****************************************************************/
int FnodeToName(ot_fnode fnode, char *path) {
	MMAC_NODE *node;
	unsigned long index;
	MMAC_NODE *parentNode;
	int err = 0;

	X_NDS_OS_RequestSemaphore(tableSem);

	/*    index = NODE(fnode) & 0xff; */
	index = OfwMyNode(fnode) ;
	if(index >= MAX_TABLE_SIZE) {
#ifdef DEBUG
		XDBG_Printf(" SZ@NDS  FnodeToName failed: index = %d >= MAX_TABLE_SIZE\n", index);
#endif

		X_NDS_OS_ReleaseSemaphore(tableSem);
		return -1;
	}
	/* get the entry */
	node = &nodeTable[index];

	if(node->fileType != AVAILABLE_NODE) {
		/* now get the parent dir (if any */
		/*    index = NODE(node->parentNode) & 0xff; */
		index = OfwMyNode(node->parentNode) ;
		if(index >= MAX_TABLE_SIZE) {
#ifdef DEBUG
			XDBG_Printf(" SZ@NDS  FnodeToName failed: index(parentNode) = %d >= MAX_TABLE_SIZE\n", index);
#endif

			X_NDS_OS_ReleaseSemaphore(tableSem);
			return -1;
		}
		parentNode = &nodeTable[index];

		if(strlen(parentNode->dirName) != 0) {
			/* not the root */
			stringCopyWithSize(path,parentNode->dirName, OTV_MAX_FILE_NAME_LENGTH);
			strcat(path,"\\");
			strncat(path,node->fileName, OTV_MAX_FILE_NAME_LENGTH);
		} else
			strncpy(path,node->fileName, OTV_MAX_FILE_NAME_LENGTH);

	} else {
#ifdef DEBUG
		XDBG_Printf(" SZ@NDS  FnodeToName failed\n");
#endif

		err = -1;
	}
	X_NDS_OS_ReleaseSemaphore(tableSem);
#ifdef DEBUG

	XDBG_Printf(" SZ@NDS  FnodeToName Name %s\n",path);
#endif

	return err;
}

/* Pace MT - ADS 10/8/00 - created for use by BTH. */
/*****************************************************************
*
* Function Name : 		FnameToNode
*
*
* Inputs :
*			ot_fnode fnode - the file node identifier
*			char * name    - pointer to storage for the file name.
*
* Outputs :
*			char *name     - the file name
*
* Return Codes : int    - success = 0
*						  error	 = -1
*
* Description :  This is the access function for the outside world
*				 to obtain an fnode (no path as flat) from the
*				 supplied filename.
*
*****************************************************************/
int FnameToNode(char *name, ot_fnode *fnode) {
	MMAC_NODE *node;
	unsigned long index;
	int err = -1;

	X_NDS_OS_RequestSemaphore(tableSem);

	for( index=0; index<MAX_TABLE_SIZE; index++ ) {
		node = &nodeTable[index];
		if(node->fileType != AVAILABLE_NODE) {
			if( strcmp(name,node->fileName) == 0 ) {
				*fnode = (ot_fnode)node->myNode;
#ifdef DEBUG

				XDBG_Printf(" SZ@NDS  FnameToNode failed\n");
#endif

				err = 0;
				break;
			}
		}
	}

	X_NDS_OS_ReleaseSemaphore(tableSem);
#ifdef DEBUG

	XDBG_Printf(" SZ@NDS  FnameToNode Name %s\n",name);
#endif

	return err;
}

/*****************************************************************
*
* Function Name : 		DelTree
*
*
* Inputs :
*			char * dir_path - the sub-dir (and contents) to remove
* Outputs :
*			None
*
* Return Codes :
*			None
*
* Description :  Remove a subdirectory and its contents.
*
*****************************************************************/
static unsigned long DelTree(ot_fnode dir_node) {
	unsigned long i;
	unsigned long index;
	MMAC_NODE *node;
	unsigned long err = 0;
	char path[240];
	XTVFSSTATUS mmac_err;

	/*  index = (NODE(dir_node)) & 0xff; */
	index = (OfwMyNode(dir_node)) ;
	if(index >= MAX_TABLE_SIZE) {
#ifdef DEBUG
		XDBG_Printf(" SZ@NDS  DelTree failed: index = %d >= MAX_TABLE_SIZE\n", index);
#endif

		return (unsigned long)-1;
	}
	node = &nodeTable[index];


	/* search the table for all files with the supplied parent node */
	for(i=0;i<MAX_TABLE_SIZE;i++) {
		if(OfwMyNode(nodeTable[i].parentNode) == OfwMyNode(dir_node)) {
			/* found a match */
			memset(&nodeTable[i].attrib,0,sizeof(ot_file_attr));
			nodeTable[i].fileType = AVAILABLE_NODE;
			/*      MAKE_FILE_NODE(nodeTable[i].fileType,file_sys_id,AVAILABLE_NODE); */

			/* now remove the actual file */
			/* initial string - in this incarnation only one level of sub-dir */
			stringCopyWithSize(path,node->dirName, OTV_MAX_FILE_NAME_LENGTH);
			strcat(path,"\\");
			strncat(path,nodeTable[i].fileName, OTV_MAX_FILE_NAME_LENGTH);

			mmac_err = XTVFS_Delete(path);
			if(mmac_err != XTVFS_SUCCEED) {
				mmac_err = XTVFS_RmDir(path);
				if(mmac_err != XTVFS_SUCCEED)
					err = (unsigned long)- 1;
			}

			nodeTable[i].dataFileSize.low = 0;
			nodeTable[i].dataFileSize.high = 0;
			memset(nodeTable[i].fileName,0,OTV_MAX_FILE_NAME_LENGTH + 1);
		}
	}

	if( err == 0) {
		/* if for any reason we failed to delete all files int the sub-dir */
		/* then no point in trying to delete the directory */

		/* the dir */
		mmac_err = XTVFS_RmDir(node->dirName);
		if(mmac_err != XTVFS_SUCCEED) {
			err = (unsigned long)-1;
		} else {
			/* all files in the subdirectory gone, so now remove the directory */
			/* from the table */
			memset(&node->attrib,0,sizeof(ot_file_attr));
			node->fileType = AVAILABLE_NODE;
			/*		  MAKE_FILE_NODE(node->fileType,file_sys_id,AVAILABLE_NODE); */
			memset(node->dirName,0,OTV_MAX_FILE_NAME_LENGTH + 1);
			index = (OfwMyNode(node->parentNode)) ;
			assert(index == 1);
			/*
					  if(nodeTable[index].fileCount <= 0){
						assert(nodeTable[index].fileCount > 0);
					  }
					  else
						nodeTable[index].fileCount--;
			*/
		}
	}

	return err;
}

/*===========================================================================*/
static int OtvOpenFile(void)
/*!<
  \Description: open OTV wrapper file and it's backup file
  \Parameters:

  \Returns:
	0 if OK
	write flags for files that were created
	-1 if fatal error
\*===========================================================================*/
{
	XDEBUG_DEFINE_FUNC(OtvOpenFile) /* automatically added */ 
	int stat;
	int write_flags = 0;
	int retval = -1; /* init to fatal error value */

	/* open or create main file */
	stat = OtvOpenOneFile(TABLE_NAME,&s_TableHandle);
	if (stat == -1) {
		/* fatal error can not open or create main file */
		XDAT_LOG_SetTestText (E_XDAT_TEST_XTVFS_OTVERT_MAP, "Failed to open/create %s",TABLE_NAME);
		XERR_GO_S(0);
	}
	if (stat == 0) {
		/* main file was created, need to write new content */
		XTVFS_Report_XDAT(E_XDAT_TEST_XTVFS_OTVERT_MAP, E_XDAT_LOG_LEVEL_TRACE , " Main file %s was created",TABLE_NAME);
		write_flags = WRITE_MAIN_FILE;
	}
	/* open or create backup file, if fatal error we continue, but handle will be invalid, thus preventing access to back file */
	stat = OtvOpenOneFile(BACKUP_TABLE_NAME,&s_TableBackupHandle);
	if (stat == -1) {
		/* Can not open or create backup file */
		XTVFS_Report_XDAT(E_XDAT_TEST_XTVFS_OTVERT_MAP, E_XDAT_LOG_LEVEL_ERR ," Failed to open/create %s. It will not be used.!!!!!",BACKUP_TABLE_NAME);
		XERR_GO_S(0);
	}
	else if (stat == 0) {
		/* backup file was created, need to write new content */
		XTVFS_Report_XDAT(E_XDAT_TEST_XTVFS_OTVERT_MAP, E_XDAT_LOG_LEVEL_TRACE , " Backup file %s was created",BACKUP_TABLE_NAME);
		write_flags |= WRITE_BACK_FILE;
	}
	/* no erorr, return write flags */
	retval = write_flags;
XDEBUG_EXIT_POINT
	return retval;
}

/*===========================================================================*/
static int OtvReadFile(int required_length, int b_back_just_created)
/*!<
  \Description: read OTV wrapper file. If there is a problem to read, use the  backup file
  \Parameters:
	\- required_length  in, required read length
	\-  b_back_just_created  in, non-zero if backup was just created or does not exist
		Note: system can work with main file only
  \Returns:
	0 if read main is OK
	write flag  if need to update main ( WRITE_MAIN_FILE)
	-1 if fatal error
\*===========================================================================*/
{
	XDEBUG_DEFINE_FUNC(OtvReadFile) /* automatically added */ 
	int         readlength;
	XI64        xiOffset;
	XTVFSSTATUS stat;
	int         retval = -1; /* init to fatal error value */

	XI64SetLong(&xiOffset, 0, 0);   /* start of file */

	stat = XTVFS_Seek(s_TableHandle, &xiOffset, XFS_SEEK_MODE_SET, 0);
	if (stat!=XTVFS_SUCCEED) {
		XDEBUG_ERROR_0(0u," XTVFS: OtvReadFile: failed to seek, main file!!!!!");
		XERR_GO_S(0);
	}
	readlength = XTVFS_Read(s_TableHandle, (char*)nodeTable, required_length);
	if (readlength != required_length) {
		/* Something went wrong */
		/* Try backup if functional */
		if(s_TableBackupHandle == (xtvfsFile)INVALID_HANDLE || b_back_just_created){
			XDEBUG_ERROR_0(0u," XTVFS: OtvReadFile: Read main file failed and no backup table!!!!!");
			XTVFS_Report_XDAT(E_XDAT_TEST_XTVFS_OTVERT_MAP, E_XDAT_LOG_LEVEL_ERR , " Read main file failed and no backup table!!!!!");
			XDAT_LOG_SetTestText (E_XDAT_TEST_XTVFS_OTVERT_MAP, "Read main file failed and no backup table");
			XERR_GO_S(0);
		}
		XTVFS_Report_XDAT(E_XDAT_TEST_XTVFS_OTVERT_MAP, E_XDAT_LOG_LEVEL_ERR , " Read main file failed, try backup!!!!!");
		/* read backup */
		stat = XTVFS_Seek(s_TableBackupHandle, &xiOffset, XFS_SEEK_MODE_SET, 0);
		if (stat!=XTVFS_SUCCEED) {
			XDEBUG_ERROR_0(0u," XTVFS: OtvReadFile: failed to seek, backup file!!!!!");
			XERR_GO_S(0);
		}
		readlength = XTVFS_Read(s_TableBackupHandle, (char*)nodeTable, required_length);
		if (readlength != required_length) {
			XDEBUG_ERROR_0(0u," XTVFS: OtvReadFile: Read err on both files, try fix!!!!!");
			XTVFS_Report_XDAT(E_XDAT_TEST_XTVFS_OTVERT_MAP, E_XDAT_LOG_LEVEL_ERR , " Read err on both files, try fix!!!!!");
			/* both file have errors, try read files chunk by chunk */
			if (OtvTryFixFiles() == -1) {
				/* fatal error, probably bad sector on same relative address in both files */
				XDEBUG_ERROR_0(0u," XTVFS: OtvReadFile: Fatal read err on both files!!!!!");
				XTVFS_Report_XDAT(E_XDAT_TEST_XTVFS_OTVERT_MAP, E_XDAT_LOG_LEVEL_ERR , " Fatal read err on both files!!!!!");
				XDAT_LOG_SetTestText (E_XDAT_TEST_XTVFS_OTVERT_MAP, "Fatal read err on both files");
				XERR_GO_S(0);
			}
			/* fixed, read again */
			stat = XTVFS_Seek(s_TableHandle, &xiOffset, XFS_SEEK_MODE_SET, 0);
		    if (stat!=XTVFS_SUCCEED) {
		        XDEBUG_ERROR_0(0u," XTVFS: OtvReadFile: Failed to seek in main file after it was fixed !!!!!");
				XERR_GO_S(0);
			}
			readlength = XTVFS_Read(s_TableHandle, (char*)nodeTable, required_length);
			if (readlength != required_length) {
				/* still error, abort */
				XDEBUG_ERROR_0(0u," XTVFS: OtvReadFile: Fatal : Second read failed!!!!!");
				XTVFS_Report_XDAT(E_XDAT_TEST_XTVFS_OTVERT_MAP, E_XDAT_LOG_LEVEL_ERR , " Fatal: Second read failed!!!!!");
				XERR_GO_S(0);
			}
			XTVFS_Report_XDAT(E_XDAT_TEST_XTVFS_OTVERT_MAP, E_XDAT_LOG_LEVEL_ERR , " File recovered");
		}
		else {
			/* read from backup succeeded */
			XDAT_LOG_SetTestText (E_XDAT_TEST_XTVFS_OTVERT_MAP, "Read back file succeded, write to main");
			XERR_CHECK_RAISE(0, retval, WRITE_MAIN_FILE);
			/* this is NOT an error, but convenient to use the macro here */
//			retval = WRITE_MAIN_FILE;
//			return retval;
		}
	}
	/* read main is OK */	
	retval = 0;
XDEBUG_EXIT_POINT
// exit_point:
	return retval;
}

/*===========================================================================*/
static int OtvWriteFile(xtvfsFile handle, int required_length)
/*!<
  \Description: write OTV wrapper file or it's backup file
  \Parameters:
	\-handle  in, handle to the required file
	\- required_length  in. required write length

  \Returns:
	0 if file write was OK.
	-1 if error
\*===========================================================================*/
{
	XDEBUG_DEFINE_FUNC(OtvWriteFile) /* automatically added */ 
	XI64 xiOffset;
	XTVFSSTATUS		stat;
	int retval= -1; /* init to fatal error value */

	XI64SetLong(&xiOffset, 0, 0);
	stat = XTVFS_Seek(handle, &xiOffset, XFS_SEEK_MODE_SET, 0);
	if (stat!=XTVFS_SUCCEED) {
		XDEBUG_ERROR_1(0u," XTVFS: OtvWriteFile: failed to seek, handle = %d !!!!!", handle);
		XERR_GO_S(0);
	}
	retval = XTVFS_Write(handle, (char*)nodeTable, required_length, (XTVFS_Trans)0);
	if(retval!=required_length) {
		/* Error while writing the file */
		XDEBUG_ERROR_1(0u," XTVFS: OtvWriteFile: failed to write table to file. handle=%d!!!!!", handle);
		XERR_GO_S(0);
	}
	stat = XTVFS_Flush(handle);
	if (stat!=XTVFS_SUCCEED) {
		/* Error whileflushing the file. Do not report an error, it might be a temporary fault */
		XDEBUG_ERROR_2(0u," XTVFS:  OtvWriteFile:: flush failed for handle = %d, stat=%x!!!!!", handle, stat);
		XERR_GO_S(0);		
	}
	retval = 0;
XDEBUG_EXIT_POINT
	return retval;
}

/*===========================================================================*/
int OtvCloseFile(void)
/*!<
  \Description: close OTV wrapper file and it's backup file
  \Parameters:

  \Returns:
	0 if OK
	-1 if fatal error
\*===========================================================================*/
{
	XDEBUG_DEFINE_FUNC(OtvCloseFile) /* automatically added */ 
	XTVFSSTATUS stat;
	int res = 0;  /* return value */

	if(s_TableHandle != (xtvfsFile)INVALID_HANDLE){
		stat = XTVFS_Close(s_TableHandle);
	    if (stat!=XTVFS_SUCCEED) {
			res = -1;
			XDEBUG_ERROR_1(0u," XTVFS:  OtvCloseFile: error closing main, stat=0x%x !!!!!",stat);
		}
	    s_TableHandle = (xtvfsFile)INVALID_HANDLE;
    }
	if(s_TableBackupHandle != (xtvfsFile)INVALID_HANDLE){
		stat = XTVFS_Close(s_TableBackupHandle);
	    if (stat!=XTVFS_SUCCEED) {
			res = -1;
			XDEBUG_ERROR_1(0u," XTVFS:  OtvCloseFile: error closing back, stat=0x%x !!!!!",stat);
		}
	    s_TableBackupHandle = (xtvfsFile)INVALID_HANDLE;
    }
	return res;
}

/*===========================================================================*/
static int OtvOpenOneFile(char *filename, xtvfsFile *pHandle)
/*!<
  \Description: open OTV wrapper file or it's backup file
  \Parameters:
	\-filename  in, filename to open.
	\-pHandle  out, pointer to variable to return handle value in.
  \Returns:
	file size if OK
	0 if need to write file
	-1 if fatal error
\*===========================================================================*/
{
	XDEBUG_DEFINE_FUNC(OtvOpenOneFile) /* automatically added */ 
	XTVFSSTATUS     stat;
	XI64            xsize;
	long            high;
	unsigned long   low;
	int          length;
    int             retval = -1;  /* init to fatal error value */

	stat = XFS_Open(filename,XFS_MODE_READ | XFS_MODE_RDWR,0,pHandle);
	if(stat != XTVFS_SUCCEED) {
		XDEBUG_ERROR_1(0u," XTVFS:  OtvOpenOneFile: failed to open %s!!!!!",filename);
		/* failed to open so create a default one and write it to disk */
		stat = XFS_Open(filename,XFS_MODE_WRITE | XFS_MODE_CREATE | XFS_MODE_RDWR,0,pHandle);
		if(stat != XTVFS_SUCCEED) {
			/* can not create file */
			XDEBUG_ERROR_1(0u," XTVFS:  OtvOpenOneFile: failed to create %s!!!!!",filename);
			XTVFS_Report_XDAT(E_XDAT_TEST_XTVFS_OTVERT_MAP, E_XDAT_LOG_LEVEL_ERR , " Failed to create %s!!!!!",filename);
			*pHandle = (xtvfsFile)(INVALID_HANDLE);
			return -1;
		}
		/* created new Otv wrapper file */
		return 0;
	}
	else {
		/* file is opened,  now check size */
		stat = XTVFS_GetSize (*pHandle, &xsize);
		if (XTVFS_SUCCEED != stat) {
			XDEBUG_ERROR_1(0u," XTVFS:  OtvOpenOneFile: GetSize failed, handle=%d!!!!!",*pHandle);
			XTVFS_Report_XDAT(E_XDAT_TEST_XTVFS_OTVERT_MAP, E_XDAT_LOG_LEVEL_ERR ," Can not get file size, file=%s stat=0x%x !!!!!",
				filename,stat);
			return -1;
		}
		else {
			XI64GetLong (&xsize, &high, &low);
			length = (int)low;
			/* Assign required size to retval. If open is OK, we want to return the table size */
			retval = NODE_TABLE_SIZE;
			if ( length != retval ) {
				XDEBUG_ERROR_3(0u," XTVFS:  OtvOpenOneFile: File %s size is %u instead of %u!!!!!",
				    filename,length,retval);
				XTVFS_Report_XDAT(E_XDAT_TEST_XTVFS_OTVERT_MAP, E_XDAT_LOG_LEVEL_ERR ," File %s size is %u instead of %u!!!!!",
				    filename,length,retval);
				/* Error need to abort */
#ifdef KNOWN_SIZE_BUG
				/* 20/9/07 Danny: There is a known bug that can cause the size of the file to be twice as needed. It does not interrupt regular operation
				   So, only if size is lower than needed then abort, else it is probably OK due to known bug
				   When bug fix, need to omit the corrective code */
				if (length <  retval) {
					retval = 0;	/* file need to be re-written */
				}
				else {
					XDBG_Printf(" XTVFS:  OtvOpenOneFile: It is OK to continue if file size is greater then needed");
					XTVFS_Report_XDAT(E_XDAT_TEST_XTVFS_OTVERT_MAP, E_XDAT_LOG_LEVEL_TRACE ,
						" It is OK to continue if file size is greater then needed");
				}
#else
				retval = 0;	/* file need to be re-written */
#endif
			}
			return retval;
		}
	}
	return -1;
}

/*===========================================================================*/
static int OtvTryFixFiles(void)
/*!<
  \Description: Both files have bad sectors, try to read partial chunck from each
	It should read chunk at a time from each file and check if both chunks have bad sectors. If only one file have bad sector(s), then
	fix it from the other.
	If both chunks have bad sectors then try sector by sector.
  \Parameters:

  \Returns:
	0 if OK
	-1 if  error
\*===========================================================================*/
{
	XDEBUG_DEFINE_FUNC(OtvTryFixFiles) /* automatically added */ 
	XULONG ulOffsetInFile;
	int i, chunkSize, chunkCnt;
	int stat;
    int retval = 0;  /* return value, change if error */

	/* define the chunk size.  it should be an dividable by sector size and NodeTable record size  */
	chunkSize = SELECTED_CHUNK_SIZE;
	chunkCnt =  NODE_TABLE_SIZE / chunkSize;
	XTVFS_Report_XDAT(E_XDAT_TEST_XTVFS_OTVERT_MAP, E_XDAT_LOG_LEVEL_TRACE ," OtvTryFixFiles: chunkSize size is %d",chunkSize);

	/* read chunks from both files. If only main file is bad, fix from backup */
	/* otherwise call OtvFixSectorbySector */
	/* No need to fix backup. If main will be fixed, backup will be over written later on */
	for (i=0; i<chunkCnt;i++) {

		ulOffsetInFile = ((XULONG) i) * ((XULONG) chunkSize);
		stat = OtvReadPortionAndTryFix(ulOffsetInFile, chunkSize);
		if (stat == -1) {
			XDEBUG_ERROR_0(0u," XTVFS:  OtvTryFixFiles: fix by chunk failed, try by sector!!!!!");
			XTVFS_Report_XDAT(E_XDAT_TEST_XTVFS_OTVERT_MAP, E_XDAT_LOG_LEVEL_ERR ," OtvTryFixFiles: fix by chunk failed, try by sector!!!!!");
			stat = OtvTryFixChunkSectorbySector(ulOffsetInFile, chunkSize);
			if (stat == -1) {
			    XDEBUG_ERROR_0(0u," XTVFS:  OtvTryFixFiles: error in same relative address!!!!!");
				XTVFS_Report_XDAT(E_XDAT_TEST_XTVFS_OTVERT_MAP, E_XDAT_LOG_LEVEL_ERR ," OtvTryFixFiles: error in same relative address!!!!!");
				/* Fatal error need to break */
				retval = -1;
				/* However, if XDAT continue to scan all file */
				if (s_isXDAT) {
					continue;
				}
				else {
					break;
				}
			}
		}
	}
	return retval;
}

/*===========================================================================*/
static int OtvTryFixChunkSectorbySector(XULONG offset, int chunk_size)
/*!<
  \Description: Try to read two cluster sector by sector
	It should read sector at a time from each cchunk and check if both sectors are bad . If only main is bad, then
	fix it from backup.
	If both sectors are bad then it is fatal error
  \Parameters:
	\- offset: relative address in file
	\- chunk_size: size to work on
  \Returns:
	0 if OK
	-1 if fatal error
\*===========================================================================*/
{
	XULONG ulOffsetInFile=0;
	int i, secSize, secCnt;
	int stat;
    int retval = 0;  /* return value, change if error */

	secSize = 512;
	secCnt = chunk_size/secSize;

	/* Read sectors from both files. If only one file is bad, fix the other */
	/* Otherwise it is fatal error */
	for (i=0; i<secCnt;i++) {
		ulOffsetInFile = ((XULONG) i) * ((XULONG) secSize) + offset;
		stat = OtvReadPortionAndTryFix(ulOffsetInFile, secSize);
		if (stat == -1) {
			/* Fatal error need to break */
			retval = -1;
			/* However, if XDAT continue to scan all file */
			if (s_isXDAT) {
				continue;
			}
			else {
				break;
			}
		}
	}
	return retval;
}

/*===========================================================================*/
static int OtvReadPortionAndTryFix(XULONG offsetInFile, int size)
/*!<
  \Description: Try to read a portion of the file. If fail, try to read back up and write to main.
	            If both portions are bad then it is return error.
				If XTVFS init timeout has expired, exit with error.
  \Parameters:
	\- offsetInFile: relative address in file
	\- size: size (in bytes) to work on
  \Returns:
	0 if OK
	-1 if error
\*===========================================================================*/
{
	XDEBUG_DEFINE_FUNC(OtvReadPortionAndTryFix) /* automatically added */ 
	XI64 xiOffset;
	int length;
	char *pbuf1,*pbuf2;
	XTVFSSTATUS		stat;
  
	/* If XTVFS init time limitation has passed, abort and exit with error if not in XDAT mode */
	if ( (!s_isXDAT) && OtvwTimeIsOver() ) {
		XDEBUG_ERROR_0(0u," XTVFS:  OtvReadPortionAndTryFix: XTVFS init time limitation has expired, abort !!!!!");
		return retval;
	}

	pbuf1 = (char*)nodeTable;
	pbuf2 = pbuf1 + NODE_TABLE_SIZE/2;

	/* read portion from both files. If only one file is bad, fix from the other */
	XI64SetLong(&xiOffset, 0, offsetInFile);
	stat = XTVFS_Seek(s_TableHandle, &xiOffset, XFS_SEEK_MODE_SET, 0);
	if (stat!=XTVFS_SUCCEED) {
		XDEBUG_ERROR_1(0u," XTVFS:  OtvReadPortionAndTryFix: main file: seek failed. stat=0x%x!!!!!",stat);
		return -1;
	}
	length = XTVFS_Read(s_TableHandle, pbuf1, size);
	if (length != size) {
		/* main failed. try backup */
		XDEBUG_ERROR_2(0u," XTVFS:  OtvReadPortionAndTryFix: main file: read failed. length=%d, requested length=%d!!!!!", length, size);
		stat = XTVFS_Seek(s_TableBackupHandle, &xiOffset, XFS_SEEK_MODE_SET, 0);
		if (stat!=XTVFS_SUCCEED) {
			XDEBUG_ERROR_1(0u," XTVFS:  OtvReadPortionAndTryFix: back file: seek failed. stat=%x!!!!!",stat);
			return -1;
		}
		length = XTVFS_Read(s_TableBackupHandle, pbuf2, size);
		if (length != size) {
			XDEBUG_ERROR_2(0u," XTVFS:  OtvReadPortionAndTryFix: back file: read failed. length=%d, requested length=%d!!!!!", length, size);
			/*backup also failed, abort */
			return -1;
		}
		/* backup read OK, write to main */
		stat = XTVFS_Seek(s_TableHandle, &xiOffset, XFS_SEEK_MODE_SET, 0);
		if (stat!=XTVFS_SUCCEED) {
			XDEBUG_ERROR_1(0u," XTVFS:  OtvReadPortionAndTryFix: main file: seek failed. stat=%x!!!!!",stat);
			return -1;
		}
		length = XTVFS_Write(s_TableHandle, pbuf2, size, (XTVFS_Trans)0);
		if (length != size) {
			XDEBUG_ERROR_1(0u," XTVFS:  OtvReadPortionAndTryFix: main file: write failed. stat=%x!!!!!",stat);
			return -1;
		}
		stat = XTVFS_Flush(s_TableHandle);
		if (stat!=XTVFS_SUCCEED) {
			XDEBUG_ERROR_1(0u," XTVFS:  OtvReadPortionAndTryFix: flush failed. stat=%x!!!!!",stat);
			return -1;
		}
	}
	/* read main is OK or recovered */
	return 0;
}

/*===========================================================================*/
int OtvRecoverFiles(void)
/*!<
  \Description: Check and recover if possiable the  OTV wrapper file and it's backup file
  \Parameters:

  \Returns:
	0 if OK
	-1 if fatal error
\*===========================================================================*/
{
	int retval;
	XTVFS_Report_XDAT(E_XDAT_TEST_XTVFS_OTVERT_MAP, E_XDAT_LOG_LEVEL_TRACE ," Start offline recovery");
	retval = OtvProcessFiles();
	OtvCloseFile();
	XTVFS_Report_XDAT(E_XDAT_TEST_XTVFS_OTVERT_MAP, E_XDAT_LOG_LEVEL_TRACE ," Offline recovery finished, stat=%d",retval);
	return retval;
}

/*===========================================================================*/
static int OtvProcessFiles(void)
/*!<
  \Description: Open and read OTV wrapper table files. Optionally, write files back
	If not in recovery mode, check OTV if need to update table. If yes, write table back.
  \Parameters:
  \Returns:
	0 if OK
	-1 if fatal error
\*===========================================================================*/
{
	XDEBUG_DEFINE_FUNC(OtvProcessFiles) /* automatically added */ 
	long high;
	int b_write_table,i;
	int retval=-1;
	int length;

	length = (int) NODE_TABLE_SIZE;

	retval = OtvOpenFile();
	if (retval == -1) {
		/* fatal error */
		XDEBUG_ERROR_0(0u," XTVFS:  InitialiseFsMap: Cannot open/create file!!!!!");
		XTVFS_Report_XDAT(E_XDAT_TEST_XTVFS_OTVERT_MAP, E_XDAT_LOG_LEVEL_ERR ," Cannot open/create file!!!!!");
		XDAT_LOG_SetTestText (E_XDAT_TEST_XTVFS_OTVERT_MAP, "Can not open/create file");
		return -1;
	}
	if (retval & WRITE_MAIN_FILE) {
		/* Main file did not exist. New file was created ok, so initialize a table and write to main and backup file */
		/* No attempt to recover from backup, as it assumed that both does not exist */
		b_write_table = WRITE_BOTH_FILES;
		XDBG_Printf(" XTVFS:  InitialiseFsMap: Creating new table");
		XTVFS_Report_XDAT(E_XDAT_TEST_XTVFS_OTVERT_MAP, E_XDAT_LOG_LEVEL_WARN ," Creating new table");

		/* zap the whole table */
		memset(nodeTable,0,NODE_TABLE_SIZE);

		/* since it has just been created for the first time make */
		/* the first entry a directory, as our attach point */
		/* Actually, mount point is entry [1], but set up [0] just in case */
		nodeTable[0].attrib.permissions = DIRECTORY_FLAG;
		nodeTable[0].fileType = DIRECTORY_FLAG;
		nodeTable[1].attrib.permissions = DIRECTORY_FLAG;
		nodeTable[1].fileType = DIRECTORY_FLAG;
		nodeTable[0].attrib.owner_id = 1;
		nodeTable[1].attrib.owner_id = 1;
		MAKE_FILE_NODE(nodeTable[0].parentNode,file_sys_id,0);
		MAKE_FILE_NODE(nodeTable[1].parentNode,file_sys_id,1); /* parent of root points to self */
		s_RootTable[0] = 0;
		s_RootTable[1] = 0;

		/* mark all entries as available & clear dir names & file names */
		for (i=2; i<MAX_TABLE_SIZE;i++) {
			nodeTable[i].fileType = AVAILABLE_NODE;
			memset(nodeTable[i].dirName,0,sizeof(nodeTable[i].dirName));
			memset(nodeTable[i].fileName,0,sizeof(nodeTable[i].fileName));
			s_RootTable[i] = 0;
		}
	} else {
		/* Open ok. Read it into the table, let read function know the backup file status */
		retval = OtvReadFile(length, retval&WRITE_BACK_FILE);
		if (retval == -1) {
			/* fatal error */
			XDEBUG_ERROR_0(0u," XTVFS:  InitialiseFsMap: Fatal error on read, aborting!!!!!");
			XTVFS_Report_XDAT(E_XDAT_TEST_XTVFS_OTVERT_MAP, E_XDAT_LOG_LEVEL_ERR ," Fatal error on read, aborting!!!!!");
			return -1;
		}
		/* Successeded to read. May need to write main file or backup according to retval. */
		b_write_table = retval;
		if (retval == 0) {
			/* If read main is OK, write same data to the backup file. */
			b_write_table = WRITE_BACK_FILE;
		}
		/*Check for file corruption */
		/* In order to check for file corruption or possiable little/big endain missmatch,
			check if one field in the table is OK. Check against a known constant */
		if (nodeTable[0].attrib.permissions == DIRECTORY_FLAG) {
			/* File OK */
			OtvFsDump();  /* scan table, print table content */
			XDBG_Printf(" XTVFS:  InitialiseFsMap: check if need to update file");
			if (OfsSync()) {
				/* need to update both files, no matter what was previous status */
				b_write_table = WRITE_BOTH_FILES;
				XDBG_Printf(" XTVFS:  InitialiseFsMap: table was updated, write back to file");
			}
            XTVFS_Report_XDAT(E_XDAT_TEST_XTVFS_OTVERT_MAP, E_XDAT_LOG_LEVEL_TRACE ," Read table succeeded");
		}
		else {
			/* If we are here file is corrupted or  wrong enadian */
			XDEBUG_ERROR_0(0u," XTVFS:  InitialiseFsMap: File corrupted !!!!!");
			XTVFS_Report_XDAT(E_XDAT_TEST_XTVFS_OTVERT_MAP, E_XDAT_LOG_LEVEL_ERR ," nodeTable[0].attrib.permissions is wrong = 0x%x should be 0x%x!!!!!",
				nodeTable[0].attrib.permissions,DIRECTORY_FLAG);
			XDAT_LOG_SetTestText (E_XDAT_TEST_XTVFS_OTVERT_MAP, "File corrupted");
			/* Try to check if wrong endianess. This can happen when running XDAT on platform with different endain. */
			/* First checxk that the size of variable is correct, otherwise the endain check will be meaningless */
			if (sizeof(nodeTable[0].attrib.permissions) == 2) {
				/* Now convert to opposite endain and check if it is the expected value (=DIRECTORY_FLAG).
				   If yes, the endain case is wrong */
				/* First get low byte and multiply by 256, meaning make it MSB instead LSB */
				high = ((long)((byte)nodeTable[0].attrib.permissions) * 256L);
				/* Now add high byte, meaning make it LSB instead MSB */
				high += *(byte*)(&nodeTable[0].attrib.permissions+1);
				if (high == DIRECTORY_FLAG) {
					XDEBUG_ERROR_0(0u," XTVFS:  InitialiseFsMap: Probably wrong endain !!!!!");
					XTVFS_Report_XDAT(E_XDAT_TEST_XTVFS_OTVERT_MAP, E_XDAT_LOG_LEVEL_ERR ," Probably wrong endain!!!!!");
					XDAT_LOG_SetTestText (E_XDAT_TEST_XTVFS_OTVERT_MAP, "Bad enadian or file corrupted");
				}
			}
			else {
				XDEBUG_ERROR_1(0u," XTVFS:  InitialiseFsMap: sizeof(nodeTable[0].attrib.permissions) is %d instead 2. Check compiler settings. !!!!!",
                    sizeof(nodeTable[0].attrib.permissions));
				XTVFS_Report_XDAT(E_XDAT_TEST_XTVFS_OTVERT_MAP, E_XDAT_LOG_LEVEL_ERR ,
				    " sizeof(nodeTable[0].attrib.permissions) is %d instead 2. Check compiler settings. !!!!!",
				    sizeof(nodeTable[0].attrib.permissions));
			}
			return retval;
		}
	}
	/* Read was OK or new table was created */
	if (b_write_table & WRITE_MAIN_FILE) {
		/* Need to write main file */
		/* Either file was just created or file need to be updated or file wasbad a need to be recovered from backup*/
		retval = OtvWriteFile(s_TableHandle,length);
		if (retval == -1) {
			/* fatal error writing main */
			XDEBUG_ERROR_0(0u," XTVFS:  InitialiseFsMap: fatal error writing main !!!!!");
			XTVFS_Report_XDAT(E_XDAT_TEST_XTVFS_OTVERT_MAP, E_XDAT_LOG_LEVEL_ERR ," Failed to write main file !!!!!");
			XDAT_LOG_SetTestText (E_XDAT_TEST_XTVFS_OTVERT_MAP, "Failed to write main file");
			return -1;
		}
	}
	if (b_write_table & WRITE_BACK_FILE) {
		/* Need to write backn file */
		/* Either file was just created or file need to be updated or file wasbad a need to be refreshed from main */
		retval = OtvWriteFile(s_TableBackupHandle,length);
		if (retval == -1) {
			/* error in backup file, report and continue */
			XDEBUG_ERROR_0(0u," XTVFS:  InitialiseFsMap: Failed to write backup file, continue without !!!!!");
			XTVFS_Report_XDAT(E_XDAT_TEST_XTVFS_OTVERT_MAP, E_XDAT_LOG_LEVEL_ERR ," Failed to write backup file, continue without");
		}
	}

	XDAT_LOG_SetTestResult (E_XDAT_TEST_XTVFS_OTVERT_MAP, XDAT_STATUS_PASS,0);
	XTVFS_Report_XDAT(E_XDAT_TEST_XTVFS_OTVERT_MAP, E_XDAT_LOG_LEVEL_TRACE ," Succeeded");
	return 0;
}
/*===========================================================================*/
int OTVW_TryRecover (int file_id)
{
	XDEBUG_DEFINE_FUNC(OTVW_TryRecover) /* automatically added */ 
	int err;

	XDBG_Printf ("XTVFS: OTVW_TryRecover started, file_id = %d\n", file_id);

	OtvwSetState(OTVW_STATE_INIT_IN_PROCESS);

	/* Disable timeout */
	OtvwSetInitTimeout (0);

	/* Run the recovery of the OTV Wrapper data bases */
	err = OtvProcessFiles();

	if (err) {
		XDEBUG_ERROR_2(0u,"XTVFS: OTVW_TryRecover failed, file_id = %d, err = %d !!!!!", file_id, err);
        OtvwSetState(OTVW_STATE_INIT_FAILED);
	}
	else {
        OtvwSetState(OTVW_STATE_INIT_NOT_INITIALISED);
		XDBG_Printf ("XTVFS: OTVW_TryRecover finished successfully, file_id = %d\n", file_id);
	}

	 return err;
}
/*===========================================================================*/
int OTVW_GetState(int file_id, OTVW_STATE *pstate)
{
	XDEBUG_DEFINE_FUNC(OTVW_GetState) /* automatically added */ 
	ARGSUSED_INT(file_id) ; 
	if (!pstate) {
		XDEBUG_ERROR_0(0u,"XTVFS: OTVW_GetState pstate = 0 !!!!! ");
		return (-1);
	}
	*pstate = s_OtvwState;
#ifdef DEBUG
	XDBG_Printf ("XTVFS: OTVW_GetState state = %d (%s)\n", s_OtvwState, OTVW_GetStateName(s_OtvwState));
#endif
	return 0;
}
/*===========================================================================*/
const char * OTVW_GetStateName (OTVW_STATE state)

{
	switch (state) {
		case OTVW_STATE_UNDEF:
			return s_StateName_Undef;

		case OTVW_STATE_WORKING:
			return s_StateName_Working;

		case OTVW_STATE_INIT_NOT_INITIALISED:
			return s_StateName_INI;

		case OTVW_STATE_INIT_IN_PROCESS:
			return s_StateName_IIP;

		case OTVW_STATE_INIT_FAILED:
			return s_StateName_IF;

		case OTVW_STATE_INIT_TIMED_OUT:
			return s_StateName_ITO;

		case OTVW_STATE_SHUTDOWN_IN_PROCESS:
			return s_StateName_SIP;

		case OTVW_STATE_FATAL_ERROR:
			return s_StateName_FE;

		case OTVW_STATE_MAX_COUNT:
			return s_StateName_MC;

		default:
			return s_StateName_ERROR;
	}
}
/*---------------------------------------------------------------------------*/
static void OtvwSetState(OTVW_STATE state)
/*!<
  \Description: Sets OTV wrapper status. Could be called any time
  \Parameters:
      \- state : in : OTV Wrapper new state
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(OtvwSetState) /* automatically added */ 
	if((state <= OTVW_STATE_UNDEF) || (state >= OTVW_STATE_MAX_COUNT)){
		XDEBUG_ERROR_1(0u,"XTVFS: OtvwSetState: state = %d >= OTVW_STATE_MAX_COUNT or state <=OTVW_STATE_UNDEF !!!!! ",state);
	}
	else {
		s_OtvwState = state;
		XDBG_Printf("XTVFS: OtvwSetState: new state = %s (%d)\n", OTVW_GetStateName(state), state);
	}
}
/*===========================================================================*/
unsigned long OTVW_GetOtvwInitDuration (int file_id)
{
	ARGSUSED_INT (file_id); 
#ifdef DEBUG
	XDBG_Printf ("XTVFS: OTVW_GetOtvwInitDuration duration = %u mSec \n", s_OTVW_Init_Duration);
#endif
	return (s_OTVW_Init_Duration);
}
/*---------------------------------------------------------------------------*/
static void SetOtvwInitDuration (unsigned long duration)
/*!<
  \Description: Sets the last OTV wrapper init duration.
  \Parameters:
      \- duration : in, init duration (mSec)
  \Returns: None.
\*---------------------------------------------------------------------------*/
{
	s_OTVW_Init_Duration = duration;

#ifdef DEBUG
	XDBG_Printf ("XTVFS: SetOtvwInitDuration duration = %u mSec \n", duration);
#endif
	return;
}

/*---------------------------------------------------------------------------*/
static void OtvwSetInitTimeout (int enable_TO)
/*!<
  \Description: Sets the OTV wrapper init timeout to the time left from the defined timeout
				value for XTVFS init to the actual time took to XTVFS init
  \Parameters: none.
		\- enable_TO : in, 1 to enable the timeout
		                   0 to disable the timeout
  \Returns: None.
\*---------------------------------------------------------------------------*/
{
	unsigned long left_timeout=0;
	unsigned long xtvfs_defined_TO, xtvfs_init_duration;

#ifdef DEBUG
	XDBG_Printf ("XTVFS: OtvwSetInitTimeout started, enable_TO = %d\n", enable_TO);
#endif

	/* Check if timeout is defined at all for XTVFS */
	xtvfs_defined_TO = XTVFS_GetXtvfsInitTimeOut(); /* Sec */
	if( enable_TO && xtvfs_defined_TO ){
		/* Timeout is defined. Check how much was used by XTVFS, and if left for OTVW the minimum defined time */
		xtvfs_init_duration = XTVFS_GetXtvfsInitDuration("a:") / 1000; /* Sec */
		if ( xtvfs_defined_TO > (xtvfs_init_duration+OTVW_MIN_TO) ) {
			left_timeout =  xtvfs_defined_TO - xtvfs_init_duration;
			XDBG_Printf ("XTVFS: OtvwSetInitTimeout : left_timeout = %u\n", left_timeout);
		}
		else {
			/* XTVFS used all the time, allow minimum timeout for OTV wrapper */
			left_timeout = OTVW_MIN_TO; /* Sec */
			XDBG_Printf ("XTVFS: OtvwSetInitTimeout : XTVFS used all time !,set to minimum left_timeout = %u\n", left_timeout);
		}
		s_TO_StartTime = X_NDS_OS_Get_Time_In_Ticks();
		s_TO_EndTime = s_TO_StartTime + left_timeout * X_NDS_OS_Time_Tick_Per_Sec();
	}
	else {
		/* No timeout */
		s_TO_StartTime = 0;
		s_TO_EndTime  = 0;
		XDBG_Printf ("XTVFS: OtvwSetInitTimeout : no timeout is required !\n");
	}

#ifdef DEBUG
	XDBG_Printf ("XTVFS: OtvwSetInitTimeout left_timeout = %u, startTime = %u, endTime = %u \n",
		left_timeout, s_TO_StartTime, s_TO_EndTime);
#endif
}
/*---------------------------------------------------------------------------*/
static int OtvwTimeIsOver(void)
/*!<
  \Description: Checks if the init process timeout has expired.
				The function handles a case of ONE potential timer overflow (we cannot handle more than one overflow, unless
				 using date and time, but these are not always available (in the various platforms) at the time this init
				 is executed.
                If the timeout has expired, it also changes the OTV Wrapper state to OTVW_STATE_INIT_TIMED_OUT.
  \Returns: 1 if time is over;
			0 if not.
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(OtvwTimeIsOver) /* automatically added */ 
	unsigned long	current_time;
	int				ret = 0;

	if( (!s_TO_StartTime) &&  (!s_TO_EndTime) ){
		/* No timeout */
		return 0;
	}

	current_time = X_NDS_OS_Get_Time_In_Ticks();

	/* We handle also cases of timer overflow (we assume up to one overflow is possible). There are 2 types of overflows:
	   1. Overflow in the calculation of s_EndTime
	   2. Overflow of the current time */
	if(s_TO_StartTime < s_TO_EndTime){
		/* No end time overflow, so if there was overflow in current time and it is smaller than the start time,
		    it means that timeout has expired. If not, if current time bigger than end time, timeout has expired */
		ret = (current_time < s_TO_StartTime) || /* current time overflow */
				( s_TO_EndTime < current_time); /* No current time overflow */
	}
	else {
		/* End time overflow. So timeout is expired if current time smaller than the start time (current time overflow)
		    and bigger than the end time */
		ret = (current_time < s_TO_StartTime) && ( s_TO_EndTime < current_time);
	}

	if(ret){
		OtvwSetState(OTVW_STATE_INIT_TIMED_OUT);
		XDEBUG_WARNING_0(0u,"XTVFS: OtvwTimeIsOver : time is over !!!");
#ifdef DEBUG
		XDBG_Printf ("XTVFS: OtvwTimeIsOver : time is over, current_time = %u, s_TO_StartTime = %u, s_TO_EndTime = %u \n",
			current_time, s_TO_StartTime, s_TO_EndTime);
#endif
	}

	return ret;
}




