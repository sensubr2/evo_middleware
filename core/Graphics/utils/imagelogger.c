/*****************************************************************************
*  Copyright (c) 1995 - 2004  : NDS Limited
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this code and related documentation is vested in
*  NDS Limited and may not be used except in accordance with the terms
*  of the licence that you have entered into with NDS Limited. Use of
*  this material without an express licence from NDS Limited shall be
*  an infringement of copyright and any other intellectual property
*  rights that may be incorporated with this material.
******************************************************************************
*
*  Project Name        :    
*  Task/Module Name    :    
*  File Name           :  imagelogger.c
*  Author              :     Ruchi Gupta
*  Creation Date       :   
*
*  Description         :    
*                      :
*
******************************************************************************/
#include "stdio.h"
#include <stdlib.h>
#include <string.h>

#ifndef WIN32
#include <sys/time.h>
#include <sys/stat.h>
#endif /*WIN32*/

#include "type.h"
#if API>=40
#include "xtvtypes.h"
#endif
#include "apitype.h"
#include "hditype.h"

#include "apigui.h"
#include "apigfx.h"
#include "davinciapi.h"
#include "davinciconfig.h"
#include "davinciheap.h"
#include "davinciapi_type.h"
#include "davincidebug.h"

#include "cdi.h"
#include "imagelogger.h"
#include "dal_init.h"


#ifdef CDI_IMPLEMENTATION
#include <surface.h>
#include "blitter_hw_int.h"
#include "cdi_init.h"
#endif /*CDI_IMPLEMENTATION*/


# define BF_TYPE 0x4D42             /* "MB" */
# define BYTES_PER_PIXEL 4
# define BITMAP_HEADER 54


/* The BITMAPFILEHEADER structure contains information about the type, size, and layout of a 
 * device-independent bitmap (DIB) file. */
typedef struct                       
{
    int16_t    bfType;           /* Specifies the type of file. This member must be BM.*/
    uint32_t   bfSize;           /* Size of file in bytes */
    int16_t    bfReserved1;      /* Reserved */
    int16_t    bfReserved2;      /* Reserved */
    uint32_t   bfOffBits;        /* offset from the BITMAPFILEHEADER structure to the actual bitmap data in the fileOffset to bitmap data */
} BITMAPFILEHEADER;


/* A BITMAPINFO  structure immediately follows the BITMAPFILEHEADER structure in the DIB file.*/
typedef struct 
{
    uint32_t   biSize;           /* number of bytes required by the BITMAPINFOHEADER structure */
    int32_t    biWidth;          /* Width of image in pixels */
    int32_t    biHeight;         /* Height of image in pixels*/
    int16_t    biPlanes;         /* Number of color planes */
    int16_t    biBitCount;       /* Number of bits per pixel */
    uint32_t   biCompression;    /* Type of compression to use */
    uint32_t   biSizeImage;      /* the size of the image in bytes.It is valid to set this member to zero if the bitmap is in the BI_RGB formatSize of image data */
    int32_t    biXPelsPerMeter;  /* the horizontal resolution, in pixels per meter */
    int32_t    biYPelsPerMeter;  /* the vertical resolution, in pixels per meter */
    uint32_t   biClrUsed;        /* Specifies the number of color indexes in the color table actually used by the bitmap */
    uint32_t   biClrImportant;   /* Number of important colors */
} BITMAPINFOHEADER;


/*
 * Constants for the biCompression field...
 */

#  define BI_RGB       0         /* No compression - straight BGR data */
#  define BI_RLE8      1         /* 8-bit run-length compression */
#  define BI_RLE4      2         /* 4-bit run-length compression */
#  define BI_BITFIELDS 3         /* RGB bitmap with RGB masks */


uint8_t gbIsLittleEndian = FALSE; 

static int32_t SetBitmapInfoHeader(BITMAPFILEHEADER * bitmapFileHeader, BITMAPINFOHEADER *bitmapInfoHeader, int32_t width, int32_t height, int32_t bitNumber);  
static void DAL_getBackBufferDim(int16_t *width, int16_t *height);
static void createDirectoryIfNotExist(uint8_t *filePath);
static void NDSX_mkdir(uint8_t* dirName);
static void IsLittleEndian(void);
static void ShortSwapA(int16_t *X);
static void LongSwapA(unsigned int *X);

int32_t ImageLogger_CaptureImageFromBackBuffer(uint8_t *filename, int16_t x, int16_t y, int16_t width, int16_t height)
{
    int32_t rc = ERR_DAVINCI_OK;
    FILE             *filePtr = NULL;          
    BITMAPFILEHEADER bitmapFileHeader = {0}; 
    BITMAPINFOHEADER bitmapInfoHeader = {0}; 
    int16_t len = 0; 
    uint8_t *imageData = NULL;
    int16_t temp_y = 0;
    int16_t tempWidth = 0;
    int16_t tempHeight = 0;

    DBG((CVR_API, MOD_IMG, ">> ImageLogger_CaptureImageFromBackBuffer \n"));    
    DBG((CVR_MJR, MOD_IMG, ">> ImageLogger_CaptureImageFromBackBuffer x[%d] y[%d] w[%d] h[%d] \n\n", x, y, width, height));    

    if((NULL == filename))
    {
        DBG((CVR_ERR, MOD_IMG, "ImageLogger_CaptureImageFromBackBuffer:: INVALID PARAMS \n"));
        return ERR_DAVINCI_BADPARAM;
    }

    /*Check the platform endianess */
    IsLittleEndian(); 

    DBG((CVR_MJR, MOD_IMG, "ImageLogger_CaptureImageFromBackBuffer:: Creating file[%s] \n", filename));

    /*If directory is not preent then create it */
    createDirectoryIfNotExist(filename);

    /*Open the file */
    filePtr = fopen(filename, "wb+");
    if (NULL == filePtr)
    {
        DBG((CVR_ERR, MOD_IMG,"ImageLogger_CaptureImageFromBackBuffer:: File[%s] open failed for writing \n", filename));
        fclose(filePtr);
        return ERR_DAVINCI_FAILED;
    }

    if((width == 0) || (height == 0))
    {
        /*If width and height is 0 then get the dimension from the back buffer  n create the image of that with and height */
        DAL_getBackBufferDim(&tempWidth, &tempHeight);
    } 
    else
    {
        tempWidth  = width;
        tempHeight = height;   
    }

    /* Update the values for the header */
    if(SetBitmapInfoHeader(&bitmapFileHeader, &bitmapInfoHeader, tempWidth, tempHeight, 32) != ERR_DAVINCI_OK)                   
    {        
        DBG((CVR_ERR, MOD_IMG, "ImageLogger_CaptureImageFromBackBuffer:: SetBitmapInfoHeader failed \n"));  
        return ERR_DAVINCI_FAILED;
    }

    /* write the bitmap file header:: due the structure padding we are writing the header byte by byte */
    len = 2;  
    fwrite((uint8_t *)&bitmapFileHeader.bfType, len, 1, filePtr);  

    len=4;  
    fwrite((uint8_t *)&bitmapFileHeader.bfSize, len, 1, filePtr);  

    len=2;  
    fwrite((uint8_t *)&bitmapFileHeader.bfReserved1, len, 1, filePtr);  

    len=2;  
    fwrite((uint8_t *)&bitmapFileHeader.bfReserved2, len, 1, filePtr);  

    len=4;  
    fwrite((uint8_t *)&bitmapFileHeader.bfOffBits, len, 1, filePtr);  

    /* write the bitmap info header */
    fwrite((uint8_t *)&bitmapInfoHeader, sizeof(BITMAPINFOHEADER), 1, filePtr);

    DBG((CVR_MJR, MOD_IMG, "ImageLogger_CaptureImageFromBackBuffer::bitmapInfoHeader.biSizeImage[%d] \n",bitmapInfoHeader.biSizeImage));

    OSTimeDly(3); // TODO: Handle it via refresh task
    cdi_refreshLock(0);
    
    /* write the data into the buffer */
    for(temp_y = 0; temp_y < tempHeight; temp_y++)
    {
       /*Get the adress for location for given (x,y)*/ 
       DAL_getBackBufferScanline(x, y+temp_y, &imageData);

      fwrite(imageData, tempWidth * BYTES_PER_PIXEL, 1, filePtr);
    }    

    cdi_refreshUnLock();
    
    /* close the bitmap file */
    fclose(filePtr);
    
    DBG((CVR_API, MOD_IMG,"<<ImageLogger_CaptureImageFromBackBuffer :: status[0x%x] \n",rc));
    return rc;
}


int32_t ImageLogger_CompareImage(uint8_t* fileName, int16_t x, int16_t y, int16_t width, int16_t height, int16_t tolerance, BOOLEAN* compareStatus)
{
    uint8_t *imageData = NULL;
    FILE *fp = NULL;
    int16_t temp_width = 0;
    int16_t temp_height = 0;
    int16_t temp_x = 0;
    int16_t temp_y = 0;
    int32_t dataLen = 0;
    uint8_t k = 0;
#if defined (WIN32) && defined (GRAPHICS_DEBUG)
    struct timeval t1 = {0};
    struct timeval t2 = {0};
    double elapsedTime = 0;;    
#endif
    DBG((CVR_API, MOD_IMG, ">> ImageLogger_CompareImage x[%d] y[%d] w[%d] h[%d] tolerance[%d] \n", x, y, width, height, tolerance));
    
    if((NULL == fileName) || (compareStatus == NULL))
    {
        DBG((CVR_ERR, MOD_IMG,"ImageLogger_CompareImage:: INVALID PARAMS \n"));
        return ERR_DAVINCI_BADPARAM;
    }
    
    *compareStatus = FALSE;

    DBG((CVR_MJR, MOD_IMG, "ImageLogger_CompareImage:: Opening file[%s] \n", fileName));    

    fp = fopen(fileName, "rb");
    if(fp == NULL)
    {
        DBG((CVR_ERR, MOD_IMG, "ImageLogger_CompareImage:: could not open file %s\n", fileName));
        return ERR_DAVINCI_BADPARAM;
    }
    
    if((width == 0) || (height == 0))
    {
        /* Get the back buffer data */
        DAL_getBackBufferDim(&temp_width, &temp_height);
    } 
    else
    {
        temp_width  = width;
        temp_height = height;   
    }
    
    /* seek to end of file */
    fseek(fp, 0, SEEK_END); 

    /* get  file length of the file */
    dataLen = ftell(fp); 
    DBG((CVR_MJR, MOD_IMG, "ImageLogger_CompareImage:: dataLen %\n", dataLen));
    
    if((dataLen - BITMAP_HEADER) != (temp_width * temp_height * BYTES_PER_PIXEL))
    {
        DBG((CVR_MJR, MOD_IMG, "ImageLogger_CompareImage:: file data size doesnt match with current i/p res. fileDataSize[%u] BBSize[%u] \n",
                 dataLen - BITMAP_HEADER, (temp_width*temp_height*BYTES_PER_PIXEL)));
        
        *compareStatus = FALSE;
        fclose(fp);
        return ERR_DAVINCI_FAILED;
    }

    DBG((CVR_MJR, MOD_IMG,"ImageLogger_CompareImage:: fileDataSize[%u] BBSize[%u] \n",(dataLen - BITMAP_HEADER),(temp_width * temp_height * BYTES_PER_PIXEL)));

    /* Skip the header */
    fseek(fp, 0, SEEK_SET);
    fseek(fp, BITMAP_HEADER, SEEK_SET);

    OSTimeDly(3); // TODO: Handle it via refresh task
    cdi_refreshLock(0);

#if defined (WIN32) && defined (GRAPHICS_DEBUG)    
        /* start timer */
    gettimeofday(&t1, NULL);
#endif
        
    for(temp_y=0; temp_y<temp_height; temp_y++)
    {
        temp_x = 0;
        DAL_getBackBufferScanline((temp_x+x), (temp_y+y), &imageData);    

        for(temp_x=0; temp_x < (temp_width * BYTES_PER_PIXEL); temp_x++)
        {
            int read_bytes = fread(&k, 1, 1, fp);
            if(read_bytes != 0)
            {
                if(k != imageData[temp_x])
                {
                    DBG((CVR_ERR, MOD_IMG,"imagelogger_CompareImage :: failed \n"));
                    *compareStatus = FALSE;
                    fclose(fp);
                    cdi_refreshUnLock();
                    return ERR_DAVINCI_OK;
                }
            }
            else
            {
                DBG((CVR_ERR, MOD_IMG,"imagelogger_CompareImage :: read failed \n"));
            }
        }
    }

    cdi_refreshUnLock();
#if defined (WIN32) && defined (GRAPHICS_DEBUG) 
    /* stop timer */
    gettimeofday(&t2, NULL);        

    /* compute and print the elapsed time in millisec */
    elapsedTime = (t2.tv_sec - t1.tv_sec) * 1000.0;    // sec to ms
    elapsedTime += (t2.tv_usec - t1.tv_usec) / 1000.0; // us to ms
    DBG((CVR_MJR, MOD_IMG," elapsedTime %lf ms.\n", elapsedTime));
#endif    

    *compareStatus = TRUE;
    fclose(fp);
    DBG((CVR_API, MOD_IMG, "<< imagelogger_CompareImage :: SUCCESS status[0x%x] \n",*compareStatus));
    return ERR_DAVINCI_OK;      
}

static void LongSwapA(unsigned int *X)   
{  
    if(!gbIsLittleEndian)  
    *X =(((*X & 0x000000FF) << 24) + ((*X & 0x0000FF00) << 8) + ((*X & 0x00FF0000) >> 8) + ((*X & 0xFF000000) >> 24) );  
}  
  
static void ShortSwapA(int16_t *X)   
{  
    if(!gbIsLittleEndian)  
    *X = (((*X & 0x00FF) << 8) + ((*X & 0xFF00) >> 8));  
}  
  
/* check the endianess  of the current platform  */
static void IsLittleEndian(void)  
{  
    uint8_t x[2];  
    *(int16_t *)x=0xff00;  
    gbIsLittleEndian = (x[0]==0);  
} 

static int32_t SetBitmapInfoHeader(BITMAPFILEHEADER * bitmapFileHeader, BITMAPINFOHEADER *bitmapInfoHeader, int32_t width, int32_t height, int32_t bitNumber)  
{  
    int32_t rc = ERR_DAVINCI_OK;
    int32_t m_dwDibSize = 0;  
    int32_t m_Width = 0;  
    int32_t m_Height = 0;  
    int32_t nBitNumber = 0;  

    DBG((CVR_API, MOD_IMG, "SetBitmapInfoHeader:: W[%d] H[%d]\n", width, height));
    
    if((NULL == bitmapFileHeader) || (bitmapInfoHeader == NULL))
    {
        DBG((CVR_ERR, MOD_IMG, "SetBitmapInfoHeader:: INVALID PARAMS \n"));   
        return ERR_DAVINCI_BADPARAM;
    }
    
    m_Width  = width;
    m_Height = height;

    m_dwDibSize = m_Width*m_Height * BYTES_PER_PIXEL;

    nBitNumber = bitNumber; 
      
    /* BITMAPFILEHEADER  */
    bitmapFileHeader->bfType = 0x4D42;  //'MB'
    bitmapFileHeader->bfSize = 14 + sizeof(BITMAPINFOHEADER)+ m_dwDibSize;  
    bitmapFileHeader->bfOffBits = 14 + sizeof(BITMAPINFOHEADER);/* No pallete here */  

    if(nBitNumber==8)  
    {
        bitmapFileHeader->bfOffBits+=256*BYTES_PER_PIXEL;   
    }
    else if(nBitNumber == 1)   
    {
        bitmapFileHeader->bfOffBits+=2*BYTES_PER_PIXEL;   
    }

    /* Swap bits  */
    ShortSwapA(&bitmapFileHeader->bfType);  
    LongSwapA(&bitmapFileHeader->bfSize);  
    LongSwapA(&bitmapFileHeader->bfOffBits);  
      
    bitmapFileHeader->bfReserved1 = 0;  
    bitmapFileHeader->bfReserved2 = 0;  
      
    /* BITMAPINFOHEADER  */
    bitmapInfoHeader->biSize = 40;  
    bitmapInfoHeader->biPlanes = 1;  
    bitmapInfoHeader->biWidth = m_Width;  
    bitmapInfoHeader->biHeight = -1*m_Height;  
    bitmapInfoHeader->biBitCount = nBitNumber;  
    bitmapInfoHeader->biCompression = BI_RGB;  
    bitmapInfoHeader->biSizeImage = m_dwDibSize;  
    bitmapInfoHeader->biXPelsPerMeter = 0;  
    bitmapInfoHeader->biYPelsPerMeter = 0;  
    bitmapInfoHeader->biClrUsed = 0;  
    bitmapInfoHeader->biClrImportant = 0;  

    /* SWAP  */
    LongSwapA(&bitmapInfoHeader->biSize);  
    LongSwapA(&bitmapInfoHeader->biWidth);  
    LongSwapA(&bitmapInfoHeader->biHeight);  
    ShortSwapA(&bitmapInfoHeader->biPlanes);  
    LongSwapA(&bitmapInfoHeader->biSizeImage);  
    ShortSwapA(&bitmapInfoHeader->biBitCount);  

    return rc;
}  

static void NDSX_mkdir(uint8_t* dirName)
{
    uint8_t buf[1024] = {0};
#ifdef WIN32
    int32_t loopCnt = 0;

    while(1)
    {
        if(dirName[loopCnt] == '\0' || loopCnt > 1023)
        {
            break;
        }
        if(dirName[loopCnt] == '/')
        {
            dirName[loopCnt] = '\\';
        }
        loopCnt++;
    }
#endif /*WIN32*/
    sprintf(&buf[0], "mkdir -p %s", dirName);
    system(buf);
}

static void createDirectoryIfNotExist(uint8_t *filePath)
{
    uint8_t dir [1024];
    int16_t loopCnt = strlen(filePath);

#ifndef WIN32
    struct stat sb = {0};
#endif /*WIN32*/
    DBG((CVR_API, MOD_IMG, "createDirectoryIfNotExist :: %s %d\n", filePath, strlen(filePath)));

    strncpy(dir, filePath, strlen(filePath));

    while(dir[loopCnt] !=  '/')
    {
        loopCnt--;
        if(loopCnt == 0)
        {
            DBG((CVR_MJR, MOD_IMG,"createDirectoryIfNotExist :: No need to create a directory\n"));
            return;
        }
    }
    dir[loopCnt] = '\0';

    DBG((CVR_MJR, MOD_IMG,"createDirectoryIfNotExist :: %s %d \n",dir,loopCnt));
#ifndef WIN32
    if (stat(dir, &sb) == 0 && S_ISDIR(sb.st_mode))
    {
        DBG((CVR_MJR, MOD_IMG,"Directory is already available \n"));
    }
    else
#endif /*WIN32*/
    {
        DBG((CVR_MJR, MOD_IMG,"Directory(%s) is not available so creating \n",dir));
        /*Create dir */
        NDSX_mkdir(dir);
    }
}


static void DAL_getBackBufferDim(int16_t *width, int16_t *height)
{
    if((width != NULL) && (height != NULL))
    {
         *width = osdresolution_getInputScreenWidth();
         *height = osdresolution_getInputScreenHeight();
         DBG((CVR_MJR, MOD_IMG, "DAL_getBackBufferDim:: W[%d] H[%d]\n", *width, *height));
    }
    else
    {
        DBG((CVR_ERR, MOD_IMG, "DAL_getBackBufferDim:: NULL POINTER \n"));
    }
}

#ifdef CDI_IMPLEMENTATION
void DAL_getBackBufferScanline(int16_t x, int16_t y ,uint8_t **imageData)
{
    BlitterBufferEx *dstPtrBuff = NULL;    
    dstPtrBuff = init_getPointerToBackbuffEx();
    if((NULL != dstPtrBuff) && (NULL != imageData))
    {
        *imageData = dstPtrBuff->buffer.bitmap.data + ((dstPtrBuff->buffer.bitmap.numBytesPerLine * y) + (x * BYTES_PER_PIXEL));
        DBG((CVR_FRQ, MOD_IMG,"DAL_getBackBufferScanline()dstPtrBuff->buffer.bitmap.numBytesPerLine[%d] (x,y)(%u ,%u) imageData[0x%x] \n", dstPtrBuff->buffer.bitmap.numBytesPerLine, 
                                            x, y, *imageData));
    }
    
    return;         
}
#endif


