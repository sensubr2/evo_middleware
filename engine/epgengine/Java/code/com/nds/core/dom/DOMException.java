/*****************************************************************************
*  Copyright (c) 2001  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  NDS Java Platform
*  Task/Module Name    :  Document Object Module
*  File Name           :  DOMException.java
*  Author              :  Steve Coul
*  Originated          :  Steve Coul
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.2  $$Author:   Couls  $$Date:   16 Apr 2002 13:41:08  $
*
******************************************************************************/
package com.nds.core.dom;
//[FEATURE_BDOM_START]//

/**
 * <p>
 *   The class <code>DOMException</code> is used by any method within the 
 *   com.nds.dom package which can raise an exception. All DOM exceptions 
 *   are of this type.
 * </p>
 *
 * @author Steve Coul (NDS)
 * @version 2.0
 */

public class DOMException extends RuntimeException
{
	public final static int UNKNOWN_ERROR				=	-1;
	public final static int NOT_SUPPORTED_ERR			=	1;
	public final static int STRING_TOO_BIG				=	2;
	public final static int INVALID_NODE_TYPE			=	3;
	public final static int BAD_CONTEXT					=	4;
	public final static int UNKNOWN_BINARY_ENCODING		=	5;
	public final static int DATA_NOT_READY				=	6;

	public
	int	exceptionCode		=	0;

    public 
	DOMException(int code, String message) 
	{
		super();
		exceptionCode = code;
    }

    public 
	DOMException(int code) 
	{
		super();
		exceptionCode = code;
    }

	/* Package level */
	final static
	int	getExceptionCodeFromNative( short code )
	{	
		if ( code == 0 ) return 0;			/* OK */
		int rc	=	UNKNOWN_ERROR;

		/* Please note that these error numbers are from Core API */
		switch (code) {
		case 3000:
			rc = DATA_NOT_READY;
			break;
		case 3001:
			rc = STRING_TOO_BIG;
			break;
		case 3002:
			rc = INVALID_NODE_TYPE;
			break;
		case 3003:
			rc = BAD_CONTEXT;
			break;
		case 3004:
			rc = UNKNOWN_BINARY_ENCODING;
			break;
		default:
			break;
		}
		return rc;
	}
}

//[FEATURE_BDOM_END]//