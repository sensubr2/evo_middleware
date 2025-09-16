/*****************************************************************************\
  Copyright (C) 2006  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: Serialization-related bridge functions definitions

  ===========================================================================
	Author: Moshe Pfeffer
\*****************************************************************************/


#ifndef _INC_SERIALIZE_H_
#define _INC_SERIALIZE_H_


/*****************************************************************************\
  \Definitions
\*****************************************************************************/

size_t BRIDGE_Serialize_XLOCATOR(const XLOCATOR *pXlocator, XCHAR *buffer, size_t offset);
/*!<
  \Description: Serializes the XLOCATOR into buffer funArgs based on locator_type field.
  \Parameters:
      \- XLOCATOR *	  : XLOCATOR to be serialized
      \- XCHAR *	  : Buffer in which to place the serialized XLOCATOR
	  \- size_t		  : Offset in the buffer in which to place the serialized XLOCATOR
  \Returns:
      amount of buffer space (number of XCHARs) used to serialize the XLOCATOR.
\*===========================================================================*/

size_t BRIDGE_Deserialize_XLOCATOR(XLOCATOR *pXlocator, XCHAR *buffer, size_t offset);
/*!<
  \Description: Deserializes the XLOCATOR into buffer funArgs based on locator_type field.
  \Parameters:
      \- XLOCATOR *	  : Pointer to the storage space for the deserialized XLOCATOR
      \- XCHAR *	  : Buffer from which to retrieve the XLOCATOR
	  \- size_t		  : Offset in the buffer from which to retrieve the XLOCATOR
  \Returns:
      amount of buffer space (number of XCHARs) used to store the serialized XLOCATOR.
\*===========================================================================*/
size_t BRIDGE_Serialize_XLOCATOR_IP_PROGRAM(const XLOCATOR_IP_PROGRAM *pXlocator_ip_program, XCHAR *buffer, size_t offset);
/*!<
  \Description: Serializes the XLOCATOR_IP_PROGRAM into buffer funArgs based on the tag field.
  \Parameters:
      \- XLOCATOR_IP_PROGRAM *	  : XLOCATOR_IP_PROGRAM to be serialized
      \- XCHAR *			  : Buffer in which to place the serialized XLOCATOR_IP_PROGRAM
	  \- size_t				  : Offset in the buffer in which to place the serialized XLOCATOR_IP_PROGRAM
  \Returns:
      amount of buffer space (number of XCHARs) used to serialize the XLOCATOR_IP_PROGRAM.
\*===========================================================================*/
size_t BRIDGE_Deserialize_XLOCATOR_IP_PROGRAM(XLOCATOR_IP_PROGRAM *pXlocator_ip_program, XCHAR *buffer, size_t offset);
/*!<
  \Description: Deserializes the XLOCATOR_IP_PROGRAM into buffer funArgs based on the tag field.
  \Parameters:
      \- XLOCATOR_IP_PROGRAM *	  : Pointer to the storage space for the deserialized XLOCATOR_IP_PROGRAM
      \- XCHAR *			  : Buffer from which to retrieve the XLOCATOR_IP_PROGRAM
	  \- size_t				  : Offset in the buffer from which to retrieve the XLOCATOR_IP_PROGRAM
  \Returns:
      amount of buffer space (number of XCHARs) used to store the serialized XLOCATOR_IP_PROGRAM.
\*===========================================================================*/
size_t BRIDGE_Serialize_MW_IP_PROGRAM_REF(MW_IP_PROGRAM_REF *pMw_ip_program_ref, XCHAR *buffer, size_t offset);
/*!<
  \Description: Serializes the MW_IP_PROGRAM_REF into buffer funArgs based on the tag field.
  \Parameters:
      \- MW_IP_PROGRAM_REF *	  : MW_IP_PROGRAM_REF to be serialized
      \- XCHAR *			  : Buffer in which to place the serialized MW_IP_PROGRAM_REF
	  \- size_t				  : Offset in the buffer in which to place the serialized MW_IP_PROGRAM_REF
  \Returns:
      amount of buffer space (number of XCHARs) used to serialize the MW_IP_PROGRAM_REF.
\*===========================================================================*/
size_t BRIDGE_Deserialize_MW_IP_PROGRAM_REF(MW_IP_PROGRAM_REF *pMw_ip_program_ref, XCHAR *buffer, size_t offset);
/*!<
  \Description: Deserializes the MW_IP_PROGRAM_REF into buffer funArgs based on the tag field.
  \Parameters:
      \- MW_IP_PROGRAM_REF*		  : Pointer to the storage space for the deserialized MW_IP_PROGRAM_REF
      \- XCHAR *			  : Buffer from which to retrieve the MW_IP_PROGRAM_REF
	  \- size_t				  : Offset in the buffer from which to retrieve the MW_IP_PROGRAM_REF
  \Returns:
      amount of buffer space (number of XCHARs) used to store the serialized MW_IP_PROGRAM_REF.
\*===========================================================================*/
size_t BRIDGE_Deserialize_XDEVMAN_LOGICAL_DEVICE_INFO(XDEVMAN_LOGICAL_DEVICE_INFO* pDeviceInfo, XCHAR *buffer, size_t offset);
/*!<
  \Description: Deserializes the XDEVMAN_LOGICAL_DEVICE_INFO into buffer funArgs.
  \Parameters:
      \- XDEVMAN_LOGICAL_DEVICE_INFO *	  : Pointer to the storage space for the deserialized XDEVMAN_LOGICAL_DEVICE_INFO
      \- XCHAR *	  : Buffer from which to retrieve the XDEVMAN_LOGICAL_DEVICE_INFO
	  \- size_t		  : Offset in the buffer from which to retrieve the XDEVMAN_LOGICAL_DEVICE_INFO
  \Returns:
      amount of buffer space (number of XCHARs) used to store the serialized XDEVMAN_LOGICAL_DEVICE_INFO.
\*===========================================================================*/
size_t BRIDGE_Serialize_XDEVMAN_LOGICAL_DEVICE_INFO(XDEVMAN_LOGICAL_DEVICE_INFO* pDeviceInfo, XCHAR *buffer, size_t offset);
/*!<
  \Description: Serializes the XDEVMAN_LOGICAL_DEVICE_INFO into buffer funArgs.
  \Parameters:
      \- XDEVMAN_LOGICAL_DEVICE_INFO *	  : XDEVMAN_LOGICAL_DEVICE_INFO to be serialized
      \- XCHAR *	  : Buffer in which to place the serialized XDEVMAN_LOGICAL_DEVICE_INFO
	  \- size_t		  : Offset in the buffer in which to place the serialized XDEVMAN_LOGICAL_DEVICE_INFO
  \Returns:
      amount of buffer space (number of XCHARs) used to serialize the XDEVMAN_LOGICAL_DEVICE_INFO.
\*===========================================================================*/

size_t BRIDGE_Deserialize_XDEVMAN_LOGICAL_DEVICE_SEARCH_INFO(XDEVMAN_LOGICAL_DEVICE_SEARCH_INFO* pInfo, XCHAR *buffer, size_t offset);
/*!<
  \Description: Deserializes the XDEVMAN_LOGICAL_DEVICE_SEARCH_INFO into buffer funArgs.
  \Parameters:
      \- XDEVMAN_LOGICAL_DEVICE_SEARCH_INFO *	  : Pointer to the storage space for the deserialized XDEVMAN_LOGICAL_DEVICE_SEARCH_INFO
      \- XCHAR *	  : Buffer from which to retrieve the XDEVMAN_LOGICAL_DEVICE_SEARCH_INFO
	  \- size_t		  : Offset in the buffer from which to retrieve the XDEVMAN_LOGICAL_DEVICE_SEARCH_INFO
  \Returns:
      amount of buffer space (number of XCHARs) used to store the serialized XDEVMAN_LOGICAL_DEVICE_SEARCH_INFO.
\*===========================================================================*/
size_t BRIDGE_Serialize_XDEVMAN_LOGICAL_DEVICE_SEARCH_INFO(XDEVMAN_LOGICAL_DEVICE_SEARCH_INFO* pInfo, XCHAR *buffer, size_t offset);
/*!<
  \Description: Serializes the XDEVMAN_LOGICAL_DEVICE_SEARCH_INFO into buffer funArgs.
  \Parameters:
      \- XDEVMAN_LOGICAL_DEVICE_SEARCH_INFO *	  : XDEVMAN_LOGICAL_DEVICE_SEARCH_INFO to be serialized
      \- XCHAR *	  : Buffer in which to place the serialized XDEVMAN_LOGICAL_DEVICE_SEARCH_INFO
	  \- size_t		  : Offset in the buffer in which to place the serialized XDEVMAN_LOGICAL_DEVICE_SEARCH_INFO
  \Returns:
      amount of buffer space (number of XCHARs) used to serialize the XDEVMAN_LOGICAL_DEVICE_SEARCH_INFO.
\*===========================================================================*/

size_t BRIDGE_Deserialize_XDEVMAN_PROCESS_INFO(XDEVMAN_PROCESS_INFO* pProcessInfo, XCHAR *buffer, size_t offset);
/*!<
  \Description: Deserializes the XDEVMAN_PROCESS_INFO into buffer funArgs.
  \Parameters:
      \- XDEVMAN_PROCESS_INFO *	  : Pointer to the storage space for the deserialized XDEVMAN_PROCESS_INFO
      \- XCHAR *	  : Buffer from which to retrieve the XDEVMAN_PROCESS_INFO
	  \- size_t		  : Offset in the buffer from which to retrieve the XDEVMAN_PROCESS_INFO
  \Returns:
      amount of buffer space (number of XCHARs) used to store the serialized XDEVMAN_PROCESS_INFO.
\*===========================================================================*/
size_t BRIDGE_Serialize_XDEVMAN_PROCESS_INFO(XDEVMAN_PROCESS_INFO* pProcessInfo, XCHAR *buffer, size_t offset);
/*!<
  \Description: Serializes the XDEVMAN_PROCESS_INFO into buffer funArgs.
  \Parameters:
      \- XDEVMAN_PROCESS_INFO *	  : XDEVMAN_PROCESS_INFO to be serialized
      \- XCHAR *	  : Buffer in which to place the serialized XDEVMAN_PROCESS_INFO
	  \- size_t		  : Offset in the buffer in which to place the serialized XDEVMAN_PROCESS_INFO
  \Returns:
      amount of buffer space (number of XCHARs) used to serialize the XLOCATOR.
\*===========================================================================*/

#endif /* _INC_SERIALIZE_H_ */
