/****************************************************************************
 *     Copyright (c) 1998-2008, Broadcom Corporation
 *     All Rights Reserved
 *     Confidential Property of Broadcom Corporation
 *
 *  THIS SOFTWARE MAY ONLY BE USED SUBJECT TO AN EXECUTED SOFTWARE LICENSE
 *  AGREEMENT  BETWEEN THE USER AND BROADCOM.  YOU HAVE NO RIGHT TO USE OR
 *  EXPLOIT THIS MATERIAL EXCEPT SUBJECT TO THE TERMS OF SUCH AN AGREEMENT.
 *
 * $brcm_Workfile: hx_vcr.c $
 * $brcm_Revision: 97454_NDS_HDI4_Integration/agadre_NDS_HDI4_MX/1 $
 * $brcm_Date: 5/15/08 11:55a $
 *
 * Module Description:
 *
 * Revision History:
 *
 * $brcm_Log: /HDI/Hdi_4/vcr/hx_vcr.c $
 * 
 * 97454_NDS_HDI4_Integration/agadre_NDS_HDI4_MX/1   5/15/08 11:55a agadre
 * CSP166874: Add HDI4 play and record function HDISavePmtDataXt
 * 
 * cnovak_97454_NDS_HDI4/3   3/7/08 10:34a cnovak
 * CSP156830: Comment out HDISavePmtDataXt() for now.
 * 
 * cnovak_97454_NDS_HDI4/2   3/6/08 11:39a cnovak
 * CSP156830: Fixed include files and compile issues.
 * 
 * cnovak_97454_NDS_HDI4/1   3/5/08 2:11p cnovak
 * CSP156830: Initial Revision
 * 
 ***************************************************************************/

#include "type.h"
#include "xtvtypes.h"
#include "hditype.h"
#include "hdidemux.h"
#include "hx_vcr.h"
#include "xtvtypes.h"

#include "bstd.h"
#include "bkni.h"

#include "hx_vcr_priv.h"

BDBG_MODULE(hx_vcr);

/****************************************************************************
	Debug Defines
****************************************************************************/

/****************************************************************************
	Defines and Constants
****************************************************************************/

/****************************************************************************
	Structures 
****************************************************************************/

/****************************************************************************
	Context
****************************************************************************/
#if 0
typedef struct {

} HXVCR_Context;

static HXVCR_Context gVcrContext;
#endif

/****************************************************************************
	Static Function Prototypes
****************************************************************************/

/****************************************************************************
****************************************************************************/
HDI_STATUS 
BCMVcrInit(void)
{
	/* Initialize XTV */
 	BCMVcrInit_priv();

	return OK;
}

/****************************************************************************
****************************************************************************/
HDI_STATUS 
HDIOpenRecordXt(XCONNECTION xconnection,
                           UBYTE *path,
                           FILE_OPEN_MODE mode,
                           TAG *tag_p)
{
	BDBG_MSG(("HDIOpenRecordXt : Xcon = %d File = %s Modem = %d Tag = %p",
			  xconnection, path, mode, tag_p));

	if (BCMVcr_OpenRecordXt(xconnection, path, mode, tag_p) != BERR_SUCCESS)
	{
		return NOT_OK;
	}
	else
	{
		return OK;
	}
}

/****************************************************************************
****************************************************************************/
HDI_STATUS 
HDIStartRecordXt(TAG handle)
{
	BDBG_MSG(("HDIStartRecordXt : Tag = %p", handle));
	if (BCMVcr_StartRecordXt(handle) != BERR_SUCCESS)
	{
		return NOT_OK;
	}
	else
	{
		return OK;
	}
}

/****************************************************************************
****************************************************************************/
HDI_STATUS 
HDIStopRecordXt(TAG handle)
{
	BDBG_MSG(("HDIStopRecordXt : Tag = %p", handle));
	if (BCMVcr_StopRecordXt(handle) != BERR_SUCCESS)
	{
		return NOT_OK;
	}
	else
	{
		return OK;
	}	
}

/****************************************************************************
****************************************************************************/

HDI_STATUS 
HDIOpenPlayXt(XCONNECTION xconnection, UBYTE *path_p, TAG *tag_p)
{	
	BDBG_MSG(("HDIOpenPlayXt : xconnection = %p path = %s tap = %p", 
			  xconnection, path_p, tag_p));

	if (BCMVcr_OpenPlayXt(xconnection, path_p, tag_p) != BERR_SUCCESS)
	{
		return NOT_OK;
	}
	else
	{
		return OK;
	}		
}

/****************************************************************************
****************************************************************************/
HDI_STATUS 
HDIStartPlayXt(TAG tag)
{
	BDBG_MSG(("HDIStartPlayXt : Tag = %p", tag));

	if (BCMVcr_StartPlayXt(tag) != BERR_SUCCESS)
	{
		return NOT_OK;
	}
	else
	{
		return OK;
	}		
}

/****************************************************************************
****************************************************************************/
HDI_STATUS 
HDISetPlaySpeedXt(TAG tag, LONG speed)
{
	BDBG_MSG(("HDISetPlaySpeedXt : Tag = %p speed = %ld", tag, speed));

	if (BCMVcr_SetPlaySpeedXt(tag, speed) != BERR_SUCCESS)
	{
		return NOT_OK;
	}
	else
	{
		return OK;
	}	
}

/****************************************************************************
****************************************************************************/
HDI_STATUS 
HDISetPlayPositionXt(TAG tag, OFFSET_TYPE offset_type, LONG offset)
{
	BDBG_MSG(("HDISetPlayPositionXt : Tag = %p offset_type = %d offset = %ld",
			  tag, offset_type, offset));
	if (BCMVcr_SetPlayPositionXt(tag, offset_type, offset) != BERR_SUCCESS)
	{
		return NOT_OK;
	}
	else
	{
		return OK;
	}	
}

/****************************************************************************
****************************************************************************/
HDI_STATUS 
HDIGetPlayPositionXt(TAG tag, ULONG *offset_p)
{

	BDBG_MSG(("HDIGetPlayPositionXt : Tag = %p", tag)); 

	if (BCMVcr_GetPlayPositionXt(tag, offset_p) != BERR_SUCCESS)
	{
		return NOT_OK;
	}
	else
	{
		BDBG_MSG(("HDIGetPlayPositionXt : return offset = %lu", *offset_p)); 
		return OK;
	}		
}

/****************************************************************************
****************************************************************************/
HDI_STATUS 
HDIGetFileDurationXt(TAG tag, ULONG *duration_p)
{
	BDBG_MSG(("HDIGetFileDurationXt : Tag = %p", tag)); 
	
	if (BCMVcr_GetFileDurationXt(tag, duration_p) != BERR_SUCCESS)
	{
		return NOT_OK;
	}
	else
	{
		BDBG_MSG(("HDIGetFileDurationXt : return duration = %lu", *duration_p)); 
		return OK;
	}	
}

/****************************************************************************
****************************************************************************/
HDI_STATUS 
HDIStopPlayXt(TAG tag)
{
	BDBG_MSG(("HDIStopPlayXt : tag = %08x", tag));

	if (BCMVcr_StopPlayXt(tag) != BERR_SUCCESS)
	{
		return NOT_OK;
	}
	else
	{
		return OK;
	}	
}

/****************************************************************************
****************************************************************************/
HDI_STATUS 
HDICloseFileXt(TAG tag)
{
	BDBG_MSG(("HDICloseFileXt : tag = %08x", tag));

	if (BCMVcr_CloseFileXt(tag) != BERR_SUCCESS)
	{
		return NOT_OK;
	}
	else
	{
		return OK;
	}		
}

/****************************************************************************
****************************************************************************/
HDI_STATUS 
HDISavePmtDataXt(XCONNECTION xconnection, USHORT data_length, UBYTE *PmtData)
{
	if (BCMVcr_SavePmtData(xconnection, data_length, PmtData) != BERR_SUCCESS)
	{
		return NOT_OK;
	}
	else
	{
		return OK;
	}
}






 
