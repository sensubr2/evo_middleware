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
  EBS - RTFS (Real Time File Manager)

	Project:		XTV
	Module:			XTVFS
	Last changed by $Author: Szak $
	$Modtime: 7/29/04 14:00 $
	$Revision: 1 $
****************************************************************************
    CHKDSK.C   - Check Files System Integrity

Summary

    CHKDSK

 Description
    This program scans the physical partition searching for crosslinked chains and
    and lost clusters. If the -f argument is present it converts lost
    chains to FILE???.CHK in the root, and file sizes are adjusted if
    they are not correct.

    If -v is specified every file on the physical partition is listed. If crossed cluster
    chains are found the files/directories containing them are printed.

    NOTE: This program is portable except for calls to exit.

Bugs:
    This routine does not recognize bad directories as well as it could.
    While travesring directories it calls pc_fndnode(). This in itself is
    good but we have to add validation code to fndnode and makenode (soon).

Returns:

Example:


****************************************************************************/
/* Tips for usage:

      A. First run chkdsk without the "save lost clusters" option.
      B. If there are any crossed files make copies of them. Chances are all
          copies will end up fine since copy will copy only file_size bytes.
          Delete the original files.
      C. If there are crossed chains in a directory first recreate the
          directory in another subdirectory. Then delete all files
          and subdirectories inside the bad subdirectory. If the dir is
          crossed with a file treat the file as in part B.
      D. You will probably not be able to delete the bad directory
          because it is non-empty. There is no API call similar to the
          icheck -p call in unix. A very slightly modified version of
          pc_unlink() could provide this service (don't check for
          ADIRENT).
      E. If any files are reported to have the wrong size make a copy of them.
      F. run chkdsk with "save lost clusters" on to fix up the file system.

*/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
#ifndef __KERNEL__
#include <string.h>
#include <assert.h>
#include <stdio.h>
#else
#include <linux/string.h>
#endif /*__KERNEL__*/
#include "xtvdisk.h"
#include "dosinode.h"
#include "freespace.h"
#include "xtvfsutil.h"
#include "xtvfs_xdebug.h"
#include "extmanager.h"

#ifdef XTVSER_FEATURE_PMON_ON
#include "pmon_perf.h"
#endif /*XTVSER_FEATURE_PMON_ON*/

XDEBUG_DEFINE_FILE("chkdsk.c",XFS) 

#define MAX_NUMBER_OF_FILENAMES_TO_STORE (STR_WRITE + STR_CUT + STR_DIVIDED)
typedef CLUSTERTYPE CLTYPE; /* needed by chain_size() */

/************************************************************************
 *                                                                      *
 * Function prototypes                                                  *
 *                                                                      *
 ************************************************************************/

static void print_statistics(void);
static void print_crossed_files(void);
static short allocate_chkdsk_core(void);
static short write_lost_chains(void);
static short build_chk_file(long bad_chain_no, long current_file_no, long *ret_file_no);
static short scan_all_files(char *dir_name);
static short process_used_map(DROBJ *pobj, char *filename);
static dword scan_for_bad_lfns(DROBJ *pmom);
static short scan_crossed_files(char *dir_name);
static short process_crossed_file(DROBJ *pobj, char *filename);
static short check_lost_clusters(LPARTITION  *plpart);
static dword count_lost_clusters(LPARTITION  *plpart);
static CLTYPE chain_size(CLTYPE cluster);
static byte GetBit(byte *bitmap, dword idx);
static void SetBit(byte *bitmap, dword idx);
void CHKDSK_SetBit(LPARTITION* plpart, unsigned long cluster);
static int isExtentTableEndConsistent(EXTENT* lastExtents, int i);
static XTVFSSTATUS CHKDSK_ReadExtentTable(PCFD 	handle, EXTENT* lastExtents, XI64 *pxsize, 
					int *pnumberReadExtents, XI64 *preadOffset, unsigned long* pnumberExtentInTheLastTable);
static XTVFSSTATUS CHKDSK_FixExtentFile(PCFD handle, EXTENT* lastExtents, XI64 *pwriteOffset);
static void CHKDSK_DumpTable(EXTENT* lastExtents, int numberReadExtents);
static int AreMiddleExtentsEqual(EXTENT* lastExtents);
static XTVFSSTATUS CHKDSK_CheckExtentFileEnd0(PCFD 	handle, EXTENT* lastExtents,  
											int numberReadExtents, XI64 *pxsize);


/************************************************************************
 *                                                                      *
 * Programmer modifiable constants                                      *
 *                                                                      *
 ************************************************************************/

#define NCROSSED_ALLOWED 50
/* For controlling how much to alloc. You may change it . */

#define NLOST_ALLOWED 50
/* For controlling how much to alloc. You may change it . */

#define MAX_RECURSION_DEPTH 8
/* For controlling how deep you will allow the directory traversal to
go. This guards against stack overflow in systems with deeply nested
subdirectories. Each recursion chews up around 160 bytes if EMAXPATH
is 145. Less if EMAXPATH is smaller. */

#define DEFAULT_CLUSTER_BITMAP_SIZE (8UL*1024UL)

/*	Default value for bit map array size.
	The size of the bit map which is used to store the used cluster bitmap is of importance to the
	time needed for the algorithm. The size 180k is the best, as this was analyzed to contain all
	of the clusters in the FAT in a 2TB disk. (i.e. 180*8 clusters). If possiable 
	(if it is the first drive to been initialized), the extent buffer will be used. 
	Otherwise the value above will be used.
	For example, 8k buffer will be enough for 64k cluster, which is good for 64k *3008 sectors.
	This equals to a disk of 100 GB stream size and 2.15 GB data size. So, a disk of 160 GB will need two passes.
*/

/************************************************************************
 *                                                                      *
 * CHKDSK parameters - set parameters here if no console input is       *
 *  available                                                           *
 *                                                                      *
 ************************************************************************/

#define VERBOSE TRUE
/* Set to TRUE for verbose mode; FALSE for silent mode */

#define WRITE_CHAINS FALSE
/* Will save lost clusters in FILE???.CHK */

#define DELETE_BAD_LFNS FALSE
/* Will delete any invalid long file name information lying around */

#ifdef XTVSER_CONFIG_PROJECT_XCATALOG_MAX_SIZE
#define MAX_FILE_NUMBER ((XTVSER_CONFIG_PROJECT_XCATALOG_MAX_SIZE) - 1)
#else  /* XTVSER_CONFIG_PROJECT_XCATALOG_MAX_SIZE */
#define MAX_FILE_NUMBER   (999)
#endif /* XTVSER_CONFIG_PROJECT_XCATALOG_MAX_SIZE */

/************************************************************************
 *                                                                      *
 * CHKDSK data structures                                               *
 *                                                                      *
 ************************************************************************/

typedef struct _FILE_NAMES_TO_RECOVER_ENTRY {
	unsigned long 	LastExtCluster;
	unsigned int is_valid ; 
	char filename[EMAXPATH+3];  /*the maximal path, plus three characters for drive letter*/
} FILE_NAMES_TO_RECOVER_ENTRY ;

typedef struct crossed_file
{
	char  file_name[EMAXPATH];
	struct crossed_file *pnext;
}
CROSSED_FILE;

typedef struct crossing_point
{
	CLTYPE cluster;
	struct crossed_file *plist;
}
CROSSING_POint;

/* The program uses a lot of global data. To keep it manageable we put
   it all in one big structure. */

typedef struct chk_global
{
	short  write_chains;                    /* TRUE if -f flag  */
	LPARTITION *ppart_structure;           /* The LOGICAL PARTITION we are working on */
	dword  n_user_files;                    /* Total #user files found */
	dword  n_hidden_files;                  /* Total #hidden files found */
	dword  n_user_directories;              /* Total #directories found */
	CLTYPE n_free_clusters;                 /* # free available clusters */
	CLTYPE n_bad_clusters;                  /* # clusters marked bad */
	CLTYPE n_file_clusters;                 /* Clusters in non hidden files */
	CLTYPE n_hidden_clusters;               /* Clusters in hidden files */
	CLTYPE n_dir_clusters;                  /* Clusters in directories */
	CROSSED_FILE *crossed_file_freelist;    /* Freelist of crossed file structures */
	CROSSING_POint crossed_points[NCROSSED_ALLOWED]; /* Array: containing
	                                               cluster number and a list of
	                                               files crossed at that cluster. */
	dword  n_crossed_points;                /* Number of crossed chains. */
	CLTYPE lost_chain_list[NLOST_ALLOWED];  /* Array listheads of lost chains */
	dword  n_lost_chains;                   /* # lost chains */
	dword  n_lost_clusters;                 /* # lost clusters */
	byte   *bm_used;  						/* Pointer bitmap of all clusters used  by directories/files */
	byte   bm_array[DEFAULT_CLUSTER_BITMAP_SIZE];  /* Bitmap of all clusters used  by directories/files */
	short be_verbose;                       /* BE_VERBOSE */
	/* Use a global buffer so we don't load the stack up during recursion */
	char gl_file_name[13];
	char gl_file_path[EMAXPATH];
	short recursion_depth;                  /* how deep in the stack we are */

	dword n_bad_lfns;               /* # corrupt/disjoint win95 lfn chains */
	short delete_bad_lfn;

	/* These fields bound the cluster map processing so we can process
	   disks with very large FATs by making multiple passes */
	dword cl_start;
	dword cl_end;
	short on_first_pass;
}
CHK_GLOBAL;



/************************************************************************
 *                                                                      *
 * GLOBAL DATA                                                          *
 *                                                                      *
 ************************************************************************/

/* This is where all the globals are kept. */
CHK_GLOBAL  gl;
CROSSED_FILE  crossed_file_core[NCROSSED_ALLOWED]; /* Base of the list */

/* The list of file names to fix at the end of mount, if there is a free last cluster */
static FILE_NAMES_TO_RECOVER_ENTRY s_file_names_to_recover_from_extra_last_cluster[MAX_NUMBER_OF_FILENAMES_TO_STORE]; 

/************************************************************************
 *                                                                      *
 * MAIN PROGRAM                                                         *
 *                                                                      *
 ************************************************************************/

XTVFSSTATUS XtvfsChkLpart(int ppartno, LPART_TYPE lpart_type,int write_chains)
{
    XTVFSSTATUS status = XTVFS_ERROR;
    char        root_path[EMAXPATH];
	unsigned long bitmap_size; 
	int extent_buf_used = 0;

	XDEBUG_DEFINE_FUNC(XtvfsChkLpart);
	

#ifdef XTVSER_FEATURE_PMON_ON
    XLONG   temp = 0;
    XULONG  bytespcluster = 0;
	CLUSTERTYPE	freeSpaceInMega;
	CLUSTERTYPE	usedSpaceInMega;
#endif/*XTVSER_FEATURE_PMON_ON*/
	memset(s_file_names_to_recover_from_extra_last_cluster, 0, 
			sizeof(s_file_names_to_recover_from_extra_last_cluster));
	memset((PFBYTE)&gl, 0, sizeof(gl));
	gl.write_chains = (short)write_chains;
	gl.be_verbose = VERBOSE;
	gl.delete_bad_lfn = DELETE_BAD_LFNS;

XDEBUG_LOW_REPORT_2(0u, "ENTER: ppartno=%d,lpart_type=%s",ppartno,GetPartitionString(lpart_type));

	XERR_GO(XtvFsInitialised()) ;
	XERR_CHECK_RAISE(IS_VALID_PPART_NUMBER(ppartno), status, XTVFS_E_ARGUMENT) ;
	
	gl.ppart_structure = 0;
	gl.ppart_structure = pc_prtno2prt(ppartno,lpart_type,TRUE);
	XERR_CHECK_RAISE(NULL != gl.ppart_structure, status, XTVFS_E_ARGUMENT);
	XERR_CHECK_RAISE(pc_setdflt_ppartno(ILLEGAL_CONTEXT,ppartno), status, XTVFS_ERROR);
		
	/* Allocate the data structures we'll need we pass in
		the size of the fat so we know how many bits we'll need to allocate
		in our "used" bitmap. */

		if (!allocate_chkdsk_core()) {
			XERR_RAISE(status,XTVFS_ERROR); 
		}
		gl.bm_used = NULL;
		if (0 == XtvfsGetMountCount()) {
			gl.bm_used = (byte *) GetExtentPool();
			bitmap_size = GetExtentPoolSize();
			extent_buf_used = 1;
		}
		else {
		/* if this is second mount or if extent poll cannot be used (XtvfsGetMountCount returns NULL)
			use the default static buffer */
			gl.bm_used = gl.bm_array;
			bitmap_size = DEFAULT_CLUSTER_BITMAP_SIZE; 
			extent_buf_used = 0;
		}

		XDEBUG_LOW_REPORT_1(0u,"bitmap_size=%lu",bitmap_size); 
		gl.on_first_pass = 1;
		gl.cl_start = 2;
		gl.cl_end = bitmap_size*8 + 2;
		if (gl.cl_end > gl.ppart_structure->maxfindex+1) { 
			gl.cl_end = gl.ppart_structure->maxfindex+1;
		}
		
		while (gl.cl_start < gl.ppart_structure->maxfindex) {
			XDEBUG_LOW_REPORT_1(0u,"cluster: %lu ",gl.cl_start);
			memset(gl.bm_used,0,(int) bitmap_size); 
			gl.n_user_files = 0;
			gl.n_hidden_files = 0;
			gl.n_user_directories = 0;
			
			/* Build a "used" map plus get statistics on cluster usage */
			XDEBUG_LOW_REPORT_0(0u,"Scanning Files...");
			/* "\\" refers to the default partition path,which was set few lines ago by pc_setdflt_ppartno*/
			if (!scan_all_files("\\")) {
				status = XtvfsGetContextCWDWithoutLock(ILLEGAL_CONTEXT,root_path);
				/*Set null string in case of error*/
				if(XTVFS_SUCCEED != status) {
					strcpy(root_path,"");
				}
				XDEBUG_LOW_REPORT_1(0u,"Failed Scanning Logical partition Files.CWD = %s",root_path);
				XTVFS_Report_XDAT(E_XDAT_TEST_XTVFS_INIT_PPART, E_XDAT_LOG_LEVEL_ERR , " Scanning_Logical_partition_Files failed!!!!!");
				XERR_RAISE(status, XTVFS_ERROR); 
			}
			else {
				XTVFS_Report_XDAT(E_XDAT_TEST_XTVFS_INIT_PPART, E_XDAT_LOG_LEVEL_TRACE , " Scanning_Logical_partition_Files succeeded");
			}
			
			
			/* Now check if any allocated clusters are unaccounted for */
			XDEBUG_LOW_REPORT_0(0u," Scanning FAT...");
			if (!check_lost_clusters(gl.ppart_structure)) {
				XDEBUG_LOW_REPORT_0(0u, "Failed Scanning FAT");
				XTVFS_Report_XDAT(E_XDAT_TEST_XTVFS_INIT_PPART, E_XDAT_LOG_LEVEL_ERR , " Scanning_FAT failed!!!!!");
				XERR_RAISE(status, XTVFS_ERROR); 
			}
			else {
				XTVFS_Report_XDAT(E_XDAT_TEST_XTVFS_INIT_PPART, E_XDAT_LOG_LEVEL_TRACE , " Scanning_FAT succeeded");
			}
			
			
			/* Advance the active cluster window */
			gl.cl_start = gl.cl_end;
			gl.cl_end += bitmap_size*8;
			if (gl.cl_end > gl.ppart_structure->maxfindex+1) {
				gl.cl_end = gl.ppart_structure->maxfindex+1;
			}
			gl.on_first_pass = 0;
			
		}
		if (extent_buf_used) {
			ReleaseExtentPool();
			extent_buf_used = 0;
		}
		gl.bm_used = NULL ;		
		XDEBUG_LOW_REPORT_0(0u, " lost chains analize...");
		
		/* If there are lost chains, count the clusters inside. */
		if (gl.n_lost_chains){
			count_lost_clusters(gl.ppart_structure);
			XTVFS_Report_XDAT(E_XDAT_TEST_XTVFS_INIT_PPART, E_XDAT_LOG_LEVEL_ERR , " Scanning_Lost_Clusters_found clean !!!");
		}
		else {
			XTVFS_Report_XDAT(E_XDAT_TEST_XTVFS_INIT_PPART, E_XDAT_LOG_LEVEL_TRACE , " Scanning_Lost_Clusters succeeded");
		}
		
		
		/* Now recover lost chains into .CHK files */
		if (gl.n_lost_chains) {
			if (gl.write_chains) {
				XDEBUG_LOW_REPORT_0(0u, "      Creating .CHK Files");
				if (!write_lost_chains()) {
					XDEBUG_LOW_REPORT_0(0u, "Failed creating .CHK Files");
					XTVFS_Report_XDAT(E_XDAT_TEST_XTVFS_INIT_PPART, E_XDAT_LOG_LEVEL_ERR , " Scanning_Lost_Clusters Failed creating .CHK Files!!");
					XERR_RAISE(status, XTVFS_ERROR); 
				}
			}
			else {
				XDEBUG_WARNING_0(0u, "     Use -f option to create .CHK files");
			}
		}
		
		XDEBUG_LOW_REPORT_0(0u, " crosed chains analize...");
		/* If there are crossed chains we have to rescan the whole file
		system looking for the files that contain he crossed chains. */
		if (gl.n_crossed_points) {
			XTVFS_Report_XDAT(E_XDAT_TEST_XTVFS_INIT_PPART, E_XDAT_LOG_LEVEL_ERR , " Scanning_Crossed_Chains_found XTVFS_will_fix !!!!!");
			/* "\\" refers to the default partition path,which was set at check start by pc_setdflt_ppartno*/
			if (!scan_crossed_files("\\")) {
				XERR_RAISE(status, XTVFS_ERROR); 
			}
		}
		
		XTVFS_Report_XDAT(E_XDAT_TEST_XTVFS_INIT_PPART, E_XDAT_LOG_LEVEL_TRACE , " Scanning_Crossed_Chains succeeded");
		
		/* Now print the statistics */
		print_statistics();
		
		/* print the names of files with crossed chains. */
		if (gl.n_crossed_points) {
		XDEBUG_WARNING_0(0u, "      Crossed Chains Were Found\n");
			print_crossed_files();
		}

	status = XTVFS_SUCCEED ; 
XDEBUG_EXIT_POINT
	if (extent_buf_used) {
		ReleaseExtentPool();
		gl.bm_used = NULL ;		
	}
	XDEBUG_LOW_REPORT_1(0u,"EXIT: status=0x%x", status);
#ifdef XTVSER_FEATURE_PMON_ON

    XI64GetLong(&(gl.ppart_structure->xbytespcluster),&temp,&bytespcluster);

	/* Original :   
	freeSpaceInMega = (((gl.n_free_clusters)/1024)*bytespcluster)/1024;
	usedSpaceInMega = (((gl.ppart_structure->maxfindex - gl.n_free_clusters)/1024)*bytespcluster)/1024;
	    changed to avoid a 64bit division in a kernel 
	    no overflow because n_free_clusters max vaule is 2^28 */

	freeSpaceInMega = ((((gl.n_free_clusters)/1024)/1024)*bytespcluster);
	usedSpaceInMega = (((gl.ppart_structure->maxfindex - gl.n_free_clusters)/1024/1024)*bytespcluster);
    switch(lpart_type)
    {
        case STREAM_PARTITION:
            PMON_PERF_BOOT_FILESTREAM_INFO(ppartno,
                gl.ppart_structure->phpart->ppart_letter,
				freeSpaceInMega,
                usedSpaceInMega,
                gl.n_user_files)
            break;
        case DATA_PARTITION:
            PMON_PERF_BOOT_FILEDATA_INFO(ppartno,
                gl.ppart_structure->phpart->ppart_letter,
				freeSpaceInMega,
				usedSpaceInMega,
                gl.n_user_files)
            break;
    }
#endif/*XTVSER_FEATURE_PMON_ON*/
	return status;

}

/************************************************************************
 *                                                                      *
 * User I/O functions                                                   *
 *                                                                      *
 ************************************************************************/

void print_statistics()                                             /*__fn__*/
{
	XSECTOR ltemp;

	tm_printf_3("       %ld user files in %ld directories\n", (dword)gl.n_user_files, (dword)gl.n_user_directories);
	ltemp = GET_NUMSECS(gl.ppart_structure);
	ltemp *= 512;
	tm_printf_2( XSECTOR_FORMAT_STRING "  bytes total disk space\n", ltemp);

	ltemp =   gl.n_hidden_clusters;
	ltemp *=  gl.ppart_structure->secpalloc;
	ltemp *= 512;
	tm_printf_3( XSECTOR_FORMAT_STRING "  bytes in %ld hidden files\n", ltemp, (dword)gl.n_hidden_files);

	ltemp =   gl.n_dir_clusters;
	ltemp *=  gl.ppart_structure->secpalloc;
	ltemp *= 512;
	ltemp += GET_SECPROOT(gl.ppart_structure) * 512;
	tm_printf_3( XSECTOR_FORMAT_STRING "  bytes in %ld directories\n", ltemp, (dword)gl.n_user_directories);

	ltemp =   gl.n_file_clusters;
	ltemp *=  gl.ppart_structure->secpalloc;
	ltemp *= 512;
	tm_printf_3( XSECTOR_FORMAT_STRING "  bytes in %ld user files\n", ltemp, (dword)gl.n_user_files);

	ltemp =   gl.n_bad_clusters;
	ltemp *=  gl.ppart_structure->secpalloc;
	ltemp *= 512;
	tm_printf_2( XSECTOR_FORMAT_STRING "  bytes in bad sectors\n", ltemp);

	ltemp =   gl.n_free_clusters;
	ltemp *=  gl.ppart_structure->secpalloc;
	ltemp *= 512;
	tm_printf_2(XSECTOR_FORMAT_STRING  "  bytes available on disk\n", ltemp);

	tm_printf_2("\n    %6.6u Bytes Per Allocation Unit\n", gl.ppart_structure->secpalloc * 512);
	tm_printf_2("    %6.6ld Total Allocation Units On Disk\n", (dword)(gl.ppart_structure->maxfindex - 1));
	tm_printf_2("    %6.6ld Available Allocation Units On Disk\n", (dword)gl.n_free_clusters);

	tm_printf("\n");
	if (gl.n_lost_chains) {
		tm_printf_3 ("        %6.6ld lost clusters found in %6.6ld lost chains\n", (dword)gl.n_lost_clusters, (dword)gl.n_lost_chains);
	}

	if (gl.n_bad_lfns) {
		if (gl.delete_bad_lfn) {
			tm_printf_2 ("%6.6ld bad long file name chains found and deleted\n", (dword)gl.n_bad_lfns);
		} else {
			tm_printf_2 ("%6.6ld bad long file name chains found\n", (dword)gl.n_bad_lfns);
		}
	}
}

/* Print the names of all files that we were able to determine were crossed */
void print_crossed_files()                                          /*__fn__*/
{
	short i;
	CROSSED_FILE *pcross;
	short n_printed;
	XDEBUG_DEFINE_FUNC(print_crossed_files); 

	for (i = 0; i < (short) gl.n_crossed_points; i++) {
		XDEBUG_WARNING_1(0u, "      Chains Crossed at Cluster %ld\n", (long) gl.crossed_points[i].cluster);
		pcross = gl.crossed_points[i].plist;
		n_printed = 0;
		while (pcross) {
			XDEBUG_WARNING_1(0u, "             %s\n", pcross->file_name);
			pcross = pcross->pnext;
			n_printed += 1;
		}
		if (!n_printed){
			/* This comment aim is to avoid non debug compilation warning*/
			XDEBUG_WARNING_1(0u, "      %d Lost Chains\n",n_printed);
		} else if (n_printed == 1) {
			/* This comment aim is to avoid non debug compilation warning*/
			XDEBUG_WARNING_0(0u, "		 A Lost Chain\n");
		}
	}
}


/************************************************************************
 *                                                                      *
 * Init/exit functions                                                  *
 *                                                                      *
 ************************************************************************/

/* Allocate core for lost chains and crossed files. */
short allocate_chkdsk_core(void)                        /*__fn__*/
{
	long i;

	gl.recursion_depth = 0;

	memset((PFBYTE)gl.crossed_points, 0, NCROSSED_ALLOWED*sizeof(CROSSING_POint));
	memset((PFBYTE)gl.lost_chain_list, 0, NLOST_ALLOWED * sizeof(CLTYPE));
	/* Build a freelist we can use for crossed files */
	gl.crossed_file_freelist = crossed_file_core;
	for (i = 0; i < NCROSSED_ALLOWED-1; i++) {
		gl.crossed_file_freelist->pnext = gl.crossed_file_freelist+1;
		gl.crossed_file_freelist++;
	}
	gl.crossed_file_freelist->pnext = 0;
	gl.crossed_file_freelist = crossed_file_core;
	return(TRUE);
}


/************************************************************************
 *                                                                      *
 * Functions for saving lost chains to CHK files                        *
 *                                                                      *
 ************************************************************************/

/* Create a FILEXXXX.CHK file for each found lost chain */
short write_lost_chains()                                           /*__fn__*/
{
	long current_chk_file;
	long i;
	current_chk_file = 0;
	for (i = 0; i < (long) gl.n_lost_chains; i++) {
		if (!build_chk_file(i, current_chk_file, &current_chk_file)) {
			return(FALSE);
		}
	}
	return(TRUE);
}

/* Given a lost chain number and a likely starting point for the
   FILE???.CHK file create the file from the lost chain. */
short build_chk_file(long bad_chain_no, long current_file_no, long *ret_file_no)    /*__fn__*/
{
	char filename[13];
	long remainder;
	long temp;
	PCFD fd = -1;
	PC_FILE *pfile;
	XTVFSSTATUS ret;
	for ( ; current_file_no < MAX_FILE_NUMBER;  current_file_no++) {
		/* Create a file name */
		strcpy(filename, "\\FILE000.CHK");
		temp = (short) (current_file_no/100);
		filename[5] = (char) ('0' + temp);
		remainder = (short) (current_file_no - (temp * 100));
		temp = (short) (remainder/10);
		filename[6] = (char) ('0' + (char) temp);
		remainder = (short) (remainder - (temp * 10));
		filename[7] = (char) ('0' + remainder);

		/* Try to open it exclusive. This will fail if the file exists */
		ret = po_open(filename, (word)PO_CREAT|PO_EXCL|PO_WRONLY,
					  (word)PS_IREAD|PS_IWRITE, 0, &fd);
		if ( (XTVFS_SUCCEED == ret) && (fd >= 0) ) {
			/* Get underneath the file and set the first cluster to the
			   beginning of the lost_chain. */
			pfile = pc_fd2file(fd, FALSE);
			pc_pfinode_cluster(pfile->pobj->plpart,pfile->pobj->finode,
							   gl.lost_chain_list[bad_chain_no]);
			/* Update the size. size not more then terabyte!!!*/
			XI64SetLong(&pfile->pobj->finode->fsize, 0L, chain_size(pc_finode_cluster(pfile->pobj->plpart,pfile->pobj->finode)));
			XI64ShiftL(&pfile->pobj->finode->fsize, &pfile->pobj->finode->fsize, 9);  /* mutiply by sector size = 512 */
			pfile->needs_flush = TRUE;
			ret = pc_update_inode(pfile->pobj, TRUE, TRUE) ;
			if (XTVFS_SUCCEED != ret) {
				po_close(fd);
				return FALSE ;
			}
			/* Close the file. This will write everything out. */
			po_close(fd);
			break;
		}
	}

	/* If we get here it didn't work */
 	if (current_file_no == MAX_FILE_NUMBER) {
		return(FALSE);
 	}
	/* Return the next ??? for FILE???.CHK that will probably work */
	*ret_file_no =  (short) (current_file_no + 1);
	return(TRUE);
}



/************************************************************************
 *                                                                      *
 * File/Directory Scanning                                              *
 *                                                                      *
 ************************************************************************/

/* Scan all files/directories on the partition -
 *  Mark all used clusterd in the used bit map.
 *  Note any crossed cluster chains
 *  Adjust any incorrect file sizes
 */


/* int scan_all_files(char *dir_name)
 *
 *  This routine scans all subdirectories and does the following:
 *   . calculates gl.n_user_directories
 *   . calculates gl.n_hidden_files
 *   . calculates gl.n_user_files
 *       Then it calls process_used_map for each file in the directory and
 *       for the directory itself .
 *     process_used_map does the following:
 *   .       calculates gl.n_dir_clusters
 *   .       calculates gl.n_hidden_clusters
 *   .       calculates gl.n_file_clusters
 *   .       notes and if writing adjusts incorrect filesizes
 *   .       finds crossed chains
 *   . calls scan_for_bad_lfns (if VFAT is enabled)
 *   .
 *   . scan_all_files calls itself recursively for each subdirectory it
 *   . encounters.
 *   .
 *   .
 */

short scan_all_files(char *dir_name)                                /*__fn__*/
{
	int			context = ILLEGAL_CONTEXT;
	DROBJ		*directory, *base_dir /* Copy of folder for reuse in the second loop*/;
	DROBJ		*entry;
	char        ldir_name[EMAXPATH];
	int			directoryAllocated = FALSE ;
 	XTVFSSTATUS status = XTVFS_ERROR;

	XDEBUG_DEFINE_FUNC(scan_all_files); 

	if (gl.be_verbose) {
		XDEBUG_LOW_REPORT_1(0u,"ENTER: dir_name=%s",dir_name); 
		}

	XERR_CHECK_RAISE(gl.recursion_depth <= MAX_RECURSION_DEPTH,status, XTVFS_ERROR); 
	gl.recursion_depth += 1;

	/* Find the directory for scanning the dir for files */
	status = pc_fndnode(dir_name, &directory, context);
	if ((XTVFS_SUCCEED != status) || (NULL == directory)) {
		XTVFS_Report_XDAT(E_XDAT_TEST_XTVFS_INIT_PPART, E_XDAT_LOG_LEVEL_ERR , " Failed Scanning Directory %s (1)", dir_name);
		XTVFS_Report_XDAT(E_XDAT_TEST_XTVFS_INIT_PPART, E_XDAT_LOG_LEVEL_ERR , " pc_fndnode failed on Directory %s (1)", dir_name);
		XDEBUG_WARNING_1(0u,"pc_fndnode failed on Directory %s", dir_name);
		XERR_RAISE(status, XTVFS_ERROR); 
	}
	directoryAllocated = TRUE ; 
	
	if (gl.on_first_pass) {
		gl.n_bad_lfns += scan_for_bad_lfns(directory);
	}
	if (!pc_isroot(directory)){
		gl.n_user_directories += 1;
	}
	base_dir = directory; /* save copy */
	/* Mark all of this Dirs clusters IN use, and look for crossed chains.
		This code is called twice for data and stream. 
		Check that we are processing the correct partition */
	if (directory->plpart == gl.ppart_structure) {
		if (!process_used_map(directory, dir_name)) {
			XTVFS_Report_XDAT(E_XDAT_TEST_XTVFS_INIT_PPART, E_XDAT_LOG_LEVEL_ERR , " Failed Scanning Directory %s (2)", dir_name);
			XDEBUG_WARNING_1(0u,"process_used_map failed on Directory %s", dir_name);
			/* The input folder entry is bad . No use to continue checking.
			No need to report error to calling function, since we want to continue checking other folders */
			XERR_RAISE(status, XTVFS_SUCCEED); 
		}
	}

	/* Scan through the directory looking for all files */
	entry = pc_get_inode(0,directory, "*", "*",TRUE);
	if (entry) {
		do {
			if (   !(entry->finode->fattribute & (AVOLUME | ADIRENT))
				&& (entry->plpart == gl.ppart_structure)
				) {
				pc_mfile(gl.gl_file_name, entry->finode->fname, entry->finode->fext);
				pc_mpath(gl.gl_file_path, dir_name, gl.gl_file_name);
				if (gl.be_verbose) {
					XDEBUG_LOW_REPORT_1(0u,"	%s",gl.gl_file_path);
				}
				if (entry->finode->fattribute & AHIDDEN) {
					gl.n_hidden_files += 1;
				} else {
					gl.n_user_files += 1;
				}
				/* Mark all of this File's clusters IN use, check the size
				   and look for crossed chains */
				if (!process_used_map(entry, gl.gl_file_path)) {
					XDEBUG_WARNING_1(0u,"Failed Scanning File %s", gl.gl_file_path);
					XTVFS_Report_XDAT(E_XDAT_TEST_XTVFS_INIT_PPART, E_XDAT_LOG_LEVEL_ERR , " Failed Scanning File %s (3)",  gl.gl_file_path);
				}
			}

		}     while (pc_get_inode(entry , directory, "*", "*",TRUE));
		pc_freeobj(entry);
	}
	directory = base_dir;
	/* Now we call scan_all_files() for each subdirectory */
	/* Find the directory for scanning the dir for files */


	/* Scan through the directory looking for all files */
	entry = pc_get_inode(0,directory, "*", "*",TRUE);
	if (entry) {
		do {
			/* Scan it if it is a directory and not "." or ".." */
			if (entry->finode->fattribute & ADIRENT) {
				if ( !pc_isdot(entry->finode->fname, entry->finode->fext) &&
						!pc_isdotdot(entry->finode->fname, entry->finode->fext) ) {
					pc_mfile(gl.gl_file_name, entry->finode->fname, entry->finode->fext);
					pc_mpath(ldir_name, dir_name, gl.gl_file_name);
					if (!scan_all_files(ldir_name)) {
						pc_freeobj(entry);
						XERR_RAISE(status, XTVFS_ERROR); 
					}
				}
			}
		} while (pc_get_inode(entry , directory, "*", "*",TRUE));
		pc_freeobj(entry);
	}
	status = XTVFS_SUCCEED;  
XDEBUG_EXIT_POINT
	if (TRUE == directoryAllocated ) {
		pc_freeobj(directory);
	}
	gl.recursion_depth -= 1;

	return (XTVFS_SUCCEED == status)? TRUE:FALSE; 
}

/*---------------------------------------------------------------------------*/
static int isExtentTableEndConsistent(EXTENT* lastExtents, int i)
/*!<
  \Description: Checks, that extent [i-1, i] in lastExtents could be the last in the file
  \Parameters: 
      \- lastExtents : in :array of the read last extents 
	\- i : in :extent number in lastExtents      
  \Returns: 1 if lastExtents could be the last in the file, 0 otherwise
\*---------------------------------------------------------------------------*/
{
	int ret;
	ret = (lastExtents[i].cl_offset >= lastExtents[i - 1].cl_offset);
	ret = ret && ( (lastExtents[i].cl_offset - lastExtents[i - 1].cl_offset))
			== ( (lastExtents[i].cl_start- lastExtents[i - 1].cl_start));
	return ret;
}

/*---------------------------------------------------------------------------*/
static int AreMiddleExtentsEqual(EXTENT* lastExtents)
/*!<
  \Description: Checks, that two middle of 4 read extents (the last of the 
		previous cluster and the first from the last cluster) are equal
  \Parameters: 
      \- lastExtents : in :array of the read last extents 
  \Returns: 1 if they are equal
\*---------------------------------------------------------------------------*/
{	
	int ret;
	ret = (lastExtents[2].cl_offset == lastExtents[1].cl_offset)
		&& (lastExtents[2].cl_start == lastExtents[1].cl_start);
	return ret;
}


/*---------------------------------------------------------------------------*/
static XTVFSSTATUS CHKDSK_ReadExtentTable(PCFD 	handle, EXTENT* lastExtents, XI64 *pxsize, 
				int *pnumberReadExtents, XI64 *preadOffset, unsigned long* pnumberExtentInTheLastTable)
/*!<
  \Description: Read the end of the extent file (max. 4 extents) in to lastExtents
  \Parameters: 
      \- handle : in : the extent file handle
      \- lastExtents : out :array for read the last extents 
      \- pxsize : out : fsize
      \- pnumberReadExtents : out : number of extents read
      \- preadOffset : out : offset in the extent file for table read.
      \- pnumberExtentInTheLastTable: out: the number of the last extent in the last table
  \Returns: XTVFSSTATUS
\*---------------------------------------------------------------------------*/
{
	XTVFSSTATUS 	status = XTVFS_ERROR;
	int				num_read;
	unsigned long	size, offset, bytespcluster;
	PC_FILE 		*p_extent_file;
	long			high;
	unsigned short	number_bytes_to_read = 3 * EXTENT_SIZE;
	XDEBUG_DEFINE_FUNC(CHKDSK_ReadExtentTable);
	
	p_extent_file = pc_fd2file(handle, 0);
	XI64GetLong(&p_extent_file->pobj->finode->fsize, &high, &size);	
	XERR_GO(size >= 2* EXTENT_SIZE);
	bytespcluster = p_extent_file->pobj->plpart->bytespcluster;
	*pnumberExtentInTheLastTable = ((size - EXTENT_SIZE) % bytespcluster)/EXTENT_SIZE + 1;
	if(*pnumberExtentInTheLastTable == 2){
		number_bytes_to_read = 4 * EXTENT_SIZE;
	}
	*pxsize = p_extent_file->pobj->finode->fsize;
	offset = (size > number_bytes_to_read) ? (size - number_bytes_to_read) : 0;
	XI64SetLong(preadOffset, 0, offset);
	status = po_lseek(handle, preadOffset, PSEEK_SET, 0);
	XERR_GO_P(status, XTVFS_SUCCEED);
	po_read(handle, (byte*)lastExtents, number_bytes_to_read, &num_read);
	*pnumberReadExtents = num_read / EXTENT_SIZE;
	status = XTVFS_SUCCEED;
XDEBUG_EXIT_POINT
	return status;
}

//if file ended by zeroes truncate it so not more than 1 zero lba_start left 
//and return XTVFS_DATA_LOST 
static XTVFSSTATUS CHKDSK_CheckExtentFileEnd0(
		PCFD 	handle, 				// in, extent file handle
		EXTENT	*lastExtents,  			// in, buffer, where the end of extent file was read
		int 	numberReadExtents,		// in, number of Extents in the buffer
		XI64 	*pextentFileSize 		// in, extent file size
		)
{
	XTVFSSTATUS 	status = XTVFS_ERROR;
	int				i, zero_extents_count, truncate_size;
	XI64 			size, x_truncate_size;
	XDEBUG_DEFINE_FUNC(CHKDSK_CheckExtentFileEnd0);

	// calculate zero_extents_count - count of the last extents with lba_start = 0
	if(numberReadExtents >= 3){
		for (i = numberReadExtents - 1; i >= 0; i--){
			if(lastExtents[i].cl_start > 0){
				break;
			}
		}
		zero_extents_count = numberReadExtents - i - 1;
		// In PFR we will be able to fix 1 and delete 1 extent	
		if( zero_extents_count > 1 ){	// we truncate zero_extents_count-1 extent to be able to fix the rest in PFR.
			truncate_size = (zero_extents_count - 1) * 8;	// bytes; 
			XI64SetLong(&x_truncate_size, 0, truncate_size);
			XI64Sub(&size, pextentFileSize, &x_truncate_size);
			status = po_truncate(handle, &size);
			XERR_GO(!status);
			XERR_RAISE(status, XTVFS_DATA_LOST);
		}
	}
	status = XTVFS_SUCCEED;
XDEBUG_EXIT_POINT
	return status;
}



/*---------------------------------------------------------------------------*/
static XTVFSSTATUS CHKDSK_FixExtentFile(PCFD handle, EXTENT* lastExtents, XI64 *pwriteOffset)
/*!<
  \Description: Fixes the last extent in the table
  \Parameters: 
      \- handle : in : the extent file handle
      \- lastExtents : in :array of the read last extents 
      \- pwriteOffset :in : offset of the lastExtents in the extent file 
  \Returns: XTVFSSTATUS
\*---------------------------------------------------------------------------*/
{
	XTVFSSTATUS 	status = XTVFS_ERROR;
	int				num_written;
	XDEBUG_DEFINE_FUNC(CHKDSK_FixExtentFile);
	lastExtents[1].cl_start = lastExtents[0].cl_start +
			lastExtents[1].cl_offset - lastExtents[0].cl_offset;
	status = po_lseek(handle, pwriteOffset, PSEEK_SET, 0);
	XERR_GO_P(status, XTVFS_SUCCEED);
	po_write(handle, (byte*)lastExtents, 2 * EXTENT_SIZE, &num_written);
	status = XTVFS_SUCCEED;
XDEBUG_EXIT_POINT
	return status;
}

/*---------------------------------------------------------------------------*/
static void CHKDSK_DumpTable(EXTENT* lastExtents, int numberReadExtents)
/*!<
  \Description: Print to log end of extent file
  \Parameters: 
      \- lastExtents : in :array of the read last extents 
      \- numberReadExtents : in : the number of extents to print
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(CHKDSK_DumpTable);
	XDEBUG_WARNING_1(0U, "numberReadExtents = %d", numberReadExtents);
	ARGSUSED_PVOID((PFVOID)lastExtents);
	switch(numberReadExtents){
	case 4:	
		XDEBUG_WARNING_4(0U, "Offset %lu, %lu, %lu, %lu", 
			lastExtents[0].cl_offset, lastExtents[1].cl_offset,
	 		lastExtents[2].cl_offset, lastExtents[3].cl_offset);
		XDEBUG_WARNING_4(0U, "LBA    %lu, %lu, %lu, %lu", 
			lastExtents[0].cl_start, lastExtents[1].cl_start, 
			lastExtents[2].cl_start, lastExtents[3].cl_start);
		break;
	case 3: 
		XDEBUG_WARNING_3(0U, "Offset %lu, %lu, %lu", 
			lastExtents[0].cl_offset, lastExtents[1].cl_offset,
			lastExtents[2].cl_offset);
		XDEBUG_WARNING_3(0U, "LBA	 %lu, %lu, %lu", 
			lastExtents[0].cl_start, lastExtents[1].cl_start, 
			lastExtents[2].cl_start);
		break;
	case 2: 
		XDEBUG_WARNING_2(0U, "Offset %lu, %lu", 
			lastExtents[0].cl_offset, lastExtents[1].cl_offset);
		XDEBUG_WARNING_2(0U, "LBA	 %lu, %lu", 
			lastExtents[0].cl_start, lastExtents[1].cl_start);
		break;
	case 1: 
		XDEBUG_WARNING_1(0U, "Offset %lu", lastExtents[0].cl_offset);
		XDEBUG_WARNING_1(0U, "LBA	 %lu", lastExtents[0].cl_start);
		break;
	default:	
		XDEBUG_ERROR_0(0U, "wrong numberReadExtents");
	}
}
/* Open extent file corresponding to given stream file */
static XTVFSSTATUS OpenExtentFile(
		LPARTITION 	*plpart, 			//in, logical partition 
		const char	*fileName, 			//in, the stream file name 
		PCFD 		*handle,  			//out, the opened extent file name
		EXTENT_FILE_BASE *pextentBase	//out, base of the opened extent file
		)
{
	char			*ppart_letter;
	char 			filename[EMAXPATH+3];  /*the maximal path, plus three characters for drive letter*/
	XDEBUG_DEFINE_FUNC(OpenExtentFile);
	
	ppart_letter = plpart->phpart->ppart_letter;
	if (strlen(fileName) > (sizeof(filename)-3)) {
		return XTVFS_ERROR;
	}
	sprintf(filename,"%c%c%s",ppart_letter[0],ppart_letter[1],fileName);

	return FindBaseToOpenExtentFile(filename, EXTENT_FILE_BASES_COUNT,
				PO_RDWR, 0, filename, pextentBase, handle, -1);
}

/* check extent file end consistancy, return true, if it is OK */
static int CheckExtentTable(
		EXTENT* lastExtents, 				//the last Extents of the extent file
		int 	numberReadenExtents, 		// lenght of lastExtents
		int 	bfirstPairIsLast, 			// the first Pair in lastExtents confirms to Last extent condition 
		unsigned long 	numberExtentsInLastTable	// the count of Extents In the Last Table of the extent file
		)
{
	int is_table_ok = 0;
	XDEBUG_DEFINE_FUNC(CheckExtentTable);
	
	switch(numberReadenExtents){
	case 4:		/* last cluster containing only 2 extents */
		is_table_ok = (!bfirstPairIsLast) && isExtentTableEndConsistent(lastExtents, 3) &&
						 AreMiddleExtentsEqual(lastExtents);
		break;
	case 3:		/* middle of the cluster or last cluster containing only 1 extent */ 
		is_table_ok = (!bfirstPairIsLast) && isExtentTableEndConsistent(lastExtents, 2) &&
						(numberExtentsInLastTable > 2);
		break;
	case 2:		/* file consysting only from 2 extents */
		is_table_ok = bfirstPairIsLast;
		break;
	default:
		XDEBUG_ERROR_1(0U,"numberReadenExtents = %d", numberReadenExtents);
	}
	return is_table_ok;
}


static XTVFSSTATUS FixExtentFile(
	EXTENT* lastExtents, 				// in, the last Extents of the extent file
	int 	*pnumberReadenExtents, 		// out, lenght of lastExtents
	int 	bfirstPairIsLast, 			// in, the first Pair in lastExtents confirms to Last extent condition
	XI64 	readWriteOffset, 			// in, the offset in the extent file to read/write lastExtents
	PCFD 	handle, 					// in, The extent file handle
	XI64 	xsize						// in, The extent file size
	)
{
	XTVFSSTATUS status;
	int 		number_extents2truncate;
	XI64 		delta;
	XDEBUG_DEFINE_FUNC(FixExtentFile);
	
    CHKDSK_DumpTable(lastExtents, *pnumberReadenExtents);
    if(!bfirstPairIsLast){
        /* fix */
        XDEBUG_WARNING_1(0U, "Fixing extent: readWriteOffset = %s", XI64ToChar(&readWriteOffset));
        status = CHKDSK_FixExtentFile(handle, lastExtents, &readWriteOffset);
        XERR_GO_P(status, XTVFS_SUCCEED);
    }
    /* truncate leaving 2 first extents from the readen ones */
    number_extents2truncate = *pnumberReadenExtents - 2;
    if(number_extents2truncate > 0){
		XDEBUG_WARNING_1(0U, "Truncating extent: number_extents2truncate= %d", number_extents2truncate);
		XI64SetLong(&delta, 0, ((XULONG)number_extents2truncate * EXTENT_SIZE));
		XI64Sub(&xsize, &xsize, &delta);
		po_truncate(handle, &xsize);		/* the last cluster could be freed */
		*pnumberReadenExtents -= number_extents2truncate;
	}
    CHKDSK_DumpTable(lastExtents, *pnumberReadenExtents);
XDEBUG_EXIT_POINT
    return status;
}

/* check if Extent file ans Fat are consistent */
static void ExtentFatCompare(
				LPARTITION  		*plpart, 
				EXTENT* 			lastExtents, 				// in, the last Extents of the extent file
				int 				numberReadenExtents,		// in, lenght of lastExtents
				EXTENT_FILE_BASE 	extentBase, 
				unsigned long 		lastFatCluster,
				int 				*p_isExtentFatInconsistent, // in/out, true if Extent file ans Fat are Inconsistent
				unsigned long		*plastExtCluster			// out
				)

{
	BLOCKT last_ext_sector;
	XDEBUG_DEFINE_FUNC(ExtentFatCompare);

	if(extentBase == EXTENT_FILE_BASED_CLUSTER){
		*plastExtCluster = lastExtents[numberReadenExtents - 1].cl_start - 1;
	} else {
		last_ext_sector = lastExtents[numberReadenExtents - 1].cl_start - 1;
		if(extentBase == EXTENT_FILE_BASED_DISC){
			last_ext_sector -= plpart->phpart->physical_partition_start; 
		}
		*plastExtCluster = pc_sec2cluster(plpart, last_ext_sector);
	}
	*p_isExtentFatInconsistent = *p_isExtentFatInconsistent || 
									(lastFatCluster != *plastExtCluster);	/* final calculation */
	if(!*p_isExtentFatInconsistent)	{
		XDEBUG_ASSERT(*plastExtCluster == lastFatCluster);
	}
}

/*---------------------------------------------------------------------------*/
static XTVFSSTATUS CHKDSK_ExtentFatConsistencyCheck(
		LPARTITION  	*plpart,					/* in : logical partition 	*/
		char 			*fileName,  				/* in : stream file name 	*/
		unsigned long 	lastFatCluster,				/* in : the last FAT cluster */
		int				*p_isExtentFatInconsistent,	/* out: 1 if fix is necessary, 0 - otherwise */
		unsigned long	*plastCluster,				/* out: The last stream cluster according to extent */
		int				*p_isOldExtFileAlignment	/* out: 1 if the last extent offset is aligned for sector (synchronized with fsize),
														     0 if aligned for cluster (synchronized with allocated size) */
		)
/*!<
	  \Description: Checks the extent file consistency and its match to FAT.
	  p_isExtentFatInconsistent = 1 if the extent file was fixed or last stream clusters
	  according to FAT and extent file are different.

	  p_isOldExtFileAlignment = 1 if the alignment of the last extent offset is for sector (i.e. synchronized with fsize)
	  and = 0 if aligned for cluster (i.e. synchronized with allocated size).
	  The alignment been changed from sector to cluster in some previous version, so we want to identify 
	  files with old alignment. Such files can be ignored when checking PFR since, for sure, 
	  the file was not in the middle of writing in the last power cut.

	  The main assumption is that only the last write before power cut could be corrupted.
	  In the middle of the extent cluster maximum 2 extents are written
	  (the last extent LBA is updated and added EOF extent).
	  At the end of cluster the last extent LBA is updated, this extent is 
	  copied to the new  cluster and added EOF extent (2 extents are written
	  to new cluster).
	  It means that if the last cluster has 2 extents we should read the 4 last
	  extents and otherwice the 3 last extents in the extent file. In those extents:
	  1. The first extent is not currupted
	  2. In the second extent only LBA field could be corrupted
	  3. The third and forth(if was read) extents could be totally corrupted.

	  For the correct last extent in the extent file, the differences of its LBA
	  and offset with the same fields of the previous extent are the same. 

	  So Extent Consistency check algoritm is:
	  The file consysting only from 2 extents is OK if its last extent pair
	  	forms correct file end.
	  The file ending in the middle of the cluster is OK if in addition to 
	  	previous the first extent pair[0,1] does not form correct file end.
	  For extent files with the last cluster containing only 2 extents, additional
	  	OK condition is that two middle extents(the last one in the previous 
	  	cluster and the first one in the last cluster) are equal.
	  If file is not OK, we should truncate, leaving only 2 extents and if they do not form 
	  correct file end - fix it.
	  
  \Returns: XTVFSSTATUS
\*---------------------------------------------------------------------------*/
{
	XTVFSSTATUS 	status = XTVFS_ERROR;
	int				number_read_extents = 0, is_table_ok = 0, is_file_opened = 0;
	PCFD 			handle;
	int				is_extent_table_end1;
	unsigned long   number_extents_in_the_last_table = 0;
	XI64			xsize;
	XI64			read_write_offset;
	EXTENT 			last_extents[6];		/* Used for read the last extents*/
	EXTENT_FILE_BASE extent_base;
	XDEBUG_DEFINE_FUNC(CHKDSK_ExtentFatConsistencyCheck);

	XDEBUG_LOW_REPORT_2(0U, "Enter: filename = %s, lastFatCluster= %lu", fileName, lastFatCluster);
	*p_isExtentFatInconsistent = 0;
	*p_isOldExtFileAlignment = 0;
	status = OpenExtentFile(plpart, fileName, &handle, &extent_base);
							 
	XERR_GO_P(status, XTVFS_SUCCEED);
	is_file_opened = 1;
	status = CHKDSK_ReadExtentTable(handle, last_extents, &xsize, &number_read_extents, 
									&read_write_offset, &number_extents_in_the_last_table);
	status = CHKDSK_ReadExtentTable(handle, last_extents, &xsize, &number_read_extents, 
									&read_write_offset, &number_extents_in_the_last_table);
	XERR_GO_P(status, XTVFS_SUCCEED);
	// In PFR we will be able to fix 1 and delete 1 extent. 
	// We have corruption when number of the extents are 0
	// To enable PFR on such files - truncate the last zeros:
	status = CHKDSK_CheckExtentFileEnd0(handle, last_extents, number_read_extents, &xsize);
	if(XTVFS_DATA_LOST == status){	// file was truncated because of zeros at end, read once more 
		status = CHKDSK_ReadExtentTable(handle, last_extents, &xsize, &number_read_extents, 
										&read_write_offset, &number_extents_in_the_last_table);
	}
	XERR_GO_P(status, XTVFS_SUCCEED);

	/* check and fix the extent file */
	/* check */
	is_extent_table_end1 = isExtentTableEndConsistent(last_extents, 1);
	is_table_ok = CheckExtentTable(last_extents, number_read_extents, 
					is_extent_table_end1, number_extents_in_the_last_table);
	if(is_table_ok){
		*p_isExtentFatInconsistent = 0; /* will be updated later */
		/* check if this is an old extent file. i.e if the last extent alignment is of sector and not of cluster*/
		if ((extent_base ==EXTENT_FILE_BASED_DISC) && 
			(last_extents[number_read_extents - 1].cl_offset % plpart->secpalloc != 0))
		{
			*p_isOldExtFileAlignment = 1;
			status = XTVFS_SUCCEED;
			XJMP_GO_S(0);
		}
		
	} else {	/* fix */
		*p_isExtentFatInconsistent = 1; 		
		status = FixExtentFile(last_extents, &number_read_extents, is_extent_table_end1, 
								read_write_offset, handle, xsize);
//		XERR_GO_P(status, XTVFS_SUCCEED);
	}
	/* check inconsistency between fat and extent file */
	ExtentFatCompare(plpart, last_extents, number_read_extents, extent_base,
					lastFatCluster, p_isExtentFatInconsistent, plastCluster);
	status = XTVFS_SUCCEED;
XDEBUG_EXIT_POINT
	if(is_file_opened){
		po_close(handle);
	}
	if ((status != XTVFS_SUCCEED)  || *p_isExtentFatInconsistent) {
		XDEBUG_WARNING_3(0U, "Exit: filename = %s, status = 0x%x, p_isExtentFatInconsistent = %d ", 
	 		fileName, status, *p_isExtentFatInconsistent); 
	}
	if ( lastFatCluster != *plastCluster) {
		XDEBUG_WARNING_3(0U, "fileName = %s, lastFatCluster = %lu lastExtCluster = %lu", 
			fileName, lastFatCluster, *plastCluster);		 
	}
	if (lastFatCluster != *plastCluster) {
		XDEBUG_WARNING_3(0U, "filename = %s, lastFatCluster = %lu, last_ext_cluster = %lu ", 
			fileName, lastFatCluster, *plastCluster);		 
	}
	return status;
}

static void StoreFileNameForLaterFix(char * ppart_letter, char * filename, unsigned long lastExtCluster)
{
	unsigned int cur_entry ; 
	unsigned int idx ; 
	int file_found = FALSE ; 
	int semTaken = FALSE ; 
	XDEBUG_DEFINE_FUNC(StoreFileNameForLaterFix) ;
	XDEBUG_LOW_REPORT_2(0u, "Enter:ppart_letter=%s,filename=%s",ppart_letter, filename); 

	OS_CLAIM_FSCRITICAL()
	semTaken = TRUE ; 

	/* make sure that the file is not already in the array*/
	for (idx = 0 ; idx < MAX_NUMBER_OF_FILENAMES_TO_STORE; ++idx) {
		/*if entry is valid, this means that the filename attached to it is valid.
			The filename contains a drive letter, therefore we compare only the name*/
		if ((TRUE == s_file_names_to_recover_from_extra_last_cluster[idx].is_valid) &&
			(0 == strcmp(s_file_names_to_recover_from_extra_last_cluster[idx].filename+2, filename))) {
			/* compare drive letters*/
			if (0 == strncmp(s_file_names_to_recover_from_extra_last_cluster[idx].filename,ppart_letter,2)) {
				file_found = TRUE ; 
				break ; 
			}
		}
	}
	
	if (FALSE == file_found) {
		/* find a free entry in the recover files array*/
		for (cur_entry=0 ; cur_entry < MAX_NUMBER_OF_FILENAMES_TO_STORE; ++cur_entry) {
			if (FALSE == s_file_names_to_recover_from_extra_last_cluster[cur_entry].is_valid) {
				break ; 
			}
		}
		/* make sure we have not passed the amount of allowed number of recovered files.*/
		XERR_GO(cur_entry < MAX_NUMBER_OF_FILENAMES_TO_STORE);
		XERR_GO(strlen(filename) <= EMAXPATH);

		/* keep the name to recover*/
		sprintf(s_file_names_to_recover_from_extra_last_cluster[cur_entry].filename,"%c%c%s",ppart_letter[0],ppart_letter[1],filename); 

		/* mark the entry as valid */
		s_file_names_to_recover_from_extra_last_cluster[cur_entry].is_valid = TRUE ; 
		s_file_names_to_recover_from_extra_last_cluster[cur_entry].LastExtCluster = lastExtCluster ; 
	}

XDEBUG_EXIT_POINT
	if (TRUE == semTaken) {
		OS_RELEASE_FSCRITICAL()
	}
	XDEBUG_LOW_REPORT_0(0u, "Exit:"); 
	return ; 
}

void CHKDSK_InitFilesToRecover(void)
{
	int idx ; 
	XDEBUG_DEFINE_FUNC(CHKDSK_InitFilesToRecover); 
	XDEBUG_LOW_REPORT_0(0u,"Enter:");

	OS_CLAIM_FSCRITICAL()

	for ( idx = 0 ; idx < MAX_NUMBER_OF_FILENAMES_TO_STORE; ++idx) {
		s_file_names_to_recover_from_extra_last_cluster[idx].is_valid = FALSE; 
	}

	OS_RELEASE_FSCRITICAL()
	XDEBUG_LOW_REPORT_0(0u,"Exit:"); 
}
unsigned int CHKDSK_GetMaxNumberOfFilesToRecover(void) 
{
	return MAX_NUMBER_OF_FILENAMES_TO_STORE ; 
}

char * CHKDSK_GetFilenameToRecoverByIndex(int idx, unsigned long *lastExtCluster)
{
	char * return_filename = NULL; 
	XDEBUG_DEFINE_FUNC(CHKDSK_GetFilenameToRecoverByIndex); 
	XDEBUG_LOW_REPORT_1(0u,"Enter:idx=%d",idx); 
	XDEBUG_ASSERT(idx < MAX_NUMBER_OF_FILENAMES_TO_STORE); 

	OS_CLAIM_FSCRITICAL()
	if (TRUE == s_file_names_to_recover_from_extra_last_cluster[idx].is_valid) {
		*lastExtCluster = s_file_names_to_recover_from_extra_last_cluster[idx].LastExtCluster;
		return_filename = s_file_names_to_recover_from_extra_last_cluster[idx].filename ; 
	}
	OS_RELEASE_FSCRITICAL()

	XDEBUG_LOW_REPORT_1(0u,"Exit:return_filename=%s", (return_filename!=NULL)?return_filename:"NULL"); 
	return return_filename ; 
}

void CHKDSK_SetRecoveredFileByIndex(int idx) 
{
	XDEBUG_DEFINE_FUNC(CHKDSK_SetRecoveredFileByIndex); 
	XDEBUG_LOW_REPORT_1(0u,"Enter:idx=%d", idx); 
	OS_CLAIM_FSCRITICAL()
	s_file_names_to_recover_from_extra_last_cluster[idx].is_valid = FALSE ; 
	OS_RELEASE_FSCRITICAL()
	XDEBUG_LOW_REPORT_0(0u,"Exit:"); 
}

void CHKDSK_SetBit(LPARTITION* plpart, unsigned long cluster)
{
	for(;0 != cluster; cluster = pc_clnext(plpart,cluster)){
		if ( (gl.cl_start <= cluster) && (cluster < gl.cl_end) ) {
			SetBit(gl.bm_used, cluster - gl.cl_start);
		}
	}
}

/* process_used_map(DROBJ *pobj, char *filename)
 *
 *  This routine is called for each subdirectory and file in the system.
 *  It traverses the chain owned by drobj and does the following with each
 *  cluster in the chain:
 *      . updates gl.n_dir_clusters        or ..
 *      . updates gl.n_hidden_clusters     or ..
 *       . updates gl.n_file_clusters
 *  It then checks the bit map of already accounted for clusters, if the
 *  cluster is accounted for it adds the cluster to the list of lost
 *  chains by calling add_cluster_to_crossed(), if another cluster in the
 *  chain was already found to be crossed we don't call add_cluster_to_crossed()
 *  since it works with the whole chain.
 *
 *  After the chain has been traversed its size is compared with the size
 *  recorded in the directory. If they differ the file is printed and if -f
 *  was specified the size is adjusted.
 *  
 *  Notice that this function has a side effect - it updates the array of files to recover at the end of  
 *  XTVFS_Mount. (s_file_names_to_recover_from_extra_last_cluster)
 */

short process_used_map(DROBJ *pobj, char *filename)                 /*__fn__*/
{
	XDEBUG_DEFINE_FUNC(process_used_map) /* automatically added */ 
	CLTYPE		cl_size_minus_1, last_extent_cluster = 0;
	CLTYPE		cluster, previous_cluster = 0;
	CLTYPE		n_clusters, proper_n_clusters;
	XI64		size_from_dirent_rounded_up_to_cluster;
	XI64		size_from_FAT, lzero;
	short		is_dir;
	short		is_hidden = 0;
	/*short		found_an_intersection;*/
	LPARTITION* plpart = pobj->plpart;
	byte*		pbm_used = gl.bm_used;
	long		high;
	int			inode_was_changed, is_last_fat_extent_clusters_differ = 0, 
				is_extent_file_is_old = 0;
	XTVFSSTATUS status;

	XI64SetLong(&lzero, 0,0);		

	if (pc_isroot(pobj)) {
		/* FAT32 stores the root directory as a cluster chain */
		cluster = pc_sec2cluster(pobj->plpart,GET_ROOTBLOCK(pobj->plpart));
		is_dir = TRUE;
	} else {
		/* For tracking crossed chains. We only want to note the intersection
		   points of lost chains not every cluster in the chain. */

		if (pobj->finode->fattribute & ADIRENT) {
			is_dir = TRUE;
		} else {
			if (pobj->finode->fattribute & AHIDDEN) {
				is_hidden = TRUE;
			} else {
				is_hidden = FALSE;
			}
			is_dir = FALSE;
		}
		cluster = pc_finode_cluster(plpart, pobj->finode);
	}
	/*found_an_intersection = FALSE;*/
	if(IsFree(cluster)){
        /* Contradiction between FAT saying the cluster is free and to INODE data saying the cluster is the first cluster of file.*/
 	    XDEBUG_ERROR_2(0u,"process_used_map: First Cluster written In Inode Is Marked As Free in FAT. File:  %s , cluster = %lu , zeroed !!!!!", filename,cluster);
		pc_pfinode_cluster(plpart, pobj->finode, 0);
		SetAlSize(pobj, &lzero);
		memset(&pobj->finode->fsize, 0, sizeof(XI64));
		pc_update_inode(pobj, 0, 0);
		return 0;
    }
	if(cluster > plpart->maxfindex){
 	    XDBG_Printf("process_used_map: First Cluster written In Inode cluster = %lu > maxfindex = %lu. File:  %s , zeroed !!!!!\n", 
			cluster, plpart->maxfindex, filename);
		pc_pfinode_cluster(plpart, pobj->finode, 0);
		SetAlSize(pobj, &lzero);
		memset(&pobj->finode->fsize, 0, sizeof(XI64));
		pc_update_inode(pobj, 0, 0);
		return 0;
	}
	cl_size_minus_1 = plpart->bytespcluster - 1;
	/* Round up fsize to cluster boundary and find how many bytes the file should occupy in the FAT. */
	XI64SetLong(&size_from_dirent_rounded_up_to_cluster, 0L, cl_size_minus_1);
	XI64Add(&size_from_dirent_rounded_up_to_cluster, &size_from_dirent_rounded_up_to_cluster, &pobj->finode->fsize);
#ifdef USE_64DIV
	XI64Div(&size_from_dirent_rounded_up_to_cluster, &size_from_dirent_rounded_up_to_cluster, &plpart->xbytespcluster);
	XI64GetLong(&size_from_dirent_rounded_up_to_cluster, &high, &proper_n_clusters);
#else
	XI64ShiftR(&size_from_dirent_rounded_up_to_cluster, &size_from_dirent_rounded_up_to_cluster, 9);
	XI64GetLong(&size_from_dirent_rounded_up_to_cluster, &high, &proper_n_clusters);
	assert(high == 0);
	proper_n_clusters /= plpart->secpalloc;
	XI64SetLong(&size_from_dirent_rounded_up_to_cluster, high, proper_n_clusters);
#endif 	/* USE_64DIV */
	XI64Mul(&size_from_dirent_rounded_up_to_cluster, &size_from_dirent_rounded_up_to_cluster, &plpart->xbytespcluster);
	n_clusters = 0;
	while (cluster && (n_clusters <= proper_n_clusters)) {
		n_clusters += 1;
		
		if ( (gl.cl_start <= cluster) && (cluster < gl.cl_end) ) {
			/* If the cluster is already in use we have a problem it's
			   a crossed chain */
			if ( GetBit(pbm_used, cluster - gl.cl_start) ) {
				inode_was_changed = 0;
				XI64SetLong(&size_from_FAT, 0L, n_clusters - 1);
				XI64Mul(&size_from_FAT, &size_from_FAT, &plpart->xbytespcluster);
				if (!XI64GE(&size_from_FAT, &pobj->finode->fsize)) {
					XDEBUG_WARNING_2(0u, "file %s: fsize = %s > size_from_FAT ", 
						filename, XI64ToChar(&size_from_FAT));
				}
				if(previous_cluster) {	/* terminate chain */
					pc_pfaxxterm(plpart, previous_cluster);
					XDBG_Printf("\n SZ@NDS process_used_map: crossed chain terminate on previous_cluster = %d \n", previous_cluster);
				} else {					/* empty file */
					pc_pfinode_cluster(plpart, pobj->finode, 0);
					inode_was_changed = 1;
				}
				if(inode_was_changed) {
					pc_update_inode(pobj, 0, 0);
				}
                    /* The Cluster is used by Another File.*/
                    XDEBUG_WARNING_2(0u,"The  Cluster is already in use by Other File (Cross Chain). File:    %s Cluster = %lu !!!!!", filename,cluster);
				return 0;
			}
			SetBit(pbm_used, cluster - gl.cl_start);
		}
		previous_cluster = cluster;
		status = pc_clnext_ex(plpart, previous_cluster, &cluster);

		if(XTVFS_SUCCEED != status){
			XDEBUG_WARNING_2(0u, "file %s: Terminating on cluster = %lu ", 
				filename, previous_cluster);
			pc_pfaxxterm(plpart, previous_cluster);	
			cluster = 0;
		}
		if(cluster > plpart->maxfindex){
			XDBG_Printf("process_used_map:  cluster = %lu > maxfindex = %lu. File: %s," 
						"previous claster = %lu, terminated  !!!!!\n", 
						cluster, plpart->maxfindex, filename, previous_cluster);
			pc_pfaxxterm(plpart, previous_cluster);
			cluster = 0;
		}
	}
	if(0 != cluster){	/* to prevent freeing as lost clusters. we free it later */
		CHKDSK_SetBit(plpart, cluster);
	}
	/* Get the value at clno. return 0 on any io errors or cluster == 0  */
	if(previous_cluster) {	/* terminate chain */
		if (!pc_faxx(plpart,previous_cluster, &cluster)){
            /* Failed to read from FAT.*/
            XDEBUG_ERROR_2(0u,"Failed to read cluster %lu from FAT. File: %s !!!!! " ,previous_cluster ,filename);
			return (0);
        }
		if(IsFree(cluster)) {	/* write EOF */
            /* cluster in chain but is marked as FREE.*/
            XDEBUG_WARNING_2(0u,"cluster in chain but is marked as FREE. File:   %s Cluster = %lu !!!!! ", filename,cluster);
			pc_pfaxxterm(plpart, previous_cluster);
			XDBG_Printf("\n SZ@NDS process_used_map: terminate on previous_cluster = %d \n", previous_cluster);
            XTVFS_Report_XDAT(E_XDAT_TEST_XTVFS_INIT_PPART, E_XDAT_LOG_LEVEL_ERR , " process_used_map: cluster == previous_cluster = %d !!!!!", cluster);
			return 0;
		}
	}
	if (gl.on_first_pass) {
		if (is_dir) {
			gl.n_dir_clusters += n_clusters;
		} else {
			if (is_hidden) {
				gl.n_hidden_clusters += n_clusters;
			} else {
				gl.n_file_clusters += n_clusters;
			}
			/* Re-use the true size variable to save a little stack (we're inside a recursive algorithm here)
			            cl_size = plpart->secpalloc; */
			/* This is how many bytes the file should occupy in the FAT.
			            proper_size = (pobj->finode->fsize + cl_size_minus_1) & ~cl_size_minus_1; */

			/* Check the file size - We are looking for a case where there is one extra cluster
			   allocated to the file beyond the allocated size which is calculated by rounding up
			   the file size to cluster boundary. This is expected to happen only in stream files in
			   case of power cut during recording. In this case only - XTVFS will free this
			   unused cluster */

			/* After the while loop above, previous_cluster holds the next cluster in the chain after
			   the last cluster according to the fsize (non-zero only if the clusters chain according
			   to the FAT is bigger (more than 1 additional cluster) than what should be according to fsize) */
			cluster = pc_clnext(plpart, previous_cluster);
			if(cluster){
				n_clusters += 1;
			}
			
			is_last_fat_extent_clusters_differ = 0;
			is_extent_file_is_old = 0;
			if((plpart->partition_type == STREAM_PARTITION) && 
				(gl.ppart_structure->partition_type == STREAM_PARTITION))
			{
				status = CHKDSK_ExtentFatConsistencyCheck(plpart, filename, 
						previous_cluster, &is_last_fat_extent_clusters_differ, 
						&last_extent_cluster, &is_extent_file_is_old);
				if(XTVFS_SUCCEED != status){
					XDEBUG_ERROR_2(0U,"CHKDSK_ExtentFatConsistencyCheck failed," 
						" previous_cluster = %lu, status = 0x%x", previous_cluster, status);				
					return (0);
				}
			}
			XI64SetLong(&size_from_FAT, 0L, n_clusters);
			XI64Mul(&size_from_FAT, &size_from_FAT, &plpart->xbytespcluster);
			/* 
			   Old files must be OK because of the following two reasons:
			   1. If the project didn't support PFR they would have been deleted
			   2. If the project supports PFR they were already fixed
			 */
			if (    (!is_extent_file_is_old)
			    &&  (   (!XI64Equal(&size_from_dirent_rounded_up_to_cluster, &size_from_FAT))
				     || (is_last_fat_extent_clusters_differ))
			    ) {
				XDEBUG_LOW_REPORT_3(0u,"File stored for later fix, filename=%s\\%s, size according to finode->fsize rounded up=%s", 
					plpart->phpart->ppart_letter,filename,XI64ToChar(&size_from_dirent_rounded_up_to_cluster));
				XDEBUG_LOW_REPORT_1(0u,"size according to FAT=%s",XI64ToChar(&size_from_FAT)); 
				
				StoreFileNameForLaterFix(plpart->phpart->ppart_letter, filename, last_extent_cluster); 
			}
		}
	} /* if (on_first_pass) */
	return(TRUE);
}

/* scan_for_bad_lfns(DROBJ *pmom)
 *
 *  Scan through a directory and count all Win95 long file name errors.
*   and delete OPENFI.LES
 *
 *  Errors detected:
 *      Bad lfn checksums
 *      Bad lfn sequence numbers
 *      Stray lfn chains
 *      Incomplete lfn chains
 *
 *  If gl.delete_bad_lfn is set, free up the directory space used up by
 *  invalid long file name information by deleting invalid chains
 *
 *  Returns: number of invalid lfn chains found
 *
 *  This fn is based on pc_findin (drobj.c)
 */

dword scan_for_bad_lfns(DROBJ *pmom)                                /*__fn__*/
{
	DROBJ    *pobj;
	BLKBUFF  *rbuf;
	DIRBLK   *pd;
	DOSINODE *pi;
	LFNINODE *lfn_node;
	SEGDESC  s;
	byte     lastsegorder = 0;
	dword    bad_lfn_count;
	XDEBUG_DEFINE_FUNC(scan_for_bad_lfns);

	pc_zeroseglist(&s);
	lastsegorder = 0;

	/* pobj will be used to scan through the directory */
	pobj = pc_mkchild(pmom);
	if (!pobj) {
		return(0);
	}
	bad_lfn_count = 0;

	/* For convenience. We want to get at block info here   */
	pd = &pobj->blkinfo;

	/* Read the data   */
	pc_read_blk(pobj->plpart, pobj->blkinfo.my_block, &rbuf);
	pobj->pblkbuff = rbuf;

	while (rbuf) {
		pi = (DOSINODE *) &rbuf->data[0];

		/* Look at the current inode   */
		pi += pd->my_index;

		while ( pd->my_index < INOPBLOCK ) {
			/* End of dir if name is 0   */
			if (!pi->fname[0]) {
				pc_free_buf(rbuf,FALSE);
				pc_freeobj(pobj);
				return(bad_lfn_count);
			}
			if (pi->fname[0] == PCDELETE) {
				if (s.nsegs) {
					/* lfn chain interrupted by empty dir entry */
					bad_lfn_count++;
					if (gl.delete_bad_lfn) {
						pc_deleteseglist(pobj->plpart, &s);
					}
					pc_zeroseglist(&s);
					lastsegorder = 0;
				}
			} else {
				if (pi->fattribute == CHICAGO_EXT) {
					/* Found a piece of an lfn */
					lfn_node = (LFNINODE *) pi;

					if (lfn_node->lfnorder & FIRST_NAMESEG) {
						if (s.nsegs) /* if a chain already exists */
						{
							/* lfn chain begins in the middle of another one;
							   Delete the one that was interrupted, keep the
							   new one. */
							bad_lfn_count++;
							if (gl.delete_bad_lfn) {
								pc_deleteseglist(pobj->plpart, &s);
							}
							pc_zeroseglist(&s);
						}
						lastsegorder = lfn_node->lfnorder;
						pc_addtoseglist(&s, pd->my_block, pd->my_index);
						s.ncksum = lfn_node->lfncksum;
					} else {
						/* optimization - the current segment should first be
						   linked onto the chain in each of the branches
						   below */
						pc_addtoseglist(&s, pd->my_block, pd->my_index);
						if ((s.nsegs != 1) &&
								(lfn_node->lfnorder & NAMESEG_ORDER) == (lastsegorder & NAMESEG_ORDER) - 1 &&
								lfn_node->lfncksum == s.ncksum ) {
							/* Sequence number and checksum match; Add new
							   segment to lfn chain   */
							lastsegorder = lfn_node->lfnorder;
						} else {
							/* New segment has a checksum or sequence number
							   that doesn't match the current chain; Delete
							   the whole chain plus new segment */
							bad_lfn_count++;
							if (gl.delete_bad_lfn) {
								pc_deleteseglist(pobj->plpart, &s);
							}
							pc_zeroseglist(&s);
							lastsegorder = 0;
						}
					}
				} else
					/* if (pi->fattribute != CHICAGO_EXT) */
				{
					/* Found a file entry - make sure our lfn chain matches
					   (if we have one) */
					if (s.nsegs) /* if a chain has been built up */
					{
						if (pc_cksum((byte*)pi) != s.ncksum ||
								(lastsegorder & NAMESEG_ORDER) != 1) {
							/* chain's checksum doesn't match the DOSINODE,
							   or the last sequence number isn't 1; Delete
							   the lfn chain */
							bad_lfn_count++;
							if (gl.delete_bad_lfn) {
								pc_deleteseglist(pobj->plpart, &s);
							}
						}
						/* We want to release this chain, whether good or bad */
						pc_zeroseglist(&s);
						lastsegorder = 0;
					}
				}       /* if (!CHICAGO_EXT) */
			}           /* if (!PCDELETE) */
			pd->my_index++;
			pi++;
		}
		/* Current block is clean; go to next one */
		pc_free_buf(rbuf,FALSE);
		/* Update the objects block pointer */
		if (!pc_next_block(pobj)) {
			break;
		}
		pd->my_index = 0;
		pc_read_blk(pobj->plpart, pobj->blkinfo.my_block, &rbuf);
		pobj->pblkbuff = rbuf;
	}

	pc_freeobj(pobj);
	return (bad_lfn_count);
}

/************************************************************************
 *                                                                      *
 * Lost cluster fns                                                     *
 *                                                                      *
 ************************************************************************/

/* check_lost_clusters(LPARTITION  *plpart)
 *
 * This routine is called by (app_entry()) after scan_all_files() was called
 * to produce the bm_used bitmap of clusters cliamed by files and
 * sub-direcories.
 * It scans the FILE allocation table. A cluster is lost if it
 * is allocated in the FAT but not in the bm_used bitmap we built up while
 * scanning the file system (scan_all_files()). We maintain an array of
 * chain heads of lost clusters.
 */

short check_lost_clusters(LPARTITION  *plpart)                           /*__fn__*/
{
	CLTYPE		cluster;
	CLTYPE		nxt;
	byte        *bm_used = gl.bm_used;

	for (cluster = gl.cl_start ; cluster < gl.cl_end; cluster++) {
		if (!pc_faxx(plpart, cluster, &nxt)) {
			return(FALSE);
		}
		if (!IsFree(nxt)) {
			/* If we didn't see the cluster during the directory scan */
			if ( !GetBit(bm_used, cluster - gl.cl_start) ) {
				/* ff(f)7 marks a bad cluster if it is not already in
				   a chain. */
				if ( nxt == 0x0ffffff7ul) {
					gl.n_bad_clusters += 1;
				}
				if ((nxt < 0x0ffffff0ul) || (nxt > 0x0ffffff8ul)) {
					/* And if it is not a bad or reserved cluster */
					/* Clean lost cluster */
					tm_printf_3("clean lost cluster %ld sector == %ld\n", (dword) cluster, pc_cl2sector(plpart, cluster));
					pc_pfaxx(plpart, cluster, 0);
				}
			}
		} else {
			gl.n_free_clusters += 1;
		}
	}
	return (TRUE);
}


/* count_lost_clusters(LPARTITION  *plpart)
 *
 *  This routine scans the lost chain list and tallies the total number of
 *  clusters that were found.
 */

dword count_lost_clusters(LPARTITION  *plpart)                              /*__fn__*/
{
	short	i;
	CLTYPE	cluster;
	CLTYPE	save_cluster;
	int		n_lost_this;

	gl.n_lost_clusters = 0;
	for (i = 0; i < (short)gl.n_lost_chains; i++) {
		n_lost_this = 0;
		save_cluster = cluster = gl.lost_chain_list[i];
		while (cluster) {
			n_lost_this++;
			gl.n_lost_clusters++;
			cluster = pc_clnext(plpart, cluster);
		}
		tm_printf_3("CL: %ld LOST: %ld\n", (dword)save_cluster, (dword) n_lost_this);
	}
	return(gl.n_lost_clusters);
}


/************************************************************************
 *                                                                      *
 * Crossed chain fns                                                    *
 *                                                                      *
 ************************************************************************/

/* scan_crossed_files()
 *
 *  This routine scans all files and subdirectories in the whole given path.
 *  For each cluster it looks to see if it is in the crossed file list that
 *  we generated earlier. If the cluster is found the file or subdirectory
 *  is added to the list of crossed files at that cluster.
 */

short scan_crossed_files(char *dir_name)                            /*__fn__*/
{
	int			context = ILLEGAL_CONTEXT;
	DROBJ		*directory;
	DROBJ		*entry;
	char		ldir_name[EMAXPATH];
	XTVFSSTATUS ret;

	/* Find the directory for scanning the dir for files */
	ret = pc_fndnode(dir_name, &directory, context);
	if (ret || !directory) {
		tm_printf_2("Failed Scanning Directory %s\n", dir_name);
		return(FALSE);
	}
	if (gl.be_verbose) {
		tm_printf_2("%s\n",dir_name);
	}
	if (!pc_isroot(directory)) {
		gl.n_user_directories += 1;
	}
	/* See if this directory is crossed with another */
	if (!process_crossed_file(directory, dir_name)) {
		pc_freeobj(directory);
		tm_printf_2("Failed Scanning Directory %s\n", dir_name);
		return(FALSE);
	}

	/* Scan through the directory looking for all files */
	entry = pc_get_inode(0,directory, "*", "*",TRUE);
	if (entry) {
		do {
			if (!(entry->finode->fattribute & (AVOLUME | ADIRENT) )) {
				pc_mfile(gl.gl_file_name, entry->finode->fname, entry->finode->fext);
				pc_mpath(gl.gl_file_path, dir_name, gl.gl_file_name);
				if (gl.be_verbose) {
					tm_printf_2("    %s\n", gl.gl_file_path);
				}
				/* See if this file is crossed with another */
				if (!process_crossed_file(entry, gl.gl_file_path)) {
					pc_freeobj(entry);
					pc_freeobj(directory);
					tm_printf_2("Failed Scanning File %s\n", gl.gl_file_path);
					return(FALSE);
				}

			}
		}     while (pc_get_inode(entry , directory, "*", "*",TRUE));

		pc_freeobj(entry);
	}
	pc_freeobj(directory);


	/* Now we call scan_crossed_files() for each subdirectory */
	/* Find the directory for scanning the dir for files */
	ret = pc_fndnode(dir_name, &directory, context);
	if (ret || !directory) {
		tm_printf_2("Failed Scanning Directory %s\n", dir_name);
		return(FALSE);
	}

	/* Scan through the directory looking for all files */
	entry = pc_get_inode(0,directory, "*", "*",TRUE);
	if (entry) {
		do {
			/* Scan it if it is a directory and not "." or ".." */
			if (entry->finode->fattribute & ADIRENT) {
				if ( !pc_isdot(entry->finode->fname, entry->finode->fext) &&
						!pc_isdotdot(entry->finode->fname, entry->finode->fext) ) {
					pc_mfile(gl.gl_file_name, entry->finode->fname, entry->finode->fext);
					pc_mpath(ldir_name, dir_name, gl.gl_file_name);
					if (!scan_crossed_files(ldir_name)) {
						pc_freeobj(directory);
						pc_freeobj(entry);
						return(FALSE);
					}
				}
			}
		} while (pc_get_inode(entry , directory, "*", "*",TRUE));
		pc_freeobj(entry);
	}
	pc_freeobj(directory);
	return (TRUE);
}


/* Given the file or directory at pobj see if any of its clusters are
   crossed with another file or directory. */
short process_crossed_file(DROBJ *pobj, char *filename)                         /*__fn__*/
{
	CLTYPE			cluster;
	short			i, ret = FALSE;
	CROSSED_FILE	*pcross;
	XDEBUG_DEFINE_FUNC(process_crossed_file);

	if (pc_isroot(pobj)) {
		return(TRUE);
	}
	cluster = pc_finode_cluster(pobj->plpart, pobj->finode);
	while (cluster) {
		for (i = 0; i < (short)gl.n_crossed_points; i++) {
			/* If this cluster intersects with another chain. */
			if (gl.crossed_points[i].cluster == cluster) {
				pcross = gl.crossed_points[i].plist;
				while (pcross) {
					/* If already in the list for this cluster continue
					   processing the next cluster. */
					if (strcmp(pcross->file_name, filename) == 0) {
						break;
					}
					pcross = pcross->pnext;
				}
				if (!pcross) {
					/* Add this file/dir name to the list of files crossed
					   at this point */
						XERR_GO(gl.crossed_file_freelist);
				} else {
						/* Add the file to the beginning of the list of files
				   		crossed at this cluster */
						pcross = gl.crossed_file_freelist;
						gl.crossed_file_freelist = pcross->pnext;
						pcross->pnext = gl.crossed_points[i].plist;
						gl.crossed_points[i].plist = pcross;
						if (strlen(filename) > sizeof(pcross->file_name)) {
							tm_printf_2("filename %s is too long!! \n",filename);
						}
						strncpy(pcross->file_name, filename, sizeof(pcross->file_name)-1);
						pcross->file_name[sizeof(pcross->file_name)-1]= 0;
				}
			}
		}
		cluster = pc_clnext(pobj->plpart, cluster);
	}
	ret = TRUE;
XDEBUG_EXIT_POINT
	return ret;
}

/************************************************************************
 *                                                                      *
 * Utility Functions                                                    *
 *                                                                      *
 ************************************************************************/

/* chain_size (CLTYPE cluster)
 *
 *  Calculate (return) a chain's size in sectors
 *
 *  Called by: build_chk_file
 */

CLTYPE chain_size(CLTYPE cluster)                           /*__fn__*/
{
	CLTYPE n_clusters;

	n_clusters = 0;
	while (cluster) {
		n_clusters += 1;
		cluster = pc_clnext(gl.ppart_structure, cluster);
	}
	n_clusters *= (CLTYPE) gl.ppart_structure->secpalloc;
	return(n_clusters);
}

/* GetBit (byte *bitmap, dword idx)
 *
 *  Return the bit at bitmap[idx] (assuming bitmap is a bit array)
 */

byte GetBit(byte *bitmap, dword idx)
{
	return ((byte)(bitmap[(dword) (idx >> 3)] & (1 << (idx & 0x7))));
}

/* SetBit (byte *bitmap, dword idx)
 *
 *  Set the bit at bitmap[idx] to 1
 */

void SetBit(byte *bitmap, dword idx)
{
	bitmap[(dword) (idx >> 3)] |= (1 << (idx & 0x7));
}
