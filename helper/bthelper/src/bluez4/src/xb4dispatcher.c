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
#include <stdlib.h>
#include <string.h> /* memset() */
#include <dbus/dbus.h>

#include "xbt.h"
#include "xbtstack.h"
#include "xb4dispatcher.h"
#include "xbtdebug.h"



static pthread_t pth_xb4_dispatcher;

static uint8_t f_xb4_dispatcher_alive;

static void *_xb4_dbus_incoming_data_cb(void *data)
{
    XBT_D_INFO(("_xb4_dbus_incoming_data_cb"));
}

static void *_xb4_dipatcher_thread(void *data)
{
    DBusConnection *conn = (DBusConnection *)data;
    int status;

    dbus_connection_ref(conn);
    dbus_connection_set_wakeup_main_function(
                conn, _xb4_dbus_incoming_data_cb, NULL,
                NULL);


    XBT_D_INFO(("Dbus Dispatcher Created"));

    while (f_xb4_dispatcher_alive)
    {
        sleep(2);

        status = TRUE;
        while (status == TRUE)
        {
            status = dbus_connection_read_write_dispatch(
                        conn,
                        50);
            usleep(3000);
        }
    }

    XBT_D_INFO(("Dbus Dispatcher Terminating"));

    dbus_connection_flush(conn);
    dbus_connection_unref(conn);
}

int32_t xb4_dispatcher_terminate(void)
{
    XBT_D_INFO(("Dbus Dispatcher Terminate Requested"));
    f_xb4_dispatcher_alive = FALSE;
    return 0;
}

int32_t xb4_dispatcher_create(DBusConnection  *conn, int priority)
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

        thread_sched_param.sched_priority = priority;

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


        f_xb4_dispatcher_alive = TRUE;

        /* create listener thread */
        res = pthread_create(&pth_xb4_dispatcher, &thread_attrib, _xb4_dipatcher_thread, conn);

        if (res != 0)
        {
            break;
        }
        XBT_D_INFO(("Dispatcher inited"));

    }while(0);

    return res;
}

