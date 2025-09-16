#define C_MEM_MAN

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "mem_man.h"

//#define PRINT_DEBUG

#ifdef PRINT_DEBUG
/*void WSSAppPrintf(int bl, unsigned char *text);*/
#define WSSAppPrintf(a, b) port_print((unsigned char *)b)
#endif

static int total_core_alloc = 0;
static int current_core_alloc = 0;
static int core_alloc_fail = 0;
static int core_alloc_leak = 0;
static int total_sim_alloc = 0;
static int current_sim_alloc = 0;
static int sim_alloc_fail = 0;
static int sim_alloc_leak = 0;

void *core_malloc(int sz)
{
	
	return(malloc(sz));
#if 0
	MM_TOP top;
	MM_BOTTOM bottom;
	char *tmp;

	top.a1 = 0x01234567;
	top.sz = sz;
	top.a2 = 0x89abcdef;

	bottom.a1 = 0x01234567;
	bottom.a2 = 0x89abcdef;

	tmp = malloc (sz + sizeof(MM_TOP) + sizeof(MM_BOTTOM));

	if ( tmp )
	{
		total_core_alloc += sz;
		current_core_alloc += sz;
		memcpy(tmp, &top, sizeof(MM_TOP));
		memcpy(tmp + sz + sizeof(MM_TOP), &bottom, sizeof(MM_BOTTOM));
	}
	else
	{
		core_alloc_fail++;
	}

#ifdef PRINT_DEBUG
	{
		unsigned char buf[64];
		sprintf (buf, "%d:%d", current_core_alloc, core_alloc_leak);
		WSSAppPrintf(1, buf);
	}
#endif

	return ((void *)(tmp + sizeof(MM_TOP)));
#endif
}

void *sim_malloc(int sz)
{
	MM_TOP top;
	MM_BOTTOM bottom;
	char *tmp;

	top.a1 = 0x01234567;
	top.sz = sz;
	top.a2 = 0x89abcdef;

	bottom.a1 = 0x01234567;
	bottom.a2 = 0x89abcdef;

	tmp = malloc (sz + sizeof(MM_TOP) + sizeof(MM_BOTTOM));

	if ( tmp )
	{
		total_sim_alloc += sz;
		current_sim_alloc += sz;
		memcpy(tmp, &top, sizeof(MM_TOP));
		memcpy(tmp + sz + sizeof(MM_TOP), &bottom, sizeof(MM_BOTTOM));
	}
	else
	{
		core_alloc_fail++;
	}

#ifdef PRINT_DEBUG
	{
		unsigned char buf[64];
		sprintf (buf, "%d:%d", current_sim_alloc, sim_alloc_leak);
		WSSAppPrintf(2, buf);
	}
#endif

	return ((void *)(tmp + sizeof(MM_TOP)));

}

void core_free(void *bl)
{
	free(bl);
	return;
#if 0
	MM_TOP *top;
	MM_BOTTOM *bottom;
	char *tmp;

	tmp = (char *)bl;
	tmp -= sizeof(MM_TOP);

	top = (MM_TOP *)tmp;
	bottom = (MM_BOTTOM *)0;

	if ( (top->a1 == 0x01234567) && (top->a2 == 0x89abcdef) )
	{
		current_core_alloc -= top->sz;
		bottom = (MM_BOTTOM *)(tmp + top->sz + sizeof(MM_TOP));
	}
	else
	{
		core_alloc_leak++;
	}

	if ( bottom )
	{
		if ( (bottom->a1 != 0x01234567) || (bottom->a2 != 0x89abcdef) )
		{
			core_alloc_leak++;
		}
	}

	free ( (void *) tmp );

#ifdef PRINT_DEBUG
	{
		unsigned char buf[64];
		sprintf (buf, "%d:%d", current_core_alloc, core_alloc_leak);
		WSSAppPrintf(1, buf);
	}
#endif
#endif
}

void sim_free(void *bl)
{
	MM_TOP *top;
	MM_BOTTOM *bottom;
	char *tmp;

	tmp = (char *)bl;
	tmp -= sizeof(MM_TOP);

	top = (MM_TOP *)tmp;
	bottom = (MM_BOTTOM *)0;

	if ( (top->a1 == 0x01234567) && (top->a2 == 0x89abcdef) )
	{
		current_sim_alloc -= top->sz;
		bottom = (MM_BOTTOM *)(tmp + top->sz + sizeof(MM_TOP));
	}
	else
	{
		sim_alloc_leak++;
	}

	if ( bottom )
	{
		if ( (bottom->a1 != 0x01234567) || (bottom->a2 != 0x89abcdef) )
		{
			sim_alloc_leak++;
		}
	}

	free ( (void *) tmp );

#ifdef PRINT_DEBUG
	{
		unsigned char buf[64];
		sprintf (buf, "%d:%d", current_sim_alloc, sim_alloc_leak);
		WSSAppPrintf(2, buf);
	}
#endif

}