package com.nds.droid.app.testcases.Graphics;

import java.awt.*;

import com.nds.core.daVinci.Canvas;
import com.nds.core.daVinci.planemanager.PlaneFactory;
import com.nds.core.daVinci.planemanager.*;
import java.awt.Dimension;
import java.awt.Point;

public class GraphicsUtil {

	
	private static Color backGroundcolor = new Color(196, 188, 150, 255);
	private static Color textColor = new Color(127, 127, 127, 255);
	private static com.nds.core.daVinci.Font dvfontObj30 = new com.nds.core.daVinci.Font("Star", 30),
			dvfontObj = null;
	private static com.nds.core.daVinci.Font dvfontObj18 = new com.nds.core.daVinci.Font("Star", 18);
	private static int planeZIndex = 66;	
	private static Rectangle fullScreenArea = new Rectangle(Toolkit.getDefaultToolkit().getScreenSize());
	private static SurfacePlane plane  = null; //PlaneFactory.createSurfacePlane(new Point(0, 0), planeZIndex,	new Dimension(fullScreenArea.width, fullScreenArea.height), 0,	true,	false);	

	/*private static String planeName = plane.getName();;
	private static Canvas graphicsTestCanvas = new Canvas(planeName, 0, 0, fullScreenArea.width, fullScreenArea.height);	*/

	private static String planeName = null;
	private static Canvas graphicsTestCanvas = null;	

	public void initScreen() {
		fullScreenArea = new Rectangle(Toolkit.getDefaultToolkit().getScreenSize());
		if(plane == null)
		{
			plane = PlaneFactory.createSurfacePlane(new Point(0, 0),
															planeZIndex,
															new Dimension(fullScreenArea.width, fullScreenArea.height), 
															255,
															true,
															false);
			planeName = plane.getName();
			graphicsTestCanvas = new Canvas(planeName, 0, 0, fullScreenArea.width, fullScreenArea.height);
			//graphicsTestCanvas = new Canvas("VISIBLE_SCREEN", 0, 0, fullScreenArea.width, fullScreenArea.height);
			System.out.println("Created a Surface Plane");
			
			
		}
		showPlane();

		graphicsTestCanvas.setBrushColor(backGroundcolor);
		graphicsTestCanvas.fillRect(fullScreenArea.x, fullScreenArea.y, fullScreenArea.width, fullScreenArea.height);
		graphicsTestCanvas.setBrushColor(255, 255, 255, 255);
		graphicsTestCanvas.setFont(dvfontObj30);
		graphicsTestCanvas.setTextColor(Color.black);
		
		System.out.println("planeName " + planeName + " graphicsTestCanvas = " + graphicsTestCanvas);
	}

	public void displayKeyInfo() {

		int x = 60, y = 540, width = 15, height = 15;
		int yOffset = 0, textWidgetInterSpace = 20, wordSpace = 50;
		int startAngle = 0, endAngle = 360;
		dvfontObj = graphicsTestCanvas.getFont();
		graphicsTestCanvas.setFont(dvfontObj18);

		graphicsTestCanvas.setBrushColor(Color.RED);
		graphicsTestCanvas.setTextColor(Color.BLACK);
		graphicsTestCanvas.fillArc(x, y, width, height, startAngle, endAngle);
		graphicsTestCanvas.drawText("FAIL", x + textWidgetInterSpace, y - yOffset);

		x = x + wordSpace * 2;
		graphicsTestCanvas.setBrushColor(Color.GREEN);
		graphicsTestCanvas.fillArc(x, y, width, height, startAngle, endAngle);
		graphicsTestCanvas.drawText("PASS", x + textWidgetInterSpace, y - yOffset);
	}

	public void displayResult(String result, String testcaseName) {

		graphicsTestCanvas.setBrushColor(backGroundcolor);
		graphicsTestCanvas.fillRect(fullScreenArea.x, fullScreenArea.y, fullScreenArea.width, fullScreenArea.height);
		graphicsTestCanvas.setBrushColor(255, 255, 255, 255);
		graphicsTestCanvas.setFont(dvfontObj30);
		graphicsTestCanvas.setTextColor(Color.WHITE);
		graphicsTestCanvas.setTextMode(Canvas.OPAQUE);

		int tempWidth = dvfontObj30.stringWidth(testcaseName);

		int xPos = (fullScreenArea.width - tempWidth) / 2;
		int yPos = 40;
		graphicsTestCanvas.drawText(testcaseName, xPos, yPos);

		String str = "Test result : " + result;

		int strWidth = dvfontObj30.stringWidth(str);

		graphicsTestCanvas.drawText(str, (fullScreenArea.width - strWidth) / 2,
				(fullScreenArea.height - (dvfontObj30.getAscent() + dvfontObj30
						.getDescent()) / 2));
	}
	public static Canvas getCanvas()
	{
		return graphicsTestCanvas;
	}
	
	public static void hidePlane()
	{
		plane.hide();
	}
	public static void showPlane()
	{
		plane.show();
	}
	public static SurfacePlane getPlane()
	{
		return plane;
	}	
	
	public static Rectangle getFullScreenArea()
	{
		return fullScreenArea;
	}
}
