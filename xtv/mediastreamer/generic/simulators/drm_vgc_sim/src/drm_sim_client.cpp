#include "../inc/drm_sim_client.hpp"
#include "../inc/drm_sim_control.hpp"
#include <cassert>
#include <cstring>
#include <ctime>
#include <cstdlib>

#include "../inc/drm_sim_common.h"



DRM_PRINT_DEFINE_FILE(E_XDEBUG_MS_DRM_SIM_CLIENT_FILE_ID, "drm_client.cpp");

#undef DRM_PRINT_DEFINE_FUNC
#define DRM_PRINT_DEFINE_FUNC(x) printf("elad")

#undef DRM_PRINT1_0
#define DRM_PRINT1_0(x) printf("elad")

#undef DRM_PRINT1_1
#define DRM_PRINT1_1(x,y) printf("elad")

#undef DRM_PRINT1_2
#define DRM_PRINT1_2(x,y,yy) printf("elad")

#undef DRM_PRINT1_3
#define DRM_PRINT1_3(x,y,yy,yyy) printf("elad")

#undef DRM_SIM_ASSERT
#define DRM_SIM_ASSERT(x) printf("meital")


void DRM_CLIENT::SetUserData(uint32_t user_data)
{
    m_user_data = user_data;
}

void DRM_CLIENT::GetUserData(uint32_t *user_data)
{
    *user_data = m_user_data;
}


void DRM_CLIENT::Operate(const uint8_t * src, uint8_t *dest, uint32_t length)
{
    m_current_strategy->Operate(src, dest, length);
}

void DRM_CLIENT::SetOperationCallbcack(VGC_DRM_CONTENT_OperationNotify cb)
{
    m_operation_callback = cb;
}

void DRM_CLIENT::SetNotifyCallback(VGC_DRM_ClientNotify cb)
{
    m_notify_callback = cb;
}
   
void *DRM_CLIENT::GetOperationCallbcack()
{
    return NULL;
}

void *DRM_CLIENT::GetNotifyCallback()
{
    return NULL;
}

void DRM_CLIENT::Configure(VGC_DRM_HANDLE handle)
{
//    DRM_PRINT_DEFINE_FUNC("DRM_CLIENT::Configure");
//    DRM_PRINT1_0("Setting the strategy to default strategy");
    m_is_configured = true;
    m_current_strategy = &m_default_srategy;
    m_default_srategy.SetDRMClient(this);
    m_record_srategy.SetDRMClient(this);
    m_record_multiple_indices_srategy.SetDRMClient(this);
    m_playback_srategy.SetDRMClient(this);
    m_handle = handle;
    m_current_strategy->Init();
}

void DRM_CLIENT::Configure(VGC_DRM_HANDLE handle, int mode)
{
    //  DRM_PRINT_DEFINE_FUNC("DRM_CLIENT::Configure");
//    DRM_PRINT1_0("Setting the strategy to default strategy");
    m_is_configured = true;
    m_handle = handle;
    switch(mode)
    {
	case DRM_SIM_CONTROL_PLAYBACK_MODE:
	    //    DRM_PRINT1_0("mode is DRM_SIM_CONTROL_PLAYBACK_MODE");
	    m_current_strategy = &m_playback_srategy;
	    break;
	case DRM_SIM_CONTROL_RECORD_MODE:
	    //DRM_PRINT1_0("mode is DRM_SIM_CONTROL_RECORD_MODE");
	    m_current_strategy = &m_record_srategy;
	    break;
	case DRM_SIM_CONTROL_RECORD_MULTIPLE_INDICES_MODE:
	    //   DRM_PRINT1_0("mode is DRM_SIM_CONTROL_RECORD_MULTIPLE_INDICES_MODE");
	    m_current_strategy = &m_record_multiple_indices_srategy;
	    break;
	default:
	    //DRM_PRINT1_0("mode is unknown.");
	    //DRM_SIM_ASSERT(0);
	    m_current_strategy = &m_default_srategy;
	    break;
    }
    m_current_strategy->SetDRMClient(this);
    m_current_strategy->Init();
}


void DRM_CLIENT::Unconfigure()
{
    m_is_configured = false;
    m_user_data = 0x0;
    m_operation_callback = NULL;
    m_notify_callback = NULL;
    m_handle = 0x0;
    m_sub_index[0] = 0x0;
    m_sub_length = -1;
    m_is_prepared = false;
    m_sub_index_current_length = 0x0;
    m_first_operation = true;
    m_current_strategy = &m_default_srategy;
}


bool DRM_CLIENT::IsConfigured()
{
    return m_is_configured;
}


void DRM_CLIENT::GetSublicenseIndex(
    uint8_t* p_index, 
    uint32_t *p_length)
{
    m_current_strategy->GetSublicenseIndex(p_index, p_length);
}

void DRM_CLIENT::SetSublicenseIndex(
    uint8_t *index, 
    uint32_t length)
{
    m_current_strategy->SetSublicenseIndex(index, length);
}

bool DRM_CLIENT::AssignLicenseByIdentifier(
    const uint8_t *lic_identifier, 
    uint32_t length)
{
    //  DRM_PRINT_DEFINE_FUNC("DRM_CLIENT::AssignLicenseByIdentifier");
    //DRM_PRINT1_2("lic_identifier=%s, lic_identifier=%d", 
//		 lic_identifier, length);
//DRM_SIM_ASSERT(length <= 64);
    m_lic_identifier_length = length;
    memset(m_lic_identifier, 0, 65);
    memcpy(m_lic_identifier, lic_identifier, length);
    return true;
}

void DRM_CLIENT::Prepare(void)
{
    //  DRM_PRINT_DEFINE_FUNC("DRM_CLIENT::Prepare");
    // DRM_PRINT1_0("In");
    m_is_prepared = true;

    m_sub_length = 0x4;
    memcpy(m_sub_index, "EREZ", m_sub_length);
    m_sub_index_current_length = 0x0;
    m_first_operation = true;

    m_status_flags = VGC_DRM_STATUS_OK;

    (*m_operation_callback)(m_handle, VGC_DRM_CONTENT_OPERATION_ID_PREPARE, VGC_DRM_CONTENT_OPERATION_STATUS_OK, 0x0, 0, 0);
}

void DRM_CLIENT::Free(void)
{
    m_is_prepared = false;
    (*m_operation_callback)(m_handle, VGC_DRM_CONTENT_OPERATION_ID_FREE, VGC_DRM_CONTENT_OPERATION_STATUS_OK, 0x0, 0, 0);
}


void DRM_CLIENT::GetStatus(
    uint32_t *status_flags,
    uint32_t *reserved)
{
    *status_flags = m_status_flags;
}


void DRM_CLIENT::DRM_CLIENT_STRATEGY::Init()
{
    //DRM_PRINT_DEFINE_FUNC("DRM_CLIENT::DRM_CLIENT_STRATEGY::Init");
    //DRM_PRINT1_0("Do nothing");
}


void DRM_CLIENT::DRM_CLIENT_STRATEGY::SetDRMClient(DRM_CLIENT *p_drm_client)
{
    m_p_drm_client = p_drm_client;
}

DRM_CLIENT::DRM_CLIENT_STRATEGY::~DRM_CLIENT_STRATEGY()
{
}

void DRM_CLIENT::DRM_CLIENT_DEFAULT_STRATEGY::Operate(const uint8_t * src, uint8_t *dest, uint32_t length)
{
    m_p_drm_client->m_current_strategy = &m_p_drm_client->m_record_srategy;
    m_p_drm_client->Operate(src, dest, length);
}

void DRM_CLIENT::DRM_CLIENT_DEFAULT_STRATEGY::GetSublicenseIndex(
    uint8_t* p_index, 
    uint32_t *p_length)
{
    DRM_PRINT_DEFINE_FUNC("DRM_CLIENT_DEFAULT_STRATEGY::GetSublicenseIndex"); 
    DRM_SIM_ASSERT(0);
}

void DRM_CLIENT::DRM_CLIENT_DEFAULT_STRATEGY::SetSublicenseIndex(
    uint8_t *index, 
    uint32_t length)
{
    m_p_drm_client->m_current_strategy = &m_p_drm_client->m_playback_srategy;
    return m_p_drm_client->SetSublicenseIndex(index, length);
}


DRM_CLIENT::DRM_CLIENT_DEFAULT_STRATEGY::~DRM_CLIENT_DEFAULT_STRATEGY()
{
}


void DRM_CLIENT::DRM_CLIENT_RECORD_STRATEGY::Init()
{
    //DRM_PRINT_DEFINE_FUNC("DRM_CLIENT::DRM_CLIENT_RECORD_STRATEGY::Init");
    //DRM_PRINT1_0("in");
    m_sublicense_index = 0x0;
    m_p_drm_client->m_sub_length = 0x0;
}


void DRM_CLIENT::DRM_CLIENT_RECORD_STRATEGY::Operate(const uint8_t * src, uint8_t *dest, uint32_t length)
{
    // DRM_PRINT_DEFINE_FUNC("DRM_CLIENT_RECORD_STRATEGY::Operate");
    size_t count = 0; 
    uint32_t status = VGC_DRM_CONTENT_OPERATION_STATUS_OK;
    //  DRM_SIM_ASSERT(length >= 0);
  
    if ((m_p_drm_client->m_first_operation == true))
    {
	m_p_drm_client->m_first_operation = false;
	m_sublicense_index += 0x11;
	m_p_drm_client->m_sub_length = 0x1;
	//DRM_PRINT1_1("First use: sublicense index is %X", m_sublicense_index);
	status = VGC_DRM_CONTENT_OPERATION_STATUS_OK_NEW_INFO;
    }

    while(count < length)
    {
 	//dest[count] = src[count] ^ m_sublicense_index;
	/* temporary ? fix for wp 1720: dont  really change the data.  */
      /*     TODO: A separate strategy that does not modify data 
	     willl be added which MS Cunit / MSL will call when testing ABR DRM */
        dest[count] = src[count];
 	count++;
    }
    

     (*m_p_drm_client->m_operation_callback)(
	m_p_drm_client->m_handle, 
	VGC_DRM_CONTENT_OPERATION_ID_PROCESS_CHUNK, 
	status, 
	0x0,
	length,
	0);
}

void DRM_CLIENT::DRM_CLIENT_RECORD_STRATEGY::GetSublicenseIndex(
    uint8_t* p_index, 
    uint32_t *p_length)
{
    //DRM_PRINT_DEFINE_FUNC("DRM_CLIENT_RECORD_STRATEGY::GetSublicenseIndex"); 

    // DRM_SIM_ASSERT(*p_length >= m_p_drm_client->m_sub_length);
/*    if (m_p_drm_client->m_sub_length > 0)
	memcpy(p_index, m_p_drm_client->m_sub_index, m_p_drm_client->m_sub_length);
*/
    *p_index = m_sublicense_index;
    *p_length = m_p_drm_client->m_sub_length;
}

void DRM_CLIENT::DRM_CLIENT_RECORD_STRATEGY::SetSublicenseIndex(
    uint8_t *index, 
    uint32_t length)
{
    //DRM_PRINT_DEFINE_FUNC("DRM_CLIENT_RECORD_STRATEGY::SetSublicenseIndex"); 
    //DRM_SIM_ASSERT(0);
}


DRM_CLIENT::DRM_CLIENT_RECORD_STRATEGY::~DRM_CLIENT_RECORD_STRATEGY()
{
}


void DRM_CLIENT::DRM_CLIENT_RECORD_MULTIPLE_INDICES_STRATEGY::Init()
{
    //   DRM_PRINT_DEFINE_FUNC("DRM_CLIENT::DRM_CLIENT_RECORD_MULTIPLE_INDICES_STRATEGY::Init");
    //DRM_PRINT1_0("in");
    m_sublicense_index = 0x0;
    m_p_drm_client->m_sub_length = 0x0;
    m_sublicense_index_range = 0x0;   
}


void DRM_CLIENT::DRM_CLIENT_RECORD_MULTIPLE_INDICES_STRATEGY::Operate(const uint8_t * src, uint8_t *dest, uint32_t length)
{
    //DRM_PRINT_DEFINE_FUNC("DRM_CLIENT_RECORD_MULTIPLE_INDICES_STRATEGY::Operate");
    size_t count = 0; 
    uint32_t status = VGC_DRM_CONTENT_OPERATION_STATUS_OK;
    // DRM_SIM_ASSERT(length >= 0);
  
    if ((m_sublicense_index_range == 0x0) || (m_p_drm_client->m_first_operation == true))
    {
	m_p_drm_client->m_first_operation = false;
	m_sublicense_index += 0x11;
	m_p_drm_client->m_sub_length = 0x1;
	srand(time(NULL));
	m_sublicense_index_range = (rand()&0xFF)*0x1000; /* Thus, m_sublicense_index_range in [0x100000, 0xFF00000] bytes */
	//DRM_PRINT1_2("new sublicense index is 0x%X, range length is %d bytes", 
	//     m_sublicense_index, 
	//     m_sublicense_index_range);
	status = VGC_DRM_CONTENT_OPERATION_STATUS_OK_NEW_INFO;
    }

    if (m_sublicense_index_range<length)
    {
	m_sublicense_index_range = 0x0;
    }
    else
    {
	m_sublicense_index_range -= length;
    }

    while(count < length)
    {
 	dest[count] = src[count] ^ m_sublicense_index;
 	count++;
    }
    

     (*m_p_drm_client->m_operation_callback)(
	m_p_drm_client->m_handle, 
	VGC_DRM_CONTENT_OPERATION_ID_PROCESS_CHUNK, 
	status, 
	0x0,
	length,
	0);
}

void DRM_CLIENT::DRM_CLIENT_RECORD_MULTIPLE_INDICES_STRATEGY::GetSublicenseIndex(
    uint8_t* p_index, 
    uint32_t *p_length)
{
    //DRM_PRINT_DEFINE_FUNC("DRM_CLIENT_RECORD_MULTIPLE_INDICES_STRATEGY::GetSublicenseIndex"); 

    //DRM_SIM_ASSERT(*p_length >= m_p_drm_client->m_sub_length);
/*    if (m_p_drm_client->m_sub_length > 0)
	memcpy(p_index, m_p_drm_client->m_sub_index, m_p_drm_client->m_sub_length);
*/
    *p_index = m_sublicense_index;
    *p_length = m_p_drm_client->m_sub_length;
}

void DRM_CLIENT::DRM_CLIENT_RECORD_MULTIPLE_INDICES_STRATEGY::SetSublicenseIndex(
    uint8_t *index, 
    uint32_t length)
{
    //DRM_PRINT_DEFINE_FUNC("DRM_CLIENT_RECORD_MULTIPLE_INDICES_STRATEGY::SetSublicenseIndex"); 
    //DRM_SIM_ASSERT(0);
}


DRM_CLIENT::DRM_CLIENT_RECORD_MULTIPLE_INDICES_STRATEGY::~DRM_CLIENT_RECORD_MULTIPLE_INDICES_STRATEGY()
{
}


void DRM_CLIENT::DRM_CLIENT_PLAYBACK_STRATEGY::Operate(const uint8_t * src, uint8_t *dest, uint32_t length)
{
    //   DRM_PRINT_DEFINE_FUNC("DRM_CLIENT_PLAYBACK_STRATEGY::Operate"); 
     size_t count = 0;
    uint32_t status = VGC_DRM_CONTENT_OPERATION_STATUS_OK;
    //DRM_SIM_ASSERT(length >= 0);
    // DRM_PRINT1_3("src=%p, dest=%p, length=%d", src, dest, length);
    if(m_p_drm_client->m_sub_length <= 0)
    {
	/* Playback mode - If there's no license, then the cunk cannot be processed*/
 	status = VGC_DRM_CONTENT_OPERATION_STATUS_FAILED; 
    }
    else
    {
 	while(count < length)
 	{
 	    dest[count] = src[count] ^ m_sublicense_index;
 	    count++;
 	}
    }

    
    (*m_p_drm_client->m_operation_callback)(
	m_p_drm_client->m_handle, 
	VGC_DRM_CONTENT_OPERATION_ID_PROCESS_CHUNK, 
	status, 
	0x0,
	length,
	0
);
}

void DRM_CLIENT::DRM_CLIENT_PLAYBACK_STRATEGY::GetSublicenseIndex(
    uint8_t* p_index, 
    uint32_t *p_length)
{
//    DRM_PRINT_DEFINE_FUNC("DRM_CLIENT_PLAYBACK_STRATEGY::GetSublicenseIndex"); 
    //   DRM_SIM_ASSERT(0);
}

void DRM_CLIENT::DRM_CLIENT_PLAYBACK_STRATEGY::SetSublicenseIndex(
    uint8_t *index, 
    uint32_t length)
{
    //DRM_PRINT_DEFINE_FUNC("DRM_CLIENT_PLAYBACK_STRATEGY::SetSublicenseIndex");
/*    DRM_SIM_ASSERT(length <= 64);
    memcpy(m_p_drm_client->m_sub_index, index, length);
    m_p_drm_client->m_sub_length = length;
*/
    // DRM_SIM_ASSERT(length == 1); /* The record strategy used a one byte sublicense index */
    m_p_drm_client->m_sub_length = length;
    m_sublicense_index = *index;
    // DRM_PRINT1_2("Note: sublicense index should be one char. current sublicense length = %d, first char in sublicense is %X", 
//		 m_p_drm_client->m_sub_length, m_sublicense_index);
}


DRM_CLIENT::DRM_CLIENT_PLAYBACK_STRATEGY::~DRM_CLIENT_PLAYBACK_STRATEGY()
{
}


