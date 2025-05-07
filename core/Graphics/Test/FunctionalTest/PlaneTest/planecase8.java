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

public class planecase8 extends CoreApp{

	private Rectangle r;
	static SurfacePlane outsurf,outsurf2,surf1,surf2,surf4,surf5,surf6,surf7,surf8;
	static Canvas  outplanecanvas,outplanecanvas2,planeCanvas1, planeCanvas2 , planeCanvas3,planeCanvas4,planeCanvas5,planeCanvas6,planeCanvas7,planeCanvas8;
	static boolean destroyflag,createflag,showflag,hideflag,sendtobackflag,bringtofrontflag;
	static ColorPlane cp1;
	public void start()
	{
		com.nds.core.VideoPlane.disable();
		com.nds.core.StillPlane.disable();
		r = new Rectangle(Toolkit.getDefaultToolkit().getScreenSize());
		outsurf = PlaneFactory.createSurfacePlane(new Point(0,500), 10, new Dimension(720, 76), 255,true,false);
		outplanecanvas = new Canvas(outsurf.getName(), 0, 0, 720, 76);
		outsurf2 = PlaneFactory.createSurfacePlane(new Point(500,200), 11, new Dimension(220,100), 255,true,false);
		outplanecanvas2 = new Canvas(outsurf2.getName(), 0, 0, 220, 100);
		paintCanvas(outplanecanvas, new Color(0,255,0,255));
		paintCanvas(outplanecanvas2, new Color(0,255,0,255));
		surf1  = PlaneFactory.createSurfacePlane(new Point(0,0), 1, new Dimension(500,500), 150,false,false);
		surf2  = PlaneFactory.createSurfacePlane(new Point(0,0), 2, new Dimension(450, 450) , 150,false,false);
		cp1  = PlaneFactory.createColorPlane(new Point(0,0), 3, new Dimension(400,400), 150,new Color(255,0,0,255),false,false);
		surf4  = PlaneFactory.createSurfacePlane(new Point(0,0), 4, new Dimension(350, 350) , 150,false,false);
		surf5  = PlaneFactory.createSurfacePlane(new Point(0,0), 5, new Dimension(300, 300), 150,false,false);
		surf6  = PlaneFactory.createSurfacePlane(new Point(0,0), 6, new Dimension(250, 250) , 150,false,false);
		surf7  = PlaneFactory.createSurfacePlane(new Point(0,0), 7, new Dimension(200, 200), 150,false,false);
		surf8  = PlaneFactory.createSurfacePlane(new Point(0,0), 8, new Dimension(150, 150) , 150,false,false);
		planeCanvas1 = new Canvas(surf1.getName(), 0, 0, 500, 500);
		planeCanvas2 = new Canvas(surf2.getName(), 0, 0, 450, 450);
		planeCanvas4 = new Canvas(surf4.getName(), 0, 0, 350, 350);
		planeCanvas5 = new Canvas(surf5.getName(), 0, 0, 300, 300);
		planeCanvas6 = new Canvas(surf6.getName(), 0, 0, 250, 250);
		planeCanvas7 = new Canvas(surf7.getName(), 0, 0, 200, 200);
		planeCanvas8 = new Canvas(surf8.getName(), 0, 0, 150, 150);
		paintCanvas(planeCanvas1, new Color(255,200,0,255));
		planeCanvas1.drawText("plane1" ,0, 450);
		paintCanvas(planeCanvas2, new Color(255,0,200,255));
		planeCanvas2.drawText("plane2" ,0, 400);
		paintCanvas(planeCanvas4, new Color(100,200,200,255));
		planeCanvas4.drawText("plane4" ,0, 300);
		paintCanvas(planeCanvas5, new Color(12,20,200,255));
		planeCanvas5.drawText("plane5" ,0, 250);
		paintCanvas(planeCanvas6, new Color(23,250,20,255));
		planeCanvas6.drawText("plane6" ,0, 200);
		paintCanvas(planeCanvas7, new Color(40,200,100,255));
		planeCanvas7.drawText("plane7" ,0, 150);
		paintCanvas(planeCanvas8, new Color(150,200,50,255));
		planeCanvas8.drawText("plane8" ,0, 100);
		outplanecanvas.drawText("red-hide green-show blue-send to back yellow-bring to front ZERO-create NINE-destroy" , 20, 0);
		outplanecanvas.drawText("select any key from 1 to 8 to perform above selected operation" , 20, 30);
		outplanecanvas.drawText("on from 1 to 8 planes" , 20, 50);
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
			case com.nds.core.STBEvent.EIGHT:
				key8();	    
				break;
			case com.nds.core.STBEvent.NINE:
				destroyflag=true;
				createflag=false;
				hideflag = false;
				showflag = false;
				sendtobackflag = false;
				bringtofrontflag=false;
				paintCanvas(outplanecanvas2, new Color(0,255,0,255));
				outplanecanvas2.drawText("destroy is " , 20, 0);	
				outplanecanvas2.drawText("selected " , 20, 30);					
				break;
			case com.nds.core.STBEvent.ZERO:
				createflag=true;
				hideflag = false;
				showflag = false;
				sendtobackflag = false;
				bringtofrontflag=false;	
				destroyflag=false;
				paintCanvas(outplanecanvas2, new Color(0,255,0,255));
				outplanecanvas2.drawText("create is " , 20, 0);	
				outplanecanvas2.drawText("selected " , 20, 30);					
				break;
			case com.nds.core.STBEvent.RED:
				hideflag = true;
				createflag=false;
				showflag = false;
				sendtobackflag = false;
				bringtofrontflag=false;	
				destroyflag=false;	
				paintCanvas(outplanecanvas2, new Color(0,255,0,255));
				outplanecanvas2.drawText("hide is " , 20, 0);	
				outplanecanvas2.drawText("selected " , 20, 30);					
				break;
			case com.nds.core.STBEvent.GREEN:
				showflag = true;	
				createflag=false;
				hideflag = false;
				sendtobackflag = false;
				bringtofrontflag=false;	
				destroyflag=false;	
				paintCanvas(outplanecanvas2, new Color(0,255,0,255));
				outplanecanvas2.drawText("show is " , 20, 0);	
				outplanecanvas2.drawText("selected " , 20, 30);					
				break;
			case com.nds.core.STBEvent.BLUE:
				sendtobackflag = true;	
				createflag=false;
				hideflag = false;
				showflag = false;
				bringtofrontflag=false;	
				destroyflag=false;
				paintCanvas(outplanecanvas2, new Color(0,255,0,255));
				outplanecanvas2.drawText("sendtoback is " , 20, 0);	
				outplanecanvas2.drawText("selected " , 20, 30);					
				break;
			case com.nds.core.STBEvent.YELLOW:
				bringtofrontflag=true;
				createflag=false;
				hideflag = false;
				showflag = false;
				sendtobackflag = false;
				destroyflag=false;	
				paintCanvas(outplanecanvas2, new Color(0,255,0,255));
				outplanecanvas2.drawText("bringtofront is " , 20, 0);	
				outplanecanvas2.drawText("selected " , 20, 30);					
				break;
			/* case com.nds.core.STBEvent.RED:
				exit();
				break;	*/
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
		if(createflag == true)
		{
			if(surf1 == null)
			{
				surf1  = PlaneFactory.createSurfacePlane(new Point(0,0), 1, new Dimension(500, 500) , 150,false,false);
				planeCanvas1 = new Canvas(surf1.getName(), 0, 0, 500, 500);
				paintCanvas(planeCanvas1, new Color(255,200,0,255));
				planeCanvas1.drawText("plane1" ,0, 450);
			}
		}
		else if(destroyflag == true)
		{
			if(surf1 != null)
			{
				planeCanvas1.dispose();
				planeCanvas1=null;
				surf1.dispose();
				surf1 = null;
			}
		}
		else if(showflag == true)
		{
			if(surf1 != null)
			{
				surf1.show();
			}
		}
		else if(hideflag == true)
		{
			if(surf1 != null)
			{
				surf1.hide();
			}
		}
		else if(sendtobackflag == true)
		{
			if(surf1 != null)
			{
				surf1.sendToBack();
			}
		}
		else if(bringtofrontflag == true)
		{
			if(surf1 != null)
			{
				surf1.bringToFront();
			}
		}
	}

	private void key2(){
		if(createflag == true)
		{
			if(surf2 == null)
			{
				surf2  = PlaneFactory.createSurfacePlane(new Point(0,0), 2, new Dimension(450,450), 150,false,false);
				planeCanvas2 = new Canvas(surf2.getName(), 0, 0, 450, 450);
				paintCanvas(planeCanvas2, new Color(255,0,200,255));
				planeCanvas2.drawText("plane2" ,0, 400);
			}
		}
		else if(destroyflag == true)
		{
			if(surf2 != null)
			{
				planeCanvas2.dispose();
				planeCanvas2=null;
				surf2.dispose();
				surf2 = null;
			}
		}
		else if(showflag == true)
		{
			if(surf2 != null)
			{
				surf2.show();
			}
		}
		else if(hideflag == true)
		{
			if(surf2 != null)
			{
				surf2.hide();
			}
		}
		else if(sendtobackflag == true)
		{
			if(surf2 != null)
			{
				surf2.sendToBack();
			}
		}
		else if(bringtofrontflag == true)
		{
			if(surf2 != null)
			{
				surf2.bringToFront();
			}
		}
	}
	private void key3(){
		if(createflag == true)
		{
			if(cp1 == null)
			{
				cp1  = PlaneFactory.createColorPlane(new Point(0,0), 3, new Dimension(400,400), 150,new Color(255,0,0,150),false,false);
			}
		}
		else if(destroyflag == true)
		{
			if(cp1 != null)
			{
				cp1.hide();
				cp1 = null;
			}
		}
		else if(showflag == true)
		{
			if(cp1 != null)
			{
				cp1.show();
			}
		}
		else if(hideflag == true)
		{
			if(cp1 != null)
			{
				cp1.hide();
			}
		}
		else if(sendtobackflag == true)
		{
			if(cp1 != null)
			{
				cp1.sendToBack();
			}
		}
		else if(bringtofrontflag == true)
		{
			if(cp1 != null)
			{
				cp1.bringToFront();
			}
		}
	}
	private void key4(){
		if(createflag == true)
		{
			if(surf4 == null)
			{
				surf4  = PlaneFactory.createSurfacePlane(new Point(0,0), 4, new Dimension(350, 350) , 150,false,false);
				planeCanvas4 = new Canvas(surf4.getName(), 0, 0, 350, 350);
				paintCanvas(planeCanvas4, new Color(100,200,200,255));
				planeCanvas4.drawText("plane4" ,0, 300);
			}
		}
		else if(destroyflag == true)
		{
			if(surf4 != null)
			{
				planeCanvas4.dispose();
				planeCanvas4=null;
				surf4.dispose();
				surf4 = null;
			}
		}
		else if(showflag == true)
		{
			if(surf4 != null)
			{
				surf4.show();
			}
		}
		else if(hideflag == true)
		{
			if(surf4 != null)
			{
				surf4.hide();
			}
		}
		else if(sendtobackflag == true)
		{
			if(surf4 != null)
			{
				surf4.sendToBack();
			}
		}
		else if(bringtofrontflag == true)
		{
			if(surf4 != null)
			{
				surf4.bringToFront();
			}
		}
	}
	private void key5(){
		if(createflag == true)
		{
			if(surf5 == null)
			{
				surf5  = PlaneFactory.createSurfacePlane(new Point(0,0), 5, new Dimension(300, 300), 150,false,false);
				planeCanvas5 = new Canvas(surf5.getName(), 0, 0, 300, 300);
				paintCanvas(planeCanvas5, new Color(12,20,200,255));
				planeCanvas5.drawText("plane5" ,0, 250);
			}
		}
		else if(destroyflag == true)
		{
			if(surf5 != null)
			{
				planeCanvas5.dispose();
				planeCanvas5=null;
				surf5.dispose();
				surf5 = null;
			}
		}
		else if(showflag == true)
		{
			if(surf5 != null)
			{
				surf5.show();
			}
		}
		else if(hideflag == true)
		{
			if(surf5 != null)
			{
				surf5.hide();
			}
		}
		else if(sendtobackflag == true)
		{
			if(surf5 != null)
			{
				surf5.sendToBack();
			}
		}
		else if(bringtofrontflag == true)
		{
			if(surf5 != null)
			{
				surf5.bringToFront();
			}
		}
	}
	private void key6(){
		if(createflag == true)
		{
			if(surf6 == null)
			{
				surf6  = PlaneFactory.createSurfacePlane(new Point(0,0), 6, new Dimension(250, 250), 150,false,false);
				planeCanvas6 = new Canvas(surf6.getName(), 0, 0, 250, 250);
				paintCanvas(planeCanvas6, new Color(23,250,20,255));
				planeCanvas6.drawText("plane6" ,0, 200);
			}
		}
		else if(destroyflag == true)
		{
			if(surf6 != null)
			{
				planeCanvas6.dispose();
				planeCanvas6=null;
				surf6.dispose();
				surf6 = null;
			}
		}
		else if(showflag == true)
		{
			if(surf6 != null)
			{
				surf6.show();
			}
		}
		else if(hideflag == true)
		{
			if(surf6 != null)
			{
				surf6.hide();
			}
		}
		else if(sendtobackflag == true)
		{
			if(surf6 != null)
			{
				surf6.sendToBack();
			}
		}
		else if(bringtofrontflag == true)
		{
			if(surf6 != null)
			{
				surf6.bringToFront();
			}
		}
	}
	private void key7(){
		if(createflag == true)
		{
			if(surf7 == null)
			{
				surf7  = PlaneFactory.createSurfacePlane(new Point(0,0), 7, new Dimension(200, 200), 150,false,false);
				planeCanvas7 = new Canvas(surf7.getName(), 0, 0, 200, 200);
				paintCanvas(planeCanvas7, new Color(40,200,100,255));
				planeCanvas7.drawText("plane7" ,0, 150);
			}
		}
		else if(destroyflag == true)
		{
			if(surf7 != null)
			{
				planeCanvas7.dispose();
				planeCanvas7=null;
				surf7.dispose();
				surf7 = null;
			}
		}
		else if(showflag == true)
		{
			if(surf7 != null)
			{
				surf7.show();
			}
		}
		else if(hideflag == true)
		{
			if(surf7 != null)
			{
				surf7.hide();
			}
		}
		else if(sendtobackflag == true)
		{
			if(surf7 != null)
			{
				surf7.sendToBack();
			}
		}
		else if(bringtofrontflag == true)
		{
			if(surf7 != null)
			{
				surf7.bringToFront();
			}
		}
	}
	private void key8(){
		if(createflag == true)
		{
			if(surf8 == null)
			{
				surf8  = PlaneFactory.createSurfacePlane(new Point(0,0), 8, new Dimension(150, 150), 150,false,false);
				planeCanvas8 = new Canvas(surf8.getName(), 0, 0, 150, 150);
				paintCanvas(planeCanvas8, new Color(150,200,50,255));
				planeCanvas8.drawText("plane8" ,0, 100);
			}
		}
		else if(destroyflag == true)
		{
			if(surf8 != null)
			{
				planeCanvas8.dispose();
				planeCanvas8=null;
				surf8.dispose();
				surf8 = null;
			}
		}
		else if(showflag == true)
		{
			if(surf8 != null)
			{
				surf8.show();
			}
		}
		else if(hideflag == true)
		{
			if(surf8 != null)
			{
				surf8.hide();
			}
		}
		else if(sendtobackflag == true)
		{
			if(surf8 != null)
			{
				surf8.sendToBack();
			}
		}
		else if(bringtofrontflag == true)
		{
			if(surf8 != null)
			{
				surf8.bringToFront();
			}
		}
	}
	private void exit(){
		outsurf.show();
	}
	private void exit1(){
	//outplanecanvas.dispose();outplanecanvas2.dispose();planeCanvas1.dispose();
	//planeCanvas2.dispose(); planeCanvas4.dispose();planeCanvas5.dispose();planeCanvas6.dispose();planeCanvas7.dispose();planeCanvas8.dispose();
		outsurf.dispose();
		outsurf2.dispose();surf1.dispose();surf2.dispose();
		cp1.hide();
		cp1 =null;
		surf4.dispose();surf5.dispose();surf6.dispose();surf7.dispose();surf8.dispose();
	}
	private void paintCanvas(Canvas canvas, Color color)
	{
		canvas.setFont( new Font("default", 12 ) );
		canvas.setBrushColor( color );
		canvas.fillRect( 0, 0, canvas.getAbsoluteWidth(), canvas.getAbsoluteHeight());
		canvas.setTextColor( Color.white );
	}
	
}
