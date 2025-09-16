/*****************************************************************************\
   Copyright (c) Cisco Systems, Inc. 2013-
  P R O P R I E T A R Y & C O N F I D E N T I A L
  The copyright of this code and related documentation together with
  any other associated intellectual property rights are vested in
  Cisco and may not be used except in accordance with the terms
  of the licence that you have entered into with Cisco.
  Use of this material without an express licence from Cisco
  shall be an infringement of copyright and any other intellectual
  property rights that may be incorporated with this material.
  ===========================================================================
  File Name: init_fill3Tdisk.c
  Author:	 Naomi Voss
  Date:		 May 4, 2014
  Module: 	 XTVFS testing
  Description: Use this "init-test" at the begining of a suite of tests.  The routine 
    below is a quick way to make large files, so that the subsequent tests will
    run at addresses above 2 Terabytes.  This "init-test" is suitable for the 
    Fusion environment.  For PC/MOR use init_tests_part3TB_fill().
  
\*****************************************************************************/


/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#ifdef CUNIT_INSTALLED
#include <CUnit/CUnit.h> 
#include <CUnit/Automated.h>
#else
#include "CUnit.h"
#include "Automated.h"
#endif

/* project include files */
#include "xtvfsapi.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
#define CLUSTER_BYTES (512 * 3008)  /* this should be defined somewhere in XTVFS */
#define LBSIZE 512

/*****************************************************************************\
  \Constants
\*****************************************************************************/

/*****************************************************************************\
  \Variables
\*****************************************************************************/
static char s_lbuf[LBSIZE+512];  /* Add 512 so we can adjust buf address to a mult. of 512 */

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
static XTVFSSTATUS allocate_big_file(char * name, long size_cl);

/*****************************************************************************\
  Public Functions bodies 
\*****************************************************************************/
int init_fill3Tdisk(void)
/*!<
  \Description: Allocate and write 3 files that will take up 2,541,158,401,536 
  			bytes on the disk, which is over 2 terabytes (= 2,199,023,255,552)
  \Returns: allways 1
\*---------------------------------------------------------------------------*/
{
	XSTATUS status;

	status = allocate_big_file("BIGFILE1.STR", 550000); /* 550,000*3008*512=847,052,800,000 bytes */
	CU_ASSERT_FATAL(status == XTVFS_SUCCEED);
	status = allocate_big_file("BIGFILE2.STR", 550000); 
	CU_ASSERT_FATAL(status == XTVFS_SUCCEED);
	status = allocate_big_file("BIGFILE3.STR", 550000); 
	CU_ASSERT(status == XTVFS_SUCCEED);
	return 1;
}

/*===========================================================================*/

/*****************************************************************************\
  Private Functions bodies
\*****************************************************************************/
static XTVFSSTATUS allocate_big_file(char * name, long size_cl)
/*!<
  \Description: Allocates a file of size size_cl*3008*512 bytes, 
  				and then writes 512 bytes IN ADDITION to that.
  \Parameters: 
      \- name	 : in : name of the file
      \- size_cl : in : requested size of new file in Clusters (3008*512 bytes)
\Returns: status XTVFS_SUCCEED if ok, other if error
\*---------------------------------------------------------------------------*/
{
	XTVFSSTATUS status, cstat;
	xtvfsFile fhandle;
	XI64 offset, new_ofset;
	XI64 s64, t64;
	int	numbytes;
	long tmp;
	char *abuf;


	CU_ASSERT_FATAL(size_cl > 0);
	status = XTVFS_Open(name, XFS_MODE_RDWR | XFS_MODE_CREATE | XFS_MODE_TRUNCATE | XFS_MODE_VFS, 0, &fhandle);
	CU_ASSERT_FATAL(status == XTVFS_SUCCEED);

	XI64SetLong(&s64, 0, size_cl);  
	XI64SetLong(&t64, 0, CLUSTER_BYTES);
	XI64Mul(&offset, &s64, &t64);
	status = XTVFS_Seek(fhandle, &offset, XFS_SEEK_MODE_SET, &new_ofset);
	CU_ASSERT(status == XTVFS_SUCCEED);
	CU_ASSERT(XI64Equal(&offset, &new_ofset));
	
	tmp = (long)s_lbuf;	
	abuf = s_lbuf + (512-(tmp%512));  /* adjust pointer to a multiple of 512 */
	memset(abuf, 1, LBSIZE);	
	status = XTVFS_WriteEx(fhandle, abuf, LBSIZE, &numbytes);
	CU_ASSERT(numbytes == LBSIZE);
	CU_ASSERT(status == XTVFS_SUCCEED);
	cstat = XTVFS_Close(fhandle); /* close the file even if the write failed */
	CU_ASSERT(cstat == XTVFS_SUCCEED);
	if (status)   /* XTVFS_WriteEx failed */
		return status;
	else
		return cstat;
}

