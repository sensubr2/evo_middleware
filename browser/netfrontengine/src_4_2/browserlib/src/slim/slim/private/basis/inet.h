/*
	inet.h
	Copyright(c) 2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_INET_H_PRIVATE
#define SLIM_INET_H_PRIVATE

SLIM_BEGIN_C_LINKAGE

slim_bool slim_inet_read_netaddr_v6(slim_char *in_s, slim_int in_len, slim_ip_addr *out_addr);
slim_bool slim_inet_read_netaddr(slim_char *in_s, slim_int in_len, slim_ip_addr *out_addr);
void slim_inet_convert_to_rfc2765_ipv4_mapped(slim_ip_addr *inout_addr);

SLIM_END_C_LINKAGE

#endif /* SLIM_INET_H_PRIVATE */
