/*TestXtvfs.h*/
#ifdef XTVFS_UNIT
#include "CUnit.h"
#define ASSERT_DEFINED
#undef assert
#define assert CU_ASSERT_FATAL
#endif

#include "xtvfstest.h"
#include "xtvfs_xdebug.h"
#include "xtvdisk.h"

#undef XDEBUG_ASSERT 
#define XDEBUG_ASSERT CU_ASSERT_FATAL

#define CHECK( name ) \
	if(XTVFS_SUCCEED == stat) \
		XDEBUG_ERR2_1("XTVFS_TestApp : +++ %s suceeded \n", #name); \
	else { \
		XDEBUG_ERR2_1(" \nXTVFS_TestApp : --- %s failed !!! \n", #name); \
		return 0;}

/* only required for Fusion where cunit log and XTVFS log are separate */
#ifdef FUSION 
	#define PRINT_XTVFS(string) printStringInXTVFS(string)
#else
	#define PRINT_XTVFS(string) 	
#endif

#define XTVFS_CU_ASSERT(exp, error) if (!(exp)) { printf("%s\n",error); }; CU_ASSERT(exp);

/**************************************************/

typedef struct extent          /* One Extent element definition */
{
	CLUSTERTYPE cl_offset;	            /* Offset in file in clusters (assuming all file  blocks are contiguous ) */
	CLUSTERTYPE cl_start;	            /* the start cluster of extent */
}
EXTENT;


#define EXTENT_SIZE			sizeof(EXTENT)
#define MAX_CLUSTER_SIZE	(64 * 512)
#define	MAX_EXTENTS_COUNT	(MAX_CLUSTER_SIZE / EXTENT_SIZE)

/**************************************************/

#define MAX_LEN 256




