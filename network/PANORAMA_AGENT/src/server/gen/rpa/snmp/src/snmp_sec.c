/******************************************************************************
	Copyright 	: NDS 2010. All rights reserved.
	Author 		: Ovidiu BELDIE
	Purpose 	: SNMP security utilities
	Created		: 25/02/2010
******************************************************************************/
#ifdef SNMP_SEC_ON
#include <stdio.h>
#include "snmp_sec.h"
#include "utils.h"
#include "util_dump.h"
#include "util_net.h"
#include "aes.h"
#include "rsa.h"
#ifdef _TEST_
#include "CUnit/Basic.h"
#endif

#define SEC_AES_KEY_SIZE_BITS		128
#define SEC_AES_KEY_SIZE_BYTES		(SEC_AES_KEY_SIZE_BITS/8)
#define	SEC_RAND_FILE_NAME			"/dev/urandom"
#define	SEC_AES_INIT_VEC			"\xe8\xb4\x8e\x34\x6f\x69\x3d\xff\x4b\x89\xf5\x2b\x04\x5a\x07\x59"
#define SEC_ENCRYPT					1
#define SEC_DECRYPT					0
#define SEC_RSA_KEY_SIZE_BYTES		128

static unsigned char n[] =
"\x00\xBB\xF8\x2F\x09\x06\x82\xCE\x9C\x23\x38\xAC\x2B\x9D\xA8\x71"
"\xF7\x36\x8D\x07\xEE\xD4\x10\x43\xA4\x40\xD6\xB6\xF0\x74\x54\xF5"
"\x1F\xB8\xDF\xBA\xAF\x03\x5C\x02\xAB\x61\xEA\x48\xCE\xEB\x6F\xCD"
"\x48\x76\xED\x52\x0D\x60\xE1\xEC\x46\x19\x71\x9D\x8A\x5B\x8B\x80"
"\x7F\xAF\xB8\xE0\xA3\xDF\xC7\x37\x72\x3E\xE6\xB4\xB7\xD9\x3A\x25"
"\x84\xEE\x6A\x64\x9D\x06\x09\x53\x74\x88\x34\xB2\x45\x45\x98\x39"
"\x4E\xE0\xAA\xB1\x2D\x7B\x61\xA5\x1F\x52\x7A\x9A\x41\xF6\xC1\x68"
"\x7F\xE2\x53\x72\x98\xCA\x2A\x8F\x59\x46\xF8\xE5\xFD\x09\x1D\xBD"
"\xCB";

static unsigned char e[] = "\x11";

static unsigned char d[] =
"\x00\xA5\xDA\xFC\x53\x41\xFA\xF2\x89\xC4\xB9\x88\xDB\x30\xC1\xCD"
"\xF8\x3F\x31\x25\x1E\x06\x68\xB4\x27\x84\x81\x38\x01\x57\x96\x41"
"\xB2\x94\x10\xB3\xC7\x99\x8D\x6B\xC4\x65\x74\x5E\x5C\x39\x26\x69"
"\xD6\x87\x0D\xA2\xC0\x82\xA9\x39\xE3\x7F\xDC\xB8\x2E\xC9\x3E\xDA"
"\xC9\x7F\xF3\xAD\x59\x50\xAC\xCF\xBC\x11\x1C\x76\xF1\xA9\x52\x94"
"\x44\xE5\x6A\xAF\x68\xC5\x6C\x09\x2C\xD3\x8D\xC3\xBE\xF5\xD2\x0A"
"\x93\x99\x26\xED\x4F\x74\xA1\x3E\xDD\xFB\xE1\xA1\xCE\xCC\x48\x94"
"\xAF\x94\x28\xC2\xB7\xB8\x88\x3F\xE4\x46\x3A\x4B\xC8\x5B\x1C\xB3"
"\xC1";

static unsigned char p[] =
"\x00\xEE\xCF\xAE\x81\xB1\xB9\xB3\xC9\x08\x81\x0B\x10\xA1\xB5\x60"
"\x01\x99\xEB\x9F\x44\xAE\xF4\xFD\xA4\x93\xB8\x1A\x9E\x3D\x84\xF6"
"\x32\x12\x4E\xF0\x23\x6E\x5D\x1E\x3B\x7E\x28\xFA\xE7\xAA\x04\x0A"
"\x2D\x5B\x25\x21\x76\x45\x9D\x1F\x39\x75\x41\xBA\x2A\x58\xFB\x65"
"\x99";


static unsigned char q[] =
"\x00\xC9\x7F\xB1\xF0\x27\xF4\x53\xF6\x34\x12\x33\xEA\xAA\xD1\xD9"
"\x35\x3F\x6C\x42\xD0\x88\x66\xB1\xD0\x5A\x0F\x20\x35\x02\x8B\x9D"
"\x86\x98\x40\xB4\x16\x66\xB4\x2E\x92\xEA\x0D\xA3\xB4\x32\x04\xB5"
"\xCF\xCE\x33\x52\x52\x4D\x04\x16\xA5\xA4\x41\xE7\x00\xAF\x46\x15"
"\x03";

static unsigned char dmp1[] =
"\x54\x49\x4C\xA6\x3E\xBA\x03\x37\xE4\xE2\x40\x23\xFC\xD6\x9A\x5A"
"\xEB\x07\xDD\xDC\x01\x83\xA4\xD0\xAC\x9B\x54\xB0\x51\xF2\xB1\x3E"
"\xD9\x49\x09\x75\xEA\xB7\x74\x14\xFF\x59\xC1\xF7\x69\x2E\x9A\x2E"
"\x20\x2B\x38\xFC\x91\x0A\x47\x41\x74\xAD\xC9\x3C\x1F\x67\xC9\x81";

static unsigned char dmq1[] =
"\x47\x1E\x02\x90\xFF\x0A\xF0\x75\x03\x51\xB7\xF8\x78\x86\x4C\xA9"
"\x61\xAD\xBD\x3A\x8A\x7E\x99\x1C\x5C\x05\x56\xA9\x4C\x31\x46\xA7"
"\xF9\x80\x3F\x8F\x6F\x8A\xE3\x42\xE9\x31\xFD\x8A\xE4\x7A\x22\x0D"
"\x1B\x99\xA4\x95\x84\x98\x07\xFE\x39\xF9\x24\x5A\x98\x36\xDA\x3D";

static unsigned char iqmp[] =
"\x00\xB0\x6C\x4F\xDA\xBB\x63\x01\x19\x8D\x26\x5B\xDB\xAE\x94\x23"
"\xB3\x80\xF2\x71\xF7\x34\x53\x88\x50\x93\x07\x7F\xCD\x39\xE2\x11"
"\x9F\xC9\x86\x32\x15\x4F\x58\x83\xB1\x67\xA9\x67\xBF\x40\x2B\x4E"
"\x9E\x2E\x0F\x96\x56\xE6\x98\xEA\x36\x66\xED\xFB\x25\x79\x80\x39"
"\xF7";


/**
 * ! The Initialization Vector changes during encryption !
 */
static char		s_init_vector	[SEC_AES_KEY_SIZE_BYTES];

static void 	set_priv_key		(RSA* key);
static void 	set_pub_key			(RSA* key);

static int 		get_session_key		(char* sess_key);

static int 		encrypt_aes			(char* input, char* output, int buffer_length, char* session_key);
static int 		decrypt_aes			(char* input, char* output, int buffer_length, char* session_key);

static int 		pub_encrypt_rsa		(char* input, char* output, int buffer_length);
static int 		priv_decrypt_rsa	(char* input, char* output, int buffer_length);

/******************************************************************************
 * Public functions
 *****************************************************************************/

/**
 * @brief Encrypts SNMP PDU and attaches encrypted session key
 * @param [in] input SNMP PDU in clear
 * @param [in] input_size size of clear SNMP PDU
 * @param [out] output secure outbound PDU
 * @param [out] output_size size of secure outbound PDU
 * @return reference to secure outbound PDU if no errors, NULL otherwise
 * Unit tested
 */
char* sec_secure_packet(char* input, int input_size, char* output, int* output_size){
	char 	session_key [SEC_AES_KEY_SIZE_BYTES];
	char	tmp 		[SEC_RSA_KEY_SIZE_BYTES];
	char*	output_payload;

	net_conv_int_to_bytes_fix_size(input_size, output, sizeof(int));
	output_payload = output + 4;
	get_session_key	(session_key);
	while (input_size % SEC_AES_KEY_SIZE_BYTES != 0){
		input_size++;
	}
	encrypt_aes		(input, output_payload, input_size, session_key);
	pub_encrypt_rsa	(session_key, tmp, SEC_AES_KEY_SIZE_BYTES);
	memcpy			((output_payload+input_size), tmp, SEC_RSA_KEY_SIZE_BYTES);
	*output_size = 4 + input_size + SEC_RSA_KEY_SIZE_BYTES;
	return output;
}

/**
 * @brief Decrypts secured payload, extracting session key and SNMP PDU
 * @param [in] input secured payload
 * @param [in] input_size size of secured payload
 * @param [out] output SNMP PDU in clear
 * @param [out] output_size size of SNMP PDU in clear
 * @return 0 if successful, -1 otherwise
 * Unit tested
 */
int sec_decrypt_packet(char* input, int input_size, char* output, int* output_size){
	char 	session_key [SEC_AES_KEY_SIZE_BYTES];
	char 	tmp 		[SEC_RSA_KEY_SIZE_BYTES];

	memcpy(tmp, (input + (input_size - SEC_RSA_KEY_SIZE_BYTES)), SEC_RSA_KEY_SIZE_BYTES);
	priv_decrypt_rsa(tmp, session_key, SEC_RSA_KEY_SIZE_BYTES);
	*output_size = net_conv_bytes_to_int(input, sizeof(int));
	decrypt_aes(input + sizeof(int), output, *output_size, session_key);
	return 0;
}

/******************************************************************************
 * Private functions
 *****************************************************************************/

/**
 * @brief Generates random session key from /dev/urandom
 * @param [in] sess_key session key
 * @return 0 if successful, -1 otherwise
 * Unit tested.
 */
static int get_session_key(char* sess_key){
	FILE* 	dev_urand;

	memset(sess_key, 0, SEC_AES_KEY_SIZE_BYTES);
	TRY_NOT_EXPECT 	( (dev_urand = fopen(SEC_RAND_FILE_NAME, "r")), 			NULL, 						-1);
	TRY_EXPECT 		(fread(sess_key, 1, (SEC_AES_KEY_SIZE_BYTES), dev_urand), 	(SEC_AES_KEY_SIZE_BYTES),	-2);
	fclose(dev_urand);
	return 0;
}

/**
 * @brief Encrypts a byte sequence using AES
 * @param [in] input sequence to be encrypted
 * @param [out] output result of the encryption
 * @param [int] buffer_length length (in bytes) of the sequence to be encrypted
 * (must be a multiple of the length of the encryption key)
 * @return 0 if successful, -1 otehrwise
 * Unit tested
 */
static int encrypt_aes(char* input, char* output, int buffer_length, char* session_key){
	AES_KEY aes_key;

	memcpy(s_init_vector, SEC_AES_INIT_VEC, SEC_AES_KEY_SIZE_BYTES);
	AES_set_encrypt_key((unsigned char*)session_key, SEC_AES_KEY_SIZE_BITS, &aes_key);
	AES_cbc_encrypt((unsigned char*)input,
					(unsigned char*)output,
					(unsigned long)	buffer_length,
									&aes_key,
					(unsigned char*)s_init_vector,
									SEC_ENCRYPT);
	return 0;
}

/**
 * @brief Decrypts a byte sequence encrypted with AES
 * @param [in] input sequence to be decrypted
 * @param [out] output result of the decryption
 * @param [int] buffer_length length of the sequence to be decrypted
 * @return 0 if successful, -1 otehrwise
 * Unit tested
 */
static int decrypt_aes(char* input, char* output, int buffer_length, char* session_key){
	AES_KEY aes_key;

	memcpy(s_init_vector, SEC_AES_INIT_VEC, 16);
	AES_set_decrypt_key((unsigned char*)session_key, SEC_AES_KEY_SIZE_BITS, &aes_key);
	AES_cbc_encrypt((unsigned char*)input,
					(unsigned char*)output,
					(unsigned long)	buffer_length,
									&aes_key,
					(unsigned char*)s_init_vector,
									SEC_DECRYPT);
	return 0;
}

/**
 * @brief Encrypts byte sequence with RSA public key
 * @param [in] input byte sequence to be encrypted
 * @param [out] output encrypted byte sequence
 * @param [in] buffer_length length of byte sequence to be encrypted
 * (length of the AES key)
 * @note output length is greater or equal than the RSA key's length
 * Unit tested
 */
static int pub_encrypt_rsa(char* input, char* output, int buffer_length){
	RSA*	rsa;
	int		rc;

	rsa = RSA_new();
	set_pub_key(rsa);
	rc =  RSA_public_encrypt(buffer_length, (unsigned char*)input, (unsigned char*)output, rsa, RSA_PKCS1_PADDING);
	RSA_free(rsa);
	return rc;
}

/**
 * @brief Decrypts byte sequence with RSA private key
 * @param [in] input byte sequence to be decrypted
 * @param [out] output decrypted byte sequence
 * @param [in] buffer_length length of byte sequence to be decrypted
 * (length of the RSA key)
 */
static int priv_decrypt_rsa(char* input, char* output, int buffer_length){
	RSA*	rsa;
	int		rc;

	rsa = RSA_new();
	set_priv_key(rsa);
	rc = RSA_private_decrypt(buffer_length, (unsigned char*)input, (unsigned char*)output, rsa, RSA_PKCS1_PADDING);
	RSA_free(rsa);
	return rc;
}

/**
 * @brief Sets the public key used for RSA encryption
 * @param [in] key reference to RSA key structure
 */
static void set_pub_key(RSA* key){
	key->n = BN_bin2bn(n, sizeof(n)-1, key->n);
	key->e = BN_bin2bn(e, sizeof(e)-1, key->e);
}

/**
 * @brief Sets the private key used for RSA decryption
 * @param [in] key reference to RSA key structure
 */
static void set_priv_key(RSA* key){
	key->n 		= BN_bin2bn(n, 		sizeof(n)-1, 	key->n);
	key->e 		= BN_bin2bn(e, 		sizeof(e)-1, 	key->e);
	key->d 		= BN_bin2bn(d, 		sizeof(d)-1, 	key->d);
	key->p 		= BN_bin2bn(p, 		sizeof(p)-1, 	key->p);
	key->q 		= BN_bin2bn(q, 		sizeof(q)-1, 	key->q);
	key->dmp1 	= BN_bin2bn(dmp1, 	sizeof(dmp1)-1, key->dmp1);
	key->dmq1 	= BN_bin2bn(dmq1, 	sizeof(dmq1)-1, key->dmq1);
	key->iqmp 	= BN_bin2bn(iqmp, 	sizeof(iqmp)-1, key->iqmp);
}


#ifdef _TEST_

/**
 *
 */
void test_pub_encrypt_rsa(void){
	char	clear		[256];
	char	encrypted	[256];
	char	decrypted	[256];

	strcpy(clear, "testtesttesttest");
	pub_encrypt_rsa	(clear, encrypted, strlen(clear));
	priv_decrypt_rsa (encrypted, decrypted, SEC_RSA_KEY_SIZE_BYTES);
	CU_ASSERT_NSTRING_EQUAL (decrypted, clear, SEC_AES_KEY_SIZE_BYTES);

	memcpy(clear, "\xec\xe2\xd9\x57\x71\xfa\xad\x0e\xe1\x62\x9f\x6f\xa4\x07\xc8\x8f", SEC_AES_KEY_SIZE_BYTES);
	pub_encrypt_rsa	(clear, encrypted, SEC_AES_KEY_SIZE_BYTES);
	priv_decrypt_rsa (encrypted, decrypted, SEC_RSA_KEY_SIZE_BYTES);
	CU_ASSERT_NSTRING_EQUAL (decrypted, clear, SEC_AES_KEY_SIZE_BYTES);
}

/**
 *
 */
void test_get_session_key(void){
	char 	sess_key[SEC_AES_KEY_SIZE_BYTES];
	int		rc;

	rc = get_session_key(sess_key);
	CU_ASSERT_NOT_EQUAL(rc, -1);
	CU_ASSERT_NOT_EQUAL(rc, -2);
}

/**
 *
 */
void test_encrypt_aes(void){
	char	clear		[128];
	char	encrypted	[128];
	char	decrypted	[128];
	char	text		[128];
	int 	text_len;
	char	session_key [SEC_AES_KEY_SIZE_BITS];

	get_session_key(session_key);
	strcpy(text, "testtesttesttest");
	text_len = strlen(text);
	memcpy (clear, text, text_len);
	encrypt_aes (clear, encrypted, text_len, session_key);
	decrypt_aes (encrypted, decrypted, text_len, session_key);
	CU_ASSERT_NSTRING_EQUAL (decrypted, "testtesttesttest", text_len);

	strcpy(text, "this is an AES encryption test");
	text_len = strlen(text);
	memcpy (clear, text, text_len);
	encrypt_aes (clear, encrypted, text_len + 2, session_key);		//2 bytes of padding (total 32)
	decrypt_aes (encrypted, decrypted, text_len + 2, session_key);	//2 bytes of padding (total 32)
	CU_ASSERT_NSTRING_EQUAL (decrypted, "this is an AES encryption test", text_len);
}

/**
 *
 */
void test_sec_secure_packet(void){
	char	clear		[1024];
	int		clear_size;
	char	encrypted	[1024];
	int 	encrypted_size;
	char	decrypted	[1024];
	int 	decrypted_size;

	strcpy(clear, "this is a test of the encryption procedure");
	clear_size = strlen(clear);
	sec_secure_packet(clear, strlen(clear), encrypted, &encrypted_size);
	sec_decrypt_packet(encrypted, encrypted_size, decrypted, &decrypted_size);
	CU_ASSERT_NSTRING_EQUAL(decrypted, clear, strlen(clear));
	CU_ASSERT_EQUAL(decrypted_size, clear_size);

	strcpy(clear, 	"\x00\xBB\xF8\x2F\x09\x06\x82\xCE\x9C\x23\x38\xAC\x2B\x9D\xA8\x71"
					"\xF7\x36\x8D\x07\xEE\xD4\x10\x43\xA4\x40\xD6\xB6\xF0\x74\x54\xF5"
					"\x1F\xB8\xDF\xBA\xAF\x03\x5C\x02\xAB\x61\xEA\x48\xCE\xEB\x6F\xCD"
					"\x48\x76\xED\x52\x0D\x60\xE1\xEC\x46\x19\x71\x9D\x8A\x5B\x8B\x80"
					"\x7F\xAF\xB8\xE0\xA3\xDF\xC7\x37\x72\x3E\xE6\xB4\xB7\xD9\x3A\x25"
					"\x84\xEE\x6A\x64\x9D\x06\x09\x53\x74\x88\x34\xB2\x45\x45\x98\x39"
					"\x4E\xE0\xAA\xB1\x2D\x7B\x61\xA5\x1F\x52\x7A\x9A\x41\xF6\xC1\x68"
					"\x7F\xE2\x53\x72\x98\xCA\x2A\x8F\x59\x46\xF8\xE5\xFD\x09\x1D\xBD"
					"\xCB"		//n
					"\x00\xA5\xDA\xFC\x53\x41\xFA\xF2\x89\xC4\xB9\x88\xDB\x30\xC1\xCD"
					"\xF8\x3F\x31\x25\x1E\x06\x68\xB4\x27\x84\x81\x38\x01\x57\x96\x41"
					"\xB2\x94\x10\xB3\xC7\x99\x8D\x6B\xC4\x65\x74\x5E\x5C\x39\x26\x69"
					"\xD6\x87\x0D\xA2\xC0\x82\xA9\x39\xE3\x7F\xDC\xB8\x2E\xC9\x3E\xDA"
					"\xC9\x7F\xF3\xAD\x59\x50\xAC\xCF\xBC\x11\x1C\x76\xF1\xA9\x52\x94"
					"\x44\xE5\x6A\xAF\x68\xC5\x6C\x09\x2C\xD3\x8D\xC3\xBE\xF5\xD2\x0A"
					"\x93\x99\x26\xED\x4F\x74\xA1\x3E\xDD\xFB\xE1\xA1\xCE\xCC\x48\x94"
					"\xAF\x94\x28\xC2\xB7\xB8\x88\x3F\xE4\x46\x3A\x4B\xC8\x5B\x1C\xB3"
					"\xC1"		//d
					"\0"
			);
	clear_size = strlen(clear);
	sec_secure_packet(clear, strlen(clear), encrypted, &encrypted_size);
	sec_decrypt_packet(encrypted, encrypted_size, decrypted, &decrypted_size);
	CU_ASSERT_NSTRING_EQUAL(decrypted, clear, strlen(clear));
	CU_ASSERT_EQUAL(decrypted_size, clear_size);
	CU_ASSERT_EQUAL(decrypted_size, strlen(clear));
}

#endif // _TEST_
#endif /* ifdef SNMP_SEC_ON */
