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
*  Task/Module Name    :  java.awt.Polygon object implementation
*  File Name           :  Polygon.java
*  Author              :  Steve Coul
*  Originated          :  Steve Coul
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.4  $$Author:   kings  $$Date:   May 07 2003 16:46:50  $
*
******************************************************************************/

package java.awt;

/**
 * <p>
 * The Polygon class encapsulates a description of a closed, two-dimensional region
 * within a coordinate space. This region is bounded by an arbitrary number of line
 * segments, each of which is one side of the polygon. Internally, a polygon comprises
 * of a list of (x, y) coordinate pairs, where each pair defines a vertex of the
 * polygon, and two successive pairs are the endpoints of a line that is a side of
 * the polygon. The first and final pairs of (x, y) points are joined by a line
 * segment that closes the polygon. This Polygon is defined with an even-odd
 * winding rule. The WIND_EVEN_ODD rule specifies that a point lies inside the path
 * if a ray drawn in any direction from that point to infinity is crossed by path segments an odd number of times.
 * See WIND_EVEN_ODD for a definition of the even-odd winding rule.
 * This class's hit-testing methods, which include the <code>contains</code>, <code>intersects</code> and
 * <code>inside</code> methods, use the insideness definition described in the Shape class
 * comments.
 * </P>
 *
 * <h3>NDS Note</h3>
 *
 * <p>The NDS implementation currently only supports convex polygons where the
 * points are specified in a <i>clockwise</i> direction.</p>
 *
 * <h3>Interfaces not implemented</h3>
 *
 * <li><code>java.io.Serializable</code></li>
 *
 * <h3>SuperClasses not implemented</h3>
 *
 * <p> none </p>
 *
 * <h3>Local Methods not implemented</h3>
 *
 * <li><code>Rectangle2D getBounds2D() </code></li>
 * <li><code>boolean contains(double x,double y) </code></li>
 * <li><code>boolean intersects(double x,double y,double w,double h) </code></li>
 * <li><code>boolean intersects(Rectangle2D r) </code></li>
 * <li><code>boolean contains(double x,double y,double w,double h) </code></li>
 * <li><code>boolean contains(Rectangle2D r) </code></li>
 *
 * <h3>NDS Specific Methods Added</h3>
 *
 * <p> none </p>
 *
 */

public 
class Polygon implements Shape
{
    /**
     * Bounds of the polygon.
     * This value can be NULL.
     * 
     * @see #getBoundingBox()
     * @see #getBounds()
     */
    protected Rectangle bounds = null;

    /**
     * The total number of points.
     * This value can be 0.
     *
     * @serial
     * @see #addPoint(int, int)
     */
    public int npoints = 0;

    /**
     * The array of <i>x</i> coordinates. 
     *
     * @serial
     * @see #addPoint(int, int)
     */
    public int xpoints[] = null;

    /**
     * The array of <i>y</i> coordinates. 
     *
     * @serial
     * @see #addPoint(int, int)
     */
    public int ypoints[] = null;

	/* ******************************************************************** */

    /**
     * Creates an empty polygon.
     */
    public 
	Polygon() 
	{
    }

    /**
     * Constructs and initializes a <code>Polygon</code> from the specified 
     * parameters. 
     * @param xpoints an array of <i>x</i> coordinates
     * @param ypoints an array of <i>y</i> coordinates
     * @param npoints the total number of points in the    
     *				<code>Polygon</code>
     * @exception  NegativeArraySizeException if the value of
     *                       <code>npoints</code> is negative.
     */
    public 
	Polygon(int xpoints[], int ypoints[], int npoints) 
	{
		this.npoints = npoints;
		this.xpoints = new int[npoints];
		this.ypoints = new int[npoints];
		System.arraycopy(xpoints, 0, this.xpoints, 0, npoints);
		System.arraycopy(ypoints, 0, this.ypoints, 0, npoints);	
    }

	/* ******************************************************************** */

	public
	void reset()
	{
		npoints = 0;
		xpoints = null;
		ypoints = null;
		bounds = null;
	}

	/**
	 * Invalidates or flushes any internally-cached data that depends on the
	 * vertex coordinates of this Polygon. This method should be called after
	 * any direct manipulation of the coordinates in the xpoints or ypoints
	 * arrays to avoid inconsistent results from methods such as <code>getBounds</code> or
	 * <code>contains</code> that might cache data from earlier computations relating to the
	 * vertex coordinates.
	 */
	public
	void invalidate()
	{
		bounds = null;
	}

    /**
     * Translates the vertices of the <code>Polygon</code> by 
     * <code>deltaX</code> along the x axis and by 
     * <code>deltaY</code> along the y axis.
     * @param deltaX the amount to translate along the <i>x</i> axis
     * @param deltaY the amount to translate along the <i>y</i> axis
     */
    public 
	void translate(int deltaX, int deltaY) 
	{
		for (int i = 0; i < npoints; i++) 
		{
		    xpoints[i] += deltaX;
			ypoints[i] += deltaY;
		}
		if (bounds != null) 
		{
		    bounds.translate(deltaX, deltaY);
		}
    }

    /*
     * Calculates the bounding box of the points passed to the constructor.
     * Sets <code>bounds</code> to the result.
     * @param xpoints[] array of <i>x</i> coordinates
     * @param ypoints[] array of <i>y</i> coordinates
     * @param npoints the total number of points
     */
	private
    void calculateBounds(int xpoints[], int ypoints[], int npoints) 
	{
		int boundsMinX = Integer.MAX_VALUE;
		int boundsMinY = Integer.MAX_VALUE;
		int boundsMaxX = Integer.MIN_VALUE;
		int boundsMaxY = Integer.MIN_VALUE;
	
		for (int i = 0; i < npoints; i++) 
		{
		    int x = xpoints[i];
			boundsMinX = Math.min(boundsMinX, x);
			boundsMaxX = Math.max(boundsMaxX, x);
			int y = ypoints[i];
			boundsMinY = Math.min(boundsMinY, y);
			boundsMaxY = Math.max(boundsMaxY, y);
		}
		bounds = new Rectangle(boundsMinX, boundsMinY,boundsMaxX - boundsMinX,boundsMaxY - boundsMinY);
    }

    /*
     * Resizes the bounding box to accomodate the specified coordinates.
     * @param x,&nbsp;y the specified coordinates
     */
	private
    void updateBounds(int x, int y) 
	{
		if (x < bounds.x) 
		{
		    bounds.width = bounds.width + (bounds.x - x);
			bounds.x = x;
		} else {
			bounds.width = Math.max(bounds.width, x - bounds.x);
		}

		if (y < bounds.y) 
		{
		    bounds.height = bounds.height + (bounds.y - y);
			bounds.y = y;
		} else {
			bounds.height = Math.max(bounds.height, y - bounds.y);
		}
    }	

    /**
     * Appends the specified coordinates to this <code>Polygon</code>. 
     * <p>
     * If an operation that calculates the bounding box of this     
     * <code>Polygon</code> has already been performed, such as  
     * <code>getBounds</code> or <code>contains</code>, then this 
     * method updates the bounding box. 
     * @param       x,&nbsp;y   the specified coordinates
     * @see         java.awt.Polygon#getBounds
     * @see         java.awt.Polygon#contains
     */
    public 
	void addPoint(int x, int y) 
	{
		if (npoints == xpoints.length) 
		{
		    int tmp[];

			tmp = new int[npoints * 2];
			System.arraycopy(xpoints, 0, tmp, 0, npoints);
			xpoints = tmp;

			tmp = new int[npoints * 2];
			System.arraycopy(ypoints, 0, tmp, 0, npoints);
			ypoints = tmp;
		}
		xpoints[npoints] = x;
		ypoints[npoints] = y;
		npoints++;
		if (bounds != null) 
		{
		    updateBounds(x, y);
		}
    }

    /**
     * Gets the bounding box of this <code>Polygon</code>. 
     * The bounding box is the smallest {@link Rectangle} whose
     * sides are parallel to the x and y axes of the 
     * coordinate space, and can completely contain the <code>Polygon</code>.
     * @return a <code>Rectangle</code> that defines the bounds of this 
     * <code>Polygon</code>.
     */
	public
	Rectangle getBounds()
	{
		if (bounds == null) 
		{
			calculateBounds(xpoints, ypoints, npoints);
		}
		return bounds;
	}

    /**
     * @deprecated As of JDK version 1.1,
     * replaced by <code>getBounds()</code>.
     */
	public 
	Rectangle getBoundingBox()
	{
		return getBounds();
	}

    /**
     * Determines whether the specified {@link Point} is inside this 
     * <code>Polygon</code>.  Uses an even-odd insideness rule (also known
     * as an alternating rule).
     * @param p the specified <code>Point</code> to be tested
     * @return <code>true</code> if the <code>Polygon</code> contains the
     * 			<code>Point</code>; <code>false</code> otherwise.
     */
    public 
	boolean contains(Point p) 
	{
		return contains(p.x, p.y);
    }

    /**
     * Determines whether the specified coordinates are contained in this 
     * <code>Polygon</code>.   
	 *
     * @param x,&nbsp;y  the specified coordinates to be tested
     * @return  <code>true</code> if this <code>Polygon</code> contains
     * 			the specified coordinates, (<i>x</i>,&nbsp;<i>y</i>);  
     * 			<code>false</code> otherwise.
     */
	public
	boolean contains( int x, int y )
	{
		// If we have < 2 points, or we are outside the global bounding box - forget it.

        if (npoints <= 2 || !getBoundingBox().contains(x, y)) 
		{
		    return false;
		}

		int hits = 0;

		int lastx = xpoints[npoints - 1];
		int lasty = ypoints[npoints - 1];
		int curx, cury;

		// Walk the edges of the polygon

		for (int i = 0; i < npoints; lastx = curx, lasty = cury, i++) 
		{
		    curx = xpoints[i];
			cury = ypoints[i];

			// Horizontal lines do not affect polygon construction

			if (cury == lasty) 
			{
				continue;
			}

			// Get polygon line into ascending Y order (simplifies intersection calculation)

			int testx1, testx2, testy1, testy2;

			if ( cury > lasty )
			{
				testx1 = lastx;
				testy1 = lasty;
				testx2 = curx;
				testy2 = cury;
			} else {
				testx2 = lastx;
				testy2 = lasty;
				testx1 = curx;
				testy1 = cury;
			}

			/* Shrink Y by 1, stop two lines which share a coordinate from screwing result by counting as 2 edges */
			testy2--;		/* NB: for complete accuracy should rescale X */

			// Check for Y intersection

			if ( ( testy1 <= y ) && ( testy2 >= y ) )
			{

				// Calculate the X value for this polygon edge when intersecting our test scanline

				int diff = y - testy1;
				diff = ( ( ( testx2-testx1 ) * diff ) / ( testy2 - testy1 ) ) + testx1;

				// If the X intersect value is to the left of our test X coord, it's an edge
				// that affects us. 

				if ( diff <= x ) hits++;
			}

		}

		// Using scan-conversion rule, if we have an ODD number of intersects (edges to our left)
		// we are inside the polygon.

		return ((hits & 1) != 0);
	}

    /**
     * @deprecated As of JDK version 1.1,
     * replaced by <code>contains(int, int)</code>.
     */
	public 
	boolean inside(int x,int y)
	{
		return contains(x,y);
	}

	/* ******************************************************************** */
}

