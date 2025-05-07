/* ***************************************************************************

      Q U I C K S I L V E R   ( c ) 2 0 0 4   N D S   L t d

  Project:			daVinci CDI
  Component:		daVinci Graphics Library for CDI Builds
  CVS Module		middleware/davinciCDI

  $Id: daVinciWM.c,v 1.29 2005/10/12 07:41:23 dykes Exp $

*************************************************************************** */

#include <string.h>
#include "type.h"
#include "ucos.h"

#include "davinciconfig.h"
#include "davinciapi.h"
#include "davinciglob.h"
#include "davinciwm.h"
#include "davinci2d.h"
#include "davinciheap.h"

#define RECALC_Z_ORDER_ON_DEMAND

/* ***************************************************************************

   Debugging Switches

*************************************************************************** */

#undef TRAP_STANDBY_FOR_WINDOWLIST_DUMP

/* ***************************************************************************

   Compile Time warnings about debug switches enabled

*************************************************************************** */

#ifdef TRAP_STANDBY_FOR_WINDOWLIST_DUMP
#warning DAVINCI_COMPILE trapping standby key to dump window list to console
#endif

/* ***************************************************************************

  The Window Structure

*************************************************************************** */

#define DONT_CARE_CLIENT_ID	((WINDOW_MANAGER_CLIENT_ID)-2)

typedef struct tagWindow
{
	WINDOW_MANAGER_CLIENT_ID	owner;
	struct tagWindow			*g_previous;
	struct tagWindow			*g_next;
	struct tagWindow			*parent;
	struct tagWindow			*previous;
	struct tagWindow			*next;
	struct tagWindow			*children;
	int32_t					x, y, w, h;
	int32_t					absx, absy;
	DavinciCanvas			*canvas;
	BOOLEAN					isVisible;
	BOOLEAN					isSelectable;
	BOOLEAN					isPainting;
	int32_t					zvalue;
} Window;

static int32_t	inExclusiveMode			=	0;
static WINDOW_MANAGER_CLIENT_ID		exclusiveClientId;



/* This is the fastest we'll simulate key repeats. The actual rate depends
 * on the rate that a client calls daVinci3_GetNextEvent(). So if the
 * client only polls events every second, that's the fastest key repeat 
 * you'll ever see. This stops the key handler from flooding the event queue.
 */
#define DEFAULT_KEY_REPEAT_MS   (250)

static int32_t f_KeyRepeatMs    =   DEFAULT_KEY_REPEAT_MS;

/* The root window is special, it's created on boot, never destroyed.
 * It is not part of the window list, never receives events, and the
 * client can never get the handle. It's used internally to handle
 * default background clearing - that's all */
static Window	rootWindow;
static int32_t	rootInvalidX, rootInvalidY, rootInvalidW, rootInvalidH;
static uint32_t	rootWindowColor;

/* List of top level windows, sorted such that nearest Z (top) is last */
static Window	*windowlist			=	NULL;
static Window	*activeWindow		=	NULL;
static Window	*global_windowlist	=	NULL;

/* ***************************************************************************

	Stored Key Events

*************************************************************************** */

static uint32_t	storedKeyEvents[ MAX_STORED_KEY_EVENTS ];
static int32_t	numStoredKeyEvents = 0;

/* ***************************************************************************

  Event Queue helpers

*************************************************************************** */

typedef struct tagEventEntry
{
	struct tagEventEntry	*prev;
	struct tagEventEntry	*next;
	DaVinciEvent		e;
	BOOLEAN				destroyEventWindowFlag;
} EventEntry;

#ifdef DAVINCI_EVENTQUEUE
static EventEntry	global_event_list[ EVENTQUEUE_DEPTH ];
#endif
static EventEntry	*free_events		=	NULL;
static EventEntry	*used_events		=	NULL;

static DaVinciEventHandler event_handlers[DAVINCI_MAX_CLIENTS];

static
void addQueueItem(EventEntry **pHead, EventEntry *item)
{
	if (pHead[0] == NULL)
	{
		/* adding an item to an empty queue */
		item->prev = NULL;
		item->next = NULL;
		pHead[0] = item;
	} else {
		/* Adding to list */
		EventEntry *end = pHead[0];
		while (end->next != NULL) end = end->next;
		end->next = item;
		item->prev = end;
		item->next = NULL;
	}
}

static
EventEntry *popQueueItem(EventEntry **pHead, EventEntry *item)
{
	if (pHead[0] == NULL)
        return NULL;

	if (item->next) 
	{
		item->next->prev = item->prev;
	}

	if (item->prev)
	{
		item->prev->next = item->next;
	} else {
		pHead[0] = item->next;
	}

	item->prev = NULL;
	item->next = NULL;
	return item;
}

static
EventEntry *findEventForWindow(EventEntry *list, hDavinciWindow searchWindow)
{
	while (list != NULL)
	{
		if (list->e.window == searchWindow)
		{
			break;
		}
		list = list->next;
	}
	return list;
}
#if 0
static
EventEntry *findEvent(EventEntry *list, hDavinciWindow searchWindow,
                      uint32_t searchAction)
{
	while (list != NULL)
	{
		if (list->e.window == searchWindow)
		{
			if (list->e.eventAction == searchAction)
			{
				break;
			}
		}
		list = list->next;
	}
	return list;
}
#endif

static
void initEventList(void)
{
#ifdef DAVINCI_EVENTQUEUE
	int i;
	if ((free_events == NULL) && (used_events == NULL))
	{
		for (i = 0; i < EVENTQUEUE_DEPTH; i ++)
		{
			addQueueItem(&free_events, &global_event_list[i]);
		}
	}
#endif
}

/* ------------------------------------------------------------------------ */

static
void removeMessagesFor(Window *window)
{
	for (;;)
	{
		EventEntry *e = findEventForWindow(used_events, window);
		if (e == NULL) break;
		popQueueItem(&used_events, e);
		addQueueItem(&free_events, e);
	}
}

static
void emptyEventQueue(void)
{
	free_events = NULL;
	used_events = NULL;
	initEventList();
}

static
EventEntry *postEvent(DaVinciEvent *source)
{
    WINDOW_MANAGER_CLIENT_ID id = daVinciGLOB_CurrentClient();
    DaVinciEventHandler handler = event_handlers[id];
	EventEntry *event = NULL;

    if(handler != NULL)
    {
        handler(id, source);
        return NULL;
    }

#ifdef DAVINCI_EVENTQUEUE
	initEventList();

	if (source->eventAction == EVENT_DAVINCI_ACTION_PAINT)
	{
		/* if we're trying to post a paint message let's see if
		 * we can find another one in the list for the same target
		 * (window) -- if it's there, let's remove it.
		 */
		for (;;)
		{
			event = findEvent(used_events, source->window, source->eventAction);
			if (event == NULL) break;
			popQueueItem(&used_events, event);
			addQueueItem(&free_events, event);
		}
	}

	/* In theory - if we've got a blur and a focus - we could drop both,
	 * I'm not sure on this - and it assumes that only windows which actually
	 * were active get a blur messages.
	 */

	if (free_events == NULL)
	{
		DBG((CVR_FRQ, MOD_DV3, "WARNING: daVinci event queue is full\n"));
		event = NULL;
	} else {
		event = popQueueItem(&free_events, free_events);
		event->destroyEventWindowFlag = FALSE;
		memcpy(&event->e, source, sizeof(DaVinciEvent));
        addQueueItem(&used_events, event);
	}
#endif

	return event;
}

static
BOOLEAN getEvent(DaVinciEvent *result, WINDOW_MANAGER_CLIENT_ID client)
{
	EventEntry *event;
	initEventList();

	/* Oki doki - we're looking for either an exclusive event, or one
	 * for a window which is owned by the given client
	 */

	event = used_events;

	while (event != NULL)
	{
		Window *window = (Window *)event->e.window;
		if (event->e.window == EXCLUSIVE_WINDOW_HANDLE) break;
		if (window->owner == client) break;
		event = event->next;
	}

	/* If we have an exclusive event, and we're in exclusive mode,
	 * fail if the calling client is not the registered exclusive
	 * client (the real registered exclusive client should read this
	 * event and unblock the caller).
	 */
	if ((event != NULL) && (event->e.window == EXCLUSIVE_WINDOW_HANDLE))
	{
		if (inExclusiveMode) 
		{
			if (exclusiveClientId != client) 
			{
				return FALSE;
			}
		}
	}

	if (event)
	{
		popQueueItem(&used_events, event);
		memcpy(result, &event->e, sizeof(DaVinciEvent));
		addQueueItem(&free_events, event);

		if (event->destroyEventWindowFlag)
		{
			/* We've been asked to destroy the window when the event
			 * is delivered. This means the client will get an event packet
			 * which describes a window, which no longer exists, this is
			 * fine since it's only used when we send a DESTROY message,
			 * and the client isn't allowed to do anything in response to 
			 * this message that requires the handle - it's simply for
			 * notification purposes.
			 */
			daVinciHEAP_free((void*)event->e.window);
		}
		return TRUE;
	}
	return FALSE;
}

/* ***************************************************************************

   Debugging Code

*************************************************************************** */
#ifdef TRAP_STANDBY_FOR_WINDOWLIST_DUMP

static
void dumpWindowEntry(FILE *o, int indent, Window *w)
{
	int first = indent;
	int last  = 16 - indent;
	int secondline = first + last + 10;

	while (first != 0)
	{
		fprintf(o, " ");
		first--;
	}

	fprintf(o, "[%08X]", (uint32_t)w);

	while (last != 0)
	{
		fprintf(o, " ");
		last--;
	}

	fprintf(o, "OWNER %08X ", (uint32_t)w->owner);
	fprintf(o, "P/N %08X:%08X ", (uint32_t)w->previous, (uint32_t)w->next);
	fprintf(o, "PRNT %08X ", (uint32_t)w->parent);
	fprintf(o, "CHLD %08X ", (uint32_t)w->children);
	fprintf(o, "\n");
	while (secondline != 0)
	{
		fprintf(o, " ");
		secondline--;
	}
	fprintf(o, "V:%c ", w->isVisible ? 'y' : 'n');
	fprintf(o, "Z:% 3d ", w->zvalue);
	fprintf(o, "GEO: % 4d,% 4d,% 4d,% 4d ", w->x, w->y, w->w, w->h);
	fprintf(o, "ABSXY: % 4d,% 4d ", w->absx, w->absy);
	fprintf(o, "\n");
}

static
void dumpWindowList(FILE *o, int indent, Window *w)
{
	Window *c;
	while (w != NULL)
	{
		c = w->children;
		dumpWindowEntry(o, indent, w);
		while (c != NULL)
		{
			dumpWindowList(o, indent+1, c);
			c = c->next;
		}
		w = w->next;
	}
}

static
void dumpWindowListTo(FILE *o)
{
	fprintf(o, "daVinciWM Window List:\n");
	dumpWindowList(o, 0, windowlist);
}

#endif

/* ***************************************************************************

   Root Window Handling

*************************************************************************** */

static
void destroyRootWindow(void)
{
	daVinci2D_DestroyCanvas(&rootWindow.canvas);
}

static
void repaintRootWindow(void)
{
	if (rootInvalidW > 0)
	{
		daVinci2D_SetBrushColorARGB(rootWindow.canvas, rootWindowColor);
		daVinci2D_FillRect(rootWindow.canvas, rootInvalidX, rootInvalidY,
                           rootInvalidW, rootInvalidH);
		rootInvalidW = 0;
		rootInvalidH = 0;
		rootInvalidX = 0;
		rootInvalidY = 0;
	}
}

static
void invalidateRootWindow(int32_t x, int32_t y, int32_t w, int32_t h)
{

    if(rootInvalidW > 0)
    {
        int32_t x1 = rootInvalidX;
        int32_t y1 = rootInvalidY;
        int32_t x2 = rootInvalidX + rootInvalidW;
        int32_t y2 = rootInvalidY + rootInvalidH;

        if(x < x1)
            x1 = x;
        if(x + w > x2)
            x2 = x + w;
        if(y < y1)
            y1 = y;
        if(y + h > y2)
            y2 = y + h;

        rootInvalidX = x1;
        rootInvalidY = y1;
        rootInvalidW = x2 - x1;
        rootInvalidH = y2 - y1;
    }
    else
    {
        rootInvalidX = x;
        rootInvalidY = y;
        rootInvalidW = w;
        rootInvalidH = h;
    }
}

static
void resetRootWindowZ(void)
{
	/* Write Z value, we do this by using a special case of fill,
	   where -ve Y coordinates are treated as OSD2 which is our z
	   buffer (IE, fill -1, -1, -1, -1 means, fill whole z buffer) */

	/* Note, zbuffer special case of fill does not require lock/unlock */
	rootWindow.canvas->driver->pfFill2D(rootWindow.canvas, -1, -1, -1, -1, 0);
}

static
int32_t createRootWindow(void)
{
	int32_t rc, screenWidth, screenHeight;
	DavinciCanvas *osd;

#if 0
	rootWindowColor = 0xFF88AAFF;
#else
	rootWindowColor = 0;
#endif

	daVinci2D_GetAbsoluteScreenSize(&screenWidth, &screenHeight);

	rc = daVinci3_CreateCanvas(SYSTEM_CLIENT_ID, "WINDOW",
                               0, 0, screenWidth, screenHeight,
                               (hDavinciCanvas *)&osd);

	if (rc == ERR_DAVINCI_OK)
	{	
		rootWindow.owner		=	0xFFFFFFFF;	/* don't use */
		rootWindow.g_previous	=	NULL; /* not attached to global list */
		rootWindow.g_next		=	NULL;		
		rootWindow.parent		=	NULL; /* root has no parent */
		rootWindow.previous		=	NULL; /* no peers to the root window */
		rootWindow.next			=	NULL;
		rootWindow.children		=	NULL; /* sound wrong but it's not, 
                                             we don't have children of root */
		rootWindow.x			=	0; /* root window starts top left of display */
		rootWindow.y			=	0;			
		rootWindow.absx			=	0;
		rootWindow.absy			=	0;
		rootWindow.w			=	screenWidth; /* root window is whole screen */
		rootWindow.h			=	screenHeight;

		rootWindow.canvas		=	osd; /* root window is onscreen canvas */

		rootWindow.isVisible	=	TRUE;
		rootWindow.isSelectable	=	FALSE;
		rootWindow.isPainting	=	FALSE;
		rootWindow.zvalue		=	0;

		resetRootWindowZ();
		invalidateRootWindow(0, 0, screenWidth, screenHeight);
		repaintRootWindow();
	}
	return rc;
}

/* ***************************************************************************

  Operating Mode

*************************************************************************** */

int32_t daVinciWM_GetExclusiveMode(void)
{
	int32_t rc = ERR_DAVINCI_FAILED;

	if (inExclusiveMode == 0)  
	{
		if (global_windowlist == NULL)
		{
			emptyEventQueue();
			inExclusiveMode = 1;
			exclusiveClientId = daVinciGLOB_CurrentClient();
			rc = ERR_DAVINCI_OK;
		}
	}
	return rc;
}

int32_t daVinciWM_ReleaseExclusiveMode(void)
{
	int32_t rc = ERR_DAVINCI_NOT_EXCLUSIVE;
	
	if (inExclusiveMode)
	{
		emptyEventQueue();
		inExclusiveMode = 0;
		rc = ERR_DAVINCI_OK;
	}
	return rc;
}

int32_t daVinciWM_EnsureExclusive(void)
{
	return (inExclusiveMode) ? ERR_DAVINCI_OK : ERR_DAVINCI_NOT_EXCLUSIVE;
}

int32_t daVinciWM_StartEngine(void)
{
	int32_t rc;
	inExclusiveMode = 0;
	rc = createRootWindow();
	return rc;
}

int32_t daVinciWM_DisconnectClient(void)
{
	if (inExclusiveMode && (daVinciGLOB_CurrentClient() == exclusiveClientId))
	{
		daVinciWM_ReleaseExclusiveMode();
	}
	daVinciWM_DestroyAllWindowsForClient();
	return ERR_DAVINCI_OK;
}

int32_t daVinciWM_StopEngine(void)
{
#ifdef DAVINCI_WM_USER_INPUT
	if (uifd != -1) close(uifd);
	uifd = -1;
#endif
	destroyRootWindow();
	return ERR_DAVINCI_OK;
}

/* ***************************************************************************

  Event System

*************************************************************************** */

void daVinciWM_postEventToActiveWindow(DaVinciEvent *event)
{
	if (inExclusiveMode)
	{
		/* exclusive mode - post event to internal sys queue */
		event->window		=	EXCLUSIVE_WINDOW_HANDLE;
	} else {
		/* non-exclusive mode - find event queue for active window */
		if (activeWindow == NULL)
		{
			/* There is no active window, make event exclusive
               (perhaps we should just drop it?) */
			event->window		=	EXCLUSIVE_WINDOW_HANDLE;
		} else {
			event->window		=	activeWindow;
		}
	}
	postEvent(event);
}

#ifdef DAVINCI_WM_USER_INPUT

static
int32_t time_difference(struct timeval *now, struct timeval *thn)
{
	int32_t	rc;
	rc = ((now->tv_usec - thn->tv_usec) / 1000);
	rc += (int32_t)((now->tv_sec - thn->tv_sec) * 1000);

	return rc;
}

#define NUM_EXTERNAL_UI_TYPES   (4)
static uint32_t	last_external_key_down[NUM_EXTERNAL_UI_TYPES][DAVINCI_MAX_UI_DEVICES];
static struct timeval last_external_key_down_time[NUM_EXTERNAL_UI_TYPES][DAVINCI_MAX_UI_DEVICES];
static BOOLEAN last_external_key_cooked[NUM_EXTERNAL_UI_TYPES][DAVINCI_MAX_UI_DEVICES];

static
void read_userinput_and_push_events(void)
{
	static int 		initialized = 0;
	static uint32_t	read_buffer[ 32 ]; /* CDI userinput device shall store a maximum of 32 key events */
	static int		fd[ DAVINCI_MAX_UI_DEVICES ];
	static uint8_t	type[ DAVINCI_MAX_UI_DEVICES ];
	static uint8_t  index[ DAVINCI_MAX_UI_DEVICES ];
	static uint8_t	is_cooked[ DAVINCI_MAX_UI_DEVICES ];
	static uint32_t	last_key_down[ DAVINCI_MAX_UI_DEVICES ];
	static struct	timeval last_key_down_time[ DAVINCI_MAX_UI_DEVICES ];

    char *typeString;
	int		i, j;
    struct pollfd pollfds[1];

	if (initialized == 0)
	{
        /* initialise external key press statistics */
        for (i = 0; i < NUM_EXTERNAL_UI_TYPES; i++)
        {
            for (j = 0; j < DAVINCI_MAX_UI_DEVICES; j++)
            {
                last_external_key_down[i][j] = 0xFFFFFFFF;
            }
        }

		i = 0;
		while ((davinci_personality.inputDeviceList != NULL) && (davinci_personality.inputDeviceList[i] != NULL))
		{
			int	 len = 0;
			char *parse = davinci_personality.inputDeviceList[i];
			/* CDI2.0 devices types are
			 *
			 * 		userinputfp
			 * 		userinputremoteN
			 * 		userinputkeyboardN
			 *
			 * 	2J are
			 *
			 * 		userinputN
			 */
			while (parse[0] != '\0') parse++;
			while (parse[0] != '/') parse--;
			parse++;
            typeString = (char *)read_buffer;       /* we borrow the read buffer to assemble the name */
			strcpy(typeString, parse);
			len = 0;
			while (isdigit(parse[0]) == 0) 
			{
				len++;
				parse++;
			}
			typeString[len] = '\0';	/* strip number from stored name */
	
			if (parse[0] != '\0')	
				index[i] = atoi(parse);
			else
				index[i] = 0;

			if (strcmp(typeString, "userinput") == 0)
			{
				/* no specific designation for userinput on cdi 2j */
				type[i] = DAVINCI_UITYPE_UNKNOWN;
			} else if (strcmp(typeString, "userinputfp") == 0)
			{
				type[i] = DAVINCI_UITYPE_FRONT_PANEL;
			} else if (strcmp(typeString, "userinputremote") == 0)
			{
				type[i] = DAVINCI_UITYPE_RCH;
			} else if (strcmp(typeString, "userinputkeyboard") == 0)
			{
				type[i] = DAVINCI_UITYPE_KEYBOARD;
			} else {
				DBG((CVR_FRQ, MOD_DV3, "Warning: davinci given Ui device '%s', we don't know it's type\n", davinci_personality.inputDeviceList[i]));
				type[i] = DAVINCI_UITYPE_UNKNOWN;
			}
		
			fd[i] = open(davinci_personality.inputDeviceList[i], O_RDONLY);
			if (fd[i] == -1)
			{
				DBG((CVR_FRQ, MOD_DV3, "Warning: davinci given Ui device '%s', failed to open it tho'\n", davinci_personality.inputDeviceList[i]));
			} else {
				uint32_t cap;
				if (ioctl(fd[i], USER_INPUT_GET_CAPS, &cap) == -1)
				{
					DBG((CVR_FRQ, MOD_DV3, "warning, failed to get caps of '%s', assuming cooked\n", davinci_personality.inputDeviceList[i]));
					is_cooked[i] = 1;
				} else {
					if ((cap & USER_INPUT_MODE_COOKED) == 0)
					{
						is_cooked[i] = 0;
					} else {
						cap = USER_INPUT_MODE_COOKED;
						if (ioctl(fd[i], USER_INPUT_CONFIGURE, &cap) == -1)
						{
							DBG((CVR_FRQ, MOD_DV3, "warning, failed to set cooked mode on '%s'\n", davinci_personality.inputDeviceList[i]));
							is_cooked[i] = 0;
						} else {
							is_cooked[i] = 1;
						}
					}
				}
			}
			i++;
		}
		while (i < DAVINCI_MAX_UI_DEVICES)
		{
			fd[i] = -1; 
			type[i] = DAVINCI_UITYPE_UNKNOWN;
			index[i] = 0;
			is_cooked[i] = 0;
			last_key_down[i] = 0xFFFFFFFF;
            i++;
		}
		initialized = 1;
	}

	for (i = 0; i < DAVINCI_MAX_UI_DEVICES; i ++)
	{
		if (fd[ i ] != -1)
		{
			uint32_t *buffer = read_buffer;
            int rc;

            pollfds[0].fd = fd[i];
            pollfds[0].events = POLLIN;
            pollfds[0].revents = 0;

            rc = poll(pollfds, 1, 0); /* poll with immediate timeout */
            if ((rc == 1) && ((pollfds[0].revents & POLLIN) == POLLIN))
            {
                rc = read(fd[i], read_buffer, sizeof(read_buffer));

			    while (rc >= 4)
			    {
				    DaVinciEvent ev;

				    if (buffer[0] & 0x10000)
				    {
					    last_key_down[ i ] = buffer[0];
					    gettimeofday(&last_key_down_time[ i ], NULL);
				    } else {
					    last_key_down[ i ] = 0xFFFFFFFF;
				    }
				    
				    ev.eventClass		=	EVENT_DAVINCI_CLASS_KEY;
				    ev.timeStamp		=	0;
				    ev.eventAction		=	(*buffer & 0x10000) ? EVENT_DAVINCI_ACTION_ON : EVENT_DAVINCI_ACTION_OFF;	
                    ev.param1           =   *buffer & 0xFFFF;
                    ev.param2			=	(type[i]  << 24);
				    ev.param2			|=	(index[i] << 16);
				    ev.param2			|=	(is_cooked[i] ? 0x00008000 : 0);

				    buffer++; rc-=4;

#ifdef TRAP_STANDBY_FOR_WINDOWLIST_DUMP
				    if ((ev.eventAction == EVENT_DAVINCI_ACTION_OFF) &&
                        (ev.param1 == USER_INPUT_KEY_STANDBY))
				    {
					    dumpWindowListTo(stdout);
				    } else {
#endif
					    daVinciWM_postEventToActiveWindow(&ev);
#ifdef TRAP_STANDBY_FOR_WINDOWLIST_DUMP
				    }
#endif
			    }
            }
            else
            {
				if (last_key_down[i] != 0xFFFFFFFF)
				{
					int32_t diff;
					struct timeval currtime;
					gettimeofday(&currtime, NULL);

					diff = time_difference(&currtime, &last_key_down_time[i]);

					if (diff >= f_KeyRepeatMs)
					{
						/* No key event for this device, fake it if
                           our last key was a DOWN */
						buffer[0] = last_key_down[ i ];
						rc = sizeof(uint32_t);
					}

                    /* TODO - how does this work?! Surely we need to
                       send the new event here and save the new last
                       time */
				}
            }
		}
	}

    /* Check external key presses for repeats */
    for (i = 0; i < NUM_EXTERNAL_UI_TYPES; i++)
    {
        for (j = 0; j < DAVINCI_MAX_UI_DEVICES; j++)
        {
		    if (last_external_key_down[i][j] != 0xFFFFFFFF)
		    {
			    int32_t diff;
			    struct timeval currtime;
			    gettimeofday(&currtime, NULL);

			    diff = time_difference(&currtime, &last_external_key_down_time[i][j]);

			    if (diff >= f_KeyRepeatMs)
			    {
				    /* No key event for this device, fake it if our
                       last key was a DOWN */
				    DaVinciEvent ev;
				    ev.eventClass		=	EVENT_DAVINCI_CLASS_KEY;
				    ev.timeStamp		=	0;
				    ev.eventAction		=	EVENT_DAVINCI_ACTION_ON;
                    ev.param1           =   last_external_key_down[i][j] & 0xFFFF;
                    ev.param2			=	((i << 24) | (j << 16));
                    ev.param2           |=  (last_external_key_cooked[i][j] ? 0x00008000 : 0);
					daVinciWM_postEventToActiveWindow(&ev);

                    last_external_key_down_time[i][j].tv_sec = currtime.tv_sec;
                    last_external_key_down_time[i][j].tv_usec = currtime.tv_usec;
			    }
		    }
        }
    }
}
#endif /* DAVINCI_WM_USER_INPUT */

/********************************************************************
*
*  Function Name :  daVinciWM_SendEvent
*  Description   :  allows keyevents to be cascaded through all 
*                   available windows in zlist 
*                  
*  Parameters    :  IN  :   *event - event to be passed to windows
*                   IN  :   send_all_windows - pass key through all 
*                           available windows
*                   OUT :   none 
*  Returns       :  ERR_DAVINCI_OK
*
********************************************************************/

int32_t daVinciWM_SendEvent(DaVinciEvent *event, int send_all_windows)
{
	WINDOW_MANAGER_CLIENT_ID	id 		= 	daVinciGLOB_CurrentClient();
	Window						*w		=	global_windowlist;

	while (w != NULL)
	{
		if (w->owner == id)
		{
			if ((w->parent == NULL) || (send_all_windows))
			{
				event->window		=	(hDavinciWindow)w;
				postEvent(event);
			}
		}
		w = w->g_next;
	}

	return ERR_DAVINCI_OK;
}

/* Used by an external userinput handler to send us key events */
/* TODO - change this to accept a 32-bit code and not is_down? */
int32_t daVinciWM_SendKeyEvent(uint8_t type, uint8_t device_index, BOOLEAN is_cooked,
                               BOOLEAN is_down, uint16_t code)
{
#ifdef DAVINCI_WM_USER_INPUT
	DaVinciEvent ev;

    if ((type >= NUM_EXTERNAL_UI_TYPES) || (device_index >= DAVINCI_MAX_UI_DEVICES))
        return ERR_DAVINCI_FAILED;

	ev.eventClass = EVENT_DAVINCI_CLASS_KEY;
	ev.eventAction = is_down ? EVENT_DAVINCI_ACTION_ON : EVENT_DAVINCI_ACTION_OFF;
	ev.timeStamp = 0;
	ev.param1 = code;
	ev.param2 = ((type << 24) | (device_index << 16));
	if (is_cooked) 
    {
        ev.param2 |= 0x00008000;
    }

    if (is_down)
    {
        last_external_key_down[type][device_index] = code;
        last_external_key_cooked[type][device_index] = is_cooked;
		gettimeofday(&last_external_key_down_time[type][device_index], NULL);
    }
    else
    {
        last_external_key_down[type][device_index] = 0xFFFFFFFF;
    }

	daVinciWM_postEventToActiveWindow(&ev);
#endif
	return ERR_DAVINCI_OK;
}

/* This isn't used any more (was for keypress cascading using AppMgrPipe) */
int32_t daVinciWM_PushStoredKeyPressEvent(uint32_t code)
{
	if (numStoredKeyEvents == MAX_STORED_KEY_EVENTS)
        return ERR_DAVINCI_FAILED;
	storedKeyEvents[ numStoredKeyEvents++ ] = code;
	return ERR_DAVINCI_OK;
}

/* This isn't used any more (was for keypress cascading using AppMgrPipe) */
int32_t daVinciWM_SendStoredKeyPressEvents(void)
{
	int32_t i;
	for (i = 0; i < numStoredKeyEvents; i ++)
	{
		DaVinciEvent ev;
		ev.eventClass		=	EVENT_DAVINCI_CLASS_KEY;
		ev.eventAction		=	EVENT_DAVINCI_ACTION_ON;
		ev.timeStamp		=	0;
		ev.param1			=	storedKeyEvents[i];
		ev.param2			=	0;	/* See comment above */
		daVinciWM_postEventToActiveWindow(&ev);
		ev.eventAction		=	EVENT_DAVINCI_ACTION_OFF;
		daVinciWM_postEventToActiveWindow(&ev);
	}
	numStoredKeyEvents = 0;
	return ERR_DAVINCI_OK;
}

int32_t daVinciWM_GetNextEvent(DaVinciEvent *event)
{
	int32_t rc = ERR_DAVINCI_NO_ACTION;

#ifdef DAVINCI_WM_USER_INPUT
	read_userinput_and_push_events();
#endif

	if (event == NULL)
	{
		rc = ERR_DAVINCI_BADPARAM;
	} else {

		if (getEvent(event, daVinciGLOB_CurrentClient()))
		{
			rc = ERR_DAVINCI_OK;
		}
	}
	return rc;
}

int32_t daVinciWM_SetKeyRepeatPeriod(int32_t repeatPeriodMillis)
{
    int32_t rc = ERR_DAVINCI_BADPARAM;

    if (repeatPeriodMillis > 0)
    {
        f_KeyRepeatMs = repeatPeriodMillis;

        rc = ERR_DAVINCI_OK;
    }
    return rc;
}

int32_t daVinciWM_SetEventHandler(DaVinciEventHandler evh)
{
    WINDOW_MANAGER_CLIENT_ID id = daVinciGLOB_CurrentClient();
    event_handlers[id] = evh;
    return ERR_DAVINCI_OK;
}

/* ***************************************************************************

  Window Manager Interface

*************************************************************************** */

static
BOOLEAN checkWindowPosition(Window *window, int32_t x, int32_t y,
                         int32_t w, int32_t h)
{
	int32_t boundX, boundY, boundW, boundH;
	if (window == NULL)
	{
		boundX = 0;
		boundY = 0;
		daVinci2D_GetAbsoluteScreenSize(&boundW, &boundH);
	} else {
		boundX = 0;
		boundY = 0;
		boundW = window->w;
		boundH = window->h;
	}

	if ((x < boundX) || (x >= (boundX + boundW))) return FALSE;
	if ((y < boundY) || (y >= (boundY + boundH))) return FALSE;

	x = x + w - 1;
	y = y + h - 1;

	if ((x < boundX) || (x >= (boundX + boundW))) return FALSE;
	if ((y < boundY) || (y >= (boundY + boundH))) return FALSE;

	return TRUE;
}

static
void dispatchCreateMessage(Window *w)
{
	DaVinciEvent ev;

	ev.window = (hDavinciWindow)w;
	ev.eventClass = EVENT_DAVINCI_CLASS_WINDOW;
	ev.eventAction = EVENT_DAVINCI_ACTION_CREATE;
	ev.timeStamp = 0;
	ev.param1 = 0;
	ev.param2 = 0;
	postEvent(&ev);
}

static
void dispatchDestroyMessage(Window *w)
{
	EventEntry *e;
	DaVinciEvent ev;

	ev.window = (hDavinciWindow)w;
	ev.eventClass = EVENT_DAVINCI_CLASS_WINDOW;
	ev.eventAction = EVENT_DAVINCI_ACTION_DESTROY;
	ev.timeStamp = 0;
	ev.param1 = 0;
	ev.param2 = 0;
	e = postEvent(&ev);
	if (e != NULL)
        e->destroyEventWindowFlag = TRUE;
    else
        daVinciHEAP_free(w);
}

static
void dispatchFocusMessage(Window *w)
{
	DaVinciEvent ev;

	ev.window = (hDavinciWindow)w;
	ev.eventClass = EVENT_DAVINCI_CLASS_WINDOW;
	ev.eventAction = EVENT_DAVINCI_ACTION_FOCUS;
	ev.timeStamp = 0;
	ev.param1 = 0;
	ev.param2 = 0;
	postEvent(&ev);
}

static
void dispatchBlurMessage(Window *w)
{
	DaVinciEvent ev;

	ev.window = (hDavinciWindow)w;
	ev.eventClass = EVENT_DAVINCI_CLASS_WINDOW;
	ev.eventAction = EVENT_DAVINCI_ACTION_BLUR;
	ev.timeStamp = 0;
	ev.param1 = 0;
	ev.param2 = 0;
	postEvent(&ev);
}

static
void activeWindowChange(Window *w)
{
	if (activeWindow != NULL) dispatchBlurMessage(activeWindow);
	activeWindow = w;
	if (activeWindow != NULL) dispatchFocusMessage(activeWindow);
}

static
int32_t _recalcZ(Window *w, int32_t z)
{
	Window *c = w->children;
    BOOLEAN doit = TRUE;
    Window *check = w;

    /* Write Z value, we do this by using a special case of fill,
       where -ve Y coordinates are treated as OSD2 which is our z
       buffer (IE, fill -1, -1, -1, -1 means, fill whole z buffer) */
	
    /* Note, zbuffer special case of fill does not require lock/unlock */
			
    /* If we're invisible, or an ancestor is invisible, don't modify Z */
	w->zvalue = z;
    while (check != NULL)
    {
        if (check->isVisible == FALSE)
        {
            doit = FALSE;
            break;
        }
        check = check->parent;
    }
    if (doit)
    {
        w->canvas->driver->pfFill2D(w->canvas, -1, -1, -1, -1, z);
    }
	z++;

	while (c != NULL)	
	{
		z = _recalcZ(c, z);
		c = c->next;
	}
	if (w->next != NULL)
	{
		z = _recalcZ(w->next, z);
	}
	return z;
}

#ifdef RECALC_Z_ORDER_ON_DEMAND
static
void recalcZ(BOOLEAN notify_only)
{
	static BOOLEAN need_update = FALSE;
	
	if (notify_only)
	{
		need_update = TRUE;
	} else {
		if (need_update)
		{
			/* Reset Z values for all windows */
			{ Window *w = global_windowlist; while (w != NULL) { w->zvalue = 0; w = w->g_next; } }
			/* Zap z order back to 0 */
			resetRootWindowZ();
			/* And recursively define new Z values, starting at 1 b'c
               the root window is 0 */
			if (windowlist != NULL) _recalcZ(windowlist, 1);
			/* Notify window driver that z orders have been changed. */	
			if (rootWindow.canvas) rootWindow.canvas->driver->pfSync(NULL);
		} 
		need_update = FALSE;
	}
}
#else
static
void recalcZ(void)
{
	/* Reset Z values for all windows */
	{ Window *w = global_windowlist; while (w != NULL) { w->zvalue = 0; w = w->g_next; } }
	/* Zap z order back to 0 */
	resetRootWindowZ();
	/* And recursively define new Z values, starting at 1 b'c the root
       window is 0 */
	if (windowlist != NULL) _recalcZ(windowlist, 1);
	/* Notify window driver that z orders have been changed. */	
	if (rootWindow.canvas) rootWindow.canvas->driver->pfSync(NULL);
}
#endif

static
void addToStartOfWindowList(Window *w)
{
	w->next = windowlist;
	if (w->next != NULL) w->next->previous = w;
	w->previous = NULL;
	windowlist = w;
}

static
void addToEndOfWindowList(Window *w)
{
	Window *end = windowlist;
	if (end == NULL)
	{
		windowlist = w;
	} else {
		while (end->next != NULL) end = end->next;

		end->next = w;
		w->previous = end;
		w->next = NULL;
	}
}

static
void removeFromWindowList(Window *w)
{
	if (w->next != NULL)
	{
		w->next->previous = w->previous;
	}

	if (w->previous == NULL)
	{
		windowlist = w->next;
	} else {
		w->previous->next = w->next;
	}

	w->previous = NULL;
	w->next = NULL;
}

static
Window *findWindow(Window *t, WINDOW_MANAGER_CLIENT_ID id)
{
	Window *rc = global_windowlist;
	while (rc != NULL)
	{
		if ((rc == t) && (rc->owner == id)) break;
		rc = rc->g_next;
	}
	return rc;
}

static
Window *findWindowByClient(WINDOW_MANAGER_CLIENT_ID id)
{
	Window *rc = global_windowlist;
	while (rc != NULL)
	{
		if (rc->owner == id) break;
		rc = rc->g_next;
	}
	return rc;
}

static
void windowPosToAbs(Window *w, int32_t *px, int32_t *py)
{
	if (w)
	{
		if (w->parent)
		{
			px[0] += w->parent->x;
			py[0] += w->parent->y;
			windowPosToAbs(w->parent, px, py);
		}
	}
}

static
void _destroyWindow(Window *w)
{
	/* Unhook it from global list */
	if (w->g_previous == NULL)
	{
		global_windowlist = w->g_next;
	} else {
		w->g_previous->g_next = w->g_next;
	}
	if (w->g_next != NULL) w->g_next->g_previous = w->g_previous;

	/* Unhook from peer list */
	if (w->previous == NULL)
	{
		if (w->parent) w->parent->children = w->next;
		else windowlist = w->next;
	} else {
		w->previous->next = w->next;
	}
	if (w->next != NULL) w->next->previous = w->previous;

	/* Check - have we destroyed the active window? */
	if (w == activeWindow) 
	{
		activeWindowChange(NULL);
	}

	/* Destroy it's canvas object */
	daVinci2D_DestroyCanvas(&w->canvas);

	/* And destroy our kids */
	while (w->children != NULL) _destroyWindow(w->children);

	/* Kill any pending messages for this window - it's dying */
	removeMessagesFor(w);

	/* Note: We don't delete the window object, just zap most of
	 * it's fields. We keep the correct 'owner' flag since the event
	 * mechanism needs it. The event handler will free this pointer when
	 * the event is pulled from the EVQ.
	 */
#if 0
	w->g_previous				=	NULL;
	w->g_next					=	NULL;
	w->parent					=	NULL;
	w->previous					=	NULL;
	w->next						=	NULL;
	w->children					=	NULL;
	w->x						=	0;
	w->y						=	0;
	w->w						=	0;
	w->h						=	0;
	w->absx						=	0;
	w->absy						=	0;
	w->canvas					=	NULL;
	w->isVisible				=	FALSE;
	w->isSelectable				=	FALSE;
	w->isPainting				=	FALSE;
	w->zvalue					=	-1;
#endif
	/* And send a destroy message */
	dispatchDestroyMessage(w);
}

static
void dispatchPaintMessage(Window *w)
{
	DaVinciEvent ev;

	ev.window = (hDavinciWindow)w;
	ev.eventClass = EVENT_DAVINCI_CLASS_WINDOW;
	ev.eventAction = EVENT_DAVINCI_ACTION_PAINT;
	ev.timeStamp = 0;
	ev.param1 = 0;
	ev.param2 = 0;
	postEvent(&ev);
}

static
BOOLEAN isDecendant(Window *win, Window *check)
{
	while (check->parent != NULL)
	{
		if (check->parent == win) return TRUE;
		check = check->parent;
	}
	return FALSE;
}

static
void recalcActiveWindow(void)
{
	Window *list = global_windowlist;
	Window *rc = NULL;
	int32_t	z = -1;

	while (list != NULL)
	{
		if ((list->zvalue > z) && (list->isVisible) && (list->isSelectable))
		{
			rc = list;
			z = rc->zvalue;
		}
		list = list->g_next;
	}

	activeWindowChange(rc);
}

static
void _paintAllWhoIntersect(Window *w, int32_t bx1, int32_t by1, int32_t bx2, int32_t by2)
{
	if (w != NULL)
	{
		if (w->isVisible)
		{
			int32_t	x1 = w->absx;
			int32_t y1 = w->absy;
			int32_t x2 = x1 + w->w - 1;
			int32_t y2 = y1 + w->h - 1;

			if (x1 > bx2)
			{
				/* Fail, too far right */
			} else if (y1 > by2)
			{
				/* Fail, too far down */
			} else if (x2 < bx1)
			{
				/* Fail, too far left */
			} else if (y2 < by1)
			{
				/* Fail, too far up */
			} else {
				dispatchPaintMessage(w);

				if (w->children != NULL) _paintAllWhoIntersect(w->children, bx1, by1, bx2, by2);
			}
		}
		_paintAllWhoIntersect(w->next, bx1, by1, bx2, by2);
	}
}

static
void paintAllWhoIntersect(Window *w)
{
	Window	*window = windowlist;

	int32_t bx1 = w->absx;
	int32_t by1 = w->absy;
	int32_t bx2 = bx1 + w->w - 1;
	int32_t by2 = by1 + w->h - 1;

/* TODO: We should also keep track of an affected area rect - so that
		 the paint message when delivered will receive a rectangle
		 that describes th eaffected area - therefore client paint
		 code doesn't have to redraw an entire window */

	if (window) _paintAllWhoIntersect(window, bx1, by1, bx2, by2);
	repaintRootWindow();
}

int32_t daVinciWM_CreateWindow(char *driver, hDavinciWindow hparent,
                               int32_t x, int32_t y, int32_t w, int32_t h, 
                               uint32_t flags, hDavinciWindow *result)
{
	int32_t	rc		=	ERR_DAVINCI_FAILED;
	Window *win;
	Window *parent = (Window *)hparent;
	int32_t	i;

#if 0  /* TODO: handle exclusive/windowed mode separately for OSD1/2 */
	if (inExclusiveMode != 0) return ERR_DAVINCI_BLOCKED_BY_EXCLUSIVE_APP;
#endif

	win = global_windowlist;
	i = 0;
	while (win != NULL)
	{
		i++;
		win = win->g_next;
	}
	if (i == MAX_WINDOWS) return ERR_DAVINCI_TOO_MANY_WINDOWS;
	
	win = daVinciHEAP_allocate(sizeof(Window), DAVINCI_HEAP_USER_WINDOW);
	if (win == NULL)
	{
		rc = ERR_DAVINCI_NOMEM;
	} else {
		memset(win, 0, sizeof(Window));
		win->owner			=	daVinciGLOB_CurrentClient();
		win->isSelectable	=	TRUE;		
        DBG((CVR_FRQ, MOD_DV3, "HACK: all davinci windows are SELECTABLE for now\n"));
		/* store size */
		win->parent = (Window *)parent;
		win->x = x;
		win->y = y;
		win->w = w;
		win->h = h;
		win->absx = x;
		win->absy = y;
		if (parent)
		{
			/* Sizes must be +ve */
			if ((w < 0) || (h < 0))
			{
				rc = ERR_DAVINCI_SCREENSIZE;
			} else {
				/* make sure window coords fit entirely within our
                   parent (no sibling clipping) */
				if ((x < 0) ||
					(y < 0) ||
					((x+w) > (parent->w)) ||
					((y+h) > (parent->h)))
				{
					rc = ERR_DAVINCI_SCREENSIZE;
				} else {
					windowPosToAbs(win, &win->absx,&win->absy);
					rc = daVinci2D_CreateCanvas((uint8_t*)"WINDOW", win->absx, win->absy, w, h, &win->canvas);
					if (rc != ERR_DAVINCI_OK)
					{
						daVinciHEAP_free(win);
					} else {
						Window *p = (Window *)parent;
						if (p->children == NULL)
						{
							p->children = win;
						} else {
							p = p->children;
							while (p->next != NULL) p = p->next;
							p->next = win;
							win->previous = p;
						}
						rc = ERR_DAVINCI_OK;
					}
				}
			}
		} else {
			/* top level */
			rc = daVinci2D_CreateCanvas((uint8_t*)"WINDOW", win->absx, win->absy, w, h, &win->canvas);
			if (rc != ERR_DAVINCI_OK)
			{
				daVinciHEAP_free(win);
			} else {
				addToEndOfWindowList(win);
				rc = ERR_DAVINCI_OK;
			}
		}
	}

	if (rc == ERR_DAVINCI_OK)
	{
		/* add to global list */
		win->g_next = global_windowlist;
		if (global_windowlist) global_windowlist->g_previous = win;
		global_windowlist = win;
		/* Update Z buffer */				
#ifdef RECALC_Z_ORDER_ON_DEMAND
		recalcZ(TRUE);
#else
		recalcZ();
#endif
		/* return result */
		result[0] = (hDavinciWindow)win;
		/* and send out the created message */
		dispatchCreateMessage(win);
	}
	return rc;
}

static
int32_t do_DestroyWindow(Window *w, BOOLEAN forced)
{
	if ((w->isPainting == TRUE) && (forced == FALSE))
        return ERR_DAVINCI_IS_PAINTING;
	daVinciWM_HideWindow((hDavinciWindow)w);
	_destroyWindow(w);
#ifdef RECALC_Z_ORDER_ON_DEMAND
	recalcZ(TRUE);
#else
	recalcZ();
#endif
	return ERR_DAVINCI_OK;
}
	
int32_t daVinciWM_DestroyWindow(hDavinciWindow *pWindow)
{
	int32_t rc = ERR_DAVINCI_BADPARAM;
	if (pWindow != NULL)
	{
		Window *w = findWindow(pWindow[0], daVinciGLOB_CurrentClient());
		if (w != NULL)
		{
			rc = do_DestroyWindow(w, FALSE);
			if (rc == ERR_DAVINCI_OK)
			{
				pWindow[0] = NULL;
			}
			if (activeWindow == NULL) recalcActiveWindow();
		}
	}
	return rc;
}	

/** Also clears all pending events - therefore the client never receives
 * the destroy message - really only used internally by the window manager
 * when a client disconnects */
int32_t daVinciWM_DestroyAllWindowsForClient(void)
{
	DaVinciEvent ev;

	for (;;)
	{
		Window *w = findWindowByClient(daVinciGLOB_CurrentClient());
		if (w == NULL) break;
		do_DestroyWindow(w, TRUE);
	}

	while (getEvent(&ev, daVinciGLOB_CurrentClient()));

	if (activeWindow == NULL) recalcActiveWindow();
	return ERR_DAVINCI_OK;
}

int32_t daVinciWM_ShowWindow(hDavinciWindow window)
{
	int32_t rc = ERR_DAVINCI_BADPARAM;
	Window *w = findWindow(window, daVinciGLOB_CurrentClient());
	if (w != NULL)
	{
		if (w->isPainting == TRUE)
		{
			rc = ERR_DAVINCI_IS_PAINTING;
		} else {
			if ((w->parent == NULL) && (w->isVisible == FALSE))
			{
				/* If this is a top level window, and it's currently
				   non-visible, then we need to "activate" this window
				   - which will also bring it to the top of the z
				   order */

				/* Detach from sorted Z list */
				removeFromWindowList(w);
				/* Insert at end of zlist */
				addToEndOfWindowList(w);
				/* Mark As visible */
				w->isVisible = TRUE;
				/* Setup the potentially new z order */
#ifdef RECALC_Z_ORDER_ON_DEMAND
				recalcZ(TRUE);
#else
				recalcZ();
#endif
			} else {
				/* anything else just gets marked as visible */
				w->isVisible = TRUE;
#ifdef RECALC_Z_ORDER_ON_DEMAND
				recalcZ(TRUE);
#else
				recalcZ();
#endif
			}

			/* If this window is selectable, make it active */
			if (w->isSelectable) 
			{
				activeWindowChange(w);
			} 
			/* OR. If this is a top-level window we may have a new
               active window somewhere within it */
			else if (w->parent == NULL)
			{
				recalcActiveWindow();
			}

			paintAllWhoIntersect((Window*)window);
			rc = ERR_DAVINCI_OK;
		}
	}
	return rc;
}

int32_t daVinciWM_HideWindow(hDavinciWindow window)
{
	int32_t rc = ERR_DAVINCI_BADPARAM;
	Window *w = findWindow(window, daVinciGLOB_CurrentClient());
	if (w != NULL)
	{
		if (w->isPainting == TRUE)
		{
			rc = ERR_DAVINCI_IS_PAINTING;
		} else {
			if (w->parent == NULL)
			{
				/* If we're hiding a top level window, it will also be
				   demoted to the bottom of the Z list - thus creating
				   a new "active" window. */

				/* Detach from sorted Z list */
				removeFromWindowList(w);
				/* Insert at start of zlist */
				addToStartOfWindowList(w);
				/* mark as invisible */
				w->isVisible = FALSE;
				/* recalculate Z order */
#ifdef RECALC_Z_ORDER_ON_DEMAND
				recalcZ(TRUE);
                recalcZ(FALSE);
#else
				recalcZ();
#endif

				/* Also for a top-level window, we need to erase it's
				 * area to default background */
				invalidateRootWindow(w->absx, w->absy, w->w, w->h);
			} else {
				/* otherwise just mark invisible */
				w->isVisible = FALSE;
			}

			/* If we've just hidden the active window - or if the
			   active window is a desendant of the window we've just
			   hidden - then we need a new active */
			if (activeWindow != NULL)
			{
				if ((w == activeWindow) || (isDecendant(w, activeWindow)))
				{
					recalcActiveWindow();
				}
			}

			paintAllWhoIntersect((Window *)window);
			rc = ERR_DAVINCI_OK;
		}
	}
	return rc;
}

static
void applyWindowAndCanvasDisplacementToAll(Window *w)
{
	while (w != NULL)
	{
		/* Recalc ABS */
		w->absx	=		w->x;
		w->absy	=		w->y;
		windowPosToAbs(w, &w->absx,&w->absy);

        w->canvas->driver->pfMove(w->canvas, w->absx, w->absy, w->w, w->h);
		daVinci2D_ResetClipArea(w->canvas);

		/* and do children and peers */
		if (w->children) applyWindowAndCanvasDisplacementToAll(w->children);
		w = w->next;
	}
}

int32_t daVinciWM_MoveWindow(hDavinciWindow window, int32_t x, int32_t y,
                             int32_t w, int32_t h)
{
	int32_t rc = ERR_DAVINCI_OK;
	Window *win = findWindow(window, daVinciGLOB_CurrentClient());
    int32_t ox, oy, ow, oh;

	if (win == NULL)
	{
		rc = ERR_DAVINCI_BADPARAM;
	}

	/* Legal dimensions? */
	if (rc == ERR_DAVINCI_OK)
	{
		if ((w <= 0) || (h <= 0))
		{
			rc = ERR_DAVINCI_ILLEGAL_SIZE;
		}
	}
	
	/* Let's see if the new position is valid */
	if (rc == ERR_DAVINCI_OK)
	{
		if (checkWindowPosition(win->parent, x, y, w, h) == FALSE)
		{
			rc = ERR_DAVINCI_ILLEGAL_POSITION;
		}
	}

	if (rc == ERR_DAVINCI_OK)
	{
		ox = win->x;
		oy = win->y;
		ow = win->w;
		oh = win->h;
    }

	/* Check that if we've changed size, any children will still fit
	 * we temporarily assume the window position has been changed, and
	 * it's size has been changed, by modifying the window parameters (we
	 * will put them back again afterwards ;-) */
	if ((rc == ERR_DAVINCI_OK) && ((w != win->w) || (h != win->h)))
	{
		Window *c = win->children;

		win->x = x;
		win->y = y;
		win->w = w;
		win->h = h;

		while (c != NULL)
		{
			if (checkWindowPosition(win, c->x, c->y, c->w, c->h) == FALSE)
			{
				rc = ERR_DAVINCI_ILLEGAL_RESIZE;
				break;
			}
			c = c->next;
		}
		win->x = ox;
		win->y = oy;
		win->w = ow;
		win->h = oh;
	}

	if (rc == ERR_DAVINCI_OK)
	{
		/* Move/Resize this window */
		win->x	=		x;
		win->y	=		y;
		win->w	=		w;
		win->h	=		h;
		win->absx	=	x;
		win->absy	=	y;
		windowPosToAbs(win, &win->absx,&win->absy);

        win->canvas->driver->pfMove(win->canvas, win->absx, win->absy, w, h);
		daVinci2D_ResetClipArea(win->canvas);
		
		/* Move any children */
		applyWindowAndCanvasDisplacementToAll(win->children);

#ifdef RECALC_Z_ORDER_ON_DEMAND
        /* Have to notify first, then immediately demand a recalc -
           you have to do both to force a recalculation NOW because
           it's in moveWindow that you know the "old" coordinates of 
           the window, so you know which bits need repainting. */
        recalcZ(TRUE);
		recalcZ(FALSE);
#else
		recalcZ();
#endif

		if (win->isVisible)
		{
			invalidateRootWindow(ox, oy, ow, oh);
			paintAllWhoIntersect(win);
		}
		
		rc = ERR_DAVINCI_OK;
	}
	return rc;
}

int32_t daVinciWM_GetWindowPos(hDavinciWindow window, int32_t *px, int32_t *py,
                               int32_t *pw, int32_t *ph)
{
	int32_t rc = ERR_DAVINCI_BADPARAM;
	Window *w = findWindow(window, daVinciGLOB_CurrentClient());
	if (w != NULL)
	{
		if (px != NULL) px[0] = w->x;
		if (py != NULL) py[0] = w->y;
		if (pw != NULL) pw[0] = w->w;
		if (ph != NULL) ph[0] = w->h;
		rc = ERR_DAVINCI_OK;
	}
	return rc;
}

int32_t daVinciWM_Repaint(hDavinciWindow window)
{
	int32_t rc = ERR_DAVINCI_BADPARAM;
	Window *w = findWindow(window, daVinciGLOB_CurrentClient());
	if (w != NULL && w->isVisible)
	{
		dispatchPaintMessage(w);
		rc = ERR_DAVINCI_OK;
	}
	return rc;
}

int32_t daVinciWM_GetActiveWindow(hDavinciWindow *presult)
{
	Window *w = activeWindow;
	if (w != NULL)
	{
		if (w->owner != daVinciGLOB_CurrentClient()) 
		{
			w = NULL;
		}
	}
	if (presult == NULL) return ERR_DAVINCI_BADPARAM;
	presult[0] = w;
	return ERR_DAVINCI_OK;
}

static
int32_t do_ActivateWindow(Window *w)
{
	int32_t rc = ERR_DAVINCI_BADPARAM;

	if (w != NULL)
	{
		Window *w2 = w;

		/* okay, when I activate a window, I need to ensure all
           ancestors are visible */
		while (w2->parent != NULL) 
		{
			w2->isVisible = TRUE;
			w2 = w2->parent;
		}

		/* promote parent to top */
		removeFromWindowList(w2);
		addToEndOfWindowList(w2);
#ifdef RECALC_Z_ORDER_ON_DEMAND
		recalcZ(TRUE);
#else
		recalcZ();
#endif
		paintAllWhoIntersect(w2);
		activeWindowChange(w);
		paintAllWhoIntersect(w);

		rc = ERR_DAVINCI_OK;
	}
	return rc;
}

int32_t daVinciWM_ActivateWindow(hDavinciWindow window)
{	
	Window *w = findWindow(window, daVinciGLOB_CurrentClient());
	return do_ActivateWindow(w);
}

int32_t daVinciWM_BeginPaint(hDavinciWindow window, hDavinciCanvas *pCanvas,
                             int32_t *px, int32_t *py, int32_t *pw,
                             int32_t *ph)
{
	int32_t rc = ERR_DAVINCI_BADPARAM;
	Window *w = findWindow(window, daVinciGLOB_CurrentClient());
	if (w != NULL)
	{
		if (w->isPainting == TRUE)
		{
			rc = ERR_DAVINCI_IS_PAINTING;
		} else if(w->isVisible) {
#ifdef RECALC_Z_ORDER_ON_DEMAND
			recalcZ(FALSE);
#endif
			w->isPainting = TRUE;
			/* TODO: Reset w->canvas (particularly clip area) */
			pCanvas[0] = (hDavinciCanvas)w->canvas;
			if (px) px[0] = 0;
			if (py) py[0] = 0;
			if (pw) pw[0] = w->w;
			if (ph) ph[0] = w->h;
			rc = ERR_DAVINCI_OK;
		}
        else
        {
            rc = ERR_DAVINCI_NO_ACTION;
        }
	}
	return rc;
}

int32_t daVinciWM_EndPaint(hDavinciWindow window)
{
	int32_t rc = ERR_DAVINCI_BADPARAM;
	Window *w = findWindow(window, daVinciGLOB_CurrentClient());
	if (w != NULL)
	{
		if (w->isPainting == FALSE)
		{
			rc = ERR_DAVINCI_FAILED;
		} else {
			w->isPainting = FALSE;
			/* TODO: Reset w->canvas (particularly clip area) */
			rc = ERR_DAVINCI_OK;
		}
	}
	return rc;
}

static
int32_t _navigate_direction(Window *curr, int32_t dx, int32_t dy,
                            WINDOW_MANAGER_CLIENT_ID client_id_match)
{
	DBG((CVR_FRQ, MOD_DV3, "daVinciWM TODO: _navigateDirection(%d, %d) -- not supported yet\n", dx, dy));
	return ERR_DAVINCI_FAILED;
}

static
int32_t _navigate_level(Window *curr, int32_t d,
                        WINDOW_MANAGER_CLIENT_ID client_id_match)
{
#if 0
	/* This variant uses previous/next peer. This has an unfortunate
	 * sideeffect. Since activating a window means it is moved to the
	 * end of the peer list. "previous" scanning doesn't do quite what
	 * you think ;-) The last entry in the peer list for toplevel
	 * windows is the active window, so if you have a top-level list
	 *
	 * winA --> winB --> winC
	 *
	 * and you do a "previous", you get
	 *
	 * winA --> winC --> winB (IE new active window moved to end of the list),
	 *
	 * then do a previous again you get
	 *
	 * winA --> winB --> winC
	 *
	 */
	Window *tail = curr;
	Window *head = curr;
	Window *w = curr;

	while (tail->next) tail = tail->next;
	while (head->previous) head = head->previous;
	
	for (;;)
	{
		if (d < 0) 
		{
			w = w->previous;
			if (w == NULL) w = tail;
		} else {
			w = w->next;
			if (w == NULL) w = head;
		}

		if (w == curr) return ERR_DAVINCI_NO_ACTION;

		if (w->isVisible)
		{
			if ((client_id_match == DONT_CARE_CLIENT_ID) ||
                (client_id_match == w->owner))
			{
				return do_ActivateWindow(w);
			}
		}
	}
#else
	/* 
	 * A better way to handle prev/next navigation is to use the
	 * global list, and only match on windows with the same parent
	 * (another definition of "peer"). Since the global list is only
	 * modified by window creation/destruction, and is in linear
	 * order, this means the effect of previous/next is dictated by
	 * the order of construction. Thus allowing the selection of all
	 * peers in either direction, and keeps the construction order
	 * (tab-order) correct
	 */
	Window *tail = curr;
	Window *head = curr;
	Window *w = curr;

	while (tail->g_next) tail = tail->g_next;
	while (head->g_previous) head = head->g_previous;
	
	for (;;)
	{
		if (d < 0) 
		{
			w = w->g_previous;
			if (w == NULL) w = tail;
		} else {
			w = w->g_next;
			if (w == NULL) w = head;
		}

		if (w == curr) return ERR_DAVINCI_NO_ACTION;

		if (w->parent == curr->parent)
		{
			if (w->isVisible)
			{
				if ((client_id_match == DONT_CARE_CLIENT_ID) ||
                    (client_id_match == w->owner))
				{
					return do_ActivateWindow(w);
				}
			}
		}
	}
#endif
}

int32_t daVinciWM_Navigate(int32_t type, int32_t flags)
{
	Window *w = activeWindow;

	if ((w == NULL) || (w->owner != daVinciGLOB_CurrentClient()))
	{
		return ERR_DAVINCI_NO_ACTION;
	}

	if (flags & DAVINCI_WINDOW_NAVIGATE_FLAG_BASED_ON_TOP_LEVEL)
	{
		while (w->parent) w = w->parent;
	}

	switch(type)
	{
	case DAVINCI_WINDOW_NAVIGATE_UP:
		return _navigate_direction(w, 0, -1, (flags & DAVINCI_WINDOW_NAVIGATE_FLAG_SAME_APP) ? daVinciGLOB_CurrentClient() : DONT_CARE_CLIENT_ID);
	case DAVINCI_WINDOW_NAVIGATE_DOWN:
		return _navigate_direction(w, 0, 1, (flags & DAVINCI_WINDOW_NAVIGATE_FLAG_SAME_APP) ? daVinciGLOB_CurrentClient() : DONT_CARE_CLIENT_ID);
	case DAVINCI_WINDOW_NAVIGATE_LEFT:
		return _navigate_direction(w, -1, 0, (flags & DAVINCI_WINDOW_NAVIGATE_FLAG_SAME_APP) ? daVinciGLOB_CurrentClient() : DONT_CARE_CLIENT_ID);
	case DAVINCI_WINDOW_NAVIGATE_RIGHT:
		return _navigate_direction(w, 0, 1, (flags & DAVINCI_WINDOW_NAVIGATE_FLAG_SAME_APP) ? daVinciGLOB_CurrentClient() : DONT_CARE_CLIENT_ID);
	case DAVINCI_WINDOW_NAVIGATE_PARENT:
		if (w->parent == NULL) return ERR_DAVINCI_NO_ACTION;
		if (w->parent->isVisible == FALSE) return ERR_DAVINCI_NO_ACTION;
		return do_ActivateWindow(w->parent);
	case DAVINCI_WINDOW_NAVIGATE_CHILD:
		if (w->children == NULL) return ERR_DAVINCI_NO_ACTION;
		if (w->children->isVisible == FALSE) return ERR_DAVINCI_NO_ACTION;
		return do_ActivateWindow(w->children);
	case DAVINCI_WINDOW_NAVIGATE_NEXT:
		return _navigate_level(w, 1, (flags & DAVINCI_WINDOW_NAVIGATE_FLAG_SAME_APP) ? daVinciGLOB_CurrentClient() : DONT_CARE_CLIENT_ID);
	case DAVINCI_WINDOW_NAVIGATE_PREVIOUS:
		return _navigate_level(w, -1, (flags & DAVINCI_WINDOW_NAVIGATE_FLAG_SAME_APP) ? daVinciGLOB_CurrentClient() : DONT_CARE_CLIENT_ID);
	default:
		return ERR_DAVINCI_BADPARAM;
	}
}

int32_t daVinciWM_NextWindow(hDavinciWindow w, hDavinciWindow *nw)
{
    Window *win = w;
    win = win? win->next: global_windowlist;
    *nw = win;
    return ERR_DAVINCI_OK;
}
