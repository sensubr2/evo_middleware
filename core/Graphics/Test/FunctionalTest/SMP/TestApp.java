import com.nds.core.*;
import java.lang.*;
import com.nds.core.daVinci.*;
import com.nds.core.daVinci.Font;

import com.nds.core.daVinci.imagedecoder.*;
import java.awt.Dimension;
import java.awt.Color;
import java.awt.Image;
import java.awt.Graphics;
import java.awt.Rectangle;
import java.awt.Toolkit;
import java.io.*;
import java.util.*;
import com.nds.epg.appbase.EPGTime;

public class TestApp extends CoreApp  implements FileListener, ImageDecoderListener,StillPlaneListener
{
    private static Canvas screen;
	private static Canvas syncCanvas;
    private int MAX_NO_OF_REQUEST = 12;
	private int MAX_NO_OF_REQUEST1 = 5;
    static int count = 0;
    private int imageNo = 0;
    static int x = 30;
    static int y = 60;
    static int filenumber = 0;
    int flag = 0;
    static int x1 = 30;
    static int y1 = 300;
	static int x2 = 60;
    static int y2 = 220;
	static int imageNumber = 0;
	static long startTime = 0;
	static long startSyncTime = 0;
	static long endTime = 0;
	static long endSyncTime = 0;
	static int loopCount = 1;
	static int loopSyncCount = 1;


    GraphicsAsyncRequest[] arr = new GraphicsAsyncRequest[MAX_NO_OF_REQUEST];
	CoreFile[] imagesOpened = new CoreFile[MAX_NO_OF_REQUEST];

	String []files =
	{     
		"image003.jpg","image004.jpg","image005.jpg",
		"image006.jpg","image007.jpg","image008.jpg",
		"image009.jpg","image010.jpg","image011.jpg",
		"image012.jpg","image013.jpg","image014.jpg",
	};
        
    CoreFile imageFile = null;
    
    public void fileStateChanged( CoreFile cf, int flags )
    {
        if ( flags == FileListener.FILE_ACQUIRED)
        {     
            System.out.print("FileAcquired \r\n");
            //decodeImageCoreFile(cf);    
			imagesOpened[imageNumber] = cf;
			imageNumber++;
        }      
    }
	
	public void start()
    {
		System.out.print("Vasul : Test Application starts here !!!!!!!!!!!! ");
        LoadInitScreen();
    }

    public void LoadInitScreen()
    {
		System.out.print("Vasul : LoadInitScreen() !!!!!!!!!!!! ");
	   com.nds.core.VideoPlane.disable();
	   Rectangle r = new Rectangle(Toolkit.getDefaultToolkit().getScreenSize());
	   screen = new Canvas("VISIBLE_SCREEN", 0, 0, r.width, r.height);
	   Font f1 = new com.nds.core.daVinci.Font("BITSGLOBAL", 12);
	   screen.setFont( f1 );
	   screen.setBrushColor(100,200,200,200);
	   screen.fillRect(0,0,r.width,r.height);
	   screen.setTextColor(255,0,0,200);
	   screen.drawText("SMP Async Image decoding",(r.width/2)-111,20);
	   screen.drawText("Sync decoding",(r.width/2)-80,270);              
	// screen.drawText("Testing async image decoding ",300,300);       
    }
	
	public void OpenAllFiles()
	{
		System.out.print("Vasul : OpenAllFiles() !!!!!!!!!!!! ");
		int i = 0;
        for( i =0; i< MAX_NO_OF_REQUEST; i++ )
        {
            imageFile = NextFile();
            OpenFile(imageFile);
        } 
	}	
	
    public CoreFile NextFile()
    {
        CoreFile cf = null;
               
	    if(filenumber == files.length)
		filenumber = 0;
        
	    System.out.println("files.length = " +files.length +"NextFile()= "+filenumber+"filename"+files[filenumber]);

	    cf = new CoreFile(files[filenumber], this, FileListener.FILE_ACQUIRED | FileListener.FILE_NOT_ACQUIRED );
        filenumber++;
        return cf;
    }	

    public void OpenFile(CoreFile cf)
    {
	    try
	    {
		    cf.open();
	    }
	    catch( IOException e )
	    {   
		    System.out.println("IO Exception when opening files In start()");
	    }   
    }
	
	public void CallDecodeAsyncSMP()
    {
		int i = 0, j = 0;
		CoreFile cf = null;
		
		System.out.print("Vasul : CallDecodeAsyncSMP() called");
		//startTime = System.currentTimeMillis();
		
		for(j = 0; j < MAX_NO_OF_REQUEST1; j++)
		{
			for( i = 0; i < MAX_NO_OF_REQUEST; i++ )
			{
				cf = imagesOpened[i];
				decodeImageCoreFile(cf);            
			}	
		}
    }
	
	public void decodeImageCoreFile(CoreFile cf)
    {
        GraphicsAsyncRequest requestId1 = null;
        
        if(imageNo == MAX_NO_OF_REQUEST)
		imageNo = 0;
        
		System.out.print("TestApp 1 - this = "+this);
        ImageDecoder imageDecoder1 = ImageDecoder.getInstance();
		
		try
		{
			CoreFile emptyFile = null;
			requestId1 = imageDecoder1.getInstance().decode(emptyFile,this,50);
			arr[imageNo] = requestId1;
			
			imageNo++;
		}    
		catch(IllegalArgumentException o)
		{
			System.out.print("Test Case 1 Illegal Argument "+o);
			try
			{
				requestId1 = imageDecoder1.getInstance().decode(cf,this,-1);
			}
			catch(IllegalArgumentException p)
			{
				System.out.print("Test Case 2 Illegal Argument "+p);
				try
				{
					requestId1 = imageDecoder1.getInstance().decode(cf,this,50);
					arr[imageNo] = requestId1;
					imageNo++;
				}
				catch(IllegalArgumentException q)
				{
					System.out.print("Test Case 3 Illegal Argument "+q);
				}
			}
		}
    }
	
	public void CallDecodeSync()
	{
		int i = 0, j = 0;
		int width = 0;
        int height = 0;
		
		//startSyncTime = System.currentTimeMillis(); 
		
		for(j = 0; j < MAX_NO_OF_REQUEST1; j++)
		{
			for (i = 0; i < MAX_NO_OF_REQUEST; i++)
			{
				syncCanvas = new Canvas("DYNAMIC_MEMORY", imagesOpened[i]);
				width = syncCanvas.getAbsoluteWidth();
				height = syncCanvas.getAbsoluteHeight();
				
				screen.blit( syncCanvas,0,0,width,height, x1,y1,x1+20,y1+20,0,0);
				syncCanvas.dispose();
				x1 += 25;
				if( x1 > 690)
				{        
				 x1 = 30;   
				 y1 += 25;
				}
				if( y1 > 550)
				{        
				 x1 = 40;   
				 y1 += 25;
				}
			}
		}
		//endSyncTime = System.currentTimeMillis();
		//System.out.print("Sync Difference Time ="+(endSyncTime - startSyncTime));
	}

	public void decodeStatus(int code, Canvas sprite , int requestId)
    {
        if( code == 0)
        {   
            System.out.print(" Image Decode requestid "+requestId);
            int width = sprite.getAbsoluteWidth();
            int height = sprite.getAbsoluteHeight();
            try             
            {                
                screen.blit( sprite,0,0,width,height, x,y,x+20,y+20,0,0);
            }
            catch ( Throwable _t)
            {
                System.out.println("Blit failed :" + _t );
            }
            sprite.dispose();
			
			/*
			if (loopCount == MAX_NO_OF_REQUEST1 * MAX_NO_OF_REQUEST)
			{
				endTime = System.currentTimeMillis();
				System.out.print("ASync Difference Time ="+(endTime - startTime));
			}
			loopCount++;
			*/
			
		    x += 25;
		    if( x > 690)
		    {        
			 x = 30;   
			 y += 25;
		    }
			if( y > 250)
		    {        
			 x = 40;   
			 y += 25;
		    }
        }
        else
        {
            System.out.print(" Image Decode failed "+code+"count"+count);
            screen.drawText("Decoding Failed ",300,300);
        }
    }
	
	public void CallDecodeAsyncData()
	{
		int i = 0, j = 0;
		CoreFile cf = null;
		
		System.out.print("TestApp - Enter CallDecodeAsyncData()");
		
		for(j = 0; j < MAX_NO_OF_REQUEST1; j++)
		{
			for( i = 0; i < MAX_NO_OF_REQUEST; i++ )
			{
				cf = imagesOpened[i];
				decodeImageAsyncData(cf);            
			}	
		}
	}
	
	public void decodeImageAsyncData(CoreFile cf)
	{
		try
		{
			File f = cf.getFile();
			System.out.print("File length"+(int)f.length());
			if( (int)f.length() <= 64000)
			{
				byte[] data1 = new byte[(int)f.length()];
				try
				{
					cf.read( data1, 0, data1.length );
					decodeImageByteArray(data1);  
				//  decodeStillplane(data1);
					cf.close();
				}
				catch( IOException e )
				{
					System.out.print("IOException when reading\r\n");
				}
			} 
		}
		catch( FileNotAcquiredException e )
		{
			System.out.print("FileNotAcquiredException when reading\r\n");
		}
	}
	
	public void CallDecodeAsyncCorefile()
	{
		int i = 0, j = 0;
		CoreFile cf = null;
		
		System.out.print("TestApp - Enter CallDecodeAsyncCorefile()");
		
		for(j = 0; j < MAX_NO_OF_REQUEST1; j++)
		{
			for( i = 0; i < MAX_NO_OF_REQUEST; i++ )
			{
				cf = imagesOpened[i];
				decodeImageAsyncCorefile(cf);            
			}	
		}
	}
	
	public void decodeImageAsyncCorefile(CoreFile cf)
    {
        GraphicsAsyncRequest requestId1 = null;
        
        if(imageNo == MAX_NO_OF_REQUEST)
		imageNo = 0;
        
        ImageDecoder imageDecoder1 = ImageDecoder.getInstance();
        try
        {
            CoreFile temp = null;
            requestId1 = imageDecoder1.getInstance().decode(temp,0,0,this);                           
        }    
        catch(IllegalArgumentException i)
        {
            System.out.print("Test case 1 pass IllegalArgumentException"+i);
            try
            {
                requestId1 = imageDecoder1.getInstance().decode(cf,-1,0,this);
            }
            catch(IllegalArgumentException j)
            {
                System.out.print("Test case 2 & 3 pass IllegalArgumentException"+j);
                try
                {
                    requestId1 = imageDecoder1.getInstance().decode(cf,200,200, null);
                }    
                catch(IllegalArgumentException k)
                {
                   // System.out.print("Test case 4 pass IllegalArgumentException"+k);
                    try
                    {
                        System.out.print("calling decode ");
                        requestId1 = imageDecoder1.getInstance().decode(cf,50,50, this);                        
                        System.out.print("*request "+requestId1);   
                        System.out.print("*imageNo "+imageNo);   
                        arr[imageNo] = requestId1;
                        
                       /* if(arr[imageNo] != null)
                            arr[imageNo].cancel();*/
                        
                        imageNo++;
                       
                    }    
                    catch(IllegalArgumentException o)
                    {
                        System.out.print("Test case 5 fail IllegalArgumentException"+o);
                    }
                    System.out.print("Test case 5 pass");
                }     
            }     
        }                             
    }
	
	public void decodeImageByteArray(byte[] data)
    {
        GraphicsAsyncRequest requestId1 = null;
        
        if(imageNo == MAX_NO_OF_REQUEST)
		imageNo = 0;
        
        ImageDecoder imageDecoder1 = ImageDecoder.getInstance();
        try
        {
            byte[] tempdata = null;
            requestId1 = imageDecoder1.getInstance().decode(tempdata,0,0,this);                           
        }    
        catch(IllegalArgumentException i)
        {
            System.out.print("Test case 1 pass IllegalArgumentException"+i);
            try
            {
                requestId1 = imageDecoder1.getInstance().decode(data,-1,0,this);
            }
            catch(IllegalArgumentException j)
            {
                System.out.print("Test case 2 & 3 pass IllegalArgumentException"+j);
                try
                {
                    requestId1 = imageDecoder1.getInstance().decode(data,200,200, null);
                }    
                catch(IllegalArgumentException k)
                {
                    try
                    {
                        requestId1 = imageDecoder1.getInstance().decode(data,50,50, this);                        
                        arr[imageNo] = requestId1;
                        
                       /* if(arr[imageNo] != null)
                            arr[imageNo].cancel();*/                       
                        imageNo++;
                       
                    }    
                    catch(IllegalArgumentException o)
                    {
                        System.out.print("Test case 5 fail IllegalArgumentException"+o);
                    }
                    System.out.print("Test case 5 pass");
                }     
            }     
        }                             
    }
    
	public boolean keyDown(java.awt.Event e, int key)
    {        
        switch(key)
        {                        
            case STBEvent.ONE:
				System.out.print("Vasul : Key 1 pressed");
                OpenAllFiles();
                break;

            case STBEvent.TWO:
				System.out.print("Vasul : Key 2 pressed");
                CallDecodeSync();
                break;

            case STBEvent.THREE:
				System.out.print("Vasul : Key 3 pressed");
				CallDecodeAsyncSMP();
                break;                    
             
            case STBEvent.FOUR:
				System.out.print("Vasul : Key 4 pressed");
                CallDecodeAsyncData();
                break;    
                
            case STBEvent.FIVE:
				System.out.print("Vasul : Key 5 pressed");
                CallDecodeAsyncCorefile();
                break;    
/*                
            case STBEvent.SIX:
                CallDecode(6);
                break;
                
            case STBEvent.SEVEN:
                CallDecode(7);
                break;
                
            case STBEvent.EIGHT:
                CallDecode(8);
                break;    
                
            case STBEvent.NINE:
                CallDecode(9);
                break;                
           
           case STBEvent.ZERO:
                CallDecode(10);
                break; 
                
           case STBEvent.RED:
                CallDecode(11);
                break;

           case STBEvent.GREEN:
                CallDecode(12);
                break;
                
           case STBEvent.YELLOW:
                CallDecode(13);
                break;      
					
		   case STBEvent.BLUE:
                CallDecode(14);
                break; 
                
            case STBEvent.CANCEL:
                LoadInitScreen();
                break;    
*/                
            default:
                break;
        }
        
        return true;
    }
	
	public void stop()
    {

    }


	/* CODE not used */
	public void decodeStillplane(byte[] data)
    {
        StillPlane sp = null;
        sp = new StillPlane();
        sp.enable();
        sp.draw(data, 0,0, this);
    }

    public void stillPlaneStatus(int code)
    {
        VideoPlane vp = new VideoPlane();
        vp.disable();
    } 

}

