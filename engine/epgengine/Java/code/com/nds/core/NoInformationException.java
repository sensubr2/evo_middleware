package com.nds.core;

/**
 * This exception is raised when some information
 * could not be retrieved.
 */

public
class NoInformationException extends Exception
{

	public NoInformationException()
	  {
		super();
	  }
	
	  public NoInformationException(String s)
	  {
		super(s);
	  }

}

