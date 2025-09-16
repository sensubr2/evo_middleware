/*******************************************************************************
 *
 * ca_conv -- XTV Services (Metadata) public ca conversione file
 *
 * This file contains definitions for access to various functions provided by
 * the XTV Services (Metadata) component, for activating CA conversion.
 *
 * Copyright (C) 2005 NDS.  All rights reserved.
 *
 *	last modified by Oren Meiri
 *
 ******************************************************************************/

#ifndef _INC_META_CA_CONV
#define _INC_META_CA_CONV

/*
  Define identification string for the Hello message.
 */
#define _INC_META_CA_CONV_HELLO	"$Workfile: ca_conv.h $"


/******************** TYPE DEFINITIONS ****************************************/


typedef void (*META_FN_CONVERT_END)	(META_CONTEXT			contextHandle,
									 META_STATUS			conversionStatus);

typedef void (*META_FN_CONVERT_PROG)	(META_CONTEXT			contextHandle,
										 META_TIME				convertedSoFar,
										 META_STATUS			conversionStatus);


/******************** GLOBAL FUNCTION PROTOTYPES ******************************/

META_STATUS MetaStartCaConversion	(META_FILE_DIR			directoryHandle,
									 XCONNECTION			connectionHandle,
									 XBOOL					resumeAllowed,
									 META_FN_CONVERT_END	fnCaConvertEnd,
									 META_FN_CONVERT_PROG	fnCaConvertProgress,
									 META_CONTEXT			*pContextHandle);

META_STATUS MetaStopCaConversion	(META_CONTEXT			contextHandle,
									 XBOOL					resumeLater);


#endif  /* _INC_META_CA_CONV */
