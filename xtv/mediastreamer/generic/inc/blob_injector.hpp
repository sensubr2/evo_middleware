/* 
   Copyright (c) NDS Limited 2005 
   P R O P R I E T A R Y  & C O N F I D E N T I A L 
   The copyright of this code and related documentation together with 
   any other associated intellectual property rights are vested in 
   NDS Limited and may not be used except in accordance with the terms 
   of the licence that you have entered into with NDS Limited. 
   Use of this material without an express licence from NDS Limited 
   shall be an infringement of copyright and any other intellectual 
   property rights that may be incorporated with this material. 
*/

/** @addtogroup blob_injector blob_injector
 * @{
 */
/**
 * 
 * @file   blob_injector.hpp
 * @author Amiel Fisher
 * @date   Wed Feb 22 16:19:10 2012
 * 
 * @brief  
 * 
 * 
 * <b>Module's FSM:</b> 
 * 
 *  \htmlonly <a href="../../low_level_design/blob_injector.mdl"> Link to FSM diagram </a> \endhtmlonly
 */
/*****************************************************************************/

#ifndef BLOB_INJECTOR_H
#define BLOB_INJECTOR_H

typedef void (*NFYBlobReady)(void*      user_data,
			     MS_STATUS  ms_status);

/***************************************************************************** \
  	\Include files
\*****************************************************************************/

extern "C" {
#include "frontend_server.h"
#include "ms.h" /* forMS_EncryptDataBlob */
}

/* project include files */
#include "srcpush.hpp"
#include "event_mgr.hpp"
#include "destpush.hpp"

/*****************************************************************************	\
  \Definitions
\*****************************************************************************/
#define MAX_BLOBS_NUM 1  /*should be then the bolobs type supported as in some cases we're preparing the next blob before the current blob was completely injected and removed from the queue to save time */
#define MAX_RECORDING_PAT_PMT_LENGTH (6+1)*188 /* 6 packets for PMT (PMT section length has 10 bits, so it can be maximum 6 packets) 
						  and 1 packet for PAT as in recording we have only 1 program so it'll never be larger than 1 packet */

#ifdef __cplusplus

namespace MSCPP
{

/* position_tracker filter object */
    class BLOB_INJECTOR_FILTER : public MS_FILTER, public MS_SRC_PUSH, public MS_DEST_PUSH
    {
    public:
	/*<<<<<<<<<<<<<<<<<<<<<<<< virtual methods inherited from MS_FILTER >>>>>>>>>>>>>>>>>*/
	virtual void AttachFilter(_in_ ITEM                 	*p_item,
				  _in_ ATTACH_FILTER_TYPE    	 type,
				  _in_ void          		*p_other);
	virtual void DetachFilter(_in_ ITEM                 	*p_item,
				  _in_ ATTACH_FILTER_TYPE    	 type);
	virtual MS_FILTER 					*GetSource(_in_ ITEM       *p_item);
	virtual MS_FILTER 					*GetDest(_in_ ITEM         *p_item);
	virtual void         					 Command(_in_ CMD          *p_cmd) ;
	
	/*<<<<<<<<<<<<<<<<<<<<<<<< virtual methods inherited from MS_SRC_PUSH >>>>>>>>>>>>>>>>>*/
	virtual void AttachDest(_in_ ITEM         	*p_item,
				_in_ MS_DEST_PUSH 	*p_dest);
	
	virtual void 	DetachDest(_in_ ITEM        *p_item);
	
	virtual MS_FILTER 	*SrcPushCast2Filter();
	MS_SRC_PUSH 	*SrcPushCast2SrcPush();
	
	virtual void Command(_in_ MS_DEST_PUSH 	*p_caller,
			     _in_ const SRC_CMD     *p_command);
	
	virtual void QueryProp(_in_ MS_DEST_PUSH       	*p_caller,
			       _in_out_  SRC_PUSH_QUERY     *p_query);
	
	virtual void SetThreshold(_in_ MS_DEST_PUSH *p_caller,
				  _in_ XULONG        num_bytes);
	
	virtual void DataWasRead(
	    _in_ MS_DEST_PUSH                	*p_caller,
	    _in_ MS_STATUS                  	 ms_status,
	    _in_ const SRC_PUSH_DATA_WAS_READ_INFO 	*p_info);
	
	virtual void EmptyBuffersDone(
	    _in_ MS_DEST_PUSH   	*p_caller,
	    _in_ MS_STATUS       	 ms_status);
	/*<<<<<<<<<<<<<<<<<<<<<<<< virtual methods inherited from MS_DEST_PUSH >>>>>>>>>>>>>>>>>*/
	virtual void AttachSource(
	    _in_ ITEM         	*p_item,
	    _in_ MS_SRC_PUSH 	*p_src);
	
	virtual void DetachSource(
	    _in_ ITEM       *p_item);
	
	virtual MS_FILTER 	*DestPushCast2Filter();
	
	virtual void Command(
	    _in_ MS_SRC_PUSH  	*p_caller,
	    _in_ const DEST_CMD     *p_command);
	
	virtual void QueryProp(
	    _in_ MS_SRC_PUSH       	*p_caller,
	    _in_ DEST_QUERY        	*p_query);
	
	virtual void ReadNeeded(
	    _in_ MS_SRC_PUSH                	*p_caller,
	    _in_ const DEST_PUSH_READ_NEEDED_INFO 	*p_info);
	
	virtual void EmptyBuffers(
	    _in_ MS_SRC_PUSH   	*p_caller);
	
	virtual void 	CancelReadNeeded(_in_ MS_SRC_PUSH      *p_caller);
	/*<<<<<<<<<<<<<<<<<<<<<<<< class methods >>>>>>>>>>>>>>>>>*/
	static MS_STATUS 	Init(void);
	static void 	Term(void);
	static MS_STATUS 	DeclareMemory(int num_instances);
	BLOB_INJECTOR_FILTER(_in_ ITEM            	*p_item);
	~BLOB_INJECTOR_FILTER();   

	/*<<<<<<<<<<<<<<<<<<<<<<<< public methods to add blobs >>>>>>>>>>>>>>>>>*/
	MS_STATUS AddPmtToRecordedStream(char    		*p_pmt_section,
					 XULONG   		 pmt_section_size,
					 XULONG   		 pmt_pid,
					 XULONG   		 injection_frequency_milli,
					 MS_EncryptDataBlob 	 pmt_encryption_func,
					 void                   *p_user_data,
					 NFYBlobReady            blob_ready_cb);
	
    protected:

	typedef void (*BlobEncryptionDoneCb)(void  			*p_user_data,
					     BLOB_INJECTOR_FILTER       *p_blob_injector,
					     MS_STATUS 			 result);
	
	
	enum BLOB_INJECTOR_FSM_STATE
	{
	    E_FSM_STATE_INVALID,
	    E_FSM_STATE_IDLE,
	    E_FSM_STATE_WAIT_BLOBS_DATA_WAS_READ,
	    E_FSM_STATE_WAIT_PARTIAL_DATA_WAS_READ,
	    E_FSM_STATE_WAIT_FINAL_DATA_WAS_READ,
	    E_FSM_STATE_LAST
	};
	
	enum BLOB_INJECTOR_FSM_EVENT
	{
	    E_FSM_EVENT_INVALID,
	    E_FSM_EVENT_READ_NEEDED,
	    E_FSM_EVENT_DATA_WAS_READ,
	    E_FSM_EVENT_LAST
	};
	
	enum BLOB_TYPE
	{
	    E_BLOB_TYPE_INVALID,
	    E_BLOB_TYPE_ADD_PMT_TO_RECORDED_FILE,
	    E_BLOB_TYPE_LAST
	};
	
	struct BLOB_INFO
	{
	    BLOB_TYPE  	type;
	    char       *p_blob;
	    XULONG     	size;
	    /* the packet number the blob should be inserted in */
	    XI64       	packet_num_to_be_pushed64;
	};        
	
	struct BLOB_INJECTOR_FSM_DATA
	{
	    MS_STATUS   ms_status;
	    union
	    {
		DEST_PUSH_READ_NEEDED_INFO  	*p_read_needed_info;
		SRC_PUSH_DATA_WAS_READ_INFO 	*p_data_was_read_info;
	    }u;
	};
	
	enum BLOB_INJECT_MSG_TYPE
	{
	    BLOB_INJECT_MSG_TYPE_INVALID,
	    BLOB_INJECT_MSG_TYPE_ENCRYPT_BLOB,
	    BLOB_INJECT_MSG_TYPE_ENCRYPT_BLOB_DONE,
	    BLOB_INJECT_MSG_TYPE_LAST
	};

	struct BLOB_ENCRYPTION_INFO
	{
	    BLOB_INFO           	*p_blob_info;
	    XCONNECTION	         	 xcon;	/* needed for the encryption function (may be a non MS function) */
	    MS_EncryptDataBlob 	 	 blob_encrypt_func;	/* the function to be called to encrypt the blob */
	    BlobEncryptionDoneCb 	 done_cb;	/* CB to be called once the encryption is done */
	    void                	*p_user_data;
	};
	 

	struct BLOB_INJECTOR_REQUEST
	{
	    MS_STATUS            ms_status;

	    BLOB_INJECT_MSG_TYPE type;
	    union{
		BLOB_ENCRYPTION_INFO   encrypt_blob;
	    }u;    
	};
	
	/* no need to take care about ENDIAN, the c file serializes this data to avoid ENDIANS problems */
	struct TS_HEADER
	{
	    unsigned char 	sync_byte:8;

	    unsigned char 	error_indicator:1;
	    unsigned char 	payload_start_indicator:1;	/* pusi, indicate that this is start of  the PSI */
	    unsigned char 	transport_priority:1;	/* 1 means higher priority than other packets with the same PID */
	    unsigned char 	pid_a:5;

	    unsigned char 	pid_b:8;	/* pid length is 13 bytes, 5 were derfinded, this is the rest 8 */

	    unsigned char 	scrambled_control:2; /* '00' = Not scrambled. 
							'01' 	     = Reserved for future use,   
							'10' 	     = Scrambled with even key,   
							'11' 	     = Scrambled with odd key */
	    unsigned char 	adaptation_field_control:2;  /* indicate if there is adaptation field in this packet: 
							01   = no adaptation fields, payload only							
							10   = adaptation field only
							11   = adaptation field and payload */
	    unsigned char 	continuity_counter:4;  /* start from '0'  incresed by one (modulu 16)) every time there is packet from the same pid 
						    in the stream */	    
	};
	
	/* no need to take care about ENDIAN, the c file serializes this data to avoid ENDIANS problems */
	struct  PAT_SECTION
	{
	    unsigned char       pointer_field:8; /* Present if payload_unit_start_indicator bit is set in the TS header bytes. 
						  Gives the number of bytes from the end of this field to the start of payload data. */
	    unsigned char       table_id:8; /* for PAT always 0x00 */
	
	    unsigned char       section_syntax_indicator:1; /* Always 1 for PAT  */
	    unsigned char       zero:1; /* Always 0 for PAT */
	    unsigned char       reserved1:2; /* Always set to binary '11' */
	    /* @todo consider merging these 2 into 1 using int or XULONG and everywhere else*/
	    unsigned char       section_length_a:4; /* Informs how many programs are listed below by specifying the number of bytes of this section, 

						       starting immediately following this field and including the CRC. First two bits must be zero.  */
	    unsigned char       section_length_b:8;
	    /* @todo consider merging these 2 into 1 using int or XULONG and everywhere else*/
	    unsigned char 	ts_id_a:8; /* 16 bits user defined data. Value not important to demuxers or players.  */
	    unsigned char 	ts_id_b:8;

	    unsigned char 	reserved2:2; /* Always set to binary '11' */
	    unsigned char 	version_number:5; /* Table version number. Incremented by 1 when data in table changes. Wraps around from 31 to 0.  */
	    unsigned char 	current_next_indicator:1; /* If 0, table data isn't applicable yet (becomes applicable when set to 1)  */

	    unsigned char 	section_number:8; /* Index of this section in the sequence of all PAT table sections. First section is numbered 0  */

	    unsigned char 	last_section_number:8; /* Index of last section of PAT table  */
	    unsigned char 	program_number_a:8; 
	    unsigned char 	program_number_b:8;
	    unsigned char 	reserved3_:3; /* Always set to binary '111' */
	    unsigned char 	pmt_pid_a:5; /* packets with this PID are assumed to be PMT tables */
	    unsigned char 	pmt_pid_b:8;  /* the rest 8 bits of the 13 bits pid length */
	    unsigned char       crc[4];    /* 32 bits */
	};    					          
	
	MS_SRC_PUSH     	*m_p_attached_src;
	MS_DEST_PUSH    	*m_p_attached_dest;
	ITEM        	        *m_p_item;

	BLOB_INJECTOR_FSM_STATE   	m_fsm_state;	
	
	BLOB_INFO 			m_blobs_queue[MAX_BLOBS_NUM];
	
	BLOB_INFO                      *m_p_current_pushed_blob;
	
	DEST_PUSH_READ_NEEDED_INFO 	m_pending_read_needed_info;
	
	/* holds all of the packets added to the stream in the injected blobs,
	 we should add this counter to the first_packt_number in any dest_content_header
	 we pushe fowward  */
	XI64     m_blobs_packets_counter64;

	XI64     m_last_pushed_packet64;

	/* recording pmt specific members */
	char 			*m_p_record_pmt_alloc_mem;
	char 			*m_p_recording_pmt_buffer;	
	char                     m_clear_recording_pmt_buffer[MAX_RECORDING_PAT_PMT_LENGTH];
	XULONG                   m_clear_recording_pmt_buffer_size;
	XBOOL    	 	 m_is_first_recording_pmt_injection;
	BLOB_INFO 	 	 m_recording_pmt_blob_info;
	MS_EncryptDataBlob 	 m_recording_pmt_encrypt_func;
	XULONG                   m_recording_pmt_frequency_milli;
	NFYBlobReady             m_nfy_recording_pmt_blob_ready_cb;
	
	/* pmt/pat generation members */
	XULONG  m_pat_crc_table[256];
	XULONG  m_pat_counter;
	XULONG  m_pat_version_number;
	XULONG  m_pmt_counter;

	/* in case we have to split headers pushed by our src filter
	   we'll get 2 data was read for the data (and one for the blob,
	   before we can report back data was read to out src filet, so we're collecting the data_was_read bytes
	   in this member)*/
	XULONG m_total_data_was_read_bytes;
	
	/* average bitaret related members */ 
	XBOOL   m_first_data_push;
	XULONG  m_average_bitrate_pbs;
	XULONG  m_start_data_push_time;
	XI64    m_total_bytes_pushed64;
	
	/* next members are being used for REcording PMT blob memory allocation,
	   we need them to be styatic as we're using them in init time before this object construction */
	static XLONG    MaxLocalRecordings;   /* max num of recording PMT blob buffers */
	static XULONG 	DiskSectorSize;
	static XULONG 	FileSystemAlignment;
	static XLONG  	MaxRecordingPMTBufferSize;	

	
	
    private:
	

	/** 
	 * @brief distributing the FSM event to the relevant handler
	 * @pre 
	 * 
	 * @param event 
	 * @param p_data relevant data per the specific event 
	 * 
	 * @temporal synchronous/asynchronous, immediate/long 
	 * @sa 
	 */
	void Fsm(_in_ BLOB_INJECTOR_FSM_EVENT    event,
		 _in_ BLOB_INJECTOR_FSM_DATA    *p_data);	

	/** 
	 * @brief set new state to the FSM
	 * @pre 
	 * 
	 * @param new_state 
	 * 
	 * @temporal synchronous/asynchronous, immediate/long 
	 * @sa 
	 */
	void  	FsmSetState(_in_ BLOB_INJECTOR_FSM_STATE    new_state);	

	/** 
	 * @brief handling the readNeeded event
	 * @pre 
	 * 
	 * @param p_info 
	 * 
	 * @temporal synchronous/asynchronous, immediate/long 
	 * @sa 
	 */
	void  	HandleReadNeededEvent(DEST_PUSH_READ_NEEDED_INFO  *p_info);		
	
	/** 
	 * @brief get a desicion if to push data or blob based on the current data we have to push and the next blob to push
	 * @pre 
	 * 
	 * @param p_info 
	 * 
	 * @temporal synchronous/asynchronous, immediate/long 
	 * @sa 
	 */
	void PushNextDataOrBlob(DEST_PUSH_READ_NEEDED_INFO  *p_info);

	/** 
	 * @brief check if a header should be splitted when a blob should be pushed. if needed it splits the header.
	 *        the decission is done based on the packet number taht the blob should be pushedat and the first packet of the current pushed header
	 * @pre 
	 * @param p_original_read_needed_info the original header to split if needed
	 * @param p_blob_to_be_pushed the blob that should be pushed during thsi header
	 * @param p_first_read_needed_info out param - fisrt part of the split header 
	 * @param p_second_read_needed_info out param - second part of the split header 
	 * 
	 * @return 
	 * 
	 * @temporal synchronous/asynchronous, immediate/long 
	 * @sa 
	 */
	XBOOL CheckAndSplitHeaderIfNeeded(_in_ DEST_PUSH_READ_NEEDED_INFO  	*p_original_read_needed_info,
					  _in_ BLOB_INFO                   	*p_blob_to_be_pushed,
					  _out_ DEST_PUSH_READ_NEEDED_INFO  	*p_first_read_needed_info,
					  _out_ DEST_PUSH_READ_NEEDED_INFO  	*p_second_read_needed_info);
	/** 
	 * @brief Handling the DataWasRead event
	 * @pre 
	 * 
	 * @param ms_status 
	 * @param p_info 
	 * 
	 * @temporal synchronous/asynchronous, immediate/long 
	 * @sa 
	 */
	void HandleDataWasReadEvent(MS_STATUS 			 ms_status,
				    SRC_PUSH_DATA_WAS_READ_INFO *p_info);		
	/** 
	 * @brief Performing the actual data push (read needed request) to the dest filter
	 * @pre 
	 * 
	 * @param p_info 
	 * 
	 * @temporal synchronous/asynchronous, immediate/long 
	 * @sa 
	 */
	void 	PushData(DEST_PUSH_READ_NEEDED_INFO 	*p_info);	

	/** 
	 * @brief perform the actual recording pmt push
	 * @pre 
	 * 
	 * 
	 * @temporal synchronous/asynchronous, immediate/long 
	 * @sa 
	 */
	void   PushBlob(BLOB_INFO *p_blob);	
	
	/** 
	 * @brief updating the average bitrate of the streaming, needed for timing calulation 
	 *        to decide when to push blobs that should be injected priodically (e.g recording PMT)
	 * @pre 
	 * 
	 * 
	 * @temporal synchronous/asynchronous, immediate/long 
	 * @sa 
	 */
	
	void UpdateLastPushedPacket(XI64 num_packets_pushed64);
	
	/** 
	 * @brief check if the gap between the first packet in the headeer that was just pushed to our filter by the src and the m_last_packet member is expected
	          there are 2 options:
		  1) if no blobs were injected the first packet of the pushed header should be larger by one from the last packet saved in our filter
		  2) blobs were injected, so the last packet numbers saved in our filter is bigger by the amount of packets pushed in blobs -1 
		  
	 * @pre 
	 * 
	 * @param current_header_first_packet64 
	 * 
	 * @return 
	 * 
	 * @temporal synchronous/asynchronous, immediate/long 
	 * @sa 
	 */
	XBOOL IsPacketGapAllowed(XI64 current_header_first_packet64);
	
	void UpdateAverageBitrate(void);
	
	/**************** generic blob functions ****************/

	/** 
	 * @brief go over the blob queue and return the blob that should be pushd during this read needed cycle
	 * @pre 
	 * 
	 * @param p_info the current pending read needed info, to be used to decide if a bloob should be pushed during this push cycle or not
	 * 
	 * @return a pointer to a blob that should be pushed during this read needed cycle
	 * 
	 * @temporal synchronous/asynchronous, immediate/long 
	 * @sa 
	 */
	BLOB_INFO 		*GetBlobToPushNow(DEST_PUSH_READ_NEEDED_INFO  *p_info);	

        /** 
	 * @brief adding blob to the bloob queue
	 * @pre 
	 * 
	 * @param blob_info blob to add to the queue
	 * 
	 * @temporal synchronous/asynchronous, immediate/long 
	 * @sa 
	 */
	void             	 AddBlobToQueue(BLOB_INFO   *blob_info);

	/** 
	 * @brief removing a blob from the blob queue
	 * @pre 
	 * 
	 * @param p_blob_entery 
	 * 
	 * @temporal synchronous/asynchronous, immediate/long 
	 * @sa 
	 */
	void                     RemoveBlobFromQueue(BLOB_INFO *p_blob_entery);
	
	/** 
	 * @brief declares the memory to be used for the blobs in this filter later
	 * @pre must be called in init time!!
	 * 
	 * 
	 * @return 
	 * 
	 * @temporal synchronous/asynchronous, immediate/long 
	 * @sa 
	 */
	static MS_STATUS 	 InitBlobsBuffers(void);	
	

	/******** Recording PMT specific functions *********/
	/** 
	 * @brief allocating a memory  to be used for a recording pmt later in this filter.
	 *        this function must be called in init time
	 * @pre InitBlobsBuffers must be called (at init time) befor this function can be called
	 * 
	 * 
	 * @return 
	 * 
	 * @temporal synchronous/asynchronous, immediate/long 
	 * @sa 
	 */
	MS_STATUS 	AllocateRecordPMTBuffer(void);
	
	/** 
	 * @brief freeing the memory was used for the recording pmt blob
	 * @pre 
	 * 
	 * 
	 * @return 
	 * 
	 * @temporal synchronous/asynchronous, immediate/long 
	 * @sa 
	 */
	MS_STATUS 	FreeRecordPMTBuffer(void);

	
	/** 
	 * @brief preparing the recording PMT blob to be encrypted and then ready to be injected 
	 *        the input for this function is the pmt section given by the client.
	 * @pre 
	 * 
	 * @param pmt_pid pmt pid as given by the client
	 * @param p_pmt_section pointer to the pmt section as given by the client
	 * @param pmt_section_size  
	 * 
	 * @return 
	 * 
	 * @temporal synchronous/asynchronous, immediate/long 
	 * @sa 
	 */
	MS_STATUS GenerateRecordingPmtBlob(XULONG  	 pmt_pid,
					   char 		*p_pmt_section,
					   XULONG 	 pmt_section_size);	


	/** 
	 * @brief this func will call to the right function to prepare the next blob up to a given blob type 
	 * @pre 
	 * 
	 * @param blob_type 
	 * 
	 * @return 
	 * 
	 * @temporal synchronous/asynchronous, immediate/long 
	 * @sa 
	 */
	void PrepareNextBlobToPushIfNeeded(BLOB_TYPE blob_type);
	
	/** 
	 * @brief update an exist PMT recording blob for the next time it should be injected (including pat and pmt update, injection criteria and sending the blob to encryption) 
	 * @pre 
	 * 
	 * 
	 * @temporal synchronous
	 * @sa 
	 */
	void PrepareNextRecordingPmtBlob();

	/** 
	 * @brief a CB which being called once the encryption of a recording pmt blob is done
	 *        if the encryption is done in the first time as a rtesult of the AddPmtToRecordedStream call,
	 *        this CB function will also call to the callback of this operation.         
	 * @pre 
	 * 
	 * @param p_user_data needed in case of first encryption after preparing teh blob, to be used for the AddPmtToRecordedStream CB
	 * @param result 
	 * 
	 * @temporal synchronous/asynchronous, immediate/long 
	 * @sa 
	 */
	static void RecordingPmtEncryptionDoneCallback( void  			*p_user_data,
							BLOB_INJECTOR_FILTER 	*p_blob_injector,
							MS_STATUS 		 result);

	/** 
	 * @brief CB from MDI server, called when the coordination between MS to MDI regardingthe recording pmt blob insertion is done
	 * @pre 
	 * 
	 * @param p_user_data 
	 * @param p_info inbcludes the actual packet to push teh recording pmt blob
	 * 
	 * @temporal synchronous
	 * @sa 
	 */
	static void GetPmtPacketNumFromMdiCallback(void  		  *p_user_data,
						   const MDI_SERVER_INFO *p_info);
	    
	
	/******************** TS parsing/generating related functions [TBD - move to a different object?]****************/
	/** 
	 * @brief get a buffer and prepare the initial PAT packet value in it
	 * @pre 
	 * 
	 * @param p_pat a pointer to a buffer to prepare the PAT in,
	 *              currently only a 188 byte PAT packet is supported,
	 *              if in the future a larger PAT will be needed a out param toi retun the actual size should be added.
	 *              currently the PAT is supporting only one program
	 * @param pmt_pid pid of the PMT of the one program this PAT supports
	 * 
	 * @temporal synchronous/asynchronous, immediate/long 
	 * @sa 
	 */
	void            PreparePat(char* p_pat,
				   XULONG pmt_pid);
	
	/** 
	 * @brief get a buffer and prepare the initial PMT packet value based on a given section
	 * @pre 
	 * 
	 * @param p_pmt pointer to a given buffer to prepare the PMT in. 
	 * @param max_pmt_size the maximum allowd size for the PMT blob based on the size of the buffer above  
	 * @param p_pmt_section poointer to a given PMT section buffer
	 * @param pmt_section_size the actual size of the given pmt section
	 * @param pmt_pid the PID to this PMT must be given
	 * @param actual_pmt_block_size the actual size of the PMT blob (must be in quantum of 188, if the actual size if smaller, 
	 *                              staff bytes will be added by this function to the last PMT packet)
	 * 
	 * @temporal synchronous/asynchronous, immediate/long 
	 * @sa 
	 */
	
	MS_STATUS PreparePmt(_in_  char   	*p_pmt,
			     _in_  XULONG 	 max_pmt_size,
			     _in_  char   	*p_pmt_section,
			     _in_  XULONG  	 pmt_section_size,
			     _in_  XULONG  	 pmt_pid,
			     _out_ XULONG 	*p_actual_pmt_block_size);

	/** 
	 * @brief serialize the valuses of a given TS_HEADER struct into a 4 bytes buffer to avoid ENDIAN problems
	 * @pre 
	 * 
	 * @param ts_header the given TS header to serialize
	 * @param p_4BytesBuffer the output buffer contains the serialized TS_HEADER
	 * 
	 * @temporal synchronous/asynchronous, immediate/long 
	 * @sa 
	 */
	void SerializeTsHeader(TS_HEADER *p_ts_header, char *p_4BytesBuffer);
	
	/** 
	 * @brief serialize the valuses of a given PAT_SECTION struct into a given buffer  to avoid ENDIAN problems
	 * @pre 
	 * 
	 * @param p_pat_section the given pat section
	 * @param p_serialized_buffer the out buffer to serialize the data into
	 * @param serialized_buffer_size size of the output buffer above
	 * 
	 * @temporal synchronous/asynchronous, immediate/long 
	 * @sa 
	 */
	void SerializePatSection(PAT_SECTION *p_pat_section, char *p_serialized_buffer, XULONG serialized_buffer_size);

	/** 	
	 * @brief generate an initial crc32 to be used by any TS packet
	 *        after this first preparatoin, the crc should be updated for the specific 
	 *        data block by using the UpdateCrc functionUp
	 * @pre 
	 * 
	 * 
	 * @temporal synchronous/asynchronous, immediate/long 
	 * @sa UpdateCrc
	 */
	void            GenCrcTable();
	
	/** 
	 * @brief update teh crc of a specific data block
	 * @pre 
	 * 
	 * @param crc_accum 
	 * @param p_data_blk pointer to the data blocked that the crc should be updated for
	 * @param data_blk_size size if the data block to be crced
	 * 
	 * @return 
	 * 
	 * @temporal synchronous/asynchronous, immediate/long 
	 * @sa GenCrcTable
	 */
	XULONG          UpdateCrc(unsigned long crc_accum,
				  char *p_data_blk,
				  int data_blk_size);
	
        /** 
	 * @brief  update a PAT packet every time it's needed
	 *         currently the function is updating the next things: pmt_pid, crc, pat countinuity counter
	 * @pre 
	 * 
	 * @param pmt_pid 
	 * 
	 * @temporal synchronous/asynchronous, immediate/long 
	 * @sa 
	 */
	void   UpdatePat(char* p_pat);
	
	/** 
	 * @brief update a PMT packet every time it's needed
	 *        currently the function is updating the  countinuity counter only
	 * @pre 
	 * 
	 * @param p_pmt pointer to a PMT packet
	 * @param pmt_pid 
	 * 
	 * @temporal synchronous/asynchronous, immediate/long 
	 * @sa 
	 */
	void UpdatePmt(char    *p_pmt,
		       XULONG 	pmt_blob_length);

	/** 
	 * @brief get pid value (4 bytes) and return by out params the value of the it 13 bits in 2 parts 
	 *        first part is the high 5 bits, and second parts is the low 8 bits
	 * @pre 
	 * 
	 * @param pid_value 
	 * @param 5_high_bits_value 
	 * @param 8_low_bits_value 
	 * 
	 * @temporal synchronous/asynchronous, immediate/long 
	 * @sa 
	 */

	void  PrintClearRecordingPmtBlob();
	
	void GetPid2Parts(_in_ XULONG pid_value,
			  _out_  unsigned int *p_5_high_bits_value,
			  _out_  unsigned int *p_8_low_bits_value);
	/** 
	 * @brief reading the needed fields from the MS.CFG file
	 * @pre must be called in init time
	 * 
	 * 
	 * @return 
	 * 
	 * @temporal synchronous/asynchronous, immediate/long 
	 * @sa 
	 */
	static MS_STATUS 	LoadConfiguration(void);
	
	/********** jobs *********/
	/** 
	 * @brief handing the MS_JOB_ID_ALLOCATE_PMT_BLOB_BUFFER job
	 * @pre 
	 * 
	 * @param job_id 
	 * @param operation 
	 * @param p_user_data 
	 * 
	 * @temporal synchronous/asynchronous, immediate/long 
	 * @sa 
	 */
	static void HandleAllocatePmtRecordingBlobBufferJob(uint32_t        job_id,
							    JOB_OPERATION   operation,
							    void           *p_user_data);
	
	/** 
	 * @brief a CB function called on the frontend thread
	 *        this function is being used to perform actions against other componnet (
	 *        e.g. the encryption of the ready recording PMT blob is being performed in this function
	 *        (by architecture the recording PMT blob encryption is being done by MS client)
	 * @pre 
	 * 
	 * @param nfy_data 
	 * 
	 * @temporal synchronous/asynchronous, immediate/long 
	 * @sa 
	 */
	static void BlobInjectorFrontEndCallback(FRONTEND_NFY_DATA nfy_data);
	
	/** 
	 * @brief a CB function called on the event manager thread to be used to switch back to the event manage thread
	 * @pre 
	 * 
	 * @param nfy_data 
	 * 
	 * @temporal synchronous/asynchronous, immediate/long 
	 * @sa 
	 */
	static void EventManagerCallbackDispatcher(EVENTMGR_NFY_DATA nfy_data);

#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)
	static const char 	*StateToString(_in_ BLOB_INJECTOR_FSM_STATE  fsm_state);
	static const char 	*FsmEventToString(_in_ BLOB_INJECTOR_FSM_EVENT fsm_event);    
	const char 		*BlobTypeToString(BLOB_TYPE blob_type);
#endif /* end of if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE) */
	
    };
};
#endif  // __cplusplus

#endif 


