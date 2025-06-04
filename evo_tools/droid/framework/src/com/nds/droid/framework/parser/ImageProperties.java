/* ***************************************************************************
 *  Copyright (c) 2009  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine
 *  Task/Module Name    :  com.nds.droid.framework.testapp.ImageProperties
 *  File Name           :  ImageProperties.java
 *  Author              :  Uvaraja Pandian
 *
 ******************************************************************************/
 
 package com.nds.droid.framework.parser;

import java.awt.Rectangle;

import com.nds.droid.framework.util.TestLog;

/**
 * This class represents shares the information about the images for the
 * comparison.
 * 
 * The below Information can be generated from the XML a. reference image file
 * name with path, b. area to be compared, c. tolerance etc.
 * 
 * @author uvarajap
 *
 */
public class ImageProperties {

	private Rectangle area = null;
	private int tolerance = 100;
	private int height = 0;
	private int width = 0;
	private int y = 0;
	private int x = 0;

	/**
	 * Constructor to create the ImageCompareInfo
	 */
	public ImageProperties() {
		
	}

	/**
	 * This method sets the x coordinate for which the reference image has been created
	 * 
	 * @param x
	 *            - X Position
	 */
	public void setXPos(String paramX) {
		this.x = atoi(paramX);
	}

	/**
	 * This method sets the y coordinate for which the reference image has been created
	 * 
	 * @param y
	 *            - Y Position
	 */
	public void setYPos(String paramY) {
		this.y = atoi(paramY);
	}

	/**
	 * This method sets the width for which the reference image has been created
	 * 
	 * @param width
	 *            - Width of the image
	 */
	public void setWidth(String paramWidth) {
		this.width = atoi(paramWidth);
	}

	/**
	 * This method sets the height for which the reference image has been created
	 * 
	 * @param height
	 *            - Height of the image
	 */
	public void setHeight(String paramHeight) {
		this.height = atoi(paramHeight);
	}

	/**
	 * This method returns the area for which the reference image has been
	 * created
	 * 
	 * @return Area of the image
	 */
	public Rectangle getCompareArea() {
		TestLog.fwLog("ImageCompareInfo.getCompareArea() Area = " + area);
		return new Rectangle(x, y, width, height);
	}

	/**
	 * This method returns the tolerance value used for comparison
	 * 
	 * @return tolerance
	 */
	public int getTolerance() {
		return tolerance;
	}

	/**
	 * This method sets the tolerance value.
	 * 
	 * @param tolerance
	 */
	public void setTolerance(String tolerance) {
		this.tolerance = atoi(tolerance);
	}

	private int atoi(String str) {
		if (str == null || str.length() < 1)
			return 0;

		// trim white spaces
		str = str.trim();

		char flag = '+';

		// check negative or positive
		int i = 0;
		if (str.charAt(0) == '-') {
			flag = '-';
			i++;
		} else if (str.charAt(0) == '+') {
			i++;
		}
		// use double to store result
		int result = 0;

		// calculate value
		while (str.length() > i && str.charAt(i) >= '0' && str.charAt(i) <= '9') {
			result = result * 10 + (str.charAt(i) - '0');
			i++;
		}

		if (flag == '-')
			result = -result;

		// handle max and min
		if (result > Integer.MAX_VALUE)
			return Integer.MAX_VALUE;

		if (result < Integer.MIN_VALUE)
			return Integer.MIN_VALUE;

		return (int) result;
	}

	public String toString() {
		return "ImageCompareInfo [area=" + area + ", tolerance=" + tolerance
				+ "]";
	}
}
