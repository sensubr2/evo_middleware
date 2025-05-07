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

public class planecase2 extends CoreApp{

	private Rectangle r;
	SurfacePlane outsurf,surf1,surf2,surf3,surf4,surf5,surf6,outZorderplane;
	Canvas  outplanecanvas,dynamiccanvas,planeCanvas1, planeCanvas2 , planeCanvas3, planeCanvas4,planeCanvas5,planeCanvas6,zordercanvas;
	ColorPlane cp1;
	
	public void start()
	{
		com.nds.core.VideoPlane.disable();
		com.nds.core.StillPlane.disable();
		NDSToolkit toolkit = new NDSToolkit();
		toolkit.setInputResolution(NDSToolkit.RESOLUTION_HD_1280X720);
		r = new Rectangle(Toolkit.getDefaultToolkit().getScreenSize());
			
	    outsurf = PlaneFactory.createSurfacePlane(new Point(0,0), 1, new Dimension(r.width, r.height), 255,true,false);
		outZorderplane = PlaneFactory.createSurfacePlane(new Point(0,0), 1, new Dimension(r.width, r.height), 255,true,false);
		
		outplanecanvas = new Canvas(outsurf.getName(), 0, 0, r.width, r.height);
		zordercanvas = new Canvas(outZorderplane.getName(), 0, 0, r.width, r.height);
		
		dynamiccanvas = new Canvas("DYNAMIC_MEMORY", 0, 0, 100,100);
		paintCanvas(outplanecanvas, new Color(0,255,0,255));
		
		surf1  = PlaneFactory.createSurfacePlane(new Point(0,0), 1, new Dimension(300,300), 128,false, false);
		surf2  = PlaneFactory.createSurfacePlane(new Point(50,50), 2, new Dimension(100,100) , 128,false,false);
		surf3  = PlaneFactory.createSurfacePlane(new Point(100,100), 3, new Dimension(100,100) , 128,false,false);
		surf4  = PlaneFactory.createSurfacePlane(new Point(150,150), 4, new Dimension(100,100), 128,false,false);
		surf5  = PlaneFactory.createSurfacePlane(new Point(200,200), 5, new Dimension(100,100), 128,false,false);
		surf6  = PlaneFactory.createSurfacePlane(new Point(250,250), 6, new Dimension(100,100), 128,false,false);
		cp1  = PlaneFactory.createColorPlane(new Point(0,0), 0, new Dimension(500,500), 150,new Color(255,255,255,100),false,false);
		planeCanvas1 = new Canvas(surf1.getName(), 0, 0, 300, 300);
		planeCanvas2 = new Canvas(surf2.getName(), 0, 0, 100, 100);
		planeCanvas3 = new Canvas(surf3.getName(), 0, 0, 100, 100);
		planeCanvas4 = new Canvas(surf4.getName(), 0, 0, 100, 100);
		planeCanvas5 = new Canvas(surf5.getName(), 0, 0, 100, 100);
		planeCanvas6 = new Canvas(surf6.getName(), 0, 0, 100, 100);
		paintCanvas(planeCanvas1, new Color(255,200,0,255));
		planeCanvas1.drawText("plane1" ,0, 0);
		paintCanvas(planeCanvas2, new Color(255,0,200,255));
		planeCanvas2.drawText("plane2" ,0, 20);
		paintCanvas(planeCanvas3, new Color(0,200,200,255));
		planeCanvas3.drawText("plane3" ,0, 40);
		paintCanvas(planeCanvas4, new Color(255,200,150,255));
		planeCanvas4.drawText("plane4" ,0, 60);
		paintCanvas(planeCanvas5, new Color(0,0,200,255));
		planeCanvas5.drawText("plane5" ,0, 70);
		paintCanvas(planeCanvas6, new Color(255,150,150,255));
		planeCanvas6.drawText("plane6" ,0, 70);
		outplanecanvas.drawText("press 1.To blit blue color to plane1 with yellow color plane" , 60, 20);
		outplanecanvas.drawText("press 2.blend 6 planes with different colors" , 60, 50);
		outplanecanvas.drawText("press 3.swap the Zorder of plane1 and plane2" , 60, 90);
		outplanecanvas.drawText("press 4.bring plane3 to front" , 60, 130);
		outplanecanvas.drawText("press 5.send plane5 to bottom" , 60, 160);
		outplanecanvas.drawText("press 6.To set the Zorder of planes from 1 to 6" , 60, 200);
		outplanecanvas.drawText("repeat the 3,4 and 5 steps" , 60, 240);
		outplanecanvas.drawText("press RED to go to main menu" , 60, 280);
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
		outsurf.hide();
		cp1.setGlobalAlpha(255);
		paintCanvas(dynamiccanvas, new Color(0,0,255,255));
		dynamiccanvas.drawText("bliting" ,0, 0);
		planeCanvas1.blit(dynamiccanvas,0, 0,99, 99, 0, 0, 99, 99, 0, 4);
		cp1.show();
		surf1.show();
		outZorderplane.hide();
	}
	private void key2(){
	paintCanvas(planeCanvas1, new Color(255,200,0,255));
		planeCanvas1.drawText("plane1" ,0, 0);
		cp1.hide();
		outsurf.hide();
		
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
		int tempZindex;
		tempZindex = surf1.getZIndex();
		surf1.setZIndex(surf2.getZIndex());
		surf2.setZIndex(tempZindex);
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
		surf3.bringToFront();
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
		surf5.sendToBack();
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
		surf1.setZIndex(1);
		surf2.setZIndex(2);
		surf3.setZIndex(3);
		surf4.setZIndex(4);
		surf5.setZIndex(5);
		surf6.setZIndex(6);
		surf1.show();
		surf2.show();
		surf3.show();
		surf4.show();
		surf5.show();
		surf6.show();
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
		outZorderplane.show();
		
	}
	private void exit(){
		surf1.hide();
		surf2.hide();
		surf3.hide();
		surf4.hide();
		surf5.hide();
		surf6.hide();
		cp1.hide();
		outsurf.show();
			outZorderplane.hide();
	}
private void exit1(){
		surf1.dispose();
		surf2.dispose();
		surf3.dispose();
		surf4.dispose();
		surf5.dispose();
		surf6.dispose();
		cp1.hide();
		cp1 =null;
		outsurf.dispose();
		outZorderplane.dispose();
		       System.exit(0);  
                                                   
	}
	private void paintCanvas(Canvas canvas, Color color)
	{
		canvas.setFont( new Font("STAR",40));
		canvas.setBrushColor( color );
		canvas.fillRect( 0, 0, canvas.getAbsoluteWidth(), canvas.getAbsoluteHeight());
		canvas.setTextColor( Color.white );
	}
	
}
