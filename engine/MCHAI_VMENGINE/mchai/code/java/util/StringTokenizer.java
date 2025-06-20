/* ***************************************************************************
*  Copyright (c) 2002  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  Krakatoa 2
*  Task/Module Name    :  StringTokenizer() class
*  File Name           :  StringTokenizer.java
*  Author              :  Steve Coul
*  Originated          :  Steve Coul
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.1  $$Author:   CoulS  $$Date:   Jun 19 2002 08:53:12  $
*
******************************************************************************/

package java.util;

/**
 * A simple class for breaking a string of text into "tokens", based on a selection
 * of single character delimiters.
 *
 * <p>This class does not handle string delimiters, comments, quoted strings, or any other 
 * special processing.</p>
 * 
 * <p>The delimiter set can be configured at the time of creating the tokenizer object,
 * or can be modified throughout the parsing process (IE, modified per token).<p>
 *
 * <p>When constructing the tokenizer class it is possible to decide whether or not the
 * delimiters themselves are returned as tokens. If not returning delimiters, a token is
 * considered to be a maximal string of characters which <b>are not</b> a delimiter. If
 * delimiters may be returned, a token is either a maximal string of characters which 
 * are not a delimiter, <i>or</i> a single character string which is a delimiter.</p>
 */

public 
class StringTokenizer implements Enumeration
{
	private 
	int currentPosition;

	private 
	String str;

	private 
	String delim;

    private 
	boolean retDelims;

	/**
	 * Create a string tokenizer object for the given string. A default set 
	 * of delimiters <code>"\t\n\r\f"</code> is assigned, and the delimiters are never
	 * returned.
	 *
	 * @param	str		Source string to parse.
	 */
	public 
	StringTokenizer( String str )
	{
		this(str, " \t\n\r\f", false);
	}

	/** 
	 * Create a string tokenizer object for the given string. The delimiter characters
	 * to be used are passed as a string. The delimiters themselves are not returned
	 * as tokens.
	 *
	 * @param	str		Source string to parse.
	 * @param	delim	String of characters, each of which are delimiters.
	 */
	public 
	StringTokenizer(String str, String delim)
	{
		this(str, delim, false);
	}

	/**
	 * Create a string tokenizer object for the given string. The delimiter characters
	 * to be used are passed as a string. Returning (or not) of delimiters themselves
	 * as tokens are configurable.
	 * 
	 * @param	str				Source string to parse.
	 * @param	delim			String of characters, each of which are delimiters.
	 * @param	returnDelims	If <code>true</code> a delimiter is returned as a single character
	 *							token whenever encountered, otherwise delimiters are never returned.
	 */
    public 
	StringTokenizer(String str, String delim, boolean returnDelims)
    {
		this.str = str;
		this.delim = delim;
		this.retDelims = returnDelims;
		this.currentPosition = 0;
	}

	/**
	 * Test to see if there are any more tokens, which can be returned. If this method
	 * returns <code>true</code>, then a call to <code>nextToken</code> will successfully
	 * complete without raising an exception.
	 *
	 * <p>This is an optimisation for <code>countTokens</code> which simply returns
	 * <code>true</code> or <code>false</code><p>
	 * 
	 * @return <code>true</code> if there are more returnable tokens.
	 */
    public 
	boolean hasMoreTokens()
    {
		if ( retDelims == false )
		{
			skipDelimiters();
		}
		return ( currentPosition < str.length() );
	}

	/**
	 * Get the next token from the original string. If there are no more tokens to be
	 * returned, throw an exception.
	 *
	 * @return	Next token in sequence.
	 */
	public 
	String nextToken() throws NoSuchElementException
	{
		if (currentPosition < str.length() && delim.indexOf(str.charAt(currentPosition)) > -1)
		{
			if (retDelims) return str.substring(currentPosition, ++currentPosition);

			while (++currentPosition < str.length() && delim.indexOf(str.charAt(currentPosition)) > -1)
			{
				/* empty */
			}
		}
    
		if (currentPosition < str.length())
		{
			int start = currentPosition;
			while (++currentPosition < str.length() && delim.indexOf(str.charAt(currentPosition)) == -1)
			{
				/* empty */
			}
			return str.substring(start, currentPosition);
		}
		throw new NoSuchElementException();
	}

	/**
	 * Get the next token in the original string, after changing the delimiter set to a new one.
	 * If there are no more tokens in the sequence <i>after changing the delimiter set</i> an exception
	 * is raised.
	 *
	 * @param	delim		New delimiter set to use.
	 * @return  Next token in sequence.
	 */
	public 
	String nextToken(String delim) throws NoSuchElementException
	{
		this.delim = delim;
		return nextToken();
	}

	/**
	 * This is a wrapper for <code>hasMoreTokens()</code> which is used so that the <code>Enumeration</code>
	 * interface can be used.
	 */
	public 
	boolean hasMoreElements()
	{
	    return hasMoreTokens();
	}

	/**
	 * This is a wrapper for <code>nextToken()</code> which is used so that the <code>Enumeration</code> 
	 * interface can be used.
	 */
	public 
	Object nextElement() throws NoSuchElementException
	{
	    return nextToken();
	}

	/**
	 * Return a count, which reflects the number of times <code>nextToken()</code> can be called
	 * without error.
	 *
	 * @return	Number of returnable tokens left given the current delimiter set.
	 */
	public int countTokens()
	{
	    int count = 0;
	    int delimiterCount = 0;
	    boolean tokenFound = false;		// Set when a non-delimiter is found
	    int tmpPos = currentPosition;

		while (tmpPos < str.length())
		{
			if (delim.indexOf(str.charAt(tmpPos++)) > -1)
			{
				if (tokenFound)
				{
					count++;
					tokenFound = false;
				}
			    delimiterCount++;		// Increment for this delimiter
			} else {
				tokenFound = true;

				while (tmpPos < str.length() && delim.indexOf(str.charAt(tmpPos)) == -1)
					++tmpPos;
			}
		}

		if (tokenFound) count++;

		return retDelims ? count + delimiterCount : count;
	}


	private
	void skipDelimiters()
	{
		while (currentPosition < str.length() && delim.indexOf(str.charAt(currentPosition)) > -1)
		{
			currentPosition++;
		}
	}

}
