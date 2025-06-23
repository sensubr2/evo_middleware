//[FEATURE_GAMESENGINE_START]//


package com.nds.core.gamesengine;

/**
 * The class used to define exceptions from the Games Engine
 * @author joelj
 *
 */
public class GamesEngineException extends RuntimeException
{
	/**
	 * Native implementation to get the error string.  
	 * @return error string that will identify the type of exception
	 */
	private native String getErrorString();
	
	/**
	 * Create a new instance of GamesEngineException
	 */
    public GamesEngineException()
	{
		super();
    }
	
    /**
     * Creates an exception object and initializes it
     * @param message The description of the type of message.
     */
	public GamesEngineException(String message)
	{
		super(message);
    }

	/**
	 * Gets the current type of error which caused the exception
	 * @return error string that will identify the type of exception.
	 */
	public String getErrorMessage()
	{
		return(getErrorString());
	}
}

//[FEATURE_GAMESENGINE_END]//


