
package com.nds.core.iVideoGuard;
//[FEATURE_IVG_START]//

/**
 * This exception is raised from an IVGBMail() object when an error
 * occurs that is specific to B-Mail access.
 */
public class IVGBMailException extends RuntimeException
{
	/** Request failed. Specified B-Mail index is beyond those available in the verifier */
	public static final int	INDEX_OUT_OF_BOUNDS		= 1;

	/** Request failed. An attempt was made to delete an undeletable B-Mail */
	public static final int	BMAIL_NOT_DELETABLE		= 3;

	/**
	 * The actual code associated with this exception.
	 */
	public int code;

	public IVGBMailException( int code )
	{
		super("IVGBMail:"+code);
		this.code = code;
	}
}
//[FEATURE_IVG_END]//