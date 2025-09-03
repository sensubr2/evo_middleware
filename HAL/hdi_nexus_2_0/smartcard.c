#include "type.h"
#include "hditype.h"
#include "hdimodem.h"
#include "type.h"

//#include "nexus_platform.h"
#if NEXUS_HAS_SMARTCARD
#include "nexus_smartcard.h"
#endif
#include "bstd.h"
#include "bkni.h"
#include <stdio.h>
#include <string.h>
#include <unistd.h>

#include "nxclient.h"

#include <pthread.h>

#if NEXUS_HAS_SMARTCARD
unsigned char g_resetdata[] = {
    0x3F,  0xFA,  0x11,  0x25,  0x02,  0x00,  0x21,
    0xB0,  0xA1,  0x04,  0x05,  0x06,  0x07,  0x08,  0x09,  0x0A};

#define TOTAL_COMMANDS 4
#define BUFSIZE 16

struct commands {
    int num_send;
    unsigned char send[264];
    int num_receive;
    unsigned char receive[264];
} g_commands[4] = {
    {5, {0x00, 0x42, 0x00, 0x00, 0x01}, 1, {0x42}}, /* Sending NDS Baud Rate */
    {1, {0x00}, 2, {0x90,0x00}},                /* Set to 9600 baud */
    {5, {0x00, 0x84,  0x00,  0x84,  0x00}, 3, {0x84,  0x90,  0x00}}, /* Sending NDS Procedure: */
    {5, {0x00, 0x84,  0x90,  0x00,  0x00}, 2, {0x90,  0x00}}    /* Sending NDS Procedure: */
    };

struct atr {
    char buf[BUFSIZE];
    unsigned char size;
    unsigned char protocol[16];
    NEXUS_SmartcardSettings settings;
} atr;


#define FAIL() \
    do {printf("Failed on line %d\n", __LINE__); goto error; } while (0)


static void ResetInterface(NEXUS_SmartcardHandle smartcard);
static int ResetCard(NEXUS_SmartcardHandle smartcard);

int prev_returnrd_value = 0xFF, cardPresentFlag = 0xFF;

#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <errno.h>
#include <string.h>
#include <sys/types.h>
#include <time.h>

static int sc_listenfd    = 0;
static int sc_connfd[2] = {0xABCD, 0xABCD};

extern int live_playing_count;

void* smartcard_notofication_task(void *ptr)
{
    int     client_id       = (int)ptr;

    sc_connfd[client_id] = accept(sc_listenfd, (struct sockaddr*)NULL, NULL);

    printf("%d %s>>%s() - client_id = %d, sc_connfd %d\n", __LINE__, __FILE__, __FUNCTION__, client_id, sc_connfd[client_id]);
    /*while(1)
    {
        sleep(100);
    }*/
}

void init_smartcard_notofication_task(void)
{
    int         rc;
    int         bind_err;
    pthread_t   thread_id;
    struct sockaddr_in serv_addr;

    sc_listenfd = socket(AF_INET, SOCK_STREAM, 0);
    //printf("%d %s>>%s() - socket() - sc_listenfd = %u\n", __LINE__, __FILE__, __FUNCTION__, sc_listenfd);
    memset(&serv_addr, '0', sizeof(serv_addr));

    serv_addr.sin_family        = AF_INET;
    serv_addr.sin_addr.s_addr   = htonl(INADDR_ANY);
    serv_addr.sin_port          = htons(5000);

    bind_err = bind(sc_listenfd, (struct sockaddr*)&serv_addr, sizeof(serv_addr));
    //printf("%d %s>>%s() - bind() = %u\n", __LINE__, __FILE__, __FUNCTION__, bind_err);
    bind_err = listen(sc_listenfd, 10);
    //printf("%d %s>>%s() - listen() = %u\n", __LINE__, __FILE__, __FUNCTION__, bind_err);

    rc = pthread_create(&thread_id, NULL, smartcard_notofication_task, (void *)0);
    if (0 != rc) {
        printf("smartcard_notofication_task Create Failed\n");
        return -1;
    }
    rc = pthread_create(&thread_id, NULL, smartcard_notofication_task, (void *)1);
    if (0 != rc) {
        printf("smartcard_notofication_task Create Failed\n");
        return -1;
    }
    return 0;
}

int get_smartcardInsertionStatus(void)
{
    //printf("%d %s>>%s() - cardPresentFlag = %d\n", __LINE__, __FILE__, __FUNCTION__, cardPresentFlag);
    return cardPresentFlag;
}

static void card_callback(void *context, int param)
{
    int                     err         = 0;
    NEXUS_Error             rc          = NEXUS_SUCCESS;
    NEXUS_SmartcardHandle   smartcard   = (NEXUS_SmartcardHandle)context;
    NEXUS_SmartcardStatus   status      = {0};
    static int  init_flag = 0;
    char    sendBuff[1025]  = {0};

    BSTD_UNUSED(param);
    rc = NEXUS_Smartcard_GetStatus(smartcard, &status);

    cardPresentFlag = status.cardPresent;
    printf("%d %s>>%s() - rc %d, smartcard 0x%X, cardPresent = %d, state = %d, iccClockFrequency = %u\n",
            __LINE__, __FILE__, __FUNCTION__, rc, smartcard, status.cardPresent, status.state, status.iccClockFrequency);

    //printf("%d %s>>%s() - accept() = %u, live_playing_count %d, card_status %d %d\n",
        //__LINE__, __FILE__, __FUNCTION__, sc_connfd, live_playing_count, prev_returnrd_value, cardPresentFlag);

    //if((prev_returnrd_value != cardPresentFlag) && live_playing_count)
    if(sc_connfd[0] != 0xABCD)
    {
        memset(sendBuff, 0, sizeof(sendBuff));
        snprintf(sendBuff, sizeof(sendBuff), "%d\r\n", cardPresentFlag);
        err = write(sc_connfd[0], sendBuff, strlen(sendBuff));
        printf("%d %s>>%s() - sc_connfd[0] - write() = %u\n", __LINE__, __FILE__, __FUNCTION__, err);
        prev_returnrd_value = cardPresentFlag;
    }

    if(sc_connfd[1] != 0xABCD)
    {
        memset(sendBuff, 0, sizeof(sendBuff));
        snprintf(sendBuff, sizeof(sendBuff), "%d\r\n", cardPresentFlag);
        err = write(sc_connfd[1], sendBuff, strlen(sendBuff));
        printf("%d %s>>%s() - sc_connfd[1] - write() = %u\n", __LINE__, __FILE__, __FUNCTION__, err);
        prev_returnrd_value = cardPresentFlag;
    }

    if(rc)
    {
        printf("%d %s>>%s() - sc_connfd[1] - rc() = %d\n", __LINE__, __FILE__, __FUNCTION__, rc);
    }
}

#endif /* NEXUS_HAS_SMARTCARD */

NEXUS_SmartcardHandle g_smartcard;

HDI_STATUS init_smartcard(void)
{
#if NEXUS_HAS_SMARTCARD
    /* Open will block until the card is inserted. */
    NEXUS_SmartcardHandle smartcard;
    unsigned char buf[BUFSIZE];
    int n, counter = 0;
    int loops;
    int i;
    NEXUS_Error rc ;
    NEXUS_Error errCode;

#if 0
    if(0 && NEXUS_Platform_Init(NULL)){
        printf("Init failed");
        FAIL();
    }
#else
    {

#if 0
        NEXUS_Error                     nerror            = NEXUS_SUCCESS;

        NxClient_JoinSettings            joinSettings    = {0};
        NxClient_GetDefaultJoinSettings(&joinSettings);
        snprintf(joinSettings.name, NXCLIENT_MAX_NAME, "%s", "smart_card");

        nerror = NxClient_Join(&joinSettings);
        printf("%d %s>>%s() - NxClient_Join() - nerror %d\n", __LINE__, __FILE__, __FUNCTION__, nerror);
#endif
    }
#endif

    BKNI_Memset(&atr, 0, sizeof(atr));

    NEXUS_Smartcard_GetDefaultSettings(&atr.settings);
    atr.settings.standard = /*NEXUS_SmartcardStandard_eIso;*/ NEXUS_SmartcardStandard_eNds;
    smartcard    = NEXUS_Smartcard_Open(0, &atr.settings);
    g_smartcard    = smartcard;

    if ( NULL == smartcard )
    {
        printf("%d %s>>%s() - Unable to open smartcard\n", __LINE__, __FILE__, __FUNCTION__);
        return -1;
    }

    errCode = NEXUS_Smartcard_Reset(smartcard, false); /* This may error if no card is present, the error may be safely ignored.  It is required to finish the interface initialization. */
    printf("%d %s>>%s() - smartcard 0x%X, errCode %d\n", __LINE__, __FILE__, __FUNCTION__, smartcard, errCode);

    errCode |= NEXUS_Smartcard_DetectCard(smartcard);  /* This should block until a smartcard is inserted */
    printf("%d %s>>%s() - smartcard 0x%X, errCode %d\n", __LINE__, __FILE__, __FUNCTION__, smartcard, errCode);

    if(errCode)
    {
        cardPresentFlag = 0;    //card not present
    }
    else
    {
        cardPresentFlag = 1;    //card present
    }

    /* You must reset the interface after opening. */
    /* ResetInterface(smartcard); */

    atr.settings.cardCallback.callback     = card_callback;
    atr.settings.cardCallback.context     = smartcard;
    errCode = NEXUS_Smartcard_SetSettings(smartcard, &atr.settings);
    printf("%d %s>>%s() - smartcard 0x%X, errCode %d\n", __LINE__, __FILE__, __FUNCTION__, smartcard, errCode);

    //init_smartcard_notofication_task();

#if 0
    loops = 0;
    while (counter < 30) {
        if (loops == 0)
            i = 0;
        else
            i = 2; /* don't repeat the 1st two commands */
        for ( ; i<TOTAL_COMMANDS; i++) {
            /*printf("bsmartcard_write\n"); */
            rc = NEXUS_Smartcard_Write(smartcard, g_commands[i].send, g_commands[i].num_send, (size_t *)&n);
            if (rc) {
                ResetInterface(smartcard);
                goto startover;
            }

            if (n != g_commands[i].num_send)
                FAIL();

            /*printf("bsmartcard_read\n"); */
            rc = NEXUS_Smartcard_Read(smartcard, buf, g_commands[i].num_receive, (size_t *)&n);
            if (rc) {
                ResetInterface(smartcard);
                goto startover;
            }
            if (n != g_commands[i].num_receive || memcmp(g_commands[i].receive, buf, n))
            {
                ResetInterface(smartcard);
                goto startover;
            }
        }
        printf("Successful transaction.\n");
        counter++;
        loops++;
        continue;
startover:
        i = -1;
        loops = 0;
    }
#endif

#if 0
    printf("%d %s>>%s() - Press enter to exit.\n", __LINE__, __FILE__, __FUNCTION__);
    getchar();
    NEXUS_Smartcard_Deactivate(smartcard);

error:
    NEXUS_Smartcard_Close(smartcard);
#else
#endif /* NEXUS_HAS_SMARTCARD */
#endif
    return 0;
}

#if NEXUS_HAS_SMARTCARD
static int DecodeTSByte(char ts){
    if (ts == 0x3f) {
        fprintf(stderr, "TS = %02x, Inverse Convention\n", ts); return BERR_SUCCESS;
    }
    else if (ts == 0x3b) {
        fprintf(stderr, "TS = %02x, Direct Convention\n", ts); return BERR_SUCCESS;
    }
    else {
        fprintf(stderr, "TS = %02x, Unknown Convention\n", ts);
    }
    return BERR_NOT_SUPPORTED;
}

static void DecodeT0Byte(char t0, unsigned int  *k){
    *k = (unsigned int)(t0 & 0x0f);
}

static void DecodeTA1Byte(char ta1){
    atr.settings.fFactor = (ta1 >> 4) & 0x0f;
    atr.settings.dFactor = ta1 & 0x0f;
}

static void DecodeTB1Byte(char tb1)
{
    BSTD_UNUSED(tb1);
}

static int DecodeTD1Byte(char td1){
    unsigned char t = td1 & 0x0f;

    atr.protocol[t] = 1;

    switch (t) {
        case 0:
            atr.settings.protocol = NEXUS_SmartcardProtocol_eT0;
            break;
        case 1:
            atr.settings.protocol = NEXUS_SmartcardProtocol_eT1;
            break;
        case 14:
            atr.settings.protocol = NEXUS_SmartcardProtocol_eT14;
            break;
        default:
            fprintf(stderr, "Unsupported protocol %02x\n", t);
    }
    return BERR_SUCCESS;
}
static int DecodeAtr(void){
    int n=0;
    unsigned int k=0;
    int t0, td1;

    if(DecodeTSByte(atr.buf[n++])) return BERR_NOT_SUPPORTED;

    t0 = atr.buf[n++];
    DecodeT0Byte(t0, &k) ;

    if (t0  & 0x10 ) {
        DecodeTA1Byte(atr.buf[n++]);
    }
    else {
        atr.settings.fFactor = 1;
        atr.settings.dFactor = 1;
    }

    if(t0 & 0x20) {
        DecodeTB1Byte(atr.buf[n++]);
    }

    if (t0 & 0x40) {
        atr.settings.extraGuardTime.value = atr.buf[n++];
        atr.settings.extraGuardTime.unit = NEXUS_TimerUnit_eEtu;
    }
    else {
        atr.settings.extraGuardTime.value = 0;
    }
    if (t0 & 0x80) {
        td1 = atr.buf[n++];
        DecodeTD1Byte(td1);
    }

    return 0;
}

static int ResetCard(NEXUS_SmartcardHandle smartcard)
{
    NEXUS_Error errCode;

    if((errCode = NEXUS_Smartcard_ResetCard(smartcard, (void *)atr.buf, BUFSIZE, (size_t *)(&atr.size))))
    {
        printf("%d %s>>%s() - errCode %d\n", __LINE__, __FILE__, __FUNCTION__, errCode);
        FAIL();
    }

    if((errCode = DecodeAtr()))
    {
        printf("%d %s>>%s() - errCode %d\n", __LINE__, __FILE__, __FUNCTION__, errCode);
        FAIL();
    }

    return 0;
error:
    return -1;
}


/*
Reset the interface.

If the card is not present, or if the bsmartcard_reset_card fails,
we must call bsmartcard_reset to reset the interface. i
The result is that this function blocks until a card is inserted.

The reason it must do this is that any error on any function might simply be
the removal of the card.
*/
static void ResetInterface(NEXUS_SmartcardHandle smartcard)
{
    NEXUS_Error errCode;

    /*while(1)*/
    if(1)
    {
        if (NEXUS_Smartcard_Reset(smartcard, false))
        {
            printf("%d %s>>%s() - errCode %d\n", __LINE__, __FILE__, __FUNCTION__, errCode);
            /*continue;*/
        }

        errCode = NEXUS_Smartcard_DetectCard(smartcard);

        if(errCode)
        {
            printf("%d %s>>%s() - errCode %d\n", __LINE__, __FILE__, __FUNCTION__, errCode);
        }

        if(0 != ResetCard(smartcard))
        {
            printf("%d %s>>%s() - error in reseting smartcard\n", __LINE__, __FILE__, __FUNCTION__);
            /* break */
        }
    }
}
#endif




