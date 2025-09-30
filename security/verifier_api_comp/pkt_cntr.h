#ifndef H_PKT_CNTR
#define H_PKT_CNTR


/******************** TYPE DEFINITIONS ****************************************/

typedef enum _PKT_COUNTER_ACQUISITION_STATUS
{
	PKT_COUNTER_ACQUISITION_STATUS_OK = 0,
	PKT_COUNTER_ACQUISITION_STATUS_ERROR,
	PKT_COUNTER_ACQUISITION_STATUS_DEVICE_NOT_RUNNING,
	PKT_COUNTER_ACQUISITION_STATUS_DEVICE_NOT_INITIALIZED
} PKT_COUNTER_ACQUISITION_STATUS;

/* parameters for */
#define PKT_COUNTER_ACQ_POLARITY_DESC_TAG    1
#define PKT_COUNTER_ACQ_POLARITY_ODD         1
#define PKT_COUNTER_ACQ_POLARITY_EVEN        2
#define SIZEOF_PKT_COUNTER_ACQ_POLARITY_DESC 3
/*
	This type is used for getting a packet number from Metadata in order for storing PECMS, in case
	there is no ICAM to supply the PECM's packet number.

	1. if rasp was started with the requested xconnection- 
		it will return the last saved number in meta_ver and PKT_COUNTER_ACQUISITION_STATUS_OK
	2. if rasp was not started yet or already stopped - but the requested xconnection is known by Metadata-
		return 0xffffffff_ffffffff (as it is done with real RASP packet counting) 
		and PKT_COUNTER_ACQUISITION_STATUS_DEVICE_NOT_RUNNING (legal scenario)
	3. in case no rasp was found:
		return 0xffffffff_ffffffff and PKT_COUNTER_ACQUISITION_STATUS_DEVICE_NOT_INITIALIZED
	4. In case of general error: 
		return 0xffffffff_ffffffff and PKT_COUNTER_ACQUISITION_STATUS_ERROR

	x_connection			
	pack_counter_buf		buffer that will contain the packet number, Should be allocated by the caller
	buf_size				the array size (refers to pack_counter_buf) = 8
    *additional_data		returns TLV descriptors with additional data
    additional_data_len		length of additional data
    
    Currently, the following data is returned in additional data structure:
        Tag: PKT_COUNTER_ACQ_POLARITY_DESC_TAG
        Length: 1 byte
        Data: PKT_COUNTER_ACQ_POLARITY_ODD or PKT_COUNTER_ACQ_POLARITY_EVEN
    
*/
typedef PKT_COUNTER_ACQUISITION_STATUS PACKET_COUNTER_ACQUISITION_TYPE (
											NDS_ULONG x_connection,
											NDS_BYTE  *pack_counter_buf,  /* MSB format */
											NDS_ULONG buf_size,
											NDS_BYTE  *additional_data,
											NDS_ULONG additional_data_len);


/******************** GLOBAL FUNCTION PROTOTYPES ******************************/

/*	
	Metadata will call this registration function once during init time for 
	registering to packet counter acquisition.
	Verifier will call the callback function whenever it requires a packet number

	fnPacketCounterAcquisition		Callback function
	*additional_data				for future use, should be NULL
	additional_data_len				for future use, Should be 0

	Should return:
		STATUS_OK	in case of success
		STATUS_FAIL	in case of failure
*/
NDS_STATUS PKT_COUNTER_ACQ_RegPacketCounterAcquisition (
										PACKET_COUNTER_ACQUISITION_TYPE		fnPacketCounterAcquisition,
										NDS_BYTE							*additional_data,
										NDS_ULONG							additional_data_len);

#endif /*H_PKT_CNTR*/

