/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Implementation details: Coding standards C file template

  ===========================================================================
\*****************************************************************************/
/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#ifndef __KERNEL__
#include <string.h>
#include <assert.h>
#else
#include <linux/string.h>
#endif /*__KERNEL__*/

/* project include files */
#include "xporting.h"
#include "xtvdisk.h"
#include "root_dir_cpy.h"
#include "WorkingSet.h"
#include "xbit.h"
#include "dosinode.h"


/*****************************************************************************\
 \Private Include files
\*****************************************************************************/

#include "root_dir_cpy_private.h"
#include "RootDirCpyInit_private.h"
#include "xtvfs_xdebug.h"
#include "xtvdisk.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE("RootDirCpyInit.c", XFS)
#define SECTOR_SIZE  512
#define ROOT_DIR_COPY_SUPPORT (XFS_RECOVERY_LEVEL_ROOT_DIR & XFS_RECOVERY_LEVEL)
#define LAST_NAME_CHAR (sizeof(ROOT_DIR_CPY_NAME_BASE) - 2)
#define ROOT_DIR_CPY_NAME_BUFFER_SIZE 20 
#define ROOT_DIR_CPY_NAME_DRIVE_LETTER 0
#define ROOT_DIR_CPY_PPART_LETTER_DRIVE_LETTER 0

/*****************************************************************************\
  \Constants
\*****************************************************************************/
const char rdc_ver_version_str[] = \
	{ '@', '(', '#', ')', 'X', 'T', 'V', 'F', 'S', ' ', 'R', 'D', 'C',' ',\
	'R','F','=', '0' + XTVFS_RF};

static void RootDirCpyDelete(LPARTITION *plpart);


static XTVFSSTATUS	CopySaveFirstCluster(LPARTITION *plpart, unsigned long copyFirstCluster);
static XTVFSSTATUS CopySaveFirstCluster2Sector(LPARTITION *plpart, unsigned long copyFirstCluster,
									XSECTOR sector, int offset);

static int ClustersCountCalculate(LPARTITION *plpart, unsigned long firstCluster);

static ROOT_DIR_CPY_STATUS RootDirCpySetRootSize(LPARTITION *plpart);

#if ROOT_DIR_COPY_SUPPORT		
static ROOT_DIR_CPY_STATUS RootDirCpyCheckCreate(LPARTITION *plpart);	
static void RootDirCpyGetFirstCluster(LPARTITION *plpart, unsigned long *pcopyFirstCluster, XBOOL root_is_good);
static ROOT_DIR_CPY_STATUS RootDirCpyCheckAndUse(LPARTITION *plpart, unsigned long copyFirstCluster,
						 WORKING_SET *pworkingSet);
static unsigned long RootDirCpyCreate(LPARTITION *plpart, WORKING_SET *pworkingSet);
static ROOT_DIR_CPY_STATUS RootDirCpyDuplicationTableInit(int ppartno, unsigned long copyFileFirstCluster);
static ROOT_DIR_CPY_STATUS  RootDirCpyRootIsGood(LPARTITION *plpart, XBOOL *prootIsGood);
static unsigned long GetCopyFileFirstClusterFromDiscs(LPARTITION *plpart);
static ROOT_DIR_CPY_STATUS RootDirCpyConsistent(LPARTITION *plpart, unsigned long copyFirstCluster,
												 WORKING_SET *pworkingSet);static ROOT_DIR_CPY_STATUS RootDirCpyClusterCopy(LPARTITION *plpart, unsigned long copyFirstCluster,
												 WORKING_SET *pworkingSet); static ROOT_DIR_CPY_STATUS RootDirCpyMutualFix(LPARTITION *plpart, unsigned long	copyFileFirstCluster, 
										WORKING_SET *pworkingSet); 

static unsigned long GetCopyFileFirstClusterFromDisc(LPARTITION *plpart, XSECTOR sector, int offset);
static ROOT_DIR_CPY_STATUS	RootDirCpyClusterReadBuffer(LPARTITION *plpart, unsigned long cluster, 
							    unsigned char *buffer, XSECTOR *psector);

static ROOT_DIR_CPY_STATUS RootDirCpyReadFromBothClusters(LPARTITION *plpart, unsigned long	copyCluster, 
									unsigned long	rootCluster, WORKING_SET *pworkingSet, unsigned char** pbuffer);
static ROOT_DIR_CPY_STATUS RootDirCpyWriteToBothClusters(LPARTITION *plpart, unsigned long		copyCluster, 
								unsigned long	rootCluster, WORKING_SET *pworkingSet, unsigned char* pbuffer);
static ROOT_DIR_CPY_STATUS RootDirCpyClusterCompare(LPARTITION *plpart, WORKING_SET *pworkingSet);
static XBOOL IsLastSector (unsigned char *buffer);


static ROOT_DIR_CPY_STATUS	RootDirCpyClusterRead(LPARTITION *plpart, unsigned long cluster, FILE_STATE *pstate,
												  unsigned long *bad_sectors_cnt); 
static XSTATUS RootDirCpyClusterReadWhole(LPARTITION *plpart, unsigned long cluster,
										XSECTOR sector, unsigned char *buffer);
static ROOT_DIR_CPY_STATUS RootDirCpyWriteToCluster(LPARTITION *plpart, unsigned long	cluster, 
						    FILE_STATE * pstate, unsigned char* buffer);
static ROOT_DIR_CPY_STATUS RootDirCpyMutualFixCluster(LPARTITION *plpart, unsigned long	copyCluster, 
						      unsigned long	rootCluster, WORKING_SET *pworkingSet);
#endif
/*****************************************************************************\
  \Variables
\*****************************************************************************/

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/


void GetRootDirCopyName (PHPARTITION *phpart, char * copy_name) 
{
	strcpy(copy_name,ROOT_DIR_CPY_NAME_BASE);
	copy_name[LAST_NAME_CHAR] += XTVFS_RF;
	copy_name[ROOT_DIR_CPY_NAME_DRIVE_LETTER] = phpart->ppart_letter[ROOT_DIR_CPY_PPART_LETTER_DRIVE_LETTER]; 
}

/*---------------------------------------------------------------------------*/
/*!<
  \Description: Initialize RootDirCpy subsystem:
Check, if the Root copy is supported for the ppartno 
	Yes.Check if copy exist (copy exists is either to find its inode in the root itself or if it is corrupted in the backup sectors). 
		Yes: check consistency of root and copy and mark bad sectors. Are they consistent? 
			Yes. Do they have bad sectors in the same location? 
				No, fix bad sectors in both root and copy, and continue to run. 
					If there are IO errors during fix
						If it is read error
							fail XTVFS init
						No.
							if there are bad sectors in the root cluster
								fail XTVFS init
							No. Delete all copy traces and Run without copy.
				Yes, fix the other bad sectors, and fail XTVFS init. 
			No: copies are not consistent, copy cannot be used to recover. Delete it and continue with No copy brunch
		No: Are there bad sectors in root? 
			Yes. Fail XTVFS init. 
			No. Try to create the copy. Succeeded ? 
				Yes - continue to run. 
				No - continue to run without copy.
		Create the duplication table. 
			Loop over all root clusters 
				Add to duplication table the respective clusters start of root and its copy
		Update Sectors: write the first copy cluster number.
	No. Delete copy if exists and zero up sectors.

Note:   1. Maximum MAX_ROOT_SIZE root clusters are backed.	
		2. Could be run only in Init time. 

  \Parameters: 
      \- ppartno : ppart number
  \Returns: 
	ROOT_DIR_CPY_STATUS_OK - could continue to work, possibly without root copy
	ROOT_DIR_CPY_STATUS_BAD_SECTOR - Not fixable bad sector in the root.
	ROOT_DIR_CPY_STATUS_TIMEOUT    - Need more time then allocated
	ROOT_DIR_CPY_STATUS_NOT_SUPPORTED - bad ppartno;
\*---------------------------------------------------------------------------*/
ROOT_DIR_CPY_STATUS RootDirCpyInit(int ppartno)
{
	ROOT_DIR_CPY_STATUS	stat = ROOT_DIR_CPY_STATUS_NOT_SUPPORTED;
	LPARTITION			*plpart = 0;
	XTVFSSTATUS			xstat;
 #if XTVFS_RF > 0
	XTVFSSTATUS         xstat1;
	int			        rf;		/* roll forward number */
	char		        old_copy_name[ROOT_DIR_CPY_NAME_BUFFER_SIZE] = ROOT_DIR_CPY_NAME_BASE;
 #endif
 XDEBUG_DEFINE_FUNC(RootDirCpyInit);
    
	/* Get Pointer to the structure of data partition */
	plpart = pc_prtno2prt(ppartno,DATA_PARTITION,TRUE); 
	XERR_GO(NULL != plpart);

	XDEBUG_LOW_REPORT_1(0u, " %s", rdc_ver_version_str);
	XDEBUG_LOW_REPORT_1(0u, " ppartno = %d started. ",ppartno);

	/* set root size for chkdsk */
	stat = RootDirCpySetRootSize(plpart);
#if ROOT_DIR_COPY_SUPPORT
	XDEBUG_LOW_REPORT_0(0u, " Root copy is supported ");
	XERR_GO(ROOT_DIR_CPY_STATUS_OK == stat);
	xstat = XtvfsClusterBufferInit(ppartno);
	if(xstat){
		XDEBUG_ERROR_1(0u, "XtvfsClusterBufferInit failed, ppartno = %d  ",ppartno);
	} else {	/* check and try fix root and copy */
		stat = RootDirCpyCheckCreate(plpart);
		XERR_GO(ROOT_DIR_CPY_STATUS_ERROR != stat);
	}
	/* Delete all previous root copy versions for case of roll forward */
#if	XTVFS_RF > 0
	OS_CLAIM_LOG_LPART(SEM_INDEX(ppartno,LPART_TYPE(plpart)))
	for(rf = 0; rf < XTVFS_RF; rf++){
		xstat1 = pc_unlink(old_copy_name, -1);	
		if((0 != xstat1) && (XTVFS_E_NOENT != xstat1)){
			XDEBUG_ERROR_1(0u, "failed to delete old copy file %s ", old_copy_name);
		}
		old_copy_name[LAST_NAME_CHAR]++;
	}
	OS_RELEASE_LOG_LPART(SEM_INDEX(ppartno,LPART_TYPE(plpart)))
#endif /* XTVFS_RF > 0 */
#else
	xstat = 1;	/* to make it to delete copy */
#endif  /* !ROOT_DIR_COPY_SUPPORT */
	if(xstat ){
		XDEBUG_WARNING_0(0u, "Root copy is not supported	");
		RootDirCpyDelete(plpart);
	}
	
XDEBUG_EXIT_POINT
	if (stat) {
		XTVFS_Report_XDAT(E_XDAT_TEST_XTVFS_ROOT_DIR, E_XDAT_LOG_LEVEL_ERR , " Failed, stat=0x%x",stat);
	}
	else {
		XTVFS_Report_XDAT(E_XDAT_TEST_XTVFS_ROOT_DIR, E_XDAT_LOG_LEVEL_TRACE , " Succeeded");
	}
	return stat;
}

#if ROOT_DIR_COPY_SUPPORT
/*---------------------------------------------------------------------------*/
/*!<
  \Description: Try to provide consistent copy:
Check if copy exist (copy exists is either to find its inode in the root itself or if it is corrupted in the backup sectors 65 and 66). 
	Yes: check consistency of root and copy and mark bad sectors. Are they consistent? 
		Yes. Do they have bad sectors in the same location? 
				No, fix bad sectors in both root and copy, and continue to run. 
				Yes, fix the other bad sectors (?), see open issues about how to fix the root without the copy. If fix allowed, fix also the copy and continue. If not, fail XTVFS init. 
			Check, if poiner to copy exists in the root. If not - add.
		No: copies are not consistent, copy cannot be used to recover. Delete it and go to No copy.
	No: Are there bad sectors in root? 
			Yes. Fail XTVFS init.See open issues about how to handle errors in root. 
		No. Try to create the copy. Succeeded ? 
			Yes - continue to run. 
			No - If root OK (i.e. no bad sectors), continue to run.
Create the table.
Update Sectors 
  \Parameters: 
      \- ppartno : 
  \Returns: 
	ROOT_DIR_CPY_STATUS_OK - has consistent copy
	or ored bitmap of:
	ROOT_DIR_CPY_STATUS_BAD_SECTOR - Not fixable bad sector in the root.
	ROOT_DIR_CPY_STATUS_TIMEOUT    - Need more time then allocated
	ROOT_DIR_CPY_STATUS_ERROR	   - In case of bug
\*---------------------------------------------------------------------------*/
static ROOT_DIR_CPY_STATUS RootDirCpyCheckCreate(LPARTITION *plpart)
{
	XDEBUG_DEFINE_FUNC(RootDirCpyCheckCreate) /* automatically added */ 
	unsigned long		copy_first_cluster = 0;
	ROOT_DIR_CPY_STATUS	stat = ROOT_DIR_CPY_STATUS_OK;
	WORKING_SET			working_set ;
	int					fatal_error = 0;
    int                 ppartno = LPART_TO_PPART_NUMBER(plpart);
	XBOOL               xdat_relevant;
	XBOOL	            root_is_good = XFALSE;

	stat = WorkingSetInit(LPART_TO_PPART_NUMBER(plpart),&working_set);
	if(stat){
			XDBG_Printf ("\n RootDirCpyCheckCreate: WorkingSetInit failed. return stat = 0x%x\n", stat);
			assert(0);
			return ROOT_DIR_CPY_STATUS_ERROR;
	}
	/* Check if root is good */
	stat = RootDirCpyRootIsGood(plpart,&root_is_good);
	if (stat != ROOT_DIR_CPY_STATUS_OK)
	{
		return stat;
	}

	/* Check if copy exist */
	RootDirCpyGetFirstCluster(plpart, &copy_first_cluster,root_is_good);

	/* have copy - check & use */ 
	if(copy_first_cluster){	

		stat = RootDirCpyCheckAndUse(plpart, copy_first_cluster, &working_set);

		XDBG_Printf ("\n RootDirCpyCheckCreate: RootDirCpyCheckAndUse return stat = 0x%x\n", stat);
		fatal_error = stat & (ROOT_DIR_CPY_STATUS_BAD_SECTOR | ROOT_DIR_CPY_STATUS_TIMEOUT);
		if(fatal_error){
			XDEBUG_ERROR_2(0u," RootDirCpyCheckCreate: ppartno = %d fatal error. stat = 0x%x !!!!! ", 
				ppartno, stat);

			WorkingSetFree(LPART_TO_PPART_NUMBER(plpart),&working_set);
			XDAT_LOG_SetTestResult (E_XDAT_TEST_XTVFS_ROOT_DIR, XDAT_STATUS_FAIL,stat);
			if (fatal_error&ROOT_DIR_CPY_STATUS_BAD_SECTOR) {
				XTVFS_Report_XDAT(E_XDAT_TEST_XTVFS_ROOT_DIR, E_XDAT_LOG_LEVEL_ERR , " Same bad sector in both copies. stat=0x%x !!!!!",stat);
				XDAT_LOG_SetTestText (E_XDAT_TEST_XTVFS_ROOT_DIR, "Same bad sector in both copies");
			}
			else {
				XTVFS_Report_XDAT(E_XDAT_TEST_XTVFS_ROOT_DIR, E_XDAT_LOG_LEVEL_ERR , " Root dir handling timeout. stat=0x%x !!!!!",stat);
				XDAT_LOG_SetTestText (E_XDAT_TEST_XTVFS_ROOT_DIR, "Root dir handling timeout");
			}
			return stat;
		}
		if(stat){	/* copy was not consistent, so it was deleted */
			copy_first_cluster = 0;
			XDBG_Printf ("\n RootDirCpyCheckCreate: copy was not consistent, so it was deleted\n");
			XTVFS_Report_XDAT(E_XDAT_TEST_XTVFS_ROOT_DIR, E_XDAT_LOG_LEVEL_WARN , " copy was not consistent, so it was deleted stat=0x%x !!!!!",stat);
		}
	}
	/* if copy doesn't exist - check the root and try to copy */
	if(!(copy_first_cluster )){	
		XTVFS_Report_XDAT(E_XDAT_TEST_XTVFS_ROOT_DIR, E_XDAT_LOG_LEVEL_WARN , " Root dir copy does not exist!!!!!");

		if(root_is_good){/* backup root - create copy */
			XDAT_ENGINE_IsTestRelevant(E_XDAT_TEST_XTVFS_INIT, &xdat_relevant);
			if (XFALSE == xdat_relevant) {
				copy_first_cluster = RootDirCpyCreate(plpart, &working_set);
				XDBG_Printf ("\n RootDirCpyCheckCreate: RootDirCpyCreate returned copy_first_cluster = %d \n", copy_first_cluster);
			}
		}
		else{ /* No copy found, and root is damaged */
			XTVFS_Report_XDAT(E_XDAT_TEST_XTVFS_ROOT_DIR, E_XDAT_LOG_LEVEL_ERR , " Bad sector in root and no backup, stat=0x%x !!!!!",stat);
			XDAT_LOG_SetTestResult (E_XDAT_TEST_XTVFS_ROOT_DIR, XDAT_STATUS_FAIL,stat);
			XDAT_LOG_SetTestText (E_XDAT_TEST_XTVFS_ROOT_DIR, "Bad sector in root and no backup");
		}
	}
	/* if have the copy - init the duplication table and update the sectors */
	if(copy_first_cluster){

		stat = RootDirCpyDuplicationTableInit(ppartno, copy_first_cluster);
		if(stat){
			/*could not support root copy */
			copy_first_cluster = 0;
			XTVFS_Report_XDAT(E_XDAT_TEST_XTVFS_ROOT_DIR, E_XDAT_LOG_LEVEL_WARN , " Could not create root copy stat=0x%x !!!!!",stat);
		} 
		else { /* OK */ 
			CopySaveFirstCluster(plpart, copy_first_cluster);	/* don't check error state - nothing to do */
		}
	} 	
	/* Create copy didnot succeed */
	if(!copy_first_cluster){
		/* erase all traces from copy */
		RootDirCpyDelete(plpart);
	}

	WorkingSetFree(LPART_TO_PPART_NUMBER(plpart),&working_set);
	XDBG_Printf ("\n RootDirCpyCheckCreate: returned stat = %d copy_first_cluster = %u\n", stat, copy_first_cluster);
	return stat ;
}

/*---------------------------------------------------------------------------*/
static void RootDirCpyGetFirstCluster(LPARTITION *plpart, unsigned long *pcopyFirstCluster , XBOOL root_is_good)
/*!<
  \Description: Get the copy file first cluster.
	1. Try to find copy in the root.
	2. If failed - check bad sectors in the root.
	3. If the root has bad sectors  - try to find copy cluster number in the special sectors 
  \Parameters: 
      \- plpart : 
	  \- pcopyFirstCluster : out :copy file first cluster if the Copy File Exists, 0 - otherwise 
  \Returns: 
  ROOT_DIR_CPY_STATUS_OK    - on success
  ROOT_DIR_CPY_STATUS_ERROR - in case of bug
\*---------------------------------------------------------------------------*/
{
	DROBJ				*pcopyFileObj;
	unsigned long		copy_file_first_cluster = 0;

	/*Try to get copy in root*/
	pcopyFileObj = RootDirCopyGet(plpart);
	if(pcopyFileObj){	/* found copy in the root */
		copy_file_first_cluster = pcopyFileObj->finode->fcluster | ((dword)pcopyFileObj->finode->fclusterhi << 16);
		pc_freeobj(pcopyFileObj);
	} 
	else {					/* if not found copy in the root */
		if(!root_is_good){	/* if root is dameged, get the copy from special sectors */
			copy_file_first_cluster = GetCopyFileFirstClusterFromDiscs(plpart);
		}
	}
	XDBG_Printf(" XTVFS:RootDirCpyGetFirstCluster : return copy_file_first_cluster = %u\n", copy_file_first_cluster);
	*pcopyFirstCluster = copy_file_first_cluster;
}

/*---------------------------------------------------------------------------*/
static ROOT_DIR_CPY_STATUS RootDirCpyCheckAndUse(LPARTITION *plpart, unsigned long copyFirstCluster,
												 WORKING_SET *pworkingSet)
/*!<
  \Description: check consistency of root and copy and if it is OK, respectivlely fix them
	Check consistency of root and copy and mark bad sectors. Are they consistent? 
		Yes. fix bad sectors in both root and copy, if bad sectors in different locations.
			if they have bad sectors in the same location? 
				Yes, Return error after fixing all possible sectors
		No: copies are not consistent, copy cannot be used to recover. Delete it.
  \Parameters: 
      \- plpart : 
      \- copyFirstCluster : 
  \Returns: 
	ROOT_DIR_CPY_STATUS_OK - has consistent copy
	ROOT_DIR_CPY_STATUS_BAD_SECTOR - Not fixable bad sector in the root.
	ROOT_DIR_CPY_STATUS_NO_COPY - Copy file doesn't exist (was inconsistent )
	ROOT_DIR_CPY_STATUS_TIMEOUT    - Need more time then allocated
	ROOT_DIR_CPY_STATUS_ERROR		 in case of bug
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(RootDirCpyCheckAndUse) /* automatically added */ 
	ROOT_DIR_CPY_STATUS	stat = ROOT_DIR_CPY_STATUS_OK;
	int					rootOK, copyOK, bad_sector_in_both_copies;

	stat = RootDirCpyConsistent(plpart, copyFirstCluster, pworkingSet);
	XDBG_Printf ("\n RootDirCpyCheckAndUse: RootDirCpyConsistent returned stat = 0x%x \n", stat);
	if(ROOT_DIR_CPY_STATUS_TIMEOUT & stat){
		XDEBUG_ERROR_0(0u," RootDirCpyCheckAndUse: Time out !!!!! ");
		return ROOT_DIR_CPY_STATUS_TIMEOUT;
	}
	bad_sector_in_both_copies = stat & ROOT_DIR_CPY_STATUS_BAD_SECTOR; /* double bad sectors in same places */
	if(!(stat & (~ROOT_DIR_CPY_STATUS_BAD_SECTOR))){ /* if there is no other errors */
		/* copy is consistent (possibly with fatal bad sectors) check each file sate */
		WorkingSetFilesAreOK(pworkingSet, &rootOK, &copyOK); 
		XDBG_Printf ("\n RootDirCpyCheckAndUse: rootOK = %d, copyOK = %d \n", rootOK, copyOK);

		if(rootOK != copyOK){ /* one is OK */
			stat = RootDirCpyClusterCopy(plpart, copyFirstCluster, pworkingSet);
		} else if((!rootOK) && (!copyOK)){	/* none is OK, bad sectors in both files, but possibly not in the same places */
			stat = RootDirCpyMutualFix(plpart, copyFirstCluster, pworkingSet);
		}
	}  
	if(stat & (~ROOT_DIR_CPY_STATUS_BAD_SECTOR)){
	     /* copy is inconsystent */
		XDEBUG_ERROR_0(0u," XTVFS:RootDirCpyCheckFix: copy is inconsystent !!!!!");
		/* erase all traces from copy */
		RootDirCpyDelete(plpart);	
	}
	if(bad_sector_in_both_copies){
		XDEBUG_ERROR_0(0u," RootDirCpyCheckAndUse: bad_sector_in_both_copies!!!!! ");
		return ROOT_DIR_CPY_STATUS_BAD_SECTOR;
	}
	XDBG_Printf ("\n RootDirCpyCheckAndUse returned stat = %d \n", stat);
	return stat;
}


/*---------------------------------------------------------------------------*/
static unsigned long RootDirCpyCreate(LPARTITION *plpart, WORKING_SET *pworkingSet)
/*!<
  \Description: Create copy and write root to it
  Precondition: Root is OK
  \Parameters: 
      \- plpart : 
      \- pworkingSet : 

  \Returns: 
	If succeed - return the first copy cluster number.
	If failed - 0.

\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(RootDirCpyCreate) /* automatically added */ 
	PCFD			pfd;
	XTVFSSTATUS		stat;
	int				clusters_count, i;
	unsigned long	root_cluster, copy_cluster, copy_first_cluster;
	XSECTOR         sector;
	FILE_STATE		*proot_state = &pworkingSet->RootState;
	unsigned char*	cluster_buffer = proot_state->ClusterBuffer;
	PC_FILE*		pfile;
	FINODE*			pinode;
	XI64			n_bytes, possibleExtention;
	ROOT_DIR_CPY_STATUS rstat;
	XSTATUS			xstat;
	char			copy_name[ROOT_DIR_CPY_NAME_BUFFER_SIZE] = ROOT_DIR_CPY_NAME_BASE;

	copy_name[LAST_NAME_CHAR] += XTVFS_RF;
	copy_name[ROOT_DIR_CPY_NAME_DRIVE_LETTER] = plpart->phpart->ppart_letter[ROOT_DIR_CPY_PPART_LETTER_DRIVE_LETTER]; 

	OS_RELEASE_LOG_LPART(SEM_INDEX(LPART_TO_PPART_NUMBER(plpart),LPART_TYPE(plpart)));
	pc_ifree(LPART_TO_PPART_NUMBER(plpart),LPART_TYPE(plpart));
	stat = po_open(copy_name, PO_CREAT | PO_WRONLY, 0, -1, &pfd);
	OS_CLAIM_LOG_LPART(SEM_INDEX(LPART_TO_PPART_NUMBER(plpart),LPART_TYPE(plpart)));
	ASSERT_OR_PRINT_NO_DISK(!stat);
	if(stat){
		XDEBUG_ERROR_1(0u," XTVFS:RootDirCpyCreate: po_open failed, stat = 0x%x!!!!!", stat);
		return 0; 
	}
	/* allocate copy */
	root_cluster	= pc_sec2cluster(plpart, GET_ROOTBLOCK(plpart));
	clusters_count	= ClustersCountCalculate(plpart, root_cluster);
	if(clusters_count > MAX_ROOT_SIZE) {
		clusters_count = MAX_ROOT_SIZE;
	}
	XI64SetLong(&n_bytes, 0, clusters_count * plpart->bytespcluster);
	OS_RELEASE_LOG_LPART(SEM_INDEX(LPART_TO_PPART_NUMBER(plpart),LPART_TYPE(plpart)));
	stat = po_extend_file(pfd, &n_bytes, 0, PC_FIRST_FIT, 0, &possibleExtention);
	if(stat){
		XDEBUG_ERROR_2(0u," XTVFS:RootDirCpyCreate : po_extend_file failed to allocate %d clusters for root copy, stat = 0x%x!!!!!",
			clusters_count, stat);
		po_close(pfd);
		OS_CLAIM_LOG_LPART(SEM_INDEX(LPART_TO_PPART_NUMBER(plpart),LPART_TYPE(plpart)));
		return 0; 
	} 
	OS_CLAIM_LOG_LPART(SEM_INDEX(LPART_TO_PPART_NUMBER(plpart),LPART_TYPE(plpart)));
	pfile = pc_fd2file(pfd, 0);
	pinode = pfile->pobj->finode;
	copy_cluster = pc_finode_cluster(plpart, pinode);
	OS_RELEASE_LOG_LPART(SEM_INDEX(LPART_TO_PPART_NUMBER(plpart),LPART_TYPE(plpart)));
	po_close(pfd);
	po_flush_partition(LPART_TO_PPART_NUMBER(plpart));
	OS_CLAIM_LOG_LPART(SEM_INDEX(LPART_TO_PPART_NUMBER(plpart),LPART_TYPE(plpart)));
	/* write to copy */
	copy_first_cluster = copy_cluster;
	for(i = 0; (i < MAX_ROOT_SIZE) && (root_cluster != 0); root_cluster = pc_clnext(plpart, root_cluster), i++){

		rstat = RootDirCpyClusterReadBuffer(plpart, root_cluster, proot_state->ClusterBuffer, &sector);
		if(rstat){ 
			XDEBUG_ERROR_2(0u," XTVFS:RootDirCpyCreate: RootDirCpyClusterReadBuffer sector " XSECTOR_FORMAT_STRING  "  failed, rstat = 0x%x!!!!!", 
				sector, rstat);
			return 0;
		}
		if(copy_cluster){
			sector = pc_cl2sector(plpart, copy_cluster);
			xstat = MapLba(LPART_TO_PPART_NUMBER(plpart), &sector, ROOT_CLUSTER_SIZE);
			{	if(xstat){
					XDEBUG_ERROR_1(0u," RootDirCpyCreate: MapLba starting " XSECTOR_FORMAT_STRING " failed !!!!!",sector);
					assert(0);
					return 0;
			}	}

			xstat = root_dir_devio_write(LPART_TO_PPART_NUMBER(plpart), sector, cluster_buffer, ROOT_CLUSTER_SIZE);
			if(xstat){ 
				XDEBUG_ERROR_2(0u," XTVFS:RootDirCpyCreate: root_dir_devio_write sector " XSECTOR_FORMAT_STRING  " failed, xstat = 0x%x!!!!!", 
					sector, xstat);
				return 0;
			}
			copy_cluster = pc_clnext(plpart, copy_cluster); 
		} else {
			XDBG_Printf(" XTVFS:RootDirCpyCreate: wrong copy size\n");
			assert(0);
			return 0;
		}
	}
	XDBG_Printf(" XTVFS:RootDirCpyCreate: return copy_first_cluster = %u\n", copy_first_cluster);
	return copy_first_cluster;
}

/*---------------------------------------------------------------------------*/
static ROOT_DIR_CPY_STATUS RootDirCpyDuplicationTableInit(int ppartno, unsigned long copyFileFirstCluster)
/*!<
  \Description: Duplication Table Initialisation
  \Parameters: 
      \- ppartno : 
      \- copyFileFirstCluster : 
  \Returns: ROOT_DIR_CPY_STATUS_OK on success
			ROOT_DIR_CPY_STATUS_NO_DISC_SPACE if (the data partition of) the disc is full
			ROOT_DIR_CPY_STATUS_ERROR on bug
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(RootDirCpyDuplicationTableInit) /* automatically added */ 
	LPARTITION          *plpart;
	unsigned			long root_cluster, copy_cluster;
	unsigned			long root_first_cluster;
	ROOT_DIR_CPY_STATUS stat = ROOT_DIR_CPY_STATUS_OK;

	DuplicationTableZero(ppartno);
    /* Get Pointer to the structure of data partition */
	plpart = pc_prtno2prt(ppartno,DATA_PARTITION,TRUE); 
	root_first_cluster	= pc_sec2cluster(plpart, GET_ROOTBLOCK(plpart));
	{	if(!(plpart && root_first_cluster)){
			XDEBUG_ERROR_2(0u," XTVFS:RootDirCpyDuplicationTableInit : plpart = %p, root_first_cluster = %lu !!!!", plpart, root_first_cluster);
			assert(0);
			return ROOT_DIR_CPY_STATUS_ERROR;
	}	}
	copy_cluster = copyFileFirstCluster;
	for(root_cluster = root_first_cluster; 
		(stat == ROOT_DIR_CPY_STATUS_OK) && (root_cluster != 0) && (copy_cluster != 0); 
		root_cluster = pc_clnext(plpart, root_cluster), copy_cluster = pc_clnext(plpart, copy_cluster))
	{
		stat = RootDirCpyAddCluster(ppartno, root_cluster, copy_cluster);
	}
	{	if(ROOT_DIR_CPY_STATUS_NO_RAM == stat){	/* Duplication table is full, but we continue to use the copy */
			XDEBUG_ERROR_0(0u," XTVFS:RootDirCpyDuplicationTableInit : Duplication table is full, but we continue to use the copy!!!!");
			stat = ROOT_DIR_CPY_STATUS_OK;
	}	}
	if(stat){ /* error in the Duplication table building - copy is going to be deleted, zero the dupl. table */ 
		DuplicationTableZero(ppartno);
		XDEBUG_ERROR_0(0u," XTVFS:RootDirCpyDuplicationTableInit : error in the Duplication table building - copy is going to be deleted!!!!");
	}
	return stat;
}


/*---------------------------------------------------------------------------*/
static ROOT_DIR_CPY_STATUS  RootDirCpyRootIsGood(LPARTITION *plpart, XBOOL *prootIsGood)
/*!<
  \Description: Check, if Root has bad sectors
  \Parameters: 
      \- plpart : 
	  \-prootIsGood: out : 1 , if root doesn't have bad sectors;
							0	if root has bad sectors
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(RootDirCpyRootIsGood) /* automatically added */ 
	ROOT_DIR_CPY_STATUS stat;
	unsigned long root_cluster;
	XSECTOR       sector;
	unsigned char	*buffer;

	/* allocate buffer */
	stat = ClusterBufferAllocate(LPART_TO_PPART_NUMBER(plpart),&buffer, 1);
	if(stat){
		XDEBUG_ERROR_0(0u," XTVFS:RootDirCpyRootIsGood: ClusterBufferAllocate failed!!!!!");
		return stat;
	}
	/* first root cluster */
	root_cluster = pc_sec2cluster(plpart, GET_ROOTBLOCK(plpart));

	for(;  (!stat) && (root_cluster != 0); root_cluster = pc_clnext(plpart, root_cluster)){
		stat = RootDirCpyClusterReadBuffer(plpart, root_cluster, buffer, &sector);
	}
	
	if (!stat) { 
		*prootIsGood = XTRUE;
	} else {
		*prootIsGood = XFALSE ; 
	}
	/* free buffer */
	ClusterBufferFree(LPART_TO_PPART_NUMBER(plpart),&buffer, 1);

	return ROOT_DIR_CPY_STATUS_OK;
}

/*---------------------------------------------------------------------------*/
static unsigned long GetCopyFileFirstClusterFromDiscs(LPARTITION *plpart)
/*!<
  \Description: read the first copy file cluster number from the disc.
                    No recovery is done here - later RootDirCpyCheckCreate will call CopySaveFirstCluster.
  \Parameters: 
      \- plpart : 
  \Returns: first vaid copy_file_first_cluster sector from the three by this order: original, backup and 4k backup.
               if non is vaild , return 0.
\*---------------------------------------------------------------------------*/
{
	unsigned long copy_file_first_cluster = 0;

	/* chose the first vaid sector from the three by this order: original, backup and 4k backup */
	copy_file_first_cluster = GetCopyFileFirstClusterFromDisc(plpart, ROOT_COPY_START_CLUSTER_SAVE_SECTOR,
	/* original is bad/corrupted */														ROOT_COPY_START_CLUSTER_DISC_OFFSET);
	if (!copy_file_first_cluster){
		copy_file_first_cluster = GetCopyFileFirstClusterFromDisc(plpart, ROOT_COPY_START_CLUSTER_SAVE_SECTOR_BACKUP,
																	ROOT_COPY_START_CLUSTER_DISC_OFFSET_BACKUP);
		/* backup is bad/corrupted, try 4k backup */		
		if (!copy_file_first_cluster){
			copy_file_first_cluster = GetCopyFileFirstClusterFromDisc(plpart, ROOT_COPY_START_CLUSTER_SAVE_SECTOR_FOUR_K_BACKUP,
																	ROOT_COPY_START_CLUSTER_DISC_OFFSET_BACKUP);
		}
	}	
	return copy_file_first_cluster;
}

/*---------------------------------------------------------------------------*/
static ROOT_DIR_CPY_STATUS RootDirCpyConsistent(LPARTITION *plpart, unsigned long copyFirstCluster,
												 WORKING_SET *pworkingSet)
/*!<
  \Description: Check consistency of root and copy and mark bad sectors, sets workingSet size 
  \NOTE maximum MAX_ROOT_SIZE root clusters could be backed.	
  \Parameters: 
      \- plpart : 
      \- copyFirstCluster : 
      \- pworkingSet : 
	  postcondition: pworkingSet is built.
  \Returns: 
	ROOT_DIR_CPY_STATUS_OK -  copy is consistent
	ROOT_DIR_CPY_STATUS_NO_COPY - copy is not consistent
	ROOT_DIR_CPY_STATUS_BAD_SECTOR - Not fixable bad sector in the root 
	ROOT_DIR_CPY_STATUS_NO_RAM - no RAM for bitmap files								
	ROOT_DIR_CPY_STATUS_TIMEOUT    - Need more time then allocated
	ROOT_DIR_CPY_STATUS_ERROR - bug
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(RootDirCpyConsistent) /* automatically added */ 
	unsigned long		root_cluster, copy_cluster, root_first_cluster;
	ROOT_DIR_CPY_STATUS stat = ROOT_DIR_CPY_STATUS_OK;
	FILE_STATE			*proot_state = &pworkingSet->RootState,
						*pcopy_state = &pworkingSet->CopyState;
	int					root_clusters_count, copy_clusters_count, i, bad_sector_in_both_copies = 0;
	const int			fatal_error = ROOT_DIR_CPY_STATUS_ERROR | ROOT_DIR_CPY_STATUS_TIMEOUT;
	unsigned long       bad_sectors_cnt = 0, root_bad_sectors = 0, copy_bad_sectors = 0;

	/* calculate sizes */
	root_first_cluster	= pc_sec2cluster(plpart, GET_ROOTBLOCK(plpart));
	root_clusters_count = ClustersCountCalculate(plpart, root_first_cluster);
	if(root_clusters_count > MAX_ROOT_SIZE){
		XDEBUG_ERROR_2(0u," RootDirCpyConsistent: root_clusters_count = %d > MAX_ROOT_SIZE =%d. !!!!!",
			root_clusters_count, MAX_ROOT_SIZE);
		root_clusters_count = MAX_ROOT_SIZE;
	}
	stat = WorkingSetSize(LPART_TO_PPART_NUMBER(plpart),pworkingSet, root_clusters_count);
	if(stat){
		XDEBUG_ERROR_1(0u," RootDirCpyConsistent: WorkingSetSize returned stat = %d !!!!!", stat);
		return stat;
	}
	copy_clusters_count = ClustersCountCalculate(plpart, copyFirstCluster);
	if(root_clusters_count != copy_clusters_count){
		XDEBUG_ERROR_2(0u, "RootDirCpyConsistent: root_clusters_count = %d != copy_clusters_count = %d !!!!!",
						root_clusters_count, copy_clusters_count);
		return ROOT_DIR_CPY_STATUS_NO_COPY;		/* files of different size are NOT consistent */
	}
	WorkingSetInitClusterPosition(pworkingSet);
	/* read - compare loop */
	for(i = 0, root_cluster = root_first_cluster, copy_cluster = copyFirstCluster; 
	    (i < root_clusters_count) && (root_cluster != 0) && (copy_cluster != 0) ; 
		i++, copy_cluster = pc_clnext(plpart, copy_cluster), root_cluster = pc_clnext(plpart, root_cluster))
	{
		/* read root */
		bad_sectors_cnt = 0;
		FileStateSetCluster(proot_state, root_cluster);
		stat = RootDirCpyClusterRead(plpart, root_cluster, proot_state,&bad_sectors_cnt);
		if(fatal_error & stat){
			XDEBUG_ERROR_1(0u," RootDirCpyConsistent: RootDirCpyClusterRead fatal error stat = %d !!!!!", stat);
			break;
		}
		root_bad_sectors += bad_sectors_cnt;
		/* read copy */
		bad_sectors_cnt = 0;
		FileStateSetCluster(pcopy_state, copy_cluster);
		stat = RootDirCpyClusterRead(plpart, copy_cluster, pcopy_state, &bad_sectors_cnt);
		if(fatal_error & stat){
			XDEBUG_ERROR_1(0u," RootDirCpyConsistent: RootDirCpyClusterRead fatal error stat = %d !!!!!", stat);
			break;
		}
		copy_bad_sectors += bad_sectors_cnt;
		/* compare content */
		stat = RootDirCpyClusterCompare(plpart, pworkingSet);
		bad_sector_in_both_copies |= (stat & ROOT_DIR_CPY_STATUS_BAD_SECTOR);
		if((stat & (~ROOT_DIR_CPY_STATUS_BAD_SECTOR)) == ROOT_DIR_CPY_STATUS_OK){
			if(i < root_clusters_count - 1){
				WorkingSetNextClusterPosition(pworkingSet, 0);
			}
		} else{
			XDEBUG_ERROR_1(0u," RootDirCpyConsistent: RootDirCpyClusterCompare return stat = %d !!!!!", stat);
			break;
		}
	}

	stat |= bad_sector_in_both_copies;
	XDBG_Printf("\n RootDirCpyConsistent: return stat = 0x%x \n", stat);
	if (root_bad_sectors) {
		XTVFS_Report_XDAT(E_XDAT_TEST_XTVFS_ROOT_DIR, E_XDAT_LOG_LEVEL_ERR , " Bad sectors in root, count=%d !!!!!",root_bad_sectors);
	}
	if (copy_bad_sectors) {
		XTVFS_Report_XDAT(E_XDAT_TEST_XTVFS_ROOT_DIR, E_XDAT_LOG_LEVEL_ERR , " Bad sectors in copy, count=%d !!!!!",copy_bad_sectors);
	}
	return stat;
}

/*---------------------------------------------------------------------------*/
static ROOT_DIR_CPY_STATUS RootDirCpyClusterCopy(LPARTITION *plpart, unsigned long copyFirstCluster,
												 WORKING_SET *pworkingSet) /*x*/
/*!<
  \Description: Repeir root or its copy, copying the other
  \Precondition: Other doesn't have bad sectors.
				Current cluster in the Working Set is the last one.
  \Algorithm:
	1. Check, who is good and who is bad.
	2. Copy current cluster (it is in pworkingSet)
	3. If the files are more than one cluster - copy previous clusters 
		(not spoiling current cluster in pworkingSet)

  \Parameters: 
      \- plpart : 
      \- copyFirstCluster : 
      \- pworkingSet : 
  \Returns:
	ROOT_DIR_CPY_STATUS_OK -  copy succeeded
	ROOT_DIR_CPY_STATUS_BAD_SECTOR - root is bad and correction failed
	ROOT_DIR_CPY_STATUS_NO_COPY - copy is bad and correction failed
	ROOT_DIR_CPY_STATUS_ERROR - bug
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(RootDirCpyClusterCopy) /* automatically added */ 
	unsigned long	good_cluster, bad_cluster, root_first_cluster;
	XSECTOR         sector;
	FILE_STATE		*bad_state, *good_state;
	int				clusters_count, cluster_number, run_size, res;
	unsigned char	*buffer;
	unsigned short	size;
	XTVFSSTATUS		stat;
	XSTATUS			xstat;

	root_first_cluster	= pc_sec2cluster(plpart, GET_ROOTBLOCK(plpart));
	/* Check, who is good and who is bad */
	if(FileStateOK(&pworkingSet->RootState)){
		XDBG_Printf ("\n RootDirCpyClusterCopy: root is better\n");
		good_cluster = root_first_cluster;
		bad_cluster	 = copyFirstCluster;
		bad_state	 = &pworkingSet->CopyState;
		good_state	 = &pworkingSet->RootState;
	} else {
		XDBG_Printf ("\n RootDirCpyClusterCopy: copy is better\n");
		good_cluster = copyFirstCluster;
		bad_cluster	 = root_first_cluster;
		bad_state	 = &pworkingSet->RootState;
		good_state	 = &pworkingSet->CopyState;
	}
	/* Copy current cluster (it is in pworkingSet) */
	sector = pc_cl2sector(plpart, FileStateGetCurrentCluster(bad_state));
	xstat = MapLba(LPART_TO_PPART_NUMBER(plpart), &sector, ROOT_CLUSTER_SIZE);
	{	if(xstat){
			XDEBUG_ERROR_1(0u," RootDirCpyClusterCopy: MapLba starting " XSECTOR_FORMAT_STRING " failed !!!!!", sector);
			assert(0);
			return ROOT_DIR_CPY_STATUS_ERROR;
	}	}
	buffer = good_state->ClusterBuffer;
	/* possible optimization : copy only Data in  Danger */
	res = !root_dir_devio_lock_write(LPART_TO_PPART_NUMBER(plpart), sector, buffer, ROOT_CLUSTER_SIZE);
	if(!res){
		XDEBUG_ERROR_1(0u," RootDirCpyClusterCopy: write to cluster starting " XSECTOR_FORMAT_STRING " failed !!!!!", sector);
		assert(!res);
		if(bad_state == &pworkingSet->RootState){
			return ROOT_DIR_CPY_STATUS_BAD_SECTOR;
		}
		else{
			return ROOT_DIR_CPY_STATUS_NO_COPY;
		}
	}

	clusters_count = WorkingSetGetClustersCount(pworkingSet);
	if(clusters_count <= 1) {
		return ROOT_DIR_CPY_STATUS_OK;
	}
	  /* copy previous clusters */
	WorkingSetInitClusterPosition(pworkingSet);
	for(cluster_number = 0; cluster_number < (clusters_count - 1); cluster_number++){
		stat = FileStateGetMaxRunOK(bad_state, 0, &run_size);
		if(XTVFS_ERROR == stat){
			assert(0);
			return ROOT_DIR_CPY_STATUS_ERROR;
		}
		if(run_size < ROOT_CLUSTER_SIZE){	/* don't overwrite good sectors */
			/* read good */
			sector = pc_cl2sector(plpart, good_cluster) + run_size;
				/* possible optimization : copy only Data in  Danger */
	
			/* Make sure the value (ROOT_CLUSTER_SIZE - run_size) (of type int) can be accomodated in a variable of type usnigned int */
			if (run_size > ROOT_CLUSTER_SIZE) {
				XDEBUG_ERROR_2(0u,"run_size (%d) is bigger than ROOT_CLUSER_SIZE (%d) !!!", run_size, ROOT_CLUSTER_SIZE);
				assert(0);
				return ROOT_DIR_CPY_STATUS_ERROR;
			}
			size = (unsigned short)ROOT_CLUSTER_SIZE - run_size;
			xstat = MapLba(LPART_TO_PPART_NUMBER(plpart), &sector, size);
			{	if(xstat){
					XDEBUG_ERROR_1(0u," RootDirCpyClusterCopy: MapLba starting " XSECTOR_FORMAT_STRING " failed !!!!!", sector);
					assert(0);
					return ROOT_DIR_CPY_STATUS_ERROR;
			}	}

			res = root_dir_devio_lock_read(LPART_TO_PPART_NUMBER(plpart), sector, buffer, size);
			if(res){
				XDEBUG_ERROR_1(0u," RootDirCpyClusterCopy: read from cluster starting " XSECTOR_FORMAT_STRING " failed !!!!!", sector);
				assert(!res);
				/* If disk is not stable (new bad sectors) and there was bad sector in the root - XTVFS_Init should fail. */
				return ROOT_DIR_CPY_STATUS_BAD_SECTOR;
			}
			/* write to bad */
			sector = pc_cl2sector(plpart, bad_cluster) + run_size;
			xstat = MapLba(LPART_TO_PPART_NUMBER(plpart), &sector, size);
			{	if(xstat){
					XDEBUG_ERROR_1(0u," RootDirCpyClusterCopy: MapLba starting " XSECTOR_FORMAT_STRING "  failed !!!!!", sector);
					assert(0);
					return ROOT_DIR_CPY_STATUS_ERROR;
			}	}
			res = root_dir_devio_lock_write(LPART_TO_PPART_NUMBER(plpart), sector, buffer, size);
			if(res){
				XDEBUG_ERROR_1(0u," RootDirCpyClusterCopy: write to cluster starting " XSECTOR_FORMAT_STRING " failed !!!!!", sector);
				ASSERT_OR_PRINT_NO_DISK(!res); 
				if(bad_state == &pworkingSet->RootState){
					return ROOT_DIR_CPY_STATUS_BAD_SECTOR;
				}
				else{
					return ROOT_DIR_CPY_STATUS_NO_COPY;
				}
			}
		}
		good_cluster = pc_clnext(plpart, good_cluster);
		bad_cluster	 = pc_clnext(plpart, bad_cluster);
		WorkingSetNextClusterPosition(pworkingSet, 0);
	}
	return ROOT_DIR_CPY_STATUS_OK;
}

/*---------------------------------------------------------------------------*/
static ROOT_DIR_CPY_STATUS RootDirCpyMutualFix(LPARTITION *plpart, unsigned long	copyFileFirstCluster, 
										WORKING_SET *pworkingSet) /*x*/
/*!<
  \Description: Mutually Repeir root or its copy, copying one to the other
  \Algorithm:
  1. Loop till end of the cluster
  1.1.  Build good cluster in pworkingSet till bad sector in both files   
  1.2.	Write to both files
  2. If the files are more than one cluster loop by previous clusters 
  2.1	Loop till end of the cluster
  2.1.1		Read in cluster buffer from good parts of the files till bad cluster in both files.
  2.1.2		Write to both files

  \Parameters: 
      \- plpart : 
      \- copyFileFirstCluster : 
      \- pworkingSet : 
  \Returns: 
	ROOT_DIR_CPY_STATUS_OK -  succeeded
	ROOT_DIR_CPY_STATUS_BAD_SECTOR - Failed to read or write. Should not occure.
	ROOT_DIR_CPY_STATUS_NO_COPY		 because of bugs could not provide backup 
	ROOT_DIR_CPY_STATUS_ERROR		 in case of bug
\*---------------------------------------------------------------------------*/
{
	unsigned long		copy_cluster, root_cluster;
	ROOT_DIR_CPY_STATUS	stat;
	int					clusters_count, cluster_number;

	/* mutial fix current cluster (it is in pworkingSet) */
	copy_cluster = FileStateGetCurrentCluster(&pworkingSet->CopyState);
	root_cluster = FileStateGetCurrentCluster(&pworkingSet->RootState);
	stat = RootDirCpyMutualFixCluster(plpart, copy_cluster, root_cluster, pworkingSet);
	if(stat){
		XDBG_Printf("\n RootDirCpyMutualFix: RootDirCpyMutualFixCluster failed, stat = %d\n", stat); 
		return stat;
	}
	clusters_count = WorkingSetGetClustersCount(pworkingSet);
	if(clusters_count <= 1) {
		return ROOT_DIR_CPY_STATUS_OK;
	}
	  /* copy previous clusters */
	WorkingSetInitClusterPosition(pworkingSet);
	root_cluster = pc_sec2cluster(plpart, GET_ROOTBLOCK(plpart));
	copy_cluster = copyFileFirstCluster;
	for(cluster_number = 0; cluster_number < (clusters_count - 1); cluster_number++){
		stat = RootDirCpyMutualFixCluster(plpart, copy_cluster, root_cluster, pworkingSet);
		if(stat){
			XDBG_Printf("\n RootDirCpyMutualFix: RootDirCpyMutualFixCluster failed, stat = %d\n", stat); 
			return stat;
		}
		copy_cluster = pc_clnext(plpart, copy_cluster); 
		root_cluster = pc_clnext(plpart, root_cluster);
		WorkingSetNextClusterPosition(pworkingSet, 0);
	}
	return ROOT_DIR_CPY_STATUS_OK;
}

/*---------------------------------------------------------------------------*/
static unsigned long GetCopyFileFirstClusterFromDisc(LPARTITION *plpart, XSECTOR sector, int offset)
/*!<
  \Description: read the first copy file cluster number from the disc sector
  \Parameters: 
      \- plpart : 
      \- sector : in: sector where from to read
      \- offset : in: offset in sector where from to read the cluster number
  \Returns: copy file first cluster if the Copy File info on disc Exists, 
			0 - otherwise  
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(GetCopyFileFirstClusterFromDisc) /* automatically added */ 
	XTVFSSTATUS stat;
	BLKBUFF		*pblk;
	unsigned long res = 0;
	char		xtvfs_magic_number[] = XTVFS_MAGIC_NUMBER_BASE;

	xtvfs_magic_number[sizeof(XTVFS_MAGIC_NUMBER_BASE) - 2] += XTVFS_RF; 
	stat = pc_read_blk(plpart, sector, &pblk);
	if(!stat){
		if(!memcmp(pblk->data, xtvfs_magic_number, sizeof(XTVFS_MAGIC_NUMBER_BASE))){
			res = to_DWORD(pblk->data + offset);
		} else {
			pblk->data[sizeof(XTVFS_MAGIC_NUMBER_BASE) - 1] = 0;
			XDEBUG_ERROR_3(0u," GetCopyFileFirstClusterFromDisc: Magic number in sector " XSECTOR_FORMAT_STRING " is wrong:%s in place of %s  !!!!!",
				sector, pblk->data, xtvfs_magic_number);
		}
		pc_free_buf(pblk, 0);
	} else {
		XDBG_Printf ("\n GetCopyFileFirstClusterFromDisc: read from sector " XSECTOR_FORMAT_STRING " failed \n", sector);
	}
	return res;
}

/*---------------------------------------------------------------------------*/
static ROOT_DIR_CPY_STATUS RootDirCpyMutualFixCluster(LPARTITION *plpart, unsigned long	copyCluster, 
									unsigned long	rootCluster, WORKING_SET *pworkingSet)
/*!<
  \Description: Mutually fix both clusters.
  \Postcondition: Both clusters are OK
  \Algorithm:
	1. Loop till end of the cluster 
	1.1.	Calculate Fix Region (from the first sector, good only in one file till the last sector 
				(before end of cluster or bad sector in both files), good only in one file)
	1.2. If Fix Region not empty
		1.2.1 read Fix Region in to buffer
		1.2.2 write Fix Region from the buffer
	1.3 Skip double bad sectors
  \Parameters: 
      \- plpart : 
      \- copyCluster : 
      \- rootCluster : 
      \- pworkingSet : 
  \Returns: 
	ROOT_DIR_CPY_STATUS_OK -  succeeded
	ROOT_DIR_CPY_STATUS_BAD_SECTOR - Failed to read or write. Should not occure.
	ROOT_DIR_CPY_STATUS_NO_COPY		 because of bugs could not provide backup 
	ROOT_DIR_CPY_STATUS_ERROR		 in case of bug
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(RootDirCpyMutualFixCluster) /* automatically added */ 
	ROOT_DIR_CPY_STATUS	stat = ROOT_DIR_CPY_STATUS_OK;
	unsigned char*		buffer;
	int					current_region_start;
	XTVFSSTATUS			xstat;

	for(current_region_start = 0; 
		(stat == ROOT_DIR_CPY_STATUS_OK) && (current_region_start < ROOT_CLUSTER_SIZE); 
		current_region_start = pworkingSet->FixRegionEnd + 1)	/* FixRegionEnd points to good or double bad sector or it is equal to ROOT_CLUSTER_SIZE */
	{ 
		xstat = WorkingSetFixRegionCalculate(pworkingSet, current_region_start);
		if(xstat){
			XDEBUG_ERROR_2(0u,"  WorkingSetFixRegionCalculate(...,%d): failed, stat = 0x%x!!!!!", current_region_start, stat);
			return ROOT_DIR_CPY_STATUS_NO_COPY;		/* because of bugs could not provide backup */
		}
		if(pworkingSet->FixRegionEnd <= pworkingSet->FixRegionStart) {
			break;	/* no bad sectors */
		}
		/* read to one buffer (if necessary - from two files )*/
		stat = RootDirCpyReadFromBothClusters(plpart, copyCluster, rootCluster, pworkingSet, &buffer);  
		/* write to both files */
		if(stat){
			XDEBUG_ERROR_1(0u," RootDirCpyMutualFixCluster: RootDirCpyReadFromBothClusters failed, stat = %d !!!!!", stat); 
		} else {
			stat = RootDirCpyWriteToBothClusters(plpart, copyCluster, rootCluster, pworkingSet, buffer); 
		}
	}
	XDBG_Printf("\n RootDirCpyMutualFixCluster: return stat = %d\n", stat); 
	return stat;
}

/*---------------------------------------------------------------------------*/
static ROOT_DIR_CPY_STATUS	RootDirCpyClusterReadBuffer(LPARTITION *plpart, unsigned long cluster, 
													   unsigned char	*buffer, XSECTOR *psector) 
/*!<
  \Description: read the whole cluster, if the whole cluster is full. if not
				read sector sector till the end of the valid sectors in cluster,
				the remain sectors in the cluster will set to 0.
  \Parameters: 
      \- plpart : the logical partition to read
      \- cluster : the cluster to read
      \- buffer : buffer to read to
      \- psector : out: the sector where the cluster starts
  \Returns: 
	ROOT_DIR_CPY_STATUS_OK -  read OK
	ROOT_DIR_CPY_STATUS_BAD_SECTOR - read failed
	ROOT_DIR_CPY_STATUS_ERROR - bug
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(RootDirCpyClusterReadBuffer) /* automatically added */ 
	int				res;
	XSECTOR   	   sector;

	/* get cluster start lba */
	sector = pc_cl2lba( plpart, cluster);
	if(!sector){
		XDEBUG_ERROR_1(0u," pc_cl2lba failed. cluster = %lu", cluster);
		assert(0);
		return ROOT_DIR_CPY_STATUS_ERROR;
	}
	*psector = sector;

	/* try to read the whole cluster */
	res = RootDirCpyClusterReadWhole(plpart, cluster, sector, buffer);
	if(res){
		/* Sets the buffer to 0 because if the cluster is not full
		we will read it sector by sector and the remain should stay 0*/ 
		memset(buffer,0,ROOT_CLUSTER_SIZE*SECTOR_SIZE);
		/* read sector by sector */
		res = root_dir_devio_lock_read(LPART_TO_PPART_NUMBER(plpart), sector, buffer, 1);
		while ((!res)&&(!IsLastSector(buffer))) /*if there is bad sector or it is last sector - exit*/
		{
			sector++;
			buffer += GET_LPART_BYTESPSECTOR(plpart);
			res = root_dir_devio_lock_read(LPART_TO_PPART_NUMBER(plpart), sector, buffer, 1);
		}
	}
	if(!res){
		return ROOT_DIR_CPY_STATUS_OK;
	}
	XDBG_Printf("\n RootDirCpyClusterRead: bad sector in cluster starting = " XSECTOR_FORMAT_STRING"  \n", sector); 
	return ROOT_DIR_CPY_STATUS_BAD_SECTOR;
}

/*---------------------------------------------------------------------------*/
static ROOT_DIR_CPY_STATUS	RootDirCpyClusterRead(LPARTITION *plpart, unsigned long cluster, FILE_STATE *pstate,
							                      unsigned long *pBad_sectors_cnt)
/*!<
  \Description: Read cluster, set in pstate good/bad sectors
  \Algorithm:
  1. Try to read the whole cluster
  2. if not succeed - reads by sectors
  \Parameters: 
      \- plpart : 
      \- cluster : 
      \- pstate : 
      \- pBad_sectors_cnt : pointer to bad sector counter found during the read

  \Returns: 
	ROOT_DIR_CPY_STATUS_OK         -  read OK, possibly some bad sectors
	ROOT_DIR_CPY_STATUS_TIMEOUT    - Need more time then allocated
	ROOT_DIR_CPY_STATUS_ERROR      - bug

\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(RootDirCpyClusterRead) /* automatically added */ 
	int					i = 0;
	XSECTOR     		sector;
	unsigned char		*buffer = pstate->ClusterBuffer;
	XTVFSSTATUS			stat = XTVFS_SUCCEED;
	XSTATUS				xstat;
	ROOT_DIR_CPY_STATUS	rstat = ROOT_DIR_CPY_STATUS_OK;

	XERR_CHECK_RAISE(XtvfsTimeIsOver(LPART_TO_PPART_NUMBER(plpart))!= 1, rstat, ROOT_DIR_CPY_STATUS_TIMEOUT);

	/* get cluster start sector */
	sector = pc_cl2lba( plpart, cluster); 
	assert(sector != 0);
	XERR_CHECK_RAISE(sector != 0, rstat, ROOT_DIR_CPY_STATUS_ERROR);

	/* try to read the whole cluster */
	xstat = RootDirCpyClusterReadWhole(plpart, cluster, sector, buffer);

	if(xstat == X_OK){
		stat = FileStateClusterSetOK(pstate);	/* mark all OK (it should be so from Init, so don't check error state */
		rstat = ROOT_DIR_CPY_STATUS_OK;
	}else{

		/* this the last cluster or we failed to read the whole cluster due to bad sector. 
	    	     read sector sector */
		
		/* Sets the buffer to 0 because if the cluster is not full the remain should stay 0 */
		memset(buffer,0,ROOT_CLUSTER_SIZE*SECTOR_SIZE); 
		for(i = 0; (i < ROOT_CLUSTER_SIZE) && (stat == XTVFS_SUCCEED); i++){
			XERR_CHECK_RAISE(XtvfsTimeIsOver(LPART_TO_PPART_NUMBER(plpart))!= 1, 
							 rstat, ROOT_DIR_CPY_STATUS_TIMEOUT);
			xstat = root_dir_devio_lock_read(LPART_TO_PPART_NUMBER(plpart), sector, buffer, 1);
			if(xstat != X_OK){
				XDEBUG_ERROR_1(0u,"bad sector " XSECTOR_FORMAT_STRING " !!!!!", sector);
				stat = FileStateSectorSetOK(pstate, i, 0);
				if (pBad_sectors_cnt) {
					/* if need, update bad sector count */
					(*pBad_sectors_cnt)++;
				}
			}
			else {
				stat = FileStateSectorSetOK(pstate, i, 1);
			}
			sector++;
			buffer += GET_LPART_BYTESPSECTOR(plpart);
		}
	}
	if(stat != XTVFS_SUCCEED){
		XDBG_Printf("\n RootDirCpyClusterRead: FileStateSectorSetOK failed, sector = " XSECTOR_FORMAT_STRING " \n",sector+i); 
		assert(stat);
		rstat = ROOT_DIR_CPY_STATUS_ERROR;
	}
XDEBUG_EXIT_POINT
#ifdef DIR_LBA_PRINT
	/*	 the following printout is usefull for testing, as it prints the dir lbas  */
	XTVFS_Report_XDAT(E_XDAT_TEST_XTVFS_ROOT_DIR, E_XDAT_LOG_LEVEL_TRACE ," Read cluster %u, sector = " XSECTOR_FORMAT_STRING ", xstat = 0x%x, stat = 0x%x, rstat = 0x%x!!!!!",
			cluster, sector, xstat, stat, rstat);
#endif
	return rstat;
}

static XSTATUS RootDirCpyClusterReadWhole(LPARTITION *plpart, unsigned long cluster,
										XSECTOR sector, unsigned char *buffer){
	/*if it is not the last cluster*/
	if(pc_clnext(plpart, cluster)){
		/*Read the whole cluster*/
		return root_dir_devio_lock_read(LPART_TO_PPART_NUMBER(plpart), sector, buffer, ROOT_CLUSTER_SIZE);
	}
	return XSTATUS_ERROR;
}

/*---------------------------------------------------------------------------*/
static ROOT_DIR_CPY_STATUS RootDirCpyClusterCompare(LPARTITION *plpart, WORKING_SET *pworkingSet)
/*!<
  \Description: Check consistancy of copy (one cluster) 
  \Parameters: 
      \- pworkingSet : 
  \Returns: 
	ROOT_DIR_CPY_STATUS_OK -  copy is consistent
	ROOT_DIR_CPY_STATUS_NO_COPY - copy is not consistent
	ROOT_DIR_CPY_STATUS_BAD_SECTOR - Not fixable bad sector in the root 
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(RootDirCpyClusterCompare) /* automatically added */ 
	int					i, rootOK, copyOK, is_consistent = 1;
	ROOT_DIR_CPY_STATUS	stat = ROOT_DIR_CPY_STATUS_OK;
    int                 bytespsector = GET_LPART_BYTESPSECTOR(plpart);

	for(i = 0; is_consistent && (i < ROOT_CLUSTER_SIZE); i++){
		WorkingSetSectorsAreOK(pworkingSet, i, &rootOK, &copyOK);
		if(rootOK && copyOK){
			is_consistent = !memcmp(pworkingSet->RootState.ClusterBuffer + i * bytespsector, 
									pworkingSet->CopyState.ClusterBuffer + i * bytespsector, bytespsector);
		} else if((!rootOK) && (!copyOK)){
			XDEBUG_ERROR_1(0u," XTVFS:RootDirCpyClusterCompare: bad sector(relative) %d in both root and copy!!!!!", i);
			stat |= ROOT_DIR_CPY_STATUS_BAD_SECTOR;
		}
	}
	if(is_consistent){
		return stat;
	} else{ 
		XDEBUG_ERROR_0(0u," XTVFS:RootDirCpyClusterCompare: different!!!!!");
		stat |=   ROOT_DIR_CPY_STATUS_NO_COPY;
		return stat;
	}

}


/*---------------------------------------------------------------------------*/
static ROOT_DIR_CPY_STATUS RootDirCpyReadFromBothClusters(LPARTITION *plpart, unsigned long	copyCluster, 
									unsigned long	rootCluster, WORKING_SET *pworkingSet, unsigned char** pbuffer)
/*!<
  \Description:  Read Fix Region using both files.
  \Algorithm:
	1. Chose buffer from file with maximal first good run 
	2. loop with pointer in Fix Region
		2.1 chose file with max good run and read the run sectors(not more then end of Fix Region) from this file
		2.2 advance pointer on number of read sectors.
  \Parameters: 
      \- plpart : 
      \- copyCluster : current copy cluster
      \- rootCluster : current root cluster
      \- pworkingSet : 
	  \- pbuffer: out : buffer with Fix Region read in.
  \Returns: 
	ROOT_DIR_CPY_STATUS_OK -  read succeeded
	ROOT_DIR_CPY_STATUS_BAD_SECTOR - Failed to read root. Should not occure.
	ROOT_DIR_CPY_STATUS_NO_COPY - Failed to read copy. Should not occure.
	ROOT_DIR_CPY_STATUS_ERROR - in case of bug
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(RootDirCpyReadFromBothClusters) /* automatically added */ 
	int				offset_in_cluster,
					max_file = 0,		/* index to file with maximum current run (0 - root, 1 - copy) */
					max_file1;			/* index to IO buffer (0 - root, 1 - copy) */
	int				run_max;			/* current max run */
	XSECTOR     	sector[2];			/* the first sector of current cluster (0 - root, 1 - copy) */
	unsigned char	*buffer,			/* main buffer */ 
					*buffer1;			/* other buffer */
	int				res = 0,
					b_is_last_cluster;	/* 1 if it is the last cluster, 0 otherwise */
	XTVFSSTATUS		stat;
	XSTATUS			xstat;
    int             bytespsector = GET_LPART_BYTESPSECTOR(plpart);
	int             ppartno =	LPART_TO_PPART_NUMBER(plpart);

	/* calculate sectors of clusters start */
	sector[0] = pc_cl2sector(plpart, rootCluster);
	xstat = MapLba(ppartno, &sector[0], ROOT_CLUSTER_SIZE);
	{	if(xstat){
			XDEBUG_ERROR_1(0u," RootDirCpyReadFromBothClusters: MapLba starting " XSECTOR_FORMAT_STRING " failed !!!!!", sector[0]);
			assert(0);
			return ROOT_DIR_CPY_STATUS_ERROR;
	}	}
	sector[1] = pc_cl2sector(plpart, copyCluster);
	xstat = MapLba(ppartno, &sector[1], ROOT_CLUSTER_SIZE);
	{	if(xstat){
			XDEBUG_ERROR_1(0u," RootDirCpyReadFromBothClusters: MapLba starting " XSECTOR_FORMAT_STRING " failed !!!!!", sector[1]);
			assert(0);
			return ROOT_DIR_CPY_STATUS_ERROR;
	}	}
	/* find and use buffer of file with max first run_max */
	stat = WorkingSetGetMaxRun(pworkingSet, pworkingSet->FixRegionStart, &max_file1, &run_max);
	{	if(stat){
			XDEBUG_ERROR_1(0u," RootDirCpyReadFromBothClusters: WorkingSetGetMaxRun faile, stat = 0x%x !!!!!", stat);
			assert(0);
			return ROOT_DIR_CPY_STATUS_ERROR;
	}	}
	if(max_file1){
		buffer = pworkingSet->CopyState.ClusterBuffer;
		buffer1 = pworkingSet->RootState.ClusterBuffer;
	} else {
		buffer = pworkingSet->RootState.ClusterBuffer;
		buffer1 = pworkingSet->CopyState.ClusterBuffer;
	}
	*pbuffer = buffer;
	/* loop with pointer in Fix Region */
	b_is_last_cluster = rootCluster == FileStateGetCurrentCluster(&pworkingSet->RootState);
	for(	offset_in_cluster = pworkingSet->FixRegionStart; 
			(offset_in_cluster < pworkingSet->FixRegionEnd) && !res; 
			offset_in_cluster += run_max)
	{
		stat = WorkingSetGetMaxRun(pworkingSet, offset_in_cluster, &max_file, &run_max);
		{	if(stat || !run_max){
				XDEBUG_ERROR_1(0u," RootDirCpyReadFromBothClusters: WorkingSetGetMaxRun faile, stat = 0x%x !!!!!", stat);
				assert(0);
				return ROOT_DIR_CPY_STATUS_ERROR;
		}	}
		/* if it is the last cluster, it is already in a buffer, no nead to read,
			but if it is different buffer, need to memcpy */
		if(b_is_last_cluster){
			if(max_file != max_file1){
				memcpy(buffer + offset_in_cluster * bytespsector, 
						buffer1 + offset_in_cluster * bytespsector, run_max * bytespsector);
			}
		} else {	/* read the run sectors from the file */
			res = root_dir_devio_lock_read(ppartno, sector[max_file] + offset_in_cluster, 
				buffer + offset_in_cluster * bytespsector, (unsigned short)run_max);
		}
	}
	{	if(res){ /* bad sectors, which before was good, very inprobable */
			XDBG_Printf("\n RootDirCpyReadFromBothClusters: bad sector between " XSECTOR_FORMAT_STRING " and " XSECTOR_FORMAT_STRING ", max_file = %d\n", 
				sector[max_file] + offset_in_cluster, sector[max_file] + offset_in_cluster + run_max, max_file);
			return ROOT_DIR_CPY_STATUS_BAD_SECTOR;
	}	}
	return ROOT_DIR_CPY_STATUS_OK;
}

/*---------------------------------------------------------------------------*/
static ROOT_DIR_CPY_STATUS RootDirCpyWriteToBothClusters(LPARTITION *plpart, unsigned long		copyCluster, 
								unsigned long	rootCluster, WORKING_SET *pworkingSet, unsigned char* pbuffer)
/*!<
  \Description: Write to clusters with bad sectors
  \Algorithm: do for each file:
	 write to region, defined by FixRegion
  \Parameters: 
      \- plpart : 
      \- copyCluster : 
      \- rootCluster : 
      \- pworkingSet : 
      \- pbuffer : 
  \Returns: 
	ROOT_DIR_CPY_STATUS_OK on success
	ROOT_DIR_CPY_STATUS_NO_COPY - write to copy failed
	ROOT_DIR_CPY_STATUS_BAD_SECTOR - write to root failed.
\*---------------------------------------------------------------------------*/
{
	ROOT_DIR_CPY_STATUS stat, stat1;

	stat  = RootDirCpyWriteToCluster(plpart, rootCluster, &pworkingSet->RootState, pbuffer);
	stat1 = RootDirCpyWriteToCluster(plpart, copyCluster, &pworkingSet->CopyState, pbuffer);

	if(stat) {
		return stat;
	}
	if(stat1) {
		return ROOT_DIR_CPY_STATUS_NO_COPY;
	}
	return ROOT_DIR_CPY_STATUS_OK;
}

/*---------------------------------------------------------------------------*/
static XBOOL IsLastSector (unsigned char *buffer)
/*!<
  \Description: check if this sector is the last one by checking the last entry of the sector
  \Parameters:
      \- buffer : in, buffer of the sector to check
  \Returns:
	XTRUE: if it is the last sector.
	XFALSE: if it is not the last sector.
\*---------------------------------------------------------------------------*/
{
	DOSINODE	*pi;
	int			size_dos_inode = sizeof(DOSINODE);
	int			n_entries = (SECTOR_SIZE/size_dos_inode);
	int			idx;
	
	pi = (DOSINODE *)buffer;
	for (idx=0; idx<n_entries; idx++)
	{
	if (0 == pi[idx].fname[0])
	{
		return XTRUE;
			}
	}
	return XFALSE;
}


/*---------------------------------------------------------------------------*/
static ROOT_DIR_CPY_STATUS RootDirCpyWriteToCluster(LPARTITION *plpart, unsigned long	cluster, 
								FILE_STATE * pstate, unsigned char* buffer)
/*!<
  \Description: Write the Fix region to cluster if it has bad sectors
  \Algorithm:
	 check that cluster has bad sectors. If yes - write to it
  \Parameters: 
      \- plpart : 
      \- cluster : in : cluster, where to write 
      \- pstate : in : FILE_STATE * of file, were to write
      \- pbuffer : cluster buffer, where from to write
  \Returns: 
	ROOT_DIR_CPY_STATUS_OK -  read succeeded
	ROOT_DIR_CPY_STATUS_BAD_SECTOR - Failed to write. Should not occure.
	ROOT_DIR_CPY_STATUS_ERROR - bug
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(RootDirCpyWriteToCluster) /* automatically added */ 
	int				res = 0,start_sector,end_sector,run_size, size, file_offset;
	XSECTOR     	sector;
	XTVFSSTATUS		stat;
	XSTATUS			xstat;

	start_sector = pstate->MyWorkingSet->FixRegionStart;
	end_sector	 = pstate->MyWorkingSet->FixRegionEnd;

	stat = FileStateGetMaxRunOK(pstate, start_sector, &run_size);
	{	if(stat){
			XDEBUG_ERROR_1(0u," RootDirCpyWriteToCluster: FileStateGetMaxRunOK failed, start_sectot = %d  !!!!!", start_sector);
			assert(0);
			return ROOT_DIR_CPY_STATUS_ERROR;
	}	}

	start_sector += run_size;
	if(start_sector < end_sector){
		file_offset = pstate->MyWorkingSet->Position * ROOT_CLUSTER_SIZE;
		stat = XBIT_GetContinuousRange(pstate->XBitHandle, file_offset + end_sector,
									1, file_offset + start_sector, &run_size);
		if(run_size > 1){
			end_sector -= run_size - 1;
		}
		size = end_sector - start_sector;
		{	if(size < 0){
				XDEBUG_ERROR_1(0u," RootDirCpyWriteToCluster: size = %d < 0  !!!!!", size);
				assert(0);
				return ROOT_DIR_CPY_STATUS_ERROR;
		}	}
		sector = pc_cl2sector(plpart, cluster);
		xstat = MapLba(LPART_TO_PPART_NUMBER(plpart), &sector, (unsigned short)size);
		{	if(xstat){
				XDEBUG_ERROR_1(0u," RootDirCpyWriteToCluster: MapLba starting " XSECTOR_FORMAT_STRING " failed !!!!!", sector);
				assert(0);
				return ROOT_DIR_CPY_STATUS_ERROR;
		}	}
		res = root_dir_devio_lock_write(LPART_TO_PPART_NUMBER(plpart), sector + start_sector, buffer + start_sector * GET_LPART_BYTESPSECTOR(plpart), 
							(unsigned short) size);
		{	if(res){ 
				XDEBUG_ERROR_2(0u," RootDirCpyWriteToCluster: bad sector between " XSECTOR_FORMAT_STRING " and " XSECTOR_FORMAT_STRING " !!!!!", 
					sector + start_sector, sector + end_sector - 1);
				return ROOT_DIR_CPY_STATUS_BAD_SECTOR;
		}	}
	}
	return ROOT_DIR_CPY_STATUS_OK;
}




#endif /*ROOT_DIR*/






/*---------------------------------------------------------------------------*/
static int ClustersCountCalculate(LPARTITION *plpart, unsigned long firstCluster)
/*!<
  \Description: calculates size of file, starting with firstCluster
  \Parameters: 
      \- firstCluster : in first Cluster of the file
  \Returns: size of file, in clusters
\*---------------------------------------------------------------------------*/
{
	int n = 0;
	unsigned long cluster;

	for(cluster = firstCluster; cluster != 0; cluster = pc_clnext(plpart, cluster)){
		n++;
	}
	return n;
}




/*---------------------------------------------------------------------------*/
static void RootDirCpyDelete(LPARTITION *plpart)
/*!<
  \Description: Erase all traces of root dir. copy:
  1. file itself
  2. sectors
  \Parameters: 
      \- plpart : 
NOTE: The function is void, because nothing could be done in case of error.
\*---------------------------------------------------------------------------*/
{
	XTVFSSTATUS stat;
	char		copy_name[ROOT_DIR_CPY_NAME_BUFFER_SIZE] = ROOT_DIR_CPY_NAME_BASE;

	copy_name[LAST_NAME_CHAR] += XTVFS_RF;
	copy_name[ROOT_DIR_CPY_NAME_DRIVE_LETTER] = plpart->phpart->ppart_letter[ROOT_DIR_CPY_PPART_LETTER_DRIVE_LETTER];
	OS_RELEASE_LOG_LPART(SEM_INDEX(LPART_TO_PPART_NUMBER(plpart),LPART_TYPE(plpart)));
	stat = pc_unlink(copy_name, -1);
	OS_CLAIM_LOG_LPART(SEM_INDEX(LPART_TO_PPART_NUMBER(plpart),LPART_TYPE(plpart)));
	if(	stat && (stat != XTVFS_E_NOENT)){
		XDBG_Printf(" XTVFS:RootDirCpyDelete: failed, stat = 0x%x\n", stat);
	}

	CopySaveFirstCluster(plpart, 0);	/* don't check error state - nothing to do */
}

/*---------------------------------------------------------------------------*/
DROBJ* RootDirCopyGet(LPARTITION *plpart)
/*!<
  \Description: Calculates root directory copy DROBJ
				The client should free it after use (pc_freeobj).
  \Parameters: 
      \- plpart : 
  \Returns: root directory copy DROBJ* on success,
			0 on failure
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(RootDirCopyGet)
	DROBJ				*proot_obj, *pcopyFileObj;
	char				copy_name[ROOT_DIR_CPY_NAME_BUFFER_SIZE] = ROOT_DIR_CPY_NAME_BASE;

	copy_name[LAST_NAME_CHAR] += XTVFS_RF;
	copy_name[ROOT_DIR_CPY_NAME_DRIVE_LETTER] = plpart->phpart->ppart_letter[ROOT_DIR_CPY_PPART_LETTER_DRIVE_LETTER];
	proot_obj = pc_get_root(plpart);
	{	if(!proot_obj){
			XDEBUG_ERROR_0(0u," XTVFS:RootDirCpyGet : pc_get_root failed !!!!!");
			assert(0);
			return 0;
	}	}
	/*  We call pc_inode without the full path (the first 3 characters of copy_name are drive letter+":\") 
		of the root directory copy, as pc_get_inode requires only file name*/
	pcopyFileObj = pc_get_inode( 0, proot_obj, (char*) &copy_name[3], 0, 0);
	pc_freeobj(proot_obj);
	return pcopyFileObj;
}


/*---------------------------------------------------------------------------*/
static XTVFSSTATUS	CopySaveFirstCluster(LPARTITION *plpart, unsigned long copyFirstCluster)
/*!<
  \Description: Write the first copy cluster number to 3 disc sectors - original, backup and 4k backup.
  \Parameters: 
      \- plpart : 
      \- copyFirstCluster : the first copy cluster number 
  \Returns: 
		Function is void because nothing special could be done in case of error
\*---------------------------------------------------------------------------*/
{
	XTVFSSTATUS stat1, stat2, stat3;
	XDEBUG_DEFINE_FUNC(CopySaveFirstCluster);  
	XDEBUG_LOW_REPORT_1(0u,"ENTER:copyFirstCluster=%lu",copyFirstCluster); 
	
	stat1 = CopySaveFirstCluster2Sector(plpart, copyFirstCluster, ROOT_COPY_START_CLUSTER_SAVE_SECTOR,
									 ROOT_COPY_START_CLUSTER_DISC_OFFSET);
	stat2 = CopySaveFirstCluster2Sector(plpart, copyFirstCluster, ROOT_COPY_START_CLUSTER_SAVE_SECTOR_BACKUP,
									 ROOT_COPY_START_CLUSTER_DISC_OFFSET_BACKUP);
	stat3 = CopySaveFirstCluster2Sector(plpart, copyFirstCluster, ROOT_COPY_START_CLUSTER_SAVE_SECTOR_FOUR_K_BACKUP,
									 ROOT_COPY_START_CLUSTER_DISC_OFFSET_BACKUP);
	if(stat1 && stat2 && stat3) {
		XDEBUG_ERROR_3(0u,"all three writes failed, stat1=0x%x, stat2=0x%x, stat3=0x%x", stat1, stat2, stat3);
	}
	XDEBUG_LOW_REPORT_0(0u,"EXIT:"); 
	return XTVFS_SUCCEED;
}

/*---------------------------------------------------------------------------*/
static XTVFSSTATUS CopySaveFirstCluster2Sector(LPARTITION *plpart, unsigned long copyFirstCluster,
									XSECTOR sector, int offset)
/*!<
  \Description: Write to sector the first copy cluster number
  \Parameters: 
      \- plpart : 
      \- copyFirstCluster : the first copy cluster number
      \- sector : disc sectoe, where to write
      \- offset : byte offset in sector
  \Returns: 
	XTVFS_SUCCEED on success
	XTVFS_E_HARDWARE - write failed
	XTVFS_E_NO_MEM	- no RAM for buffer
\*---------------------------------------------------------------------------*/
{
	int			pbufValid, ret;
	int			isBufAllocated = FALSE ; 
	BLKBUFF		*pblk;
	XTVFSSTATUS status = XTVFS_ERROR;
	char		xtvfs_magic_number[] = XTVFS_MAGIC_NUMBER_BASE;
	XDEBUG_DEFINE_FUNC(CopySaveFirstCluster2Sector);

	xtvfs_magic_number[sizeof(XTVFS_MAGIC_NUMBER_BASE) - 2] += XTVFS_RF; 

	status = pc_read_blk(plpart, sector, &pblk);	/* read sector to preserve info in other parts of sector */
	if(XTVFS_SUCCEED != status){
		status = pc_alloc_blk(&pblk, plpart, sector, &pbufValid);
		XERR_GO(XTVFS_SUCCEED == status);
		/* next copy to buffer is not of full sector.
			 It is better to zero the sector first */ 
		memset(pblk->data,0,512); 
	}
	isBufAllocated = TRUE ; 
	memcpy(pblk->data, xtvfs_magic_number, sizeof(XTVFS_MAGIC_NUMBER_BASE));
	fr_DWORD ( pblk->data + offset,  copyFirstCluster);
	ret = pc_write_blk(pblk);	
	XERR_CHECK_RAISE(0!=ret, status, XTVFS_E_HARDWARE); 

	status = XTVFS_SUCCEED ; 
XDEBUG_EXIT_POINT
	if (TRUE == isBufAllocated) {
	pc_free_buf(pblk, 0);
	}

	return status;
}

/* static functions used by RootDirCpyInit */





/*---------------------------------------------------------------------------*/
void ClusterBufferFree(int ppartno,unsigned char** clusterBuffer, int bufCount)
/*!<
  \Description: Free working buffer
  \Parameters: 
      \- ppartno       :Physical partition number
      \- clusterBuffer : buffer to free
      \- bufCount : Number of clusters in the buffer
  \Returns: 
\*---------------------------------------------------------------------------*/
{
	int i;
	for(i = 0; i < bufCount; i++){
		XtvfsFreeClusterBuffer(ppartno,clusterBuffer[i], 1);
	}
}

/*---------------------------------------------------------------------------*/
ROOT_DIR_CPY_STATUS ClusterBufferAllocate(int ppartno,unsigned char** clusterBuffer, int bufCount)
/*!<
  \Description: Allocate working buffer.
  \Parameters: 
      \- ppartno       : in : Physical partition number
      \- clusterBuffer : out: pointer to buffer
      \- bufCount : Number of clusters to allocate
  \Returns: ROOT_DIR_CPY_STATUS_OK on success
			ROOT_DIR_CPY_STATUS_NO_CLUSTER_RAM if there is no requested count of buffers
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(ClusterBufferAllocate) /* automatically added */ 
	int i;
	for(i = 0; i < bufCount; i++){
		clusterBuffer[i] = (unsigned char*)XtvfsGetClusterBuffer(ppartno,1);
		if(!clusterBuffer[i]){
			break;
		}
	}
	if(i < bufCount){	/* some allocations failed - free other */
		ClusterBufferFree(ppartno,clusterBuffer, i);
		XDEBUG_ERROR_1(0u," ClusterBufferAllocate: cannot allocate %d cluster buffers  !!!!!", bufCount);
		return ROOT_DIR_CPY_STATUS_NO_CLUSTER_RAM;
	}
	return ROOT_DIR_CPY_STATUS_OK;
}


/*---------------------------------------------------------------------------*/
static ROOT_DIR_CPY_STATUS RootDirCpySetRootSize(LPARTITION *plpart)
/*!<
  \Description: Calculate the root directory size and set it to root finode.
  \Note:		The function doesn't free the root object(proot_obj) to make it 
				permanent (till next reboot)
  \Parameters: 
      \- plpart : 
  \Returns: 
	ROOT_DIR_CPY_STATUS_OK on success
	ROOT_DIR_CPY_STATUS_ERROR on error in the root object or root FAT chain. 
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(RootDirCpySetRootSize) /* automatically added */ 
	int					root_clusters_count;
	DROBJ				*proot_obj;
	unsigned long		root_first_cluster;


	root_first_cluster	= pc_sec2cluster(plpart, GET_ROOTBLOCK(plpart));
	{	if(root_first_cluster == 0){
			XDBG_Printf(" XTVFS:RootDirCpySetRootSize : root_first_cluster = %d \n",root_first_cluster);
			assert(0);
			return ROOT_DIR_CPY_STATUS_ERROR;
	}	}
	root_clusters_count = ClustersCountCalculate(plpart, root_first_cluster);
	XDBG_Printf(" XTVFS:RootDirCpySetRootSize : root_clusters_count = %d \n", root_clusters_count);
	{	if(root_clusters_count <= 0){
			XDEBUG_ERROR_1(0u," XTVFS:RootDirCpySetRootSize : root_clusters_count = %d < 0 !!!!!",root_clusters_count);
			assert(0);
			return ROOT_DIR_CPY_STATUS_ERROR;
	}	}
	proot_obj = pc_get_root(plpart);
	{	if(!proot_obj){
			XDEBUG_ERROR_0(0u," XTVFS:RootDirCpySetRootSize : pc_get_root failed !!!!!");
			assert(0);
			return ROOT_DIR_CPY_STATUS_ERROR;
	}	}
	XI64SetLong(&proot_obj->finode->fsize, 0L, ((XULONG) root_clusters_count) * ((XULONG) CLUSTER_SIZE));
	XTVFS_Report_XDAT(E_XDAT_TEST_XTVFS_ROOT_DIR, E_XDAT_LOG_LEVEL_TRACE , " Root dir size is %u bytes",proot_obj->finode->fsize);
	/* SET opencount FOR ROOT > 0, the root drobj is cached for performance issues and will be freed during unmount */
	plpart->phpart->proot_obj = proot_obj;
/*	pc_freeobj(proot_obj);*/
	return ROOT_DIR_CPY_STATUS_OK;
}

/*---------------------------------------------------------------------------*/
XSTATUS root_dir_devio_read(int diskno, XSECTOR blockno, byte * buf, word n_to_read)
/*!<
 \Description: Central point for read, for RootDirCpy operations.  It implemets timeout measurement for each IO operation and XDAT print out.
		This routine is needed instead regular devio_read, since devio_read have provisions for root directory recovery.
		So, the root directory algorithms should use other software path.
		In the future this routine can be integrated in devio.c as lower level to devio_read
  \Parameters:
      \- driveno : in, disk number
      \- blockno : in, block number
      \- buf : in, buffer address
      \- n_to_read : in, number of blocks to read
  \Returns:
	X_OK: if ok.
	X_ERROR: The operation failed.
	XHddLow_POWER_STATE_NOT_READY: The operation failed because the disk was in a non-operational power mode.
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(root_dir_devio_read) /* automatically added */ 
	XSTATUS res;
	unsigned long refTime, passedTime;

	PHPARTITION			*phpart;
	MSD_DEVICE_ID			msd_dev_id;

	phpart = pc_getpprt(diskno,FALSE);
	msd_dev_id = phpart->msd_dev_id;

	/* Take time to check that command time is not very long */
	refTime = XtvCurrentTime();
	res = MSD_HIGH_Read(msd_dev_id, blockno, buf, n_to_read);
	if (timePassed (refTime, IO_TIME_TH, &passedTime)) {
		XDEBUG_ERROR_6(0u,"XTVFS MSD_HIGH_Read msd_dev_id = %lu, disk = %d, blockno = " XSECTOR_FORMAT_STRING " , n_to_read = %d took %lu (mSec), res = %d !!!!!",
			msd_dev_id, diskno, blockno, n_to_read, passedTime, res);
		if (X_OK == res) {
			XTVFS_Report_XDAT(E_XDAT_TEST_XTVFS_ROOT_DIR, E_XDAT_LOG_LEVEL_TRACE , " MSD_HIGH_Read msd_dev_id = %lu, disk = %d, blockno = " XSECTOR_FORMAT_STRING " , n_to_read = %d took %u (mSec) !!!!!",
				msd_dev_id, diskno, blockno, n_to_read, passedTime);
		}
	}
	if (X_OK != res) {
		XTVFS_Report_XDAT(E_XDAT_TEST_XTVFS_ROOT_DIR, E_XDAT_LOG_LEVEL_ERR ," MSD_HIGH_Read failed, sector = " XSECTOR_FORMAT_STRING " , n_to_read = %d, status = 0x%x took %u (mSec) !!!!!",
			blockno, n_to_read, res, passedTime);
	}
	return(res);

}

/*---------------------------------------------------------------------------*/
XSTATUS root_dir_devio_write(int diskno, XSECTOR blockno, byte * buf, word n_to_write)
/*!<
  \Description: Central point for write for RootDirCpy operations.  It implemets timeout measurement for each IO operation and XDAT print out
		This routine is needed instead regular devio_write, since devio_write have provisions for root directory recovery.
		So, the root directory algorithms should use other software path.
		In the future this routine can be integrated in devio.c as lower level to devio_write
  \Parameters:
      \- diskno : in, disk number
      \- blockno : in, block number
      \- buf : in, buffer address
      \- n_to_write : in, number of blocks to write
  \Returns:
	X_OK: The operation succeeded.
	X_ERROR: The operation failed.
	XHddLow_POWER_STATE_NOT_READY: The operation failed because the disk was in a non-operational power mode.
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(root_dir_devio_write) /* automatically added */ 
	XSTATUS res;
	unsigned long refTime, passedTime;
	PHPARTITION			*phpart;
	MSD_DEVICE_ID			msd_dev_id;

	phpart = pc_getpprt(diskno,FALSE);
	msd_dev_id = phpart->msd_dev_id;

	if (isXtvfsWriteProtectEnable()) {
		return(X_OK);
	}
	/* Take time to check that command time is not very long */
	refTime = XtvCurrentTime();
	res = MSD_HIGH_Write(msd_dev_id, blockno, buf, n_to_write);
	if (timePassed (refTime, IO_TIME_TH, &passedTime)) {
		XDEBUG_ERROR_6(0u,"XTVFS MSD_HIGH_Write msd_dev_id = %lu, disk = %d, blockno = " XSECTOR_FORMAT_STRING ", n_to_write = %d took %lu (mSec), res = %d !!!!!",
			msd_dev_id, diskno, blockno, n_to_write, passedTime, res);
		if (X_OK == res) {
			XTVFS_Report_XDAT(E_XDAT_TEST_XTVFS_ROOT_DIR, E_XDAT_LOG_LEVEL_TRACE , "MSD_HIGH_Write msd_dev_id = %lu, disk = %d, blockno = " XSECTOR_FORMAT_STRING ", n_to_write = %d took %u (mSec) !!!!!",
			msd_dev_id, diskno, blockno, n_to_write, passedTime);
		}
	}
	if (X_OK != res) {
		XTVFS_Report_XDAT(E_XDAT_TEST_XTVFS_ROOT_DIR, E_XDAT_LOG_LEVEL_ERR ," MSD_HIGH_Write failed, sector = " XSECTOR_FORMAT_STRING ", n_to_write = %d, status = 0x%x took %u (mSec) !!!!!",
		blockno, n_to_write, res, passedTime);
	}
	return(res);

}

/*---------------------------------------------------------------------------*/
XSTATUS root_dir_devio_lock_write(int ppartno, XSECTOR blockno, byte * buf, word n_to_write)
/*!<
  \Description: OS_CLAIM_DRIVE_IO / OS_RELEASE_DRIVE_IO decorator for root_dir_devio_write
  \Parameters:
      \- ppartno : in, ppart number
      \- blockno : in, block number
      \- buf : in, buffer address
      \- n_to_write : in, number of blocks to write
  \Returns:
	X_OK: The operation succeeded.
	X_ERROR: The operation failed.
	XHddLow_POWER_STATE_NOT_READY: The operation failed because the disk was in a non-operational power mode.
\*---------------------------------------------------------------------------*/
{
	XSTATUS stat;
	int     diskno ;

    diskno = PPARTNO_TO_DISKNO(ppartno);

	OS_CLAIM_DRIVE_IO(diskno);
	stat = root_dir_devio_write(diskno, blockno, buf, n_to_write);
	OS_RELEASE_DRIVE_IO(diskno);
	return stat;
}

/*---------------------------------------------------------------------------*/
XSTATUS root_dir_devio_lock_read(int ppartno, XSECTOR blockno, byte * buf, word n_to_read)
/*!<
  \Description: OS_CLAIM_DRIVE_IO / OS_RELEASE_DRIVE_IO decorator for root_dir_devio_read
  \Parameters:
      \- ppartno : in, ppart number
      \- blockno : in, block number
      \- buf : in, buffer address
      \- n_to_read : in, number of blocks to read
  \Returns:
	X_OK: The operation succeeded.
	X_ERROR: The operation failed.
	XHddLow_POWER_STATE_NOT_READY: The operation failed because the disk was in a non-operational power mode.
\*---------------------------------------------------------------------------*/
{
	XSTATUS stat;
	int     diskno ;

    diskno = PPARTNO_TO_DISKNO(ppartno);

	OS_CLAIM_DRIVE_IO(diskno);
	stat = root_dir_devio_read(diskno, blockno, buf, n_to_read);
	OS_RELEASE_DRIVE_IO(diskno);
	return stat;
}



