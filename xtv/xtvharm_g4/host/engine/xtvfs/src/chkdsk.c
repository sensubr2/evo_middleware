/*
 * EBS - RTFS (Real Time File Manager)
 *
* Copyright Peter Van Oudenaren , 1993, NDS Technologies Israel, Ltd., 2000
* All rights reserved.
* This code may not be redistributed in source or linkable object form
* without the consent of its author.
	Project:		XTV
	Module:			XTVFS
	Last changed by $Author: Obental $
	$Modtime: 2/08/05 11:21a $
	$Revision: 1 $
	History:    $History: chkdsk.c $
 * 
 * *****************  Version 1  *****************
 * User: Obental      Date: 7/20/05    Time: 9:57p
 * Created in $/XTV/XTVHarmonizer/HarmG4/Host/engine/xtvfs/src
 * copy Host(GUI) files from ClearCase to SourceSafe
 * Version G4 4.0.6
 * Source: 
 * From Stream:       G4env_proj\G4env_proj_Integration
 * base line:             G4env_proj_07_20_2005_G4_406.4626
 * Selector: baseline:G4env_proj_07_20_2005_G4_406.4626@\SkyLA_PVOB
 * 
 * *****************  Version 1  *****************
 * User: Swaksman     Date: 9/09/02    Time: 3:24p
 * Created in $/XTV/XTVHarmonizer/UserInterface/GUI/MFC/XtvFsPcLib/XTVFS/src
 * 
 * *****************  Version 18  *****************
 * User: Szak         Date: 12/31/01   Time: 6:12p
 * Updated in $/XTV/XTV_2_0/Modules/xtvfs/src
 * get avay ST wornings
 * 
 * *****************  Version 17  *****************
 * User: Szak         Date: 12/25/01   Time: 7:21p
 * Updated in $/XTV/XTV_2_0/Modules/xtvfs/src
 * 
 * *****************  Version 16  *****************
 * User: Szak         Date: 11/27/01   Time: 4:22p
 * Updated in $/XTV/XTV_2_0/Modules/xtvfs/Src
 * 
 * *****************  Version 15  *****************
 * User: Szak         Date: 11/27/01   Time: 12:44p
 * Updated in $/XTV/XTV_2_0/Modules/XTVFS/Src
 * 
 * *****************  Version 14  *****************
 * User: Szak         Date: 11/26/01   Time: 3:47p
 * Updated in $/XTV/XTV_2_0/Modules/xtvfs/Src
 * 
 * *****************  Version 12  *****************
 * User: Szak         Date: 6/18/01    Time: 4:57p
 * Updated in $/XTV/XTV_0_5/Modules/XTVFS/Common/Src
 * Less wornings
 * 
 * *****************  Version 11  *****************
 * User: Szak         Date: 6/12/01    Time: 6:22p
 * Updated in $/XTV/XTV_0_5/Modules/XTVFS/Common/Src
 * clean the lost clusters, if COLLECT_LOST is not defined
 * 
 * *****************  Version 10  *****************
 * User: Szak         Date: 6/07/01    Time: 5:10p
 * Updated in $/XTV/XTV_0_5/Modules/XTVFS/Common/Src
 * EOF and BAD_CLUSTER accordimg to MS documentation
 * 
 * *****************  Version 9  *****************
 * User: Szak         Date: 6/06/01    Time: 3:54p
 * Updated in $/XTV/XTV_0_5/Modules/XTVFS/Common/Src
 * From Ver.8.01.b
 * 
 * *****************  Version 12  *****************
 * User: Szak         Date: 5/23/01    Time: 6:42p
 * Updated in $/XTV/XTV_0_5/Experiment/8/xtvfs/Common/Src
 * 
 * *****************  Version 11  *****************
 * User: Szak         Date: 5/21/01    Time: 11:18a
 * Updated in $/XTV/XTV_0_5/Experiment/8/xtvfs/Common/Src
 * Scandisk start to work
 * 
 * *****************  Version 10  *****************
 * User: Szak         Date: 5/14/01    Time: 5:30p
 * Updated in $/XTV/XTV_0_5/Experiment/8/XTVFS/Common/Src
 *
 * *****************  Version 7  *****************
 * User: Szak         Date: 12/06/00   Time: 4:33p
 * Updated in $/Backup/Modules/XTVFSX/Common/Src
 * XTVFS 64 after PERESTROYKA works on PC and NEC and compile on ST
 *
 * *****************  Version 6  *****************
 * User: Szak         Date: 12/04/00   Time: 10:42a
 * Updated in $/Backup/XTVFS/XTVFSX/XtvFsUtil
 * Debur printfs
 *
 * *****************  Version 5  *****************
 * User: Szak         Date: 10/31/00   Time: 10:01a
 * Updated in $/XTV/XTVFS/XTVFSX/XtvFsUtil
 * 64 bits file size checked with little files
 */
/****************************************************************************
    CHKDSK.C   - Check Files System Integrity

Summary

    CHKDSK

 Description
    This program scans the disk searching for crosslinked chains and
    and lost clusters. If the -f argument is present it converts lost
    chains to FILE???.CHK in the root, and file sizes are adjusted if
    they are not correct.

    If -v is specified every file on the disk is listed. If crossed cluster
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

#include <string.h>
#include <pcdisk.h>

typedef CLUSTERTYPE CLTYPE;

/************************************************************************
 *                                                                      *
 * Function prototypes                                                  *
 *                                                                      *
 ************************************************************************/

  void app_entry(void);
  void print_statistics(void);
  void print_crossed_files(void);
 short allocate_chkdsk_core(CLTYPE maxfindex);
  void free_chkdsk_core(void);
 short write_lost_chains(void);
 short build_chk_file(long bad_chain_no, long current_file_no, long *ret_file_no);
 short scan_all_files(char *dir_name);
 short process_used_map(DROBJ *pobj, char *filename);
 dword scan_for_bad_lfns(DROBJ *pmom);
 short scan_crossed_files(char *dir_name);
 short process_crossed_file(DROBJ *pobj, char *filename);
 short add_cluster_to_lost_list(DDRIVE  *pdr , CLTYPE cluster);
 short check_lost_clusters(DDRIVE  *pdr);
 dword count_lost_clusters(DDRIVE *pdr);
 short add_cluster_to_crossed(CLTYPE cluster);
CLTYPE chain_size(CLTYPE cluster);
  void clr_bit(byte *bitmap, dword index);
  byte get_bit(byte *bitmap, dword index);
  void set_bit(byte *bitmap, dword index);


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

#define CL_WINDOW_SIZE 0x10000L
    /* This is the size of the largest number of clusters that can be
    scanned for crossed and lost chains on a single pass:
    (# of passes) = (# of clusters)/CL_WINDOW_SIZE */

#define CL_BITMAP_SIZE (CL_WINDOW_SIZE+7)/8
    /* Size of the bitmap needed to process CL_WINDOW_SIZE clusters on a
    single pass */


/************************************************************************
 *                                                                      *
 * CHKDSK parameters - set parameters here if no console input is       *
 *  available                                                           *
 *                                                                      *
 ************************************************************************/

#define DRIVE_TO_CHECK "A:"
    /* Drive letter to scan */

#define VERBOSE TRUE
    /* Set to TRUE for verbose mode; FALSE for silent mode */

#define WRITE_CHAINS FALSE
    /* Will save lost clusters in FILE???.CHK */

#define DELETE_BAD_LFNS FALSE
    /* Will delete any invalid long file name information lying around */


/************************************************************************
 *                                                                      *
 * CHKDSK data structures                                               *
 *                                                                      *
 ************************************************************************/

typedef struct crossed_file {
    char  file_name[EMAXPATH];
    struct crossed_file *pnext;
} CROSSED_FILE;

typedef struct crossing_point {
    CLTYPE cluster;
    struct crossed_file *plist;
} CROSSING_POint;

/* The program uses a lot of global data. To keep it manageable we put
   it all in one big structure. */

typedef struct chk_global {
    short  write_chains;                    /* TRUE if -f flag  */
    DDRIVE *drive_structure;                /* The drive we are working on */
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
    byte  bm_used[CL_BITMAP_SIZE];          /* Bitmap of all clusters used
                                               by directories/files */
    byte  bm_used1[CL_BITMAP_SIZE];          /* for stream files */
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
} CHK_GLOBAL;


/************************************************************************
 *                                                                      *
 * GLOBAL DATA                                                          *
 *                                                                      *
 ************************************************************************/

/* This is where all the globals are kept. */
CHK_GLOBAL KS_FAR gl;
CROSSED_FILE KS_FAR crossed_file_core[NCROSSED_ALLOWED]; /* Base of the list */


/************************************************************************
 *                                                                      *
 * MAIN PROGRAM                                                         *
 *                                                                      *
 ************************************************************************/


void XtvfsChkDisk(char *drive_id, int write_chains)
{
    char drive_to_check[8];
    short drive_number;

    memset((PFBYTE)&gl, 0, sizeof(gl));
    pc_str2upper(drive_to_check, drive_id);
    gl.write_chains = (short)write_chains;
    gl.be_verbose = VERBOSE;
    gl.delete_bad_lfn = DELETE_BAD_LFNS;

    /* Initialize filesystem memory */
    VOID_CHECK_MEM()    /* Make sure memory is initted */

    /* "Mount" the disk */
    drive_number = (short) check_drive(drive_to_check);
    if (drive_number < 0)
    {
        goto ex_it;
    }

    gl.drive_structure = pc_drno2dr(drive_number);
    if (!pc_setdfltdrvno(drive_number))
    {
        tm_printf_2("Error Accessing: %s\n", drive_to_check);
        goto ex_it;
    }

    /* Allocate the bit maps and data structures we'll need we pass in
       the size of the fat so we know how many bits we'll need to allocate
       in our "used" bitmap. */
    if (!allocate_chkdsk_core(gl.drive_structure->maxfindex))
    {
        tm_printf("Failed Allocating Core To Run\n");
        goto ex_it;
    }

    gl.on_first_pass = 1;
    gl.cl_start = 2;
    gl.cl_end = CL_WINDOW_SIZE + 2;
    if (gl.cl_end > gl.drive_structure->maxfindex+1)
        gl.cl_end = gl.drive_structure->maxfindex+1;

    while (gl.cl_start < gl.drive_structure->maxfindex)
    {
		tm_printf_2(" \n cluster: %d ",gl.cl_start);
        gl.n_user_files = 0;
        gl.n_hidden_files = 0;
        gl.n_user_directories = 0;

        /* Build a "used" map plus get statistics on cluster usage */
        tm_printf("Scanning Disk Files...\n");
        if (!scan_all_files("\\"))
        {
            tm_printf("Failed Scanning Disk Files\n");
            goto ex_it;
        }

        /* Now check if any allocated clusters are unaccounted for */
        tm_printf(" Scanning FAT...\n");
        if (!check_lost_clusters(gl.drive_structure))
        {
            tm_printf("Failed Scanning FAT\n");
            goto ex_it;
        }

        /* Advance the active cluster window */
        gl.cl_start = gl.cl_end;
        gl.cl_end += CL_WINDOW_SIZE;
        if (gl.cl_end > gl.drive_structure->maxfindex+1)
            gl.cl_end = gl.drive_structure->maxfindex+1;
        gl.on_first_pass = 0;

        /* Clear the used cluster table */
        memset((PFBYTE)gl.bm_used,0,CL_BITMAP_SIZE);
        memset((PFBYTE)gl.bm_used1,0,CL_BITMAP_SIZE);
    }

    tm_printf(" lost chains analize...\n");

    /* If there are lost chains count the clusters inside. */
    if (gl.n_lost_chains)
        count_lost_clusters(gl.drive_structure);

    /* Now recover lost chains into .CHK files */
    if (gl.n_lost_chains)
    {
        if (gl.write_chains)
        {
            tm_printf("      Creating .CHK Files\n");
            if (!write_lost_chains())
            {
                tm_printf("Failed creating .CHK Files\n");
                goto ex_it;
            }
        }
        else
           tm_printf("      Use -f option to create .CHK files\n");
    }

    tm_printf(" crosed chains analize...\n");
    /* If there are crossed chains we have to rescan the whole file
       system looking for the files that contain he crossed chains. */
    if (gl.n_crossed_points)
    {
        if (!scan_crossed_files("\\"))
        {
            tm_printf("Failed Scanning Crossed Files\n");
            goto ex_it;
        }
    }

    /* Now print the statistics */
    print_statistics();

    /* print the names of files with crossed chains. */
    if (gl.n_crossed_points)
    {
        tm_printf("      Crossed Chains Were Found\n");
        print_crossed_files();
    }

ex_it:
    return;
}

/************************************************************************
 *                                                                      *
 * User I/O functions                                                   *
 *                                                                      *
 ************************************************************************/

void print_statistics()                                             /*__fn__*/
{
    dword ltemp;

    tm_printf_3("       %ld user files in %ld directories\n", (dword)gl.n_user_files, (dword)gl.n_user_directories);
    ltemp = gl.drive_structure->numsecs;
    ltemp *= 512;
    tm_printf_2("    %10.10ld bytes total disk space\n", (dword)ltemp);

    ltemp =  (dword) gl.n_hidden_clusters;
    ltemp *= (dword) gl.drive_structure->secpalloc;
    ltemp *= 512;
    tm_printf_3("    %10.10ld bytes in %ld hidden files\n", (dword)ltemp, (dword)gl.n_hidden_files);

    ltemp =  (dword) gl.n_dir_clusters;
    ltemp *= (dword) gl.drive_structure->secpalloc;
    ltemp *= 512;
    ltemp += (dword) (gl.drive_structure->secproot * 512);
    tm_printf_3("    %10.10ld bytes in %ld directories\n", (dword)ltemp, (dword)gl.n_user_directories);

    ltemp =  (dword) gl.n_file_clusters;
    ltemp *= (dword) gl.drive_structure->secpalloc;
    ltemp *= 512;
    tm_printf_3("    %10.10ld bytes in %ld user files\n", (dword)ltemp, (dword)gl.n_user_files);

    ltemp =  (dword) gl.n_bad_clusters;
    ltemp *= (dword) gl.drive_structure->secpalloc;
    ltemp *= 512;
    tm_printf_2("    %10.10ld bytes in bad sectors\n", (dword)ltemp);

    ltemp =  (dword) gl.n_free_clusters;
    ltemp *= (dword) gl.drive_structure->secpalloc;
    ltemp *= 512;
    tm_printf_2("    %10.10ld bytes available on disk\n", (dword)ltemp);

    tm_printf_2("\n    %6.6u Bytes Per Allocation Unit\n", gl.drive_structure->secpalloc * 512);
    tm_printf_2("    %6.6ld Total Allocation Units On Disk\n", (dword)(gl.drive_structure->maxfindex - 1));
    tm_printf_2("    %6.6ld Available Allocation Units On Disk\n", (dword)gl.n_free_clusters);

    tm_printf("\n");
    if (gl.n_lost_chains)
    {
        tm_printf_3 ("        %6.6ld lost clusters found in %6.6ld lost chains\n", (dword)gl.n_lost_clusters, (dword)gl.n_lost_chains);
    }

    if (gl.n_bad_lfns)
    {
        if (gl.delete_bad_lfn)
            tm_printf_2 ("%6.6ld bad long file name chains found and deleted\n", (dword)gl.n_bad_lfns);
        else
            tm_printf_2 ("%6.6ld bad long file name chains found\n", (dword)gl.n_bad_lfns);
    }
}

/* Print the names of all files that we were able to determine were crossed */
void print_crossed_files()                                          /*__fn__*/
{
    short i;
    CROSSED_FILE *pcross;
    short n_printed;

    for (i = 0; i < (short) gl.n_crossed_points; i++)
    {
        tm_printf_2("      Chains Crossed at Cluster %ld\n", (long) gl.crossed_points[i].cluster);
        pcross = gl.crossed_points[i].plist;
        n_printed = 0;
        while (pcross)
        {
            tm_printf_2("             %s\n", pcross->file_name);
            pcross = pcross->pnext;
            n_printed += 1;
        }
        if (!n_printed)
            tm_printf("       Lost Chains\n");
        else if (n_printed == 1)
            tm_printf("       A Lost Chain\n");
    }
}


/************************************************************************
 *                                                                      *
 * Init/exit functions                                                  *
 *                                                                      *
 ************************************************************************/

/* Allocate core for bitmaps, lost chains and crossed files. */
short allocate_chkdsk_core(CLTYPE maxfindex)                        /*__fn__*/
{
    long i;

    gl.recursion_depth = 0;

    memset((PFBYTE)gl.bm_used, 0, CL_BITMAP_SIZE);
    memset((PFBYTE)gl.bm_used1, 0, CL_BITMAP_SIZE);
    memset((PFBYTE)gl.crossed_points, 0, NCROSSED_ALLOWED*sizeof(CROSSING_POint));
    memset((PFBYTE)gl.lost_chain_list, 0, NLOST_ALLOWED * sizeof(CLTYPE));
    /* Build a freelist we can use for crossed files */
    gl.crossed_file_freelist = crossed_file_core;
    for (i = 0; i < NCROSSED_ALLOWED-1; i++)
    {
        gl.crossed_file_freelist->pnext = gl.crossed_file_freelist+1;
        gl.crossed_file_freelist++;
    }
    gl.crossed_file_freelist->pnext = 0;
    gl.crossed_file_freelist = crossed_file_core;
    return(TRUE);
}

void free_chkdsk_core()                                             /*__fn__*/
{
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
    for (i = 0; i < (long) gl.n_lost_chains; i++)
    {
        if (!build_chk_file(i, current_chk_file, &current_chk_file))
            return(FALSE);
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
short fd;
PC_FILE *pfile;

    for ( ; current_file_no < 999;  current_file_no++)
    {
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
        fd = (short)po_open(filename, (word)PO_CREAT|PO_EXCL|PO_WRONLY, (word)PS_IREAD|PS_IWRITE);
        if (fd >= 0)
        {
            /* Get underneath the file and set the first cluster to the
               beginning of the lost_chain. */
            pfile = pc_fd2file(fd, FALSE);
            pc_pfinode_cluster(pfile->pobj->pdrive,pfile->pobj->finode,
                                         gl.lost_chain_list[bad_chain_no]);
            /* Update the size. size not more then terabyte!!!*/
            XI64SetLong(&pfile->pobj->finode->fsize, 0L, chain_size(pc_finode_cluster(pfile->pobj->pdrive,pfile->pobj->finode)));
			XI64ShiftL(&pfile->pobj->finode->fsize, &pfile->pobj->finode->fsize, 9);  /* mutiply by sector size = 512 */
			pfile->needs_flush = TRUE;
            /* Close the file. This will write everything out. */
            po_close(fd);
            break;
        }
    }

    /* If we get here it didn't work */
    if (current_file_no == 999)
        return(FALSE);

    /* Return the next ??? for FILE???.CHK that will probably work */
    *ret_file_no =  (short) (current_file_no + 1);
    return(TRUE);
}



/************************************************************************
 *                                                                      *
 * File/Directory Scanning                                              *
 *                                                                      *
 ************************************************************************/

/* Scan all files/directories on the drive -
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
DROBJ *directory;
DROBJ *entry;
char ldir_name[EMAXPATH];

    if (gl.recursion_depth > MAX_RECURSION_DEPTH)
    {
        tm_printf_2("Path too deep , directory %s\n", dir_name);
        return(FALSE);
    }
    gl.recursion_depth += 1;


    /* Only do this on the first pass */
    if (gl.on_first_pass)
    {
        /* Find the directory again for scanning the dir for lfn errors */
        directory = pc_fndnode(dir_name);
        if (!directory)
        {
            tm_printf_2("Failed Scanning Directory %s on LFN Pass\n", dir_name);
            return(FALSE);
        }

        /* Scan through the directory looking for bad lfn data */
        gl.n_bad_lfns += scan_for_bad_lfns(directory);
        pc_freeobj(directory);
    }

    /* Find the directory for scanning the dir for files */
    directory = pc_fndnode(dir_name);
    if (!directory)
    {
        tm_printf_2("Failed Scanning Directory %s\n", dir_name);
        return(FALSE);
    }
    if (gl.be_verbose && gl.on_first_pass)
    {
        tm_printf_2("%s\n",dir_name);
    }
    if (!pc_isroot(directory))
        gl.n_user_directories += 1;

     /* Mark all of this Dirs clusters IN use, and look for crossed chains */
    if (!process_used_map(directory, dir_name))
    {
        pc_freeobj(directory);
        tm_printf_2("Failed Scanning Directory %s\n", dir_name);
        return(FALSE);
    }

    /* Scan through the directory looking for all files */
    entry = pc_get_inode(0,directory, "*", "*",TRUE);
    if (entry)
    {
        do
        {
            if (!(entry->finode->fattribute & (AVOLUME | ADIRENT) ))
            {
                pc_mfile(gl.gl_file_name, entry->finode->fname, entry->finode->fext);
                pc_mpath(gl.gl_file_path, dir_name, gl.gl_file_name);
                if (gl.be_verbose && gl.on_first_pass)
                {
                    tm_printf_2("    %s\n", gl.gl_file_path);
                }
                if (entry->finode->fattribute & AHIDDEN)
                    gl.n_hidden_files += 1;
                else
                    gl.n_user_files += 1;
                /* Mark all of this File's clusters IN use, check the size
                   and look for crossed chains */
                if (!process_used_map(entry, gl.gl_file_path))
                {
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

    /* Now we call scan_all_files() for each subdirectory */
    /* Find the directory for scanning the dir for files */
    directory = pc_fndnode(dir_name);
    if (!directory)
    {
        tm_printf_2("Failed Scanning Directory %s\n", dir_name);
        return(FALSE);
    }

    /* Scan through the directory looking for all files */
    entry = pc_get_inode(0,directory, "*", "*",TRUE);
    if (entry)
    {
        do
        {
            /* Scan it if it is a directory and not "." or ".." */
            if (entry->finode->fattribute & ADIRENT)
            {
                if ( !pc_isdot(entry->finode->fname, entry->finode->fext) &&
                     !pc_isdotdot(entry->finode->fname, entry->finode->fext) )
                {
                    pc_mfile(gl.gl_file_name, entry->finode->fname, entry->finode->fext);
                    pc_mpath(ldir_name, dir_name, gl.gl_file_name);
                    if (!scan_all_files(ldir_name))
                    {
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
    gl.recursion_depth -= 1;

    return (TRUE);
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
 */

short process_used_map(DROBJ *pobj, char *filename)                 /*__fn__*/
{
    CLTYPE	cl_size_minus_1;
    CLTYPE	cluster;
    CLTYPE	n_clusters;
    XI64	proper_size;
    XI64	true_size;
    short	is_dir;
    short	is_hidden = 0;
    short	found_an_intersection;
	DDRIVE* pdrive = pobj->pdrive;
	byte*	pbm_used = gl.bm_used;

    if (pc_isroot(pobj))
    /* FAT32 stores the root directory as a cluster chain */
    {
        if (pobj->pdrive->fasize == 8) /* FAT32 volume */
        {
            cluster = pc_sec2cluster(pobj->pdrive,pobj->pdrive->rootblock);
            is_dir = TRUE;
        }
        else
            return(TRUE);
    }
    else
    {
        /* For tracking crossed chains. We only want to note the intersection
           points of lost chains not every cluster in the chain. */

        if (pobj->finode->fattribute & ADIRENT)
            is_dir = TRUE;
        else
        {
            if (pobj->finode->fattribute & AHIDDEN)
                is_hidden = TRUE;
            else{
                is_hidden = FALSE;
				if (pobj->finode->fattribute & AVFS){
//					pdrive++;
					pbm_used = gl.bm_used1;
				}
			}
            is_dir = FALSE;
        }
        cluster = pc_finode_cluster(pdrive, pobj->finode);
    }
    found_an_intersection = FALSE;
    n_clusters = 0;
    while (cluster)
    {
        n_clusters += 1;

        if ( (gl.cl_start <= cluster) && (cluster < gl.cl_end) )
        {
            /* If the cluster is already in use we have a problem it's
               a crossed chain */
            if ( get_bit(pbm_used, cluster - gl.cl_start) )
            {
                if (!found_an_intersection)
                {
                    if (!add_cluster_to_crossed(cluster))
                        return(FALSE);
                    found_an_intersection = TRUE;
                }
            }
            set_bit(pbm_used, cluster - gl.cl_start);
        }

        cluster = pc_clnext(pdrive, cluster);
    }

    if (gl.on_first_pass)
    {
        if (is_dir)
            gl.n_dir_clusters += n_clusters;
        else
        {
            if (is_hidden)
                gl.n_hidden_clusters += n_clusters;
            else
                gl.n_file_clusters += n_clusters;

            /* Check the file size here */
            /* Re-use the true size variable to save a little stack (we're
               inside a recursive algorithm here */
//            cl_size = pdrive->secpalloc;
            cl_size_minus_1 = pdrive->bytespcluster - 1;
            /* This is how many bytes the file should occupy in the FAT. */
			XI64SetLong(&proper_size, 0L, cl_size_minus_1);
			XI64Add(&proper_size, &proper_size, &pobj->finode->fsize);
/*
			XI64GetLong(&proper_size, &high, &low);
			low &= ~cl_size_minus_1;
			XI64SetLong(&proper_size, high, low);
*/
			XI64Div(&proper_size, &proper_size, &pdrive->xbytespcluster);
			XI64Mul(&proper_size, &proper_size, &pdrive->xbytespcluster);
//            proper_size = (pobj->finode->fsize + cl_size_minus_1) & ~cl_size_minus_1;
            XI64SetLong(&true_size, 0L, n_clusters);
            XI64Mul(&true_size, &true_size, &pdrive->xbytespcluster);
//            true_size <<= pobj->pdrive->log2_secpalloc;
            if (!XI64Equal(&proper_size, &true_size))
            {
                /* Size in the directory entry doesn't match the size of the
                   chain. If -f was specified update the file size in the directory  */
                if (gl.write_chains)
                {
                    XI64Set(&pobj->finode->fsize, &true_size);
                    if (!pc_update_inode(pobj, TRUE, TRUE))
                    {
                        tm_printf_2("Failed Writing Adusted File:    %s\n", filename);
                        return(FALSE);
                    }
                    tm_printf_2("Size Adusted, File:    %s\n", filename);
                }
                else
                {
                    tm_printf_2("Size Needs Adusting, File:    %s\n", filename);
                }
            }
        }
    } /* if (on_first_pass) */
    return(TRUE);
}

/* scan_for_bad_lfns(DROBJ *pmom)
 *
 *  Scan through a directory and count all Win95 long file name errors.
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

    pc_zeroseglist(&s);
    lastsegorder = 0;

    /* pobj will be used to scan through the directory */
    pobj = pc_mkchild(pmom);
    if (!pobj)
        return(0);

    bad_lfn_count = 0;

    /* For convenience. We want to get at block info here   */
    pd = &pobj->blkinfo;

    /* Read the data   */
    pobj->pblkbuff = rbuf = pc_read_blk(pobj->pdrive, pobj->blkinfo.my_block);

    while (rbuf)
    {
        pi = (DOSINODE *) &rbuf->data[0];

        /* Look at the current inode   */
        pi += pd->my_index;

        while ( pd->my_index < INOPBLOCK )
        {
            /* End of dir if name is 0   */
            if (!pi->fname[0])
            {
                pc_free_buf(rbuf,FALSE);
                pc_freeobj(pobj);
                return(bad_lfn_count);
            }

            if (pi->fname[0] == PCDELETE)
            {
                if (s.nsegs)
                {
                    /* lfn chain interrupted by empty dir entry */
                    bad_lfn_count++;
                    if (gl.delete_bad_lfn)
                        pc_deleteseglist(pobj->pdrive, &s);
                    pc_zeroseglist(&s);
                    lastsegorder = 0;
                }
            }
            else
            {
                if (pi->fattribute == CHICAGO_EXT)
                {
                    /* Found a piece of an lfn */
                    lfn_node = (LFNINODE *) pi;

                    if (lfn_node->lfnorder & FIRST_NAMESEG)
                    {
                        if (s.nsegs) /* if a chain already exists */
                        {
                            /* lfn chain begins in the middle of another one;
                               Delete the one that was interrupted, keep the
                               new one. */
                            bad_lfn_count++;
                            if (gl.delete_bad_lfn)
                                pc_deleteseglist(pobj->pdrive, &s);
                            pc_zeroseglist(&s);
                        }
                        lastsegorder = lfn_node->lfnorder;
                        pc_addtoseglist(&s, pd->my_block, pd->my_index);
                        s.ncksum = lfn_node->lfncksum;
                    }
                    else
                    {
                        /* optimization - the current segment should first be
                           linked onto the chain in each of the branches
                           below */
                        pc_addtoseglist(&s, pd->my_block, pd->my_index);
                        if ((s.nsegs - 1) &&
                            (lfn_node->lfnorder & NAMESEG_ORDER) == (lastsegorder & NAMESEG_ORDER) - 1 &&
                            lfn_node->lfncksum == s.ncksum )
                        {
                            /* Sequence number and checksum match; Add new
                               segment to lfn chain   */
                            lastsegorder = lfn_node->lfnorder;
                        }
                        else
                        {
                            /* New segment has a checksum or sequence number
                               that doesn't match the current chain; Delete
                               the whole chain plus new segment */
                            bad_lfn_count++;
                            if (gl.delete_bad_lfn)
                                pc_deleteseglist(pobj->pdrive, &s);
                            pc_zeroseglist(&s);
                            lastsegorder = 0;
                        }
                    }
                }
                else
             /* if (pi->fattribute != CHICAGO_EXT) */
                {
                    /* Found a file entry - make sure our lfn chain matches
                       (if we have one) */
                    if (s.nsegs) /* if a chain has been built up */
                    {
                        if (pc_cksum((byte*)pi) != s.ncksum ||
                            (lastsegorder & NAMESEG_ORDER) != 1)
                        {
                            /* chain's checksum doesn't match the DOSINODE,
                               or the last sequence number isn't 1; Delete
                               the lfn chain */
                            bad_lfn_count++;
                            if (gl.delete_bad_lfn)
                                pc_deleteseglist(pobj->pdrive, &s);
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
        if (!pc_next_block(pobj))
            break;
        pd->my_index = 0;
        pobj->pblkbuff = rbuf = pc_read_blk(pobj->pdrive, pobj->blkinfo.my_block);
    }

    pc_freeobj(pobj);
    return (bad_lfn_count);
}


/************************************************************************
 *                                                                      *
 * Lost cluster fns                                                     *
 *                                                                      *
 ************************************************************************/

/* check_lost_clusters(DDRIVE *pdr)
 *
 * This routine is called by (app_entry()) after scan_all_files() was called
 * to produce the bm_used bitmap of clusters cliamed by files and
 * sub-direcories.
 * It scans the FILE allocation table. A cluster is lost if it
 * is allocated in the FAT but not in the bm_used bitmap we built up while
 * scanning the file system (scan_all_files()). We maintain an array of
 * chain heads of lost clusters.
 */

short check_lost_clusters(DDRIVE  *pdr)                             /*__fn__*/
{
    CLTYPE cluster;
    CLTYPE nxt;
	byte*	bm_used = gl.bm_used;

	if(pdr->driveno)
		bm_used = gl.bm_used1;
    for (cluster = gl.cl_start ; cluster < gl.cl_end; cluster++)
    {

        if (!pc_faxx(pdr, cluster, &nxt))
        {
            return(FALSE);
        }
        if (nxt != 0)
        {
            /* If we didn't see the cluster during the directory scan */
            if ( !get_bit(bm_used, cluster - gl.cl_start) )
            {
                /* ff(f)7 marks a bad cluster if it is not already in
                   a chain. */
                if ( ((pdr->fasize == 3) && (nxt ==  0xff7)) ||
                     ((pdr->fasize == 4) && (nxt == 0xfff7))
                     && ((pdr->fasize == 8) && (nxt == 0x0ffffff7ul))
                    )
                    gl.n_bad_clusters += 1;

                if ( ((pdr->fasize == 3) && ((nxt < 0xff0) || (nxt > 0xff8))) ||
                     ((pdr->fasize == 4) && ((nxt < 0xfff0) || (nxt > 0xfff8)))
                    || ((pdr->fasize == 8) && ((nxt < 0x0ffffff0ul) || (nxt > 0x0ffffff8ul)))
                    )
                {
                    /* And if it is not a bad or reserved cluster */
#ifdef COLLECT_LOST
                    /* Add it to the lost list */
                    tm_printf_3("Add lost cluster %ld sector == %ld\n", (dword) cluster, pc_cl2sector(pdr, cluster));

                    if (!add_cluster_to_lost_list(pdr, cluster))
                        return(FALSE);
#else
					/* Clean lost claster */
                    tm_printf_3("clean lost cluster %ld sector == %ld\n", (dword) cluster, pc_cl2sector(pdr, cluster));
					pc_pfaxx(pdr, cluster, 0);
#endif
                }
            }
        }
        else
            gl.n_free_clusters += 1;

    }

    return (TRUE);
}

/* int add_cluster_to_lost_list(pdrive, cluster)
 *
 *  This routine is called by check_lost_clusters. It takes a cluster known
 *  to be lost and adds the chain which it heads to the lost chain list. If a
 *  chain head in the lost chain list is a member of the chain headed by
 *  cluster, it is replaced. With cluster.
 */

short add_cluster_to_lost_list(DDRIVE  *pdr , CLTYPE cluster)   /*__fn__*/
{
    CLTYPE first_cluster_in_chain;
    short i;
    short found;
	byte*	bm_used = gl.bm_used;

	if(pdr->driveno)
		bm_used = gl.bm_used1;

    /* Save the top of the chain */
    first_cluster_in_chain = cluster;

    tm_printf_2("lost cluster %ld\n", (long) cluster);

    found = FALSE;
    while (cluster)
    {
        /* See if this cluster is the head of another lost chain
           If so replace the head of that chain with the head of
           the chain we are traversing */
        if (!found)
        {
            for (i = 0; i < (short)gl.n_lost_chains; i++)
            {
                if (gl.lost_chain_list[i] == cluster)
                {
                    gl.lost_chain_list[i] = first_cluster_in_chain;
                    found = TRUE;
                    break;
                }
            }
        }
        /* Now mark the cluster used. - we do this so we don't re-process
           any of the clusters in this chain  */
        if ((gl.cl_start <= cluster) && (cluster < gl.cl_end))
        {
            set_bit(bm_used, cluster - gl.cl_start);
        }

        cluster = pc_clnext(pdr, cluster);
    }
    /* If we didn't attach the chain to a list we already had we will
       add it to the end */
    if (!found)
        gl.lost_chain_list[gl.n_lost_chains++] = first_cluster_in_chain;

    if (gl.n_lost_chains >= NLOST_ALLOWED)
    {
        tm_printf("Too Many Lost Chains\n");
        return(FALSE);
    }
    return(TRUE);
}

/* count_lost_clusters(DDRIVE *pdr)
 *
 *  This routine scans the lost chain list and tallies the total number of
 *  clusters that were found.
 */

dword count_lost_clusters(DDRIVE *pdr)                              /*__fn__*/
{
short i;
CLTYPE cluster;
CLTYPE save_cluster;
int n_lost_this;

    gl.n_lost_clusters = 0;
    for (i = 0; i < (short)gl.n_lost_chains; i++)
    {
        n_lost_this = 0;
        save_cluster = cluster = gl.lost_chain_list[i];
        while (cluster)
        {
            n_lost_this++;
            gl.n_lost_clusters++;
            cluster = pc_clnext(pdr, cluster);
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
 *  This routine scans all files and subdirectories in the whole filesystem.
 *  For each cluster it looks to see if it is in the crossed file list that
 *  we generated earlier. If the cluster is found the file or subdirectory
 *  is added to the list of crossed files at that cluster.
 */

short scan_crossed_files(char *dir_name)                            /*__fn__*/
{
DROBJ *directory;
DROBJ *entry;
char ldir_name[EMAXPATH];

    /* Find the directory for scanning the dir for files */
    directory = pc_fndnode(dir_name);
    if (!directory)
    {
        tm_printf_2("Failed Scanning Directory %s\n", dir_name);
        return(FALSE);
    }
    if (gl.be_verbose)
    {
        tm_printf_2("%s\n",dir_name);
    }
    if (!pc_isroot(directory))
        gl.n_user_directories += 1;

     /* See if this directory is crossed with another */
    if (!process_crossed_file(directory, dir_name))
    {
        pc_freeobj(directory);
        tm_printf_2("Failed Scanning Directory %s\n", dir_name);
        return(FALSE);
    }

    /* Scan through the directory looking for all files */
    entry = pc_get_inode(0,directory, "*", "*",TRUE);
    if (entry)
    {
        do
        {
            if (!(entry->finode->fattribute & (AVOLUME | ADIRENT) ))
            {
                pc_mfile(gl.gl_file_name, entry->finode->fname, entry->finode->fext);
                pc_mpath(gl.gl_file_path, dir_name, gl.gl_file_name);
                if (gl.be_verbose)
                {
                    tm_printf_2("    %s\n", gl.gl_file_path);
                }
                 /* See if this file is crossed with another */
                if (!process_crossed_file(entry, gl.gl_file_path))
                {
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
    directory = pc_fndnode(dir_name);
    if (!directory)
    {
        tm_printf_2("Failed Scanning Directory %s\n", dir_name);
        return(FALSE);
    }

    /* Scan through the directory looking for all files */
    entry = pc_get_inode(0,directory, "*", "*",TRUE);
    if (entry)
    {
        do
        {
            /* Scan it if it is a directory and not "." or ".." */
            if (entry->finode->fattribute & ADIRENT)
            {
                if ( !pc_isdot(entry->finode->fname, entry->finode->fext) &&
                     !pc_isdotdot(entry->finode->fname, entry->finode->fext) )
                {
                    pc_mfile(gl.gl_file_name, entry->finode->fname, entry->finode->fext);
                    pc_mpath(ldir_name, dir_name, gl.gl_file_name);
                    if (!scan_crossed_files(ldir_name))
                    {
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
    CLTYPE cluster;
    short i;
    CROSSED_FILE *pcross;

    if (pc_isroot(pobj))
        return(TRUE);

    cluster = pc_finode_cluster(pobj->pdrive, pobj->finode);
    while (cluster)
    {
        for (i = 0; i < (short)gl.n_crossed_points; i++)
        {
            /* If this cluster intersects with another chain. */
            if (gl.crossed_points[i].cluster == cluster)
            {
                pcross = gl.crossed_points[i].plist;
                while (pcross)
                {
                    /* If already in the list for this cluster continue
                       processing the next cluster. */
                    if (strcmp(pcross->file_name, filename) == 0)
                        break;
                    pcross = pcross->pnext;
                }
                if (!pcross)
                {
                    /* Add this file/dir name to the list of files crossed
                       at this point */
                    if (!gl.crossed_file_freelist)
                    {
                        tm_printf("Too many crossed Files\n");                     return(FALSE);
                    }
                    else
                    {
                        /* Add the file to the beginning of the list of files
                           crossed at this cluster */
                        pcross = gl.crossed_file_freelist;
                        gl.crossed_file_freelist = pcross->pnext;
                        pcross->pnext = gl.crossed_points[i].plist;
                        gl.crossed_points[i].plist = pcross;
                        strcpy(pcross->file_name, filename);
                    }
                }
            }
        }
        cluster = pc_clnext(pobj->pdrive, cluster);
    }
    return(TRUE);
}

/* add_cluster_to_crossed(cluster)
 *
 *  This routine is called by process_used_map if it detects a crossed
 *  chain (by finding a cluster that is already marked in the used map)
 *  It scans the list of crossed clusters. If cluster is not already in
 *  the list it is added. If we exceed the predefined value NCROSSED_ALLOWED
 *  it returns FALSE.
 */

short add_cluster_to_crossed(CLTYPE cluster)                    /*__fn__*/
{
short i;

    if (gl.n_crossed_points >=  NCROSSED_ALLOWED)
    {
        tm_printf("Too many crossed chains\n");
        return(FALSE);
    }

    for (i = 0; i < (short) gl.n_crossed_points; i++)
    {
        if (gl.crossed_points[i].cluster == cluster)
            return(TRUE);
    }
    gl.crossed_points[gl.n_crossed_points].cluster = cluster;
    gl.n_crossed_points += 1;
    return(TRUE);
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
    while (cluster)
    {
        n_clusters += 1;
        cluster = pc_clnext(gl.drive_structure, cluster);
    }
    n_clusters *= (CLTYPE) gl.drive_structure->secpalloc;
    return(n_clusters);
}

/* clr_bit (byte *bitmap, dword index)
 *
 *  Clear the bit at bitmap[index]
 */

void clr_bit(byte *bitmap, dword index)
{
    bitmap[(dword) (index >> 3)] &= ~(1 << (index & 0x7));
}

/* get_bit (byte *bitmap, dword index)
 *
 *  Return the bit at bitmap[index] (assuming bitmap is a bit array)
 */

byte get_bit(byte *bitmap, dword index)
{
    return ((byte)(bitmap[(dword) (index >> 3)] & (1 << (index & 0x7))));
}

/* set_bit (byte *bitmap, dword index)
 *
 *  Set the bit at bitmap[index] to 1
 */

void set_bit(byte *bitmap, dword index)
{
    bitmap[(dword) (index >> 3)] |= (1 << (index & 0x7));
}

