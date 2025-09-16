#ifndef __RASP_FIFO__
#define __RASP_FIFO__

#include "raspldi.h"
#include "porting.h"
#include "string.h"

#define RFIFO_SIZE  100

typedef struct _rasp_fifo
{
  RASP_EVENT buffer[RFIFO_SIZE];
  int  write;
  int read;
  int   size;
  void* rw_lock;
} rasp_fifo;

int rfifo_init (rasp_fifo * fifo);
int rfifo_read (rasp_fifo * fifo, RASP_EVENT * data, int * num_events);
int rfifo_write (rasp_fifo * fifo , RASP_EVENT * data);
int rfifo_reset (rasp_fifo * fifo);

#endif
