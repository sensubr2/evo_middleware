/*****************************************************************************
*  Copyright (c) 2000  : NDS - News Digital Systems
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in News Digital Systems Ltd. without
*  whose prior written permission its contents must not be published,adapted 
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  XTV PSC
*  Task/Module Name    :  
*  File Name           :  xwork.c
*  Author              :  Reuven Wachtfogel
*  Originated          :  01/06/00  09:52:51
*
*  Description         : OTV workarounds to get timeout
*					   : 
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision: 1 $$Author: Ninbari $$Date: 11/20/01 2:50p $
*
******************************************************************************/

/****************************************************************
*							VSS									*
*****************************************************************
*$Archive: /NEW/Modules/PSC/CP_SkyPlus/Inc/xwork.h $Author: 										
*$Date: 11/20/01 2:50p $
*$Modtime: 11/07/01 3:28p $ 
*$Revision: 1 $
*$Workfile: xwork.h $								
*$History: xwork.h $
 * 
 * *****************  Version 1  *****************
 * User: Ninbari      Date: 11/20/01   Time: 2:50p
 * Created in $/NEW/Modules/PSC/CP_SkyPlus/Inc
 * 
 * *****************  Version 3  *****************
 * User: Mkraus       Date: 3/19/01    Time: 3:51p
 * Updated in $/XTV/XTV_0_5/Environment/PC/PC_PSC_OpenTV/TunerRecorder/INC
 * added headers to trec private header files
 * 
 * *************************************************/
#ifndef XWORK_H
#define XWORK_H

/* if xwork.c is including this, make sure we have the
   correct prototypes */

/*	modules making use of the SI timeout mechanism are responsible to
	forward messages relating to the SI they use */

#ifdef DEF_HERE

program_h		x_record_get_program_handle ( record_h record_handle );

o_pipe_tag_t	x_program_get_pipe( program_h program_handle );

void x_si_handle_free( o_handle handle );

o_si_cond x_si_object_find_from_id(
					o_handle			parent,
                    void				*object_private,
                    o_si_type			object_type,
                    o_si_id				object_id,
                    o_si_handle_info	*hinfo );

o_si_cond x_si_object_get_item(
					o_handle			parent,
                    void				*object_private,
                    o_si_type			object_type,
                    int					index,
                    o_si_handle_info	*info );

o_si_cond x_dvb_object_find_from_name(
					o_handle			parent,
                    void				*object_private,
                    o_si_type			object_type,
                    char				*object_name,
                    o_si_handle_info	*hinfo );

o_si_cond x_si_object_find_from_ids(
					o_handle			parent,
                    void				*object_private,
                    o_si_object_id_t	*object,
                    o_si_handle_info	*hinfo );

o_si_cond x_si_get_sdt_actual( 
					o_handle			client,
					void				*object_private,
					o_si_handle_info	*hinfo );

o_si_cond x_dvb_service_get_transport_stream(
					o_handle			handle,
                    void				*private,
                    o_si_handle_info	*info );

o_si_cond x_si_handle_duplicate(
					o_handle			handle,
					o_handle			new_client_handle,
					void				*new_handle_tag, 
					o_si_handle_info	*hinfo );

o_si_cond x_svl_allocate(
					o_handle			client_handle, 
					size_t				max_nb_entries,
					size_t				max_private_data_length, 
					u_int16				list_id, 
					o_svl_tag			tag,
					char				*name, 
					char				*manager_name, 
					ot_mode				permissions, 
					date_t				expiration,
					o_si_handle_info	*new_handle_and_state );

o_si_cond x_svl_get_handle(
					o_svl_handle		svl_handle, 
					int					svc_index,
					o_svl_si_tag		tag, 
					o_si_handle_info	*svc_handle_info );

o_si_cond x_svl_manage(
					o_handle			client_handle, 
					o_svl_info			*info, 
					char				*manager_name, 
					void				*creation_args, 
					o_svl_tag			tag, 
					o_si_handle_info    *app_handle_and_state );

/* if a module other than xwork.c is including this file, we just 
redefine the opentv calls to use this workaround module */

#else

#define o_record_get_program_handle			x_record_get_program_handle 
#define program_get_pipe					x_program_get_pipe

#define o_si_handle_free					x_si_handle_free
#define o_si_object_find_from_id			x_si_object_find_from_id
#define o_si_object_get_item				x_si_object_get_item
#define o_dvb_object_find_from_name			x_dvb_object_find_from_name
#define o_si_object_find_from_ids			x_si_object_find_from_ids
#define o_dvb_service_get_transport_stream	x_dvb_service_get_transport_stream
#define o_svl_allocate						x_svl_allocate
#define o_svl_get_handle					x_svl_get_handle 
#define o_svl_manage						x_svl_manage

#endif
#endif
