/*****************************************************************************
  Copyright (c) 2016: Cisco Limited

  P R O P R I E T A R Y  & C O N F I D E N T I A L

  The copyright of this code and related documentation together with
  any other associated intellectual property rights are vested in
  Cisco Limited and may not be used except in accordance with the terms
  of the licence that you have entered into with Cisco Limited.
  Use of this material without an express licence from Cisco Limited
  shall be an infringement of copyright and any other intellectual
  property rights that may be incorporated with this material.
*******************************************************************************
*                                                                             *
*  Project Name        :  Btmanager                                           *
*  Task/Module Name    :  Bluetooth test module                               *
*  File Name           :  btmspptest.c                                        *
*  Author              :                                                      *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  This module contains information of btmanager       *
                          test operations                                     *
*                                                                             *
*                                                                             *
******************************************************************************/

#include <pthread.h>
#include <unistd.h> /* pipe() */
#include <poll.h>
#include <stdint.h>
#include <string.h> /* memset() */
#include <sys/socket.h>
#include <sys/un.h>
#include <stdlib.h>
#include <time.h>
#include "xbt.h"
#include "ucos.h"

#define FALSE 0
#define TRUE 1

#define KEY_CODE_TEST

static char *socket_path = "/var/run/ttySpp";

static pthread_t pth_event_handler;
static uint8_t f_event_handler_alive;

static int f_spp_initialised = FALSE;

static int32_t BTMSppTestCreateTask(int fd);
static int BTMBrinupBTHelper();
static void BTMSppTestEventHandler(void *data);

extern void SHIM_USERIO_AddBTDevice(int fd);


void BTM_SPPTest(void)
{
    OSTimeDly((USHORT)60*100);
    printf("\n Task254 calling BTMBrinupBTHelper \n");

    BTMBrinupBTHelper();

    OSTimeDly((USHORT)100);

    BTMTestSpp();
}

int BTMBrinupBTHelper()
{
    XBT_SETUP setup = {XBT_IO_CAPS_DISPLAY_YES_NO};
    XBT_ADAPTER_INFO adapter_info;
    int event_fd;
    uint32_t    subs_ev;
    XBT_PROPERTY_VAL val;
    char dev_name[XBT_DEVICE_NAME_LENGTH] = "TATASKY";
    int32_t ret_val;

    subs_ev = XBT_EVENT_ADAPTER_CONNECTION_STATUS
                | XBT_EVENT_DEVICE_DISCOVERY_STATUS
                | XBT_EVENT_DEVICE_CONNECTION_AUTHORISATION_REQUEST
                | XBT_EVENT_DEVICE_PAIRING_CONFIRMATION_REQUEST;


    if (xbt_initialise(12) != 0)
    {
        printf ("\n BTMBrinupBTHelper() : Failed to initialise bthelper\n");

        return -1;
    }

    xbt_open_event_queue(&event_fd);

    xbt_subscribe_events(event_fd, subs_ev);

    BTMSppTestCreateTask(event_fd);

    if (xbt_start(&setup) != 0)
    {
        printf ("\n BTMBrinupBTHelper() : Failed to bring up bthelper\n");
        return -1;
    }

    return 0;
}


int BTMTestSpp(void)
{
    struct sockaddr_un addr;
    int fd,cl,rc;
    XBT_SERIAL_HANDLE hSerial;

    char ifName[XBT_DEVICE_INTERFACE_NAME_LENGTH];
    XBT_PROPERTY_VAL val;
    char dev_name[XBT_DEVICE_NAME_LENGTH] = "TATASKY";
    int32_t ret_val;

#ifndef KEY_CODE_TEST
    char buf[100];
#endif/*!KEY_CODE_TEST*/
    printf ("\n BTMTestSpp() :Entry\n");

    if ((fd = socket(AF_UNIX, SOCK_STREAM, 0)) == -1)
    {
        printf ("\n BTMTestSpp() :socket error\n");
        return -1;
    }

    memset(&addr, 0, sizeof(addr));
    addr.sun_family = AF_UNIX;
    strncpy(addr.sun_path, socket_path, sizeof(addr.sun_path)-1);

    unlink(socket_path);

    if (bind(fd, (struct sockaddr*)&addr, sizeof(addr)) == -1)
    {
        printf ("\n BTMTestSpp() :bind error\n");
        return -1;
    }

    if(xbt_serial_create_proxy("hci0", socket_path, &hSerial) != 0)
    {
        printf ("\n BTMTestSpp() xbt_serial_create_proxy failed \n");
    }
    else
    {
        printf ("\n BTMTestSpp() xbt_serial_create_proxy succeded \n");
    }

    f_spp_initialised = TRUE;

    strcpy(ifName, "hci0");
    val.val_str = dev_name;

    ret_val = xbt_set_adapter_property(
                ifName,
                XBT_ADAPTOR_PROPERTY_FRIENDLY_NAME,
                val);
    printf ("\n BTMTestSpp() : Changing Friendly Name : ret_val = %d", ret_val);

    val.val_bool = TRUE;

    ret_val = xbt_set_adapter_property(
                    ifName,
                    XBT_ADAPTOR_PROPERTY_DISCOVERABLE,
                    val);

    printf ("\n BTMTestSpp() : Changing discoverable[%d] of %s %s\n", val.val_bool, ifName, (ret_val== 0)? "succeed": "failed");

    ret_val = xbt_set_adapter_property(
                    ifName,
                    XBT_ADAPTOR_PROPERTY_PAIRABLE,
                    val);

    printf ("\n BTMTestSpp() : Changing pairable[%d] of %s %s\n", val.val_bool, ifName, (ret_val== 0)? "succeed": "failed");

    if (listen(fd, 5) == -1)
    {
        printf ("\n BTMTestSpp() :listen error\n");
        return -1;
    }

    for (;;)
    {
        if ( (cl = accept(fd, NULL, NULL)) == -1)
        {
            printf ("\n BTMTestSpp() :accept error\n");
            return -1;
        }

#ifdef KEY_CODE_TEST
        printf ("\n BTMTestSpp() :calling SHIM_USERIO_AddBTDevice cl = %u\n", cl);
        SHIM_USERIO_AddBTDevice(cl);
#else
        while (1)
        {
            while ((rc = read(cl,buf,sizeof(buf))) > 0)
            {
                printf("read %u bytes: %.*s\n", rc, rc, buf);
            }

            if (rc == -1)
            {
                printf("read");
                return (-1);
            }
            else if (rc == 0)
            {
                printf("EOF\n");
                close(cl);
            }
        }
#endif /*KEY_CODE_TEST*/
    }

    return cl;
}

static int32_t BTMSppTestCreateTask(int fd)
{
    int res;
    pthread_attr_t thread_attrib;
    struct sched_param    thread_sched_param;

    do
    {
        /* initialize new pthred attrib */
        res = pthread_attr_init(&thread_attrib);

        if (res != 0)
        {
            break;
        }

        /* set sched policy */
        res = pthread_attr_setschedpolicy(&thread_attrib,SCHED_RR);
        if (res != 0)
        {
            break;
        }

        /* set pthread priority */
        res = pthread_attr_getschedparam(&thread_attrib, &thread_sched_param);
        if (res != 0)
        {
            break;
        }

        thread_sched_param.sched_priority = 8;

        res = pthread_attr_setschedparam(&thread_attrib, &thread_sched_param);
        if (res != 0)
        {
            break;
        }

        /* set inherit sched*/
        res = pthread_attr_setinheritsched(&thread_attrib,PTHREAD_EXPLICIT_SCHED);
        if (res != 0)
        {
            break;
        }

        f_event_handler_alive = 1;
        /* create listener thread */
        res = pthread_create(&pth_event_handler, &thread_attrib, BTMSppTestEventHandler, fd);

        if (res != 0)
        {
            break;
        }

    }while(0);

    return res;
}

void BTMSppTestEventHandler(void *data)
{
    int fd;
    int res;
    struct pollfd pollfds[1];
    XBT_EVENT event;
    uint8_t payload[256];
    struct timespec ts;
    XBT_RESPONSE    response;
    char usr_res[20] = "1234";
    int passkey = 1234;
    char ifName[120+XBT_DEVICE_INTERFACE_NAME_LENGTH];
    XBT_PROPERTY_VAL val;
    char dev_name[XBT_DEVICE_NAME_LENGTH] = "TATASKY";
    int32_t ret_val;

    XBT_EV_ADAPTER_STATUS_PAYLOAD   *adapter_status;
    XBT_EV_DEVICE_DISCOVERED_PAYLOAD    *device_appeared;
    XBT_EV_DEVICE_DISAPPERED_PAYLOAD    *device_lost;
    XBT_EV_USER_REQUEST_PAYLOAD     *request;
    event.payload = &payload;

    fd =(int)data;

    pollfds[0].fd=fd;
    pollfds[0].events=POLLIN;
    pollfds[0].revents=0;

    while (f_event_handler_alive)
    {
        res = poll(pollfds, 1, -1);

        if (res < 0)
        {
            continue;
        }
        else  if (res == 0)
        {
        }
        else
        {
            if ((pollfds[0].revents == POLLIN)&&(pollfds[0].fd==fd))
            {
                if (xbt_get_event(fd, &event) == 0)
                {
                    printf ("\nBTMTestSpp event.event_id = %d", event.event_id);
                    switch (event.event_id)
                    {
                        case XBT_EVENT_ADAPTER_CONNECTION_STATUS:
                            adapter_status = (XBT_EV_ADAPTER_STATUS_PAYLOAD *)event.payload;
                            printf ("BTMSppTestEventHandler BT Adapter %s %s\n", adapter_status->if_name, (adapter_status->status == XBT_ADAPTER_CONNECTED) ? "attached" : "detached");
                            if(adapter_status->status == XBT_ADAPTER_CONNECTED && f_spp_initialised == TRUE)
                            {
                                    strcpy(ifName, "hci0");
                                    val.val_str = dev_name;

                                    ret_val = xbt_set_adapter_property(
                                                ifName,
                                                XBT_ADAPTOR_PROPERTY_FRIENDLY_NAME,
                                                val);
                                    printf ("\n BTMSppTestEventHandler() : Changing Friendly Name : ret_val = %d", ret_val);

                                    val.val_bool = TRUE;

                                    ret_val = xbt_set_adapter_property(
                                                    ifName,
                                                    XBT_ADAPTOR_PROPERTY_DISCOVERABLE,
                                                    val);

                                    printf ("\n BTMSppTestEventHandler() : Changing discoverable[%d] of %s %s\n", val.val_bool, ifName, (ret_val== 0)? "succeed": "failed");

                                    ret_val = xbt_set_adapter_property(
                                                    ifName,
                                                    XBT_ADAPTOR_PROPERTY_PAIRABLE,
                                                    val);

                                    printf ("\n BTMSppTestEventHandler() : Changing pairable[%d] of %s %s\n", val.val_bool, ifName, (ret_val== 0)? "succeed": "failed");
                            }

                            break;

                        case XBT_EVENT_DEVICE_DISCOVERY_DEVICE_APPEARED:
                            clock_gettime(CLOCK_REALTIME,&ts);

                            device_appeared = (XBT_EV_DEVICE_DISCOVERED_PAYLOAD *)event.payload;

                            printf ("\n[%d.%04d]\t+[%s-%s] : [%s] Discovered\n",
                                    ts.tv_sec,ts.tv_nsec/100000,
                                    device_appeared->device->friendly_name, device_appeared->device->icon, device_appeared->device->address);

                            free(device_appeared->device);
                            break;

                        case XBT_EVENT_DEVICE_DISCOVERY_DEVICE_DISAPPEARED:
                            clock_gettime(CLOCK_REALTIME,&ts);

                            device_lost = (XBT_EV_DEVICE_DISAPPERED_PAYLOAD *)event.payload;
                            printf ("\n[%d.%04d]\t-[%s] Disappeared\n", ts.tv_sec, ts.tv_nsec/100000, device_lost->device_addr);
                            break;

                        case XBT_EVENT_DEVICE_CONNECTION_AUTHORISATION_REQUEST:
                            request = (XBT_USER_REQUEST_PAYLOAD *) event.payload;
                            xbt_send_response(request->request_id, XBT_RESPONSE_OK);
                            printf ("\n[%d.%04d]\t XBT_EVENT_DEVICE_CONNECTION_AUTHORISATION_REQUEST Connection Request Accepted\n", ts.tv_sec, ts.tv_nsec/100000);
                            break;


                        case XBT_EVENT_DEVICE_PAIRING_CONFIRMATION_REQUEST:
                            request = (XBT_USER_REQUEST_PAYLOAD *) event.payload;
                            printf ("\n BTMSppTestEventHandler XBT_EVENT_DEVICE_PAIRING_CONFIRMATION_REQUEST request->request = %u\n", request->request);
                            response = XBT_RESPONSE_OK;

                            if (request->request == XBT_REQUEST_PASSKEY_CONFIRMATION)
                            {
                                printf ("\nXBT_REQUEST_PASSKEY_CONFIRMATION passkey %06u [y/n]\n", request->payload.confirm_passkey.passkey);
                                xbt_send_response(request->request_id, response);
                            }
                            else if (request->request == XBT_REQUEST_PINCODE)
                            {
                                printf ("\n XBT_REQUEST_PINCODE Enter Pin: 1234 \n");
                                xbt_send_pincode(request->request_id, usr_res);
                            }
                            else if (request->request == XBT_REQUEST_PASSKEY)
                            {
                                printf ("\n XBT_REQUEST_PASSKEY Enter Pin: 1234 \n");
                                xbt_send_passkey(request->request_id, passkey);
                            }

                            break;
                    }
                }
            }
        }
    }
}

