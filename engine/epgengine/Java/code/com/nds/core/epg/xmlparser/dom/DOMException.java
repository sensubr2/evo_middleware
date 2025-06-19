//[FEATURE_XMLDOM_PARSER_START]//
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
*  Task/Module Name    :  XMLParser - Document Object Module (DOM)
*  File Name           :  DOMException.java
*  Author              :  Mazahir Andaleeb
*  Originated          :  Mazahir Andaleeb
*
******************************************************************************/

package com.nds.core.epg.xmlparser.dom;

import com.nds.buildconfig.BuildConfig;

/**
 * <p>
 *   The class <code>DOMException</code> is used by any method within the
 *   com.nds.dom package which can raise an exception. All DOM exceptions
 *   are of this type.
 * </p>
 */

public class DOMException extends RuntimeException
{
	/** Unknown Error. */
    public final static int     UNKNOWN_ERROR                       = -1;
    /** For Successfull Cases. */
    public final static int     IXML_SUCCESS                        = 0;
    /**  If index or size is negative, or greater than the allowed value. */
    public final static int     IXML_INDEX_SIZE_ERR                 = 1;
    /** If the specified range of text does not fit into a DOMString. */
    public final static int     IXML_DOMSTRING_SIZE_ERR             = 2;
    /**  If any node is inserted somewhere it doesn't belong. */
    public final static int     IXML_HIERARCHY_REQUEST_ERR          = 3;
    /** If a node is used in a different document than the one that created it (that doesn't support it). */
    public final static int     IXML_WRONG_DOCUMENT_ERR             = 4;
    /** If an invalid or illegal character is specified, such as in a name. */
    public final static int     IXML_INVALID_CHARACTER_ERR          = 5;
    /**  If data is specified for a node which does not support data. */
    public final static int     IXML_NO_DATA_ALLOWED_ERR            = 6;
    /** If an attempt is made to modify an object where modifications are not allowed. */
    public final static int     IXML_NO_MODIFICATION_ALLOWED_ERR    = 7;
    /**  If an attempt is made to reference a node in a context where it does not exist. */
    public final static int     IXML_NOT_FOUND_ERR                  = 8;
    /**  If the implementation does not support the requested type of object or operation. */
    public final static int     IXML_NOT_SUPPORTED_ERR              = 9;
    /** If an attempt is made to add an attribute that is already in use elsewhere. */
    public final static int     IXML_INUSE_ATTRIBUTE_ERR            = 10;
    /** If an attempt is made to use an object that is not, or is no longer, usable. */
    public final static int     IXML_INVALID_STATE_ERR              = 11;
    /** If an invalid or illegal string is specified. */
    public final static int     IXML_SYNTAX_ERR                     = 12;
    /** If an attempt is made to modify the type of the underlying object. */
    public final static int     IXML_INVALID_MODIFICATION_ERR       = 13;
    /** If an attempt is made to create or change an object in a way which is incorrect with regard to namespaces. */
    public final static int     IXML_NAMESPACE_ERR                  = 14;
    /** If a parameter or an operation is not supported by the underlying object. */
    public final static int     IXML_INVALID_ACCESS_ERR             = 15;

    /** If the file doesn't exist. */
    public final static int     IXML_NO_SUCH_FILE                   = 16;
    /** If Memory is not sufficient for the requested operation. */
    public final static int     IXML_INSUFFICIENT_MEMORY            = 17;
    /** If the requested completed. */
    public final static int     IXML_FILE_DONE                      = 18;
    /** In case of invalid parameters. */
    public final static int     IXML_INVALID_PARAMETER              = 19;
    /** Generic return code for failure. */
    public final static int     IXML_FAILED                         = 20;
    /** If there is no data corresponding to the item number specified. */
    public final static int     IXML_INVALID_ITEM_NUMBER            = 21;
    /** If the data requested is not available. */
    public final static int     ERR_XMLDOM_DATA_NOT_AVAILABLE       = 22;
    /** If the requested data or params to too big to fit in. */
    public final static int     ERR_XMLDOM_STRING_TOO_BIG           = 23;
    /** In case of bad dom context. */
    public final static int     ERR_XMLDOM_BAD_CONTEXT              = 24;

    private
    int exceptionCode       =   0;

	/**
	 * Constructor which takes a exception id and string as the input.
	 *
	 * @param exceptionID
	 *            exception Id of the Exception.
	 * @param msg
	 *            Message String
	 */
    public
    DOMException(final int code, final String message)
    {
        super(message);
        exceptionCode = code;
    }

	/**
	 * Constructor which takes a exception id as the input.
	 *
	 * @param exceptionID
	 *            exception Id of the Exception.
	 */
    public
    DOMException(final int code)
    {
        super(getMessage(code));
        exceptionCode = code;

    }

	/**
	 * Method is used to get the exception id.
	 *
	 * @return the exception id.
	 */
	public int getExceptionID() {
		return this.exceptionCode;
	}

    /* Package level */
    final static
    int getExceptionCodeFromNative( final short code )
    {
        if ( code == IXML_SUCCESS ) return 0;          /* OK */
        int rc  =   UNKNOWN_ERROR;

        switch( code )
        {
			case 1:         rc = IXML_INDEX_SIZE_ERR;				break;
			case 2:         rc = IXML_DOMSTRING_SIZE_ERR;			break;
			case 3:         rc = IXML_HIERARCHY_REQUEST_ERR;		break;
			case 4:         rc = IXML_WRONG_DOCUMENT_ERR;			break;
			case 5:         rc = IXML_INVALID_CHARACTER_ERR;		break;
			case 6:         rc = IXML_NO_DATA_ALLOWED_ERR;			break;
			case 7:         rc = IXML_NO_MODIFICATION_ALLOWED_ERR;	break;
			case 8:         rc = IXML_NOT_FOUND_ERR;				break;
			case 9:         rc = IXML_NOT_SUPPORTED_ERR;			break;
			case 10:        rc = IXML_INUSE_ATTRIBUTE_ERR;			break;
			case 11:        rc = IXML_INVALID_STATE_ERR;			break;
			case 12:        rc = IXML_SYNTAX_ERR;					break;
			case 13:        rc = IXML_INVALID_MODIFICATION_ERR;		break;
			case 14:        rc = IXML_NAMESPACE_ERR;				break;
			case 15:        rc = IXML_INVALID_ACCESS_ERR;			break;
			case 101:       rc = IXML_NO_SUCH_FILE;					break;
			case 102:       rc = IXML_INSUFFICIENT_MEMORY;			break;
			case 104:       rc = IXML_FILE_DONE;					break;
			case 105:       rc = IXML_INVALID_PARAMETER;			break;
			case 106:       rc = IXML_FAILED;						break;
			case 107:       rc = IXML_INVALID_ITEM_NUMBER;			break;
			case 3000:      rc = ERR_XMLDOM_DATA_NOT_AVAILABLE;		break;
			case 3001:      rc = ERR_XMLDOM_STRING_TOO_BIG;			break;
			case 3002:      rc = ERR_XMLDOM_BAD_CONTEXT;			break;
			default:												break;
        }
        return rc;
    }

	/**
	 * Gets the error message of the id specified
	 *
	 * @param exceptionID
	 *            exception identifier
	 *
	 * @return String message
	 */
	public static String getMessage(final int exceptionID) {
		String message = null;

		if (BuildConfig.IS_DEBUG_BUILD) {
			switch (exceptionID) {
			case IXML_INDEX_SIZE_ERR:
				message = "IXML INDEX SIZE ERR";
				break;

			case IXML_DOMSTRING_SIZE_ERR:
				message = "IXML DOMSTRING SIZE ERR";
				break;
			case IXML_HIERARCHY_REQUEST_ERR:
				message = "IXML HIERARCHY REQUEST ERR";
				break;
			case IXML_WRONG_DOCUMENT_ERR:
				message = "IXML WRONG DOCUMENT ERR";
				break;
			case IXML_INVALID_CHARACTER_ERR:
				message = "IXML INVALID CHARACTER ERR";
				break;
			case IXML_NO_DATA_ALLOWED_ERR:
				message = "IXML NO DATA ALLOWED ERR";
				break;
			case IXML_NO_MODIFICATION_ALLOWED_ERR:
				message = "IXML NO MODIFICATION ALLOWED ERR";
				break;
			case IXML_NOT_FOUND_ERR:
				message = "IXML NOT FOUND ERR";
				break;
			case IXML_NOT_SUPPORTED_ERR:
				message = "IXML NOT SUPPORTED ERR";
				break;
			case IXML_INUSE_ATTRIBUTE_ERR:
				message = "IXML INUSE ATTRIBUTE ERR";
				break;
			case IXML_INVALID_STATE_ERR:
				message = "IXML INVALID STATE ERR";
				break;
			case IXML_SYNTAX_ERR:
				message = "IXML SYNTAX ERR";
				break;
			case IXML_INVALID_MODIFICATION_ERR:
				message = "IXML INVALID MODIFICATION ERR";
				break;
			case IXML_NAMESPACE_ERR:
				message = "IXML NAMESPACE ERR";
				break;
			case IXML_INVALID_ACCESS_ERR:
				message = "IXML INVALID ACCESS ERR";
				break;
			case IXML_NO_SUCH_FILE:
				message = "IXML NO SUCH FILE";
				break;
			case IXML_INSUFFICIENT_MEMORY:
				message = "IXML INSUFFICIENT MEMORY";
				break;
			case IXML_FILE_DONE:
				message = "IXML FILE DONE";
				break;
			case IXML_INVALID_PARAMETER:
				message = "IXML INVALID PARAMETER";
				break;
			case IXML_FAILED:
				message = "IXML FAILED";
				break;
			case IXML_INVALID_ITEM_NUMBER:
				message = "IXML INVALID ITEM NUMBER";
				break;
			case ERR_XMLDOM_DATA_NOT_AVAILABLE:
				message = "ERR XMLDOM DATA NOT AVAILABLE";
				break;
			case ERR_XMLDOM_STRING_TOO_BIG:
				message = "ERR XMLDOM STRING TOO BIG";
				break;
			case ERR_XMLDOM_BAD_CONTEXT:
				message = "ERR XMLDOM BAD CONTEXT";
				break;
			default:
				break;
			}
		}
		return message;
	}
}
//[FEATURE_XMLDOM_PARSER_END]//