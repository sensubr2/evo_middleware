/////////////// C style DES for testing

#ifdef __cplusplus
	extern "C" {
#else //__cplusplus
	typedef int bool;
   enum {false = 0, true = 1};
#endif //__cplusplus

void UTIL_DES_SetKey (const unsigned char keys[], unsigned char keys_table[], bool multi);
void UTIL_DES_EncryptBlock (unsigned char block[], unsigned long block_len,
									 const unsigned char keys_table[], bool multi, bool chaining);
void UTIL_DES_DecryptBlock (unsigned char block[], unsigned long block_len,
									 const unsigned char keys_table[], bool multi, bool chaining);

#ifdef __cplusplus
} //extern "C"
#endif //__cplusplus

