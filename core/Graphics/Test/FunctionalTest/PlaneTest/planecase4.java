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

public class planecase4 extends CoreApp{

	private Rectangle r;
	SurfacePlane outsurf,outsurf2,surf1;
	Canvas  outplanecanvas,outplanecanvas2,planeCanvas1;
	
	public void start()
	{
		com.nds.core.VideoPlane.disable();
		com.nds.core.StillPlane.disable();
		r = new Rectangle(Toolkit.getDefaultToolkit().getScreenSize());
		outsurf = PlaneFactory.createSurfacePlane(new Point(0,0), 1, new Dimension(720, 576), 255,true,false);
		outplanecanvas = new Canvas(outsurf.getName(), 0, 0, 720, 576);
		outsurf2 = PlaneFactory.createSurfacePlane(new Point(0,0), 1, new Dimension(500, 50), 255,false,false);
		outplanecanvas2 = new Canvas(outsurf2.getName(), 0, 0, 500, 50);
		paintCanvas(outplanecanvas, new Color(0,255,0,255));
		paintCanvas(outplanecanvas2, new Color(0,255,0,255));
		surf1  = PlaneFactory.createSurfacePlane(new Point(0,0), 3, new Dimension(100,100), 255,false,false);
		planeCanvas1 = new Canvas(surf1.getName(), 0, 0, 100, 100);
		paintCanvas(planeCanvas1, new Color(255,200,0,255));
		planeCanvas1.drawText("plane1" ,0, 0);
		outplanecanvas2.drawText("out of bounds" , 20, 10);
		outplanecanvas.drawText("press 1.To create a plane at 100x100 and filling color" , 20, 10);
		outplanecanvas.drawText("press 2.change the position to 200x200" , 20, 40);
		outplanecanvas.drawText("press 3.change the position to 620x476" , 20, 80);
		outplanecanvas.drawText("press 4.change the position to 700x500" , 20, 120);
		outplanecanvas.drawText("press 5.change the position to 800x600" , 20, 160);
		outplanecanvas.drawText("Press red to go to Main Menu", 20, 200);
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
		outsurf2.hide();
		surf1.show();
	}
	private void key2(){
		outsurf.hide();
		outsurf2.hide();
		surf1.setPosition(new Point(200,200));
		surf1.show();
	}

	private void key3(){
		outsurf.hide();
		outsurf2.hide();
		surf1.setPosition(new Point(620,476));
		surf1.show();
	}
	private void key4(){
		outsurf.hide();
		outsurf2.hide();
		try{
		surf1.setPosition(new Point(700,500));
		}catch(Exception e)
		{
			outsurf2.show();
		}
		
	}
	private void key5(){
		outsurf.hide();
		outsurf2.hide();
		try{
		surf1.setPosition(new Point(800,600));
		}catch(Exception e)
		{
			outsurf2.show();
		}
	}
	private void exit(){
		surf1.hide();
		outsurf2.hide();
		outsurf.show();
	}
private void exit1(){
		surf1.dispose();
		outsurf2.dispose();
		outsurf.dispose();
	}
	private void paintCanvas(Canvas canvas, Color color)
	{
		canvas.setFont( new Font("STAR", 20 ) );
		canvas.setBrushColor( color );
		canvas.fillRect( 0, 0, canvas.getAbsoluteWidth(), canvas.getAbsoluteHeight());
		canvas.setTextColor( Color.white );
	}
	
}
