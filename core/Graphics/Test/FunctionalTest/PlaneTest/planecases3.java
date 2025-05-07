import com.nds.core.*;
import com.nds.core.daVinci.*;
import com.nds.core.daVinci.planemanager.*;
import java.awt.Color;
import java.awt.Point;
import java.awt.Rectangle;
import java.awt.Dimension;
import java.awt.Toolkit;
import com.nds.lang.Runtime;
import com.nds.core.daVinci.GraphicsException;

public class planecases3 extends CoreApp{

	private Rectangle r;
	SurfacePlane outsurf,surf1,surf2,surf3,surf4,surf5,surf6,surf7,surf8,surf9, outZorderplane;
	Canvas  outplanecanvas,dynamiccanvas,planeCanvas1, planeCanvas2 , planeCanvas3, planeCanvas4,planeCanvas5,planeCanvas6,planeCanvas7,planeCanvas8,planeCanvas9, zordercanvas;
	
	public void start()
	{
		com.nds.core.VideoPlane.disable();
		com.nds.core.StillPlane.disable();
		r = new Rectangle(Toolkit.getDefaultToolkit().getScreenSize());
				
		outsurf = PlaneFactory.createSurfacePlane(new Point(0,0), 1, new Dimension(720, 576), 255,true,false);
		outplanecanvas = new Canvas(outsurf.getName(), 0, 0, 720, 576);
		
		outZorderplane = PlaneFactory.createSurfacePlane(new Point(0,0), 1, new Dimension(r.width, r.height), 255,true,false);
		zordercanvas = new Canvas(outZorderplane.getName(), 0, 0, r.width, r.height);
		
		
		paintCanvas(outplanecanvas, new Color(0,255,0,255));
		surf1  = PlaneFactory.createSurfacePlane(new Point(0,0), 3, new Dimension(100,100), 255,false,false);
		surf2  = PlaneFactory.createSurfacePlane(new Point(50,50), 3, new Dimension(100,100) , 255,false,false);
		surf3  = PlaneFactory.createSurfacePlane(new Point(100,100), 3, new Dimension(100,100) , 255,false,false);
		surf4  = PlaneFactory.createSurfacePlane(new Point(150,150), 4, new Dimension(100,100), 255,false,false);
		surf5  = PlaneFactory.createSurfacePlane(new Point(200,200), 5, new Dimension(100,100), 255,false,false);
		surf6  = PlaneFactory.createSurfacePlane(new Point(250,250), 6, new Dimension(100,100), 255,false,false);
		planeCanvas1 = new Canvas(surf1.getName(), 0, 0, 100, 100);
		planeCanvas2 = new Canvas(surf2.getName(), 0, 0, 100, 100);
		planeCanvas3 = new Canvas(surf3.getName(), 0, 0, 100, 100);
		planeCanvas4 = new Canvas(surf4.getName(), 0, 0, 100, 100);
		planeCanvas5 = new Canvas(surf5.getName(), 0, 0, 100, 100);
		planeCanvas6 = new Canvas(surf6.getName(), 0, 0, 100, 100);
		outplanecanvas.drawText("press 1.To create a plane at 100x100 and filling color" , 20, 10);
		outplanecanvas.drawText("press 2.create 3 planes with same Zorder and 3 with diff Zorder" , 20, 40);
		outplanecanvas.drawText("press 3.bring plane3 to front" , 20, 80);
		outplanecanvas.drawText("press 4.send plane5 to bottom" , 20, 120);
		outplanecanvas.drawText("press 5.bring plane2 to front" , 20, 160);
		outplanecanvas.drawText("press 6.create 2nd plane using firstplane index" , 20, 190);
		outplanecanvas.drawText("press 7.get z order" , 20, 220);
		outplanecanvas.drawText("create 3rd plane using secondplane index" , 20, 240);
		outplanecanvas.drawText("press exit to go to main menu" , 20, 260);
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
			case com.nds.core.STBEvent.SIX:
				key6();	    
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
		surf3.hide();
		surf4.hide();
		surf5.hide();
		surf6.hide();
		if(surf7 != null && surf8 != null && surf9 != null)
		{
			surf7.hide();
			surf8.hide();
			surf9.hide();
		}
		outsurf.hide();
		paintCanvas(planeCanvas3, new Color(255,200,0,255));
		planeCanvas3.drawText("plane3" ,0, 0);
		surf3.show();
		outZorderplane.hide();
	}
	private void key2(){
		surf3.hide();
		outsurf.hide();
		if(surf7 != null && surf8 != null && surf9 != null)
		{
			surf7.hide();
			surf8.hide();
			surf9.hide();
		}
		paintCanvas(planeCanvas1, new Color(255,200,0,255));
		planeCanvas1.drawText("plane1" ,0, 0);
		paintCanvas(planeCanvas2, new Color(255,0,200,255));
		planeCanvas2.drawText("plane2" ,0, 20);
		paintCanvas(planeCanvas3, new Color(0,200,200,255));
		planeCanvas3.drawText("plane3" ,0, 40);
		paintCanvas(planeCanvas4, new Color(255,200,0,255));
		planeCanvas4.drawText("plane4" ,0, 60);
		paintCanvas(planeCanvas5, new Color(0,0,200,255));
		planeCanvas5.drawText("plane5" ,0, 70);
		paintCanvas(planeCanvas6, new Color(255,150,150,255));
		planeCanvas6.drawText("plane6" ,0, 70);
		surf1.show();
		surf2.show();
		surf3.show();
		surf4.show();
		surf5.show();
		surf6.show();
		outZorderplane.hide();
	}

	private void key3(){
		outsurf.hide();
		if(surf7 != null && surf8 != null && surf9 != null)
		{
			surf7.hide();
			surf8.hide();
			surf9.hide();
		}
		surf3.bringToFront();
		surf1.show();
		surf2.show();
		surf3.show();
		surf4.show();
		surf5.show();
		surf6.show();
		outZorderplane.hide();
	}
	private void key4(){
		outsurf.hide();
		if(surf7 != null && surf8 != null && surf9 != null)
		{
			surf7.hide();
			surf8.hide();
			surf9.hide();
		}
		surf5.sendToBack();
		surf1.show();
		surf2.show();
		surf3.show();
		surf4.show();
		surf5.show();
		surf6.show();
		outZorderplane.hide();
	}
	private void key5(){
		outsurf.hide();
		if(surf7 != null && surf8 != null && surf9 != null)
		{
			surf7.hide();
			surf8.hide();
			surf9.hide();
		}
		surf2.bringToFront();
		surf1.show();
		surf2.show();
		surf3.show();
		surf4.show();
		surf5.show();
		surf6.show();
		outZorderplane.hide();
	}
	private void key6(){
		outsurf.hide();
		surf1.hide();
		surf2.hide();
		surf3.hide();
		surf4.hide();
		surf5.hide();
		surf6.hide();
		if(surf7 == null && surf8 == null && surf9 == null)
		{
			surf7  = PlaneFactory.createSurfacePlane(new Point(0,0), 3, new Dimension(100,100), 255,false,false);
			surf8  = PlaneFactory.createSurfacePlane(new Point(50,50), surf7.getZIndex(), new Dimension(100,100), 255,false,false);
			surf9  = PlaneFactory.createSurfacePlane(new Point(100,100), surf8.getZIndex(), new Dimension(100,100), 255,false,false);
			planeCanvas7 = new Canvas(surf7.getName(), 0, 0, 100, 100);
			planeCanvas8 = new Canvas(surf8.getName(), 0, 0, 100, 100);
			planeCanvas9 = new Canvas(surf9.getName(), 0, 0, 100, 100);
			paintCanvas(planeCanvas7, new Color(255,200,0,255));
			planeCanvas7.drawText("plane7" ,0, 0);
			paintCanvas(planeCanvas8, new Color(255,200,0,255));
			planeCanvas8.drawText("plane8" ,0, 0);
			paintCanvas(planeCanvas9, new Color(255,200,0,255));
			planeCanvas9.drawText("plane9" ,0, 0);
		}
		surf7.show();
		surf8.show();
		surf9.show();
		outZorderplane.hide();
	}
	
	private void key7(){
		outsurf.hide();
		surf1.hide();
		surf2.hide();
		surf3.hide();
		surf4.hide();
		surf5.hide();
		surf6.hide();
		paintCanvas(zordercanvas, new Color(0,255,50,255));
		zordercanvas.drawText("plane1   "+ surf1.getZIndex(),50, 10);
		zordercanvas.drawText("plane2   "+ surf2.getZIndex(),50, 50);
		zordercanvas.drawText("plane3   "+ surf3.getZIndex(),50, 100);
		zordercanvas.drawText("plane4    "+ surf4.getZIndex(),50, 150);
		zordercanvas.drawText("plane5    "+ surf5.getZIndex(),50, 200);
		zordercanvas.drawText("plane6   "+ surf6.getZIndex(),50, 250);
		zordercanvas.drawText("plane7   "+ surf6.getZIndex(),50, 250);
		zordercanvas.drawText("plane8   "+ surf6.getZIndex(),50, 250);
		zordercanvas.drawText("plane9   "+ surf6.getZIndex(),50, 250);
		outZorderplane.show();
		
	}
	

	private void exit(){
		surf1.hide();
		surf2.hide();
		surf3.hide();
		surf4.hide();
		surf5.hide();
		surf6.hide();
		if(surf7 != null && surf8 != null && surf9 != null)
		{
			surf7.hide();
			surf8.hide();
			surf9.hide();
		}
		outsurf.show();
		
	}
	private void exit1(){
		surf1.dispose();
		surf2.dispose();
		surf3.dispose();
		surf4.dispose();
		surf5.dispose();
		surf6.dispose();
		if(surf7 != null && surf8 != null && surf9 != null)
		{
			surf7.dispose();
			surf8.dispose();
			surf9.dispose();
		}
		outsurf.dispose();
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
