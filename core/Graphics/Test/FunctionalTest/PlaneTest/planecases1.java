import com.nds.core.*;
import com.nds.core.daVinci.*;
import com.nds.core.daVinci.planemanager.*;
import java.awt.Color;
import java.awt.Point;
import java.awt.Rectangle;
import java.awt.Dimension;
import java.awt.Toolkit;
import com.nds.core.awt.NDSToolkit;
import com.nds.lang.Runtime;
import com.nds.core.daVinci.GraphicsException;

public class planecases1 extends CoreApp{

	private Rectangle r;
	SurfacePlane outsurf,surf1,surf2,surf3,surf4,surf5,surf6, outZorderplane;
	Canvas  outplanecanvas,planeCanvas1, planeCanvas2 , planeCanvas3, planeCanvas4, zordercanvas;
	ColorPlane cp1;
	
	public void start()
	{
		com.nds.core.VideoPlane.disable();
		com.nds.core.StillPlane.disable();
		
		NDSToolkit toolkit = new NDSToolkit();		
		r = new Rectangle(Toolkit.getDefaultToolkit().getScreenSize());

		//toolkit.setInputResolution(NDSToolkit.RESOLUTION_HD_1280X720);
		
		outsurf = PlaneFactory.createSurfacePlane(new Point(0,0), 1, new Dimension(r.width, r.height), 255,true,false);
		outZorderplane = PlaneFactory.createSurfacePlane(new Point(0,0), 1, new Dimension(r.width, r.height), 255,true,false);
		
		outplanecanvas = new Canvas(outsurf.getName(), 0, 0, r.width, r.height);
		zordercanvas = new Canvas(outZorderplane.getName(), 350, 350, r.width-350, r.height-350);
		
		paintCanvas(outplanecanvas, new Color(0,255,0,255));
		
		surf1  = PlaneFactory.createSurfacePlane(new Point(0,0), 2, new Dimension(650,500), 255,false,false);
		surf2  = PlaneFactory.createSurfacePlane(new Point(0,0), 3, new Dimension(100,100), 255,false,false);
		planeCanvas1 = new Canvas(surf1.getName(), 0, 0, 100, 100);
		planeCanvas2 = new Canvas(surf1.getName(), 200, 300, 50, 50);
		planeCanvas3 = new Canvas(surf2.getName(), 0, 0, 100, 100);
		outplanecanvas.drawText("press 1.red and blue rectangles should be displayed on screen" , 20, 10);
		outplanecanvas.drawText("press 2.Plane2 contents should be visible through plane1(alpha is 150)" , 20, 40);
		outplanecanvas.drawText("press 3.swap the Z order of planes" , 20, 80);
		outplanecanvas.drawText("press 4.If plane1 is visible hide it else viceversa" , 20, 120);
		outplanecanvas.drawText("press 5.If plane2 is visible make it hidden else viceversa" , 20, 170);
		outplanecanvas.drawText("press Red to go to main menu" , 20, 200);
		outplanecanvas.drawText("press exit to quit" , 20, 240);
	}

	public void stop()
	{
	}
	
	public boolean keyDown (java.awt.Event evt, int key) 
	{
		switch(key)
		{
			case com.nds.core.STBEvent.ONE:
			    key1();	    
				break;
			case com.nds.core.STBEvent.TWO:
				key2();	    
				break;
			case com.nds.core.STBEvent.THREE:
				key3();	    
				break;
			case com.nds.core.STBEvent.FOUR:
				key4();	    
				break;
			case com.nds.core.STBEvent.FIVE:
				key5();	    
				break;
			case com.nds.core.STBEvent.SEVEN:
				key7();	    
				break;
			case com.nds.core.STBEvent.RED:
				exit();
				break;	
			case com.nds.core.STBEvent.CANCEL:
				exit1();
				break;	
			default:
				break;
		}
		return true;
	}
	private void key1(){
		surf1.hide();
		surf2.hide();
		outsurf.hide();
		paintCanvas(planeCanvas1, new Color(255,0,0,255));
		planeCanvas1.drawText("plane1Canvas1" ,0, 0);
		paintCanvas(planeCanvas2, new Color(0,0,255,255));
		planeCanvas2.drawText("plane1Canvas2" ,0, 0);
		surf1.show();
		outZorderplane.hide();
	}
	private void key2(){
		surf1.hide();
		surf2.hide();
		outsurf.hide();
		surf1.setZIndex(3);
		surf2.setZIndex(2);
		surf1.setGlobalAlpha(150);
		surf2.setGlobalAlpha(200);
		planeCanvas2.setBrushColor(0x000000FF);
		planeCanvas2.fillRect(0, 0, 50, 50);
		paintCanvas(planeCanvas1, new Color(255,0,0,255));
		planeCanvas1.drawText("plane1" ,0, 0);
		paintCanvas(planeCanvas3, new Color(255,200,0,255));
		planeCanvas3.drawText("plane2" ,0, 20);
		surf1.show();
		surf2.show();
		outZorderplane.hide();
	}
	private void key3(){
		surf1.hide();
		surf2.hide();
		outsurf.hide();
		int tempZindex;
		tempZindex = surf1.getZIndex();
		surf1.setZIndex(surf2.getZIndex());
		surf2.setZIndex(tempZindex);
		surf1.show();
		surf2.show();
		outZorderplane.hide();
	}
	private void key4(){
		outsurf.hide();
		if(surf1.isHidden() == true)
		surf1.show();
		else
		surf1.hide();
		// outZorderplane.hide();		
	}
	private void key5(){
		outsurf.hide();
		if(surf2.isHidden() == true)
		surf2.show();
		else
		surf2.hide();
		// outZorderplane.hide();
	}
	private void key7(){
		//surf1.hide();
		//surf2.hide();
		//outsurf.hide();
		paintCanvas(zordercanvas, new Color(0,255,50,255));
		zordercanvas.drawText("plane1   "+ surf1.getZIndex(),50, 10);
		zordercanvas.drawText("plane2   "+ surf2.getZIndex(),50, 50);
		zordercanvas.drawText("surf1 is "+ surf1.isHidden(),50, 100);
		zordercanvas.drawText("surf2 is "+ surf2.isHidden(),50, 150);
		outZorderplane.show();
		
	}
	
	
	private void exit(){
		surf1.hide();
		surf2.hide();
		outsurf.show();
		outZorderplane.hide();
	}
	private void exit1(){
		surf1.dispose();
		surf2.dispose();
		outsurf.dispose();
		outZorderplane.dispose();
		    System.exit(0);  
			
	}

	private void paintCanvas(Canvas canvas, Color color)
	{
		canvas.setFont( new Font("STAR", 30 ) );
		canvas.setBrushColor( color );
		canvas.fillRect( 0, 0, canvas.getAbsoluteWidth(), canvas.getAbsoluteHeight());
		canvas.setTextColor( Color.white );
	}
	
}
