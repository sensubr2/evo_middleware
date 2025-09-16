/* file: PosixRmDirTest.c
 * module: XTVFS unit testing
 */
#include <stdio.h>
#include <errno.h>
#include <assert.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>
#include <fcntl.h>
#include "TestXtvfs.h"
#ifdef CUNIT_INSTALLED
#include <CUnit/CUnit.h> 
#include <CUnit/Automated.h>
#else
#include "CUnit.h"
#include "Automated.h"
#endif
/**
 @brief  Test the mkdir(), rmdir(), acnd creat() library functions.  For Fusion environment.
 @return  Always 1
 @ingroup General_Tests
*/
int PosixRmDirTest(void)
{
	int res, file;
	char DIR[]="/NDS/DIR";
	char SUBDIR[]="/NDS/DIR/SUBDIR";
	char FILE[]="/NDS/DIR/FILE";

	rmdir(DIR);
	res = mkdir(DIR, 0777);
	CU_ASSERT(0 == res);
	res = mkdir(SUBDIR, 0777);
	CU_ASSERT(0 == res);
	res = rmdir(DIR);
	CU_ASSERT(0 != res);
	res = rmdir(SUBDIR);
	if(res){
		perror(" rmdir(SUBDIR) failed:");
		CU_ASSERT(0 == res);
	}
	file = creat(FILE, 0777);
	CU_ASSERT(-1 != file);
	res = close(file);
	CU_ASSERT(0 == res);
	res = rmdir(DIR);
	CU_ASSERT(0 != res);
	res = unlink(FILE);
	CU_ASSERT(0 == res);
	res = rmdir(DIR);
	if(res){
		perror(" rmdir(DIR) failed:");
		CU_ASSERT(0 == res);
	}
	return 1;
}
