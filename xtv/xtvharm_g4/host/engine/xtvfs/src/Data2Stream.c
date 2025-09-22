#include <string.h>
#include "XTVFSAPI.h"
#include "pcdisk.h"
#include "StbPc.h"

#define ALLOCATION_SIZE (STREAM_ALLOCATION_UNIT * 1024)
#define BUFFER_SIZE		(1024 * 32)

static	char buffer[BUFFER_SIZE];
void ObjDataFat2Stream(DROBJ* pobj, unsigned long value)
{
	FINODE* pinode;
	unsigned long	cluster, pc_cluster;
	int res = 1;
	DDRIVE  *Pdr, *Pdr1;

	Pdr = pc_drno2dr(0);
	Pdr1 = Pdr + 1;
	pinode = pobj->finode;
	pc_cluster = (pinode->fclusterhi << 16) | pinode->fcluster;
	OS_CLAIM_LOGDRIVE(0);
	while(res && IsNormal(pc_cluster)){
//		cluster	= Data2StreamCluster(pc_cluster);
		cluster	= pc_sec2cluster(Pdr1, pc_cl2sector(Pdr, pc_cluster));
		if(cluster)
			res = pc_pfaxx(Pdr1, cluster, value);
		res = pc_faxx(Pdr1, pc_cluster, &pc_cluster);	/* next data claster */
	}
	OS_RELEASE_LOGDRIVE(0);
}

XTVFSSTATUS DataFat2Stream(char* dataFile, unsigned long value)
{
	DROBJ* pobj;
	DDRIVE  *Pdr, *Pdr1;

	Pdr = pc_drno2dr(0);
	Pdr1 = Pdr + 1;

	pobj = pc_fndnode(dataFile);
	if(!pobj)
		return 1;
	ObjDataFat2Stream(pobj, value);
	pc_freeobj(pobj);
	return 0;
}

XTVFSSTATUS DataProtect(char* dataFile)
{
	XTVFSSTATUS stat = DataFat2Stream(dataFile, 0xfff7);
	return stat;
}

XTVFSSTATUS DataDelete(char* dataFile)
{
	XTVFSSTATUS stat = DataFat2Stream(dataFile, 0);
	if(stat)
		return stat;
	return XTVFS_Delete(dataFile);
}


XTVFSSTATUS Data2Stream(char* dataFile, char* streamFile)
{
	XTVFSSTATUS stat = 0;
	xtvfsFile handleR;
	xtvfsFile handleW;
	XI64 allocation_size, size, size1;
	LBA lba;
	XULONG written, file_k_size, allocation_k_size = ALLOCATION_SIZE / 1024;
	
		int m = -1, n, k = 0, buffers_count = ALLOCATION_SIZE / BUFFER_SIZE;         
/*
	stat = XTVFS_stat(dataFile, &info);
	XI64ShiftR(&size, &info.st_size, 10);
	XI64GetLong(&size, &written, &file_k_size);
*/
	XI64SetLong(&allocation_size, 0, ALLOCATION_SIZE);
	stat = XFS_Open(dataFile, XFS_MODE_READ, 0, &handleR);
	if(stat)
		return stat;
	XTVFS_Seek(handleR, 0, XFS_SEEK_MODE_END, &size);
	XI64ShiftR(&size, &size, 10);
	XI64GetLong(&size, (long*)&written, &file_k_size);
	XDBG_Printf("\n File size %d K \n", file_k_size);
	XTVFS_Seek(handleR, 0, XFS_SEEK_MODE_SET, &size);

	stat = XFS_Open(streamFile, XFS_MODE_WRITE | XFS_MODE_CREATE | XFS_MODE_WR_ONLY | XFS_MODE_VFS | XFS_MODE_TRUNCATE, 0, &handleW);
	if(stat)
		return stat;
	n = BUFFER_SIZE;
	for(written = 0;(n  == BUFFER_SIZE) && written < file_k_size; written += allocation_k_size){
		stat = XTVFS_GetFreeContiguousBlocks ( handleW, &allocation_size, &lba,0);
		if(stat)
			break;
		for(k = 0; k < buffers_count; k++){
			n = XTVFS_Read(handleR, buffer, BUFFER_SIZE);
			if(n <= 0){
				stat = XTVFS_GetLastError();
				break;
			}
			stat = XHddLowWrite(0, lba, buffer, (XUSHORT)((n + 511) / 512));
			lba += BUFFER_SIZE / 512;
		}
		m++;
		XDBG_Printf("\n File written %d K rest %d \n", written, file_k_size - written);
	};
	XI64SetLong(&size, 0, m);
	XI64Mul(&size, &size, &allocation_size);
	XI64SetLong(&size1, 0, n + (k - 1) * BUFFER_SIZE);
	XI64Add(&size, &size, &size1);
	XTVFS_SetSize(handleW, &size);
	XTVFS_Close(handleW);
	XTVFS_Close(handleR);
	if(stat == XTVFS_E_EOF)
		stat = 0;
	return stat;
}

/* enumeration callbacks:  */
static int XtvEnumProtect(char *path, xtvfsStatusObject *pstat)
{
	XDBG_Printf("\nXtvEnumProtect: %s : %s;", path, pstat->lfname);
	DataFat2Stream(pstat->pobj, 0xfff7);
	return XTVFS_SUCCEED;
}

static int XtvEnumCopy(char *path, xtvfsStatusObject *pstat)
{
	char dest[80];
	char *ext;
	XTVFSSTATUS result;
//	path[0] = ' ';
	XDBG_Printf("\n XtvEnumCopy: %s : %s;", path, pstat->lfname);
	strcpy(dest, path);
	ext = strrchr(dest, '.');
	if(ext)
		*ext = 0;
	strcat(dest, ".str");
	Out();
	result = Data2Stream(path, dest);
	In();
	XDBG_Printf ("\n Data2Stream(%s, %s)=%d", path, dest);
	return result;
}

static int XtvEnumDelete(char *path, xtvfsStatusObject *pstat)
{
	XTVFSSTATUS result;
	XDBG_Printf("\n XtvEnumDelete: %s : %s;", path, pstat->lfname);
//	path[0] = ' ';
	Out();
	result = DataDelete(path);
	In();
    XDBG_Printf (" DataDelete (%s) %d\n", path, result);
	return result;
}


#define MAXDEPTH		2
XTVFSSTATUS AutoData2Stream(void)
{
	XTVFSSTATUS result;
	char PATTERN[] = "*.std";

	result = (XTVFSSTATUS)STBRead();
	XDBG_Printf (" STBRead %d\n", result);
	/* protect data */
	XDBG_Printf (" Protecting data ...\n");
	result = XTVFS_Enumerate(".", XTVFS_MATCH_FILES , PATTERN, MAXDEPTH, XtvEnumProtect);
	if(!result){
		/* copy data */
		XDBG_Printf (" copying data ...\n");
		result = XTVFS_Enumerate(".", XTVFS_MATCH_FILES , PATTERN, MAXDEPTH, XtvEnumCopy);
		if(!result){
			/* delete unnecessary data */
			XDBG_Printf (" delete unnecessary data ...\n");
			result = XTVFS_Enumerate(".", XTVFS_MATCH_FILES , PATTERN, MAXDEPTH, XtvEnumDelete);
		}
	}
	XTVFS_setCWD("\\");
	XDBG_Printf ("\n AutoData2Stream finished with result = %d\n", result);
	return result;
}