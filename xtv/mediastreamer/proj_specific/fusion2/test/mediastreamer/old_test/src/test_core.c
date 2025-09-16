
/*
 * test the allocation cunstruction and preperation of an item chain
 *
 */
#include <stdio.h>
#include <stdlib.h> /* for atoi */
#include <unistd.h> /* for usleep() */
#include <string.h> /* for strlen */
#include <ctype.h>  /* for isspace() */
#include <assert.h>
#include "xtvfsapi.h"
#include "sml_api.h"    
#include "config_mgr.h"
#include "ms_port.h"
#include "ms_types.h"
#include "xdebug.h"
#include "xporting.h"
#include "ms.h"
#include "n3t008.h"

#ifdef PROFILE
#include "stbp.h"
#endif

#include "test_chain.h"
#include <dirent.h>
#include <errno.h>

/**********************************************/
/** Add by JMR : 18/05/09                    **/
/**********************************************/
#include "sys/mount.h"
#include "userinput.h"
#include <sys/stat.h>

static  int StbsUserInputInit (void);
static int StbsUserInputThread (int Tempo_seconde, int * ptUserInputKeyPress);
#define __DEFINE_STBS_FALSE       0
#define __DEFINE_STBS_TRUE        1
#define __STBS_NDS_MAX_DEV_LENGTH 64
int      gUserInputDriverFd = -1;


XDEBUG_DEFINE_FILE_INFO(1000, "test_chain");

#define TEST_CHAIN_CONFIG_FILE_NAME "TC.CFG"

/* 
   Defines the reference point to set the position 
   from when setting position. Not received from input since test_chain is
   about to be refactored 
*/
MS_REF_POINT set_position_ref_point = MS_REF_POINT_START;
/* MS_REF_POINT set_position_ref_point = MS_REF_POINT_CURRENT; */
/* MS_REF_POINT set_position_ref_point = MS_REF_POINT_END; */

/* global variables which are used when streaming a file which was 
   not recorded with a recent version of test_chain
*/
XBOOL            reading_params_from_config_file = XFALSE;

#ifdef USE_HARD_CODED_PIDS
#warning "*************************************************************"
#warning "*************************************************************"
#warning "Use hard coded pids is obelete. You should use TC.CFG instead"
#warning "*************************************************************"
#warning "*************************************************************"
int v_pid = 0x3c;
int a_pid = 0x101;
/* int v_pid = 33; */
/* int a_pid = 36; */
/* int v_pid = 2313; /\* 0x201 *\/ */
/* int a_pid = 2315; /\* 0x28b *\/ */
/* int c_pid = 0; */
/* int v_pid = 0x45; pids when streaming from VLC */
/* int a_pid = 0x44; pids when streaming from VLC */
/* int v_pid = 0x908; */
/* int a_pid = 0x909; */
int c_pid = 0;

TEST_STREAM_TYPE stream_type = TEST_STREAM_TYPE_AVC;
#endif

/* #define XDEBUG_CONFIG_COMPILE_LEVEL 6 */

#if USING_TEST_CHAIN == 1
XBOOL using_test_chain = 1;
#else
XBOOL using_test_chain = 0;
#endif

#define TEST_MAX_XCONS 3
#define MAX_EXTENDED_INFO_LENGTH 300
#define AUTOMATIC_RB /* XTRUE */XFALSE

#define READ_PLAYBACK_PARAMS_FROM_FILE 0

#define SERVER_EXT_INFO "from_where  =  \"begin\" speed =\"1000\" " \
  "start_pos=\"0\"  key_frames_per_sec = \"1\" "

#define LOCAL_PLAY_EXT_INFO "from_where  =  \"begin\" speed =\"1000\" " \
  "start_pos=\"0\" "

#define REC_EXT_INFO " append_to_file=\"XFALSE\""

#define RB_EXT_INFO " append_to_file=\"XFALSE\""

#define PLAY_FROM_RB_EXT_INFO  " virtual_eof=\"0\" from_where=\"end\" start_pos=\"0\" "

#define LIVE_REWIND_SPEED (-2000)

#define MAX_DIGITS_IN_SPEED (sizeof(int))

#define LIVE_PAUSE_REWIND_PREPARE_EXT_INFO ""

#define IsLocalLive(xcon_type)                  \
  (xcon_type == MS_XCON_TYPE_LOCAL_LIVE)

#define HasRb(p_xcon)                           \
  ((p_xcon)->p_rb_xcon != XNULL)

#define XconPtrToId(p_xcon)                                      \
  ((p_xcon == XNULL) ? XCONNECTION_INVALID : ((p_xcon) - Xcons))

#define XconIdToPtr(xcon_id)                                     \
  ((xcon_id == XCONNECTION_INVALID) ? XNULL : &Xcons[(xcon_id)])

#define IsPmtDataMissing(p_xcon)                               \
  (((p_xcon)->pmt.v_tpid == 0) && ((p_xcon)->pmt.a_tpid == 0))

typedef struct _TEST_CATALOG_ENTRY
{
    char    file_name[MAX_FILE_NAME];
} TEST_CATALOG_ENTRY;

typedef enum _TEST_CW_STATE
{
    E_TEST_CW_STATE_NOT_SET,
    E_TEST_CW_STATE_PENDING,
    E_TEST_CW_STATE_SET
} TEST_CW_STATE;

typedef struct _TEST_XCON TEST_XCON;
struct _TEST_XCON
{
    MS_XCON_TYPE      type;
    MS_ITEM_STATE     state;
    TEST_XCON         *p_rb_xcon;
    XBOOL             is_server_waiting_for_speed;
    XBOOL             is_server_waiting_for_position;
    XBOOL             is_waiting_for_filename;
    XBOOL             is_client_waiting_for_net_sources;
    XBOOL             run_immediately;
    TEST_CW_STATE     cw_state;
    XBOOL             view_cw_valid;
    XBOOL             rec_cw_valid;
    XBOOL             is_scrambled;
    TEST_PMT_DATA     pmt;
    XBOOL             ignore_pmt_updates;
    XLONG             speed;
};

typedef enum _TEST_EVENT_TAG
{
    E_TEST_EVENT_NOTHING_NEW,
    E_TEST_EVENT_KEYSTROKE,
    E_TEST_EVENT_ITEM_STATE_CHANGED,
    E_TEST_EVENT_SPEED_CHANGED,
    E_TEST_EVENT_POS_CHANGED,
    E_TEST_EVENT_EOF_REACHED,
    E_TEST_EVENT_PMT_UPDATED,
    E_TEST_EVENT_CW_UPDATED,
    E_TEST_EVENT_EXIT
} TEST_EVENT_TAG;

typedef struct _TEST_EVENT
{
    XCONNECTION      xcon;
    MS_ITEM_STATE    state;
    MS_STATUS        status;
    TEST_EVENT_TAG   tag;    
    char             cmd[30];
    int              cmd1;
    TEST_PMT_DATA    pmt;
    int              speed;
    XULONG           position;
    XBOOL            is_eof;
    XBOOL            view_cw_valid;
    XBOOL            rec_cw_valid;
} TEST_EVENT;


extern TEST_CHANNEL_DESCRIPTOR TEST_CHAIN_Grid[];

static TEST_XCON Xcons[TEST_MAX_XCONS+1]; /* added 1, because xcon 0 isn't used */
static int NumXcons;
static TEST_XCON *ForegroundXcon = XNULL; /* the xcon currently on the foreground */

static int gPipeWriteFd;
static int gPipeReadFd ;

static XBOOL IsFirstSpeedChange = XTRUE; /* used to ignore the initial speed change */
static unsigned long UserInputThreadHandle = -1;

static unsigned long EventThreadHandle = -1;

static char ClientIP[CONFIG_MGR_MAX_STRING_LENGTH];

static const char *StateStrings[] =  /* NOTE: this array must be upto date with ms.c!!! */
{
    "MS_ITEM_STATE_INVALID",

    "MS_ITEM_OPENED",
    "MS_ITEM_PREPARED",
    "MS_ITEM_RUNNING",
    "MS_ITEM_CLOSED",
    "MS_ITEM_ERROR",

    "MS_ITEM_STATE_LAST"
};

static const char LivePausedString[] = "LIVE_PAUSED";

static const char *XconTypeStrings[] =  /* NOTE: this array must be upto date with ms.h!!! */
{
    "MS_XCON_TYPE_INVALID",

    "MS_XCON_TYPE_LOCAL_PLAYBACK",
    "MS_XCON_TYPE_LOCAL_RECORD",
    "MS_XCON_TYPE_LOCAL_LIVE",
    "MS_XCON_TYPE_CLIENT_DATA",
    "MS_XCON_TYPE_CLIENT_LIVE",
    "MS_XCON_TYPE_CLIENT_VOD",
    "MS_XCON_TYPE_SERVER_PLAYBACK",
    "MS_XCON_TYPE_CLIENT_LIVE",
    "MS_XCON_TYPE_CLIENT_PLAYBACK",

    "MS_XCON_TYPE_LAST"
};

/* directory used as default record dir */
#define LAST_RECORDED_DIR "lastrec"

/* directory used to record review buffer file */
#define RB_DIR "rviewbuf"
/* this file name is set during RB record, we assume there is
   only 1 Live, hence 1 reveiw buffer  at a time */
static char RbFile[MAX_FILE_NAME];

/* all recording/playback paths are relative to this base directory */
static char BaseDir[MAX_FILE_NAME];


static const TEST_CATALOG_ENTRY Catalog[] =
{
    {"don't use this entry!"},     /* don't use entry 0 of array */
    {"custom"}, 
    {"custom2"},
#if 0
    {"clear\\dss.str"},       /* file name */
#endif
    {"clear2\\dsshd.str"},    /* file name */
    {"clear3\\atsc.str"},     /* file name */
    {"clear4\\dvb2.str"},     /* file name */
    {"clear5\\dvb4.str"},     /* file name */    
    {"scrambled\\dss.str"},   /* file name */
    {"scrambled2\\dsshd.str"},  /* file name */
    {"scrambled3\\dvb2.str"},  /* file name */
    {"scrambled4\\dvb4.str"},   /* file name */
    {"rviewbuf\\dss.str"},   /* file name */
    {"rviewbuf\\dsshd.str"},   /* file name */
    {"rviewbuf\\atsc.str"},   /* file name */
    {"rviewbuf\\dvb2.str"},   /* file name */
    {"rviewbuf\\dvb4.str"}   /* file name */
};

static const char* NetSrcs[] =
{
    "av_net_src=\"239.0.1.0:7777\"",
    "av_net_src=\"239.0.1.0:7777\" data_net_src=\"239.0.1.1:7777\""
};

static void EventThread(void *arg);

/* private function declarations */
static void InitXcons(void);
static void InitVerifier(void);
#ifdef NET_LAYER_SML
static void OpenSmlSessionServer(XCONNECTION xcon_id);
#endif
static void FreeXcon(TEST_XCON *p_xcon);
static void UserInputThread(void *arg);

static TEST_XCON *NewXcon(MS_XCON_TYPE xcon_type);
static TEST_XCON *CreateLocalLive(TEST_XCON *p_recording);
static TEST_XCON *CreateLocalRecord(TEST_XCON *p_live);
static TEST_XCON *CreateLocalPlayback(TEST_XCON *p_recording);
static TEST_XCON *CreateServerPlayback(void);
static TEST_STREAM_TYPE GetStreamTypeByFileName(const char *filename);

static void OpenLocalLive(TEST_XCON *p_live);
static void OpenLocalRecord(TEST_XCON *p_record, const char *file_name);
static void OpenLocalPlayback(TEST_XCON *p_playback, const char *extended_info);
static void OpenServerPlayback(TEST_XCON *p_server, const char *extended_info);
static void OpenClientPlayback(TEST_XCON *p_client, const char *extended_info);

static void CloseItem(TEST_XCON *p_xcon);
static void CloseLiveItem(TEST_XCON *p_xcon);


void MSStateChanged(XCONNECTION        xcon,
                           MS_STATUS           status,
                           MS_ITEM_STATE       newState);
void MSSpeedSet(XCONNECTION      xcon,
                       XBOOL            is_set,
                       MS_STATUS        status,
                       XLONG            speed);
void MSPositionSet(XCONNECTION xcon,
                          XBOOL       is_set,
                          MS_STATUS   status,
                          XULONG      position);
void MSFramesAdvanced (XCONNECTION  xcon,
                              MS_STATUS    status);
void MSPrivateDataReached (XCONNECTION  xcon,
                                  XLONG        ref_high,
                                  XULONG       ref_low,
                                  int	       size,
                                  const void   *data);
void MSItemEvent(XCONNECTION          xcon,
 			const MS_ITEM_EVENT *p_event);
void MSEofReached(XCONNECTION	       xcon,
                         XBOOL		       is_eof);


static void HandleKeyStroke(int ch);
static void HandleStateChanged(TEST_XCON     *p_xcon,
                               MS_ITEM_STATE new_state,
                               MS_STATUS     status);
static XBOOL HandleChooseFromCatalog(TEST_XCON *p_xcon,
                                     int       ch);
static XBOOL HandleChooseNetSrcs(TEST_XCON *p_xcon,
				 int      ch);
static void HandleItemOpened(TEST_XCON   *p_xcon);
static void HandleItemPrepared(TEST_XCON *p_xcon);
static void HandleItemRunning(TEST_XCON    *p_xcon);
static void HandleItemClosed(TEST_XCON  *p_xcon);
static void HandlePmtUpdated(TEST_XCON     *p_xcon,
                             TEST_PMT_DATA *p_pmt);
static void HandleCwUpdated(TEST_XCON     *p_xcon, 
                            XBOOL view_cw_valid, 
                            XBOOL rec_cw_valid);
static void HandlePosChanged(TEST_XCON     *p_xcon,
                             XULONG         position);
static void HandleSpeedChanged(TEST_XCON   *p_xcon,
                               XLONG        speed);
static void HandleEofReached(TEST_XCON     *p_xcon,
                             XBOOL          is_eof);
static XBOOL HandleServerOpenedKey(TEST_XCON *p_xcon,
                                   int ch);

static void HandleLocalLivePrepared(TEST_XCON *p_live);
static void HandleLocalPlaybackPrepared(TEST_XCON *p_playback);
static void HandleLocalRecordPrepared(TEST_XCON *p_record);
static void HandleServerPlaybackPrepared(TEST_XCON *p_server);
static void HandleClientPrepared(TEST_XCON *p_client);
static XBOOL HandleReadNetworkSrc(TEST_XCON *p_client,
                                  int ch);

static void HandleLocalLiveRunning(TEST_XCON *p_live);
static void HandleLocalPlaybackRunning(TEST_XCON *p_playback);
static void HandleLocalRecordRunning(TEST_XCON *p_record);
static void HandleServerPlaybackRunning(TEST_XCON *p_server);
static void HandleClientPlaybackRunning(TEST_XCON *p_client);

static void HandleLocalLiveClosed(TEST_XCON *p_live);
static void HandleLocalPlaybackClosed(TEST_XCON *p_playback);
static void HandleLocalRecordClosed(TEST_XCON *p_record);
static void HandleServerPlaybackClosed(TEST_XCON *p_server);
static void HandleClientPlaybackClosed(TEST_XCON *p_client);

static void HandleLocalLivePmtUpdated(TEST_XCON *p_live);
static void HandleLocalPlaybackPmtUpdated(TEST_XCON *p_playback);
static void HandleLocalRecordPmtUpdated(TEST_XCON *p_record);
static void HandleServerPlaybackPmtUpdated(TEST_XCON *p_server);
static void HandleClientPlaybackPmtUpdated(TEST_XCON *p_client);

static void CloseLocalLive(TEST_XCON *p_live);
static void CloseLocalPlayback(TEST_XCON *p_playback);
static void CloseLocalRecord(TEST_XCON *p_record);
static void CloseServerPlayback(TEST_XCON *p_server);
static void CloseClientPlayback(TEST_XCON *p_client);

static void RefreshMenu(void);
static void PrintActiveItems(void);
static void PrintMainMenuOptions(void);
static void PrintOpenItemOptions(void);
static void PrintCatalog(void);
static void PrintNetSrcs(void);
static void PrintClientItemOpenedOptions(int id);
static void PrintAddNetSrc(int id);
static void PrintRemoveNetSrc(int id);
static void PrintGeneralItemOpenedOptions(int id);
static void PrintGrid(int id);
static void PrintRecordRunOptions(int id);
static void PrintItemClosedOptions(TEST_XCON *p_xcon);
static void PrintRecordOpenedOptions(int id);
static void PrintItemOpenedOptions(int id);
static void PrintServerItemOpenedOptions(int id);
static void PrintServerSetSpeedOptions(int id);
static void PrintServerSetPosOptions(int id);
static void PrintServerRunningOptions(int id);
static void PrintClientRunningOptions(int id);
static void PrintLiveNoRbRunningOptions(int id);
static void PrintLiveWithRbRunningOptions(int id);
static void PrintRecordRunningOptions(int id);
static void PrintRunningItemOptions(TEST_XCON *p_xcon);
static char *CreatePmtString(char *pmt_string, const TEST_PMT_DATA *p_pmt);
static char *AppendSrcFileName(char       *extended_info,
                               const char *file_name);
static char *AppendDestFileName(char *extended_info,
                                const char *dir);
static XBOOL ParseIpAndPort(_in_ const char *p_begin,
                            _in_ int        len,
                            _out_ char    *ip_address,
                            _out_ unsigned short *p_port_num);

static XBOOL ReadTestChainCfg(char *file_name, char *stream_name, TEST_XCON *p_xcon);

XBOOL HandleSetPosition(TEST_XCON *p_xcon,int pos_str);

int32_t initMSMSuite ()
{
   MS_STATUS stat;
   XTVFSSTATUS xtvfs_stat;
   
   printf ( "---> Create Test Samples directory\n");
   if (mkdir ("/mnt", 0777))
     {      
       printf ("Mkdir error %d \n",errno);
     }
   
   printf( "---> Mount Test Samples directory\n");
   printf ("Call Mount\n");
   if (mount ("c:\\tmp\\stbs","/mnt/","MHPLUGFS",0,NULL))
     {
       printf ("Mount error %d\n",errno);
     }
   
   strcpy(BaseDir, "/mnt");
     
   InitXcons(); /* set initial xcon state */
   
   if (initDevices() != 0) /* ini cdi_proxy devices */
     {
       printf("Init devices failed\n");
       exit(1);
     }
   
   xtvfs_stat = XTVFS_Init();
   
   InitVerifier();
   
   stat = MS_Init();
   
   stat = MS_PORT_PipeCreate(&gPipeReadFd, &gPipeWriteFd);

    /* Create the use input thread fist, so GAL can write command before the 
       menu appears  :-) */
   X_NDS_OS_CreateProcess("EventThread",
                          EventThread,
                          X_NDS_OS_PRIORITY_00,
                          1024*6,
                          10,
                          sizeof(TEST_EVENT),
                          &EventThreadHandle);

   return (0);
}


/************* public functions *************/
void TEST_CHAIN_GetXconPids(XCONNECTION xcon,
                            int         *p_v_tpid,
                            int         *p_a_tpid,
                            int         *p_c_tpid)
{
    *p_v_tpid = XconIdToPtr(xcon)->pmt.v_tpid;
    *p_a_tpid = XconIdToPtr(xcon)->pmt.a_tpid;
    *p_c_tpid = XconIdToPtr(xcon)->pmt.c_tpid;
}

uint8_t TEST_CHAIN_GetDemuxChannelId(XCONNECTION xcon)
{
    XDEBUG_DEFINE_FUNC_INFO("TEST_CHAIN_GetDemuxChannelId");

    uint8_t id = -1;
    extern uint8_t live_channel_dev_id;
    extern uint8_t record_channel_dev_id;

    switch(XconIdToPtr(xcon)->type)
    {
	case MS_XCON_TYPE_LOCAL_LIVE:
	case MS_XCON_TYPE_LOCAL_PLAYBACK:
	    id = live_channel_dev_id;
	    break;

	case MS_XCON_TYPE_LOCAL_RECORD:
	    id = record_channel_dev_id;
	    break;

	default:
	    XDEBUG_ASSERT_ZERO("not implemented for this xcon type");
	    break;
    }
    return id;    
}

TEST_STREAM_TYPE TEST_CHAIN_GetStreamType(XCONNECTION xcon)
{
    TEST_XCON *p_xcon = XconIdToPtr(xcon);

    if (!p_xcon)
    {
	p_xcon = ForegroundXcon;
    }
    return p_xcon->pmt.stream_type;
}

TEST_ENCODING_TYPE TEST_CHAIN_GetEncodingType(XCONNECTION xcon)
{
    return XconIdToPtr(xcon)->pmt.encoding_type;
}

void TEST_CHAIN_CwStatusUpdated(XCONNECTION xcon, XBOOL view_cw_valid, XBOOL rec_cw_valid)
{
    TEST_EVENT event;

    event.tag = E_TEST_EVENT_CW_UPDATED;
    event.xcon = xcon;
    event.view_cw_valid = view_cw_valid;
    event.rec_cw_valid = rec_cw_valid;
    MS_PORT_PipeWrite(gPipeWriteFd, &event,
		      sizeof(TEST_EVENT));
}

/************* private functions *************/
static void PrintActiveItems()
{
    int xcon_id;
    TEST_XCON *p_xcon;
    if (NumXcons > 0)
    {	
	printf("There are are currently %d active items:\n", NumXcons);
	for (xcon_id=1; xcon_id<=TEST_MAX_XCONS; ++xcon_id)
        {
	    p_xcon = XconIdToPtr(xcon_id);
	    if (p_xcon->state != MS_ITEM_STATE_INVALID) /* is active */
            {
		printf("\tXcon %d, type = %s %s, state = %s\n",
		       xcon_id, XconTypeStrings[p_xcon->type],
		       HasRb(p_xcon)?"(RB)":"",
		       StateStrings[p_xcon->state - MS_ITEM_STATE_INVALID]);
            }
        }
	printf("\n\tPress f[XCONN] to bring an item to foreground\n");
    }
    else
    {
	printf("There are no active items\n");
    }
    fflush(stdout);
}

static void PrintOpenItemOptions()
{
    printf("\nCreate and open new item:"
	   "\n----------------------------\n");

    printf("\t'0': prepare local Playback\n");
    printf("\t'1': prepare Server\n");
    printf("\t'2': prepare Client\n");
    printf("\t'3': prepare Record\n");
    printf("\t'4': view Live\n");
    printf("\t'9': eXit\n");
    printf("Enter command: ");

#if 0
    printf("\t'p': open local Playback\n");
    printf("\t's': open Server\n");
    printf("\t'c': open Client\n");
    printf("\t'r': open Record\n");
    printf("\t'l': view Live\n");
    printf("\t'x': eXit\n");
    printf("Enter command: ");
    fflush(stdout);
#endif
}

static void PrintMainMenuOptions()
{
    printf("\nTEST CHAIN MAIN MENU\n"
	   "--------------------\n");
    PrintActiveItems();
    PrintOpenItemOptions();
}


static void PrintCatalog()
{
    int i;
    int num_progs = sizeof(Catalog)/sizeof(Catalog[0]);

    printf("\nCHOOSE PROGRAM TO PLAY\n"
	   "------------------------\n");
    
    for (i=1; i<num_progs; ++i)
    {
	printf("'%d': %s\\%s\n", i, BaseDir, Catalog[i].file_name);
    }
    printf("Enter command: ");
    fflush(stdout);
}

static void PrintNetSrcs(void)
{
    int i;
    int num_srcs = sizeof(NetSrcs)/sizeof(NetSrcs[0]);

    printf("\nCHOOSE NET SOURCES\n"
	   "--------------------\n");
    
    for (i=1; i<=num_srcs; ++i)
    {
	printf("'%d': %s\n", i, NetSrcs[i-1]);
    }
    printf("Enter command: ");
    fflush(stdout);
}


static void PrintClientItemOpenedOptions(int id)
{
    printf("\nCLIENT RUN OPTIONS for xcon %d\n"
	   "------------------------------\n", id);
    
    if (IsPmtDataMissing(XconIdToPtr(id)) &&
	XconIdToPtr(id)->run_immediately)
    {
	printf("running will commence as soon as PMT data is received\n");
    }
    else
    {
	printf("'r': Run item\n");
    }
    printf("'q': close item\n");
    printf("'b' to send to Background\n");
    printf("Enter command: ");
    
    fflush(stdout);
}

static void PrintServerItemOpenedOptions(int id)
{
    if (XconIdToPtr(id)->is_server_waiting_for_speed)
    {
	PrintServerSetSpeedOptions(id);
    }
    else if (XconIdToPtr(id)->is_server_waiting_for_position)
    {
	PrintServerSetPosOptions(id);
    }
    else
    {
	PrintGeneralItemOpenedOptions(id);
    }
}


static void PrintGeneralItemOpenedOptions(int id)
{    
    printf("\nITEM RUN OPTIONS for xcon %d\n"
	   "------------------------------\n", id);
#if 0
    printf("'r': Run item\n");
    printf("'p': set Position\n");
    printf("'s': set Speed \n");
    printf("'gp': get current Position\n");
    printf("'gs': get current Speed\n");
    printf("'q': close item\n");
    printf("'b' to send to Background\n");
    printf("Enter command: ");
    fflush(stdout);
#else
    printf("'5': Run item\n");
    printf("'4': set Position\n");
    printf("'6': set Speed \n");
    printf("'1': get current Position\n");
    printf("'3': get current Speed\n");
    printf("'9': close item\n");
    printf("'7' to send to Background\n");
    printf("Enter command: ");
#endif 

}

static void PrintGrid(int id)
{
    int i;
    char pmt_string[MAX_PMT_SIZE];

    printf("\nPLEASE CHOOSE STREAM (CHANNEL) for xcon %d\n"
	   "--------------------------------------------\n", id);
    for (i=1; i<NUM_CHANNELS+1; ++i)
    {
	printf("'%d': name = %s, pmt = %s,  %s\n", i, TEST_CHAIN_Grid[i].channel_name,
	       CreatePmtString(pmt_string, &TEST_CHAIN_Grid[i].pmt),
	       TEST_CHAIN_Grid[i].pmt.c_tpid?"scrambled":"clear");
    }
    printf("Enter command: ");
#if 0
    fflush(stdout);
#endif
}


static void PrintRecordRunOptions(int id)
{
    printf("\nRECORD RUN OPTIONS for xcon %d\n"
	   "--------------------------------\n", id);
#if 0
    printf("'s': Save pmt data\n");
    printf("'r': Run item\n");
    printf("'q': close item\n");
    printf("'b' to send to Background\n");
    printf("Enter command: ");
    fflush(stdout);
#else
    printf("'1': Save pmt data\n");
    printf("'5': Run item\n");
    printf("'9': close item\n");
    printf("'7' to send to Background\n");
    printf("Enter command: ");
#endif
}

static void PrintItemClosedOptions(TEST_XCON *p_xcon)
{
    XDEBUG_DEFINE_FUNC_INFO("PrintItemClosedOptions");

#if READ_PLAYBACK_PARAMS_FROM_FILE	    
    char extended_info[MAX_EXTENDED_INFO_LENGTH] = {0};
    char file_name[MAX_FILE_NAME];
    FILE *file;
#endif

    switch (p_xcon->type)
    {
	case MS_XCON_TYPE_LOCAL_LIVE:
	    XDEBUG_ASSERT(IsPmtDataMissing(p_xcon));
	    PrintGrid(XconPtrToId(p_xcon));
	    break;
	  
	case MS_XCON_TYPE_LOCAL_PLAYBACK:
	case MS_XCON_TYPE_SERVER_PLAYBACK:	   
	  
#if READ_PLAYBACK_PARAMS_FROM_FILE	    
	  
	    ReadTestChainCfg(TEST_CHAIN_CONFIG_FILE_NAME, file_name, p_xcon);
	  
	    OpenLocalPlayback(p_xcon,
			      AppendSrcFileName(extended_info,
						file_name));			    
#else	    
	    if (p_xcon->is_waiting_for_filename)
	    {
		PrintCatalog();
	    }
	    else
	    {
		PrintMainMenuOptions();
	    }
#endif
	    break;
	  
	case MS_XCON_TYPE_CLIENT_PLAYBACK:
	  
	    if (p_xcon->is_waiting_for_filename)
	    {
       PrintCatalog();
	    }
	    else if (p_xcon->is_client_waiting_for_net_sources)
       {
         PrintNetSrcs();
       }	    
	    else
       {
         PrintMainMenuOptions();
       }
	    break;
	  
	  
	case MS_XCON_TYPE_LOCAL_RECORD:
	    XDEBUG_ASSERT(IsPmtDataMissing(p_xcon));
	    PrintGrid(XconPtrToId(p_xcon));		
	    break;
	  
	default:
	    PrintMainMenuOptions();
    }
    fflush(stdout);
}

static void PrintRecordOpenedOptions(int id)
{
    PrintRecordRunOptions(id);
}

static void PrintItemOpenedOptions(int id)
{
    switch(XconIdToPtr(id)->type)
    {
	case MS_XCON_TYPE_LOCAL_RECORD:
	    if(XconIdToPtr(id)->cw_state != E_TEST_CW_STATE_PENDING)
	    {
		PrintRecordOpenedOptions(id);
	    }
	    else
	    {
		printf("Waiting for X_SetCwStatus (Verifier)\n");
	    }	    
	    break;

	case MS_XCON_TYPE_LOCAL_LIVE:
	    if (IsPmtDataMissing(XconIdToPtr(id)))
	    {
       PrintGrid(id);
	    }
	    else
	    {
		PrintGeneralItemOpenedOptions(id);
	    }
	    break;

	case MS_XCON_TYPE_CLIENT_LIVE:		
	case MS_XCON_TYPE_CLIENT_PLAYBACK:
	    PrintClientItemOpenedOptions(id);
	    break;

	case MS_XCON_TYPE_SERVER_PLAYBACK:
	case MS_XCON_TYPE_LOCAL_PLAYBACK:
	    PrintServerItemOpenedOptions(id);
	    break;	    
	
	default:
	    PrintGeneralItemOpenedOptions(id);
	    break;
    }
}

static void PrintServerSetSpeedOptions(int id)
{
    printf("\nEnter speed (1000 for normal speed) for xcon %d: ", id);
}

static void PrintServerSetPosOptions(int id)
{
    printf("\nEnter position for xcon %d: ", id);
}

static void PrintServerRunningOptions(int id)
{
    if (XconIdToPtr(id)->is_server_waiting_for_speed)
    {
	PrintServerSetSpeedOptions(id);
    }
    else if (XconIdToPtr(id)->is_server_waiting_for_position)
    {
	PrintServerSetPosOptions(id);
    }
    else
    {
	printf("\nSERVER RUNNING OPTIONS for xcon %d\n"
	       "------------------------------------\n", id);
#if 0
	printf("'p': set Position\n");
	printf("'s': set Speed \n");
	printf("'a': advance frame (not fully supported) \n");
	printf("'gs': get current speed\n");
	printf("'gp': get current position\n");
	printf("'q': close item\n ");
	printf("'b' to send to background\n");
	printf("Enter command: ");
	fflush(stdout);
#else
	printf("'4': set Position\n");
	printf("'6': set Speed \n");
	printf("'2': advance frame (not fully supported) \n");
	printf("'3': get current speed\n");
	printf("'1': get current position\n");
	printf("'9': close item\n ");
	printf("'7' to send to background\n");
	printf("Enter command: ");
#endif
    }
}

static void PrintAddNetSrc(int id)
{
    printf("\nEnter netsrc to add <ip_address:port> xcon %d: ",
	   id);
#if 0
    fflush(stdout);
#endif
}

static void PrintRemoveNetSrc(int id)
{
    printf("\nEnter netsrc to remove <ip_address:port> xcon %d: ",
	   id);
#if 0
    fflush(stdout);
#endif
}

static void PrintClientRunningOptions(int id)
{
    printf("\nCLIENT RUNNING OPTIONS for xcon %d\n"
	   "------------------------------------\n", id);
    printf("'q': close item\n");
    printf("'b' to send to Background\n");
    printf("Enter command: ");   
    fflush(stdout);
}

static void PrintLiveNoRbRunningOptions(int id)
{
    printf("\nLOCAL LIVE RUNNING OPTIONS for xcon %d\n"
	   "------------------------------------\n", id);    
#if 0
    printf("'r': begin Recording review buffer\n");
    printf("'q': close item\n");
    printf("'b' to send to Background\n");
    printf("Enter command: ");
    fflush(stdout);
#else
    printf("Not implemented\n");
#endif
}


static void PrintLiveWithRbRunningOptions(int id)
{
    printf("\nLOCAL LIVE RUNNING OPTIONS for xcon %d\n"
	   "------------------------------------\n", id);    
#if 0
    printf("'p': Pause live (and enter RB)\n");
    printf("'r': Rewind live (and enter RB)\n");
    printf("'q': close item\n");
    printf("'b' to send to Background\n");
    printf("Enter command: ");
    fflush(stdout);
#else
    printf("Not implemented\n");
#endif
}

static void PrintRecordRunningOptions(int id)
{
    printf("RECORD OPTIONS for xcon %d\n"
	   "--------------------------\n", id);
#if 0
    printf("'s': Save PMT data\n");
    printf("'q': close item\n");
    printf("'b' to send to Background\n");
    printf("Enter command: ");
    fflush(stdout);
#else
    printf("Not implemented\n");
#endif
}


static void PrintRunningItemOptions(TEST_XCON *p_xcon)
{
    XDEBUG_DEFINE_FUNC_INFO("PrintRunningItemOptions");
    
    switch(p_xcon->type)
    {
	case MS_XCON_TYPE_LOCAL_RECORD:
	    PrintRecordRunningOptions(XconPtrToId(p_xcon));
	    break;
		
	case MS_XCON_TYPE_LOCAL_PLAYBACK:
	case MS_XCON_TYPE_SERVER_PLAYBACK:
	    PrintServerRunningOptions(XconPtrToId(p_xcon));
	    break;
	    
	case MS_XCON_TYPE_CLIENT_LIVE:
	case MS_XCON_TYPE_CLIENT_PLAYBACK:
	    PrintClientRunningOptions(XconPtrToId(p_xcon));
	    break;
	    
	case MS_XCON_TYPE_LOCAL_LIVE:
	    if (HasRb(p_xcon))
	    {
		PrintLiveWithRbRunningOptions(XconPtrToId(p_xcon));
	    }
	    else
	    {
		PrintLiveNoRbRunningOptions(XconPtrToId(p_xcon));
	    }
	    break;
		
	default:
	    XDEBUG_ASSERT_ZERO("unrecognized xcon type");
	    break;
    }
}



void CallSetPosition (MS_REF_POINT Position_Set_Ref, int pos_str)
{
  TEST_XCON *p_xcon = ForegroundXcon;
	
  set_position_ref_point = Position_Set_Ref;

  HandleSetPosition(p_xcon, (pos_str + USER_INPUT_KEY_NUMERIC_ZERO));
}

XBOOL HandleSetPosition(TEST_XCON *p_xcon,
                               int pos_str)
{  
    int pos;
    MS_POSITION ms_pos;

    pos = pos_str -  USER_INPUT_KEY_NUMERIC_ZERO ;
    printf("Setting position to %d\n", pos);
    
    ms_pos.fromWhere = set_position_ref_point; 
    ms_pos.offset    = pos;       
    MS_SetPosition(XconPtrToId(p_xcon), ms_pos);
    p_xcon->is_server_waiting_for_position = XFALSE;
    return XTRUE;
}



static XBOOL HandleSetSpeed(TEST_XCON *p_xcon,
                            int speed_str)
{
    int speed;

    printf("Setting speed to %d\n", speed_str);
    MS_SetSpeed(XconPtrToId(p_xcon), speed_str);

    p_xcon->is_server_waiting_for_speed = XFALSE;
    return XTRUE;
}

void CallAddMonitor (MS_MONITOR	   monitor, MS_MONITOR_HANDLE  *pMonitorHandle)
{
   TEST_XCON *p_xcon = ForegroundXcon;
  
  MS_AddMonitor(XconPtrToId(p_xcon), monitor, *pMonitorHandle);
  
}

void CallRemoveMonitor (MS_MONITOR_HANDLE  MonitorHandle)
{
   TEST_XCON *p_xcon = ForegroundXcon;
   MS_RemoveMonitor(XconPtrToId(p_xcon), MonitorHandle);
}


void CallGetXconInfo (void)
{
  TEST_XCON *p_xcon = ForegroundXcon;
  
  MS_GetXConInfo(XconPtrToId(p_xcon));
}

int CallItemControlComponent (MS_COMPONENT_TYPE component,XBOOL isEnabled)
{
  TEST_XCON *p_xcon = ForegroundXcon;
  MS_STATUS lValue;

  lValue = MS_ItemControlComponent (XconPtrToId(p_xcon), component, isEnabled);

  if (lValue != MS_STATUS_OK)
    {
      printf ("-D : MS_ItemControlComponent error = %s (%d)", MS_StatusToString(lValue), lValue);
    }
  return (lValue);
  

}

void CallFramesAdvanced ( XBOOL  isForward, XULONG         numberOfFrames)
{
  TEST_XCON *p_xcon = ForegroundXcon;
  
  MS_AdvanceFrames(XconPtrToId(p_xcon), isForward, numberOfFrames);
}


void CallSetSpeed (int speed_str)
{
  TEST_XCON *p_xcon = ForegroundXcon;
	
  HandleSetSpeed(p_xcon, speed_str);
}

void CallGetPosition ()
{
  TEST_XCON *p_xcon = ForegroundXcon;
	
  MS_GetPosition(XconPtrToId(p_xcon));
}


void CallGetSpeed ()
{
  TEST_XCON *p_xcon = ForegroundXcon;
	
  MS_GetSpeed(XconPtrToId(p_xcon));
}


static void RefreshMenu(void)
{
    XDEBUG_DEFINE_FUNC_INFO("RefreshMenu");

    TEST_XCON *p_xcon = ForegroundXcon;

    if (p_xcon == XNULL) /* there is no foreground xconn */
    {
	PrintMainMenuOptions();
	fflush(stdout);
    }
    else
    {
	switch (p_xcon->state)
        {
	    case MS_ITEM_CLOSED:
		PrintItemClosedOptions(p_xcon);
		break;
		
	    case MS_ITEM_PREPARED:
		PrintItemOpenedOptions(XconPtrToId(p_xcon));
		break;
		
	    case MS_ITEM_RUNNING:
		PrintRunningItemOptions(p_xcon);
		break;
		
	    default:
		XDEBUG_ASSERT("unknown state");
		break;
        }           
    }

    fflush(stdout);
}

TEST_XCON *NewXcon(MS_XCON_TYPE xcon_type)
{
    XDEBUG_DEFINE_FUNC_INFO("NewXcon");
    int i;
    TEST_XCON *p_xcon = XNULL;
    
    XDEBUG_ASSERT(NumXcons < TEST_MAX_XCONS);
    
    for (i=1; i<=TEST_MAX_XCONS; ++i)
    {
      if (Xcons[i].state == MS_ITEM_STATE_INVALID)
        {	  
          printf("creating new xcon %d\n", i);
          p_xcon = &Xcons[i];
          /* just to be sure there is no garbage left over... */
          memset(p_xcon, 0, sizeof(*p_xcon));
          p_xcon->state = MS_ITEM_CLOSED; /* signal that it is in use */
          p_xcon->type = xcon_type;
          ++NumXcons;
          break;
        }
    }
    
    if (!p_xcon)
      {
        XDEBUG_ASSERT_ZERO("can't find vacant xcon!!!");
      }
    return p_xcon;
}

static void CreateSessionOpenItem(TEST_XCON *p_xcon,
                                  const char *item_ext_info)
{    
    XCONNECTION xcon_id = XconPtrToId(p_xcon);
    
    MS_OpenItem(xcon_id,
		p_xcon->type,
		item_ext_info);
}

static void PrepareVerifierComponents(TEST_XCON *p_xcon,
                                      STREAM_ACTION action)
{
    XDEBUG_DEFINE_FUNC_INFO("PrepareVerifierComponents");
    
    X_APP_ID		app;
    X_SERVICE_REF	serviceRef;
    X_ES_DESCRIPTOR	esDescriptor;
    STREAM_OPERATION    operation;

    switch(p_xcon->type)
    {
	case MS_XCON_TYPE_LOCAL_PLAYBACK:
	    operation = OP_PLAY_BACK;
	    break;

	case MS_XCON_TYPE_LOCAL_LIVE:
	    operation = OP_PLAY_LIVE;
	    break;

	case MS_XCON_TYPE_LOCAL_RECORD:
	    operation = OP_RECORD;
	    break;

	default:
	    XDEBUG_ASSERT_ZERO("this operation not supported"
			       " for scrambled content");
	    break;
    }
    
    /* app: arbitrary */    
    app.application_id 	= 0;
    app.provider_id 	= 0;
    
    /* serviceRef */
    serviceRef.service_id = 0;
    serviceRef.xponder_id = 0;
    serviceRef.network_id = 0;
    
    /* esDescriptor */
    esDescriptor.es_pid	= p_xcon->pmt.v_tpid;
    esDescriptor.ecm_pid = p_xcon->pmt.c_tpid;
    esDescriptor.es_private_data_len = 0;
    esDescriptor.es_private_data = 0;

    XDEBUG_CHECK_ABORT(X_ServiceComponentInfo(XconPtrToId(p_xcon),
					      0 /*dataDestHandle*/,
					      app,
					      serviceRef,
					      1 /* 0 */ /*esNumber*/,
					      0xC0000080,
					      operation, /* according to xcon_type */
					      action,
					      &esDescriptor) == XSTATUS_OK);
}

static void AddVerifierComponents(TEST_XCON     *p_xcon)
{
    printf("adding verifier components for xcon %ld\n", XconPtrToId(p_xcon));
    PrepareVerifierComponents(p_xcon, NDS_ADD);
}

static void UpdateVerifierComponents(TEST_XCON     *p_xcon)
{
    printf("updating verifier components for xcon %ld\n", XconPtrToId(p_xcon));
    PrepareVerifierComponents(p_xcon, NDS_UPDATE);
}

static void RemoveVerifierComponents(TEST_XCON     *p_xcon)
{
    PrepareVerifierComponents(p_xcon, NDS_REMOVE);
}

static char *AppendFileNameByStreamAndEncodingType(char             *extended_info,
                                                   TEST_STREAM_TYPE stream_type,
                                                   TEST_ENCODING_TYPE encoding_type)
{
    switch(stream_type)
    {
	case TEST_STREAM_TYPE_DSS:
	    strcat (extended_info, "dss.str");
	    break;

	case TEST_STREAM_TYPE_DSS_HD:
	    strcat (extended_info, "dsshd.str");
	    break;

	case TEST_STREAM_TYPE_ATSC_MPEG:
	case TEST_STREAM_TYPE_ATSC_AC3:
	    strcat (extended_info, "atsc.str");
	    break;

	case TEST_STREAM_TYPE_AVC:
	    if(encoding_type == TEST_ENCODING_TYPE_MPEG2)
	    {
		strcat (extended_info, "dvb2.str");
	    }
	    else
	    {
		strcat (extended_info, "dvb4.str");	
	    }
	    break;

	default:
	    strcat (extended_info, "undefined stream type");
	    break;
    }
    return extended_info;
}

static char *AppendDestFileName(char *extended_info,
                                const char *file_name)
{    
    return strcat(strcat(strcat(extended_info,
				" dest_file=\""),
			 file_name),
		  "\"");
}

static char *AppendSrcFileName(char       *extended_info,
                               const char *file_name)
{       
    return strcat(strcat(strcat(extended_info,
				" src_file=\""),
			 file_name),
		  "\"");
}

static char *AppendSpeed(char       *extended_info,
                         const int  speed)
{       
    char speed_str[MAX_DIGITS_IN_SPEED];
    sprintf(speed_str, "%d", speed);

    return strcat(strcat(strcat(extended_info,
				" speed=\""),
			 speed_str),
		  "\"");
}

static void StartLive(TEST_XCON *p_live)
{    
    if (startLiveDevices() != 0)
    {
	printf("start live failed\n");
	exit(1);
    }
}

/***********************************************************************************/
/** This function allows to create a new Local Playback                           **/
/***********************************************************************************/
TEST_XCON *CreateLocalPlayback(TEST_XCON *p_record)
{
    TEST_XCON *p_playback = NewXcon(MS_XCON_TYPE_LOCAL_PLAYBACK);
    
    if (p_record)   /* is playback of rb recording */
      {
        /* point from playback to recording rb */
        p_playback->p_rb_xcon = p_record;
        /* point from recording to playback */
        p_record->p_rb_xcon = p_playback;
        /* copy pmt data */
        p_playback->pmt = p_record->pmt;
        /* we already know the playback file name */
        p_playback->is_waiting_for_filename = XFALSE;
      }
    else /* not rb */
      {
        
#ifdef USE_HARD_CODED_PIDS
        p_playback->pmt.v_tpid = v_pid;
        p_playback->pmt.a_tpid = a_pid;
        p_playback->pmt.c_tpid = c_pid;
        p_playback->pmt.stream_type = stream_type;    
#endif
        
        ForegroundXcon = p_playback;
        
        p_playback->is_waiting_for_filename = XTRUE;
        RefreshMenu();
        
      }
    
    return p_playback;
}

static TEST_XCON *CreateServerPlayback()
{
    TEST_XCON *p_server = NewXcon(MS_XCON_TYPE_SERVER_PLAYBACK);
    p_server->is_waiting_for_filename = XTRUE;
    ForegroundXcon = p_server;
    RefreshMenu();
    return p_server;
}

static TEST_XCON *CreateClientPlayback()
{
    TEST_XCON *p_client = NewXcon(MS_XCON_TYPE_CLIENT_LIVE);
    /* need filename for determining packet size */
    p_client->is_waiting_for_filename = XTRUE;

#ifdef USE_HARD_CODED_PIDS
    p_client->pmt.v_tpid = v_pid;
    p_client->pmt.a_tpid = a_pid;
    p_client->pmt.c_tpid = c_pid;
    p_client->pmt.stream_type = stream_type;    
#endif

    ForegroundXcon = p_client;
    RefreshMenu();
    return p_client;
}


static TEST_XCON *CreateLocalRecord(TEST_XCON *p_live)
{
    TEST_XCON *p_record = NewXcon(MS_XCON_TYPE_LOCAL_RECORD);
    
    if (p_live)  /* copy pmt from live xcon, don't open tuners  */
    {
	/* set pointer from record to live */
	p_record->p_rb_xcon = p_live;
	/* and vice versa */
	p_live->p_rb_xcon = p_record;
	/* copy pmt from live */
	p_record->pmt = p_live->pmt;
    }
    else  /* need to open tuners */
    {
	ForegroundXcon = p_record;
	RefreshMenu(); /* waiting for channel choice */
    }
    
    if (openRecordDevices() != 0)
    {
	printf("open record devices failed\n");
	exit(1);
    }
    
    p_record->cw_state = E_TEST_CW_STATE_NOT_SET;
    p_record->is_scrambled = XFALSE;
    
    return p_record;
}

static void OpenLocalRecord(TEST_XCON *p_record, const char *dir)
{
    char extended_info[MAX_EXTENDED_INFO_LENGTH] = {0};
    char file_name[MAX_FILE_NAME];
    XTVFSSTATUS status;
    Nboolean    is_dir;
    
 
    /* append directory to base_dir */
    strcat(strcat(strcpy(file_name,BaseDir),"\\"),dir);
    /* create record directoty if necessary */
    status = XTVFS_IsDir(file_name, &is_dir);
    if (status == XTVFS_E_NOENT)
    {
	printf("directory %s doesn't exist, creating it\n", file_name);
	assert(XTVFS_MkDir(file_name) == XTVFS_SUCCEED);
    }
    else if (status == XTVFS_SUCCEED)
    {
	if (is_dir)
        {
	    printf("directory %s exist, using it\n", file_name);
        }
	else
        {
	    printf("a file by name %s exists, can't make dir\n", file_name);
	    assert(1);
        }
    }
    else
    {
	printf("IsDir failed with status %d\n", status);
	assert(1);
    }

    if (p_record->pmt.c_tpid)  /* is scrambled */
    {
	p_record->is_scrambled = XTRUE;
    }
    else
    {
	p_record->is_scrambled = XFALSE;
    }

    /* open file name */
    AppendFileNameByStreamAndEncodingType(
	strcat(file_name,"\\"),
	p_record->pmt.stream_type,
	p_record->pmt.encoding_type);
    
    if (HasRb(p_record)) /* keep rb file name */
    {
	strcpy (RbFile, file_name);
    }
    
    strcpy(extended_info, REC_EXT_INFO);   
    CreateSessionOpenItem(p_record,
                          AppendDestFileName(extended_info, file_name));
}

static void OpenLocalLive(TEST_XCON *p_live)
{
    TEST_EVENT event;

    if (! HasRb(p_live)) /* if tuner isn't already opened and prepared */
    {
	if (openAndConfigureTuningDevices(p_live->pmt.stream_type, 
					  p_live->pmt.frequency, 
					  p_live->pmt.symbol_rate) != 0)
        {
	    printf("open lnb and tuner failed\n");
	    exit(1);
        }
    }

    /* live always runs imemdiately when pmt data arrives */
    p_live->run_immediately = XTRUE;
    /* nothing to do */
    event.xcon = XconPtrToId(p_live);
    event.tag = E_TEST_EVENT_ITEM_STATE_CHANGED;
    event.state = MS_ITEM_OPENED;
    MS_PORT_PipeWrite(gPipeWriteFd, &event,
		      sizeof(TEST_EVENT));
}


static void OpenLocalPlayback(TEST_XCON *p_playback, const char *extended_info)
{
    /* lower flag */
    p_playback->is_waiting_for_filename = XFALSE;

    if (openDisplayDevices(p_playback->pmt.stream_type) != 0)
    {
	printf("open display devices failed\n");
	exit(1);
    }
    
    /* add file name */	
    CreateSessionOpenItem(p_playback, extended_info);
}

static void OpenServerPlayback(TEST_XCON *p_server, const char *extended_info)
{
    /* lower flag */
    p_server->is_waiting_for_filename = XFALSE;
#ifdef NET_LAYER_SML
    OpenSmlSessionServer(XconPtrToId(p_server));
#endif
    /* add file name */	
    CreateSessionOpenItem(p_server, extended_info);
}

static void OpenClientPlayback(TEST_XCON *p_client, const char *extended_info)
{    
    if (openDisplayDevices(p_client->pmt.stream_type) != 0)
    {
	printf("open display devices failed\n");
	exit(1);
    }		

#ifdef NET_LAYER_SML    
    if (SML_InitClient() != XSTATUS_OK)
    {
	printf("sml client init failed\n");
	exit(1);
    }
    if (SML_OpenSessionClient(XconPtrToId(p_client), 1, 7000) != XSTATUS_OK)
    {
	printf("sml open session client failed\n");
	exit(1);
    }
#endif

    CreateSessionOpenItem(p_client, extended_info);
}


static TEST_XCON *CreateLocalLive(TEST_XCON *p_record)
{
    TEST_XCON *p_live = NewXcon(MS_XCON_TYPE_LOCAL_LIVE);
    
    if (p_record) /* resuming live after review buffer playback */
    {
	/* set pointer from live to record */
	p_live->p_rb_xcon = p_record;
	/* and vice versa */
	p_record->p_rb_xcon = p_live;
	/* copy pmt data from rb recording */
	p_live->pmt = p_record->pmt;
    }
    else
    {
	ForegroundXcon = p_live;
	RefreshMenu(); /* waiting for channel choice */
    }
    return p_live;
}

static XBOOL HandleInitialKey(int ch)
{   
  int xcon_id;
  TEST_EVENT event;
  XBOOL recognized_key = XTRUE;
  
  switch(ch)
    {
    case USER_INPUT_KEY_NUMERIC_FIVE: /* bring item to foreground */
      xcon_id = ch - USER_INPUT_KEY_NUMERIC_ZERO; /**atoi(&ch[1]);**/
      if (xcon_id > 0 && xcon_id <= TEST_MAX_XCONS &&
          Xcons[xcon_id].state != MS_ITEM_STATE_INVALID)
        {
          ForegroundXcon = XconIdToPtr(xcon_id);
          RefreshMenu();
        }
      else
        {
          printf("can't bring xcon %d to foreground\n", xcon_id);
          RefreshMenu();
        }
      break;
      
    case USER_INPUT_KEY_NUMERIC_ZERO: /* open local play */
      CreateLocalPlayback(XNULL);
      break;
      
    case USER_INPUT_KEY_NUMERIC_ONE: /* open server */
      CreateServerPlayback();
      break;
      
    case USER_INPUT_KEY_NUMERIC_TWO: /* open client */
      CreateClientPlayback();
      break;
      
    case USER_INPUT_KEY_NUMERIC_THREE: /* open local record */
      CreateLocalRecord(XNULL);
      break;	    
      
    case USER_INPUT_KEY_NUMERIC_FOUR: /* view local live */
      CreateLocalLive(XNULL);	    
      break;
      
    case USER_INPUT_KEY_NUMERIC_NINE: /* exit */
      event.tag = E_TEST_EVENT_EXIT;
      MS_PORT_PipeWrite(gPipeWriteFd, &event, 
                        sizeof(TEST_EVENT));
      break;
      
    default:
      printf("'%d' is an invalid command, try again\n", ch);
      recognized_key = XFALSE;
      break;
    }
  return recognized_key;
}

void CloseLiveItem(TEST_XCON *p_live)
{
    TEST_EVENT event;

    /* close live devices */
    CloseLocalLive(p_live);

    event.xcon = XconPtrToId(p_live);
    event.tag = E_TEST_EVENT_ITEM_STATE_CHANGED;
    event.state = MS_ITEM_CLOSED;
    MS_PORT_PipeWrite(gPipeWriteFd, &event,
		      sizeof(TEST_EVENT));
}


static void CloseItem(TEST_XCON *p_xcon)
{
    /* live xcon doesn't involve media streamer, just send a closed event */
    if (p_xcon->type == MS_XCON_TYPE_LOCAL_LIVE)
    {
	CloseLiveItem(p_xcon);
    }
    else /* all other types go through mediastreamer */
    {	
	MS_CloseItem(XconPtrToId(p_xcon));
    }
}

static XBOOL HandleGeneralOpenedKey(TEST_XCON *p_xcon,
                                    int       ch)
{
    XBOOL      recognized_key = XTRUE;
    
    switch(ch)
    {
	case USER_INPUT_KEY_NUMERIC_FIVE: /* run item */
	    MS_RunItem(XconPtrToId(p_xcon));
	    break;
	    
	case USER_INPUT_KEY_NUMERIC_THREE: /* get current speed */
	    MS_GetSpeed(XconPtrToId(p_xcon));
	    break;
		    
	case USER_INPUT_KEY_NUMERIC_ONE:  /* get current position */
	    MS_GetPosition(XconPtrToId(p_xcon));
	    break;

	case  USER_INPUT_KEY_NUMERIC_NINE: /* close item */
	    CloseItem(p_xcon);	    
	    break;
	
	case USER_INPUT_KEY_NUMERIC_SEVEN: /* send this item to background */
	    ForegroundXcon = XNULL;;
	    RefreshMenu();
	    break;
	    
	default:
	    printf("'%d' is an invalid command, try again\n", ch);
	    recognized_key = XFALSE;
	    break;
    }
    return recognized_key;
}

static char *CreatePmtString(char *pmt_string, const TEST_PMT_DATA *p_pmt)
{
    if (p_pmt->c_tpid)
    {
	sprintf(pmt_string, "v_tpid=(%d), a_tpid=(%d), c_tpid=(%d), s_type=(%s), e_type=(%s)",
		p_pmt->v_tpid, p_pmt->a_tpid, p_pmt->c_tpid,
		(p_pmt->stream_type == TEST_STREAM_TYPE_DSS?"dss":
		 p_pmt->stream_type == TEST_STREAM_TYPE_DSS_HD?"dsshd":
		 p_pmt->stream_type == TEST_STREAM_TYPE_ATSC_MPEG?"atscm":
		 p_pmt->stream_type == TEST_STREAM_TYPE_ATSC_AC3?"atsca":
		 p_pmt->stream_type == TEST_STREAM_TYPE_AVC?"dvb4":
		 "ERROR - unknown stream type"),
		(p_pmt->encoding_type == TEST_ENCODING_TYPE_MPEG2?"mpeg2":
		 p_pmt->encoding_type == TEST_ENCODING_TYPE_MPEG4?"mpeg4":
		 "ERROR - unknown encoding type"));
    }
    else
    {
	sprintf(pmt_string, "v_tpid=(%d), a_tpid=(%d), s_type=(%s), e_type=(%s) ",
		p_pmt->v_tpid, p_pmt->a_tpid,
		(p_pmt->stream_type == TEST_STREAM_TYPE_DSS?"dss":
		 p_pmt->stream_type == TEST_STREAM_TYPE_DSS_HD?"dsshd":
		 p_pmt->stream_type == TEST_STREAM_TYPE_ATSC_MPEG?"atscm":
		 p_pmt->stream_type == TEST_STREAM_TYPE_ATSC_AC3?"atsca":
		 p_pmt->stream_type == TEST_STREAM_TYPE_AVC?"dvb4":
		 "ERROR - unknown stream type"),
		(p_pmt->encoding_type == TEST_ENCODING_TYPE_MPEG2?"mpeg2":
		 p_pmt->encoding_type == TEST_ENCODING_TYPE_MPEG4?"mpeg4":
		 "ERROR - unknown encoding type"));	
    }
    return pmt_string;
}

static void SavePmtData(TEST_XCON *p_record)
{
    XDEBUG_DEFINE_FUNC_INFO("SavePmtData");
    char   pmt_string[MAX_PMT_SIZE];
    
    printf("saving pmt data string \"%s\" for xcon %ld\n",
	   CreatePmtString(pmt_string, &p_record->pmt),
	   XconPtrToId(p_record));
    XDEBUG_CHECK_ABORT(MS_StoreRecordingPrivateData(XconPtrToId(p_record),
						    strlen(pmt_string)+1,
						    pmt_string) == MS_STATUS_OK);
}


static void ConfigureLiveDevicesAndRunItem(TEST_XCON *p_live)
{
    TEST_EVENT event;
    
    if (openLiveDevices(p_live->pmt.v_tpid, p_live->pmt.a_tpid,
			p_live->pmt.stream_type) != 0)
    {
	printf("open live failed\n");
	exit(1);
    }

    if (p_live->pmt.c_tpid)  /* is scrambled */
    {
	AddVerifierComponents(p_live);
    }    
    
    StartLive(p_live);
    event.xcon = XconPtrToId(p_live);
    event.tag = E_TEST_EVENT_ITEM_STATE_CHANGED;
    event.state = MS_ITEM_RUNNING;
    MS_PORT_PipeWrite(gPipeWriteFd, &event,
		      sizeof(TEST_EVENT));
}


static void ConfigurePlaybackDevicesAndRunItem(TEST_XCON *p_playback)
{
  attachAndConfigurePlaybackDevices(p_playback->pmt.v_tpid,
				      p_playback->pmt.a_tpid,
				      p_playback->pmt.stream_type);

    if (p_playback->pmt.c_tpid)  /* is scrambled */
    {
      AddVerifierComponents(p_playback);
    }    
    MS_RunItem(XconPtrToId(p_playback));
}

static void SavePmtDataConfigureAndRunRecordItem(TEST_XCON *p_record)
{
    SavePmtData(p_record);
    if (attachAndConfigureRecordDevices(p_record->pmt.v_tpid,
					p_record->pmt.a_tpid,
					p_record->pmt.stream_type) != 0)
    {
	printf("attachAndConfigureRecordDevices\n");
	exit(1);
    }
    
    if(p_record->is_scrambled)
    {
	AddVerifierComponents(p_record);
	
	p_record->cw_state = E_TEST_CW_STATE_PENDING;
    }
    else /* not scrambled */
    {
	MS_RunItem(XconPtrToId(p_record));
    }
}

static void HandlePmtUpdated(TEST_XCON     *p_xcon,
                             TEST_PMT_DATA *p_pmt)
{
    XDEBUG_DEFINE_FUNC_INFO("HandlePmtUpdated");

    if (p_xcon->ignore_pmt_updates)
    {
	return;
    }

    p_xcon->pmt = *p_pmt; /* save data */
    
    switch (p_xcon->type)
    {
    case MS_XCON_TYPE_LOCAL_PLAYBACK:
      /* assert that filename coincides with pmt stream data */
      XDEBUG_ASSERT(p_xcon->pmt.stream_type == p_pmt->stream_type);

      HandleLocalPlaybackPmtUpdated(p_xcon);
      break;
      
    case MS_XCON_TYPE_CLIENT_LIVE:	    
    case MS_XCON_TYPE_CLIENT_PLAYBACK:
      /* assert that filename coincides with pmt stream data */
      XDEBUG_ASSERT(p_xcon->pmt.stream_type == p_pmt->stream_type);
      
      HandleClientPlaybackPmtUpdated(p_xcon);
      break;
      
    case MS_XCON_TYPE_LOCAL_RECORD:
      HandleLocalRecordPmtUpdated(p_xcon);
      break;
      
    case MS_XCON_TYPE_LOCAL_LIVE:
      HandleLocalLivePmtUpdated(p_xcon);
      break;
      
    case MS_XCON_TYPE_SERVER_PLAYBACK:
      /* assert that filename coincides with pmt stream data */
      XDEBUG_ASSERT(p_xcon->pmt.stream_type == p_pmt->stream_type);
      
      HandleServerPlaybackPmtUpdated(p_xcon);
      break;
      
    default:
      XDEBUG_ASSERT("setting tpid for other xcon types not supported");
      break;
    }
}

static void HandleCwUpdated(TEST_XCON     *p_xcon, 
                            XBOOL view_cw_valid, 
                            XBOOL rec_cw_valid)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleCwUpdated");

    switch(p_xcon->cw_state)
    {
	case E_TEST_CW_STATE_NOT_SET:
	    p_xcon->cw_state = E_TEST_CW_STATE_SET;
	    p_xcon->view_cw_valid = view_cw_valid;
	    p_xcon->rec_cw_valid = rec_cw_valid;
	    break;

	case E_TEST_CW_STATE_PENDING:
	    p_xcon->cw_state = E_TEST_CW_STATE_SET;
	    p_xcon->view_cw_valid = view_cw_valid;
	    p_xcon->rec_cw_valid = rec_cw_valid;	    
	    if(rec_cw_valid)
	    {		
		MS_RunItem(XconPtrToId(p_xcon));
	    }
	    break;

	case E_TEST_CW_STATE_SET:
	    p_xcon->view_cw_valid = view_cw_valid;
	    p_xcon->rec_cw_valid = rec_cw_valid;	    
	    break;

	default:
	    XDEBUG_ASSERT_ZERO("not implemented for this cw state");
	    break;
    }   
}

static void HandleLocalLivePmtUpdated(TEST_XCON *p_live)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleLocalLivePmtUpdated");
    XDEBUG_ASSERT(p_live->state == MS_ITEM_CLOSED);
    OpenLocalLive(p_live);
}

static void HandleLocalPlaybackPmtUpdated(TEST_XCON *p_playback)
{
    if (p_playback->state == MS_ITEM_RUNNING)
    {
	/* in future, pids should be re-set at this point */
	printf("Ignoring changing of pmt during playback\n");
	RefreshMenu();
    }
    else if (p_playback->state == MS_ITEM_OPENED &&
	     p_playback->run_immediately)   /* run immediately */
    {
	p_playback->run_immediately = XFALSE;
	printf("\npmt data arrived, running item...\n");
	ConfigurePlaybackDevicesAndRunItem(p_playback);
    }
    else
    {
	RefreshMenu();
    }
}

static void HandleLocalRecordPmtUpdated(TEST_XCON *p_record)
{
    if (p_record->state == MS_ITEM_CLOSED)
    {
	if (openAndConfigureTuningDevices(p_record->pmt.stream_type,
					  p_record->pmt.frequency, 
					  p_record->pmt.symbol_rate) != 0)
        {
	    printf("open lnb and tuner failed\n");
	    exit(1);
        }
	OpenLocalRecord(p_record, LAST_RECORDED_DIR);
    }
    else if (p_record->state == MS_ITEM_OPENED)
    {
	if (p_record->pmt.c_tpid)  /* is scrambled */
        {
	    UpdateVerifierComponents(p_record);
        }
	RefreshMenu();
    }
}

static void HandleServerPlaybackPmtUpdated(TEST_XCON *p_server)
{
    if (p_server->pmt.c_tpid) /* is scrambled */
    {
	printf("\n\nscrambled server playback not supported, closing item...\n\n");
	CloseItem(p_server);
    }
    else
    {
	RefreshMenu();
    }
}

static void HandleClientPlaybackPmtUpdated(TEST_XCON *p_client)
{
    if (p_client->state == MS_ITEM_RUNNING)
    {
	/* in future, pids should be re-set at this point */
	printf("Ignoring changing of pmt during playback\n");
	RefreshMenu();
    }
    else
    {
	if (p_client->pmt.c_tpid) /* scrambled (not supported) */
        {
	    printf("\n network playback of scrambled content not supported, closing item...\n");
	    CloseItem(p_client);
        }
	else
        {
	    if (p_client->state == MS_ITEM_OPENED &&
		p_client->run_immediately)   /* run immediately */
            {
		p_client->run_immediately = XFALSE;
		printf("\npmt data arrived, running item...\n");
		ConfigurePlaybackDevicesAndRunItem(p_client);
            }	
	    else
            {
		RefreshMenu();
            }
        }
    }
}



static XBOOL HandleChooseFromGrid(TEST_XCON *p_xcon,
                                  int       ch)
{
    TEST_EVENT event;
    int i = (ch -  USER_INPUT_KEY_NUMERIC_ZERO); /**atoi(ch);**/
   
    /** TBD JMR : remove this stub **/
    printf ("-I : **************** HandleChooseFromGrid I value  = %d\n", i);
    if (i > 9)
    {
	while (1);
    }
  
    /* check that it's in range */
    if (i > 0 && i < NUM_CHANNELS+1)
    {
	event.tag = E_TEST_EVENT_PMT_UPDATED;
	event.pmt = TEST_CHAIN_Grid[i].pmt;
	event.xcon = XconPtrToId(p_xcon);
	MS_PORT_PipeWrite(gPipeWriteFd, &event,
			  sizeof(TEST_EVENT));
	return XTRUE;
    }
    else
    {
	return XFALSE;
    }
}

static XBOOL HandleRecordOpenedKey(TEST_XCON *p_record,
                                   int        ch)
{
    if (ch ==  USER_INPUT_KEY_NUMERIC_FIVE) /* need to do some stuff before running */
    {
	SavePmtDataConfigureAndRunRecordItem(p_record);
	return XTRUE;
    }		
    else if (ch ==  USER_INPUT_KEY_NUMERIC_ONE)
    {
	TEST_EVENT event;
	event.tag = E_TEST_EVENT_PMT_UPDATED;
	event.xcon = XconPtrToId(p_record);
	event.pmt = p_record->pmt; /* for test's sake, just re-use the same data */
	MS_PORT_PipeWrite(gPipeWriteFd, &event,
			  sizeof(TEST_EVENT));
	return XTRUE;
    }
    else
    {
	return HandleGeneralOpenedKey(p_record, ch);
    }
}


static XBOOL HandleClientPlaybackOpenedKey(TEST_XCON *p_client,
                                           int       ch)
{
    /* first check if we are waiting for input regarding netsrc */
    switch (ch)
    {	
	case  USER_INPUT_KEY_NUMERIC_FIVE: /* need to do some stuff before running */	    
	    
 	    if (IsPmtDataMissing(p_client)) /* can't start playback */
 	    {
 		if (! p_client->run_immediately)
 		{
 		    /* raise flag, but don't run.
 		       Soon PMT should arrive and trigger the run */
 		    p_client->run_immediately = XTRUE;
 		    printf("waiting for PMT data, in order to run item\n");
 		}
 		else
 		{
 		    return XFALSE;
 		}
 	    }
 	    else
 	    {
 		ConfigurePlaybackDevicesAndRunItem(p_client);	    
 	    }
 	    return XTRUE;
 	    break;
 	    
 	default:
 	    /* all other cases are dealt with as usual */
 	    return HandleGeneralOpenedKey(p_client, ch);
 	    break;
    }
    return XFALSE;
}

static XBOOL HandleLiveOpenedKey(TEST_XCON *p_live,
                                 int       ch)
{
    if(IsPmtDataMissing(p_live))
    {
	return HandleChooseFromGrid(p_live, ch);
    }
    else
    {
	if (ch == USER_INPUT_KEY_NUMERIC_FIVE)
        {
	    ConfigureLiveDevicesAndRunItem(p_live);
	    return XTRUE;
        }	
	else
        {
	    return HandleGeneralOpenedKey(p_live, ch);
        }
    }
}

#ifdef NET_LAYER_SML
static void OpenSmlSessionServer(XCONNECTION xcon_id)
{
    XDEBUG_DEFINE_FUNC_INFO("OpenSmlSessionServer");

    XDEBUG_CHECK_ABORT(CONFIG_MGR_GetValueStr("ClientIP", ClientIP)
		       == MS_STATUS_OK);
  
    if (SML_InitServer() != XSTATUS_OK)
    {
	printf("sml server init failed\n");
	exit(1);
    }
    
  
    if (SML_OpenSessionServer(xcon_id, xcon_id, (XUCHAR*)ClientIP, 7000) != XSTATUS_OK)
    {
	printf("sml open server session failed\n");
	exit(1);
    }   
}
#endif

static TEST_STREAM_TYPE GetStreamTypeByFileName(const char *filename)
{
    if (strstr(filename, "dsshd"))
    {
	return TEST_STREAM_TYPE_DSS_HD;
    }
    else if (strstr(filename, "dss"))
    {
	return TEST_STREAM_TYPE_DSS;
    }
    else if (strstr(filename, "atsc"))
    {
	return TEST_STREAM_TYPE_ATSC_MPEG;
    }
    else if (strstr(filename, "atsc"))
    {
	return TEST_STREAM_TYPE_ATSC_AC3;
    }
    else if (strstr(filename, "dvb2"))
    {
	return TEST_STREAM_TYPE_AVC;
    }   
    else if (strstr(filename, "dvb4"))
    {
	return TEST_STREAM_TYPE_AVC;
    }   
    else
    {
	printf("file must be called dss.str or atsc.str or dvb2.str or dvb4.str!\n");
	return TEST_STREAM_TYPE_INVALID;
    }
}

static TEST_ENCODING_TYPE GetEncodingTypeByFileName(const char *filename)
{
    if (strstr(filename, "dss"))
    {
	return TEST_ENCODING_TYPE_MPEG2;
    }
    else if (strstr(filename, "dsshd"))
    {
	return TEST_ENCODING_TYPE_MPEG2;
    }
    else if (strstr(filename, "atsc"))
    {
	return TEST_ENCODING_TYPE_MPEG2;
    }
    else if (strstr(filename, "atsc"))
    {
	return TEST_ENCODING_TYPE_MPEG2;
    }
    else if (strstr(filename, "dvb2"))
    {
	return TEST_ENCODING_TYPE_MPEG2;
    }
    else if (strstr(filename, "dvb4"))
    {
	return TEST_ENCODING_TYPE_MPEG4;
    }   
    else
    {
	printf("file must be called dss.str or atsc.str or dvb2.str or dvb4.str!\n");
	return TEST_STREAM_TYPE_INVALID;
    }
}	       

static XBOOL HandleChooseFromCatalog(TEST_XCON *p_xcon,
                                     int       ch)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleChooseFromCatalog");
    int num_recordings = sizeof(Catalog)/sizeof(Catalog[0]);

    int i = ch -  USER_INPUT_KEY_NUMERIC_ZERO; /**atoi(ch);**/

    char extended_info[MAX_EXTENDED_INFO_LENGTH] = {0};
    char file_name[MAX_FILE_NAME];
    char temp_name[MAX_FILE_NAME];
    int is_dir = XFALSE;
  
    /* check that it's in range */
    if (i > 0 && i < num_recordings)
    {
	/* try to open a preparation file */

	/* check if catalog entry is dir */
      memset(temp_name, 0, MAX_FILE_NAME);
      strcat(strcpy(temp_name, BaseDir),"\\");
      strcat(temp_name, Catalog[i].file_name);
      if (Catalog[i].file_name[strlen(Catalog[i].file_name)-1] != '\\')
        {
          strcat(temp_name, "\\");
        }
      
      XTVFS_IsDir(temp_name, &is_dir);
      if (is_dir)
        {
          strcat(temp_name, TEST_CHAIN_CONFIG_FILE_NAME);	
        }
      else
        {
          char *p_dir_end = strrchr(Catalog[i].file_name, '\\');
          if (p_dir_end)
            {
              memset(temp_name, 0, MAX_FILE_NAME);
              strcat(strcpy(temp_name, BaseDir),"\\");
              strncat(temp_name, Catalog[i].file_name, p_dir_end-Catalog[i].file_name+1);
              strcat(temp_name, TEST_CHAIN_CONFIG_FILE_NAME);	
            }	    	    
        }
	
	/* if there is a config file, use it */
	if (ReadTestChainCfg(temp_name, temp_name, p_xcon))
        {
          memset(file_name, 0, MAX_FILE_NAME);

          /* create the path to the stream file */
          strcat(strcpy(file_name, BaseDir),"\\");
          strcat(file_name, Catalog[i].file_name);
          if (is_dir)
            {		
              strcat(file_name, "\\");
              strcat(file_name, temp_name);
            }
        }
	else
   {
	    if (is_dir)
       {
         XDEBUG_ASSERT_ZERO("Entry is not a stream file. It is a directory");
       }
	    /* set pmt stream type */
	    p_xcon->pmt.stream_type = GetStreamTypeByFileName(Catalog[i].file_name);
	    XDEBUG_ASSERT(p_xcon->pmt.stream_type != TEST_STREAM_TYPE_INVALID);
	    p_xcon->pmt.encoding_type = GetEncodingTypeByFileName(Catalog[i].file_name);
	    XDEBUG_ASSERT(p_xcon->pmt.encoding_type != TEST_ENCODING_TYPE_INVALID);
	    memset(file_name, 0, MAX_FILE_NAME);
	    strcat(strcat(strcpy(file_name, BaseDir),"\\"), Catalog[i].file_name);	
        }

	switch (p_xcon->type)
   {
   case MS_XCON_TYPE_LOCAL_PLAYBACK:
     /* lower flag */
     OpenLocalPlayback(p_xcon,
                       AppendSrcFileName(extended_info,
                                         file_name));
     break;
     
   case MS_XCON_TYPE_SERVER_LIVE:
   case MS_XCON_TYPE_SERVER_PLAYBACK:
     /* 		if (p_xcon->pmt.stream_type == */
     /* 		    TEST_STREAM_TYPE_ATSC) /\* atsc (not supported) *\/ */
     /* 		{ */
     /* 		    printf("\n network playback of atsc content not supported\n"); */
     /* 		    FreeXcon(p_xcon); */
		/* 		} */
		/* 		else */
		/* 		{ */
     OpenServerPlayback(p_xcon,
                        AppendSrcFileName(extended_info,
                                          file_name));
     /* 		} */
     break;
     
   case MS_XCON_TYPE_CLIENT_PLAYBACK:
   case MS_XCON_TYPE_CLIENT_LIVE:

     /* 		if (p_xcon->pmt.stream_type == */
     /* 		    TEST_STREAM_TYPE_ATSC) /\* atsc (not supported) *\/ */
     /* 		{ */
     /* 		    printf("\n network playback of atsc content not supported\n"); */
     /* 		    FreeXcon(p_xcon); */
     /* 		} */
     /* 		else */
     /* 		{ */
     p_xcon->is_waiting_for_filename = XFALSE;
     p_xcon->is_client_waiting_for_net_sources = XTRUE;
     RefreshMenu();
     
     /* 		} */
     break;
   default:
     XDEBUG_ASSERT_ZERO("this xcon type not supported");
     break;
   }	
	return XTRUE;
    }
    else
    {
	return XFALSE;
    }
}

static XBOOL HandleChooseNetSrcs(TEST_XCON *p_xcon,
				 int      ch)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleChooseNetSrcs");
    int num_net_srcs = sizeof(NetSrcs)/sizeof(NetSrcs[0]);
    int i = ch - USER_INPUT_KEY_NUMERIC_ZERO ;
    	
    /* check that it's in range */
    if (i > 0 && i <= num_net_srcs)
    {
      switch (p_xcon->type)
        {
        case MS_XCON_TYPE_CLIENT_LIVE:
        case MS_XCON_TYPE_CLIENT_PLAYBACK:
          p_xcon->is_client_waiting_for_net_sources = XFALSE;
          OpenClientPlayback(p_xcon, NetSrcs[i-1]);
          break;
        default:
          XDEBUG_ASSERT_ZERO("this xcon type not supported");
          return XFALSE;
          break;
        }	
      return XTRUE;
    }
    else
      {
        return XFALSE;
      }
    
}

static XBOOL HandleKeyStoreAtClosedState(TEST_XCON *p_xcon,
					 int ch)

{
    XDEBUG_DEFINE_FUNC_INFO("HandleKeyStoreAtClosedState");

    switch (p_xcon->type)
    {
	case MS_XCON_TYPE_LOCAL_LIVE:
	case MS_XCON_TYPE_LOCAL_RECORD:
	    XDEBUG_ASSERT(IsPmtDataMissing(p_xcon));
	    /* need channel/pmt data */
	    return HandleChooseFromGrid(p_xcon, ch);
	    break;
	    
	case MS_XCON_TYPE_LOCAL_PLAYBACK:
	case MS_XCON_TYPE_SERVER_PLAYBACK:
	    return HandleChooseFromCatalog(p_xcon, ch);
	    break;
	    
	case MS_XCON_TYPE_CLIENT_LIVE:
 	case MS_XCON_TYPE_CLIENT_PLAYBACK:
 	    if (p_xcon->is_client_waiting_for_net_sources)
 		return HandleChooseNetSrcs(p_xcon, ch);
 	    else
        return HandleChooseFromCatalog(p_xcon, ch);
 	    break;
 	    
	default:
	    XDEBUG_ASSERT_ZERO("this xcon type not supported");
	    return XFALSE;
	    break;
    }
}


static XBOOL HandleKeyStoreAtOpenedState(TEST_XCON *p_xcon,
					 int  ch)
{
    switch(p_xcon->type)
    {
	case MS_XCON_TYPE_LOCAL_RECORD:
	    return HandleRecordOpenedKey(p_xcon, ch);
	    break;
	    
	case MS_XCON_TYPE_LOCAL_PLAYBACK:
	case MS_XCON_TYPE_SERVER_PLAYBACK:
	    return HandleServerOpenedKey(p_xcon, ch);
	    break;
	case MS_XCON_TYPE_CLIENT_LIVE:
	case MS_XCON_TYPE_CLIENT_PLAYBACK:
	    return HandleClientPlaybackOpenedKey(p_xcon, ch);
	    break;

	case MS_XCON_TYPE_LOCAL_LIVE:
	    return HandleLiveOpenedKey(p_xcon, ch);
	    break;
	    
	default:
	    return HandleGeneralOpenedKey(p_xcon, ch);
	    break;
    }
}

static XBOOL HandleServerOpenedKey(TEST_XCON *p_xcon,
                                   int  ch)
{
    XBOOL      recognized_key = XTRUE;

    if (p_xcon->is_server_waiting_for_speed)
    {
	recognized_key = HandleSetSpeed(p_xcon, ch);
    }
    else if (p_xcon->is_server_waiting_for_position)
    {
	recognized_key = HandleSetPosition(p_xcon, ch);
    }
    else if (ch ==  USER_INPUT_KEY_NUMERIC_FOUR) /* set position request */
    {
	p_xcon->is_server_waiting_for_position = XTRUE;
	RefreshMenu();	
    }
    else if (ch ==  USER_INPUT_KEY_NUMERIC_SIX) /* set speed request */
    {
	p_xcon->is_server_waiting_for_speed = XTRUE;
	RefreshMenu();
    }
    else if (ch ==  USER_INPUT_KEY_NUMERIC_FIVE) /* need to do some stuff before running */
    {
	if (IsPmtDataMissing(p_xcon)) /* can't start playback */
        {
	    if (! p_xcon->run_immediately)
            {
		/* raise flag, but don't run. Soon PMT should arrive and
		   trigger the run */
		p_xcon->run_immediately = XTRUE;
		printf("waiting for PMT data, in order to run item\n");		
            }
	    else
            {
		recognized_key = XFALSE;
            }
        }
	else
        {
	    ConfigurePlaybackDevicesAndRunItem(p_xcon);	    
        }
    }
    else
    {
	/* all other cases are dealt with as usual */
	recognized_key = HandleGeneralOpenedKey(p_xcon, ch);
    }

    return recognized_key;
}
			
static XBOOL HandleServerPlaybackRunningKey(TEST_XCON *p_xcon,
                                            int       ch)
{
    XBOOL      recognized_key = XTRUE;

    if (p_xcon->is_server_waiting_for_speed)
    {
	recognized_key = HandleSetSpeed(p_xcon, ch);
    }
    else if (p_xcon->is_server_waiting_for_position)
    {
	recognized_key = HandleSetPosition(p_xcon, ch);
    }
    else
    {
	switch(ch)
        {
	    case  USER_INPUT_KEY_NUMERIC_FOUR: /* set position request */
		p_xcon->is_server_waiting_for_position = XTRUE;
		RefreshMenu();
		break;
		
	    case  USER_INPUT_KEY_NUMERIC_SIX: /* set speed request */
		p_xcon->is_server_waiting_for_speed = XTRUE;
		RefreshMenu();
		break;
		
	    case  USER_INPUT_KEY_NUMERIC_TWO: /* advance frame request */
		/* forward 1 frame */
		MS_AdvanceFrames(XconPtrToId(p_xcon), XTRUE, 1);
		break;
		
          
	    case  USER_INPUT_KEY_NUMERIC_THREE: /* get current speed */
       MS_GetSpeed(XconPtrToId(p_xcon));
		break;
          
	    case  USER_INPUT_KEY_NUMERIC_ONE:  /* get current position */
		MS_GetPosition(XconPtrToId(p_xcon));
		break;
          
	    case USER_INPUT_KEY_NUMERIC_NINE: /* close item request */
		CloseItem(p_xcon);
		break;

	    case USER_INPUT_KEY_NUMERIC_SEVEN: /* send this item to background */
		ForegroundXcon = XNULL;;
		RefreshMenu();
		break;

	    default:
		printf("'%d' is an invalid command, try again\n", ch);
		recognized_key = XFALSE;
		break;
        }
    }
    return recognized_key;
}


static XBOOL ParseIpAndPort(_in_ const char            	*p_begin,
                            _in_ int        		 len,
                            _out_ char      		*ip_address,
                            _out_ unsigned short 	*p_port_num)
{    
    XDEBUG_DEFINE_FUNC_INFO("ParseIpAndPort");
    int addr_len;
    
    /* find colon which separates ip_address from port number */
    char *p_temp = strchr(p_begin, ':');
    /* make sure it exists */
    if ((p_temp == NULL) || ((p_temp-p_begin) > len))
    {
	XDEBUG_ASSERT_ZERO("missing colon ':' in IP address");
	return XFALSE;
    }
    /* keep length of ip address */
    addr_len = p_temp-p_begin;
    /* copy ip address into extended params struct */
    strncpy (ip_address, p_begin, addr_len);
    ip_address[addr_len] = '\0'; /* null terminate */
    /* set p_begin to point to begining of port number */
    p_begin = p_temp+1;
    /* update length of string */
    len = len - addr_len - 1 - 1; /* 1 for the colon, 1 for the newline */
    *p_port_num = (XUSHORT)strtol(p_begin, &p_temp, 10);
    XDEBUG_ASSERT(p_temp == p_begin + len); /* assert it's number */

    return XTRUE;
}

static XBOOL HandleClientRunningKey(TEST_XCON *p_client,
                                    int       ch)
{
    XBOOL      recognized_key = XTRUE;
    
    switch(ch)
    {

	case USER_INPUT_KEY_NUMERIC_NINE: /* close item request */
	    CloseItem(p_client);
	    break;

	case USER_INPUT_KEY_NUMERIC_SEVEN: /* send this item to background */
	    ForegroundXcon = XNULL;;
	    RefreshMenu();
	    break;

	default:
	    printf("'%d' is an invalid command, try again\n", ch);
	    recognized_key = XFALSE;
	    break;
    }
    
    return recognized_key;
}


static XBOOL HandleLiveNoRbRunningKey(TEST_XCON *p_live,
                                      int       ch)
{
    XBOOL        recognized_key = XTRUE;   
    
    switch(ch)
    {
	case USER_INPUT_KEY_NUMERIC_FIVE: /* begin recording RB */
	    OpenLocalRecord(CreateLocalRecord(p_live), RB_DIR);
	    break;
	    
	case USER_INPUT_KEY_NUMERIC_NINE: /* close item request */	    
	    CloseItem(p_live);
	    break;

	case USER_INPUT_KEY_NUMERIC_SEVEN: /* send this item to background */
	    ForegroundXcon = XNULL;;
	    RefreshMenu();
	    break;

	default:
	    printf("'%d' is an invalid command, try again\n", ch);
	    recognized_key = XFALSE;
	    break;
    }
    
    return recognized_key;
}

static void CloseLocalLive(TEST_XCON *p_live)
{
    /* close the live */
    if (closeLiveDevices(p_live->pmt.stream_type,!HasRb(p_live)) != 0)
    {
	printf("close live failed\n");
	exit(1);
    }
}

static void StopLiveAndBeginPlaybackOfRb(TEST_XCON  *p_live,
                                         int        speed)
{
    char extended_info[MAX_EXTENDED_INFO_LENGTH] = {0};
    /* get record rb xcon */
    TEST_XCON  *p_record = p_live->p_rb_xcon;
    /* create playback based on recording pmt */
    TEST_XCON  *p_playback = CreateLocalPlayback(p_record);
    /* point record to the new playback xcon */
    p_record->p_rb_xcon = p_playback;
    /* keep speed */
    p_playback->speed = speed;
    /* stop live xconnection, and close display
       (don't touch tuners because still points to record) */
    CloseItem(p_live);
    
    /* open playback */
    OpenLocalPlayback(p_playback,
		      AppendSrcFileName(extended_info,
					RbFile));
}

static XBOOL HandleLiveWithRbRunningKey(TEST_XCON *p_live,
                                        int       ch)
{
    XBOOL        recognized_key = XTRUE;   

    switch(ch)
    {
	case USER_INPUT_KEY_NUMERIC_ZERO: /* live pause */	    
	    StopLiveAndBeginPlaybackOfRb(p_live, 0);
	    break;
	    
	case USER_INPUT_KEY_NUMERIC_FIVE: /* live rewind */
	    StopLiveAndBeginPlaybackOfRb(p_live, LIVE_REWIND_SPEED);
	    break;

	case USER_INPUT_KEY_NUMERIC_NINE: /* close item request */
	    /* /\* close rb record (won't touch tuners */
	    /* 	       because record still points to live) *\/ */
	    /* 	    CloseItem(p_live->p_rb_xcon); */
	    /* 	    /\* remove pointer from live to record *\/ */
	    /* 	    p_live->p_rb_xcon = XNULL; */
	    
	    /* close live (will also close tuners
	       because live doesn't point to record) */
	    CloseItem(p_live); 
	    break;

	case USER_INPUT_KEY_NUMERIC_SEVEN: /* send this item to background */
	    ForegroundXcon = XNULL;;
	    RefreshMenu();
	    break;

	default:
	    printf("'%d' is an invalid command, try again\n", ch);
	    recognized_key = XFALSE;
	    break;
    }
    
    return recognized_key;
}


static XBOOL HandleRecordRunningKey(TEST_XCON *p_record,
                                    int       ch)
{
    XBOOL      recognized_key = XTRUE;
    
    switch(ch)
    {
	case  USER_INPUT_KEY_NUMERIC_FIVE : /* save PMT data */
	    SavePmtData(p_record);
	    break;
	    
	case  USER_INPUT_KEY_NUMERIC_NINE : /* close item */		
	    CloseItem(p_record);
	    break;
	    
	case  USER_INPUT_KEY_NUMERIC_SEVEN: /* send this item to background */
	    ForegroundXcon = XNULL;;
	    RefreshMenu();
	    break;

	default:
	    printf("'%d' is an invalid command, try again\n", ch);
	    recognized_key = XFALSE;
	    break;
    }
    
    return recognized_key;
}

static XBOOL HandleKeyStoreAtRunningState(TEST_XCON *p_xcon,
					  int       ch)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleKeyStoreAtRunningState");
    
    switch(p_xcon->type)
    {
	case MS_XCON_TYPE_LOCAL_RECORD:
	    return HandleRecordRunningKey(p_xcon, ch);
	    break;
	    
	case MS_XCON_TYPE_LOCAL_PLAYBACK:	    
	case MS_XCON_TYPE_SERVER_PLAYBACK:
	    return HandleServerPlaybackRunningKey(p_xcon, ch);
	    break;

	case MS_XCON_TYPE_CLIENT_LIVE:	    
	case MS_XCON_TYPE_CLIENT_PLAYBACK:
	    return HandleClientRunningKey(p_xcon, ch);
	    break;
	    
	case MS_XCON_TYPE_LOCAL_LIVE:
	    if (HasRb(p_xcon))
	    {		
		return HandleLiveWithRbRunningKey(p_xcon, ch);
	    }
	    else
	    {
		return HandleLiveNoRbRunningKey(p_xcon, ch);
	    }
	    break;

	default:
	    XDEBUG_ASSERT_ZERO("unsupported xcon type");
	    return XFALSE;
	    break;
    }
}

static void HandleKeyStroke(int ch)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleKeyStroke");
    XBOOL recognized_command = XTRUE;
    TEST_XCON *p_xcon = ForegroundXcon;	

    if (p_xcon == XNULL) /* no foreground xcon */
      {
        recognized_command = HandleInitialKey(ch);
      }
    else
      {
        switch (p_xcon->state)
          {
          case MS_ITEM_CLOSED:
            recognized_command = HandleKeyStoreAtClosedState(p_xcon, ch);
            break;
            
          case MS_ITEM_PREPARED:
            recognized_command = HandleKeyStoreAtOpenedState(p_xcon, ch);
            break;
            
          case MS_ITEM_RUNNING:	    
            recognized_command = HandleKeyStoreAtRunningState(p_xcon, ch);
            break;
            
          default:
            XDEBUG_ASSERT("unknown state");
            break;
          }
      }
    if (!recognized_command)
      {
        RefreshMenu();
      }    
}


void MSStateChanged(XCONNECTION        xcon,
                           MS_STATUS           status,
                           MS_ITEM_STATE       newState)
{
    TEST_EVENT event;

    printf("state changed for xcon %lu, status %d\n",
	   xcon, status);
    
    event.xcon = xcon; /* set xcon */
    event.tag  = E_TEST_EVENT_ITEM_STATE_CHANGED;
    event.state = newState;
    event.status = status;
    MS_PORT_PipeWrite(gPipeWriteFd, &event,
		      sizeof(TEST_EVENT));
}

void HandleStateChanged(TEST_XCON     *p_xcon,
                               MS_ITEM_STATE new_state,
                               MS_STATUS     status)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleStateChanged");
    
    switch(new_state)
    {
	case MS_ITEM_OPENED:
   HandleItemOpened(p_xcon);
	    break;

	case MS_ITEM_PREPARED:
   HandleItemPrepared(p_xcon);
	    break;

	case MS_ITEM_RUNNING:
   HandleItemRunning(p_xcon);
	    break;

	case MS_ITEM_CLOSED:
	    HandleItemClosed(p_xcon);
	    break;
	    
	case MS_ITEM_ERROR:
	    printf("xcon %lu, received fatal error status = %d, "
		   "closing item...\n",
		   XconPtrToId(p_xcon), status);
	    CloseItem(p_xcon);
	    break;

	default:
	    XDEBUG_ASSERT_ZERO("unrecognized state");
	    break;
    } 
}

void MSSpeedSet(XCONNECTION      xcon,
                       XBOOL            is_set,
                       MS_STATUS        status,
                       XLONG            speed)
{
    TEST_EVENT event;
    
    event.xcon = xcon; /* set xcon */    
    
    if (is_set)
    {
	printf("speed %ld has been set for xcon %lu, status=%d\n",
	       speed, xcon, status);
	
	if (IsFirstSpeedChange) /* item isn't opened yet, do nothing */
        {
	    IsFirstSpeedChange = XFALSE;
        }
	else /* send notification */
        {
	    event.tag = E_TEST_EVENT_SPEED_CHANGED;
	    event.speed = speed;
	    MS_PORT_PipeWrite(gPipeWriteFd, &event,
			      sizeof(TEST_EVENT));
        }
    }
    else
    {
	printf("current speed for xcon %lu is %ld, status = %d\n",
	       xcon, speed, status);      
    }

    if (status != MS_STATUS_OK)
    {
	CloseItem(XconIdToPtr(xcon));
    }
}

void MSPositionSet(XCONNECTION xcon,
                          XBOOL       is_set,
                          MS_STATUS   status,
                          XULONG      position)
{
    TEST_EVENT event;

    event.xcon = xcon; /* set xcon */

    if (is_set)
    {
	printf("position %lu has been set for xcon %lu, status=%d\n",
	       position, xcon, status);    
	event.tag = E_TEST_EVENT_POS_CHANGED;
	event.position = position;
	MS_PORT_PipeWrite(gPipeWriteFd, &event,
			  sizeof(TEST_EVENT));

    }
    else
    {
	printf("current position for xcon %lu is %lu milliseconds, "
	       "status = %d\n",
	       xcon, position, status);
    }

    if (status != MS_STATUS_OK)
    {
	CloseItem(XconIdToPtr(xcon));
    }

}

void MSEofReached(XCONNECTION	       xcon,
                         XBOOL		       is_eof)
{
    TEST_EVENT event;

    event.xcon = xcon; /* set xcon */

    printf("%s has been reached for xcon %lu\n",
	   is_eof?"EOF":"BOF", xcon);
    event.tag = E_TEST_EVENT_EOF_REACHED;
    event.is_eof = is_eof;
    MS_PORT_PipeWrite(gPipeWriteFd, &event,
		      sizeof(TEST_EVENT));

}

static char *SkipWhitespace(_in_ char *string_begin)
{
    while (*string_begin != '\0'
	   && isspace(*string_begin))
    {
	string_begin++;
    }

    return string_begin;
}

static MS_STATUS GetVal(_in_  char *str,
                        _in_  char *var,
                        _out_ char **p_val,
                        _out_ int  *p_val_len)
{
    XDEBUG_DEFINE_FUNC_INFO("GetVal");

    MS_STATUS stat = MS_STATUS_OK;
    char *temp;
    char assign_char = '=';
    char val_open_quote = '(';
    char val_close_quote = ')';

    
    temp = strstr(str, var); /* search for var in string */
    if (temp != NULL)
    {
	*p_val = temp+strlen(var);
	*p_val = SkipWhitespace(*p_val); /* get to assignment operator */
	if (**p_val != assign_char)
        {
	    printf("missing assignment char `%c' after variable %s",
		   assign_char, var);
	    XERR_RAISE(stat, MS_STATUS_ERROR);
        }
    
	*p_val = SkipWhitespace(*p_val+1);  /* get to quote character */
	if (**p_val != val_open_quote)
        {
	    printf("missing opening quote `%c' before value of %s",
		   val_open_quote, var);
	    XERR_RAISE(stat, MS_STATUS_ERROR);
        }
	(*p_val)++;   /* advance to first char of value (after quote)*/
	temp = strchr(*p_val, val_close_quote);
	if (temp == NULL)
        {
	    printf("missing closing quote `%c' after value of %s",
		   val_close_quote, var);
	    XERR_RAISE(stat, MS_STATUS_ERROR);
        }
	*p_val_len = temp - *p_val;   /* length of variable */	    
    }
    else
    {    
	*p_val = XNULL;
    }
    
XDEBUG_EXIT_POINT:
    return stat;
}


static void ParsePmtString(char          *pmt_str,
                           TEST_PMT_DATA *p_pmt)
{
    XDEBUG_DEFINE_FUNC_INFO("ParsePmtString");

    char  *val;
    char *val2;
    int   val_len;  
    char  *p_temp;   

    XDEBUG_CHECK_ABORT((GetVal(pmt_str, "v_tpid", &val, &val_len) == MS_STATUS_OK)
		       && (val != NULL));
    p_pmt->v_tpid = (int)strtol(val, &p_temp, 10);
    XDEBUG_ASSERT(p_temp == val + val_len); /* assert that it was a number */
    XDEBUG_CHECK_ABORT((GetVal(pmt_str, "a_tpid", &val, &val_len) == MS_STATUS_OK)
		       && (val != NULL));
    p_pmt->a_tpid = (int)strtol(val, &p_temp, 10);
    XDEBUG_ASSERT(p_temp == val + val_len); /* assert that it was a number */
    XDEBUG_CHECK_ABORT(GetVal(pmt_str, "c_tpid", &val, &val_len) == MS_STATUS_OK);
    if (val != XNULL)  /* is scrambled */
    {
	p_pmt->c_tpid = (int)strtol(val, &p_temp, 10);
	XDEBUG_ASSERT(p_temp == val + val_len); /* assert that it was a number */
    }
    else  /* clear */
    {
	p_pmt->c_tpid = 0;
    }

    XDEBUG_CHECK_ABORT((GetVal(pmt_str, "e_type", &val2, &val_len) == MS_STATUS_OK)
		       && (val2 != NULL));     
    if (strstr(val2, "mpeg2"))
    {
	p_pmt->encoding_type = TEST_ENCODING_TYPE_MPEG2;
    }
    else /* mpeg4 */
    {
	p_pmt->encoding_type = TEST_ENCODING_TYPE_MPEG4;
    }

    XDEBUG_CHECK_ABORT((GetVal(pmt_str, "s_type", &val, &val_len) == MS_STATUS_OK)
		       && (val != NULL));
    p_pmt->stream_type = GetStreamTypeByFileName(val);


    XDEBUG_CHECK_ABORT((GetVal(pmt_str, "e_type", &val, &val_len) == MS_STATUS_OK)
		       && (val != NULL));
    
    if (strstr(val, "mpeg2"))
    {
	p_pmt->encoding_type = TEST_ENCODING_TYPE_MPEG2;
    }
    else /* mpeg4 */
    {
	p_pmt->encoding_type = TEST_ENCODING_TYPE_MPEG4;
    }
}	

void MSPrivateDataReached (XCONNECTION  xcon,
                                  XLONG        ref_high,
                                  XULONG       ref_low,
                                  int	       size,
                                  const void   *data)
{
    TEST_PMT_DATA pmt;
    TEST_EVENT    event;

#ifdef USE_HARD_CODED_PIDS
    XDEBUG_WARN1_0("\n*WARNING: Using hard coded pids, ignoring private data. "
		   "To disable hard coded pids undefine USE_HARD_CODED_PIDS\n");
    return;
#endif

    if (reading_params_from_config_file)
    {
	return;
    }

#if READ_PLAYBACK_PARAMS_FROM_FILE
    XDEBUG_WARN1_0("\n*WARNING: Ignoring private data - pmt was read from TC.CFG\n");
    return;
#endif 
        
    ParsePmtString((char*)data, &pmt);
    printf("received private data at ref_num (%ld, %lu):\n"
	   "s_type = %s,e_type = %s, v_tpid = %d, a_tpid = %d",
	   ref_high, ref_low,
	   pmt.stream_type == TEST_STREAM_TYPE_ATSC_MPEG?"atsc mpeg":
	   pmt.stream_type == TEST_STREAM_TYPE_ATSC_AC3?"atsc ac3":
	   pmt.stream_type == TEST_STREAM_TYPE_AVC?"avc":
	   pmt.stream_type == TEST_STREAM_TYPE_DSS_HD?"dss HD":
	   pmt.stream_type == TEST_STREAM_TYPE_DSS?"dss SD": "?",
	   pmt.encoding_type == TEST_ENCODING_TYPE_MPEG2?"mpeg2":
	   pmt.encoding_type == TEST_ENCODING_TYPE_MPEG4?"mpeg4": "?",
	   pmt.v_tpid, pmt.a_tpid);
    if (pmt.c_tpid) /* scrambled */
    {
	printf(", cw tpid = %d\n", pmt.c_tpid);
    }
    else
    {
	printf(", not scrambled\n");
    }
 
    event.tag = E_TEST_EVENT_PMT_UPDATED;
    event.xcon = xcon;
    event.pmt = pmt;
    MS_PORT_PipeWrite(gPipeWriteFd, &event,
		      sizeof(TEST_EVENT));
}


void MSFramesAdvanced (XCONNECTION  xcon,
                              MS_STATUS    status)
{
    XDEBUG_DEFINE_FUNC_INFO("MSFramesAdvanced");
    XDEBUG_TRACE1_2("xcon = %lu, status = %d", xcon, status);
    RefreshMenu();
}

void MSItemEvent(XCONNECTION         xcon,
 			const MS_ITEM_EVENT *p_event)
{
    XDEBUG_DEFINE_FUNC_INFO("MSItemEvent");
    XDEBUG_TRACE1_2("xcon = %lu, p_event->tag = %d", xcon, p_event->type);
    RefreshMenu();
}


void UserInputKeyPressedSim (int cmd1)
{
    TEST_EVENT event;
    event.tag = E_TEST_EVENT_KEYSTROKE;

    event.cmd1 = cmd1;

    MS_PORT_PipeWrite(gPipeWriteFd, &event,
                      sizeof(TEST_EVENT));

}


static void UserInputThread(void *arg)
{
    TEST_EVENT event;

    while (1)
    {

	event.tag = E_TEST_EVENT_KEYSTROKE;
      
	if (StbsUserInputThread (-1, &event.cmd1) != 0)
        {
	    perror("reading from terminal failed");
	    exit(1);
        }
	MS_PORT_PipeWrite(gPipeWriteFd, &event,
			  sizeof(TEST_EVENT));
    }
}

static void EventThread(void *arg)
{
    TEST_EVENT event;
    while (1)
      {	    
        printf ("-----> EventThread \n");

        MS_PORT_PipeRead(gPipeReadFd, &event, sizeof(TEST_EVENT));

        printf ("<-----> Event Recieved \n");

        switch (event.tag)
          {	    
          case E_TEST_EVENT_KEYSTROKE:
            HandleKeyStroke(event.cmd1);
            break;
            
          case E_TEST_EVENT_ITEM_STATE_CHANGED:
            HandleStateChanged(XconIdToPtr(event.xcon), event.state, event.status);
            break;
            
          case E_TEST_EVENT_EOF_REACHED:
            HandleEofReached(XconIdToPtr(event.xcon), event.is_eof);
            break;
            
          case E_TEST_EVENT_SPEED_CHANGED:
            HandleSpeedChanged(XconIdToPtr(event.xcon), event.speed);
            break;
            
          case E_TEST_EVENT_POS_CHANGED:		
            HandlePosChanged(XconIdToPtr(event.xcon), event.position);
            break;
            
          case E_TEST_EVENT_PMT_UPDATED:
            HandlePmtUpdated(XconIdToPtr(event.xcon), &event.pmt);
            break;
            
          case E_TEST_EVENT_CW_UPDATED:
            HandleCwUpdated(XconIdToPtr(event.xcon), event.view_cw_valid, event.rec_cw_valid);
            break;
            
          case E_TEST_EVENT_EXIT:
#ifdef PROFILE
            STBP_Stop();
#endif
            printf("test_chain exiting...\n");
            exit(0);
            break;
            
          default:
            printf("unrecognized event\n");
            exit(1);
          }
      }   
}


static void InitXcons()
{
    int i;
    for (i=0; i<=TEST_MAX_XCONS; ++i)
    {
	Xcons[i].state = MS_ITEM_STATE_INVALID;
    }
};

static void FreeXcon(TEST_XCON *p_xcon)
{
    XDEBUG_DEFINE_FUNC_INFO("FreeXcon");
    
    XDEBUG_ASSERT(NumXcons > 0);
    memset (p_xcon, 0, sizeof(*p_xcon));
    p_xcon->state = MS_ITEM_STATE_INVALID;
    --NumXcons;
    if (ForegroundXcon == p_xcon)  /* was foreground */
    {
	ForegroundXcon = XNULL;
    }
    printf("freed xcon %d\n", (int)XconPtrToId(p_xcon));
    fflush(stdout);
}


static void HandleItemOpened(TEST_XCON *p_xcon)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleItemOpened");
    char extended_info[MAX_EXTENDED_INFO_LENGTH] = {0};
    p_xcon->state = MS_ITEM_OPENED;

    switch(p_xcon->type)
    {
    case MS_XCON_TYPE_LOCAL_LIVE:
	    HandleLocalLivePrepared(p_xcon);
	    break;
     
    case MS_XCON_TYPE_LOCAL_PLAYBACK:	    	    
      if (HasRb(p_xcon))
        {
          strcpy(extended_info, PLAY_FROM_RB_EXT_INFO);
          AppendSpeed(extended_info, p_xcon->speed);
        }
      else
        {
          strcpy (extended_info, LOCAL_PLAY_EXT_INFO);
        }
      if (p_xcon->pmt.stream_type == TEST_STREAM_TYPE_DSS ||
          p_xcon->pmt.stream_type == TEST_STREAM_TYPE_DSS_HD)
        strcat(extended_info, " packet_size=\"130\"");
      else
        strcat(extended_info, " packet_size=\"188\"");	    
      MS_PrepareItem(XconPtrToId(p_xcon), extended_info);
      break;
      
    case MS_XCON_TYPE_LOCAL_RECORD:
      strcpy (extended_info, REC_EXT_INFO);
      if (p_xcon->pmt.stream_type == TEST_STREAM_TYPE_DSS ||
          p_xcon->pmt.stream_type == TEST_STREAM_TYPE_DSS_HD)
        strcat(extended_info, " packet_size=\"130\"");
      else
        strcat(extended_info, " packet_size=\"188\"");
      MS_PrepareItem(XconPtrToId(p_xcon), extended_info);
      break;
      
    case MS_XCON_TYPE_CLIENT_LIVE:    
    case MS_XCON_TYPE_CLIENT_PLAYBACK:
      if (p_xcon->pmt.stream_type == TEST_STREAM_TYPE_DSS ||
          p_xcon->pmt.stream_type == TEST_STREAM_TYPE_DSS_HD)
        strcat(extended_info, " packet_size=\"130\"");
      else
        strcat(extended_info, " packet_size=\"188\"");
      MS_PrepareItem(XconPtrToId(p_xcon), extended_info);
      break;
      
    case MS_XCON_TYPE_SERVER_PLAYBACK:
      MS_PrepareItem(XconPtrToId(p_xcon), SERVER_EXT_INFO);
      break;
      
    default:	    
      XDEBUG_ASSERT_ZERO("unrecognized xcon type");
      break;
    }
}


static void HandleItemPrepared(TEST_XCON *p_xcon)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleItemOpened");
    
    p_xcon->state = MS_ITEM_PREPARED;

    switch(p_xcon->type)
    {
    case MS_XCON_TYPE_LOCAL_LIVE:
      break;

    case MS_XCON_TYPE_LOCAL_PLAYBACK:	    	    
      HandleLocalPlaybackPrepared(p_xcon);
      break;
      
    case MS_XCON_TYPE_LOCAL_RECORD:
      HandleLocalRecordPrepared(p_xcon);
      break;
      
    case MS_XCON_TYPE_CLIENT_LIVE:
    case MS_XCON_TYPE_CLIENT_PLAYBACK:
      HandleClientPrepared(p_xcon);
      break;
      
    case MS_XCON_TYPE_SERVER_PLAYBACK:
      HandleServerPlaybackPrepared(p_xcon);
      break;
      
    default:	    
      XDEBUG_ASSERT_ZERO("unrecognized xcon type");
      break;
    }
}

static void HandleLocalLivePrepared(TEST_XCON *p_live)
{
    ForegroundXcon = p_live;
    if (p_live->run_immediately)
    {
	ConfigureLiveDevicesAndRunItem(p_live);
    }
    else
    {
	RefreshMenu();
    }
}

static void HandleLocalPlaybackPrepared(TEST_XCON *p_playback)
{       
    if (!HasRb(p_playback)) /* regular playback */
    {
	ForegroundXcon = p_playback; /* bring to foreground */
	RefreshMenu();
    }
    else /* RB */
    {
	/* start playback immediately */
	printf("\nRunning RB playback...\n");
	ConfigurePlaybackDevicesAndRunItem(p_playback);
    }
}

static void HandleLocalRecordPrepared(TEST_XCON *p_record)
{
    if (! HasRb(p_record)) /* regular recording */
    {
	ForegroundXcon = p_record; /* bring to foreground */
	RefreshMenu();
    }
    else /* RB */
    {
	/* start record immediately */
	printf("\nRunning RB recording...\n");
	/* copy pmt data from live xcon */
	SavePmtDataConfigureAndRunRecordItem(p_record);
    }
}

static void HandleServerPlaybackPrepared(TEST_XCON *p_server)
{
    ForegroundXcon = p_server; /* bring to foreground */
    RefreshMenu();
}

static void HandleClientPrepared(TEST_XCON *p_client)
{
    ForegroundXcon = p_client; /* bring to foreground */
    RefreshMenu();
}

static void HandleItemRunning(TEST_XCON *p_xcon)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleItemRunning");
    
    p_xcon->state = MS_ITEM_RUNNING;

    switch(p_xcon->type)
    {
	case MS_XCON_TYPE_LOCAL_LIVE:
	    HandleLocalLiveRunning(p_xcon);
	    break;
	    
	case MS_XCON_TYPE_LOCAL_PLAYBACK:	    	    
   HandleLocalPlaybackRunning(p_xcon);
	    break;
	    
	case MS_XCON_TYPE_LOCAL_RECORD:
	    HandleLocalRecordRunning(p_xcon);
	    break;

	case MS_XCON_TYPE_CLIENT_LIVE:
	case MS_XCON_TYPE_CLIENT_PLAYBACK:
	    HandleClientPlaybackRunning(p_xcon);
	    break;
	    	    
	case MS_XCON_TYPE_SERVER_PLAYBACK:
	    HandleServerPlaybackRunning(p_xcon);
	    break;

	default:
	    XDEBUG_ASSERT_ZERO("unrecognized xcon type");
	    break;
    }
}

static void HandleLocalLiveRunning(TEST_XCON *p_live)
{
    ForegroundXcon = p_live;
    if (AUTOMATIC_RB && !HasRb(p_live)) /* begin RB immediately */
    {
	/* start review buffer recording */
	printf("\nPreparing RB recording...\n");
	OpenLocalRecord(CreateLocalRecord(p_live), RB_DIR);
    }
    else
    {
	RefreshMenu();
    }
}

static void HandleLocalPlaybackRunning(TEST_XCON *p_playback)
{
    ForegroundXcon = p_playback;
    RefreshMenu();
}

static void HandleLocalRecordRunning(TEST_XCON *p_record)
{
    if (!HasRb(p_record))
    {
	ForegroundXcon = p_record; /* set as foreground */
    }
    else /* keep live as foregound */
    {
	printf("\nRB recording has started...\n");
    }
    RefreshMenu();
}

static void HandleServerPlaybackRunning(TEST_XCON *p_server)
{
    ForegroundXcon = p_server; /* set as foreground */
    RefreshMenu();
}

static void HandleClientPlaybackRunning(TEST_XCON *p_client)
{
    ForegroundXcon = p_client; /* set as foreground */
    RefreshMenu();
}

static void HandleItemClosed(TEST_XCON *p_xcon)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleItemClosed");

    if (p_xcon->state == MS_ITEM_RUNNING &&
	p_xcon->pmt.c_tpid)   /* is scrambled */
    {
	RemoveVerifierComponents(p_xcon);
    }
    
    p_xcon->state = MS_ITEM_CLOSED;

    switch(p_xcon->type)
    {
	case MS_XCON_TYPE_LOCAL_LIVE:
	    HandleLocalLiveClosed(p_xcon);
	    break;
	    
	case MS_XCON_TYPE_LOCAL_PLAYBACK:	    	    
	    HandleLocalPlaybackClosed(p_xcon);
	    break;
	    
	case MS_XCON_TYPE_LOCAL_RECORD:
	    HandleLocalRecordClosed(p_xcon);
	    break;

	case MS_XCON_TYPE_CLIENT_LIVE:
	case MS_XCON_TYPE_CLIENT_PLAYBACK:
	    HandleClientPlaybackClosed(p_xcon);
	    break;
	    	    
	case MS_XCON_TYPE_SERVER_PLAYBACK:
	    HandleServerPlaybackClosed(p_xcon);
	    break;

	default:
	    XDEBUG_ASSERT_ZERO("unrecognized xcon type");
	    break;
    }

    ForegroundXcon = XNULL;
}

static void HandleLocalLiveClosed(TEST_XCON *p_live)
{
    TEST_XCON *p_record;
    
    if (HasRb(p_live))
    {
	p_record = p_live->p_rb_xcon;
	/* if record is still attached to this live, close the record */
	if (p_record->p_rb_xcon == p_live)
        {
	    p_record->p_rb_xcon = XNULL; /* detach the live */
	    CloseItem(p_record);
        }
    }
    
    FreeXcon(p_live);
    RefreshMenu();
}

static void HandleLocalPlaybackClosed(TEST_XCON *p_playback)
{
    TEST_XCON *p_record;
    
    CloseLocalPlayback(p_playback);
    if (HasRb(p_playback))  /* re-start the live */
    {
	/* restart live */
	p_record = p_playback->p_rb_xcon;
	FreeXcon(p_playback);
	/* resume live viewing */
	OpenLocalLive(CreateLocalLive(p_record));
    }
    else
    {
	FreeXcon(p_playback);
	RefreshMenu();
    }
}

static void HandleLocalRecordClosed(TEST_XCON *p_record)
{
    if (HasRb(p_record))
    {
	/* remove pointer from live to this recording */
	p_record->p_rb_xcon->p_rb_xcon = XNULL;
    }
    CloseLocalRecord(p_record);
    FreeXcon(p_record);
    RefreshMenu();
}

static void HandleServerPlaybackClosed(TEST_XCON *p_server)
{
    CloseServerPlayback(p_server);    
    FreeXcon(p_server);
    RefreshMenu();
}

static void HandleClientPlaybackClosed(TEST_XCON *p_client)
{
    CloseClientPlayback(p_client);
    FreeXcon(p_client);
    RefreshMenu();
}

static void HandlePosChanged(TEST_XCON     *p_xcon,
                             XULONG         position)
{
    RefreshMenu();
}

static void HandleSpeedChanged(TEST_XCON   *p_xcon,
                               XLONG        speed)
{
    p_xcon->speed = speed; /* keep track of speed */
    RefreshMenu();
}

static void HandleEofReached(TEST_XCON     *p_xcon,
                             XBOOL          is_eof)
{
#if 0
  if (HasRb(p_xcon) && is_eof) /* perform catch up to live */
    {
      CloseItem(p_xcon);
    }
    else
    {
	RefreshMenu();
    }
  CloseItem(p_xcon);
#endif

}

static void CloseLocalPlayback(TEST_XCON *p_playback)
{
    /* lower flag */
    IsFirstSpeedChange = XTRUE;
    
    if (closeDisplayDevices() != 0)
    {
	printf("close playback failed\n");
	exit(1);
    }
}


static void CloseLocalRecord(TEST_XCON *p_record)
{
    if (closeRecordDevices(p_record->pmt.stream_type, !HasRb(p_record)) != 0)
    {
	printf("Close record failed\n");
	exit(1);
    }
}

static void CloseClientPlayback(TEST_XCON *p_client)
{
    if (closeDisplayDevices() != 0)
    {
	printf("close playback failed\n");
	exit(1);
    }
#ifdef NET_LAYER_SML
    SML_CloseSessionClient(XconPtrToId(p_client));
#endif
}

static void CloseServerPlayback(TEST_XCON *p_server)
{
    /* lower flag */
    IsFirstSpeedChange = XTRUE;
#ifdef NET_LAYER_SML
    SML_CloseSessionServer(XconPtrToId(p_server));
#endif
}

void NDS_OS_Print10(char *str, const char *format[])
{
    printf(str, format[0]);
}

/* void XMW_Printf (_in_ XUCHAR*	string)  */
/* { */
/*     printf(string); */
/* } */

static void InitVerifier()
{
    unsigned long verif_ver;

    InitN3t008();
    X_InitVerifier (999, &verif_ver);       
    X_RunVerifier ();
}

static XBOOL ReadTestChainCfg(char *file_name, char *stream_name, TEST_XCON *p_xcon)
{
    char content[256];
    int i;
    xtvfsFile fd = -1;
    char *p_temp;
   
    if (XTVFS_Open(file_name, XFS_MODE_RD_ONLY, 0, &fd) != XTVFS_SUCCEED)    
    {
	return XFALSE;
    }
   
    printf("Using test chain config file to open playback\n");
    if (XTVFS_Read(fd, content, 256))
    {
	p_temp = strchr(content, '\n');
	if (p_temp)
        {
	    memset(stream_name, 0, MAX_FILE_NAME);
	    memcpy(stream_name, content, p_temp - content);
        }
	else
        {
	    perror("reading from test chain config file failed");
	    exit(1);
        }

	if (p_temp)
        {
	    i = atoi(p_temp+1);
	    if (i < 1 || i > 5)
            {
		printf("Invalid stream type\n");
		exit(1);
            }
	    /* set pmt stream type */
	    p_xcon->pmt.stream_type = i;
        }
	else
        {
	    perror("reading from test chain config file failed");
	    exit(1);
        }	

	p_temp = strchr(p_temp+1, '\n');
	if (p_temp)
        {
	    i = atoi(p_temp+1);
	    if (i < 1 || i > 2)
            {
		printf("Invalid encoding type\n");
		exit(1);
            }
	    /* set pmt encoding type */
	    p_xcon->pmt.encoding_type = i;
        }
	else
        {
	    perror("reading from test chain config file failed");
	    exit(1);
        }	

	p_temp = strchr(p_temp+1, '\n');
	if (p_temp)
        {
	    p_xcon->pmt.v_tpid = atoi(p_temp+1);
        }
	else
        {
	    perror("reading from test chain config file failed");
	    exit(1);
        }	

	p_temp = strchr(p_temp+1, '\n');
	if (p_temp)
        {
	    p_xcon->pmt.a_tpid = atoi(p_temp+1);
        }
	else
        {
	    perror("reading from test chain config file failed");
	    exit(1);
        }	

	p_temp = strchr(p_temp+1, '\n');
	if (p_temp)
        {
	    p_xcon->pmt.c_tpid = atoi(p_temp+1);    
        }
	else
        {
	    perror("reading from test chain config file failed");
	    exit(1);
        }	
	p_xcon->ignore_pmt_updates = XTRUE;
    }		
        
	    

    /* TODO: Remove this flag when possible */
    reading_params_from_config_file = XTRUE;

    return XTRUE;
}


/***********************************************************************************************/
/** FRENCH part :                                                                             **/
/**              1 - ADD UserInput management                                                 **/
/***********************************************************************************************/


/*---------------------------------------------------------------------------*/
static  int StbsUserInputInit ()
{
    char            lDevicePath[__STBS_NDS_MAX_DEV_LENGTH];
    int             lMode;
      
    sprintf(lDevicePath, "/dev/nds/userinputremote0");

    printf ("-I : Call open command (userinput0 device)\n");
    printf ("-I :    DeviceName   = %s\n", lDevicePath);
    printf ("-I :    oFlag        = O_RDONLY\n");
    
    gUserInputDriverFd= open(lDevicePath, O_RDONLY);
    if (gUserInputDriverFd < 0)
    {
	printf ("*E : userinput open() failed, errno = %d\n", errno);
	return (- __DEFINE_STBS_TRUE);
    }
    
    lMode = USER_INPUT_MODE_COOKED;
    if (ioctl(gUserInputDriverFd, USER_INPUT_CONFIGURE, &lMode))
    {
	printf ("*E : USER_INPUT_CONFIGURE ioctl() failed, errno = %d\n", errno);
	return (- __DEFINE_STBS_TRUE);
    }
    return (__DEFINE_STBS_FALSE);
}

  
/*---------------------------------------------------------------------------*/
static int StbsUserInputThread (int Tempo_seconde, int * ptUserInputKeyPress)
{
    struct pollfd fd[1];
    
    uint8_t ptBufferTemp[4];
    TEST_EVENT event;

    
    printf  ("-I :  Waiting for a key press\n");
    
    fd[0].fd             = gUserInputDriverFd;
    fd[0].events         = POLLIN;
    fd[0].revents        = 0;
    *ptUserInputKeyPress = -1;  
    
    while (1)
    {
        
        if (poll(fd, 1, -1 /**Tempo_seconde*1000**/))
	{
            if( read(gUserInputDriverFd, ptBufferTemp, 4) == 4)
	    {
                *ptUserInputKeyPress = * ((int *) (ptBufferTemp));
                if ( !(*ptUserInputKeyPress & 0x00010000))
		{

                    *ptUserInputKeyPress = *ptUserInputKeyPress & 0xFFFF;
                    printf ("- I : The Key value : 0x%x\n",*ptUserInputKeyPress );
                    return (__DEFINE_STBS_FALSE);

		}
                *ptUserInputKeyPress = -1;
	    }
            else
	    {
                printf ("-i : Not Enough data \n");
                return (- __DEFINE_STBS_TRUE);
	    }
	}
        else
	{
            return (- __DEFINE_STBS_TRUE);
	}
    }
    return (- __DEFINE_STBS_TRUE);
}

#ifdef STBS

#include <unistd.h>
#include <stdio.h>
#include <time.h>
#include <semaphore.h>

int fflush (FILE *flux)
{
  return 0;
}

char * fgets (char * s, int size, FILE * stream)
{
  return NULL;
}

int scanf (const char * format, ...)
{
  return 0;
}

#if 0
int sem_trywait(sem_t * sem)
{
  return 0;
}
#endif

int getchar (void)
{
  return 0;
}

int STBS_sleep(const struct timespec *req)
{
  unsigned long msec;

  if (!req) return(-1);

  msec = req->tv_sec*1000 + req->tv_nsec/1000000;

  usleep(msec);

  return 0;
}

#endif

