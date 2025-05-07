import java.awt.*;
import java.awt.Font;
import java.awt.Color;
import com.nds.core.CoreApp;
import com.nds.core.*;
import java.io.*;

public class TrueColorDisplay extends CoreApp implements FileListener
{
	Rectangle r=new Rectangle(Toolkit.getDefaultToolkit().getScreenSize());
	Graphics g =getOnScreenGraphicsArea(r.x,r.y,r.width,r.height);
	int x=320,y=40;
	Font f = new Font("STAR",Font.PLAIN, 20);
	Color RedPalette[] = new Color[255];
	Color GreenPalette[] = new Color[255];
	Color BluePalette[] = new Color[255];
	Color YellowPalette[] = new Color[255];
	Color LightBluePalette[] = new Color[255];
	Color PinkPalette[] = new Color[255];
	Image NDSimage;
	CoreFile NDSLogo;

    /* Constants */
    public static final byte BAR_WIDTH = 50;
    public static final byte RED_BAR   = 0;
    public static final byte BLUE_BAR  = 1;
    public static final byte GREEN_BAR = 2;

	public void DisplayNDSImage()
	{
		try
		{
			//"NDSLogo.png"  face.jpg
            NDSLogo = new CoreFile("TrueColor.jpg", this, FileListener.FILE_ACQUIRED |
				FileListener.FILE_NOT_ACQUIRED );
			NDSLogo.open();
		}
		catch (IOException e)
		{
			System.out.println("IO Exception");
		}
	}

	public void fileStateChanged( CoreFile cf, int flags )
	{
		byte[] data = null;
		if ( flags == FileListener.FILE_NOT_ACQUIRED )
		{
			System.out.println("ERROR: File not acquired");
		} 
		try
		{
			data = null;
			System.gc();
			data = new byte [(int)cf.length()];
			cf.read(data,0,data.length);
			cf.close();
		} 
		catch (IOException e)
		{
			System.out.println("IO Exception");
		}
		NDSimage=Toolkit.getDefaultToolkit().createImage(data);
		g.drawImage(NDSimage,10,350,null);
		//g.drawImage(NDSimage, 10, 100, null);
	}

	public void ShowRedPalette()
	{
		RedPalette[0] = new Color(0,0,0,255);
        for (int i=1; i<255; i++)
			RedPalette[i] = new Color(i,0,0,255);
		customPalette(RedPalette);
        
        drawScreenBg();

        for (int i = 0, y = 75; i < 255; i++, y += 2)
		{
			g.setColor(RedPalette[i]);
			g.fillRect(x,y,300,2);
		}
	}
	public void ShowGreenPalette()
	{
		for (int i =0; i<255; i++)
			GreenPalette[i] = new Color(0,i,0,255);
		customPalette(GreenPalette);
        for (int i = 0, y = 75; i < 255; i++, y += 2)
		{
			g.setColor(GreenPalette[i]);
			g.fillRect(x,y,300,2);
		}
	}
	public void ShowBluePalette()
	{
		for (int i =0; i<255; i++)
			BluePalette[i] = new Color(0,0,i,255);
		customPalette(BluePalette);
        for (int i = 0, y = 75; i < 255; i++, y += 2)
		{
			g.setColor(BluePalette[i]);
			g.fillRect(x,y,300,2);
		}
	}
	public void ShowYellowPalette()
	{
		for (int i =0; i<255; i++)
			YellowPalette[i] = new Color(255,255,i,255);
		customPalette(YellowPalette);
        for (int i = 0, y = 75; i < 255; i++, y += 2)
		{
			g.setColor(YellowPalette[i]);
			g.fillRect(x,y,300,2);
		}
	}
	public void ShowLightBluePalette()
	{
		for (int i =0; i<255; i++)
			LightBluePalette[i] = new Color(i,255,255,255);
		customPalette(LightBluePalette);
        for (int i = 0, y = 75; i < 255; i++, y += 2)
		{
			g.setColor(LightBluePalette[i]);
			g.fillRect(x,y,300,2);
		}
	}
	public void ShowPinkPalette()
	{
		for (int i =0; i<255; i++)
			PinkPalette[i] = new Color(255,i,255,255);
		customPalette(PinkPalette);
        for (int i = 0, y = 75; i < 255; i++, y += 2)
		{
			g.setColor(PinkPalette[i]);
			g.fillRect(x,y,300,2);
		}
	}

    public void drawScreenBg()
    {
        g.setColor(Color.black);
        g.fillRect(0, 0, 720, 576);

        g.setFont(f);
        g.setColor(Color.white);
        g.drawString("OPTIONS: 1=RGB, 2=RGB Combination, 3=Blue Palette", 40, 50);
        g.drawString("4=Yellow Palette, 5=LightBlue Palette, 6=Pink Palette", 40, 80);
    }


	public void ShowColourPaletteRGB()
	{
		int rd, gr, bl;
		int x = 10, y = 75;
		int count = 0;

		for (rd = 255; rd > 0; rd--)
		{
			Color col = new Color(rd, 0, 0);
			g.setColor(col);
			g.fillRect(x, y, 10, 10);
			count++;
			x = x + 15;
			if (count % 45 == 0)
			{
				y = y + 15;
				x = 10;
			}
		}

		count = 0;
		x = 10;
		for (gr = 255; gr > 0; gr--)
		{
			Color col = new Color(0, gr, 0);
			g.setColor(col);
			g.fillRect(x, y, 10, 10);
			count++;
			x = x + 15;
			if (count % 45 == 0)
			{
				y = y + 15;
				x = 10;
			}
		}

		count = 0;
		x = 10;
		for (bl = 255; bl > 0; bl--)
		{
			Color col = new Color(0, 0, bl);
			g.setColor(col);
			g.fillRect(x, y, 10, 10);
			count++;
			x = x + 15;
			if (count % 45 == 0)
			{
				y = y + 15;
				x = 10;
			}
		}
	}

    void ShowColourPaletteCombination()
    {
        int rd, gr, bl;
        int x = 10, y = 75;
        int count = 0;
        
		//Red & Green combination
		for (rd = 255; rd > 0; rd-=12)
		{
			for (gr = 1; gr < 256; gr+=12)
			{
				Color col = new Color(rd, gr, 0);
				g.setColor(col);
				g.fillRect(x, y, 10, 10);
				count++;
				x = x + 15;
				if (count % 46 == 0)
				{
					y = y + 15;
					x = 10;
				}
			}
		}

		y += 25;
		count = 0;
		x = 10;
		//Red & Blue combination
		for (rd = 255; rd > 0; rd-=12)
		{
			for (bl = 1; bl < 256; bl+=12)
			{
				Color col = new Color(rd, 0, bl);
				g.setColor(col);
				g.fillRect(x, y, 10, 10);
				count++;
				x = x + 15;
				if (count % 46 == 0)
				{
					y = y + 15;
					x = 10;
				}
			}
		}

		y += 25;
		count = 0;
		x = 10;
		//Green & Blue combination
		for (gr = 255; gr > 0; gr-=12)
		{
			for (bl = 1; bl < 256; bl+=12)
			{
				Color col = new Color(0, gr, bl);
				g.setColor(col);
				g.fillRect(x, y, 10, 10);
				count++;
				x = x + 15;
				if (count % 46 == 0)
				{
					y = y + 15;
					x = 10;
				}            
			}
		}

	}

	public void start()
	{	
        drawScreenBg();

/*
        g.setFont(f);
		g.setColor(Color.white);
		g.drawString("OPTION       PALETTE",40,60);
		g.drawString(" 1           RGB Palette",40,90);
		g.drawString(" 2           RGB Combi Palette",40,115);
		g.drawString(" 3           RGBY Gradient",40,140);

		g.drawString(" 4                Yellow",40,165);
		g.drawString(" 5                Light Blue",40,190);
		g.drawString(" 6                Pink",40,220);
		g.drawString(" 7                Reset to Default",40,245);

		g.drawString(" BACK          Exit Application",40,270);
 */		
		DisplayNDSImage();
	}


	public boolean keyDown(java.awt.Event e, int key)
	{		
		switch (key)
		{
		case com.nds.core.STBEvent.ONE:
            drawScreenBg();
			ShowColourPaletteRGB();
			DisplayNDSImage();
			return true;
		case com.nds.core.STBEvent.TWO:
            drawScreenBg();
			ShowColourPaletteCombination();
			DisplayNDSImage();
			return true;
		case com.nds.core.STBEvent.THREE:
			ShowBluePalette();
			DisplayNDSImage();
			return true;
		case com.nds.core.STBEvent.FOUR:	
			ShowYellowPalette();
			DisplayNDSImage();
			return true;
		case com.nds.core.STBEvent.FIVE:	
			ShowLightBluePalette();
			DisplayNDSImage();
			return true;
		case com.nds.core.STBEvent.SIX:	
			ShowPinkPalette();
			DisplayNDSImage();
			return true;
		case com.nds.core.STBEvent.CANCEL:
			System.exit(0);
			return false;	
		default: return false;
		}
	}
	public void stop() {}
}
