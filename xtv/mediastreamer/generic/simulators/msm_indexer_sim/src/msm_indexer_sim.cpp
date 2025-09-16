#include "msm_indexer_sim.hpp"
#include <string.h>
#include <stdlib.h>
#include "msm_indexer_sim_common.h"


/*******************************************************************************************/
/*******************************************************************************************/
/* XDEBUG file id - for filtering of debug output for this source file */
XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_MS_MDI_INDEXER_PROXY_FILE_ID, 
			"MSM_INDEXER_SIM");

MSM_INDEXER_SIM_SERVER MSM_INDEXER_SIM_SERVER::m_server_instance;

/**************************************************************************/
/* Static Functions: */
/**************************************************************************/
extern "C"
{
/**************************************************************************/
bool MSM_INDEXER_SIM_OpenLicense(
    void **p_handle,
    char *license_identifier, 
    uint16_t license_identifier_length)
{
    return MSM_INDEXER_SIM_SERVER::OpenLicense(p_handle, license_identifier, license_identifier_length);
}

/**************************************************************************/
bool MSM_INDEXER_SIM_SetListener(
	    void *handle,
	    void *user_data,
	    MSM_INDEXER_SIM_LISTENER listener)
{
    return MSM_INDEXER_SIM_SERVER::SetListener(handle, user_data, listener);
}

/**************************************************************************/
bool MSM_INDEXER_SIM_RemoveListener(
    void *handle)
{
    return MSM_INDEXER_SIM_SERVER::RemoveListener(handle);
}


/**************************************************************************/
bool MSM_INDEXER_SIM_CloseLicense(void *handle)
{
    return MSM_INDEXER_SIM_SERVER::CloseLicense(handle);
}

/**************************************************************************/
bool MSM_INDEXER_SIM_SetSublicense(
    void *handle,
    uint64_t packet, 
    uint8_t *sublicense,
    uint16_t sublicense_length)
{
    return MSM_INDEXER_SIM_SERVER::SetSublicense(handle, packet, sublicense, sublicense_length);
}


/**************************************************************************/
bool MSM_INDEXER_SIM_GetFirstAssignment(
    void *handle,
    INDEXER_ENTRY *p_sublicense)
{
    return MSM_INDEXER_SIM_SERVER::GetFirstAssignment(handle, p_sublicense);
}

/**************************************************************************/
bool MSM_INDEXER_SIM_GetNextSublicensesFromPacket(
    void *handle,
    uint64_t from_packet, 
    uint16_t sublicenses_array_length,
    INDEXER_ENTRY *sublicenses_array, 
    uint16_t *returned_sublicenses_array_length)
{
    return MSM_INDEXER_SIM_SERVER::GetNextSublicensesFromPacket(handle, from_packet, sublicenses_array_length, sublicenses_array, returned_sublicenses_array_length);
}

/**************************************************************************/
bool MSM_INDEXER_SIM_GetNextSublicensesAfterPacket(
    void *handle,
    uint64_t from_packet, 
    uint16_t sublicenses_array_length,
    INDEXER_ENTRY *sublicenses_array, 
    uint16_t *returned_sublicenses_array_length)
{
    return MSM_INDEXER_SIM_SERVER::GetNextSublicensesAfterPacket(handle, from_packet, sublicenses_array_length, sublicenses_array, returned_sublicenses_array_length);
}

/**************************************************************************/
bool MSM_INDEXER_SIM_GetPreviousSublicensesBeforePacket(
    void *handle,
    uint64_t from_packet, 
    uint16_t sublicenses_array_length,
    INDEXER_ENTRY *sublicenses_array, 
    uint16_t *returned_sublicenses_array_length)
{
    return MSM_INDEXER_SIM_SERVER::GetPreviousSublicensesBeforePacket(handle, from_packet, sublicenses_array_length, sublicenses_array, returned_sublicenses_array_length);
}

/**************************************************************************/
bool MSM_INDEXER_SIM_GetPreviousSublicensesFromPacket(
    void *handle,
    uint64_t from_packet, 
    uint16_t sublicenses_array_length,
    INDEXER_ENTRY *sublicenses_array, 
    uint16_t *returned_sublicenses_array_length)
{
    return MSM_INDEXER_SIM_SERVER::GetPreviousSublicensesFromPacket(handle, from_packet, sublicenses_array_length, sublicenses_array, returned_sublicenses_array_length);
}
} /* extern "c" */
/**************************************************************************/
bool MSM_INDEXER_SIM_SERVER::OpenLicense(
    void **p_handle,
    char *license_identifier, 
    uint16_t license_identifier_length)
{
    bool res;
    MSM_INDEXER_SIM_SERVER::m_server_instance.Sync();
    res = MSM_INDEXER_SIM_SERVER::m_server_instance.OpenLicenseSync(p_handle, license_identifier, license_identifier_length);
    MSM_INDEXER_SIM_SERVER::m_server_instance.UnSync();
    return res;
}

/**************************************************************************/
bool MSM_INDEXER_SIM_SERVER::SetListener(
	    void *handle,
	    void *user_data,
	    MSM_INDEXER_SIM_LISTENER listener)
{
    bool res;
    MSM_INDEXER_SIM_SERVER::m_server_instance.Sync();
    res = MSM_INDEXER_SIM_SERVER::m_server_instance.SetListenerSync(handle, user_data, listener);
    MSM_INDEXER_SIM_SERVER::m_server_instance.UnSync();
    return res;    
}

/**************************************************************************/
bool MSM_INDEXER_SIM_SERVER::RemoveListener(
    void *handle)
{
    bool res;
    MSM_INDEXER_SIM_SERVER::m_server_instance.Sync();
    res = MSM_INDEXER_SIM_SERVER::m_server_instance.RemoveListenerSync(handle);
    MSM_INDEXER_SIM_SERVER::m_server_instance.UnSync();
    return res;    
}


/**************************************************************************/
bool MSM_INDEXER_SIM_SERVER::CloseLicense(void *handle)
{
    bool res;
    MSM_INDEXER_SIM_SERVER::m_server_instance.Sync();
    res = MSM_INDEXER_SIM_SERVER::m_server_instance.CloseLicenseSync(handle);
    MSM_INDEXER_SIM_SERVER::m_server_instance.UnSync();
    return res;
}

/**************************************************************************/
bool MSM_INDEXER_SIM_SERVER::SetSublicense(
    void *handle,
    uint64_t packet, 
    uint8_t *sublicense,
    uint16_t sublicense_length)
{
    bool res;
    MSM_INDEXER_SIM_SERVER::m_server_instance.Sync();
    res = MSM_INDEXER_SIM_SERVER::m_server_instance.SetSublicenseSync(handle, packet, sublicense, sublicense_length);
    MSM_INDEXER_SIM_SERVER::m_server_instance.UnSync();
    return res;
}


/**************************************************************************/
bool MSM_INDEXER_SIM_SERVER::GetFirstAssignment(
    void *handle,
    INDEXER_ENTRY *p_sublicense)
{
    bool res;
    MSM_INDEXER_SIM_SERVER::m_server_instance.Sync();
    res = MSM_INDEXER_SIM_SERVER::m_server_instance.GetFirstAssignmentSync(handle, p_sublicense);
    MSM_INDEXER_SIM_SERVER::m_server_instance.UnSync();
    return res;
}

/**************************************************************************/
bool MSM_INDEXER_SIM_SERVER::GetNextSublicensesFromPacket(
    void *handle,
    uint64_t from_packet, 
    uint16_t sublicenses_array_length,
    INDEXER_ENTRY *sublicenses_array, 
    uint16_t *returned_sublicenses_array_length)
{
    bool res;
    m_server_instance.Sync();
    res = m_server_instance.GetNextSublicensesFromPacketSync(handle, from_packet, sublicenses_array_length, sublicenses_array, returned_sublicenses_array_length);
    m_server_instance.UnSync();
    return res;
}

/**************************************************************************/
bool MSM_INDEXER_SIM_SERVER::GetNextSublicensesAfterPacket(
    void *handle,
    uint64_t from_packet, 
    uint16_t sublicenses_array_length,
    INDEXER_ENTRY *sublicenses_array, 
    uint16_t *returned_sublicenses_array_length)
{
    bool res;
    MSM_INDEXER_SIM_SERVER::m_server_instance.Sync();
    res = MSM_INDEXER_SIM_SERVER::m_server_instance.GetNextSublicensesAfterPacketSync(handle, from_packet, sublicenses_array_length, sublicenses_array, returned_sublicenses_array_length);
    MSM_INDEXER_SIM_SERVER::m_server_instance.UnSync();
    return res;
}

/**************************************************************************/
bool MSM_INDEXER_SIM_SERVER::GetPreviousSublicensesBeforePacket(
    void *handle,
    uint64_t from_packet, 
    uint16_t sublicenses_array_length,
    INDEXER_ENTRY *sublicenses_array, 
    uint16_t *returned_sublicenses_array_length)
{
    bool res;
    MSM_INDEXER_SIM_SERVER::m_server_instance.Sync();
    res = MSM_INDEXER_SIM_SERVER::m_server_instance.GetPreviousSublicensesBeforePacketSync(handle, from_packet, sublicenses_array_length, sublicenses_array, returned_sublicenses_array_length);
    MSM_INDEXER_SIM_SERVER::m_server_instance.UnSync();
    return res;
}

/**************************************************************************/
bool MSM_INDEXER_SIM_SERVER::GetPreviousSublicensesFromPacket(
    void *handle,
    uint64_t from_packet, 
    uint16_t sublicenses_array_length,
    INDEXER_ENTRY *sublicenses_array, 
    uint16_t *returned_sublicenses_array_length)
{
    bool res;
    MSM_INDEXER_SIM_SERVER::m_server_instance.Sync();
    res = MSM_INDEXER_SIM_SERVER::m_server_instance.GetPreviousSublicensesFromPacketSync(handle, from_packet, sublicenses_array_length, sublicenses_array, returned_sublicenses_array_length);
    MSM_INDEXER_SIM_SERVER::m_server_instance.UnSync();
    return res;
}

/**************************************************************************/
void MSM_INDEXER_SIM_SERVER::Sync()
{
    pthread_mutex_lock(&m_mutex);
}

/**************************************************************************/
void MSM_INDEXER_SIM_SERVER::UnSync()
{
    pthread_mutex_unlock(&m_mutex);
}


/**************************************************************************/
/* Methods: */

/**************************************************************************/
MSM_INDEXER_SIM_SERVER::MSM_INDEXER_SIM_SERVER()
{
    pthread_mutex_init(&m_mutex, NULL);
}


/**************************************************************************/
MSM_INDEXER_SIM_SERVER::~MSM_INDEXER_SIM_SERVER()
{
    pthread_mutex_destroy(&m_mutex);
}

/**************************************************************************/
bool MSM_INDEXER_SIM_SERVER::IsHandleValid(void *handle)
{    
    return ((MSM_INDEXER_SIM_LICENSE*)handle)->IsValid();
}

/**************************************************************************/
void *MSM_INDEXER_SIM_SERVER::FindEmptyHandle()
{
    int i;
    for(i=0; i<MAX_LICENSES; i++)
    {
	if (!m_opened_licenses[i].IsValid())
	{
	    return &(m_opened_licenses[i]);
	}
    }
    return NULL;
}

/**************************************************************************/
bool MSM_INDEXER_SIM_SERVER::OpenLicenseSync(
    void **p_handle,
    char *license_identifier, 
    uint16_t license_identifier_length)
{
    *p_handle = FindEmptyHandle();
    if (*p_handle == NULL)
	return false;
    return ((MSM_INDEXER_SIM_LICENSE*)*p_handle)->OpenLicense(license_identifier, license_identifier_length);
}

/**************************************************************************/
bool MSM_INDEXER_SIM_SERVER::SetListenerSync(
	    void *handle,
	    void *user_data,
	    MSM_INDEXER_SIM_LISTENER listener)
{
    int i;
    if (!IsHandleValid(handle))
	return false;
    for(i=0; i<MAX_LICENSES; i++)
    {
	if ((m_opened_licenses[i].IsValid()) 
	    && ((MSM_INDEXER_SIM_LICENSE*)handle)->IsSameLicense(&m_opened_licenses[i]))
	{
	    m_opened_licenses[i].SetListener(user_data, listener);
	}
    }
    return true;
}

/**************************************************************************/
bool MSM_INDEXER_SIM_SERVER::RemoveListenerSync(
    void *handle)
{
    int i;
    if (!IsHandleValid(handle))
	return false;
    for(i=0; i<MAX_LICENSES; i++)
    {
	if (((MSM_INDEXER_SIM_LICENSE*)handle)->IsSameLicense(&m_opened_licenses[i]))
	    m_opened_licenses[i].RemoveListener();
    }
    
    return true;
}


/**************************************************************************/
bool MSM_INDEXER_SIM_SERVER::CloseLicenseSync(void *handle)
{
    if (!IsHandleValid(handle))
	return false;
    return ((MSM_INDEXER_SIM_LICENSE*)handle)->CloseLicense();
}

/**************************************************************************/
bool MSM_INDEXER_SIM_SERVER::SetSublicenseSync(
    void *handle,
    uint64_t packet, 
    uint8_t *sublicense,
    uint16_t sublicense_length)
{
    if (!IsHandleValid(handle))
	return false;
    return ((MSM_INDEXER_SIM_LICENSE*)handle)->SetSublicense(packet, sublicense, sublicense_length);
}

/**************************************************************************/
bool MSM_INDEXER_SIM_SERVER::GetFirstAssignmentSync(
    void *handle,
    INDEXER_ENTRY *p_sublicense)
{
    if (!IsHandleValid(handle))
	return false;
    return ((MSM_INDEXER_SIM_LICENSE*)handle)->GetFirstAssignment(p_sublicense);
}
/**************************************************************************/
bool MSM_INDEXER_SIM_SERVER::GetNextSublicensesFromPacketSync(
    void *handle,
    uint64_t from_packet, 
    uint16_t sublicenses_array_length,
    INDEXER_ENTRY *sublicenses_array, 
    uint16_t *returned_sublicenses_array_length)
{
    if (!IsHandleValid(handle))
	return false;
    return ((MSM_INDEXER_SIM_LICENSE*)handle)->GetNextSublicensesFromPacket(from_packet, sublicenses_array_length, sublicenses_array, returned_sublicenses_array_length);
}
/**************************************************************************/
bool MSM_INDEXER_SIM_SERVER::GetNextSublicensesAfterPacketSync(
    void *handle,
    uint64_t from_packet, 
    uint16_t sublicenses_array_length,
    INDEXER_ENTRY *sublicenses_array, 
    uint16_t *returned_sublicenses_array_length)
{
    if (!IsHandleValid(handle))
	return false;
    return ((MSM_INDEXER_SIM_LICENSE*)handle)->GetNextSublicensesAfterPacket(from_packet, sublicenses_array_length, sublicenses_array, returned_sublicenses_array_length);
}
/**************************************************************************/
bool MSM_INDEXER_SIM_SERVER::GetPreviousSublicensesBeforePacketSync(
    void *handle,
    uint64_t from_packet, 
    uint16_t sublicenses_array_length,
    INDEXER_ENTRY *sublicenses_array, 
    uint16_t *returned_sublicenses_array_length)
{
    if (!IsHandleValid(handle))
	return false;
    return ((MSM_INDEXER_SIM_LICENSE*)handle)->GetPreviousSublicensesBeforePacket(from_packet, sublicenses_array_length, sublicenses_array, returned_sublicenses_array_length);
}

/**************************************************************************/
bool MSM_INDEXER_SIM_SERVER::GetPreviousSublicensesFromPacketSync(
    void *handle,
    uint64_t from_packet, 
    uint16_t sublicenses_array_length,
    INDEXER_ENTRY *sublicenses_array, 
    uint16_t *returned_sublicenses_array_length)
{
    if (!IsHandleValid(handle))
	return false;
    return ((MSM_INDEXER_SIM_LICENSE*)handle)->GetPreviousSublicensesFromPacket(from_packet, sublicenses_array_length, sublicenses_array, returned_sublicenses_array_length);
}


/**************************************************************************/
/* MSM_INDEXER_SIM_LICENSE methods:*/
/**************************************************************************/
MSM_INDEXER_SIM_SERVER::MSM_INDEXER_SIM_LICENSE::MSM_INDEXER_SIM_LICENSE():
    m_fd(NULL), m_user_data_cookie(NULL), m_listener(NULL), m_is_valid(false),
    m_license_identifier(NULL), m_license_identifier_length(0), m_ref_count(0)
{
    
}
/**************************************************************************/
MSM_INDEXER_SIM_SERVER::MSM_INDEXER_SIM_LICENSE::~MSM_INDEXER_SIM_LICENSE()
{
}
/**************************************************************************/
bool MSM_INDEXER_SIM_SERVER::MSM_INDEXER_SIM_LICENSE::IsValid()
{
    return m_is_valid;
}

/**************************************************************************/
bool MSM_INDEXER_SIM_SERVER::MSM_INDEXER_SIM_LICENSE::IsSameLicense(
    char *license_identifier, 
    uint16_t license_identifier_length)
{
    if (m_is_valid && (memcmp(m_license_identifier, license_identifier, license_identifier_length) == 0))
	return true;
    else
	return false;
}

/**************************************************************************/
bool MSM_INDEXER_SIM_SERVER::MSM_INDEXER_SIM_LICENSE::OpenLicense(
    char *license_identifier, 
    uint16_t license_identifier_length)
{    
    XDEBUG_DEFINE_FUNC_INFO("MSM_INDEXER_SIM_SERVER::MSM_INDEXER_SIM_LICENSE::OpenLicense");
    XDEBUG_TRACE1_0("in");
    char buffer[license_identifier_length+1];
    m_ref_count++;
    if (m_ref_count > 1)
    {
	/* The file was already opened */
	return true;
    }
    memcpy(buffer, license_identifier, license_identifier_length);
    buffer[license_identifier_length] = 0x0;
    m_is_valid = true;
    m_fd = fopen(buffer, "ab+");
    m_license_identifier = (uint8_t*)malloc(license_identifier_length);
    memcpy(m_license_identifier, license_identifier, license_identifier_length);
    m_license_identifier_length = license_identifier_length;
    
    return true;
}

/**************************************************************************/
bool MSM_INDEXER_SIM_SERVER::MSM_INDEXER_SIM_LICENSE::SetListener(
	    void *user_data,
	    MSM_INDEXER_SIM_LISTENER listener)
{
    XDEBUG_DEFINE_FUNC_INFO("MSM_INDEXER_SIM_SERVER::MSM_INDEXER_SIM_LICENSE::SetListener");
    m_listener = listener;
    m_user_data_cookie = user_data;
    //m_ref_count++;
    XDEBUG_TRACE1_4("this = %p, m_listener = %p, m_user_data_cookie = %p, m_ref_count = %d",
		    this, m_listener, m_user_data_cookie, m_ref_count);
    return true;
}

/**************************************************************************/
bool MSM_INDEXER_SIM_SERVER::MSM_INDEXER_SIM_LICENSE::RemoveListener()
{
    XDEBUG_DEFINE_FUNC_INFO("MSM_INDEXER_SIM_SERVER::MSM_INDEXER_SIM_LICENSE::RemoveListener");
    XDEBUG_TRACE1_1("In. this = %p", this);
    m_listener = NULL;
    m_user_data_cookie = NULL;
    m_ref_count--;
    return true;
}

/**************************************************************************/
bool MSM_INDEXER_SIM_SERVER::MSM_INDEXER_SIM_LICENSE::CloseLicense()
{
    XDEBUG_DEFINE_FUNC_INFO("MSM_INDEXER_SIM_SERVER::MSM_INDEXER_SIM_LICENSE::CloseLicense");
    XDEBUG_TRACE1_0("in");
    m_ref_count --; /* ref_count must be in <0, 1, 2> */   
    if (m_ref_count == 0)
    {
	free(m_license_identifier);
	m_license_identifier = NULL;
	m_license_identifier_length = 0;
	fclose(m_fd);
	m_is_valid = false;
	m_fd = NULL;
    }
    return true;
}

/**************************************************************************/
bool MSM_INDEXER_SIM_SERVER::MSM_INDEXER_SIM_LICENSE::SetSublicense(
    uint64_t packet, 
    uint8_t *sublicense,
    uint16_t sublicense_length)
{    
    XDEBUG_DEFINE_FUNC_INFO("MSM_INDEXER_SIM_SERVER::MSM_INDEXER_SIM_LICENSE::SetSublicense");
    INDEXER_ENTRY entry;
    int wrote;

    XDEBUG_TRACE1_3("in packet=(%d, %d) (high,low) length=%d",
		    (uint32_t)(packet >> 32),
		    (uint32_t)packet,
		    sublicense_length);
	
    memcpy(entry.sublicense, sublicense, sublicense_length);
    entry.packet = packet;
    entry.time = -1;
    entry.sublicense_length = sublicense_length;
    fseek(m_fd, 0x0, SEEK_END);
    wrote = fwrite(&(entry), sizeof(INDEXER_ENTRY), 1, m_fd);
    XDEBUG_TRACE1_1("Wrote %d elements", wrote);
    if ((m_ref_count) > 1 && (m_listener != NULL))
    {
	XDEBUG_TRACE1_3("this = %p. Calling listener: m_listener = %p, m_user_data_cookie = %p", 
			this,
			m_listener,
			m_user_data_cookie);

	m_listener(this, entry, m_user_data_cookie);
    }
    else
    {
	XDEBUG_TRACE1_3("No listener registered. this = %p, m_listener = %p, m_ref_count = %p",
			this, m_listener, m_ref_count);
    }
    return true;
}


/**************************************************************************/
bool MSM_INDEXER_SIM_SERVER::MSM_INDEXER_SIM_LICENSE::GetFirstAssignment(INDEXER_ENTRY *p_sublicense)
{
    XDEBUG_DEFINE_FUNC_INFO("MSM_INDEXER_SIM_SERVER::MSM_INDEXER_SIM_LICENSE::GetFirstAssignment");
    int read;
    XDEBUG_TRACE1_0("in");
    fseek(m_fd, 0x0, SEEK_SET);
    read = fread(p_sublicense, sizeof(INDEXER_ENTRY), 1, m_fd);
    printf("GetFirstAssignment, read = %d\n", read);
    if (read != 1)
    {
	printf("ferror(..) = %d\n", ferror(m_fd));
	return false;
    }
    return true;
}



#define CURR_ENTRY(a) (a)
#define NEXT_ENTRY(a) (a^0x1)
/**************************************************************************/
bool MSM_INDEXER_SIM_SERVER::MSM_INDEXER_SIM_LICENSE::PositionFileFromPacket(uint64_t from_packet)
{
    XDEBUG_DEFINE_FUNC_INFO("MSM_INDEXER_SIM_SERVER::MSM_INDEXER_SIM_LICENSE::PositionFileFromPacket");
    int read;
    INDEXER_ENTRY entries[2];
    int curr_sublicense_t_index = 0x0;
    bool res = false;
    XDEBUG_TRACE1_0("in");
    fseek(m_fd, 0x0, SEEK_SET);
    if (feof(m_fd)) /* There are no sublicenses available */
	return false;
    /* Try to read the first two entries */
    read = fread(entries, sizeof(INDEXER_ENTRY), 2, m_fd);
    switch (read)
    {
	case 0: /* An error occured while reading from the file */
	    return false;
	case 1: /* There's only one entry in the file */
	    if (entries[0].packet <= from_packet)
	    {
		fseek(m_fd, -1*sizeof(INDEXER_ENTRY), SEEK_CUR); /* Go back one entry */
		return true;
	    }
	    else
	    {
		return false;
	    }
	case 2: /* That means that we don't know where is the first relevant entry */	    
	    break;
	default: /* WTF?? */
	    return false;
    }
    do
    {
	/* Assuming that the current entry's packet is less than the from_packet */
	if (entries[NEXT_ENTRY(curr_sublicense_t_index)].packet > from_packet)
	{	   
	    /* Found exact point - the current entry*/
	    fseek(m_fd, -2*sizeof(INDEXER_ENTRY), SEEK_CUR); /* Go back two entries */
	    res = true;
	    break;
	}
	else if (entries[NEXT_ENTRY(curr_sublicense_t_index)].packet == from_packet)
	{
	    /* Found exact point - the next entry*/
	    fseek(m_fd, -1*sizeof(INDEXER_ENTRY), SEEK_CUR); /* Go back one entry */
	    res = true;
	    break;
	}
	curr_sublicense_t_index = NEXT_ENTRY(curr_sublicense_t_index);
	read = fread(&entries[NEXT_ENTRY(curr_sublicense_t_index)], sizeof(INDEXER_ENTRY), 1, m_fd);
	if (read == 0)
	{
	    /* There are no more entries, use the current */
	    fseek(m_fd, -1*sizeof(INDEXER_ENTRY), SEEK_CUR); /* Go back one entry */
	    res = true;
	    break;
	}
    }
    while(1);
    return res;

}

/**************************************************************************/
bool MSM_INDEXER_SIM_SERVER::MSM_INDEXER_SIM_LICENSE::GetNextSublicensesFromPacket(
    uint64_t from_packet, 
    uint16_t sublicenses_array_length,
    INDEXER_ENTRY *sublicenses_array, 
    uint16_t *returned_sublicenses_array_length)
{
    XDEBUG_DEFINE_FUNC_INFO("MSM_INDEXER_SIM_SERVER::MSM_INDEXER_SIM_LICENSE::GetNextSublicensesFromPacket");
    int read;
    XDEBUG_TRACE1_0("in");

    *returned_sublicenses_array_length = 0x0;
    if (sublicenses_array_length == 0x0)
	return true;

    if (!PositionFileFromPacket(from_packet))
    {
	return true;
    }
    read = fread (sublicenses_array, sizeof(INDEXER_ENTRY), sublicenses_array_length, m_fd);
    *returned_sublicenses_array_length = read;
    return true;
}

/**************************************************************************/
bool MSM_INDEXER_SIM_SERVER::MSM_INDEXER_SIM_LICENSE::GetNextSublicensesAfterPacket(
    uint64_t from_packet, 
    uint16_t sublicenses_array_length,
    INDEXER_ENTRY *sublicenses_array, 
    uint16_t *returned_sublicenses_array_length)
{
    XDEBUG_DEFINE_FUNC_INFO("MSM_INDEXER_SIM_SERVER::MSM_INDEXER_SIM_LICENSE::GetNextSublicensesAfterPacket");
    int read;
    INDEXER_ENTRY entry_t;
    XDEBUG_TRACE1_0("in");

    *returned_sublicenses_array_length = 0x0;
    if (sublicenses_array_length == 0x0)
	return true;

    if (!PositionFileFromPacket(from_packet))
    {
	return true;
    }
    /* Move forwards... */
    fread(&entry_t, sizeof(INDEXER_ENTRY), 1, m_fd);
    
    read = fread (sublicenses_array, sizeof(INDEXER_ENTRY), sublicenses_array_length, m_fd);
    *returned_sublicenses_array_length = read;
    return true;
}

/**************************************************************************/
bool MSM_INDEXER_SIM_SERVER::MSM_INDEXER_SIM_LICENSE::GetPreviousSublicensesBeforePacket(
    uint64_t from_packet, 
    uint16_t sublicenses_array_length,
    INDEXER_ENTRY *sublicenses_array, 
    uint16_t *returned_sublicenses_array_length)
{
    XDEBUG_DEFINE_FUNC_INFO("MSM_INDEXER_SIM_SERVER::MSM_INDEXER_SIM_LICENSE::GetPreviousSublicensesBeforePacket");
    int i;
    XDEBUG_TRACE1_0("in");
    *returned_sublicenses_array_length = 0x0;
    if (sublicenses_array_length == 0x0)
	return true;

    if ((!PositionFileFromPacket(from_packet)) || (ftell(m_fd) == 0))
    {
	return true;
    }
    fseek(m_fd, -1*sizeof(INDEXER_ENTRY), SEEK_CUR);
    for(i=0; i<sublicenses_array_length; i++)
    {
	fread(&sublicenses_array[i], sizeof(INDEXER_ENTRY), 1, m_fd);
	(*returned_sublicenses_array_length)++;
	if (ftell(m_fd) == sizeof(INDEXER_ENTRY))
	    break;
	fseek(m_fd, -2*sizeof(INDEXER_ENTRY), SEEK_CUR);
    }
    return true;
}

/**************************************************************************/
bool MSM_INDEXER_SIM_SERVER::MSM_INDEXER_SIM_LICENSE::GetPreviousSublicensesFromPacket(
    uint64_t from_packet, 
    uint16_t sublicenses_array_length,
    INDEXER_ENTRY *sublicenses_array, 
    uint16_t *returned_sublicenses_array_length)
{
    XDEBUG_DEFINE_FUNC_INFO("MSM_INDEXER_SIM_SERVER::MSM_INDEXER_SIM_LICENSE::GetPreviousSublicensesFromPacket");
    int i;
    XDEBUG_TRACE1_0("in");
    *returned_sublicenses_array_length = 0x0;
    if (sublicenses_array_length == 0x0)
	return true;

    if ((!PositionFileFromPacket(from_packet)) || (ftell(m_fd) == 0))
    {
	return true;
    }
    for(i=0; i<sublicenses_array_length; i++)
    {
	fread(&sublicenses_array[i], sizeof(INDEXER_ENTRY), 1, m_fd);
	(*returned_sublicenses_array_length)++;
	if (ftell(m_fd) == sizeof(INDEXER_ENTRY))
	    break;
	fseek(m_fd, -2*sizeof(INDEXER_ENTRY), SEEK_CUR);
    }
    return true;
}

/**************************************************************************/
bool MSM_INDEXER_SIM_SERVER::MSM_INDEXER_SIM_LICENSE::IsSameLicense(
    MSM_INDEXER_SIM_LICENSE *l)
    {
//	XDEBUG_DEFINE_FUNC_INFO("MSM_INDEXER_SIM_SERVER::MSM_INDEXER_SIM_LICENSE::IsSameLicense");
	if (!m_is_valid || !l->m_is_valid)
	{
	    return false;
	}

/*
	XDEBUG_TRACE1_3("this, license_length = %d, license = %.13s", 
			this, 
			m_license_identifier_length,
			m_license_identifier);
	XDEBUG_TRACE1_3("l, license_length = %d, license = %.13s", 
			l, 
			l->m_license_identifier_length,
			l->m_license_identifier);
*/
	if ((m_license_identifier_length == l->m_license_identifier_length) 
	    && (memcmp(m_license_identifier, l->m_license_identifier, m_license_identifier_length) == 0))
	{
	    return true;
	}
	else
	{
	    return false;
	}
    }

/**************************************************************************/
