/*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: DiskSrc header file

  ===========================================================================
  VSS file:    $Workfile: disksrc.h $    $Revision: 5 $
  VSS last change:    $Author: Ymirsky $    $Date: 5/31/04 9:39a $    $Modtime: 5/24/04 8:42a $

\*****************************************************************************/

#ifndef DISKSRC_H
#define DISKSRC_H

/*****************************************************************************\
  \Include files
\*****************************************************************************/

/* system include files */

#ifdef __cplusplus
extern "C" {
#endif

/* project include files */
#include "fs_server.h" /* for using FSSERVER_FILE_INFO type */
#include "ms_utils.hpp"

#ifdef __cplusplus
}
#endif

#include "srcpull.hpp"
#include "destpull.hpp"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

#define MAX_FILE_NAME 100

/* states for the disksrc state-machine */
typedef enum _DISK_SRC_STATE
{
    E_DISK_SRC_STATE_INVALID = 0,
    E_DISK_SRC_STATE_IDLE,              /* No work to do.. vacation.. */
    E_DISK_SRC_STATE_WAITING_READ_DONE, /* Waiting for the file system
					   to read the file */
    E_DISK_SRC_STATE_LAST
} DISK_SRC_STATE;

/* diskdest object */
namespace MSCPP
{

class DISKSRC_FILTER : public MS_FILTER, public MS_SRC_PULL
{
public:
    /*<<<<<<<<<<<<<<<<<<<<<<<< virtual methods inherited from MS_FILTER >>>>>>>>>>>>>>>>>*/
    virtual void AttachFilter(_in_ ITEM                 *p_item,
			      _in_ ATTACH_FILTER_TYPE    type,
			      _in_ void                 *p_other);
    virtual void DetachFilter(_in_ ITEM                 *p_item,
			      _in_ ATTACH_FILTER_TYPE    type);
    virtual MS_FILTER 	*GetSource(_in_ ITEM       *p_item);
    virtual MS_FILTER 	*GetDest(_in_ ITEM         *p_item);
    virtual void 	 Command(_in_ CMD          *p_cmd);
    /*<<<<<<<<<<<<<<<<<<<<<<<< virtual methods inherited from MS_SRC_PULL >>>>>>>>>>>>>>>>>*/
    virtual void AttachDest(_in_ ITEM         		*p_item,
			    _in_ MS_DEST_PULL 		*p_dest);
    virtual void      				 DetachDest(_in_ ITEM        *p_item);
    virtual MS_FILTER 				*SrcPullCast2Filter();
    virtual void Command(_in_ MS_DEST_PULL   	*p_caller,
			 _in_ const SRC_CMD     *p_command);
    virtual void QueryProp(
        _in_     MS_DEST_PULL       			*p_caller,
        _in_out_ SRC_PULL_QUERY     			*p_query);
    virtual void Read(_in_ MS_DEST_PULL             	*p_caller,
		      _in_ const SRC_PULL_READ_INFO 	*p_info);
    virtual void CancelRead(
        _in_ MS_DEST_PULL 				*p_caller);
    /*<<<<<<<<<<<<<<<<<<<<<<<< class methods >>>>>>>>>>>>>>>>>*/
    static MS_STATUS 					 Init(void);
    static void 					 Term(void);
    static MS_STATUS 					 DeclareMemory(int num_instances);
    DISKSRC_FILTER(_in_ ITEM             *p_item);
    ~DISKSRC_FILTER();
    /*<<<<<<<<<<<<<<<<<<<<<<<< private members: >>>>>>>>>>>>>>>>>*/
protected:
    MS_DEST_PULL            *m_p_attached_dest;

    ITEM                    *m_p_item;            /* A pointer to our item */

    DISK_SRC_STATE          m_state;              /* The state of the filter */

    FSSERVER_FILE_INFO      m_fs_info;         /* Struct including information and file descriptor in FS_SERVER,
						  need also the VFS handle in order to
					          get Vfile boundaries. */

    XI64                    m_packet_size64;      /* the packet size in xi64 format */

    XI64                    m_seek_size64;      /* size for minimum seek in 64 */

    XULONG                  m_alignment_boundary;  /* file system DMA memory alignment requirement */
    XULONG                  m_read_quantum_size;  /* file system can read multiples of read_size_quantum */
    XULONG                  m_num_bad_sector_recoveries_done; /* how many recoveries from bad sector were done */

    XI64                    m_client_offset64;    /* The offset at which the client thinks we are in. i.e,
                                                   the offset he seeked to, and later, after a read,
                                                   the offset will be the same as file_offset */

    XI64                    m_file_offset64;      /* read offset in the file, sector aligned */

    SRC_PULL_READ_INFO      m_pending_read_info;  /* current read info */
    DEST_CONTENT_HEADER     m_current_header;
private:
    /* events for the disksrc state-machine */
    typedef enum _FSM_EVENT
    {
        E_FSM_EVENT_INVALID = 0,
        E_FSM_EVENT_READ,       /* received a src pull read request */
        E_FSM_EVENT_READ_DONE,  /* file system finished reading*/
        E_FSM_EVENT_LAST
    } FSM_EVENT;

    typedef union
    {

        FSSERVER_CLIENT_RESPONSE            *p_fs_response;
        const SRC_PULL_READ_INFO            *p_read_info;

    } FSM_DATA;

    /* Config file params */
    /* Since XTVFS errors are unexpected (example is that linux does not say this
       is a bad sector or disk disconnection), then we have a mechnaism to prevent
       repeated recovery trials.
       KTAL @todo Change heuristics to check time since last recovery. */
    static XULONG MaxBadSectorRecoveryTimes;

    void Fsm(_in_ FSM_EVENT        event,
                     _in_ FSM_DATA         *p_data);

    void SetState(_in_ DISK_SRC_STATE state);

    static void FileReadCallback( _in_ FSSERVER_CLIENT_RESPONSE *p_response);

    void HandleReadEvent(_in_ const SRC_PULL_READ_INFO *p_params);

    void ReadIntoDestinationBuffer(
        _in_  const SRC_PULL_READ_INFO *p_params);

    void TruncateHeaderToQuantums(_in_ XULONG         max_size);

    void HandleReadDoneEvent(FSSERVER_CLIENT_RESPONSE *p_response);

    void FixBadSectorBuffer(
    _in_     XULONG           num_bytes, 
    _in_out_ char            *p_buffer,
    _out_    int             *p_read_num_bytes,
    _out_    FSSERVER_STATUS *p_read_stat);

    void RecoverFsReadError(
	_in_  FSSERVER_RESPONSE_EXTENDED_READ *p_response_ext_read,
	_in_  XBOOL                            is_data_file,
	_out_ XBOOL                           *p_was_read_fixed);

    /* jobs */
    static void HandleOpenStreamFileJob(
        uint32_t        job_id,
        JOB_OPERATION   operation,
        void           *p_job_owner);

    static void FileOpenCallback( _in_ FSSERVER_CLIENT_RESPONSE *p_response);

    static void FileCloseCallback( _in_ FSSERVER_CLIENT_RESPONSE *p_response);

    static void HandleGetPacketSizeJob(
        uint32_t        job_id,
        JOB_OPERATION   operation,
        void           *p_job_owner);

    /* other private functions */
    static MS_STATUS LoadConfiguration(void);

    static MS_STATUS GetNetErrorMsStatusFromReadResponse(const FSSERVER_RESPONSE_EXTENDED_READ *p_response);

    static MS_STATUS FsNetworkStatusToMsStatus(FSSERVER_STATUS fs_status); 


    /* Printing functions */
    /* printing functions are not compiled in non_debug version */
#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)
    static const char *DiskSrcFsmEventToString(_in_ FSM_EVENT disk_src_fsm_event);

    static const char *DiskSrcFsmStateToString(_in_ DISK_SRC_STATE disk_src_fsm_state);
#endif /* end of if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE) */
};
};
#endif  /* DISKSRC_H */
