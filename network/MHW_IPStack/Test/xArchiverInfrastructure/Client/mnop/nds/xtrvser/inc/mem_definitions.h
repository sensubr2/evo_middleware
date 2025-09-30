#ifndef MEM_DEFINITIONS_H
#define MEM_DEFINITIONS_H

#ifdef DEBUG
typedef enum _mem_print_type
{
	MPRINT_LIST,
	MPRINT_MAP
} mem_print_type;
#endif


#ifdef DEBUG
typedef void* (*mem_alloc) (void* heap, unsigned long numBytes, const char* const tag);
typedef void  (*mem_print) (void* heap, mem_print_type type);
#else
typedef void* (*mem_alloc) (void* heap, unsigned long numBytes);
#endif

typedef void (*mem_free) (void* heap, void* ptr);
typedef unsigned long (*mem_biggest_contiguous) (void* heap);

typedef struct {
	mem_alloc mloc;
	mem_free mfree;
	mem_biggest_contiguous biggest;
#ifdef DEBUG
	mem_print mprint;
#endif
} mem_handling_strategy;

#endif
