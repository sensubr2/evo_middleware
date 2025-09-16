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

  File: exttab_io.c
  Moudle: XTVFS
  
  Implementation details: 
  Extent Disc Presentation aspects:
	1.	Disc/partition/cluster based
	2.	Endianness
	And implements functionality:
	1.	Open files
	2.	IO

	Historically extent tables are written to disk in platform dependant representation
	for NEC (PVR1) it is big endian for ST (PVR2) it is little endian.
	The functions in this file do:
  	1. Disk endiannes determination
  	2. Extent table read/write with correct endiannes

\*****************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
/*#include <stdio.h>*/
#ifndef __KERNEL__
#include <string.h>
#include <assert.h>
#else
#include <linux/string.h>
#endif /*__KERNEL__*/
/* project include files */
#include "xtvfs.h"
#include "extent.h"
#include "xtvdisk.h"
#include "exttab_io.h"
#include "extmanager.h"
#include "xtvfs_xdebug.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

XDEBUG_DEFINE_FILE("exttab_io.c.c",XFS)

/*****************************************************************************\
  \Constants
\*****************************************************************************/
extern const int g_StreamAllocationUnit;

/*****************************************************************************\
  \Variables
\*****************************************************************************/
static DSTAT s_statobj_dir, s_statobj_file;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
/*!<
  \Description: reverse bytes order in dword
\*---------------------------------------------------------------------------*/
static unsigned long Reverse(unsigned long source);
/*---------------------------------------------------------------------------*/
/*---------------------------------------------------------------------------*/
/*\Description: check correspondense of extent lba_offset to FAT
  \Returns: 
	-1 if read of extent file failed, 
	0, if comparison is not OK
	1, if EOF
	2, if comparison OK 
\*---------------------------------------------------------------------------*/
static int	ExtCheckClusterEnd(
				   int				handle,			/* in, extent file handle */
				   CLUSTERTYPE	cluster,		/* in, the first cluster of extent */
				   unsigned long	lba_offset,		/* in, extent size */
				   DROBJ*			pobj,			/* in, stream file obj */
				   CLUSTERTYPE	*newCluster,	/* out, the first cluster of next extent */ 
				   int				breverse,		/* in, assert, that disk indifferent endianness */ 
					EXTENT_FILE_BASE extentFileBase
				   );
/*---------------------------------------------------------------------------*/
static int	ExtCheckChainEnd(int handle, CLUSTERTYPE cluster, DROBJ* pobj,
						EXTENT_FILE_BASE extentFileBase);
/*!<
  \Description: check extent file, check if it's in STB endiannes. Real job.
  \Parameters: 
      \- handle :	Extent file handle 
      \- cluster :	Start cluster of the chain
      \- pobj :		Pointer to Stream file object
  \Returns: 1, if decided what endiannes the disk is, 0 otherwise.
\*---------------------------------------------------------------------------*/
static int ExtCheckEnd(char *PpartStr,char* dirName, char* fileName,
						EXTENT_FILE_BASE extentFileBase);
/*!<
  \Description: check extent file, check if it's in STB endiannes.
  It is really only file opennning. Real job is done in ExtCheckChainEnd
  \Parameters: 
      \- PpartStr    :in,  physical partition name
      \- dirName  : 
      \- fileName : 
  \Returns: 1, if decided what endiannes the disk is, 0 otherwise.
\*---------------------------------------------------------------------------*/

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/
/* calculate pextentFile->ExtentFileBase and pfinode->fattribute and check that it corresonds to extention */
static void	CheckExtBase(char* ExtFileName, EXTENT_FILE* pextentFile, 
						int extentFileBaseFromExtention)
{
	EXTENT_FILE *plinked_file;
	PC_FILE 	*pfile;
	FINODE		*pfinode;
	XDEBUG_DEFINE_FUNC(CheckExtBase);
	
	if(pextentFile->LinkedNumber){	/* file is opened NOT the first time, take from linked */
		plinked_file = GetExtentFile(pextentFile->LinkedNumber);
		pextentFile->ExtentFileBase = plinked_file->ExtentFileBase;
		XDEBUG_LOW_REPORT_2(0u, "%s take ExtentFileBase = %d from linked ",
		ExtFileName, pextentFile->ExtentFileBase);
		ARGSUSED_PVOID(ExtFileName);
	} else {		/* file is opened the first time, take from pfile */
		pfile 	= pc_fd2file(pextentFile->Handle, 0);
		pfinode = pfile->pobj->finode;
		if(pfinode->fcluster || pfinode->fclusterhi){	/* existing file */
			pextentFile->ExtentFileBase = EXTENT_FILE_BASED_DISC;
			if(pfinode->fattribute & ACLUSTER){
				pextentFile->ExtentFileBase = EXTENT_FILE_BASED_CLUSTER;
			} else if(pfinode->fattribute & APARTITION){
				pextentFile->ExtentFileBase = EXTENT_FILE_BASED_PARTITION;
			}
			XDEBUG_LOW_REPORT_2(0u, " existing file:%s IsWrittenPartitionBased = %d  ",
			ExtFileName, pextentFile->ExtentFileBase);
		} else {	/* new file */
			pextentFile->ExtentFileBase = pfile->pobj->plpart->phpart->pdrive->default_extent_file_base;
			if(pextentFile->ExtentFileBase == EXTENT_FILE_BASED_CLUSTER){
				pfinode->fattribute |= ACLUSTER;
			} else if(pextentFile->ExtentFileBase == EXTENT_FILE_BASED_PARTITION){
				pfinode->fattribute |= APARTITION;
			}
			XDEBUG_LOW_REPORT_2(0u, "new file:%s ExtentFileBase = %d  ",
			ExtFileName, pextentFile->ExtentFileBase);
		}
	}
	XERR_AB(pextentFile->ExtentFileBase == extentFileBaseFromExtention);
XDEBUG_EXIT_POINT
	return;
}

XTVFSSTATUS FindBaseToOpenExtentFile(
		const char			*streamFileName,
		EXTENT_FILE_BASE 	extentBaseToSkip,
		word 				openFlag,
		word 				openMode,
		char 				*extentFileName,
		EXTENT_FILE_BASE	*pextentBase,
		xtvfsFile			*phandle,
		int 				context
		)
{
	XTVFSSTATUS ret = XTVFS_ERROR;
	XDEBUG_DEFINE_FUNC(ExtentFileOpenOnDisc);
	for (*pextentBase = EXTENT_FILE_BASED_DISC;
			(*pextentBase < EXTENT_FILE_BASES_COUNT); (*pextentBase)++)
	{
		if (extentBaseToSkip == *pextentBase) {
			continue;
		}
		ret = BuildExtFileName(streamFileName, extentFileName, *pextentBase);
		XERR_GO(XTVFS_SUCCEED == ret);
		ret = po_open(extentFileName, openFlag, openMode, context, phandle);
		if (XTVFS_SUCCEED == ret) {
			break;
		}
	}
XDEBUG_EXIT_POINT
	return ret;
}

/* open extent file and determine its base */
int ExtentFileOpenOnDisc(
				int ppartno,
				int ExtFileMemHandle,
				int context,
				enum FileOpenFlag openFlag
				)
{
	EXTENT_FILE_BASE extent_base, default_extent_base;
	int 		is_file_opened = 0;
	word 		flag, mode;
	XTVFSSTATUS	ret = XTVFS_SUCCEED;
	xtvfsFile *phandle = NULL;
	EXTENT_FILE* pextFile;
	XDEBUG_DEFINE_FUNC(ExtentFileOpenOnDisc); 
	
	pextFile = GetExtentFile(ExtFileMemHandle);
	extent_base = DEFAULT_EXTENT_FILE_BASE(PPARTNO_TO_DISKNO(ppartno));
	default_extent_base = extent_base;
	/* Build the Extent file path & name from the parsed Stream file path & name */
	ret = BuildExtFileName(pextFile->StreamFileFullName , pextFile->ExtentFileFullName, extent_base);
	XERR_GO(XTVFS_SUCCEED == ret );
	/* Build extent file mode out of the Stream file mode */
	BuildExtFileMode (openFlag, &flag, &mode);
	/* If need to Truncate the file, delete the Extent file now */
	if(flag & PO_TRUNC){
		ret = ExtentFileDelete(pextFile->StreamFileFullName , context);
		/* There could be 2 options : file exist and failed to delete it (it is an error), or
		   file not exist (in this case this is not an error !) */
		XERR_GO((XTVFS_SUCCEED == ret) ||(XTVFS_E_NOENT == ret)); 
	}
	phandle = &pextFile->Handle ;
	/* Open the Extent file on the disk (with default base) */
	ret = po_open(pextFile->ExtentFileFullName, flag, mode, context, phandle);
	if(ret){
		/* Try to open Extent file with not default base */
		ret = FindBaseToOpenExtentFile(pextFile->StreamFileFullName , default_extent_base, flag,
				mode, pextFile->ExtentFileFullName, &extent_base, phandle, context);
	}
	if(ret && (openFlag != WFOF_ReadOnly)) {
		extent_base = default_extent_base;
		flag |= PO_CREAT;
		ret = BuildExtFileName(pextFile->StreamFileFullName , pextFile->ExtentFileFullName, extent_base);
		ret = po_open(pextFile->ExtentFileFullName, flag, mode, context, phandle);
	}
	if((XTVFS_SUCCEED == ret ) && (*phandle == -1)) {
		ret = XTVFS_ERROR;
	}
	XERR_GO(XTVFS_SUCCEED == ret );

	is_file_opened = 1;
	/* Try to find linked files (opened instances of the same file).
	   This is done in order to use the most updated window.
	   If exist, link the files, Update Looping indications and Blade links, link the first window to the
	   new file and (just for now) */
	ret = FindLinkedFiles(pextFile->StreamFileFullName , ExtFileMemHandle, flag, pextFile);
	XERR_GO(XTVFS_SUCCEED == ret );
	CheckExtBase(pextFile->StreamFileFullName , pextFile, extent_base);
XDEBUG_EXIT_POINT
	if(XTVFS_SUCCEED != ret ){
		if(is_file_opened){
			po_close(*phandle);
			*phandle = (xtvfsFile)WRONG_HANDLE;
		}
		if(XTVFS_SUCCEED != ret){
			SetContextErr(context,ret);
			pextFile->Handle = -1;
		}
	}
	return ret;
}

/* do endianess or/and base transform of readen table, if necessary */
static XTVFSSTATUS CheckTransformTabRead(EXTENT_FILE *pextent_file, int extentsCount, XULONG* pbuf)
{
	int         i = 0;
	unsigned long delta = 0;
	LPARTITION *plpart ;
	PHPARTITION* phpart ;
	XTVFSSTATUS ret = XTVFS_ERROR;
	EXTENT 		*pextent;
	XDEBUG_DEFINE_FUNC(CheckTransformTabRead) /* automatically added */ 

   	XERR_GO(pextent_file);
	plpart = pextent_file->pStreamLogicalPart;
	XERR_GO(plpart);
	phpart = plpart->phpart;
	XERR_CHECK_RAISE(phpart, ret, XTVFS_E_DEVICE);
	if (GET_PPART_DIFFERNT_END(phpart)){
		for (i = 0; i < (2*extentsCount); i++) {
			pbuf[i] = Reverse(pbuf[i]);
		}
	}

	if(pextent_file->ExtentFileBase != EXTENT_FILE_BASED_CLUSTER ){
		if(pextent_file->ExtentFileBase == EXTENT_FILE_BASED_DISC){
			delta = (unsigned long)phpart->physical_partition_base;	// disc based always < 2TB
		}
		pextent = (EXTENT*)pbuf;
		for (i = 0; i < extentsCount; i++) {
			pextent[i].cl_offset = (pextent[i].cl_offset + plpart->secpalloc - 1) / plpart->secpalloc;
			pextent[i].cl_start = pc_sec2cluster(plpart, pextent[i].cl_start + plpart->secpalloc - 1 - delta);
		}
	}
	ret = XTVFS_SUCCEED;
XDEBUG_EXIT_POINT
	return ret;
}

/*---------------------------------------------------------------------------*/
/*---------------------------------------------------------------------------*/
XTVFSSTATUS ExtentTableRead(EXTENT_FILE *pextent_file, EXTENT*  pext, int count, int *preadActually)
/*!<
  \Description: Reads Extent table (unsigned longs array) inverting it's endianness,
				if necessary.
  \Parameters: 
      \- fd :		in, File handle
      \- pbuf :		in, Buffer, where to read
      \- count :	in, Count of bytes, to read
      \- preadActually :	out,Count of  bytes actually have been read
  \Returns: 
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(ExtentTableRead) /* automatically added */ 
	XTVFSSTATUS ret = XTVFS_ERROR;
	XULONG		*pbuf = (XULONG*)pext; 
	
	*preadActually = 0;
	ret =  ReadWithoutLoc(pextent_file->Handle,  (char*)pbuf, count, preadActually);
	if(ret == XTVFS_E_EOF){
		ret = XTVFS_SUCCEED;
	}
	XERR_GO(ret == XTVFS_SUCCEED);
	if (*preadActually){
		ret = CheckTransformTabRead(pextent_file, (*preadActually) / sizeof(EXTENT), pbuf);
	} else {
		XDEBUG_WARNING_1(0u,"XTVFS::ExtentTableRead found extent file of size %d", *preadActually);
	}
XDEBUG_EXIT_POINT
	return ret;
}

/* 
	Write extent table to disc, doing necessary conversions.
	If conversion is necessary, use the buffer of additional window
	The real content to write is countForFsize but actually countToWrite will be written.
	This is useful for writing aligned numbytes but changing fsize according the real content.
*/
XTVFSSTATUS ExtentTableWrite(
				EXTENT_FILE 		*pextentFile,  	
#ifdef ENABLE_LP64_SUPPORT 
				long *pbuf,
#else
				unsigned long *pbuf, 
#endif				
				int 				countToWrite, 		//in,  Number of bytes to write.
				int 				countForFsize, 		//in,  Number of bytes with the real content. This will influence fptr and also
	  	  	  	  	  	  	  	  	  					//		fsize (if writing in the end of the file). should be <= numbytes_to_write.
				int 				*pwritten			//out, Number of written bytes
				)
{
	XDEBUG_DEFINE_FUNC(ExtentTableWrite)  
	LPARTITION *plpart ;
	XTVFSSTATUS ret = XTVFS_ERROR;
	int         i = 0, dwords_count;
	PHPARTITION *phpart = 0;
	EXTENT_WINDOW* pextent_window = 0;
	unsigned long *pbuffer1 ;
	unsigned long *pwrite_buffer = pbuf;				
	unsigned long	delta = 0;

	*pwritten = 0;
 
	XERR_GO(pextentFile);
	plpart = pextentFile->pStreamLogicalPart;
	XERR_GO(plpart);
	phpart = plpart->phpart;
	XERR_CHECK_RAISE(phpart, ret, XTVFS_E_DEVICE);
	dwords_count = countToWrite / sizeof(long);
	
	if(GET_PPART_DIFFERNT_END(phpart) || 
		(pextentFile->ExtentFileBase != EXTENT_FILE_BASED_CLUSTER ))
	{	
		//conversion is necessary, use the buffer of additional window
		pextent_window = GetFreeExtentWindow();
		XERR_GO(pextent_window);
		
		pbuffer1 = (unsigned long *)pextent_window->ExtentTable;	
		if(pextentFile->ExtentFileBase != EXTENT_FILE_BASED_CLUSTER ){ 
			if(pextentFile->ExtentFileBase == EXTENT_FILE_BASED_DISC){
				delta = (unsigned long)phpart->physical_partition_start;	// disc based always < 2TB
			}
			for (i = 0; i < dwords_count; i+=2) {
				pbuffer1[i] = pbuf[i] * plpart->secpalloc;
				pbuffer1[i + 1] = ((unsigned long)pc_cl2sector(plpart, pbuf[i + 1])) + delta; // not cluster based always < 2TB
			}
			pwrite_buffer = pbuffer1;
		}
		if(GET_PPART_DIFFERNT_END(phpart)){	
			for(i = 0; i < dwords_count; i++) {
				pbuffer1[i] = Reverse(pwrite_buffer[i]);
			}
			pwrite_buffer = pbuffer1;
		}
	}
	ret =  WriteWithoutLoc(pextentFile->Handle, (char*)pwrite_buffer, countToWrite, countForFsize, pwritten);
XDEBUG_EXIT_POINT
	if(pextent_window){
		FreeExtentWindow(pextent_window);
	}
	return ret;
}


/*---------------------------------------------------------------------------*/
int IsDiskDifferentEnd(int ppartno)
/*!<
  \Description: 
  \Parameters: 
    \-ppartno  : in, physical partition number
  \Returns: 1, if disk of different ediannes, otherwice 0
\*---------------------------------------------------------------------------*/
{ 
	PHPARTITION *phpart = 0;
	int			ret = 0;
	XDEBUG_DEFINE_FUNC(IsDiskDifferentEnd);
	
	/* Get physical partition structure.ppartno range is also checked there */
	phpart = pc_getpprt(ppartno,TRUE);
	XERR_GO(phpart);
    /*return the needed value from p-part*/
	ret = GET_PPART_DIFFERNT_END(phpart);
XDEBUG_EXIT_POINT
	return ret;
}

/*---------------------------------------------------------------------------*/
#ifndef DISK_DIFFERENT_END
void SetDiskDifferentEnd(int ppartno,int bdifferent)
/*!<
  \Description: Set extent table representation endiannes on disk
  \Parameters: 
      \- ppartno   : in, physical partition number
      \- bdifferent: in,  0 - the same as STB, 1 - different
  \Returns: 
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(SetDiskDifferentEnd) /* automatically added */ 
	PHPARTITION *phpart = 0;
	
	/* Get physical partition structure.ppartno range is also checked there */
	phpart = pc_getpprt(ppartno,TRUE);
	if(!phpart ) {
		XDEBUG_ERROR_1(0u,"XTVFS::SetDiskDifferentEnd. Physical partition(= %d) is not supported !!!!!",ppartno);
		return ;
	}
    /*set the needed value in p-part*/
	SET_PPART_DIFFERNT_END(phpart,bdifferent);
}

/*---------------------------------------------------------------------------*/
int CheckDiskDifferentEnd(int ppartno)
/*!<
  \Description: enumerate extent files, check if it's in STB endiannes
  \Parameters: 
    \-ppartno  : in, physical partition number
  \Returns: 1 - determined extent table representation endiannes on disk, 0 - not  
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(CheckDiskDifferentEnd) /* automatically added */ 
	XTVFSSTATUS stat;
	int			bdecided = 0, res = 1;
	char		pattern[32];
    char        PpartStr[] = "A:\\*"; 
	PHPARTITION *phpart = 0;
	int         should_ignore_hidden_files = FALSE;
	EXTENT_FILE_BASE extent_file_base;
	
	/* Get physical partition structure.ppartno range is also checked there */
	phpart = pc_getpprt(ppartno,TRUE);
	if(!phpart ) {
		XDEBUG_ERROR_1(0u,"XTVFS::CheckDiskDifferentEnd. Physical partition(= %d) is not supported !!!!!",ppartno);
		return 0;
	}
    
	/*Set the search start path according to physical partition number*/
    PpartStr[0] = (char) (PpartStr[0] + ppartno);
    /*set default value in p-part*/
	SET_PPART_DIFFERNT_END(phpart,should_ignore_hidden_files);
	stat = pc_gfirst(&s_statobj_dir, PpartStr, -1, 0);
	ASSERT_OR_PRINT_NO_DISK(!stat);
	while(res && !bdecided){			/* directory loop */
		if((s_statobj_dir.fattribute & ADIRENT)){
		    strcpy(PpartStr,"A:\\");
			PpartStr[0] = (char) (PpartStr[0] + ppartno);
			strcpy(pattern, PpartStr);
			strncat(pattern, s_statobj_dir.lfname, 12);
			strncat(pattern, "\\*.EXT", 12);
			for(extent_file_base = EXTENT_FILE_BASED_DISC; 
				(extent_file_base < EXTENT_FILE_BASES_COUNT);
				extent_file_base++)
			{
				BuildExtFileName(pattern, pattern, extent_file_base);
				stat = pc_gfirst(&s_statobj_file, pattern, -1, should_ignore_hidden_files);
				if(!stat){
					res = ExtCheckEnd(PpartStr,s_statobj_dir.lfname, 
							s_statobj_file.lfname, extent_file_base);
					pc_gdone(&s_statobj_file);
					if(res){
						bdecided = 1;
						break;
					}
				}
			}
		}
		res = pc_gnext(&s_statobj_dir, should_ignore_hidden_files);
	}
	pc_gdone(&s_statobj_dir);
	XDBG_Printf(" SZ@NDS DiskDifferentEnd:ppartno = %d, bdecided = %d\n", ppartno,bdecided);
	return bdecided;
}

/*---------------------------------------------------------------------------*/
static int ExtCheckEnd(char *PpartStr,char* dirName, char* fileName,
						EXTENT_FILE_BASE extentFileBase)
/*!<
  \Description: check extent file, check if it's in STB endiannes.
  It is really only file opennning. Real job is done in ExtCheckChainEnd
  \Parameters: 
      \- PpartStr    : in , physical partition name
      \- dirName  : 
      \- fileName : 
  \Returns: 1, if decided what endiannes the disk is, 0 otherwice.
\*---------------------------------------------------------------------------*/
{
	FINODE*			pinode ;
	CLUSTERTYPE	cluster;
	char			path[EMAXPATH] = "\\";
	XTVFSSTATUS		stat;
	int				handle_ext, handle_str, ret;
	char*			ext;
	PC_FILE *		pfile;


	if ((strlen(PpartStr) + strlen(dirName) + 1 + strlen(fileName)) > sizeof(path)-1) {
		return 0;
	}
	/*copy physical partition name to path*/
    strcpy(path,PpartStr);
	/* open extent and stream files */
	strcat(path, dirName);
	strcat(path, "\\");
	strcat(path, fileName);
	XDBG_Printf(" SZ@NDS ExtCheckEnd: checking PpartStr = %s,file= %s \n",PpartStr, path);
	ext = strrchr(path, '.');
	if(!ext) {
		return 0;
	}
	stat = po_open(path, PO_RDONLY, PS_IREAD, -1, &handle_ext);
	if(stat) {
		return 0;
	}
	strcpy(ext+1, "STR"); 
	XDBG_Printf(" ,PpartStr = %s  %s\n",PpartStr, path);
	stat = po_open(path, PO_RDONLY, PS_IREAD, -1, &handle_str);
	if(stat) {
		ret = 0;
	} else {
		/* check extent and stream file consistency */
		pfile = pc_fd2file(handle_str, 0);
		if(!pfile) {
			return 0;
		}
		pinode = pfile->pobj->finode;
		cluster = pinode->fclusterhi;
		cluster = pinode->fcluster | (cluster << 16);
		ret = ExtCheckChainEnd(handle_ext, cluster, pfile->pobj, extentFileBase);
		po_close(handle_str);
	}
	po_close(handle_ext);
	XDBG_Printf(" SZ@NDS ExtCheckEnd: PpartStr = %s,ret = %d\n",PpartStr, ret);
	return ret;
}

/*---------------------------------------------------------------------------*/
static unsigned long Reverse(unsigned long source)
/*!<
  \Description: reverse bytes order in dword
\*---------------------------------------------------------------------------*/
{
	unsigned long	res;
	char			*psrc, *pres;
	int i;
	psrc = (char*)&source;
	pres = (char*)&res;
#ifdef ENABLE_LP64_SUPPORT 
	for(i = 0; i < 8; i++)
		pres[i] = psrc[7 - i];
#else
	for(i = 0; i < 4; i++)
		pres[i] = psrc[3 - i];
#endif	
	return res;
}

/*---------------------------------------------------------------------------*/
/*!<
  \Description: Skip number clusters in the FAT chain
  \Parameters: 
  \Returns: 1, if OK, 0 if EOF, -1 if fail
  Note: This function should be called after lock.
\*---------------------------------------------------------------------------*/
int long FatSkip(
			LPARTITION		*plpart,
			CLUSTERTYPE	cluster, 
			unsigned long	number, 
			CLUSTERTYPE	*pendCluster
			)
{
	int				res = 1;
	unsigned long	i;

	*pendCluster = cluster;
	for(i = 0; res && (i < number) &&(cluster != 0x0ffffffful); i++){
		res = pc_faxx(plpart, cluster, pendCluster);    
		cluster = *pendCluster;
	}
	if(!res || (i < number)) {
		return -1;
	}
	if(cluster == 0x0ffffffful) {
		return 0;
	}
	return 1;
}

/*---------------------------------------------------------------------------*/
/*\Description: check correspondense of extent lba_offset to FAT
  \Returns: 
	-1 if read of extent file failed, 
	0, if comparison is not OK
	1, if EOF
	2, if comparison OK 
\*---------------------------------------------------------------------------*/
static int	ExtCheckClusterEnd(
				   int				handle,			/* in, extent file handle */
				   CLUSTERTYPE	cluster,		/* in, the first cluster of extent */
				   unsigned long	lba_offset,		/* in, extent size */
				   DROBJ*			pobj,			/* in, stream file obj */
				   CLUSTERTYPE	*newCluster,	/* out, the first cluster ofnext extent */ 
				   int				breverse,		/* in, assert, that disk indifferent endianness */ 			   
					EXTENT_FILE_BASE extentFileBase
				   )
{
	unsigned long	sector, start;
	XTVFSSTATUS		stat = XTVFS_SUCCEED;
	int				num_read;
	long			res;

	stat = po_read(handle,  (byte *)&start, sizeof(long), &num_read); 
	if(stat || (num_read != sizeof(long))) {
		return -1;
	}
	res = FatSkip(pobj->plpart, cluster, lba_offset / g_StreamAllocationUnit, newCluster);
	switch(res){
		case -1:	return -1;
		case 0:		return 1;
		case 1:		break;
		default:	assert(0); return -1;
	}

	if(breverse){
		start = Reverse(start);
	}
	if(EXTENT_FILE_BASED_CLUSTER == extentFileBase){
		if(*newCluster == start) {
			return 2;
		}
	} else {	// all non-cluster based partitions are <2TB
		sector = (unsigned long)(pc_cl2sector(pobj->plpart, *newCluster) + LPART_TO_PPART_BASE(pobj->plpart));
		if(sector == start) {
			return 2;
		}
	}
	return 0;
}

/*---------------------------------------------------------------------------*/
static int	ExtCheckChainEnd(int handle, CLUSTERTYPE cluster, DROBJ* pobj,
						EXTENT_FILE_BASE extentFileBase)
/*!<
  \Description: Check extent file, check if it's in STB endiannes. Real job.
  \Parameters: 
      \- handle :	Extent file handle 
      \- cluster :	Start cluster of the chain
      \- pobj :		Pointer to Stream file object
  \Returns: 1, if decided what endiannes the disk is, 0 otherwice.
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(ExtCheckChainEnd) /* automatically added */ 
	unsigned long	size, lba_offset, start_offset, offset_lba, 
					previous_offset, offset_previous;
	CLUSTERTYPE		new_cluster;
	XTVFSSTATUS		stat = XTVFS_SUCCEED;
	int				num_read, i, ret, ret_rev;
	XI64			xoffset, xsize, x0, xcurrent_offset;
	long			high;
    int             ppartno;
	PHPARTITION     *phpart = 0;

	stat = po_read(handle,  (byte *)&start_offset, sizeof(long), &num_read); 
	if(stat || (num_read != sizeof(long))) {
		return 0;
	}
	/* Get the ppartno from file handle.Also checks range validity*/    
	ret = GetPpartNumberFromFileHandle(handle,&ppartno);
    if(XTVFS_SUCCEED != ret){
		return 0;
	}
	
	/* Get physical partition structure. */
	phpart = pc_getpprt(ppartno,TRUE);
	if(!phpart ) {
		XDEBUG_ERROR_1(0u,"XTVFS::ExtCheckChainEnd. Physical partition(= %d) is not supported !!!!!",ppartno);
		return 0;
	}

	previous_offset = lba_offset = start_offset;
	XI64SetLong(&x0, 0, 0);
	XI64SetLong(&xoffset, 0, sizeof(long));
	XI64Sub(&xoffset, &x0, &xoffset);
	for(i = 0; ; i++){
		stat = po_lseek(handle, &x0, PSEEK_CUR, &xcurrent_offset);
		ret = ExtCheckClusterEnd(handle, cluster, lba_offset - previous_offset, pobj, &new_cluster, 0,
						extentFileBase);
/*		if(ret == -1)return 0;*/
		stat = po_lseek(handle, &xcurrent_offset, PSEEK_SET, 0);
		offset_lba = Reverse(lba_offset);
		offset_previous = Reverse(previous_offset);
		ret_rev = ExtCheckClusterEnd(handle, cluster, offset_lba - offset_previous, pobj, &new_cluster, 1,
						extentFileBase);
		if((ret != 2) || (ret_rev != 2)){ 
			if((ret == 1) || (ret_rev == 1)) {
				break;
			}
			if((ret < 1) && (ret_rev < 1)) {
				return 0;
			}
            /*set the needed value in p-part*/
	        SET_PPART_DIFFERNT_END(phpart,((ret_rev == 2) || (ret < 1)));
			return 1;
		}
		/* symmetrical */ 
		previous_offset = lba_offset;
		stat = po_read(handle,  (byte *)&lba_offset, sizeof(long), &num_read); 
		if(stat || (num_read != sizeof(long))){
			if(stat == XTVFS_E_EOF) {
				break;
			}
		}
	}
	/* file size == lba_offset - start_offset */
	XI64ShiftR(&xsize, &pobj->finode->alloced_size, 9);
	XI64GetLong(&xsize, &high, &size);
	ret			 = (size == lba_offset - start_offset);
	start_offset = Reverse(start_offset);
	offset_lba	 = Reverse(lba_offset);
	ret_rev		 = (size == offset_lba - start_offset);
	if(ret != ret_rev){
		/*set the needed value in p-part*/
		SET_PPART_DIFFERNT_END(phpart,ret_rev);
		return 1;
	}
	return 0;
}

#endif /*DISK_DIFFERENT_END*/


