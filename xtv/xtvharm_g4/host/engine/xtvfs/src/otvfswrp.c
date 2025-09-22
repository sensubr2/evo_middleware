/****************************************************************
*
* FILENAME
* otvfswrp.c
*
* PURPOSE
* Provide a wrapper to the XTVFS for OTV file driver.
*
* AUTHOR
* AL
*
* DATE
* 04/09/00 Incorporate Fixes sent by PACE. SZ
*
  Last changed by $Author: Obental $
  $Modtime: 2/08/05 11:21a $
  $Revision: 1 $
  $History: otvfswrp.c $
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
 * *****************  Version 2  *****************
 * User: Swaksman     Date: 9/30/03    Time: 1:05p
 * Updated in $/XTV/XTVHarmonizer/UserInterface/XtvFsPcLib/XTVFS/src
 * Take out the revision string that cause the library checkin errors.
 * 
 * *****************  Version 1  *****************
 * User: Swaksman     Date: 9/09/02    Time: 3:25p
 * Created in $/XTV/XTVHarmonizer/UserInterface/GUI/MFC/XtvFsPcLib/XTVFS/src
 * 
 * *****************  Version 57  *****************
 * User: Dsalis       Date: 2/19/02    Time: 4:50p
 * Updated in $/NEW/Modules/XTVFS/src
 * Added in support for Metadata returning 64 bit duration in function
 * otv_file_get_duration.  New preprocessor variable META64 is used
 * to indicate that Metadata version uses 64 bit time durations.
 * 
 * *****************  Version 56  *****************
 * User: Szak         Date: 2/07/02    Time: 5:43p
 * Updated in $/XTV/XTV_2_0/Modules/xtvfs/src
 * Make Multi happy with (void)
 * 
 * *****************  Version 55  *****************
 * User: Szak         Date: 12/25/01   Time: 7:23p
 * Updated in $/NEW/Modules/XTVFS/src
 * 
 * *****************  Version 54  *****************
 * User: Szak         Date: 12/06/01   Time: 4:37p
 * Updated in $/XTV/XTV_2_0/Modules/xtvfs/src
 * 
 * *****************  Version 53  *****************
 * User: Szak         Date: 11/28/01   Time: 6:13p
 * Updated in $/XTV/XTV_2_0/Modules/xtvfs/Src
 * 
 * *****************  Version 52  *****************
 * User: Szak         Date: 11/28/01   Time: 2:37p
 * Updated in $/XTV/XTV_2_0/Modules/XTVFS/Src
 * 
 * *****************  Version 51  *****************
 * User: Szak         Date: 11/28/01   Time: 8:28a
 * Updated in $/XTV/XTV_2_0/Modules/xtvfs/Src
 * 
 * *****************  Version 50  *****************
 * User: Szak         Date: 11/27/01   Time: 12:44p
 * Updated in $/XTV/XTV_2_0/Modules/XTVFS/Src
 * 
 * *****************  Version 48  *****************
 * User: Szak         Date: 11/19/01   Time: 4:49p
 * Updated in $/XTV/XTV_0_5/Modules/XTVFS/Common/Src
 * 
 * *****************  Version 47  *****************
 * User: Szak         Date: 10/30/01   Time: 4:07p
 * Updated in $/XTV/XTV_0_5/Modules/XTVFS/Common/Src
 * 
 * *****************  Version 46  *****************
 * User: Szak         Date: 10/30/01   Time: 3:40p
 * Updated in $/XTV/XTV_0_5/Modules/XTVFS/Common/Src
 * Use Eric's include files
 * 
 * *****************  Version 45  *****************
 * User: Szak         Date: 10/29/01   Time: 2:50p
 * Updated in $/XTV/XTV_0_5/Modules/XTVFS/Common/Src
 * 
 * *****************  Version 44  *****************
 * User: Szak         Date: 10/25/01   Time: 6:03p
 * Updated in $/XTV/XTV_0_5/Modules/XTVFS/Common/Src
 * 
 * *****************  Version 43  *****************
 * User: Szak         Date: 10/18/01   Time: 11:20a
 * Updated in $/XTV/XTV_0_5/Modules/XTVFS/PC/SRC
 * Platform independent
 * 
 * *****************  Version 42  *****************
 * User: Szak         Date: 7/15/01    Time: 10:11a
 * Updated in $/XTV/XTV_0_5/Modules/XTVFS/NEC/SRC
 * Fix strange hang
 * 
 * *****************  Version 41  *****************
 * User: Szak         Date: 7/05/01    Time: 8:52a
 * Updated in $/XTV/XTV_0_5/Modules/XTVFS/NEC/SRC
 * \n at the debug output line end
 * 
 * *****************  Version 40  *****************
 * User: Szak         Date: 6/28/01    Time: 11:44a
 * Updated in $/XTV/XTV_0_5/Modules/XTVFS/PC/SRC
 * Switch off File name capitalisation
 * 
 * *****************  Version 39  *****************
 * User: Szak         Date: 6/27/01    Time: 3:58p
 * Updated in $/XTV/XTV_0_5/Modules/XTVFS/PC/SRC
 * fix FsOtvEnum to delete directory
 * 
 * *****************  Version 38  *****************
 * User: Szak         Date: 6/27/01    Time: 10:45a
 * Updated in $/XTV/XTV_0_5/Modules/XTVFS/PC/SRC
 * Switch off File name capitalisation
 * 
 * *****************  Version 37  *****************
 * User: Szak         Date: 6/26/01    Time: 7:27p
 * Updated in $/XTV/XTV_0_5/Modules/XTVFS/PC/SRC
 * 
 * *****************  Version 36  *****************
 * User: Szak         Date: 6/24/01    Time: 3:27p
 * Updated in $/XTV/XTV_0_5/Modules/XTVFS/PC/SRC
 * Less wornings
 * 
 * *****************  Version 35  *****************
 * User: Szak         Date: 6/24/01    Time: 9:50a
 * Updated in $/XTV/XTV_0_5/Modules/XTVFS/PC/SRC
 * "Garbage Collection"
 * 
 * *****************  Version 34  *****************
 * User: Szak         Date: 6/20/01    Time: 10:37a
 * Updated in $/XTV/XTV_0_5/Modules/XTVFS/PC/SRC
 * Check OtvFs table consistancy
 * 
 * *****************  Version 33  *****************
 * User: Szak         Date: 6/19/01    Time: 10:48a
 * Updated in $/XTV/XTV_0_5/Modules/XTVFS/PC/SRC
 * dont write table to disk in otv_directory_free_entry
 * 
 * *****************  Version 32  *****************
 * User: Szak         Date: 6/17/01    Time: 3:07p
 * Updated in $/XTV/XTV_0_5/Modules/XTVFS/PC/SRC
 * FIXED BUG err = 0 IN  DelTree
 * 
 * *****************  Version 31  *****************
 * User: Szak         Date: 6/17/01    Time: 10:27a
 * Updated in $/XTV/XTV_0_5/Modules/XTVFS/PC/SRC
 * More debug output
 * 
 * *****************  Version 30  *****************
 * User: Szak         Date: 6/17/01    Time: 9:08a
 * Updated in $/XTV/XTV_0_5/Modules/XTVFS/PC/SRC
 * 0xFF bug
 *
 * *****************  Version 29  *****************
 * User: Szak         Date: 6/15/01    Time: 12:43p
 * Updated in $/XTV/XTV_0_5/Modules/XTVFS/PC/SRC
 *
 * *****************  Version 28  *****************
 * User: Szak         Date: 6/15/01    Time: 9:21a
 * Updated in $/XTV/XTV_0_5/Modules/XTVFS/PC/SRC
 *
 * *****************  Version 27  *****************
 * User: Szak         Date: 6/15/01    Time: 8:39a
 * Updated in $/XTV/XTV_0_5/Modules/XTVFS/PC/SRC
 * Fixed bug in otv_file_get_duration
 *
 * *****************  Version 26  *****************
 * User: Szak         Date: 6/15/01    Time: 8:29a
 * Updated in $/XTV/XTV_0_5/Modules/XTVFS/PC/SRC
 * More debug output
 *
 * *****************  Version 25  *****************
 * User: Szak         Date: 6/12/01    Time: 3:34p
 * Updated in $/XTV/XTV_0_5/Modules/XTVFS/NEC/SRC
 * Mysky752 bug <" OF@NDS XFS_Open faild \ " >> PSC fails whilst empty
 * file opening attempt> fixed
 *
 * *****************  Version 23  *****************
 * User: Ofadida      Date: 5/30/01    Time: 1:29p
 * Updated in $/XTV/XTV_0_5/Modules/xtvfs/Pc/Src
 *
 * *****************  Version 22  *****************
 * User: Ofadida      Date: 5/30/01    Time: 12:31p
 * Updated in $/XTV/XTV_0_5/Experiment/XTVFS/NEC/SRC
 *
 * *****************  Version 20  *****************
 * User: Ofadida      Date: 5/29/01    Time: 1:48p
 * Updated in $/XTV/XTV_0_5/Modules/xtvfs/PC/SRC
 *
 * *****************  Version 19  *****************
 * User: Ofadida      Date: 5/16/01    Time: 7:01p
 * Updated in $/XTV/XTV_0_5/Modules/XTVFS/NEC/SRC
 * implementation was add to otv_file_get_duration
 *
 * *****************  Version 18  *****************
 * User: Szak         Date: 4/30/01    Time: 3:46p
 * Updated in $/XTV/XTV_0_5/Modules/xtvfs/PC/SRC
 * fixed bug in STORAGE_64
 *
 * *****************  Version 17  *****************
 * User: Ofadida      Date: 4/30/01    Time: 3:26p
 * Updated in $/XTV/XTV_0_5/Modules/XTVFS/Pc/Src
 * add 64 bit support for otv_file_sys_info
 *
 * *****************  Version 16  *****************
 * User: Ofadida      Date: 3/16/01    Time: 12:52p
 * Updated in $/XTV/XTV_0_5/Modules/XTVFS/NEC/SRC
 *
 * *****************  Version 15  *****************
 * User: Szak         Date: 3/14/01    Time: 10:56p
 * Updated in $/XTV/XTV_0_5/Modules/XTVFS/Nec/Src
 *
 * *****************  Version 14  *****************
 * User: Szak         Date: 3/13/01    Time: 6:57p
 * Updated in $/XTV/XTV_0_5/Modules/XTVFS/Pc/Src
 *
 * *****************  Version 13  *****************
 * User: Szak         Date: 3/13/01    Time: 5:33p
 * Updated in $/XTV/XTV_0_5/Modules/XTVFS/Pc/Src
 *
 * *****************  Version 12  *****************
 * User: Ofadida      Date: 3/13/01    Time: 2:25p
 * Updated in $/XTV/XTV_0_5/Modules/XTVFS/NEC/SRC
 *
 * *****************  Version 11  *****************
 * User: Szak         Date: 12/18/00   Time: 1:13p
 * Updated in $/Backup/Modules/XTVFSX/NEC/SRC
 * XDBG_Printf
 *
 * *****************  Version 10  *****************
 * User: Szak         Date: 12/11/00   Time: 1:16p
 * Updated in $/Backup/Modules/XTVFSX/PC/SRC
 * Get rid of bbytes..., only XTV standard
 *
 * *****************  Version 9  *****************
 * User: Szak         Date: 12/06/00   Time: 4:21p
 * Updated in $/Backup/Modules/XTVFSX/NEC/SRC
 * get rid of #ifdef
 *
 * *****************  Version 8  *****************
 * User: Szak         Date: 12/05/00   Time: 10:04a
 * Updated in $/Backup/Modules/XTVFSX/PC/SRC
 * Merging from $/Backup/XTVFS/XTVFSX/NecWrap/otvfswrp.c
 *
 * *****************  Version 8  *****************
 * User: Szak         Date: 11/19/00   Time: 2:55p
 * Updated in $/XTV/XTVFS/XTVFSX/NecWrap
 * Clean up non existing errors
 *
 * *****************  Version 7  *****************
 * User: Szak         Date: 11/15/00   Time: 12:00p
 * Updated in $/XTV/XTVFS/XTVFSX/NecWrap
 * Don't make negative filecount
 *
 * *****************  Version 6  *****************
 * User: Szak         Date: 11/09/00   Time: 10:12a
 * Updated in $/XTV/XTVFS/XTVFSX/NecWrap
 * XI64 offsets
 *
 * *****************  Version 5  *****************
 * User: Szak         Date: 10/25/00   Time: 11:34a
 * Updated in $/XTV/XTVFS/CAD1/Devided/NecWrap
 * Fix revision
 *
 * *****************  Version 4  *****************
 * User: Szak         Date: 10/25/00   Time: 8:43a
 * Updated in $/XTV/XTVFS/CAD1/Devided/NecWrap
 * Add What data
* $Log: /XTV/XTVHarmonizer/HarmG4/Host/engine/xtvfs/src/otvfswrp.c $
 * 
 * 1     7/20/05 9:57p Obental
 * copy Host(GUI) files from ClearCase to SourceSafe
 * Version G4 4.0.6
 * Source: 
 * From Stream:       G4env_proj\G4env_proj_Integration
 * base line:             G4env_proj_07_20_2005_G4_406.4626
 * Selector: baseline:G4env_proj_07_20_2005_G4_406.4626@\SkyLA_PVOB
 * 
 * 2     9/30/03 1:05p Swaksman
 * Take out the revision string that cause the library checkin errors.
 * 
 * 1     9/09/02 3:25p Swaksman
 * 
 * 57    2/19/02 4:50p Dsalis
 * Added in support for Metadata returning 64 bit duration in function
 * otv_file_get_duration.  New preprocessor variable META64 is used
 * to indicate that Metadata version uses 64 bit time durations.
 * 
 * 56    2/07/02 5:43p Szak
 * Make Multi happy with (void)
 * 
 * 55    12/25/01 7:23p Szak
 * 
 * 54    12/06/01 4:37p Szak
 * 
 * 53    11/28/01 6:13p Szak
 * 
 * 52    11/28/01 2:37p Szak
 * 
 * 51    11/28/01 8:28a Szak
 * 
 * 50    11/27/01 12:44p Szak
 * 
 * 48    11/19/01 4:49p Szak
 * 
 * 47    10/30/01 4:07p Szak
 * 
 * 46    10/30/01 3:40p Szak
 * Use Eric's include files
 * 
 * 45    10/29/01 2:50p Szak
 * 
 * 44    10/25/01 6:03p Szak
 * 
 * 43    10/18/01 11:20a Szak
 * Platform independent
 * 
 * 42    7/15/01 10:11a Szak
 * Fix strange hang
 * 
 * 41    7/05/01 8:52a Szak
 * \n at the debug output line end
 * 
 * 40    6/28/01 11:44a Szak
 * Switch off File name capitalisation
 * 
 * 39    6/27/01 3:58p Szak
 * fix FsOtvEnum to delete directory
 * 
 * 38    6/27/01 10:45a Szak
 * Switch off File name capitalisation
 * 
 * 37    6/26/01 7:27p Szak
 * 
 * 36    6/24/01 3:27p Szak
 * Less wornings
 * 
 * 35    6/24/01 9:50a Szak
 * "Garbage Collection"
 * 
 * 34    6/20/01 10:37a Szak
 * Check OtvFs table consistancy
 * 
 * 33    6/19/01 10:48a Szak
 * dont write table to disk in otv_directory_free_entry
 * 
 * 32    6/17/01 3:07p Szak
 * FIXED BUG err = 0 IN  DelTree
 * 
 * 31    6/17/01 10:27a Szak
 * More debug output
 * 
 * 30    6/17/01 9:08a Szak
 * 0xFF bug
 *
 * 29    6/15/01 12:43p Szak
 *
 * 28    6/15/01 9:21a Szak
 *
 * 27    6/15/01 8:39a Szak
 * Fixed bug in otv_file_get_duration
 *
 * 26    6/15/01 8:29a Szak
 * More debug output
 *
 * 25    6/12/01 3:34p Szak
 * Mysky752 bug <" OF@NDS XFS_Open faild \ " >> PSC fails whilst empty
 * file opening attempt> fixed
 *
 * 23    5/30/01 1:29p Ofadida
 *
 * 22    5/30/01 12:31p Ofadida
 *
 * 20    5/29/01 1:48p Ofadida
 *
 * 19    5/16/01 7:01p Ofadida
 * implementation was add to otv_file_get_duration
 *
 * 18    4/30/01 3:46p Szak
 * fixed bug in STORAGE_64
 *
 * 17    4/30/01 3:26p Ofadida
 * add 64 bit support for otv_file_sys_info
 *
 * 16    3/16/01 12:52p Ofadida
 *
 * 15    3/14/01 10:56p Szak
 *
 * 14    3/13/01 6:57p Szak
 *
 * 13    3/13/01 5:33p Szak
 *
 * 12    3/13/01 2:25p Ofadida
 *
 * 11    12/18/00 1:13p Szak
 * XDBG_Printf
 *
 * 10    12/11/00 1:16p Szak
 * Get rid of bbytes..., only XTV standard
 *
 * 9     12/06/00 4:21p Szak
 * get rid of #ifdef
 *
 * 8     12/05/00 10:04a Szak
 * Merging from $/Backup/XTVFS/XTVFSX/NecWrap/otvfswrp.c
 *
 * 8     11/19/00 2:55p Szak
 * Clean up non existing errors
 *
 * 7     11/15/00 12:00p Szak
 * Don't make negative filecount
 *
 * 6     11/09/00 10:12a Szak
 * XI64 offsets
 *
 * 5     10/25/00 11:34a Szak
 * Fix revision
 *
 * 4     10/25/00 8:43a Szak
 * Add What data
*  \main\5 9/14/00 5:45 PM grossmap
* defined OTVFSWRP_MULTIPLE locally
*
*  \main\4 9/14/00 5:22 PM grossmap
* NDS/OTV file wrapper with changes from otv plus changes at nec - 14-sept-2000
*
* Revision 1.1  2000/06/08 15:45:37Z  perry_j
* Initial revision
*  \main\5 5/25/00 2:29 PM grossmap
* Post QA C.  fixed some pointers.  added headers.
*
*  \main\4 5/23/00 4:25 PM grossmap
* removed disk format on each initialisation.
*
*  \main\3 5/22/00 9:51 AM grossmap
* Change to order ofotv registration function
*
*  \main\2 5/11/00 1:13 PM grossmap
* Tidy Up. Fixes for handling sub-dirs.
*
*
****************************************************************/
#ifdef META64 
#define VER_VERSION_STR " 64 bit Meta"
#else
#define VER_VERSION_STR " "
#endif
#define BUILD_DATE __DATE__" " __TIME__
static const char *_ver_version_str =
    "@(#)otvfswrp.c: "VER_VERSION_STR" "BUILD_DATE;
/****************************************************************************/

/****************************************************************
Notes :
At this time and until stated otherwise following constraints
will apply (10-MAY-2000):

1.  There can be a maximum of 254 files or directories or mixture
	of both in total.

2.	There can be a maximum of one level of directory off the
	the root. i.e. No directory other than the root can have a
	subdirectory.

3. 	The design is based on the premise that all OTV File System
	library calls are blocking. So, all related calls in this
	module will be run in sequence. If this changes then results
	may become unpredicatable.

****************************************************************/



/****************************************************************/
/*                      INCLUDE FILES                           */
/****************************************************************/
#include <stdio.h>
#include <string.h>
#include "pcdisk.h"
#include "opentvx.h"
#include "compatibilityx.h"
#include "XtvPorting.h"
#include "Meta_def.h"
#include "Meta_srv.h"
#include "fsmap.h"
//#include "rtos.h"
// of
#define BIT_PER_BYTE (8)
#define BYTE_PER_KILO_BYTE (1024)

#define BIT_PER_KILO_BYTE (BIT_PER_BYTE*BYTE_PER_KILO_BYTE)
// of
/* I am not ready to get rid of butes in XTVFSAPI.h yet SZ */
//#define XTVFS_DEFINE_BYTE
#include "xtvfs.h"

//#define ASSERT( a ) assert(a)
#define ASSERT( a ) 
/* Set up filename for ASSERT macro */
#ifdef MMAC_DEBUG_ENABLE
static const char assertFileName[] = __FILE__;
#endif

/****************************************************************/
/*                      MACROS/DEFINES                          */
/****************************************************************/
#define MAX_TABLE_SIZE		1024
#define TABLE_NAME			"OTVERT.MAP"
#define BACKUP_TABLE_NAME 	"OTVERT2.MAP"

#define FS_NAME				"FS_PROTO"
#define DISK_NAME			"DISK_0"

#define AVAILABLE_NODE		0xffff

/* disk sector size */
#define DISK_SECTOR_SIZE	(512)
#define OTVFSWRP_MULTIPLE
/****************************************************************/
/*                      MODULE CONFIGURATION                    */
/****************************************************************/

#define OTVFSWRP_MULTIPLE
/****************************************************************/
/*                          LOCAL TYPES                         */
/****************************************************************/
/* the basic table unit */
typedef struct _tag_MMAC_NODE
{
  u_int64_t dataFileSize;
  char    fileName[OTV_MAX_FILE_NAME_LENGTH + 1];
  char    dirName[OTV_MAX_FILE_NAME_LENGTH + 1];
  ot_fnode  parentNode; /* .. */
  ot_fnode  myNode;   /* . should be the same as the index that got here */
  unsigned long     fileType; /* if a file is it : dir/stream/non-stream */
  size_t    fileCount;  /* if dir then this is the number of file in it */
	ot_file_attr attrib;	/* store the otv attribute here for convenience */
  unsigned long     resv;   /* reserved flag for internal use */
}MMAC_NODE;

/****************************************************************/
/*                          VARIABLES                           */
/****************************************************************/

/* semaphore for table protection */
static void * tableSem = (void *)-1;

file_sys otvFileSystem;	/* use dto register functions with otv */
static MMAC_NODE nodeTable[MAX_TABLE_SIZE]; /* our 'node' list */


/****************************************************************/
/*                      FORWARD DECLARATIONS                    */
/****************************************************************/
//file_sys otvFileSystem; /* use dto register functions with otv */
//static MMAC_NODE nodeTable[MAX_TABLE_SIZE]; /* our 'node' list */


/****************************************************************/
/*                      FORWARD DECLARATIONS                    */
/****************************************************************/
static size_t otv_file_sys_info(ot_fnode file,
							   	enum file_sys_info code,
			 				   	size_t length,
			 				   	void *buffer);

static int otv_file_set_data_length(ot_fnode address, u_int64_t* data_length);
static ot_fnode otv_directory_get_parent(ot_fnode dir_node);
static size_t otv_directory_get_size(ot_fnode dir_node);
static ssize_t otv_directory_alloc_entry(ot_fnode dir_node);
static size_t otv_directory_free_entry(ot_fnode dir_node,
										size_t entry_number);

static ot_fnode otv_directory_read_entry(ot_fnode dir_node,
									     size_t entry_number,
								         charF name);

static int otv_directory_write_entry(ot_fnode dir_node,
									 size_t entry_number,
								  	 charF name,
								  	 ot_fnode file_node);

static ot_fnode otv_file_alloc_attr(ot_fnode relative);
static void	otv_file_free_attr(ot_fnode file_node);
static int otv_file_read_attr(ot_fnode file_node,
							  ot_file_attr *attr);

static int otv_file_write_attr(ot_fnode file_node,
							   ot_file_attr *attr);

static int otv_file_get_data_length(ot_fnode address,
									u_int64_t *data_length);
static size_t otv_file_read_data(ot_fnode address,
								 u_int64_t *offset,
								 size_t	length,
								 voidF buffer);

static size_t otv_file_write_data(ot_fnode address,
								  u_int64_t *offset,
								  size_t length,
								  voidF buffer);

static void	otv_file_sync_data(ot_fnode address);
static int otv_file_sys_garbage_collect(void *private_data,
									    int	level);

static int otv_file_get_duration(ot_fnode address);


static long GetTableEntry(ot_fnode fnode, MMAC_NODE *node);
static long AllocateFileEntry(ot_fnode parent, ssize_t *slot);
static void WriteTableToDisk(void);
static void FileNameToUpper(char *);
static void UintToAscii(unsigned num, char *buff);
static unsigned long DelTree(ot_fnode dir_node);
static long find_dir_entry (ot_fnode dir_node,
                           size_t   entry_number);

static int file_sys_id;

/****************************************************************/
/*                          FUNCTIONS                           */
/****************************************************************/
static void OtvFsDump(void)
{
	int i, j;
	XDBG_Printf(" \n   i  |parent|  type  | attr | dir \\ name "); 
	for(i = 2; i < MAX_TABLE_SIZE; i++){
		if(nodeTable[i].fileType==AVAILABLE_NODE)
			continue;
		j = NODE(nodeTable[i].parentNode);
		XDBG_Printf(" \n %4d | %4d | 0x%4x | 0x%x |", 
			i, j, nodeTable[i].fileType, nodeTable[i].attrib);  
		if(j >= MAX_TABLE_SIZE){
			XDBG_Printf(" %s ", nodeTable[i].fileName); 
			XDBG_Printf(" Wrong parent node !!!");
			continue;
		}
		XDBG_Printf(" %s \\ %s | %d ", nodeTable[j].dirName, nodeTable[i].fileName); 
	}
	XDBG_Printf(" \n "); 
}

/* 
	Checks existent of OTV files on disk, if not - delete it from OTV table
	Return: 1 - OK
			0 - Table was changed
*/
static int OtvFsCheck(void)
{
	int				i, j;
	char			path[30];
	XTVFSSTATUS		stat;
	XTVFSFileStatus info;
	int				res = 1;

	for(i = 0; i < MAX_TABLE_SIZE; i++){
		if(nodeTable[i].fileType==AVAILABLE_NODE)
			continue;
		j = NODE(nodeTable[i].parentNode);
		if(j >= MAX_TABLE_SIZE){
			XDBG_Printf(" %s ", nodeTable[i].fileName); 
			XDBG_Printf(" !!!Wrong parent node - deleted!!!");
			nodeTable[i].fileType=AVAILABLE_NODE;
			continue;
		}
		strcpy(path,nodeTable[j].dirName);
		strcat(path,"\\");
		strcat(path,nodeTable[i].fileName);
		stat = XTVFS_stat(path, &info);
		if(stat){
			XDBG_Printf("\n ZS@NDS:  i   |parent|  type  | attr | dir \\ name"); 
			XDBG_Printf("\n ZS@NDS: %4d | %4d | 0x%4x | 0x%x |", 
				i, j, nodeTable[i].fileType, nodeTable[i].attrib);  
			XDBG_Printf(" %s is not on disk, clear from table", path); 
			nodeTable[i].fileType=AVAILABLE_NODE;
			res = 0;
		}
	}
	XDBG_Printf(" \n "); 
	return res;
}
/*
	check that all directories on disk exist in OTV table, 
	delete from disk non-existent in table
	(we suggest, that OpenTV is THE ONLY source of directories on disk)
*/	

static int FsOtvEnum(char *path,xtvfsStatusObject *pstat)
{
	int	i;

	for(i = 2; i < MAX_TABLE_SIZE; i++){
		if(nodeTable[i].fileType==AVAILABLE_NODE)
			continue;
		if(!strcmp(pstat->lfname, nodeTable[i].fileName))
			return XTVFS_SUCCEED;				/* found */
	}
	XDBG_Printf("\n SZ@NDS: %s is not in table, clear from disk", path); 
	pc_deltree(path);
	return XTVFS_SUCCEED;
}

static int FsOtvCheck(void)
{
	int				res = 1;

	XTVFS_Enumerate("\\", XTVFS_MATCH_DIR, "*",0,FsOtvEnum);
	XDBG_Printf(" \n "); 


	return res;
}

unsigned long OtvWrapSemInit(void)
{
	unsigned long stat;
	if(tableSem != (void *)-1)
		return 0;
	stat = NDS_OS_CreateSemaphore(&tableSem,1);
	if(stat != NDS_OS_STATUS_OK){
		/* can't create semaphore - so no point in continuing */
		#ifdef DEBUG
		XDBG_Printf(" SZ@NDS  OtvWrapSemInit failed  - can't create semaphore\n");
		#endif
	}
	return stat;
}

/*****************************************************************
*
* Function Name : InitialiseFsMap
*
*
* Inputs : file_id  - File identifiyer
*
*
* Outputs :	none
*
*
* Return Codes : 0 success
*				 -1 error
*
*
* Description : Initialises internal structures, creates and initialise
*				table and disk backup of table.
*
*
*****************************************************************/
int InitialiseFsMap(int file_id)
{
	long err = 0;
	XTVFSSTATUS mmac_err;
	xtvfsFile id;
	unsigned long length,writtenlength,readlength;
	/*  XTVFSSpaceInfo diskInfo; */
	int i;
	int b_write_table = 0;

	#ifdef DEBUG
	XDBG_Printf(" OF@NDS  InitialiseFsMap START \n");
	#endif
#if 0
	/* create the table protection semaphore */
	int stat;
	stat = NDS_OS_CreateSemaphore(&tableSem,1);
	if(stat != NDS_OS_STATUS_OK){
		/* can't create semaphore - so no point in continuing */
		#ifdef DEBUG
		XDBG_Printf(" OF@NDS  InitialiseFsMap failed  - can't create semaphore\n");
		#endif
		err = -1;
	}else
#endif
	{
		/* does the disk file for the table exist */
		NDS_OS_RequestSemaphore(tableSem);    /* lock it */
		/*-----------------9/4/00 11:05AM-------------------
		* Save file_id        SZ
		* --------------------------------------------------*/
		file_sys_id = file_id;

		mmac_err = XFS_Open(TABLE_NAME,XFS_MODE_READ | XFS_MODE_RDWR,0,&id);
		if(mmac_err != XTVFS_SUCCEED){
			/* failed to open so create a default one and write it to disk */
			mmac_err = XFS_Open(TABLE_NAME,XFS_MODE_WRITE | XFS_MODE_CREATE | XFS_MODE_RDWR,0,&id);
			if(mmac_err != XTVFS_SUCCEED){
				/* can't create either */
				#ifdef DEBUG
				XDBG_Printf(" OF@NDS  InitialiseFsMap failed - failed to open/create table\n");
				#endif
				err = -1;
			}else{
				/* created ok, so initialise a table and write to disk file */
				b_write_table = 1;
				/* zap the whole table */
				memset(nodeTable,0,sizeof(nodeTable));

				/* since it has just been created for the first time make */
				/* the first entry a directory, as our attach point */
				/* Actually, mount point is entry [1], but set up [0] just in case */
				nodeTable[0].attrib.permissions = DIRECTORY_FLAG;
				nodeTable[0].fileType = DIRECTORY_FLAG;
				nodeTable[1].attrib.permissions = DIRECTORY_FLAG;
				nodeTable[1].fileType = DIRECTORY_FLAG;

				MAKE_FILE_NODE(nodeTable[0].parentNode,file_sys_id,0);
				MAKE_FILE_NODE(nodeTable[1].parentNode,file_sys_id,1); /* parent of root points to self */

				/* mark all entries as available & clear dir names & file names */
				for (i=2; i<MAX_TABLE_SIZE;i++){
					nodeTable[i].fileType = AVAILABLE_NODE;
					memset(nodeTable[i].dirName,0,sizeof(nodeTable[i].dirName));
					memset(nodeTable[i].fileName,0,sizeof(nodeTable[i].fileName));
				}
			}
		}else{
			/* open ok so read it in to the table */
			length = sizeof(nodeTable);
			readlength = XTVFS_Read(id,(char*)nodeTable,length);
			if((readlength != sizeof(nodeTable))){
				/* something went wrong */
				/* at some future point we should maybe attempt to read the backup */
				/* if that is available. Also, perhaps look at which one to read */
				/* based on a checksum ? */
				/* Also, need a method of reporting if cannot read the table at all */
				#ifdef DEBUG
				XDBG_Printf(" OF@NDS  InitialiseFsMap failed \n");
				#endif
				err = -1;
			}
			OtvFsDump();
			b_write_table = !OtvFsCheck();
			FsOtvCheck();
			OtvFsDump();
		}
		if(b_write_table){
			length = sizeof(nodeTable);
			writtenlength = XTVFS_Write(id,(char*)nodeTable,length,(XTVFS_Trans)0);

			if(writtenlength!=length){
				/* something went wrong writing the file */
				#ifdef DEBUG
				XDBG_Printf(" OF@NDS  InitialiseFsMap failed - failed to write table\n");
				#endif
				err = -1;
			}
		}
		XTVFS_Close(id);
		/* release the semaphore */
		NDS_OS_ReleaseSemaphore(tableSem);
	}
	return err;
}


/*****************************************************************
*
* Function Name   ert_fs_map_init
*
*
* Inputs :
*			none
*
*
* Outputs :
*			none
*
* Return Codes :
*
*			none
*
*
*
* Description : Fills in the function table so it is ready to be
*				registered with otv.
*
*****************************************************************/
#ifdef OTVFSWRP_MULTIPLE
int ert_fs_map_init(char* pathname)
{
#else
int ert_fs_map_init(void)
{
	char* pathname = NULL;
#endif	/* OTVFSWRP_MULTIPLE */
  ot_fnode root_fnode;
	ot_file_attr *root_attr;
	int ret = 0;

	otvFileSystem.file_sys_info			 = otv_file_sys_info;
	otvFileSystem.directory_get_parent	 = otv_directory_get_parent;
	otvFileSystem.directory_get_size		 = otv_directory_get_size;
	otvFileSystem.directory_alloc_entry	 = otv_directory_alloc_entry;
	otvFileSystem.directory_free_entry	 = otv_directory_free_entry;
	otvFileSystem.directory_read_entry	 = otv_directory_read_entry;
	otvFileSystem.directory_write_entry	 = otv_directory_write_entry;
	otvFileSystem.file_alloc_attr			 = otv_file_alloc_attr;
	otvFileSystem.file_free_attr			 = otv_file_free_attr;
	otvFileSystem.file_read_attr			 = otv_file_read_attr;
	otvFileSystem.file_write_attr			 = otv_file_write_attr;
	otvFileSystem.file_get_data_length	 = otv_file_get_data_length;
	otvFileSystem.file_set_data_length	 = otv_file_set_data_length;
	otvFileSystem.file_read_data			 = otv_file_read_data;
	otvFileSystem.file_write_data			 = otv_file_write_data;
	otvFileSystem.file_sync_data			 = otv_file_sync_data;
	otvFileSystem.file_sys_garbage_collect = otv_file_sys_garbage_collect;
	otvFileSystem.file_get_duration		 = otv_file_get_duration;

	/* pass null pointer  - conf call with OTV 8may00 */
	otvFileSystem.private_data			 = (void*)NULL;


  MAKE_FILE_NODE( root_fnode, file_sys_id, 1 );


	/* otvFileSystem.mount_point */
	memcpy(&otvFileSystem.mount_point, &root_fnode, sizeof(ot_fnode));

#ifndef OTVFSWRP_MULTIPLE
	/* only one file system to be mounted */
	o_file_sys_init(1);
#endif	/* OTVFSWRP_MULTIPLE */

	/* root node's attributes */
  root_attr = &nodeTable[1].attrib;
	o_file_sys_root_attr_init(root_attr);

	/* mount it */
  ret = o_file_sys_mount(pathname,
               root_fnode,    /* the root file node */
					 &otvFileSystem);	/* pointer to file system function table */
  if(ret != 0)
  {
		/* failed to mount file system  - do what ?
      They proposed:
    1. close file system.
		2. force format
		3. open file system
       I don't like this but don't have better solution
    */
#pragma message("Reformat on mount fail !!!")
	  XTVFS_Format("A:");
		ret = InitialiseFsMap(file_sys_id);
		if(ret == 0 )
		{
			ret = o_file_sys_mount(pathname,
				        	 root_fnode,		/* the root file node */
							 &otvFileSystem);	/* pointer to file system function table */
		}
	}
	return ret;
}

/****************************************************************/
/*                        PRIVATE  FUNCTIONS                    */
/****************************************************************/
/*-----------------6/16/2001 11:07AM----------------
 * find  entry_number  entry in directory dir_node
 * --------------------------------------------------*/
static long find_dir_entry (ot_fnode dir_node,
                           size_t   entry_number)
{
   long dir_index;
   long index;

	/* note entry number is same as fnode in our flat world */
//    dir_index = (NODE(dir_node)) & 0xff;
    dir_index = (NODE(dir_node)) ;
    if(dir_index >= MAX_TABLE_SIZE){
#ifdef DEBUG
        XDBG_Printf(" SZ@NDS  find_dir_entry failed: dir_index = %d >= MAX_TABLE_SIZE\n", dir_index);
#endif
            return 0;
    }

   for (index = 1; index < MAX_TABLE_SIZE; index++)
   {
      if ((index != dir_index)                            &&
          (nodeTable [index].fileType != AVAILABLE_NODE))
      {
         if (nodeTable [index].parentNode == dir_node)
         {
            if (entry_number == 0)
            {
               break;
            }

            entry_number--;
         }
      }
   }

   if (index >= MAX_TABLE_SIZE)
   {
#ifdef DEBUG
        XDBG_Printf(" SZ@NDS  find_dir_entry failed \n");
#endif
      index = 0;
   }

   return (index);
}


/*****************************************************************
*
* Function Name : otv_file_sys_info
*
*
* Inputs :
*			ot_fnode - the file identifier
*			code	 - the action to perform
*			length	 - the maximum amount of data to return
*
* Outputs :
*			buffer	 - the buffer in which to place the returned data
*
*
* Return Codes :
*			size_t   - 0 for error
*					 - !=0 for the size of data returned
*
 * SZ:
 * For  code = FILE_SYSTEM_TOTAL_STORAGE and FILE_SYSTEM_FREE_STORAGE
 * returned data is function return value.
 * buffer will not be changed
 *
* Description : Returns information about the file system based on the
*				code supplied
*
*****************************************************************/
static size_t  otv_file_sys_info( ot_fnode 	file,
							   	  enum 		file_sys_info code,
			 				   	  size_t 	length,
			 				   	  void 		*buffer
			 				    )
{
  unsigned long index;
	MMAC_NODE *node;
  XTVFSSpaceInfo diskInfo;
  long  high;
  unsigned long low;
  long *pLong;
  /*	size_t len;					*/
	size_t amount;

	amount = 0;
	/* this is not used as there is only the one file system at present */
//	index = NODE(file) & 0xff;
	index = NODE(file) ;
    if(index >= MAX_TABLE_SIZE){
#ifdef DEBUG
        XDBG_Printf(" SZ@NDS  otv_file_sys_info warning: index = %d >= MAX_TABLE_SIZE\n", index);
#endif
//            return 0;
    }
  node = &nodeTable[index];


	switch(code)
	{
		case FILE_SYSTEM_NAME:
			if((buffer != NULL) && (length > 0))
			{
				strncpy(buffer,FS_NAME,length);
			}
			break;

		case PHYSICAL_DISK_NAME:
			if((buffer != NULL) && (length > 0))
			{
				strncpy(buffer,DISK_NAME,length);
			}
			break;

		case FILE_SYSTEM_TOTAL_STORAGE:
			XTVFS_DiskFreeSpace("a:", &diskInfo);
			XI64GetLong(&diskInfo.disktotalspace, &high, &low);
			amount = high? 0xFFFFFFFF : low;
			break;
		case FILE_SYSTEM_FREE_STORAGE:
			XTVFS_DiskFreeSpace("a:", &diskInfo);
			XI64GetLong(&diskInfo.diskfreespace, &high, &low);
			amount = high? 0xFFFFFFFF : low;
			break;
		case FILE_SYSTEM_TOTAL_STORAGE_64:
			XTVFS_DiskFreeSpace("a:", &diskInfo);
			XI64GetLong(&diskInfo.disktotalspace, &high, &low);
			pLong=buffer;
			pLong[0]=high;
			pLong[1]=low;

			amount = 1;// Success code
			break;
		case FILE_SYSTEM_FREE_STORAGE_64:
			XTVFS_DiskFreeSpace("a:", &diskInfo);
			XI64GetLong(&diskInfo.diskfreespace, &high, &low);
			pLong=buffer;
			pLong[0]=high;
			pLong[1]=low;
			amount = 1;// Success code
			break;

		case FILE_SYSTEM_MINIMAL_GARBAGE_AMOUNT:
			/* not especially relevant at the moment */
			amount = 0;
			break;

		case FILE_SYSTEM_MAXIMAL_GARBAGE_AMOUNT:
			/* not especially relevant at the moment */
			amount = 0;
			break;

		case FILE_ALLOCATION_MODE:
			break;

		case FILE_MINI_ALLOC_SIZE:
			/* sector size ? */
			/* make a #define later, if it isn't already */
      amount = DISK_SECTOR_SIZE;
			break;

		case DISK_TYPE:
			amount = RAM; /* actually it should be HARD but not yet defined */
			break;

		case DISK_ACCESS_TYPE:
			amount = SECTOR;
			break;

		case DISK_STORAGE_TYPE:
			amount = PERMANENT;
			break;

		case FILE_SYSTEM_TYPE:
			amount = REGULAR_N_STREAM_FILE_SYSTEM;
			break;

		default:
      /* error condition */
#ifdef DEBUG
	    XDBG_Printf(" OF@NDS  otv_file_sys_info failed - returend defualt value\n");
#endif

			memset(buffer, 0, length);
			amount = 0;
      break;
	}

	return amount;
}


/*****************************************************************
*
* Function Name :  otv_file_set_data_length
*
*
* Inputs :
*		 ot_fnode address 		- file ident
*		 u_int64_t* data_length	- pointer to 64 bit storage for length
*
* Outputs :
*		  u_int64_t* data_length	- pointer to 64 bit storage for length
*									  updated by call
*
* Return Codes :
*			   int 0 for success
*				  -1 for error
*
* Description : Extend the length of a file. Note that a value of 0 can
*				be called to delete a file.
*
*****************************************************************/
static int otv_file_set_data_length(ot_fnode address, u_int64_t* data_length)
{
  long index;
	MMAC_NODE *node;
  MMAC_NODE *parentNode;
  XTVFSSpaceInfo diskInfo;
  long err = 0;
  XTVFSSTATUS mmac_err;
	xtvfsFile id;
  char path[240];
  long  high;
  unsigned long low;

//    index = NODE(address) & 0xff;
    index = NODE(address);
     if(index >= MAX_TABLE_SIZE){
#ifdef DEBUG
        XDBG_Printf(" SZ@NDS  otv_file_set_data_length failed: index = %d >= MAX_TABLE_SIZE\n", index);
#endif
            return -1;
    }
  node = &nodeTable[index];

#ifdef DEBUG
	XDBG_Printf("\n SZ@NDS: otv_file_set_data_length" );
	if(node->dirName && node->fileName)
		XDBG_Printf(" %s / %s \n", node->dirName, node->fileName);
#endif

  NDS_OS_RequestSemaphore(tableSem);

	/* make a data_length of zero a special case */
  if((data_length->low == 0) && (data_length->high == 0))
	{
		/* Find parent to get name of subdirectory */
 //       index = (NODE(node->parentNode)) & 0xff;
		index = (NODE(node->parentNode)) ;
        if(index >= MAX_TABLE_SIZE){
    #ifdef DEBUG
            XDBG_Printf(" SZ@NDS  otv_file_set_data_length to 0: failed: index = %d >= MAX_TABLE_SIZE\n", index);
    #endif
                NDS_OS_ReleaseSemaphore(tableSem);
                return -1;
        }
        parentNode = &nodeTable[index];
		/*DIRECTORY ASSUMED ! - but ok since ->DirName=="" if off the root */
		/* get the path for the node */
		strcpy(path,parentNode->dirName);
		strcat(path,"\\");
		strcat(path,node->fileName);

	    mmac_err = XFS_Open(path,XFS_MODE_WR_ONLY | XFS_MODE_TRUNCATE,0,&id);
	    if(mmac_err == XTVFS_SUCCEED)
		{
			/* by closing now we have a file of 0 length. */
			XTVFS_Close(id);
			/* update our record */
			node->dataFileSize.high = 0;
			node->dataFileSize.low  = 0;
		}
		else
		{
#ifdef DEBUG
	    XDBG_Printf(" OF@NDS  otv_file_set_data_length failed - XFS_Open failed\n");
#endif
		}
	}
	else
	{

		/* since otv will only allocate space as required, we can store this */
		/* for later interrogation and rely on the 'real' file system to extend */
		/* the file as necessary when the real write takes place - probably should */
		/* check space on drive first */

    XTVFS_DiskFreeSpace("a:", &diskInfo);
	XI64GetLong(&diskInfo.diskfreespace, &high, &low);
    if((unsigned long)high > data_length->high){/* space available */
      node->dataFileSize.high = data_length->high;
      node->dataFileSize.low  = data_length->low;
			/* don't update the return value as success */
			/* force table update */
      WriteTableToDisk();
	}
    else if((unsigned long)high == data_length->high)
	{
			/* hi word the same so test low word */
		if(low > data_length->low)
		{		/* ok, enough room */
				/* Increment the data not just write */
			node->dataFileSize.high += data_length->high;
			node->dataFileSize.low  += data_length->low;
				/* don't update the return value as success */
				/* force table update */
			WriteTableToDisk();
		}
		else
		{				/* no room */
			err = -1;
#ifdef DEBUG
	    XDBG_Printf(" OF@NDS  otv_file_set_data_length failed - no room 1\n");
#endif
			/* update the return value as fail */
			data_length->high = 0;
			data_length->low = 0;
		}
	}
	else
	{			/* no room */
#ifdef DEBUG
	    XDBG_Printf(" OF@NDS  otv_file_set_data_length failed - no room 2\n");
#endif
		err = -1;
			/* update the return value as fail */
		data_length->high = 0;
		data_length->low = 0;
    }
      /* ffr  08-17-2000  Don't forget to release the semaphore. */
   }

  NDS_OS_ReleaseSemaphore(tableSem);

  return err;
}


/*****************************************************************
*
* Function Name : otv_directory_get_parent
*
*
* Inputs :
*			ot_fnode - the directory identifier for which the parent will
*					   be found
*
* Outputs :
*			none
*
* Return Codes :
*
*			ot_fnode - the parent identifier.
*					   ILLEGAL_NODE if invalid input
*
* Description : : Returns the parent of the input identifier. i.e. returns the
*				otv file node of the parent.
*				Note, this is one of the items maintained in our table.
*
*****************************************************************/
static ot_fnode otv_directory_get_parent(ot_fnode dir_node)
{
	MMAC_NODE node;
  long err;
	ot_fnode parent;

  NDS_OS_RequestSemaphore(tableSem);

	err = GetTableEntry(dir_node, &node);
   /* ffr / Soheyl  08-16-2000  Don't return the same node again */
	if ((err == 0)                     &&
       (dir_node != node.parentNode))
  {
		/* success */
    MAKE_FILE_NODE(parent,file_sys_id,NODE(node.parentNode));
#ifdef DEBUG
	    XDBG_Printf("\n OF@NDS  otv_directory_get_parent succeed:");
		if(node.dirName)
			XDBG_Printf("  %s\n", node.dirName);
#endif
  }
	else
	{
		/* error */
#ifdef DEBUG
	    XDBG_Printf(" OF@NDS  otv_directory_get_parent failed - ILLEGAL_NODE\n");
#endif

    MAKE_FILE_NODE(parent,file_sys_id,ILLEGAL_NODE);
  }

  NDS_OS_ReleaseSemaphore(tableSem);
	return parent;
}



/*****************************************************************
*
* Function Name : otv_directory_get_size
*
*
* Inputs : dir_node - the directory identifier
*
* Outputs :
*		   None
*
* Return Codes :
*				The number of entries in the directory ( >=0 )
*				NOTE : 0 also signifies an error ?
*
* Description : Returns the number of entries in the specified directory
*
*****************************************************************/
static size_t otv_directory_get_size(ot_fnode dir_node)
{
  long err;
	MMAC_NODE node;
	size_t size;

  NDS_OS_RequestSemaphore(tableSem);

	err = GetTableEntry(dir_node, &node);
	if(err == 0)
	{
    size = node.fileCount;
	}
	else
	{
		size = 0;
	}
  NDS_OS_ReleaseSemaphore(tableSem);
#ifdef DEBUG
	    XDBG_Printf("\n OF@NDS  otv_directory_get_size  %d", size);
		if(node.dirName)
	    XDBG_Printf(" : %s \n", node.dirName);
#endif

	return size;
}



/*****************************************************************
*
* Function Name : otv_directory_alloc_entry
*
*
* Inputs :
*			dir_node - ident of the dirctory to which the entry is to
*					   be added.
*
* Outputs :
*			None
*
* Return Codes
*		   ssize_t - offset of entry into the file descriptor array (in slots).
*					 -1 on error.
*
* Description : Adds a new entry (file) to a directory.
*
*****************************************************************/
static ssize_t otv_directory_alloc_entry(ot_fnode dir_node)
{
  long err;
	ssize_t slot;

	/* make thread safe */
  NDS_OS_RequestSemaphore(tableSem);

	err = AllocateFileEntry(dir_node, &slot);
	if(err != 0)
	{
		/* error */
#ifdef DEBUG
	    XDBG_Printf(" OF@NDS  otv_directory_alloc_entry failed\n");
#endif
		slot = -1;
	}
#ifdef DEBUG
	    XDBG_Printf(" OF@NDS  otv_directory_alloc_entry succeed\n");
#endif

	/* allow acess again */
  NDS_OS_ReleaseSemaphore(tableSem);

	return slot;
}



/*****************************************************************
*
* Function Name : otv_directory_free_entry
*
*
* Inputs :
*			dir_node 	 - the directory identifier
*			entry_number - the entry number to free
*
* Outputs :
*			none
*
* Return Codes :
*
*			size_t - the number of entries remaining in the directory
*
* Description : remove a file from a directory also remove physically
*				from disk
*
*****************************************************************/
static size_t otv_directory_free_entry(ot_fnode dir_node,
									   size_t entry_number)
{
	int index;
  MMAC_NODE *node;
	ot_fnode parent;
  MMAC_NODE *parentNode ;
    size_t     entries ;

    index = NODE(dir_node);
//    (index) &= 0xff;
     if(index >= MAX_TABLE_SIZE){
#ifdef DEBUG
        XDBG_Printf(" SZ@NDS  otv_directory_free_entry failed: index = %d >= MAX_TABLE_SIZE\n", index);
#endif
            return 0;
    }
 parentNode = &nodeTable[index];
    entries = parentNode->fileCount;

  NDS_OS_RequestSemaphore(tableSem);

	/* note entry number is same as fnode in out flat world */
   /* ffr / Soheyl  08-17-2000  Search for the correct entry */
   index = find_dir_entry (dir_node, entry_number);
  node = &nodeTable[index];

#ifdef DEBUG
	XDBG_Printf(" SZ@NDS: otv_directory_free_entry ");
	if(node->dirName && node->fileName)
		XDBG_Printf(" %s / %s\n ", node->dirName, node->fileName);
#endif

  if((index && (NODE(node->myNode)) != AVAILABLE_NODE))  /* don't delete it if its not there */
	{
		/* clear MyNode,FileName,ParentNode,DataFileSize */
		/* Node->MyNode = AVAILABLE_NODE; */
    node->fileType= AVAILABLE_NODE;

		/* make a copy of the parent for use in a while */
		/*parent = Node->ParentNode;*/
		/*Node->ParentNode = ILLEGAL_NODE;*/
    MAKE_FILE_NODE(parent,file_sys_id,NODE(node->parentNode));
		MAKE_FILE_NODE(node->parentNode,file_sys_id,ILLEGAL_NODE);

    node->dataFileSize.low = 0;
    node->dataFileSize.high = 0;

//    memset(node->fileName,0,OTV_MAX_FILE_NAME_LENGTH + 1);

		/* find parent and update file count field */
//    index = (NODE(parent)) & 0xff;
    index = (NODE(parent));
    if(index >= MAX_TABLE_SIZE){
#ifdef DEBUG
        XDBG_Printf(" SZ@NDS  otv_directory_free_entry failed: index = %d >= MAX_TABLE_SIZE\n", index);
#endif
        NDS_OS_ReleaseSemaphore(tableSem);
           return 0;
    }
    node = &nodeTable[index];

		/* the parent directory node has one less file in it */
	ASSERT(node->fileCount)	;
	if(!node->fileCount){
		XDBG_Printf("\n otvfswrp: fileCount == 0 !!!\n");
	} else{					/* don't make it negative */
		node->fileCount--;
	}
    entries = node->fileCount;

		/* write new table to disk */
	/* save it only after real deleting file from disk
    WriteTableToDisk();
	*/
	}

  NDS_OS_ReleaseSemaphore(tableSem);
	return entries;
}

/*****************************************************************
*
* Function Name : otv_directory_read_entry
*
*
* Inputs :
*			dir_none     - the ident for the directory
*			entry_number - the entry number within the directory
*			name         - the buffer to receive name
*
* Outputs :
*		   none
*
* Return Codes :
*
*				ot_fnode - the ident of the file
*
* Description : get a file name and node(file ident) from a directory
*
*****************************************************************/
static ot_fnode otv_directory_read_entry(ot_fnode dir_node,
									     size_t entry_number,
								         charF name)
{
  long index;
  ot_fnode fnode = ILLEGAL_NODE;

  NDS_OS_RequestSemaphore(tableSem);

   /* ffr / Soheyl  08-17-2000  Search for the correct entry */
   index = find_dir_entry (dir_node, entry_number);
   if(index){
	   /* ffr / Soheyl  08-16-2000  If name is a NULL then don't copy the name */
	   if (name != NULL)
	   {
		  strcpy(name,nodeTable [index].fileName);
	   }

		/* make a file node to return */
	  MAKE_FILE_NODE(fnode,file_sys_id,index);
   }
#ifdef FULL_DEBUG
	    XDBG_Printf(" OF@NDS  otv_directory_read_entry  %d", fnode);
		if(name)
			XDBG_Printf("  %s ", name);
		XDBG_Printf("\n");
#endif

  NDS_OS_ReleaseSemaphore(tableSem);
	return fnode;
}

/*****************************************************************
*
* Function Name : otv_directory_write_entry
*
*
* Inputs :
*			dir_node - the directory ident
*			entry 	 - the slot within the directory
*			name	 - buffer containing the file name (15 bytes + '\0')
*			file_node- the ident to write
*
* Outputs :
*			none
*
* Return Codes :
*
*			int - returns -1 on error.
*
* Description : write a file name and ident (node) into a directory entry
*
*****************************************************************/
static int otv_directory_write_entry(ot_fnode dir_node,
									 size_t entry_number,
								  	 charF name,
								  	 ot_fnode file_node)
{
	/* for this model entry_number and file_node are inter-changable */
	/* also dir_node is not required as either of the previous two can */
	/* uniquely identify the file */

	unsigned long index;
	MMAC_NODE *node;
	xtvfsFile id;
	XTVFSSTATUS mmac_err = XTVFS_SUCCEED;
	long err=0;
	char path[160];
	MMAC_NODE *parentNode;

	NDS_OS_RequestSemaphore(tableSem);
	#ifdef DEBUG
	XDBG_Printf(" OF@NDS  otv_directory_write_entry %s : \n", name);
	#endif

	//    index = NODE(file_node) & 0xff;
	index = NODE(file_node) ;
	if(index >= MAX_TABLE_SIZE){
		#ifdef DEBUG
		XDBG_Printf(" SZ@NDS  otv_directory_write_entry failed: index = %d >= MAX_TABLE_SIZE\n", index);
		#endif
		NDS_OS_ReleaseSemaphore(tableSem);
		return -1;
	}
	/* point the bit of table we want */
	node = &nodeTable[index];

	/* write the file name and create the file on disk */
	if(strlen(name) > OTV_MAX_FILE_NAME_LENGTH)				/* Check before change */
		*(name + OTV_MAX_FILE_NAME_LENGTH) = 0; /* make sure max 15 char */

	strcpy(node->fileName,name);       /* copy name into table */


	/* ensure upper case due to file system feature - pg 04may00 */
	/* lower case file names can be passed to the file system but */
	/* they are written to disk in upper case. If the file is referenced */
	/* in lower case (ie open it at a later time) a file not found error */
	/* will result */

	/* Switch it OFF !!!
	FileNameToUpper(node->fileName);
	*/

	/* now create the file on disk */
	/* Check the directory name and create the file in the directory */
	//  index = NODE(node->parentNode) & 0xff;
	index = NODE(node->parentNode) ;
	if(index >= MAX_TABLE_SIZE){
		#ifdef DEBUG
		XDBG_Printf(" SZ@NDS  otv_directory_write_entry failed: index(parentNode) = %d >= MAX_TABLE_SIZE\n", index);
		#endif
		NDS_OS_ReleaseSemaphore(tableSem);
		return -1;
	}
	parentNode = &nodeTable[index];
	strcpy(path,parentNode->dirName);
	strcat(path,"\\");
	strcat(path,node->fileName);
	#ifdef DEBUG
	XDBG_Printf(" SZ@NDS  otv_directory_write_entry %s \n", path);
	#endif

	/* check if it is a STREAM */
	if(node->fileType & STREAM_FLAG){
		mmac_err = XTVFS_MkDir(path);
	}
	else{
		mmac_err = XFS_Open(path,XFS_MODE_WR_ONLY | XFS_MODE_CREATE,0,&id);
		XTVFS_Close(id);
	}
	if(mmac_err != XTVFS_SUCCEED){
		/* error creating file */
		#ifdef DEBUG
		XDBG_Printf(" OF@NDS  otv_directory_write_entry failed - error creating file/directory \n");
		#endif
		err = -1;
	}
	else{
		/* now update the file count for the directory */
//		index = (NODE(dir_node)) & 0xff;
		index = (NODE(dir_node)) ;
		if(index >= MAX_TABLE_SIZE){
			#ifdef DEBUG
			XDBG_Printf(" SZ@NDS  otv_directory_write_entry failed: index(dir_node) = %d >= MAX_TABLE_SIZE\n", index);
			#endif
			NDS_OS_ReleaseSemaphore(tableSem);
			return -1;
		}
		node = &nodeTable[index];
		node->fileCount++;

		/* successful return code */
		err = 0;
		WriteTableToDisk();
	}

	NDS_OS_ReleaseSemaphore(tableSem);
	return 0;
}


/*****************************************************************
*
* Function Name : otv_file_alloc_attr
*
*
* Inputs : relative - the ident of the directory in which the attribute
*					  structure/file is to go.
*
* Outputs :
*		   none.
*
* Return Codes:
*			   ot_fnode - the ident of the file
*
* Description : Allocate space to store a file attribute structure.
*				Immediately before this call should have been a call to
*				directory_alloc_entry().
*
*****************************************************************/
static ot_fnode otv_file_alloc_attr(ot_fnode relative)
{
	ot_fnode fnode;
  unsigned long i;
  unsigned long index;
	MMAC_NODE *Node;

  MAKE_FILE_NODE(fnode,file_sys_id,0);
  /* since directory_alloc_entry() has just been called, we */
	/* can look for our reserved flag */
	i = 0;
  while((i<MAX_TABLE_SIZE) && (nodeTable[i].resv==0))
	{
		i++;
	}
	if(i == MAX_TABLE_SIZE)
	{
		/* Oops, never found it */
		SET_NODE(fnode, ILLEGAL_NODE);
#ifdef DEBUG
        XDBG_Printf(" SZ@NDS  otv_file_alloc_attr failed  \n");
#endif
    }
	else
	{
		SET_NODE(fnode, i);

		/* now clear the reserved flag */
//    index = (NODE(fnode)) & 0xff;
        index = (NODE(fnode)) ;
        if(index >= MAX_TABLE_SIZE){
            #ifdef DEBUG
            XDBG_Printf(" SZ@NDS  otv_file_alloc_attr failed: index(dir_node) = %d >= MAX_TABLE_SIZE\n", index);
            #endif
            SET_NODE(fnode, ILLEGAL_NODE);
        } else{
			#ifdef DEBUG
			XDBG_Printf(" SZ@NDS  otv_file_alloc_attr succeed index = %d \n", index);
			#endif
		}

        Node = &nodeTable[index];
		Node->resv = 0;
	}
	return fnode;
}

/*****************************************************************
*
* Function Name : otv_file_free_attr
*
*
* Inputs :
*			ot_fnode - the ident of the attribute file/entry
*
* Outputs:
*		  none
*
* Return Codes:
*
*			   none
*
* Description : remove an attribute entry from the table
*
*****************************************************************/
static void	otv_file_free_attr(ot_fnode file_node)
{
	unsigned long index;
	MMAC_NODE *Node;
	XTVFSSTATUS mmac_err;
	char path[240];
	MMAC_NODE *parentNode;

	NDS_OS_RequestSemaphore(tableSem);
	/* note entry number is same as fnode in out flat world */
	//  index = (NODE(file_node)) & 0xff;
	index = (NODE(file_node)) ;
	Node = &nodeTable[index];
	if(index >= MAX_TABLE_SIZE){
		#ifdef DEBUG
		XDBG_Printf(" SZ@NDS  otv_file_free_attr failed: index = %d >= MAX_TABLE_SIZE\n", index);
		#endif
		NDS_OS_ReleaseSemaphore(tableSem);
		return ;
	}

	#ifdef DEBUG
	XDBG_Printf("\n SZ@NDS: otv_file_free_attr %s / %s", Node->dirName, Node->fileName);
	if(Node->dirName && Node->fileName)
		XDBG_Printf(" %s / %s", Node->dirName, Node->fileName);
	#endif

	/* NOTE if the attribute is a directory then remove the directory. */
	/* after checking the directory is empty! */
	if(Node->attrib.permissions & DIRECTORY_FLAG){
		if(Node->fileCount == 0){
			mmac_err = XTVFS_RmDir(Node->dirName);
		}
		else{
			/* directory not empty - so empty it */
			/* only if directory AND stream ? */
			DelTree(file_node);
		}
	}
	else
	{
		/* Find parent to get name of subdirectory */
//        index = (NODE(Node->parentNode)) & 0xff;
        index = (NODE(Node->parentNode)) ;
        if(index >= MAX_TABLE_SIZE){
            #ifdef DEBUG
            XDBG_Printf(" SZ@NDS  otv_file_free_attr failed: index(parent) = %d >= MAX_TABLE_SIZE\n", index);
            #endif
            NDS_OS_ReleaseSemaphore(tableSem);
            return ;
        }
        parentNode = &nodeTable[index];
		strcpy(path,parentNode->dirName);
		strcat(path,"\\");
		strcat(path,Node->fileName);
		/* an ordinary file (or stream?) node */
		/* remove the file from disk */
		#ifdef DEBUG
		XDBG_Printf("\n SZ@NDS: otv_file_free_attr ");
		if(path)
		XDBG_Printf("path = %s", path);
		XDBG_Printf("\n");
		#endif
		if (Node->fileType & STREAM_FLAG){
			XTVFS_RmDir(path);
		}
		else{
			XTVFS_Delete(path);
		}
		/* free the attribute */
		memset(&Node->attrib,0,sizeof(ot_file_attr));
		/* clear the file type back to available */
		Node->fileType = AVAILABLE_NODE;
	}
	/* write the updates */
	WriteTableToDisk();

	NDS_OS_ReleaseSemaphore(tableSem);
}

/*****************************************************************
*
* Function Name : otv_file_read_attr
*
*
* Inputs :
*			ot_fnode file_node - the file ident
*			ot_file_attr *attr - pointer to store for read attribute
*
*
*
* Outputs :
			ot_file_attr *attr - update buffer with attribute info
*
* Return Codes :
*
*			int - success return 0
*				  fail return    -1
*
* Description : read a files attribute. Use the table to find the files
*				file descriptor info and
*				return the data in the supplied (attribute) structure.
*
*****************************************************************/
static int otv_file_read_attr(ot_fnode file_node,ot_file_attr *attr)
{
	MMAC_NODE *node;
  unsigned long index;

//  index = (NODE(file_node)) & 0xff;
  index = (NODE(file_node));
    if(index >= MAX_TABLE_SIZE){
		#ifdef DEBUG
        XDBG_Printf(" SZ@NDS  otv_file_read_attr failed: index = %d >= MAX_TABLE_SIZE\n", index);
		#endif
		NDS_OS_ReleaseSemaphore(tableSem);
        return -1;
	}
  node = &nodeTable[index];
	#ifdef DEBUG
	XDBG_Printf(" SZ@NDS  otv_file_read_attr succeed: file_node = %d, index = %d \n",file_node, index);
	#endif

  NDS_OS_RequestSemaphore(tableSem);
	memcpy(attr, &node->attrib, sizeof(ot_file_attr));
  NDS_OS_ReleaseSemaphore(tableSem);
	return 0;
}


/*****************************************************************
*
* Function Name : otv_file_write_attr
*
*
* Inputs :
*			file_node    - the file's ident
*			at_file_attr - pointer to buffer containg the attribute data
*
* Outputs :
*			none
*
* Return Codes:
*
*			int - success return 0
*				  fail return	 -1
*
* Description : Write a files attribute info. The alloc function will
*				have been called earlier. Therefore we need to use the supplied
*				node to identify the file descriptor.
*
*****************************************************************/
static int otv_file_write_attr(ot_fnode file_node,ot_file_attr *attr)
{
  unsigned long index;
	MMAC_NODE *node;
//  I8 DirNameBuff[9];
  XTVFSSTATUS mmac_err;

  NDS_OS_RequestSemaphore(tableSem);

    /* point the bit of table we want */
//  index = (NODE(file_node)) & 0xff;
  index = (NODE(file_node));
    if(index >= MAX_TABLE_SIZE){
		#ifdef DEBUG
        XDBG_Printf(" SZ@NDS  otv_file_write_attr failed: index() = %d >= MAX_TABLE_SIZE\n", index);
		#endif
		NDS_OS_ReleaseSemaphore(tableSem);
		return -1;
	}

	#ifdef DEBUG
    XDBG_Printf(" SZ@NDS  otv_file_write_attr succeed: file_node = %d index = %d \n", file_node, index);
	#endif

	node = &nodeTable[index];
	/* write the attribute info */
	memcpy(&node->attrib,attr,sizeof(ot_file_attr));

	/* check the permissions flag of the attribute and update our local */
	/* version of events */
  node->fileType = node->attrib.permissions;

	/* if it is a directory, create the directory with a unique name */
  if((node->fileType & DIRECTORY_FLAG) && node->fileName[0])
	{
		char path[240];
		MMAC_NODE *parentNode;
	  /* delete file in place of witch we create directory */ 
        parentNode = &nodeTable[index];
		strcpy(path,parentNode->dirName);
		strcat(path,"\\");
		strcat(path,node->fileName);
		XTVFS_Delete(path);

//		UintToAscii(index,DirNameBuff);
		mmac_err = XTVFS_MkDir(path);

		/* write the directory name into the table */
		strcpy(node->dirName,path);

	}
  WriteTableToDisk();

  NDS_OS_ReleaseSemaphore(tableSem);
	return 0;
}


/*****************************************************************
*
* Function Name : otv_file_get_data_length
*
*
* Inputs :
*			ot_fnode address - the ident of the file whose length is requested
*			u_int64_t *data_length - pointer to store result
*
* Outputs :
*			u_int64_t *data_length - updated with length
*
* Return Codes :
*
*			int - success 0
*				  fail -1
*
* Description : Return the length of the data file identified by the
*				input parameter.
*
*****************************************************************/
static int otv_file_get_data_length(ot_fnode address,
									u_int64_t *data_length)
{
	MMAC_NODE *node;
  unsigned long index,low;
  long err = 0;
  long high;
  XI64 DirSize;
  char DirectoryPath[20];

  FnodeToName(address, DirectoryPath);
  NDS_OS_RequestSemaphore(tableSem);
//  index = (NODE(address)) & 0xff;
  index = (NODE(address)) ;
    if(index >= MAX_TABLE_SIZE){
		#ifdef DEBUG
        XDBG_Printf(" SZ@NDS  otv_file_get_data_length failed: index(parentNode) = %d >= MAX_TABLE_SIZE\n", index);
		#endif
		NDS_OS_ReleaseSemaphore(tableSem);
		return -1;
	}
  node = &nodeTable[index];

	/* make sure fnode is allocated and not a directory */
  if((node->attrib.permissions & DIRECTORY_FLAG) || (node->fileType == AVAILABLE_NODE))
  {
#ifdef DEBUG
	    XDBG_Printf(" OF@NDS  otv_file_get_data_length failed - flags error\n");
#endif

    err = -1;
  }
 else if (node->fileType & STREAM_FLAG)
  {
    if(!XTVFS_GetDirSize(DirectoryPath,&DirSize))
    {
      XI64GetLong(&DirSize,&high,&low);
      data_length->high = high;
      data_length->low = low;
#ifdef DEBUG
      XDBG_Printf("OF@NDS XTVFS_GetDirSize  %s  [%d][%d]\n",DirectoryPath,high,low);
#endif
    }
    else
    {
      data_length->high = node->dataFileSize.high;
      data_length->low = node->dataFileSize.low;
    }
  }
  else
  {
    data_length->high = node->dataFileSize.high;
    data_length->low = node->dataFileSize.low;
  }
#ifdef DEBUG
  if(!err)
      XDBG_Printf("\nOF@NDS otv_file_get_data_length  %s  [%d][%d]\n",
		  DirectoryPath,data_length->high, data_length->low);
#endif

  NDS_OS_ReleaseSemaphore(tableSem);
	return err;
}
//static int otv_file_get_data_length_fname(char *file_name,u_int64_t *data_length)
//{
//    ot_fnode *fnode;
//    FnameToNode(file_name,fnode);
//    return(otv_file_get_data_length(fnode,data_length));
//}

/*****************************************************************
*
* Function Name : otv_file_read_data
*
*
* Inputs :
*			ot_fnode address  - the files identifier
*			u_int64_t *offset - the offset into the file to read from
*			size_t length     - the amount of data read
*			voidF buffer      - pointer to store for data read
* Outputs :
*			voidF buffer  - pointer to a buffer in which to place the data read
*					  		from disk.
* Return Codes :
*
*			size_t  - the actual number of bytes read, 0 on error.
*
* Description : Using the id supplied, look up the file descriptor, open the
*				file use lseek to move the pointer to the required point
*				read the data into the buffer and close the file. Note that
*				repeated accesses will result in repeated file open/seek/close
*				cycles (performance penalty?).
*
*****************************************************************/
static size_t otv_file_read_data(ot_fnode address,
								 u_int64_t *offset,
								 size_t	length,
								 voidF buffer)
{
  MMAC_NODE *node;
  unsigned long index;
	size_t size;
  XTVFSSTATUS mmac_err;
	xtvfsFile id;
  XI64 SeekOffset, new_offset;
  unsigned long dataLen;
  char path[160];
  MMAC_NODE *parentNode;

  NDS_OS_RequestSemaphore(tableSem);

//  index = (NODE(address)) & 0xff;
  index = (NODE(address)) ;
    if(index >= MAX_TABLE_SIZE){
		#ifdef DEBUG
        XDBG_Printf(" SZ@NDS  otv_file_read_data failed: index = %d >= MAX_TABLE_SIZE\n", index);
		#endif
		NDS_OS_ReleaseSemaphore(tableSem);
        return 0;
	}
  node = &nodeTable[index];
#ifdef DEBUG
	XDBG_Printf("\n OF@NDS  otv_file_read_data ");
	if(node->fileName)
	    XDBG_Printf(" %s\n", node->fileName);
#endif

	/* Find parent to get name of subdirectory */
//  index = NODE(node->parentNode) & 0xff;
  index = NODE(node->parentNode);
    if(index >= MAX_TABLE_SIZE){
		#ifdef DEBUG
        XDBG_Printf(" SZ@NDS  otv_file_read_data failed: index(parentNode) = %d >= MAX_TABLE_SIZE\n", index);
		#endif
		NDS_OS_ReleaseSemaphore(tableSem);
        return 0;
	}
  parentNode = &nodeTable[index];
	/*DIRECTORY ASSUMED ! - but ok since ->DirName=="" if off the root */
  strcpy(path,parentNode->dirName);
	strcat(path,"\\");
  strcat(path,node->fileName);

  mmac_err = XFS_Open(path, XFS_MODE_RD_ONLY,0, &id);
  if(mmac_err != XTVFS_SUCCEED)
	{
		/* couldn't open file, write length of 0 is an error */
#ifdef DEBUG
	    XDBG_Printf(" OF@NDS  otv_file_read_data failed - couldn't open file\n");
#endif
		size = 0;
	}
	else
	{
		/* Open ok, so use the offset to seek into the file */

		/* OTV seek offset is unsigned 64, but MMAC_FS is signed 32 */
		/* have to cast to long, so lets home in the short term they don't */
		/* want to offset too far into the file ! */
	XI64SetLong(&SeekOffset, offset->high, offset->low);

    XTVFS_Seek(id, &SeekOffset, XFS_SEEK_MODE_SET, &new_offset);


		/* read the data at the file pointer position into the buffer */
    dataLen = length;
    size = XTVFS_Read(id, buffer, dataLen);

    XTVFS_Close(id);
	}

  NDS_OS_ReleaseSemaphore(tableSem);
	return size;
}


/*****************************************************************
*
* Function Name : otv_file_write_data
*
* Inputs :
*			ot_fnode address  - the files identifier
*			u_int64_t *offset - offset into the file
*			size_t length     - amount of data to copy
*			voidF buffer      - pointer to the buffer where the data comes from
*
* Outputs :
*			none
*
* Return Codes :
*
*			size_t  - The number of bytes actually written
*					- returns 0 on error.
*
* Description : Write data to a (ident supplied) file. The ident passed will
*				be used to reference the file name from the table.
*				The file is opened as it should exist (if not written before then
*				it should be a zero length file).
*
*****************************************************************/
static size_t otv_file_write_data(ot_fnode address,
								  u_int64_t *offset,
								  size_t length,
								  voidF buffer)
{
	MMAC_NODE *Node;
  unsigned long index;
	size_t size;
  XTVFSSTATUS mmac_err;
	xtvfsFile id;
  XI64 SeekOffset, newOffset;
  unsigned long dataLen;
  char path[160];
  MMAC_NODE *parentNode;

  NDS_OS_RequestSemaphore(tableSem);

//  index = (NODE(address)) & 0xff;
  index = (NODE(address)) ;
    if(index >= MAX_TABLE_SIZE){
		#ifdef DEBUG
        XDBG_Printf(" SZ@NDS  otv_file_write_data failed: index = %d >= MAX_TABLE_SIZE\n", index);
		#endif
		NDS_OS_ReleaseSemaphore(tableSem);
        return 0;
	}
  Node = &nodeTable[index];
#ifdef DEBUG
	    XDBG_Printf("\n OF@NDS  otv_file_write_data ");
	if(Node->fileName)
		XDBG_Printf(": %s", Node->fileName);
	XDBG_Printf("\n");
#endif

	/* make sure buffer not null and size>0 and offset not null and fnode legal */
  if((NODE(Node->myNode) != ILLEGAL_NODE) &&
     (offset != NULL) &&
     (length > 0) &&
     (buffer != NULL))
	{

		/* Find parent to get name of subdirectory */
//    index = NODE(Node->parentNode) & 0xff;
    index = NODE(Node->parentNode);
    if(index >= MAX_TABLE_SIZE){
		#ifdef DEBUG
        XDBG_Printf(" SZ@NDS  otv_file_write_data failed: index(parent) = %d >= MAX_TABLE_SIZE\n", index);
		#endif
		NDS_OS_ReleaseSemaphore(tableSem);
        return 0;
	}
    parentNode = &nodeTable[index];
		/*DIRECTORY ASSUMED ! - but ok since ->DirName=="" if off the root */
    strcpy(path,parentNode->dirName);
		strcat(path,"\\");
    strcat(path,Node->fileName);

    mmac_err = XFS_Open(path, XFS_MODE_WR_ONLY,0, &id);
    if(mmac_err == XTVFS_ERROR)
		{
			/* couldn't open file, write length of 0 is an error */
#ifdef DEBUG
	    XDBG_Printf(" OF@NDS  otv_file_write_data failed - couldn't open file\n");
#endif
			size = 0;
		}
		else
		{
			/* Open ok, so use the offset to seek into the file */

			/* OTV seek offset is unsigned 64, but MMAC_FS is signed 32 */
			/* have to cast to long, so lets hope in the short term they don't */
			/* want to offset too far into the file ! */
	  XI64SetLong(&SeekOffset, offset->high, offset->low);

      XTVFS_Seek(id, &SeekOffset, XFS_SEEK_MODE_SET, &newOffset);

			/* write the data at the file pointer position */
      dataLen = length;

      size = XTVFS_Write(id, (char*)buffer, dataLen,(XTVFS_Trans)0);

      XTVFS_Close(id);

			/* force a table update */
      WriteTableToDisk();
		}
	}
	else
	{
#ifdef DEBUG
	    XDBG_Printf(" OF@NDS  otv_file_write_data failed - couldn't open file\n");
#endif
		size = 0;
	}

  NDS_OS_ReleaseSemaphore(tableSem);
	return size;
}


/*****************************************************************
*
* Function Name : otv_file_sync_data
*
* Inputs : address - the file identifier of the file to commit to disk.
*
* Outputs :
*		   none
*
* Return Codes :
*
*		   none.
*
* Description : Forces a buffer flush on the relevant file.
*				However, all our changes to the table are immediatly
*				written and since all files are closed immediately
*				after access, then this doesn't do anything.
*
*****************************************************************/
static void	otv_file_sync_data(ot_fnode address)
{
	/* nothing to do with this at present */
}


/*****************************************************************
*
* Function Name : otv_file_sys_garbage_collect
*
*
* Inputs:
*		 void *private_data - pointer to data.
*		 int	level       - clean up level
*
* Outputs :
*		   None
*
* Return Codes:
*		       int - SUCCESS 0
*					 ERROR  -1
*
* Description : Not Relevant
*
*****************************************************************/
static int otv_file_sys_garbage_collect(void *private_data,int	level)
{
	/* nothing to do with this at present */
	return 0;
}


/*****************************************************************
*
* Function Name : otv_file_get_duration
*
*
* Inputs :
*		  ot_fnode address : the (stream) file ident
* Outputs :
*		  None
*
* Return Codes:
*		  int - the duration in milliseconds
*
* Description : Returns the play duration in milliseconds of the
*				(stream) file.
*
*****************************************************************/
static int otv_file_get_duration(ot_fnode address)
{
    u_int64_t data_length;
    XI64 data_length_xi64;
    XULONG max_average;
    XULONG max_bitrate;
    XULONG size;
	long	high;
#ifdef META64
	XI64 duration64;
#endif


    unsigned long duration = 0;
	char DirectoryPath[20];

	FnodeToName(address, DirectoryPath);
#ifdef DEBUG
    XDBG_Printf(" SZ@NDS  otv_file_get_duration: DirectoryPath = %s\n", DirectoryPath);
#endif
#ifdef __ghs__
#ifdef META64
	MetaSrvGetDuration((META_FILE_DIR)DirectoryPath, &duration64);
	XI64GetLong(&duration64, &high, &duration);
#else
	MetaSrvGetDuration((META_FILE_DIR)DirectoryPath, &duration);
#endif
#else
    otv_file_get_data_length(address, &data_length) ;
    XI64SetLong(&data_length_xi64, data_length.high, data_length.low);
	XI64ShiftR(&data_length_xi64,&data_length_xi64,10);// convert to KB
	XI64GetLong(&data_length_xi64,&high,&size);

	max_bitrate=5242880;//fixed value -> should be from psc
	max_average=5242880;//fixed value -> should be from psc
	max_average=max_average/BIT_PER_KILO_BYTE;
	duration=(XULONG) (size/max_average);
	duration=duration*1000;
#endif /*__ghs__*/	
#ifdef DEBUG
    XDBG_Printf(" SZ@NDS  otv_file_get_duration: duration = %d\n", duration);
#endif

    return duration;
}

/*****************************************************************
*
* Function Name		GetTableEntry
*
*
* Inputs :
*			fnode - The fnode passed by OpenTV
*
*
* Outputs :
*			node  - the file information obtained from the table
*
* Return Codes :
*
*			int   -	Success returns 0
*					Error not found 1
*					Error Bad Param 2
*					Error general   3
*
* Description : From the supplied fnode, search the table and find
*				the relevant entry for our file system. Copy this to
*				the memory pointed to by the node parameter.
*				Supply a suitable return value.
*
*****************************************************************/
static long GetTableEntry(ot_fnode fnode, MMAC_NODE *node)
{
	unsigned long index;
	long err = 0;

	/* for this limit to 256 possible entries */
//    index = (NODE(fnode)) & 0xff;
    index = (NODE(fnode));
    if(index >= MAX_TABLE_SIZE){
		#ifdef DEBUG
        XDBG_Printf(" SZ@NDS  GetTableEntry failed: index = %d >= MAX_TABLE_SIZE\n", index);
		#endif
		NDS_OS_ReleaseSemaphore(tableSem);
        return 2;
	}
    memcpy(node, &nodeTable[index],sizeof(MMAC_NODE));
	#ifdef DEBUG
    XDBG_Printf(" SZ@NDS  GetTableEntry succeed: fnode = %d index = %d ", fnode, index);
	#endif

	return err;
}


/*****************************************************************
*
* Function Name		AllocateFileEntry
*
*
* Inputs :
*			parent - the parent fnode (i.e the directory the file goes in)
*
*
* Outputs :
*			slot - The slot (another fnode) that will be used by OpenTV (the file ident)
*
* Return Codes :
*
*			int   -	Error return -1
*					OK return 0
*
* Description : A new table entry is found and its parent is is added to
*				to table. A null attribute file could also be created at
*				this time.
*				Do check that the fnode supplied is a directory.
*				Update the file count for that directory.
*
*****************************************************************/
static long AllocateFileEntry(ot_fnode parent, ssize_t *slot)
{
  MMAC_NODE *parentNode;
  MMAC_NODE *childNode;
  unsigned long index;
  long err = 0;
/*	u_int32 handle;
  XTVFSSTATUS mmac_err;
  I8 string[16]; */
  unsigned long i;
/*	u_int32 length; */

	/* for this limit to MAX_TABLE_SIZE possible entries */
 //   index = NODE(parent) & 0xff;
    index = NODE(parent);
    if(index >= MAX_TABLE_SIZE){
#ifdef DEBUG
        XDBG_Printf(" SZ@NDS  AllocateFileEntry failed: index = %d >= MAX_TABLE_SIZE\n", index);
#endif
            return -1;
    }

#ifdef DEBUG
        XDBG_Printf(" SZ@NDS  AllocateFileEntry : parent =%d index = %d \n", parent, index);
#endif
	/* get the entry */
  parentNode = &nodeTable[index];

	/*  check the dir flag */
  if(parentNode->attrib.permissions & DIRECTORY_FLAG)
	{
		/* it is a directory  - need a free slot */
		/* find another free entry in the (flat) table and link to this */
		i = 1;
    while((i<MAX_TABLE_SIZE) && (nodeTable[i].fileType!=AVAILABLE_NODE))
		{
			i++;
		}
		if(i == MAX_TABLE_SIZE)
		{
			/* no free entries */
#ifdef DEBUG
	    XDBG_Printf(" OF@NDS  AllocateFileEntry failed - no free entries\n");
#endif
			err = -1;
		}
		else
		{
			/* free entry found  - link them */
      childNode = &nodeTable[i];
			/*cNode->ParentNode = index;*/	 /* point to the parent */
      MAKE_FILE_NODE(childNode->parentNode,file_sys_id,index);
      MAKE_FILE_NODE(childNode->myNode,file_sys_id,i);
			/*cNode->MyNode = i;*/
#ifdef OTVFSWRP_RELATIVE
	  {
		   ssize_t dir_index;
		  for(dir_index = 0; i; i--){
			  if((nodeTable[i].parentNode == parent) && (i != index ))
				  dir_index++  ;
		  }
		  *slot = dir_index;
	  }
#else
			*slot = i;			/* this is the number returned to otv */
#endif
			/* mark as reserved for our use */
      childNode->resv = 1;

      WriteTableToDisk();
		}
	}
	else
	{
		/* not a directory  */
		/* check if were we're pointing is free */
    parentNode = &nodeTable[index];
    if(parentNode->fileType != AVAILABLE_NODE)
		{
			/* its not a directory and its not free - not possible */
#ifdef DEBUG
	    XDBG_Printf(" OF@NDS  AllocateFileEntry failed - its not a directory and its not free - not possible\n");
#endif
			err = -1;
		}
	}

	return err;
}



/*****************************************************************
*
* Function Name : WriteTableToDisk
*
*
* Inputs :
*			none
*
* Outputs :
*			none
*
* Return Codes :
*
*			none
*
* Description : Save the look up tabel to disk. Writes 2 copies.
*
*****************************************************************/
static void WriteTableToDisk(void)
{
  XTVFSSTATUS mmac_err;
	xtvfsFile id;
	unsigned long length;


	/* this shouldn't be called except by a function that has already */
	/* locked the table by acquiring the semaphore */
	/* now for the real one  - open only don't create as it will already exist */
	/* also we are going to over-write the existing contents so don't use append flag */
  mmac_err = XFS_Open(TABLE_NAME, XFS_MODE_WR_ONLY,0,&id);
  if(mmac_err == XTVFS_SUCCEED)
	{
    length = sizeof(nodeTable);
    XTVFS_Write(id, (char*)nodeTable, length,(XTVFS_Trans)0);
    XTVFS_Close(id);
	}
  else
  {
#ifdef DEBUG
	    XDBG_Printf(" OF@NDS  WriteTableToDisk failed - couldn't open file\n");
#endif

  }
	/* At this time there isn't a method for reporting a file system error */
	/* in the event we fail to write the table entry */
	/* This will need to be addressed at some point (soon) */


}



/*****************************************************************
*
* Function Name : 		FnodeToName
*
*
* Inputs :
*			fnode  - the file node identifier
*			attrib - pointer to storage for the attribute info.
*			path   - pointer to storage for the path name.
*
* Outputs :
*			attrib - attribute information
*			path   - the path name
*
* Return Codes :
*
*			int    - success = 0
*					 error	 = -1
*
*
* Description :  This is the access function for the outside world
*				 to obtain a file name (no path as flat) from the
*				 supplied fnode. Additionally the attribute info
*				 is also supplied.
*
*****************************************************************/
int FnodeToName(ot_fnode fnode, char *path)
{
  MMAC_NODE *node;
  unsigned long index;
  MMAC_NODE *parentNode;
	int err = 0;

  NDS_OS_RequestSemaphore(tableSem);

//    index = NODE(fnode) & 0xff;
    index = NODE(fnode) ;
    if(index >= MAX_TABLE_SIZE){
		#ifdef DEBUG
        XDBG_Printf(" SZ@NDS  FnodeToName failed: index = %d >= MAX_TABLE_SIZE\n", index);
		#endif
		NDS_OS_ReleaseSemaphore(tableSem);
		return -1;
	}
    /* get the entry */
  node = &nodeTable[index];

  if(node->fileType != AVAILABLE_NODE)
	{
		/* now get the parent dir (if any */
//    index = NODE(node->parentNode) & 0xff;
    index = NODE(node->parentNode) ;
    if(index >= MAX_TABLE_SIZE){
		#ifdef DEBUG
        XDBG_Printf(" SZ@NDS  FnodeToName failed: index(parentNode) = %d >= MAX_TABLE_SIZE\n", index);
		#endif
		NDS_OS_ReleaseSemaphore(tableSem);
		return -1;
	}
    parentNode = &nodeTable[index];

    if(strlen(parentNode->dirName) != 0)
		{
			/* not the root */
      		strcpy(path,parentNode->dirName);
			strcat(path,"\\");
    		strcat(path,node->fileName);
		}
		else
    		strcpy(path,node->fileName);

	}
	else
	{
#ifdef DEBUG
	    XDBG_Printf(" OF@NDS  FnodeToName failed\n");
#endif
		err = -1;
	}
  NDS_OS_ReleaseSemaphore(tableSem);
#ifdef DEBUG
	    XDBG_Printf(" OF@NDS  FnodeToName Name %s\n",path);
#endif

	return err;
}

// Pace MT - ADS 10/8/00 - created for use by BTH.
/*****************************************************************
*
* Function Name : 		FnameToNode
*
*
* Inputs :
*			ot_fnode fnode - the file node identifier
*			char * name    - pointer to storage for the file name.
*
* Outputs :
*			char *name     - the file name
*
* Return Codes : int    - success = 0
*						  error	 = -1
*
* Description :  This is the access function for the outside world
*				 to obtain an fnode (no path as flat) from the
*				 supplied filename.
*
*****************************************************************/
int FnameToNode(char *name, ot_fnode *fnode)
{
	MMAC_NODE *node;
	unsigned long index;
	long err = -1;

	NDS_OS_RequestSemaphore(tableSem);

	/* Switch it OFF !!!
	FileNameToUpper(name);   // convert to upper case.
	*/
	for( index=0; index<MAX_TABLE_SIZE; index++ )
	{
		node = &nodeTable[index];
		if(node->fileType != AVAILABLE_NODE)
		{
			if( strcmp(name,node->fileName) == 0 )
			{
				*fnode = (ot_fnode)node->myNode;
#ifdef DEBUG
	    XDBG_Printf(" OF@NDS  FnameToNode failed\n");
#endif
				err = 0;
				break;
			}
		}
	}

	NDS_OS_ReleaseSemaphore(tableSem);
#ifdef DEBUG
	    XDBG_Printf(" OF@NDS  FnameToNode Name %s\n",name);
#endif
	return err;
}




/*****************************************************************
*
* Function Name : 		FileNameToUpper
*
*
* Inputs :
*			char * name	- poiter to string to convert to upper case
* Outputs :
*			char * name  - result into the storage provided
*
* Return Codes :
*			None
*
* Description :  Converts a null terminated string to upper case.
*
*****************************************************************/
static void FileNameToUpper(char *name)
{
  unsigned long i = 0;

	while(*(name + i) != '\0')
	{
		if(*(name + i)>='a' && *(name + i)<='z')
		{
			*(name + i) -= 0x20;
		}
		i++;
	}
}



/*****************************************************************
*
* Function Name : 		IntToAscii
*
*
* Inputs :
*			unsigned  num 	- the number to convert to a string
*			char * buff	- pointer to store the result.
* Outputs :
*			char * buff - result into the storage provided
*
* Return Codes :
*			None
*
* Description :  Converts an int into an 8 character string with
*				 leading zeros.	Used to create unique directory
*				 names based on fnode ident.
*****************************************************************/
static void UintToAscii(unsigned num, char *buff)
{
  unsigned long i;
  const unsigned long div[]={10000000,1000000,100000,10000,1000,100,10,1};
  unsigned long temp;

	for(i=0;i<8;i++)
	{
		temp = num/div[i];
		if(temp>0 && temp<=9)
		{
			*(buff+i) = (char)(temp + 0x30);
			num %= div[i];
		}
		else
		{
			*(buff+i) = '0';
		}
	}
	*(buff+8) = 0;	/* NULL terminate the string */
}


/*****************************************************************
*
* Function Name : 		DelTree
*
*
* Inputs :
*			char * dir_path - the sub-dir (and contents) to remove
* Outputs :
*			None
*
* Return Codes :
*			None
*
* Description :  Remove a subdirectory and its contents.
*
*****************************************************************/
static unsigned long DelTree(ot_fnode dir_node)
{
  unsigned long i;
  unsigned long index;
  MMAC_NODE *node;
  unsigned long err = 0;
  char path[240];
  XTVFSSTATUS mmac_err;

//  index = (NODE(dir_node)) & 0xff;
  index = (NODE(dir_node)) ;
    if(index >= MAX_TABLE_SIZE){
		#ifdef DEBUG
        XDBG_Printf(" SZ@NDS  DelTree failed: index = %d >= MAX_TABLE_SIZE\n", index);
		#endif
		NDS_OS_ReleaseSemaphore(tableSem);
		return (unsigned long)-1;
	}
  node = &nodeTable[index];


	/* search the table for all files with the supplied parent node */
	for(i=0;i<MAX_TABLE_SIZE;i++)
	{
    if(NODE(nodeTable[i].parentNode) == NODE(dir_node))
		{
			/* found a match */
      memset(&nodeTable[i].attrib,0,sizeof(ot_file_attr));
      MAKE_FILE_NODE(nodeTable[i].fileType,file_sys_id,AVAILABLE_NODE);

			/* now remove the actual file */
			/* initial string - in this incarnation only one level of sub-dir */
      strcpy(path,node->dirName);
			strcat(path,"\\");
      strcat(path,nodeTable[i].fileName);

      mmac_err = XTVFS_Delete(path);
      if(mmac_err != XTVFS_SUCCEED)
      {
		  mmac_err = XTVFS_RmDir(path);
		  if(mmac_err != XTVFS_SUCCEED)
			err = (unsigned long)- 1;
      }

      nodeTable[i].dataFileSize.low = 0;
      nodeTable[i].dataFileSize.high = 0;
      memset(nodeTable[i].fileName,0,OTV_MAX_FILE_NAME_LENGTH + 1);
		}
	}

	if( err == 0)
	{
		/* if for any reason we failed to delete all files int the sub-dir */
		/* then no point in trying to delete the directory */

		/* the dir */
    mmac_err = XTVFS_RmDir(node->dirName);
    if(mmac_err != XTVFS_SUCCEED)
		{
			err = (unsigned long)-1;
		}
		else
		{
			/* all files in the subdirectory gone, so now remove the directory */
			/* from the table */
			memset(&node->attrib,0,sizeof(ot_file_attr));
      MAKE_FILE_NODE(node->fileType,file_sys_id,AVAILABLE_NODE);
      memset(node->dirName,0,OTV_MAX_FILE_NAME_LENGTH + 1);
		}
	}

	return err;
}







