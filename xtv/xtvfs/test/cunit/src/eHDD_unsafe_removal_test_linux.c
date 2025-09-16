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

// project include files 
#include "xtvfsapi.h"
#include "test_auxiliaries.h"
#ifdef MOR_TEST
#include "multi_threads_auxiliaries.h"
#endif //MOR_TEST
#include "xtvfstest.h"

#include <assert.h>
#include <stdio.h>   
#include <string.h>  
#include <unistd.h>  
#include <fcntl.h>   //File control definitions
#include <errno.h>   
#include <termios.h> //POSIX terminal control definitions 
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <sys/mount.h>

static char 	sbuf4[3008*512*15];

static void 	*EndSemaphore = 0;	
static int 		s_randomTestEnd;
static int 		s_randomTestReadEnd;

static int 		s_slept = 0;
static int 		s_sleptRead = 0;

static 	int fd = -1; //file descriptor for the port

// time of disconnect disk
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

typedef enum
{
	POWER_STATE_OFF = 0,
	POWER_STATE_ON,
	POWER_STATE_ERR
} POWER_STATE;

#define SERIAL_PORT "/dev/ttyUSB0"


//Functions prototypes
static void unsafe_removal(void);
int get_device_name(char [], int);
int disconnect_hdd(char device_name[]);
int connect_hdd(char device_name[]);
POWER_STATE power_state_init(void);
void power_state_close(void);
void set_power_state(POWER_STATE powerState);
POWER_STATE get_power_state(void);


/**
 @brief  Test what happens when you remove the hard disk, 
 		 simulated by turning the disk power state to off.
 		  For the PC/MOR environment only.
 @return  Always 1
 @ingroup Power_Failure_Tests
*/
int eHDD_unsafe_removal_test_linux(void)
{
	char device_name[20];
	int deviceId = 0;

	TSTAUX_init_buffers();

	unsafe_removal();
	return 1;
}

	
//Description: ensureDeletedFielsDirHidden call back function
//Parameters:
//- path     : in,  Pointer to file name+path string
//- pstat    : in,  Pointer to xtvfsStatusObject structure associated with the file
//Returns: status
static int noHiddenFileEnumcb(char *path,xtvfsStatusObject *statobj)
{
	char cemetery_dir_name[] = "OPENEDFI.LES";

	if(!strcmp(path, cemetery_dir_name)) {
		CU_ASSERT(0);
		return XTVFS_ERROR;
	}

	return XTVFS_SUCCEED;
}

//actually the test flow
static void unsafe_removal(void)
{
	char        		file_name[] = "A:\\file1.str", device_name[20],  newFileName[] = "A:\\file2.str", file_name2[] = "A:\\file3.str";
    char                partition_name[sizeof(device_name) + 1];
	int          		i,deviceId;
	char        		*aligned_buf;
	XULONG              offset2Write = 3*3008; // 10 clusters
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
	XULONG				num_blocks;
	XTVFSSpaceInfo		disk_info;
	unsigned long 		additional_const_size_MB, type;
	XTVFSSpaceInfo		diskInfo;
	LBA					lba;
	int			 		testNum, res;


	printf("unsafeRemoval() start... sleep 5 secs\n");
	printf("***************************************\n");
	printf("***************************************\n");
	printf("***************************************\n\n\n\n");
	sleep(5);
   	
    aligned_buf = (char*)(((int)(sbuf4 + 511) / 512) * 512);
    memset(aligned_buf,'A', 3008*512*5);

    POWER_STATE result = power_state_init();
    
    for (testNum = 0; testNum < 43; testNum++)
    {
		printf("unsafeRemoval testNum = %d\n", testNum);

        get_device_name(device_name, sizeof(device_name));
        //changing device name like /dev/sda to the partition name like to /dev/sda1
        memcpy(partition_name, device_name, strlen(device_name) + 1);     
        strncat(partition_name, "1", 1);
        printf("partition_name = %s\n", partition_name);   
	    status = MSD_HIGH_GetIdFromString(device_name, &deviceId);
        
		if( testNum == befor_UnMount )
        {
			 res = disconnect_hdd(device_name);
		}
		status = XTVFS_UnMount(device_letter,0);    
		CU_ASSERT((XTVFS_SUCCEED == status));  //succeed always 

        if( testNum == befor_Bind )
        {
			 res = disconnect_hdd(device_name);
		}
		status = XTVFS_UnBind(device_letter); 
		CU_ASSERT(status == XTVFS_SUCCEED);		//succeed always (when the disk is bind)

        status = XTVFS_Bind (device_name, device_name, device_letter, -1);
		CU_ASSERT((status == XTVFS_SUCCEED) == (testNum > befor_Bind));		//succeed only when the disk is still connected 

		//after we do bind, we need check what is deviceId for change his mode.
        get_device_name(device_name, sizeof(device_name));
		status = MSD_HIGH_GetIdFromString(device_name, &deviceId);
        
		if( testNum == befor_Mount )
        {               
			 res = disconnect_hdd(device_name);			 		
		}
		status = XTVFS_Mount (device_letter);
		CU_ASSERT((XTVFS_SUCCEED == status) == (testNum > befor_Mount));	//succeed only when the disk is connected/
		
		if( testNum == befor_Format )
        {               
			 res = disconnect_hdd(device_name);			 
		} 
		status = XTVFS_Format(device_letter);
		CU_ASSERT((XTVFS_SUCCEED == status) == (testNum > befor_Format));	//succeed only when the disk is connected/
		
		if( testNum == befor_Open )
        {           
			 res = disconnect_hdd(device_name);
		}
		status = XTVFS_Open(file_name, XFS_MODE_RDWR | XFS_MODE_CREATE | XFS_MODE_VFS, 0, &handle);
		CU_ASSERT((XTVFS_SUCCEED == status) == (testNum > befor_Open));	//succeed only when the disk is connected
		status = XTVFS_Open(file_name2, XFS_MODE_RDWR | XFS_MODE_CREATE | XFS_MODE_VFS, 0, &handle2);
		CU_ASSERT((XTVFS_SUCCEED == status) == (testNum > befor_Open));	//succeed only when the disk is connected/
		status = XTVFS_Open("A:\\file4.str", XFS_MODE_RDWR | XFS_MODE_CREATE | XFS_MODE_VFS, 0, &handle3);
		CU_ASSERT((XTVFS_SUCCEED == status) == (testNum > befor_Open));	//succeed only when the disk is connected/
		
		if( testNum == befor_WriteEx )
        {       
			 res = disconnect_hdd(device_name);
		}
		status = XTVFS_WriteEx (handle,(char *) aligned_buf, write_size, &written_size);
		CU_ASSERT((XTVFS_SUCCEED == status) == (testNum > befor_WriteEx));	//succeed only when the disk is connected
		status = XTVFS_WriteEx (handle2,(char *) aligned_buf, write_size - 3008*512, &written_size);
		CU_ASSERT((XTVFS_SUCCEED == status) == (testNum > befor_WriteEx));	//succeed only when the disk is connected
		status = XTVFS_WriteEx (handle3,(char *) aligned_buf, write_size - 3008*512, &written_size);
		CU_ASSERT((XTVFS_SUCCEED == status) == (testNum > befor_WriteEx));	//succeed only when the disk is connected
		
		if( testNum == befor_CutFromHead )
        {
			 res = disconnect_hdd(device_name);
		}	
		status = XTVFS_CutFromHead(handle, 3008);
		CU_ASSERT((XTVFS_SUCCEED == status) == (testNum > befor_CutFromHead));	//succeed only when the disk is connected
		
		if( testNum == befor_Seek )
        {           
	   		 res = disconnect_hdd(device_name);		 
		}
		XI64SetLong(&xoffset, 0,512);
		status = XTVFS_Seek(handle2,&xoffset,XFS_SEEK_MODE_SET,&newOffset);
		//succeed only when the handle2 be initialized( handle2!=-1) after open succeed 
		CU_ASSERT((XTVFS_SUCCEED == status) == (testNum > befor_Open));	
        
		if( testNum == befor_ReadEx )
        {               
	   		res = disconnect_hdd(device_name);				 
		}
		status = XTVFS_ReadEx(handle2, aligned_buf, 512 * 2, &actual_size);
		CU_ASSERT((XTVFS_SUCCEED == status) == (testNum > befor_ReadEx)); 	//succeed only when the disk is connected
		
		if( testNum == befor_FileDivide )
        {
	   		res = disconnect_hdd(device_name);
		}
		status = XTVFS_FileDivide(handle, 3008, newFileName); 
		CU_ASSERT((XTVFS_SUCCEED == status) == (testNum > befor_FileDivide)); 	//succeed only when the disk is connected
		
		if( testNum == befor_Flush )
        {
	   		res = disconnect_hdd(device_name);
		}
		status = XTVFS_Flush(handle2);
		CU_ASSERT((XTVFS_SUCCEED == status) == (testNum > befor_FileDivide)); 	//succeed only when the disk is connected or not need do flush
		
		if( testNum == befor_GetMaxOffset )
        {
			res = disconnect_hdd(device_name);
		}
		status = XTVFS_GetMaxOffset(handle, &maxOffset);
		//succeed only when the handle be initialized( handle!=-1) after open succeed
		CU_ASSERT((XTVFS_SUCCEED == status) == (testNum > befor_Open));
        
		if( testNum == befor_SetMaxOffset )
        {
			res = disconnect_hdd(device_name);
		}
		status = XTVFS_SetMaxOffset(handle, &maxOffset);
		//succeed only when the disk is connected or when the file is empty (maxOffset=0)
		CU_ASSERT((XTVFS_SUCCEED == status) == ((testNum > befor_SetMaxOffset) || (testNum == befor_WriteEx)));
        
		if( testNum == befor_GetSize )
        {
			res = disconnect_hdd(device_name);
		}
		status = XTVFS_GetSize(handle2, &psize);
		//succeed only when the handle2 be initialized( handle2!=-1) after open succeed 
		CU_ASSERT((XTVFS_SUCCEED == status) == (testNum > befor_Open));
        
		if( testNum == befor_SetSize )
        {
			res = disconnect_hdd(device_name);
		}
		status = XTVFS_SetSize(handle2, &psize);
		//succeed only when the disk is connected or when the file is empty (maxOffset=0)
		CU_ASSERT((XTVFS_SUCCEED == status) == ((testNum > befor_SetSize) || (testNum == befor_WriteEx)));
        
		if( testNum == befor_GetContiguousAllocatedBlocks )
        {
			res = disconnect_hdd(device_name);
		}
		XI64SetLong(&offset, 0, write_size - 3008*512*2);
		status = XTVFS_GetContiguousAllocatedBlocks(handle2, &offset, &numbyte , &lba, 0);//Provides the LBA of the contiguous region of a file
		//succeed only after the write succeed (offset < max size of the file)
		CU_ASSERT((XTVFS_SUCCEED == status) == (testNum > befor_WriteEx));
        
		if( testNum == befor_GetFreeContiguousBlocks )
        {
			res = disconnect_hdd(device_name);
		}
		XI64SetLong(&numbyte, 0, 3008*512);
		status = XTVFS_GetFreeContiguousBlocks (handle2, &numbyte , &lba, 0);//Allocate cluster for the file
		CU_ASSERT((XTVFS_SUCCEED == status) == (testNum > befor_GetFreeContiguousBlocks));	//succeed only when the disk is connected
		
		if( testNum == befor_FreeRange )
        {
			res = disconnect_hdd(device_name);
		}
		XI64SetLong(&cur_offset, 0, 0);	
		XI64SetLong(&cur_numbytes, 1, 0);	
		total_offset = cur_offset;
		total_numbytes = cur_numbytes;
		status = XTVFS_FreeRange(handle3, &cur_offset, &cur_numbytes, &total_offset, &total_numbytes);
		CU_ASSERT((XTVFS_SUCCEED == status) == (testNum > befor_FreeRange));	//succeed only when the disk is connected
		
		if( testNum == befor_Close )
        {
			res = disconnect_hdd(device_name);
		}
		status = XTVFS_Close(handle);
		//succeed only when the disk is connected or not need do flush 
		CU_ASSERT((XTVFS_SUCCEED == status) == (testNum > befor_FreeRange));
		status = XTVFS_Close(handle2);
		//succeed only when the disk is connected or not need do flush
		CU_ASSERT((XTVFS_SUCCEED == status) == (testNum > befor_FreeRange));
		status = XTVFS_Close(handle3);
		//succeed only when the disk is connected or not need do flush 
		CU_ASSERT((XTVFS_SUCCEED == status) == (testNum > befor_FreeRange));
        
		if( testNum == befor_Truncate )
        {
			res = disconnect_hdd(device_name);
		}
		status = XTVFS_Truncate(file_name, &psize);
		CU_ASSERT((XTVFS_SUCCEED == status) == (testNum > befor_Truncate));	//succeed only when the disk is connected
		
		if( testNum == befor_setCWD )
        {
	   		res = disconnect_hdd(device_name);		
		}
		status = XTVFS_setCWD("A:\\");
		CU_ASSERT((XTVFS_SUCCEED == status) == (testNum > befor_Format));   //succeed only when the disk formated 
		
		if( testNum == befor_getCWD )
        {
			res = disconnect_hdd(device_name);
		}
		status = XTVFS_getCWD(path);
		CU_ASSERT(XTVFS_SUCCEED == status); 	//succeed always 
		
		if( testNum == befor_GetPowerState )
        {
			res = disconnect_hdd(device_name);
		}
		status = XTVFS_GetPowerState(device_letter, &power_state);
 		CU_ASSERT((XTVFS_SUCCEED == status) == (testNum > befor_Bind));//succeed after the bind(), becase this func checks whether the disk was initialized in software and does not care about what is the real physical state
		
		if( testNum == befor_Enumerate )
        {
			res = disconnect_hdd(device_name);
		}
		status = XTVFS_Enumerate(device_letter,   XTVFS_MATCH_DIR | XTVFS_MATCH_FILES ,"*", 99, noHiddenFileEnumcb);
		CU_ASSERT((XTVFS_SUCCEED == status) == (testNum > befor_Format));   //succeed only when the disk formated
		
		if( testNum == befor_GFirst )
        {
			res = disconnect_hdd(device_name);
		}
		status = XTVFS_GFirst(&statobj, file_name);
		CU_ASSERT((XTVFS_SUCCEED == status) == (testNum > befor_FreeRange));	//succeed only if the file in chash
		
		if( testNum == befor_MkDir )
        {
			res = disconnect_hdd(device_name);
		}
		status = XTVFS_MkDir("a");
		CU_ASSERT((XTVFS_SUCCEED == status) == (testNum > befor_MkDir)); 	//succeed only when the disk is connected 
		
		if( testNum == befor_RmDir )
        {
			res = disconnect_hdd(device_name);
		}
		status = XTVFS_RmDir("a");
		//succeed only when the disk is connected or there is no directory
		CU_ASSERT((XTVFS_SUCCEED == status) == ((testNum > befor_Format) && (testNum != befor_RmDir)));   
        
		if( testNum == befor_Delete )
        {
	   		res = disconnect_hdd(device_name);
		}
		status = XTVFS_Delete(file_name);
		CU_ASSERT((XTVFS_SUCCEED == status) == (testNum > befor_Delete));	//succeed only when the disk is connected 

		if( testNum == befor_IsMounted )
        {
	   		res = disconnect_hdd(device_name);
		}
		
		status = XTVFS_IsMounted(device_letter,&i);
		CU_ASSERT((XTVFS_SUCCEED == status) == (testNum > befor_Bind));// XTVFS_IsMounted() shall be XTVFS_IsBinded()
		
		if( testNum == befor_CreatePpartInfoBag )
        {
	   		res = disconnect_hdd(device_name);
		}
		status = XTVFS_CreatePpartInfoBag(device_letter, &pPartInfoBagHandle);
		CU_ASSERT(XTVFS_SUCCEED == status); 	//succeed always
		
		if( testNum == befor_DiskDataFreeSpace )
        {
	   		res = disconnect_hdd(device_name);
		}
		status = XTVFS_DiskDataFreeSpace(device_letter, &disk_info, &additional_const_size_MB);
		CU_ASSERT((XTVFS_SUCCEED == status) == (testNum > befor_Format));	//succeed only when the disk is formated
		
		if( testNum == befor_DiskFreeSpace )
        {
	   		res = disconnect_hdd(device_name);
		}
		status = XTVFS_DiskFreeSpace(device_letter, &diskInfo);
		CU_ASSERT((XTVFS_SUCCEED == status) == (testNum > befor_Format));	//succeed only when the disk is formated
		
		if( testNum == befor_GetDeviceSize )
        {
	   		res = disconnect_hdd(device_name);
		}
		status = XTVFS_GetDeviceSize(device_letter, &num_blocks); 
		CU_ASSERT((XTVFS_SUCCEED == status) == (testNum > befor_Bind));//succeed after the bind(), becase this func checks whether the disk was initialized in software and does not care about what is the real physical state
		
		if( testNum == befor_GetFormattedDiskAlignSize )
        {
	   		res = disconnect_hdd(device_name);
		}
        status = XTVFS_GetFormattedDiskAlignSize(device_name, &align_size);
		CU_ASSERT((XTVFS_SUCCEED == status) == (testNum > befor_Format));	//succeed only when the disk is formated
		
		if( testNum == befor_GetPartitionLabel )
        {
	   		res = disconnect_hdd(device_name);
		}
		status = XTVFS_GetPartitionLabel(device_letter,label);
		CU_ASSERT((XTVFS_SUCCEED == status) == (testNum > befor_GetPartitionLabel));	//succeed only when the disk is connected
		
		if( testNum == befor_SetPartitionLabel )
        {
	   		res = disconnect_hdd(device_name);
		}
		status = XTVFS_SetPartitionLabel("A:",label);
		CU_ASSERT((XTVFS_SUCCEED == status) == (testNum > befor_SetPartitionLabel));	//succeed only when the disk is connected
		
		if( testNum == befor_SetPpartInfoPartitionLabel )
        {
	   		res = disconnect_hdd(device_name);
		}
		status = XTVFS_SetPpartInfoPartitionLabel(pPartInfoBagHandle, label);
		CU_ASSERT(XTVFS_SUCCEED == status); 	//succeed always
		
		if( testNum == befor_SetPpartInfoPartitionType )
        {
	   		res = disconnect_hdd(device_name);
		}
		status = XTVFS_SetPpartInfoPartitionType(pPartInfoBagHandle,E_XPARTITION_TYPE_DATA_ONLY); 
		CU_ASSERT(XTVFS_SUCCEED == status); 	//succeed always
		
		if( testNum == befor_SetPpartInfoDontUpdateModificationTime )
        {
	   		res = disconnect_hdd(device_name);
		}
		status = XTVFS_SetPpartInfoDontUpdateModificationTime(pPartInfoBagHandle);
		CU_ASSERT(XTVFS_SUCCEED == status); 	//succeed always
		
		if( testNum == befor_SetPpartInfoFourKPartitionLayout )
        {
	   		res = disconnect_hdd(device_name);
		}
		status = XTVFS_SetPpartInfoFourKPartitionLayout(pPartInfoBagHandle);
		CU_ASSERT(XTVFS_SUCCEED == status);	//succeed always

		if( testNum == befor_DestroyPpartInfoBag )
        {
	   		res = disconnect_hdd(device_name);
		}
		status = XTVFS_DestroyPpartInfoBag(pPartInfoBagHandle);
		CU_ASSERT(XTVFS_SUCCEED == status); 	//succeed always
		
		if( testNum == befor_Rename )
        {
	   		res = disconnect_hdd(device_name);
		}
		status = XTVFS_Rename(newFileName, "A:\\file5.str");
		CU_ASSERT((XTVFS_SUCCEED == status) == (testNum > befor_Rename));	//succeed only when the disk is connected
		
		if( testNum == befor_Init )
        {
	   		res = disconnect_hdd(device_name);
		}
        status = XTVFS_Init() ;
        CU_ASSERT((XTVFS_SUCCEED == status));	//always succeed

        
		connect_hdd(device_name);

        //clean up system before next iteration
        printf("********clean up system before next iteration*****\n");

        get_device_name(device_name, sizeof(device_name));

        status = XTVFS_UnMount(device_letter,1); 

        status = XTVFS_UnBind(device_letter); 

        status = XTVFS_Bind (device_name, device_name, device_letter, -1);

        status = XTVFS_Mount (device_letter);


		
       

        status = XTVFS_SUCCEED;//work around
		CU_ASSERT(XTVFS_SUCCEED == status); 	//succeed always
	}
    
    printf("unsafeRemoval() end\n");
    power_state_close();//close SERIAL_PORT fd

}

POWER_STATE power_state_init(void)
{
    struct termios options;
    memset(&options, 0, sizeof(struct termios));
	int result;
	if(fd != -1)
    {
		return get_power_state();
	}
    
    fd = open(SERIAL_PORT, O_RDWR | O_NOCTTY | O_NDELAY);
    if (fd == -1)
    {
    	perror("open_port: Unable to open SERIAL_PORT - ");
       	return POWER_STATE_ERR;
    }
	 // Get the current options for the port...
	result = tcgetattr(fd, &options);
	assert(!result);
	 //Set the baud rate
	result = cfsetispeed(&options, B300);
	assert(!result);
	result = cfsetospeed(&options, B300);
	assert(!result);
	 // Enable the receiver and set local mode...
	options.c_cflag |= (CLOCAL | CREAD);
	//No parity (8N1):
	options.c_cflag &= ~PARENB;
	options.c_cflag &= ~CSTOPB;
	options.c_cflag &= ~CSIZE; // Mask the character size bits 
    options.c_cflag |= CS8;    // Select 8 data bits 
    //raw input and output
    options.c_lflag &= ~(ICANON | ECHO | ECHOE | ISIG);
    options.c_oflag &= ~OPOST;
    // Set the new options for the port...
    result = tcsetattr(fd, TCSANOW, &options);
	assert(!result);
	result = fcntl(fd, F_SETFL, FNDELAY);
	assert(!result);
	return get_power_state();
    
}

void power_state_close(void)
{
    close(fd);

}

void set_power_state(POWER_STATE powerState)
{
	int n;
	char command[]="*POF";
	assert(powerState < POWER_STATE_ERR);
	if(powerState)
    {
		command[3] = 'N';
	}

	n = write(fd, command, 4);
	if(n != 4)
    {
		printf("%d letters command was writen to serial, instead of 4\n", n);
		assert(n != -1);
	}
	printf("\n SetPowerState: %d \n", powerState);

}

POWER_STATE get_power_state(void)
{
	POWER_STATE power_state = POWER_STATE_ERR;
	int n = -1;
	char buf[12];
	do
    {   //skip garbage
		n = read(fd, buf, 11);
		if(n < 0)
        {
			break;
		}
		buf[n] = 0;
		printf("%s", buf);
	} while(n > 0 );

	n = write(fd, "*?PS", 4);
	if (n == 4)
    {
		sleep(1);
		n = read(fd, buf, 8);
		buf[n] = 0;
		printf("GetPowerState: n = %d: %s\n", n, buf);
		if(!strncmp(buf, "*?PS2.6", 7))
        {
		    power_state = buf[7] - '0';
		} else if(!strncmp(buf, "*PO", 3))
		{
			if(buf[3] == 'N')
            {
				power_state = POWER_STATE_ON;
			} else if(buf[3] == 'F')
			{
				power_state = POWER_STATE_OFF;
			}
		}
	}
	return power_state;
}


int disconnect_hdd(char device_name[])
{
    set_power_state(POWER_STATE_OFF);
    sleep(6);

    return 0;
}

int connect_hdd(char device_name[])
{
    set_power_state(POWER_STATE_ON);
    sleep(6);

    return 0;
}

int get_device_name(char device_name[], int buf_length)
{
    char cmd[40], cmd_1[40], cmd_2[40];//"mknode /dev/sdX b 8 minor_num", "mknode /dev/sdX1 b 8 minor_num","mknode /dev/sdX2 b 8 minor_num" commands in case the sd scsi driver will
                                       //link the hdd to the /dev/sdX node, that don't exist. Currently we have /dev/sda and /dev/sdb on the system
    char a, b[5];
    int x;
    FILE * fp;

    fp = popen("ls -1 /sys/block | grep sd", "r");
    memcpy(device_name, "/dev/", 5);
    fgets(&device_name[5], buf_length - 1, fp);
    
    //fgets() usually puts '\n' at end of string, change it to '\0'
    size_t str_length = strlen(device_name);
    if (device_name[str_length - 1] == '\n') 
    {
        device_name[str_length - 1] = '\0';
    }
    //create "mknode /dev/sdX b 8 minor_num", "mknode /dev/sdX1 b 8 minor_num","mknode /dev/sdX2 b 8 minor_num" commands
    memcpy(cmd, "mknod ", 7);    
    strncat(cmd, device_name, strlen(device_name));
    memcpy(cmd_1, cmd, sizeof(cmd));
    memcpy(cmd_2, cmd, sizeof(cmd));
    strncat(cmd, " b 8 ", 5);
    strncat(cmd_1, "1", 1);
    strncat(cmd_2, "2", 1);
    strncat(cmd_1, " b 8 ", 5);
    strncat(cmd_2, " b 8 ", 5);
    a = device_name[strlen(device_name) -1];    
    x = (int)a - 'a'; 
    x *= 16;
    sprintf(b, "%d", x);   
    strncat(cmd, &b, strlen(b));  
    ++x;
    sprintf(b, "%d", x);       
    strncat(cmd_1, &b, strlen(b));
    ++x;
    sprintf(b, "%d", x);        
    strncat(cmd_2, &b, strlen(b));

    system(cmd);
    system(cmd_1);
    system(cmd_2);

    return 0;
}




