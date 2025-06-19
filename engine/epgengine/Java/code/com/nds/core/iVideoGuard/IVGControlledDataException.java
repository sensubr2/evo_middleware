
package com.nds.core.iVideoGuard;
//[FEATURE_IVG_START]//
/**
 * This exception is raised from an IVGControlledData() object when something
 * went wrong.
 */
public 
class IVGControlledDataException extends RuntimeException
{
	/** Request failed. Specified media type is not supported */
	public static final int	MEDIA_IS_NOT_SUPPORTED		=	1;
	/** Request failed. There are not enough resources to complete the request */
	public static final int	OUT_OF_RESOURCES			=	2;
	/** Request failed. Certificate provided by the application was no valid */
	public static final int	BAD_CERTIFICATE				=	3;
	/** Request failed. Application provided no or invalid encryption key */
	public static final int	INVALID_ENCRYPTION_KEY		=	4;
	/** Request failed. Application has insufficient rights to complete the request */
	public static final int	INSUFFICIENT_RIGHTS			=	5;
	/** Request failed. File with specified name and certificate already exists */
	public static final int	FILE_ALREADY_EXISTS			=	6;
	/** Request failed. The file is already opened */
	public static final int	FILE_IS_ALREADY_OPENED		=	7;
	/** Request failed. File with specified name and certificate was not found */
	public static final int	FILE_NOT_FOUND				=	8;
	/** Request failed. At least one of the supplied request arguments has a value that was not recognised by the system as valid. */
	public static final int	BAD_ARGUMENT				=	9;
	/** Request failed. */
	public static final int	ERROR						=	10;

	/**
	 * The actual code associated with this exception.
	 */
	public 
	int		code;

	public
	IVGControlledDataException( int code )
	{
		super("IVGCD:"+code);
		this.code = code;
	}
}
//[FEATURE_IVG_END]//