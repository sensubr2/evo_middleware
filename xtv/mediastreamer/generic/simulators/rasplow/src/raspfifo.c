#include "string.h"
#include "rasp_defs.h"



/*TODO: is it possible to prevent addiotional copying by adding API
		to return a pointer to the buffers ? it might require to lock the buffers...
		so we might block the writing task...
			
*/

int rfifo_init (rasp_fifo * fifo)
{
	fifo->write = fifo->read = fifo->size = 0;	
	if (X_NDS_OS_CreateSemaphore(& fifo->rw_lock, 1) != X_NDS_OS_STATUS_OK)
		return 1;

	return 0;

}

int rfifo_reset (rasp_fifo * fifo)

{
	fifo->write = fifo->read = fifo->size = 0;	
	return 0;

}

int rfifo_read	(rasp_fifo * fifo, RASP_EVENT * data, int * num_events)
{

	
	if (X_NDS_OS_RequestSemaphore(fifo->rw_lock) != X_NDS_OS_STATUS_OK)
		return 1;
	

	if (0 == fifo->size)
	{	
		
		X_NDS_OS_ReleaseSemaphore(fifo->rw_lock);

		*num_events = 0;				
		return 1; 
	}

	if ( (*num_events) > fifo->size)
			(*num_events) = fifo->size;
	
	if ( (fifo->read + (*num_events)) <= fifo->write) 
	{				
		memcpy (data,& fifo->buffer[fifo->read],(*num_events)*sizeof(RASP_EVENT));			
	}
	else /* two parts copy */
	{
		/*problem: if r=w=0 size=100 req=1*/
		int first_copy_count = (RFIFO_SIZE - fifo->read);
		if (first_copy_count >(*num_events) ) first_copy_count = (*num_events);
	
		memcpy (data,& fifo->buffer[fifo->read],first_copy_count);
		memcpy (& data[first_copy_count],& fifo->buffer[0],(*num_events) - first_copy_count);		
	}

	fifo->size -= (*num_events);
	fifo->read += (*num_events);
	fifo->read %= RFIFO_SIZE;

	if (X_NDS_OS_ReleaseSemaphore(fifo->rw_lock) != X_NDS_OS_STATUS_OK)
		return 1;
	return 0;

}
int rfifo_write	(rasp_fifo * fifo , RASP_EVENT * data)
{
	int retvalue = 0;

	if (X_NDS_OS_RequestSemaphore(fifo->rw_lock) != X_NDS_OS_STATUS_OK)
		return 1;

	if ((fifo->read == fifo->write) && (fifo->size > 0))
		retvalue = 1;/*full*/
	else
	{	
		memcpy (& (fifo->buffer[fifo->write]),data,sizeof(RASP_EVENT));
		fifo->write++;
		fifo->write %= RFIFO_SIZE;
		fifo->size++;	
	}	
	
	if (X_NDS_OS_ReleaseSemaphore(fifo->rw_lock) != X_NDS_OS_STATUS_OK)
		retvalue=1;

	return retvalue;
}
