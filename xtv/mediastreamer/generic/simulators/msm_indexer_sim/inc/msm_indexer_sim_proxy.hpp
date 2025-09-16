#ifndef __MSM_INDEXER_SIM_PROXY_HPP__
#define __MSM_INDEXER_SIM_PROXY_HPP__
/*******************************************************************************************/
/* Includes */
/*******************************************************************************************/
#include <stdint.h>
#include "msm_indexer_sim.hpp"


#ifdef __cplusplus
extern "C"
{
#endif

#include "msm_indexer.h"

#ifdef __cplusplus
}
#endif

/*******************************************************************************************/
#ifdef __cplusplus
extern "C"
{
#endif /* __cplusplus */

    bool MSM_INDEXER_SIM_PROXY_CreateIndexByMCMHandle (MCM_MEDIACONN_HANDLE MCM_handle,
						       uint8_t			   *pIndex_name,
						       MSM_INDEXER_INDEX_TYPE   indexType,
						       MSM_INDEXER_HANDLE   *pIndex_handle);
    

    bool MSM_INDEXER_SIM_PROXY_OpenIndexByMCMHandle(
	MCM_MEDIACONN_HANDLE       MCM_handle,
	uint8_t                    *p_index_name,
	MSM_INDEXER_HANDLE         *pIndex_handle);

    bool MSM_INDEXER_SIM_PROXY_CloseIndex (MSM_INDEXER_HANDLE        index_handle);

    bool MSM_INDEXER_SIM_PROXY_SetNewAssignmentByPacket (MSM_INDEXER_HANDLE	index_handle,
							 uint32_t			data_length,
							 const uint8_t	   *pData,
							 xint64_t			position_by_packet);
    
    

    bool MSM_INDEXER_SIM_PROXY_GetFirstAssignment (MSM_INDEXER_HANDLE               index_handle,
						    MSM_INDEXER_ASSIGNMENT           *pAssignment);

    bool  MSM_INDEXER_SIM_PROXY_GetNextAssigAfterPktOptTime (
	MSM_INDEXER_HANDLE			index_handle,
	xint64_t					position_by_packet,
	uint16_t					requested_assignments_count,
	bool                       bRetrive_assignments_time_dummy,
	MSM_INDEXER_ASSIGNMENT	   *pAssignment_array,
	uint16_t				   *pReturned_assignments_count);

    bool MSM_INDEXER_SIM_PROXY_GetNextAssigFromPktOptTime (
	MSM_INDEXER_HANDLE			index_handle,
	xint64_t					position_by_packet,
	uint16_t					requested_assignments_count,
	bool                       bRetrive_assignments_time_dummy,
	MSM_INDEXER_ASSIGNMENT	   *pAssignment_array,
	uint16_t				   *pReturned_assignments_count);

    bool MSM_INDEXER_SIM_PROXY_GetPrevAssigBeforePktOptTime (
	MSM_INDEXER_HANDLE		index_handle,
	xint64_t					position_by_packet,
	uint16_t					requested_assignments_count,
	bool                       bRetrive_assignments_time_dummy,
	MSM_INDEXER_ASSIGNMENT   *pAssignment_array,
	uint16_t				   *pReturned_assignments_count);

    bool MSM_INDEXER_SIM_PROXY_GetPrevAssigFromPktOptTime (
	MSM_INDEXER_HANDLE			index_handle,
	xint64_t					position_by_packet,
	uint16_t					requested_assignments_count,
	bool                       bRetrive_assignments_time_dummy,
	MSM_INDEXER_ASSIGNMENT	   *pAssignment_array,
	uint16_t				   *pReturned_assignments_count);

    bool MSM_INDEXER_SIM_PROXY_RegisterNewAssignmentStoredListener(
	MSM_INDEXER_HANDLE                 index_handle,
	MSM_INDEXER_ASSIGNMENT_LISTENER    assign_listener,
	MSM_INDEXER_USER_COOKIE            cookie);

    bool MSM_INDEXER_SIM_PROXY_UnRegisterNewAssignmentStoredListener(
	MSM_INDEXER_HANDLE                 index_handle);

#ifdef __cplusplus
}
#endif /* __cplusplus */

#ifdef __cplusplus
class MSM_INDEXER_SIM_MGR
{
public:
    static bool Init (void);
    static bool Term (void);
    static uint32_t GenFileHandle (void);
    static bool AttachMConnToFile(MSM_INDEXER_HANDLE MCM_handle, uint32_t file_handle);
    static bool DeAttachMConnFromFile(MSM_INDEXER_HANDLE MCM_handle);
    static bool OpenIndexByMCMHandle(
	MCM_MEDIACONN_HANDLE       MCM_handle,
	uint8_t                    *p_index_name,
	MSM_INDEXER_HANDLE         *pIndex_handle);

    static bool RegisterNextFileHandle(uint32_t file_handle);

    static bool UnregisterNextFileHandle(void);


    static bool CloseIndex (MSM_INDEXER_HANDLE        index_handle);

    static bool GetFirstAssignment (MSM_INDEXER_HANDLE               index_handle,
						    MSM_INDEXER_ASSIGNMENT           *pAssignment);

    static bool GetNextAssignmentsAfterPacket (
	MSM_INDEXER_HANDLE			index_handle,
	xint64_t					position_by_packet,
	uint16_t					requested_assignments_count,
	MSM_INDEXER_ASSIGNMENT	   *pAssignment_array,
	uint16_t				   *pReturned_assignments_count);

    static bool GetNextAssignmentsFromPacket (
	MSM_INDEXER_HANDLE			index_handle,
	xint64_t					position_by_packet,
	uint16_t					requested_assignments_count,
	MSM_INDEXER_ASSIGNMENT	   *pAssignment_array,
	uint16_t				   *pReturned_assignments_count);

    static bool GetPreviousAssignmentsBeforePacket (
	MSM_INDEXER_HANDLE		index_handle,
	xint64_t					position_by_packet,
	uint16_t					requested_assignments_count,
	MSM_INDEXER_ASSIGNMENT   *pAssignment_array,
	uint16_t				   *pReturned_assignments_count);

    static bool GetPreviousAssignmentsFromPacket (
	MSM_INDEXER_HANDLE			index_handle,
	xint64_t					position_by_packet,
	uint16_t					requested_assignments_count,
	MSM_INDEXER_ASSIGNMENT	   *pAssignment_array,
	uint16_t				   *pReturned_assignments_count);


    static bool CreateIndexByMCMHandle (MCM_MEDIACONN_HANDLE MCM_handle,
						       uint8_t			   *pIndex_name,
						       MSM_INDEXER_INDEX_TYPE   indexType,
						       MSM_INDEXER_HANDLE   *pIndex_handle);
    
    static bool SetNewAssignmentByPacket (MSM_INDEXER_HANDLE	index_handle,
							 uint32_t			data_length,
							 const uint8_t	   *pData,
							 xint64_t			position_by_packet);
    
    static bool RegisterNewAssignmentStoredListener(
	MSM_INDEXER_HANDLE                 index_handle,
	MSM_INDEXER_ASSIGNMENT_LISTENER    assign_listener,
	MSM_INDEXER_USER_COOKIE            cookie);
    
    static bool UnRegisterNewAssignmentStoredListener(
	MSM_INDEXER_HANDLE                 index_handle);
    
private:    
    static const uint32_t INVALID_FILE_HANDLE = 0x0;
    MSM_INDEXER_SIM_MGR();
    ~MSM_INDEXER_SIM_MGR();
    static const int MAX_MCONNS = 16;
    struct MCON_ENTRY
    {
	MSM_INDEXER_HANDLE MCM_handle;
	uint32_t file_handle;
	bool is_valid;
	MSM_INDEXER_ASSIGNMENT_LISTENER    assigned_listener;
	MSM_INDEXER_USER_COOKIE            assigned_listsner_cookie;
    };

    MCON_ENTRY m_mcon_entries[MAX_MCONNS];    
    uint32_t   m_file_handle_gen;
    /* The m_adhoc_file_name will be set using RegisterNextFileHandle(...). 
       It allows skipping the need of matching a file name to an mcon */
    uint32_t   m_adhoc_file_handle;
    bool       m_use_adhoc_file_handle;
    static MSM_INDEXER_SIM_MGR s_mgr_instance;
    
    uint32_t FindFileHandleByMcon();
};
#endif /* __cplusplus */
#endif /* __MSM_INDEXER_SIM_PROXY_HPP__ */
