/****************************************************************************
 * Copyright  (C) 2000 - 2008 Jungo Ltd. All Rights Reserved.
 * 
 *  rg/pkg/include/net_types.h * 
 * 
 * This file is Jungo's confidential and proprietary property. 
 * This file may not be copied, 
 * distributed or otherwise used in any way without 
 * the express prior approval of Jungo Ltd. 
 * For information contact info@jungo.com
 * 
 * 
 */

#ifndef _NET_TYPES_H_
#define _NET_TYPES_H_

typedef struct {
	u8 mac[6];
} __attribute__ ((packed)) ether_mac_t;

typedef struct ether_mac_list_t {
	struct ether_mac_list_t *next;
	ether_mac_t mac;
} ether_mac_list_t;

typedef struct {
	ether_mac_t mac;
	ether_mac_t mask;
} masked_mac_t;

typedef struct {
	struct in_addr ip;
	struct in_addr mask;
} subnet_t;

typedef struct ip_addr_range_t {
	struct ip_addr_range_t *next;
	struct in_addr start;
	struct in_addr end;
} ip_addr_range_t;

typedef struct dhcp_option_hexbuf_t {
	u8 code;
	char *str;
	u8 is_mac;
} dhcp_option_hexbuf_t;

#define HTTP_PREFIX "http://"
#define HTTPS_PREFIX "https://"
#define FTP_PREFIX "ftp://"
#define TFTP_PREFIX "tftp://"

typedef enum {
	IFCFG_SDOWN = 0x0,
	IFCFG_SUP = 0x1, 
	IFCFG_SIPADDR = 0x2, 
	IFCFG_SNETMASK = 0x4,
	IFCFG_SPROMISC = 0x8,
	IFCFG_IS_EXT = 0x10,
	IFCFG_SBROADCAST = 0x20,
	IFCFG_SQLEN = 0x40,
	IFCFG_IS_LEAF_NETDEV = 0x80,
} ifconfig_flag_t;
#define IFCFG_SALL (IFCFG_SUP | IFCFG_SIPADDR | IFCFG_SNETMASK)

#endif
