/****************************************************************************
 *  Copyright ( c ) 2010 :   N D S   L t d
 *  
 *  P R O P R I E T A R Y     &    C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd.without
 *  whose prior written permission its contents must not be published, adapted 
 *  or reproduced in any form or disclosed or issued to any third party.

 *****************************************************************************
 * Project Name    :       Graphics
 * File Name       :       schimatextlayoutengine.c
 * Author          :       Sindhura
 * Creation Date   :       10/04/2014
 * Description     :       Text layout engine
 *                          
 *
 ************************************************************************** */
 #include "type.h"
#include "apitype.h"
#include "apigui.h"
#include "davinciapi.h"

#include "apitype.h"
#include "davinciheap.h"
#include "davinci2d.h"
#include "davincifm.h"
#include "langscriptmapsys.h"
#include "schimatextlayoutengine.h"
#include "textrender.h"
#include "hb-ft.h"
#ifdef SCHIMA_ENABLE_CACHE_SHAPE_ITEM
#include "shapeCache.h"
#endif

#define __MAX(a, b) (((a) < (b)) ? (b) : (a))
#define EXTRA_SPACE_TO_AVOID_MATRA_CUT  (3)
typedef int32_t (*renderGlyphFp)(DavinciCanvas *canvas, int32_t x, int32_t y, Glyph *glyph,
                                 int32_t overlap, uint32_t width, uint8_t enable_cache);
/*static functions*/
 /*return the partial string per script from the full string*/
static BOOLEAN getItemDetails(uint16_t *string, int32_t incharcount, int32_t *strLen,int32_t *script);
/* create a item linked list*/
static int32_t itemizeString(uint16_t *string, TextItem **outlist);
static int32_t renderText(DavinciCanvas *canvas,TextItem *itemlist, int32_t x, int32_t y,int32_t strWidth,int32_t *dirtyWidth,int32_t *dirtyHeight,int32_t *underlinePosition);
static int32_t renderTextInFitwidth(DavinciCanvas *canvas,TextItem *itemlist, uint16_t *suffix,int32_t x, int32_t y,int32_t fit_width,int32_t strWidth,int32_t *dirtyWidth,int32_t *dirtyHeight,int32_t *underlinePosition);
static  int32_t calculateStringMetrices(DavinciFont *font,TextItem *itemlist,uint32_t textColor, uint32_t textBackColor, int32_t *resultWidth, int32_t *resultHeight);
 /* check for 0x000A character. if it is present, render the string till 0x000A character*/
static int32_t ignoreControlCharacters(uint16_t *string);
static int32_t getSuffixLength(uint16_t *suffix);
static int32_t generateGlyphBitmap(DavinciFont *font,uint32_t textColor, uint32_t textBackColor,TextItem *item,int32_t *glyphMaxAscent,int32_t *glyphMaxDescent);
static int32_t getGlyphIndexes(DavinciFont *font,TextItem *item);
static void *getPtrFromScratch(uint8_t* basePtr,int32_t consumedSize, int32_t requestedSize, int32_t totalSize);
static int32_t calculateStringWidth(DavinciFont *font,TextItem *itemlist, uint32_t textColor, uint32_t textBackColor,int32_t *resultWidth);
static int32_t generateGlyphInfo(DavinciCanvas *canvas,int32_t fit_width,TextItem *itemlist,int32_t *glyphMaxAscent,int32_t *glyphMaxDescent,int32_t *strWidth);

static void releaseglyphs(TextItem *itemlist);
static int32_t renderTextWithSmoothFilter(DavinciCanvas *canvas,TextItem *item, int32_t x, int32_t y,int32_t strWidth, renderGlyphFp renderGlyphFn,int32_t *widthRendered);
static int32_t renderTextNormal(DavinciCanvas *canvas,TextItem *item, int32_t x, int32_t y,int32_t strWidth, renderGlyphFp renderGlyphFn,int32_t *widthRendered);
static void  generateItemBitmap(int32_t x,int32_t y,Glyph *glyph,int32_t itemWidth,uint8_t *scratch);
static int32_t prepareGlyphstructForItem(int8_t *scratch,int32_t width,int32_t ascent,int32_t descent,Glyph *ItemGlyph);
static int32_t renderTextFitwidthNormal(DavinciCanvas *canvas,TextItem *item, int32_t x, int32_t y,int32_t strWidth, int32_t fit_width,int32_t suffix_width,renderGlyphFp renderGlyphFn,TextItem *suffixItem,int32_t *fit_status,int32_t *widthRendered);
static int32_t renderTextFitwidthWithSmoothFilter(DavinciCanvas *canvas,TextItem *item, int32_t x, int32_t y,int32_t strWidth, int32_t fit_width,int32_t suffix_width,renderGlyphFp renderGlyphFn,TextItem *suffixItem,int32_t *fit_status,int32_t *widthRendered);
static void Schima_GetScratchMemPtr(void **pbuffer, int *psize);
 static BOOLEAN isFilteringRequired(int32_t script);

static void *schimaScratchHeap = NULL;
static uint32_t schimaScratchSize = 0;



 /*return the partial string per script from the full string*/
 static BOOLEAN getItemDetails(uint16_t *string, int32_t incharcount, int32_t *strLen,int32_t *script)
 {
    int32_t previousScript = HB_SCRIPT_INVALID,currScript=0;

    while(!(string[incharcount]== 0 ))
    {
        currScript = getComplexScriptValue(string[incharcount],previousScript);
        /*update previous script with the current script at first time*/
        if(previousScript == HB_SCRIPT_INVALID)
        {
            previousScript = currScript;
        }
        *script = previousScript;
        /*if current character is from different script, return the partial string which is formed*/
        if(currScript != previousScript)
        {
            DBG((CVR_FRQ, MOD_FON, " item string len=%d  script=%d ",*strLen,*script));
            return TRUE;
        }
        incharcount += 1;
        *strLen +=1;
        previousScript = currScript;
    }
    if(string[incharcount] == 0)
    {
        DBG((CVR_FRQ, MOD_FON, " string itemization completed item string len=%d  script=%d",*strLen,*script));
        return FALSE;
    }
    else
    {
        return TRUE;
    }
 }

/* create a item linked list*/
static int32_t itemizeString(uint16_t *string, TextItem **outlist)
 {
    int32_t script = HB_SCRIPT_LATIN;
    int32_t incharcount = 0;
    int32_t strLen = 0;
    int32_t ret = ERR_DAVINCI_OK;
    TextItem *item = NULL;
    BOOLEAN itemize = TRUE;
    uint8_t* scratch = NULL;
    int32_t totalSize = 0;
    int32_t consumedSize =0;
    int32_t requestedSize = 0;
    if(outlist == NULL || string == NULL)
    {
        ret = ERR_DAVINCI_BADPARAM;
        DBG((CVR_ERR, MOD_FON, " outlist or string is null "));
        return ret;
    }
    Schima_GetScratchMemPtr((void **)&scratch, &totalSize);
    if(scratch == NULL) {
        return ERR_DAVINCI_NOMEM;
    }

    memset(scratch, 0, totalSize);
    requestedSize=sizeof(TextItem);
    *outlist = (TextItem *)getPtrFromScratch(scratch,consumedSize, requestedSize, totalSize);
    consumedSize+=requestedSize;
    if(*outlist == NULL)
    {
        ret = ERR_DAVINCI_NOMEM;
        DBG((CVR_ERR, MOD_FON, " no memory for *outlist"));
        return ret;
    }
    item = *outlist;

    /*if string reaches end itemization is completed.*/
    while(itemize == TRUE)
    {     
        item->string = string;
        item->startIndex = incharcount;
        strLen = 0;
        itemize = getItemDetails(string,incharcount,&strLen,&script);
        incharcount = incharcount+strLen;
        item->itemLen = strLen;
        item->script = script;
         /*some single unicode can split in to two unicodes depends on the context. so allocating extra 5 text items memory*/
        requestedSize+=(item->itemLen+3)*sizeof(GlyphInfo);/*assuming max glyphinfo will not cross the string length*/
        item->glyphIndexData.glyphInfo = (GlyphInfo*)getPtrFromScratch(scratch,consumedSize, requestedSize, totalSize);
        if(item->glyphIndexData.glyphInfo == NULL)
        {
            ret = ERR_DAVINCI_NOMEM;
            DBG((CVR_ERR, MOD_FON, " no memory for item->glyphIndexData.glyphInfo"));
            return ret;
        }
        consumedSize+=requestedSize;
        if(string[incharcount] != 0)
        {
            requestedSize=sizeof(TextItem);
            item->next = (TextItem*)getPtrFromScratch(scratch,consumedSize, requestedSize, totalSize);;
            consumedSize+=requestedSize;
            if(item->next == NULL)
            {
                ret = ERR_DAVINCI_NOMEM;
                /*Todo: need to fix this.*/
                DBG((CVR_ERR, MOD_FON, " no memory for item->next"));
                return ret;
            }
        }
        else
        {
            item->next =NULL;
        }
        item = item->next;
    }
    DBG((CVR_API, MOD_FON, " itemizeString: ret=%d ",ret));
    return ret;
 }
 static BOOLEAN isFilteringRequired(int32_t script)
{
	return(script == HB_SCRIPT_DEVANAGARI || script == HB_SCRIPT_BENGALI ||script == HB_SCRIPT_GURMUKHI);
}
static int32_t renderText(DavinciCanvas *canvas,TextItem *itemlist, int32_t x, int32_t y,int32_t strWidth,int32_t *dirtyWidth,int32_t *dirtyHeight,int32_t *underlinePosition)
{
    int32_t ret = ERR_DAVINCI_OK;
    renderGlyphFp renderGlyphFn = NULL;
    TextItem *item =NULL;
    int32_t x_orignal = 0,widthRendered=0;
    x_orignal=x;

    if((canvas == NULL) || (itemlist == NULL) || (dirtyWidth == NULL) || (dirtyHeight ==  NULL) || (underlinePosition == NULL))
    {
        ret = ERR_DAVINCI_BADPARAM;
        DBG((CVR_ERR, MOD_FON, " renderText: input params are not valid"));
        return ret;
    }
    switch(canvas->driver->pfGetPixelFormat())
    {
        case DAVINCI_PIXEL_FORMAT_ARGB32_PACKED:
        case DAVINCI_PIXEL_FORMAT_ARGB32_PACKED_PREMULT:
            if(canvas->currentFont->fontFormatProperties.edgeEffect.type == BORDER)
            {
                renderGlyphFn = renderGlyphTrueColor;
            }
            else
            {
                renderGlyphFn = renderGlyph;
            }
            break;
        case DAVINCI_PIXEL_FORMAT_ARGB1555_PACKED:
            renderGlyphFn = renderGlyphARGB1555;
            break;
        case DAVINCI_PIXEL_FORMAT_ABGR4444_PACKED:
        case DAVINCI_PIXEL_FORMAT_ARGB4444_PACKED:
            renderGlyphFn = renderGlyphAxxx4444;
            break;
#ifdef GRAPHICS_OSD_PIXEL_FORMAT_RGBA4444                             
        case DAVINCI_PIXEL_FORMAT_RGBA4444_PACKED:
            renderGlyphFn = renderGlyphXXXA4444;
            break;
#endif                            
        default:
            renderGlyphFn = renderGlyph;
            break;
    }

    item = itemlist;

    /*loop till itemes are null */
    while (item != NULL)
    {     
		if(isFilteringRequired(item->script))
		{     
			ret = renderTextWithSmoothFilter(canvas,item, x, y, strWidth,  renderGlyphFn,&widthRendered);     
		}
		else
		{
			ret = renderTextNormal(canvas,item, x, y, strWidth,  renderGlyphFn,&widthRendered);
		}
        
        /*  To optimize text-background filling, the str_width for
        the whole text is passed above, and is required to be
        done only once, and hence 'str_width' is invalidated here.
        */      
        strWidth = 0;
        x+=widthRendered;
        widthRendered = 0;
        item = item->next;
    }
    /*Destination canvas rectangle updated.*/
    *dirtyWidth = x-x_orignal;/*width rendered*/
    *dirtyHeight = canvas->currentFont->metrics.ascent+canvas->currentFont->metrics.descent;
    if( TYPE_BM_FONT == getFontType(canvas->currentFont->nativeFont) || TYPE_DOUBLE_BYTE_BM_FONT == getFontType(canvas->currentFont->nativeFont))
    {
        *underlinePosition = y - canvas->originY + ((canvas->currentFont->metrics.ascent * GRAPHICS_FONT_ASCENT_PERCENTAGE_WRT_BITMAP_FONT_LINES)/100) + canvas->underline.position  + (canvas->currentFont->fontFormatProperties.pointSize/GRAPHICS_UNDERLINE_POINTSIZE_OFFSET);
    }
    else
    {
        *underlinePosition = y - canvas->originY + canvas->currentFont->metrics.ascent + canvas->underline.position  + (canvas->currentFont->fontFormatProperties.pointSize/GRAPHICS_UNDERLINE_POINTSIZE_OFFSET);
    }
    DBG((CVR_MJR, MOD_FON, "renderText: dirtyWidth=%d  dirtyHeight=%d underlinePosition=%d ret=%d",*dirtyWidth,*dirtyHeight,*underlinePosition,ret));
    return ret;

}

int32_t renderTextInFitwidth(DavinciCanvas *canvas,TextItem *itemlist, uint16_t *suffix,int32_t x, int32_t y,int32_t fit_width,int32_t strWidth,int32_t *dirtyWidth,int32_t *dirtyHeight,int32_t *underlinePosition)
{
    renderGlyphFp renderGlyphFn = NULL;
    int32_t str_width = USE_GLYPH_WIDTH;
    int32_t fit_status = FIT_OVERFLOWS_RENDERING_TEXT;
    int32_t suffix_width = 0;
    int32_t rem_str_chars = 0;
    int32_t overlap = 0;
    TextItem *item =NULL;
    int32_t ret =ERR_DAVINCI_OK;
    TextItem suffixItem = {0};
    GlyphInfo suffixGlyphinfo[3] ={{0}};
    int32_t widthRendered=0;
    int32_t xOriginal =x;
    
    suffixItem.itemLen = getSuffixLength(suffix);
    suffixItem.string = suffix;
    suffixItem.script = HB_SCRIPT_LATIN;
    suffixItem.startIndex = 0;
    suffixItem.glyphIndexData.glyphInfo = suffixGlyphinfo;
    suffixItem.next = NULL;

    if((canvas == NULL) || (itemlist == NULL) || (dirtyWidth == NULL) || (dirtyHeight ==  NULL) || (underlinePosition == NULL) || (suffixItem.itemLen > 3))
    {
        ret = ERR_DAVINCI_BADPARAM;
        DBG((CVR_ERR, MOD_FON, " renderTextInFitwidth: input params are not valid"));
        if((suffixItem.itemLen > 3))
        {
            /* TO DO: if project requires suffix length more than 3 , we have to make changes to accomade it.*/
            DBG((CVR_ERR, MOD_FON, " renderTextInFitwidth: suffix length is more than 3"));
        }
        return ret;
    }

     switch(canvas->driver->pfGetPixelFormat())
    {
        case DAVINCI_PIXEL_FORMAT_ARGB32_PACKED:
        case DAVINCI_PIXEL_FORMAT_ARGB32_PACKED_PREMULT:
            renderGlyphFn = renderGlyph;
            break;
        case DAVINCI_PIXEL_FORMAT_ARGB1555_PACKED:
            renderGlyphFn = renderGlyphARGB1555;
            break;
        case DAVINCI_PIXEL_FORMAT_ABGR4444_PACKED:
        case DAVINCI_PIXEL_FORMAT_ARGB4444_PACKED:
            renderGlyphFn = renderGlyphAxxx4444;
            break;
#ifdef GRAPHICS_OSD_PIXEL_FORMAT_RGBA4444                             
        case DAVINCI_PIXEL_FORMAT_RGBA4444_PACKED:
            renderGlyphFn = renderGlyphXXXA4444;
            break;
#endif                            
        default:
            renderGlyphFn = renderGlyph;
            break;
    }

    /* Get string width */
    if ((canvas->textMode & TEXTMODE_OPAQUE) == TEXTMODE_OPAQUE)
    {
        str_width = strWidth;
        DBG((CVR_FRQ, MOD_FON, "str_width %d fit_width %d", str_width, fit_width));
        if(str_width <= fit_width)
        {
            fit_status = FIT_RENDERING_TEXT_UNCONDITIONALLY;
        }
        else
        {
            str_width = fit_width ;
            fit_status = FIT_OVERFLOWS_RENDERING_TEXT ;
        }
    }

    /* Calculate suffix width. TODO: Don't do it again and again, unless font/pointsize is changed */
    if(suffix != NULL) 
    {
        /* Calculate the suffix width */
        ret = calculateStringWidth(canvas->currentFont,&suffixItem,canvas->textColor,canvas->textBackColor, &suffix_width);
        if(ret != ERR_DAVINCI_OK)
        {
           DBG((CVR_ERR, MOD_FON, "renderTextInFitwidth: calculate string metrics fro suffix is failed ret=%d",ret));
           return ret;
        }
        DBG((CVR_FRQ, MOD_FON, "suffix_width %d",suffix_width));
        if(suffix_width > fit_width)
        {
            int32_t tempWidth = 0,index = 0;
            /*find how many dots fits in to the fitwidth*/
            while(tempWidth <= fit_width)
            {
                tempWidth+= suffixItem.glyphIndexData.glyphInfo[index].xAdvance;
                suffixItem.glyphIndexData.glyphCount = index;
                index++;

            }
            
        }
    }
    item = itemlist;

    /*loop till itemes are null or till suffix is rendered*/
    while (item != NULL && fit_status != FIT_OVERFLOWS_RENDERING_SUFFIX)
    {
		if(isFilteringRequired(item->script))
		{
			ret = renderTextFitwidthWithSmoothFilter(canvas,item, x, y, strWidth,fit_width,suffix_width,renderGlyphFn,&suffixItem,&fit_status,&widthRendered);                
		}
		else
		{
			ret = renderTextFitwidthNormal(canvas,item, x, y, strWidth,fit_width,suffix_width,renderGlyphFn,&suffixItem,&fit_status,&widthRendered);   
		}

        /*  To optimize text-background filling, the str_width for
        the whole text is passed above, and is required to be
        done only once, and hence 'str_width' is invalidated here.
        */      
        strWidth = 0;
        x+=widthRendered;
        fit_width-=widthRendered;
		widthRendered = 0;
        item = item->next;
    }
    if( TYPE_BM_FONT == getFontType(canvas->currentFont->nativeFont) || TYPE_DOUBLE_BYTE_BM_FONT == getFontType(canvas->currentFont->nativeFont))
    {
        *underlinePosition = y - canvas->originY + ((canvas->currentFont->metrics.ascent * GRAPHICS_FONT_ASCENT_PERCENTAGE_WRT_BITMAP_FONT_LINES)/100) + canvas->underline.position  + (canvas->currentFont->fontFormatProperties.pointSize/GRAPHICS_UNDERLINE_POINTSIZE_OFFSET);
    }
    else
    {
        *underlinePosition = y - canvas->originY + canvas->currentFont->metrics.ascent + canvas->underline.position + (canvas->currentFont->fontFormatProperties.pointSize/GRAPHICS_UNDERLINE_POINTSIZE_OFFSET);
    }
    /*width rendered*/
    *dirtyWidth = x- xOriginal;
    *dirtyHeight = canvas->currentFont->metrics.ascent+canvas->currentFont->metrics.descent;
    if(suffix != NULL)
    {
        releaseglyphs(&suffixItem);
    }
     /*No need to free up the suffix glyph info since it is a local variable*/
    DBG((CVR_MJR, MOD_FON, "renderTextFitwidth: dirtyWidth=%d  dirtyHeight=%d underlinePosition=%d ret=%d",*dirtyWidth,*dirtyHeight,*underlinePosition,ret));
    return ret;
}
 
 static int32_t calculateStringMetrices(DavinciFont *font,TextItem *itemlist,uint32_t textColor, uint32_t textBackColor, int32_t *resultWidth, int32_t *resultHeight)
 {
    int32_t index =0;
    TextItem *item =NULL;
    GlyphInfo *glyphInfo = NULL;
    int32_t ret = ERR_DAVINCI_OK;
    Glyph *glyph = NULL;
    int32_t xadv = 0;
    int32_t dirtyAscnt =0,dirtyDescent = 0;
    int32_t glyphCount = 0;
    int32_t glyphMaxAscent=0,glyphMaxDescent=0,fitwidth=0,strWidth=0;
    
    if((font == NULL) || (itemlist == NULL) || (resultWidth == NULL) || (resultHeight ==  NULL))
    {
        ret = ERR_DAVINCI_BADPARAM;
        DBG((CVR_ERR, MOD_FON, " calculateStringMetrices: input params are not valid"));
        return ret;
    }
    item = itemlist;
        /*loop till itemes are null */
    while (item != NULL)
    {                      
        /*get the glyph info for each item*/
        ret = getGlyphIndexes(font,item);
        if(ret != ERR_DAVINCI_OK)
        {
            DBG((CVR_ERR, MOD_FON, "getGlyphIndexes: get glyphindexes is failed ret=%d",ret));
            return ret;
        }
        ret = generateGlyphBitmap(font,textColor,textBackColor,item,&glyphMaxAscent,&glyphMaxDescent);
        if(ret != ERR_DAVINCI_OK)
        {
            DBG((CVR_ERR, MOD_FON, "generateGlyphBitmap: get glyphindexes is failed ret=%d",ret));
            return ret;
        }
        strWidth+=item->itemWidth;
        if(item->next == NULL && isFilteringRequired(item->script))
        {
            strWidth+=EXTRA_SPACE_TO_AVOID_MATRA_CUT;
        }
        item = item->next;
    }
     glyphMaxAscent = __MAX(glyphMaxAscent,font->metrics.ascent);
     glyphMaxDescent = __MAX(glyphMaxDescent,font->metrics.descent);
     resultWidth[0] = strWidth;
     resultHeight[0] = glyphMaxAscent + glyphMaxDescent;
     DBG((CVR_MJR, MOD_FON, "calculateStringMetrices:width=%d height=%d",resultWidth[0],resultHeight[0]));
     return ret;
 }

 static int32_t calculateStringWidth(DavinciFont *font,TextItem *itemlist, uint32_t textColor, uint32_t textBackColor,int32_t *resultWidth)
 {
    int32_t index =0;
    TextItem *item =NULL;
    GlyphInfo *glyphInfo = NULL;
    int32_t ret = ERR_DAVINCI_OK;
    int32_t glyphCount = 0;
    int32_t fitwidth = 0,strWidth=0, maxAscent = 0, maxDescent = 0;
 
    if((font == NULL) || (itemlist == NULL) || (resultWidth == NULL))
    {
        ret = ERR_DAVINCI_BADPARAM;
        DBG((CVR_ERR, MOD_FON, " calculateStringWidth: input params are not valid"));
        return ret;
    }
    item = itemlist;
     /*loop till itemes are null and glyph count is null*/
     while (item != NULL)
     {
        index = 0;
        /*get the glyph info for new item*/
        ret = getGlyphIndexes(font,item);
        if(ret != ERR_DAVINCI_OK)
        {
            DBG((CVR_ERR, MOD_FON, "calculateStringWidth: get glyphindexes is failed ret=%d",ret));
            return ret;
        }

        if( (item->script == HB_SCRIPT_LATIN) || (item->script == HB_SCRIPT_HAN))
        {
            ret = generateGlyphBitmap(font,textColor, textBackColor,item,&maxAscent, &maxDescent);
        }
        else
        {
            glyphInfo = item->glyphIndexData.glyphInfo;
            glyphCount = item->glyphIndexData.glyphCount;
            index = 0;
            item->itemWidth = 0;
            while(glyphCount !=0)
            {
                /* border width is no considered in getGlyphIndexes. So add it here to get the actual String width with border.*/
                if(BORDER == font->fontFormatProperties.edgeEffect.type)
                {
                    DBG((CVR_ERR, MOD_FON, "calculateStringWidth: xAdvance without border = %d", glyphInfo[index].xAdvance));
                    glyphInfo[index].xAdvance +=  (font->fontFormatProperties.edgeEffect.boarderThickness_x * 2) + 1;
                    DBG((CVR_ERR, MOD_FON, "calculateStringWidth: xAdvance with border = %d", glyphInfo[index].xAdvance));
                }

                item->itemWidth +=  glyphInfo[index].xAdvance;
                index++;
                glyphCount--;
            }
        }
        strWidth+=item->itemWidth;
        if(item->next == NULL && isFilteringRequired(item->script))
        {
            strWidth+=EXTRA_SPACE_TO_AVOID_MATRA_CUT;
        }

        item = item->next;
     }
     resultWidth[0] =  strWidth;

     DBG((CVR_MJR, MOD_FON, "calculateStringWidth:width=%d ",resultWidth[0]));
     return ret;
 }
  /* check for 0x000A and 0x000D character. if it is present, render the string till 0x000A and 0x000d character*/
  /*if 0x00a0 character present,replace with the space character.*/
static int32_t ignoreControlCharacters(uint16_t *string)
{
    int32_t index=0,ret = ERR_DAVINCI_OK;

    if (string == NULL )
    {
        ret = ERR_DAVINCI_BADPARAM;
        DBG((CVR_ERR, MOD_FON, "ignoreControlCharacters: string is null ret=%d",ret));
        return ret;
    }
    if (string != NULL && string[0] == 0)
    {
        ret = ERR_DAVINCI_OK;
        DBG((CVR_MJR, MOD_FON, "ignoreControlCharacters: nothing to draw ret=%d",ret));
        return ret;
    }
    while(string[index] != 0)
    {
        if(IS_CONTROL_CODE(string[index]))
        {
            DBG((CVR_MJR, MOD_FON, "ignoreControlCharacters: string has control characters string[index]=%x",string[index]));
            string[index] = 0x0000;
            break;
        }
        else if(IS_IGNORABLE_CONTROL_CODE(string[index]))
        {
            string[index] = 0x0020;
        } 
        index++;
    }

     DBG((CVR_MJR, MOD_FON, "ignoreControlCharacters: ret=%d",ret));
     return ret;

}


/**
 * It renders the given input string on to the canvas
 * 
 *@param   string      input string
 * @param   x      positionx on the canvas
 *                          
 * @param   y       positiony on the canvas
 * @param   dirtyWidth    dirty width which is rendered on the canvas
 * @param   dirtyHeight    dirty height which is rendered on the canvas
 *@param    underlinePosition    out positiony on canvas to draw underline
 * @return  an err code.
 *
 * 
 */

int32_t Schima_DrawText(DavinciCanvas *canvas,uint16_t *string, int32_t x, int32_t y,int32_t *dirtyWidth,int32_t *dirtyHeight,int32_t *underlinePosition)
{
    int32_t rc = ERR_DAVINCI_OK;
    TextItem *outlist = NULL;
    int32_t glyphMaxAscent=0, glyphMaxDescent=0;
    int32_t tempFontAscent=0,tempFontDescent = 0,strWidth=0;
    uint32_t fitwidth = canvas->driverData->width - x +  (3 *  canvas->currentFont->fontFormatProperties.pointSize);
    /*preprocess the string*/
    rc = ignoreControlCharacters(string);
    if(rc != ERR_DAVINCI_OK)
    {
        DBG((CVR_ERR, MOD_FON, "Schima_DrawText: ignore control characters is failed"));
        return rc;
    }
    /*create a item list based on the script.*/
    rc = itemizeString(string ,&outlist);
    if(rc != ERR_DAVINCI_OK)
    {
        DBG((CVR_ERR, MOD_FON, "Schima_DrawText: string itemization is failed"));
        return rc;
    }
    rc = generateGlyphInfo(canvas,fitwidth,outlist,&glyphMaxAscent,&glyphMaxDescent,&strWidth);
    if(rc != ERR_DAVINCI_OK)
    {
        releaseglyphs(outlist);
        DBG((CVR_ERR, MOD_FON, "Schima_DrawText: generateGlyphInfo is failed"));
        return rc;
    }
    /*update the current font metrics with the max glyph ascent .
        This max ascent will be act as a baseline for other characters in the string while rendering.
        restore the current font metrics with the actual values.
        */
    tempFontAscent=canvas->currentFont->metrics.ascent;
    tempFontDescent = canvas->currentFont->metrics.descent;
    canvas->currentFont->metrics.ascent = __MAX(canvas->currentFont->metrics.ascent,glyphMaxAscent);
    canvas->currentFont->metrics.descent = __MAX(canvas->currentFont->metrics.descent,glyphMaxDescent);

    /*render the text using glyph indexes */
    rc = renderText(canvas,outlist,x,y,strWidth,dirtyWidth,dirtyHeight,underlinePosition);
    /*updating the current font metrics to original values*/
     canvas->currentFont->metrics.ascent=tempFontAscent;
     canvas->currentFont->metrics.descent=tempFontDescent;
     /*No need to free the item list, since it is from scratch but we have to free the glyph memory*/
    releaseglyphs(outlist);
    DBG((CVR_MJR, MOD_FON, "Schima_DrawText: ret = %d",rc));
    return rc;
}

/**
 * It renders the given input string till fitwidth on  the canvas 
 * 
 *@param   string      input string
 * @param   x      positionx on the canvas
 *                          
 * @param   y       positiony on the canvas
 * @param   dirtyWidth    dirty width which is rendered on the canvas
 * @param   dirtyHeight    dirty height which is rendered on the canvas
 *@param    underlinePosition    out positiony on canvas to draw underline
   @param fit_width   width on canvas.
 * @return  an err code.
 *
 * 
 */

int32_t Schima_DrawTextFitwidth(DavinciCanvas *canvas,uint16_t *string,uint16_t *suffix, int32_t x, int32_t y,int32_t fit_width,int32_t *dirtyWidth,int32_t *dirtyHeight,int32_t *underlinePosition)
{
    int32_t rc = ERR_DAVINCI_OK;
    TextItem *outlist = NULL;
    int32_t glyphMaxAscent=0, glyphMaxDescent=0;
    int32_t tempFontAscent=0,tempFontDescent = 0,strWidth=0;
    /*preprocess the string*/
    rc = ignoreControlCharacters(string);
    if(rc != ERR_DAVINCI_OK)
    {
        DBG((CVR_ERR, MOD_FON, "Schima_DrawTextFitwidth: ignore control characters is failed"));
        return rc;
    }
    /*create a item list based on the script.*/
    rc = itemizeString(string ,&outlist);
    if(rc != ERR_DAVINCI_OK)
    {
        DBG((CVR_ERR, MOD_FON, "Schima_DrawTextFitwidth: string itemization is failed"));
        return rc;
    }
    rc = generateGlyphInfo(canvas,fit_width,outlist,&glyphMaxAscent,&glyphMaxDescent,&strWidth);
    if(rc != ERR_DAVINCI_OK)
    {
        releaseglyphs(outlist);
        DBG((CVR_ERR, MOD_FON, "Schima_DrawTextFitwidth: generateGlyphInfo is failed"));
        return rc;
    }
    /*update the current font metrics with the max glyph ascent .
        This max ascent will be act as a baseline for other characters in the string while rendering.
        restore the current font metrics with the actual values.
        */
    tempFontAscent=canvas->currentFont->metrics.ascent;
    tempFontDescent = canvas->currentFont->metrics.descent;
    canvas->currentFont->metrics.ascent = __MAX(canvas->currentFont->metrics.ascent,glyphMaxAscent);
    canvas->currentFont->metrics.descent = __MAX(canvas->currentFont->metrics.descent,glyphMaxDescent);
    /*render the text using glyph indexes */
    rc = renderTextInFitwidth(canvas,outlist,suffix,x,y,fit_width,strWidth,dirtyWidth,dirtyHeight,underlinePosition);
    /*updating the current font metrics to original values*/
     canvas->currentFont->metrics.ascent=tempFontAscent;
     canvas->currentFont->metrics.descent=tempFontDescent;

     /*No need to free the item list, since it is from scratch but we have to free the glyph memory*/
    releaseglyphs(outlist);
    DBG((CVR_MJR, MOD_FON, "Schima_DrawTextFitwidth: ret = %d",rc));
    return rc;
}
/**
 * calculates the string metrices
 * 
 *@param   string      input string
 * @param  resultWidth      out string width
 *                          
 * @param   resultHeight      out string height
 * 
 * @return  an err code.
 *
 * 
 */

int32_t Schima_GetStringMetrics(DavinciFont *font,uint16_t *string,uint32_t textColor,uint32_t textBackColor,int32_t *resultWidth,int32_t *resultHeight)
{
    int32_t rc = ERR_DAVINCI_OK;
    TextItem *outlist = NULL;
    /*preprocess the string*/
    rc = ignoreControlCharacters(string);
    if(rc != ERR_DAVINCI_OK)
    {
        DBG((CVR_ERR, MOD_FON, "Schima_GetStringMetrics: ignore control characters is failed"));
        return rc;
    }
    /*create a item list based on the script.*/
    rc = itemizeString(string ,&outlist);
    if(rc != ERR_DAVINCI_OK)
    {
        DBG((CVR_ERR, MOD_FON, "Schima_GetStringMetrics: string itemization is failed"));
        return rc;
    }
    /*claculate the string metrics using glyph indexes */
    rc = calculateStringMetrices(font,outlist,textColor,textBackColor,resultWidth,resultHeight);
     /*No need to free the item list, since it is from scratch but we have to free the glyph memory*/
    releaseglyphs(outlist);
    DBG((CVR_MJR, MOD_FON, "Schima_GetStringMetrics: ret = %d",rc));
    return rc;
}

/**
 * calculates the string width
 * 
 *@param   string      input string
 * @param  resultWidth      out string width
 *                          
 *  
 * @return  an err code.
 *
 * 
 */

int32_t Schima_GetStringWidth(DavinciFont *font,uint16_t *string ,int32_t *resultWidth)
{
    int32_t rc = ERR_DAVINCI_OK,i=0;
    TextItem *outlist = NULL;
    uint32_t textColor = 0, textBackColor = 0;
  
    /*preprocess the string*/
    rc = ignoreControlCharacters(string);
    if(rc != ERR_DAVINCI_OK)
    {
        DBG((CVR_ERR, MOD_FON, "Schima_GetStringWidth: ignore control characters is failed"));
        return rc;
    }
    /*create a item list based on the script.*/
    rc = itemizeString(string ,&outlist);
    if(rc != ERR_DAVINCI_OK)
    {
        DBG((CVR_ERR, MOD_FON, "Schima_GetStringWidth: string itemization is failed"));
        return rc;
    }
    
    /*claculate the string metrics using glyph indexes */
    rc = calculateStringWidth(font,outlist,textColor,textBackColor,resultWidth);
     /*No need to free the item list, since it is from scratch but we have to free the glyph memory*/
    releaseglyphs(outlist);
    DBG((CVR_MJR, MOD_FON, "Schima_GetStringWidth: ret = %d",rc));
    return rc;
}

static int32_t getGlyphIndexes(DavinciFont *font,TextItem *item)
{
    int32_t ret = ERR_DAVINCI_OK;
    
    if(font == NULL || item == NULL)
    {
        ret = ERR_DAVINCI_BADPARAM;
        DBG((CVR_ERR, MOD_FON, " getGlyphIndexes: input params are not valid"));
        return ret; 
    }
    ret = daVinciFM_GetGlyphIndexesForItem(font->nativeFont,(TextItemTag)item,font->fontFormatProperties.pointSize);
    DBG((CVR_FRQ, MOD_FON, "getGlyphIndexes: fontid=%d pointsize=%d glyphcount=%d",item->glyphIndexData.fontId,font->fontFormatProperties.pointSize,item->glyphIndexData.glyphCount));
    DBG((CVR_MJR, MOD_FON, "getGlyphIndexes: ret = %d",ret));
    return ret;
}

static int32_t generateGlyphBitmap(DavinciFont *font,uint32_t textColor, uint32_t textBackColor,TextItem *item,int32_t *glyphMaxAscent,int32_t *glyphMaxDescent)
{
    GlyphInfo *glyphInfo = NULL;
    int32_t index =0;
    Glyph *glyph = NULL;
    int32_t xadv = 0;
    int32_t ret = ERR_DAVINCI_OK,itemWidth = 0;;
    
    if(item == NULL || font == NULL || glyphMaxAscent== NULL || glyphMaxDescent == NULL)
    {
        DBG((CVR_ERR, MOD_FON,"generateGlyphBitmap:invalid inputparams"));
        return ERR_DAVINCI_BADPARAM;
    }

    glyphInfo = item->glyphIndexData.glyphInfo;
    font->fontFormatProperties.fontId = item->glyphIndexData.fontId;
    
   if(glyphInfo != NULL)
   {
       for(;index < item->glyphIndexData.glyphCount ;index++)
       {
           ret = daVinciFM_getGlyph(font->nativeFont,
                       glyphInfo[index].glyphIndex,
                       &(font->fontFormatProperties),
                       textColor,
                       textBackColor,
                       &glyph, glyphInfo[index+1].glyphIndex, &xadv);
            if (ret != ERR_DAVINCI_OK)
            {
                ret = daVinciFM_getGlyph(font->nativeFont,
                      QUESTION_MARK,
                      &(font->fontFormatProperties),
                      textColor,
                      textBackColor,
                      &glyph, glyphInfo[index+1].glyphIndex, &xadv );

            }

            if(ret != ERR_DAVINCI_OK)
            {
                glyphInfo[index].glyph = NULL;
                continue;
            }

            if((item->script == HB_SCRIPT_LATIN) || (item->script == HB_SCRIPT_HAN))
            {
                /*These values are updated in shape item in case of non latin scripts*/
                glyphInfo[index].xAdvance = xadv;
                glyphInfo[index].yAdvance = 0;
                glyphInfo[index].xLeading = 0;
                glyphInfo[index].yLeading = 0;
            }
            else
            {
                /* for border, take the values generated by daVinciFM_getGlyph() */
                if(BORDER == font->fontFormatProperties.edgeEffect.type)
                {
                    glyphInfo[index].xAdvance = xadv;
                }
            }

            *glyphMaxAscent = __MAX(glyph->yAscent,*glyphMaxAscent);
            *glyphMaxDescent = __MAX(glyph->yDescent,*glyphMaxDescent);
            glyphInfo[index].glyph = glyph;
           itemWidth += glyphInfo[index].xAdvance;
           DBG((CVR_FRQ, MOD_FON, "generateGlyphBitmap: glyph index = %d xadvance=%d ",glyphInfo[index].glyphIndex,glyphInfo[index].xAdvance));
       }
       item->itemWidth = itemWidth;
         DBG((CVR_MJR, MOD_FON, "generateGlyphBitmap:  fontid=%d script = %d",font->fontFormatProperties.fontId,item->script));
   }
       return ret;
}

static int32_t generateGlyphInfo(DavinciCanvas *canvas,int32_t fit_width,TextItem *itemlist,int32_t *glyphMaxAscent,int32_t *glyphMaxDescent,int32_t *strWidth)
{
    TextItem *item =NULL;
    int32_t ret = ERR_DAVINCI_OK;
    item = itemlist;
    /*loop till itemes are null */
    while (item != NULL)
    {                      
        /*get the glyph info for each item*/
        ret = getGlyphIndexes(canvas->currentFont,item);
        if(ret != ERR_DAVINCI_OK)
        {
            DBG((CVR_ERR, MOD_FON, "generateGlyphInfo: get glyphindexes is failed ret=%d",ret));
            return ret;
        }
        ret = generateGlyphBitmap(canvas->currentFont,canvas->textColor,canvas->textBackColor,item,glyphMaxAscent,glyphMaxDescent);
        if(ret != ERR_DAVINCI_OK)
        {
            DBG((CVR_ERR, MOD_FON, "generateGlyphInfo: get glyphindexes is failed ret=%d",ret));
            return ret;
        }
		*strWidth+=item->itemWidth;
        item = item->next;
        if(fit_width <= *strWidth )
        {
            /*generating glyph info for next item also even though fitwidth is not sufficient*/
                item = NULL;
        }            
    }
    return ret;
}

static void releaseglyphs(TextItem *itemlist)
{
    TextItem *item =NULL;
    int32_t ret = ERR_DAVINCI_OK,index = 0,glyphCount=0;
    GlyphInfo *glyphInfo = NULL;
    Glyph *glyph = NULL;
    
    item = itemlist;

    while(item != NULL)
    {
        glyphInfo = item->glyphIndexData.glyphInfo;
        glyphCount = item->glyphIndexData.glyphCount;

        index = 0;
        while(glyphCount != 0)
        {
            glyph = glyphInfo[index].glyph;
            daVinciFM_releaseGlyph(glyph);
            index++;
            glyphCount --;
        }
        item = item->next;
    }
}

static void *getPtrFromScratch(uint8_t* basePtr,int32_t consumedSize, int32_t requestedSize, int32_t totalSize)
{
    if(consumedSize+requestedSize <= totalSize)
    {
        return (void *)(basePtr+consumedSize);
    }
    else
    {
        return NULL;
    }
}

 static int32_t getSuffixLength(uint16_t *suffix)
 {
    int32_t suffixLen = 0;
    while(suffix[suffixLen] != NULL)
    {
        suffixLen++;
    }
    return suffixLen;

 }

static void  generateItemBitmap(int32_t x,int32_t y,Glyph *glyph,int32_t itemWidth,uint8_t *scratch)
{
    int32_t w=0,h=0,clipX=0,finalwidth=glyph->pixelWidth;
    uint8_t* bitmap = glyph->bitmapData;
    if(x < 0)
    {
        clipX = -x;
    }
    /*some times xadv is lesser than width.in such cases rendering should be done till xadv*/
    if(finalwidth+x > itemWidth)
    {
        finalwidth = itemWidth-x;
    }
	scratch+=y*itemWidth;
    for(h=0;h<glyph->pixelHeight; h++)
    {
        for(w=clipX;w<finalwidth; w++)
        {
            if(bitmap[w])
            {
                if(scratch[x+w] <  bitmap[w])
                    scratch[x+w] = bitmap[w];
            }
        }
        bitmap+=glyph->bytesPerScanline;
        scratch+=itemWidth;
    }
}
static int32_t prepareGlyphstructForItem(int8_t *scratch,int32_t width,int32_t ascent,int32_t descent,Glyph *ItemGlyph)
{
    if(scratch == NULL || ItemGlyph == NULL)
    {
        return ERR_DAVINCI_BADPARAM;
    }

    ItemGlyph->character           =    0;
    ItemGlyph->encoding            =    GLYPH_WEIGHT_8;
    ItemGlyph->style               =    0;
    ItemGlyph->pointSize           =    0;
    ItemGlyph->pixelWidth = width;
    ItemGlyph->pixelHeight = ascent+descent;
    ItemGlyph->bytesPerScanline = width;
    ItemGlyph->yLeading = 0;
    ItemGlyph->yAscent = ascent;
    ItemGlyph->yDescent = descent;
    ItemGlyph->yTrailing = 0;
    ItemGlyph->xLeading = 0;
    ItemGlyph->xAdvance = width;
    ItemGlyph->bitmapData = (uint8_t*)scratch;
    return ERR_DAVINCI_OK;

}

void Schima_AllocScracthBuffer(uint32_t scratchSize)
{
    schimaScratchSize = scratchSize;

    schimaScratchHeap = daVinciHEAP_allocate(scratchSize+8, DAVINCI_HEAP_USER_SCRATCH);

       /* Aligning memory to 8Bytes boundary */
    if((int)schimaScratchHeap%8)
    {
        int32_t align_offset = (8-(int)schimaScratchHeap%8);
        schimaScratchHeap = (UBYTE *)schimaScratchHeap + align_offset;
    }
#ifdef SCHIMA_ENABLE_CACHE_SHAPE_ITEM
    Schima_InitShapeCacheList();
#endif
}

void Schima_ScratchDestroy(void)
{
    daVinciHEAP_free(schimaScratchHeap);
    schimaScratchHeap = NULL;

}

static void Schima_GetScratchMemPtr(void **pbuffer, int *psize)
{
    if (pbuffer != NULL)
        pbuffer[0] = schimaScratchHeap;
    if (psize != NULL)
        psize[0] = schimaScratchSize;
}
static int32_t renderTextNormal(DavinciCanvas *canvas,TextItem *item, int32_t x, int32_t y,int32_t strWidth, renderGlyphFp renderGlyphFn,int32_t *widthRendered)    
{
    GlyphInfo *glyphInfo = NULL;
    int32_t index=0,ret = ERR_DAVINCI_OK;
    int32_t str_width = strWidth;
    Glyph *glyph = NULL;
    int32_t overlap = 0;
    int32_t glyphCount=0;
    uint8_t enableCache = 1;
                  
    index = 0;
    glyphInfo = item->glyphIndexData.glyphInfo;
    glyphCount = item->glyphIndexData.glyphCount;
    while(glyphCount != 0)
    {
        glyph = glyphInfo[index].glyph;

        if(glyph == NULL)
        {
            index++;
            glyphCount --;
            continue;
        }
        glyph->textColor = canvas->textColor;
        glyph->textBackColor = canvas->textBackColor;

        if(canvas->currentFont->fontFormatProperties.edgeEffect.type != BORDER)
        {

            findCachedBitmapGlyph(canvas->currentFont->nativeFont, glyphInfo[index].glyphIndex, canvas->currentFont->fontFormatProperties.pointSize,  canvas->currentFont->fontFormatProperties.style,
                                         canvas->textColor, canvas->textBackColor, &(glyph->rendered_bitmap),glyph->fontId);
        }
        else
        {
            glyph->rendered_bitmap = NULL;
            enableCache = 0;//Don't cache if there is border
        }

        ret = renderGlyphFn(canvas, x+(glyphInfo[index].xLeading), y+(glyphInfo[index].yLeading), glyph, overlap, str_width, enableCache);

        /*  To optimize text-background filling, the str_width for
        the whole text is passed above, and is required to be
        done only once, and hence 'str_width' is invalidated here.
        */
        str_width = 0;

        x += glyphInfo[index].xAdvance;
        *widthRendered += glyphInfo[index].xAdvance;
        index++;
        glyphCount --;
        overlap = __MAX(glyph->xAdvance, glyph->xLeading + glyph->pixelWidth) - glyphInfo[index].xAdvance;

        if (ret != ERR_DAVINCI_OK)
        {
            DBG((CVR_ERR, MOD_FON, "renderTextwithoutTempBuffer: renderglyph  is failed ret=%d",ret));
            break;
        }
    }
    return ret;

}
static int32_t renderTextWithSmoothFilter(DavinciCanvas *canvas,TextItem *item, int32_t x, int32_t y,int32_t strWidth, renderGlyphFp renderGlyphFn,int32_t *widthRendered)    
{
    GlyphInfo *glyphInfo = NULL;
    int32_t index=0,ret = ERR_DAVINCI_OK;
    int32_t str_width = USE_GLYPH_WIDTH;
    Glyph *glyph = NULL;
    int32_t overlap = 0;
    int32_t glyphCount=0;
    Glyph ItemGlyph = {0};
    int32_t tempx=0,tempy=0,totalSize=0;
    uint8_t* scratch = NULL;
    int32_t clearArea = 0;
    int32_t extraWidth = 0;

    if((canvas == NULL) || (item == NULL || widthRendered == NULL))
    {
        ret = ERR_DAVINCI_BADPARAM;
        DBG((CVR_ERR, MOD_FON, " renderTextwithTempBuffer: input params are not valid"));
        return ret;
    }
    daVinciHEAP_getScratchSpace((void **)&scratch, &totalSize);
    if(scratch == NULL) 
    {
        return ERR_DAVINCI_NOMEM;
    }
    /*for some matras advance width is lesser than width*/
    if(item->next == NULL)
    {
        extraWidth = EXTRA_SPACE_TO_AVOID_MATRA_CUT;
    }
    /* Get string width */
    if ((canvas->textMode & TEXTMODE_OPAQUE) == TEXTMODE_OPAQUE)
    {
        str_width = strWidth;
        DBG((CVR_FRQ, MOD_FON, "str_width %d ", str_width));
    }                    
    index = 0;
    glyphInfo = item->glyphIndexData.glyphInfo;
    glyphCount = item->glyphIndexData.glyphCount;
    clearArea = (item->itemWidth+extraWidth)*(canvas->currentFont->metrics.ascent+canvas->currentFont->metrics.descent);
    memset(scratch, 0, clearArea);
    while(glyphCount != 0)
    {
        glyph = glyphInfo[index].glyph;

        if(glyph == NULL)
        {
            index++;
            glyphCount --;
            continue;
        }
        glyph->textColor = canvas->textColor;
        glyph->textBackColor = canvas->textBackColor;

       
        tempy =(canvas->currentFont->metrics.ascent - glyph->yAscent)+(glyphInfo[index].yLeading)-glyph->yLeading;
        generateItemBitmap((tempx +glyphInfo[index].xLeading+glyph->xLeading),tempy,glyph,item->itemWidth+extraWidth,scratch);
        tempx += glyphInfo[index].xAdvance;
        index++;
        glyphCount --;

        if (ret != ERR_DAVINCI_OK)
        {
            DBG((CVR_ERR, MOD_FON, "renderText: renderglyph  is failed ret=%d",ret));
            break;
        }
    }
    prepareGlyphstructForItem(scratch,tempx+extraWidth,canvas->currentFont->metrics.ascent,canvas->currentFont->metrics.descent,&ItemGlyph);
    ret = renderGlyphFn(canvas, x, y, &ItemGlyph, overlap, str_width, 0);
    *widthRendered = tempx+extraWidth;
    return ret;
}

static int32_t renderTextFitwidthWithSmoothFilter(DavinciCanvas *canvas,TextItem *item, int32_t x, int32_t y,int32_t strWidth, int32_t fit_width,int32_t suffix_width,renderGlyphFp renderGlyphFn,TextItem *suffixItem, int32_t *fit_status,int32_t *widthRendered)    
{
    int32_t index=0;
    Glyph *glyph = NULL;
    int32_t xadv = 0;
    int32_t string_width = 0;
    int32_t rem_str_chars = 0;
    int32_t overlap = 0;
    GlyphInfo *glyphInfo = NULL;
    int32_t ret =ERR_DAVINCI_OK;
    int32_t tempIndex = 0;
    int32_t glyphCount=0;
    Glyph ItemGlyph = {0};
    int32_t tempx=0,tempy=0,totalSize=0;
    uint8_t* scratch = NULL;
    int32_t extraWidth = 0;
    int32_t clearArea = 0;
   
    glyphInfo = item->glyphIndexData.glyphInfo;
    glyphCount = item->glyphIndexData.glyphCount;
    daVinciHEAP_getScratchSpace((void **)&scratch, &totalSize);
    if(scratch == NULL) {
        return ERR_DAVINCI_NOMEM;
    }
    /*for some matras advance width is lesser than width*/
    if(item->itemWidth <= fit_width && item->next == NULL)
    {
        extraWidth = EXTRA_SPACE_TO_AVOID_MATRA_CUT;
    }
    clearArea = (item->itemWidth+extraWidth)*(canvas->currentFont->metrics.ascent+canvas->currentFont->metrics.descent);
    memset(scratch, 0, clearArea);
    
    while(glyphCount != 0)
    {      
        glyph = glyphInfo[index].glyph;
        if(glyph == NULL)
        {
            index++;
            glyphCount--;
            continue;
        }

        /* See if we need to start rendering suffix */
        if(*fit_status == FIT_OVERFLOWS_RENDERING_TEXT && fit_width-glyphInfo[index].xAdvance-*widthRendered  < suffix_width)
        {

            /* check whether the remaining string fits or not
            Don't show text if more than 4 chars are left                            */
            rem_str_chars = glyphCount;

            /* Suffix width represents the width of 3 dots(.)
            hence max of two charaters can fit
            Hence if more than two charaters are there directly render suffix
            if only two charaters left check wheter they can fit else
            render suffix it self */
            if( (item->next == NULL && rem_str_chars < 5) || (item->next != NULL && rem_str_chars < 2))
            {
                /*To loop through the remaining characters*/
                tempIndex = index;

                /* Check whether the remaining charater can be fit
                    fit_width - width_rendered represents the available
                    width for rendering
                    */
                    if(item->next != NULL && rem_str_chars < 2)
                    {
                        string_width+=item->next->itemWidth;
                    }
                while(rem_str_chars !=0 )
                {
                    string_width +=glyphInfo[tempIndex].xAdvance;
                    tempIndex++;
                    rem_str_chars --;
                }

                if (string_width <= (fit_width - *widthRendered ))
                {
                    /* Whole string fits, so render the rest of the string unconditionally  */
                    *fit_status = FIT_RENDERING_TEXT_UNCONDITIONALLY;
                    continue;
                    /* Go and draw the rest of the string */
                }
                else
                {
                    prepareGlyphstructForItem(scratch,item->itemWidth+extraWidth,canvas->currentFont->metrics.ascent,canvas->currentFont->metrics.descent,&ItemGlyph);
                    ret = renderGlyph(canvas, x, y, &ItemGlyph, overlap, strWidth, 0);
                    x += tempx;
                    tempx = 0;
                    /* string will not fit, so start rendering suffix NOW  */
                    *fit_status = FIT_OVERFLOWS_RENDERING_SUFFIX;
                    index =0;
                    item = suffixItem;
                    memset(scratch, 0, clearArea);
                    glyphInfo = item->glyphIndexData.glyphInfo;
                    glyphCount = item->glyphIndexData.glyphCount;
                    canvas->currentFont->fontFormatProperties.fontId = item->glyphIndexData.fontId;
                    continue; /* with suffix */
                }
            }
            else
            {
                prepareGlyphstructForItem(scratch,item->itemWidth+extraWidth,canvas->currentFont->metrics.ascent,canvas->currentFont->metrics.descent,&ItemGlyph);
                ret = renderGlyph(canvas, x, y, &ItemGlyph, overlap, strWidth, 0);
                x += tempx;
                tempx = 0;
                /* string will not fit, so start rendering suffix NOW  */
                *fit_status = FIT_OVERFLOWS_RENDERING_SUFFIX;
                index =0;
                item = suffixItem;
                memset(scratch, 0, clearArea);
                glyphInfo = item->glyphIndexData.glyphInfo;
                glyphCount = item->glyphIndexData.glyphCount;
                canvas->currentFont->fontFormatProperties.fontId = item->glyphIndexData.fontId;
                continue; /* with suffix */
            }

        }
        glyph->textColor = canvas->textColor;
        glyph->textBackColor = canvas->textBackColor;

        tempy =(canvas->currentFont->metrics.ascent - glyph->yAscent)+(glyphInfo[index].yLeading)-glyph->yLeading;
        generateItemBitmap( tempx +(glyphInfo[index].xLeading)+glyph->xLeading,tempy,glyph,item->itemWidth+extraWidth,scratch);
        tempx += glyphInfo[index].xAdvance;
		*widthRendered = tempx;
        overlap = __MAX(glyph->xAdvance, glyph->xLeading + glyph->pixelWidth) - glyphInfo[index].xAdvance;;
        index++;
        glyphCount--;
        /* Give up, if any error occurs */
        if (ret != ERR_DAVINCI_OK)
        {
            DBG((CVR_ERR, MOD_FON, "renderTextInFitwidth: renderglyph  is failed ret=%d",ret));
            break;
        }

    }

    prepareGlyphstructForItem(scratch,tempx+extraWidth,canvas->currentFont->metrics.ascent,canvas->currentFont->metrics.descent,&ItemGlyph);
    ret = renderGlyph(canvas, x, y, &ItemGlyph, overlap, strWidth, 0);
    *widthRendered+=extraWidth;
    return ret;
}

static int32_t renderTextFitwidthNormal(DavinciCanvas *canvas,TextItem *item, int32_t x, int32_t y,int32_t strWidth, int32_t fit_width,int32_t suffix_width,renderGlyphFp renderGlyphFn,TextItem *suffixItem,int32_t *fit_status,int32_t *widthRendered)    
{
    int32_t index=0;
    Glyph *glyph = NULL;
    int32_t string_width = 0;
    int32_t rem_str_chars = 0;
    int32_t overlap = 0;
    int32_t tempX= 0,tempY=0;
    GlyphInfo *glyphInfo = NULL;
    int32_t ret =ERR_DAVINCI_OK;
    int32_t tempIndex = 0;
    int32_t glyphCount=0;

     
    glyphInfo = item->glyphIndexData.glyphInfo;
    glyphCount = item->glyphIndexData.glyphCount;
    while(glyphCount != 0)
    {      
        glyph = glyphInfo[index].glyph;
        if(glyph == NULL)
        {
            index++;
            glyphCount--;
            continue;
        }

        /* See if we need to start rendering suffix */
        if(*fit_status == FIT_OVERFLOWS_RENDERING_TEXT && fit_width-glyphInfo[index].xAdvance-*widthRendered  < suffix_width)
        {

            /* check whether the remaining string fits or not
            Don't show text if more than 4 chars are left                            */
            rem_str_chars = glyphCount;

            /* Suffix width represents the width of 3 dots(.)
            hence max of two charaters can fit
            Hence if more than two charaters are there directly render suffix
            if only two charaters left check wheter they can fit else
            render suffix it self */
            if( (item->next == NULL && rem_str_chars < 5) || (item->next != NULL && rem_str_chars < 2))
            {
                /*To loop through the remaining characters*/
                tempIndex = index;

                /* Check whether the remaining charater can be fit
                        fit_width - width_rendered represents the available
                        width for rendering
                        */
                if(item->next != NULL && rem_str_chars < 2)
                {
                    string_width+=item->next->itemWidth;
                }
                while(rem_str_chars !=0 )
                {
                    string_width +=glyphInfo[tempIndex].xAdvance;
                    tempIndex++;
                    rem_str_chars --;
                }

                if (string_width <= (fit_width - *widthRendered ))
                {
                    /* Whole string fits, so render the rest of the string unconditionally  */
                    *fit_status = FIT_RENDERING_TEXT_UNCONDITIONALLY;
                    continue;
                    /* Go and draw the rest of the string */
                }
                else
                {
                /* string will not fit, so start rendering suffix NOW  */
                    *fit_status = FIT_OVERFLOWS_RENDERING_SUFFIX;
                    index =0;
                    item = suffixItem;
                    glyphInfo = item->glyphIndexData.glyphInfo;
                    glyphCount = item->glyphIndexData.glyphCount;
                    canvas->currentFont->fontFormatProperties.fontId = item->glyphIndexData.fontId;
                    continue; /* with suffix */
                }
            }
            else
            {
                /* string will not fit, so start rendering suffix NOW  */
                *fit_status = FIT_OVERFLOWS_RENDERING_SUFFIX;
                index =0;
                item = suffixItem;
                glyphInfo = item->glyphIndexData.glyphInfo;
                glyphCount = item->glyphIndexData.glyphCount;
                canvas->currentFont->fontFormatProperties.fontId = item->glyphIndexData.fontId;
                continue; /* with suffix */
            }

        }
        glyph->textColor = canvas->textColor;
        glyph->textBackColor = canvas->textBackColor;
        tempX= x+(glyphInfo[index].xLeading);
        tempY= y+(glyphInfo[index].yLeading);
        findCachedBitmapGlyph(canvas->currentFont->nativeFont, glyphInfo[index].glyphIndex, canvas->currentFont->fontFormatProperties.pointSize,  canvas->currentFont->fontFormatProperties.style,
                            canvas->textColor, canvas->textBackColor, &(glyph->rendered_bitmap),glyph->fontId);
        ret = renderGlyph(canvas, x, y, glyph, overlap, strWidth, 1);

        x += glyphInfo[index].xAdvance;
        *widthRendered += glyphInfo[index].xAdvance;
        overlap = __MAX(glyph->xAdvance, glyph->xLeading + glyph->pixelWidth) - glyphInfo[index].xAdvance;
        index++;
        glyphCount--;
        /* Give up, if any error occurs */
        if (ret != ERR_DAVINCI_OK)
        {
            DBG((CVR_ERR, MOD_FON, "renderTextFitwidthWithOutTempBuffer: renderglyph  is failed ret=%d",ret));
            break;
        }

    }
    return ret;
}

