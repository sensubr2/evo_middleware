/*****************************************************************************\
  Copyright (C) 2007  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details:	catalog views module
							management of catlaog views (handles).

  ===========================================================================
  VSS file:    $Workfile: ctlg_obj.c $    $Revision: 1 $
  VSS last change:    $Author: ydamari $    $Date: 30/05/07 9:04pm $    $Modtime: 30/05/07 9:04pm $

\*****************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */
#include "xdebug_ng.h" 
#include "catalog_common.h"
#include "ctlg_obj.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

XDEBUG_DEFINE_FILE(__FILE__, CTLG)

/*****************************************************************************\
  \Constants
\*****************************************************************************/
/*catalog object header = 12 Bytes:
		object_type			1 Byte                 
		object_id           2 Bytes        
		obj_format_version  1 Byte        	
		object_length		8 Bytes   */  
#define CATALOG_OBJECT_HEADER_LENGTH 12
#define CATALOG_OBJECT_TYPE			 0x05	/*defined in NFF document*/

#define DESCRIPTOR_TAG_POSITION		0	/*position of 'tag' in descriptor (in bytes)*/
#define DESCRIPTOR_LENGTH_POSITION	2	/*position of 'length' in descriptor (in bytes)*/
#define DESCRIPTOR_PAYLOAD_POSITION	4	/*position of 'payload' in descriptor (in bytes)*/

typedef struct _CTLG_OBJ_DESCRIPTOR  {
	XUSHORT tag;
	XUSHORT length;
	XUCHAR * payload;
}CTLG_OBJ_DESCRIPTOR;

/*****************************************************************************\
  \Variables
\*****************************************************************************/
static CTLG_OBJ_CB DamCBFunc = XNULL;
/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
PRVFUNC void CTLG_OBJ_ParseDescriptor(_in_ XUCHAR * ctlg_obj_buf, 
									  _out_ CTLG_OBJ_DESCRIPTOR * ctlg_obj_desc,
									  _out_ XULONG * desc_size);
/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/
PUBFUNC XSTATUS CTLG_OBJ_ProcessObject(_in_ XPROGRAM_ID prog_id,
									   _in_ XUCHAR * catalog_obj_buf,
									   _in_ XUSHORT length)
{
	XDEBUG_DEFINE_FUNC(CTLG_OBJ_ProcessObject)
	
	XSTATUS stat = X_OK;
	XUSHORT descriptor_count = 0;
	CTLG_OBJ_DESCRIPTOR ctlg_obj_desc; 
	XULONG desc_size = 0;					/*size of descriptor (including tag & length)*/
	XUSHORT ctlg_obj_length = 0;
	XUSHORT actual_obj_length = 0;			/*calculate length for validation purpose:
											actual_obj_length = header(12)+desc_count(2)+decs_count*[tag(2)+length(2)+length]*/
	int i;


	XERR_CHECK_RAISE((catalog_obj_buf[0] == CATALOG_OBJECT_TYPE), stat, XCATALOG_ERR_INVALID_PARAMS);
	XERR_CHECK_RAISE((catalog_obj_buf != XNULL), stat, XCATALOG_ERR_INVALID_PARAMS);
	XERR_CHECK_RAISE((length > 0), stat, XCATALOG_ERR_INVALID_PARAMS);
	XERR_CHECK_RAISE((prog_id != XPROGRAM_ID_ILLEGAL), stat, XCATALOG_ERR_INVALID_PARAMS);

	/*NOTE: in NFF document, length can be up to 8 bytes, but length here is defined as 2 bytes only*/
	ctlg_obj_length = (catalog_obj_buf[10]<<8) + catalog_obj_buf[11];
	
	/*length (in parameter)= object_length + catalog object header (12)*/
	if (length != (ctlg_obj_length + CATALOG_OBJECT_HEADER_LENGTH))
	{
		XDEBUG_ERROR_3(0u, "ERROR: length(in_param):[%d] != ctlg_obj_length:[%d] + ctlg_obj_header:[%d]",
		length, ctlg_obj_length, CATALOG_OBJECT_HEADER_LENGTH);
		stat = XCATALOG_ERR_INVALID_PARAMS;
		XERR_GO(0);
	}

	/*move pointer position after header*/
	catalog_obj_buf += CATALOG_OBJECT_HEADER_LENGTH;
	actual_obj_length += CATALOG_OBJECT_HEADER_LENGTH;

	/*extract number of descriptors (2 bytes after header)*/
	descriptor_count = (catalog_obj_buf[0] << 8) + catalog_obj_buf[1];
	catalog_obj_buf += 2;
	actual_obj_length += 2;

	for (i=0; i<descriptor_count; i++)
	{
		/*parse descriptor*/
		CTLG_OBJ_ParseDescriptor(catalog_obj_buf, &ctlg_obj_desc, &desc_size);

		if (DamCBFunc != XNULL)
		{
			DamCBFunc(prog_id, ctlg_obj_desc.tag, ctlg_obj_desc.length, ctlg_obj_desc.payload);
		}
		
		/*add length of descriptor buffer*/
		actual_obj_length += desc_size;

		/*avoid illegal memory access*/
		XERR_GO(actual_obj_length <= length);

		/*increment buffer to next descriptor*/
		catalog_obj_buf += desc_size;
	}

	XDEBUG_EXIT_POINT;

	XDEBUG_LOW_REPORT_3(0u, "Num_of_descs:[%d],len:[%d],actual_len:[%d]",
		descriptor_count, length, actual_obj_length);
	
	return stat;

}
/*===========================================================================*/
PUBFUNC XSTATUS CTLG_OBJ_RegisterCB(CTLG_OBJ_CB ctlg_obj_cb, CTLG_OBJ_CLIENT ctlg_obj_client)
{
	XDEBUG_DEFINE_FUNC(CTLG_OBJ_RegisterCB)
	
	XSTATUS stat = X_OK;						/*function status*/

	XERR_CHECK_RAISE((ctlg_obj_cb != XNULL), stat, XCATALOG_ERR_INVALID_PARAMS);

	switch(ctlg_obj_client)
	{
	case E_CTLG_OBJ_CLIENT_DAM:
		DamCBFunc = ctlg_obj_cb;
		break;
	default:
		XDEBUG_ASSERT_ZERO("Unknown catalog_object client");
		stat = XCATALOG_ERR_INVALID_PARAMS;
	}

	XDEBUG_EXIT_POINT;
	return stat;

}

/*===========================================================================================
                  PRIVATE FUNCTIONS
===========================================================================================*/

PRVFUNC void CTLG_OBJ_ParseDescriptor(_in_ XUCHAR * ctlg_obj_buf, 
									  _out_ CTLG_OBJ_DESCRIPTOR * ctlg_obj_desc,
									  _out_ XULONG * desc_size)
{
	XDEBUG_DEFINE_FUNC(CTLG_OBJ_ParseDescriptor)

	ctlg_obj_desc->tag = 0;
	ctlg_obj_desc->length = 0;
	ctlg_obj_desc->payload = XNULL;
	*desc_size = 0;
	
	XERR_AB(ctlg_obj_buf != XNULL);
	
	/*tag*/
	ctlg_obj_desc->tag = (ctlg_obj_buf[DESCRIPTOR_TAG_POSITION] << 8) + ctlg_obj_buf[DESCRIPTOR_TAG_POSITION+1];
	*desc_size += 2;
	
	/*length*/
	ctlg_obj_desc->length = (ctlg_obj_buf[DESCRIPTOR_LENGTH_POSITION] << 8) + ctlg_obj_buf[DESCRIPTOR_LENGTH_POSITION+1];
	*desc_size += 2;

	/*payload*/
	ctlg_obj_desc->payload = &(ctlg_obj_buf[DESCRIPTOR_PAYLOAD_POSITION]);
	*desc_size += ctlg_obj_desc->length;
	
	XDEBUG_EXIT_POINT;
}
/* EOF */

