#ifndef __NDS_CA_DEFS_H__
#define __NDS_CA_DEFS_H__

#include "nds_ca_types.h"
#include "np_defs.h"

/*! \file nds_ca_defs.h
	
    \brief CA internal Data Types.
    	  	 
*/

#define DEVICE_SOFTWARE_VERSION 1 /*!< software version*/
#define CA_EMM_SESSION 0xffff  	/*!< EMM session id*/
#define MAX_DEVICE_ID 128  /*!<  Maximum length of device ID */
#define CA_RETURN_ON_FAIL(x) {int res; res=x; if (res) return (CA_STATUS)res;} /*!< Return on Fail macro*/





	/*!
		\struct CA_IPV4
		\brief IPv4 IP Port pair definition
		
	*/
typedef struct{
	CA_BYTE ip[4]; /*!< 4 bytes IP address*/
	CA_INT32 port; /*!< port */
} CA_IPV4;

	/*!
		\struct CA_IPV6
		\brief IPv6 IP Port pair definition

	*/
typedef struct{
	CA_BYTE ip[6]; /*!< 6 bytes IP address*/
	CA_INT32 port; /*!< port */
} CA_IPV6;


/*!
\struct CA_SDP
\brief SDP data. contains data pointer and data size
*/
typedef struct{
	CA_BYTE * sdp_data; /*!< data pointer*/
	CA_INT32 sdp_data_size; /*!< size */
} CA_SDP;	



typedef void* CAHANDLE; 				/*!< CA Module handle*/
typedef CA_UINT32 CA_SESSION_ID; 		/*!< CA Session Id */
typedef CA_UINT16 CA_ECM_SESSION_ID; 	/*!< ECM Session Id*/
typedef CA_INT32 CA_MEDIA_STREAM_ID; 	/*!< Media Stream Id */
typedef CA_UINT16 CA_KMS_ID; 			/*!< Key Stream Id */
typedef CA_UINT16 CA_OPERATOR_ID; 	/*!< CA Operator Id*/
typedef CA_UINT32 CA_CAS_ID ; 			/*!< CA system  Id*/	

/*!
	\enum CA_CHANNEL_DATA_TYPE
	\brief Data type
	
The #CA_CHANNEL_DATA_TYPE is used to add a channel 	
or to retrieve some info regarding the channel 
*/
typedef enum 
{
	/*!
			 Used to give an SDP file to CA. 
			 The CA Module will find appropriate ECM streams 
			 from the SDP file and tune to receive ECMs.
	*/
	eCDT_SDP,
	/*!
				The ESG already has the IP address of the 
				ECM stream (it is limited to one ECM stream per channel).
	*/
	eCDT_DIRECT_IPV4,   
	/*!
	Denotes proprietary data which can contain channel ID, 
	for example. It is useful when the ESG needs to know 
	the CA Status of a channel before actually tuning to the channel.
	*/    
	eCDT_QUERY,
	/*!
	The ECM will arrive out-of-band.
	*/
	eCDT_ECM_OOB,
	/*!
	T-DMB System.
	*/
	eCDT_ECM_DMB
} CA_CHANNEL_DATA_TYPE;

/*!
\struct CA_QUERY
\brief CA Query data. stucture contains data pointer and length
*/
typedef struct{
	CA_BYTE* data; /*!< data pointer*/
	CA_INT32 data_len;/*!< size */
} CA_QUERY;


/*!	
	\enum CA_DMB_DATA_TYPE
	\brief Indicating T-DMB CA Mode
	
*/
typedef enum {
	eDDT_SUB_CHANNEL, 	/*!<Sub Channel CA mode*/
	eDDT_DATA_GROUP,    /*!< Data Group CA mode */   
	eDDT_MOT 		/*!< MOT CA mode*/
} CA_DMB_DATA_TYPE;

/*!	
	\struct CA_DMB
	\brief data sent in the #CA_CHANNEL_DATA in T-DMB sytem
*/
typedef struct {
	CA_DMB_DATA_TYPE type;  	/*!< CA mode Type #CA_DMB_DATA_TYPE*/
	CA_UINT32 context; 	 	/*!< Equivalent  to Service Identifier in T-DMB systems*/
}CA_DMB;


/*!
\struct CA_CHANNEL_DATA
\brief CA channel data. Contains channel data type and channel data
*/
typedef struct{
	CA_CHANNEL_DATA_TYPE type; /*!< #CA_CHANNEL_DATA_TYPE */
	union {
		
		CA_SDP sdp; 	/*!< #CA_SDP */
		CA_IPV4 ipv4;	/*!< #CA_IPV4 */
		CA_QUERY query;/*!< #CA_QUERY*/
		CA_DMB dmb;	/*!< #CA_DMB */
	}data;	/*!< ECM data*/
} CA_CHANNEL_DATA;


/*!
	\enum CA_CHANNEL_STATUS
	\brief Channel status callback return values
	
The procedure for tuning to a channel may take a relatively long time
due to network considerations. To prevent blocking the callback function, 
#fChannelStatusEvent, is used. The #fChannelStatusEvent is passed as an 
argument to the CA_AddChannel function. For example if an application calls 
CA_AddChannel on the Movie Channel for an end-user who is not authorized 
for the Movie Channel, CA Module will return eCSTAT_DENIED. For an authorized 
channel, the callback will be returned with eCSTAT_ALLOWED. 
*/
typedef enum{
	eCSTAT_ALLOWED, /*!< Access allowed*/
	eCSTAT_DENIED,	/*!< Access denied*/
	eCSTAT_CLEAR,		/*!< Content in clear*/
	eCSTAT_UNKNOWN,	/*!< Status unknown*/
    eCSTAT_IMPROVE_SECURITY /*!<  iase agent is in software mode and content is authorized only for SD \ SIM solution */
} CA_CHANNEL_STATUS ;

/*!
	\enum CA_COMMAND_TYPE
	\brief comand type for channel entitlement change
	
*/
typedef enum {
	eCOM_ADD,  /*!< Add entitlement for a channel */
	eCOM_UPDATE, /*!< Update entitlement for a channel */
	eCOM_REMOVE /*!< Remove entitlement */
} CA_COMMAND_TYPE;


/*!
	\enum CA_ENTITLEMENT_DATA_TYPE
	\brief CA entitlement data source type
*/
typedef enum 
{
	eEDT_SDP,		/*!< raw SDP file. The CA Module will find appropriate EMM streams from SDP file and tune to receive EMM. */
	eEDT_DIRECT_IPV4, /*!< Data buffer pointer will identify CA_IPV4 struct*/
	eEDT_EMM_OOB, /*!< EMM will be passed to CA Module Out-of-band*/
	eEDT_DMB 		/*!< EMM in T-DMB system will be passed VIA CA Reciver API*/
} CA_ENTITLEMENT_DATA_TYPE;

/*!	
	\struct CA_ENTITLEMENT_DATA
	\brief entitlement data structure
*/
typedef struct{
	CA_ENTITLEMENT_DATA_TYPE type; /*!< source type*/
	union {
		CA_IPV4 ipv4;	/*!< #CA_IPV4 */
		CA_IPV6 ipv6;	/*!< #CA_IPV6 */
		CA_SDP sdp;	/*!< #CA_SDP */	
	}data;  			/*!< EMM data*/
} CA_ENTITLEMENT_DATA;

/*!	
	\enum CA_ENCRYPTION_TYPE
	\brief Media stream source type 
*/
typedef enum 
{
	eET_ISMACryp, 		/*!< ISMACryp*/
	eET_IPSEC,   		/*!< IPSec*/   
	eET_SRTP,			/*!< SRTP*/
	eET_NONE			/*!< None - Clear data*/
} CA_ENCRYPTION_TYPE;


/*!	
	\enum CA_ISMACRYP_VERSION
	\brief enum indicating ISMACRYP version 
	

*/

typedef enum 
{
	eISMA_1_0,
	eISMA_1_1
}CA_ISMACRYP_VERSION;


/*!	
	\enum CA_APPLICATION_EVENT
	\brief These values may be returned by CA Application callback 
	
To provide a method for the CA Module to notify applications regarding changes
in CA state, the #fApplicationEvent callback type may be used. 
Application that initiates CA operations uses this callback to receive CA Module events.
This callback is used, for example, when the CA cannot 
communicate with SIM/smart card, when descrambling is 
started/stopped and so forth
*/
typedef enum 
{
	eAE_EMM_RECEIVED,			/*!< Indicates EMM reception*/
	eAE_ECM_RECEIVED,			/*!< Indicates ECM reception*/
	eAE_CARD_DATA_CHANGED,/*!< There were some changes in smart card */ 	
	eAE_CA_MODULE_READY,	/*!< CA Module initialized and ready */
	eAE_CA_START_DESCRAMBLING,/*!< CA Module has key and has started descrambling */
	eAE_CA_STOP_DESCRAMBLING,/*!< CA Module stopped descrambling */
	eAE_CARD_REMOVED ,    /*!< Card removed */
	eAE_CARD_READY,       /*!< Card ready: the smart card is ready for operation */
	eAE_CARD_FAILURE,     /*!< Card failure: the card does not answer at all */
	eAE_CARD_INVALID,     /*!< Card invalid: the inserted card is not a viewing card */
	eAE_CARD_CLOSED,      /*!< Card failed on the authentication */
	eAE_CARD_TRANSITION,  /*!< New smart card in preparation stage */
	eAE_CARD_INSERTED,     /*!< The viewing card in inserted and it gets prepared to work */
	eAE_PO_THRESHOLD,    /*!< Card credit threshold is reached */
	eAE_RAW_VERIFIER_EVENT, /*!< Raw verifier event in extended data (see N3-T009) */
	eAE_NOT_ACTIVATED ,  /*!< IN DMB indicates device not Activated  */
	eAE_SUCCESSFUL_ACTIVATION , /*!< DMB - indicates a successful activation */
	eAE_RENEWAL_NEEDED , 	/*!< In T-DMB this indicates that a renewal is needed */
	eAE_SHOW_OSD    /*!< Display OSD according to extended data structure of extended data is defined per project */
} CA_APPLICATION_EVENT;

/*!
	\fn fApplicationEvent
	\brief application event callback
	
Please refer to #CA_APPLICATION_EVENT description for details	
*/
typedef CA_INT32 (*fApplicationEvent)(CA_APPLICATION_EVENT event, void* private_data, CA_INT32 private_data_size );


/*!
	\fn fChannelStatusEvent
	\brief channel status event callback
	
Please refer to #CA_CHANNEL_STATUS description for details	

*/
typedef CA_INT32 (*fChannelStatusEvent)(CA_SESSION_ID session_id, 
																				CA_MEDIA_STREAM_ID stream_id, 
																				CA_CHANNEL_STATUS status, 
																				void* private_data);

/*!	
	\enum CA_CARD_TYPE
	\brief These values contain the different  "card" types
	
When application call back is called in a system such as T-DMB where multi card can be present 
This type is to indicate for  which card type the call is made
*/

typedef enum {
	eCCT_SIM ,	/*!<  SIM Card Type*/	
	eCCT_SD, 	/*!<  SD Card Type*/	
	eCCT_SW		/*!<  Software Card Type*/	
} CA_CARD_TYPE;

/*!	
	\struct CARD_EXTND_DATA
	\brief entitlement data structure

When a application callback with a Card related event is made then 
ev_extnd_data is a pointer to such a structure 
*/

typedef struct {
	CA_CARD_TYPE	card_type;						/*!<  #CA_CARD_TYPE*/	
	CA_INT32		nds_device_id_len;				/*!< Actual length of device ID   */
	CA_BYTE		nds_device_id[MAX_DEVICE_ID];		/*!<  NDS device ID */
} CARD_EXTND_DATA;








#endif // __NDS_CA_DEFS_H__
