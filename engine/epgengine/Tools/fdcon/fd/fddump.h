/*
   (c) Copyright 1999-2000  Hewlett-Packard Company. All rights reserved.

   The contents of this software are proprietary and confidential to 
   the Hewlett-Packard Company. Use of this information is to be in
   accordance with the terms of the license agreement you entered 
   into with Hewlett-Packard. Individuals having access to this
   software are responsible for maintaining the confidentiality of
   the content and for keeping the software secure when not in use.  
   Transfer to any party is strictly forbidden other than as expressly 
   permitted in writing by Hewlett-Packard Company.  Unauthorized 
   transfer to or possession by any unauthorized party may be a 
   criminal offense.
   
   HEWLETT-PACKARD MAKES NO WARRANTIES EITHER EXPRESS OR IMPLIED, 
   INCLUDING BUT NOT LIMITED TO THE IMPLIED WARRANTIES OF MERCHANTABILITY, 
   FITNESS FOR A PARTICULAR PURPOSE, OR NON-INFRINGEMENT. HEWLETT-PACKARD
   SHALL NOT BE LIABLE FOR ANY DAMAGES SUFFERED BY LICENSEE AS A RESULT 
   OF USING, MODIFYING OR DISTRIBUTING THIS SOFTWARE OR ITS DERIVATIVES.
   
                HEWLETT-PACKARD COMPANY
                3000 Hanover St.
                Palo Alto, CA  94304
*/

struct dump_info {
	u32 base_address;
	char *fd_fname;
	u8 *fd_buffer;
	size_t fd_size;
	i32 name_size;
	FDGlobals *fdg;
	int do_disassemble;
	int dump_names;
};

typedef struct dump_info Dump_info;

#ifdef __win32
  #define MUST_REVERSE 1
#else
  #if defined(__i386)
    #define MUST_REVERSE 1
  #else
    #define MUST_REVERSE 0
  #endif
#endif

enum dump_type {
	DUMP_i8,
	DUMP_u8,
	DUMP_x8,
	DUMP_i16,
	DUMP_u16,
	DUMP_x16,
	DUMP_i32,
	DUMP_u32,
	DUMP_x32,
	DUMP_ClassID,
	DUMP_ArrayID,
	DUMP_MethodID,
	DUMP_FieldID,
	DUMP_ClassNameID,
	DUMP_FieldNameID,
	DUMP_MethodNameID,
	DUMP_MethodSigID,
	DUMP_pointer,
	DUMP_ldc_string
};
typedef enum dump_type dump_type;

#define GET_CLASS(dp, cls) (((FDHeader *)((dp)->fd_buffer))->classes.clsp + \
	((cls) - ((FDHeader *)((dp)->fd_buffer))->classes.clsp->name))

/* Function prototypes */

void init_info(Dump_info *dinfop);
FDerr read_fd_file(Dump_info *dinfop);
FDerr dump_fd_file(Dump_info *dinfop);

void
ReverseFDBuffer(void *fdbuf, int to_native);

void
dump_stats(Dump_info *dinfop);
void
dump_header(Dump_info *dinfop);
void
dump_classes(Dump_info *dinfop);
void
dump_interfaces(Dump_info *dinfop);
void
dump_clinits(Dump_info *dinfop);
void
dump_fields(Dump_info *dinfop);
void
dump_methods(Dump_info *dinfop);
void
dump_bytecodes(Dump_info *dinfop);
void
dump_constants(Dump_info *dinfop);
void
dump_heaps(Dump_info *dinfop);
void
dump_lists(Dump_info *dinfop);
void
disassemble(Dump_info *dinfop, u8 *bytecodep, u16 code_len, u32 *consts);

void
dump_new_fd_buffer(FDGlobals *gp, int do_disassemble, int dump_names,
					u32 base_address, i32 name_size);

void
dump_new_fd_buffer_releasemode(FDGlobals *gp, int do_disassemble, int dump_names, 
					u32 base_address, i32 name_size);
