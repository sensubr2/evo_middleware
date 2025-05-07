extern "C" 
{
    #include "type.h"
    #include "apitype.h"
    #include "apigui.h"
    #include "apigui32.h"
    #include "davinciapi.h"
    #include "ucos.h"
    #include "malloc.h"
    #include "davinci2d.h"
    #include "cdi_blitter.h"
    #include "blit_init.h"
    #include "blit_list.h"
    #include "cdi_blitter_cap_v1.h"

    
    #define SUCCESS 0 
    #define NOMEM 4097
    #define FAILED 65535

    extern int open(char *pathname, int flags);
    extern int ioctl(int fd, int request, void * versions);
    extern int32_t Onscreen_UnLock( DavinciCanvas *canvas );
    extern int32_t Onscreen_Lock( DavinciCanvas *canvas );
    extern int32_t BytesPerPixel1( void );
    extern int32_t GetPointer(  DavinciCanvas *canvas, uint32_t x, uint32_t y, 
                                  void **result, DavinciCanvas *target );
    extern int32_t ReleasePointer( DavinciCanvas *canvas );
    extern int32_t Lock( DavinciCanvas *canvas );
    extern int32_t UnLock( DavinciCanvas *canvas );
    extern  int32_t planeSurfaceUnLock(DavinciCanvas *canvas);
    extern  int32_t planeSurfaceLock(DavinciCanvas *canvas);
}

