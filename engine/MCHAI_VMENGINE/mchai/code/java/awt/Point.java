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
*  Task/Module Name    :  java.awt.Point object implementation
*  File Name           :  Point.java
*  Author              :  Steve Coul
*  Originated          :  Steve Coul
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.3  $$Author:   kings  $$Date:   May 07 2003 16:46:52  $
*
******************************************************************************/

package java.awt;

/**
 * <p>
 * A point representing a location in (x, y) coordinate space, specified
 * in integer precision.
 * </P>
 *
 * <h3>Interfaces not implemented</h3>
 *
 * <li><code>java.lang.Cloneable</code></li>
 * <li><code>java.io.Serializable</code></li>
 *
 * <h3>SuperClasses not implemented</h3>
 *
 * <li><code>java.awt.geom.Point2D</code></li>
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
class Point 
{

    /**
     * The <i>x</i> coordinate.
     * If no <i>x</i> coordinate is set it will default to '0'.
     *
     * @serial
     * @see #getLocation()
     * @see #move(int, int)
     */
    public int x;

    /**
     * The <i>y</i> coordinate. 
     * If no <i>y</i> coordinate is set it will default to '0'.
     *
     * @serial
     * @see #getLocation()
     * @see #move(int, int)
     */
    public int y;

	/* ******************************************************************** */

    /**
     * Constructs and initializes a point at the origin 
     * (0,&nbsp;0) of the coordinate space. 
     */
    public 
	Point() 
	{
		this(0, 0);
    }

    /**
     * Constructs and initializes a point with the same location as
     * the specified <code>Point</code> object.
     * @param       p a point.
     */
    public 
	Point(Point p) 
	{
		this(p.x, p.y);
    }

    /**
     * Constructs and initializes a point at the specified 
     * (<i>x</i>,&nbsp;<i>y</i>) location in the coordinate space. 
     * @param       x   the <i>x</i> coordinate.
     * @param       y   the <i>y</i> coordinate.
     */
    public 
	Point(int x, int y) 
	{
		this.x = x;
		this.y = y;
    }

	/* ******************************************************************** */

    /**
     * Returns the location of this point.
     * @return      a copy of this point, at the same location.
     * @see         java.awt.Point#setLocation(java.awt.Point)
     * @see         java.awt.Point#setLocation(int, int)
     */
    public 
	Point getLocation() 
	{
		return new Point(x, y);
    }	

    /**
     * Sets the location of the point to the specified location.
     * @param       p  a point, the new location for this point.
     * @see         java.awt.Point#getLocation
     */
    public 
	void setLocation(Point p) 
	{
		setLocation(p.x, p.y);
    }	

    /**
     * Changes the point to have the specified location.
     * <p>
     * Its behavior is identical with <code>move(int,&nbsp;int)</code>.
     * @param       x  the <i>x</i> coordinate of the new location.
     * @param       y  the <i>y</i> coordinate of the new location.
     * @see         java.awt.Point#getLocation
     * @see         java.awt.Point#move(int, int)
     */
    public 
	void setLocation(int x, int y) 
	{
		move(x, y);
    }	

    /**
     * Moves this point to the specified location in the 
     * (<i>x</i>,&nbsp;<i>y</i>) coordinate plane. 
     * @param       x  the <i>x</i> coordinate of the new location.
     * @param       y  the <i>y</i> coordinate of the new location.
     */
    public 
	void move(int x, int y) 
	{
		this.x = x;
		this.y = y;
    }	
	
    /**
     * Translates this point, at location (<i>x</i>,&nbsp;<i>y</i>), 
     * by <code>dx</code> along the <i>x</i> axis and <code>dy</code> 
     * along the <i>y</i> axis so that it now represents the point 
     * (<code>x</code>&nbsp;<code>+</code>&nbsp;<code>dx</code>, 
     * <code>y</code>&nbsp;<code>+</code>&nbsp;<code>dy</code>). 
     * @param       x   the distance to move this point 
     *                            along the <i>x</i> axis.
     * @param       y    the distance to move this point 
     *                            along the <i>y</i> axis.
     */
    public 
	void translate(int x, int y) 
	{
		this.x += x;
		this.y += y;
    }	

	/* ******************************************************************** */

    /**
     * Determines whether two points are equal. Two instances of
     * <code>Point</code> are equal if the values of their 
     * <code>x</code> and <code>y</code> member fields, representing
     * their position in the coordinate space, are the same.
     * @param      obj   an object to be compared with this point.
     * @return     <code>true</code> if the object to be compared is
     *                     an instance of <code>Point</code> and has
     *                     the same values; <code>false</code> otherwise.
     */
    public 
	boolean equals(Object obj) 
	{
		if (obj instanceof Point) 
		{
			Point pt = (Point)obj;
			return (x == pt.x) && (y == pt.y);
		}
		return false;
    }

    /**
     * Returns a string representation of this point and its location 
     * in the (<i>x</i>,&nbsp;<i>y</i>) coordinate space. This method is 
     * intended to be used only for debugging purposes, and the content 
     * and format of the returned string may vary between implementations. 
     * The returned string may be empty but may not be <code>null</code>.
     * 
     * @return  a string representation of this point.
     */
    public 
	String toString() 
	{
		return "[x=" + x + ",y=" + y + "]";
    }

	/* ******************************************************************** */
}

