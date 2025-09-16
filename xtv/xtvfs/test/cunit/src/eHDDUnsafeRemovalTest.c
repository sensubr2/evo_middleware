/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#ifdef CUNIT_INSTALLED
#include <CUnit/CUnit.h> 
#include <CUnit/Automated.h>
#else
#include "CUnit.h"
#include "Automated.h"
#endif

/* project include files */
#include "xtvfsapi.h"
#include "test_auxiliaries.h"
#ifdef MOR_TEST
#include "multi_threads_auxiliaries.h"
#endif /* MOR_TEST */
#include "xtvfstest.h"
/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/*****************************************************************************\
  \Constants
\*****************************************************************************/
/*****************************************************************************\
  \Variables
\*****************************************************************************/

static char 	sbuf4[3008*512*15];

static void 	*EndSemaphore = 0;	
static int 		s_randomTestEnd;
static int 		s_randomTestReadEnd;

static int 		s_slept = 0;
static int 		s_sleptRead = 0;



/* time of disconnect disk */
enum {
	befor_UnMount = 0,
	befor_Bind,
	befor_Mount,
	befor_Format, 
	befor_Open,
	befor_WriteEx,
	befor_CutFromHead,
	befor_Seek,
	befor_ReadEx,
	befor_FileDivide,
	befor_Flush,
	befor_GetMaxOffset,
	befor_SetMaxOffset,
	befor_GetSize,
	befor_SetSize,
	befor_GetContiguousAllocatedBlocks,
	befor_GetFreeContiguousBlocks,
	befor_FreeRange,
	befor_Close,
	befor_Truncate,	
	befor_setCWD,	
	befor_getCWD,
	befor_GetPowerState,
	befor_Enumerate,
	befor_GFirst,
	befor_MkDir,
	befor_RmDir,
	befor_Delete,
	befor_IsMounted,
	befor_CreatePpartInfoBag,
	befor_DiskDataFreeSpace,
	befor_DiskFreeSpace,
	befor_GetDeviceSize,
	befor_GetFormattedDiskAlignSize,
	befor_GetPartitionLabel,
	befor_SetPartitionLabel,
	befor_SetPpartInfoPartitionLabel,
	befor_SetPpartInfoPartitionType, 
	befor_SetPpartInfoDontUpdateModificationTime,
	befor_SetPpartInfoFourKPartitionLayout,
	befor_DestroyPpartInfoBag,
	befor_Rename,
	befor_Init
};


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

static void unsafeRemoval(void);
static void randomUnsafeRemoval(void);
static void randomUnsafeRemovalThread(void);
static void randomUnsafeRemovalRead(void);

/**
 @brief   Simulate run and turn off the external disk in the middle.
          Ensure xtvfs does not crached
 		  For the PC/MOR environment only.
 @return  Always 1
 @ingroup External_Disk_Tests
*/
int eHDDUnsafeRemovalTest(void)
{
	char device_name[20];
	int deviceId = 0;

	TSTAUX_init_buffers();

	unsafeRemoval();
	randomUnsafeRemoval();
	randomUnsafeRemovalRead();
	
	MSD_HIGH_GetInternalDeviceName(device_name, 20); 
	MSD_HIGH_GetIdFromString(device_name, &deviceId);
	XHddLnxChangePowerState(deviceId ,  E_XTV_POWER_STATE_ON);
	return 1;
}

	


static int noHiddenFileEnumcb(char *path,xtvfsStatusObject *statobj)
/*
  \Description: ensureDeletedFielsDirHidden call back function
  \Parameters:
	\- path     : in,  Pointer to file name+path string
	\- pstat    : in,  Pointer to xtvfsStatusObject structure associated with the file
  \Returns: status
\*---------------------------------------------------------------------------*/
{
	char cemetery_dir_name[] = "OPENEDFI.LES";

	if(!strcmp(path, cemetery_dir_name)) {
		CU_ASSERT(0);
		return XTVFS_ERROR;
	}

	return XTVFS_SUCCEED;
}

/*
               simulate run and turn off the external disk in the middle.
               Ensure xtvfs does not crached.
*/
static void unsafeRemoval(void)
{
	char        		file_name[] = "A:\\file1.str", device_name[20], newFileName[] = "A:\\file2.str", file_name2[] = "A:\\file3.str";
	int          		i,deviceId;
	char        		*aligned_buf;
	XULONG              offset2Write = 3*3008; /* 10 clusters */
	int                 offset2Read = 0;
	XTVFSSTATUS 		status ;  
	xtvfsFile 			handle, handle2, handle3;
	XI64				xoffset, newOffset, psize, maxOffset, numbyte, offset;
	XI64				total_offset, cur_offset, total_numbytes, cur_numbytes;
	int					write_size = 3008*512*15, written_size = -1, actual_size;
	XTVFSSpaceInfo		DiskInfo;
	XTV_POWER_STATE 	power_state;
	char 				path[10] = "A:\\", device_letter[] ="A:";
	xtvfsStatusObject	statobj;
	XTVENUMCB 			pxtvenumcb;
	int					pPartInfoBagHandle = -1, align_size = 0;
	char				label[XTVFS_MAX_DISK_LABEL_NAME + 1] ;
	XSECTOR				num_blocks;
	XTVFSSpaceInfo		disk_info;
	unsigned long 		additional_const_size_MB, type;
	XTVFSSpaceInfo		diskInfo;
	LBA					lba;
	int			 		testNum, res;

	/*this test is for file disk only*/
	MSD_HIGH_GetInternalDeviceName(device_name, 20); 
	res = XTVFS_IsRealDisk( device_name);
	CU_ASSERT(res == FALSE);
	
	printf("unsafeRemoval() start... sleep 5 secs\n");
	printf("***************************************\n");
	printf("***************************************\n");
	printf("***************************************\n\n\n\n");
	sleep(5);
   	
    aligned_buf = (char*)(((int)(sbuf4 + 511) / 512) * 512);
    memset(aligned_buf,'A', 3008*512*5);
	MSD_HIGH_GetInternalDeviceName(device_name, 20); 
	status = MSD_HIGH_GetIdFromString(device_name, &deviceId);
    for (testNum=0; testNum < 45; testNum++){
		printf("unsafeRemoval testNum = %d\n", testNum);
		if( testNum == befor_UnMount ){
			 XHddLnxChangePowerState(deviceId ,  E_XTV_POWER_STATE_SLEEP);
		}
		status = XTVFS_UnMount(device_letter,0); 
		CU_ASSERT((XTVFS_SUCCEED == status) == ((testNum > befor_Open) || (testNum == befor_UnMount)));  /*succeed only when the disk mount*/
		if( testNum == befor_Bind ){
				
			 XHddLnxChangePowerState(deviceId ,  E_XTV_POWER_STATE_SLEEP);
		}
		status = XTVFS_UnBind(device_letter); 
		CU_ASSERT(status == XTVFS_SUCCEED);		/*succeed only when the disk bind(always)*/
		status = XTVFS_Bind (device_name, "/dev/hda", device_letter, -1);
		CU_ASSERT(status == XTVFS_SUCCEED);		/*succeed always*/ 
		/*after we do bind, we need check what is deviceId for change his mode.*/
		MSD_HIGH_GetInternalDeviceName(device_name, 20); 
		status = MSD_HIGH_GetIdFromString(device_name, &deviceId);	
		if( testNum == befor_Mount ){				
			 XHddLnxChangePowerState(deviceId ,  E_XTV_POWER_STATE_SLEEP);			 		
		}
		status = XTVFS_Mount (device_letter);
		CU_ASSERT((XTVFS_SUCCEED == status) == (testNum > befor_Mount));	/*succeed only when the disk is connected*/
		if( testNum == befor_Format ){				
			 XHddLnxChangePowerState(deviceId ,  E_XTV_POWER_STATE_SLEEP);			 
		} 
		status = XTVFS_Format(device_letter); 
		CU_ASSERT((XTVFS_SUCCEED == status) == (testNum > befor_Format));	/*succeed only when the disk is connected*/
		if( testNum == befor_Open ){			
			 XHddLnxChangePowerState(deviceId ,  E_XTV_POWER_STATE_SLEEP);
		}
		status = XTVFS_Open(file_name, XFS_MODE_RDWR | XFS_MODE_CREATE | XFS_MODE_VFS, 0, &handle);
		CU_ASSERT((XTVFS_SUCCEED == status) == (testNum > befor_Open));	/*succeed only when the disk is connected*/
		status = XTVFS_Open(file_name2, XFS_MODE_RDWR | XFS_MODE_CREATE | XFS_MODE_VFS, 0, &handle2);
		CU_ASSERT((XTVFS_SUCCEED == status) == (testNum > befor_Open));	/*succeed only when the disk is connected*/
		status = XTVFS_Open("A:\\file4.str", XFS_MODE_RDWR | XFS_MODE_CREATE | XFS_MODE_VFS, 0, &handle3);
		CU_ASSERT((XTVFS_SUCCEED == status) == (testNum > befor_Open));	/*succeed only when the disk is connected*/
		if( testNum == befor_WriteEx ){		
			 XHddLnxChangePowerState(deviceId ,  E_XTV_POWER_STATE_SLEEP);
		}
		status = XTVFS_WriteEx (handle,(char *) aligned_buf, write_size, &written_size);
		CU_ASSERT((XTVFS_SUCCEED == status) == (testNum > befor_WriteEx));	/*succeed only when the disk is connected*/
		status = XTVFS_WriteEx (handle2,(char *) aligned_buf, write_size - 3008*512, &written_size);
		CU_ASSERT((XTVFS_SUCCEED == status) == (testNum > befor_WriteEx));	/*succeed only when the disk is connected*/
		status = XTVFS_WriteEx (handle3,(char *) aligned_buf, write_size - 3008*512, &written_size);
		CU_ASSERT((XTVFS_SUCCEED == status) == (testNum > befor_WriteEx));	/*succeed only when the disk is connected*/
		if( testNum == befor_CutFromHead ){
			 XHddLnxChangePowerState(deviceId ,  E_XTV_POWER_STATE_SLEEP);
		}	
		status = XTVFS_CutFromHead(handle, 3008);
		CU_ASSERT((XTVFS_SUCCEED == status) == (testNum > befor_CutFromHead));	/*succeed only when the disk is connected*/
		if( testNum == befor_Seek ){			
	   		 XHddLnxChangePowerState(deviceId ,  E_XTV_POWER_STATE_SLEEP);		 
		}
		XI64SetLong(&xoffset, 0,512);
		status = XTVFS_Seek(handle2,&xoffset,XFS_SEEK_MODE_SET,&newOffset);
		/*succeed only when the handle2 be initialized( handle2!=-1) after open succeed*/ 
		CU_ASSERT((XTVFS_SUCCEED == status) == (testNum > befor_Open));	
		if( testNum == befor_ReadEx ){				
	   		XHddLnxChangePowerState(deviceId ,  E_XTV_POWER_STATE_SLEEP);				 
		}
		status = XTVFS_ReadEx(handle2, aligned_buf, 512 * 2, &actual_size);
		CU_ASSERT((XTVFS_SUCCEED == status) == (testNum > befor_ReadEx)); 	/*succeed only when the disk is connected*/
		if( testNum == befor_FileDivide ){
	   		XHddLnxChangePowerState(deviceId ,  E_XTV_POWER_STATE_SLEEP);
		}
		status = XTVFS_FileDivide(handle, 3008, newFileName);
		CU_ASSERT((XTVFS_SUCCEED == status) == (testNum > befor_FileDivide)); 	/*succeed only when the disk is connected*/
		if( testNum == befor_Flush ){
	   		XHddLnxChangePowerState(deviceId ,  E_XTV_POWER_STATE_SLEEP);
		}
		status = XTVFS_Flush(handle2);
		CU_ASSERT((XTVFS_SUCCEED == status) == (testNum > befor_FileDivide)); 	/*succeed only when the disk is connected or not need do flush*/
		if( testNum == befor_GetMaxOffset ){
			XHddLnxChangePowerState(deviceId ,  E_XTV_POWER_STATE_SLEEP);
		}
		status = XTVFS_GetMaxOffset(handle, &maxOffset);
		/*succeed only when the handle be initialized( handle!=-1) after open succeed*/
		CU_ASSERT((XTVFS_SUCCEED == status) == (testNum > befor_Open));
		if( testNum == befor_SetMaxOffset ){
			XHddLnxChangePowerState(deviceId ,  E_XTV_POWER_STATE_SLEEP);
		}
		status = XTVFS_SetMaxOffset(handle, &maxOffset);
		/*succeed only when the disk is connected or when the file is empty (maxOffset=0)*/
		CU_ASSERT((XTVFS_SUCCEED == status) == ((testNum > befor_SetMaxOffset) || (testNum == befor_WriteEx)));
		if( testNum == befor_GetSize ){
			XHddLnxChangePowerState(deviceId ,  E_XTV_POWER_STATE_SLEEP);
		}
		status = XTVFS_GetSize(handle2, &psize);
		/*succeed only when the handle2 be initialized( handle2!=-1) after open succeed*/ 
		CU_ASSERT((XTVFS_SUCCEED == status) == (testNum > befor_Open));
		if( testNum == befor_SetSize ){
			XHddLnxChangePowerState(deviceId ,  E_XTV_POWER_STATE_SLEEP);
		}
		status = XTVFS_SetSize(handle2, &psize);
		/*succeed only when the disk is connected or when the file is empty (maxOffset=0)*/
		CU_ASSERT((XTVFS_SUCCEED == status) == ((testNum > befor_SetSize) || (testNum == befor_WriteEx)));
		if( testNum == befor_GetContiguousAllocatedBlocks ){
			XHddLnxChangePowerState(deviceId ,  E_XTV_POWER_STATE_SLEEP);
		}
		XI64SetLong(&offset, 0, write_size - 3008*512*2);
		status = XTVFS_GetContiguousAllocatedBlocks(handle2, &offset, &numbyte , &lba, 0);/*Provides the LBA of the contiguous region of a file */
		/*succeed only after the write succeed (offset < max size of the file)*/
		CU_ASSERT((XTVFS_SUCCEED == status) == (testNum > befor_WriteEx));
		if( testNum == befor_GetFreeContiguousBlocks ){
			XHddLnxChangePowerState(deviceId ,  E_XTV_POWER_STATE_SLEEP);
		}
		XI64SetLong(&numbyte, 0, 3008*512);
		status = XTVFS_GetFreeContiguousBlocks (handle2, &numbyte , &lba, 0);/*Allocate cluster for the file */
		CU_ASSERT((XTVFS_SUCCEED == status) == (testNum > befor_GetFreeContiguousBlocks));	/*succeed only when the disk is connected*/
		if( testNum == befor_FreeRange ){
			XHddLnxChangePowerState(deviceId ,  E_XTV_POWER_STATE_SLEEP);
		}
		XI64SetLong(&cur_offset, 0, 0);	
		XI64SetLong(&cur_numbytes, 1, 0);	
		total_offset = cur_offset;
		total_numbytes = cur_numbytes;

		status = XTVFS_FreeRange(handle3, &cur_offset, &cur_numbytes, &total_offset, &total_numbytes);
		CU_ASSERT((XTVFS_SUCCEED == status) == (testNum > befor_FreeRange));	/*succeed only when the disk is connected*/
		if( testNum == befor_Close ){
			XHddLnxChangePowerState(deviceId ,  E_XTV_POWER_STATE_SLEEP);
		}
		status = XTVFS_Close(handle);
		/*succeed only when the disk is connected or not need do flush*/ 
		CU_ASSERT((XTVFS_SUCCEED == status) == (testNum > befor_FreeRange));
		status = XTVFS_Close(handle2);
		/*succeed only when the disk is connected or not need do flush*/
		CU_ASSERT((XTVFS_SUCCEED == status) == (testNum > befor_FreeRange));
		status = XTVFS_Close(handle3);
		/*succeed only when the disk is connected or not need do flush*/ 
		CU_ASSERT((XTVFS_SUCCEED == status) == (testNum > befor_FreeRange));
		if( testNum == befor_Truncate ){
			XHddLnxChangePowerState(deviceId ,  E_XTV_POWER_STATE_SLEEP);
		}
		status = XTVFS_Truncate(file_name, &psize);	
		CU_ASSERT((XTVFS_SUCCEED == status) == (testNum > befor_Truncate));	/*succeed only when the disk is connected*/
		if( testNum == befor_setCWD ){
	   		XHddLnxChangePowerState(deviceId ,  E_XTV_POWER_STATE_SLEEP);		
		}
		status = XTVFS_setCWD("A:\\");	
		CU_ASSERT((XTVFS_SUCCEED == status) == (testNum > befor_Format));   /*succeed only when the disk formated*/  
		if( testNum == befor_getCWD ){
			XHddLnxChangePowerState(deviceId ,  E_XTV_POWER_STATE_SLEEP);
		}
		status = XTVFS_getCWD(path);
		CU_ASSERT(XTVFS_SUCCEED == status); 	/*succeed always*/ 
		if( testNum == befor_GetPowerState ){
			XHddLnxChangePowerState(deviceId ,  E_XTV_POWER_STATE_SLEEP);
		}
		status = XTVFS_GetPowerState(device_letter, &power_state);
		CU_ASSERT(XTVFS_SUCCEED == status); 	/*succeed always*/ 
		if( testNum == befor_Enumerate ){
			XHddLnxChangePowerState(deviceId ,  E_XTV_POWER_STATE_SLEEP);
		}
		status = XTVFS_Enumerate(device_letter,   XTVFS_MATCH_DIR | XTVFS_MATCH_FILES ,"*", 99, noHiddenFileEnumcb);
		CU_ASSERT((XTVFS_SUCCEED == status) == (testNum > befor_Format));   /*succeed only when the disk formated*/	
		if( testNum == befor_GFirst ){
			XHddLnxChangePowerState(deviceId ,  E_XTV_POWER_STATE_SLEEP);
		}
		status = XTVFS_GFirst(&statobj, file_name);
		CU_ASSERT((XTVFS_SUCCEED == status) == (testNum > befor_FreeRange));	/*succeed only if the file in chash*/
		if( testNum == befor_MkDir ){
			XHddLnxChangePowerState(deviceId ,  E_XTV_POWER_STATE_SLEEP);
		}
		status = XTVFS_MkDir("a");
		CU_ASSERT((XTVFS_SUCCEED == status) == (testNum > befor_MkDir)); 	/*succeed only when the disk is connected*/ 
		if( testNum == befor_RmDir ){
			XHddLnxChangePowerState(deviceId ,  E_XTV_POWER_STATE_SLEEP);
		}
		status = XTVFS_RmDir("a");
		/*succeed only when the disk is connected or there is no directory */
		CU_ASSERT((XTVFS_SUCCEED == status) == ((testNum > befor_Format) && (testNum != befor_RmDir)));
		if( testNum == befor_Delete ){
	   		XHddLnxChangePowerState(deviceId ,  E_XTV_POWER_STATE_SLEEP);
		}
		status = XTVFS_Delete(file_name);
		CU_ASSERT((XTVFS_SUCCEED == status) == (testNum > befor_Delete));	/*succeed only when the disk is connected*/ 

		if( testNum == befor_IsMounted ){
	   		XHddLnxChangePowerState(deviceId ,  E_XTV_POWER_STATE_SLEEP);
		}
		
		status = XTVFS_IsMounted(device_letter,&i);
		CU_ASSERT(XTVFS_SUCCEED == status); 	/*succeed always*/
		if( testNum == befor_CreatePpartInfoBag ){
	   		XHddLnxChangePowerState(deviceId ,  E_XTV_POWER_STATE_SLEEP);
		}
		status = XTVFS_CreatePpartInfoBag(device_letter, &pPartInfoBagHandle);
		CU_ASSERT(XTVFS_SUCCEED == status); 	/*succeed always*/
		if( testNum == befor_DiskDataFreeSpace ){
	   		XHddLnxChangePowerState(deviceId ,  E_XTV_POWER_STATE_SLEEP);
		}
		status = XTVFS_DiskDataFreeSpace(device_letter, &disk_info, &additional_const_size_MB);
		CU_ASSERT((XTVFS_SUCCEED == status) == (testNum > befor_Format));	/*succeed only when the disk is formated*/
		if( testNum == befor_DiskFreeSpace ){
	   		XHddLnxChangePowerState(deviceId ,  E_XTV_POWER_STATE_SLEEP);
		}
		status = XTVFS_DiskFreeSpace(device_letter, &diskInfo);
		CU_ASSERT((XTVFS_SUCCEED == status) == (testNum > befor_Format));	/*succeed only when the disk is formated*/
		if( testNum == befor_GetDeviceSize ){
	   		XHddLnxChangePowerState(deviceId ,  E_XTV_POWER_STATE_SLEEP);
		}
		status = XTVFS_GetDeviceSize(device_letter, &num_blocks); 
		CU_ASSERT(XTVFS_SUCCEED == status); 	/*succeed always*/
		if( testNum == befor_GetFormattedDiskAlignSize ){
	   		XHddLnxChangePowerState(deviceId ,  E_XTV_POWER_STATE_SLEEP);
		}
		status = XTVFS_GetFormattedDiskAlignSize("/dev/sda", &align_size);
		CU_ASSERT((XTVFS_SUCCEED == status) == (testNum > befor_Format));	/*succeed only when the disk is formated*/
		if( testNum == befor_GetPartitionLabel ){
	   		XHddLnxChangePowerState(deviceId ,  E_XTV_POWER_STATE_SLEEP);
		}
		status = XTVFS_GetPartitionLabel(device_letter,label);
		CU_ASSERT((XTVFS_SUCCEED == status) == (testNum > befor_GetPartitionLabel));	/*succeed only when the disk is connected*/
		if( testNum == befor_SetPartitionLabel ){
	   		XHddLnxChangePowerState(deviceId ,  E_XTV_POWER_STATE_SLEEP);
		}
		status = XTVFS_SetPartitionLabel("A:",label);
		CU_ASSERT((XTVFS_SUCCEED == status) == (testNum > befor_SetPartitionLabel));	/*succeed only when the disk is connected*/
		if( testNum == befor_SetPpartInfoPartitionLabel ){
	   		XHddLnxChangePowerState(deviceId ,  E_XTV_POWER_STATE_SLEEP);
		}
		status = XTVFS_SetPpartInfoPartitionLabel(pPartInfoBagHandle, label);
		CU_ASSERT(XTVFS_SUCCEED == status); 	/*succeed always*/
		if( testNum == befor_SetPpartInfoPartitionType ){
	   		XHddLnxChangePowerState(deviceId ,  E_XTV_POWER_STATE_SLEEP);
		}
		status = XTVFS_SetPpartInfoPartitionType(pPartInfoBagHandle,E_XPARTITION_TYPE_DATA_ONLY); 
		CU_ASSERT(XTVFS_SUCCEED == status); 	/*succeed always*/
		if( testNum == befor_SetPpartInfoDontUpdateModificationTime ){
	   		XHddLnxChangePowerState(deviceId ,  E_XTV_POWER_STATE_SLEEP);
		}
		status = XTVFS_SetPpartInfoDontUpdateModificationTime(pPartInfoBagHandle);
		CU_ASSERT(XTVFS_SUCCEED == status); 	/*succeed always*/
		if( testNum == befor_SetPpartInfoFourKPartitionLayout ){
	   		XHddLnxChangePowerState(deviceId ,  E_XTV_POWER_STATE_SLEEP);
		}
		status = XTVFS_SetPpartInfoFourKPartitionLayout(pPartInfoBagHandle);
		CU_ASSERT(XTVFS_SUCCEED == status);	/*succeed always*/
		if( testNum == befor_DestroyPpartInfoBag ){
	   		XHddLnxChangePowerState(deviceId ,  E_XTV_POWER_STATE_SLEEP);
		}
		status = XTVFS_DestroyPpartInfoBag(pPartInfoBagHandle);
		CU_ASSERT(XTVFS_SUCCEED == status); 	/*succeed always*/
		if( testNum == befor_Rename ){
	   		XHddLnxChangePowerState(deviceId ,  E_XTV_POWER_STATE_SLEEP);
		}
		status = XTVFS_Rename(newFileName, "A:\\file5.str");
		CU_ASSERT((XTVFS_SUCCEED == status) == (testNum > befor_Rename));	/*succeed only when the disk is connected*/
		if( testNum == befor_Init ){
	   		XHddLnxChangePowerState(deviceId ,  E_XTV_POWER_STATE_SLEEP);
		}
		status = XTVFS_Init() ; 
		CU_ASSERT(XTVFS_SUCCEED == status) ; 	/*succeed always*/
		XHddLnxChangePowerState(deviceId ,  E_XTV_POWER_STATE_ON);
	}
    printf("unsafeRemoval() end\n");              

}


static void randomUnsafeRemovalThread()
{
	char        		file_name[] = "A:\\file1.str", device_name[20], newFileName[] = "A:\\file2.str", file_name2[] = "A:\\file3.str";
	int          		i,deviceId;
	char        		*aligned_buf;
	XULONG              offset2Write = 3*3008; /* 10 clusters */
	int                 offset2Read = 0;
	XTVFSSTATUS 		status;  
	xtvfsFile 			handle, handle2, handle3;
	XI64				xoffset, newOffset, psize, maxOffset, numbyte, offset;
	XI64				total_offset, cur_offset, total_numbytes, cur_numbytes;
	int					write_size = 3008*512*15, written_size = -1, actual_size;
	XTVFSSpaceInfo		DiskInfo;
	XTV_POWER_STATE 	power_state;
	char 				path[10] = "A:\\", device_letter[] ="A:";
	xtvfsStatusObject	statobj;
	XTVENUMCB 			pxtvenumcb;
	int					pPartInfoBagHandle = -1, align_size = 0;
	char				label[XTVFS_MAX_DISK_LABEL_NAME + 1] ;
	XSECTOR				num_blocks;
	XTVFSSpaceInfo		disk_info;
	unsigned long 		additional_const_size_MB;
	XTVFSSpaceInfo		diskInfo;
	LBA					lba;
	int			 		testNum ;

	
	printf("randomUnsafeRemoval() start\n");
	printf("***************************************\n");
	printf("***************************************\n");
	printf("***************************************\n\n\n\n");
	sleep(5);
   	
    aligned_buf = (char*)(((int)(sbuf4 + 511) / 512) * 512);
    memset(aligned_buf,'A', 3008*512*5);

    for (testNum =0; testNum < 300; testNum++){
		printf("randomUnsafeRemoval testNum = %d\n", testNum);
		status = XTVFS_UnMount(device_letter,0); 
		X_NDS_OS_Enter_Critical();
		status = XTVFS_UnBind(device_letter); 
		status = XTVFS_Bind ("/dev/hda", "/dev/hda", device_letter, -1);
		X_NDS_OS_Exit_Critical();
		MSD_HIGH_GetInternalDeviceName(device_name, 20); 
		status = MSD_HIGH_GetIdFromString(device_name, &deviceId);	
		status = XTVFS_Mount (device_letter);
		status = XTVFS_Format(device_letter); 
		status = XTVFS_Open(file_name, XFS_MODE_RDWR | XFS_MODE_CREATE | XFS_MODE_VFS, 0, &handle);
		status = XTVFS_Open(file_name2, XFS_MODE_RDWR | XFS_MODE_CREATE | XFS_MODE_VFS, 0, &handle2);
		status = XTVFS_Open("A:\\file4.str", XFS_MODE_RDWR | XFS_MODE_CREATE | XFS_MODE_VFS, 0, &handle3);
		status = XTVFS_WriteEx (handle,(char *) aligned_buf, write_size, &written_size);
		status = XTVFS_WriteEx (handle2,(char *) aligned_buf, write_size - 3008*512, &written_size);		
		status = XTVFS_WriteEx (handle3,(char *) aligned_buf, write_size - 3008*512, &written_size);	
		status = XTVFS_CutFromHead(handle, 3008);
		XI64SetLong(&xoffset, 0,512);
		status = XTVFS_Seek(handle2,&xoffset,XFS_SEEK_MODE_SET,&newOffset);
		status = XTVFS_ReadEx(handle2, aligned_buf, 512 * 2, &actual_size);
		status = XTVFS_FileDivide(handle, 3008, newFileName);
		status = XTVFS_Flush(handle);
		status = XTVFS_GetMaxOffset(handle, &maxOffset);
		status = XTVFS_SetMaxOffset(handle, &maxOffset);
		status = XTVFS_GetSize(handle2, &psize);
		status = XTVFS_SetSize(handle2, &psize);
		XI64SetLong(&offset, 0, write_size - 3008*512*2);
		status = XTVFS_GetContiguousAllocatedBlocks(handle2, &offset, &numbyte , &lba, 0);/*Allocate cluster for the file */
		XI64SetLong(&numbyte, 0, 3008*512);
		status = XTVFS_GetFreeContiguousBlocks (handle2, &numbyte , &lba, 0);/*Allocate cluster for the file */
		XI64SetLong(&cur_offset, 0, 0);	
		XI64SetLong(&cur_numbytes, 1, 0);	
		total_offset = cur_offset;
		total_numbytes = cur_numbytes;

		status = XTVFS_FreeRange(handle3, &cur_offset, &cur_numbytes, &total_offset, &total_numbytes);
		status = XTVFS_Close(handle);
		status = XTVFS_Close(handle2);
		status = XTVFS_Close(handle3);
		status = XTVFS_Truncate(file_name, &psize);	
		status = XTVFS_DiskFreeSpace(device_letter, &DiskInfo);
		status = XTVFS_setCWD("A:\\");	
		status = XTVFS_getCWD(path);
		status = XTVFS_GetPowerState(device_letter, &power_state);
		status = XTVFS_Enumerate(device_letter,   XTVFS_MATCH_DIR | XTVFS_MATCH_FILES ,"*", 99, noHiddenFileEnumcb);
		status = XTVFS_GFirst(&statobj, file_name);
		status = XTVFS_MkDir("a");
		status = XTVFS_RmDir("a");
		status = XTVFS_Delete(file_name);
		status = XTVFS_IsMounted(device_letter,&i);
		status = XTVFS_CreatePpartInfoBag(device_letter, &pPartInfoBagHandle);
		status = XTVFS_DiskDataFreeSpace(device_letter, &disk_info, &additional_const_size_MB);
		status = XTVFS_DiskFreeSpace(device_letter, &diskInfo);
		status = XTVFS_GetDeviceSize(device_letter, &num_blocks); 
		status = XTVFS_GetFormattedDiskAlignSize("/dev/sda", &align_size);
		status = XTVFS_GetPartitionLabel(device_letter,label);
		status = XTVFS_SetPartitionLabel("A:",label);
		status = XTVFS_SetPpartInfoPartitionLabel(pPartInfoBagHandle, label);
		status = XTVFS_SetPpartInfoPartitionType(pPartInfoBagHandle,E_XPARTITION_TYPE_DATA_ONLY); 
		status = XTVFS_SetPpartInfoDontUpdateModificationTime(pPartInfoBagHandle);
		status = XTVFS_SetPpartInfoFourKPartitionLayout(pPartInfoBagHandle);
		status = XTVFS_SetPpartInfoDontUpdateModificationTime(pPartInfoBagHandle);
		status = XTVFS_DestroyPpartInfoBag(pPartInfoBagHandle);
		status = XTVFS_Rename(newFileName, "A:\\file4.str");
		status = XTVFS_Init() ; 
		if (s_slept) { /* we wake up the disk only if he in sleep state*/
			X_NDS_OS_Enter_Critical();
			MSD_HIGH_GetIdFromString("/dev/hda", &deviceId);
			XHddLnxChangePowerState(deviceId ,  E_XTV_POWER_STATE_ON);
			s_slept = 0;
			X_NDS_OS_Exit_Critical();
		}
	}
	s_randomTestEnd = 1;
}

static int MyRand(int seed)
/*
  \Description: Random number generator
  \Parameters: 
      \- seed : 
  \Returns: 
\*---------------------------------------------------------------------------*/
{
    unsigned long next = seed * 1103515245 + 12345;
    return(unsigned)(next/79);
}
int str2int(char *from, int size)  /* __fn__*/
{
	int 	num = 0, digit = 0, i;
	for (i = 0; i < size; i++) {
		if((*from <= '9') && (*from >= '0')){
			digit = (*from) - '0';
			num *= 10;
			num += digit;
		}
		from++;
		
	}
	return num;
}


/*
               simulate run and turn off the external disk after random time.
               Ensure xtvfs does not crached.
*/
static void randomUnsafeRemoval()
{
	int 			res, deviceId, seed, size = 0;
	unsigned long	thandle;
	char 			buf[16] = "unsafeRemoval", bufRead[32];
	DATESTR			crdate;
	FILE  *in_fp;      /* input file pointer */
	char 			device_letter[] ="A:";
	XTVFSSTATUS 		status;

	s_slept = 0;

	/* for reconstruct failed. if test failed, need write the number that printed in log in new file with name 'reconstruct.txt' */
	in_fp = fopen("reconstruct.txt", "rt");
	if(in_fp)
	{
		fgets(bufRead, 32, in_fp);
		seed = str2int(bufRead, 32);
	}
	else {
		pc_getsysdate(&crdate);
		seed = str2int(DATESTR2Char(&crdate), 32);
	}

	printf("seed = %d", seed);

	s_randomTestEnd = 0;
	res = X_NDS_OS_CreateProcess(buf, randomUnsafeRemovalThread , 4,4096, 128, 32, &thandle);
	CU_ASSERT(!res);
	while(!s_randomTestEnd){
		if (!s_slept) { /* we send the disk to sleep only if he is awake.*/
			X_NDS_OS_Enter_Critical();
			res = MSD_HIGH_GetIdFromString("/dev/hda", &deviceId);
			XHddLnxChangePowerState(deviceId ,  E_XTV_POWER_STATE_SLEEP);
			s_slept = 1;
			X_NDS_OS_Exit_Critical();
		}
		
		seed = MyRand(seed);
		sleep(seed%4+1);
	}

	/* Just for case we are disconnected now - reconnect the disk */
	X_NDS_OS_Enter_Critical();
	MSD_HIGH_GetIdFromString("/dev/hda", &deviceId);
	XHddLnxChangePowerState(deviceId ,  E_XTV_POWER_STATE_ON);
	X_NDS_OS_Exit_Critical();

	/* initialize xtvfs for begin the next test 
	without garbage from failed functions */
	XTVFS_UnMount(device_letter,0);
	XTVFS_UnBind(device_letter);
	status = XTVFS_ShutDown();
	CU_ASSERT(!status);
	status = XTVFS_Format(device_letter);
	CU_ASSERT(!status);

	 printf("randomUnsafeRemoval() end\n");
}

static void randomUnsafeRemovalReadThread()
{
	char        		file_name[] = "A:\\file1.str";
	int          		i,deviceId;
	char        		*aligned_buf, current[10];
	XTVFSSTATUS 		status;  
	xtvfsFile 			handle2;
	int					actual_size;
	int			 		testNum ;


    aligned_buf = (char*)(((int)(sbuf4 + 511) / 512) * 512);

    for (testNum =0; testNum < 300; testNum++){

		printf("randomUnsafeRemovalReadThread testNum = %d\n", testNum);

		status = XTVFS_Open(file_name, XFS_MODE_RDWR | XFS_MODE_VFS, 0, &handle2);

		for (i =0; i < 10; i++){
			sprintf(current, "%d",i);
			status = XTVFS_ReadEx(handle2, aligned_buf, 512 , &actual_size);
			if(status == XTVFS_SUCCEED){
				CU_ASSERT( aligned_buf[0] == current[0]);	/*checking that what we reading is same to what we expect to read */
			}

		}
		status = XTVFS_Close(handle2);
		if (s_sleptRead) { /* we wake up the disk only if he in sleep state*/
			X_NDS_OS_Enter_Critical();
			MSD_HIGH_GetIdFromString("/dev/hda", &deviceId);
			XHddLnxChangePowerState(deviceId ,  E_XTV_POWER_STATE_ON);
			s_sleptRead = 0;
			/* we doing unmount for empty the chach*/
			status = XTVFS_UnMount("A:",0); 
			CU_ASSERT(!status);
			status = XTVFS_Mount ("A:");
			CU_ASSERT(!status);
			X_NDS_OS_Exit_Critical();
		}
	}
	s_randomTestReadEnd = 1;
}

/*
               simulate run and turn off the external disk after random time.
               Ensure xtvfs does not return XTVFS_SUCCEED in case of read failed and we have garbage in the buffer .
*/

static void randomUnsafeRemovalRead()
{
	int 			res, deviceId, seed, size = 0, i;
	unsigned long	thandle;
	char 			buf[16] = "unsafeRemoval", bufRead[32];
	DATESTR			crdate;
	FILE  *in_fp;      /* input file pointer */
	char        		file_name[] = "A:\\file1.str";
	xtvfsFile 			handle;
	char        		*aligned_buf;
	int					write_size = 512, written_size = -1;
	char 			device_letter[] ="A:";

	s_sleptRead = 0;

	printf("randomUnsafeRemovalRead() start\n");
	printf("***************************************\n");
	printf("***************************************\n");
	printf("***************************************\n\n\n\n");
	sleep(5);

	/* for reconstruct failed. if test failed, need write the number that printed in log in new file with name 'recoRead.txt' */
	in_fp = fopen("recoRead.txt", "rt");
	if(in_fp)
	{
		fgets(bufRead, 32, in_fp);
		seed = str2int(bufRead, 32);
	}
	else {
		pc_getsysdate(&crdate);
		seed = str2int(DATESTR2Char(&crdate), 32);
	}

	printf("seed = %d", seed);
	aligned_buf = (char*)(((int)(sbuf4 + 511) / 512) * 512);

	res = XTVFS_Open(file_name, XFS_MODE_RDWR | XFS_MODE_CREATE | XFS_MODE_VFS | XFS_MODE_TRUNCATE, 0, &handle);
	CU_ASSERT(!res);
	
	for (i =0; i < 10; i++){
		sprintf(aligned_buf, "%d",i);
		res = XTVFS_WriteEx (handle,(char *) aligned_buf, write_size, &written_size);
		CU_ASSERT(!res);
	}

	s_randomTestReadEnd = 0;
	res = X_NDS_OS_CreateProcess(buf, randomUnsafeRemovalReadThread , 4,4096, 128, 32, &thandle);
	CU_ASSERT(!res);

	while(!s_randomTestReadEnd){
		if(!s_sleptRead)/* if the disk don't in sleep stat */{
			X_NDS_OS_Enter_Critical();
			res = MSD_HIGH_GetIdFromString("/dev/hda", &deviceId);
			XHddLnxChangePowerState(deviceId ,  E_XTV_POWER_STATE_SLEEP);
			s_sleptRead = 1;
			X_NDS_OS_Exit_Critical();
		}
		seed = MyRand(seed);
		sleep(seed%4+1);
			
	}

	/* Just for case we are disconnected now - reconnect the disk */
	X_NDS_OS_Enter_Critical();
	MSD_HIGH_GetIdFromString("/dev/hda", &deviceId);
	XHddLnxChangePowerState(deviceId ,  E_XTV_POWER_STATE_ON);
	X_NDS_OS_Exit_Critical();

	/* Just in case we are unmounted now - remount the disk. 
	Do not check error since we might be already mounted */
	res = XTVFS_Close(handle);
	CU_ASSERT(!res);
	res = XTVFS_Delete(file_name);
	CU_ASSERT(!res);
	 
	 printf("randomUnsafeRemovalRead() end\n");
}



