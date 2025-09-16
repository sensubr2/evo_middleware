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

/**
 * 
 * @file   ms_mdi_indexer_proxy_to_fusion.c
 * @author Erez Turjeman
 * @date   Sun Dec  25 16:30:03 2011
 * 
 * @brief  Implements the MDI Indexer  proxy through Fusion.
 *          
 */

/*****************************************************************************\
  \Include files
\*****************************************************************************/
#include "ms_utils.hpp"
#ifdef FUSION_MDI 
#include "xi64_conversion.h"
#endif /* FUSION_MDI  */
#include "ms_mdi_indexer_proxy.h" 
#include "ms_xdebug.h"
#include "ms_types.h"

#ifdef MS_MSM_INDEXER_SIM
#include "msm_indexer_sim_proxy.hpp"
#endif /* MS_MSM_INDEXER_SIM */

/*****************************************************************************\
  \Definitions
\*****************************************************************************/


/* XDEBUG file id - for filtering of debug output for this source file */
XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_MS_MDI_INDEXER_PROXY_FILE_ID, 
			"MS_MDI_INDEXER_PROXY_FUSION");

/*****************************************************************************\
  \Private Functions prototypes
\*****************************************************************************/
void DecreaseOne_XI64(XI64 *p_in_XI64);
#ifdef FUSION_MDI
void IncreaseOne_xint64_t(xint64_t *p_in_xint64_t);
bool is_xint64_t_GE(xint64_t *p_first_xint64_t,
		    xint64_t *p_sec_xint64_t);

#endif /* FUSION_MDI  */
/*****************************************************************************\
  \Public functions implementation 
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC MS_STATUS MS_MDI_INDEXER_PROXY_OpenDRMLicenseIndex(
    _in_   uint8_t                            *p_index_name,
    _in_   XCONNECTION                        xconn,
    _out_  MS_MDI_INDEXER_PROXY_HANLDE        *p_indexer_handle)

{
    XDEBUG_DEFINE_FUNC_INFO("MS_MDI_INDEXER_PROXY_OpenDRMLicenseIndex");
    MS_STATUS ms_status = MS_STATUS_OK;
    XDEBUG_TRACE1_2("media_connection=%d, p_index_name=%s",
		    xconn, p_index_name);
#if defined FUSION_MDI && defined MS_ENABLE_DRM_WITH_CRYPTO_DMA    
#ifndef MS_MSM_INDEXER_SIM
    if (!SYSTEM_STATUS_IS_OK(MSM_INDEXER_OpenIndexByMCMHandle(
				 (MCM_MEDIACONN_HANDLE )xconn,
				 p_index_name,
				 &(p_indexer_handle->handle))))
#else
	if (!MSM_INDEXER_SIM_PROXY_OpenIndexByMCMHandle(
		(MCM_MEDIACONN_HANDLE )xconn,
		p_index_name,
		&(p_indexer_handle->handle)))
#endif
    {
	MS_ASSERT_ZERO("Failed to open DRM index");
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }
    else
    {
	XDEBUG_TRACE1_1("indexer_handle=%p", &p_indexer_handle->handle);
    }
#else
    /* This API should be called under FUSION_MDI and MS_ENABLE_DRM_WITH_CRYPTO_DMA only */
    MS_ASSERT_ZERO("Failed to open DRM index");
    XERR_RAISE(ms_status, MS_STATUS_ERROR);
#endif
    
XDEBUG_EXIT_POINT:
    return ms_status;
}
/*===========================================================================*/


/*===========================================================================*/
PUBFUNC MS_STATUS MS_MDI_INDEXER_PROXY_CreateDRMLicenseIndex(
    _in_   uint8_t                            *p_index_name,
    _in_   XCONNECTION                        xconn,
    _out_  MS_MDI_INDEXER_PROXY_HANLDE        *p_indexer_handle)

{
    XDEBUG_DEFINE_FUNC_INFO("MS_MDI_INDEXER_PROXY_CreateDRMLicenseIndex");
    MS_STATUS ms_status = MS_STATUS_OK;
    XDEBUG_TRACE1_2("media_connection=%d, p_index_name=%s",
		    xconn, p_index_name);
#if defined FUSION_MDI && defined MS_ENABLE_DRM_WITH_CRYPTO_DMA    
#ifndef MS_MSM_INDEXER_SIM 
    if (!SYSTEM_STATUS_IS_OK(MSM_INDEXER_CreateIndexByMCMHandle(
				 (MCM_MEDIACONN_HANDLE )xconn,
				 p_index_name,
				 MSM_INDEXER_INDEX_TYPE_GENERAL,
				 &(p_indexer_handle->handle))))
#else
	if (!MSM_INDEXER_SIM_PROXY_CreateIndexByMCMHandle(
		(MCM_MEDIACONN_HANDLE )xconn,
		p_index_name,
		MSM_INDEXER_INDEX_TYPE_GENERAL,
		&(p_indexer_handle->handle)))
#endif
    {
	MS_ASSERT_ZERO("Failed to create DRM index");
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }
    else
    {
	XDEBUG_TRACE1_1("indexer_handle=%p", &p_indexer_handle->handle);
    }
#else
    /* This API should be called under FUSION_MDI and MS_ENABLE_DRM_WITH_CRYPTO_DMA only */
    MS_ASSERT_ZERO("Failed to create DRM index");
    XERR_RAISE(ms_status, MS_STATUS_ERROR);
#endif
    
XDEBUG_EXIT_POINT:
    return ms_status;
}
/*===========================================================================*/


/*===========================================================================*/
PUBFUNC MS_STATUS MS_MDI_INDEXER_PROXY_StoreDRMLicenseIndexByPacket(
    _in_ MS_MDI_INDEXER_PROXY_HANLDE   	 indexer_handle,
    _in_ uint32_t                        data_length,
    _in_ const uint8_t       		*p_data,
    _in_ XI64 			 	 packet_number)
{
    XDEBUG_DEFINE_FUNC_INFO("MS_MDI_INDEXER_PROXY_StoreDRMLicenseIndexByPacket");
    MS_STATUS 	ms_status = MS_STATUS_OK;
#if defined FUSION_MDI && defined MS_ENABLE_DRM_WITH_CRYPTO_DMA
    xint64_t 	packet_number_int64;
    
    /* "decreasing 1 to adjust to MDI packet count */
    DecreaseOne_XI64(&packet_number);

    XDEBUG_TRACE1_1("decreased 1 from packet number. going to store the index . indexer_handle=%p",
		    indexer_handle.handle);
    
    XI64_to_xint64_t(&packet_number, &packet_number_int64);

#ifndef MS_MSM_INDEXER_SIM
    if (!SYSTEM_STATUS_IS_OK(MSM_INDEXER_SetNewAssignmentByPacket(
				 indexer_handle.handle,
				 data_length,
				 p_data,
				 packet_number_int64)))
#else
	if (!MSM_INDEXER_SIM_PROXY_SetNewAssignmentByPacket(
		indexer_handle.handle,
		data_length,
		p_data,
		packet_number_int64))
#endif
    {
	XDEBUG_WARN1_3("Failed to set new assignment on handle = %d, at packet number = (%ld, %lu)",
		       indexer_handle.handle,
		       XI64Hi(&packet_number),
		       XI64Low(&packet_number));
	
	MS_ASSERT_ZERO("Failed to set new assignment");
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }
  
#else
    /* This API should be called under FUSION_MDI and MS_ENABLE_DRM_WITH_CRYPTO_DMA only */
    MS_ASSERT_ZERO("Failed to set new assignment");
    XERR_RAISE(ms_status, MS_STATUS_ERROR);
#endif

XDEBUG_EXIT_POINT:
    return ms_status;
}


/*===========================================================================*/
PUBFUNC MS_STATUS MS_MDI_INDEXER_PROXY_GetFirstDRMLicenseIndex(
    _in_ MS_MDI_INDEXER_PROXY_HANLDE   	 indexer_handle,
    _in_ uint32_t                        data_length,
    _in_ uint8_t       			*p_data,
    _out_ uint32_t              	*p_actual_data_length)
{
    XDEBUG_DEFINE_FUNC_INFO("MS_MDI_INDEXER_PROXY_GetFirstDRMLicenseIndex");
    MS_STATUS 	ms_status = MS_STATUS_OK;
#if defined FUSION_MDI && defined MS_ENABLE_DRM_WITH_CRYPTO_DMA
    MSM_INDEXER_ASSIGNMENT assignment;

    assignment.data_length = data_length;
    assignment.pData = p_data;

    XDEBUG_TRACE1_1("in, indexer_handle=%p", indexer_handle.handle);

#ifndef MS_MSM_INDEXER_SIM
    if (!SYSTEM_STATUS_IS_OK(MSM_INDEXER_GetFirstAssignment (
				 indexer_handle.handle,
				 &assignment)))
#else
	if (!MSM_INDEXER_SIM_PROXY_GetFirstAssignment(
		indexer_handle.handle,
		&assignment))
#endif
    {
	XDEBUG_WARN1_1("Failed to get first assignment on handle = %d",
		       indexer_handle.handle );	
	ms_status = MS_STATUS_ERROR;
    }
    else
    {
	XDEBUG_WARN1_2("get first assignment on handle = %d, in size = %d",
		       indexer_handle.handle,
		       assignment.data_length);
	*p_actual_data_length = assignment.data_length;
    }
#else
    /* This API should be called under FUSION_MDI and MS_ENABLE_DRM_WITH_CRYPTO_DMA only */
    MS_ASSERT_ZERO("Failed to get first assignment");
    XERR_RAISE(ms_status, MS_STATUS_ERROR);
#endif

#if !(defined(FUSION_MDI) && (defined MS_ENABLE_DRM_WITH_CRYPTO_DMA))
XDEBUG_EXIT_POINT:
#endif
    return ms_status;
}

#ifdef FUSION_MDI

/*===========================================================================*/
PUBFUNC MS_STATUS MS_MDI_INDEXER_PROXY_GetNextDRMLicenseFromPacket(
    _in_ MS_MDI_INDEXER_PROXY_HANLDE     indexer_handle,
    _in_ XI64                            position_by_packet,
    _in_ uint16_t                        requested_license_count,
    _in_ MSM_INDEXER_ASSIGNMENT         *p_license_array,
    _out_ uint16_t                      *p_returned_license_count)
{
    XDEBUG_DEFINE_FUNC_INFO("MS_MDI_INDEXER_PROXY_GetNextDRMLicenseFromPacket");
    MS_STATUS 	ms_status = MS_STATUS_OK;
#if defined FUSION_MDI && defined MS_ENABLE_DRM_WITH_CRYPTO_DMA
    xint64_t    packet_number_int64;
    int i;

    /* decreasing 1 to adjust to MDI packet count */
    DecreaseOne_XI64(&position_by_packet);

    XDEBUG_TRACE1_2("decreased 1 from packet number. going to query the index. indexer_handle=%p requested_license_count=%d",
		    indexer_handle.handle,
		    requested_license_count);

    XI64_to_xint64_t(&position_by_packet, &packet_number_int64);

#ifndef MS_MSM_INDEXER_SIM
    if (!SYSTEM_STATUS_IS_OK(
	    MSM_INDEXER_GetNextAssigFromPktOptTime (
		indexer_handle.handle,
		packet_number_int64,
		requested_license_count,
		false,
		p_license_array,
		p_returned_license_count)))
#else
	if (!MSM_INDEXER_SIM_PROXY_GetNextAssigFromPktOptTime (
                indexer_handle.handle,
                packet_number_int64,
                requested_license_count,
		false,
                p_license_array,
                p_returned_license_count))
#endif
    {
	XDEBUG_WARN1_1("Failed to get assignments on handle = %d",indexer_handle.handle );	
	MS_ASSERT_ZERO("Failed to get assignments");
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }

    XDEBUG_TRACE1_2("got next assignments from packet on handle = %d, p_returned_license_count=%d . increasing packet number by 1.",
		   indexer_handle.handle,
		   *p_returned_license_count);       

    /* increasing 1 to adjust to MS packet count */
    for(i=0; i < *p_returned_license_count; i++)
    {	
	IncreaseOne_xint64_t(&p_license_array[i].position_by_packet);	
    }

    /* sanity check */
    for(i=0; i < (*p_returned_license_count - 1) ; i++)/* to skip the last cell */
    {        
	if( is_xint64_t_GE(&p_license_array[i].position_by_packet,
			   &p_license_array[i+1].position_by_packet) )
	{
	    XDEBUG_WARN1_0("Invalid position_by_packet has to be greater then previous one");   
	    break; /* only one print is needed */
	}
    }


#else
    /* This API should be called under FUSION_MDI and MS_ENABLE_DRM_WITH_CRYPTO_DMA only */
    MS_ASSERT_ZERO("Failed to get assignments.");
    XERR_RAISE(ms_status, MS_STATUS_ERROR);
#endif
XDEBUG_EXIT_POINT:
    return ms_status;

}
/*===========================================================================*/
PUBFUNC MS_STATUS MS_MDI_INDEXER_PROXY_GetNextDRMLicenseAfterPacket(
    _in_ MS_MDI_INDEXER_PROXY_HANLDE     indexer_handle,
    _in_ XI64                            position_by_packet,
    _in_ uint16_t                        requested_license_count,
    _in_ MSM_INDEXER_ASSIGNMENT        	*p_license_array,
    _out_ uint16_t                      *p_returned_license_count)
{
    XDEBUG_DEFINE_FUNC_INFO("MS_MDI_INDEXER_PROXY_GetNextDRMLicenseAfterPacket");
    MS_STATUS 	ms_status = MS_STATUS_OK;

#if defined FUSION_MDI && defined MS_ENABLE_DRM_WITH_CRYPTO_DMA
    xint64_t    packet_number_int64;
    int i;

    /* decreasing 1 to adjust to MDI packet count */
    DecreaseOne_XI64(&position_by_packet);

    XDEBUG_TRACE1_2("decreased 1 from packet number. going to query the index. indexer_handle=%p requested_license_count=%d",
		    indexer_handle.handle,
		    requested_license_count);

    XI64_to_xint64_t(&position_by_packet, &packet_number_int64);

#ifndef MS_MSM_INDEXER_SIM
    if (!SYSTEM_STATUS_IS_OK(
	    MSM_INDEXER_GetNextAssigAfterPktOptTime (
		indexer_handle.handle,
		packet_number_int64,
		requested_license_count,
		false,
		p_license_array,
		p_returned_license_count)))
#else
	if (! MSM_INDEXER_SIM_PROXY_GetNextAssigAfterPktOptTime (
                indexer_handle.handle,
                packet_number_int64,
                requested_license_count,
		false,
                p_license_array,
                p_returned_license_count))
#endif
    {
	XDEBUG_WARN1_1("Failed to get assignments on handle = %d",indexer_handle.handle );	
	MS_ASSERT_ZERO("Failed to get assignments");
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }

    XDEBUG_TRACE1_2("got next assignment after packet on handle = %d, p_returned_license_count=%d . increasing packet number by 1.",
		   indexer_handle.handle,
		   *p_returned_license_count);       

    /* increasing 1 to adjust to MS packet count */
    for(i=0; i < *p_returned_license_count; i++)
    {
        IncreaseOne_xint64_t(&p_license_array[i].position_by_packet);
    }

    /* sanity check */
    for(i=0; i < (*p_returned_license_count - 1) ; i++)/* to skip the last cell */
    {        
	if( is_xint64_t_GE(&p_license_array[i].position_by_packet,
			   &p_license_array[i+1].position_by_packet) )
	{
	    XDEBUG_WARN1_0("Invalid position_by_packet has to be greater then previous one");   
	    break; /* only one print is needed */
	}
    }


#else
    /* This API should be called under FUSION_MDI and MS_ENABLE_DRM_WITH_CRYPTO_DMA only */
    MS_ASSERT_ZERO("Failed to get assignments.");
    XERR_RAISE(ms_status, MS_STATUS_ERROR);
#endif
XDEBUG_EXIT_POINT:
    return ms_status;
}
/*===========================================================================*/
PUBFUNC MS_STATUS MS_MDI_INDEXER_PROXY_GetPreviousAssignmentsFromPacket(
    _in_ MS_MDI_INDEXER_PROXY_HANLDE     indexer_handle,
    _in_ XI64                            position_by_packet,
    _in_ uint16_t                        requested_license_count,
    _in_ MSM_INDEXER_ASSIGNMENT         *p_license_array,
    _out_ uint16_t                      *p_returned_license_count)
{
    XDEBUG_DEFINE_FUNC_INFO("MS_MDI_INDEXER_PROXY_GetPreviousAssignmentsFromPacket");
    MS_STATUS 	ms_status = MS_STATUS_OK;

#if defined FUSION_MDI && defined MS_ENABLE_DRM_WITH_CRYPTO_DMA
    xint64_t    packet_number_int64;
    int i;

    /* decreasing 1 to adjust to MDI packet count */
    DecreaseOne_XI64(&position_by_packet);

    XDEBUG_TRACE1_2("decreased 1 from packet number. going to query the index. indexer_handle=%p requested_license_count=%d",
		    indexer_handle.handle,
		    requested_license_count);

    XI64_to_xint64_t(&position_by_packet, &packet_number_int64);

#ifndef MS_MSM_INDEXER_SIM
    if (!SYSTEM_STATUS_IS_OK(
	    MSM_INDEXER_GetPrevAssigFromPktOptTime (
		indexer_handle.handle,
		packet_number_int64,
		requested_license_count,
		false,
		p_license_array,
		p_returned_license_count)))
#else
	if (!MSM_INDEXER_SIM_PROXY_GetPrevAssigFromPktOptTime (
                indexer_handle.handle,
                packet_number_int64,
                requested_license_count,
		false,
                p_license_array,
                p_returned_license_count))
#endif
    {
	XDEBUG_WARN1_1("Failed to get assignments on handle = %d",indexer_handle.handle );	
	MS_ASSERT_ZERO("Failed to get assignments");
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }

    XDEBUG_TRACE1_2("got Previous assignment from packet on handle = %d, p_returned_license_count=%d . increasing packet number by 1.",
		   indexer_handle.handle,
		   *p_returned_license_count);       

    /* increasing 1 to adjust to MS packet count */
    for(i=0; i < *p_returned_license_count; i++)
    {
        IncreaseOne_xint64_t(&p_license_array[i].position_by_packet);
    }

    /* sanity check */
    for(i=0; i < (*p_returned_license_count - 1) ; i++)/* to skip the last cell */
    {        
	if( is_xint64_t_GE(&p_license_array[i+1].position_by_packet,
			   &p_license_array[i].position_by_packet) )
	{
	    XDEBUG_WARN1_0("Invalid position_by_packet has to be smaller then previous one");   
	    break; /* only one print is needed */
	}
    }

#else
    /* This API should be called under FUSION_MDI and MS_ENABLE_DRM_WITH_CRYPTO_DMA only */
    MS_ASSERT_ZERO("Failed to get assignments.");
    XERR_RAISE(ms_status, MS_STATUS_ERROR);
#endif
XDEBUG_EXIT_POINT:

    return ms_status;

}
/*===========================================================================*/
PUBFUNC MS_STATUS MS_MDI_INDEXER_PROXY_GetPreviousAssignmentsBeforePacket(
    _in_ MS_MDI_INDEXER_PROXY_HANLDE     indexer_handle,
    _in_ XI64                            position_by_packet,
    _in_ uint16_t                        requested_license_count,
    _in_ MSM_INDEXER_ASSIGNMENT         *p_license_array,
    _out_ uint16_t                      *p_returned_license_count)
{
    XDEBUG_DEFINE_FUNC_INFO("MS_MDI_INDEXER_PROXY_GetPreviousAssignmentsBeforePacket");
    MS_STATUS 	ms_status = MS_STATUS_OK;

#if defined FUSION_MDI && defined MS_ENABLE_DRM_WITH_CRYPTO_DMA
    xint64_t    packet_number_int64;
    int i;

    /* decreasing 1 to adjust to MDI packet count */
    DecreaseOne_XI64(&position_by_packet);

    XDEBUG_TRACE1_2("decreased 1 from packet number. going to query the index. indexer_handle=%p requested_license_count=%d",
		    indexer_handle.handle,
		    requested_license_count);

    XI64_to_xint64_t(&position_by_packet, &packet_number_int64);

#ifndef MS_MSM_INDEXER_SIM
    if (!SYSTEM_STATUS_IS_OK(
	    MSM_INDEXER_GetPrevAssigBeforePktOptTime (
		indexer_handle.handle,
		packet_number_int64,
		requested_license_count,
		false,
		p_license_array,
		p_returned_license_count)))
#else
	if (!MSM_INDEXER_SIM_PROXY_GetPrevAssigBeforePktOptTime (
                indexer_handle.handle,
                packet_number_int64,
                requested_license_count,
		false,
                p_license_array,
                p_returned_license_count))
#endif
    {
	XDEBUG_WARN1_1("Failed to get assignments on handle = %d",indexer_handle.handle );
	MS_ASSERT_ZERO("Failed to get assignments");
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }
    
    XDEBUG_TRACE1_2("got Previous assignment Before packet on handle = %d, p_returned_license_count=%d . increasing packet number by 1.",
		   indexer_handle.handle,
		   *p_returned_license_count);

    /* increasing 1 to adjust to MS packet count */
    for(i=0; i < *p_returned_license_count; i++)
    {
        IncreaseOne_xint64_t(&p_license_array[i].position_by_packet);
    }

    /* sanity check */
    for(i=0; i < (*p_returned_license_count - 1) ; i++)/* to skip the last cell */
    {        
	if( is_xint64_t_GE(&p_license_array[i+1].position_by_packet,
			   &p_license_array[i].position_by_packet) )
	{
	    XDEBUG_WARN1_0("Invalid position_by_packet has to be smaller then previous one");   
	    break; /* only one print is needed */
	}
    }


#else
    /* This API should be called under FUSION_MDI and MS_ENABLE_DRM_WITH_CRYPTO_DMA only */
    MS_ASSERT_ZERO("Failed to get assignments.");
    XERR_RAISE(ms_status, MS_STATUS_ERROR);
#endif
XDEBUG_EXIT_POINT:
    return ms_status;

}

/*===========================================================================*/
PUBFUNC MS_STATUS MS_MDI_INDEXER_PROXY_CloseDRMLicenseIndex(
    _in_   MS_MDI_INDEXER_PROXY_HANLDE        indexer_handle)
{
    XDEBUG_DEFINE_FUNC_INFO("MS_MDI_INDEXER_PROXY_CloseDRMLicenseIndex");
    MS_STATUS ms_status = MS_STATUS_OK;

    XDEBUG_TRACE1_1("in, indexer_handle=%p", indexer_handle.handle);
#if defined FUSION_MDI && defined MS_ENABLE_DRM_WITH_CRYPTO_DMA
#ifndef MS_MSM_INDEXER_SIM
    if (!SYSTEM_STATUS_IS_OK(MSM_INDEXER_CloseIndex(
				 indexer_handle.handle)))
#else
	if (!MSM_INDEXER_SIM_PROXY_CloseIndex(
		indexer_handle.handle))
#endif
    {
	MS_ASSERT_ZERO("Failed to close DRM index");
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }

#else
    /* This API should be called under FUSION_MDI and MS_ENABLE_DRM_WITH_CRYPTO_DMA only */
    MS_ASSERT_ZERO("Failed to close DRM index");
    XERR_RAISE(ms_status, MS_STATUS_ERROR);
#endif

XDEBUG_EXIT_POINT:
    return ms_status;
}

/*===========================================================================*/
PUBFUNC MS_STATUS MS_MDI_INDEXER_PROXY_RegisterAssignmentListener(
    _in_  MS_MDI_INDEXER_PROXY_HANLDE        indexer_handle,
    _in_  MSM_INDEXER_ASSIGNMENT_LISTENER    assign_listener,
    _in_  MSM_INDEXER_USER_COOKIE            cookie)
{
    XDEBUG_DEFINE_FUNC_INFO("MS_MDI_INDEXER_PROXY_RegisterAssignmentListener");
    MS_STATUS ms_status = MS_STATUS_OK;
    XDEBUG_TRACE1_1("in, indexer_handle=%p", indexer_handle.handle);
#if defined FUSION_MDI && defined MS_ENABLE_DRM_WITH_CRYPTO_DMA  
#ifndef MS_MSM_INDEXER_SIM
    if (!SYSTEM_STATUS_IS_OK(MSM_INDEXER_RegisterNewAssignmentStoredListener(
                                 indexer_handle.handle,
				 assign_listener,
				 cookie)))
#else
	if (!MSM_INDEXER_SIM_PROXY_RegisterNewAssignmentStoredListener(
		indexer_handle.handle,
		assign_listener,
		cookie))
#endif
    {
        MS_ASSERT_ZERO("Failed to Register for Assignment Listener");
        XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }


#else
    /* This API should be called under FUSION_MDI and MS_ENABLE_DRM_WITH_CRYPTO_DMA only */
    MS_ASSERT_ZERO("cant Register for Assignment Listener");
    XERR_RAISE(ms_status, MS_STATUS_ERROR);
#endif /* defined FUSION_MDI && defined MS_ENABLE_DRM_WITH_CRYPTO_DMA */

XDEBUG_EXIT_POINT:
    return ms_status;
}

PUBFUNC MS_STATUS MS_MDI_INDEXER_PROXY_UnRegisterAssignmentListener(
    _in_  MS_MDI_INDEXER_PROXY_HANLDE        indexer_handle)
{
    XDEBUG_DEFINE_FUNC_INFO("MS_MDI_INDEXER_PROXY_UnRegisterAssignmentListener");
    MS_STATUS ms_status = MS_STATUS_OK;


    XDEBUG_TRACE1_1("in, indexer_handle=%p", indexer_handle.handle);

#if defined FUSION_MDI && defined MS_ENABLE_DRM_WITH_CRYPTO_DMA
#ifndef MS_MSM_INDEXER_SIM
    if (!SYSTEM_STATUS_IS_OK(MSM_INDEXER_UnRegisterNewAssignmentStoredListener(
                                 indexer_handle.handle)))
#else
	if (!MSM_INDEXER_SIM_PROXY_UnRegisterNewAssignmentStoredListener(
		indexer_handle.handle))
#endif
    {
	MS_ASSERT_ZERO("Failed to UnRegister for Assignment Listener");
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }
    
#else
    /* This API should be called under FUSION_MDI and MS_ENABLE_DRM_WITH_CRYPTO_DMA only */
    MS_ASSERT_ZERO("cant UnRegister for Assignment Listener");
    XERR_RAISE(ms_status, MS_STATUS_ERROR);
#endif
    
XDEBUG_EXIT_POINT:
    return ms_status;
}

/*===========================================================================*/
void IncreaseOne_xint64_t(xint64_t *p_in_xint64_t)
{
    XI64        tmp_XI64;
    XI64        one_XI64;

    xint64_t_to_XI64(p_in_xint64_t,&tmp_XI64);
    
    /* decreasing 1 */
    XI64SetLong(&one_XI64,0,1);   
    XI64Add(&tmp_XI64,
	    &tmp_XI64,
	    &one_XI64);

    XI64_to_xint64_t(&tmp_XI64,p_in_xint64_t);
}

/*===========================================================================*/
bool is_xint64_t_GE(xint64_t *p_first_xint64_t,
		    xint64_t *p_sec_xint64_t)
{
    XI64        first_XI64;
    XI64        sec_XI64;
    
    xint64_t_to_XI64(p_first_xint64_t,&first_XI64);
    xint64_t_to_XI64(p_sec_xint64_t,&sec_XI64);

    return XI64GE(&first_XI64,&sec_XI64);
}


#endif /* FUSION_MDI */

/*===========================================================================*/
void DecreaseOne_XI64(XI64 *p_in_XI64)
{
    XI64        one_XI64;
    
    /* decreasing 1 */
    XI64SetLong(&one_XI64,0,1);
    XI64Sub(p_in_XI64,
	    p_in_XI64,
	    &one_XI64);
}
/*===========================================================================*/
