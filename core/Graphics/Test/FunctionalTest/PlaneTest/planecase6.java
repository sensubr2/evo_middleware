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

public class planecase6 extends CoreApp{

	private Rectangle r;
	SurfacePlane outsurf,surf1,surf2,surf3;
	Canvas  outplanecanvas,dynamiccanvas,planeCanvas1, planeCanvas2 , planeCanvas3;
	ColorPlane cp1,cp2,cp3;
	public void start()
	{
		com.nds.core.VideoPlane.disable();
		com.nds.core.StillPlane.disable();
		NDSToolkit toolkit = new NDSToolkit();
		//toolkit.setInputResolution(NDSToolkit.RESOLUTION_HD_1280X720);
		r = new Rectangle(Toolkit.getDefaultToolkit().getScreenSize());

		outsurf = PlaneFactory.createSurfacePlane(new Point(0,0), 1, new Dimension(720, 576), 255,true,false);
		outplanecanvas = new Canvas(outsurf.getName(), 0, 0, 720, 576);
		paintCanvas(outplanecanvas, new Color(0,255,0,255));
		cp1  = PlaneFactory.createColorPlane(new Point(0,0), 1, new Dimension(600,500), 255,new Color(255,0,0,255),false,false);
		cp2  = PlaneFactory.createColorPlane(new Point(0,0), 1, new Dimension(500,500), 255,new Color(0,255,0,255),false,false);
		cp3  = PlaneFactory.createColorPlane(new Point(0,0), 1, new Dimension(400,400), 255,new Color(0,0,255,255),false,false);
		surf1  = PlaneFactory.createSurfacePlane(new Point(0,0), 3, new Dimension(300,300), 255,false,false);
		surf2  = PlaneFactory.createSurfacePlane(new Point(0,0), 3, new Dimension(200,200) , 255,false,false);
		surf3  = PlaneFactory.createSurfacePlane(new Point(0,0), 3, new Dimension(100,100) , 255,false,false);
		planeCanvas1 = new Canvas(surf1.getName(), 0, 0, 300, 300);
		planeCanvas2 = new Canvas(surf2.getName(), 0, 0, 200, 200);
		planeCanvas3 = new Canvas(surf3.getName(), 0, 0, 100, 100);
		paintCanvas(planeCanvas1, new Color(255,200,0,255));
		planeCanvas1.drawText("plane1"+ surf1.getGlobalAlpha() ,0, 250);
		paintCanvas(planeCanvas2, new Color(255,0,200,255));
		planeCanvas2.drawText("plane2"+ surf2.getGlobalAlpha() ,0, 150);
		paintCanvas(planeCanvas3, new Color(0,200,200,255));
		planeCanvas3.drawText("plane3"+ surf3.getGlobalAlpha() ,0, 0);
		outplanecanvas.drawText("press 1.To create 3 surface planes with same Zorder and 3 color planes with same Zorder" , 20, 10);
		outplanecanvas.drawText("press 2.setglobal alpha as 150 for plane1" , 20, 40);
		outplanecanvas.drawText("press 3.setglobal alpha as 150 for plane2" , 20, 80);
		outplanecanvas.drawText("press 4.setglobal alpha as 150 for plane3" , 20, 110);
		outplanecanvas.drawText("press 5.setglobal alpha as 150 for color plane1" , 20, 140);
		outplanecanvas.drawText("press 6.setglobal alpha as 150 for color plane2" , 20, 170);
		outplanecanvas.drawText("press 7.setglobal alpha as 150 for color plane3" , 20, 210);
		outplanecanvas.drawText("press exit to go to main menu" , 20, 240);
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
				    System.exit(0);  
				break;	
			default:
				break;
		}
		return true;
	}
	private void key1(){
		outsurf.hide();
		surf1.show();
		surf2.show();
		surf3.show();
		cp1.show();
		cp2.show();
		cp3.show();
	}
	private void key2(){
		outsurf.hide();
		surf1.setGlobalAlpha(150);
		planeCanvas1.drawText("p1"+ surf1.getGlobalAlpha() ,0, 275);
		surf1.show();
		surf2.show();
		surf3.show();
		cp1.show();
		cp2.show();
		cp3.show();
	}

	private void key3(){
		outsurf.hide();
		surf2.setGlobalAlpha(150);
		planeCanvas1.drawText("p1"+ surf2.getGlobalAlpha() ,0, 130);
		surf1.show();
		surf2.show();
		surf3.show();
		cp1.show();
		cp2.show();
		cp3.show();
	}
	private void key4(){
		outsurf.hide();
		surf3.setGlobalAlpha(150);
		planeCanvas1.drawText("p1"+ surf3.getGlobalAlpha() ,0, 20);
		surf1.show();
		surf2.show();
		surf3.show();
		cp1.show();
		cp2.show();
		cp3.show();
	}
	
	private void key5(){
		outsurf.hide();
		cp1.setGlobalAlpha(150);
		surf1.show();
		surf2.show();
		surf3.show();
		cp1.show();
		cp2.show();
		cp3.show();
	}
	private void key6(){
		outsurf.hide();
		cp2.setGlobalAlpha(150);
		surf1.show();
		surf2.show();
		surf3.show();
		cp1.show();
		cp2.show();
		cp3.show();
	}
	private void key7(){
		outsurf.hide();
		cp3.setGlobalAlpha(150);
		surf1.show();
		surf2.show();
		surf3.show();
		cp1.show();
		cp2.show();
		cp3.show();
	}
	private void exit(){
		surf1.hide();
		surf2.hide();
		surf3.hide();
		cp1.hide();
		cp2.hide();
		cp3.hide();
		outsurf.show();
	}
	private void exit1(){
	//outplanecanvas.dispose();
	//planeCanvas1.dispose();
	// planeCanvas2.dispose();
		//planeCanvas3.dispose();
		surf1.dispose();
		surf2.dispose();
		surf3.dispose();
		//cp1.dispose();
		//cp2.dispose();
		//cp3.dispose();
		cp1.hide();
		cp2.hide();
		cp3.hide();
		cp1 = null;
		cp2 = null;
		cp3 = null;
		outsurf.dispose();
	}
	private void paintCanvas(Canvas canvas, Color color)
	{
		canvas.setFont( new Font("STAR", 30 ) );
		canvas.setBrushColor( color );
		canvas.fillRect( 0, 0, canvas.getAbsoluteWidth(), canvas.getAbsoluteHeight());
		canvas.setTextColor( Color.white );
	}
	
}
