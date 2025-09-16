#include "../inc/drm_sim_server.hpp"
#include "../inc/drm_sim_control.hpp"
#include <unistd.h>
#include "../inc/drm_sim_common.h"

#include <poll.h>
#include <cstring>

DRM_PRINT_DEFINE_FILE(E_XDEBUG_MS_DRM_SIM_SERVER_FILE_ID, "drm_sim_server.cpp");

#define DRM_SERVER_ASSERT(a, b) if (!b) {\
	DRM_PRINT1_0(a);						\
    	DRM_SIM_ASSERT(b);\
    }

#undef DRM_PRINT_DEFINE_FUNC
#define DRM_PRINT_DEFINE_FUNC(x) printf("elad")

#undef DRM_PRINT1_0
#define DRM_PRINT1_0(x) printf("elad")

#undef DRM_PRINT1_1
#define DRM_PRINT1_1(x,y) printf("elad")

#undef DRM_PRINT1_2
#define DRM_PRINT1_2(x,y,yy) printf("elad")

#undef DRM_PRINT1_7
#define DRM_PRINT1_7(x,y,yy,yyy,yyyy,yyyyy,yyyyyy,yyyyyyy) printf("elad")

#undef DRM_SIM_ASSERT
#define DRM_SIM_ASSERT(x) printf("meital")

extern "C"
{

#undef STAT
#define  STAT Static
    void SetNextDRMMode(int mode)
    {
//	DRM_PRINT_DEFINE_FUNC("SetNextDRMMode"); 	
	switch(mode)
	{
	    case DRM_SIM_CONTROL_PLAYBACK_MODE:
//		DRM_PRINT1_0("mode is DRM_SIM_CONTROL_PLAYBACK_MODE");
 		DRM_SERVER::GetInstance().SetNextDRMMode(mode);
		break;
	    case DRM_SIM_CONTROL_RECORD_MODE:
//		DRM_PRINT1_0("mode is DRM_SIM_CONTROL_RECORD_MODE");
 		DRM_SERVER::GetInstance().SetNextDRMMode(mode);
		break;
	    case DRM_SIM_CONTROL_RECORD_MULTIPLE_INDICES_MODE:
//		DRM_PRINT1_0("mode is DRM_SIM_CONTROL_RECORD_MULTIPLE_INDICES_MODE");
 		DRM_SERVER::GetInstance().SetNextDRMMode(mode);
		break;
	    default:
	//	DRM_PRINT1_0("mode is unknown.");
	//	DRM_SIM_ASSERT(0);
		break;
	}
    }
#undef STAT
#define  STAT

    void SetNextDRMParams(
	uint32_t alignment,
	uint32_t chunk_min_size,
	uint32_t chunk_max_size,
	uint32_t granuality,
	int num_op,
	int inplace,
	XBOOL useIV)
    {
	
	DRM_SERVER &server = DRM_SERVER::GetInstance();
	server.SetNextObjectCaps(
	    num_op, 
	    (inplace == DRM_SIM_CONTROL_INPLACE)? true:false,
	    alignment, 
	    granuality, 
	    chunk_max_size, 
	    chunk_min_size,
	    useIV);
    }

}

DRM_SERVER DRM_SERVER::s_instance;

void DRM_SERVER::WriteMessage(MESSAGE *p_message)
{
#ifndef MS_DRM_VIDEOGUARD_SIM_NO_THREADS
 //   DRM_PRINT_DEFINE_FUNC("DRM_SERVER::WriteMessage");    
    int bytes_written;
    bytes_written = write(m_write_fd, p_message, sizeof(MESSAGE));
    //   DRM_SIM_ASSERT (sizeof(MESSAGE) == bytes_written);
#else
    ProcessMessage(p_message);
#endif
}

void DRM_SERVER::SetUserData(VGC_DRM_HANDLE handle, uint32_t user_data)
{
    MESSAGE message;
    message.type = E_MESSAGE_TYPE_SET_USER_DATA;
    message.sync = true;
    message.u.set_user_data_params.handle = handle;
    message.u.set_user_data_params.user_data = user_data;
    WriteMessage(&message);
    StartSync();
}

void DRM_SERVER::GetUserData(VGC_DRM_HANDLE handle, uint32_t *user_data)
{
    MESSAGE message;
    message.type = E_MESSAGE_TYPE_GET_USER_DATA;
    message.u.get_user_data_params.handle = handle;
    message.u.get_user_data_params.p_user_data = user_data;

/* GetUserDara will be called on the server thread context.
   Therefor, the call should not be written to the pipe
    message.sync = true;

    WriteMessage(&message);
    StartSync();
*/

    message.sync = false;
    ProcessMessage(&message);

}


void DRM_SERVER::Operate(
    VGC_DRM_HANDLE obj_handle, 
    const uint8_t* src, 
    uint8_t* inter, 
    uint8_t* dest, 
    uint32_t length, 
    uint32_t cookie)
{
    MESSAGE message;
    message.type = E_MESSAGE_TYPE_OPERATE;
    message.sync = false;
    message.u.operate_params.handle = obj_handle;
    message.u.operate_params.src = src;
    message.u.operate_params.inter = inter;
    message.u.operate_params.dest = dest;
    message.u.operate_params.length = length;
    message.u.operate_params.cookie = cookie;
    WriteMessage(&message);
}

bool DRM_SERVER::SetNotifyCallback(VGC_DRM_HANDLE handle, VGC_DRM_ClientNotify *cb)
{
    MESSAGE message;
    bool res;
    message.type = E_MESSAGE_TYPE_SET_NOTIFY_CALLBACK;
    message.sync = true;
    message.u.set_notify_cb_params.handle = handle;
    message.u.set_notify_cb_params.p_res = &res;    
    message.u.set_notify_cb_params.cb = cb;
    WriteMessage(&message);
    StartSync();
    return  res;
}

bool DRM_SERVER::SetOperationCallbcack(VGC_DRM_HANDLE handle, VGC_DRM_CONTENT_OperationNotify *cb)
{
    MESSAGE message;
    bool res;
    message.type = E_MESSAGE_TYPE_SET_OPERATION_CALLBACK;
    message.sync = true;
    message.u.set_operation_cb_params.handle = handle;
    message.u.set_operation_cb_params.p_res = &res;    
    message.u.set_operation_cb_params.cb = cb;
    WriteMessage(&message);
    StartSync();
    return  res;
}

bool DRM_SERVER::CreateObject(VGC_DRM_HANDLE *p_handle)
{
//     DRM_PRINT_DEFINE_FUNC("DRM_SERVER::CreateObject");
    MESSAGE message;
    bool res = false;
    message.type = E_MESSAGE_TYPE_CREATE_OBJECT;
    message.sync = true;
    message.u.create_object_params.p_res = &res;
    message.u.create_object_params.p_handle = p_handle;
    WriteMessage(&message);
    StartSync();
//     DRM_PRINT1_2("CreateObject done. res=%s, handle=%d", (res)? "true":"false", *p_handle);
    return  res;
}

bool DRM_SERVER::DestroyObject(VGC_DRM_HANDLE handle)
{
    MESSAGE message;
    bool res = false;
    message.type = E_MESSAGE_TYPE_DESTROY_OBJECT;
    message.sync = true;
    message.u.destroy_object_params.p_res = &res;
    message.u.destroy_object_params.handle = handle;
    WriteMessage(&message);
    StartSync();
    return  res;
}


bool DRM_SERVER::GetCryptoParameters(
    VGC_DRM_HANDLE obj_handle, 
    VGC_DRM_CONTENT_DRIVERS_PARAMS* p_drv_params, 
    VGC_DRM_CONTENT_OPERATION_PARAMS* p_op_params)
{
    MESSAGE message;
    bool res = false;
    message.type = E_MESSAGE_TYPE_GET_CRYPTO_PARAMS;
    message.sync = true;
    message.u.get_crypto_params.p_res = &res;
    message.u.get_crypto_params.handle = obj_handle;
    message.u.get_crypto_params.p_drv_params = p_drv_params;
    message.u.get_crypto_params.p_op_params = p_op_params;
    WriteMessage(&message);
    StartSync();
    return  res;    
}

bool DRM_SERVER::GetSublicenseIndex(
    VGC_DRM_HANDLE obj_handle, 
    uint8_t *p_index,
    uint32_t *p_length)
{
    MESSAGE message;
    bool res = false;
    message.type = E_MESSAGE_TYPE_GET_SUBLICENSE;
    message.sync = true;
    message.u.get_sublicense_params.p_res = &res;
    message.u.get_sublicense_params.handle = obj_handle;
    message.u.get_sublicense_params.p_index = p_index;
    message.u.get_sublicense_params.p_length = p_length;
    WriteMessage(&message);
    StartSync();
    return  res;    
}

bool DRM_SERVER::SetSublicenseIndex(
    VGC_DRM_HANDLE obj_handle, 
    uint8_t *index,
    uint32_t length)
{
    DRM_PRINT_DEFINE_FUNC("DRM_SERVER::SetSublicenseIndex");    
    MESSAGE message;
    bool res = false;

    DRM_SIM_ASSERT(length <= 64);

    message.type = E_MESSAGE_TYPE_SET_SUBLICENSE;
    message.sync = true;
    message.u.set_sublicense_params.p_res = &res;
    message.u.set_sublicense_params.handle = obj_handle;
    memcpy(message.u.set_sublicense_params.index, index, length);
    message.u.set_sublicense_params.length = length;
    WriteMessage(&message);
    StartSync();
    return  res;    
}

bool DRM_SERVER::AssignLicenseByIdentifier (
    VGC_DRM_HANDLE obj_handle, 
    const uint8_t *lic_identifier, 
    uint32_t length)
{
    MESSAGE message;
    bool res = true;
    message.type = E_MESSAGE_TYPE_ASSIGN_LICENSE_BY_IDENTIFIER;
    message.sync = true;
    message.u.assign_license_params.handle = obj_handle;
    message.u.assign_license_params.lic_identifier = lic_identifier;
    message.u.assign_license_params.length = length;
    message.u.assign_license_params.p_res = &res;    
    WriteMessage(&message);
    StartSync();
    return  res;    
}

bool DRM_SERVER::Prepare (
    VGC_DRM_HANDLE obj_handle)
{
    MESSAGE message;
    bool res = true;
    message.type = E_MESSAGE_TYPE_PREPARE;
    message.sync = false;
    message.u.prepare_params.handle = obj_handle;
    WriteMessage(&message);
    return  res;    
}

bool DRM_SERVER::Free(
    VGC_DRM_HANDLE obj_handle)
{
    MESSAGE message;
    bool res = true;
    message.type = E_MESSAGE_TYPE_FREE;
    message.sync = false;
    message.u.free_params.handle = obj_handle;
    WriteMessage(&message);
    return  res;    
}
    
bool DRM_SERVER::GetStatus (
    VGC_DRM_HANDLE obj_handle, 
    uint32_t *status_flags, 
    uint32_t *reserved )
{
    MESSAGE message;
    bool res = true;
    message.type = E_MESSAGE_TYPE_GET_STATUS;
    message.u.get_status_params.handle = obj_handle;
    message.u.get_status_params.status_flags = status_flags;
    message.u.get_status_params.reserved = reserved;


/* GetStatus will be called on the server thread context.
   Therefor, the call should not be written to the pipe
    message.sync = true;

    WriteMessage(&message);
    StartSync();
*/

    message.sync = false;
    ProcessMessage(&message);

    return  res;    
}

bool DRM_SERVER::SetChunksProperties(
    VGC_DRM_HANDLE obj_handle,
    VGC_DRM_CONTENT_CHUNKS_PARAMS* params)
{
    MESSAGE message;
    bool res = true;
    message.type = E_MESSAGE_TYPE_SET_CHUNK_PROPERTIES;
    message.sync = false;
    message.u.set_chunk_properties_params.handle = obj_handle;
    message.u.set_chunk_properties_params.params = params;
    WriteMessage(&message);
    return  res;    
}

void DRM_SERVER::Start(void)
{
#ifndef MS_DRM_VIDEOGUARD_SIM_NO_THREADS 
    int pipe_fds[2];
    int res;
  //  DRM_PRINT_DEFINE_FUNC("DRM_SERVER::Start");    
#endif    
    int i;
    /* Invalidate all DRM clients */
    for(i=0; i<MAX_NUM_CLIENTS; ++i)
    {
	m_drm_clients[i].Unconfigure();
    }

#ifndef MS_DRM_VIDEOGUARD_SIM_NO_THREADS 
    /* Create the pipe fd */
    res = pipe(pipe_fds);
  //  DRM_SIM_ASSERT(0 == res);
    m_read_fd = pipe_fds[0];
    m_write_fd = pipe_fds[1];

/* Init the sync sem */
    sem_init(&m_sync_sem, 0, 0);
/* Start the server thread */
    m_is_running = true;
    pthread_create(&m_server_thread, NULL, ServerThreadFunc, this);
#endif
}

void DRM_SERVER::Stop(void)
{
 //    DRM_PRINT_DEFINE_FUNC("DRM_SERVER::Stop");
    MESSAGE message;
//     DRM_PRINT1_0("In");
    message.type = E_MESSAGE_TYPE_KILL;
    WriteMessage(&message);
    
#ifndef MS_DRM_VIDEOGUARD_SIM_NO_THREADS
    pthread_join(m_server_thread, NULL);
    sem_destroy(&m_sync_sem);
    close(m_read_fd);
    close(m_write_fd);
#endif
//     DRM_PRINT1_0("Done");
}


void DRM_SERVER::Init(void)
{
  //  DRM_PRINT_DEFINE_FUNC("DRM_SERVER::Init");
  //  DRM_PRINT1_0("In");
    GetInstance().Start();   
}

void DRM_SERVER::Term(void)
{
    GetInstance().Stop();
}

DRM_SERVER &DRM_SERVER::GetInstance()
{
    return s_instance;
}


DRM_SERVER::DRM_SERVER(void)
{
    m_num_op_required = 0;
    m_inplace_supported = true;
    m_alignment = 0x1;
    m_is_running = false;
    m_num_clients = 0;
    m_read_fd = -1;
    m_write_fd = -1;
    m_drm_mode = DRM_SIM_CONTROL_UNDEFINED_MODE;
}


DRM_SERVER::~DRM_SERVER(void)
{
}


void DRM_SERVER::SetNextObjectCaps(
    int num_op_required, 
    bool inplace_supported,
    uint32_t alignment,
    uint32_t granuality,
    uint32_t chunk_max_size,
    uint32_t chunk_min_size,
    bool useIV)
{
  //  DRM_PRINT_DEFINE_FUNC("DRM_SERVER::SetNextObjectCaps"); 
 //   DRM_PRINT1_7("num_op_required=%d, inplace_supported=%s, alignment=%X, granuality=%X, chunk_max_size=%X, chunk_min_size=%X useIV=%s",
//		 num_op_required, 
//		 (inplace_supported)? "true":"false", 
//		 alignment, 
//		 granuality,
//		 chunk_max_size,
//		 chunk_min_size,
//		 XBOOL_TO_STRING(useIV));
    m_num_op_required = num_op_required;
    m_inplace_supported = inplace_supported;
    m_alignment = alignment;
    m_granuality = granuality;
    m_min_chunk_size = chunk_min_size;
    m_max_chunk_size = chunk_max_size;    
    m_useIV = useIV;
}

void DRM_SERVER::SetNextDRMMode(int mode)
{
    m_drm_mode = mode;
}



void DRM_SERVER::StartSync(void)
{
#ifndef MS_DRM_VIDEOGUARD_SIM_NO_THREADS
    sem_wait(&m_sync_sem);
#endif
}


void DRM_SERVER::EndSync(void)
{
#ifndef MS_DRM_VIDEOGUARD_SIM_NO_THREADS
    sem_post(&m_sync_sem);
#endif
}

bool DRM_SERVER::GetClientByHandle(VGC_DRM_HANDLE handle, DRM_CLIENT **p_client)
{
//    DRM_PRINT_DEFINE_FUNC("DRM_SERVER::GetClientByHandle");
    uint32_t index = ((uint32_t)handle);
    *p_client = NULL;

//    DRM_SERVER_ASSERT("Invalid handle", 
//		      (index >= (VGC_DRM_HANDLE)0x0)
//		      && ((VGC_DRM_HANDLE)MAX_NUM_CLIENTS > index));

    if ((index < (VGC_DRM_HANDLE)0x0)
	|| ((VGC_DRM_HANDLE)MAX_NUM_CLIENTS <= index))
    {
	return false;
    }

//    DRM_SERVER_ASSERT("Invalid handle", 
//		      (m_drm_clients[index].IsConfigured()));

    if (!m_drm_clients[index].IsConfigured())
    {
	
	return false;
    }
    *p_client = &m_drm_clients[index];
    return true;
}


void DRM_SERVER::ProcessMessage(MESSAGE *p_message)
{
 //   DRM_PRINT_DEFINE_FUNC("DRM_SERVER::ProcessMessage");
    DRM_CLIENT *p_client;
    
    DRM_PRINT1_1("Message type = %s", MessageTypeToString(p_message->type));

    switch(p_message->type)
    {
	case E_MESSAGE_TYPE_KILL:
	    m_is_running = false;
	    break;
	case E_MESSAGE_TYPE_CREATE_OBJECT:
	    int i;
	    *p_message->u.create_object_params.p_res = false;
	    *p_message->u.create_object_params.p_handle = -1;
	    
	    for(i=0; i<MAX_NUM_CLIENTS; ++i)
	    {
		if (!m_drm_clients[i].IsConfigured())
		{
		    *(p_message->u.create_object_params.p_handle) = (VGC_DRM_HANDLE)i;
		    *(p_message->u.create_object_params.p_res) = true;
		    if (DRM_SIM_CONTROL_UNDEFINED_MODE == m_drm_mode)
			m_drm_clients[i].Configure((VGC_DRM_HANDLE)i);
		    else
			m_drm_clients[i].Configure((VGC_DRM_HANDLE)i, m_drm_mode);
		    break;
		}
	    }
	    break;
	case E_MESSAGE_TYPE_DESTROY_OBJECT:
	    if (!GetClientByHandle(p_message->u.destroy_object_params.handle, &p_client))
	    {
		*p_message->u.destroy_object_params.p_res = false;
//		DRM_SERVER_ASSERT("failed to find handle", 0);
		break;
	    }
	    p_client->Unconfigure();
	    *p_message->u.destroy_object_params.p_res = true;
	    break;
	case E_MESSAGE_TYPE_OPERATE:
	    if (!GetClientByHandle(p_message->u.operate_params.handle, &p_client))
	    {
//		DRM_SERVER_ASSERT("failed to find handle", 0);
		break;
	    }
	    p_client->Operate(
		p_message->u.operate_params.src, 
		p_message->u.operate_params.dest,
		p_message->u.operate_params.length);
	    break;
	case E_MESSAGE_TYPE_SET_USER_DATA:
	    if (!GetClientByHandle(p_message->u.set_user_data_params.handle, &p_client))
	    {
//		DRM_SERVER_ASSERT("failed to find handle", 0);
		break;
	    }
//	    DRM_PRINT1_1("E_MESSAGE_TYPE_SET_USER_DATA, user_data=%d", 
//			    p_message->u.set_user_data_params.user_data);
	    p_client->SetUserData(
		p_message->u.set_user_data_params.user_data);
	    break;
	case E_MESSAGE_TYPE_GET_USER_DATA:
	    if (!GetClientByHandle(p_message->u.get_user_data_params.handle, &p_client))
	    {
		//DRM_SERVER_ASSERT("failed to find handle", 0);
		break;
	    }
	    p_client->GetUserData(
		p_message->u.get_user_data_params.p_user_data);
//	    DRM_PRINT1_1("E_MESSAGE_TYPE_GET_USER_DATA, user_data=%d", 
//			    *(p_message->u.get_user_data_params.p_user_data));
	    break;
	case E_MESSAGE_TYPE_SET_OPERATION_CALLBACK:
	    if (!GetClientByHandle(p_message->u.set_operation_cb_params.handle, &p_client))
	    {
		*p_message->u.set_operation_cb_params.p_res = false;
//		DRM_SERVER_ASSERT("failed to find handle", 0);
		break;
	    }
	    p_client->SetOperationCallbcack(
		p_message->u.set_operation_cb_params.cb);
	    *p_message->u.set_operation_cb_params.p_res = true;
	    break;
	case E_MESSAGE_TYPE_SET_NOTIFY_CALLBACK:
	    if (!GetClientByHandle(p_message->u.set_notify_cb_params.handle, &p_client))
	    {
		*p_message->u.set_notify_cb_params.p_res = false;
//		DRM_SERVER_ASSERT("failed to find handle", 0);
		break;
	    }
	    p_client->SetNotifyCallback(
		p_message->u.set_notify_cb_params.cb);
	    *p_message->u.set_notify_cb_params.p_res = true;
	    break;
	case E_MESSAGE_TYPE_GET_CRYPTO_PARAMS:
	    if (!GetClientByHandle(p_message->u.get_crypto_params.handle, &p_client))
	    {
		*p_message->u.get_crypto_params.p_res = false;
//		DRM_SERVER_ASSERT("failed to find handle", 0);
		break;
	    }
	    p_message->u.get_crypto_params.p_drv_params->alignment = m_alignment;
	    p_message->u.get_crypto_params.p_drv_params->inplace_supported = 
		(m_inplace_supported == true)? VGC_YES:VGC_NO; 
	    p_message->u.get_crypto_params.p_drv_params->data_size_min = 0x1;
	    p_message->u.get_crypto_params.p_drv_params->data_size_max = 0xA00000; /* 10 Medga Bytes */
	    p_message->u.get_crypto_params.p_drv_params->data_size_granularity = 1;	    
	    p_message->u.get_crypto_params.p_op_params->num_op_required = m_num_op_required;

	    *p_message->u.get_crypto_params.p_res = true;
	    
	    // DRM_PRINT1_2("p_op_params=%p, p_drv_params=%p", 
	    //	 p_message->u.get_crypto_params.p_op_params,
	    //	 p_message->u.get_crypto_params.p_drv_params);
	    break;
	case E_MESSAGE_TYPE_SET_SUBLICENSE:
	    if (!GetClientByHandle(p_message->u.set_sublicense_params.handle, &p_client))
	    {
		*p_message->u.set_sublicense_params.p_res = false;
//		DRM_SERVER_ASSERT("failed to find handle", 0);
		break;
	    }
	    p_client->SetSublicenseIndex(
		p_message->u.set_sublicense_params.index,
		p_message->u.set_sublicense_params.length);
	    *p_message->u.set_sublicense_params.p_res = true;
	    break;
	case E_MESSAGE_TYPE_GET_SUBLICENSE:
	    if (!GetClientByHandle(p_message->u.get_sublicense_params.handle, &p_client))
	    {
		*p_message->u.get_sublicense_params.p_res = false;
//		DRM_SERVER_ASSERT("failed to find handle", 0);
		break;
	    }
	    p_client->GetSublicenseIndex(
		p_message->u.get_sublicense_params.p_index,
		p_message->u.get_sublicense_params.p_length);
	    *p_message->u.get_sublicense_params.p_res = true;
	    break;
	case E_MESSAGE_TYPE_ASSIGN_LICENSE_BY_IDENTIFIER:
	    if (!GetClientByHandle(p_message->u.assign_license_params.handle, &p_client))
	    {
//		DRM_SERVER_ASSERT("failed to find handle", 0);
		break;
	    }
//	    DRM_PRINT1_2("lic_identifier=%s, lic_identifier=%d",
//			 p_message->u.assign_license_params.lic_identifier,
//			 p_message->u.assign_license_params.length);
	    *p_message->u.assign_license_params.p_res = 
		p_client->AssignLicenseByIdentifier(
		    p_message->u.assign_license_params.lic_identifier,
		    p_message->u.assign_license_params.length);
	    break;
	case E_MESSAGE_TYPE_PREPARE:
	    if (!GetClientByHandle(p_message->u.prepare_params.handle, &p_client))
	    {
//		DRM_SERVER_ASSERT("failed to find handle", 0);
		break;
	    }
	    p_client->Prepare();		
	    break;
	case E_MESSAGE_TYPE_FREE:
	    if (!GetClientByHandle(p_message->u.free_params.handle, &p_client))
	    {
	//	DRM_SERVER_ASSERT("failed to find handle", 0);
		break;
	    }
	    p_client->Free();		
	    break;
	case E_MESSAGE_TYPE_GET_STATUS:
	    if (!GetClientByHandle(p_message->u.get_status_params.handle, &p_client))
	    {
//		DRM_SERVER_ASSERT("failed to find handle", 0);
		break;
	    }
	    p_client->GetStatus(
		p_message->u.get_status_params.status_flags,
		p_message->u.get_status_params.reserved);
	    break;
	case E_MESSAGE_TYPE_SET_CHUNK_PROPERTIES:
	    if (!GetClientByHandle(p_message->u.get_status_params.handle, &p_client))
            {
  //              DRM_SERVER_ASSERT("failed to find handle", 0);
                break;
            }
//	    DRM_PRINT1_7("Got SetChunksProperties version=%d valid_mask=%X src_device_instance=%X intermediate_device_instance=%X dest_device_instance=%X chunk_flags=%X polarity=%d\n",
//			 p_message->u.set_chunk_properties_params.params->version,
//			 p_message->u.set_chunk_properties_params.params->valid_mask,
//			 p_message->u.set_chunk_properties_params.params->src_device_instance,
	    //		 p_message->u.set_chunk_properties_params.params->intermediate_device_instance,
	    //	 p_message->u.set_chunk_properties_params.params->dest_device_instance,
	    //	 p_message->u.set_chunk_properties_params.params->chunk_flags,
	    //	 p_message->u.set_chunk_properties_params.params->polarity);
	    break;
	case E_MESSAGE_TYPE_LAST:
	case E_MESSAGE_TYPE_INVALID:
	    break;
    }
    if (p_message->sync)
    {
	EndSync();
    }
   
}

void *DRM_SERVER::ServerThreadFunc(void *arg)
{
//    DRM_PRINT_DEFINE_FUNC("DRM_SERVER::ServerThreadFunc");
    DRM_SERVER &server = GetInstance();

    struct pollfd fds[1];
    int bytes_read;
    int res;
    MESSAGE message;

    fds[0].fd = server.m_read_fd;
    fds[0].events = POLLIN;
    fds[0].revents = 0x0;
    
    while(server.m_is_running)
    {
	fds[0].revents = 0x0;
	res = poll(fds, 1, -1);
//	DRM_SIM_ASSERT(res > 0); /* Since the poll timeout is infinite, 
//			    the poll result should be greater than zero */

//	DRM_SIM_ASSERT(fds[0].revents == fds[0].events); /* Make sure that only that poll returned only 
//						    the requested events, with no errors */

	//DRM_PRINT1_0("reading from pipe...");

	bytes_read = read(server.m_read_fd, &message, sizeof(MESSAGE));
	
	//DRM_SIM_ASSERT(sizeof(MESSAGE) == bytes_read);
	server.ProcessMessage(&message);
    }
    
    return NULL;
}


const char *DRM_SERVER::MessageTypeToString(MESSAGE_TYPE type)
{
 //   DRM_PRINT_DEFINE_FUNC("DRM_SERVER::MessageTypeToString");    
    switch(type)
    {
	case E_MESSAGE_TYPE_INVALID:
	    return "E_MESSAGE_TYPE_INVALID";
	case E_MESSAGE_TYPE_KILL:
	    return "E_MESSAGE_TYPE_KILL";
	case E_MESSAGE_TYPE_CREATE_OBJECT:
	    return "E_MESSAGE_TYPE_CREATE_OBJECT";
	case E_MESSAGE_TYPE_DESTROY_OBJECT:
	    return "E_MESSAGE_TYPE_DESTROY_OBJECT";
	case E_MESSAGE_TYPE_OPERATE:
	    return "E_MESSAGE_TYPE_OPERATE";
 	case E_MESSAGE_TYPE_SET_USER_DATA:
	    return "E_MESSAGE_TYPE_SET_USER_DATA";
 	case E_MESSAGE_TYPE_GET_USER_DATA:
	    return "E_MESSAGE_TYPE_GET_USER_DATA";
	case E_MESSAGE_TYPE_SET_OPERATION_CALLBACK:
	    return "E_MESSAGE_TYPE_SET_OPERATION_CALLBACK";
	case E_MESSAGE_TYPE_SET_NOTIFY_CALLBACK:
	    return "E_MESSAGE_TYPE_SET_NOTIFY_CALLBACK";
	case E_MESSAGE_TYPE_GET_CRYPTO_PARAMS:
	    return "E_MESSAGE_TYPE_GET_CRYPTO_PARAMS";
	case E_MESSAGE_TYPE_SET_SUBLICENSE:
	    return "E_MESSAGE_TYPE_SET_SUBLICENSE";
	case E_MESSAGE_TYPE_GET_SUBLICENSE:
	    return "E_MESSAGE_TYPE_GET_SUBLICENSE";
	case E_MESSAGE_TYPE_ASSIGN_LICENSE_BY_IDENTIFIER:
	    return "E_MESSAGE_TYPE_ASSIGN_LICENSE_BY_IDENTIFIER";
	case E_MESSAGE_TYPE_PREPARE:
	    return "E_MESSAGE_TYPE_PREPARE";
	case E_MESSAGE_TYPE_FREE:
	    return "E_MESSAGE_TYPE_FREE";
	case E_MESSAGE_TYPE_GET_STATUS:
	    return "E_MESSAGE_TYPE_GET_STATUS";		
	case E_MESSAGE_TYPE_SET_CHUNK_PROPERTIES:
	    return "E_MESSAGE_TYPE_SET_CHUNK_PROPERTIES";
	case E_MESSAGE_TYPE_LAST:
	    return "E_MESSAGE_TYPE_LAST";

    }
    //DRM_SIM_ASSERT(0); /* assert, this is not a vlid case */
    return "Unknown";
}


