#ifndef _CWENCRYP_H_
#define _CWENCRYP_H_


/* The following are descriptor tags for the chip properties structure */
#define	CHIP_TYPE_DSCR_TAG		    0x11	
#define CHIP_ID_DSCR_TAG            0x12
#define HASH_KEY_DSCR_TAG           0x13
#define KEY_LADDER_DEPTH_DSCR_TAG   0x14
#define ENABLE_FLAGS_DSCR_TAG       0x15

/* The following are descriptor tags for the descrambling key structure */
#define CLEAR_CW_DSCR_TAG          0x01
#define ENCRYPTED_CW_DSCR_TAG      0x02
#define ENCRYPTED_KEY_DSCR_TAG     0x03
#define ENCRYPTION_SCHEME_DSCR_TAG 0x04


#define CA_INFO_NOT_AVAILABLE                        7
#define CA_INSUFFICIENT_BUFFER                       8
#define CA_SCHEME_NOT_SUPPORTED                      9
#define CA_FUNCTIONALITY_NOT_AVAILABLE_UNTIL_RESTART 10
#define CA_FUNCTIONALITY_PERMANENTLY_NOT_AVAILABLE	 11
#define CA_FEATURE_NOT_SUPPORTED                     12

#define KEY_IN_BOX              1

/* Add this for ease to shift the value */
#define CTRL_ENCRYPTION_SUPPORT_SHIFT 				0
#define CTRL_ENCRYPTION_PERMANENTLY_FORCED_SHIFT 	1
#define CTRL_ENCRYPTION_FORCED_UNTIL_RESET_SHIFT 	2
#define JTAG_PASSWORD_ENABLED_SHIFT 				3
#define BOOTROM_ENABLED_SHIFT 						4
#define DATA_ENCRYPTION_SUPPORTED_SHIFT			5
#define SPARE_1_SHIFT 								6
#define SPARE_2_SHIFT 								7

/* BSYT: Modify this for ease to use the previous shift */
#define CTRL_ENCRYPTION_SUPPORT				1<<CTRL_ENCRYPTION_SUPPORT_SHIFT
#define CTRL_ENCRYPTION_PERMANENTLY_FORCED	1<<CTRL_ENCRYPTION_PERMANENTLY_FORCED_SHIFT
#define CTRL_ENCRYPTION_FORCED_UNTIL_RESET	1<<CTRL_ENCRYPTION_FORCED_UNTIL_RESET_SHIFT
#define JTAG_PASSWORD_ENABLED					1<<JTAG_PASSWORD_ENABLED_SHIFT
#define BOOTROM_ENABLED						1<<BOOTROM_ENABLED_SHIFT
#define DATA_ENCRYPTION_SUPPORTED				1<<DATA_ENCRYPTION_SUPPORTED_SHIFT
#define SPARE_1									1<<SPARE_1_SHIFT
#define SPARE_2									1<<SPARE_2_SHIFT

/*
#define CTRL_ENCRYPTION_SUPPORT             1<<0
#define CTRL_ENCRYPTION_PERMANENTLY_FORCED  1<<1
#define CTRL_ENCRYPTION_FORCED_UNTIL_RESET  1<<2
#define JTAG_PASSWORD_ENABLED               1<<3
#define BOOTROM_ENABLED                     1<<4
#define	DATA_ENCRYPTION_SUPPORTED           1<<5
#define	SPARE_1                             1<<6  // must be 0
#define	SPARE_2                             1<<7  // must be 0
*/

#define ENCRYPT_IN_PARAMS_DSCR_TAG 0x0a 
#define MAX_AUX_LEN 10

/* BSYT: Already defined in catest.h
enum {
  TID_ECM_EVEN = 0x80,
  TID_ECM_ODD,
};
*/

enum {
	POLARITY_CLEAR = 0,
	POLARITY_ODD,
	POLARITY_EVEN
};


NDS_STATUS XHDICA_GetChipProperties(NDS_ULONG hw_module_id, 
                                    unsigned int chip_prop_length, 
                                    unsigned int *actual_chip_prob_length, 
                                    NDS_BYTE *chip_properties,
									void *auxiliary_data);

NDS_STATUS XHDICA_SetControlWord(NDS_ULONG x_connection, 
                                 NDS_USHORT descrambler_num, 
                                 unsigned int control_data_length, 
                                 NDS_BYTE *control_data, 
                                 unsigned int polarity_control);


NDS_STATUS XHDICA_GetSerializationInfo(unsigned int	info_type,
                                       unsigned int	serialization_data_len, 
                                       unsigned int	*actual_serialization_data_len,
                                       NDS_BYTE	*serialization_data);


NDS_STATUS XHDICA_GetResponseToChallenge (NDS_BYTE * nonce, 
										  NDS_BYTE nonce_length,
										  int descrambling_key_length, 
										  NDS_BYTE *descrambling_key_descrip, 
										  NDS_BYTE * response , 
										  NDS_BYTE * response_length);


NDS_STATUS XHDICA_EncryptData(void *encrypt_in_params,
							  unsigned int   *out_data_buf_len,
							  NDS_BYTE       *out_data_buf);


#endif
