/*############################################################
  This file includes all the function required to support 
  Virtual screen feature 
#############################################################*/  

#include <stddef.h>
#include <string.h>
#include "type.h"
#include "davinciapi.h"
#include "davinciconfig.h"
#include "davinci2d.h"
#include "davinciheap.h"
#include "davinciglob.h"
#include "cdi.h"
#include "vosd.h"
extern void SetOsdDirtyBit (void);


DynamicVirtualScreen virtualOnScreen = {NULL,0,0,0,0,FALSE};
DynamicVirtualScreen virtualOffScreen = {NULL,0,0,0,0,FALSE};

void OsdUpdate(DavinciRect dirtyRectUpdate)
{
   DavinciRect virtualScreenUpdate ;
   virtualScreenUpdate.x = virtualOnScreen.x + dirtyRectUpdate.x;
   virtualScreenUpdate.y = virtualOnScreen.y + dirtyRectUpdate.y;       
   virtualScreenUpdate.width = dirtyRectUpdate.width ;
   virtualScreenUpdate.height = dirtyRectUpdate.height;
   /* Update the On-screen dirty rect */
   CDI_Update_DirtyRect(virtualScreenUpdate);
   SetOsdDirtyBit ();
}

void* DynVirtualScreenLockMemHandle(DynamicVirtualScreen virtualScreen)
{    
    return (daVinciHEAP_lock(virtualScreen.memHandle));
}
void DynVirtualScreenUnlockMemHandle(DynamicVirtualScreen virtualScreen)
{
    daVinciHEAP_unlock(virtualScreen.memHandle);
}
uint32_t DynVirtualScreenDispaly(uint32_t display )
{
    DavinciRect dirtyRectUpdate ;

    dirtyRectUpdate.x = virtualOnScreen.x ;
    dirtyRectUpdate.y = virtualOnScreen.y ;
    dirtyRectUpdate.height = virtualOnScreen.screenHeight;
    dirtyRectUpdate.width = virtualOnScreen.screenWidth;

    cdi_refreshLock(0);
    if ( display == TRUE )
    {
        /* Display the entire Overlay area */
        virtualOnScreen.isVisible = TRUE ;
    }
    else 
    {
        /* Hide the entire overlay arae */
        virtualOnScreen.isVisible = FALSE ;
    }
    CDI_Update_DirtyRect(dirtyRectUpdate);
    SetOsdDirtyBit ();
    cdi_refreshUnLock();    
    return ERR_DAVINCI_OK ;
}


/* Acquire memory for Virtual On-Screen area and reset the memory 
   Update the co-ordinates of the Virtual On-Screen With respect to 720*576 
   This information will further be used for Blending with the On-Screen */   
int32_t DynVirtualOnScreenCreate(int32_t x, int32_t y, int32_t width, int32_t height)
{

    DAVINCI_MEM_HANDLE memHdle = NULL ;
    int32_t status = ERR_DAVINCI_BADPARAM;
    if ((virtualOnScreen.memHandle == NULL ) && (areCoordinatesWithinScreenBounds(x,y,width,height)== TRUE))
    {
        /* Virtual On-screen area is created , currently this is supporting only True-Color Format 
           If other modes needs to be supported then memory allocation should be made Format based*/
        memHdle = daVinciHEAP_allocateMoveableBlock(height*width*sizeof(uint32_t), DAVINCI_HEAP_USER_CANVAS_BITMAP);
        if (memHdle == INVALID_DAVINCI_MEM_HANDLE)
        {
            DBG((CVR_ERR, MOD_DV3,  "  No sufficient  memory for Virtual On canvas Create \n " ));
            status = ERR_DAVINCI_NOMEM;
        }
        else
        {
            cdi_refreshLock(0);
            virtualOnScreen.memHandle = memHdle ;
            virtualOnScreen.x = x ;
            virtualOnScreen.y = y ;
            virtualOnScreen.screenHeight = height ;
            virtualOnScreen.screenWidth = width ;       
            cdi_refreshUnLock();
			status = ERR_DAVINCI_OK ;
        }
   }
   return status ;
}

/* Acquire memory for Virtual Off-Screen area and reset the memory 
   Update the co-ordinates of the Virtual Off-Screen With respect to 720*576  */
int32_t DynVirtualOffScreenCreate(int32_t x, int32_t y, int32_t width, int32_t height)
{

    DAVINCI_MEM_HANDLE memHdle = NULL ;
    int32_t status = ERR_DAVINCI_BADPARAM ;   
    if ((virtualOffScreen.memHandle == NULL ) && (areCoordinatesWithinScreenBounds(x,y,width,height)== TRUE))
    {
        /* Virtual Off-screen area is created */
        memHdle = daVinciHEAP_allocateMoveableBlock(height*width*sizeof(uint32_t), DAVINCI_HEAP_USER_CANVAS_BITMAP);
        if (memHdle == INVALID_DAVINCI_MEM_HANDLE)
        {
            DBG((CVR_ERR, MOD_DV3,  "  No sufficient  memory for Virtual On canvas Create \n " ));
            status = ERR_DAVINCI_NOMEM;
        }
        else
        {
            virtualOffScreen.memHandle = memHdle ;
            virtualOffScreen.x = x ;
            virtualOffScreen.y = y ;
            virtualOffScreen.screenHeight = height ;
            virtualOffScreen.screenWidth = width ;
            virtualOffScreen.isVisible = TRUE;  
			status = ERR_DAVINCI_OK ;
        }
    }
    return status ;
}

int32_t DynVirtualOnScreenDestroy(void)
{
    DavinciRect virtualScreenUpdate = {0};
	int32_t rc = ERR_DAVINCI_BADPARAM ;
    if ( virtualOnScreen.memHandle )
	{
    cdi_refreshLock(0);
    /* Update the dirty rectangle so that Virtual area is repainted only with OSD */
    virtualScreenUpdate.x = 0;
    virtualScreenUpdate.y = 0;       
    virtualScreenUpdate.width = virtualOnScreen.screenWidth ;
    virtualScreenUpdate.height = virtualOnScreen.screenHeight;
    OsdUpdate(virtualScreenUpdate);
    daVinciHEAP_releaseMoveableBlock(virtualOnScreen.memHandle);
    virtualOnScreen.memHandle = NULL;
    virtualOnScreen.x = 0 ;
    virtualOnScreen.y = 0 ;
    virtualOnScreen.screenHeight = 0 ;
    virtualOnScreen.screenWidth = 0 ;
    virtualOnScreen.isVisible = FALSE ;
    cdi_refreshUnLock();
		rc = ERR_DAVINCI_OK ;
	}
	return rc ;
}
int32_t DynVirtualOffScreenDestroy(void)
{
	int32_t rc = ERR_DAVINCI_BADPARAM ;
    if(virtualOffScreen.memHandle)
{
    daVinciHEAP_releaseMoveableBlock(virtualOffScreen.memHandle);
    virtualOffScreen.memHandle = NULL ;
    virtualOffScreen.x = 0 ;
    virtualOffScreen.y = 0 ;
    virtualOffScreen.screenHeight = 0 ;
    virtualOffScreen.screenWidth = 0 ;
    virtualOffScreen.isVisible = FALSE ;             
		rc = ERR_DAVINCI_OK ;
    }
	return rc ;
}

/************************************************************************************************************************************
 *                                                                                                                                  *
 *  Function Name : dynVirtualRePosition                                                                                         *
 *                                                                                                                                  *
 *  Description   : Function repositions virtual on canvas/area to a new poition within the screen 
                    bounds
 *
 *                  
 *                                                                                                                                  *
 *  Parameters    :                                                                                                                 *
 *                  area_tag --> Pointer to OVerlay Area                                                       *
 *                  x--> new x co-oedinate 
                    y-->  new y co-ordinate
                    
 *  Returns       : Returns appropriate Davinci Error Codes                                                                          *
 *                                                                                                                                  *
 ************************************************************************************************************************************/

int32_t dynVirtualRePosition (USHORT x, USHORT y)
{
    USHORT returnStatus = ERR_DAVINCI_BADPARAM ;
    DavinciRect dirtyRectUpdate = {0};
    
    cdi_refreshLock(0);
    /* Check weather co-ordinates are within the screen bounds */
    returnStatus = areCoordinatesWithinScreenBounds(x, y,virtualOnScreen.screenWidth , virtualOnScreen.screenHeight);
    if ( returnStatus == TRUE )
    {
        /* Check weather Virtual screen is visible or hidden */
        if (virtualOnScreen.isVisible == TRUE)
        { 
            /* Virtual screen is visible , clear the virtual area at old coordinate ( repaint the 
            OSD at old co-ordinate )
               and Blend the virtual area at the new co-ordinates*/         
            dirtyRectUpdate.x = virtualOnScreen.x ;
            dirtyRectUpdate.y = virtualOnScreen.y ;
            dirtyRectUpdate.height = virtualOnScreen.screenHeight;
            dirtyRectUpdate.width = virtualOnScreen.screenWidth;
            CDI_Update_DirtyRect(dirtyRectUpdate);
            virtualOnScreen.x = x ;
            virtualOnScreen.y = y ;
            dirtyRectUpdate.x = virtualOnScreen.x ;
            dirtyRectUpdate.y = virtualOnScreen.y ; 
            CDI_Update_DirtyRect(dirtyRectUpdate);
            SetOsdDirtyBit ();
            
        }
        else 
        {
            /* Virtual screen is not visible , hence update the new co-ordinates 
               when screen is made visible it will belnd with new co-ordinates */
            virtualOnScreen.x = x ;
            virtualOnScreen.y = y ;
        }      
		returnStatus = ERR_DAVINCI_OK ;
    }
    else 
    {
        /* Input co-ordnates are out of bounds */
        DBG((CVR_ERR, MOD_DV3, "dynVirtualRePosition failed\n"));
    }
    cdi_refreshUnLock();
    return returnStatus ;
    
}

