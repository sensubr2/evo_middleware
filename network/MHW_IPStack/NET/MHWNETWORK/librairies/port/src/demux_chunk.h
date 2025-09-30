/*===========================================================================*/
/* File   : demux_chunk.h                                                    */
/*                                                                           */
/* Author : Jamal EL Youssefi      (PHILIPS)                                          */
/*===========================================================================*/
#ifndef _DEMUX_CHUNK_H_
#define _DEMUX_CHUNK_H_

/*---------------------------------------------------------------------------*/
/*                         Defines                                           */
/*---------------------------------------------------------------------------*/
#define  DEMUX_MAX_CHUNKS 16

/*---------------------------------------------------------------------------*/
/*                        Typedefs                                           */
/*---------------------------------------------------------------------------*/
typedef enum Demux_status
{
  DEMUX_OK,
  DEMUX_ERROR
} Demux_status_t;

typedef enum Demux_chunk_state
{
  DEMUX_CHUNK_EMPTY,
  DEMUX_CHUNK_FULL,
  DEMUX_CHUNK_PENDING
} Demux_chunk_state_t;

typedef struct demux_chunk 
{
  unsigned            addr;	
  unsigned            size;	
  unsigned            count;	
  Demux_chunk_state_t state;
} Demux_chunk_t;

typedef struct Demux_chunk_list
{
  unsigned            number;	
  Demux_chunk_t       chunks[DEMUX_MAX_CHUNKS];
} Demux_chunk_list_t;


typedef void (*Demux_chunk_completed_cb_t)(Demux_chunk_t * chunk);

/*---------------------------------------------------------------------------*/
/*                       Functions prototypes                                */
/*---------------------------------------------------------------------------*/
Demux_status_t Demux_chunk_init(unsigned chunk_number, unsigned chunk_size, Demux_chunk_completed_cb_t cb);
Demux_status_t Demux_chunk_terminate(void);
Demux_status_t Demux_get_empty_chunk(Demux_chunk_t*     chunk);
Demux_status_t Demux_release_chunk(Demux_chunk_t*       chunk);
Demux_status_t Demux_get_chunk_list(Demux_chunk_list_t*  list);
Demux_status_t Demux_flush_buffer(void);

/*---------------------------------------------------------------------------*/
#endif /* _DEMUX_CHUNK_H_ */


