import com.nds.core.*;
import com.nds.core.daVinci.*;
import com.nds.core.daVinci.planemanager.*;
import java.awt.Color;
import java.awt.Point;
import java.awt.Rectangle;
import java.awt.Dimension;
import java.awt.Toolkit;

public class screenflip extends CoreApp
{
	Rectangle r = new Rectangle(Toolkit.getDefaultToolkit().getScreenSize());
	
        
	Font f1 = new com.nds.core.daVinci.Font("andls", 24);
	Font f2 = new com.nds.core.daVinci.Font("bitsglo", 24);
	Canvas onScreen = new Canvas("VISIBLE_SCREEN", 0, 0, 500, 500);
	Canvas OffScreen = new Canvas("OFF_SCREEN", 0, 0, 700, 500);
                                             
	public void start() //Will be invoked when the application starts
	{
		
		 System.out.println("TestApp::>>start ");       	
		String arb ="onscreen";

	    onScreen.setFont( f1 );
		System.out.println("TestApp::>>start1 ");  
		onScreen.setBrushColor(0,0,255,255);
		System.out.println("TestApp::>>start2 ");  
		onScreen.fillRect( r);
		System.out.println("TestApp::>>start 3");  
		onScreen.setTextColor(255,0,0,255);	
		System.out.println("TestApp::>>start 4");  
		onScreen.setTextBackColor(255,255,255,255);	
		System.out.println("TestApp::>>start 5");  
		onScreen.setTextMode(0);
		System.out.println("TestApp::>>start 6");  
	try{
		onScreen.drawText(arb,10, 10,400,"...");
		onScreen.drawText("Press 1:For Yellow",10,30);
		onScreen.drawText("Press 2:For RED",10,50);
		}
		catch(Exception e)
		{
		System.out.println("stack trace "+e.getMessage()); 
		e.printStackTrace();
		} 
		System.out.println("TestApp::>>start 7");  
		OffScreen.setFont( f1 );
		System.out.println("TestApp::>>start 8");  
		OffScreen.setBrushColor(0,255,0,255);
		System.out.println("TestApp::>>start 9");  
		OffScreen.fillRect( r);
		System.out.println("TestApp::>>start 10");  
		OffScreen.setTextColor(255,0,0,255);
		System.out.println("TestApp::>>start 11");  		
		OffScreen.setTextBackColor(255,255,255,255);	
		System.out.println("TestApp::>>start 12");  
		OffScreen.setTextMode(0);
		System.out.println("TestApp::>>start 13"); 

	try{
		OffScreen.drawText("Off screen",10, 10,400,"...");
		}
		catch(Exception e)
		{
		System.out.println("stack trace "+e.getMessage()); 
		e.printStackTrace();
		}		

		OffScreen.drawText("off screen",50, 50,400,"...");
		System.out.println("TestApp::>>start 14");  
			
	}
	public void stop() //Will be invoked when the application stops
	{
	}
	public boolean keyDown(java.awt.Event ev, int keycode)//Will be invoked when a key is pressed     
       { 
            System.out.println("TestApp::keyDown ");       
            switch(keycode)
            {
                            case com.nds.core.STBEvent.ONE: 
								OffScreen.setBrushColor(255,0,0,255);
								OffScreen.fillRect( r);
								onScreen.setBrushColor(255,255,0,255);
								onScreen.fillRect( r);							
								onScreen.drawText("ON_SCREEN",10, 10,400,"...");
								onScreen.drawText("Press 1:For Yellow",10,30);
								onScreen.drawText("Press 2:For RED",10,50);
                                break;
                                
                            case com.nds.core.STBEvent.TWO:  
								OffScreen.screenFlip();
                                break;
								case com.nds.core.STBEvent.CANCEL:
			
				    System.exit(0);  
				break;	
                            default:
                              
                
            }
           return true;                                              
       }              
}

