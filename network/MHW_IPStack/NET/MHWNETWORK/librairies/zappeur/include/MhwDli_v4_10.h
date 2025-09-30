#ifndef  _MHWDLI_V4_10_H_
#define  _MHWDLI_V4_10_H_

#include <MhwTypes.h>
#include <MhwDli_Constants.h>

/************************************************
 * Some capabilities depending of the DLI version
 ************************************************/

/* Generic */
#undef	DLI_CAN_USE_V3_ERROR_CODE
#define DLI_CAN_USE_DEVICE_MANAGER_VERSION
#define DLI_CAN_USE_PRIVATE_PARTITION

/* Debug */
#define	DLI_CAN_USE_INIT_TRACE

/* Memory */
#define	DLI_CAN_USE_GET_DYNAMIC_MEM

/* GRL functions */
#define DLI_CAN_USE_GRL_FUNCS
#define DLI_OSD_MAX_COLORS	256

/* Backup (FLASH) */
#undef	DLI_CAN_USE_BACKUP_STRUCT
#define	DLI_BACKUP_DEFAULT_PAGE_NUMBER	30
#undef	DLI_CAN_USE_BACKUP_SECTOR_ERASE
#undef	DLI_CAN_USE_BACKUP_SECTOR_WRITE

/* CA device */
#define DLI_CAN_USE_CA_DEVICE
#undef  DLI_CAN_USE_CA_DEL_ALL_ECM
#define DLI_CA_SYSTEM_IS_MEDIAGUARD

/* MLOAD and NET MLOAD device */
#undef  DLI_CAN_USE_NET_MLOAD
#define DLI_CAN_USE_MLOAD_MODULE_LOAD
#define DLI_CAN_USE_MLOAD_DESCRAMBLER_ID
#define DLI_CAN_USE_MLOAD_CRC32_CHECK

/* Power device */
#define DLI_CAN_USE_POWER_ON_WRT_CONFIG
#define DLI_CAN_USE_POWER_ON_CONFIG_INFO
#define DLI_CAN_USE_POWER_RESET
#undef DLI_CAN_USE_POWER_ECO
#undef DLI_CAN_USE_POWER_ON_CONFIG_INFO_SWITCH_STATE

/* Service Device */
#define DLI_CAN_USE_SERVICE_DESCRAMBLER_ID
#define DLI_CAN_USE_SERVICE_STATUS
#define DLI_CAN_USE_SERVICE_PCR_SYNCHRO
#define DLI_CAN_USE_SERVICE_ANTI_COPY
#undef DLI_CAN_USE_SERVICE_CAPTION
/*#undef DLI_CAN_USE_SERVICE_SUBTITLES_AS_CAPTION*/ /* Not used anymore */

/* Tuner Device */
#define DLI_CAN_USE_TUNER_DEMOD_INFO
/* #define DLI_CAN_USE_TUNER_SYMBOL_RATE */
#undef DLI_CAN_USE_TUNER_SYMBOL_RATE
#define DLI_CAN_USE_TUNER_BER_INFO
#undef  DLI_CAN_USE_TUNER_POLAR_AUX_ALIM_INFO
#define DLI_CAN_USE_TUNER_IQMODE_RF_INFO
#undef  DLI_CAN_USE_TUNER_DUAL_MODE

/* Loader device */
#define DLI_CAN_USE_LOADER_DEVICE

/* Serial and Parallel device */
#define DLI_SERIAL_HAS_MORE_RATES
#define DLI_CAN_USE_SERIAL_SET_LINK
#define DLI_PARALLEL_CAN_USE_BIG_BUFFER
#define DLI_PARALLEL_SHOULD_SET_UP

/* Sound device */
/* Not supported but support the Audio device */
#undef DLI_CAN_USE_SOUND_DEVICE

/* Audio device */
#define DLI_CAN_USE_AUDIO_PROLOGIC
#define DLI_CAN_USE_AUDIO_DIGITAL_OUTPUT

/* Picture device */
#define DLI_CAN_USE_PICTURE_DEVICE
#define DLI_CAN_USE_PICTURE_FACTOR_MODE
#undef DLI_CAN_USE_PICTURE_RECT_MODE  
#undef DLI_CAN_USE_PICTURE_XSTEP_MODE /* To verify */
#undef DLI_CAN_USE_PICTURE_YSTEP_MODE /* To verify */
#define DLI_CAN_USE_PICTURE_PNG 
#define DLI_CAN_USE_PICTURE_MPG 
#undef DLI_CAN_USE_PICTURE_GIF 
#undef DLI_CAN_USE_PICTURE_JPG 
#undef DLI_CAN_USE_PICTURE_TILING

/* Graphic device */
#define DLI_CAN_USE_GRAPHIC_DEVICE
#define DLI_CAN_USE_GRAPHIC_FACTOR_MODE /* To verify */
#define DLI_CAN_USE_GRAPHIC_RECT_MODE   /* To verify */
#undef DLI_CAN_USE_GRAPHIC_XSTEP_MODE   /* To verify */
#undef DLI_CAN_USE_GRAPHIC_YSTEP_MODE   /* To verify */
#define DLI_CAN_USE_GRAPHIC_PNG 
#undef DLI_CAN_USE_GRAPHIC_MPG 
#undef DLI_CAN_USE_GRAPHIC_GIF 
#undef DLI_CAN_USE_GRAPHIC_JPG

/* Clock device */
#ifdef   DLI_CAN_USE_CLOCK_DEVICE
#error DLI_CAN_USE_CLOCK_DEVICE has been already defined out of the DLI include file.
#else
#define DLI_CAN_USE_CLOCK_DEVICE
#endif
#define DLI_CAN_USE_CLOCKALARM_DEVICE


/**********************************************
 * Function names changing between DLI versions
 **********************************************/

#define KEYBOARD_EVENT_FUNCTION	mhwKeyboardEvt
#define GEST_EVENT_FUNCTION		mhwDeviceEvt

#define	EVT_EXT_FUNCTION		mhwEvtCatch
#define EVT_SETUP_FUNCTION		mhwEvtSetup

/*************************
 * DLI interface functions
 *************************/

extern void  EVT_EXT_FUNCTION(int tw);

extern Int16  GEST_EVENT_FUNCTION(Int16 prio,
										Int32 code_id,
										Int32 client_id,
										Int32 param1,
										Int16 param2);
extern Int16 KEYBOARD_EVENT_FUNCTION (Int32 keypress, Int32 keycode);

extern int	  EVT_SETUP_FUNCTION(long mechanism);

extern int    ChangeControlWords(char TAE,
									   char *MICP,
									   char *MICI,
									   long *Error_Code);

/*
  Description : This procedure is used to obtain the available memory zone.
  
  Input Parameters:
  Size :	Number of bytes required by the application engine.
  Base :	Address of the first byte of the memory zone.
  Memsize :	Size of the memory zone.
  
  Error_Code: 
  E_NO_MEMORY		Not enough memory.
  W_ALREADY_DONE	Call already made, the command is ignored.
  0			Procedure completed.
*/

extern Int32  Set_Memref(Int32  Size,
							   char** Base,
							   Int32* Memsize,
							   Int32* Error_Code						);


/*
  Description : This function asks to partition the public buffer area.
  
  Input Parameters:
  Outline_structure : Address of the structure which describes the buffer area partitioning.
  
  Error_Code: 
  E_NO_MEMORY		Not enough memory available for partitioning buffer area.
  W_ALREADY_DONE	Already done, command ignored.
  E_BAD_PARAMETER	An input parameter is not correct.
  0			Procedure completed.
*/

extern Int32  Set_Buffer_outline(char*  Outline_structure,
									   Int32* Error_Code);


/*
  Description : This function allows to get the memory available for private buffer area partition.
  
  Input Parameters:
  Mem_ptr:	Point to the address of the first byte of the memory zone.
  Size:		Return the size of this memory zone.
  
  Error_Code: 
  E_NO_OUTLINING	No public partition made.
  0			Procedure completed.
*/

extern Int32  Get_Dynamic_Mem(char** Mem_ptr,
									Int32* Size,
									Int32* Error_Code);


/*
  Description : Informs the application of the partition of the public buffer area.
  
  Outline_structure: Address of the variable containing the address of the structure which describes the present buffer area partition. This buffer shall be allocated in the public buffer area.
  
  Error_Code: 
  E_NO_OUTLINING	No buffer partitioning available.
  E_RESSOURCE_BUFFER	No more buffers in the public buffer area are available for the request.
  0			Procedure completed.
*/

extern Int32  Get_Buffer_outline(char** Outline_structure,
									   Int32* Error_Code);


/*
  Description : Informs the application of the partition of the client'private buffer area.
  
  Input Parameters:
  Client_id : Indicate the client ID who has partitioned the private buffer area.
  
  Output Parameters:
  Outline_structure: Address of the variable containing the address of the structure which describes the present buffer area partition. This buffer shall be allocated in the private buffer area.
  
  Error_Code: 
  E_CLIENT_UNKNOWN	The input client is not valid.
  E_NO_OUTLINING	No buffer partitioning available for this client.
  E_RESSOURCE_BUFFER	No more buffers in the private buffer area are availablefor the request.
  0			Procedure completed.
*/

extern Int32  Get_Buffer_Partition (Int32  Client_id,
										  char** Outline_structure,
										  Int32* Error_Code);


/*
  Description : Informs the maximum number of buffers used in a pool of the public buffer area since its partition (after the call to Set_Buffer_outline()).

  Input Parameters:
  Buffer_Size: Size in bytes of the buffers in a pool.
  
  Output Parameters:
  Nb_Buffer:		Number of buffers in the pool.
  Nb_Max_Buffer:	Maximum number of buffers used after the partitioning.

  Error_Code: 
  E_BAD_POOL	The specified Buffer_Size does not exist.
  (*)E_NO_OUTLINING	No public buffer partitionning available.
  0		Procedure completed.
*/

extern Int32  Pool_Info(Int32  Buffer_Size,
							  Int32* Nb_Buffer,
							  Int32* Nb_Max_Buffer,
							  Int32* Error_Code);


/*
  Description : Informs the maximum number of buffers used in a pool of the client's private buffer area since its partition (after the call to Device_Open_Channel_Partition()).
  
  Input Parameters:
  Client_id:	Indicate the client ID who made the private partition.
  Buffer_Size:	Size in bytes of the buffers in a pool.
  
  Output Parameters:
  Nb_Buffer:		Number of buffers in the pool.
  Nb_Max_Buffer:	Maximum number of buffers used after the partitioning.
  
  Error_Code: 
  E_CLIENT_UNKNOWN	The client is not valid.
  E_NO_OUTLINING	No private buffer area existed for the client.
  E_BAD_POOL		The specified Buffer_Size does not exist.
  0			Procedure completed.
*/

extern Int32  Pool_Info_Partition(Int32  Client_id,
										Int32  Buffer_Size,
										Int32* Nb_Buffer,
										Int32* Nb_Max_Buffer,
										Int32* Error_Code);


/*
  Description : The client requests the memory manager to allocate a buffer from the public or private partition area.
  
  Input Parameters:
  Client_Id:	Client number allocated by the device manager.
  Data_Length:	Length in bytes needed in the data zone.
  Lock_Flag:	Indicates if the buffer needs locking or not.
  
  Output Parameters:
  Buffer_Adr:	Address of the variable containing the address of the buffer da/ta zone allocated by the device manager. The memory manager must write the address of the buffer at the location pointed to by this parameter.
  
  Error_Code:			
  E_CLIENT_UNKNOWN	Client unknown.
  E_SIZE_BUFFER		Length requested is too great or null.
  E_RESSOURCE_BUFFER	No buffer available.
  0			Procedure completed.
*/

extern Int32  Device_Alloc_Buffer(Int32  Client_Id,
										Int32  Data_Length,
										Int32  Lock_Flag,
										char** Buffer_Adr,
										Int32* Error_Code);


/*
  Description : Requests the device manager to lock or unlock a buffer after its allocation.
  
  Input Parameters:
  Client_Id:	Client number allocated by the device manager.
  Lock_Flag:	Indicates if the buffer needs to be locked or not.
  Buffer_Adr:	Address of the allocated buffer or the corresponding handle.
  
  Error_Code:			
  W_CLIENT_UNKNOWN	Client unknown.
  W_BUFFER_UNKNOWN	Buffer not allocated by the manager.
  0			Procedure completed.
*/

extern Int32  Device_Lock_Buffer(Int32  Client_Id,
									   Int32  Lock_Flag,
									   char*  Buffer_Adr,
									   Int32* Error_Code);


/*
  Description : Allows deallocation of any buffer allocated in the buffer partition area.
  
  Input Parameters: 
  Client_Id:	Client number allocated by the device manager. 
  Buffer_Adr:	Address of the allocated buffer.
  
  Error_Code:			
  W_CLIENT_UNKNOWN	Client unknown.
  W_BUFFER_UNKNOWN	Buffer does not exist.
  E_BUFFER_USED		Buffer being used by a device.
  0			Procedure completed.
*/

extern Int32  Device_Free_Buffer(Int32  Client_Id,
									   char*  Buffer_Adr,
									   Int32* Error_Code);


/*
  Description : Obtains the number of free buffers, given a length (in bytes) needed for data.
  
  Input Parameters:
  Client_Id:	Client number allocated by the device manager.
  Data_Length:	Length in bytes of the data to be held.
  
  Output Parameters:
  Buffer_Number:	Address of the memory zone containing the result.
  
  Error_Code:			
  W_CLIENT_UNKNOWN	Client unknown.
  W_BUFFER_UNKNOWN	No buffer exists with the inquired data length.
  0			Procedure completed.
*/

extern Int32  Device_Info_Free_Buffer(Int32  Client_Id,
											Int32  Data_Length,
											Int32* Buffer_Number,
											Int32* Error_Code);


/*
  Description : Obtains the list of buffer addresses allocated by the memory manager.
  
  Input Parameters:
  Client_Id:	Variable containing the client number allocated by the device manager. If the client does not exist, an error code is returned but the procedure is completed.
  
  Output Parameters:
  Answer_Buffer:	Address of the variable containing the address of the buffer data zone allocated by the manager. The device manager must write the address of the buffer at the location pointed to by this parameter.
  
  Error_Code:			
  W_CLIENT_UNKNOWN	Client unknown, the device manager sends the result to the application.
  E_RESSOURCE_BUFFER	No buffer available (Answer_Buffer is a NULL pointer).
  0			Procedure completed.
*/

extern Int32  Device_Info_Alloc_Buffer(Int32  Client_Id,
											 char** Answer_Buffer,
											 Int32* Error_Code);


/*
  Description : Returns the size of a given buffer.
  
  Input Parameters:
  Buffer_Adr:		Buffer address.
  
  Output Parameters:
  Buffer_Size:		Size in bytes of the buffer, or 0 if the buffer does not exist.
*/

extern Int32  Get_Buffer_Size(char*  Buffer_Adr,
									Int32* Buffer_Size);


/*
  Description : Declares a client to the device manager. For each call, the manager attributes a unique client number. This client number should then be used for any access to the manager or the device.
  
  
  Output Parameters:
  Client_Id:	Address of the variable containing the client number allocated by the device.
  
  Error_Code:			
  E_CLIENT_MAX	The number of clients possible has been reached.
  0		Procedure completed.
*/

extern Int32  Device_Open_Channel(Int32* Client_Id,
										Int32* Error_Code);


/*
  Description : This function declares a client to the device manager, and partitions a private buffer area for this client.
  
  Input Parameters:
  Mem_ptr:		The address of the memory zone to be partionned for the client. 
  Size_in:		The memory size of the memory zone pointed to by Mem_ptr.
  
  Outline_structure:	Address of the structure which describes the buffer area partitioning.
  Output Parameters:
  Size_out:	Returned to the real partitioned memory zone size.
  Client_id:	The client ID allocated by the device manager.
  
  Error_Code:			
  E_CLIENT_MAX		The number of clients has been reached.
  E_NO_MEMORY		No memory available for the partition.
  E_BAD_SIZE	        The request size is not correct.
  E_BAD_PARAMETER	A partition parameter is incorrect.
  E_OVERLAP		There are partitioned areas overlapped.
  0			Procedure completed.
*/

extern Int32  Device_Open_Channel_Partition(char*  Mem_ptr,
												  Int32  Size_in,
												  char*  Outline_structure,
												  Int32* Size_out,
												  Int32* Client_id,
												  Int32* Error_Code);


/*
  Description : Takes clients off the device manager's list.
  
  
  Input Parameters:
  Client_Id:	Client number allocated by the device manager.
  
  Error_Code: 			
  W _CLIENT_UNKNOWN	Client unknown to the device manager.
  0			Procedure completed.
*/

extern Int32  Device_Close_Channel(Int32  Client_Id,
										 Int32* Error_Code);


/*
  Description : Obtains information about a device.

  Input Parameters:
  Client_Id:	Client number allocated by the device manager.
  Device_Id:	Device identification number.

  Output Parameters:
  Info:	(See description.)

  Error_Code: 			
  W_CLIENT_UNKNOWN	Client unknown to the manager.
  E_PERIPH_UNKNOWN	Device unknown.
  0			Procedure completed.
*/

extern Int32  Device_Info(Int32  Client_Id,
								Int32  Device_Id,
								char*  Info,
								Int32* Error_Code);


/*
  Description : Obtains information about the device manager version.
  
  Input Parameters:
  Client_Id:	Client number allocated by the device manager.

  Output Parameters:
  Info:	(See description.)
  
  Error_Code: 			
  W_CLIENT_UNKNOWN	Client unknown to the manager.
  0			Procedure completed.
*/

extern Int32  Device_Manager_Info(Int32  Client_Id,
										char*  Info,
										Int32* Error_Code);


/*
  Description : Obtains information about the devices list available.

  Input Parameters:
  Client_Id:	Client number allocated by the device manager.

  Output Parameters:
  Info: (See description.)

  Error_Code:
  W_CLIENT_UNKNOWN	Client unknown to the manager.
  0					Procedure completed.
*/

extern Int32  Device_Info_List(Int32  Client_Id,
									 char  *Info,
									 Int32 *Error_Code);


/*
  Description : Declares a client to a device.
  
  Input Parameters:
  Client_Id:	Client number allocated by the device manager.
  Device_Id:	Device identification. Device_Id is the same for all the device's clients.

  Error_Code:			
  E_CLIENT_UNKNOWN	The client does not exist.
  E_PERIPH_UNKNOWN	The device does not exist.
  E_CLIENT_MAX		The possible number of client has been reached.
  W_ALREADY_DONE	Device already opened by the client.
  0			Procedure completed.
*/

extern Int32  Device_Open_Device(Int32  Client_Id,
									   Int32  Device_Id,
									   Int32* Error_Code);


/*
  Description : Takes clients off the device's client list.
  
  Input Parameters:
  Client_Id:	Client number allocated by the device manager.
  Device_Id:	Device identification.

  Error_Code:			
  W_CLIENT_UNKNOWN	The client does not exist.
  W_PERIPH_UNKNOWN     	The device does not exist. Device not opened by the client.
  0			Procedure completed.
*/

extern Int32  Device_Close_Device(Int32  Client_Id,
										Int32  Device_Id,
										Int32* Error_Code);


/*
  Description : Allows a client to declare itself receiver of an unexpected event from a device.
  
  Input Parameters:
  Client_Id:		Client number attributed by the device manager.
  Device_Id:		Identification of the device.
  Event_Cmde:	
  GET_EVENT		Command to enable the sending of an unexpected event.
  RET_EVENT		Command to disable the sending of an unexpected event.
  Event_Code:		Unexpected event code.
  Event_priority:	Priority between 0 and 4 (4 = max. priority, 0 = min. priority).
  
  Error_Code: 			
  E_CMDE_UNKNOWN	Command unknown (different from GET_EVENT and RET_EVENT). See the following section.
*/


extern Int32  Device_Event(Int32  Client_Id,
								 Int32  Device_Id,
								 Int32  Event_Cmde,
								 Int32  Event_Code,
								 Int32  Event_Priority,
								 Int32* Error_Code);


/*
  Description : Allows synchronous access to a device.
  
  Input Parameters:
  Client_Id:	Client number attributed by the device manager.
  Device_Id:	Device identification.
  Call_Cmde:	Type of operation to be done. This depends on the device.
  Em_Adr:	Address of input data.
  Rec_Adr:	Address of output data.
  
  Output Parameters:
  Call_Report:	Report for the run specific to the device.
  
  Error_Code: 			
  E_CLIENT_UNKNOWN	Client unknown. Device not open by the client.
  E_PERIPH_UNKNOWN   	Device unknown.
  E_FIFO_UNKNOWN   	If the command is able to work in FIFO mode, this 
  error code signals the application that the Fifo_number identifier does not exist.
  E_CMDE_UNKNOWN	Command unknown.
  E_FIFO_USED	A reading or error writing process is already pending for this FIFO.
  E_REPORT_PERIPH	Error specific to the device; consult Call_Report.
  0 			Procedure completed.
*/

extern Int32  Device_Call(Int32  Client_Id,
								Int32  Device_Id,
								Int32  Call_Cmde,
								char*  Em_Adr,
								char*  Rec_Adr,
								Int32* Call_Report,
								Int32* Error_Code);


/*
  Description : Instigates an asynchronous I/O.
  
  Input Parameters:
  Client_Id:		Client number attributed by the device manager.
  Device_Id:		Device identification.
  IO_Cmde:		Type of I/O to be done.
  Event_Code:		Event code associated with the end of an operation. This parameter is sent by the client to the device.
  Event_Priority:	Priority associated with an event with the end of an exchange (0 to 4):0 = minimum priority, 4 = maximum priority
  Em_Adr:		Address of the input data.
  Rec_Adr:		Address of the output data.

  Output Parameters:
  IO_Report:		Report on the run specific to the device.
  
  Error_Code:		
  E_CLIENT_UNKNOWN	Client unknown. Device not open by the client.
  E_PERIPH_UNKNOWN	Device unknown.
  E_FIFO_UNKNOWN   	If the command is able to work in FIFO mode, this 
  error code signals the application that the Fifo_number identifier does not exist.
  E_FIFO_USED	A reading or error writing process is already pending for this FIFO.
  E_CMDE_UNKNOWN	Command unknown.
  E_BAD_EVT_IO	        Event_Code is smaller than 0x0200.
  E_PRIORITE_UNKNOWN	Priority unknown.
  E_REPORT_PERIPH	Error specific to the device; consult IO_Report.
  0 			Procedure completed.
*/

extern Int32  Device_Io(Int32  Client_Id,
							  Int32  Device_Id,
							  Int32  IO_Cmde,
							  Int32  Event_Code,
							  Int32  Event_Priority,
							  char*  Em_Adr,
							  char*  Rec_Adr,
							  Int32* IO_Report,
							  Int32* Error_Code);


/*
  Description : Declares a connection to the stream handler of the device manager. For each call, the stream handler attributes a unique connect number. This connect number should then be used for any access to the stream handler.
  
  Input Parameters:
  Client_Id:	       	Client number allocated by the device manager.
  Device_Id_Src:       	Source device identification. 
  Stream_Id_Src:       	Source stream_Id identification.
  Device_Id_Dest:      	Destination device identification.
  Stream_Id_Dest:	Destination Stream_Id identification.
  Peak_Rate:	       	Minimum peak rate for the connection in Kbit/s
  
  Output Parameters:
  Connect_id:	       	The connect ID allocated by the stream handler for the connection.
  
  Error_Code:			
  E_CLIENT_UNKNOWN	The client does not exist.
  E_PERIPH_UNKNOWN	The source or destination device does not exist.
  E_STREAM_UNKNOWN	The source stream_id or the destination stream_id does not exist.
  E_CONNECT_MAX		The possible number of connection has been reached.
  W_ALREADY_DONE	A connection with the same parameters is already existing. The same stream_id_src is already involved in another connection as source. The same stream_id_dest is already involved in another connection as destination.
  
  E_NO_MEMORY		Not enough memory.
  0 			Procedure completed.
*/

extern Int32  Device_Set_Connect(Int32  Client_Id,
									   Int32  Device_Id_Src,
									   Int32  Stream_Id_Src,
									   Int32  Device_Id_Dest,
									   Int32  Stream_Id_Dest,
									   Int32  Peak_Rate,
									   Int32* Connect_id,
									   Int32* Error_Code);


/*
  Description : Takes a connection off the stream handler's list.
  
  Input Parameters:
  Client_Id:	Client number allocated by the device manager.
  Connect_id:	The connect ID allocated by the stream handler for the connection.

  Error_Code: 			
  W_CLIENT_UNKNOWN	Client unknown to the device manager. 
  W_CONNECT_UNKNOWN 	Connection unknown to the stream handler.
  0			Procedure completed.
*/


extern Int32 Device_Release_Connect(Int32	 Client_Id, 		
									Int32	 Connect_id,
									Int32* Error_Code);



/*
  Description : Obtains the list of current connections managed by the stream handler at the moment of the call.
  
  Input Parameters:
  Client_Id:		Client number allocated by the device manager.

  Output Parameters:
  Answer_Buffer:	Address of the variable containing the address of the buffer data zone allocated by the manager. The device manager must write the address of the buffer at the location pointed to by this parameter.
  
  Error_Code:			
  W_CLIENT_UNKNOWN	Client unknown, the stream handler sends the result to the application.
  E_RESSOURCE_BUFFER	No buffer available (Answer_Buffer is a NULL pointer).
  0 			Procedure completed.
*/

extern Int32  Device_Info_Connect(Int32  Client_Id,
										char** Answer_Buffer,
										Int32* Error_Code);



/*
 * The following functions are specified in Mhw_Toolbox DLI module
 */
extern Int32  GetTickTime(Int32* tick);
extern Int32  Cold_Start_Info(Int32* errorCode);
extern Int32  Warm_Start_Info(Int32* errorCode);

extern Int32  InitTrace(char* Buffer_Option, Int32* Error_Code);
extern Int32  proc(char*);

#endif /*_MHWDLI_V4_10_H_*/
