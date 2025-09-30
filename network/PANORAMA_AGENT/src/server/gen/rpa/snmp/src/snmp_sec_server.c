/******************************************************************************
	Copyright 	: NDS 2010. All rights reserved.
	Author 		: Ovidiu BELDIE
	Purpose 	: SNMP security proxy (packet decryption utility on the server side)
	Created		: 10/03/2010
******************************************************************************/
#ifdef _SERVER_

#include "snmp_main.h"
#include "snmp_sec.h"
#include "util_sock.h"
#include "util_dump.h"

/**
 *
 */
int main(){
	int 	sock_in;
	int 	sock_out;
	int 	rc;
	int 	nb_bytes;
	int 	port_in		= SNMP_SECURE_TRAP_PORT;
	int 	port_out 	= SNMP_TRAP_PORT;
	int		pdu_size 	= SNMP_PACKET_MAX_SIZE;
	char	pdu_enc		[SNMP_PACKET_MAX_SIZE];
	char	pdu_clear	[SNMP_PACKET_MAX_SIZE];
	char	addr_in		[IPV4_STR_ADDR_SIZE];
	char*	addr_out 	= "192.168.56.1";

	sock_in = sock_open (SOCK_UDP);
	rc = sock_bind(sock_in, port_in);

	sock_out = sock_open (SOCK_UDP);
	rc = sock_bind(sock_out, port_out);

	while (1){
		nb_bytes = sock_recv_from (sock_in, pdu_enc, pdu_size, addr_in, &port_in);
		TRACE(TRACE_INFO, __FILE__, __LINE__, "Inbound packet (length = %d) : \n", nb_bytes);
		show_hex_dump(pdu_enc, nb_bytes, 0);
		rc = sec_decrypt_packet(pdu_enc, nb_bytes, pdu_clear, &nb_bytes);
		TRACE(TRACE_INFO, __FILE__, __LINE__, "SNMP clear message (length = %d bytes) : \n", nb_bytes);
		show_hex_dump(pdu_clear, nb_bytes, 0);
		nb_bytes = sock_send_to(sock_out, pdu_clear, nb_bytes, addr_out, port_out);
	}
}

#endif // _SERVER_
