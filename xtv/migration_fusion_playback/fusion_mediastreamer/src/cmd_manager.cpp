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

/** @addtogroup
 * @{
 */
/**
 *
 * @file   cmd_manager.cpp
 * @author Erez Turjeman
 * @date   April 28 14:00:00 2011
 *
 * @brief
 *
 *
 * <b>Module's FSM:</b>
 *
 *  \htmlonly <a href="../../low_level_design/cmd_manager.mdl"> Link to FSM diagram </a> \endhtmlonly
 */
/*****************************************************************************\
\Include files
\*****************************************************************************/
/* system include files */

/* project include files */
extern "C"
{
#include "ms_port.h"
#include "ms_types.h"
#include "ms_xdebug.h"
#include "config_mgr.h"
}
#include "cmd_manager.hpp"

using namespace MSCPP;

/*****************************************************************************\
\Definitions
\*****************************************************************************/
/* XDEBUG file id - for filtering of debug output for this source file */
XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_MS_CMD_MGR_FILE_ID, "CMD_MGR");

/* needed for the buffer size alignment */
#define DISK_SECTOR_SIZE 512

/*****************************************************************************\
\Constants
\*****************************************************************************/


/*****************************************************************************\
Static members
\*****************************************************************************/

CMDManager 	CMDManager::s_m_cmd_manager;
int 		CMDManager::m_max_clients;
int         CMDManager::m_max_size;
char        CMDManager::s_cmd_device_path[256];

/*****************************************************************************\
Static functions
\*****************************************************************************/
/*===========================================================================*/
void CMDManager::Init(void)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("CMDManager::Init");
    XDEBUG_TRACE1_0("In");
    CallCMDManagerInit();
}


/*===========================================================================*/
void CMDManager::alloc(
        _in_ XULONG  size,
        _out_ char ** p_buffer_address,
        _out_ uint32_t * p_buffer_offset)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("CMDManager::alloc");
    XDEBUG_TRACE1_0("In");
    s_m_cmd_manager.AllocateBuffer(size, p_buffer_address, p_buffer_offset);
}

/*===========================================================================*/
void CMDManager::alloc(
        _out_ char ** p_buffer_address,
        _out_ uint32_t * p_buffer_offset,
        _out_ XULONG  *p_size)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("CMDManager::alloc");
    XDEBUG_TRACE1_0("In");
    s_m_cmd_manager.AllocateBuffer(p_buffer_address, p_buffer_offset, p_size);
}

/*===========================================================================*/
DeviceInstance CMDManager::GetDeviceInstance()
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("GetDeviceInstance");
    DeviceInstance device_instance;
    XDEBUG_TRACE1_0("In");
    s_m_cmd_manager.GetDeviceInstance(&device_instance);
    return device_instance;
}


/*===========================================================================*/
void CMDManager::free(
        _in_ void *ptr)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("CMDManager::free");
    XDEBUG_TRACE1_0("In");
    s_m_cmd_manager.FreeBuffer(ptr);
}

/*===========================================================================*/
void CMDManager::Term(void)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("CMDManager::Term");
    XDEBUG_TRACE1_0("In");
    CallCMDManagerTerm();
}

/*===========================================================================*/
bool CMDManager::ShouldFlushBeforeDMA()
{
    return s_m_cmd_manager.ShouldFlushMemoryBeforeDMA();
}


/*****************************************************************************\
Methods bodies
\*****************************************************************************/

CMDManager::Block::Block(void): m_addr((char*)XNULL), m_size(0), m_is_free(XTRUE)
{
}

/*===========================================================================*/
CMDManager::CMDManager(void)
{
}

/*===========================================================================*/
CMDManager::~CMDManager(void)
{
    XDEBUG_DEFINE_FUNC_INFO("CMDManager::~CMDManager");
    XDEBUG_TRACE1_0("In");
}

/*===========================================================================*/
void CMDManager::InitManager(void)
{
    XDEBUG_DEFINE_FUNC_INFO("CMDManager::InitManager");
    XDEBUG_TRACE1_0("In");
    FSM_EVENT event;
    event.type = INIT_EVENT;
    Fsm(&event);
}

/*===========================================================================*/
void CMDManager::TermManager(void)
{
    XDEBUG_DEFINE_FUNC_INFO("CMDManager::TermManager");
    XDEBUG_TRACE1_0("In");
    FSM_EVENT event;
    event.type = TERM_EVENT;
    Fsm(&event);
}

/*===========================================================================*/
void CMDManager::AllocateBuffer(
        _in_ XULONG size,
        _out_ char ** buffer_address,
        _out_ uint32_t * buffer_offset)
{
    int i;
    XDEBUG_DEFINE_FUNC_INFO("CMDManager::AllocateBuffer");
    XDEBUG_TRACE1_1("In, Requested size", size);
    if (PREPARED != m_state)
    {
        XDEBUG_ERR1_0("Request for allocation while not in PREPARED state");
        *buffer_address = NULL;
        return;
    }
    for(i=0; i<m_max_clients; i++)
    {
        if (m_blocks[i].m_size == size &&
                m_blocks[i].m_is_free == XTRUE)
        {
            m_blocks[i].m_is_free = XFALSE;
            XDEBUG_TRACE1_3("Allocating block #%d of size 0x%X, address 0x%p", 
			    i, 
			    m_blocks[i].m_size, 
			    m_blocks[i].m_addr);
            *buffer_address = m_blocks[i].m_addr;
            *buffer_offset = (uint32_t)(m_blocks[i].m_addr - m_base_address);
            return;
        }
    }
    XDEBUG_WARN1_0("Failed to allocate CDM buffer, no available buffer.");
    *buffer_address = NULL;
    return ;
}


/*===========================================================================*/
void CMDManager::AllocateBuffer(
        _out_ char ** buffer_address,
        _out_ uint32_t * buffer_offset,
	_out_ XULONG *size)
{
    int i;
    XDEBUG_DEFINE_FUNC_INFO("CMDManager::AllocateBuffer");
    XDEBUG_TRACE1_0("In");
    if (PREPARED != m_state)
    {
        XDEBUG_ERR1_0("Request for allocation while not in PREPARED state");
        *buffer_address = NULL;
        return;
    }
    for(i=0; i<m_max_clients; i++)
    {
        if (m_blocks[i].m_is_free == XTRUE)
        {
            m_blocks[i].m_is_free = XFALSE;
            XDEBUG_TRACE1_3("Allocating block #%d of size 0x%X, address 0x%p", 
                    i, 
                    m_blocks[i].m_size, 
                    m_blocks[i].m_addr);
            *buffer_address = m_blocks[i].m_addr;
            *buffer_offset = (uint32_t)(m_blocks[i].m_addr - m_base_address);
            *size = m_blocks[i].m_size;
            return;
        }
    }
    XDEBUG_WARN1_0("Failed to allocate CDM buffer, no available buffer.");
    *buffer_address = NULL;
    return ;
}


/*===========================================================================*/
void CMDManager::GetDeviceInstance(_out_ DeviceInstance *p_device_instance)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("CMDManager::GetDeviceInstance");
    XDEBUG_TRACE1_0("In");
    *p_device_instance = m_device_instance;
}


/*===========================================================================*/
void CMDManager::FreeBuffer(
        _in_ void *ptr)
{
    XDEBUG_DEFINE_FUNC_INFO("CMDManager::FreeBuffer");
    int i;
    XDEBUG_TRACE1_0("In");
    if (PREPARED != m_state)
    {
        XDEBUG_ERR1_0("Request for allocation while not in PREPARED state");
        return;
    }
    for(i=0; i<m_max_clients; i++)
    {
        if (m_blocks[i].m_addr == (char*)ptr)
        {
            m_blocks[i].m_is_free = XTRUE;
            XDEBUG_TRACE1_2("Deallocating block #%d of size 0x%X", i, m_blocks[i].m_size);
            return;
        }
    }
    XDEBUG_WARN1_0("Failed to find the buffer.");
}

/*===========================================================================*/
bool CMDManager::ShouldFlushMemoryBeforeDMA()
{
    /* if CMD memory is cached, any DMA operation must follow flush operation,
       so the data wont get out of sync */
    return (m_memory_type == CONTIGUOUS_MEMORY_TYPE_CACHED);
}

/*===========================================================================*/
void CMDManager::Fsm(
        _in_ FSM_EVENT * p_event)
{
    XDEBUG_DEFINE_FUNC_INFO("CMDManager::Fsm");
    XDEBUG_TRACE1_0("In");
    switch(p_event->type)
    {
        case INIT_EVENT:
            HandleInitEvent(p_event);
            break;
        case REGISTER_CMD_CALLBACK_EVENT:
            HandleRegisterCMDCallbackEvent(p_event);
            break;
        case ALLOCATE_CMD_CALLBACK_EVENT:
            HandleAllocateCMDCallbackEvent(p_event);
            break;
        case DEALLOCATE_CMD_CALLBACK_EVENT:
            HandleDeAllocateCMDCallbackEvent(p_event);
            break;
        case TERM_EVENT:
            HandleTermEvent(p_event);
            break;
    }
}

/*===========================================================================*/
void CMDManager::HandleInitEvent(
        _in_ FSM_EVENT * p_event)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleInitEvent");
    uint32_t length;
    XDEBUG_TRACE1_0("In");

    length = 0x0U;

    switch(m_state)
    {
        case UNINITIALIZED:
#if defined(MS_ENABLE_DRM_WITH_GPDMA)
            SetFSMState(WAIT_CMD_REGISTERED);
            CDI_SERVER_RegisterCMD(RegisterCMDCallback, this);
#else
            if (m_max_size == 0) 
            {
                if (m_max_clients != 0)
                {
                    MS_ASSERT_ZERO("max_clients non-zero but max_size set to 0, so not allocating CMD. EXPECT FAILURE!");
                }
            }
            else 
            {
                if (m_max_size < 0)
                {
                    length = 0x0U; /* CDI_SERVER will allocate the maximal available CMD buffer size */ 
                }
                else
                {
                    length = (uint32_t) m_max_size;
                }

                XDEBUG_WARN1_2("max clients = %d, requested length = %d (if (length==0) then it will allocate the entire CMD buffer)",
                        m_max_clients,
                        length);

                XDEBUG_WARN1_0("Not running in GPDMA context, skipping registration against MDM");
                SetFSMState(WAIT_CMD_ALLOC);
                CDISERVER_AllocateCMD((char *)s_cmd_device_path, 
                        length, 
                        0x10, 
                        CMDManager::AllocateCMDCallback, 
                        this);
            }
#endif
            break;
        case WAIT_CMD_REGISTERED:
        case WAIT_CMD_ALLOC:
        case PREPARED:
        case WAIT_CMD_DEALLOC:
            MS_ASSERT_ZERO("Event occurred at unexpected state");
            break;
        case INVALID:
            MS_ASSERT_ZERO("Event occurred at illegal state");
            break;
    }
}

/*===========================================================================*/
void CMDManager::HandleRegisterCMDCallbackEvent(
        _in_ FSM_EVENT * p_event)
{
    XDEBUG_DEFINE_FUNC_INFO("CMDManager::HandleRegisterCMDCallbackEvent");
    uint32_t length;
    XDEBUG_TRACE1_0("In");
    
    length = 0x0;

    switch(m_state)
    {
        case WAIT_CMD_REGISTERED:
            SetFSMState(WAIT_CMD_ALLOC);
            CDISERVER_AllocateCMD(
		(char *)s_cmd_device_path, 
		length, 
		0x10, 
		CMDManager::AllocateCMDCallback, 
		this);
            break;
        case UNINITIALIZED:
        case WAIT_CMD_ALLOC:
        case PREPARED:
        case WAIT_CMD_DEALLOC:
            MS_ASSERT_ZERO("Event occurred at unexpected state");
            break;
        case INVALID:
            MS_ASSERT_ZERO("Event occurred at illegal state");
            break;
    }
}

/*===========================================================================*/
void CMDManager::HandleAllocateCMDCallbackEvent(
        _in_ FSM_EVENT * p_event)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleAllocateCMDCallbackEvent");
    XDEBUG_TRACE1_0("In");
    int i;
    uint32_t block_size;
    switch(m_state)
    {
        case WAIT_CMD_ALLOC:
            if (p_event->data.cdi_server_data->ms_status != MS_STATUS_OK)
            {
                XDEBUG_ERR1_1("CDISERVER_AallocateCMD callback returned status %d (!= MS_STATUS_OK)",
                        p_event->data.cdi_server_data->ms_status);
                return;
            }
            m_base_address = (char*)p_event->data.cdi_server_data->data.cmd_prepared_data.base;
            m_cmd_fd = p_event->data.cdi_server_data->data.cmd_prepared_data.cmd_fd;
            m_device_instance = p_event->data.cdi_server_data->data.cmd_prepared_data.device_instance;
            m_size = p_event->data.cdi_server_data->data.cmd_prepared_data.buffer_lenght;
	    m_memory_type = p_event->data.cdi_server_data->data.cmd_prepared_data.memory_type;

            /* warn just for debug */
            XDEBUG_WARN1_5("m_base_address=0x%X m_cmd_fd=%d m_device_instance=%d m_size=%d, m_memory_type=%d",
			   m_base_address,
			   m_cmd_fd,
			   m_device_instance,
			   m_size,
			   m_memory_type);

            block_size = m_size / m_max_clients;
            /* align to disk sector size. will be a problem fo 4k disk. */
            block_size = block_size & ALIGNMENT_MASK(DISK_SECTOR_SIZE);

            for (i=0; i<m_max_clients; i++)
            {
                m_blocks[i].m_addr = m_base_address + (i*block_size);
                m_blocks[i].m_is_free = XTRUE;
                m_blocks[i].m_size = block_size;
            }
            SetFSMState(PREPARED);
            break;
        case UNINITIALIZED:
        case WAIT_CMD_REGISTERED:
        case PREPARED:
        case WAIT_CMD_DEALLOC:
            MS_ASSERT_ZERO("Event occurred at unexpected state");
            break;
        case INVALID:
            MS_ASSERT_ZERO("Event occurred at illegal state");
            break;
    }
}

/*===========================================================================*/
void CMDManager::HandleDeAllocateCMDCallbackEvent(
        _in_ FSM_EVENT * p_event)
{
    XDEBUG_DEFINE_FUNC_INFO("CMDManager::HandleDeAllocateCMDCallbackEvent");
    XDEBUG_TRACE1_0("In");
    switch(m_state)
    {
        case WAIT_CMD_DEALLOC:
            if (p_event->data.cdi_server_data->ms_status != MS_STATUS_OK)
            {
                XDEBUG_ERR1_1("CDISERVER_DeallocateCMD callback returned status %d (!= MS_STATUS_OK)",
                        p_event->data.cdi_server_data->ms_status);
                return;
            }
            SetFSMState(UNINITIALIZED);
            break;
        case UNINITIALIZED:
        case WAIT_CMD_REGISTERED:
        case WAIT_CMD_ALLOC:
        case PREPARED:
            MS_ASSERT_ZERO("Event occurred at unexpected state");
            break;
        case INVALID:
            MS_ASSERT_ZERO("Event occurred at illegal state");
            break;
    }
}

/*===========================================================================*/
void CMDManager::HandleTermEvent(
        _in_ FSM_EVENT * p_event)
{
    XDEBUG_DEFINE_FUNC_INFO("CMDManager::HandleTermEvent");
    XDEBUG_TRACE1_0("In");
    switch(m_state)
    {
        case PREPARED:
            SetFSMState(WAIT_CMD_DEALLOC);
            CDISERVER_DeallocateCMD(
                    m_cmd_fd, 
                    m_base_address, 
                    m_size, 
                    CMDManager::DeAllocateCMDCallback, 
                    this);
            break;
        case UNINITIALIZED:
        case WAIT_CMD_REGISTERED:
        case WAIT_CMD_ALLOC:
        case WAIT_CMD_DEALLOC:
            MS_ASSERT_ZERO("Event occurred at unexpected state");
            break;
        case INVALID:
            MS_ASSERT_ZERO("Event occurred at illegal state");
            break;
    }
}

/*===========================================================================*/
void CMDManager::RegisterCMDCallback(
        _in_ CDISERVER_NFY_DATA * p_data)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("CMDManager::RegisterCMDCallback");
    XDEBUG_TRACE1_0("In");
    CMDManager * caller = (CMDManager*)(p_data->p_user_data);
    XDEBUG_TRACE1_1("Caller is %p" ,caller);
    FSM_EVENT event;
    event.data.cdi_server_data = p_data;
    event.type = REGISTER_CMD_CALLBACK_EVENT;
    caller->Fsm(&event);
}

/*===========================================================================*/
void CMDManager::AllocateCMDCallback(
        _in_ CDISERVER_NFY_DATA *p_data)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("CMDManager::AllocateCMDCallback");
    XDEBUG_TRACE1_0("In");
    CMDManager * caller = (CMDManager*)(p_data->p_user_data);
    XDEBUG_TRACE1_1("Caller is %p" ,caller);
    FSM_EVENT event;
    event.data.cdi_server_data = p_data;
    event.type = ALLOCATE_CMD_CALLBACK_EVENT;
    caller->Fsm(&event);
}

/*===========================================================================*/
void CMDManager::SetFSMState(
        _in_ STATE state)
{
    XDEBUG_DEFINE_FUNC_INFO("CMDManager::SetFSMState");
    XDEBUG_TRACE1_0("In");
    m_state = state;
}

/*===========================================================================*/
void CMDManager::DeAllocateCMDCallback(
        _in_ CDISERVER_NFY_DATA *p_data)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("CMDManager::DeAllocateCMDCallback");
    XDEBUG_TRACE1_0("In");
    CMDManager * caller = (CMDManager*)(p_data->p_user_data);
    FSM_EVENT event;
    event.data.cdi_server_data = p_data;
    event.type = DEALLOCATE_CMD_CALLBACK_EVENT;
    caller->Fsm(&event);
}

/*===========================================================================*/
void CMDManager::CallCMDManagerInit()
{
    /*We have to retrieve CF values now as moving to Event manager might result 
      in CF is already closed and no CF hanlde is valid. */
    
    RetrieveCFValues(); 
    
    EVENTMGR::CallNfyFunc(CallCMDManagerInitCallback, NULL, NULL, 0);
}

void CMDManager::RetrieveCFValues()
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("CMDManager::RetrieveCFValues");
    XDEBUG_TRACE1_0("In");
    XULONG      unused_length = 0 ; 
    XLONG       clients_count = 0 ;
    XLONG       max_size = 0;
    MS_STATUS   status = MS_STATUS_OK;
    m_max_clients = 0 ; 
    m_max_size = 0;

    /* In headless GW, this value shoudl be zero. also at the client */
    status = CONFIG_MGR_GetValueSignedInt32("MaxLocalPlaybacks", &clients_count);
    if (status == MS_STATUS_OK)
    {
        XDEBUG_TRACE1_1("Number of MaxLocalPlaybacks is : %d", clients_count); 
        m_max_clients += clients_count;
    }
    else
    {
        XDEBUG_ERR1_0("Failed to get MaxLocalPlaybacks from the config file");
    }

    status = CONFIG_MGR_GetValueSignedInt32("MaxLocalRecordings", &clients_count);
    if (status == MS_STATUS_OK)
    {
        XDEBUG_TRACE1_1("Number of MaxLocalRecordings is : %d", clients_count); 
        m_max_clients += clients_count;
    }
    else
    {
        XDEBUG_ERR1_0("Failed to get MaxLocalRecordings from the config file");
    }

    status = CONFIG_MGR_GetValueSignedInt32("MaxStreamsFromNetwork", &clients_count);
    if (status == MS_STATUS_OK)
    {
        XDEBUG_TRACE1_1("Number of MaxStreamsFromNetwork is : %d", clients_count); 
        m_max_clients += clients_count;
    }
    else
    {
        XDEBUG_ERR1_0("Failed to get MaxStreamsFromNetwork from the config file");
    }

    status = CONFIG_MGR_GetValueSignedInt32("MaxLiveToNetwork", &clients_count);
    if (status == MS_STATUS_OK)
    {
        XDEBUG_TRACE1_1("Number of MaxLiveToNetwork is : %d", clients_count); 
        m_max_clients += clients_count;
    }
    else
    {
        XDEBUG_ERR1_0("Failed to get MaxLiveToNetwork from the config file");
    }

    status = CONFIG_MGR_GetValueSignedInt32("MaxHorizontalClients", &clients_count);
    if (status == MS_STATUS_OK)
    {
        XDEBUG_TRACE1_1("Number of MaxHorizontalClients is : %d", clients_count); 
        m_max_clients += clients_count;
    }
    else
    {
        XDEBUG_ERR1_0("Failed to get MaxHorizontalClients from the config file");
    }

    status = CONFIG_MGR_GetValueSignedInt32("MaxSmoothStreamingVods", &clients_count);
    if (status == MS_STATUS_OK)
    {
        XDEBUG_TRACE1_1("Number of MaxSmoothStreamingVods is : %d", clients_count); 
        m_max_clients += clients_count;
    }
    else
    {
        XDEBUG_ERR1_0("Failed to get MaxSmoothStreamingVods  from the config file");
    }

    XDEBUG_TRACE1_1("Number of clients required CMD are : %d", m_max_clients); 

    status = CONFIG_MGR_GetValueStr("CmdDevicePath",256,s_cmd_device_path, &unused_length);
    if (status == MS_STATUS_OK)
    {
        XDEBUG_TRACE1_1("CmdDevicePath: %s ", s_cmd_device_path); 
    }
    else
    {
        XDEBUG_ERR1_0("Failed to get CmdDevicePath from the config file");
    }

    status = CONFIG_MGR_GetValueSignedInt32("CmdDeviceMaxSize", &max_size);
    if (status == MS_STATUS_OK)
    {
        m_max_size = max_size;
        XDEBUG_TRACE1_1("CmdDeviceMaxSize: %d ", m_max_size); 
    }
    else
    {
        XDEBUG_ERR1_0("Failed to get CmdDeviceMaxSize from the config file");
    }


#ifdef MS_ENABLE_DRM_WITH_GPDMA /* Only for UPC project */
    if(m_max_clients > 9) /* 9 is UPC max CMD clients */
    {
        m_max_clients = 9;
        XDEBUG_WARN1_0("setting m_max_clients = 9 - UPC max CMD clients.");
    }
#endif


}
/*===========================================================================*/
void CMDManager::CallCMDManagerInitCallback(
        _in_ EVENTMGR_NFY_DATA nfy_data)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("CallCMDManagerInitCallback");
    XDEBUG_TRACE1_0("In");
    s_m_cmd_manager.InitManager();
}

/*===========================================================================*/
void CMDManager::CallCMDManagerTerm(void)
{
    EVENTMGR::CallNfyFunc(CallCMDManagerTermCallback, NULL, NULL, 0);
}

/*===========================================================================*/
void CMDManager::CallCMDManagerTermCallback(
        _in_ EVENTMGR_NFY_DATA nfy_data)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("CMDManager::CallCMDManagerTermCallback");
    XDEBUG_TRACE1_0("In");
    s_m_cmd_manager.TermManager();
}
