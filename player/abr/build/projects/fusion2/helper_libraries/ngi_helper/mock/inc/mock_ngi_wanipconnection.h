/**
******************************************************************
* @file mock_ngi_deviceinfo.h
*
* Copyright (c) NDS Limited 2010
*
* P R O P R I E T A R Y  & C O N F I D E N T I A L
*
* The copyright of this code and related documentation together with
* any other associated intellectual property rights are vested in
* NDS Limited and may not be used except in accordance with the terms
* of the licence that you have entered into with NDS Limited.
* Use of this material without an express licence from NDS Limited
* shall be an infringement of copyright and any other intellectual
* property rights that may be incorporated with this material.
*
******************************************************************
*/
#ifndef __NGI_MOCK_MOCKNGIWANIPCONNECTION_H__
#define __NGI_MOCK_MOCKNGIWANIPCONNECTION_H__



/*Get the capabilities of a WAN IP device. */
extern NGI_STATUS ngi_wanipconnection_get_capabilities_func (
				const NGIDevice *dev, 
				NGIWANIPConnectionCapabilities * const capabilities);

/* Retrieve the connection configuration. */
NGI_STATUS  ngi_wanipconnection_get_config_func( const NGIDevice *dev, 
					NGIWANIPConnectionConfig *const config );
				
/* Set the connection configuration. */
/*NGI_STATUS  ngi_wanipconnection_set_config_func( const NGIDevice *dev, 
				const NGIWANIPConnectionConfig *config );*/
				
/* Set the connection enable state. */
NGI_STATUS  ngi_wanipconnection_control_func( const NGIDevice *dev, 
				uint8_t enable );
				
/* Retrieve the connection status. */
NGI_STATUS  ngi_wanipconnection_get_status_info_func( const NGIDevice *dev, 
                                                    NGIWANIPConnectionStatusInfo *const statusInfo );

/* Total number of port mapping entries on this connection instance. */
NGI_STATUS  ngi_wanipconnection_get_port_mapping_num_entries_func ( const NGIDevice *dev, 
                                                                    uint32_t *const nbEntries);

/* Retrieve a Port Mapping entry based on the index value. */
NGI_STATUS  ngi_wanipconnection_get_port_mapping_table_func( const NGIDevice *dev,
                                                            NGIPortMapping *const portMappingTable,
                                            				uint32_t nbEntries);

NGI_STATUS  ngi_wanipconnection_add_port_mapping_func ( 
				const NGIDevice *dev, 
				const NGIPortMapping *portMapping );
	
NGI_STATUS  ngi_wanipconnection_del_port_mapping_func( 
				const NGIDevice *dev, 
				const NGIPortMapping *portMapping );	

				
NGI_STATUS  ngi_wanipconnection_open_event_queue_func(
				int *const fd);
				
NGI_STATUS  ngi_wanipconnection_close_event_queue_func(
				const int fd);

NGI_STATUS  ngi_wanipconnection_subscribe_events_func(
				const int fd,
				const uint32_t events);

NGI_STATUS  ngi_wanipconnection_get_event_func(
				const int fd,
				NGIWANIPConnectionEvent * const event);

#endif                          /*  */

