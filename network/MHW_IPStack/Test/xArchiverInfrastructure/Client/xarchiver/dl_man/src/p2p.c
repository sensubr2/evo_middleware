/*****************************************************************************
*  Copyright (c) 2004  : NDS - News Digital Systems
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in News Digital Systems Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  XTV
*  Task/Module Name    :  Peer to peer
*  File Name           :  p2p.c
*  Author              :  Yigal Ben-natan
*  Originated          :  22/06/04
*  Description         :
******************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include "xerror.h"
#include "xporting.h"
#include "xtvser_common.h"
#include "port\types.h"
#include "mhwsys\socket.h"
#include "port\mhwnettime.h"
#include "mhwcore\netinet\in.h"
#include "PSCSer_common.h"
#include "xgeneral.h"
#include "xdb.h"
#include "xinfo.h"
#include "tftp.h"

/* project include files */
#include <xtvfsapi.h>
#include "dl_man.h"
#include "p2p.h"

#define NUM_OF_MP3 10
static mp3_record record[NUM_OF_MP3] =
{
    {"song1", "song1.mp2",AVAILABLE, 0},
    {"msg2", "msg2.txt",AVAILABLE, 0},
    {"pic3", "pic3.mpg",AVAILABLE, 0},
    {"song4", "song4.mp3",AVAILABLE, 0},
    {"song5", "song5.mp3",AVAILABLE, 0},
    {"song6", "song6.mp3",AVAILABLE, 0},
    {"song7", "song7.mp3",AVAILABLE, 0},
    {"song8", "song8.mp3",AVAILABLE, 0},
    {"song9", "song9.mp3",AVAILABLE, 0},
    {"Start Streaming","song10.ret" ,  AVAILABLE, 0}
};
static char dirname[]="DLM";

//Dmitry: moved to TFTPAdapter
//struct sockaddr_in sin ;


XDEBUG_DEFINE_GROUP_INFO(2, "DLTask");

typedef enum BGTASK_FILE_ID_ {
    E_XDEBUG_BGTASK_BGTASK_FILE_ID = 1
} BGTASK_FILE_ID;

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_BGTASK_BGTASK_FILE_ID, "BgBook");

/*TODO : Add separate client ID */

#define P2PTASK_TASK_NAME                "P2PTASK"
#define P2PTASK_TASK_NAME2                "P2PTASK2"
#define P2PTASK_TASK_STACK_SIZE          1024
#define P2PTASK_TASK_MAX_MSGS_IN_QUEUE   40
#define P2PTASK_TASK_MSG_SIZE            sizeof(XMSG)
#define ILLEGAL_TASK_HANDLE 0 /* This should be defined in the Xporting */
#define MAX_FILES 12


typedef struct _P2PTASK
{
    XULONG  task_handle;
    XULONG  task_handle2;
    XBOOL   task_is_running;
    XSTATUS xstatus;
} P2PTASK;

static char dir_list[MAX_FILES][30];
static int file_counter = 0 ;
static xtvfsFile df_handle;
XBOOL stream_task_on;


static char tempdirname[]="TMP";
/*The my_socket to * connect to*/
struct sockaddr_in my_sin ;
//struct sockaddr_in input_sin ;
static int my_socket;


/*****************************************************************************\
  \Constants
\*****************************************************************************/
/* version string for WHAT.COM */
const char *P2PTASK_VersionString = XTVSER_VERSION_STRING("BGTask", "1.0.0");
/*****************************************************************************\
  \Variables
\*****************************************************************************/
static P2PTASK P2ptaskTask;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
PRVFUNC void    P2PTASK_main( _in_ void*);
PRVFUNC void    P2PTASK_main2( _in_ void*);
PRVFUNC XSTATUS P2PTASK_InitModules(void);
PRVFUNC XSTATUS P2PTASK_DispatchMessage( _in_ XMSG* const);
static XSTATUS P2P_Init(void);
static int DLM_FileEnum(char *path,xtvfsStatusObject *pstat);
static int cpy_to_buf_with_ratio(char *target, char *source , int size);



/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/
/*===========================================================================*/
PUBFUNC XSTATUS P2PTASK_Init(void)
{
    XDEBUG_DEFINE_FUNC_INFO("P2PTASK_Init");

    static XBOOL initialized = XFALSE;

    printf ("P2PTASK_Init %i\n", 3);

    if ( !initialized )
    {
        initialized = XTRUE;

        /* Init the task's variables */
        P2ptaskTask.task_handle     = ILLEGAL_TASK_HANDLE;
        P2ptaskTask.task_handle2     = ILLEGAL_TASK_HANDLE;
        P2ptaskTask.task_is_running = XFALSE;
        P2ptaskTask.xstatus         = XSTATUS_OK;
    }

XDEBUG_EXIT_POINT;
    return P2ptaskTask.xstatus;
}
/*===========================================================================*/
PUBFUNC XSTATUS P2PTASK_Run(void)
{
    XDEBUG_DEFINE_FUNC_INFO("P2PTASK_Run");

    int     task_state = X_NDS_OS_STATUS_OK;
    int     task_state2 = X_NDS_OS_STATUS_OK;
    XULONG  task_handle,task_handle2 ;
    printf ("Mp3 task1 running %i\n", P2ptaskTask.xstatus);

    /* If task's state is not OK, exit */
    XERR_OK_GO(P2ptaskTask.xstatus);

    printf ("Mp3 task running %i\n", P2ptaskTask.task_is_running);

    /* Create the task if it wasn't already created */
    if ( !P2ptaskTask.task_is_running )
    {
        task_state = X_NDS_OS_CreateProcess(P2PTASK_TASK_NAME,
                                            P2PTASK_main,
                                            X_NDS_OS_PRIORITY_81,
                                            P2PTASK_TASK_STACK_SIZE,
                                            P2PTASK_TASK_MAX_MSGS_IN_QUEUE,
                                            P2PTASK_TASK_MSG_SIZE,
                                            &(task_handle));
        XPORTING_XERR_OK_GO(task_state, P2ptaskTask.xstatus);

        task_state2 = X_NDS_OS_CreateProcess(P2PTASK_TASK_NAME2,
                                            P2PTASK_main2,
                                            X_NDS_OS_PRIORITY_81,
                                            P2PTASK_TASK_STACK_SIZE,
                                            P2PTASK_TASK_MAX_MSGS_IN_QUEUE,
                                            P2PTASK_TASK_MSG_SIZE,
                                            &(task_handle2));
        XPORTING_XERR_OK_GO(task_state, P2ptaskTask.xstatus);

        P2ptaskTask.task_handle = task_handle;
        P2ptaskTask.task_handle2 = task_handle2;
        P2ptaskTask.task_is_running = XTRUE;
    }

XDEBUG_EXIT_POINT;
    return P2ptaskTask.xstatus;
}


/*===========================================================================*/
PUBFUNC XSTATUS P2PTASK_SendMessage( _in_ XMSG* msg)
{
    XDEBUG_DEFINE_FUNC_INFO("P2PTASK_SendMessage");

    XSTATUS xstatus     = P2ptaskTask.xstatus;
    int     os_state    = X_NDS_OS_STATUS_OK;

    /* If task's state is not OK, exit */
    XERR_OK_GO(P2ptaskTask.xstatus);

    if ( P2ptaskTask.task_handle != ILLEGAL_TASK_HANDLE)
    {
        os_state = X_NDS_OS_Send_MessageEx(P2ptaskTask.task_handle, msg, sizeof(XMSG));
        XPORTING_XERR_OK_GO(os_state, xstatus);
    }

XDEBUG_EXIT_POINT;
    return xstatus;
}

/*---------------------------------------------------------------------------*/
PRVFUNC void P2PTASK_main( _in_ void* data)
/*!<
  \Description: This is the main function of the task
  \Parameters:
      \- data : not used
  \Returns: None.
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("P2PTASK_main");

    int     task_state;
    XMSG    msg;
    int n;
    char filename[]="DLM\\mp3list.dat";
    int stat;
    char sender_name[] = "Yigal STB";
    char sender_address[4]={10,63,57,11}; /* MG: config */
    char music_dir[]="C:\\music1"; /* MG: config */
    char song1[] = "yig1.mp3";
    char song2[] = "yig2.mp3";
    char send_buf[256];
    int ret_val ;

    /*XSTATUS xstatus = P2ptaskTask.xstatus; */

    printf ("Mp3 start %i\n", 3);

    /* If task's state is not OK, exit */
    XERR_OK_GO(P2ptaskTask.xstatus);

    /* Wait till the task is ready */
    while (P2ptaskTask.task_handle == ILLEGAL_TASK_HANDLE)
    {
        X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec ()/2);
    }

    /* Init modules */
    P2ptaskTask.xstatus = P2PTASK_InitModules();
    XERR_OK_GO(P2ptaskTask.xstatus);

    my_socket = mhw_socket(AF_INET, SOCK_DGRAM, 0);

    printf ("Mp3 downloader open socet %i\n", my_socket);
/*    ret_val=mhw_bind(my_socket, &input_sin, sizeof(input_sin));
    printf("Mp3 downloader bind streaming socket %i\n", ret_val);*/


    /* This is the task's main message loop */
    while ( XTRUE )
    {
        int location=0;

        X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec() );
        printf("starting sending music\n");

        /*Build a packet*/
        o_memset(send_buf , 0 , sizeof(send_buf));
        o_sprintf(&(send_buf[0]), sender_name);
        location += strlen(sender_name)+1;
        o_memcpy(&(send_buf[location]),sender_address, 4);
        location += 4;
        o_sprintf(&(send_buf[location]), music_dir);

        location += strlen(music_dir)+1;
        send_buf[location]= 2;
        location++;
        o_sprintf(&(send_buf[location]), song1);

        location += strlen(song1)+1;
        o_sprintf(&(send_buf[location]), song2);

        location += strlen(song2)+1;
        /*If file is not created crate it from array else get it from file*/
        /*stat= XTVFS_Open(filename, XFS_MODE_DFS | XFS_MODE_CREATE | XFS_MODE_RDWR, 0 , &df_handle);
        printf ("mp3 open for read-write =  %i\n", stat);
        if (stat != X_OK)
                continue; */

        /*Send the packet in UDP*/
        n = mhw_sendto(my_socket, send_buf, location, 0, (struct sockaddr *)&my_sin,sizeof (my_sin));
        printf("sending %d bytes for music\n");
    }
XDEBUG_EXIT_POINT;
    /* Do not terminate modules.
     * The assumption is that since a module was initiated it is always alive */
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS P2PTASK_DispatchMessage( _in_ XMSG* const msg)
/*!<
  \Description: Dispatches the messages to the relevant module
  \Parameters:
      \- msg : The message to be dispatched
  \Returns: None.
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("P2PTASK_DispatchMessage");

    XSTATUS xstatus = P2ptaskTask.xstatus;

    /* If task's state is not OK, exit */
    XERR_OK_GO(P2ptaskTask.xstatus);

    switch ( msg->XCLASS )
    {
        default:
            /*XERR_RAISE(xstatus, XSTATUS_ILLEGAL_P2PTASK_MSG);*/
            break;
    }
    /* When a module fails to process a message or an illegal message was recieved,
     * the task should not stop but to recover and try the next message. */
    if ( xstatus != XSTATUS_OK)
    {
        XERR_RECOVER(xstatus);
    }

XDEBUG_EXIT_POINT;
    return xstatus;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS P2PTASK_InitModules(void)
/*!<
  \Description: Init all the relevant module
  \Parameters:  None.
  \Returns:     XSTATUS_OK if succesfull, an error value otherwise
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("P2PTASK_InitModules");

    XSTATUS xstatus = P2ptaskTask.xstatus;

    printf ("Mp3 init2 %i\n", 3);

    /* If task's state is not OK, exit */
    /*XERR_OK_GO(P2ptaskTask.xstatus);*/
    xstatus = P2P_Init();
XDEBUG_EXIT_POINT;
    return xstatus;
}


static XSTATUS P2P_Init(void)
{
    XDEBUG_DEFINE_FUNC_INFO("P2P_Init");

    int     AddressLen = sizeof(struct sockaddr_in);

    /*XTVFS_OpenContext(&xtvfs_Context); */
    Nboolean is_dir = 0 ;
    char filename[]="DLM\\mp3list.dat";
    int stat;

    char    sin_zero[8];

    o_memset((char *)&my_sin, 0, AddressLen);
    my_sin.sin_family = AF_INET;
    my_sin.sin_addr.s_addr = (unsigned long)inet_addr("10.63.24.57"); /* MG: config */
    my_sin.sin_port = htons((unsigned short)31456); /* MG: config */

    /*o_memset((char *)&input_sin, 0, AddressLen);
    input_sin.sin_family = AF_INET;
    input_sin.sin_addr.s_addr = (unsigned long)inet_addr("10.63.57.218");
    input_sin.sin_port = htons((unsigned short)11111);*/


XDEBUG_EXIT_POINT;
     return XSTATUS_OK;
}




static int DLM_FileEnum(char *path,xtvfsStatusObject *pstat)
{
    XDEBUG_DEFINE_FUNC_INFO("P2PTASK_Init");

    o_strcpy(dir_list[file_counter], path);
    file_counter++ ;
    printf("getting a file =  %s\n", path);


XDEBUG_EXIT_POINT;
    return 0;
}


        /*TODO : Explain the need for the recive process*/
/*---------------------------------------------------------------------------*/
PRVFUNC void P2PTASK_main2( _in_ void* data)
/*!<
  \Description: This is the main function of the task
  \Parameters:
      \- data : not used
  \Returns: None.
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("P2PTASK_main2");

    unsigned int n;
    /*XSTATUS xstatus = P2ptaskTask.xstatus; */

    printf ("Mp3-2 start %i\n", 3);

    /* If task's state is not OK, exit */
    XERR_OK_GO(P2ptaskTask.xstatus);

    /* Wait till the task is ready */
    while (P2ptaskTask.task_handle2 == ILLEGAL_TASK_HANDLE)
    {
        X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec ()/2);
    }

    while ( XTRUE)
    {
        X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec() );
        printf ("p2p2 Do nothing\n");
    }

XDEBUG_EXIT_POINT;
}

void PerformDownloadOperations(void)
{
    int i;

    for ( i=0 ;i< NUM_OF_MP3 ; i++) {
        if (record[i].status == BOOKED_FOR_DOWNLOAD /*  || record[i].status == AVAILABLE*/)
        {
            char file_name[30]="";
            char server_file_name[30]="";
            xtvfsFile filehandle;

            o_strcat(file_name,dirname);
            o_strcat(file_name,"\\");
            o_strcat(file_name,record[i].path);
            o_strcat(server_file_name,"songs/");
            o_strcat(server_file_name,record[i].path);

              /*record[i].status = DOWNLOAD_STARTING; */
            if (XTVFS_Open(file_name, XFS_MODE_DFS | XFS_MODE_CREATE | XFS_MODE_RDWR, 0 , &filehandle) == XTVFS_SUCCEED)
            {
                printf ("open_file succeesed %s\n", file_name);
            }
            else
                printf ("open_file failed %s\n", file_name);

            printf ("calling recvfile %s %s\n", file_name,server_file_name );
            recvfile(filehandle, /*record[i].path */server_file_name, "octet" , 0 , XFALSE);
            printf ("returning  recvfile %s\n", file_name);
            record[i].status = DOWNLOADED;
            XTVFS_Close(filehandle);
            /*mhw_close(socket); */
            /*record[i].status = DOWNLOADED; */
        }
    }
}

/* external APIs */
int DLM_EliminateEntry(int index)
{
    XDEBUG_DEFINE_FUNC_INFO("MP3_LIST_EliminateEntry");
    char file_name[30]="";

    o_strcat(file_name,dirname);
    o_strcat(file_name,"\\");
    o_strcat(file_name,record[index].path);

    printf ("deleting file = %s\n", file_name);
    XTVFS_Delete(file_name);
    record[index].status = AVAILABLE;

XDEBUG_EXIT_POINT;
    return 1;
}

XSTATUS DLM_PlayFileNew(int index, char *buf, int *len, int max_len)
{
    XDEBUG_DEFINE_FUNC_INFO("MP3_LIST_PlayFile");

    /*A temp one to support Nir RPG - return to orig*/
    XI64 psize;
    XLONG phigh ;
    XULONG plow ;

    char file_name[30]="";
    static xtvfsFile t_filehandle;
    static XBOOL file_opened = XFALSE ;

    o_strcat(file_name,dirname);
    o_strcat(file_name,"\\");
    o_strcat(file_name,record[index].path);

    printf ("openning file = %s\n", file_name);

    int file_red ;

    if(!file_opened)
    {
        if (XTVFS_Open(file_name, XFS_MODE_DFS | XFS_MODE_RDWR, 0 , &t_filehandle) == XTVFS_SUCCEED)
        {
            printf ("Play : open_file succeesed %i\n", index);
        }
        else
            printf ("Play : open_file failed %i\n", plow);
        file_opened = XTRUE ;
    }

    XTVFS_GetSize(t_filehandle , &psize);
    XI64GetLong(&psize, &phigh, &plow);
        printf ("The size of the file %i\n", plow);
        printf ("max len = %i\n", max_len);

    /*ask for file size only */
    if (plow > (unsigned long)max_len)
            plow = (unsigned long)max_len;
    file_red = XTVFS_Read(t_filehandle, buf, plow);
        printf ("The read size of the file %i\n", file_red);
        printf ("The text1 of the file . %i %i %i \n", buf[0] ,buf[1], buf[2] );
        /*o_memcpy(buf,msg_text , file_red);*/
    /* XTVFS_Close(filehandle);8/
    *len = file_red;
    /*check result */
XDEBUG_EXIT_POINT;
    return XSTATUS_OK;
}

XSTATUS DLM_PlayFile(int index, char *buf, int *len, int max_len)
{
    XDEBUG_DEFINE_FUNC_INFO("MP3_LIST_PlayFile");

    XI64 psize;
    XLONG phigh ;
    XULONG plow ;

    char file_name[30]="";
    xtvfsFile filehandle;

    o_strcat(file_name,dirname);
    o_strcat(file_name,"\\");
    o_strcat(file_name,record[index].path);

    printf ("openning file = %s\n", file_name);

    int file_red ;

    if (XTVFS_Open(file_name, XFS_MODE_DFS | XFS_MODE_RDWR, 0 , &filehandle) == XTVFS_SUCCEED)
    {
        printf ("Play : open_file succeesed %i\n", index);
    }
    else
        printf ("Play : open_file failed %i\n", plow);

    XTVFS_GetSize(filehandle , &psize);
    XI64GetLong(&psize, &phigh, &plow);
        printf ("The size of the file %i\n", plow);
        printf ("max len = %i\n", max_len);

    /*ask for file size only */
    if (plow > (unsigned long)max_len)
            plow = (unsigned long)max_len;
    file_red = XTVFS_Read(filehandle, buf, plow);
        printf ("The read size of the file %i\n", file_red);
        XDEBUG_TRACE1_3 ("The text1 of the file . %i %i %i \n", buf[0] ,buf[1], buf[2] );
        /*o_memcpy(buf,msg_text , file_red);*/
    XTVFS_Close(filehandle);
    *len = file_red;
    /*check result */
XDEBUG_EXIT_POINT;
    return XSTATUS_OK;
}

int DLM_GetRecord(int index, mp3_record *buf)
{
    XDEBUG_DEFINE_FUNC_INFO("MP3_LIST_GetRecord");

   XDEBUG_TRACE1_2 ("get record before status = %d  index = %d\n", buf->status,index);
    if (index>=NUM_OF_MP3 || index < 0)
        return 0;
    o_memcpy(buf, (char *)(&(record[index])), RECORD_SIZE);
    XDEBUG_TRACE1_2 ("get record after status = %d  index = %d\n", buf->status,index);

XDEBUG_EXIT_POINT;

    return 1;
}
int DLM_SetRecord(int index, mp3_record *buf)
{
    XDEBUG_DEFINE_FUNC_INFO("MP3_LIST_SetRecord");

    if (index>=NUM_OF_MP3 || index < 0)
        return 0;
    o_memcpy((char *)(&(record[index])),buf , RECORD_SIZE);
    /* MP3_LIST_SaveDataFile(); */
XDEBUG_EXIT_POINT;
    return 1;
}


int DLM_StartDownload(int index)
{
    XDEBUG_DEFINE_FUNC_INFO("MP3_LIST_StartDownload");

XDEBUG_EXIT_POINT;
    return 1;
}


/*init function*/
XSTATUS MP3_LIST_Init(void)
{
    XDEBUG_DEFINE_FUNC_INFO("MP3_LIST_Init");

    int         AddressLen = sizeof(struct sockaddr_in);
    Nboolean is_dir = 0 ;
    char filename[]="DLM\\mp3list.dat";
    int stat;
    XI64 psize;

    /*XTVFS_OpenContext(&xtvfs_Context); */

    XTVFS_IsDir(dirname, &is_dir);
    XDEBUG_TRACE1_2 ("checking is_dir %d %i\n", dirname , &is_dir);

    if (!is_dir)
         XTVFS_MkDir(dirname);
        /*If file is not created crate it from array else get it from file*/
    stat= XTVFS_Open(filename, XFS_MODE_DFS | XFS_MODE_CREATE | XFS_MODE_RDWR, 0 , &df_handle);
    printf ("mp3 open for read-write =  %i\n", stat);

    XTVFS_GetSize(df_handle , &psize);
    if (XI64Equal0(&psize))
    {
        MP3_LIST_SaveDataFile();
        printf ("saving data to file %d\n", stat);
    }
    else
        MP3_LIST_GetDataFile();
    /*init sin to connect Yigal computer*/
    char    sin_zero[8];

    //Dmitry: moved to TFTPAdapter
    //o_memset((char *)&sin, 0, AddressLen);
    //sin.sin_family = AF_INET;
    //sin.sin_port = htons((unsigned short)69);
    //sin.sin_addr.s_addr = (unsigned long)inet_addr("10.63.24.57");
XDEBUG_EXIT_POINT;
     return XSTATUS_OK;
}

void MP3_LIST_SaveDataFile()
{
    XDEBUG_DEFINE_FUNC_INFO("MP3_LIST_SaveDataFile");
    int ret_size ;
    int i=0 ;

    return ;
    for ( i=0; i<NUM_OF_MP3 ;  i++) {
        ret_size = XTVFS_Write(df_handle, (char *)(&(record[i])) ,RECORD_SIZE ,(XTVFS_Trans) (-1));
        printf ("MP3_LIST_SaveDataFile =  %i\n",ret_size);
    }
XDEBUG_EXIT_POINT;

}
void MP3_LIST_GetDataFile()
{
    XDEBUG_DEFINE_FUNC_INFO("MP3_LIST_GetDataFile");

    int i=0 ;
    for ( i=0; i<NUM_OF_MP3; i++) {
        XTVFS_Read(df_handle, (char *)(&(record[i])) ,RECORD_SIZE );
    }
XDEBUG_EXIT_POINT;
}

/* HACK: resolve linking errors */

void recvfile(const xtvfsFile filehandle, const char *name,
              const char *mode, const int with_pauses, const XBOOL vfs) {
}


void sendfile(const xtvfsFile filehandle, const char *name,
              const char *mode, const XBOOL vfs) {
}


