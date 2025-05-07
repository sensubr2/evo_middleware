#ifndef __NDS_NP_DEFS_H__
#define __NDS_NP_DEFS_H__

#include "np_types.h"

/*! \file np_defs.h
	
    \brief NDS Porting Layer Data Types.
    	  	 
*/

	/*!
		\enum NP_TRANSPORT_TYPE
		\brief Porting Layer Network Session Type
		
	*/
typedef enum{
	eNP_MCAST_IPV4,	/*!< IPv4*/
	eNP_MCAST_IPV6, /*!< IPv6*/
	eNP_SMS  , /*!< SMS */
	eNP_MCAST_IPV4_LOCAL	,/*!< IPv4 - Transport simulator */
	eNP_TRANSPORT_NONE
} NP_TRANSPORT_TYPE;


	/*!
		\struct NP_IPV4
		\brief IPv4 IP Port pair definition
		
	*/
typedef struct{
	NP_BYTE ip[4]; /*!< 4 bytes IP address*/
	NP_INT32 port; /*!< port */
} NP_IPV4;

	/*!
		\struct NP_IPV6
		\brief IPv6 IP Port pair definition

	*/
typedef struct{
	NP_BYTE ip[6]; /*!< 6 bytes IP address*/
	NP_INT32 port; /*!< port */
} NP_IPV6;



	/*!
		\struct NP_TRANSPORT
		\brief Porting Layer Transport Data Type
		
	*/
typedef struct {
	NP_TRANSPORT_TYPE type; /*!< Transport stream type*/
	union {
		NP_IPV4 ipv4; /*!< IPv4 address*/
		NP_IPV6 ipv6; /*!< IPv6 address*/
	} transport;	/*!< IP address */
} NP_TRANSPORT;

#endif // __NDS_DEFS_H__
