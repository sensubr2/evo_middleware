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
*  Task/Module Name    :  java.awt.Shape object implementation
*  File Name           :  Shape.java
*  Author              :  Steve Coul
*  Originated          :  Steve Coul
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.2  $$Author:   kings  $$Date:   May 07 2003 16:46:52  $
*
******************************************************************************/

package java.awt;


/**
 * The <code>Shape</code> interface is a common class for all 2D primitives.
 * <p>
 * <b>Definition of insideness:</b>
 * A point is considered to lie inside a 
 * <code>Shape</code> if and only if:
 * <ul>
 * <li> it lies completely
 * inside the<code>Shape</code> boundary <i>or</i> 
 * <li>
 * it lies exactly on the <code>Shape</code> boundary <i>and</i> the 
 * space immediately adjacent to the
 * point in the increasing <code>X</code> direction is 
 * entirely inside the boundary <i>or</i>
 * <li>
 * it lies exactly on a horizontal boundary segment <b>and</b> the
 * space immediately adjacent to the point in the 
 * increasing <code>Y</code> direction is inside the boundary.
 * </ul>
 *
 * <h3>Interfaces not implemented</h3>
 *
 * <p> none </p>
 *
 * <h3>SuperClasses not implemented</h3>
 *
 * <p> none </p>
 *
 * <h3>Local Methods not implemented</h3>
 *
 * <li><code>Rectangle2D getBounds2D()</code></li>
 * <li><code>boolean contains(double x,double y)</code></li>
 * <li><code>boolean contains(Point2D p)</code></li>
 * <li><code>boolean intersects(double x,double y,double w,double h)</code></li>
 * <li><code>boolean intersects(Rectangle2D r)</code></li>
 * <li><code>boolean contains(double x,double y,double w,double h)</code></li>
 * <li><code>boolean contains(Rectangle2D r)</code></li>
 *
 * <h3>NDS Specific Methods Added</h3>
 *
 * <p> none </p>
 *
 */ 
 
public
interface Shape
{

    /**
     * Returns an integer {@link Rectangle} that completely encloses the
     * <code>Shape</code>.  Note that there is no guarantee that the
     * returned <code>Rectangle</code> is the smallest bounding box that
     * encloses the <code>Shape</code>, only that the <code>Shape</code>
     * lies entirely within the indicated  <code>Rectangle</code>.  The
     * returned <code>Rectangle</code> might also fail to completely
     * enclose the <code>Shape</code> if the <code>Shape</code> overflows
     * the limited range of the integer data type.  The 
     * <code>getBounds2D</code> method generally returns a
     * tighter bounding box due to its greater flexibility in
     * representation.
     * @return a <code>Rectangle</code> that completely encloses
     *                 the <code>Shape</code>.
     */
	public
	Rectangle getBounds();
}
