#include "test_av.h"

/* all denc commands */

static int fd_denc[NUM_DENC_DEVICES];
static int fd_hddac[NUM_HDDAC_DEVICES];

static void DencInsertCC( const char * string );

void DencOpen( void )
{
    fd_denc[0] = open( "/dev/nds/avoutput0/denc0", O_RDWR );
    if( fd_denc[0] < 0 )
    {
        printf("Denc open fails!\n");
        return;
    }
    fd_hddac[0] = open( "/dev/nds/avoutput0/hddac0", O_RDWR );
    if( fd_hddac[0] < 0 )
    {
        printf("HDDAC open fails!\n");
        return;
    }
}

void DencClose( void )
{
    close(fd_denc[0]);
    close(fd_hddac[0]);
}

void DencSetup(void)
{
    /* Init Denc and/or HDDAC */
    HDDACConfiguration hdcfg;

    DencStandardParams arg;
    DencAttachment attach;
    uint8_t configIdx;

    arg.standard = DENC_STANDARD_NTSC_M;
    arg.squarePixel = 0;
    arg.interlaced = 0;
    arg.fieldRate60Hz = 0;

    if( ioctl(fd_denc[0], DENC_SET_STANDARD, &arg) < 0) {
        printf ("*E*, ioctl(DENC_SET_STANDARD, 0x%X), %s\n", arg.standard, errno2String() );
        return;
    }
    printf("Denc Set Standard \n");

    attach.inputIndex = 0;
    attach.blenderId = 0;
    if( ioctl(fd_denc[0], DENC_ATTACH_BLENDER, &attach) < 0) {
        printf ("*E*, ioctl(DENC_ATTACH_BLENDER, %d), %s\n", 0, errno2String());
        return ;
    }

    printf("Denc Attach Blender \n");
    configIdx = 0;
    if( ioctl(fd_denc[0], DENC_SET_DACS_CONFIGURATION, &configIdx) < 0) {
        printf ("*E*, ioctl(DENC_SET_DACS_CONFIGURATION, %d), %s\n", 0, errno2String() );
        return ;
    }
    
    /* Configure the HDDAC */
    hdcfg.standard = HD_STANDARD_NONE;
    hdcfg.outputFormat = HDDAC_OUTPUT_FORMAT_YCbCr;
    hdcfg.colourSpace = HDDAC_COLOUR_SPACE_SMPTE_240M;
    hdcfg.embeddedSynchro = 0;

    if( ioctl(fd_hddac[0], HDDAC_CONFIGURE, &hdcfg) < 0) {
        printf ("*E*, ioctl(HDDAC_CONFIGURE, %d), %s\n", 0, errno2String() );
        return ;
    }
    return ;
}

void DencVbiDataTest( void )
{
    char cmd;
    
    printf("Please choose what you want to insert:\n"
        "\t(C)losed Captioning 'Hello World'\n"
        "\t(W)SS data\n"
        "\tC(G)MS data\n"
        "\t(V)PS data\n"
        "\t(T)eletext lines\n");
        
    cmd = getchar();
    printf("\n");
    switch( cmd )
    {
        case 'C':case 'c':
            DencInsertCC("Hello World");
            break;
        case 'W':case 'w':
        case 'G':case'g':
        case 'V':case'v':
        case 'T':case't':
            printf("command %c isn't implemented yet\n", cmd);
            break;
        default:
            printf("unknown command %c\n", cmd);
    }
}

static void DencInsertCC( const char * string )
{
    DencVBIControl  vbiCtrl;
    DencVBIData     vbiData;
    unsigned char   ccData[2];
    int             index, length;
    int             rc;
    struct timespec sleeptime;
    
    sleeptime.tv_sec = 0;
    sleeptime.tv_nsec = 500000000;
    
    printf("Enabling closed captioning...\n");
    vbiCtrl.encoderIndex = 0;
    vbiCtrl.type = DENC_VBI_DATA_TYPE_CC;
    vbiCtrl.control = 1;
    rc = ioctl(fd_denc[0], DENC_VBI_CONTROL, &vbiCtrl);
    if( rc != 0 )
    {
        printf("DENC_VBI_CONTROL returns 0x%x (%s)\n", rc, errno2String());
        return;
    }
    
    printf("Feeding in the string...\n");
    vbiData.encoderIndex = 0;
    vbiData.type = DENC_VBI_DATA_TYPE_CC;
    vbiData.line = 21; /* only valid line for closed captioning */
    vbiData.length = 2;
    vbiData.data = &ccData[0];
    
    length = strlen(string);
    index = 0;
    while( index < length )
    {
        ccData[0] = string[index++];
        if( index < length )
        {
            ccData[1] = string[index++];
        }
        else
        {
            ccData[1] = ' ';
        }
        rc = ioctl(fd_denc[0], DENC_VBI_INSERT_DATA, &vbiData);
        if( rc != 0 )
        {
            printf("DENC_VBI_INSERT_DATA returns 0x%x (%s)\n", rc, errno2String());
            return;
        }
        printf("added %d bytes\n", vbiData.length);
/*         nanosleep(&sleeptime, 0); */
    }
    
    printf("Disabling closed captioning...\n");
    vbiCtrl.control = 0;
    rc = ioctl(fd_denc[0], DENC_VBI_CONTROL, &vbiCtrl);
    if( rc != 0 )
    {
        printf("DENC_VBI_CONTROL returns 0x%x (%s)\n", rc, errno2String());
        return;
    }
}
