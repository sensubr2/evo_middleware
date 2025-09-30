/*
  Copyright (c) 2016: Cisco Limited

  P R O P R I E T A R Y  & C O N F I D E N T I A L

  The copyright of this code and related documentation together with
  any other associated intellectual property rights are vested in
  Cisco Limited and may not be used except in accordance with the terms
  of the licence that you have entered into with Cisco Limited.
  Use of this material without an express licence from Cisco Limited
  shall be an infringement of copyright and any other intellectual
  property rights that may be incorporated with this material.
*/

#include <pthread.h>
#include <unistd.h> /* pipe() */
#include <poll.h>
#include <stdint.h>
#include <string.h> /* memset() */
#include <stdlib.h>
#include <sys/socket.h>
#include <sys/un.h>

#include <time.h>
#include "xbt.h"
#include "xbtdebug.h"
#define FALSE 0
#define TRUE 1

static pthread_t pth_event_handler;
static uint8_t f_event_handler_alive;

static uint32_t f_pairing_req_id = XBT_REQUEST_ID_INVALID;
static uint32_t f_pairing_in_progress = FALSE;
static uint32_t f_listening_in_progress = FALSE;

static XBT_REMOTE_DEVICE f_remote_devices[XBT_MAX_PAIRED_DEVICES_PER_ADAPTER*2];
static XBT_REMOTE_DEVICE_INFO f_dev;

static int32_t event_handler_create(int *fd);

void* _event_handler(void *data);
void socket_write(void);

void print_menu(char *ifName)
{
    printf ("Options[device :%s]\n", ifName);
    printf ("1. Change Adapter\n");
    printf ("2. Display Adapter Info\n");
    printf ("3. Change Adapter Info\n");
    printf ("4. Discover Remote Devices\n");
    printf ("5. Pairing\n");
    printf ("6. Connect to device\n");
    printf ("7. Socket write\n");
    printf ("8. Exit\n");
    printf ("Enter : ");
}

void print_adapter_properties(char *ifName, XBT_ADAPTER_INFO *info)
{
    printf ("Adapter[%s] Information\n", ifName);
    printf (" Address: %s\n", info->address);
    printf (" Name: %s\n", info->friendly_name);
    printf (" Class: %d\n", info->dev_class);

    printf (" Device is [%s, %s, %s]\n",
                (info->powered) ? "Powered ON" : "Powered OFF",
                (info->discoverable) ? "Discoverable" : "Not Discoverable",
                (info->pairable) ? "Pairable" : "Not Pairable");

    printf (" Remote Device Discovery  %s\n", (info->discovering) ? "In Progress" : "Not in progress");

    if (info->pairable_timeout)
    {
        printf (" Pairable Timeout: %d seconds\n", info->pairable_timeout);
    }
    else
    {
        printf (" Device is always pairable. Timeout is not set\n");
    }

    if (info->discoverable_timeout)
    {
        printf (" Device is visible for %d seconds\n", info->discoverable_timeout);
    }
    else
    {
        printf (" Device is always visible. Timeout is not set\n");
    }

}

void test_device_discovery(char *ifName)
{

    int option, suboption;
    int cont = 1;
    int i;
    int32_t ret_val;
    uint16_t numEntries;
    uint16_t num_devices;
    char remote_address[XBT_DEVICE_ADDRESS_LENGTH];

    XBT_SCAN_RESULT scanResult;

    while (cont)
    {
        printf ("> Remote Device Discovery using [%s]\n", ifName);
        printf ("  1. Start Discovery\n");
        printf ("  2. Get Scan Result\n");
        printf ("  3. Stop Discovery\n");
        printf ("  4. Cancel Discovery\n");        
        printf ("  5. Remove Device\n"); 
        printf ("  6. Set Discovery Filter\n"); 
        printf ("  7. Return to Previous Menu\n");
        printf ("  Enter : ");
        scanf ("%d", &option);

        switch (option)
        {
            case 1:
                if (xbt_start_remote_device_discovery(ifName) == 0)
                {
                    printf ("Discovery Inprogress\n");
                }
                else
                {
                    printf ("Failed to Start Discovery\n");
                }
                break;

            case 2:
                if (xbt_get_num_scan_result_entries(
                            ifName,
                            &numEntries) == 0)
                {
                    num_devices = 0;

                    for (i = 0; i<numEntries; i++)
                    {
                        if (xbt_retrieve_scan_results(
                                    ifName,
                                    i,
                                    &scanResult) == 0)
                        {
                            ++num_devices;
                            printf ("[%u] : %s\t%s\t%s\n", i+1,scanResult.address, scanResult.friendly_name, scanResult.icon);
                            printf ("\tName : %s class : 0x%X RSSI %d\n", scanResult.name, scanResult.dev_class, scanResult.rssi);
                            printf ("\tPaired : %s, Legacy Pairing : %s supported, Type : %s\n\n",
                                        (scanResult.paired)?"YES":"NO",
                                        (scanResult.legacy_pairing)?"":"not",
                                        (scanResult.broadcaster)?"BLE":"CLASSIC");
                        }
                    }

                    printf ("Number of Devices Found : %u\n", num_devices);
                }
                else
                {
                    printf ("Failed to Retrieve Scan Results\n");
                };
                break;

            case 3:
                if (xbt_stop_remote_device_discovery(ifName) == 0)
                {
                    printf ("Discovery Stop\n");
                }
                else
                {
                    printf ("Failed to stop Discovery\n");
                }
                break;

            case 4:
                if (xbt_cancel_remote_device_discovery(ifName) == 0)
                {
                    printf ("Discovery Stop\n");
                }
                else
                {
                    printf ("Failed to stop Discovery\n");
                }
                break;

            case 5:
                printf ("Enter Device Address : ");
                scanf ("%s", remote_address);

                if (xbt_remove_remote_device(ifName, remote_address) != 0)
                {
                    printf ("Could Not remove Device %s\n", remote_address);
                    break;
                }
                break;

            case 6:
                XBT_SCAN_FILTER filter = {0};
                printf ("1. uuid based filter\n");
                printf("2. all ");
                scanf ("%d\n", &suboption);
                memset(&filter, 0x00, sizeof(XBT_SCAN_FILTER));
                if(suboption == 1)
                {
                    filter.filter_by = XBT_SCAN_FILTER_BY_SERVICE_UUID;
                    strcpy(filter.uuids[0], "00001812-0000-1000-8000-00805f9b34fb");
                    strcpy(filter.uuids[1], "0000180f-0000-1000-8000-00805f9b34fb");
                }
                if (xbt_set_device_discovery_filter(ifName, &filter) != 0)
                {
                    printf ("Device discovery setting gets failed...\n ");
                }
                break;

                default:
                    cont = 0;
                    break;
        }
    }
}


void test_device_pairing(char *ifName)
{
    int option;
    int i;
    int cont = 1;
    int32_t ret_val;
    uint16_t num_remote_devices;
    char remote_address[XBT_DEVICE_ADDRESS_LENGTH];
    char pin_code[XBT_PINCODE_LENGTH];
    uint8_t  val;

    while (cont)
    {
        printf ("> Remote Device Pairing using [%s]\n", ifName);
        printf ("  1. Initiate Pair\n");
        printf ("  2. Listen for pairing request\n");
        printf ("  3. Remote Device List\n");
        printf ("  4. Unpair Device\n");
        printf ("  5. Get Battery Status\n");
        printf ("  6. Return to Previous Menu\n");
        printf ("  Enter : ");
        scanf ("%d", &option);

        switch (option)
        {
            case 1:
            {
                printf ("Enter Device Address : ");
                scanf ("%s", remote_address);
                f_pairing_in_progress = TRUE;

/* For us pin is not required */
#ifdef NEVER
                printf ("Enter Pin : ");
                scanf ("%s", pin_code);

                xbt_set_pincode(
                        ifName,
                        remote_address,
                        pin_code);
#endif /* NEVER */
                if (xbt_pair_remote_device(ifName, remote_address, &f_pairing_req_id) != 0)
                {
                    printf ("Could Not pair Device %s\n", remote_address);
                    f_pairing_in_progress = FALSE;
                    break;
                }

                break;
            }

            case 2:
                f_listening_in_progress = TRUE;

                while (1)
                {
                    sleep(1);
                    if (f_listening_in_progress == FALSE)
                    {
                        break;
                    }
                }
                sleep(1);

                break;

            case 3:
                num_remote_devices = XBT_MAX_PAIRED_DEVICES_PER_ADAPTER+1;
                if (xbt_get_paired_devices(ifName, f_remote_devices, &num_remote_devices) == 0)
                {
                    printf ("Number of Remote Devices %u\n", num_remote_devices);
                    for (i=0;i<num_remote_devices;i++)
                    {
                        printf ("\t%s\n", f_remote_devices[i].address);
                    }
                }
                else
                {
                    printf ("Failed to get Remote Devices\n");
                }
                break;

            case 4:
                printf ("Enter Device Address : ");
                scanf ("%s", remote_address);

                if (xbt_remove_remote_device(ifName, remote_address) == 0)
                {
                    printf ("Remote Device [%s] Removed\n", remote_address);
                }
                else
                {
                    printf ("Removing Remote Device [%s] failed\n", remote_address);
                }
                break;
            case 5:
#ifdef XBT_ENABLE_BATTERY_SERVICE
                printf ("Enter Device Address : ");
                scanf ("%s", remote_address);
                if(xbt_get_remote_device_BatteryPercentage( ifName,remote_address,&val) == 0)
                {
                    printf("Battery Life in Percentage = %d\n",val);
                }
                else
                {
                    printf("Not able to read Battery Status\n");
                }
#else
                printf("Feature Not supported\n");
#endif
                break;
            default:
                cont = 0;
                break;
        }
    }
}

void test_property_change(char *ifName)
{
    int option;
    int cont = 1;
    XBT_PROPERTY_VAL val;
    int32_t ret_val;
    char dev_name[XBT_DEVICE_NAME_LENGTH];

    while (cont)
    {
        printf ("> [%s] Property to Change\n", ifName);
        printf ("  1. Name\n");
        printf ("  2. powered(bool)\n");
        printf ("  3. Discoverable(bool)\n");
        printf ("  4. Discoverable Time(in secs)\n");
        printf ("  5. Pairable(bool)\n");
        printf ("  6. Pairable time(in secs)\n");
        printf ("  7. Return to Previous Menu\n");
        printf ("  Enter : ");
        scanf ("%d", &option);

        switch(option)
        {
            case 1:
                printf ("Changing Friendly Name\nEnter name :");
                scanf ("%s", dev_name);
                val.val_str = dev_name;
                ret_val = xbt_set_adapter_property(
                                    ifName,
                                    XBT_ADAPTOR_PROPERTY_FRIENDLY_NAME,
                                    val);
                printf ("Changing friendly name [%s] of [%s] %s\n", dev_name, ifName, (ret_val== 0)? "succeed": "failed");
                break;

            case 2:
                printf ("Enter powered [0/1]:");
                scanf ("%d", &val.val_bool);
                ret_val = xbt_set_adapter_property(
                                    ifName,
                                    XBT_ADAPTOR_PROPERTY_POWERED,
                                    val);
                printf ("Changing powered[%d] of %s %s\n", val.val_bool, ifName, (ret_val== 0)? "succeed": "failed");
                break;

            case 3:
                printf ("Enter Discoverable [0/1]:");
                scanf ("%d", &val.val_bool);
                ret_val = xbt_set_adapter_property(
                                    ifName,
                                    XBT_ADAPTOR_PROPERTY_DISCOVERABLE,
                                    val);
                printf ("Changing discoverable[%d] of %s %s\n", val.val_bool, ifName, (ret_val== 0)? "succeed": "failed");
                break;

            case 4:
                printf ("Enter Discoverable Timeout [in seconds] 0 means no timeout:");
                scanf ("%d", &val.val_word);
                ret_val = xbt_set_adapter_property(
                                    ifName,
                                    XBT_ADAPTOR_PROPERTY_DISCOVERABLE_TIMEOUT,
                                    val);
                printf ("Changing Discoverable Timeout [%d] of %s %s\n", val.val_word, ifName, (ret_val== 0)? "succeed": "failed");
                break;

            case 5:
                printf ("Enter Pairable [0/1]:");
                scanf ("%d", &val.val_bool);
                ret_val = xbt_set_adapter_property(
                                    ifName,
                                    XBT_ADAPTOR_PROPERTY_PAIRABLE,
                                    val);
                printf ("Changing pairable[%d] of %s %s\n", val.val_bool, ifName, (ret_val== 0)? "succeed": "failed");
                break;


            case 6:
                printf ("Enter Pairable Timeout [in seconds] 0 means no timeout:");
                scanf ("%d", &val.val_word);
                ret_val = xbt_set_adapter_property(
                                    ifName,
                                    XBT_ADAPTOR_PROPERTY_PAIRABLE_TIMEOUT,
                                    val);
                printf ("Changing pairable Timeout [%d] of %s %s\n", val.val_word, ifName, (ret_val== 0)? "succeed": "failed");
                break;


            case 7:
            default:
                cont = 0;
                break;

        }

    }
}

static XBT_SERVICE_UUID f_service_uuids[50];


int main(int argc, char*argv[])
{
    int cont = 1;
    XBT_SETUP setup = {XBT_IO_CAPS_DISPLAY_YES_NO};
    char ifName[120+XBT_DEVICE_INTERFACE_NAME_LENGTH];
    int i;
    XBT_ADAPTER_INFO adapter_info;
    int option;
    int event_fd;
    uint32_t    subs_ev;
    char dev_path[64];
    uint32_t length = 64;
    char remote_address[XBT_DEVICE_ADDRESS_LENGTH];
    uint16_t num_services = 50;
    subs_ev = XBT_EVENT_ADAPTER_CONNECTION_STATUS
                | XBT_EVENT_DEVICE_DISCOVERY_DEVICE_APPEARED
                | XBT_EVENT_DEVICE_DISCOVERY_DEVICE_DISAPPEARED
                | XBT_EVENT_DEVICE_DISCOVERY_STATUS
                | XBT_EVENT_DEVICE_PAIRING_CONFIRMATION_REQUEST 
                | XBT_EVENT_DEVICE_CONNECTION_AUTHORISATION_REQUEST;

    strcpy(ifName, "hci0");

    if (xbt_initialise(12) != 0)
    {
        printf ("Failed to initialise bthelper\n");

        return 0;
    }

    xbt_open_event_queue(&event_fd);

    xbt_subscribe_events(event_fd, subs_ev);

    event_handler_create(&event_fd);

    if (xbt_start(&setup) != 0)
    {
        printf ("Failed to bring up bthelper\n");
        return 0;
    }

    while (cont)
    {
        print_menu(ifName);

        scanf ("%d", &option);

        switch (option)
        {
            case 1:
                printf ("Current Adapter %s\n", ifName);
                printf ("Enter Adapter : ");
                scanf ("%s", ifName);
            break;

            case 2:
                if (xbt_get_adapter_info(ifName, &adapter_info) == 0)
                {
                    print_adapter_properties(ifName, &adapter_info);
                }
                else
                {
                    printf ("Failed to read properties of %s\n", ifName);
                }
                num_services = 50;
                if (xbt_get_adapter_services(
                        ifName,
                        f_service_uuids,
                        &num_services) == 0)
                {
                    printf ("Num Adapter Services %u\n", num_services);
                    for (i=0;i<num_services;i++)
                    {
                        printf ("UUID %s\n", f_service_uuids[i]);
                    }
                }
            break;

           case 3:
                test_property_change(ifName);
            break;

            case 4:
                test_device_discovery(ifName);
            break;

            case 5:
                test_device_pairing(ifName);
            break;
            case 6:
				printf ("Not Supported \n ");                
#if 0
				printf ("Enter Device Address : ");
				scanf ("%s", remote_address);
                if (xbt_spp_connect(ifName, &remote_address, NULL, dev_path, length) == -1)
                {
                    printf ("Failed to connect %s\n", ifName);
                }
                else 
                {
                    printf ("connection successful %s\n", ifName);
                }
#endif				
                break;

            case 7:
                printf ("Enter into socket write\n");
#ifdef XBT_ENABLE_SPP
                socket_write();
#endif
                printf ("Exit from socket write\n");
                break;

            default:
                cont = 0;
                break;
        }
    }

    xbt_stop();
    xbt_close_event_queue(event_fd);
    xbt_terminate();
    return 0;
}
#ifdef XBT_ENABLE_SPP
void socket_write(void)
{
    {
        struct sockaddr_un addr;
        int fd,cl,rc;
        XBT_SERIAL_HANDLE hSerial;
        char *socket_path = "/var/run/ttySpp";
        char ifName[XBT_DEVICE_INTERFACE_NAME_LENGTH];
        int32_t ret_val;
    
#ifndef KEY_CODE_TEST
        char buf[100];
#endif/*!KEY_CODE_TEST*/
        printf ("\n socket_write :Entry\n");
    
        if ((fd = socket(AF_UNIX, SOCK_STREAM, 0)) == -1)
        {
            printf ("\n socket_write() :socket error\n");
            return ;
        }
    printf ("\n socket_write :Entry1\n");
        memset(&addr, 0, sizeof(addr));
        addr.sun_family = AF_UNIX;
        strncpy(addr.sun_path, socket_path, sizeof(addr.sun_path)-1);
    
        unlink(socket_path);
    
        if (bind(fd, (struct sockaddr*)&addr, sizeof(addr)) == -1)
        {
            printf ("\n socket_write() :bind error\n");
            return;
        }
        else
        {
            printf ("\n socket_write() bind succeded \n");
        }
        
        if(xbt_spp_create_proxy("hci0", socket_path, &hSerial) != 0)
        {
            printf ("\n socket_write() xbt_serial_create_proxy failed \n");
        }
        else
        {
            printf ("\n socket_write() xbt_serial_create_proxy succeded \n");
        }
    
    
    
        if (listen(fd, 5) == -1)
        {
            printf ("\n socket_write() :listen error\n");
            return;
        }
        else
        {
            printf ("\n socket_write() listen succeded \n");
        }

        for (;;)
        {
            printf ("\n socket_write() Enter accept  \n");
            if ( (cl = accept(fd, NULL, NULL)) == -1)
            {
                printf ("\n socket_write() :accept error\n");
                return;
            }
            else
            {
                printf ("\n socket_write() accept succeded \n");
            }


    
#ifdef KEY_CODE_TEST
            printf ("\n BTMTestSpp() :calling SHIM_USERIO_AddBTDevice cl = %u\n", cl);
            SHIM_USERIO_AddBTDevice(cl);
#else


            while (1)
            {
                printf ("\n socket_write() Inside while loop \n");              
                while ((rc = read(cl,buf,sizeof(buf))) > 0)
                {
                    printf("read %u bytes: %s\n", rc, buf);
                    rc = write(cl,"Testing for communication",sizeof("Testing for communication"));
                    printf("write %u \n", rc);
                }
                
    
                if (rc == -1)
                {
                    printf("read");
                    return;
                }
                else if (rc == 0)
                {
                    printf("EOF\n");
                    close(cl);
                }
            }
#endif /*KEY_CODE_TEST*/
        }
    
        return;
    }
}

#endif
static int32_t event_handler_create(int *fd)
{
    int res;
    pthread_attr_t thread_attrib;
    struct sched_param    thread_sched_param;

    do
    {
        XBT_D_INFO(("xb4_dispatcher_create entered"));
        /* initialize new pthred attrib */
        res = pthread_attr_init(&thread_attrib);

        if (res != 0)
        {
            XBT_D_WARN(("pthread_attr_init failed"));
            break;
        }

        /* set sched policy */
        res = pthread_attr_setschedpolicy(&thread_attrib,SCHED_RR);
        if (res != 0)
        {
            XBT_D_WARN(("pthread_attr_setschedpolicy failed"));
            break;
        }

        /* set pthread priority */
        res = pthread_attr_getschedparam(&thread_attrib, &thread_sched_param);
        if (res != 0)
        {
            XBT_D_WARN(("pthread_attr_getschedparam failed"));
            break;
        }

        thread_sched_param.sched_priority = 8;

        res = pthread_attr_setschedparam(&thread_attrib, &thread_sched_param);
        if (res != 0)
        {
            XBT_D_WARN(("pthread_attr_setschedparam failed"));
            break;
        }

        /* set inherit sched*/
        res = pthread_attr_setinheritsched(&thread_attrib,PTHREAD_EXPLICIT_SCHED);
        if (res != 0)
        {
            XBT_D_WARN(("pthread_attr_setinheritsched failed"));
            break;
        }

        f_event_handler_alive = 1;
        /* create listener thread */
        res = pthread_create(&pth_event_handler, &thread_attrib, _event_handler, (void*)fd);

        if (res != 0)
        {
            break;
        }
        XBT_D_INFO(("Dispatcher inited"));

    }while(0);

    return res;
}

void* _event_handler(void *data)
{
    int *fd;
    int res;
    struct pollfd pollfds[1];
    XBT_EVENT event;
    uint8_t payload[256];
    struct timespec ts;
    char usr_res[20];
    XBT_RESPONSE    response;

    XBT_EV_ADAPTER_STATUS_PAYLOAD   *adapter_status;
    XBT_EV_DEVICE_DISCOVERED_PAYLOAD    *device_appeared;
    XBT_EV_DEVICE_DISAPPERED_PAYLOAD    *device_lost;
    XBT_EV_USER_REQUEST_PAYLOAD     *request;
    event.payload = &payload;

    fd =(int*)data;

    pollfds[0].fd=*fd;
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
            if ((pollfds[0].revents == POLLIN)&&(pollfds[0].fd==*fd))
            {
                if (xbt_get_event(*fd, &event) == 0)
                {
                    switch (event.event_id)
                    {
                        case XBT_EVENT_ADAPTER_CONNECTION_STATUS:
                            adapter_status = (XBT_EV_ADAPTER_STATUS_PAYLOAD *)event.payload;
                            printf ("BT Adapter %s %s\n", adapter_status->if_name, (adapter_status->status == XBT_ADAPTER_CONNECTED) ? "attached" : "detached");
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
/* For us it is not required */
#ifdef NEVER
                            request = (XBT_USER_REQUEST_PAYLOAD *) event.payload;
                            xbt_send_response(request->request_id, XBT_RESPONSE_OK);
                            printf ("\n[%d.%04d]\tConnection Request Accepted\n", ts.tv_sec, ts.tv_nsec/100000);
#endif /* NEVER */
                            break;


                        case XBT_EVENT_DEVICE_PAIRING_CONFIRMATION_REQUEST:
/* For us it is not required */
#ifdef NEVER
                            request = (XBT_USER_REQUEST_PAYLOAD *) event.payload;

                            if (f_pairing_in_progress == TRUE || f_listening_in_progress == TRUE)
                            {
                                printf ("req ids (0x%X,0x%X)\n", f_pairing_req_id, request->payload.confirm_passkey.pairing_req_id);
                                if (request->request == XBT_REQUEST_PASSKEY_CONFIRMATION)
                                {
                                    printf ("passkey %06u [y/n]\n", request->payload.confirm_passkey.passkey);
                                    scanf("%s", usr_res);

                                    if ((strcmp(usr_res, "y") == 0) ||(strcmp(usr_res, "Y") == 0))
                                    {
                                        response = XBT_RESPONSE_OK;
                                    }
                                    else
                                    {
                                        response = XBT_RESPONSE_NOT_OK;
                                    }
                                    f_pairing_in_progress = FALSE;
                                    f_listening_in_progress = FALSE;
                                    xbt_send_response(request->request_id, response);
                                }
                                else if (request->request == XBT_REQUEST_PINCODE)
                                {
                                    xbt_send_pincode(
                                            request->request_id,
                                            "1234");

                                    f_pairing_in_progress = FALSE;
                                    f_listening_in_progress = FALSE;
                                }
                                else if (request->request == XBT_REQUEST_PASSKEY)
                                {
                                    xbt_send_passkey(request->request_id, 1234);
                                    f_pairing_in_progress = FALSE;
                                    f_listening_in_progress = FALSE;
                                }
                            }
                            else
                            {
                                response = XBT_RESPONSE_REQUEST_NOT_PROCESSED;
                                xbt_send_response(request->request_id, response);
                            }

#endif /* NEVER */
                            break;

                    }
                }
            }
        }
    }
    return NULL;
}

