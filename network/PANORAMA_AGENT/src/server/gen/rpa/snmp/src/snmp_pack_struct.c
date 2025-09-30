/******************************************************************************
	Copyright 	: NDS 2010. All rights reserved.
	Author 		: Ovidiu BELDIE
	Purpose 	: SNMP packet structure
	Created		: 20/01/2010
******************************************************************************/
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "utils.h"
#include "ber.h"
#include "snmp_data_m.h"
#include "snmp_pack_struct.h"
#include "snmp_main.h"
#include "snmp_platf_abs.h"
#include "snmp_os_abs.h"
#include "snmp_sec.h"
#include "snmp_conf.h"
#include "util_sock.h"
#include "util_dump.h"
#include "util_net.h"
#include "util_mem_pool.h"
#include "util_trace.h"
#ifdef _TEST_
#include "CUnit/Basic.h"
#endif

#define SNMP_NB_DEFAULT_TLV_ELEMS			8		/* nb of invariant fields in the SNMP PDU */
#define	SNMP_NB_DEF_TLV_ELEMS_REQ_STORAGE	4		/* nb of invariant fields of the SNMP PDU
														requiring storage space */
//SNMP packet structure indexes
#define SNMP_PACKET_SEQ_ID					0
#define SNMP_PDU_TYPE_ID					3
#define SNMP_VARBINDS_ID					7

/**
 * ASN.1 Tag Length Value item
 */
typedef struct tlv {
	char 			tag;
	int 			length;
	char* 			value;
	char			enabled;
}snmp_tlv_t;

/**
 * Table used to initialize the fix part of the packet structure.
 */
static snmp_tlv_t 		s_tlv_init_tab[] = {
//	tag					len		value
	{BER_SEQ, 			24, 	NULL		},		// 0 : PDU seq
	{BER_INTEGER, 		1, 		"1"			},		// 1 : SNMP version
	{BER_OCTET_STR, 	6, 		"public"	},		// 2 : Community string
	{SNMP_PDU_TRAP, 	11, 	NULL		},		// 3 : PDU type
	{BER_INTEGER, 		1, 		"0"			},		// 4 : Request id
	{BER_INTEGER, 		1, 		"0"			},		// 5 : Error status
	{BER_INTEGER, 		1, 		"0"			},		// 6 : Error index
	{BER_SEQ, 			0, 		NULL		},		// 7 : Varbinds
	{0, 				0, 		NULL		}
};

/**
 * Trap types
 */
static char* s_trap_type_tab [] = {
	"user",
	"threshold",
	"interval",
	"boot"
};

static int 		init_snmp_struct_fix			();
static int 		init_snmp_struct_var			();
static void 	init_tlv						(int index, char tag, int length, char* value);
static void 	update_hi_ord_seq_len			(int delta);
static void 	update_varbinds_seq_len			(int delta);
static void 	update_varbind_length			(int varbind_id);
static int 		compute_length_byte_size_delta	(int old_length, int delta);
static int 		set_param_value					(int tlv_id, 		char data_type, char* buf);
static int 		get_param_oid_index				(int param_id);
static void 	activate_varbind				(int oid_idx);
void 			dump_packet_struct				();
static int 		init_dest_dns					(char* dns);
static int 		init_dest_ip					(char* ip_addr);

//Packet structure table
static snmp_tlv_t		*s_tlv_tab;
//SNMP PDU buffer
static char				s_pdu_buf[SNMP_PACKET_MAX_SIZE];
//Encrypted SNMP PDU buffer
static char				s_pdu_buf_encypt[SNMP_PACKET_MAX_SIZE];
//Memory pool for storing the values of a TLV set
static mem_pool_t		s_tlv_val_mem_pool;
//Number of rows used in the packet structure table
static int				s_nb_tlv_used;

//Specifies if the outbound packet should be encrypted or not
static char				s_security_enabled = FALSE;
//Socket used for sending traps
static int				s_socket=0;
//Unused IP address
static char* 			s_unused_ip = "0.0.0.0";
//Send to host designated by the DNS name
static char				s_send_to_dns = FALSE;
//Send to host designated by the IP address
static char				s_send_to_ip = FALSE;
//Destination IP address (obtained from DNS query)
char					s_dest_host_dns	[IPV4_STR_ADDR_SIZE+1];
//Destination IP address (as provided in config file)
//Only a pointer, string is stored elsewhere
char*					s_dest_host_ip = NULL;

/******************************************************************************
 * Public functions
 *****************************************************************************/

/**
 * @brief Initialize the structure used to represent the SNMP packet.
 */
int snmp_struct_init(){
	int 	mem_pool_nb_elements;
	int		rc;

	//Calculate how many TLV rows will actually be used
	s_nb_tlv_used = SNMP_NB_DEFAULT_TLV_ELEMS + snmp_data_m_get_nb_params() * 3;
	//allocate memory for TLV table
	s_tlv_tab = abs_malloc((s_nb_tlv_used+1) * sizeof(snmp_tlv_t));
	if (s_tlv_tab == NULL){
		TRACE(TRACE_FATAL, __FILE__, __LINE__, "No memory available");
		return -1;
	}
	//set end of table flag
	init_tlv(s_nb_tlv_used, 0, 0, NULL);
	/* Allocate mem pool for storing the parameters' values,
	 the BER encoded OIDs and the integer values from the fixed part
	 of the packet */
	mem_pool_nb_elements = snmp_data_m_get_nb_params() * 2 + SNMP_NB_DEF_TLV_ELEMS_REQ_STORAGE;
	rc = mem_pool_new (&s_tlv_val_mem_pool, mem_pool_nb_elements, SNMP_TLV_VALUE_MAX_SIZE);
	if (rc != 0){
		return -1;
	}
	init_snmp_struct_fix();
	init_snmp_struct_var();
	TRACE(TRACE_INFO, __FILE__, __LINE__, "Dump of initialized packet structure:");
	dump_packet_struct();
	//TODO place this in appropriate function

	return 0;
}

/**
 * @brief Marks a varbind as NOT included in the outbound SNMP PDU
 * @param [in] oid_idx index of the varbind's OID section in the packet structure
 * @note recalculates the packet's hierarchical length fields (when appropriate)
 */
void snmp_struct_deactivate_varbind(int oid_idx){
	int varbind_length;
	int delta;

	if (!s_tlv_tab[oid_idx].enabled){
		return;
	}
	//set varbind, oid and value TLV to disabled
	s_tlv_tab[oid_idx-1].enabled = FALSE;	//varbind
	s_tlv_tab[oid_idx].enabled 	= FALSE;	//oid
	s_tlv_tab[oid_idx+1].enabled = FALSE;	//value

	varbind_length = s_tlv_tab[oid_idx-1].length;
	delta = (s_tlv_tab[oid_idx-1].length == 0) ?  varbind_length : varbind_length + 2;
	/*update packet length by removing the varbind's length and
	  the varbind's T and L bytes*/
	update_varbinds_seq_len(-delta);
}

/**
 * @brief Gets the index of the first parameter in the packet structure.
 * The index points to the parameter's corresponding OID field.
 */
int snmp_struct_get_first_param_index(){
	return snmp_struct_get_next_param_index(-1);
}

/**
 * @brief Gets the index of the next parameter in the packet structure.
 * The index points to the parameter's corresponding OID field.
 * @param id index of the current parameter (or index from
 * 			where to start the search). To find the first parameter,
 * 			set to -1 (or SNMP_INIT_GET_NEXT) (convention).
 * @return index of the next OID or -1 if id
 * 			is superior to the number of TLV rows in use
 */
int snmp_struct_get_next_param_index(int id){
	snmp_tlv_t* 	tlv;
	int				i=1;

	if (id >= s_nb_tlv_used){
		return -1;
	}
	else{
		tlv = &s_tlv_tab[id+1];
		while(tlv->tag){
			if(tlv->tag == BER_OBJ_ID)	return (id+i);
			tlv++;
			i++;
		}
	}
	return -1;
}

/**
 * @brief Sets the trap type (reason for sending)
 * @param [in] trap_type_index index in the trap type table
 */
void snmp_struct_set_trap_type(int trap_type_index){
	int 	oid_index;

	oid_index = get_param_oid_index(PARAM_TRAP_SEND_REASON);
	snmp_struct_set_oid_value(oid_index, DATA_TYPE_STRING, s_trap_type_tab[trap_type_index]);
}

/**
 * @brief Sets the value of a parameter (identified by an OID).
 * @param tlv_oid_id index of the OID row in the packet structure
 * @param data_type type of data of the value (BER encoded)
 * @note provokes a recursive update of the packet structure's
 * length fields.
 */
void snmp_struct_set_oid_value(int tlv_oid_id, char data_type, char* src_buf){
	activate_varbind(tlv_oid_id);
	set_param_value(tlv_oid_id + 1, data_type, src_buf);
	update_varbind_length(tlv_oid_id-1);
}

/******************************************************************************
 * Private functions
 *****************************************************************************/

/**
 * @brief Initialize the fix part of the structure used to represent the SNMP packet.
 */
static int init_snmp_struct_fix(){
	snmp_tlv_t*		tlv_init = s_tlv_init_tab;
	int				id = 0;
	char*			val = mem_pool_get_first(&s_tlv_val_mem_pool);

	while(tlv_init->tag){
		if (tlv_init->tag != BER_INTEGER){
			init_tlv(id, tlv_init->tag, tlv_init->length, tlv_init->value);
		}
		else{
			/*the value is an int, which on one side may vary (so needs a storage)
			  and it needs to be converted to a byte representation */
			init_tlv(id, tlv_init->tag, tlv_init->length, val);
			set_param_value(id, tlv_init->tag, tlv_init->value);
			val = mem_pool_get_next(&s_tlv_val_mem_pool);
			if (!val){
				TRACE(TRACE_ERROR, __FILE__, __LINE__, "Overrun mempool");
			}
		}
		tlv_init++;
		id++;
	}
	return 0;
}

/**
 * @brief Initialize the variable part of the structure used to represent the SNMP packet.
 */
static int init_snmp_struct_var(){
	//pointer to buffer in mem pool (positioned to the first free slot)
	char*	val = mem_pool_get_current(&s_tlv_val_mem_pool);
	int 	oid_id;
	//continue filling the table after the fix part
	int 	tlv_tab_id 		= SNMP_NB_DEFAULT_TLV_ELEMS;
	int		nb_oids_enabled = snmp_data_m_get_nb_params();
	int 	len;

	for(oid_id=0; oid_id<nb_oids_enabled; oid_id++){
		//sequence
		init_tlv(tlv_tab_id, BER_SEQ, 0, NULL);
		tlv_tab_id++;

		//oid
		ber_encode_oid(snmp_data_m_get_oid(oid_id), val, SNMP_TLV_VALUE_MAX_SIZE, &len);
		init_tlv(tlv_tab_id, BER_OBJ_ID, len, val);
		tlv_tab_id++;
		val = mem_pool_get_next(&s_tlv_val_mem_pool);
		if (!val){
			TRACE(TRACE_ERROR, __FILE__, __LINE__, "Overrun mempool");
		}
		//value
		init_tlv(tlv_tab_id, snmp_data_m_get_data_type(oid_id), 0, val);
		tlv_tab_id++;
		val = mem_pool_get_next(&s_tlv_val_mem_pool);
		if (!val){
			TRACE(TRACE_ERROR, __FILE__, __LINE__, "Overrun mempool");
		}
	}
	return 0;
}

/**
 * Initializes a TLV element.
 * @param index row occupied by this element in the packet structure
 * @param tag type of element (BER encoded)
 * @param length length of element
 * @param value reference to the buffer used to store the value. Note
 * 			that this function doesn't allocate memory and memcpy the value.
 * 			Memory allocation for values must be done outside this function.
 * 			However, value IS NULL for sequence-type TLV's.
 */
static void init_tlv(int index, char tag, int length, char* value){
	snmp_tlv_t*		tlv = &s_tlv_tab[index];

	tlv->tag 		= tag;
	tlv->length 	= length;
	tlv->value		= value;
	tlv->enabled	= TRUE;		//all entries are enabled at init
}

/**
 * @brief Initializes the destination IP address(es) and opens socket
 * @return 0 if successful, -1 if no suitable destination
 */
int init_dest_host(void){

	/* close current socket if open - because settings may change */
	if(s_socket)
	{
		sock_close(s_socket);
		s_socket = 0;
	}

	//handle DNS destination
	s_send_to_dns = init_dest_dns(snmp_conf_get_fqdn());
	//handle IP destination
	s_send_to_ip = init_dest_ip(snmp_conf_get_ip_addr());

	if(!strcmp(s_dest_host_ip, s_dest_host_dns))
	{
		TRACE(TRACE_INFO, __FILE__, __LINE__, "dest host URL and IP are identical");
		s_send_to_ip = FALSE;
	}

	//check if at least one host is usable
	if (!s_send_to_dns && !s_send_to_ip){
		return -1;
	}
	s_socket = sock_open (S_UDP);
	return 0;
}

/**
 * @brief Initializes the destination specified by DNS
 * @param dns string indicating the DNS name of the destination host
 * @return TRUE if the target is available, FALSE otherwise
 */
static int init_dest_dns(char* dns){
	int rc;

	rc = sock_get_1st_host_addr_by_name(dns, S_UDP, SNMP_SECURE_TRAP_PORT_STR, s_dest_host_dns);
	if (rc == 0){
		TRACE(TRACE_INFO, __FILE__, __LINE__, "dest host URL:%s is resolved into IP:%s", dns, s_dest_host_dns);
		return TRUE;
	}
	s_dest_host_dns[0] = '\0';
	TRACE(TRACE_WARN, __FILE__, __LINE__, "dest host URL:%s has not been resolved", dns);
	return FALSE;
}

/**
 * @brief Initializes the destination specified by IP address
 * @param ip_addr string indicating the IP address of the destination host
 * @return TRUE if the target is available, FALSE otherwise
 */
static int init_dest_ip(char* ip_addr){
	s_dest_host_ip = ip_addr;
	//check if destination indicated by the IP address is used
	if ( strcmp(ip_addr, s_unused_ip) == 0){
		TRACE(TRACE_WARN, __FILE__, __LINE__, "dest host explicit IP is ignored, equals:%s", s_unused_ip);
		//strings are equal, don't send to IP
		return FALSE;
	}
	else {
		TRACE(TRACE_INFO, __FILE__, __LINE__, "dest host explicit IP is set to:%s", s_dest_host_ip);
		return TRUE;
	}
}

/**
 * @brief (Re)calculate the length of a varbind.
 * @param varbind_id index of the varbind sequence
 * @note called implicitly when the value of an OID is set
 * (updated). It causes a hierarchical update of the length fields
 * in the packet structure.
 */
static void update_varbind_length(int varbind_id){
	int length = 0;
	int delta;
	snmp_tlv_t* varbind_tlv = &s_tlv_tab[varbind_id];

	//add oid and value lengths
	length += s_tlv_tab[varbind_id+1].length + s_tlv_tab[varbind_id+2].length;
	//add oid and value tag and length bytes
	length += 4;
	/*if current length of varbind is 0, must add length to varbinds field
	  including the varbinds tag and length fields */
	if (varbind_tlv->length == 0){
		delta = length + 2;
	}
	//see how the length changed
	else 	{
		delta = length - s_tlv_tab[varbind_id].length;
	}
	update_varbinds_seq_len(delta);
	s_tlv_tab[varbind_id].length = length;
}



/**
 * @brief Marks a varbind as included in the outbound SNMP PDU
 * @param [in] oid_idx index of the varbind's OID section in the packet structure
 * @note recalculates the packet's hierarchical length fields (when appropriate)
 */
static void activate_varbind(int oid_idx){
	int varbind_length;
	int delta;

	if (s_tlv_tab[oid_idx].enabled){
		return;
	}
	//set varbind, oid and value TLV to enabled
	s_tlv_tab[oid_idx-1].enabled = TRUE;	//varbind
	s_tlv_tab[oid_idx].enabled 	= TRUE;	//oid
	s_tlv_tab[oid_idx+1].enabled = TRUE;	//value

	varbind_length = s_tlv_tab[oid_idx-1].length;
	delta = (s_tlv_tab[oid_idx-1].length == 0) ?  varbind_length : varbind_length + 2;
	/*update packet length by removing the varbind's length and
	  the varbind's T and L bytes*/
	update_varbinds_seq_len(delta);
}

/**
 * Updates the length field of the "varbinds" row of the
 * packet structure
 * @param delta value to add to current length (may be negative)
 * @note called implicitly when one of the
 * varbinds is set.
 */
static void update_varbinds_seq_len(int delta){
	int len_size_delta;

	len_size_delta = compute_length_byte_size_delta(s_tlv_tab[SNMP_VARBINDS_ID].length, delta);
	s_tlv_tab[SNMP_VARBINDS_ID].length += delta;
	update_hi_ord_seq_len(delta + len_size_delta);
}

/**
 * @brief Computes how much more (or less) bytes are needed to represent the updated value of a
 * length field (in a TLV sequence).
 * @param [in] old_length the value of the length before the update
 * @param [in] delta the value (may be negative!) which is added to the old length
 * @returns the difference in the number of bytes needed to represent the new length
 * compared to the old length
 */
static int compute_length_byte_size_delta(int old_length, int delta){
	char 	ber_nb[sizeof(int)];
	int 	old_length_nb_bytes;
	int	 	new_length_nb_bytes;

	old_length_nb_bytes = ber_encode_int(old_length, ber_nb);
	if (old_length_nb_bytes == -1){
		return -1;
	}
	new_length_nb_bytes = ber_encode_int(old_length+delta, ber_nb);
	if (new_length_nb_bytes == -1){
		return -1;
	}
	return (new_length_nb_bytes - old_length_nb_bytes);
}

/**
 * Updates the length fields of the "PDU type" and "PDU sequence"
 * rows of the packet structure
 * @param delta value to add to current length (may be negative)
 * @note called implicitly when one of the
 * varbinds is set.
 */
static void update_hi_ord_seq_len(int delta){
	int len_size_delta;

	len_size_delta = compute_length_byte_size_delta(s_tlv_tab[SNMP_PDU_TYPE_ID].length, delta);
	s_tlv_tab[SNMP_PDU_TYPE_ID].length += delta;
	s_tlv_tab[SNMP_PACKET_SEQ_ID].length += (delta + len_size_delta);
}

/**
 * Sets the value field of a TLV structure.
 * If the value's data type is an INTEGER type, the value is
 * converted to a byte representation before being set.
 * @param [in] tlv_id index of the TLV structure in the packet structure
 * @param [in] data_type type of data of the value (BER encoded)
 * @param [in] src_buf STRING (NULL terminated!) containing the value
 * @return 0 if successful, -1 if error
 */
static int set_param_value(int tlv_id, char data_type, char* src_buf){
	snmp_tlv_t*		value_tlv = &s_tlv_tab[tlv_id];
	char			tmp_hex_str		[SNMP_TLV_VALUE_MAX_SIZE+1];
	char			tmp_hex_bytes	[SNMP_TLV_VALUE_MAX_SIZE+1];
	int				value;
	int 			length;

	/*if value data type is integer, must convert
	  from string representation to bytes */
	if (data_type == BER_INTEGER){
		value = atoi(src_buf);
		sprintf(tmp_hex_str, "%02x", value);
		net_conv_str_to_bytes(tmp_hex_str, tmp_hex_bytes, SNMP_TLV_VALUE_MAX_SIZE, &length);
		//make buf point to the bytes representation
		src_buf = tmp_hex_bytes;
	}
	else{
		//the value is a string
		length = strlen(src_buf);
	}
	//truncate value is too large
	length = (length > SNMP_TLV_VALUE_MAX_SIZE) ? SNMP_TLV_VALUE_MAX_SIZE : length;
	memcpy(value_tlv->value, src_buf, length);
	value_tlv->length = length;
	return 0;
}

/**
 * @brief Gets index of the OID row (in the packet structure table)
 * for a parameter in the packet structure table
 * @param [in] param_id ID of the parameter
 * @return OID index of the parameter or -1 if parameter not found
 */
static int get_param_oid_index(int param_id){
	int index;

	if ((index = snmp_data_m_oid_get_param_index(param_id)) == -1){
		return -1;
	}
	return (SNMP_NB_DEFAULT_TLV_ELEMS - 1) + (index+1) * 3 - 1;
}



/**
 * @brief Create SNMP PDU
 * @param [out] pdu_size size of the assembled packet
 * @return reference to assembled packet if no errors, NULL otherwise
 * @note uses globals 's_pdu_buf' and 's_tlv_tab'
 */
static char* assemble_packet(int* pdu_size){
	char* 			p			= s_pdu_buf;
	snmp_tlv_t*		tlv 		= s_tlv_tab;
	char			tmp[sizeof(int)];
	int				size;

	while(tlv->tag){
		//enabled
		if (!tlv->enabled){
			tlv++;
			continue;
		}
		//tag
		*p = tlv->tag;
		p++;
		//length
		size = ber_encode_int(tlv->length, tmp);
		memcpy(p, tmp, size);
		p += size;
		//value (for sequence fields, value is NULL!)
		if (tlv->value){
			//value is in BER format, so just copy it
			memcpy(p, tlv->value, tlv->length);
			p += tlv->length;
		}
		tlv++;
	}
	*pdu_size = p - s_pdu_buf;
	return s_pdu_buf;
}

/**
 * @brief Sends SNMP PDU
 */
void snmp_struct_send_trap(int trap_type_index){
	char*	pdu;
	int 	pdu_size;
	int		dest_port = SNMP_TRAP_PORT;

	if(!snmp_platf_is_trap_allowed(trap_type_index))
	{
		TRACE(TRACE_INFO, __FILE__, __LINE__, "Flood protection triggered (trap aborted)");
	}
	else
	{
		snmp_platf_pre_trap_ops		(trap_type_index);

		snmp_extract_params		(trap_type_index);
		pdu = assemble_packet		(&pdu_size);
#ifdef SNMP_SEC_ON
		if (s_security_enabled){
			dest_port = SNMP_SECURE_TRAP_PORT;
			pdu = sec_secure_packet	(s_pdu_buf, pdu_size, s_pdu_buf_encypt, &pdu_size);
		}
#endif
	if (s_send_to_dns){
		sock_send_to (s_socket, pdu, pdu_size, s_dest_host_dns, dest_port);
	}
	if (s_send_to_ip){
		sock_send_to (s_socket, pdu, pdu_size, s_dest_host_ip, dest_port);
	}
	TRACE(TRACE_INFO, __FILE__, __LINE__, "Dump of outgoing packet:");
	SHOW_HEX_DUMP				(pdu, pdu_size, 0);

		snmp_platf_post_trap_ops	(trap_type_index);
	}
}

#ifdef DIAG_DEBUG

/**
 * Prints packet structure to std out
 */
void dump_packet_struct(){
	snmp_tlv_t* 	tlv = s_tlv_tab;
	char	buf[SNMP_TLV_VALUE_MAX_SIZE*3+1];
	int		i = 0;

	printf("ID\tENAB\tTAG\tLENGTH\tVALUE\t\t\t\t\tSTRING\n");
	printf("--\t----\t---\t------\t-----\t\t\t\t\t------\n");
	while(tlv->tag){
		printf("%d\t", i);
		printf("%d\t", tlv->enabled);
		printf("%02x\t", (unsigned char)tlv->tag);
		printf("%02x\t", tlv->length);
		if (!tlv->value || tlv->length == 0){
			strcpy(buf, "NULL");
			printf("%s\n", buf);
		}
		else{
			show_hex_bytes(buf, tlv->value, tlv->length);
			printf("%s", buf);
			if (tlv->tag == BER_OCTET_STR){
				show_hex_string(buf, tlv->value, tlv->length);
				printf("\t\t\t\t%s", buf);
			}
			printf("\n");
		}
		tlv++;
		i++;
	}
	printf("\n");
}

#else

void dump_packet_struct(){
	;
}

#endif // DIAG_DEBUG

#ifdef _TEST_

/**
 *
 *
void test_choose_dest_ip_addr(){
	char dest_ip [32];

	s_preffer_ip_over_fqdn = TRUE;
	choose_dest_ip_addr("www.nds.com", S_TCP, "80", dest_ip);
	CU_ASSERT_NSTRING_EQUAL(dest_ip, snmp_conf_get_ip_addr(), strlen(snmp_conf_get_ip_addr()));

	s_preffer_ip_over_fqdn = FALSE;
	choose_dest_ip_addr("www.nds.com", S_TCP, "80", dest_ip);
	CU_ASSERT_NSTRING_EQUAL(dest_ip, "66.252.139.154", 14);
}*/

void test_init_dest_dns(){
	char dest_dns [64];
	int rc;

	strcpy(dest_dns, "www.nds.com");
	rc = init_dest_dns(dest_dns);
	CU_ASSERT_NSTRING_EQUAL(s_dest_host_dns, "66.252.139.154", 14);
	CU_ASSERT_TRUE(rc);

	strcpy(dest_dns, "www.notvalid.info");
	rc = init_dest_dns(dest_dns);
	CU_ASSERT_FALSE(rc);
}

/**
 *
 */
void test_init_dest_ip(){
	char dest_ip [64];
	int rc;

	strcpy(dest_ip, "0.0.0.0");
	rc = init_dest_ip(dest_ip);
	CU_ASSERT_FALSE(rc);

	strcpy(dest_ip, "66.252.139.154");
	rc = init_dest_ip(dest_ip);
	CU_ASSERT_TRUE(rc);
}

#endif // _TEST_
