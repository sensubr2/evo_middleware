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

public class PipWindowCase extends CoreApp{

	private Rectangle r;
	SurfacePlane outsurf,surf1,surf2,surf3;
	Canvas  outplanecanvas,dynamiccanvas,planeCanvas1, planeCanvas2 , planeCanvas3;
	ColorPlane cp1,cp2,cp3,cp4,cp5,cp6;
	public void start()
	{
		com.nds.core.VideoPlane.disable();
		com.nds.core.StillPlane.disable();
		r = new Rectangle(Toolkit.getDefaultToolkit().getScreenSize());
		System.out.println("PipWindowCase>>>>>>>>>>>>>\n");

		outsurf = PlaneFactory.createSurfacePlane(new Point(0,0), 1, new Dimension(720, 576), 255,true,false);
		outplanecanvas = new Canvas(outsurf.getName(), 0, 0, 720, 576);
		paintCanvas(outplanecanvas, new Color(0,255,0,100));    /*Transparent Green */
		
        outplanecanvas.drawText("Press 1 to bring PipPlane on top of all planes" , 20, 10);
		outplanecanvas.drawText("Press 2 to send PipPlane back of all planes" , 20, 40);
		outplanecanvas.drawText("Press 3 to bring BluePlane on Top" , 20, 70);
		outplanecanvas.drawText("press 4.To bring semiTransparent red plane on top" , 20, 110);
		outplanecanvas.drawText("press Red to go to main menu" , 20, 270);
		outplanecanvas.drawText("press Yellow to go Exit" , 20, 240);
		cp1  = PlaneFactory.createColorPlane(new Point(0,0), 2, new Dimension(150,150), 255,new Color(255,0,255,140),false,false,0);
		
		cp2  = PlaneFactory.createColorPlane(new Point(50,50), 4, new Dimension(150,150), 255,new Color(0,0,0,0),false,false,1);
        cp5 = PlaneFactory.createColorPlane(new Point(50,50), 7, new Dimension(150,150), 255,new Color(255,0,0,255),false,false,1);
		cp6 = PlaneFactory.createColorPlane(new Point(70,70), 7, new Dimension(110,110), 100 ,new Color(0,255,0,255),false,false,0);
		surf2  = PlaneFactory.createSurfacePlane(new Point(150,150), 5, new Dimension(150,150) , 255,false,false);

		cp3  = PlaneFactory.createColorPlane(new Point(150,150), 6, new Dimension(150,150), 225,new Color(0,0,255,160),false,false,0);
		cp4  = PlaneFactory.createColorPlane(new Point(200,200), 7, new Dimension(150,150), 160,new Color(255,0,0,195),false,false,0);
		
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
			case com.nds.core.STBEvent.YELLOW:
				exit1();
				System.exit(0); 
				break;
			case com.nds.core.STBEvent.RED:
			    Menu();
				break;
			case com.nds.core.STBEvent.SIX:
			    Key6();
				break;
			default:
				break;
		}
		return true;
	}
	private void Menu()
	{
		outsurf.show();
		cp6.hide();
        cp1.hide(); 
		cp2.hide();
		cp3.hide();
		cp4.hide();
		cp5.hide();
	}
	private void Key6()
	{
	}
	private void key1(){
        outsurf.hide();
        cp6.show();
        cp1.show(); 
		cp2.show();
		cp3.show();
		cp4.show();
		cp5.show();
		cp2.bringToFront();
		
	}
	
	private void key2(){
     
		cp2.sendToBack();

	}
  
	private void key3(){
	    cp1.show();
	    cp2.sendToBack();
       cp3.bringToFront();
	}

	private void key4(){
		
	
		cp4.bringToFront();
		
	}

    private void exit1(){
        surf2.hide();

		surf2.dispose();
	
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
		canvas.setFont( new Font("default", 12 ) );
		canvas.setBrushColor( color );
		canvas.fillRect( 0, 0, canvas.getAbsoluteWidth(), canvas.getAbsoluteHeight());
		canvas.setTextColor( Color.white );
	}
	
}
