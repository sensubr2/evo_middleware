/****************************************************************************
	(C) NDS Technologies Israel, Ltd., 2000
	All rights reserved

	Project:		XTV
	Module:			XTVFS
	File:			ChkFat.c
	Author:			Semion Zak
	Date:			29/06/2000 - 24/07/2000

	Description:	Check of Fat identity
					if(bfix) - fix erroneous FAT.
					readeble FAT with minimal number consedered to be correct.
	History:

****************************************************************************/
#ifndef __KERNEL__
#include <assert.h>
#include <string.h>
#else
#include <linux/string.h>
#endif /*ndef __KERNEL__*/
#include "xtvtypes.h"
#include "xporting.h"
#include "xtvdisk.h"
#include "xtvfsutil.h"
#include "xtvfstest.h"
#include "fat.h"
#include "xtvfs_xdebug.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

XDEBUG_DEFINE_FILE("chkfat.c",XFS)

static int TryToWrite(LPARTITION *plpart, XSECTOR blockno, unsigned char * buf, int n_to_write);

static XTVFSSTATUS ErrorReaction(int ppartno, XSECTOR sector_number, BLKBUFF* buf, int bfix)
{
	if(!bfix){
		set_errno(XTVFS_ERROR);
		return XTVFS_ERROR;
	}
    /* WRITE FAT0   */
    if(!devio_write(ppartno,sector_number, buf->data,1, FALSE)){
		set_errno(XTVFS_ERROR);
		return XTVFS_ERROR;
    }
	return XTVFS_SUCCEED;
}


XTVFSSTATUS XtvfsChkFat(char *ppart_id, int bfix)
{
	XDEBUG_DEFINE_FUNC(XtvfsChkFat) /* automatically added */ 
    int          ppartno;
    char         ppart_to_check[8];
    BLKBUFF      *buf[NUM_FATS_IN_LOGIC_PART];
	LPARTITION   *plpart = 0;
	PHPARTITION  *phpart = 0;
	dword        fat_number, fat_number1, sec_in_fat;
	int          i;
	int b_ok;
	XTVFSSTATUS  res = XTVFS_SUCCEED;
	XSECTOR sector_number, sector_number1;

	pc_str2upper(ppart_to_check, ppart_id);
    /* "Mount" the physical partition */
    res = check_ppart(ppart_to_check, &ppartno);
 	if(res) {
		return res;
 	}
	/*Check ppartno validity.We don't want to rely on the implicit check of pc_getpprt*/
	if(!IS_VALID_PPART_NUMBER(ppartno)){
		set_errno(XTVFS_ERROR);
		return XTVFS_ERROR;
	}
	/* Get physical partition structure.ppartno range is also checked there */
	phpart = pc_getpprt(ppartno,TRUE);
	if(!phpart ) {
		XDEBUG_ERROR_1(0u,"XTVFS::XtvfsChkFat. Physical partition(= %d) is not supported !!!!!",ppartno);
		return XTVFS_ERROR;
	}

	if(phpart->numfats != NUM_FATS_IN_LOGIC_PART){
		set_errno(XTVFS_ERROR);
		return XTVFS_ERROR;
	}
	    /* Grab some working space   */
	for(fat_number = 0; fat_number < phpart->numfats; fat_number++){
		res = pc_scratch_blk(&buf[fat_number]);
		if (!res && !buf[fat_number]) {
			res = XTVFS_ERROR;
		}
	}

	/*Get logical partition,validity of partitions' number is also checked*/
	plpart = pc_prtno2prt(ppartno,DATA_PARTITION,TRUE);
	if(!plpart){
		XDBG_Printf ("OB@NDS :XtvfsChkFat ppartno = %d, null logical data partition\n",ppartno);
		ASSERT_OR_PRINT_NO_DISK(plpart);
		return XTVFS_ERROR;
	}

    for(sec_in_fat = 0; (res == XTVFS_SUCCEED) && (sec_in_fat < plpart->secpfat); sec_in_fat++){
		for(fat_number = 0; (res == XTVFS_SUCCEED) && (fat_number < phpart->numfats); fat_number++){
			sector_number = sec_in_fat + plpart->fatblock + plpart->secpfat*fat_number;
			b_ok = devio_read(ppartno,sector_number, buf[fat_number]->data,1, FALSE);
			if (!b_ok){ /* Error */
				if(fat_number == 0){
					for(fat_number1 = 1; !b_ok && (fat_number1 < phpart->numfats); fat_number1++){
						sector_number1 = sec_in_fat + plpart->fatblock + plpart->secpfat*fat_number1;
						b_ok = devio_read(ppartno,sector_number1, buf[fat_number]->data,1, FALSE);
					}
					if(!b_ok) {
						res = XTVFS_ERROR;
					}
				}
				res = ErrorReaction(ppartno, sector_number, buf[fat_number], bfix);
			}
			/* check it */
			for(fat_number1 = 0; (res == XTVFS_SUCCEED) && (fat_number1 < fat_number); fat_number1++){
				for( i = 511; (res == XTVFS_SUCCEED) && (i >= 0); i--){
					if(buf[fat_number]->data[i] != buf[fat_number1]->data[i]){
						res = ErrorReaction(ppartno, sector_number, buf[fat_number], bfix);
						break;
					}
				}
			}
        }

	}
	/* Return memory */
	for(fat_number = 0; fat_number < phpart->numfats; fat_number++){
		pc_free_buf(buf[fat_number], TRUE);
	}

	set_errno(res);
	return res;
}


/*---------------------------------------------------------------------------*/
/*---------------------------------------------------------------------------*/
static int FatCheckAndFix1(LPARTITION *plpart, XSECTOR rangeStart, XSECTOR rangeEnd, byte* buf1, byte* buf2)
/*!<
  \Description: Check and fix FAT sectors 8 by 8 in the range ( rangeStart to (rangeEnd-1) )
  			If failed and the disk is not 4K layout, try one sector by one.
                In case of timeout, stop the check and exit.
				Note: it is the caller responsibility to check if the timeout has expired !!!!!
				====

  \Parameters: 
      \- plpart     :in: pointer to logical partition
      \- rangeStart :in: The lba of the first sector in range
      \- rangeEnd   :in: The lba of the last sector of the range plus 1
      \- buf        :in: Working bufer, must be bigger or equal to sector size
	  \Returns: Number of sectors failed to be read from both 1st and 2nd copies  .
\*---------------------------------------------------------------------------*/
{
	int            ret, errors_count = 0, errors_compare_fix = 0, n_to_read_together = 8, j;
	XSECTOR  i;
	XDEBUG_DEFINE_FUNC(FatCheckAndFix1);

	/* In case we have less then 8 sectors to read, read what we have.*/
	if (rangeEnd-rangeStart < 8){
		n_to_read_together = (int)(rangeEnd-rangeStart);
	} else {
		/* If we have more then 8 sectors, it should be multiple of 8  (FatCheckAndFix ensure this)  */
		/* (rangeEnd-rangeStart)%8 -->changed to mask because you cannot divide 64 bits in the kernel */
		assert(((rangeEnd-rangeStart)&7)==0);
	}

	for(i = rangeStart; i < rangeEnd; i+=n_to_read_together){
		if(XtvfsTimeIsOver(LPART_TO_PPART_NUMBER(plpart))){
			XDEBUG_ERROR_0(0u, " FatCheckAndFix1: timed out ");
			break;
		}
		ret = fat_read_ex(plpart, i + plpart->fatblock, buf1, n_to_read_together); 
		if(ret){
			/* FAT read succeeded, i.e either read from the 1st FAT or read from the 2nd FAT and already
			    tried to fix the 1st FAT. Now compare with 2nd FAT and fix is required  */
			ret = CompareAndFix2ndCopy(plpart, i + plpart->fatblock, buf1, buf2, n_to_read_together);
			if(!ret){
				/* Compare and fix 2nd copy failed 
				    Here we don't need to call CompareAndFix2ndCopy for 1 sector in a loop, since CompareAndFix2ndCopy already override the 2nd FAT
				*/
				XDEBUG_ERROR_4(0u, " FatCheckAndFix1: CompareAndFix2ndCopy failed, Physical partition number = %d,Logical Partition type = %s , sector = ["XSECTOR_FORMAT_STRING"," XSECTOR_FORMAT_STRING"]",
					LPART_TO_PPART_NUMBER(plpart),GetPartitionString(LPART_TYPE(plpart)), i, i+n_to_read_together);
				/* Here we count one error per compare failure of 8 sectors*/
				errors_compare_fix++;
			}
		}
		else{
			/* try to read one sector by one */
			if (!plpart->phpart->isFourKLayout) {
				for (j=0; j<n_to_read_together; j++) {
					ret = fat_read_ex(plpart, i + plpart->fatblock + j, buf1, 1);
					if (ret) { 
						ret = CompareAndFix2ndCopy(plpart, (i + plpart->fatblock + j), buf1, buf2, 1);
						if(!ret){
							/* Compare and fix 2nd copy failed */
							XDEBUG_ERROR_3(0u, " FatCheckAndFix1: CompareAndFix2ndCopy failed, Physical partition number = %d,Logical Partition type = %s , sector=" XSECTOR_FORMAT_STRING,
								LPART_TO_PPART_NUMBER(plpart),GetPartitionString(LPART_TYPE(plpart)), i+j);
							errors_compare_fix++;
						}
					} else {
						/* Read from both FATs failed */
						XDEBUG_ERROR_3(0u, " FatCheckAndFix1: fat_read failed, Physical partition number = %d,Logical Partition type = %s, sector = " XSECTOR_FORMAT_STRING,
							LPART_TO_PPART_NUMBER(plpart),GetPartitionString(LPART_TYPE(plpart)), i+j);
						errors_count++ ;
					}
				}
			} else {
				/* Read from both FATs failed */
				XDEBUG_ERROR_4(0u, " FatCheckAndFix1: fat_read failed, Physical partition number = %d,Logical Partition type = %s, sector = [" XSECTOR_FORMAT_STRING"," XSECTOR_FORMAT_STRING "]",
					LPART_TO_PPART_NUMBER(plpart),GetPartitionString(LPART_TYPE(plpart)), i, i+n_to_read_together);
				/* Here we count one error per read failure of 8 sectors*/
				errors_count++ ;
			}
		}

	}

	if ( errors_count || errors_compare_fix ) {
		XDEBUG_ERROR_4(0u, " FatCheckAndFix1: Physical partition number = %d,Logical Partition type = %s ,errors_count = %d, errors_compare_fix = %d ", 
			LPART_TO_PPART_NUMBER(plpart),GetPartitionString(LPART_TYPE(plpart)),errors_count, errors_compare_fix);
	}
	return errors_count;
}

/*---------------------------------------------------------------------------*/
XTVFSSTATUS FatCheckAndFix(LPARTITION *plpart, FATBADSECTORINFO  *pBSfinfo)
/*!<
  \Description: Check and fix FAT sectors.
	Uses halves of FAT cache as 2 buffers: for 1st and 2nd copies.
	If 1st copy read OK, but 2nd is not, or not equal to the 1st, overwrite it with 1st.
	If not succeeded, read, check and fix 8 sectors a time, using FatCheckAndFix1
	In case of timeout during the check, stop the check and exit with error.

  \Parameters: 
      \- plpart     :in, pointer to logical partition 
  \Returns:
		XTVFS_SUCCEED			on success,
		XTVFS_E_HARDWARE,		if failed to recover any error.
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(FatCheckAndFix) /* automatically added */ 
	byte			*buf, *buf1;	/* buffers for 1st and 2nd copies */
	struct fatswap* fat_swap_structure = plpart->fat_swap_structure;
	int				ret, ret2;
	int			    errors_count = 0, errors_count2 = 0, common_errors_count = 0;
	int		    	n;
	int				m,				/* range size */
					buf_size;
	XULONG			buf_size_bytes ;
	int		    	end = (int)((plpart->maxfindex + 127) / 128); /* FAT size in sectors */
	int             maxFatReadRetriesOrig;
	int				b_timeout = 0;							/* 1 if timed out */
    int             ppartno = LPART_TO_PPART_NUMBER(plpart); 
	char            *lpart_type_str= GetPartitionString(LPART_TYPE(plpart));
	
#if 1				/* use only FAT cache for current partition */
	buf_size		= fat_swap_structure->n_blocks_total / 2;
	buf_size_bytes	= ((XULONG)buf_size) * GET_LPART_BYTESPSECTOR(plpart);
	buf				= (byte *)fat_swap_structure->data_array;
#else				/* use the whole FAT pool */
	buf				= GetFatPpartPool(ppartno);
	buf_size_bytes	= FAT_POOL_SIZE / 2;
	buf_size		= buf_size_bytes / GET_LPART_BYTESPSECTOR(plpart);
#endif
	buf1			= buf + buf_size_bytes;
	
	ARGSUSED_PVOID((PFVOID)lpart_type_str) ; 
	/* Make sure the 2nd FAT is used */
	maxFatReadRetriesOrig = GetFatReadMaxRetries(); /* Store to restore at the end */
	/*FAT32 don't need retries*/
	if(!XtvfsIsFat32Ppart(ppartno)){
		SetFatReadMaxRetries(1);
	}

	for(n = 0; n < end; n += m) {  /* Loop on FAT sectors */
		b_timeout = XtvfsTimeIsOver(LPART_TO_PPART_NUMBER(plpart));
		if(b_timeout){
			XDEBUG_ERROR_0(0u,"SZ@NDS FatCheckAndFix: timed out !!!!!");
			break;
		}
		ret = 0;
		/* Take minimum between num of sectors left to check in FAT and buffer size */
		/* the size of FAT will always be less than int so we can cast explicitly*/
		m = (int)(end - n);
		if(m > buf_size) {
			m = buf_size;
		}
		/* Because of H/W limitation in some of the platforms, a maximum of 64 sectors will be used
		    in one I/O command */
		if(m > MAX_IO_SIZE) {
			m = MAX_IO_SIZE;
		}
		/* Aligned m for 4k*/
		if (m > 8) {
			m = (m/8)*8;			
		} /* Else, read what left (less then or equal to 8 sectors)*/
		/* read 1st copy */
		ret = devio_read(ppartno, n + plpart->fatblock, buf, (word)m, FALSE);
		/* read 2nd copy */
		ret2 = devio_read(ppartno, n + plpart->fatblock + plpart->secpfat, buf1, (word)m, FALSE);

		if(ret){
			/* Read chunk from first copy succeeded */
			if(ret2){
				/* Both copies were read sucessfully. Compare them */
				ret2 = !memcmp(buf, buf1, m * 512);
				if (ret2){ /* copies are equal */
					continue;
				}
				XDEBUG_ERROR_2(0u,"copies not equal, copy from 1st copy, Physical partition number = %d, Logical Partition type = %s",
					ppartno,lpart_type_str);
				/* Update comparison error counter.  Count errors per buffer coparison!! */
				pBSfinfo->fat1_errors += 1;
			}
			else {
				/* First copy OK. Second copy read failed, */
				pBSfinfo->fat2_actual_errors += report_fat_errors(ppartno, n + plpart->fatblock + plpart->secpfat,(char *) buf1, m);
			}
			XDEBUG_ERROR_2(0u,"2nd copy multiple devio_read failed or it isn't equal to the 1st, copy from 1st copy, Physical partition number = %d,Logical Partition type = %s",
				ppartno,lpart_type_str);
			ret = devio_write(ppartno, n + plpart->fatblock + plpart->secpfat, buf, (word)m, FALSE);
			if (!ret) {
				/* Failed to write to 2nd FAT copy */
				XDEBUG_ERROR_3(0u,"multiple devio_write to 2nd copy failed, Try to write partial. Physical partition number = %d,Logical Partition type = %s, m = %d",
                     ppartno,lpart_type_str, m);
				errors_count2 += TryToWrite(plpart, (n + plpart->secpfat), buf, m);
			} 
			/* 1st copy OK, so continue check next sectors. */
			continue;
		}
		else {	
			/* First copy read failed, */
			pBSfinfo->fat1_actual_errors += report_fat_errors(ppartno, n + plpart->fatblock,(char *) buf, m);
			if(ret2){
				
				XDEBUG_ERROR_2(0u,"1st copy multiple devio_read failed. copy from 2nd copy, Physical partition number = %d,Logical Partition type = %s ",
							ppartno,lpart_type_str);
				/* 2nd copy read succeded try write from second to the first */
				ret = devio_write(ppartno, n + plpart->fatblock, buf1, (word)m, FALSE); /* copy 2nd to 1st */
				if (ret) {
					/* 1st copy written OK, so continue check next sectors. */
					continue;
				}
				/* write from 2nd copy to the 1st failed, some sectors of the 1st copy are BAD and impossible to fix.
				Try to write as much as possible */
				XDEBUG_ERROR_3(0u,"multiple devio_write from 2nd copy to 1st failed, 1st copy might be BAD and impossible to fix, but try sector - sector. Physical partition number = %d,Logical Partition type = %s, m = %d",
					ppartno,lpart_type_str, m);
				errors_count += TryToWrite(plpart, n, buf1, m); /* copy 2nd to 1st */
				continue;
			}
			else {
				/*2nd copy failed, as well as first copy */
				pBSfinfo->fat2_actual_errors += report_fat_errors(ppartno, n + plpart->fatblock + plpart->secpfat,(char *) buf1, m);
			}
		}
		/* If got to here, it means that both copies multiple read failed. Fix erroneus regions with FatCheckAndFix1 */
		XDEBUG_ERROR_3(0u,"SZ@NDS FatCheckAndFix: both copies multiple read fail, try 1...1, Physical partition number = %d,Logical Partition type = %s, m = %d !!!!!",
			ppartno,lpart_type_str,m);
		common_errors_count += FatCheckAndFix1(plpart, n, (n + m), buf, buf1);
	} /* for */
	
	  /* For the case FatCheckAndFix1 exit on timeout on the last chunk, we refresh the timeout expired indication 
	    also here */  
	b_timeout = XtvfsTimeIsOver(LPART_TO_PPART_NUMBER(plpart));
	if(b_timeout){
		XDEBUG_ERROR_0(0u,"SZ@NDS FatCheckAndFix: timed out !!!!!");
	}

	if (errors_count) {
		XDEBUG_WARNING_3(0u,"SZ@NDS FatCheckAndFix:Physical partition number = %d,Logical Partition type = %s, %d not fixed FAT1 sectors!!!",ppartno,lpart_type_str,errors_count);
	}
	if (errors_count2) {
		XDEBUG_WARNING_3(0u,"SZ@NDS FatCheckAndFix:Physical partition number = %d,Logical Partition type = %s, %d not fixed FAT2 sectors!!!",ppartno,lpart_type_str,errors_count2);
	}
	if (common_errors_count) {
		XDEBUG_ERROR_3(0u,"SZ@NDS FatCheckAndFix:Physical partition number = %d,Logical Partition type = %s, %d errors in both copies (cannot recover)!!!!!",LPART_TO_PPART_NUMBER(plpart),lpart_type_str,common_errors_count);
		pBSfinfo->fat2_errors += common_errors_count;  /* Used to count FAT copies cross errors here. Count errors per buffer not per sector */
	}
	/*FAT32 don't need retries*/
	if(!XtvfsIsFat32Ppart(ppartno)){
		/* Restore */
		SetFatReadMaxRetries(maxFatReadRetriesOrig);
	}
	if(common_errors_count || b_timeout){
		return XTVFS_E_HARDWARE;
	}
	return XTVFS_SUCCEED;
}


/*---------------------------------------------------------------------------*/
static int TryToWrite(LPARTITION *plpart, XSECTOR blockno, unsigned char * buf, int n_to_write)
/*!<
  \Description: try to write n_to_write sectors from buffer buf, starting from FAT sector number blockno

  \Parameters:
      \- plpart     :in: pointer to logical partition
      \- blockno    :in: starting FAT sector number (relative to FAT start)
      \- buf        :in: buffer to write from
      \- n_to_write :in: count of sectors to write
  \Returns: count of sectors, which failed to be written
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(TryToWrite) /* automatically added */ 
	unsigned char	*pbuf= buf;
	int				ret;
	unsigned int	err_count = 0, n_to_write_together = 8;
	XSECTOR			i, j;
	XSECTOR start 	= blockno + plpart->fatblock;
	XSECTOR	end   	= start + n_to_write;

	if ((unsigned int)n_to_write < n_to_write_together){
		/* We have less then 8 sectors to write. write what we have */
		n_to_write_together = (unsigned int)n_to_write;
	}
	for(i = start ; i < end; i+=n_to_write_together){
		ret = devio_write(LPART_TO_PPART_NUMBER(plpart), i , pbuf, n_to_write_together, FALSE); /* copy 2nd to 1st */
		if(!ret) {
			/* Try to write it sector by sector */
			if (!plpart->phpart->isFourKLayout) {
				for (j=0; j<n_to_write_together; j++) {
					ret = devio_write(LPART_TO_PPART_NUMBER(plpart), i+j , pbuf, 1, FALSE); /* copy 2nd to 1st */
					pbuf += GET_LPART_BYTESPSECTOR(plpart);
					if (!ret) {
						XDEBUG_ERROR_3(0u,"devio_write for 1 sector (block) failed, Physical partition number = %d,Logical Partition type = %s, blockno = " XSECTOR_FORMAT_STRING,
							LPART_TO_PPART_NUMBER(plpart),GetPartitionString(LPART_TYPE(plpart)), i+j);
						err_count++;
					}
				}
				continue;
			} else {
				XDEBUG_ERROR_5(0u,"devio_write for %d sectors (blocks) failed, Physical partition number = %d,Logical Partition type = %s, blockno = "XSECTOR_FORMAT_STRING "," XSECTOR_FORMAT_STRING "]",
					n_to_write_together, LPART_TO_PPART_NUMBER(plpart),GetPartitionString(LPART_TYPE(plpart)), i, i+8);
				err_count++;
			}
		}
		pbuf += GET_LPART_BYTESPSECTOR(plpart)*n_to_write_together;
	}
	return err_count;
}


#ifdef DEBUG
XTVFSSTATUS ClusterCheck(
	LPARTITION*		plpart,
	CLUSTERTYPE clno,
	int			b_free,		/* 1 - check cluster to be free, 0 - terminal */
	int			context
)
{
	XDEBUG_DEFINE_FUNC(ClusterCheck)
	CLUSTERTYPE val;
	int b_ok;
	char* reason[2] = {"to append to non-terminal", "overwrite non-free"};
	if (!pc_faxx(plpart, clno, &val )) {
		XDEBUG_WARNING_0(0u," !!! ClusterCheck: pc_pfaxx failed !!!");
		SetContextErr(context, XTVFS_ERROR);
		return XTVFS_ERROR;
	}
	b_ok = b_free ? IsFree(val) : (val == 0x0ffffffful);
	if(!b_ok) {
		XDEBUG_ERROR_3(0u,"SZ@NDS !!!!! ClusterCheck: Traying %s FAT entry clno = %lu, val = %lu!!!",
					reason[b_free], clno, val);
/*			val/=0;   make exception*/
		ASSERT_OR_PRINT_NO_DISK(0); 
		SetContextErr(context, XTVFS_ERROR);
		return XTVFS_ERROR;
	}
	return XTVFS_SUCCEED;
}
#endif

