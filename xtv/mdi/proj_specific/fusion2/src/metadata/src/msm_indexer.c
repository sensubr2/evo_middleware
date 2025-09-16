/*
    Copyright (c) NDS Limited 2006
 
    P R O P R I E T A R Y  & C O N F I D E N T I A L
 
    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/

/******************************************************************************\
  \Include files
\******************************************************************************/
#include "msm_indexer.h"

/******************************************************************************\
  \Functions bodies
\******************************************************************************/


/*----------------------------------------------------------------------------*\
  msm_indexer.h functions
\*----------------------------------------------------------------------------*/

/*===========================================================================*/
SYSTEM_STATUS MSM_INDEXER_Init (void)
{
	return MSM_INDEXER_STATUS_OK;
}

/*===========================================================================*/
SYSTEM_STATUS MSM_INDEXER_Terminate (void)
{
	return MSM_INDEXER_STATUS_OK;
}
	
/*===========================================================================*/
SYSTEM_STATUS MSM_INDEXER_CreateIndexByMCMHandle (MCM_MEDIACONN_HANDLE	MCM_handle,
												  uint8_t			   *pIndex_name,
											      MSM_INDEXER_HANDLE   *pIndex_handle)
{
	return MSM_INDEXER_STATUS_OK;
}

/*===========================================================================*/	
SYSTEM_STATUS MSM_INDEXER_CreateIndexByShrecHandle (MSM_MFS_SHREC_HANDLE		shrec_handle,
												    uint8_t				   *pIndex_name,
											        MSM_INDEXER_HANDLE	   *pIndex_handle)
{
	return MSM_INDEXER_STATUS_OK;
}

/*===========================================================================*/
SYSTEM_STATUS MSM_INDEXER_OpenIndexByMCMHandle (MCM_MEDIACONN_HANDLE	MCM_handle,
												uint8_t				   *pIndex_name,
												MSM_INDEXER_HANDLE	   *pIndex_handle)
{
	return MSM_INDEXER_STATUS_OK;
}

/*===========================================================================*/
SYSTEM_STATUS MSM_INDEXER_OpenIndexByShrecHandle (MSM_MFS_SHREC_HANDLE		shrec_handle,
												  uint8_t				   *pIndex_name,
												  MSM_INDEXER_HANDLE	   *pIndex_handle)
{
	return MSM_INDEXER_STATUS_OK;
}
	
/*===========================================================================*/
SYSTEM_STATUS MSM_INDEXER_CloseIndex (MSM_INDEXER_HANDLE	index_handle)
{
	return MSM_INDEXER_STATUS_OK;
}

/*===========================================================================*/
SYSTEM_STATUS MSM_INDEXER_SetCurrentAssignment (MSM_INDEXER_HANDLE	index_handle,
									 			uint32_t			data_length,
												const uint8_t	   *pData)
{
	return MSM_INDEXER_STATUS_OK;
}

/*===========================================================================*/
SYSTEM_STATUS MSM_INDEXER_SetNewAssignmentByTime (MSM_INDEXER_HANDLE	index_handle,
									 			  uint32_t				data_length,
												  const uint8_t		   *pData,
												  xoff_t				position_by_time)
{
	return MSM_INDEXER_STATUS_OK;
}

/*===========================================================================*/
SYSTEM_STATUS MSM_INDEXER_SetNewAssignmentByPacket (MSM_INDEXER_HANDLE	index_handle,
													uint32_t			data_length,
													const uint8_t	   *pData,
													xoff_t				position_by_packet)
{
	return MSM_INDEXER_STATUS_OK;
}

/*===========================================================================*/
SYSTEM_STATUS MSM_INDEXER_GetCurrentAssignment (MSM_INDEXER_HANDLE			index_handle,
		 										MSM_INDEXER_ASSIGNMENT	   *pAssignment)
{
	return MSM_INDEXER_STATUS_OK;
}

/*===========================================================================*/
SYSTEM_STATUS MSM_INDEXER_GetAssignmentByTime (MSM_INDEXER_HANDLE			index_handle,
											   xoff_t						position_by_time,
	   										   MSM_INDEXER_ASSIGNMENT	   *pAssignment)
{
	return MSM_INDEXER_STATUS_OK;
}

/*===========================================================================*/
SYSTEM_STATUS MSM_INDEXER_GetAssignmentByPacket (MSM_INDEXER_HANDLE			index_handle,
												 xoff_t						position_by_packet,
	   											 MSM_INDEXER_ASSIGNMENT	   *pAssignment)
{
	return MSM_INDEXER_STATUS_OK;
}

/*===========================================================================*/
SYSTEM_STATUS MSM_INDEXER_GetNextAssignmentsByTime (MSM_INDEXER_HANDLE			index_handle,
													xoff_t						position_by_time,
	   												uint16_t					requested_assignments_count,
	   												MSM_INDEXER_ASSIGNMENT	   *pAssignment_array,
													uint16_t				   *pReturned_assignments_count)
{
	return MSM_INDEXER_STATUS_OK;
}

/*===========================================================================*/
SYSTEM_STATUS MSM_INDEXER_GetNextAssignmentsByPacket (MSM_INDEXER_HANDLE			index_handle,
													  xoff_t						position_by_packet,
													  uint16_t						requested_assignments_count,
	   												  MSM_INDEXER_ASSIGNMENT	   *pAssignment_array,
													  uint16_t					   *pReturned_assignments_count)
{
	return MSM_INDEXER_STATUS_OK;
}

/*===========================================================================*/
SYSTEM_STATUS MSM_INDEXER_GetPreviousAssignmentsByTime (MSM_INDEXER_HANDLE			index_handle,
														xoff_t						position_by_time,
	   													uint16_t					requested_assignments_count,
	   													MSM_INDEXER_ASSIGNMENT	   *pAssignment_array,
														uint16_t				   *pReturned_assignments_count)
{
	return MSM_INDEXER_STATUS_OK;
}

/*===========================================================================*/
SYSTEM_STATUS MSM_INDEXER_GetPreviousAssignmentsByPacket (MSM_INDEXER_HANDLE			index_handle,
														  xoff_t						position_by_packet,
	   													  uint16_t						requested_assignments_count,
	   													  MSM_INDEXER_ASSIGNMENT	   *pAssignment_array,
														  uint16_t					   *pReturned_assignments_count)
{
	return MSM_INDEXER_STATUS_OK;
}

/*===========================================================================*/
SYSTEM_STATUS MSM_INDEXER_GetFirstAssignment (MSM_INDEXER_HANDLE			index_handle,
	   										  MSM_INDEXER_ASSIGNMENT	   *pAssignment)
{
	return MSM_INDEXER_STATUS_OK;
}

/*===========================================================================*/
SYSTEM_STATUS MSM_INDEXER_RegisterNotifyAssignment(MSM_INDEXER_HANDLE				index_handle,
												   MSM_INDEXER_ASSIGNMENT_LISTENER	func)
{
	return MSM_INDEXER_STATUS_OK;
}

/*===========================================================================*/
SYSTEM_STATUS MSM_INDEXER_UnRegisterNotifyAssignment(MSM_INDEXER_HANDLE		index_handle)
{
	return MSM_INDEXER_STATUS_OK;
}


 