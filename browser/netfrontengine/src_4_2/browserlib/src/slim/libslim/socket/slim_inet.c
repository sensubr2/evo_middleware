/*
	slim_inet.c
	Copyright(c) 2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libcore.h>

/* convert IPv6 address string to slim_ip_addr */
slim_bool
slim_inet_read_netaddr_v6(slim_char *in_s, slim_int in_len, slim_ip_addr *out_addr)
{
	slim_split_ss ss[2];
	slim_int i, omitted_index, max;
	slim_char* s;

	if (in_s[0] == SLIM_C('[') && in_s[in_len - 1] == SLIM_C(']')) {
		in_s++;
		in_len -= 2;
	}
	s = in_s;
	for (i=0; i<in_len; i++, s++)
		if (!slim_ishex(*s) && (*s != SLIM_C(':')))
			return slim_false;
	SLIM_SPLIT_SS_SET(ss[0], in_s, in_len);
	out_addr->fType = SLIM_IP_ADDR_TYPE_V6;
	omitted_index = -1;
	max = 8;
	for (i=0; i<max; i++) {
		if (slim_splboth_char(ss, SLIM_C(':'))) {
			slim_int val;
			if (ss[1].len == 0) {
				omitted_index = i << 1;
				i--;
				max--;
				continue;
			}
			val = slim_ss_strtoui(ss[1].s, ss[1].len, slim_nil, 0, 16);
			out_addr->fAddr[i << 1] = (slim_byte)((val >> 8) & 0xff);
			out_addr->fAddr[(i << 1) + 1] = (slim_byte)val;
			SLIM_ASSERT_TYPE(out_addr->fAddr[i << 1], slim_byte);
			SLIM_ASSERT_TYPE(out_addr->fAddr[(i << 1) + 1], slim_byte);
		} else {
			slim_int val = slim_ss_strtoui(ss[1].s, ss[1].len, slim_nil, 0, 16);
			out_addr->fAddr[i << 1] = (slim_byte)((val >> 8) & 0xff);
			out_addr->fAddr[(i << 1) + 1] = (slim_byte)val;
			SLIM_ASSERT_TYPE(out_addr->fAddr[i << 1], slim_byte);
			SLIM_ASSERT_TYPE(out_addr->fAddr[(i << 1) + 1], slim_byte);
			i++;
			break;
		}
	}
	if (i == 8)
		return slim_true;
	if (omitted_index >= 0) {
		slim_int omitted = 16 - i * 2;
		if (i) {
			slim_memmove (&out_addr->fAddr[omitted_index + omitted], &out_addr->fAddr[omitted_index], 16 - (omitted + omitted_index));
			for (i = 0; i < omitted; i++)
				out_addr->fAddr[i + omitted_index] = 0;
			return slim_true;
		}
	}
	return slim_false;
}

/* convert ip address string to slim_ip_addr */
slim_bool
slim_inet_read_netaddr(slim_char *in_s, slim_int in_len, slim_ip_addr *out_addr)
{
	slim_split_ss ss[2];
	slim_int i;
	slim_char* s;

	/* V4 */
	s = in_s;
	for (i=0; i<in_len; i++, s++)
		if (!slim_isdigit(*s) && (*s != SLIM_C('.')))
			return slim_inet_read_netaddr_v6(in_s, in_len, out_addr); /* Try IPv6 address */
	SLIM_SPLIT_SS_SET(ss[0], in_s, in_len);
	out_addr->fType = SLIM_IP_ADDR_TYPE_V4;
	for (i=0; i<3; i++)
		if (slim_splboth_char(ss, SLIM_C('.'))) {
			out_addr->fAddr[i] = (slim_byte)slim_ss_atoi(ss[1].s, ss[1].len, slim_nil, slim_nil);
			SLIM_ASSERT_TYPE(out_addr->fAddr[i], slim_byte);
		} else
			return slim_false;
	if (ss[0].len > 0) {
		out_addr->fAddr[3] = (slim_byte)slim_ss_atoi(ss[0].s, ss[0].len, slim_nil, slim_nil);
		SLIM_ASSERT_TYPE(out_addr->fAddr[3], slim_byte);
		return slim_true;
	}
	return slim_false;
}

/* Convert IPv4 addresses to IPv4-mapped addresses. See
   "RFC2765--Stateless IP/ICMP Translation Algorithm (SIIT)", "2.1
   Addresses" */
void
slim_inet_convert_to_rfc2765_ipv4_mapped(slim_ip_addr *inout_addr)
{
	SLIM_ASSERT(inout_addr);

	if (inout_addr->fType == SLIM_IP_ADDR_TYPE_V4) {
		inout_addr->fType = SLIM_IP_ADDR_TYPE_V6;
		slim_memcpy(&inout_addr->fAddr[12], inout_addr->fAddr, SLIM_IP_ADDR_LEN_V4);
		slim_memset(inout_addr->fAddr, 0, 10);
		slim_memset(&inout_addr->fAddr[10], 0xFF, 2);
	}
}
