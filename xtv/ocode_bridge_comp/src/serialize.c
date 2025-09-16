/*****************************************************************************\
 Copyright (C) 2006  : NDS Ltd.

 P R O P R I E T A R Y        C O N F I D E N T I A L

 The copyright of this document is vested in NDS Ltd. without whose prior
 written permission its contents must not be published, adapted
 or reproduced in any form or disclosed or issued to any third party.

 ===========================================================================
 \Purpose: XLOCATOR serialization/deserialization for OCode<->NCode bridge

 ===========================================================================
Author: Moshe Pfeffer and Haim Shoham
\*****************************************************************************/
/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */

/* project include files */
#include "tv_core.h"
#include "xtvtypes.h"
#include "xtv1_037.h"
#include "serialize.h"
#include "xt_t048.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

#ifdef NATIVE
#include "xotvch.h"
#include "bridge_common.h"
XDEBUG_DEFINE_FILE("SERIALIZE", BRDG)

/* Native memcopy */
#define MEMCPY o_memcpy
#else
const char* _debug_file_info = "SERIALIZE.C";
/* O-Code memcopy */
#define MEMCPY O_memcpy
#endif
/*****************************************************************************\
  \Constants
\*****************************************************************************/

/*****************************************************************************\
  \Variables
\*****************************************************************************/

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/* PACKAGE FUNCTIONS */

size_t BRIDGE_Serialize_XLOCATOR(const XLOCATOR *pXlocator, XCHAR *buffer, size_t offset) {
#ifdef NATIVE
	XDEBUG_DEFINE_FUNC("BRIDGE_Serialize_XLOCATOR")
#endif
	size_t allocated_bytes = 0;
	size_t additional_bytes;

	MEMCPY(buffer+offset+allocated_bytes, &(pXlocator->locator_type), 1*sizeof(XUCHAR));
	allocated_bytes+=(1*sizeof(XUCHAR));

	switch(pXlocator->locator_type) {
		case XLOCATOR_TYPE_UNSPECIFIED:
			break;

		case XLOCATOR_TYPE_NULL:
			MEMCPY(buffer+offset+allocated_bytes,&(pXlocator->type._null.tag),1*sizeof(XUCHAR));
			allocated_bytes+=(1*sizeof(XUCHAR));
			break;

		case XLOCATOR_TYPE_EVENT_DVB_SI:
		case XLOCATOR_TYPE_EVENT_XSI:
			MEMCPY(buffer+offset+allocated_bytes,&(pXlocator->type.event.tag),1*sizeof(XUCHAR));
			allocated_bytes+=(1*sizeof(XUCHAR));
			MEMCPY(buffer+offset+allocated_bytes,&(pXlocator->type.event.event_id),2*sizeof(XUCHAR));
			allocated_bytes+=(2*sizeof(XUCHAR));
			MEMCPY(buffer+offset+allocated_bytes,&(pXlocator->type.event.channel_key),2*sizeof(XUCHAR));
			allocated_bytes+=(2*sizeof(XUCHAR));
			MEMCPY(buffer+offset+allocated_bytes,&(pXlocator->type.event.service_list_id),2*sizeof(XUCHAR));
			allocated_bytes+=(2*sizeof(XUCHAR));
			break;

		case XLOCATOR_TYPE_FILE:
			MEMCPY(buffer+offset+allocated_bytes,&(pXlocator->type.file.tag),1*sizeof(XUCHAR));
			allocated_bytes+=(1*sizeof(XUCHAR));
			MEMCPY(buffer+offset+allocated_bytes,&(pXlocator->type.file.file_name),256*sizeof(XUCHAR));
			allocated_bytes+=(256*sizeof(XUCHAR));
			break;
		case XLOCATOR_TYPE_DECODER:
			MEMCPY(buffer+offset+allocated_bytes,&(pXlocator->type.decoder.tag),1*sizeof(XUCHAR));
			allocated_bytes+=(1*sizeof(XUCHAR));
			MEMCPY(buffer+offset+allocated_bytes,&(pXlocator->type.decoder.decoder_id),1*sizeof(XULONG));
			allocated_bytes+=(1*sizeof(XULONG));
			break;
		case XLOCATOR_TYPE_IP_PROGRAM:
			additional_bytes = BRIDGE_Serialize_XLOCATOR_IP_PROGRAM(&(pXlocator->type.ip_program),buffer,offset+allocated_bytes);
			allocated_bytes += additional_bytes;
			break;
#ifdef XLOCATOR_TYPE_LOCK
		case XLOCATOR_TYPE_LOCK:
			MEMCPY(buffer+offset+allocated_bytes,&(pXlocator->type.file.tag),1*sizeof(XUCHAR));
			allocated_bytes+=(1*sizeof(XUCHAR));
			break;
#endif //XLOCATOR_TYPE_LOCK
		default:
			break;
	}
#ifdef NATIVE	
	XDEBUG_HIGH_REPORT_4(0u,  "XLOCATOR addr: 0x%x, locator_type: 0x%x, offset: %d, allocated bytes: %d, \n",
					pXlocator, pXlocator->locator_type, offset, allocated_bytes );

#endif

		
	return allocated_bytes;
}

/*****************************************************************************/

size_t BRIDGE_Deserialize_XLOCATOR(XLOCATOR *pXlocator, XCHAR *buffer, size_t offset) {
#ifdef NATIVE
	XDEBUG_DEFINE_FUNC("BRIDGE_Deserialize_XLOCATOR")
#endif

	size_t allocated_bytes = 0;
	size_t additional_bytes;

	MEMCPY(&(pXlocator->locator_type),buffer+offset+allocated_bytes,1*sizeof(XUCHAR));
	allocated_bytes+=(1*sizeof(XUCHAR));

	switch(pXlocator->locator_type) {
		case XLOCATOR_TYPE_UNSPECIFIED:
			break;

		case XLOCATOR_TYPE_NULL:
			MEMCPY(&(pXlocator->type._null.tag),buffer+offset+allocated_bytes,1*sizeof(XUCHAR));
			allocated_bytes+=(1*sizeof(XUCHAR));
			break;

		case XLOCATOR_TYPE_EVENT_DVB_SI:
		case XLOCATOR_TYPE_EVENT_XSI:
			MEMCPY(&(pXlocator->type.event.tag),buffer+offset+allocated_bytes,1*sizeof(XUCHAR));
			allocated_bytes+=(1*sizeof(XUCHAR));
			MEMCPY(&(pXlocator->type.event.event_id),buffer+offset+allocated_bytes,2*sizeof(XUCHAR));
			allocated_bytes+=(2*sizeof(XUCHAR));
			MEMCPY(&(pXlocator->type.event.channel_key),buffer+offset+allocated_bytes,2*sizeof(XUCHAR));
			allocated_bytes+=(2*sizeof(XUCHAR));
			MEMCPY(&(pXlocator->type.event.service_list_id),buffer+offset+allocated_bytes,2*sizeof(XUCHAR));
			allocated_bytes+=(2*sizeof(XUCHAR));
			break;

		case XLOCATOR_TYPE_FILE:
			MEMCPY(&(pXlocator->type.file.tag),buffer+offset+allocated_bytes,1*sizeof(XUCHAR));
			allocated_bytes+=(1*sizeof(XUCHAR));
			MEMCPY(&(pXlocator->type.file.file_name),buffer+offset+allocated_bytes,256*sizeof(XUCHAR));
			allocated_bytes+=(256*sizeof(XUCHAR));
			break;
		case XLOCATOR_TYPE_DECODER:
			MEMCPY(&(pXlocator->type.decoder.tag),buffer+offset+allocated_bytes,1*sizeof(XUCHAR));
			allocated_bytes+=(1*sizeof(XUCHAR));
			MEMCPY(&(pXlocator->type.decoder.decoder_id),buffer+offset+allocated_bytes,1*sizeof(XULONG));
			allocated_bytes+=(1*sizeof(XULONG));
			break;
		case XLOCATOR_TYPE_IP_PROGRAM:
			additional_bytes = BRIDGE_Deserialize_XLOCATOR_IP_PROGRAM(&(pXlocator->type.ip_program),buffer,offset+allocated_bytes);
			allocated_bytes += additional_bytes;
			break;
#ifdef XLOCATOR_TYPE_LOCK
		case XLOCATOR_TYPE_LOCK:
			MEMCPY(&(pXlocator->type.file.tag),buffer+offset+allocated_bytes,1*sizeof(XUCHAR));
			allocated_bytes+=(1*sizeof(XUCHAR));
			break;
#endif //XLOCATOR_TYPE_LOCK
		default:
			break;
	}

#ifdef NATIVE	
	XDEBUG_HIGH_REPORT_4(0u,  "XLOCATOR addr: 0x%x, locator_type: 0x%x, offset: %d, allocated bytes: %d, \n",
					pXlocator, pXlocator->locator_type, offset, allocated_bytes );

#endif

	return allocated_bytes;
}

/*****************************************************************************/

size_t BRIDGE_Serialize_XLOCATOR_IP_PROGRAM(const XLOCATOR_IP_PROGRAM* pXlocator_ip_program, XCHAR * buffer, size_t offset) {
#ifdef NATIVE
	XDEBUG_DEFINE_FUNC("BRIDGE_Serialize_XLOCATOR_IP_PROGRAM")
#endif
	size_t allocated_bytes = 0;

	MEMCPY(buffer+offset+allocated_bytes,&(pXlocator_ip_program->tag),1*sizeof(XUCHAR));
	allocated_bytes+=(1*sizeof(XUCHAR));
	
	/* serialize XLOCATOR_IP_PROGRAM*/ 
	switch(pXlocator_ip_program->tag) {
		case XLOCATOR_TYPE_IP_PROGRAM_ID:
			MEMCPY(buffer+offset+allocated_bytes,&(pXlocator_ip_program->data.ip_program_id.catalogue_id),2*sizeof(XUCHAR));
			allocated_bytes+=(2*sizeof(XUCHAR));
			MEMCPY(buffer+offset+allocated_bytes,&(pXlocator_ip_program->data.ip_program_id.programme_id),4*sizeof(XUCHAR));
			allocated_bytes+=(4*sizeof(XUCHAR));
			MEMCPY(buffer+offset+allocated_bytes,&(pXlocator_ip_program->data.ip_program_id.group_programme_id),4*sizeof(XUCHAR));
			allocated_bytes+=(4*sizeof(XUCHAR));
		break;
		case XLOCATOR_TYPE_IP_PROGRAM_URI:
			MEMCPY(buffer+offset+allocated_bytes,&(pXlocator_ip_program->data.uri),MAX_URI_LEN*sizeof(XUCHAR));
			allocated_bytes+=(MAX_URI_LEN*sizeof(XUCHAR));
			break;
		default:
			break;
	}
#ifdef NATIVE	
	XDEBUG_HIGH_REPORT_4(0u,  "XLOCATOR_IP_PROGRAM addr: 0x%x, tag: 0x%x, offset: %d, allocated bytes: %d, \n",
					pXlocator_ip_program, pXlocator_ip_program->tag, offset, allocated_bytes );

#endif
	return allocated_bytes;

}

/*****************************************************************************/

size_t BRIDGE_Deserialize_XLOCATOR_IP_PROGRAM(XLOCATOR_IP_PROGRAM* pXlocator_ip_program,XCHAR* buffer,size_t offset) { 
#ifdef NATIVE
	XDEBUG_DEFINE_FUNC("BRIDGE_Deserialize_XLOCATOR_IP_PROGRAM")
#endif

	size_t allocated_bytes = 0;

	MEMCPY(&(pXlocator_ip_program->tag),buffer+offset+allocated_bytes,1*sizeof(XUCHAR));
	allocated_bytes+=(1*sizeof(XUCHAR));

		 
	switch(pXlocator_ip_program->tag) {
		case XLOCATOR_TYPE_IP_PROGRAM_ID:
			MEMCPY(&(pXlocator_ip_program->data.ip_program_id.catalogue_id),buffer+offset+allocated_bytes,2*sizeof(XUCHAR));
			allocated_bytes+=(2*sizeof(XUCHAR));
			MEMCPY(&(pXlocator_ip_program->data.ip_program_id.programme_id),buffer+offset+allocated_bytes,4*sizeof(XUCHAR));
			allocated_bytes+=(4*sizeof(XUCHAR));
			MEMCPY(&(pXlocator_ip_program->data.ip_program_id.group_programme_id),buffer+offset+allocated_bytes,4*sizeof(XUCHAR));
			allocated_bytes+=(4*sizeof(XUCHAR));
			break;
		case XLOCATOR_TYPE_IP_PROGRAM_URI:
			MEMCPY(&(pXlocator_ip_program->data.uri),buffer+offset+allocated_bytes,MAX_URI_LEN*sizeof(XUCHAR));
			allocated_bytes+=(MAX_URI_LEN*sizeof(XUCHAR));
			break;
		default:
			break;
	}
#ifdef NATIVE	
	XDEBUG_HIGH_REPORT_4(0u,  "XLOCATOR_IP_PROGRAM addr: 0x%x, tag: 0x%x, offset: %d, allocated bytes: %d, \n",
					pXlocator_ip_program, pXlocator_ip_program->tag, offset, allocated_bytes );

#endif
	return allocated_bytes;
}

/*****************************************************************************/

size_t BRIDGE_Serialize_MW_IP_PROGRAM_REF(MW_IP_PROGRAM_REF *pMw_ip_program_ref, XCHAR *buffer, size_t offset) {
#ifdef NATIVE
	XDEBUG_DEFINE_FUNC("BRIDGE_Serialize_MW_IP_PROGRAM_REF")
#endif

	size_t allocated_bytes = 0;
	 
	MEMCPY(buffer+offset+allocated_bytes,&(pMw_ip_program_ref->tag),1*sizeof(XUCHAR));
	allocated_bytes+=(1*sizeof(XUCHAR));
	
	/* serialize MW_IP_PROGRAM_REF*/ 
	switch(pMw_ip_program_ref->tag) {
		case XLOCATOR_TYPE_IP_PROGRAM_ID:
			MEMCPY(buffer+offset+allocated_bytes,&(pMw_ip_program_ref->data.ip_program_id.catalogue_id),1*sizeof(XUSHORT));
			allocated_bytes+=(1*sizeof(XUSHORT));
			MEMCPY(buffer+offset+allocated_bytes,&(pMw_ip_program_ref->data.ip_program_id.programme_id),1*sizeof(XULONG));
			allocated_bytes+=(1*sizeof(XULONG));
			MEMCPY(buffer+offset+allocated_bytes,&(pMw_ip_program_ref->data.ip_program_id.group_programme_id),1*sizeof(XULONG));
			allocated_bytes+=(1*sizeof(XULONG));
		break;
		case XLOCATOR_TYPE_IP_PROGRAM_URI:
			MEMCPY(buffer+offset+allocated_bytes,&(pMw_ip_program_ref->data.uri),MAX_URI_LEN*sizeof(XUCHAR));
			allocated_bytes+=(MAX_URI_LEN*sizeof(XUCHAR));
			break;
		default:
			break;
	}
#ifdef NATIVE	
	XDEBUG_HIGH_REPORT_4(0u,  "MW_IP_PROGRAM_REF addr: 0x%x, tag: 0x%x, offset: %d, allocated bytes: %d, \n",
					pMw_ip_program_ref, pMw_ip_program_ref->tag, offset, allocated_bytes );

#endif
	return allocated_bytes;
}

/*****************************************************************************/

size_t BRIDGE_Deserialize_MW_IP_PROGRAM_REF(MW_IP_PROGRAM_REF *pMw_ip_program_ref, XCHAR *buffer, size_t offset) {
#ifdef NATIVE
	XDEBUG_DEFINE_FUNC("BRIDGE_Deserialize_MW_IP_PROGRAM_REF")
#endif

	size_t allocated_bytes = 0;

	MEMCPY(&(pMw_ip_program_ref->tag),buffer+offset+allocated_bytes,1*sizeof(XUCHAR));
	allocated_bytes+=(1*sizeof(XUCHAR));
		 
	switch(pMw_ip_program_ref->tag) {
		case XLOCATOR_TYPE_IP_PROGRAM_ID:
			MEMCPY(&(pMw_ip_program_ref->data.ip_program_id.catalogue_id),buffer+offset+allocated_bytes,1*sizeof(XUSHORT));
			allocated_bytes+=(1*sizeof(XUSHORT));
			MEMCPY(&(pMw_ip_program_ref->data.ip_program_id.programme_id),buffer+offset+allocated_bytes,1*sizeof(XULONG));
			allocated_bytes+=(1*sizeof(XULONG));
			MEMCPY(&(pMw_ip_program_ref->data.ip_program_id.group_programme_id),buffer+offset+allocated_bytes,1*sizeof(XULONG));
			allocated_bytes+=(1*sizeof(XULONG));
			break;
		case XLOCATOR_TYPE_IP_PROGRAM_URI:
			MEMCPY(&(pMw_ip_program_ref->data.uri),buffer+offset+allocated_bytes,MAX_URI_LEN*sizeof(XUCHAR));
			allocated_bytes+=(MAX_URI_LEN*sizeof(XUCHAR));
			break;
		default:
			break;
	}
#ifdef NATIVE	
	XDEBUG_HIGH_REPORT_4(0u,  "MW_IP_PROGRAM_REF addr: 0x%x, tag: 0x%x, offset: %d, allocated bytes: %d, \n",
					pMw_ip_program_ref, pMw_ip_program_ref->tag, offset, allocated_bytes );

#endif
	return allocated_bytes;
}

/*===========================================================================*/
size_t BRIDGE_Deserialize_XDEVMAN_LOGICAL_DEVICE_INFO(XDEVMAN_LOGICAL_DEVICE_INFO* pDeviceInfo, XCHAR *buffer, size_t offset)
{
#ifdef NATIVE
	XDEBUG_DEFINE_FUNC("BRIDGE_Deserialize_XDEVMAN_LOGICAL_DEVICE_INFO")
#endif

	size_t allocated_bytes = 0;

	/* pDeviceInfo->deviceType -- XDEVMAN_LOGICAL_DEVICE_TYPE */
	MEMCPY(&(pDeviceInfo->deviceType),buffer+offset+allocated_bytes,1*sizeof(XDEVMAN_LOGICAL_DEVICE_TYPE));
	allocated_bytes+=(1*sizeof(XDEVMAN_LOGICAL_DEVICE_TYPE));

	/* pDeviceInfo->DeviceStates -- XDEVMAN_STATES_SPEC (union) */
	/* pDeviceInfo->DeviceStates.DiskStates -- XDEVMAN_DISK_STATES struct*/
	MEMCPY(&(pDeviceInfo->DeviceStates.DiskStates),buffer+offset+allocated_bytes,1*sizeof(XDEVMAN_DISK_STATES));
	allocated_bytes+=(1*sizeof(XDEVMAN_DISK_STATES));
	
	/* pDeviceInfo->deviceSpec  -- XDEVMAN_LOGICAL_DEVICE_SPEC union */
	/* pDeviceInfo->deviceSpec.diskInfo -- XDEVMAN_LOGICAL_DEVICE_DISK_INFO struct */
	MEMCPY(&(pDeviceInfo->deviceSpec.diskInfo),buffer+offset+allocated_bytes,1*sizeof(XDEVMAN_LOGICAL_DEVICE_DISK_INFO));
	allocated_bytes+=(1*sizeof(XDEVMAN_LOGICAL_DEVICE_DISK_INFO));

#ifdef NATIVE	
	XDEBUG_HIGH_REPORT_3(0u,  "XDEVMAN_LOGICAL_DEVICE_INFO addr: 0x%08X, offset: %d, allocated bytes: %d\n",
					pDeviceInfo, offset, allocated_bytes );
#endif

	return allocated_bytes;
}
/*===========================================================================*/

size_t BRIDGE_Serialize_XDEVMAN_LOGICAL_DEVICE_INFO(XDEVMAN_LOGICAL_DEVICE_INFO* pDeviceInfo, XCHAR *buffer, size_t offset)
{
#ifdef NATIVE
	XDEBUG_DEFINE_FUNC("BRIDGE_Serialize_XDEVMAN_LOGICAL_DEVICE_INFO")
#endif
	size_t allocated_bytes = 0;

	/* pDeviceInfo->deviceType -- XDEVMAN_LOGICAL_DEVICE_TYPE */
	MEMCPY(buffer+offset+allocated_bytes,&(pDeviceInfo->deviceType),1*sizeof(XDEVMAN_LOGICAL_DEVICE_TYPE));
	allocated_bytes+=(1*sizeof(XDEVMAN_LOGICAL_DEVICE_TYPE));

	/* pDeviceInfo->DeviceStates -- XDEVMAN_STATES_SPEC (union) */
	/* pDeviceInfo->DeviceStates.DiskStates -- XDEVMAN_DISK_STATES struct*/
	/* switch( ??? ) */
	MEMCPY(buffer+offset+allocated_bytes,&(pDeviceInfo->DeviceStates.DiskStates),1*sizeof(XDEVMAN_DISK_STATES));
	allocated_bytes+=(1*sizeof(XDEVMAN_DISK_STATES));
	
	/* pDeviceInfo->deviceSpec  -- XDEVMAN_LOGICAL_DEVICE_SPEC union */
	/* pDeviceInfo->deviceSpec.diskInfo -- XDEVMAN_LOGICAL_DEVICE_DISK_INFO struct */
	MEMCPY(buffer+offset+allocated_bytes,&(pDeviceInfo->deviceSpec.diskInfo),1*sizeof(XDEVMAN_LOGICAL_DEVICE_DISK_INFO));
	allocated_bytes+=(1*sizeof(XDEVMAN_LOGICAL_DEVICE_DISK_INFO));

#ifdef NATIVE	
	XDEBUG_HIGH_REPORT_3(0u,  "XDEVMAN_LOGICAL_DEVICE_INFO addr: 0x%08X, offset: %d, allocated bytes: %d\n",
					pDeviceInfo, offset, allocated_bytes );
#endif

	return allocated_bytes;
}

/*===========================================================================*/
size_t BRIDGE_Deserialize_XDEVMAN_LOGICAL_DEVICE_SEARCH_INFO(XDEVMAN_LOGICAL_DEVICE_SEARCH_INFO* pInfo, XCHAR *buffer, size_t offset)
{
#ifdef NATIVE
	XDEBUG_DEFINE_FUNC("BRIDGE_Deserialize_XDEVMAN_LOGICAL_DEVICE_SEARCH_INFO")
#endif
	size_t allocated_bytes = 0;

    /* pInfo->key -- XDEVMAN_LOGICAL_DEVICE_SEARCH_KEY_TYPE enum */
	MEMCPY(&(pInfo->key),buffer+offset+allocated_bytes,1*sizeof(XDEVMAN_LOGICAL_DEVICE_SEARCH_KEY_TYPE));
	allocated_bytes+=(1*sizeof(XDEVMAN_LOGICAL_DEVICE_SEARCH_KEY_TYPE));
	
    /* pInfo->value -- XDEVMAN_LOGICAL_DEVICE_SEARCH_KEY_VALUE */
	switch( pInfo->key )
	{
	case E_XDEVMAN_LOGICAL_DEVICE_SEARCH_KEY_TYPE_DRIVE_LETTER:
		/* pInfo->value.driveLetter -- XCHAR[XDEVMAN_MAX_DRIVE_LETTER_LENGTH] */
		MEMCPY(&(pInfo->value.driveLetter),buffer+offset+allocated_bytes,XDEVMAN_MAX_DRIVE_LETTER_LENGTH*sizeof(XCHAR));
		allocated_bytes+=(XDEVMAN_MAX_DRIVE_LETTER_LENGTH*sizeof(XCHAR));
		break;
    case E_XDEVMAN_LOGICAL_DEVICE_SEARCH_KEY_TYPE_LABEL:
		/* pInfo->value.diskLabel -- XCHAR[XTV_DISK_LABEL_LENGTH] */
		MEMCPY(&(pInfo->value.diskLabel),buffer+offset+allocated_bytes,XTV_DISK_LABEL_LENGTH*sizeof(XCHAR));
		allocated_bytes+=(XTV_DISK_LABEL_LENGTH*sizeof(XCHAR));
		break;
	default:
		break;
	}
#ifdef NATIVE	
	XDEBUG_HIGH_REPORT_3(0u,  "XDEVMAN_LOGICAL_DEVICE_SEARCH_INFO addr: 0x%08X, offset: %d, allocated bytes: %d\n",
					pInfo, offset, allocated_bytes );
#endif

	return allocated_bytes;
}

/*===========================================================================*/
size_t BRIDGE_Serialize_XDEVMAN_LOGICAL_DEVICE_SEARCH_INFO(XDEVMAN_LOGICAL_DEVICE_SEARCH_INFO* pInfo, XCHAR *buffer, size_t offset)
{
#ifdef NATIVE
	XDEBUG_DEFINE_FUNC("BRIDGE_Serialize_XDEVMAN_LOGICAL_DEVICE_SEARCH_INFO")
#endif
	size_t allocated_bytes = 0;

    /* pInfo->key -- XDEVMAN_LOGICAL_DEVICE_SEARCH_KEY_TYPE enum */
	MEMCPY(buffer+offset+allocated_bytes,&(pInfo->key),1*sizeof(XDEVMAN_LOGICAL_DEVICE_SEARCH_KEY_TYPE));
	allocated_bytes+=(1*sizeof(XDEVMAN_LOGICAL_DEVICE_SEARCH_KEY_TYPE));
	
    /* pInfo->value -- XDEVMAN_LOGICAL_DEVICE_SEARCH_KEY_VALUE */
	switch( pInfo->key )
	{
	case E_XDEVMAN_LOGICAL_DEVICE_SEARCH_KEY_TYPE_DRIVE_LETTER:
		/* pInfo->value.driveLetter -- XCHAR[XDEVMAN_MAX_DRIVE_LETTER_LENGTH] */
		MEMCPY(buffer+offset+allocated_bytes,&(pInfo->value.driveLetter),XDEVMAN_MAX_DRIVE_LETTER_LENGTH*sizeof(XCHAR));
		allocated_bytes+=(XDEVMAN_MAX_DRIVE_LETTER_LENGTH*sizeof(XCHAR));
		break;
    case E_XDEVMAN_LOGICAL_DEVICE_SEARCH_KEY_TYPE_LABEL:
		/* pInfo->value.diskLabel -- XCHAR[XTV_DISK_LABEL_LENGTH] */
		MEMCPY(buffer+offset+allocated_bytes,&(pInfo->value.diskLabel),XTV_DISK_LABEL_LENGTH*sizeof(XCHAR));
		allocated_bytes+=(XTV_DISK_LABEL_LENGTH*sizeof(XCHAR));
		break;
	default:
		break;
	}
#ifdef NATIVE	
	XDEBUG_HIGH_REPORT_3(0u,  "XDEVMAN_LOGICAL_DEVICE_SEARCH_INFO addr: 0x%08X, offset: %d, allocated bytes: %d\n",
					pInfo, offset, allocated_bytes );
#endif

	return allocated_bytes;
}

/*===========================================================================*/
size_t BRIDGE_Deserialize_XDEVMAN_PROCESS_INFO(XDEVMAN_PROCESS_INFO* pProcessInfo, XCHAR *buffer, size_t offset)
{
#ifdef NATIVE
	XDEBUG_DEFINE_FUNC("BRIDGE_Deserialize_XDEVMAN_PROCESS_INFO")
#endif

	size_t allocated_bytes = 0;
	
	/* pProcessInfo->type -- XDEVMAN_PROCESS_TYPE */
	MEMCPY(&(pProcessInfo->type),buffer+offset+allocated_bytes,1*sizeof(XDEVMAN_PROCESS_TYPE));
	allocated_bytes+=(1*sizeof(XDEVMAN_PROCESS_TYPE));
	
	/* pProcessInfo->data -- XDEVMAN_PROCESS_DATA */
	switch( pProcessInfo->type )
	{
	case E_XDEVMAN_PROCESS_TYPE_FORMAT:
		/* pProcessInfo->data.formatData -- XDEVMAN_PROCESS_FORMAT_DATA */
		MEMCPY(&(pProcessInfo->data.formatData),buffer+offset+allocated_bytes,1*sizeof(XDEVMAN_PROCESS_FORMAT_DATA));
		allocated_bytes+=(1*sizeof(XDEVMAN_PROCESS_FORMAT_DATA));
		break;
	default:
		break;
	}
#ifdef NATIVE	
	XDEBUG_HIGH_REPORT_3(0u,  "XDEVMAN_PROCESS_INFO addr: 0x%08X, offset: %d, allocated bytes: %d\n",
					pProcessInfo, offset, allocated_bytes );
#endif

	return allocated_bytes;
}

/*===========================================================================*/
size_t BRIDGE_Serialize_XDEVMAN_PROCESS_INFO(XDEVMAN_PROCESS_INFO* pProcessInfo, XCHAR *buffer, size_t offset)
{
#ifdef NATIVE
	XDEBUG_DEFINE_FUNC("BRIDGE_Serialize_XDEVMAN_PROCESS_INFO")
#endif

	size_t allocated_bytes = 0;
	
	/* pProcessInfo->type -- XDEVMAN_PROCESS_TYPE */
	MEMCPY(buffer+offset+allocated_bytes,&(pProcessInfo->type),1*sizeof(XDEVMAN_PROCESS_TYPE));
	allocated_bytes+=(1*sizeof(XDEVMAN_PROCESS_TYPE));
	
	/* pProcessInfo->data -- XDEVMAN_PROCESS_DATA */
	switch( pProcessInfo->type )
	{
	case E_XDEVMAN_PROCESS_TYPE_FORMAT:
		/* pProcessInfo->data.formatData -- XDEVMAN_PROCESS_FORMAT_DATA */
		MEMCPY(buffer+offset+allocated_bytes,&(pProcessInfo->data.formatData),1*sizeof(XDEVMAN_PROCESS_FORMAT_DATA));
		allocated_bytes+=(1*sizeof(XDEVMAN_PROCESS_FORMAT_DATA));
		break;
	default:
		break;
	}
#ifdef NATIVE	
	XDEBUG_HIGH_REPORT_3(0u,  "XDEVMAN_PROCESS_INFO addr: 0x%08X, offset: %d, allocated bytes: %d\n",
					pProcessInfo, offset, allocated_bytes );
#endif

	return allocated_bytes;
}
