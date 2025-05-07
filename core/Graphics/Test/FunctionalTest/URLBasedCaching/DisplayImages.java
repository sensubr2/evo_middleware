
import com.nds.core.daVinci.*;
import com.nds.core.daVinci.Canvas;
import com.nds.core.CoreApp;
import com.nds.core.Environment;
import com.nds.core.CoreFile;
import com.nds.core.FileListener;
import com.nds.core.FileNotAcquiredException;
import com.nds.core.awt.NDSToolkit;
import java.awt.Dimension;
//import java.awt.Font;
import java.awt.Color;
import java.awt.Image;
import java.awt.Graphics;
import java.awt.Rectangle;
import java.io.*;
import java.util.*;
import com.nds.core.daVinci.Font;

public class DisplayImages extends	CoreApp	
{
	int x=50,y=100, count=0;
	Canvas c1 = null;
	Canvas c2 = null;
	Canvas c3 = null;
	Canvas c4 = null;
	Canvas c5 = null;
	Canvas c6 = null;
	Canvas c7 = null;
	Canvas c8 = null;
	Canvas c9 = null;
	Canvas c10 = null;
	Canvas c11 = null;
	Canvas c12 = null;
	Canvas c13 = null;
	Canvas c14 = null;
	Canvas getCachedCanvas = null;
	
	
	
	
	int offset = 0;
	int width = 0, height = 0;
	//String imageFFSPath = "ffs://5616722_7_1.jpg";
	String imageFFSPath = "ffs://60.png";
	String imageFFSPath1 = "ffs://61.png";
	String imageFFSPath2 = "ffs://62.png";
	String imageFFSPath3 = "ffs://63.png";
	String imageFFSPath4 = "ffs://64.png";
	String imageFFSPath5 = "ffs://65.png";
	String imageFFSPath6 = "ffs://66.png";
	String imageFFSPath7 = "ffs://67.png";
	String imageFFSPath8 = "ffs://68.png";
	String imageFFSPath9 = "ffs://69.png";
	String imageFFSPath10 = "ffs://70.png";
	String imageFFSPath11 = "ffs://71.png";
	String imageFFSPath12 = "ffs://72.png";
	String imageFFSPath13 = "ffs://73.png";
	String imageFFSPath14 = "ffs://74.png";
	String imageFFSPath15 = "ffs://75.png";
	String imageFFSPath16 = "ffs://76.png";
	String imageFFSPath17 = "ffs://77.png";
	
	public void start()
	{
		/*JPEG IMAGES*/
		Font f = new Font("Star", 16);
		Font f1 = new com.nds.core.daVinci.Font("URL TESTING", 16);
        
        c2 = new Canvas("VISIBLE_SCREEN",0,0,720,572);
		c2.setBrushColor(Color.orange);
		c2.fillRect(0,0,720,572);
		
		c2.setBrushColor(Color.red);
		c2.setFont(f1);
		c2.drawText("DISPLAY IMAGE", 250,50);	


	
        
        try
        {
	
				/* Test case 1 : Pass outof limit PArtition */
		       // c1 = new Canvas("DYNAMIC_MEMORY",imageFFSPath1,10 /*c1.DEFAULT_PARTITION_ID*/, 1 /*c1.DEFAULT_CACHE_PRIORITY*/);	

				/* Test case 2:Define a valid partition whose size is Zero , uncached decode should succeed */ 
                c1 = new Canvas("DYNAMIC_MEMORY",imageFFSPath1,3 /*c1.DEFAULT_PARTITION_ID*/, 1 /*c1.DEFAULT_CACHE_PRIORITY*/);	
		        width = c1.getAbsoluteWidth();
		        height = c1.getAbsoluteHeight();	
                c2.blit( c1,0,0, width, height, x, y, width+100,height+100 ,0,c2.BLITMODE_TRANSPARENT_BLEND);
		        c1.dispose();
				
			    /* Test case 3:Define a valid partition whose size is Non-Zero and non-zero priority, Cached decode should succeed */ 
                c3 = new Canvas("DYNAMIC_MEMORY",imageFFSPath2,1 /*c1.DEFAULT_PARTITION_ID*/, 1 /*c1.DEFAULT_CACHE_PRIORITY*/);	
	 
                /* Test 4 get back the same image through cache */
				getCachedCanvas = new Canvas("DYNAMIC_MEMORY",imageFFSPath2,1 /*c1.DEFAULT_PARTITION_ID*/, 1 /*c1.DEFAULT_CACHE_PRIORITY*/);	
                width = getCachedCanvas.getAbsoluteWidth();
		        height = getCachedCanvas.getAbsoluteHeight();	
                c2.blit( getCachedCanvas,0,0, width, height, x, y, width+100,height+100 ,0,c2.BLITMODE_TRANSPARENT_BLEND);
		        c3.dispose();
				getCachedCanvas.dispose();

                /* Test 5: create canvas , dispose it and get back the same */
				c4= new Canvas("DYNAMIC_MEMORY",imageFFSPath3,1 /*c1.DEFAULT_PARTITION_ID*/, 1 /*c1.DEFAULT_CACHE_PRIORITY*/);	
				c4.dispose();
                c4 = new Canvas("DYNAMIC_MEMORY",imageFFSPath3,1 /*c1.DEFAULT_PARTITION_ID*/, 1 /*c1.DEFAULT_CACHE_PRIORITY*/);	
	            width = c4.getAbsoluteWidth();
		        height = c4.getAbsoluteHeight();	
                c2.blit( c4,0,0, width, height, x, y, width+100,height+100 ,0,c2.BLITMODE_TRANSPARENT_BLEND);
                c4.dispose();
				
				/* Test case 6 : create canvas with priority 0 it should not be cached */
				c5 = new Canvas("DYNAMIC_MEMORY",imageFFSPath4,1 /*c1.DEFAULT_PARTITION_ID*/, 0 /*c1.DEFAULT_CACHE_PRIORITY*/);	 
	            width = c5.getAbsoluteWidth();
		        height = c5.getAbsoluteHeight();	
                c2.blit( c5,0,0, width, height, x, y, width+100,height+100 ,0,c2.BLITMODE_TRANSPARENT_BLEND);
                c5.dispose();
 
				/* Test case 7 : create non-dynmaci canvas with priority 1 it should not be created */
				//c6= new Canvas("DYNAMIC_MEMORY11",imageFFSPath4,1 /*c1.DEFAULT_PARTITION_ID*/, 0 /*c1.DEFAULT_CACHE_PRIORITY*/);	 
	            //width = c5.getAbsoluteWidth();
		        //height = c5.getAbsoluteHeight();	
                //c2.blit( c5,0,0, width, height, x, y, width+100,height+100 ,0,c2.BLITMODE_TRANSPARENT_BLEND);
		        //c6.dispose();

               /* Test case 8: Cache the same object for two times , it should increment cache count twice 
                  and should not be marked for dispose after first disopse */
				c5 = new Canvas("DYNAMIC_MEMORY",imageFFSPath10,1 /*c1.DEFAULT_PARTITION_ID*/, 0 /*c1.DEFAULT_CACHE_PRIORITY*/);	 
	            width = c5.getAbsoluteWidth();
		        height = c5.getAbsoluteHeight();	
                c2.blit( c5,0,0, width, height, x, y, width+100,height+100 ,0,c2.BLITMODE_TRANSPARENT_BLEND);
                c12 = new Canvas("DYNAMIC_MEMORY",imageFFSPath10,1 /*c1.DEFAULT_PARTITION_ID*/, 0 /*c1.DEFAULT_CACHE_PRIORITY*/);	 
				c5.dispose();
				c5.dispose();
			    	
				
			   /* Test case 9 : create a list of canvas till memory is exhausted */
				c1= new Canvas("DYNAMIC_MEMORY",imageFFSPath4,1 /*c1.DEFAULT_PARTITION_ID*/, 1 /*c1.DEFAULT_CACHE_PRIORITY*/);	 
	            c3= new Canvas("DYNAMIC_MEMORY",imageFFSPath5,1 /*c1.DEFAULT_PARTITION_ID*/, 1 /*c1.DEFAULT_CACHE_PRIORITY*/);	 
				c4= new Canvas("DYNAMIC_MEMORY",imageFFSPath6,1 /*c1.DEFAULT_PARTITION_ID*/, 1 /*c1.DEFAULT_CACHE_PRIORITY*/);	 
				c5= new Canvas("DYNAMIC_MEMORY",imageFFSPath7,1 /*c1.DEFAULT_PARTITION_ID*/, 1 /*c1.DEFAULT_CACHE_PRIORITY*/);	 
				c6= new Canvas("DYNAMIC_MEMORY",imageFFSPath8,1 /*c1.DEFAULT_PARTITION_ID*/, 1 /*c1.DEFAULT_CACHE_PRIORITY*/);	 
				c7= new Canvas("DYNAMIC_MEMORY",imageFFSPath9,1 /*c1.DEFAULT_PARTITION_ID*/, 1 /*c1.DEFAULT_CACHE_PRIORITY*/);	 
				c8= new Canvas("DYNAMIC_MEMORY",imageFFSPath10,1 /*c1.DEFAULT_PARTITION_ID*/, 1 /*c1.DEFAULT_CACHE_PRIORITY*/);	 
			
		//		c9= new Canvas("DYNAMIC_MEMORY",imageFFSPath11,1 /*c1.DEFAULT_PARTITION_ID*/, 1 /*c1.DEFAULT_CACHE_PRIORITY*/);	 
			//	c10= new Canvas("DYNAMIC_MEMORY",imageFFSPath12,1 /*c1.DEFAULT_PARTITION_ID*/, 1 /*c1.DEFAULT_CACHE_PRIORITY*/);	 
				//c11= new Canvas("DYNAMIC_MEMORY",imageFFSPath13,1 /*c1.DEFAULT_PARTITION_ID*/, 1 /*c1.DEFAULT_CACHE_PRIORITY*/);	 
			//	c12= new Canvas("DYNAMIC_MEMORY",imageFFSPath14,1 /*c1.DEFAULT_PARTITION_ID*/, 1 /*c1.DEFAULT_CACHE_PRIORITY*/);	 
			//	c13= new Canvas("DYNAMIC_MEMORY",imageFFSPath15,1 /*c1.DEFAULT_PARTITION_ID*/, 1 /*c1.DEFAULT_CACHE_PRIORITY*/);	 
				//c14= new Canvas("DYNAMIC_MEMORY",imageFFSPath16,1 /*c1.DEFAULT_PARTITION_ID*/, 1 /*c1.DEFAULT_CACHE_PRIORITY*/);	 				
							
		}	
		catch( IllegalArgumentException e ) 
		{
			System.out.println(">>>>> IO Exception when opening files \n"+e.getMessage());
		}
		
					
		
		
		
		
	}
	
	public void stop()
	{
	}
	
	public boolean keyDown(java.awt.Event e, int key)
    {
        System.exit(0);
		return true;
	}
}
