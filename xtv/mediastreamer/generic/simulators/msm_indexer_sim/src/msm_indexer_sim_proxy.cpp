/*******************************************************************************************/
/* Includes */
/*******************************************************************************************/
#include "msm_indexer_sim_proxy.hpp"
#include <string.h>
#include <stdio.h>
extern "C"
{
    #include "ms_xdebug.h"
}

#define FILE_NAME "EREZ"

/*******************************************************************************************/
/*******************************************************************************************/
/* XDEBUG file id - for filtering of debug output for this source file */
XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_MS_MDI_INDEXER_PROXY_FILE_ID, 
			"MSM_INDEXER_SIM_PROXY");

MSM_INDEXER_SIM_MGR MSM_INDEXER_SIM_MGR::s_mgr_instance;


/*******************************************************************************************/
extern "C"
{
/*******************************************************************************************/
    bool MSM_INDEXER_SIM_PROXY_OpenIndexByMCMHandle(
	MCM_MEDIACONN_HANDLE       MCM_handle,
	uint8_t                    *p_index_name,
	MSM_INDEXER_HANDLE         *pIndex_handle)
    {
	return MSM_INDEXER_SIM_MGR::OpenIndexByMCMHandle(MCM_handle, p_index_name, pIndex_handle);
    }

/*******************************************************************************************/
    bool MSM_INDEXER_SIM_PROXY_CloseIndex (MSM_INDEXER_HANDLE        index_handle)
    {	
	return MSM_INDEXER_SIM_MGR::CloseIndex(index_handle);
    }

/*******************************************************************************************/
    bool MSM_INDEXER_SIM_PROXY_CreateIndexByMCMHandle (MCM_MEDIACONN_HANDLE MCM_handle,
						       uint8_t			   *pIndex_name,
						       MSM_INDEXER_INDEX_TYPE   indexType,
						       MSM_INDEXER_HANDLE   *pIndex_handle)
    {
	return MSM_INDEXER_SIM_MGR::CreateIndexByMCMHandle(
	    MCM_handle,
	    pIndex_name,
	    indexType,
	    pIndex_handle);
    }
    
/*******************************************************************************************/
    bool MSM_INDEXER_SIM_PROXY_SetNewAssignmentByPacket (MSM_INDEXER_HANDLE	index_handle,
							 uint32_t			data_length,
							 const uint8_t	   *pData,
							 xint64_t			position_by_packet)
    {
	return MSM_INDEXER_SIM_MGR::SetNewAssignmentByPacket(
	    index_handle,
	    data_length,
	    pData,
	    position_by_packet);
    }


/*******************************************************************************************/
    bool MSM_INDEXER_SIM_PROXY_GetFirstAssignment (MSM_INDEXER_HANDLE               index_handle,
						    MSM_INDEXER_ASSIGNMENT           *pAssignment)
    {
	return MSM_INDEXER_SIM_MGR::GetFirstAssignment(index_handle, pAssignment);
    }

/*******************************************************************************************/
    bool  MSM_INDEXER_SIM_PROXY_GetNextAssigAfterPktOptTime (
	MSM_INDEXER_HANDLE			index_handle,
	xint64_t					position_by_packet,
	uint16_t					requested_assignments_count,
	bool                       bRetrive_assignments_time_dummy,
	MSM_INDEXER_ASSIGNMENT	   *pAssignment_array,
	uint16_t				   *pReturned_assignments_count)
    {
	return MSM_INDEXER_SIM_MGR::GetNextAssignmentsAfterPacket(index_handle, 
								  position_by_packet, 
								  requested_assignments_count, 
								  pAssignment_array, 
								  pReturned_assignments_count);
    }

/*******************************************************************************************/
    bool MSM_INDEXER_SIM_PROXY_GetNextAssigFromPktOptTime (
	MSM_INDEXER_HANDLE			index_handle,
	xint64_t					position_by_packet,
	uint16_t					requested_assignments_count,
	bool                       bRetrive_assignments_time_dummy,
	MSM_INDEXER_ASSIGNMENT	   *pAssignment_array,
	uint16_t				   *pReturned_assignments_count)
    {
	return MSM_INDEXER_SIM_MGR::GetNextAssignmentsFromPacket(index_handle,
								 position_by_packet,
								 requested_assignments_count,
								 pAssignment_array,
								 pReturned_assignments_count);
    }
    
/*******************************************************************************************/
    bool MSM_INDEXER_SIM_PROXY_GetPrevAssigBeforePktOptTime (
	MSM_INDEXER_HANDLE		index_handle,
	xint64_t					position_by_packet,
	uint16_t					requested_assignments_count,
	bool                       bRetrive_assignments_time_dummy,
	MSM_INDEXER_ASSIGNMENT   *pAssignment_array,
	uint16_t				   *pReturned_assignments_count)
    {
	return MSM_INDEXER_SIM_MGR::GetPreviousAssignmentsBeforePacket(index_handle,
								       position_by_packet,
								       requested_assignments_count,
								       pAssignment_array,
								       pReturned_assignments_count);
    }

/*******************************************************************************************/
    bool MSM_INDEXER_SIM_PROXY_GetPrevAssigFromPktOptTime (
	MSM_INDEXER_HANDLE			index_handle,
	xint64_t					position_by_packet,
	uint16_t					requested_assignments_count,
	bool                       bRetrive_assignments_time_dummy,
	MSM_INDEXER_ASSIGNMENT	   *pAssignment_array,
	uint16_t				   *pReturned_assignments_count)
    {
	return MSM_INDEXER_SIM_MGR::GetPreviousAssignmentsFromPacket(index_handle,
								     position_by_packet,
								     requested_assignments_count,
								     pAssignment_array,
								     pReturned_assignments_count);
    }
    
    bool MSM_INDEXER_SIM_PROXY_RegisterNewAssignmentStoredListener(
	MSM_INDEXER_HANDLE                 index_handle,
	MSM_INDEXER_ASSIGNMENT_LISTENER    assign_listener,
	MSM_INDEXER_USER_COOKIE            cookie)
    {
	return MSM_INDEXER_SIM_MGR::RegisterNewAssignmentStoredListener(index_handle,
									assign_listener,
									cookie);
    }
    

    bool MSM_INDEXER_SIM_PROXY_UnRegisterNewAssignmentStoredListener(
	MSM_INDEXER_HANDLE                 index_handle)
    {
	return MSM_INDEXER_SIM_MGR::UnRegisterNewAssignmentStoredListener(index_handle);
    }


}

/*******************************************************************************************/
bool MSM_INDEXER_SIM_MGR::Init (void)
{
    return true;
}

/*******************************************************************************************/
bool MSM_INDEXER_SIM_MGR::Term (void)
{
    return true;
}

/*******************************************************************************************/
uint32_t MSM_INDEXER_SIM_MGR::GenFileHandle (void)
{
    /* m_file_handle_gen is not expected to get overflow */
    s_mgr_instance.m_file_handle_gen ++;
    return s_mgr_instance.m_file_handle_gen;
}

/*******************************************************************************************/
bool MSM_INDEXER_SIM_MGR::AttachMConnToFile(MSM_INDEXER_HANDLE MCM_handle, uint32_t file_handle)
{
    int i;
    bool res = false;
    if (file_handle != INVALID_FILE_HANDLE)
    {
	for (i=0; i<MAX_MCONNS; i++)
	{
	    if (s_mgr_instance.m_mcon_entries[i].file_handle == INVALID_FILE_HANDLE)
	    {
		s_mgr_instance.m_mcon_entries[i].file_handle = file_handle;
		s_mgr_instance.m_mcon_entries[i].MCM_handle = MCM_handle;
		s_mgr_instance.m_mcon_entries[i].is_valid = true;
		res = true;
	    }
	}
    }
    return res;
}

/*******************************************************************************************/
bool MSM_INDEXER_SIM_MGR::DeAttachMConnFromFile(MSM_INDEXER_HANDLE MCM_handle)
{
    int i;
    bool res = false;
    for(i=0; i<MAX_MCONNS; i++)
    {
	if (s_mgr_instance.m_mcon_entries[i].MCM_handle == MCM_handle)
	{
	    s_mgr_instance.m_mcon_entries[i].MCM_handle = 0x0;
	    s_mgr_instance.m_mcon_entries[i].file_handle = INVALID_FILE_HANDLE;
	    s_mgr_instance.m_mcon_entries[i].is_valid = false;
	    s_mgr_instance.m_mcon_entries[i].assigned_listener = NULL;
	}
    }
    return res;
}

/*******************************************************************************************/
bool MSM_INDEXER_SIM_MGR::RegisterNextFileHandle(uint32_t file_handle)
{
    bool res = false;
    if (!s_mgr_instance.m_use_adhoc_file_handle)
    {
	s_mgr_instance.m_use_adhoc_file_handle = true;
	s_mgr_instance.m_adhoc_file_handle = file_handle;
	res = true;
    }
    return res;    
}

/*******************************************************************************************/
bool MSM_INDEXER_SIM_MGR::UnregisterNextFileHandle(void)
{
    bool res = false;
    if (s_mgr_instance.m_use_adhoc_file_handle)
    {
	s_mgr_instance.m_use_adhoc_file_handle = false;
	s_mgr_instance.m_adhoc_file_handle = INVALID_FILE_HANDLE;
	res = true;
    }
    return res;
}

/*******************************************************************************************/
MSM_INDEXER_SIM_MGR::MSM_INDEXER_SIM_MGR()
{
    int i;
    for(i=0; i<MAX_MCONNS; i++)
    {
	m_mcon_entries[i].is_valid = false;
	m_mcon_entries[i].MCM_handle = 0x0;
	m_mcon_entries[i].file_handle = INVALID_FILE_HANDLE;
	m_mcon_entries[i].assigned_listener = NULL;
    }
    m_file_handle_gen = INVALID_FILE_HANDLE;
    m_use_adhoc_file_handle = false;
    m_adhoc_file_handle = INVALID_FILE_HANDLE;
}

/*******************************************************************************************/
MSM_INDEXER_SIM_MGR::~MSM_INDEXER_SIM_MGR()
{
}      

/*******************************************************************************************/
bool MSM_INDEXER_SIM_MGR::OpenIndexByMCMHandle(
    MCM_MEDIACONN_HANDLE       MCM_handle,
    uint8_t                    *p_index_name,
    MSM_INDEXER_HANDLE         *pIndex_handle)
{
    XDEBUG_DEFINE_FUNC_INFO("MSM_INDEXER_SIM_MGR::OpenIndexByMCMHandle");
    int i;
    char name_buff[21]; /* 'INDEXER_SIM_XXXXXXXX'*/
    name_buff[0] = 0x0;
    bool res = false;
    *pIndex_handle = (MSM_INDEXER_HANDLE)NULL;
    if (s_mgr_instance.m_use_adhoc_file_handle)
    {
	sprintf(name_buff, "INDEXER_SIM_%X", s_mgr_instance.m_adhoc_file_handle);
	XDEBUG_TRACE1_1("Using adhoc file_handle. File name = %s", name_buff);
	res = MSM_INDEXER_SIM_SERVER::OpenLicense((void **)pIndex_handle, name_buff, strlen(name_buff));
    }
    else
    {
	for (i=0; i<MAX_MCONNS; i++)
	{
	    if (s_mgr_instance.m_mcon_entries[i].is_valid == true)
	    {
		sprintf(name_buff, "INDEXER_SIM_%X", s_mgr_instance.m_mcon_entries[i].file_handle);
		res = MSM_INDEXER_SIM_SERVER::OpenLicense((void **)pIndex_handle, name_buff, strlen(name_buff));
		break;
	    }
	}
    }
    XDEBUG_TRACE1_3("res=%s, *pIndex_handle=%p, name_buff=%s", 
		    (res)? "true":"false",
		    *pIndex_handle,
		    name_buff);
    return res;
}

/*******************************************************************************************/
bool MSM_INDEXER_SIM_MGR::CloseIndex (MSM_INDEXER_HANDLE        index_handle)
{
    XDEBUG_DEFINE_FUNC_INFO("MSM_INDEXER_SIM_MGR::CloseIndex");
    XDEBUG_TRACE1_0("In");
    return MSM_INDEXER_SIM_SERVER::CloseLicense((void*)index_handle);
}

/*******************************************************************************************/
bool MSM_INDEXER_SIM_MGR::GetFirstAssignment (MSM_INDEXER_HANDLE               index_handle,
					      MSM_INDEXER_ASSIGNMENT           *pAssignment)
{
    XDEBUG_DEFINE_FUNC_INFO("MSM_INDEXER_SIM_MGR::GetFirstAssignment");
    XDEBUG_WARN1_0("Not implemented");
    return false;
}

/*******************************************************************************************/
bool  MSM_INDEXER_SIM_MGR::GetNextAssignmentsAfterPacket (
    MSM_INDEXER_HANDLE			index_handle,
    xint64_t					position_by_packet,
    uint16_t					requested_assignments_count,
    MSM_INDEXER_ASSIGNMENT	   *pAssignment_array,
    uint16_t				   *pReturned_assignments_count)
{
    XDEBUG_DEFINE_FUNC_INFO("MSM_INDEXER_SIM_MGR::GetNextAssignmentsAfterPacket ");
    bool res = false;
    int i;
    INDEXER_ENTRY *array_t;
    XDEBUG_TRACE1_4("index_handle = %p, position_by_packet = <%d, %d>, requested_assignments_count = %d", 
		    index_handle,
		    (uint32_t)(position_by_packet>>32),
		    (uint32_t)position_by_packet,
		    requested_assignments_count);
    array_t = (INDEXER_ENTRY*)malloc(requested_assignments_count*sizeof(INDEXER_ENTRY));
    if (!array_t) /* Sanity check */
	return false;
    res = MSM_INDEXER_SIM_SERVER::GetNextSublicensesAfterPacket(
	(void*)index_handle,
	(uint64_t)position_by_packet,
	requested_assignments_count,
	array_t,
	pReturned_assignments_count);
    /* Copy the data to the original array */
    for(i=0; i<*pReturned_assignments_count; i++)
    {
	pAssignment_array[i].position_by_time = array_t[i].time;
	pAssignment_array[i].position_by_packet = array_t[i].packet;
	pAssignment_array[i].data_length = array_t[i].sublicense_length;
	memcpy(pAssignment_array[i].pData, array_t[i].sublicense, array_t[i].sublicense_length);
    }

    free(array_t);
    XDEBUG_TRACE1_1("*pReturned_assignments_count = %d", *pReturned_assignments_count);
    return res;
}

/*******************************************************************************************/
bool MSM_INDEXER_SIM_MGR::GetNextAssignmentsFromPacket (
    MSM_INDEXER_HANDLE			index_handle,
    xint64_t					position_by_packet,
    uint16_t					requested_assignments_count,
    MSM_INDEXER_ASSIGNMENT	   *pAssignment_array,
    uint16_t				   *pReturned_assignments_count)
{
    XDEBUG_DEFINE_FUNC_INFO("MSM_INDEXER_SIM_MGR::GetNextAssignmentsFromPacket");
    bool res = false;
    int i;
    INDEXER_ENTRY *array_t;
    XDEBUG_TRACE1_4("index_handle = %p, position_by_packet = <%d, %d>, requested_assignments_count = %d", 
		    index_handle,
		    (uint32_t)(position_by_packet>>32),
		    (uint32_t)position_by_packet,
		    requested_assignments_count);
    array_t = (INDEXER_ENTRY*)malloc(requested_assignments_count*sizeof(INDEXER_ENTRY));
    if (!array_t) /* Sanity check */
	return false;
    res = MSM_INDEXER_SIM_SERVER::GetNextSublicensesFromPacket(
	(void*)index_handle,
	(uint64_t)position_by_packet,
	requested_assignments_count,
	array_t,
	pReturned_assignments_count);
    /* Copy the data to the original array */
    for(i=0; i<*pReturned_assignments_count; i++)
    {
	pAssignment_array[i].position_by_time = array_t[i].time;
	pAssignment_array[i].position_by_packet = array_t[i].packet;
	pAssignment_array[i].data_length = array_t[i].sublicense_length;
	memcpy(pAssignment_array[i].pData, array_t[i].sublicense, array_t[i].sublicense_length);
    }

    free(array_t);
    XDEBUG_TRACE1_1("*pReturned_assignments_count = %d", *pReturned_assignments_count);
    return res;
}

/*******************************************************************************************/
bool MSM_INDEXER_SIM_MGR::GetPreviousAssignmentsBeforePacket (
    MSM_INDEXER_HANDLE		index_handle,
    xint64_t					position_by_packet,
    uint16_t					requested_assignments_count,
    MSM_INDEXER_ASSIGNMENT   *pAssignment_array,
    uint16_t				   *pReturned_assignments_count)
{
    XDEBUG_DEFINE_FUNC_INFO("MSM_INDEXER_SIM_MGR::GetPreviousAssignmentsBeforePacket");
    bool res = false;
    int i;
    INDEXER_ENTRY *array_t;
    XDEBUG_TRACE1_4("index_handle = %p, position_by_packet = <%d, %d>, requested_assignments_count = %d", 
		    index_handle,
		    (uint32_t)(position_by_packet>>32),
		    (uint32_t)position_by_packet,
		    requested_assignments_count);
    array_t = (INDEXER_ENTRY*)malloc(requested_assignments_count*sizeof(INDEXER_ENTRY));
    if (!array_t) /* Sanity check */
	return false;
    res = MSM_INDEXER_SIM_SERVER::GetPreviousSublicensesBeforePacket(
	(void*)index_handle,
	(uint64_t)position_by_packet,
	requested_assignments_count,
	array_t,
	pReturned_assignments_count);
    /* Copy the data to the original array */
    for(i=0; i<*pReturned_assignments_count; i++)
    {
	pAssignment_array[i].position_by_time = array_t[i].time;
	pAssignment_array[i].position_by_packet = array_t[i].packet;
	pAssignment_array[i].data_length = array_t[i].sublicense_length;
	memcpy(pAssignment_array[i].pData, array_t[i].sublicense, array_t[i].sublicense_length);
    }

    free(array_t);
    XDEBUG_TRACE1_1("*pReturned_assignments_count = %d", *pReturned_assignments_count);
    return res;
}

/*******************************************************************************************/
bool MSM_INDEXER_SIM_MGR::GetPreviousAssignmentsFromPacket (
    MSM_INDEXER_HANDLE			index_handle,
    xint64_t					position_by_packet,
    uint16_t					requested_assignments_count,
    MSM_INDEXER_ASSIGNMENT	   *pAssignment_array,
    uint16_t				   *pReturned_assignments_count)
{
    XDEBUG_DEFINE_FUNC_INFO("MSM_INDEXER_SIM_MGR::GetPreviousAssignmentsFromPacket");
    bool res = false;
    int i;
    INDEXER_ENTRY *array_t;
    XDEBUG_TRACE1_4("index_handle = %p, position_by_packet = <%d, %d>, requested_assignments_count = %d", 
		    index_handle,
		    (uint32_t)(position_by_packet>>32),
		    (uint32_t)position_by_packet,
		    requested_assignments_count);
    array_t = (INDEXER_ENTRY*)malloc(requested_assignments_count*sizeof(INDEXER_ENTRY));
    if (!array_t) /* Sanity check */
	return false;
    res = MSM_INDEXER_SIM_SERVER::GetPreviousSublicensesFromPacket(
	(void*)index_handle,
	(uint64_t)position_by_packet,
	requested_assignments_count,
	array_t,
	pReturned_assignments_count);
    /* Copy the data to the original array */
    for(i=0; i<*pReturned_assignments_count; i++)
    {
	pAssignment_array[i].position_by_time = array_t[i].time;
	pAssignment_array[i].position_by_packet = array_t[i].packet;
	pAssignment_array[i].data_length = array_t[i].sublicense_length;
	memcpy(pAssignment_array[i].pData, array_t[i].sublicense, array_t[i].sublicense_length);
    }

    free(array_t);
    XDEBUG_TRACE1_1("*pReturned_assignments_count = %d", *pReturned_assignments_count);
    return res;
}

/*******************************************************************************************/
bool MSM_INDEXER_SIM_MGR::CreateIndexByMCMHandle (MCM_MEDIACONN_HANDLE MCM_handle,
						  uint8_t			   *pIndex_name,
						  MSM_INDEXER_INDEX_TYPE   indexType,
						  MSM_INDEXER_HANDLE   *pIndex_handle)
{
    /* Note: MSM_INDEXER_SIM_MGR::OpenIndexByMCMHandle ignores pIndex_name */
    return MSM_INDEXER_SIM_MGR::OpenIndexByMCMHandle(MCM_handle, pIndex_name, pIndex_handle);

}

/*******************************************************************************************/
bool MSM_INDEXER_SIM_MGR::SetNewAssignmentByPacket (MSM_INDEXER_HANDLE	index_handle,
						    uint32_t			data_length,
						    const uint8_t	   *pData,
						    xint64_t			position_by_packet)
{
    XDEBUG_DEFINE_FUNC_INFO("MSM_INDEXER_SIM_MGR::SetNewAssignmentByPacket");
    bool res = false;
    XDEBUG_TRACE1_1("index_handle=%p", index_handle);
    res = MSM_INDEXER_SIM_SERVER::SetSublicense(
	(void*)index_handle,
	(uint64_t)position_by_packet,
	(uint8_t*)pData,
	data_length);
    return res;
}

/*******************************************************************************************/
bool MSM_INDEXER_SIM_MGR::RegisterNewAssignmentStoredListener(
    MSM_INDEXER_HANDLE                 index_handle,
    MSM_INDEXER_ASSIGNMENT_LISTENER    assign_listener,
    MSM_INDEXER_USER_COOKIE            cookie)
{
    XDEBUG_DEFINE_FUNC_INFO("MSM_INDEXER_SIM_MGR::RegisterNewAssignmentStoredListener");
    bool res = false;
    XDEBUG_TRACE1_1("index_handle=%p", index_handle);
    res = MSM_INDEXER_SIM_SERVER::SetListener(
	(void*)index_handle,
	(void*)cookie,
	(MSM_INDEXER_SIM_LISTENER)assign_listener);
    return res;
}

/*******************************************************************************************/

bool MSM_INDEXER_SIM_MGR::UnRegisterNewAssignmentStoredListener(
    MSM_INDEXER_HANDLE                 index_handle)
{
    XDEBUG_DEFINE_FUNC_INFO("MSM_INDEXER_SIM_MGR::UnRegisterNewAssignmentStoredListener");
    bool res = false;
    XDEBUG_TRACE1_1("index_handle=%p", index_handle);
    res = MSM_INDEXER_SIM_SERVER::RemoveListener((void*)index_handle);
    return res;
}

/*******************************************************************************************/



