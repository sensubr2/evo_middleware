/****************************************************************************
 * Copyright  (C) 2000 - 2008 Jungo Ltd. All Rights Reserved.
 * 
 *  rg/pkg/include/event.h * 
 * 
 * This file is Jungo's confidential and proprietary property. 
 * This file may not be copied, 
 * distributed or otherwise used in any way without 
 * the express prior approval of Jungo Ltd. 
 * For information contact info@jungo.com
 * 
 * 
 */
/* SYNC: rg/pkg/include/event.h <-> project/tools/util/event.h */

#ifndef _EVENT_H_
#define _EVENT_H_

typedef void (*etimer_func_t)(void *data);

/* Set a timer to be called once after ms */
#define event_timer_set(ms, func, data) _event_timer_set(ms, func, data, #func)
void _event_timer_set(double ms, etimer_func_t func, void *data, const char * func_name);

/* Cancel a timer callback */
void event_timer_del(etimer_func_t func, void *data);

#endif

