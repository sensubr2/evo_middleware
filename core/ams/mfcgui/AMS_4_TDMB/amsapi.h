/*! \file amsAPI.h
    \brief AMS External API
    This API is intended for software developers responsible for integrating the AMS Engine with other system components in the Mobile handset for TDMB project..
*/

#ifndef AMS_INTERFACE_H
#define AMS_INTERFACE_H

/** An enum type. 
 *  All the functions in the AMS Engine API have the return value type AMSStatus
 */
typedef enum{
	AMS_SUCCESS,		/*!< SUCCESS */
	AMS_FAILURE,		/*!< FAILURE */
	AMS_WRONG_PARAM,	/*!< Wronf parameters */
	AMS_QUEUE_FULL,		/*!< The AMS Queue is full, try later*/
	AMS_NOT_INITIALIZED /*!< AMS was not initialized */
}AMSStatus;

/*! \fn AMSStatus AMS_Event(unsigned char source, unsigned char descriptorTag, void *event)
    \brief Reports an event to the AMS Engine. 

    \param event A void pointer to the payload data (structure). the first byte is a descriptor tag
*/
AMSStatus AMS_Event(void *event);


/*! \fn AMS_Status AMS_Init(unsigned short ID_length, unsigned char* Unique_ID)
    \brief Initialize AMS Engine. 

    \param ID_length Length of the Unique ID buffer.
    \param Unique_ID CA Agent should send a unique ID of the device (SIM, Smart card ID or IMSI).
*/
AMSStatus AMS_Init(unsigned short ID_length, void* Unique_ID);


/*!< AMS Descriptor Tags */
const unsigned char	AMSDescTag_TDMBProg_open = 0x01;	/*!< TDMB Program ON Descriptor Tag */
const unsigned char	AMSDescTag_DVBHProg_open = 0x02;	/*!< DVB-H Program ON Descriptor Tag */
const unsigned char	AMSDescTag_Standby 	 	 = 0x07;	/*!< Standby On/Off Descriptor Tag */

/**
 *	TDMB descriptor
 */

/*! TDMB program ON structure */
typedef struct AMSDesc_TDMBProgramOpen_ {
	unsigned char descriptor_tag; 		/*!< Descriptor tag, MUST be  AMSDescTag_TDMBProg_open */
    unsigned char Sid[4];				/*!< Service Identifier */
    unsigned char SCIdS;				/*!< Service Component Identifier within Service */
} AMSDesc_TDMBProgramOpen;

/**
 *	DVB-H descriptors
 */
  
/*!< AMS Descriptor Tags */
const unsigned char AMS_IPv4 = 0x09;	/*!< IP4 definition */
const unsigned char AMS_IPv6 = 0x0A;	/*!< IP6 definition */

/*! DVB-H program ON structure */
typedef struct AMSDesc_DVBHProgramOpen_ {
	unsigned char descriptor_tag;				/*!< Descriptor tag, MUST be  AMSDescTag_DVBHProg_open */
	unsigned short Transport_stream_id;			/*!<  DVB Transport stream ID */
    unsigned char IP_Destination_Address_Type;	/*!<  IPv4 or IPv6 */
    unsigned char IP_Destination_Address[6];	/*!<  IP address */
    unsigned short IP_Destination_Port;			/*!<  IP port */
} AMSDesc_DVBHProgramOpen;

/**
 *	Generic descriptor
 */
 
/** An enum type. 
 *  Indicates whether the mobile device has entered or left standby mode
 */
typedef enum {
	AMS_STANDBY_ENTER,	/*!< Standby IN */
	AMS_STANDBY_EXIT	/*!< Standby OUT */
} AMSStandbyValue;

/*! Standby structure */
typedef struct AMSDesc_Stdby_ {
	unsigned char descriptor_tag;		/*!< Descriptor tag, MUST be  AMSDescTag_Standby */
	unsigned char standby;				/*!<  Indicates whether the mobile device has entered or left standby mode. ( AMSStrandbyValue) */
} AMSDesc_Stdby;

#endif

