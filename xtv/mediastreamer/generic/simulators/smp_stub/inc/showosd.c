/*
	showOsd.c
		Display 'dancing dots' over image or video
*/
/******************************************************************************
 * OPEN AND CLOSE ROUTINES
 * ***************************************************************************/

static int openDevice(char * majordev, int majorinstance,
                      char * minordev, int minorinstance, 
                      int access)
{
    static char path[NDS_MAX_DEV_LENGTH];
    int fd;
    
    if (minordev)
    {
        if (minorinstance >= 0)
        {
            sprintf(path, "/dev/nds/%s%d/%s%d",
                    majordev, majorinstance, minordev, minorinstance);
        }
        else
        {
            sprintf(path, "/dev/nds/%s%d/%s", majordev, majorinstance, minordev);
        }
    }
    else
    {
        if (majorinstance >= 0)
        {
            sprintf(path, "/dev/nds/%s%d", majordev, majorinstance);
        }
        else
        {
            sprintf(path, "/dev/nds/%s", majordev );
        }
    }
    fd = open(path, access);
    if (fd < 0)
    {
        printf("Open of %s with flags %x failed! fd: %d\n", path, access, fd);
    }

    return fd;
}

/******************************************************************************
 */
static int setupSurfaceOsdConfig( int sfd )
{
    SurfaceConfiguration    conf;
    int                     rVal;
    
    conf.pixelFormat      = PIXEL_FORMAT_ARGB32_PACKED;
    conf.dimension.width  = 720 ; //GFX_WIDTH;
    conf.dimension.height = 480 ; //GFX_HEIGHT;
    
    rVal = ioctl( sfd, SURFACE_CONFIGURE, &conf);
    
    if (rVal != 0) {
        printf("*E*, failed SURFACE_CONFIGURE ioctl call rVal=%d\n", rVal);
    }
    return rVal ;
}
/******************************************************************************
 */
static int setupBlenderOsd( int bfd, int s1, int s2 )
{
    uint8_t zlist[BLENDER_ZLIST_SIZE];
    
    /* Back to front Z order */
    memset(zlist, (uint8_t)BLENDER_ZLIST_ENTRY_NULL, sizeof(zlist));
/*
    switch( mode ) {
	    case VIDEO_SURFACE :
	        zlist[0] = VIDEO_SURFACE ;
	        break ;
	    case OSD_SURFACE :
	        zlist[0] = VIDEO_SURFACE ;
	        zlist[1] = OSD_SURFACE ;
	        break ;
    }    
*/
    zlist[0] = s1 ;		// Temp
    zlist[1] = s2 ;

    if( ioctl( bfd, BLENDER_SET_ZLIST, zlist ) < 0 ) {
        printf( "*E*, failed BLENDER_SET_ZLIST ioctl -- %s\n", errno2String() );
    }
    return 0 ;
}
/******************************************************************************
 * TEST ROUTINES
 * ***************************************************************************/
static int blitter_fill_area(
                           int fd, int surface,
                           uint16_t x, uint16_t y,
                           uint16_t w, uint16_t h,
                           uint32_t color )
{
    int rc;
    BlitterFillArea     fillarea ;
    
    fillarea.dst.type = BLITTER_BUFFER_TYPE_SURFACE ;
    fillarea.dst.buffer.surface.surfaceId = surface ;   // 2 or 3
    
    fillarea.area.position.x = x ;
    fillarea.area.position.y = y ;
    fillarea.area.dimension.width = w;
    fillarea.area.dimension.height = h;
    
    fillarea.solidColourPixel = color;
    
    rc = ioctl(fd, BLITTER_FILL_AREA, &fillarea);
    if (rc < 0) 
    {
        printf("*E* BLITTER_FILL_AREA failed\n");
        return 0 ;
    }
    return 1 ;
}

/******************************************************************************
 * NB: Magnum fill code has a serious memory leak.
 *  After ~'many' passes it start to display error messages
 *   November 2005 (hj)
 */
int showOSD( int surface, int blenderFd, int bfd )
{
	int sfd ;

#define W (100)
#define H (80)
    static int x=W/2, y=H/2, argb = 0xC0FF0000;
    int i = 0;

#if (HD_720P_OUT == 1)
    int max_width = 1270;
    int max_height = 710;
#else
    int max_width = 710;
    int max_height = 470;
#endif    
    
    //dumpHeap();

    if (0 > (sfd = openDevice("surface", surface, 0, -1, O_RDWR))) {
        printf( "open(fds) failed: %s\n", errno2String() );
        return -1 ;
    }

//  surfaceSetOsdWindows();
    setupSurfaceOsdConfig( sfd );

    /* Add OSD to Zlist */
    setupBlenderOsd( blenderFd, 0, surface );

    /* Blit a few ... */
    while (i < 500)
    {
        i++;

        /* Draw square */
        if (!blitter_fill_area( bfd, surface, x, y, W, H, argb)) {
            goto error_exit;
        }
//       dumpHeap();
        	/* Move square               */
        	/*  Stay within 400x300 area */
        x = W/2 + ((x + 23) % max_width);
        y = H/2 + ((y + 37) % max_height);

        	/* Change color */
        argb += 0x123456;

        	/* Keep alpha < 0x80 */
        argb |= 0xC0000000 ;

        	/* Clear once in-a-while */
        if (0 == (i % 23)) { 
            	/* Clear -- fill with black */
            if (!blitter_fill_area( bfd, surface,
                                    0, 0,
                                    max_width, max_height,
                                    0x0 )) {
                goto error_exit;
            }
//          dumpHeap();
        }
        	/* Show loop count */
        if (0 == (i % 100)) {
            printf("--- %d ---\n", i);
        }
    }

error_exit:
    /* Remove OSD from Zlist */
//  setupBlender(VIDEO_SURFACE);
    close( bfd );
//  dumpHeap();
    return 0;
}
