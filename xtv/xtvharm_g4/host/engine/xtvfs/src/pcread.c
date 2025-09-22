// PcRead.cpp : Defines the entry point for the console application.
//
#ifndef MASS_PRODUCTION
#include "XtvTypes.h"
#include "XTVFSAPI.h"
#include <string.h>
#include <pcdisk.h>
#include "StbPc.h"

#define ROOT_DIRECTORY "A:"
#define MAXDEPTH		10
#define CHECK( name ) if(XTVFS_SUCCEED == stat) XDBG_Printf("\n+++ %s suceeded", #name); else {XDBG_Printf(" \n--- %s failed !!!", #name);}

static char PATTERN[] =	"*.*";
static int	s_StreamFatsClusterSize, s_ClasterRatio;
static 	DDRIVE  *s_Pdr, *s_Pdr1;
static 	unsigned long s_StreamOffset;


/* Not EOF and not BAD */
int IsNormal(unsigned long cluster)
{
	return (cluster < 0xffffff7ul) && (cluster > 1);
}

static unsigned long Stream2DataCluster(unsigned long	cluster)
{
	unsigned long ret;
	unsigned long sector = pc_cl2sector(s_Pdr1, cluster);
//	return 2 + s_StreamFatsClusterSize + (cluster - 2) * s_ClasterRatio + s_StreamOffset;
	ret = pc_sec2cluster(s_Pdr, sector);
	if(ret > s_Pdr->secpfat * 128)
		XDBG_Printf("\n !!! Data2StreamCluster: ret = %u > s_Pdr->maxfindex = %u", ret, s_Pdr->maxfindex);
	XDBG_Printf("\n !!! StreamCluster: %u sector = %u Data claster %u", cluster, sector, ret);
	return ret;
}

unsigned long Data2StreamCluster(unsigned long	cluster)
{
/*
	unsigned long offset = cluster - 2 - s_StreamFatsClusterSize - s_StreamOffset;
	unsigned long ret = offset / s_ClasterRatio;
	if(ret * s_ClasterRatio != offset)
		XDBG_Printf("\n !!! Data2StreamCluster: offset = %u is not multiple of s_ClasterRatio = %u", offset, s_ClasterRatio);
	return 2 +  ret ;
*/
	return pc_sec2cluster(s_Pdr1, pc_cl2sector(s_Pdr, cluster));
}

static int IsStream(xtvfsStatusObject *pstat)
{
/*
	DROBJ *	pobj = (DROBJ *)pstat->pobj;
	return pobj->finode->fattribute & AVFS;
*/
	return pstat->fattribute & AVFS;
}


/* Switch chain starting with cluster in Stream FAT to data FAT. 
	Return cluster number of starting chain in Data Fat, or 0 in case of error */
static unsigned long Stream2Data(unsigned long	cluster)
{
	int res;
	unsigned long	data_claster,	/* cluster number in data FAT */
					ret,			/* starting cluster number of  chain in Data Fat */
					last = 0;			/* number of last data cluster  of current stream cluster 
										at the beginning equal to data_claster) */

	if(!IsNormal(cluster))
		return 0;
	ret =  Stream2DataCluster(cluster);/* chain start in data FAT */
	data_claster = ret;
//	last = ret;							
	/* map chain to Data FAT */
	OS_CLAIM_LOGDRIVE(0);
	while(1){
		last = data_claster + s_ClasterRatio - 1;
		for(;data_claster < last; data_claster++){
//			XDBG_Printf("\n  Stream2Data: Data claster %u", data_claster);
			res = pc_pfaxx(s_Pdr, data_claster, data_claster + 1);
			if(!res)
				return 0;
		}
		res = pc_faxx(s_Pdr1, cluster, &cluster);	/* next stream claster */
		if(!res){
			res = pc_pfaxx(s_Pdr, data_claster, 0xFFFF);  /* EOF */
			return 0;
		}
		if(!IsNormal(cluster))
			break;
		data_claster = Stream2DataCluster(cluster);
		pc_pfaxx(s_Pdr, last, data_claster);		/* connect last data cluster of prvious stream cluster with the first data cluster of current ctream cluster */
	}
	pc_pfaxx(s_Pdr, last, cluster);		/* copy special value of cluster to data FAT */	
	OS_RELEASE_LOGDRIVE(0);
	return ret;
}

/* enumeration callback: is called with file name. If it is stream, swich it to data FAT */
static int XtvEnum2Pc(char *path,xtvfsStatusObject *pstat)
{
	XDBG_Printf("\n %s : %s;", path, pstat->lfname);
	if(IsStream(pstat)){
		DROBJ *			pobj;
		unsigned long	cluster, pc_cluster;
		FINODE*			pinode;
		int			ret;

		XDBG_Printf(" -- Stream");
		pobj = (DROBJ *)pstat->pobj;
		pinode = pobj->finode;
		cluster = (pinode->fclusterhi << 16) | pinode->fcluster;
		if(IsNormal(cluster)){
			pc_cluster = Stream2Data(cluster);
			pinode->fcluster = (XUSHORT)(pc_cluster & 0xFFFF);
			pinode->fclusterhi = (XUSHORT)(pc_cluster >> 16);
			pinode->fattribute &= ~AVFS;					/* switch of AVFS flag */
			OS_CLAIM_LOGDRIVE(0);
			ret = pc_update_inode(pobj, 0, 0);
			OS_RELEASE_LOGDRIVE(0);
		}
	}
	return XTVFS_SUCCEED;
}

/* common initialization */
int PcStbInit(void)
{
	XTVFSSTATUS stat;
	stat = XTVFS_Init();
	CHECK(XTVFS_Init);
	if(stat)
		return 0;
	s_Pdr = pc_drno2dr(0);
	s_Pdr1 = s_Pdr + 1;
	s_ClasterRatio = s_Pdr1->secpalloc/s_Pdr->secpalloc;
	XDBG_Printf("\n  PcStbInit: s_ClasterRatio = %u \n", s_ClasterRatio);
	s_StreamFatsClusterSize = (2*s_Pdr1->fasize)/s_Pdr->secpalloc;
	s_StreamOffset = s_Pdr1->firstclblock - s_Pdr->firstclblock;
	if(s_StreamOffset % s_Pdr->secpalloc){
		XDBG_Printf("\n !!! PcStbInit: s_StreamOffset = %u is not multiple of s_Pdr->secpalloc = %u", 
			s_StreamOffset, s_Pdr->secpalloc);
		return 0;
	}
//	XDBG_Printf("\n  PcStbInit: FatStart = %u", s_Pdr->fatblock);
	s_StreamOffset /= s_Pdr->secpalloc;
	return 1;
}

/* make disk PC readable */
int PcRead()
{
	XTVFSSTATUS stat = 1;
	xtvfsFile  handle;

	/* file PcRead is PC Readable indicator */
	stat =  XFS_Open("\\PcRead",XFS_MODE_READ, 0, &handle);
	if(XTVFS_SUCCEED == stat){
		XDBG_Printf("\n !!! PcRead was called before, don't do it twice");
		XTVFS_Close(handle);
		return -1;
	}
	stat =  XFS_Open("\\PcRead",XFS_MODE_RDWR+XFS_MODE_CREATE+XFS_MODE_WRITE+XFS_MODE_READ, 0, &handle);
	XTVFS_Close(handle);
	CHECK(XFS_Open(PcRead));	

	if(PcStbInit())
		stat = XTVFS_Enumerate(".", XTVFS_MATCH_FILES | XTVFS_MATCH_DIR, PATTERN,MAXDEPTH, XtvEnum2Pc);
	CHECK(XTVFS_Enumerate);	
	XTVFS_Flush(-1);
	return 0;
}


/* enumeration callback: is called with file name. If it is stream, swich it to stream FAT */
static int XtvEnum2Stb(char *path,xtvfsStatusObject *pstat)
{
	DROBJ *	pobj;
	FINODE*	pinode;
	unsigned long	size;
	long high;
	int			ret;

	XDBG_Printf("\n %s : %s;", path, pstat->lfname);

	pobj = (DROBJ *)pstat->pobj;
	pinode = pobj->finode;
	/* High part of file size is the file creation date, is written by Win98
		Zero out it */
	XI64GetLong(&pinode->fsize, &high, &size);
	XI64SetLong(&pinode->fsize, 0, size);

//	if(IsStream(pstat)){
	if(!strncmp(pstat->fext, "EXT", 3)){
		unsigned long	cluster, stb_cluster;

		XDBG_Printf(" -- Stream");
		cluster = (pinode->fclusterhi << 16) | pinode->fcluster;
		if(IsNormal(cluster)){
			stb_cluster = Data2StreamCluster(cluster);
			pinode->fcluster = (XUSHORT)(stb_cluster & 0xFFFF);
			pinode->fclusterhi = (XUSHORT)(stb_cluster >> 16);
		}
		high = 1; /* make it update inode */
		pinode->fattribute |= AVFS;					/* switch on AVFS flag */
	}
	if(high)
		ret = pc_update_inode(pobj, 0, 0);
	return XTVFS_SUCCEED;
}


/* make disk STB readable */
int STBRead()
{
	XTVFSSTATUS stat = 1;
	xtvfsFile  handle;

	/* file PcRead is PC Readable indicator */
	stat =  XFS_Open("\\PcRead",XFS_MODE_READ, 0, &handle);
	if(XTVFS_SUCCEED != stat){
		XDBG_Printf("\n !!! PcRead was not called before, don't do anything");
		return -1;
	}
	XTVFS_Close(handle);
	XTVFS_Delete("PcRead");

	if(PcStbInit())
		stat = XTVFS_Enumerate(".", XTVFS_MATCH_FILES , PATTERN,MAXDEPTH, XtvEnum2Stb);
	CHECK(XTVFS_Enumerate);	
	XTVFS_Flush(-1);
	return 0;
}

#endif /*MASS_PRODUCTION*/
