/*##########################################################
  Header file defines the prototypes to support Virtual screen feature  
*/
typedef struct tagDynamicVirtualScreen
{
    DAVINCI_MEM_HANDLE memHandle ; /* Holds the Memory Tag of Virtual Screen */
    uint32_t x,y ; /* X and Y co-cordinates of the VirtualSurfaceCanvas W.R.T to logical screen */ 
    USHORT screenWidth ; /* Virtual screen width */
    USHORT screenHeight ; /* virtual screen height */
    uint32_t isVisible ; /* isVisible = TRUE , Virtual screen should be rendered 
                            isVisible = FALSE , Virtual screen should not be rendered*/
} DynamicVirtualScreen;
extern DynamicVirtualScreen virtualOnScreen ;
extern DynamicVirtualScreen virtualOffScreen ;

extern void OsdUpdate(DavinciRect dirtyRectUpdate);
extern void* DynVirtualScreenLockMemHandle(DynamicVirtualScreen virtualScreen);
extern void DynVirtualScreenUnlockMemHandle(DynamicVirtualScreen virtualScreen);
extern uint32_t DynVirtualScreenDispaly(uint32_t display );
extern int32_t DynVirtualOnScreenCreate(int32_t x, int32_t y, int32_t width, int32_t height);
extern int32_t DynVirtualOffScreenCreate(int32_t x, int32_t y, int32_t width, int32_t height);
extern int32_t DynVirtualOnScreenDestroy(void);
extern int32_t DynVirtualOffScreenDestroy(void);
extern int32_t dynVirtualRePosition (USHORT x, USHORT y);

extern void SetOsdDirtyBit (void);
extern BOOLEAN areCoordinatesWithinScreenBounds(int32_t x, int32_t y, int32_t width, int32_t height);


