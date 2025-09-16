#include "stdio.h"
#include "string.h"
#include "stdlib.h"
#include "../../common/inc/file_db.h"
#include "xtvtypes.h"
#include "xdebug_ng.h"
#include "xporting.h"


XDEBUG_DEFINE_FILE("File_db.c",ARAC)

//#define MAX_FCB_HANDLES 32

file_info *head;
fd_list descriptor_list[MAX_FILES_LIST];
file_info Fcb_HandleList[ MAX_FCB_HANDLES ];

static void *filedb_critical_sem = NULL;


PRVFUNC file_info* GetFCBHandle( void );
PRVFUNC file_info* GetFCBHandle( void );
/*PRVFUNC XLONG Display(void);*/


PUBFUNC XLONG GetFreeDescriptor(void)
{
	XDEBUG_DEFINE_FUNC(GetFreeDescriptor)

	XLONG i = 0;

	XDEBUG_APIENTER_0(0u,"GetFreeDescriptor"); 

	for(i = 0; i < MAX_FILES_LIST; i++)
	{
		if (descriptor_list[i].is_free)
		{
			descriptor_list[i].is_free = 0;
			return (descriptor_list[i].descriptor);
		}
	}
	return -1;
}

PUBFUNC XLONG SetDescriptorFree(XLONG fd)
{
	XDEBUG_DEFINE_FUNC(SetDescriptorFree)

	XLONG i = 0;

	XDEBUG_APIENTER_1(0u,"SetDescriptorFree %d",fd); 

	for(i = 0; i < MAX_FILES_LIST; i++)
	{
		if (descriptor_list[i].descriptor == fd)
		{
			descriptor_list[i].is_free = 1;
			break;
		}
	}
	return 0;
}

PUBFUNC void FileDbInit(void)

{
	XDEBUG_DEFINE_FUNC(FileDbInit)

	XLONG i = 0,ret=0;

	XDEBUG_APIENTER_0(0u,"FileDbInit"); 

	ret = X_NDS_OS_CreateSemaphore(&filedb_critical_sem ,1);

	if(ret)
	{
		XDEBUG_LOW_REPORT_1(0u,"Create semaphore failed %d",ret);
	}

	for(i = 0; i < MAX_FILES_LIST; i++)
	{
		descriptor_list[i].is_free = 1;
		descriptor_list[i].descriptor = (BASE_DESCRIPTOR+i);
	}
	FcbHandleInit();
}

#if 0 /*TODO:The below function was not called from anywhere*/
PRVFUNC XLONG Display(void)
{
	XDEBUG_DEFINE_FUNC(Display)

	file_info *temp;

	XDEBUG_APIENTER_0(0u,"Display"); 

	for(temp = head ; temp != NULL; temp = temp->next)
	{
		XDEBUG_LOW_REPORT_3(0u,"file_name %s file_des %d file_mode %d\n\r", temp->file_name,temp->fd, temp->mode);
	}
	return 0;
}
#endif /* 0 */

PUBFUNC XLONG AddFcbToList(file_info *fcb)
{
	XDEBUG_DEFINE_FUNC(AddFcbToList)

	file_info *temp, *new;
	XLONG FcbHandle;
	XLONG ReturnValue = -1,ret = 0;
	
	XDEBUG_APIENTER_1(0u,"AddFcbToList %d",fcb); 

	if ( NULL == fcb )
	{
		XDEBUG_LOW_REPORT_0(0u,"NULL fcb");
		XDEBUG_ASSERT_ZERO("Function called with NULL value");
		return ReturnValue;
	}

	ret = X_NDS_OS_RequestSemaphore(filedb_critical_sem);

	if( ARA_OK == ret )
	{
		new = GetFCBHandle();

		if( NULL != new )
		{
			FcbHandle = new->HandleIndex;
			
			XDEBUG_LOW_REPORT_2(0u,"Allocated Index %d Addr %d",FcbHandle,new );
			
			fcb->prev=NULL;
			fcb->next=NULL;
			memcpy( new,fcb, sizeof( file_info ) );
			
			new -> HandleIndex 	= FcbHandle;
			new -> fd 			= GetFreeDescriptor( );
			
			if ( -1 != new -> fd )
			{
				if ( head == NULL )
				{
					head = new;
				}
				else
				{
					for ( temp = head; temp->next != NULL ; temp = temp->next);

					temp->next = new;
					new->prev  = temp;
				}
				ReturnValue = new->fd;
			}
			else
			{
				ReleaseFCBHandle( new );
				XDEBUG_LOW_REPORT_0(0u,"GetFreeDescriptor Failed" );
			}
		}
		X_NDS_OS_ReleaseSemaphore(filedb_critical_sem); 
	}
	else
	{
		XDEBUG_LOW_REPORT_1(0u,"Request semaphore Failed %d",ret );
	}
	return ReturnValue;
}

PUBFUNC XLONG RemoveFcbFromList(XLONG fd)
{
	XDEBUG_DEFINE_FUNC(RemoveFcbFromList)

	file_info *temp;
	XLONG ret = 0;
	
	XDEBUG_APIENTER_1(0u,"RemoveFcbFromList %d",fd ); 
	
	ret = X_NDS_OS_RequestSemaphore(filedb_critical_sem);

	if( ARA_OK == ret )
	{
		for(temp = head ; temp != NULL ; temp = temp->next)
		{
			if(temp->fd == fd)	
			{
				if (temp->prev == NULL)
				{
					head = temp->next;

					if (head)
						head->prev = NULL;
				}
				else
				{
					temp->prev->next = temp->next;
					if (temp->next != NULL)
						temp->next->prev = temp->prev;
				}
#if 0
				free(temp);
#else
				ReleaseFCBHandle( temp );
#endif
				SetDescriptorFree(fd);
				X_NDS_OS_ReleaseSemaphore(filedb_critical_sem); 
				return 0;
			}
		}

		X_NDS_OS_ReleaseSemaphore(filedb_critical_sem); 
		
	}
	else
	{
		XDEBUG_LOW_REPORT_1(0u,"Request semaphore Failed %d",ret );
	}
	return -1;
}


PUBFUNC file_info * FdCheck(XLONG fd)
{
	XDEBUG_DEFINE_FUNC(FdCheck)

	file_info *temp;

	XDEBUG_APIENTER_1(0u,"FdCheck %d",fd ); 

	for(temp = head ; temp != NULL ; temp = temp-> next)
	{
		if(temp->fd == fd)	
			return temp;
	}

	return NULL;
}



PUBFUNC XLONG FcbHandleInit(void)
{
	XDEBUG_DEFINE_FUNC(FcbHandleInit)

	XLONG counter;

	XDEBUG_APIENTER_0(0u,"FcbHandleInit"); 
	head = NULL;
	for (counter = 0; counter < MAX_FCB_HANDLES;counter++)
	{
		Fcb_HandleList[counter].HandleIndex = -1;
	}	
	return 0;
}


PRVFUNC file_info* GetFCBHandle( void )
{
	XDEBUG_DEFINE_FUNC(GetFCBHandle)

	XLONG counter;

	XDEBUG_APIENTER_0(0u,"GetFCBHandle"); 
		
	for(counter = 0; counter < MAX_FCB_HANDLES;counter++)
	{
		if ( Fcb_HandleList[counter].HandleIndex == -1)
		{
			Fcb_HandleList[counter].HandleIndex = counter;
			return &Fcb_HandleList[counter];
		}
	}
	return NULL;
}


PUBFUNC XLONG ReleaseFCBHandle( file_info *FcbHandle )
{
	XDEBUG_DEFINE_FUNC(ReleaseFCBHandle)

	XLONG RetVal = -1;

	XDEBUG_APIENTER_1(0u,"ReleaseFCBHandle %d",FcbHandle); 
	

	if( NULL != FcbHandle )
	{
		if( FcbHandle -> HandleIndex >= MAX_FCB_HANDLES || FcbHandle -> HandleIndex < 0 )
		{
			XDEBUG_LOW_REPORT_2(0u,"Invalid FCB handle = %d IDX =%d",FcbHandle,FcbHandle -> HandleIndex);
		}
		else
		{
			FcbHandle -> HandleIndex  = -1;
			RetVal = 0;
		}
	}
	else
	{
		XDEBUG_LOW_REPORT_1(0u,"Invalid FCB handle = %d",FcbHandle);
	}
	return RetVal;
}
