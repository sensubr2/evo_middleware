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
*  Task/Module Name    :  java.awt.Dimension object implementation
*  File Name           :  Dimension.java
*  Author              :  Steve Coul
*  Originated          :  Steve Coul
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.1  $$Author:   Couls  $$Date:   28 Mar 2002 16:05:26  $
*
******************************************************************************/

package java.awt;

/**
 * <p>
 * The Dimension class encapsulates the width and height of a component (in integer precision) 
 * in a single object. The class is associated with certain properties of components. Several 
 * methods defined by the Component class and the LayoutManager interface return a Dimension 
 * object. 
 * </p>
 *
 * <p>
 * Normally the values of width and height are non-negative integers. The constructors that allow 
 * you to create a dimension do not prevent you from setting a negative value for these properties. 
 * If the value of width or height is negative, the behavior of some methods defined by other 
 * objects is undefined. 
 * </P>
 *
 * <h3>Interfaces not implemented</h3>
 *
 * <li><code>java.io.Serializable</code></li>
 * <li><code>java.lang.Cloneable</code></li>
 *
 * <h3>SuperClasses not implemented</h3>
 *
 * <li><code>java.awt.geom.Dimension2D</code></li>
 *
 * <h3>Local Methods not implemented</h3>
 *
 * <p> none </p>
 *
 * <h3>NDS Specific Methods Added</h3>
 *
 * <p> none </p>
 *
 */
public 
class Dimension
{

    /**
     * The width dimension. Negative values can be used. 
     *
     * @see #getSize
     * @see #setSize
     */
	public
	int width;

    /**
     * The height dimension. Negative values can be used. 
     *
     * @see #getSize
     * @see #setSize
     */
	public
	int height;

	/* ******************************************************************** */

    /** 
     * Creates an instance of <code>Dimension</code> with a width 
     * of zero and a height of zero. 
     */
	public
	Dimension()
	{
		this( 0, 0 );
	}

    /** 
     * Creates an instance of <code>Dimension</code> whose width  
     * and height are the same as for the specified dimension. 
	 *
     * @param    d   the specified dimension for the 
     *               <code>width</code> and 
     *               <code>height</code> values.
     */	
	public
	Dimension( Dimension d )
	{
		this(d.width, d.height);
	}

    /** 
     * Constructs a Dimension and initializes it to the specified width and
     * specified height.
     * @param width the specified width dimension
     * @param height the specified height dimension
     */
	public
	Dimension( int width, int height )
	{
		this.width = width;
		this.height = height;
	}

	/* ******************************************************************** */

    /**
     * Gets the size of this <code>Dimension</code> object.
     * This method is included for completeness, to parallel the
     * <code>getSize</code> method defined by <code>Component</code>.
     * @return   the size of this dimension, a new instance of 
     *           <code>Dimension</code> with the same width and height.	
	 */
	public
	Dimension getSize()
	{
		return new Dimension(width, height);
	}

    /**
     * Set the size of this <code>Dimension</code> object to the specified size.
     * This method is included for completeness, to parallel the
     * <code>setSize</code> method defined by <code>Component</code>.
     * @param    d  the new size for this <code>Dimension</code> object.
	 */
	public
	void setSize( Dimension d )
	{
		setSize( d.width, d.height );
	}

    /**
     * Set the size of this <code>Dimension</code> object 
     * to the specified width and height.
     * This method is included for completeness, to parallel the
     * <code>setSize</code> method defined by <code>Component</code>.
     * @param    width   the new width for this <code>Dimension</code> object.
     * @param    height  the new height for this <code>Dimension</code> object.
     */
	public
	void setSize( int width, int height )
	{
		this.width = width;
		this.height = height;
	}

	/* ******************************************************************** */

    /**
     * Checks whether two dimension objects have equal values.
     */
	public
	boolean equals( Object obj )
	{
		if (obj instanceof Dimension) 
		{
		    Dimension d = (Dimension)obj;
			return (width == d.width) && (height == d.height);
		}
		return false;
    }

    /**
     * Returns the hash code for this Dimension.
     *
     * @return    a hash code for this Dimension.
     */
    public int hashCode() 
	{
        int sum = width + height;
        return sum * (sum + 1)/2 + width;
    }

    /**
     * Returns a string representation of the values of this 
     * <code>Dimension</code> object's <code>height</code> and 
     * <code>width</code> fields. This method is intended to be used only 
     * for debugging purposes, and the content and format of the returned 
     * string may vary between implementations. The returned string may be 
     * empty but may not be <code>null</code>.
     * 
     * @return  a string representation of this <code>Dimension</code> 
     *          object.
     */
	public
	String toString()
	{
		return "Dimension " + width + "," + height;
	}

	/* ******************************************************************** */
}

