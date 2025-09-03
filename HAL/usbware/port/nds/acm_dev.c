/*****************************************************************************
*  Copyright (c) 2011  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  Core 4.0
*  Task/Module Name    :  ACM device configuration
*  File Name           :  acm_dev.c
*  Author              :  Thangarasu K
*  Originated          :  01Aug2011
*
*  Description         :  This allows to send/receive data to acm device,
*                         configure acm device and handle attach/detach 
*                         notification from the acm device.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.1  $$Author:   thangarasuk  $$Date:   July 25 2011 15:54:34  $
*
******************************************************************************/
#include <port/nds/includes.h>
#include "uw_host_cdc_acm.h"
#include "acm_dev.h"
#include "jos.h"
#include "type.h"
#include "ucos.h"

#include "uw_host_devmon.h"
#include "uw_osw_pnp.h"
#include <jclass/jcdc/jcdc_general.h>
#include <dev/usb/usbdevs.h>
#include <jclass/jcdc/jcdc_acm.h>
#include "apitype.h"
#include "ual.h"

/* This can be enabled to get the data dump */
/* #define ACM_DEV_DATA_DUMP */

#define ACM_DEV_AT_COMMAND_HANGUP_LENGTH 4 /* ATH0 */

#define MULTI_DATA_SEND_REQ_SUPPORT
#define USE_CORE_BUFFER_FOR_SEND

#define ACM_DEV_READ_BUFF_SIZE  512

#define ACM_DEV_MAX_DATA_SEND_REQ             8
#define ACM_DEV_SEND_REQUEST_NEW_REQUIRED     1
#define ACM_DEV_SEND_REQUEST_PREV_REQUIRED    2
#define ACM_DEV_SEND_REQUEST_NOTREQUIRED      3

#define ACM_DEV_TX_MODE_COMMAND             1
#define ACM_DEV_TX_MODE_DATA                0

#define ACM_DEV_RX_RESPONSE_EXPECTED        1
#define ACM_DEV_RX_RESPONSE_NOT_EXPECTED    0

#define ACM_DEV_MAX_RESPONSE_LENGTH         50
#define ACM_DEV_ECHO_RESPONSE               "\x0D\x0A^"

#define ACM_DEV_NOT_ATTACHED    0
#define ACM_DEV_ATTACHED        1

typedef struct tag_acm_rx_context 
{
    uint8_t             buff[ACM_DEV_READ_BUFF_SIZE];
    mem_desc_t          mem_desc;
} ACM_RX_CONTEXT;

typedef struct tag_acm_tx_context 
{
    uint8_t             *os_buff;
    ULONG               size;
    mem_desc_t          mem_desc;
    ULONG               to_send;
    ULONG               sent;
    TAG                 tag;
    UBYTE               qualifier;
} ACM_TX_CONTEXT;

typedef struct tag_acm_device
{
    uwh_cdc_dev_h               dev;
    bool_t                      attached;
    uint32_t                    dev_id;
    jtask_h                     read_task;
    ACM_RX_CONTEXT              rx;
    ACM_TX_CONTEXT              tx;
    uwh_acm_line_coding_t       lc;
    uint16_t                    ctrlout;
    uint16_t                    ctrlin;

    /* Data for NDS specific purposes */
    ACM_TX_CONTEXT              tx_list[ACM_DEV_MAX_DATA_SEND_REQ];
    UBYTE                       current_send_request_index;
    UBYTE                       current_send_done_index;

    GetRxBuffer                 cb_rx_get_buffer;   /* Call back func to get Core buffer */
    RxComplete                  cb_rx_complete;     /* Call back func to inform core the receive completion */
    TxComplete                  cb_tx_completed;    /* Call back func to inform core the tranfer completion */
    UBYTE                       op_mode;

    USHORT                      response_length;
    UBYTE                       *response;
    USHORT                      exp_response_length;
    UBYTE                       respose_expected;
} ACM_DEVICE;

typedef void *desc_h;

/* extern functions */
extern result_t FillCoreDeviceDesc(desc_h dev_h, OSW_PNP_DEV_INFO *pnp_dev);

/* Local static functions */
static void ACMReadTask(void *data);

static result_t ACMSend(ACM_DEVICE *acm_dev);

static result_t ACMReadCmdDone(uwh_cdc_app_h app_ctx, 
                          void *app_priv, 
                          mem_desc_h buffer,
                          ULONG act_len, 
                          result_t status);

static void ACMSendCmdDone(uwh_cdc_app_h app_ctx, 
                          void *app_priv, 
                          mem_desc_h buffer,
                          ULONG act_len, 
                          result_t status);

static result_t ACMNotifyPnPDeviceStatusToCore(ACM_DEVICE *softc, 
                                               OSW_PNP_DEV_EVENT pnp_status);
static result_t ACMInitSendRequestList(
    uwh_cdc_app_h app_ctx);

static result_t ACMGetSendRequestListFreeIndex(
    uwh_cdc_app_h app_ctx, 
    UBYTE *free_index);

static result_t ACMUpdateSendRequestList(
    uwh_cdc_app_h app_ctx,
    UBYTE *buffer_p, 
    USHORT num_bytes,
    TAG request_tag,
    UBYTE event_qualifier);

static result_t ACMUpdateSendDone(
    uwh_cdc_app_h app_ctx);

static result_t ACMPrepareForSendRequest(
    uwh_cdc_app_h app_ctx,
    UBYTE *send_request_flag);

static result_t ACMGetAcmDevContext(
    ACM_DEVICE *acm_dev);

static result_t ACMAttach(uwh_cdc_dev_h dev_ctx, 
                        uint8_t capabilities,
                        uwh_cdc_app_h *app_ctx);

static void ACMDetach(uwh_cdc_app_h app_ctx);

static void ACMNetConnection(uwh_cdc_app_h app_ctx, 
    bool_t connection_status);

static void ACMResponseAvailable(uwh_cdc_app_h app_ctx);

static void ACMSerialState(uwh_cdc_app_h app_ctx,
    uint16_t serial_state);

static const ULONG baud_rates[] = 
{
    110,    300,    600,    1200,   1800, 
    2400,   3600,   4800,   7200,   9600, 
    14400,  19200,  28800,  38400,  57600, 
    76800,  115200 
};

static ACM_DEVICE *g_acm_dev = NULL;

static ULONG g_dev_id = 0;

UBYTE response_data[ACM_DEV_MAX_RESPONSE_LENGTH];

OS_EVENT    *command_send_sem = NULL;

static uwh_acm_callbacks_t acm_handle_cb = 
{
    ACMAttach,
    ACMDetach,
    ACMNetConnection,
    ACMResponseAvailable,
    ACMSerialState
};

static result_t ACMSetupPort(ACM_DEVICE *acm_dev);
static result_t ACMSetupPortBeforeHangup(ACM_DEVICE *acm_dev);

/*******************************************************************************
 *
 *  Function Name : ACMAttach
 *  Description   : ACM device attach callback function
 *  Parameters    : uwh_cdc_dev_h dev_ctx   - device context
 *                  uint8_t capabilities    - device capabilities
 *                  uwh_cdc_app_h *app_ctx  - application context
 *  Changes       :
 *  Returns       : result_t
 *
 ******************************************************************************/
static result_t ACMAttach(uwh_cdc_dev_h dev_ctx, 
                        uint8_t capabilities,
                        uwh_cdc_app_h *app_ctx)
{
    result_t rc = UWE_OK;

    DECLARE_FNAME("attach");
    DBG_V(DPORT_ACM, ("%s: Enter %x [capabilities: %x]\n", fname, dev_ctx, capabilities));

    do
    {
        /* Get memory for ACM Device structure */
        g_acm_dev = (ACM_DEVICE *)jmalloc(sizeof(ACM_DEVICE), M_ZERO);
        if (!g_acm_dev)
        {
            DBG_E(DPORT_ACM, ("%s: Error allocating internal context\n", fname));
            rc = UWE_NOMEM;
            break;
        }

        /* Store device context into ACM device structure */
        g_acm_dev->dev = dev_ctx;

        /* Update Memory descriptors */
        MEM_DESC_SET(&g_acm_dev->rx.mem_desc, &g_acm_dev->rx.buff, 0, NULL);
        /* Give read function for scheduling */
        rc = jtask_init(&g_acm_dev->read_task, TASK_CLASS_DRIVER);
        if (rc != UWE_OK)
        {
            DBG_E(DPORT_ACM, ("%s: Error initializing read task, %d '%s'\n", rc,
                uwe_str(rc), fname));
            break;
        }

        /* Update device id */
        g_acm_dev->dev_id = g_dev_id;

        /* Update attached status */        
        g_acm_dev->attached = ACM_DEV_ATTACHED;

        *app_ctx = (uwh_cdc_app_h)g_acm_dev;

        /* Notification of the status to core */
        rc = ACMNotifyPnPDeviceStatusToCore(g_acm_dev, OSW_PNP_DEV_PLUGGED);
        if(rc != UWE_OK)
        {
            DBG_V(DPORT_ACM,("%s ACMNotifyPnPDeviceStatusToCore Failed with %d \n", fname, rc));
            break;
        }

        /* initialise the send request list */
        rc = ACMInitSendRequestList(g_acm_dev);
        if(rc != UWE_OK)
        {
            DBG_V(DPORT_ACM,("%s ACMInitSendRequestList Failed with %d \n", fname, rc));
            break;
        }

        g_dev_id++;
    }
    while(FALSE);

    if(rc != UWE_OK)
    {
        /* In case of error, clear the information */
        *app_ctx = NULL;
    
        if (g_acm_dev->read_task)
        {
            jtask_uninit(g_acm_dev->read_task);
        }
    
        if (g_acm_dev)
        {
            jfree(g_acm_dev);
            g_acm_dev = NULL;
        }
    }

    DBG_V(DPORT_ACM, ("%s: Ok\n", fname));

    return rc;
}

/*******************************************************************************
 *
 *  Function Name : ACMDetach
 *  Description   : ACM device detach callback function
 *  Parameters    : uwh_cdc_dev_h dev_ctx   - device context
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
static void ACMDetach(uwh_cdc_app_h app_ctx)
{
    result_t rc = UWE_OK;
    ACM_DEVICE *acm_dev = (ACM_DEVICE *)app_ctx;

    DECLARE_FNAME("detach");
    DBG_V(DPORT_ACM, ("%s: Enter\n", fname));

    do
    {
        /* Null pointer validation */
        if (!acm_dev)
        {
            rc = UWE_PARAM;
            break;
        }

        /* Update status as detached */
        acm_dev->attached = ACM_DEV_NOT_ATTACHED;
    
        uwh_acm_disable(acm_dev->dev);
    
        if (acm_dev->read_task)
        {
            jtask_uninit(acm_dev->read_task);
        }

        /* Notification of the status to core */
        rc = ACMNotifyPnPDeviceStatusToCore(acm_dev, OSW_PNP_DEV_UNPLUGGED);    
        if(rc != UWE_OK)
        {
            DBG_V(DPORT_ACM,("%s: ACMNotifyPnPDeviceStatusToCore Failed with %d \n",fname, rc));
        }    
    
        /* initialise the send request list */
        /* Eventhough this is not required to be reset, it is done */
        rc = ACMInitSendRequestList(acm_dev);
        if(rc != UWE_OK)
        {
            DBG_V(DPORT_ACM,("%s ACMInitSendRequestList Failed with %d \n", fname, rc));
        }
    }
    while(FALSE);

    jfree(acm_dev);
    DBG_V(DPORT_ACM, ("%s: Ok\n", fname));
}

/*******************************************************************************
 *
 *  Function Name : ACMNetConnection
 *  Description   : ACM device net connection callback function
 *  Parameters    : uwh_cdc_dev_h dev_ctx       - device context
 *                  bool_t connection_status    - connection status
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
static void ACMNetConnection(uwh_cdc_app_h app_ctx, 
    bool_t connection_status)
{
    DECLARE_FNAME("net_connection");
    DBG_V(DPORT_ACM, ("%s: Enter\n", fname));
    DBG_V(DPORT_ACM, ("%s: Ok\n", fname));
}

/*******************************************************************************
 *
 *  Function Name : ACMResponseAvailable
 *  Description   : ACM device response callback function
 *  Parameters    : uwh_cdc_dev_h dev_ctx       - device context
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
static void ACMResponseAvailable(uwh_cdc_app_h app_ctx)
{
    DECLARE_FNAME("response_available");
    DBG_V(DPORT_ACM, ("%s: Enter\n", fname));
    DBG_V(DPORT_ACM, ("%s: Ok\n", fname));
}

/*******************************************************************************
 *
 *  Function Name : ACMSerialState
 *  Description   : ACM device serial state callback function
 *  Parameters    : uwh_cdc_dev_h dev_ctx       - device context
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
static void ACMSerialState(uwh_cdc_app_h app_ctx,
    uint16_t serial_state)
{
    DECLARE_FNAME("serial_state");
    DBG_V(DPORT_ACM, ("%s: Enter\n", fname));
    DBG_V(DPORT_ACM, ("%s: Ok\n", fname));
}

/*******************************************************************************
 *
 *  Function Name : acm_dev_init
 *  Description   : ACM device intialisation function
 *  Parameters    : none
 *  Changes       :
 *  Returns       : result_t
 *
 ******************************************************************************/
result_t acm_dev_init(void)
{
    result_t rc = UWE_OK;
    DECLARE_FNAME("acm_dev_init");

    DBG_V(DPORT_ACM, ("%s: Enter\n", fname));

    rc = uwh_acm_register(&acm_handle_cb);
    if(UWE_OK != rc)
    {
        DBG_E(DPORT_ACM, ("%s: Failed to register ACM driver %s\n", fname,uwe_str(rc)));
    }

    DBG_V(DPORT_ACM, ("%s: Ok\n", fname));

    return UWE_OK;
}

/*******************************************************************************
 *
 *  Function Name : acm_dev_uninit
 *  Description   : ACM device un-intialisation function
 *  Parameters    : none
 *  Changes       :
 *  Returns       : none
 *
 ******************************************************************************/
void acm_dev_uninit(void)
{
    DECLARE_FNAME("acm_dev_uninit");

    DBG_V(DPORT_ACM, ("%s: Enter\n", fname));

    uwh_acm_unregister();

    DBG_V(DPORT_ACM, ("%s: Ok\n", fname));
}

/*******************************************************************************
 *
 *  Function Name : ACMReadDone
 *  Description   : Read done call back function
 *  Parameters    : uwh_cdc_dev_h dev_ctx   - device context
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
static void ACMReadDone(uwh_cdc_app_h app_ctx, 
                    void *app_priv, 
                    mem_desc_h buffer,
                    ULONG act_len, 
                    result_t status)
{
    ACM_DEVICE *acm_dev = (ACM_DEVICE *)app_ctx;
    STATUS ret_err;
    UAL_PACKET_TRANSFER_PARAMS rx_params;
    ULONG copy_len;
    result_t rc = UWE_OK;

    DECLARE_FNAME("ACMReadDone");

    DBG_V(DPORT_ACM, ("%s: Enter, status '%s', len = %d\n", fname,
        uwe_str(status), act_len));

    do
    {
        /* Null pointer validation */
        if(!acm_dev)
        {
           DBG_E(DPORT_ACM, ("%s: Error acm_dev is NULL\n", fname));
           rc = UWE_PARAM;
           break;
        }
        
        if (!acm_dev->attached)
        {
            DBG_E(DPORT_ACM, ("%s: Error Device is not attached\n", fname));
            rc = UWE_PARAM;
            break;
        }

        if (status != UWE_OK)
        {
            DBG_W(DPORT_ACM, ("%s: Error %d '%s'\n", fname, status,
                uwe_str(status)));
            rc = UWE_OK;
            break;
        }

        if (!act_len)
        {
            DBG_W(DPORT_ACM, ("%s: Receive zero length\n", fname));
            rc = UWE_OK;
            break;
        }

        if(NULL != strstr(&acm_dev->rx.buff[0],ACM_DEV_ECHO_RESPONSE))
        {
            DBG_W(DPORT_ACM, ("%s: Ignoring echo response\n", fname));

#ifdef ACM_DEV_DATA_DUMP
            /* For internal testing */
            {
                int_t i;
                for(i = 0; i < act_len; i++)
                {
                    os_printf("%x  char %c", acm_dev->rx.buff[i],acm_dev->rx.buff[i]);
                }
            }
#endif
            break;
        }
        
        if(ACM_DEV_TX_MODE_COMMAND == acm_dev->op_mode)
        {
           rc = ACMReadCmdDone(app_ctx,app_priv,buffer,act_len,status);
           break;
        }

        DBG_V(DPORT_ACM, ("%s: data response\n", fname));
    
#ifdef ACM_DEV_DATA_DUMP
        /* For internal testing */
        {
            int_t i;
            for(i = 0; i < act_len; i++)
            {
                os_printf("%c, 0x%x", acm_dev->rx.buff[i],acm_dev->rx.buff[i]);
            }
        }
#endif
    
        if (!acm_dev->cb_rx_get_buffer || !acm_dev->cb_rx_complete)
        {
            DBG_W(DPORT_ACM, ("%s: Zero callback(s), cb_rx_get_buffer = %p, "
                "acm_dev->cb_rx_complete = %p\n", fname, acm_dev->cb_rx_get_buffer,
                acm_dev->cb_rx_complete));
    
            rc = UWE_OK;
            break;
        }

        jsafe_leave();
        ret_err = acm_dev->cb_rx_get_buffer(ACM_DEV_READ_BUFF_SIZE, &rx_params);
        jsafe_enter();
        if (ret_err != OK)
        {
            DBG_E(DPORT_ACM, ("%s: CORERequest RxDataBuffer fail\n", fname));
            rc = UWE_OK;
            break;
        }

        if (act_len < rx_params.main_transfer_size)
        {
            copy_len = act_len;
        }
        else
        {
            copy_len = rx_params.main_transfer_size;
        }

        j_memcpy(rx_params.write_p, acm_dev->rx.buff, copy_len);

        if (copy_len < act_len && rx_params.additional_transfer_size)
        {
            j_memcpy(rx_params.buffer_start_p, acm_dev->rx.buff + copy_len, act_len - copy_len);
        }

        jsafe_leave();
        ret_err = acm_dev->cb_rx_complete(act_len);
        jsafe_enter();
        if (ret_err != OK)
        {
            DBG_E(DPORT_ACM, ("%s: CORERS232RxDataTransferred fail\n", fname));
        }
    
    }
    while(FALSE);

    if((acm_dev) && (UWE_OK == rc))
    {
        j_memset(&acm_dev->rx.buff[0], 0, act_len);
        jtask_schedule(acm_dev->read_task, 0, ACMReadTask, acm_dev);
    }

    DBG_V(DPORT_ACM, ("%s: Ok\n", fname));
}

/*******************************************************************************
 *
 *  Function Name : ACMReadCmdDone
 *  Description   : Read command done call back function
 *  Parameters    : uwh_cdc_dev_h dev_ctx   - device context
 *  Changes       :
 *  Returns       : result_t
 *
 ******************************************************************************/
static result_t ACMReadCmdDone(uwh_cdc_app_h app_ctx, 
                          void *app_priv, 
                          mem_desc_h buffer,
                          ULONG act_len, 
                          result_t status)
{
    ACM_DEVICE *acm_dev = (ACM_DEVICE *)app_ctx;
    result_t rc = UWE_OK;
    int temp = act_len;

    DECLARE_FNAME("ACMReadCmdDone");

    DBG_V(DPORT_ACM, ("%s: Enter, status '%s', len = %d\n", fname,
        uwe_str(status), act_len));

    do
    {
        /* Null pointer validation */
        if (!acm_dev)
        {
            DBG_E(DPORT_ACM, ("%s: Error acm_dev is NULL\n", fname));
            rc = UWE_NODEV;
            break;
        }    
        
        if (!acm_dev->attached)
        {
            DBG_E(DPORT_ACM, ("%s: Error Device is not attached \n", fname));
            rc = UWE_NODEV;
            break;
        }

        if (status != UWE_OK)
        {
            DBG_W(DPORT_ACM, ("%s: Error %d '%s'\n", fname, status,
                uwe_str(status)));
            rc = UWE_PARAM;
            break;
        }
        
        if (!act_len)
        {
            DBG_W(DPORT_ACM, ("%s: Receive zero length\n", fname));
            rc = UWE_OK;
            break;
        }

        DBG_V(DPORT_ACM, ("%s: command response\n", fname));

#ifdef ACM_DEV_DATA_DUMP
        /* For internal testing */
        {
            int_t i;
            for(i = 0; i < act_len; i++)
            {
                os_printf("%c, 0x%x", acm_dev->rx.buff[i],acm_dev->rx.buff[i]);
            }
        }
#endif

        /* Checking if the response is expected*/
        if(ACM_DEV_RX_RESPONSE_EXPECTED == acm_dev->respose_expected) 
        {
            DBG_V(DPORT_ACM, ("%s: got some response\n", fname));

            if((NULL != strstr(&acm_dev->rx.buff[0],"RSSI")))
            {
                DBG_V(DPORT_ACM, ("%s: got RSSILVL or CRSSI response\n", fname));
                rc = UWE_OK;
                break;
            }
            
            if((NULL != strstr(&acm_dev->rx.buff[0],"MODE")) )
            {
                DBG_V(DPORT_ACM, ("%s: got MODE response\n", fname));
                rc = UWE_OK;
                break;
            }

            if((acm_dev->response_length + act_len) > ACM_DEV_MAX_RESPONSE_LENGTH)
            {
                DBG_V(DPORT_ACM, ("%s: Response is more than maximum expected\n", fname));
                temp = ACM_DEV_MAX_RESPONSE_LENGTH - acm_dev->response_length;
            }

            /* Get the response */
            memcpy(&response_data[acm_dev->response_length],&acm_dev->rx.buff[0],temp);
            acm_dev->response_length = acm_dev->response_length + temp;
            if(acm_dev->response_length >= acm_dev->exp_response_length)
            {
                /* Post the semaphore to intimate that response is received */
                OSSemPost(command_send_sem);
            }
        }
    }
    while(FALSE);

    DBG_V(DPORT_ACM, ("%s: Ok\n", fname));
    return rc;
}

/*******************************************************************************
 *
 *  Function Name : ACMSendDone
 *  Description   : Send done call back function
 *  Parameters    : uwh_cdc_dev_h dev_ctx   - device context
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
static void ACMSendDone(uwh_cdc_app_h app_ctx, 
                    void *app_priv, 
                    mem_desc_h buffer,
                    ULONG act_len, 
                    result_t status)
{
    ACM_DEVICE *acm_dev = (ACM_DEVICE *)app_ctx;
    UBYTE send_request_flag = ACM_DEV_SEND_REQUEST_NOTREQUIRED;
    result_t rc = UWE_OK;

    DECLARE_FNAME("ACMSendDone");
    
    DBG_V(DPORT_ACM, ("%s: Enter, status '%s', len = %d\n", fname,
        uwe_str(status), act_len));

    do
    {
        /* Null pointer validation */
        if(!acm_dev)
        {
           DBG_E(DPORT_ACM, ("%s: Error acm_dev is NULL\n", fname));
           rc = UWE_PARAM;
           break;
        }
        
        if (!acm_dev->attached)
        {
            DBG_E(DPORT_ACM, ("%s: Error Device is not attached\n", fname));
            rc = UWE_PARAM;
            break;
        }

        if (status != UWE_OK)
        {
            DBG_E(DPORT_ACM, ("%s: Error %d '%s'\n", fname, status, uwe_str(status)));
            rc = UWE_OK;
            break;
        }

        DBG_IF(!act_len)
        {
            DBG_E(DPORT_ACM, ("%s: Receive zero length\n", fname));
        }

        acm_dev->tx.sent += act_len;

        if (acm_dev->tx.sent >= acm_dev->tx.size)
        {
            rc = UWE_OK;
            break;
        }

        status = ACMSend(acm_dev);
        if (status != UWE_OK)
        {
            DBG_E(DPORT_ACM, ("%s: Error %d '%s'\n", fname, status, uwe_str(status)));
            rc = UWE_OK;
            break;
        }

#ifdef ACM_DEV_DATA_DUMP
        /* For internal testing */
        {
            int_t i;
            for(i = 0; i < act_len; i++)
            {
                os_printf("%c, 0x%x", acm_dev->rx.buff[i],acm_dev->rx.buff[i]);
            }
        }
#endif
        
        DBG_V(DPORT_ACM, ("%s: Ok\n", fname));
    }
    while(FALSE);

    if(UWE_OK == rc)
    {
        jsafe_leave();
    
        if(NULL != acm_dev->cb_tx_completed)
        {
            acm_dev->cb_tx_completed(acm_dev->tx.tag,acm_dev->tx.qualifier);
        }
    
        jsafe_enter();
    
        DBG_I(DPORT_ACM, ("%s: Transfer of %d bytes finished with status %d (%s)\n",
            fname, acm_dev->tx.size, status, uwe_str(status)));
    
        do
        {
            /* Update the completion status of the current send_done index */
            status = ACMUpdateSendDone(acm_dev);
            if(OK != status)
            {
                DBG_E(DPORT_ACM, ("%s: ACMUpdateSendDone is failed\n", fname));
                break;
            }
    
            /* Preparation for next index send (if any) */
            status = ACMPrepareForSendRequest(acm_dev, &send_request_flag);
            if(OK != status)
            {
                DBG_E(DPORT_ACM, ("%s: ACMPrepareForSendRequest is failed\n", fname));
                break;
            }
    
            /* If there are pending request, start sending it */
            if(ACM_DEV_SEND_REQUEST_PREV_REQUIRED == send_request_flag)
            {
                DBG_I(DPORT_ACM, ("%s: Next pending send request is getting processed\n",fname));
                status = ACMSend(acm_dev);
            }
        }
        while(FALSE);
    }
}

/*******************************************************************************
 *
 *  Function Name : ACMSendCmdDone
 *  Description   : Send command done call back function
 *  Parameters    : uwh_cdc_dev_h dev_ctx   - device context
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
static void ACMSendCmdDone(uwh_cdc_app_h app_ctx, 
                          void *app_priv, 
                          mem_desc_h buffer,
                          ULONG act_len, 
                          result_t status)
{
    ACM_DEVICE *acm_dev = (ACM_DEVICE *)app_ctx;

    DECLARE_FNAME("ACMSendCmdDone");

    if (NULL != acm_dev)
    {
        acm_dev->tx.sent += act_len;

        DBG_I(DPORT_ACM, ("%s: Transfer of %d bytes finished with status %d (%s)\n",
            fname, acm_dev->tx.size, status, uwe_str(status)));
    }
}

/*******************************************************************************
 *
 *  Function Name : ACMSend
 *  Description   : Send the data to USBware
 *  Parameters    : ACM_DEVICE *acm_dev   - ACM device context
 *  Changes       :
 *  Returns       : result_t
 *
 ******************************************************************************/
static result_t ACMSend(ACM_DEVICE *acm_dev)
{
    result_t rc = UWE_OK;

    DECLARE_FNAME("ACMSend");
    DBG_V(DPORT_ACM, ("%s: Enter\n", fname));

    do
    {
        /* Null pointer validation */
        if (!acm_dev)
        {
            DBG_E(DPORT_ACM, ("%s: No device\n", fname));
            rc = UWE_NODEV;
            break;
        }
        
        if (!acm_dev->attached)
        {
            DBG_E(DPORT_ACM, ("%s: No device\n", fname));
            rc = UWE_NODEV;
            break;
        }

        acm_dev->tx.to_send = acm_dev->tx.size - acm_dev->tx.sent;
    
        if (!acm_dev->tx.to_send)
        {
            DBG_E(DPORT_ACM, ("%s: Zero length\n", fname));
            rc = UWE_INVAL;
            break;
        }
    
        /* Send core buffer address to USBware */
        MEM_DESC_SET(&acm_dev->tx.mem_desc, &acm_dev->tx.os_buff[acm_dev->tx.sent], 0, NULL);

        DBG_I(DPORT_ACM, ("%s: Sending %d bytes\n", fname, acm_dev->tx.to_send));

        if(ACM_DEV_TX_MODE_COMMAND == acm_dev->op_mode)
        {
            rc = cdc_data_send(acm_dev->dev, 
                            &acm_dev->tx.mem_desc, 
                            acm_dev->tx.to_send, 
                            ACMSendCmdDone, 
                            acm_dev,
                            NULL);
        }
        else
        {
            rc = cdc_data_send(acm_dev->dev, 
                            &acm_dev->tx.mem_desc, 
                            acm_dev->tx.to_send, 
                            ACMSendDone, 
                            acm_dev,
                            NULL);
        }

        if (rc != UWE_OK)
        {
            DBG_E(DPORT_ACM, ("%s: Error %d '%s'\n", fname, rc, uwe_str(rc)));
            break;
        }
    }
    while(FALSE);

    DBG_V(DPORT_ACM, ("%s: OK\n", fname));
    return rc;
}

/*******************************************************************************
 *
 *  Function Name : ACMReadTask
 *  Description   : Read task call back function
 *  Parameters    : void *data - device context
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
static void ACMReadTask(void *data)
{
    result_t rc;
    ACM_DEVICE *acm_dev = (ACM_DEVICE *)data;

    DECLARE_FNAME("ACMReadTask");
    DBG_V(DPORT_ACM, ("%s: Enter\n", fname));

    do
    {
        /* Null pointer validation */
        if (!acm_dev)
        {
            DBG_E(DPORT_ACM, ("%s: Error acm_dev is NULL\n", fname));
            break;
        }
        
        if (!acm_dev->attached)
        {
            DBG_E(DPORT_ACM, ("%s: Error Device is not attached\n", fname));
            break;
        }

        rc = cdc_data_get(acm_dev->dev, &acm_dev->rx.mem_desc, ACM_DEV_READ_BUFF_SIZE, ACMReadDone, acm_dev, NULL);
        if (rc != UWE_OK)
        {
            DBG_E(DPORT_ACM, ("%s: cdc_data_get failure %s\n", fname, uwe_str(rc)));
            break;
        }
    }
    while(FALSE);

    DBG_V(DPORT_ACM, ("%s: Done\n", fname));
}

/*******************************************************************************
 *
 *  Function Name : ACMSetupPort
 *  Description   : Set up port for communication 
 *  Parameters    : ACM_DEVICE *acm_dev - device context
 *  Changes       :
 *  Returns       : result_t
 *
 ******************************************************************************/
static result_t ACMSetupPort(ACM_DEVICE *acm_dev)
{
    result_t rc = UWE_OK;
    DECLARE_FNAME("ACMSetupPort");
    DBG_V(DPORT_ACM, ("%s: Enter\n", fname));

    do
    {
        /* Null pointer check */
        if (!acm_dev)
        {
            rc = UWE_INVAL;
            break;
        }

        rc = uwh_acm_set_control_line_state(acm_dev->dev, acm_dev->ctrlout, NULL, NULL);
        if (UWE_OK != rc)
        {
            DBG_E(DPORT_ACM, ("%s: uwh_acm_set_control_line_state failure %s\n", fname,uwe_str(rc)));
            break;

        }

        rc = uwh_acm_set_line_coding(acm_dev->dev, &acm_dev->lc, NULL, NULL);
        if (UWE_OK != rc)
        {
            DBG_E(DPORT_ACM, ("%s: uwh_acm_set_line_coding failure %s\n", fname,uwe_str(rc)));
            break;
        }
    }
    while(FALSE);

    DBG_V(DPORT_ACM, ("%s: Done %s\n", fname, uwe_str(rc)));
    return rc;
}

/*******************************************************************************
 *
 *  Function Name : ACMSetupPortBeforeHangup
 *  Description   : Set up port for communication 
 *  Parameters    : ACM_DEVICE *acm_dev - device context
 *  Changes       :
 *  Returns       : result_t
 *
 ******************************************************************************/
static result_t ACMSetupPortBeforeHangup(ACM_DEVICE *acm_dev)
{
    result_t rc = UWE_OK;

    DECLARE_FNAME("ACMSetupPortBeforeHangup");

    DBG_V(DPORT_ACM, ("%s: Enter\n", fname));
    do
    {
        /* Null pointer check */
        if (!acm_dev)
        {
            rc = UWE_INVAL;
            break;
        }

        rc = uwh_acm_set_control_line_state(acm_dev->dev, (UWH_ACM_DTE_PRESENT|UWH_ACM_ACTIVATE_CARRIER), NULL, NULL);
        if (UWE_OK != rc)
        {
            DBG_E(DPORT_ACM, ("%s: uwh_acm_set_control_line_state failure %s\n", fname,uwe_str(rc)));
            break;
        }

        rc = uwh_acm_set_control_line_state(acm_dev->dev, 0x0, NULL, NULL);
        if (UWE_OK != rc)
        {
            DBG_E(DPORT_ACM, ("%s: uwh_acm_set_control_line_state failure %s\n", fname,uwe_str(rc)));
            break;
        }

    }
    while(FALSE);

    DBG_V(DPORT_ACM, ("%s: Done %s\n", fname, uwe_str(rc)));
    return rc;
}
/*******************************************************************************
 *
 *  Function Name : ACMNotifyPnPDeviceStatusToCore
 *  Description   : Notify the attach/detach status to core
 *
 *  Parameters    : none
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
static result_t ACMNotifyPnPDeviceStatusToCore(ACM_DEVICE *acm_dev, 
                                               OSW_PNP_DEV_EVENT pnp_status)
{
    result_t rc = UWE_OK;
    devmon_dev_desc_t  desc;
    OSW_PNP_DEV_INFO core_device_desc = {0};
    uwh_cdc_dev_h dev_ctx;
    jcdc_acm_softc_t *acm_sc;
    jcdc_dev_softc_t cdc_sc;

    DECLARE_FNAME("ACMNotifyPnPDeviceStatusToCore");
    do
    {
        /* Null pointer validation */
        if (!acm_dev)
        {
            rc = UWE_INVAL;
            break;
        }
        dev_ctx = acm_dev->dev;
        if(!dev_ctx)
        {
            rc = UWE_INVAL;
            break;
        }
        acm_sc = (jcdc_acm_softc_t *)dev_ctx;
        cdc_sc = acm_sc->cdc_sc;
        /* Get the device descriptor information */
        rc = devmon_get_dev_desc((mdev_t)(cdc_sc.device),&desc);
        if(rc != UWE_OK)
        {
            DBG_V(DPORT_ACM,("devmon_get_dev_desc Failed with %d \n",rc));
            break;
        }
        DBG_V(DPORT_ACM,(
            "devmon_get_dev_desc vendor_id :0x%X \n product_id:0x%X \n device_class:0x%X \n subclass:0x%X \n protocol:0x%X \n device_name:%s[%s] \n speed,port,power[%d,%d,%d]\n",
            desc.vendor,desc.product,desc.dev_class,desc.subclass,desc.protocol,desc.name,desc.desc,desc.speed,desc.port,desc.power));

        /* If the device attached is USB CDMA dongle, notify to core */
        if(((USB_VENDOR_HUAWEI == desc.vendor) && (USB_PRODUCT_HUAWEI_PHOTON_ACM == desc.product)) ||
           ((USB_VENDOR_QUALCOMMINC == desc.vendor) && (USB_PRODUCT_QUALCOMMINC_ZTE_CDMA_MODEM == desc.product)) ||
           ((USB_VENDOR_QUALCOMMINC == desc.vendor) && (USB_PRODUCT_QUALCOMMINC_ZTE_WCDMA_MODEM == desc.product)))
        {
            if(OSW_PNP_DEV_PLUGGED == pnp_status)
            {
                DBG_V(DPORT_ACM,("%s: USB CDMA device is attached\n",fname));

                /* USB CDMA specific configuraiton */
                acm_dev->op_mode = ACM_DEV_TX_MODE_COMMAND;
                acm_dev->respose_expected = ACM_DEV_RX_RESPONSE_NOT_EXPECTED;
                if(NULL == command_send_sem)
                {
                    command_send_sem  = OSSemCreate(0);
                    if(NULL == command_send_sem)
                    {
                        DBG_E(DPORT_ACM, ("%s: Error in semaphore Creation \n", fname));
                    }
                }
            }
            else
            {
                DBG_V(DPORT_ACM,("%s: USB CDMA device is detached\n",fname));
            }
            
            /* Fill the core's device descriptors */
            rc = FillCoreDeviceDesc(&desc,&core_device_desc);
            if(rc != UWE_OK)
            {
                DBG_V(DPORT_ACM,("FillCoreDeviceDesc Failed with %d \n",rc));
            }

            /* For USB_PRODUCT_HUAWEI_PHOTON_ACM dongle, the values from the descriptors may be vendor specific,
             * give proper values to core 
             */
            core_device_desc.bus.usb.device_class = 0x02;  /* Communications Interface Class */
            core_device_desc.bus.usb.sub_class    = 0x02;  /* Abstract Control Model */
            core_device_desc.bus.usb.protocol     = 0x06;  /* CDMA */
            core_device_desc.bus.usb.usb_devtype  = OSW_USB_DEV_TYPE_MODEM;  /* Modem device */

            /* Notify to Core the status */
            rc = (result_t)MHCMWIF_NotifyPnPDeviceStatus(0, pnp_status, &core_device_desc);
            if(rc != UWE_OK)
            {
                DBG_V(DPORT_ACM,("MHCMWIF_NotifyPnPDeviceStatus Failed with %d \n",rc));
            }
        }
        else
        {
            /* Other than USB CDMA device */
            if(OSW_PNP_DEV_PLUGGED == pnp_status)
            {
                DBG_V(DPORT_ACM,("%s: ACM device is attached\n",fname));
            }
            else
            {
                DBG_V(DPORT_ACM,("%s: ACM device is detached\n",fname));
            }
        }
    }while(FALSE);
    
    DBG_V(DPORT_ACM, ("%s: Done %s\n", fname, uwe_str(rc)));
    return rc;
}

/*******************************************************************************
 *
 *  Function Name : ACMInitSendRequestList
 *  Description   : Initialize the data structure related send request
 *  Parameters    : uwh_cdc_app_h app_ctx - application context (IN)
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
static result_t ACMInitSendRequestList(
    uwh_cdc_app_h app_ctx)
{
    ACM_DEVICE *acm_dev = (ACM_DEVICE *)app_ctx;
    UBYTE index = 0;
    result_t result = NOT_OK;

    DECLARE_FNAME("ACMInitSendRequestList");
    do
    {
        /* Null pointer validation  */
        if (NULL == acm_dev)
        {
            DBG_E(DPORT_ACM, ("%s: Null input\n", fname));
            result = NOT_OK;
            break;
        }

        /* Initialize the send_request index and send_done index to zero */
        acm_dev->current_send_request_index  = 0;
        acm_dev->current_send_done_index     = 0;

        /* Transfer related member initialization */
        acm_dev->tx.to_send   = 0;
        acm_dev->tx.sent      = 0;
        acm_dev->tx.os_buff   = (uint8_t *)NULL;
        acm_dev->tx.size      = 0;
        acm_dev->tx.tag       = (TAG)0;
        acm_dev->tx.qualifier = 0;

        /* Multiple Transfer related member initialization */
        for(index = 0; index < ACM_DEV_MAX_DATA_SEND_REQ; index++)
        {
            acm_dev->tx_list[index].to_send   = 0;
            acm_dev->tx_list[index].sent      = 0;
            acm_dev->tx_list[index].os_buff   = (uint8_t *)NULL;
            acm_dev->tx_list[index].size      = 0;
            acm_dev->tx_list[index].tag       = (TAG)0;
            acm_dev->tx_list[index].qualifier = 0;
        }
        result = OK;
    }
    while(FALSE);

    DBG_V(DPORT_ACM, ("%s: Done ret = %d\n", fname, result));
    return result;
}

/*******************************************************************************
 *
 *  Function Name : ACMGetSendRequestListFreeIndex
 *  Description   : Get the free index of send_request list
 *  Parameters    : uwh_cdc_app_h app_ctx   - application context (IN)
 *                  UBYTE *free_index       - pointer to free index (OUT)
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
static result_t ACMGetSendRequestListFreeIndex(
    uwh_cdc_app_h app_ctx, 
    UBYTE *free_index)
{
    ACM_DEVICE *acm_dev = (ACM_DEVICE *)app_ctx;
    UBYTE index = 0;
    result_t result = NOT_OK;

    DECLARE_FNAME("ACMGetSendRequestListFreeIndex");

    do
    {
        /* Null pointer validation  */
        if (NULL == acm_dev)
        {
            DBG_E(DPORT_ACM, ("%s: Null input\n", fname));
            result = NOT_OK;
            break;
        }

        if(NULL == acm_dev->tx_list[acm_dev->current_send_request_index].os_buff)
        {
            /* current_send_request_index is pointing to free index */
            *free_index = acm_dev->current_send_request_index;
            result = OK;
            break;
        }


        /* Get the next send request slot */
        index = ((acm_dev->current_send_request_index + 1) % ACM_DEV_MAX_DATA_SEND_REQ);

        /* Check whether the slot is free */
        if(NULL == acm_dev->tx_list[index].os_buff)
        {
            /* Send request slot is free */
            *free_index = index;
            result = OK;
        }
    }
    while(FALSE);

    DBG_V(DPORT_ACM, ("%s: Done - free_index = %d, ret = %d\n", fname, *free_index, result));
    return result;
}

/*******************************************************************************
 *
 *  Function Name : ACMUpdateSendRequestList
 *  Description   : Update the transfer request details into send_request list
 *  Parameters    : uwh_cdc_app_h app_ctx   - application context (IN)
 *                  UBYTE *buffer_p         - pointer to data buffer (IN)
 *                  USHORT num_bytes        - data size (IN)
 *                  TAG request_tag         - transfer request tag (IN)
 *                  UBYTE event_qualifier   - event qualifier (IN)
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
static result_t ACMUpdateSendRequestList(
    uwh_cdc_app_h app_ctx,
    UBYTE *buffer_p, 
    USHORT num_bytes,
    TAG request_tag,
    UBYTE event_qualifier)
{
    ACM_DEVICE *acm_dev = (ACM_DEVICE *)app_ctx;
    UBYTE free_index = 0;
    result_t result = NOT_OK;

    DECLARE_FNAME("ACMUpdateSendRequestList");

    do
    {
        /* Null pointer validation  */
        if (NULL == acm_dev)
        {
            DBG_E(DPORT_ACM, ("%s: Null input\n", fname));
            result = NOT_OK;
            break;
        }

        /* Get the next send request slot */
        result = ACMGetSendRequestListFreeIndex(acm_dev, &free_index);
        if(OK != result)
        {
            DBG_E(DPORT_ACM, ("%s: Maximum number of request is reached\n", fname));
            break;
        }

        acm_dev->tx_list[free_index].to_send = 0;
        acm_dev->tx_list[free_index].sent = 0;
        acm_dev->tx_list[free_index].os_buff = (uint8_t *)buffer_p;
        acm_dev->tx_list[free_index].size = num_bytes;
        acm_dev->tx_list[free_index].tag = request_tag;
        acm_dev->tx_list[free_index].qualifier = event_qualifier;
        acm_dev->current_send_request_index = free_index;

        DBG_V(DPORT_ACM, ("%s free_index[%d] cur_snd_indx[%d] cur_dne_indx[%d]:",
            fname, free_index, acm_dev->current_send_request_index, acm_dev->current_send_done_index));

        DBG_V(DHOST_CDC_ACM, ("%s: current_send_request_index = %d\n", fname, acm_dev->current_send_request_index));
    }
    while(FALSE);

    DBG_V(DPORT_ACM, ("%s: Done %d\n", fname, result));
    return result;
}

/*******************************************************************************
 *
 *  Function Name : ACMUpdateSendDone
 *  Description   : Update the status of send done for the current send_done index
 *  Parameters    : uwh_cdc_app_h app_ctx - application context (IN)
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
static result_t ACMUpdateSendDone(
    uwh_cdc_app_h app_ctx)
{
    ACM_DEVICE *acm_dev = (ACM_DEVICE *)app_ctx;
    result_t result = NOT_OK;

    DECLARE_FNAME("ACMUpdateSendDone");

    do
    {
        /* Null pointer validation  */
        if (NULL == acm_dev)
        {
            DBG_E(DPORT_ACM, ("%s: Null input\n", fname));
            result = NOT_OK;
            break;
        }

        DBG_V(DPORT_ACM, ("%s [size : %d] cur_snd_indx[%d] cur_dne_indx[%d]:" ,
            fname, acm_dev->tx.sent,acm_dev->current_send_request_index, acm_dev->current_send_done_index));

        /* Clear transfer related members */
        acm_dev->tx.to_send = 0;
        acm_dev->tx.sent = 0;
        acm_dev->tx.os_buff = (uint8_t *)NULL;
        acm_dev->tx.size = 0;
        acm_dev->tx.tag = (TAG)0;
        acm_dev->tx.qualifier = 0;

        acm_dev->tx_list[acm_dev->current_send_done_index].os_buff = (uint8_t *)NULL;
        result = OK;
    }
    while(FALSE);

    DBG_V(DPORT_ACM, ("%s: Done %d\n", fname, result));
    return result;
}


/*******************************************************************************
 *
 *  Function Name : ACMPrepareForSendRequest
 *  Description   : Preparation for next pending request if any
 *  Parameters    : uwh_cdc_app_h app_ctx       - application context (IN)
 *                  UBYTE *send_request_flag    - send request flag (OUT)
 *                  ACM_DEV_SEND_REQUEST_NEW_REQUIRED  - It can jump to next index if current request from core 
 *                  ACM_DEV_SEND_REQUEST_PREV_REQUIRED - Pending request has to be handled
 *                  ACM_DEV_SEND_REQUEST_NOTREQUIRED   - Current request is done and no more pending request
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
static result_t ACMPrepareForSendRequest(
    uwh_cdc_app_h app_ctx,
    UBYTE *send_request_flag)
{
    ACM_DEVICE *acm_dev = (ACM_DEVICE *)app_ctx;
    result_t result = OK;
    UBYTE index = 0;

    DECLARE_FNAME("ACMPrepareForSendRequest");

    do
    {
        /* Null pointer validation  */
        if (NULL == acm_dev)
        {
            DBG_E(DPORT_ACM, ("%s: Null input\n", fname));
            result = NOT_OK;
            break;
        }

        DBG_V(DPORT_ACM, ("%s acm_dev->tx.os_buff[0x%0x] cur_snd_indx[%d] cur_dne_indx[%d] acm_dev->tx_list[acm_dev->crnt_dne_indx].os_buff[0x%0x]:", 
            fname, acm_dev->tx.os_buff,acm_dev->current_send_request_index, acm_dev->current_send_done_index,
            acm_dev->tx_list[acm_dev->current_send_done_index].os_buff));

        if(NULL != acm_dev->tx.os_buff)
        {
            /* Existing request is pending */

            /* Previous send request is in progres. It needs to be continued */
            *send_request_flag = ACM_DEV_SEND_REQUEST_PREV_REQUIRED;
            break;
        } 
        else if(acm_dev->current_send_done_index == acm_dev->current_send_request_index) 
        {
            /* No request is pending */
        
            /* Both the index are looking to same request in below case,
             * 1. No request is pending and this a new request from core (first time)
             * 2. No request is pending and this is completion of last request
             */
            if(NULL == acm_dev->tx_list[acm_dev->current_send_done_index].os_buff)
            {
                /* No request is pending and this is completion of last request */
                *send_request_flag = ACM_DEV_SEND_REQUEST_NOTREQUIRED;
                acm_dev->current_send_request_index  = 0;
                acm_dev->current_send_done_index     = 0;
                break;
            }
            else
            {
                /* No request is pending and this a new request from core (first time) */
                *send_request_flag = ACM_DEV_SEND_REQUEST_NEW_REQUIRED;
                index = acm_dev->current_send_request_index;
            }
        }
        else
        {
            /* Current is done. Next request is pending */
            index = ((acm_dev->current_send_done_index + 1) % ACM_DEV_MAX_DATA_SEND_REQ);
            acm_dev->current_send_done_index = index;
            *send_request_flag = ACM_DEV_SEND_REQUEST_PREV_REQUIRED;
        }

        acm_dev->tx.to_send      = acm_dev->tx_list[index].to_send;
        acm_dev->tx.sent         = acm_dev->tx_list[index].sent;
        acm_dev->tx.os_buff      = acm_dev->tx_list[index].os_buff;
        acm_dev->tx.size         = acm_dev->tx_list[index].size;
        acm_dev->tx.tag          = acm_dev->tx_list[index].tag;
        acm_dev->tx.qualifier    = acm_dev->tx_list[index].qualifier;
    }
    while(FALSE);

    DBG_V(DPORT_ACM, ("%s: Done - send_request_flag = %d, ret = %d\n", fname, *send_request_flag, result));
    return result;
}

/*******************************************************************************
 *
 *  Function Name : MHCMWUAL_UsbExtnPstnRequestRS232Tx
 *  Description   : Request data transfer
 *  Parameters    : 
 *  Changes       :
 *  Returns       : result_t
 *
 ******************************************************************************/
STATUS MHCMWUAL_UsbExtnPstnRequestRS232Tx(UBYTE *buffer_p, 
                                    USHORT num_bytes,
                                    TAG request_tag, 
                                    UBYTE event_qualifier)
{
    /* Not supported */
    return UWE_NOTSUP;
}

/*******************************************************************************
 *
 *  Function Name : MHCMWUAL_UsbExtnPstnSetRS232BaudRate
 *  Description   : Configure baud rate
 *  Parameters    : 
 *  Changes       :
 *  Returns       : result_t
 *
 ******************************************************************************/
STATUS MHCMWUAL_UsbExtnPstnSetRS232BaudRate(UBYTE baud_rate)
{
    /* Not supported */
    return UWE_NOTSUP;
}

/*******************************************************************************
 *
 *  Function Name : MHCMWUAL_UsbExtnPstnConfigureRS232Device
 *  Description   : Configure device
 *  Parameters    : 
 *  Changes       :
 *  Returns       : result_t
 *
 ******************************************************************************/
STATUS MHCMWUAL_UsbExtnPstnConfigureRS232Device(UBYTE baud_rate, 
                                          UBYTE flow_control,
                                          GetRxBuffer rxGetBuffer_fn, 
                                          RxComplete rxComplete_fn,
                                          TxComplete txComplete_fn)
{
    /* Not supported */
    return UWE_NOTSUP;
}

/*******************************************************************************
 *
 *  Function Name : MHCMWUAL_UsbExtnPstnSetRS232FlowControl
 *  Description   : Set flow control
 *  Parameters    : 
 *  Changes       :
 *  Returns       : result_t
 *
 ******************************************************************************/
STATUS MHCMWUAL_UsbExtnPstnSetRS232FlowControl(UBYTE flow_control)
{
    /* Not supported */
    return UWE_NOTSUP;
}

/*******************************************************************************
 *
 *  Function Name : MHCMWUAL_UsbAcmDevConfigure
 *  Description   : Configuration of USB ACM device (CDMA)
 *  Parameters    : 
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS MHCMWUAL_UsbAcmDevConfigure(
    UBYTE baud_rate, 
    UBYTE flow_control,
    GetRxBuffer rxGetBuffer_fn, 
    RxComplete rxComplete_fn,
    TxComplete txComplete_fn)
{
    result_t rc = UWE_OK;

    DECLARE_FNAME("MHCMWUAL_UsbAcmDevConfigure");

    DBG_V(DPORT_ACM, ("%s: Enter\n", fname));

    DBG_I(DPORT_ACM, ("%s: BR = %d, FC = %d, GetRxBuffer = %p, "
        "RxComplete = %p, TxComplete = %p\n", 
        fname, baud_rate, flow_control,
        rxGetBuffer_fn, rxComplete_fn, txComplete_fn));

    jsafe_enter();

    do
    {
        /* Null pointer validation */
        if (!g_acm_dev)
        {
            DBG_E(DPORT_ACM, ("%s: Error acm_dev is NULL\n", fname));
            rc = UWE_NODEV;
            break;
        }    
        
        if (!g_acm_dev->attached)
        {
            DBG_E(DPORT_ACM, ("%s: Error Device is not attached \n", fname));
            rc = UWE_NODEV;
            break;
        }

        /* Update global with configured values */
        g_acm_dev->lc.dte_rate      = baud_rates[baud_rate];;
        g_acm_dev->lc.char_format   = UWH_ACM_LC_1_STOP_BITS;
        g_acm_dev->lc.parity_type   = UWH_ACM_LC_PARITY_NONE;
        g_acm_dev->lc.data_bits     = UWH_ACM_LC_DATA_8_BITS;
        g_acm_dev->ctrlout          = flow_control;

        DBG_I(DPORT_ACM, ("%s: Baud rate %d 8N1, fc 0x%04x\n", fname,
            g_acm_dev->lc.dte_rate, g_acm_dev->ctrlout));

        g_acm_dev->cb_rx_get_buffer = rxGetBuffer_fn;
        g_acm_dev->cb_rx_complete = rxComplete_fn;
        g_acm_dev->cb_tx_completed = txComplete_fn;

        rc = uwh_acm_enable(g_acm_dev->dev);
        if (rc != UWE_OK)
        {
            DBG_E(DPORT_ACM, ("%s: Error Enabling device %s\n", fname, uwe_str(rc)));
            break;
        }

        /* Setup port */
        rc = ACMSetupPort(g_acm_dev);
        if (rc != UWE_OK)
        {
            DBG_E(DPORT_ACM, ("%s: Error Setting Up the Port %s\n", fname,uwe_str(rc)));
            break;
        }

        jtask_schedule(g_acm_dev->read_task, 0, ACMReadTask, g_acm_dev);
    }
    while(FALSE);

    jsafe_leave();

    DBG_V(DPORT_ACM, ("%s: Done %s\n", fname, uwe_str(rc)));
    
    return ((rc == UWE_OK) ? OK : NOT_OK);
}

/*******************************************************************************
 *
 *  Function Name : MHCMWUAL_UsbAcmDevRequestTx
 *  Description   : Transfer data to USB CDMA
 *
 *  Parameters    : 
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS MHCMWUAL_UsbAcmDevRequestTx(
    UBYTE *buffer_p, 
    USHORT num_bytes,
    TAG request_tag,
    UBYTE event_qualifier)
{
    result_t rc = UWE_OK;
    UBYTE send_request_flag = ACM_DEV_SEND_REQUEST_NOTREQUIRED;

    DECLARE_FNAME("MHCMWUAL_UsbAcmDevRequestTx");

    DBG_V(DPORT_ACM, ("%s: Enter, bytes %d\n", fname, num_bytes));

    jsafe_enter();

    do
    {
        /* Null pointer validation */
        if (!g_acm_dev)
        {
            rc = UWE_INVAL;
            break;
        }
        if (!g_acm_dev->attached)
        {
            rc = UWE_NODEV;
            break;
        }

        rc = ACMUpdateSendRequestList(g_acm_dev, buffer_p, num_bytes, request_tag, event_qualifier);
        if(OK != rc)
        {
            DBG_E(DPORT_ACM, ("%s: ACMUpdateSendRequestList is failed\n", fname));
            break;
        }

        rc = ACMPrepareForSendRequest(g_acm_dev, &send_request_flag);
        if(OK != rc)
        {
            DBG_E(DPORT_ACM, ("%s: ACMPrepareForSendRequest is failed\n", fname));
            break;
        }

        DBG_V(DPORT_ACM, ("%s [size = %d] send_request_flag %d:", fname, num_bytes, send_request_flag));

        g_acm_dev->op_mode = ACM_DEV_TX_MODE_DATA;

        if(ACM_DEV_SEND_REQUEST_NEW_REQUIRED == send_request_flag)
        {
            rc = ACMSend(g_acm_dev);
        }
        else
        {
            rc = OK;
        }
    }
    while(0);

    jsafe_leave();

    DBG_V(DPORT_ACM, ("%s: Done %s\n", fname, uwe_str(rc)));
    
    return ((rc == UWE_OK) ? OK : NOT_OK);
}

/*******************************************************************************
 *
 *  Function Name : MHCMWUAL_UsbAcmDevSendCommand
 *  Description   : Send AT command to USB CDMA modem.
 *                  If the expected response length is non-zero, wait for response.
 *                  If the callback fuction is non-NULL, invoke the function.
 *
 *  Parameters    : 
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS MHCMWUAL_UsbAcmDevSendCommand(
    UAL_COMMAND_PARAM *command_param, 
    CmdComplete cmdcomplete_func)
{
    result_t rc = UWE_OK;
    UBYTE sem_err = OS_NO_ERR;
    USHORT tag_val = 0x11;
    TAG request_tag = (TAG)tag_val;
    UBYTE event_qualifier = 0x22;

    DECLARE_FNAME("MHCMWUAL_UsbAcmDevSendCommand");

    DBG_V(DPORT_ACM, ("%s: Enter, bytes %d\n", fname, command_param->in_data_length));

    jsafe_enter();

    do
    {
        /* Null pointer validation */
        if (!g_acm_dev)
        {
            rc = UWE_INVAL;
            break;
        }
        /* If the device is not attached, error */
        if (!g_acm_dev->attached)
        {
            rc = UWE_NODEV;
            break;
        }

        /* Fill the transfer related information */
        g_acm_dev->tx.to_send = 0;
        g_acm_dev->tx.sent = 0;
        g_acm_dev->tx.os_buff = (uint8_t *)command_param->input_command;
        g_acm_dev->tx.size = command_param->in_data_length;
        g_acm_dev->tx.tag = request_tag;
        g_acm_dev->tx.qualifier = event_qualifier;

        g_acm_dev->op_mode = ACM_DEV_TX_MODE_COMMAND;
        g_acm_dev->exp_response_length = command_param->response_length;
        g_acm_dev->response_length = 0;
        g_acm_dev->response = response_data;
        j_memset(&response_data[0], 0, ACM_DEV_MAX_RESPONSE_LENGTH);
        g_acm_dev->respose_expected = ACM_DEV_RX_RESPONSE_NOT_EXPECTED;

        /* exp_response_length is used for checking the response */
        if((g_acm_dev->exp_response_length > 0) && (NULL != cmdcomplete_func))
        {
            g_acm_dev->respose_expected = ACM_DEV_RX_RESPONSE_EXPECTED;
        }

        /* Sending the AT command */
        rc = ACMSend(g_acm_dev);
        DBG_V(DPORT_ACM, ("%s: ACMSend is done\n", fname));

        if((command_param->in_data_length == ACM_DEV_AT_COMMAND_HANGUP_LENGTH) && 
           (!(strncmp(command_param->input_command,"ATH0",ACM_DEV_AT_COMMAND_HANGUP_LENGTH))))
        {
            DBG_V(DPORT_ACM, ("%s: This is ATH0 command ACMSetupPortBeforeHangup is invoked\n", fname));
            rc = ACMSetupPortBeforeHangup(g_acm_dev);
            if(OK != rc)
            {
                DBG_E(DPORT_ACM, ("%s: ACMSetupPortBeforeHangup is failed\n", fname));
            }
        }
        
    }while(0);

    jsafe_leave();

    {
        /* Only if the response is expected to be checked, wait for the response */
        if((UWE_OK == rc) && (ACM_DEV_RX_RESPONSE_EXPECTED == g_acm_dev->respose_expected))
        {
            DBG_V(DPORT_ACM, ("%s: waiting for response\n", fname));

            /* Waiting on semaphore for response */
            if(command_send_sem)
            {
                OSSemPend(command_send_sem, (5 * 100), &sem_err);
                if(sem_err == OS_NO_ERR)
                {
                    DBG_V(DPORT_ACM, ("%s: got response\n", fname));
                    rc = UWE_OK;
                }
                else
                {
                    DBG_V(DPORT_ACM, ("%s: timeout\n", fname));
                    rc = UWE_TIMEDOUT;
                }
            }
            else
            {
                rc = UWE_INVAL;
            }

            command_param->act_response = response_data;
            command_param->act_response_length = g_acm_dev->response_length;

            g_acm_dev->op_mode = ACM_DEV_TX_MODE_COMMAND;

            /* Callback function is invoked */
            DBG_V(DPORT_ACM, ("%s: callback function is called\n", fname));
            rc = (cmdcomplete_func(rc, (void *)command_param));
            g_acm_dev->respose_expected = ACM_DEV_RX_RESPONSE_NOT_EXPECTED;
        }
        else
        {
            g_acm_dev->op_mode = ACM_DEV_TX_MODE_COMMAND;
            DBG_V(DPORT_ACM, ("%s: ACMSend failed %d\n", fname, rc));
        }
    }

    rc = ACMUpdateSendDone(g_acm_dev);
    if(OK != rc)
    {
        DBG_E(DPORT_ACM, ("%s: ACMUpdateSendDone is failed\n", fname));
    }

    DBG_V(DPORT_ACM, ("%s: Done %s\n", fname, uwe_str(rc)));

    return ((rc == UWE_OK) ? OK : NOT_OK);
}

