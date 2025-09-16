/*****************************************************************************\
  Copyright (C) 2007  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Implementation details: 

  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $
  
\*****************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include <stdio.h>
#include <string.h>

/* project include files */
#include "xdebug_ng.h" 
#include "opentvx.h"
#include "gms_common.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

XDEBUG_DEFINE_FILE(__FILE__, GMS)

#define GMS_FALSE	0
#define GMS_TRUE	1

/*****************************************************************************\
  \Constants
\*****************************************************************************/

/*****************************************************************************\
  \Variables
\*****************************************************************************/

static  o_printf_redirect_callback_fct PrintfRedirectCallback = NULL;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/


/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*****************************************************************************/
/***********************		API functions	  	   ***********************/
/*****************************************************************************/

/*===========================================================================*/
int o_printf (const char *format, ...)
{
	va_list	marker;
	int		ret;
	char	str[O_PRINTF_REDIRECT_STRING_LENGHT_MAX];

	va_start(marker, format);
	if (PrintfRedirectCallback == NULL)
	{
		ret = vprintf(format, marker);
	}
	else
	{
		ret = vsprintf(str, format, marker);
		PrintfRedirectCallback((unsigned short)ret, str);
	}
	va_end(marker);

	return ret;
}

/*===========================================================================*/
int o_printf_redirect_set_msg_callback (o_printf_redirect_callback_fct fct)
{	/* TBD */
	XDEBUG_DEFINE_FUNC(o_printf_redirect_set_msg_callback)

	PrintfRedirectCallback = fct;
	return(0);
}

/*===========================================================================*/
void o_printf_redirect_cancel_msg_callback (void)
{
	XDEBUG_DEFINE_FUNC(o_printf_redirect_cancel_msg_callback)

	PrintfRedirectCallback = NULL;
}

/*===========================================================================*/
int o_printf_redirect_uart_printf (const char *format, ...)
{
	XDEBUG_DEFINE_FUNC(o_printf_redirect_uart_printf)
	va_list	marker;
	int		ret;

	va_start(marker, format);
	ret = vprintf(format, marker);
	va_end(marker);

	return ret;
}


/*===========================================================================*/
char *	o_strcat(char *str_a, const char *str_b)
{
	return (strcat(str_a, str_b));
}

/*===========================================================================*/
char *	o_strncat(char *str_a, const char *str_b, size_t len)
{
	return (strncat(str_a, str_b, len));
}

/*===========================================================================*/
char *	o_strcpy(char *str_a, const char *str_b)
{
	return (strcpy(str_a, str_b));
}

/*===========================================================================*/
char *	o_strncpy(char *str_a, const char *str_b, size_t len)
{
	return (strncpy(str_a, str_b, len));
}

/*===========================================================================*/
size_t	o_strlen(const char *str_a)
{
	return (strlen(str_a));
}

/*===========================================================================*/
int		o_strcmp(const char *str_a, const char *str_b)
{
	return (strcmp(str_a, str_b));
}

/*===========================================================================*/
int		o_strncmp(const char *str_a, const char *str_b, size_t len)
{
	return (strncmp(str_a, str_b,len));
}

/*===========================================================================*/
void * o_memmove( void * dest, const void * src, size_t size )
{
	return(memmove(dest, src, size));
}

/*===========================================================================
extern o_si_cond o_svl_find_channel(o_svl_handle svl_handle,
    u_int16 ch_key, int *svc_index );*/

/*===========================================================================*/
o_handle o_xsi_client_register (xsi_notify_fct notify, size_t n_handles)
{
	XDEBUG_DEFINE_FUNC(o_xsi_client_register)


	XDEBUG_HIGH_REPORT_0(0u, "Stub function, Do Nothing");
	return(1);	/* A legal handle */
}

/*===========================================================================*/
o_handle o_si_client_register( o_si_notify_fct notify, int nhandle )
{
	XDEBUG_DEFINE_FUNC(o_si_client_register)


	XDEBUG_HIGH_REPORT_0(0u, "Stub function, Do Nothing");
	return(1);	/* A legal handle */
}

/*===========================================================================*/
o_si_cond o_svl_retrieve_by_id(o_handle client_handle, u_int16 list_id,
							   o_svl_tag tag, ot_mode permissions, date_t expiration, 
							   o_si_handle_info *app_handle_and_state)
{
	XDEBUG_DEFINE_FUNC(o_svl_retrieve_by_id)
	XDEBUG_ASSERT_ZERO("Not supported");
	return(0);
}

/*===========================================================================*/
void o_si_handle_free (o_handle handle)
{
	XDEBUG_DEFINE_FUNC(o_si_handle_free)
	XDEBUG_ASSERT_ZERO("Not supported");
}

/*===========================================================================*/
o_si_cond o_svl_get_num_services(o_svl_handle svl_handle, int *nb_services)
{
	XDEBUG_DEFINE_FUNC(o_svl_get_num_services)
	XDEBUG_ASSERT_ZERO("Not supported");
	return(0);
}

/*===========================================================================*/
o_si_cond o_svl_find_channel(o_svl_handle svl_handle, u_int16 ch_key, int *svc_index )
{
	XDEBUG_DEFINE_FUNC(o_svl_find_channel)
	XDEBUG_ASSERT_ZERO("Not supported");
	return(0);
}

/*===========================================================================*/
o_si_cond o_sky_service_request_event(o_handle           svl_handle,
                                      o_handle           xsi_client_handle,
                                      int                svc_idx,
                                      time_o*            time,
                                      long               interval,
                                      bool               next, 
                                      o_sky_handle_info* event,
                                      o_sky_tag          tag)
{
	XDEBUG_DEFINE_FUNC(o_sky_service_request_event)
	XDEBUG_ASSERT_ZERO("Not supported");
	return(0);
}

/*===========================================================================*/
o_si_cond o_sky_service_get_info(o_handle            svl_handle,
                                 int                 idx,
                                 sky_dvb_svc_info_t* sinfo,
                                 o_svl_error_cond*   error)
{
	XDEBUG_DEFINE_FUNC(o_sky_service_get_info)
	XDEBUG_ASSERT_ZERO("Not supported");
	return(0);
}

/*===========================================================================*/
int o_sky_get_event_ref (o_handle     sky_event_handle, event_ref_t* event)
{
	XDEBUG_DEFINE_FUNC(o_sky_get_event_ref)
	XDEBUG_ASSERT_ZERO("Not supported");
	return(0);
}

/*===========================================================================*/
o_sky_cond o_sky_nvod_get_time_shifted_event(o_handle           ref_event, 
                                             o_handle           current_event,
                                             direction          dir,
                                             o_sky_handle_info* event, 
                                             o_sky_tag          tag)
{
	XDEBUG_DEFINE_FUNC(o_sky_nvod_get_time_shifted_event)
	XDEBUG_ASSERT_ZERO("Not supported");
	return(0);
}

/*===========================================================================*/
o_sky_cond o_sky_event_get_info (o_handle          sky_event_handle, sky_event_info_t* info)
{
	XDEBUG_DEFINE_FUNC(o_sky_event_get_info)
	XDEBUG_ASSERT_ZERO("Not supported");
	return(0);
}

/*===========================================================================*/
o_sky_cond o_sky_nvod_get_ref_event(o_handle           event_handle, 
                                    o_sky_handle_info* ref_event,
                                    o_sky_tag          tag)
{
	XDEBUG_DEFINE_FUNC(o_sky_nvod_get_ref_event)
	XDEBUG_ASSERT_ZERO("Not supported");
	return(0);
}

/*===========================================================================*/
o_si_cond o_sky_get_event_handle(o_handle           svl_handle,
                                 o_handle           xsi_client_handle,
                                 event_ref_t*       event_reference,
                                 time_o*            start_time, 
                                 o_sky_handle_info* event,
                                 o_sky_tag          tag)
{
	XDEBUG_DEFINE_FUNC(o_sky_get_event_handle)
	XDEBUG_ASSERT_ZERO("Not supported");
	return(0);
}

/*===========================================================================*/
void o_sky_object_free_handle (o_handle sky_handle)
{
	XDEBUG_DEFINE_FUNC(o_sky_object_free_handle)
	XDEBUG_ASSERT_ZERO("Not supported");
}

/*===========================================================================*/
int      o_fs_register_client( secure_attb *client_attb, const charF client_home )
{
	XDEBUG_DEFINE_FUNC(o_fs_register_client)
	XDEBUG_ASSERT_ZERO("Not supported");
	return(0);
}

/*===========================================================================*/
void			semaphore_signal( semaphore_id_t which )
{
	XDEBUG_DEFINE_FUNC(semaphore_signal)
	XDEBUG_ASSERT_ZERO("Not supported");
}

/*****************************************************************************/
/***********************		app functions		   ***********************/
/*****************************************************************************/

/*===========================================================================*/
int		ctl_post_message( const optv_message *msg )
{
	XDEBUG_DEFINE_FUNC(ctl_post_message)

	GMS_SendMessage((XMSG *)msg);
	return(0);
}

/*===========================================================================*/
int		app_post_message( const optv_message *msg )
{
	XDEBUG_DEFINE_FUNC(app_post_message)
	XDEBUG_ASSERT_ZERO("Not supported");
	return(0);
}

/*===========================================================================*/
short	app_current( void )
{
	XDEBUG_DEFINE_FUNC(app_current)
	XDEBUG_ASSERT_ZERO("Not supported");
	return(0);
}

/*===========================================================================*/
bool o_app_pop_up(charF name, o_pop_up_attr att, int argc, char **argv)
{
	XDEBUG_DEFINE_FUNC(o_app_pop_up)
	XDEBUG_ASSERT_ZERO("Not supported");
	return(0);
}

/*===========================================================================*/
bool o_app_is_pop_up( void )
{
	XDEBUG_DEFINE_FUNC(o_app_is_pop_up)
	XDEBUG_ASSERT_ZERO("Not supported");
	return(0);
}

/*===========================================================================*/
bool EPG_is_active (void)
{
	XDEBUG_DEFINE_FUNC(EPG_is_active)
	XDEBUG_ASSERT_ZERO("Not supported");
	return(0);
}

/*===========================================================================*/
void function_table_set(unsigned int table_number, function_descriptor ** table)
{
	XDEBUG_DEFINE_FUNC(function_table_set)
	XDEBUG_ASSERT_ZERO("Not supported");
}

/*****************************************************************************/
/***********************		module functions	   ***********************/
/*****************************************************************************/

/*===========================================================================*/
bool module_load( module_load_info_tF desc, struct _client_entry* client)
{
	XDEBUG_DEFINE_FUNC(module_load)

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, Return false");
	return(GMS_FALSE);
}

/*===========================================================================*/
bool module_stop_load( module_load_info_tF desc )
{
	XDEBUG_DEFINE_FUNC(module_stop_load)

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, Return true");
	return(GMS_TRUE);
}

/*===========================================================================*/
bool    module_get_name( char*           module_name,
                         module_handle_t module_entry )
{
	XDEBUG_DEFINE_FUNC(module_get_name)

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, Return false");
	return(GMS_FALSE);
}

/*===========================================================================*/
u_int32 module_get_name_size( module_handle_t module_entry )
{
	XDEBUG_DEFINE_FUNC(module_get_name_size)
	XDEBUG_ASSERT_ZERO("Not supported");
	return(0);
}

/*===========================================================================*/
carousel_handle module_carousel_open( carousel_id_t*             carousel,
                                      struct _client_entry*      client)
{
	XDEBUG_DEFINE_FUNC(module_carousel_open)

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, failed ");
	return(ILLEGAL_HANDLE);	/* A illegal handle */
}

/*===========================================================================*/
struct _client_entry* module_client_add ( client_notify_fct	func,
                                          carousel_id_t		requestor)
{
	XDEBUG_DEFINE_FUNC(module_client_add)

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, failed");
	return(ILLEGAL_HANDLE);	/* A illegal handle */
}

/*===========================================================================*/
u_int32 module_get_flags( module_handle_t module_entry )
{
	XDEBUG_DEFINE_FUNC(module_get_flags)

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, Do Nothing");
	return(NULL_MODULE_FLAGS);	
}

/*===========================================================================*/
u_int32 module_get_requirement( module_handle_t module_entry )
{
	XDEBUG_DEFINE_FUNC(module_get_requirement)

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, Do Nothing");
	return(0);
}

/*===========================================================================*/
u_int32 module_get_size( module_handle_t module_entry )
{
	XDEBUG_DEFINE_FUNC(module_get_size)

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, Return 0");
	return(0);
}

/*===========================================================================*/
module_handle_t module_get_handle( carousel_handle carousel, 
                                   char*           module_name )
{
	XDEBUG_DEFINE_FUNC(module_get_handle)

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, failed");
	return(ILLEGAL_HANDLE);	/* A illegal handle */
}



