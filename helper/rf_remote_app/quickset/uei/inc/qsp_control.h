/**
 * @file        qsp_control.h
 * @brief       Global context for the QuickSet ControlPlus SDK.
 */

/*
 * Copyright 2016 Universal Electronics Inc. All Rights
 * Reserved.
 *
 * NOTICE:  You are permitted to use this file only in
 * accordance with the terms of the Universal Electronic Inc.
 * license agreement under which it was obtained.
 * Redistribution, publication, or distribution in any form is
 * not permitted without a separate license.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDER(S) "AS IS"
 * AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT
 * LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND
 * FITNESS FOR A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT
 * SHALL THE COPYRIGHT OWNER(S) BE LIABLE FOR ANY DIRECT,
 * INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL
 * DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
 * SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS;
 * OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF
 * LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF
 * THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY
 * OF SUCH DAMAGE.
 */

#ifndef _qsp_control_h
#define _qsp_control_h

#include "uei_types.h"
#include "uei_ir_interface_types.h"

#ifdef __cplusplus
extern "C"
{
#endif

/* block call function  */

/**
 * @defgroup SetupandInitialization Setup and Initialization
 * @brief This moduleidentifies the functions that specify the type of activity which 
 * is to be sent to a device. 
 * @{
 */

/**
 * @brief        Starts a QuickSet ControlPlus and initializes the local
 *               database. Must be called before any other QuickSet functions.
 * @param config name of the configuration file.
 * 
 * @ingroup      SetupandInitialization
 * @return       ueic_success if QuickSet ControlPlus starts properly, or
 *               QSP_result_to_string for actual status code 
 */
LIBQSP_API
UEI_result_t QSP_start( UEI_name_t config );

/**
 * @brief        Stops the QuickSet ControlPlus session and frees all the
 *               resources used in the session.
 *              
 * @ingroup      SetupandInitialization
 * @return       ueic_success if stops properly; if ueic_general_error
 *               use #QSP_result_to_string to get the actual
 *               error number.
 */
LIBQSP_API
UEI_result_t QSP_stop( void );


/**
 * @brief       Reset the current account, with the currnet 
 *              configuration file, to the original state. It
 *              can only be called after QSP_start.
 * @ingroup     SetupandInitialization
 * @since       3.0
 * @return      Result code. If successful, the current seesion 
 *              is ended.
 */
LIBQSP_API
UEI_result_t QSP_reset( void );

/**
 * @brief       Sets the event callback function. 
 *              Followings are callbacks messages descriptons
 *  
 * Callbacks messages descriptions:
 *  
 * <key input="xxx"/> 
 *  description : key events intended for the host app
 *  paramter: UEI Function ID
 *  
 * <key host_port="x" active_src="x.x.x.x\"> 
 *  description : prompt the host to switch port.
 *  paramter: port numberand current active source
 *  
 * <config changed="1" source="xxxx"/> 
 *  description: Device/Activity changed.
 *  parameters : update source
 * "user_add"     from manual add device APIs 
 * "user_remove"  from remove device APIs 
 * "auto_discover"from asynchronous discover APIs 
 * "auto_lookup"  from synchronous discover APIs 
 * "init_update"  from Quickset initialization 
 *  
 *  
 * @param        fn the callback function. 
 * 
 * @ingroup      SetupandInitialization
 * @return       ueic_success sent if successful; if ueic_general_error
 *               use #QSP_result_to_string to get the actual
 *               error number.
 */
LIBQSP_API
UEI_result_t    QSP_set_host_callback_function( UEI_send_host_data_func_t fn );

/**
 * @brief       Sets the event callback function and associates it with the
 *              provided name. See QSP_set_host_callback_function for more info.
 *  
 * @param        name the name for the callback function.

 * @param        fn the callback function.
 * 
 * @ingroup      SetupandInitialization
 * @return       ueic_success sent if successful; if ueic_general_error
 *               use #QSP_result_to_string to get the actual
 *               error number.
 */
LIBQSP_API
UEI_result_t    QSP_set_host_callback_function_with_name( const char *name, UEI_send_host_data_func_t fn );

/**
 * @brief        Sets the call back for log.
 * @param        fn the callback function for logging.
 * 
 * @ingroup      SetupandInitialization
 * @return       ueic_success sent if successful; if ueic_general_error
 *               use #QSP_result_to_string to get the actual
 *               error number.
 */
LIBQSP_API
UEI_result_t    QSP_set_host_log_function( UEI_send_host_log_func_t fn );

/**
 * @brief        Sets the call back for log  and associates it with the
 *               provided name. See QSP_set_host_log_function for more info.
 *  
 * @param        name the name for the callback function.
 * @param        fn the callback function for logging.
 * 
 * @ingroup      SetupandInitialization
 * @return       ueic_success sent if successful; if ueic_general_error
 *               use #QSP_result_to_string to get the actual
 *               error number.
 */
LIBQSP_API
UEI_result_t    QSP_set_host_log_function_with_name( const char *name, UEI_send_host_log_func_t fn );


/**
 * @brief        Sets the log level for log.
 * @param        verbosity level.
 * 
 * @ingroup      SetupandInitialization 
 * @return       ueic_success 
 */
LIBQSP_API
UEI_result_t    QSP_set_log_level( UEI_log_level_t  log_level );

/**
 * @brief        Sets the callback for http post.
 * @param        http_callback the callback function for http 
 *                             post.
 * 
 * @ingroup      SetupandInitialization
 * @return       ueic_success sent if successful; else use 
 *               #QSP_result_to_string to get the actual error
 *               number.
 */
LIBQSP_API
UEI_result_t    QSP_set_host_http_post_function( UEI_http_post_callback_t http_callback );


/**
 * @brief        Used by the callback for cancel http post.
 *  
 * @ingroup      SetupandInitialization
 * @return       UEI_ture if need to cancel the current http 
 *               post
 */
LIBQSP_API
UEI_bool_t      QSP_online_need_to_cancel( void );

/**
 * @brief         Used by the callback for config file read write operation.
 * @param      config_rdwr_callback  the callback function for config I/O
 *
 * @ingroup     SetupandInitialization
 * @return       ueic_success on setting callback function
 */
LIBQSP_API
UEI_result_t  QSP_set_config_io_function( UEI_config_rdwr_callback_t config_rdwr_callback );



/**
 * @brief       Return the path name of the default 
 *              configuration file, set from the QSP_start.
 * @ingroup     SetupandInitialization 
 * @return  UEI_name_t Name of configuration file.
 */
LIBQSP_API
UEI_name_t      QSP_get_conf_file( void );


/**
 * @brief       Return the name of the UEI_result_t code
 * @ingroup     SetupandInitialization 
 * @return      UEI_name_t Name of UEI_result_t code.
 */
LIBQSP_API
UEI_name_t      QSP_result_to_string( UEI_result_t result );

/**
 * @brief       Set the learn pattern data format.
 *
 * @param       padding_flag: currently supports 
 *                           UEI_learn_format_pad_none
 *                           UEI_learn_format_pad_8
 *
 *
 * @ingroup     Setup
 * @since       3.3
 * @return      Result code.
 * */
LIBQSP_API
UEI_learn_format_pad_t  QSP_learn_format_padding_set( UEI_learn_format_pad_t padding_flag );


/** @} */ /* end of SetupInitialization*/


/**
 * @brief       Send an activity command.
 *
 * @param command   intended activity level command
 *
 * @param press_flag key press flag, down, repeat, or up. 
 * 
 * @param remote_type   remote product type id.
 * 
 * @param remote_id     remote ids.
 *  
 * @ingroup     ActivityEngine
 * @return      ueic_success if successful, or check 
 *              #QSP_result_to_string for actual
 *              error code.
 */
LIBQSP_API
UEI_result_t QSP_send_command(  UEI_func_id_t           command,
                               UEI_user_key_flag_t     press_flag,
                               UEI_u16                 remote_type,
                               UEI_u16                 remote_id  );



/**
 * @brief        Pass a series of user input (macro) to QuickSet ControlPlus.
 *
 * @param macro  macro to be sent.
 *
 * @param macro_size length of the macro.
 *
 * @param remote_type   remote product type id.
 * 
 * @param remote_id     remote ids.
 *
 * @ingroup     ActivityEngine
 * @return       ueic_success sent successful, if ueic_general_error
 *               use #QSP_result_to_string to get the actual
 *               error number.
 */
LIBQSP_API
UEI_result_t  QSP_send_macro( UEI_func_id_t *macro,
                              UEI_size_t       macro_size,
                              UEI_u16          remote_type,
                              UEI_u16          remote_id  );


/**
 * @brief       Send a device command.
 *
 * @param dev_index intended device
 *
 * @param cmd   device command
 * 
 * @param transport_type control method for cmd, IR, CEC, or IP; 
 *              NA should be used for commands
 *              that do not have a type.
 *  
 * @param press_flag key press flag, down, repeat, or up. 
 *  
 * @param remote_type   remote product type id.
 * 
 * @param remote_id     remote ids.
 *  
 * @ingroup     ActivityEngine
 * @return      Returns ueic_success or check #QSP_result_to_string for actual error code.
 */
LIBQSP_API
UEI_result_t QSP_send_device_command( UEI_device_idx_t      dev_index,
                                      UEI_func_id_t         cmd,
                                      UEI_preferred_ctrl_t  control_type,
                                      UEI_user_key_flag_t   press_flag,
                                      UEI_u16               remote_type,
                                      UEI_u16               remote_id    );


/**
 * @brief       Send an IR command with specified blast mode
 *
 * @param codeset     IR codeset
 *
 * @param ir_command  IR command 
 *  
 * @param blast_mode: UEI_blast_mode_continue starts a continue 
 *                   mode blasting, need to continuously call
 *                   the API to keep continues blasting. Or
 *                   blasting shall be timed out.
 *  
 *                   call the same API with UEI_blast_mode_stop
 *                   to stop the continuous mode.
 *                   UEI_blast_mode_macro starts a 3 frame
 *                   blast.
 *                   UEI_blast_mode_single blasts a timed 26 mS
 *                   blast.
 *                   UEI_blast_mode_stop stops any existing IR
 *                   blasting.
 *  
 * @param remote_type   remote product type id.
 * 
 * @param remote_id     remote ids.
 * 
 * @ingroup     ActivityEngine
 * @return      Returns ueic_success or check #QSP_result_to_string for actual error code.
 */
LIBQSP_API
UEI_result_t QSP_send_direct_ir_command( UEI_name_t            codeset,
                                         UEI_func_id_t         ir_command,
                                         UEI_blast_mode_t      blast_mode,
                                         UEI_u16               remote_type,
                                         UEI_u16               remote_id   );


/**
 * @brief       Send an IR command, 3-frame mode only 
 *
 * @param codeset     IR codeset
 *
 * @param ir_command  IR command 
 *  
 * @param press_flag key press flag, down, repeat, or up. 
 *  
 * @param remote_type   remote product type id.
 * 
 * @param remote_id     remote ids.
 * 
 * @ingroup     ActivityEngine
 * @return      Returns ueic_success or check #QSP_result_to_string for actual error code.
 */
LIBQSP_API
UEI_result_t QSP_send_raw_ir_command( UEI_name_t            codeset,
                                      UEI_func_id_t         ir_command,
                                      UEI_user_key_flag_t   press_flag,
                                      UEI_u16               remote_type,
                                      UEI_u16               remote_id   );



/**
 * @brief   Get current activity.
 *
 * @param   sys_config system configuration data block
 *  
 * @ingroup ActivityEngine 
 * @return  An activity id.
 */
LIBQSP_API
UEI_u8          QSP_get_current_activity( UEI_sys_config_vt  sys_config );

/**
 * @brief       Tune to an activity
 *
 * @param activity_id A activity to switch to
 *
 * @param remote_type   remote product type id.
 *
 * @param remote_id     remote ids.
 *
 * @ingroup ActivityEngine 
 * @return      ueic_success or other status code. Use #QSP_result_to_string to get the actual
 *               error number.
 */
LIBQSP_API
UEI_result_t    QSP_goto_activity( UEI_u8           activity_id,
                                   UEI_u16          remote_type,
                                   UEI_u16          remote_id );

/**
 * @brief       Get a list of activities in QuickSet ControlPlus.
 * @param   sys_config system configuration data block
 *
 * @param activity_id_list_size input, the buffer size of the parameter out_activity_id_list. Must be 16 or larger.
 *
 * @param out_activity_id_list output, buffer to hold available activity IDs
 *
 * @param out_activity_id_list_count output, valid activity IDs in out_activity_id_list
 *
 * @ingroup ActivityEngine 
 * @return      ueic_success or other status code. Use #QSP_result_to_string to get the actual
 *               error number.
 */
LIBQSP_API
UEI_result_t QSP_get_available_activities( UEI_sys_config_vt    sys_config,
                                           UEI_size_t           activity_id_list_size,
                                           UEI_u8 *out_activity_id_list,
                                           UEI_size_t *out_activity_id_list_count );

/**
 * @brief       Get a list of devices in an activity given the 
 *              activity id.
 * @param   in_sys_config system configuration data block
 *  
 * @param   in_activity_id ID of the activity from which to 
 *                         retrieve the devices.
 *  
 * @param in_dev_id_list_size input, size of the parameter 
 *                            out_dev_id_list array. Must
 *                            be 20 or larger.
 *
 * @param out_dev_id_list output, array to hold available 
 *                        device IDs
 *
 * @param out_dev_id_list_count output, valid devices count in 
 *                              out_dev_id_list
 *
 * @ingroup ActivityEngine 
 * @return      ueic_success or other status code. Use 
 *               #QSP_result_to_string to get the actual
 *               error number.
 */
LIBQSP_API
UEI_result_t QSP_get_devices_from_activity( UEI_sys_config_vt    in_sys_config,
                                            UEI_u8               in_activity_id,
                                            UEI_size_t           in_dev_id_list_size,
                                            UEI_device_idx_t *out_dev_id_list,
                                            UEI_size_t *out_dev_id_list_count );

/**
 * @brief       Get a list of all activities in QuickSet ControlPlus.
 * @param   sys_config system configuration data block
 *
 * @param activity_id_list_size input, the buffer size of the parameter out_activity_id_list. Must be 16 or larger.
 *
 * @param out_activity_id_list output, buffer to hold available activity IDs
 *
 * @param out_activity_id_list_count output, valid activity IDs in out_activity_id_list
 *
 * @ingroup ActivityEngine 
 * @return      ueic_success or other status code. Use #QSP_result_to_string to get the actual
 *               error number.
 */
LIBQSP_API
UEI_result_t QSP_get_all_activities( UEI_sys_config_vt    sys_config,
                                     UEI_size_t           activity_id_list_size,
                                     UEI_u8 *out_activity_id_list,
                                     UEI_size_t *out_activity_id_list_count );
/**
 * @brief       Get the name of an activity.
 * @param   sys_config system configuration data block
 *
 * @param   activity_id input, id of an activity 
 *
 * @ingroup ActivityEngine 
 * @return      ASCII string of activity name.     
 */
LIBQSP_API
UEI_name_t QSP_get_activity_name(   UEI_sys_config_vt   sys_config,
                                  UEI_u8              activity_id );

/**
 * @brief       Get a list of available commands for a activity (src device keys + vol + power + audio mode)
 * @param   sys_config system configuration data block
 *
 * @param activity_id activity id
 *
 * @param activity_cmd_list_size input, inform the API the maximum size of the out_activity_cmd_list, 256 or larger
 *
 * @param out_activity_cmd_list output, commands available for the activity
 *
 * @param out_activity_cmd_list_count output, total commands in out_activity_cmd_list 
 *  
 * @param trust_type input , can be set to either UEI_trust_rule
 *                   or UEI_trust_extended. Use UEI_trust_rule
 *                   for functions listed in the rule data. Use
 *                   UEI_trust_extended for fetching all
 *                   possible funcitons for the activity.
 *                
 *
 * @ingroup ActivityEngine 
 * @since       3.1 
 * @return      ueic_success or other status code. Use #QSP_result_to_string to get the actual
 *               error number.
 */

LIBQSP_API
UEI_result_t QSP_get_activity_available_commands( UEI_sys_config_vt         sys_config,
                                                  UEI_u8                    activity_id,
                                                  UEI_size_t                activity_cmd_list_size,
                                                  UEI_func_id_t *out_activity_cmd_list,
                                                  UEI_size_t *out_activity_cmd_list_count,
                                                  UEI_trust_t               trust_type );

/**
 * @brief       Get the physical address for the source device in a activity
 *
 * @param 		sys_config		system configuration data block
 * @param 		activity_id     A activity to get physical address for
 * @ingroup     ActivityEngine
 * @return      Returns physical address in "x.x.x.x" format if found or NULL
 */
LIBQSP_API
UEI_name_t      QSP_get_activity_phy_address( UEI_sys_config_vt  sys_config, UEI_u8 activity_id );


/**
 * @brief Get the activity macro keymap data.
 * @param   sys_config system configuration data block
 *
 * @param   activity_id input, id of an activity 
 *  
 * @param   ppKeyMap output activity IR key maps and Macros. Do 
 *                   not free this memroy; and use it within the
 *                   life span of the sys_config parameter.
 *  
 * @ingroup ActivityEngine 
 * @return      readonly UEI_key_map_t*    
 */
LIBQSP_API
UEI_result_t QSP_get_activity_macro_kmap_data(UEI_sys_config_vt sys_config,
                                              UEI_u8 activity_id, const UEI_key_map_t ** ppKeyMap );



/**
 * @defgroup AutoLookupAsync Auto-Lookup (Asynchronous)
 * @ingroup DiscoveryEngine
 * @brief This module identifies the functions that are used to 
 * discover devices through EDID, CEC, InfoFrame and IP. 
 * QuickSet requires that the caller obtain a session ID and 
 * pass it to the QuickSet API's. Requires the host app to 
 * register for a callback function for events. See 
 * QSP_set_host_callback_function for callback message 
 * descriptions. 
 *  
 *  
 * @{ 
 */


/**
 * @brief       Get a list of device in QuickSet ControlPlus
 * @param   sys_config system configuration data block
 *
 * @param dev_id_list_size input, inform the API the out_dev_id_list size, 16 or larger
 *
 * @param out_dev_id_list output, device ID buffer
 *
 * @param out_dev_id_list_count output, total device id in out_dev_id_list
 *
 * @ingroup DiscoveryEngine 
 * @return      ueic_success or other status code. Use #QSP_result_to_string to get the actual
 *               error number.
 */
LIBQSP_API
UEI_result_t    QSP_get_available_devices(  UEI_sys_config_vt   sys_config,
                                           UEI_size_t          dev_id_list_size,
                                           UEI_device_idx_t *out_dev_id_list,
                                           UEI_size_t       *out_dev_id_list_count );

/* asynchronous calls */
/**
 * @brief       Pass the edid block to QuickSet ControlPlus.
 *
 * @param edid  pointer to an edid block
 *
 * @param length length of the edid block
 *
 * @ingroup      AutoLookupAsync
 * @return      ueic_success or other status code if any errors. Use #QSP_result_to_string to get the actual
 *               error number.
 */
LIBQSP_API
UEI_result_t    QSP_set_edid( const UEI_u8 *edid, UEI_size_t length );

/* asynchronous calls */
/**
 * @brief       Pass the infoframe raw data to QuickSet ControlPlus
 *
 * @param data  pointer to an infoframe raw data
 *
 * @param length length of the raw data
 *
 * @param hdmi_port hdmi port number, 1 to 8
 *
 * @ingroup      AutoLookupAsync 
 * @return      ueic_success or other status code if any errors. Use #QSP_result_to_string to get the actual
 *               error number.
 */
LIBQSP_API
UEI_result_t    QSP_set_infoframe( const UEI_u8 *data, UEI_size_t length, UEI_u8 hdmi_port );

/**
 * @brief       Pass IP discovery data to QuickSet ControlPlus
 *
 * @param upnp_xml pointer to IP discovery xml buffer
 *
 * @ingroup      AutoLookupAsync
 * @return      ueic_success or other status code. Use #QSP_result_to_string to get the actual
 *               error number.
 */
LIBQSP_API
UEI_result_t   QSP_set_ip_data( UEI_name_t upnp_xml );

/**
 * @brief       Verify if an auto discover data from EDID or 
 *              Infoframe has been used by one of the current
 *              deives.
 *
 * @param in_signature_type auto discover data type, can be 
 *                          UEI_sig_type_edid,
 *                          UEI_sig_type_infoframe, 
 *                          UEI_sig_type_cec
 *  
 * @param in_discovered_data the auto discover data, in binary 
 *                           form.
 *  
 * @param in_data_length the byte size of the auto discover data
 *  
 * @param in_hdmi_port the port for the auto discover data, if 
 *                     applicable
 *  
 * @param in_cec_logic_addr if type is UEI_sig_type_cec, it is 
 *                          the logic address for the cec
 *                          signature
 *  
 * @param in_cec_vendor_id if type is UEI_sig_type_cec, it is 
 *                         the vendor id for the cec signature
 * @param out_matched_device output of the found device id. -1 
 *                           if not found
 *  
 * @ingroup      autoDiscover 
 *  
 * @return      ueic_success or other status code. Use #QSP_result_to_string to get the actual
 *               error name.
 */
LIBQSP_API
UEI_result_t   QSP_check_device_signature( UEI_signature_type_t in_signature_type,
                                           const UEI_u8       *in_discovered_data,
                                           UEI_size_t           in_data_length,
                                           UEI_u8               in_hdmi_port,
                                           UEI_u8               in_cec_logic_addr,
                                           UEI_u32              in_cec_vendor_id,
                                           UEI_device_idx_t   *out_matched_device );

/**
 * @brief       Remove a specific device in QuickSet ControlPlus
 *
 * @param dev_index Device id 
 *
 * @ingroup      DiscoveryEngine 
 * @return      ueic_success or other status code. Use #QSP_result_to_string to get the actual
 *               error number.
 */
LIBQSP_API
UEI_result_t   QSP_remove_device( UEI_device_idx_t dev_index );


/**
 * @brief       Remove a specific device in QuickSet ControlPlus
 *
 * @param source_only: If true, only removes source devices, not 
 *                   TV or Audio device.
 *
 * @ingroup      DiscoveryEngine 
 * @return      ueic_success or other status code.
 */
LIBQSP_API
UEI_result_t   QSP_remove_all_devices( UEI_bool_t source_only );

/**
 * @brief   Try to set system audio to TV or AVR
 *
 * @param mode audio mode to set to, 0 TV, 1 AVR,
 *
 * @param remote_type   remote product type id.
 *
 * @param remote_id     remote ids.
 *
 * @ingroup      DiscoveryEngine 
 * @return ueic_success or other status code. Use #QSP_result_to_string to get the actual
 *               error number.
 */
LIBQSP_API
UEI_result_t   QSP_set_audio_mode( UEI_set_audio_mode_t  mode,
                                   UEI_u16               remote_type,
                                   UEI_u16               remote_id );

/**
 * @brief       Get current activity in QuickSet ControlPlus.
 *
 * @return      Acitivity ID of current activity.
 */

/**
 * @brief   Get system configuration for access functions.
 *
 * @ingroup      DiscoveryEngine 
 * @return  A data block for access functions; must be freed with
 *          #QSP_free_sys_config() when it's done.
 */
LIBQSP_API
UEI_sys_config_vt  QSP_get_sys_config( void );

/**
 * @brief   Release resource in a system configuration data block.
 *
 * @param  sys_config a pointer to a system configuration data block.
 *
 * @ingroup      DiscoveryEngine 
 * @return  ueic_success or other status code. Use #QSP_result_to_string to get the actual
 *               error number.
 */
LIBQSP_API
UEI_result_t    QSP_free_sys_config( UEI_sys_config_vt sys_config );


/**
 * @brief       Test a device to see if it's a host device
 * @param   sys_config system configuration data block
 *
 * @param   dev_index Device index
 *
 * @ingroup DiscoveryEngine
 * @return  UEI_true if the index is a host device, else UEI_false.
 *
 */
LIBQSP_API
UEI_bool_t      QSP_device_is_host( UEI_sys_config_vt    sys_config,
                                    UEI_device_idx_t     dev_index );
/**
 * @brief       Get a list of missing device in QuickSet ControlPlus
 * @param   sys_config system configuration data block
 *
 * @param dev_id_list_size input, inform the API the out_dev_id_list size, 16 or larger
 *
 * @param out_dev_id_list output, device ID buffer
 *
 * @param out_dev_id_list_count output, total device id in out_dev_id_list
 *
 * @ingroup DiscoveryEngine 
 * @return      ueic_success or other status code. Use #QSP_result_to_string to get the actual
 *               error number.
 */
LIBQSP_API
UEI_result_t    QSP_get_missing_devices( UEI_sys_config_vt     sys_config,
                                         int                   dev_id_list_size,
                                         UEI_device_idx_t *out_dev_id_list,
                                         int *out_dev_id_list_count );

/**
 * @brief       Get a list of all device in QuickSet ControlPlus
 * @param   sys_config system configuration data block
 *
 * @param dev_id_list_size input, inform the API the out_dev_id_list size, 16 or larger
 *
 * @param out_dev_id_list output, device ID buffer
 *
 * @param out_dev_id_list_count output, total device id in out_dev_id_list
 *
 * @ingroup DiscoveryEngine 
 * @return      ueic_success or other status code. Use #QSP_result_to_string to get the actual
 *               error number.
 */
LIBQSP_API
UEI_result_t QSP_get_supported_devices( UEI_sys_config_vt       sys_config,
                                        int                   dev_id_list_size,
                                        UEI_device_idx_t *out_dev_id_list,
                                        int *out_dev_id_list_count );
/**
 * @brief       Get a list of available commands for a device.
 * @param   sys_config system configuration data block
 *
 * @param dev_index Device id
 *
 * @param dev_cmd_list_size input, informs the API the maximum size of out_dev_cmd_list, 256 or larger
 *
 * @param out_dev_cmd_list output, commands available for the device
 *
 * @param out_dev_cmd_list_count output, total commands in out_dev_cmd_list 
 *  
 * @param trust_type input , can be set to either UEI_trust_rule
 *                   or UEI_trust_extended. Use UEI_trust_rule
 *                   for functions listed in the rule data. Use
 *                   UEI_trust_extended for fetching all
 *                   possible funcitons for the device.
  
 *
 * @ingroup DiscoveryEngine 
 * @return      ueic_success or other status code. Use #QSP_result_to_string to get the actual
 *               error number.
 */
LIBQSP_API
UEI_result_t    QSP_get_device_available_commands( UEI_sys_config_vt   sys_config,
                                                   UEI_device_idx_t    dev_index,
                                                   UEI_size_t          dev_cmd_list_size,
                                                   UEI_func_id_t *out_dev_cmd_list,
                                                   UEI_size_t    *out_dev_cmd_list_count,
                                                   UEI_trust_t         trust_type );

/**
 * @brief       If device has rule, returns rule ID and type
 * @param   sys_config system configuration data block
 *
 * @param dev_index Device id
 *
 * @param dev_cmd_list_size input, informs the API the maximum size of out_dev_cmd_list, 256 or larger
 *
 * @param out_ard output, rule ID number
 *
 * @param out_ard_type output, if return successful, rule type 
 *                     can be one of the following values
 *                     UEI_rule_type_device,
 *                     UEI_rule_type_brand, UEI_rule_type_model
 *
 * @ingroup DiscoveryEngine 
 * @return      ueic_success or other status code. Use #QSP_result_to_string to get the actual
 *               error number.
 */
LIBQSP_API
UEI_result_t    QSP_get_device_rule_info(     UEI_sys_config_vt  sys_config,
                                          UEI_device_idx_t   dev_id,
                                          UEI_u32        *out_ard,
                                          UEI_rule_type_t *out_ard_type );


/**
 * @brief       Get a list of available inputs for a device.
 * @param   sys_config system configuration data block
 *
 * @param dev_index Device id
 *
 * @param dev_input_list_size input, informs the API the maximum size of out_dev_input_list, 256 or larger
 *
 * @param out_dev_input_list output, inputs available for the device
 *
 * @param out_dev_input_list_count output, total commands in out_dev_input_list 
 *  
 * @param trust_type input , can be set to either UEI_trust_rule
 *                   or UEI_trust_extended. Use UEI_trust_rule
 *                   for functions listed in the rule data. Use
 *                   UEI_trust_extended for fetching all
 *                   possible funcitons for the device.
 *
 * @ingroup DiscoveryEngine 
 * @since       3.1 
 * @return      ueic_success or other status code. Use #QSP_result_to_string to get the actual
 *               error number.
 */
LIBQSP_API
UEI_result_t    QSP_get_device_available_inputs( UEI_sys_config_vt   sys_config,
                                                 UEI_device_idx_t    dev_index,
                                                 UEI_size_t          dev_input_list_size,
                                                 UEI_func_id_t *out_dev_input_list,
                                                 UEI_size_t    *out_dev_input_list_count,
                                                 UEI_trust_t         trust_type );

/**
 * @brief       Get device input label.
 * @param   sys_config system configuration data block
 *
 * @param dev_index input, id of the intended device
 *
 * @param input input, input on the intended device
 *
 * @ingroup DiscoveryEngine
 * @return      String of input label
 */
LIBQSP_API
UEI_name_t      QSP_get_device_input_label( UEI_sys_config_vt   sys_config,
                                            UEI_device_idx_t    dev_index,
                                            UEI_func_id_t       input );

/**
 * @brief       Get a list of activity types for a device.
 * @param   sys_config system configuration data block
 *
 * @param dev_index Device index 
 *
 * @param types_size input, informs the API the maximum size of types, 16 or larger
 *
 * @param types output, activity types of the device 
 *
 * @param type_count output, total activity types in types 
 *
 * @ingroup DiscoveryEngine 
 * @since       3.1 
 * @return      ueic_success or other status code. Use #QSP_result_to_string to get the actual
 *               error number.
 */
LIBQSP_API
UEI_result_t    QSP_get_device_activity_types( UEI_sys_config_vt         sys_config,
                                               UEI_device_idx_t          dev_index,
                                               const int                 types_size,
                                               UEI_device_activity_t *types,
                                               int *type_count );


/**
 * @brief       return string name of a UEI_device_activity_t
 * @param UEI_device_activity_t    act_type, an activity type 
 *                                 
 *
 * @ingroup DiscoveryEngine 
 * @return      ASCII string of an activity type name 
 */
LIBQSP_API
UEI_name_t      QSP_activity_type_to_str_name( UEI_device_activity_t    act_type );

/**
 * @brief       Get device codeset.
 * @param   sys_config system configuration data block
 *
 * @param dev_index input, id of the intended device
 *
 * @ingroup DiscoveryEngine 
 * @return      ASCII string codeset name 
 */
LIBQSP_API
UEI_name_t      QSP_get_device_codeset( UEI_sys_config_vt sys_config, UEI_device_idx_t dev_index );


/**
 * @brief       Get device discrete codeset
 * @param   sys_config system configuration data block
 *
 * @param dev_index input, id of the intended device
 *
 * @ingroup DiscoveryEngine OSM
 * @return      ASCII string discrete codeset name 
 */

LIBQSP_API
UEI_name_t      QSP_get_device_discrete_codeset( UEI_sys_config_vt sys_config, UEI_device_idx_t dev_index );


/**
 * @brief       Get device type name, such as TV, Audio, STB
 * @param   sys_config system configuration data block
 *
 * @param dev_index input, id of the intended device
 *
 * @ingroup DiscoveryEngine 
 * @return      ASCII string of brand name 
 */
LIBQSP_API
UEI_name_t      QSP_get_device_type( UEI_sys_config_vt sys_config, UEI_device_idx_t dev_index );

/**
 * @brief       Get device brand.
 * @param   sys_config system configuration data block
 *
 * @param dev_index input, id of the intended device
 *
 * @ingroup DiscoveryEngine 
 * @return      ASCII string of brand name 
 */
LIBQSP_API
UEI_name_t      QSP_get_device_brand( UEI_sys_config_vt sys_config, UEI_device_idx_t dev_index );

/**
 * @brief       Get device model.
 * @param   sys_config system configuration data block
 *
 * @param dev_index input, id of the intended device
 *
 * @ingroup DiscoveryEngine 
 * @return      ASCII string of model name
 */
LIBQSP_API
UEI_name_t      QSP_get_device_model( UEI_sys_config_vt  sys_config, UEI_device_idx_t dev_index );


/**
 * @brief       Get device IP address
 * @param   sys_config system configuration data block
 *
 * @param dev_index input, id of the intended device
 *
 * @ingroup DiscoveryEngine 
 * @return      ASCII string of IP address, in dot format
 */
LIBQSP_API
UEI_name_t      QSP_get_device_ip_address( UEI_sys_config_vt  sys_config, UEI_device_idx_t dev_index );

/**
 * @brief       Get device cec physical address.
 * @param   sys_config system configuration data block
 *
 * @param dev_index input, id of the intended device
 *
 * @ingroup DiscoveryEngine 
 * @return      pointer to a const character array, or NULL
 */
LIBQSP_API
UEI_name_t      QSP_get_device_phy_address( UEI_sys_config_vt    sys_config, UEI_device_idx_t dev_index );


/**
 * @brief       Get device added method .
 * @param   sys_config system configuration data block
 *
 * @param dev_index input, id of the intended device 
 *  
 * @param method  output, method of add
 *
 * @ingroup DiscoveryEngine 
 * @return      status of the call
 */
LIBQSP_API
UEI_result_t    QSP_get_device_added_method( UEI_sys_config_vt  sys_config,
                                             UEI_device_idx_t   dev_id,
                                             UEI_dev_add_method_t *method  );

/**
 * @brief       Get a list of key_label for device in 
 *              QuickSet ControlPlus
 *
 * @param sys_config system config data block
 * 
 * @param dev_index input id of the intended device
 *
 * @param out_key_list output, array of b_key list
 *
 * @param out_key_label_list output, array of key label list
 *
 * @param out_key_label_list_count output, total key labels in 
 *                                 key label list
 *
 * @ingroup DiscoveryEngine 
 * @return      ueic_success or other status code.
 */
LIBQSP_API
UEI_result_t    QSP_get_device_key_label(  UEI_sys_config_vt    sys_config,
                                          UEI_device_idx_t     dev_index,
                                          UEI_func_id_t  **out_key_list,
                                          char           ***out_key_label_list,
                                          UEI_index_t    *out_key_label_list_count );

/**
 * @brief       Set the host system network information such as 
 *              interfaces, ip address, etc. to configuration.
 *
 * @param net_info input, network information.
 *
 * @ingroup DiscoveryEngine 
 * @return      ueic_success or other status code.
 */
LIBQSP_API
UEI_result_t QSP_set_host_network_info( UEI_name_t net_info );

/**
 * @brief       Set the host system information such as OS, 
 *              tool chain, etc., to configuration.
 *
 * @param host_info input, host information.
 *
 * @ingroup DiscoveryEngine 
 * @return      ueic_success or other status code.
 */
LIBQSP_API
UEI_result_t QSP_set_host_system_info( UEI_name_t host_info );

/** @} */ /* end of  AutoLookupAsync */


/**
 * @defgroup ConfigurationManagement Configuration Management
 * @brief This module identifies the functions used to manage the configuration xml file. These include APIs to 
 * get various elements of the xml such as activities, devices, and as well as adding and updating various device 
 * and activity level parameters.
 * @{
 */


/**
 * @brief       Stores downloaded codeset data into a list. It 
 *              is saved persistently on local file system as a
 *              part of configuration data.
 * @param       in_cs_name    Name of the codeset to be saved.
 * @param       in_blaster_id Blaster for which the codeset 
 *                            binary works.
 * @param       in_bin        Codeset binary data to be saved. 
 * @param       in_bin_size   Size of the codeset binary data. 
 * @ingroup     ConfigurationManagement 
 * @since       3.0
 * @return      Result code.
 */
LIBQSP_API
UEI_result_t    QSP_store_downloaded_codeset( UEI_name_t in_cs_name,
                                              UEI_name_t in_blaster_id,
                                              UEI_name_t in_bin,
                                              UEI_u32 in_bin_size );

/**
 * @brief       Retrieve downloaded codeset data that matches 
 *              the given codeset name and blaster id.
 * @param       in_cs_name    Name of the codeset to be 
 *                            retrieved.
 * @param       in_blaster_id Blaster for which the codeset 
 *                            binary works.
 * @param       out_bin       Pointer to buffer to hold the 
 *                            codeset data binary. SDK allocates
 *                            the memory and caller should free
 *                            this buffer.
 * @param       out_bin_size  Pointer to hold the buffer size. 
 * @ingroup     ConfigurationManagement 
 * @since       3.0
 * @return      Result code.
 */
LIBQSP_API
UEI_result_t  QSP_retrieve_downloaded_codeset( UEI_name_t in_cs_name,
                                               UEI_name_t in_blaster_id,
                                               char **out_bin,
                                               UEI_index_t  *out_bin_size );

/**
 * @brief       Remove codeset from the stored list that matches
 *              the given codeset name, and blaster id.
 * @param       in_cs_name    Name of the codeset to be 
 *                            removed.
 * @param       in_blaster_id Blaster for which the codeset 
 *                            binary works.
 * @ingroup     ConfigurationManagement 
 * @since       3.0
 * @return      Result code.
 */
LIBQSP_API
UEI_result_t    QSP_remove_downloaded_codeset( UEI_name_t in_cs_name,
                                               UEI_name_t in_blaster_id );

/**
 * @brief       Stores user specific data. It is saved 
 *              persistently on local file system as a
 *              part of configuration data.This method replaces
 *              the old data saved.
 * @param       in_data       User data to be saved. 
 * @param       in_data_size   Size of the user data. 
 * @ingroup     ConfigurationManagement 
 * @since       3.0
 * @return      Result code.
 */
LIBQSP_API
UEI_result_t    QSP_store_user_runtime_data( UEI_name_t in_data, UEI_u32 in_data_size );

/**
 * @brief       Retrieve user data stored in the current 
 *              configuration.
 * @param       out_data       Pointer to buffer to hold the 
 *                            user data. SDK allocates
 *                            the memory and caller should free
 *                            this buffer.
 * @param       out_data_size  Pointer to hold the buffer size. 
 * @ingroup     ConfigurationManagement 
 * @since       3.0
 * @return      Result code.
 */
LIBQSP_API
UEI_result_t    QSP_retrieve_user_runtime_data( char **out_data, UEI_size_t *out_data_size );

/**
 * @brief       Removes user data stored in the current 
 *              configuration.
 * @ingroup     ConfigurationManagement 
 * @since       3.0
 * @return      Result code.
 */
LIBQSP_API
UEI_result_t    QSP_remove_user_runtime_data( void );

/** @} */ /* end of  ConfigurationManagement */


/**
 * @defgroup ConfigurationSharing Configuration Sharing Engine
 * @brief Routines to map configurations across devices.
 * @{
 */

/**
 * @brief       Sends the local configuration data to an online 
 *              server. If the configuration name already exists
 *              for the calling device, the data is updated.
 *              Successful only if valid quickset session is
 *              available.
 * @param       in_config_name. Name of configuration record. 
 *              The name needs to be valid. If a record needs to
 *              be updated, the name should match to the name of
 *              existing configuration record that needs
 *              updation.
 * @param       in_save_online. If in_save_online is set to 1, 
 *                            config record is created using the
 *                            given name and current config data
 *                            and stored on online server.
 * @ingroup     ConfigurationSharing
 * @since       3.0
 * @return      Result code.
 */
LIBQSP_API
UEI_result_t QSP_config_store_data( UEI_name_t in_config_name, UEI_index_t in_save_online );

/**
 * @brief       Removes the identified configuration record from
 *              online database. Successful only if valid
 *              QuickSet session is available.
 * @param       in_config_name Name of configuration record. 
 *              The name needs to be the valid name of one of
 *              the existing configuration records.
 * @ingroup     ConfigurationSharing
 * @since       3.0
 * @return      Result code.
 */
LIBQSP_API
UEI_result_t QSP_config_remove_data( UEI_name_t in_config_name );

/**
 * @brief       Returns a sharing id which is unique for each 
 *              device based on OEM ID and user ID of the
 *              device. This sharing id can be shared with other
 *              devices on the network to get configuration data
 *              of the sharing device. Successful only if a valid
 *              QuickSet session is available.
 * @param       out_sharing_id Pointer to hold returned sharing 
 *                             id memory.Caller needs to free
 *                             the memory after use.
 * @since       3.0
 * @return      Result code.
 */
LIBQSP_API
UEI_result_t QSP_config_get_my_sharing_id( char **out_sharing_id );

/**
 * @brief       Returns an xml configuration data associated with the given 
 *              sharing ID. Passing a NULL sharing ID returns
 *              the device's own xml data. Successful
 *              only if a valid QuickSet session is available.
 * @param       in_sharing_id Sharing ID. 
 * @ingroup     ConfigurationSharing
 * @since       3.0
 * @return      Result code.
 */
LIBQSP_API
UEI_result_t QSP_config_retrieve_data_by_sharing_id( UEI_name_t in_sharing_id );

/**
 * @brief       Returns number of downloaded configuration 
 *              records. 
 * @param       out_config_count configuration records count.
 * @since       3.0
 * @return      Result code.
 */
LIBQSP_API
UEI_result_t QSP_config_get_count( UEI_size_t *out_config_count );

/**
 * @brief       Returns the name of the selected configuration record. 
 * @param       in_config_index configuration record index. It should 
 *                             be a valid number between 0 and
 *                             total configuration records.
 * @param       out_config_name Name of the configuration record.
 * @since       3.0
 * @return      Result code.
 */
LIBQSP_API
UEI_result_t QSP_config_get_name_by_index( UEI_index_t in_config_index, UEI_name_t *out_config_name );

/**
 * @brief       Loads the selected configuration record data in the 
 *              current session. If configuration data is not
 *              available locally, it is downloaded from server.
 *              Successful only if valid QuickSet session is
 *              available.
 * @param       in_config_index configuration record index. It should 
 *                             be a number between 0 and
 *                             total configuration records.
 * @since       3.0
 * @return      Result code.
 */
LIBQSP_API
UEI_result_t    QSP_config_load_data_by_index( UEI_index_t in_config_index );

/**
 * @brief       Makes a call to online auto-discovery service. 
 *              Sends the locally discovered data to server.
 *              Successful only if valid QuickSet session is
 *              available.
 *  
 * @since       3.0
 * @return      Result code.
 */
LIBQSP_API
UEI_result_t    QSP_use_online_auto_discovery( void );

/** @} */ /* end of ConfigurationSharing */



/**
 * @defgroup WebServices_Access QuickSet Cloud Access
 * @brief This module identifies the functions with which to obtain access to QuickSet Cloud Services.
 * @{
 */


/**
 * @brief       Online database access requires a unique id to
 *              authenticate with the webservices. This API
 *              provides for a method to set the unique id for a
 *              session. This method needs to be called before
 *              the QSP_get_lookup_session method is invoked.
 *              \n
 *               QSP_set_online_unique_id(...)\n
 *               ...  \n
 *              QSP_get_lookup_session(...)  \n This id can also
 *              be set through configuration file by defining
 *              the variable "userid". Value set through this
 *              API takes precedence in case of being set both
 *              ways.
 * @param       in_unique_id Could be MAC address or any other 
 *              such ID's which can uniquely identify the
 *              device.
 * @since       3.0
 * @return      Result code.
 * */
LIBQSP_API
UEI_result_t QSP_set_online_unique_id( UEI_name_t in_unique_id );

/**
 * @brief      Online database access may requires an online 
 *             vector to authenticate with the web services. Use
 *             this API to set the online vector for a session.
 *             This method needs to be called before the
 *              QSP_get_lookup_session method is invoked.
 *              \n
 *               QSP_set_online_vector(...)\n
 *               ...  \n
 *              QSP_get_lookup_session(...)  \n
 *              
 * @param       online_vector a ascii string defined by UEI 
 *              for online access. if NULL, it forces SDK not to
 *              use online vector.
 *  
 * @since       3.3
 * @return      Result code.
 * */
LIBQSP_API
UEI_result_t QSP_set_online_vector( UEI_name_t  online_vector );

/**
 * @brief       Online database access requires a Remote DB OEM
 *              ID(mandatory) and/or an app ID (optional) to
 *              authenticate with the webservices. This API
 *              provides for a method to set the Remote DB OEM
 *              ID and/or an app ID for online database request.
 *              \n
 *              QSP_set_online_OEM_app_id(...)\n
 *              ...  \n QSP_get_lookup_session(...)  \n
 *              These IDs can also be set through configuration
 *              file by defining the variable "oemid" and
 *              "appid". Value set through this API takes
 *              precedence in case of being set both ways.
 * @param       in_session Session ID.
 * @param       in_oem_id Remote DB OEM ID.
 * @param       in_app_id App ID.
 * @since       3.7
 * @return      Result code.
 */
LIBQSP_API
UEI_result_t QSP_set_online_OEM_app_id( UEI_name_t in_oem_id, UEI_name_t in_app_id );

/** @} */ /* end of WebServices_Access */

/**
 * @defgroup DeviceControl Device Control
 * @ingroup ControlPlusEngine
 * @brief This module identifies the functions that provide Device Control.
 * @{
 */

/**
 * @brief       change device control method 
 *
 * @param 		dev_id      device index
 * @param 		ctrl_method , UEI_ctrl_cec, UEI_ctrl_ir , or  UEI_ctrl_ip   defined in uei_types.h
 * @param 		bval, UEI_true enabled or UEI_false disabled
 * @ingroup     DeviceControl
 * @return      Returns ueic_success or check #QSP_result_to_string for actual error code.
 */
LIBQSP_API
UEI_result_t    QSP_set_device_control( UEI_device_idx_t dev_id, UEI_preferred_ctrl_t ctrl_method, UEI_bool_t bval );


/**
 * @brief       set device codeset and key map 
 *
 * @param 	dev_id      device index
 * @param 	is_primary_codeset    UEI_true: primary codeset,
 *                                UEI_false: discrete codeset
 * @param 	cs_flags    always sets to 0
 * @param 	codeset     codeset name
 * @param 	keyBuf      buffer of key list of the codeset
 * @param 	key_count   key number in the buffer
 * @ingroup     DeviceSetting  mainly for Java app
 * @return      Returns ueic_success or check #QSP_result_to_string for actual error code.
 */

LIBQSP_API
UEI_result_t QSP_set_device_codeset_keymap(UEI_device_idx_t dev_id, 
                                           UEI_bool_t       is_primary_codeset,
                                           UEI_u32          cs_flags,
                                           UEI_name_t codeset,
                                           const UEI_u8* keyBuf,
                                           int key_count); 


/**
 * @brief   check whether a device is qualified activity device
 * @param sys_config system config data block
 * @param dev_idx input id of the intended device
 * @ingroup     DeviceControl
 * @return      UEI_bool_t.
 */
LIBQSP_API
UEI_bool_t      QSP_qualified_activity_device( UEI_sys_config_vt  sys_config, UEI_device_idx_t  dev_idx );

/**
 * @brief     retrieve device attribute masks
 * @param sys_config system config data block
 * @param dev_idx input id of the intended device
 * @ingroup     DeviceControl
 * @return      UEI_u32 masks.
 */
LIBQSP_API
UEI_u32         QSP_dev_missing_attr_masks( UEI_sys_config_vt  sys_config, UEI_device_idx_t  dev_idx );

/** @} */ /* end of Device Control */




/************************************/
/****     AIR CON               *****/
/************************************/
/**
 * @defgroup AirCon Complex AirCon Engine
 * @brief This module identifies the functions for Air Conditioning Controls
 *
 * NOTE: Some Aircon IR codesets may not be supported by all IR blaster chips.  Contact the AE or sales support for a current 
 * list of possible non-conforming codesets (based on the specific IR hardware or software blaster configuration in use).
 * @{
 */
#ifdef _BUILD_AIRCON_ALONE_
LIBQSP_API
UEI_result_t    QSP_aircon_engine_start( const UEI_u8  *ac_binary,
                                         UEI_u32                   ac_binary_size,
                                         UEI_name_t                state_str    );

LIBQSP_API
UEI_result_t    QSP_aircon_engine_stop( UEI_str_t               *out_state_str );


#else

/**
 * @brief       Starts testing the provided AirCon codeset; must be  
 *              called before calling other AirCon control API's
 *
 * @param       brand_name: (can be NULL if not known)
 *
 * @param       aircon_cs: Aircon codeset. 
 * 
 * @param remote_type   remote product type id.
 * 
 * @param remote_id     remote ids.
 *  
 * @ingroup     AirCon
 * @since       3.3
 * @return      Result code.
 */
LIBQSP_API
UEI_result_t    QSP_aircon_device_start_test( UEI_name_t                brand_name,
                                              UEI_name_t                aircon_cs,
                                              UEI_u16                   remote_type,
                                              UEI_u16                   remote_id  );


/**
 * @brief       Starts running an AirCon device; must be called 
 *              before calling other AirCon control API's
 *
 * @param       dev_id: device index for the Aircon device
 *
 * @param       remote_type   remote product type id.
 * 
 * @param       remote_id     remote ids.
 *  
 * @ingroup     AirCon
 * @since       3.3
 * @return      Result code.
 */
LIBQSP_API
UEI_result_t    QSP_aircon_device_start( UEI_device_idx_t dev_id,
                                         UEI_u16          remote_type,
                                         UEI_u16          remote_id );

/**
 * @brief       Stops started aircon device or the AirCon
 *              codeset under the test, frees internal data
 *              structure.
 *
 * @ingroup     AirCon
 * @since       3.3
 * @return      Result code.
 */

LIBQSP_API
UEI_result_t    QSP_aircon_device_stop( void );

#endif



/**
 * @brief       Retrun current aircons total states and keys. 
 *              This API should be called after activating
 *              aircon device Thes values are used to display
 *              current aircon states values. AirCon states can
 *              be temperature, mode, fan speed, swing, etc.
 * 
 * @param       state_count: returns the number of total aircon
 *                         states.
 * @param       keys_count: returns total number of aircon keys 
 *                    in current mode.
 *                    Needs to be freed by the application.
 *
 * @ingroup     AirCon
 * @since       3.3
 * @return      Result code.
 */
LIBQSP_API
UEI_result_t    QSP_aircon_get_current_states_and_keys_total( UEI_size_t                *states_count,
                                                              UEI_size_t                *keys_count );

/**
 * @brief       API returns the AirCon state data based on the 
 *              current states and state_index. 
 *
 * @param       state_index: input, state_index is the index of
 *                         the current states. Valid state_index
 *                         is between 0 and state_count from
 *                         QSP_aircon_get_current_states_and_keys_total
 *
 * @param       state_name : output, the name of the state
 * @param       state_data : output,the data of the state, in 
 *                         string
 * @param       state_value: output,the numerical value of the 
 *                         state data
 * @param       notation   : 
 *
 * @ingroup     AirCon
 * @since       3.3
 * @return      Result code.
 * */
LIBQSP_API
UEI_result_t    QSP_aircon_get_states_data( UEI_index_t             state_index,
                                            UEI_name_t            *state_name,
                                            UEI_name_t            *state_data,
                                            int                   *state_value,
                                            QS_statedata_type_t   *notation,
                                            QS_statetype_value_t  *state_type  );


/**
 * @brief       API returns maximum range and position data for 
 *  			a state
 *
 * @param       state_name : in put data, the name of the state,
 *                         such as "Speed, Swing, etc."
 * 
 * @param       state_max  : output, the maximum possible
 *                         positons.
 * @param       state_position   : output, 0 based position. For
 *                               example, a state_max 5, will
 *                               have 0, 1, 2, 3, 4 
 *                               state_positions.
 * @ingroup     AirCon
 * @since       3.4
 * @return      Result code.
 * */
LIBQSP_API
UEI_result_t    QSP_aircon_get_state_position_info( UEI_name_t   state_name,
                                                    UEI_index_t *state_max,
                                                    UEI_index_t *state_position );


/**
 * @brief       API returns the AirCon key data based on the 
 *              current keys and key_index. 
 *
 * @param       key_index is the index of the 
 *                         current key data. Valid key_index is
 *                         between 0 and key_count from
 *                         QSP_aircon_get_current_states_and_keys_total
 *
 * @param       key_name: the name of the key
 * @param       aircon_key_id : the id of an AirCon key
 * @param       key_type: the function type of the key
 *
 * @ingroup     AirCon
 * @since       3.3
 * @return      Result code.
 * */
LIBQSP_API
UEI_result_t    QSP_aircon_get_keys_data( UEI_index_t            key_index,
                                          UEI_name_t           *key_name,
                                          UEI_AirCon_Key_ID_t  *aircon_key_id,
                                          QS_statetype_value_t *key_type );

/**
* @brief       API process the AirCon key, generates IR data,
 *              updates to the new states and keys. The IR data
 *              is stored in the AirCon session struture. Call
 *              QSP_aircon_blast_last_key to actuate the IR
 *              blasting. or use
 *              QSP_aircon_get_last_key_pattern_data to extract
 *              the IR pattern
 *
 * @param       aircon_key_id: Only keys returned by 
 *                           QSP_aircon_get_keys_data API's
 *                           aircon_key_id output are valid.
 * @ingroup     AirCon
 * @since       3.4
 * @return      Result code.
 * */
LIBQSP_API
UEI_result_t    QSP_aircon_process_aircon_key( UEI_AirCon_Key_ID_t   aircon_key_id );

/**
 * @brief       API blast the IR data store in the AirCon
 *              session. IR data is generated by API
 *              QSP_aircon_process_key
 *
 * @ingroup     AirCon
 * @since       3.3
 * @return      Result code.
 * */
LIBQSP_API
UEI_result_t    QSP_aircon_blast_last_key( void );

/**
 * @brief       API returns the AirCon key command ir wave data
 * 
 * @param       out_ir_wave_data: output IR wave data, Do not
 *                              free this data, and make a copy
 *                              if need to keep the contents.
 * 
 * @param       out_ir_wave_data_sz  : size (in bytes) of the
 *                                   out_ir_wave_data
 *
 * @ingroup     AirCon
 * @since       3.3
 * @return      Result code.
 * */
LIBQSP_API
UEI_result_t    QSP_aircon_get_last_key_pattern_data( const UEI_u8 **out_ir_wave_data,
                                                      UEI_u16 *out_ir_wave_data_sz );




/**
 * @brief       Same as the API QSP_aircon_process_aircon_key, 
 *              it uses list index instead of AirCon Key ID as
 *              input.
 *              API process the AirCon key, generates IR data,
 *              updates to the new states and keys. The IR data
 *              is stored in the AirCon session struture. Call
 *              QSP_aircon_blast_last_key to actuate the IR
 *              blasting. or use
 *              QSP_aircon_get_last_key_pattern_data to extract
 *              the IR pattern
 *
 * @param       key_idx: key_idx is the index refering to 
 *                    the UEI_aircon_key_status_t data;
 *
 *
 * @ingroup     AirCon
 * @since       3.3
 * @return      Result code.
 * */
LIBQSP_API
UEI_result_t    QSP_aircon_process_key( UEI_index_t     key_idx );

/**
 * @brief       API retrieves mode count in currently loaded descriptor
 *
 * @param       out_mode_count: total number of modes in descriptor loaded
 *
 *
 * @ingroup     AirCon
 * @since       3.7
 * @return      Result code.
 * */
LIBQSP_API
UEI_result_t    QSP_aircon_get_modes_total( UEI_size_t *out_mode_count );

/**
 * @brief       API retrieves mode name based on mode index
 *
 * @param       mode_idx: input index. value ranges from (0 - count - 1)
 *
 * @param       out_mode_name  : mode name retrieved based on index, Do not
 *                              free this data, and make a copy
 *                              if need to keep the contents.
 *
 * @ingroup     AirCon
 * @since       3.7
 * @return      Result code.
 * */
LIBQSP_API
UEI_result_t    QSP_aircon_get_mode_name( UEI_index_t mode_idx, UEI_name_t *out_mode_name );

/**
 * @brief       API retrieves total number of keys present in particular mode
 *
 * @param       mode_name: mode name which is obtained from
 *                       QSP_aircon_get_mode_name
 *
 * @param       out_keys_count_in_mode  : Total number of keys
 *                    in particular mode , Do not free this data, and make
 *                    a copy if need to keep the contents.
 *
 * @ingroup     AirCon
 * @since       3.7
 * @return      Result code.
 * */
LIBQSP_API
UEI_result_t    QSP_aircon_get_keys_count_by_mode( UEI_name_t mode_name, UEI_size_t *out_keys_count_in_mode );

/**
 * @brief       API retrieves keys data based on mode name and key index
 *
 * @param       mode_name: mode name which is obtained from
 *                       QSP_aircon_get_mode_name
 *
 * @param       key_index: varies from (0 - n-1). Where n is count
 *                       obtained from QSP_aircon_get_keys_count_by_mode
 *
 * @param       out_key_name: the name of the key
 *
 * @param       out_key_intron : Aircon key intron
 *
 * @param       out_key_type : statetype controlled by key in this mode
 *
 * @param       out_max_state : out_max_state is total state value
 *
 * @param       out_current_state : out_current_state is current state index
 *                    (0 - out_max_state-1)
 *
 *
 * @ingroup     AirCon
 * @since       3.7
 * @return      Result code.
 * */
LIBQSP_API
UEI_result_t    QSP_aircon_get_keys_data_by_mode( UEI_name_t mode_name,
                                                  UEI_index_t key_index,
                                                  UEI_name_t *out_key_name,
                                                  UEI_name_t *out_key_intron,
                                                  QS_statetype_value_t *out_key_type,
                                                  UEI_size_t *out_max_state,
                                                  UEI_index_t *out_current_state );

/**
 * @brief       API retrieves state name based on mode name,
 *                 key index and state index
 *
 * @param       mode_name: mode name which is obtained from
 *                       QSP_aircon_get_mode_name
 *
 * @param       key_index: varies from (0 - n-1). Where n is count
 *                       obtained from QSP_aircon_get_keys_count_by_mode
 *
 * @param       state_index: varies from (0 - n-1). Where n is max_state
 *                       obtained from QSP_aircon_get_keys_count_by_mode
 *
 * @param       out_state_val : state name based on state index
 *
 *
 * @ingroup     AirCon
 * @since       3.7
 * @return      Result code.
 * */

LIBQSP_API
UEI_result_t    QSP_aircon_get_state_name_by_mode_and_key( UEI_name_t mode_name, UEI_index_t key_index,
                                                           UEI_index_t state_index, UEI_name_t *out_state_val );


/**
 * @brief       API retrieves total number defined keys
 *
 * @param       out_keys_count: total number of defined keys in descriptor loaded
 *
 *
 * @ingroup     AirCon
 * @since       3.7
 * @return      Result code.
 * */
LIBQSP_API
UEI_result_t    QSP_aircon_get_definded_keys_total( UEI_size_t *out_keys_count );

/**
 * @brief       API returns the AirCon defined key data based on the
 *                  key_index.
 *
 * @param       key_index is the index of the
 *                         current key data. Valid key_index is
 *                         between 0 and key_count from
 *                         QSP_aircon_get_definded_keys_total
 *
 * @param       key_name: the name of the key
 * @param       aircon_key_id : the id of an AirCon key
 *
 * @ingroup     AirCon
 * @since       3.7
 * @return      Result code.
 * */
LIBQSP_API
UEI_result_t    QSP_aircon_get_defined_key_data( UEI_index_t key_idx,
                                                 UEI_name_t           *out_key_name,
                                                 UEI_name_t           *out_key_intron,
                                                 UEI_AirCon_Key_ID_t  *out_aircon_key_id );
/**
 * @brief       Same as the API QSP_aircon_process_aircon_key,
 *              it uses list aircon key intron as input
 *
 *              API process the AirCon key, generates IR data,
 *              updates to the new states and keys. The IR data
 *              is stored in the AirCon session struture. Call
 *              QSP_aircon_blast_last_key to actuate the IR
 *              blasting. or use
 *              QSP_aircon_get_last_key_pattern_data to extract
 *              the IR pattern
 *
 * @param       key_intron: key_intron is the intron reffering
 *                    tto the key;
 *
 *
 * @ingroup     AirCon
 * @since       3.7
 * @return      Result code.
 * */
LIBQSP_API
UEI_result_t    QSP_aircon_process_key_by_intron( UEI_name_t     key_intron );



/**
 * @brief         API retrieves current state of aircon when
 *                   codeset is activated
 *
 * @param       out_saved_states: saved_states is the current state
 *                    of the aircon, Do not free this data, and make
 *                    a copy if need to keep the contents.
 *
 *
 * @ingroup     AirCon
 * @since       3.7
 * @return      Result code.
 * */
LIBQSP_API
UEI_result_t    QSP_aircon_retrieve_saved_states( UEI_name_t *out_saved_states );

/**
 * @brief         API set  aircon engine to the state in the state string
 *                   when codeset is activated
 *
 * @param       saved_states: saved_states is the  state
 *                    of the aircon to which it needs to be activated
 *
 * @ingroup     AirCon
 * @since       3.7
 * @return      Result code.
 * */
LIBQSP_API
UEI_result_t    QSP_aircon_set_saved_states( UEI_name_t saved_states );

/**
 * @brief       Starts running an AirCon device; must be called
 *              before calling other AirCon control API's
 *
 * @param       ac_binary: ac_binary decrypted aircon descriptor
 *
 * @param       ac_binary_size:   size of aircon descriptor
 *
 * @param       state_str:  state string if Aircon needs to be
 *                     set to perticular state
 *
 * @ingroup     Air Con
 * @since       3.7
 * @return      Result code.
 */
LIBQSP_API
UEI_result_t    QSP_aircon_engine_start_ne( const UEI_u8  *ac_binary,

                                            UEI_u32 ac_binary_size, UEI_name_t  state_str, UEI_name_t aircon_cs );

/**
 * @brief       Update aircon states based on captured data
 *              captured data should be of loaded aircon descriptor.
 *
 * @param       raw_data: captured raw data (mark space values 
 *                     in micro second)
 *
 * @param       data_length: raw data length
 *
 *
 * @ingroup     Air Con
 * @since       3.7
 * @return      Result code.
 */
LIBQSP_API
UEI_result_t QSP_aircon_update_state_from_learnt_data(UEI_u32 *raw_data, int data_length);

/**
 * @brief      Retrieve last key pattern in Mark Space format
 *
 * @param       out_mrk_spc_data: IR data data (mark space 
 *                     values  in micro second)
 *
 * @param       out_mrk_spc_len: IR  data length
 *
 *
 * @ingroup     Air Con
 * @since       3.7
 * @return      Result code.
 */
UEI_result_t QSP_aircon_get_last_key_pattern_data_Mark_space (UEI_u32 **out_mrk_spc_data, int *out_mrk_spc_len);

/**
 * @brief      Retrieve last key pattern in ZipIR format
 *
 * @param       out_zipir_data: output zipir data
 *
 * @param       out_zipir_len: IR  data length
 *
 *
 * @ingroup     Air Con
 * @since       3.7
 * @return      Result code.
 */
UEI_result_t QSP_aircon_get_last_key_pattern_data_Zipir(UEI_u8 **out_zipir_data, int *out_zipir_len);

/** @} */ /* end of AirCon */

/**
 * @brief     API retrieve device's control rule command info 
 *
 * @ingroup   DeviceControl
 * @since       3.8
 * @return      Result code.
 * */

LIBQSP_API UEI_result_t
QSP_get_device_command_info( UEI_sys_config_vt sys_config,
                             UEI_device_idx_t dev_id,
                             UEI_func_id_t in_func_id,
                             UEI_index_t *out_cec_priority,
                             char **out_cec_buf,
                             UEI_size_t *out_cec_buf_size,
                             UEI_index_t *out_ir_priority,
                             char **out_ir_buf,
                             UEI_size_t *out_ir_buf_size,
                             UEI_index_t *out_ip_priority,
                             char **out_ip_buf,
                             UEI_size_t *out_ip_buf_size,
                             UEI_name_t *out_optional_data );


/**
 * @defgroup LearnData IR Learner
 * @brief IR learning allows the blaster to learn IR codes from the original remote and make them available for use. 
 * The user must select the Device they wish to learn new keys for. A list of available devices may be presented to the user to select from.
 * @{
 */

/**
 * @brief     API start ir learn data capture
 *                QSP_learn_start
 *
 * @ingroup     learn data manage and control
 * @since       3.4
 * @return      Result code.
 * */


LIBQSP_API
UEI_result_t QSP_learn_start( UEI_device_idx_t       dev_id,
                              UEI_func_id_t          func_id,
                              UEI_u16                remote_type,
                              UEI_u16                remote_id,
                              UEI_learn_callback_ft  user_learn_cb );


/**
 * @brief     API test an ir learn data for a specifi function id of a device
 *                QSP_learn_test
 *
 * @ingroup     learn data manage and control
 * @since       3.4
 * @return      Result code.
 * */
LIBQSP_API
UEI_result_t QSP_learn_test( void );

/**
 * @brief     API get the status of learn start
 *                QSP_learn_get_status
 *
 * @ingroup     learn data manage and control
 * @since       3.4
 * @return      Result code.
 * */
LIBQSP_API
UEI_learn_state_t QSP_learn_get_status( void );

/**
 * @brief     API discard captured ir learn data
 *                QSP_learn_cancel
 *
 * @ingroup     learn data manage and control
 * @since       3.4
 * @return      Result code.
 * */
LIBQSP_API
UEI_result_t QSP_learn_cancel( void );


/**
 * @brief     API saved the captured ir learn data in learned data manager
 *                QSP_learn_save
 *
 * @ingroup     learn data manage and control
 * @since       3.4
 * @return      Result code.
 * */
LIBQSP_API
UEI_result_t QSP_learn_save( void );


/**
 * @brief     API remove a learn rule for a device 
 *                QSP_learn_remove_rule
 *
 * @ingroup     learn data manage and control
 * @since       3.4
 * @return      Result code.
 * */
LIBQSP_API
UEI_result_t QSP_learn_remove_rule( UEI_device_idx_t dev_id,
                                    UEI_func_id_t func_id );


/** @} */ /* end of LearnData*/


#ifdef __cplusplus
}
#endif

#endif



