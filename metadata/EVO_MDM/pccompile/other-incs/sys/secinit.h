/*
  THIS FILE HAS BEEN MODIFIED OR ADDED BY STMicroelectronics, Inc. 1999-2003
*/

#ifndef _SECINIT_H_
#define _SECINIT_H_

typedef enum {
  secinit_end_of_table_enum = 0x00,
  secinit_memory_bss_enum   = 0x01,
  secinit_memory_data_enum  = 0x02,
  secinit_memory_compress_enum   = 0x03,
  secinit_invalid_enum      = 0x04
} secinit_enum_t;

typedef struct _secinit_clear {
  char * vma;
  unsigned int size;
  unsigned int status;
} secinit_clear_t;

typedef secinit_clear_t *secinit_clear_ptr;

typedef struct _secinit_copy {
  char * vma;
  char * lma;
  unsigned int size;
  unsigned int status;
} secinit_copy_t;

typedef secinit_copy_t *secinit_copy_ptr;

#define MAX_NAME_LEN 8

typedef struct _secinit_compress {
  char *vma;
  char *lma;
  unsigned int size;
  unsigned int compressed_size;
  char algo_name[MAX_NAME_LEN];
  int (*algo) (char *vma, char *lma, unsigned int compressed_size, unsigned int size);
  unsigned int status;
} secinit_compress_t;

typedef secinit_compress_t *secinit_compress_ptr;

typedef union _secinit_union {
  secinit_clear_t clear;
  secinit_copy_t copy;
  secinit_compress_t compress;
} secinit_union_t;

typedef struct _secinit {
  secinit_enum_t type;
  secinit_union_t u;
} secinit_t;

typedef secinit_t *secinit_ptr;

extern int __stm_binit_table[];
extern int __stm_einit_table[];

#endif /* _SECINIT_H_ */
