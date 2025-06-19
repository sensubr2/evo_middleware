/* ***************************************************************************
*  Copyright (c) 2002  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  Krakatoa 2
*  Task/Module Name    :  com.nds.core.daVinci.TextMarquee object implementation
*  File Name           :  TextMarquee.java
*  Author              :  Steve Coul
*  Originated          :  Steve Coul
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.5  $$Author:   tomlinc  $$Date:   Sep 30 2003 13:12:56  $
*
******************************************************************************/

package com.nds.core.daVinci;


import java.util.Timer;
import java.util.TimerTask;
import java.awt.Color;
import java.awt.Rectangle;
/**
 * This class provides scroll text displays ("Marquee's").
 */
public final class TextMarquee extends TimerTask {
	/**
	 * Marquee Mode flag. When set during construction, the marquee is built to
	 * use it's display area directly. If the marquee is running on a visible
	 * screen, this may increase "tear".
	 * <p>
	 * Used to save memory - a <i>DirectRender</i> marquee does not have to
	 * allocate a double buffer.This flag has no effect if
	 * MARQUEE_TRANSPARENT_TO_OSD flag is enabled
	 * </p>
	 */
	public static final int MARQUEE_DIRECTRENDER = 0x01;

	/**
	 * Marquee Mode flag. When set during construction, the marquee will update
	 * automatically on a Java timer, using the <code>delay</code> parameter
	 * specified in the constructor.
	 * <p>
	 * When not specified, the marquee does update, until the application calls
	 * the <code>run()</code> method directly.
	 * </p>
	 */
	public static final int MARQUEE_AUTOUPDATE = 0x02;

	/**
	 * Marquee Mode flag. When set during construction, any area of the marquee
	 * (text or background) which equates to a full transparent color ( Zero
	 * alpha ), will show any OSD contents underneath. Also marquee will be
	 * double buffered irrespective of flag MARQUEE_DIRECTRENDER.
	 * <p>
	 * When not specified, transparent color areas show the underlying
	 * video/still plane combination.
	 * </p>
	 */
	public static final int MARQUEE_TRANSPARENT_TO_OSD = 0x04;

	/**
	 * Set when configured. dispose() will kill this flag.
	 */
	private boolean isConfigured = false;

	private Timer timer = null;

	/**
	 * The canvas to finally blit a double-buffered marquee to.
	 */
	private Canvas finalRenderTarget = null;

	/**
	 * The canvas which represents the marquee.
	 */
	private Canvas textCanvas = null;

	/**
	 * Bottom right X coordinate of the marquee canvas.
	 */
	private int renderTargetX2 = 0;

	/**
	 * Pixel width of the marquee canvas.
	 */
	private int renderTargetWidth = 0;

	/**
	 * Bottom right Y coordinate of the marquee canvas.
	 */
	private int renderTargetY2 = 0;

	/**
	 * Pixel height of the marquee canvas.
	 */
	private int renderTargetHeight = 0;

	/**
	 * FontRender area Canvas. This area is big enough for 1 character, and is
	 * used to hold the image currently being scrolled "on".
	 */
	private Canvas characterCanvas = null;

	/**
	 * Bottom right X coordinate of the FontRender area canvas .
	 */
	private int characterCanvasX2 = 0;

	/**
	 * Pixel width of the FontRender area canvas .
	 */
	private int characterCanvasWidth = 0;

	/**
	 * Bottom right Y coordinate of the FontRender area canvas .
	 */
	private int characterCanvasY2 = 0;

	/**
	 * Pixel height of the FontRender area canvas .
	 */
	private int characterCanvasHeight = 0;

	/**
	 * Number of pixels to scroll each update.
	 */
	private int scrollAmount = 0;

	/**
	 * Font to use for text rendering.
	 */
	private Font font = null;

	/**
	 * Text used for scroller.
	 */
	private String scrollText = null;

	/**
	 * Index into scrolltext for current character being scrolled.
	 */
	private int curChar = 0;

	/**
	 * Pixel width of character being scrolled on screen.
	 */
	private int curCharWidth = 0;

	/**
	 * Number of pixels out of "curCharWidth" which have already been displayed.
	 */
	private int curScroll = 0;

	/**
	 * X Offset in marquee canvas to render current character buffer to.
	 */
	private int renderX = 0;

	/**
	 * X Offset to render partial character in MARQUEE_START_WITH_SLIDEOUT mode.
	 */
	private int partialGlyphOffsetX = 0;

	/**
	 * Width of input text in pixels.
	 */
	private int textWidth = 0;

	/**
	 * X cordinate relative to marquee area where text has to rendered.
	 */
	private int startX = 0;

	/**
	 * Y cordinate relative to marquee area where text has to rendered.
	 */
	private int startY = 0;

	/**
	 * Current character to be rendered from test string.
	 */
	private String curCharString = null;

	/**
	 * Flag set when using a double buffer.
	 */
	private boolean doubleBuffered = false;

	/**
	 * Flag set when scrolling from the right to the left.
	 */
	private boolean scrollLeft = true;

	/**
	 * Background image for transparent to OSD.
	 */
	private Canvas backgroundCanvas = null;

	/**
	 * Intermediate canvas to blend backgroundCanvas and textCanvas in case of
	 * MARQUEE_TRANSPARENT_TO_OSD.
	 */
	private Canvas backgroundAndTextComposerCanvas = null;

	/**
	 * Flag set when MARQUEE_TRANSPARENT_TO_OSD is enabled..
	 */
	boolean isTransparentToOSD = false;

	/**
	 * Flag set when rendering by word  is enabled..
	 */
	private boolean renderingByWord = false;

	/**
	 * FontRender area Canvas. Used to hold the word image currently being scrolled "on".
	 */
	 private Canvas wordCanvas = null;

	/**
	 * Pixel width of the FontRender area canvas .
	 */
	 private int wordCanvasWidth = 0;

	/**
	 * Pixel height of the FontRender area canvas .
	 */
	 private int wordCanvasHeight = 0;
	
	/**
	 * Bottom right X coordinate of the FontRender area canvas .
	 */
	 private int wordCanvasX2 = 0;

	/**
	 * Bottom right Y coordinate of the FontRender area canvas .
	 */
	 private int wordCanvasY2 = 0;

	/**
	 * Pixel width of word being scrolled on screen.
	 */
	 private int curSubStringWidth = 0;

	/**
	 * Index into scrolltext (relevent during rendering by word)
	 */
	 private int subStringIndex = 0;
	 
	/**
	 * Width of the part of the word displayed when start position is considered
	 */
	private int partialGlyphWidth=0;
	 
	/**
	 * To store the textColor of input Canvas
	 */
	private Color textColor=null;

	/**
	 * To store the textBackColor of input Canvas
	 */
	private Color textBackColor=null;

	/**
	 * To store the textMode of input Canvas
	 */
	private int textMode=Canvas.TRANSPARENT;
	/**
	 * Create a Marquee text object.
	 * 
	 * @param target
	 *            Davinci Graphics Canvas which describes the area of the screen
	 *            to use for rendering the marquee. Also, the text foreground
	 *            and background/shadow colors are taken from this Canvas, as
	 *            well as the text render mode. For Fusion: text renderer modes
	 *            are not applicable.
	 * 
	 * @param font
	 *            Davinci Font to use for rendering text.
	 * 
	 * @param text
	 *            Text string to use for Marquee text. The string is specified
	 *            in "display" format. Languages such as Hebrew should have
	 *            their text pre-processed via the classes present in
	 *            <code>com.nds.core.text</code> sub-package. For Fusion:
	 *            pre-processed text is not supported.
	 * 
	 * @param scrollAmount
	 *            Number of pixels to "scroll" the marquee by on each update.
	 *            This value should be positive for left-to-right scrolling, and
	 *            negative for right to left.
	 * 
	 * @param delay
	 *            Millisecond delay between updates when using auto-updating
	 *            marquee mode.
	 * 
	 * @param flags
	 *            Combination of <code>MARQUEE_xxx</code> flags to configure the
	 *            marquee.
	 * 
	 * @see com.nds.core.text.BiDi#reverse
	 * @see #MARQUEE_DIRECTRENDER
	 * @see #MARQUEE_AUTOUPDATE
	 * @see #MARQUEE_TRANSPARENT_TO_OSD
	 * 
	 *      For Fusion: com.nds.core.text.BiDi is not supported.
	 */
	public TextMarquee(Canvas target, Font font, String text, int scrollAmount,
			int delay, int flags) {
		target.setFont(font);
		if((isWordByWordRendering(text,target))== false)
		{
			createMarquee(target, font, text, scrollAmount, delay, delay, flags,
				false);
		}
		else{
			renderingByWord = true;
			createWordMarquee(target,font,text,scrollAmount,
					delay,delay,flags,false);
		}
	}

	/**
	 * Create a text marquee. This constructor assumes double buffered display,
	 * and automatic updates.
	 */
	public TextMarquee(Canvas target, Font font, String text, int scrollAmount,
			int delay) {
		
		this(target, font, text, scrollAmount, delay, MARQUEE_AUTOUPDATE);
	}

	/**
	 * Create a text marquee using {@link MarqueeConfiguration} object in
	 * VISIBLE_SCREEN canvas.
	 * 
	 * @see com.nds.core.daVinci.MarqueeConfiguration
	 */
	/* FIXME: Kerning is not supported */
	public TextMarquee(MarqueeConfiguration marqueeConfig) {

		if (marqueeConfig.scrollDelay <= 0
				|| marqueeConfig.marqueeArea.x < 0
				|| marqueeConfig.marqueeArea.y < 0
				|| marqueeConfig.marqueeArea.width <= 0
				|| marqueeConfig.marqueeArea.height <= 0
				|| marqueeConfig.startPosition.x < 0
				|| marqueeConfig.startPosition.y < 0
				|| marqueeConfig.startPosition.x >= marqueeConfig.marqueeArea.width
				|| marqueeConfig.startPosition.y >= marqueeConfig.marqueeArea.height
				|| marqueeConfig.text == null
				|| marqueeConfig.text.length()== 0) {
			throw new IllegalArgumentException(
					"Illegal parameters to Marquee constructor");
		}
		final Canvas marqCanvas;
		startX = marqueeConfig.startPosition.x;
		startY = marqueeConfig.startPosition.y;
		if( marqueeConfig.destCanvas == null)
		{
			marqCanvas = new Canvas("VISIBLE_SCREEN",
						marqueeConfig.marqueeArea.x, marqueeConfig.marqueeArea.y,
						marqueeConfig.marqueeArea.width,
						marqueeConfig.marqueeArea.height);
		}
		else
		{
			if( marqueeConfig.destCanvas.natGetCanvasType()== "DYNAMIC_MEMORY" 
				|| marqueeConfig.destCanvas.natGetCanvasType()== "OFF_SCREEN" )
				throw new IllegalArgumentException("destCanvas type is not valid");
			Rectangle rDestCanvas = new Rectangle();
			marqueeConfig.destCanvas.natGetArea(rDestCanvas);
			Rectangle rMarqueeArea= new Rectangle(rDestCanvas.x+marqueeConfig.marqueeArea.x,
											rDestCanvas.y+marqueeConfig.marqueeArea.y,
											marqueeConfig.marqueeArea.width,
											marqueeConfig.marqueeArea.height);
			Rectangle rCommon = rDestCanvas.intersection(rMarqueeArea);
			if(rCommon.width==0 || rCommon.height==0)
				throw new IllegalArgumentException("marqueeArea should be inside the destCanvas area");
			marqCanvas = new Canvas(marqueeConfig.destCanvas.natGetCanvasName(),
								rCommon.x, rCommon.y,
								rCommon.width,
								rCommon.height);
		}
		marqCanvas.setTextMode(Canvas.TRANSPARENT);
		marqCanvas.setTextColor(marqueeConfig.textColor);
		marqCanvas.setFont(marqueeConfig.font);

		if((isWordByWordRendering(marqueeConfig.text,marqCanvas))== false)
		{
			createMarquee(marqCanvas, marqueeConfig.font, marqueeConfig.text,
				marqueeConfig.scrollAmount, marqueeConfig.scrollDelay,
				marqueeConfig.startDelay, marqueeConfig.flags, true);
		}
		else
		{
			renderingByWord = true;
			createWordMarquee(marqCanvas, marqueeConfig.font,marqueeConfig.text, marqueeConfig.scrollAmount,
					marqueeConfig.scrollDelay,marqueeConfig.startDelay,marqueeConfig.flags,true);
		}
				
	}



	/**
	 * Release resources associated with marquee, and halt any background timer.
	 * Once invoked, the marquee will no longer update, and it's objects are
	 * subject to garbage collection.
	 */
	public void dispose() {
		if (isConfigured) {
			if (timer != null) {
				timer.cancel();
			}
			finalRenderTarget = null;
			textCanvas = null;
			characterCanvas = null;
			font = null;
			scrollText = null;
			timer = null;
			isConfigured = false;
			backgroundAndTextComposerCanvas = null;
			wordCanvas = null;
			System.gc();
		}
	}
	
	/*Method to decide if the rendering is to be done word by word or not */
	private native boolean isWordByWordRendering(String text, Canvas marqCanvas);


	/*Method to create word canvas and initialise the necessary parameters */
	private void createWordCanvas(int width, int height)
	{
		wordCanvas=null;
		wordCanvas = new Canvas("DYNAMIC_MEMORY", 0, 0, width, height ); /* a small canvas to store a single word */
		wordCanvas.setBrushColor(0);
		wordCanvas.setFont( font );
		wordCanvas.setTextColor( textColor);
		wordCanvas.setTextBackColor( textBackColor);
		wordCanvas.setTextMode(textMode);

		wordCanvasWidth = wordCanvas.getAbsoluteWidth();
		wordCanvasX2 = wordCanvasWidth-1;
		wordCanvasHeight = wordCanvas.getAbsoluteHeight();
		wordCanvasY2 = wordCanvasHeight-1;
		if ( textMode == Canvas.OPAQUE )
		{
	    	wordCanvas.setBrushColor( textBackColor);
		} 

		wordCanvas.fillRect( 0, 0, width, height );
			
	}

	/**
	 * Update method. When using automatic updates, this is invoked by a
	 * background timer. When using manual screen updates, the application
	 * should invoke this routine periodically.
	 */
	public void run() 
	{
		int todo = scrollAmount;
		if ( isConfigured )
		{
			if(renderingByWord)
			{
				runWordMarquee();
			}
			else{
					while (todo > 0) /* while I still need to scroll pixels */
					{
						final int max = (curCharWidth - curScroll);
						if (todo >= max) {


						    /*
							 * Trying to scroll more that we have buffered. Finish
							 * rendering the current character, get the next one, and
							 * continue the update
							 */

							if (scrollLeft) {
								renderX -= max;
								textCanvas.copyArea(max, 0, renderTargetX2 - max,
										renderTargetHeight, -max, 0);
								textCanvas.blit(characterCanvas, 0, 0,
										characterCanvasX2, characterCanvasY2, renderX,
										0, renderX + characterCanvasX2,
										characterCanvasY2, 0,
										Canvas.BLITMODE_NO_TRANSPARENT);
							} else {
							
								renderX += max;
								textCanvas.copyArea(0, 0, renderTargetX2 - max,
										renderTargetHeight, max, 0);


								if (renderX != 0) {
									textCanvas.blit(characterCanvas, curCharWidth
											- renderX, 0, curCharWidth - 1,
											characterCanvasY2, 0, 0, renderX - 1,
											characterCanvasY2, 0,
											Canvas.BLITMODE_NO_TRANSPARENT);
								}
							}
							todo -= max;

							if (scrollLeft) {
								renderX += curCharWidth;
							} else {
								renderX -= curCharWidth;
							}

							/* bump scroll text pointer */
							if (scrollLeft) {
								curChar++;
								if (curChar == scrollText.length()) {
									curChar = 0;
								}
							} else {
								curChar--;
								if (curChar < 0) {
									curChar = scrollText.length() - 1;
								}
							}
							/*
							 * Get new character to render, get width, and render glyph
							 * to temp buffer
							 */
							curCharString = scrollText.substring(curChar, curChar + 1);
							curCharWidth = font.stringWidth(curCharString)
									- Math.abs(partialGlyphOffsetX);
							curScroll = 0;
							if (scrollLeft == false) {
								partialGlyphOffsetX = 0;
							}
							characterCanvas.fillRect(0, 0, characterCanvasWidth,
									characterCanvasHeight);
							characterCanvas.drawText(curCharString,
									(0 - partialGlyphOffsetX), startY);
							partialGlyphOffsetX = 0;


						} else {

							if (scrollLeft) {
								renderX -= todo;
								textCanvas.copyArea(todo, 0, renderTargetX2 - todo,
										renderTargetHeight, -todo, 0);
								textCanvas.blit(characterCanvas, 0, 0,
										characterCanvasX2, characterCanvasY2, renderX,
										0, renderX + characterCanvasX2,
										characterCanvasY2, 0,
										Canvas.BLITMODE_NO_TRANSPARENT);
							} else {
								renderX += todo;
								textCanvas.copyArea(0, 0, renderTargetX2 - todo,
										renderTargetHeight, todo, 0);

								textCanvas.blit(characterCanvas,
										curCharWidth - renderX, 0, curCharWidth - 1,
										characterCanvasY2, 0, 0, renderX - 1,
										characterCanvasY2, 0,
										Canvas.BLITMODE_NO_TRANSPARENT);
							}
							curScroll += todo;
							todo = 0;

						}
					}
					if (doubleBuffered) {
						if (backgroundCanvas != null
								&& backgroundAndTextComposerCanvas != null) {
							backgroundAndTextComposerCanvas.blit(backgroundCanvas, 0,
									0, renderTargetX2, renderTargetY2, 0, 0,
									renderTargetX2, renderTargetY2, 0,
									Canvas.BLITMODE_NO_TRANSPARENT);
							backgroundAndTextComposerCanvas.blit(textCanvas, 0, 0,
									renderTargetX2, renderTargetY2, 0, 0,
									renderTargetX2, renderTargetY2, 0,
									Canvas.BLITMODE_TRANSPARENT_BLEND);
							finalRenderTarget.blit(backgroundAndTextComposerCanvas, 0,
									0, renderTargetX2, renderTargetY2, 0, 0,
									renderTargetX2, renderTargetY2, 0,
									Canvas.BLITMODE_NO_TRANSPARENT);
						} else {
							finalRenderTarget.blit(textCanvas, 0, 0, renderTargetX2,
									renderTargetY2, 0, 0, renderTargetX2,
									renderTargetY2, 0, Canvas.BLITMODE_NO_TRANSPARENT);
						}
					}
			}
		}
	}
    private void createMarquee(Canvas inputTargetCanvas, Font font, String text, int scrollAmount, int delay,int startDelay, int flags , boolean considerStartPosition)
    {

        isConfigured = true;
        this.font = font;
        isTransparentToOSD = ((flags & MARQUEE_TRANSPARENT_TO_OSD) != 0);
        if (isTransparentToOSD)
        {
           /* transparent must be double buffered */
           flags &= (~MARQUEE_DIRECTRENDER);
           backgroundCanvas = new Canvas( "DYNAMIC_MEMORY", 0, 0, inputTargetCanvas.getAbsoluteWidth(), inputTargetCanvas.getAbsoluteHeight() ); 
           backgroundCanvas.blit( inputTargetCanvas, 0, 0, inputTargetCanvas.getAbsoluteWidth()-1, inputTargetCanvas.getAbsoluteHeight()-1,
                                         0, 0, inputTargetCanvas.getAbsoluteWidth()-1, inputTargetCanvas.getAbsoluteHeight()-1,
                                         0, 0 );
           backgroundAndTextComposerCanvas = new Canvas( "DYNAMIC_MEMORY", 0, 0, inputTargetCanvas.getAbsoluteWidth(), inputTargetCanvas.getAbsoluteHeight() );
        }

        doubleBuffered = (( flags & MARQUEE_DIRECTRENDER) == 0);

        if (doubleBuffered)
        {
            textCanvas = new Canvas( "DYNAMIC_MEMORY", 0, 0, inputTargetCanvas.getAbsoluteWidth(), inputTargetCanvas.getAbsoluteHeight() );
            finalRenderTarget = inputTargetCanvas.clone();
        } 
        else 
        {
            textCanvas = inputTargetCanvas.clone();
        }
        renderTargetWidth = textCanvas.getAbsoluteWidth();
        renderTargetX2 = renderTargetWidth-1;

        renderTargetHeight = textCanvas.getAbsoluteHeight();
        renderTargetY2 = renderTargetHeight-1;

        characterCanvas = new Canvas("DYNAMIC_MEMORY", 0, 0, renderTargetHeight+renderTargetHeight, renderTargetHeight ); /* a small canvas to store a single character */
        characterCanvas.setBrushColor(0);
        characterCanvas.setFont( font );
        characterCanvas.setTextColor( inputTargetCanvas.getTextColor() );
        characterCanvas.setTextBackColor( inputTargetCanvas.getTextBackColor() );
		//[FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION_START_ND]//
        characterCanvas.setTextShadowColor( inputTargetCanvas.getTextShadowColor() );
		//[FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION_END]//
        characterCanvas.setTextMode(inputTargetCanvas.getTextMode());

        characterCanvasWidth = characterCanvas.getAbsoluteWidth();
        characterCanvasX2 = characterCanvasWidth-1;

        characterCanvasHeight = characterCanvas.getAbsoluteHeight();
        characterCanvasY2 = characterCanvasHeight-1;

        
        if ( inputTargetCanvas.getTextMode() == Canvas.OPAQUE )
        {
            textCanvas.setBrushColor( inputTargetCanvas.getTextBackColor() );
            textCanvas.fillRect( 0, 0, renderTargetWidth, renderTargetHeight );
            characterCanvas.setBrushColor( inputTargetCanvas.getTextBackColor() );
        } 

        characterCanvas.fillRect( 0, 0, characterCanvasWidth, characterCanvasHeight );

        scrollText = text;
        curScroll = 0;

        this.scrollAmount = Math.abs( scrollAmount );
        scrollLeft = ( scrollAmount < 0 );
        if(considerStartPosition == true)
        {
            textCanvas.setFont( font );
            textCanvas.setTextColor( inputTargetCanvas.getTextColor() );
            textWidth = font.stringWidth(text);
        }

        if ( scrollLeft )
        {
            renderX = renderTargetX2;
            curChar = -1;
            if(considerStartPosition == true)
            {
                renderTextFromStartPositionLTR();
            }
         } 
         else 
         {  
             renderX = 0;
             curChar = scrollText.length();
             if(considerStartPosition == true)
             {
                renderTextFromStartPositionRTL();
             }
         }
         curCharWidth  = 0;
         if ( doubleBuffered )
         {
            int blitMode = Canvas.BLITMODE_NO_TRANSPARENT; /* fullcopy - overwrite */
             if (isTransparentToOSD)
             {
                blitMode = Canvas.BLITMODE_TRANSPARENT_BLEND; 
             }
             
             finalRenderTarget.blit( textCanvas, 0, 0, renderTargetX2, renderTargetY2, 0, 0, renderTargetX2, renderTargetY2, 0, blitMode );
         } 
 
         if ( (flags & MARQUEE_AUTOUPDATE) != 0 )
         {
             timer = new Timer();
             timer.scheduleAtFixedRate( this, startDelay, delay );
         }

    }
	
    private void renderTextFromStartPositionLTR()
    {
        if ((textWidth + startX ) <= renderTargetWidth)      
        {
            textCanvas.drawText(scrollText, startX, startY);
        }
        else
        {
            int index = 0;
            while(startX <  renderTargetWidth)
            {
                curCharString = scrollText.substring( index, index+1 );
                curCharWidth = font.stringWidth( curCharString );
                if((renderTargetWidth -startX) >= curCharWidth)
                {
                    index++;
                }
                else
                {
                    partialGlyphOffsetX = renderTargetWidth - startX - 1;
                }
                textCanvas.drawText( curCharString, startX, startY);
                startX += curCharWidth;
            }
            curChar = index-1;
        }
    }

    private void renderTextFromStartPositionRTL()
    {
         int index = curChar;
         while(startX >= 0 && index > 0)
         {
            curCharString = scrollText.substring( index-1, index);
            curCharWidth = font.stringWidth(curCharString);
            if (startX >= (curCharWidth - 1))
            {
                 index--;
            }
            else
            {
                partialGlyphOffsetX = -startX - 1;
            }
            textCanvas.drawText( curCharString, startX-curCharWidth + 1, startY);
            startX -= curCharWidth;
         }
         curChar = index;  
    }

private void createWordMarquee(Canvas inputTargetCanvas, Font font, String text, int scrollAmount, int delay,int startDelay, int flags , boolean considerStartPosition)
{
	isConfigured = true;
	this.font = font;
	isTransparentToOSD = ((flags & MARQUEE_TRANSPARENT_TO_OSD) != 0);
    if (isTransparentToOSD)
    {
        /* transparent must be double buffered */
        flags &= (~MARQUEE_DIRECTRENDER);
		backgroundCanvas = new Canvas( "DYNAMIC_MEMORY", 0, 0, inputTargetCanvas.getAbsoluteWidth(), inputTargetCanvas.getAbsoluteHeight() ); 
		backgroundCanvas.blit( inputTargetCanvas, 0, 0, inputTargetCanvas.getAbsoluteWidth()-1, inputTargetCanvas.getAbsoluteHeight()-1,
	                       0, 0, inputTargetCanvas.getAbsoluteWidth()-1, inputTargetCanvas.getAbsoluteHeight()-1,
	                       0, 0 );
		backgroundAndTextComposerCanvas = new Canvas( "DYNAMIC_MEMORY", 0, 0, inputTargetCanvas.getAbsoluteWidth(), inputTargetCanvas.getAbsoluteHeight() );
	}
	doubleBuffered = (( flags & MARQUEE_DIRECTRENDER) == 0);

    if (doubleBuffered)
    {
    	textCanvas = new Canvas( "DYNAMIC_MEMORY", 0, 0, inputTargetCanvas.getAbsoluteWidth(), inputTargetCanvas.getAbsoluteHeight() );
        finalRenderTarget = inputTargetCanvas.clone();
    }

    else 
    {
        textCanvas = inputTargetCanvas.clone();
    }

	renderTargetWidth = textCanvas.getAbsoluteWidth();
	renderTargetX2 = renderTargetWidth-1;

	renderTargetHeight = textCanvas.getAbsoluteHeight();
	renderTargetY2 = renderTargetHeight-1;

	textColor = inputTargetCanvas.getTextColor();
	textBackColor = inputTargetCanvas.getTextBackColor();
	textMode = inputTargetCanvas.getTextMode();
	createWordCanvas(renderTargetWidth,renderTargetHeight);/*Initially creating the wordCanvas with renderTargetWidth and renderTargetHeight*/
	if ( inputTargetCanvas.getTextMode() == Canvas.OPAQUE )
	{
	    textCanvas.setBrushColor( inputTargetCanvas.getTextBackColor() );
	    textCanvas.fillRect( 0, 0, renderTargetWidth, renderTargetHeight );
	} 

	scrollText = text;
	curScroll = 0;
	this.scrollAmount = Math.abs( scrollAmount );
    scrollLeft = ( scrollAmount < 0 );
	if(considerStartPosition == true)
        {
            textCanvas.setFont( font );
            textCanvas.setTextColor( inputTargetCanvas.getTextColor() );
            textWidth = font.stringWidth(text);
        }
	
	if ( scrollLeft )
        {
            renderX = renderTargetX2;
			subStringIndex = 0;
            if(considerStartPosition == true)
            {
                renderCmplxTxtFromStartPosLTR();
            }
         } 
         else 
         {  
             renderX = 0;
			 subStringIndex = scrollText.length()-1;
             if(considerStartPosition == true)
             {
                renderCmplxTxtFromStartPosRTL();
             }
         }
	
	curSubStringWidth  = 0; 
	if ( doubleBuffered )
	{
	   int blitMode = Canvas.BLITMODE_NO_TRANSPARENT; /* fullcopy - overwrite */
		if (isTransparentToOSD)
		{
		   blitMode = Canvas.BLITMODE_TRANSPARENT_BLEND; 
		}
		
		finalRenderTarget.blit( textCanvas, 0, 0, renderTargetX2, renderTargetY2, 0, 0, renderTargetX2, renderTargetY2, 0, blitMode );
	} 

	if ( (flags & MARQUEE_AUTOUPDATE) != 0 )
	{
		timer = new Timer();
		timer.scheduleAtFixedRate( this, startDelay, delay);
	}



}

private void runWordMarquee()
{
	int todo = scrollAmount;/*No. of pixels to scroll*/
	while ( todo > 0 )				/* while I still need to scroll pixels */
	{
		int max = (curSubStringWidth-curScroll );/*Part of word yet to be shown*/
		if ( todo >= max )
		{
			/* Trying to scroll more that we have buffered. Finish rendering the current
			   character, get the next one, and continue the update */
			if (scrollLeft) { 
				textCanvas.copyArea( max, 0, renderTargetX2-max+1, renderTargetHeight, -max, 0 );
				textCanvas.blit( wordCanvas, curScroll, 0, max+curScroll-1, wordCanvasY2,renderX-max+1, 0, renderX, wordCanvasY2,0, Canvas.BLITMODE_NO_TRANSPARENT );
				
			}
			else{/*scroll right*/ 
				textCanvas.copyArea(0, 0, renderTargetX2 - max+1,
										renderTargetHeight, max, 0);
				textCanvas.blit(wordCanvas, 0, 0, max-1 ,
											wordCanvasY2, 0, 0, max-1,
											wordCanvasY2, 0,
											Canvas.BLITMODE_NO_TRANSPARENT);
				}
			todo-=max;
			if ( scrollLeft ) 
			{
				/* jump to start point of scroll text */
				if ( subStringIndex == scrollText.length()) 
					subStringIndex = 0;
			}
			else
			{
				/* jump to end point of scroll text */
				if ( subStringIndex <0) 
					subStringIndex = scrollText.length()-1;
			}
			/* Get new word to render, get width, and render glyph to temp buffer */
			StringBuffer tempSubString = null;
			String tempString = null;
			if(partialGlyphWidth!=0)/*If a part of the word is still to be shown, the first time, during delay start mode*/
				{
				int length=0;
				int tempIndex=0;
				/*Obtaining the word and rendering on screen, the part which is yet to be shown*/
				if(scrollLeft)
					{	
						/*Obtaining the length of the word*/
						tempIndex=subStringIndex;
						if(tempIndex!=0)
						{
							tempIndex--;
							length++;
						}
						while((tempIndex >= 0) && scrollText.charAt(tempIndex) != ' ' )
						{
							tempIndex--;
							length++;
						}
						tempSubString=new StringBuffer(length+1);
						/*Obtaining the word*/
						int temp=subStringIndex;
						tempSubString.insert(0,scrollText.charAt(temp));
						if(temp!=0)
							temp--;
						while((temp >= 0) && scrollText.charAt(temp) != ' ' )
						{
							tempSubString.insert(0,scrollText.charAt(temp));
							temp--;
						}
						tempString =  tempSubString.toString();
						curSubStringWidth = font.stringWidth( tempString )- Math.abs( partialGlyphWidth );
						if(curSubStringWidth > wordCanvasWidth) /*If the new word width is greater than the word Canvas width, create a new word Canvas with the new word width*/
						{
							createWordCanvas(curSubStringWidth,wordCanvasHeight);
						}
						wordCanvas.fillRect( 0, 0, wordCanvasWidth, wordCanvasHeight );
						wordCanvas.drawText( tempString, (0 - partialGlyphWidth), startY);

						subStringIndex++;
					}
				else
					{
						/*Obtaining the length of the word*/
						tempIndex=subStringIndex;
						if(tempIndex!=(scrollText.length()-1))
						{
							tempIndex++;
							length++;
						}
						while((tempIndex <= (scrollText.length()-1))&& scrollText.charAt(tempIndex) != ' ' )
						{
							tempIndex++;
							length++;
						}
						tempSubString=new StringBuffer(length+1);
						/*Obtaining the word*/
						int temp=subStringIndex;
						tempSubString.append(scrollText.charAt(temp));
						if(temp!=(scrollText.length()-1))
							temp++;
						while((temp <= (scrollText.length()-1))&& scrollText.charAt(temp) != ' ' )
						{
							tempSubString.append(scrollText.charAt(temp));
							temp++;
						}
						tempString =  tempSubString.toString();
						curSubStringWidth = font.stringWidth( tempString )- Math.abs( partialGlyphWidth );
						if(curSubStringWidth > wordCanvasWidth) /*If the new word width is greater than the word Canvas width, create a new word Canvas with the new word width*/
						{
							createWordCanvas(curSubStringWidth,wordCanvasHeight);
						}
						wordCanvas.fillRect( 0, 0, wordCanvasWidth, wordCanvasHeight );
						wordCanvas.drawText( tempString, 0, startY);
						subStringIndex--;
					}
					
					curScroll = 0;
					partialGlyphWidth = 0;
				}
			else{/*rendering a new word */
			int length=0;
			int tempIndex=0;
			if ( scrollLeft )
			{
				/*Obtaining the length of the word*/
				tempIndex=subStringIndex;
				while(scrollText.charAt(tempIndex) != ' ' && (tempIndex != (scrollText.length()-1)))
				{
					length++;
					tempIndex++;
				}
				tempSubString = new StringBuffer(length+1);/*extra length for space*/
				/*Obtaining the word*/
				while(scrollText.charAt(subStringIndex) != ' ' && (subStringIndex != (scrollText.length()-1)))
				{
					tempSubString.append(scrollText.charAt(subStringIndex));
					subStringIndex++;
				}
				tempSubString.append(scrollText.charAt(subStringIndex));/*adding space character*/
				subStringIndex++;
			}
			else
			{
				/*Obtaining the length of the word*/
				tempIndex=subStringIndex;
				while(scrollText.charAt(tempIndex) != ' ' && (tempIndex != 0))
				{
					length++;
					tempIndex--;
				}
				tempSubString = new StringBuffer(length+1);/*extra length for space*/
				/*Obtaining the word*/
				while(scrollText.charAt(subStringIndex) != ' ' && (subStringIndex != 0))
				{
					tempSubString.insert(0,scrollText.charAt(subStringIndex));
					subStringIndex--;
				}
				tempSubString.insert(0,scrollText.charAt(subStringIndex));/*adding space character*/
				subStringIndex--;
			}
			tempString =  tempSubString.toString();
			curSubStringWidth = font.stringWidth( tempString );
			curScroll = 0;
			if(curSubStringWidth > wordCanvasWidth)
				{
					createWordCanvas(curSubStringWidth,wordCanvasHeight);
				}
			wordCanvas.fillRect( 0, 0, wordCanvasWidth, wordCanvasHeight );
			wordCanvas.drawText( tempString, 0, startY);
			}
		
		}
		else 
		{
		 	if ( scrollLeft )
		 	{ 
				textCanvas.copyArea( todo, 0, renderTargetX2-todo+1, renderTargetHeight, -todo, 0 );
				textCanvas.blit( wordCanvas, curScroll, 0, todo+curScroll-1, wordCanvasY2,
						renderX-todo+1, 0, renderX, wordCanvasY2,0, Canvas.BLITMODE_NO_TRANSPARENT );
				
		 	}
			else
			{ 
				textCanvas.copyArea( 0, 0, renderTargetX2-todo+1, renderTargetHeight, todo, 0 );
				textCanvas.blit(wordCanvas, max-todo, 0, max-1,
						wordCanvasY2, 0, 0, todo-1, wordCanvasY2, 0, Canvas.BLITMODE_NO_TRANSPARENT);
			}
			curScroll+=todo;
			todo = 0;
		}
	}
		if (doubleBuffered) {
			if (backgroundCanvas != null
					&& backgroundAndTextComposerCanvas != null) {
				backgroundAndTextComposerCanvas.blit(backgroundCanvas, 0,
						0, renderTargetX2, renderTargetY2, 0, 0,
						renderTargetX2, renderTargetY2, 0,
						Canvas.BLITMODE_NO_TRANSPARENT);
				backgroundAndTextComposerCanvas.blit(textCanvas, 0, 0,
						renderTargetX2, renderTargetY2, 0, 0,
						renderTargetX2, renderTargetY2, 0,
						Canvas.BLITMODE_TRANSPARENT_BLEND);
				finalRenderTarget.blit(backgroundAndTextComposerCanvas, 0,
						0, renderTargetX2, renderTargetY2, 0, 0,
						renderTargetX2, renderTargetY2, 0,
						Canvas.BLITMODE_NO_TRANSPARENT);
			} else {
				finalRenderTarget.blit(textCanvas, 0, 0, renderTargetX2,
						renderTargetY2, 0, 0, renderTargetX2,
						renderTargetY2, 0, Canvas.BLITMODE_NO_TRANSPARENT);
			}
		}


}

private void renderCmplxTxtFromStartPosLTR()
{
	String tempString = null;
	if ((textWidth + startX ) <= renderTargetWidth)      
    {
          textCanvas.drawText(scrollText, startX, startY);
    }
	else
	{
           while(startX <  renderTargetWidth)
           {
                int length=0;
                int tempIndex=0;
                StringBuffer tempSubString=null;
                if(subStringIndex >= scrollText.length())  /*Additional check in-case the end of string is reached(CQ 01715950)*/
                {
                    partialGlyphWidth=0; /* Resetting the variables since the whole string is displayed, and there are no partially displayed words*/
                    subStringIndex=0;
                    curSubStringWidth=0;
                    break;
                }
                /*Obtaining the length of the word*/
                tempIndex=subStringIndex;
                while((tempIndex < (scrollText.length()-1)) && scrollText.charAt(tempIndex) != ' ' )
				{
					length++;
					tempIndex++;
				}
                tempSubString = new StringBuffer(length+1);/*extra length for space*/
				/*Obtaining the word*/
                while(scrollText.charAt(subStringIndex) != ' ' && (subStringIndex < (scrollText.length()-1)))
				{
					tempSubString.append(scrollText.charAt(subStringIndex));
					subStringIndex++;
				}
				tempSubString.append(scrollText.charAt(subStringIndex));
				tempString =  tempSubString.toString();
				curSubStringWidth = font.stringWidth( tempString );
              	if((renderTargetWidth -startX) >= curSubStringWidth)
              	{
               	     subStringIndex++;
               	}
               	else
              	{
             	     partialGlyphWidth = renderTargetWidth - startX;
              	}
              	textCanvas.drawText( tempString, startX, startY);
                startX += curSubStringWidth;
           	}
				
	}
}

private void renderCmplxTxtFromStartPosRTL()
{
	String tempString = null;
	while(startX >= 0 && subStringIndex > 0)
         	{
         		/*Obtaining the length of the word*/
				int length=0;
				int tempIndex=subStringIndex;
				while(scrollText.charAt(tempIndex) != ' ' && (tempIndex != (scrollText.length()-1)))
				{
					length++;
					tempIndex++;
				}
				StringBuffer tempSubString = new StringBuffer(length+1);/*extra length for space*/
				/*Obtaining the word*/
           	 	while(scrollText.charAt(subStringIndex) != ' ' && (subStringIndex != 0))
				{
					tempSubString.insert(0,scrollText.charAt(subStringIndex));
					subStringIndex--;
				}
				tempSubString.insert(0,scrollText.charAt(subStringIndex));
				tempString =  tempSubString.toString();
				curSubStringWidth = font.stringWidth( tempString ); 
            	if (startX >= (curSubStringWidth - 1))
           		{
					subStringIndex--;
           		}
           		else
            	{
               	 partialGlyphWidth = -startX - 1;
            	}
            	textCanvas.drawText( tempString, startX-curSubStringWidth + 1, startY);
            	startX -= curSubStringWidth;
        	 }
}

}


