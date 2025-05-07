#ifdef FAT_SUPPORT

#ifndef _JUNGO_ERR_H_
#define _JUNGO_ERR_H_



#define Jungo_X_NDS_OS_STATUS_FAIL 1
#define Jungo_X_NDS_OS_STATUS_OK 0

#define Jungo_X_NDS_OS_TICKS_PER_SECOND 100


#define Jungo_X_ERROR 1
#define Jungo_X_OK 0



typedef enum Jungo_xbool_tag
{
    Jungo_XFALSE = 0,
    Jungo_XTRUE  = 1
} Jungo_XBOOL;




#define Jungo_XFALSE 0

#define Jungo_XSTATUS_OK 0
#define Jungo_XSTATUS_ERROR 1


typedef unsigned short Jungo_XSTATUS;

//typedef   signed char    XCHAR;      /* Signed    8 bit quantity  */
typedef unsigned char    Jungo_XUCHAR;     /* Unsigned  8 bit quantity  */
typedef   signed short   Jungo_XSHORT;	 /* Signed   16 bit quantity  */
typedef unsigned short   Jungo_XUSHORT;    /* Unsigned 16 bit quantity  */
typedef   signed long    Jungo_XLONG;      /* Signed   32 bit quantity  */
typedef unsigned long    Jungo_XULONG;     /* Unsigned 32 bit quantity  */


typedef struct Jungo_xtvfsl_drive_info{
	Jungo_XUSHORT		StructureSize;		/* Size of this structure, sizeof(XHddLow_DRIVE_INFO) */
	Jungo_XUSHORT		SectorSize;			/* Size of sector, currently 512 */
	Jungo_XULONG		TotalLba;			/* Size of disk, count of sectors */
	Jungo_XUSHORT		NumCylinders;		/* Count of cylinders in disk */
	Jungo_XUCHAR		NumHeads;			/* Count of heads in disk */
	Jungo_XUCHAR		SecPTrack;			/* Count of heads per track */
	Jungo_XUCHAR		MediaDescriptor;	/* Media Descriptor, for HD it is 0xF8 */
	Jungo_XUCHAR		AllocationUnit;		/* Count of sectors in claster, is not used for HD */
	Jungo_XUCHAR		Reserved[2];		/* Reserved for future use */
} Jungo_XHddLow_DRIVE_INFO;




typedef enum Jungo_xtvfsl_status{
	Jungo_XHddLow_OK						= 0,
	Jungo_XHddLow_BAD_FORMAT				= 1,
	Jungo_XHddLow_NO_CARD					= 2,
	Jungo_XHddLow_BAD_CARD				= 3,
	Jungo_XHddLow_CHANGED_CARD			= 4,
	Jungo_XHddLow_CARD_FAILURE			= 5,
	Jungo_XHddLow_ID_ERROR				= 6,
	Jungo_XHddLow_ECC_ERROR				= 7,
	Jungo_XHddLow_ARGS_ERROR				= 8,
	Jungo_XHddLow_BUS_ERROR				= 9,
	Jungo_XHddLow_TIMEOUT					= 10,
	Jungo_XHddLow_POWER_STATE_NOT_READY	= 11
} Jungo_XHddLow_Status;



//#define Jungo_X_NDS_OS_RequestSemaphoreWithTimeout(a,b) 1

extern Jungo_XSTATUS XHddLowOpenTag(int driveno, Jungo_XHddLow_DRIVE_INFO* pinfo);


#endif /* _JUNGO_ERR_H_ */

#else
static unsigned char dummy = 0;
#endif /*FAT_SUPPORT*/

