/* ---------------------------------------------------------------------------
             Copyright (c) 1998, OpenTV, Inc.
 -----------------------------------------------------------------------------

                 Mountain View.  July 06, 1998

 -----------------------------------------------------------------------------


 FILENAME:      init.h REVISION:1.11
 LAST MODIFIED: 08/12/98 at 09:40:10

 ----------------------------------------------------------------------------*/

#ifndef __INIT_H__
#define __INIT_H__

/****************************************************************************/
/* DECODER PRIORITIES, QUEUE AND STACK SIZES */
/****************************************************************************/
#define DECODER_DEFAULT_PROCESS_PRIORITY        40             /* sw 26-3-99 */
#define MIN_USER_PRIORITY                       DECODER_DEFAULT_PROCESS_PRIORITY      /* sw 26-3-99 */


#define OTV_HIGH_TASK_PRIORITY                  (MIN_USER_PRIORITY + 0)
#define OTV_MEDIUM_TASK_PRIORITY                (MIN_USER_PRIORITY + 0)
#define OTV_LOW_TASK_PRIORITY                   (MIN_USER_PRIORITY + 0)

#define OTV_SMALL_STACK_SIZE                    (1024 * 2)
#define OTV_MEDIUM_STACK_SIZE                   (1024 * 4)
#define OTV_LARGE_STACK_SIZE                    (1024 * 6)

/* Processes stack size  */
#define DECODER_VIDEO_STACK_SIZE                OTV_MEDIUM_STACK_SIZE
#define DECODER_SERVICE_STACK_SIZE              OTV_LARGE_STACK_SIZE
#define DECODER_POSTLOAD_STACK_SIZE             OTV_MEDIUM_STACK_SIZE
#define DECODER_INTERPRETER_STACK_SIZE          OTV_MEDIUM_STACK_SIZE
#define DECODER_CONTROL_STACK_SIZE              OTV_MEDIUM_STACK_SIZE
#define DECODER_BROADCAST_STACK_SIZE            OTV_LARGE_STACK_SIZE
#define DECODER_MANAGER_STACK_SIZE              OTV_LARGE_STACK_SIZE
#define DECODER_COMM_STACK_SIZE                 OTV_LARGE_STACK_SIZE
#define DECODER_BGLOAD_STACK_SIZE               OTV_LARGE_STACK_SIZE
#define DECODER_BIBONLSEC_STACK_SIZE            OTV_SMALL_STACK_SIZE
#define DECODER_RAWPPP_STACK_SIZE               OTV_SMALL_STACK_SIZE
#define DECODER_HTTPMODDL_STACK_SIZE            OTV_SMALL_STACK_SIZE
#define DECODER_PSWTIMER_STACK_SIZE             OTV_SMALL_STACK_SIZE

/* Processes message queue size. */
#define DECODER_VIDEO_QUEUE_SIZE                10
#define DECODER_SERVICE_QUEUE_SIZE              20
#define DECODER_POSTLOAD_QUEUE_SIZE             10
#define DECODER_INTERPRETER_QUEUE_SIZE          20
#define DECODER_CONTROL_QUEUE_SIZE              10
#define DECODER_BROADCAST_QUEUE_SIZE            20
#define DECODER_MANAGER_QUEUE_SIZE              40
#define DECODER_COMM_QUEUE_SIZE                 10
#define DECODER_BGLOAD_QUEUE_SIZE               10
#define DECODER_BIBONLSEC_QUEUE_SIZE            10
#define DECODER_RAWPPP_QUEUE_SIZE               10
#define DECODER_HTTPMODDL_QUEUE_SIZE            10
#define DECODER_PSWTIMER_QUEUE_SIZE             10

/* Processes priority. */
#define DECODER_VIDEO_PROCESS_PRIORITY          OTV_HIGH_TASK_PRIORITY
#define DECODER_SERVICE_PROCESS_PRIORITY        OTV_MEDIUM_TASK_PRIORITY
#define DECODER_POSTLOAD_PROCESS_PRIORITY       OTV_MEDIUM_TASK_PRIORITY
#define DECODER_INTERPRETER_PROCESS_PRIORITY    OTV_MEDIUM_TASK_PRIORITY
#define DECODER_CONTROL_PROCESS_PRIORITY        OTV_HIGH_TASK_PRIORITY
#define DECODER_BROADCAST_PRIORITY              OTV_HIGH_TASK_PRIORITY
#define DECODER_MANAGER_PROCESS_PRIORITY        OTV_MEDIUM_TASK_PRIORITY
#define DECODER_COMM_PRIORITY                   60 /* otv priority */
#define DECODER_BGLOAD_PROCESS_PRIORITY         OTV_LOW_TASK_PRIORITY
#define DECODER_BIBONLSEC_PROCESS_PRIORITY      OTV_MEDIUM_TASK_PRIORITY
#define DECODER_RAWPPP_PROCESS_PRIORITY         OTV_MEDIUM_TASK_PRIORITY
#define DECODER_HTTPMODDL_PROCESS_PRIORITY      OTV_MEDIUM_TASK_PRIORITY
#define DECODER_PSWTIMER_PROCESS_PRIORITY       OTV_MEDIUM_TASK_PRIORITY


/* Handle array size */
#define DECODER_OCODE_HANDLE_NUMBER             64

/****************************************************************************/
/* NETWORK INITIALIZATION COMPONENTS */
/****************************************************************************/
/* DVB-SI initialization */
#define DECODER_BROADCAST_NAME			"otv"

#define DECODER_BROADCAST_MAX_NB_NETWORKS    2
#define DECODER_BROADCAST_MAX_NB_BOUQUETS    2
#define DECODER_BROADCAST_MAX_NB_TRANSPORT   100
#define DECODER_BROADCAST_MAX_NB_BQTNTRY     500 
#define DECODER_BROADCAST_MAX_NB_EVENTS      512
#define DECODER_BROADCAST_MAX_NB_ELS         80
#define DECODER_BROADCAST_MAX_NB_SERVICES    1500

#define DECODER_BROADCAST_MAX_NB_CLIENTS     2
#define DECODER_BROADCAST_OTHER_SI_CLIENTS   3
/*
 *	Broadcast Network.
 */

#define DECODER_BROADCAST_MAX_TS_PER_NET		64       /* sw 26-3-99 */


/* #define PMT_CACHING */

/*      objects :

		1 cat,
		up to 32 pat,
		8 pmt/pat,
		up to 16 streams/pmt/.

	which gives us, depending on the caching algorithm :

		NO_CACHING  : 1 cat + 1 pat + 1 pmt + 16 streams = 19.
		PMT_CACHING : 1 cat + 1 pat + 8 pmt + 16 streams = 26.
		PAT_CACHING : 1 cat + 32 pat + 1 pmt + 16 streams = 50.
		ALL_CACHING : 1 cat + 32 pat + 32 * 8 pmt + 16 streams = 305.
*/

#define DECODER_BROADCAST_MAX_NB_CAT		1
#define DECODER_BROADCAST_MAX_NB_PAT		DECODER_BROADCAST_MAX_TS_PER_NET
#define DECODER_BROADCAST_MAX_NB_PMT		128	/* used to be 12 */

#if 1 // GSP_OTV change made for Felix to increase max no. of PAT & PMT
#define DECODER_BROADCAST_PRG_NUMBER_PAT	5
#define DECODER_BROADCAST_PRG_NUMBER_PMT	5
#else
#ifdef ALL_CACHING
#define DECODER_BROADCAST_PRG_NUMBER_PAT	DECODER_BROADCAST_MAX_NB_PAT
#define DECODER_BROADCAST_PRG_NUMBER_PMT	(DECODER_BROADCAST_MAX_NB_PMT * DECODER_BROADCAST_MAX_NB_PAT)

#else	/* !ALL_CACHING */
#ifdef PAT_CACHING
#define DECODER_BROADCAST_PRG_NUMBER_PAT	DECODER_BROADCAST_MAX_NB_PAT
#define DECODER_BROADCAST_PRG_NUMBER_PMT	1

#else	/* !ALL_CACHING && !PAT_CACHING */
#ifdef PMT_CACHING
#define DECODER_BROADCAST_PRG_NUMBER_PAT	1
#define DECODER_BROADCAST_PRG_NUMBER_PMT	DECODER_BROADCAST_MAX_NB_PMT

#else	/* !ALL_CACHING && !PAT_CACHING && !PMT_CACHING */
#define DECODER_BROADCAST_PRG_NUMBER_PAT	1
#define DECODER_BROADCAST_PRG_NUMBER_PMT	1

#endif	/* PMT_CACHING */
#endif	/* PAT_CACHING */
#endif	/* ALL_CACHING */
#endif

#define DECODER_BROADCAST_MAX_PROGRAMS		(DECODER_BROADCAST_PRG_NUMBER_PAT * DECODER_BROADCAST_MAX_NB_PMT)
#define DECODER_BROADCAST_MAX_STREAMS		(DECODER_BROADCAST_MAX_NB_ELS * DECODER_BROADCAST_MAX_NB_PMT)

/****************************************************************************/
/* ADDITIONAL RESOURCES REQUIRED BY XSI ENGINE */
/****************************************************************************/
#define XSI_ADDITIONAL_CLIENTS 		2
#define XSI_ADDITIONAL_FILTERS 		12
#define XSI_ADDITIONAL_NODES 		4600  
#define XSI_ADDITIONAL_SUBTABLES 	2400  

/****************************************************************************/
/* Sky service parameters                                                   */
/****************************************************************************/
#define MAX_NUMBER_OF_FULL_SCAN_SVL_ENTRIES  1500
#define MAX_NUMBER_OF_SKY_BAT_SVL_ENTRIES    1500
#define XSI_MAX_NUM_SERVICES                 1500

/****************************************************************************/
/* MEMORY AND FILE SYSTEMS */
/****************************************************************************/
/*
	The application heap is defined as the remaining memory after all
	drivers and system libraries have allocated their heaps and buffers.

	The direct memory heap is supposed to be reserved for the system for
	all the processes and communication stack needs, at the very beginning,
	before anything else. This memory must be both protected against
	malicious applications and fast access by the system for efficiency.

	The file heap is defined as a storage for file system (ram disk).
	It can be allocated inside the direct memory heap or in the far
	segments list, where it must be allocated last, just before the
	application heap.

	WARNING:
		It must be multiple of 256 bytes, so that the application heap
		starts at a 256 bytes page boundary. That is needed for the memory
		protection scheme on dss1.
*/

/* Number of file systems on box */
#define RAM_FILESYS_ID			0 
#define RAM_FILESYS_MOUNT_DIR		NULL
#define RAM_FILESYS_SIZE		(32*1024)
#define RAM_FILESYS_SECTOR_SIZE		256

#define HDD0_FILESYS_MOUNT_DIR        "/hdd0"
#define HDD0_FILESYS_ID               	3
#define HDD0_FILESYS_SIZE		        (256*1024*1024)
#define HDD0_FILESYS_SECTOR_SIZE		512

#define EEPROM_FILESYS_MOUNT_DIR        "/eeprom"
#define EEPROM_FILESYS_ID               1
#define EEPROM_FILESYS_SIZE		        (16*1024)
#define EEPROM_FILESYS_SECTOR_SIZE		128
#define PRIVATE_SECTION_SIZE			(4*1024)

#ifdef FLASH_FITTED
#define FLASH_FILESYS_MOUNT_DIR        "/flash"
#define FLASH_FILESYS_ID               	2
#define FLASH_FILESYS_SIZE		        (32*1024)
#define FLASH_FILESYS_SECTOR_SIZE		128
#endif

#define DECODER_NO_FILESYS              4
/****************************************************************************/
/* MISCELLANEOUS */
/****************************************************************************/
enum rsnum
{
	RS_SCI0 = 0,
	RS_SCI1 = 1,
	RS_LSDP = 2,
	RS_LPBK_0 = 3,
	RS_LPBK_1 = 4,
	RS_MAXNUM
};

/* Full screen OSD scratchpad */
#define OSD_SCRATCHPAD_SIZE	        (576*720)

/****************************************************************************/
/* PROTOTYPES */
/****************************************************************************/
void report( unsigned int lvl, const char *format,... ); 


#endif /* __INIT_H__ */

