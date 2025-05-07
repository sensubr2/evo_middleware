#include <string.h>
#include <ucos.h>
#include "apitype.h"
#include "xtvtypes.h"
#include "api_cmm.h"
#include "apigui.h"
#include "davinciapi.h"
#include "api_dvci.h"

static void test1_SDHorizontalDownscaling(void);
static void test3_SDHorizontalUpScaling(void);
static void test4_SDVerticalUpScaling(void);
static void test5_BlitterScalingThreshhold(void);
static void test6_resetToDefaultSDOutput(void);
static void test2_SDVerticalDownscaling(void);



int executeSDScalingTestCases(int test)
{
    
    switch(test)
    {
        case 1:
        {   
            printf("\n\n\n ************ TEST CASE %d ************ ",test);
            test1_SDHorizontalDownscaling(); 
            break;
        }
        
        case 2:
        {
            printf("\n\n\n ************ TEST CASE %d ************ ",test);
            test2_SDVerticalDownscaling();
            break;
        }
        
        case 3:
        {
            printf("\n\n\n ************ TEST CASE %d ************ ",test);
            test3_SDHorizontalUpScaling();
            break;
        }
        
        case 4:
        {
            printf("\n\n\n ************ TEST CASE %d ************ ",test);
            test4_SDVerticalUpScaling();
            break;
        }        
        
        case 5:
        {
            printf("\n\n\n ************ TEST CASE %d ************ ",test);        
            test5_BlitterScalingThreshhold();
            break;
        }

        case 6:
        {
            printf("\n\n\n ************ TEST CASE %d ************ ",test);        
            test6_resetToDefaultSDOutput();
            break;
        }
        
        default:
            break;

    }
    return 0;
}

static void test1_SDHorizontalDownscaling(void)
{
    int y = 0;
    static int x = 0;
    int height = 576;
    int width = 0;

    printf(" TEST CASE:: test1_SDHorizontalDownscaling \n");
    test6_resetToDefaultSDOutput();
    for( width = 720; width >= 0 ; width = (width - (x*2)))
    {   
        printf("\n INPUT TO APIDavinci_SetSDOutputArea [XYWH] [%d %d %d %d] \n",x, y, width, height);
        int status = APIDavinci_SetSDOutputArea(x, y, width, height);
        if(status != ERR_DAVINCI_BADPARAM)
        {
            x =  x + 10;
        } 
        else
        {
            printf("test1_SDHorizontalDownscaling failed for [XYWH] [%d %d %d %d]\n",x, y, width, height);
            break;
        }
        OSTimeDly(50);
    }
}

static void test2_SDVerticalDownscaling(void)
{
    int x = 0;
    static int y = 0;
    static int width = 720;
    int height = 0;

    printf(" TEST CASE:: test2_SDVerticalDownscaling \n");
    test6_resetToDefaultSDOutput();
    for(height = 576; height >= 0 ; height = (height - (y*2)))
    {
        printf("\n INPUT TO APIDavinci_SetSDOutputArea [XYWH] [%d %d %d %d] \n",x, y, width, height);    
        int status = APIDavinci_SetSDOutputArea(x, y, width, height);
        if(status != ERR_DAVINCI_BADPARAM)
        {
            y =  y + 10;
        } 
        else
        {
            printf("test2_SDVerticalDownscaling failed for [XYWH] [%d %d %d %d]\n",x, y, width, height);
            break;
        }
        OSTimeDly(50);
    }    

}


static void test3_SDHorizontalUpScaling(void)
{
    static int x = 100;
    int y = 100;
    int height = 200;
    int width = 0;

    printf(" TEST CASE:: test3_SDHorizontalUpScaling \n");

    printf("\n INPUT TO APIDavinci_SetSDOutputArea [XYWH] [%d %d %d %d] \n",100, 100, 300, 200);
    APIDavinci_SetSDOutputArea(100, 100, 300, 300);
    
    for( width = 300; width <= 576 ; width = width + 50)
    {
        printf("\n INPUT TO APIDavinci_SetSDOutputArea [XYWH] [%d %d %d %d] \n",x, y, width, height);
        int status = APIDavinci_SetSDOutputArea(x, y, width, height);
        if(status != ERR_DAVINCI_BADPARAM)
        {
           // x =  x + 10;
        } 
        else
        {
            printf("test3_SDHorizontalUpScaling failed for [XYWH] [%d %d %d %d] \n",x, y, width, height);
            break;
        }
        OSTimeDly(50);
    }



}

static void test4_SDVerticalUpScaling(void)
{
    static int y = 100;
    static int width = 500;
    int height = 0;
    int x = 100;
    
    APIDavinci_SetSDOutputArea(100, 100, 500, 300);
    
    printf(" TEST CASE:: test4_SDVerticalUpScaling \n");
    for(height = 300; height <= 576 ; height = (height + 50))
    {
        printf("\n INPUT TO APIDavinci_SetSDOutputArea [XYWH] [%d %d %d %d] \n",x, y, width, height);
        int status = APIDavinci_SetSDOutputArea(x, y, width, height );
        if(status != ERR_DAVINCI_BADPARAM)
        {
           // y =  y + 10;
        } 
        else
        {
            printf("test4_SDVerticalUpScaling failed for [XYWH] [%d %d %d %d] \n",x, y, width, height);
            break;
        }
        OSTimeDly(50);
    }
}


static void test5_BlitterScalingThreshhold(void)
{
    static int width = 10;
    int height = 10;

    printf(" TEST CASE:: test5_BlitterScalingThreshhold \n");

    printf("\n INPUT TO APIDavinci_SetSDOutputArea [XYWH] [%d %d %d %d] \n",0, 0, width, height);
    int status = APIDavinci_SetSDOutputArea(0, 0, width, height);
    if(status == ERR_DAVINCI_BADPARAM)
    {
         printf("test5_BlitterScalingThreshhold passed \n");    
    }    
}

static void test6_resetToDefaultSDOutput(void)
{
    printf(" TEST CASE:: test6_resetToDefaultSDOutput \n");
    printf("\n INPUT TO APIDavinci_SetSDOutputArea [XYWH] [%d %d %d %d] \n",0, 0, 720, 576);
    APIDavinci_SetSDOutputArea(0, 0, 720, 576);
}
