#include <stdio.h>
#include <stdlib.h>
#include <memory.h>
#define IN_DUMP
#define NEED_BASIC_TYPES

#include "errs.h"
#include "load.h"
#include "fddump.h"
#include "ops.h"

void
dump_val(Dump_info *dinfop, void *addr, dump_type t, const char *name)
{
	u32 curr_addr;
	u16 str_len;

	curr_addr = ((char *)addr - (char *)dinfop->fd_buffer);
	if (dinfop->base_address != 0) {
		curr_addr += dinfop->base_address;
	} 
	printf("0x%08lx ", curr_addr);
	switch (t) {

	case DUMP_i8:
		printf("%10d", (int)*(i8 *)addr);
		break;
	case DUMP_u8:
		printf("%10u", (unsigned int)*(u8 *)addr);
		break;
	case DUMP_x8:
		printf("%10x", (unsigned int)*(u8 *)addr);
		break;
	case DUMP_i16:
		printf("%10hd", *(i16 *)addr);
		break;
	case DUMP_u16:
		printf("%10hu", *(u16 *)addr);
		break;
	case DUMP_x16:
		printf("%#10x", *(u16 *)addr);
		break;
	case DUMP_i32:
		printf("%10ld", *(i32 *)addr);
		break;
	case DUMP_u32:
		printf("%10lu", *(u32 *)addr);
		break;
	case DUMP_x32:
		printf("%#10lx", *(u32 *)addr);
		break;
	case DUMP_ClassID:
		printf("%10hd", *(i16 *)addr);
		break;
	case DUMP_ArrayID:
		printf("%10hd", *(i16 *)addr);
		break;
	case DUMP_MethodID:
		printf("%10hd", *(i16 *)addr);
		break;
	case DUMP_FieldID:
		printf("%10hd", *(i16 *)addr);
		break;
	case DUMP_ClassNameID:
		printf("%10hd", *(i16 *)addr);
		break;
	case DUMP_FieldNameID:
		printf("%10hd", *(i16 *)addr);
		break;
	case DUMP_MethodNameID:
		printf("%10hd", *(i16 *)addr);
		break;
	case DUMP_MethodSigID:
		printf("%10hd", *(i16 *)addr);
		break;
	case DUMP_pointer:
		printf("%10p", *(char **)addr);
		break;
	case DUMP_ldc_string:
		addr = (void *)read_u16(&str_len, (u8 *)addr);
		printf("%10hu \"%.*s\"", str_len, str_len, (char *)addr);
		break;
	default:
		fprintf(stderr, "Unrecognized dump type %d\n", t);
		exit(1);
	}
	printf(" %s", name);
	switch (t) {

	case DUMP_ClassID:
		{
			ClassID cls = *(ClassID *)addr;
			if ((char) cls != INVALID_ID_U16) {
				if (dinfop->dump_names) {
					printf(" \"%s\" [%hd]\n",
							get_tree_node(dinfop->fdg->cls_tree, cls),
							cls);
				} else {
					printf("\n");
				}
			} else {
				printf("\n");
			}
		}
		break;
	case DUMP_ArrayID:
		{
			ClassID cls = *(ClassID *)addr;
			switch (cls) {
				case 4:
					printf(" boolean");
					break;
				case 5:
					printf(" char");
					break;
				case 6:
					printf(" float");
					break;
				case 7:
					printf(" double");
					break;
				case 8:
					printf(" byte");
					break;
				case 9:
					printf(" short");
					break;
				case 10:
					printf(" int");
					break;
				case 11:
					printf(" long");
					break;
				default:
					break;
			}
			printf("\n");
		}
		break;
	case DUMP_MethodID:
		{
			MethodID meth = *(MethodID *)addr;
			if (meth != INVALID_ID_U16) {
				if (dinfop->dump_names) {
					printf(" \"%s\" [%hd]\n",
							get_tree_node(dinfop->fdg->fld_meth_tree,
							GET_METHOD(dinfop->fd_buffer, meth)->meth_prop.name_id.name),
							GET_METHOD(dinfop->fd_buffer, meth)->meth_prop.name_id.name);
				} else {
					printf(" %hd\n", GET_METHOD(dinfop->fd_buffer, meth)->meth_prop.name_id.name);
				}
			} else {
				printf("\n");
			}
		}
		break;
	case DUMP_FieldID:
		{
			FieldID fld = *(FieldID *)addr;
			if (fld != INVALID_ID_U16) {
				if (dinfop->dump_names) {
					printf(" \"%s\" [%hd]\n",
							get_tree_node(dinfop->fdg->fld_meth_tree,
							GET_FIELD(dinfop->fd_buffer, fld)->name),
							GET_FIELD(dinfop->fd_buffer, fld)->name);
				} else {
					printf(" %hd\n", GET_FIELD(dinfop->fd_buffer, fld)->name);
				}
			} else {
				printf("\n");
			}
		}
		break;
	case DUMP_ClassNameID:
		if (dinfop->dump_names) {
			printf(" \"%s\"\n", get_tree_node(dinfop->fdg->cls_tree,
										*(NameID *)addr));
		} else {
			printf(" %hd\n", *(NameID *)addr);
		}
		break;
	case DUMP_FieldNameID:
		if (dinfop->dump_names) {
			printf(" \"%s\"\n", get_tree_node(dinfop->fdg->fld_meth_tree,
									*(NameID *)addr));
		} else {
			printf(" %hd\n", *(NameID *)addr);
		}
		break;
	case DUMP_MethodNameID:
		if (dinfop->dump_names) {
			printf(" \"%s\"\n", get_tree_node(dinfop->fdg->fld_meth_tree,
									*(NameID *)addr));
		} else {
			printf(" %hd\n", *(NameID *)addr);
		}
		break;
	case DUMP_MethodSigID:
		if (dinfop->dump_names) {
			printf(" \"%s\"\n", get_tree_node(dinfop->fdg->meth_sig_tree,
									*(NameID *)addr));
		} else {
			printf(" %hd\n", *(NameID *)addr);
		}
		break;
	default:
		printf("\n");
	}
}

void
dump_stats_release(Dump_info *dinfop)
{
	FDHeader *fdbuf = FDBUF(dinfop->fd_buffer);
	printf("Statistics for this FreezeDry file\n");
	printf("----------------------------------\n");
	printf("\n");
	printf("FDCON utility version %d.%d. Producing version %d.%d compatible FDR image\n", FDCON_MAJOR_VERSION, FDCON_MINOR_VERSION, FD_MAJOR_VERSION, FD_MINOR_VERSION);
	printf("FD File size: %d (0x%x)\n", dinfop->fd_size, dinfop->fd_size);
	printf("Original class files size: %ld\n", fdbuf->num_bytes_classfiles);
	printf("Number Of Classes in FDR: Total (%d) Base(%d), Incremental(%d), (Max FDCON/MChai can handle is %d)\n", fdbuf->num_classes + fdbuf->num_base_classes, fdbuf->num_base_classes, fdbuf->num_classes, (MAX_CLS_REF+1) );
	printf("Number of Methods in FDR: (%d), (Max FDCON/MChai can handle is %d)\n", fdbuf->num_methods, MAX_TREE_NODES);
	printf("Number of Fields in FDR: (%d), (Max FDCON/MChai can handle is %d)\n", fdbuf->num_fields, 0x7FFF);
	printf("Concentration ratio: %.2f : 1\n",
		(float)(fdbuf->num_bytes_classfiles) / (float)dinfop->fd_size);
	printf("Concentration percentage: %.2f%%\n",
		 100.0 - ((float)dinfop->fd_size / (float)fdbuf->num_bytes_classfiles)
																	* 100.0);
}
void
dump_stats(Dump_info *dinfop)
{
	FDHeader *fdbuf = FDBUF(dinfop->fd_buffer);
	int tmp;
	int total;

	printf("Statistics for this FreezeDry file\n");
	printf("----------------------------------\n");
	printf("\n");

	printf("FDCON utility version %d.%d. Producing version %d.%d compatible FDR image\n", FDCON_MAJOR_VERSION, FDCON_MINOR_VERSION, FD_MAJOR_VERSION, FD_MINOR_VERSION);
	printf("FD File size: %d (0x%x)\n", dinfop->fd_size, dinfop->fd_size);
	printf("Original class files size: %ld\n", fdbuf->num_bytes_classfiles);
	printf("Number Of Classes in FDR: %d (Max FDCON/MChai can handle is %d)\n", fdbuf->num_classes + fdbuf->num_base_classes, (MAX_CLS_REF+1) );
	printf("Number of Methods in FDR: (%d), (Max FDCON/MChai can handle is %d)\n", fdbuf->num_methods, MAX_TREE_NODES);
	printf("Number of Fields in FDR: (%d), (Max FDCON/MChai can handle is %d)\n", fdbuf->num_fields, 0x7FFF);
	printf("Concentration ratio: %.2f : 1\n",
		(float)(fdbuf->num_bytes_classfiles) / (float)dinfop->fd_size);
	printf("Concentration percentage: %.2f%%\n",
		 100.0 - ((float)dinfop->fd_size / (float)fdbuf->num_bytes_classfiles)
																	* 100.0);

	total = 0;

	printf("Breakdown of FD file (suitable for graphing)\n");
	tmp = sizeof(FDHeader);
	printf("%10d %6.2f%% FD Header\n", tmp,
			((float)tmp / (float)dinfop->fd_size) * 100.0);
	total += tmp;

	tmp = fdbuf->num_classes * sizeof(FDClass);
	printf("%10d %6.2f%% Classes\n", tmp,
			((float)tmp / (float)dinfop->fd_size) * 100.0);
	total += tmp;

	tmp = fdbuf->fields.fld_offset - fdbuf->interfaces.intf_offset;
	printf("%10d %6.2f%% Implemented interfaces\n", tmp,
			((float)tmp / (float)dinfop->fd_size) * 100.0);
	total += tmp;

	tmp = fdbuf->fields.fld_offset - fdbuf->clinits.clinit_offset;
	printf("%10d %6.2f%% Class init order\n", tmp,
			((float)tmp / (float)dinfop->fd_size) * 100.0);
	total += tmp;

	tmp = fdbuf->num_fields * SIZEOF_FDFIELD;
	printf("%10d %6.2f%% Fields\n", tmp,
			((float)tmp / (float)dinfop->fd_size) * 100.0);
	total += tmp;

	tmp = fdbuf->num_methods * sizeof(FDMethod);
	printf("%10d %6.2f%% Method infos\n", tmp,
			((float)tmp / (float)dinfop->fd_size) * 100.0);
	total += tmp;

	tmp = fdbuf->methods.meth_offset + (fdbuf->num_methods * sizeof(FDMethod));
	tmp = fdbuf->constants.const_offset - tmp;
	printf("%10d %6.2f%% Method bytecodes\n", tmp,
			((float)tmp / (float)dinfop->fd_size) * 100.0);
	total += tmp;

	{
		int j;
		int num_classes = fdbuf->num_classes;
		FDClass *clsp = fdbuf->classes.clsp;
		tmp = 0;
		for (j = 0; j < num_classes; j++, clsp++) {
			tmp += clsp->constant_bytes;
		}
	}
	printf("%10d %6.2f%% Constants\n", tmp,
			((float)tmp / (float)dinfop->fd_size) * 100.0);
	total += tmp;
	if (fdbuf->names.names_offset > 0) {
		tmp = dinfop->fd_size - (fdbuf->names.names_offset - (u32)fdbuf);
		printf("%10d %6.2f%% Name Data\n", tmp,
									((float)tmp / (dinfop->fd_size)) * 100.0);
		total += tmp;
	}

	printf("\n");
	printf("%10d %6.2f%% Total\n", total,
			((float)total / (float)dinfop->fd_size) * 100.0);

	printf("\n\n");
}

void
dump_header(Dump_info *dinfop)
{
	u32 tmp;

#define DUMPH(fname, t) \
	dump_val(dinfop, &(fdbuf->fname), t, #fname);
#define DUMPHO(fname, t) \
	tmp = (fdbuf->fname) - (u32)fdbuf; \
	dump_val(dinfop, &tmp, t, #fname);

	FDHeader *fdbuf = (FDHeader *)dinfop->fd_buffer;

	printf("%10c FDHeader (%d/0x%x bytes)\n", ' ', sizeof(FDHeader),
												sizeof(FDHeader));
	DUMPH(magic, DUMP_x32);
	DUMPH(major_version, DUMP_u16);
	DUMPH(minor_version, DUMP_u16);
	DUMPH(fd_size, DUMP_u32);
	DUMPH(fd_header_size, DUMP_u16);
	DUMPH(byte_order, DUMP_u8);
	DUMPH(flags, DUMP_u8);
	DUMPH(crc, DUMP_x32);
	DUMPH(base_crc, DUMP_x32);
    DUMPH(vm_version, DUMP_u32);
	DUMPH(main_class_hash, DUMP_u32);

	DUMPH(num_classes, DUMP_u16);
	DUMPH(num_fields, DUMP_u16);
	DUMPH(num_methods, DUMP_u16);
	DUMPH(num_interfaces, DUMP_u16);
	DUMPH(num_clinits, DUMP_u16);
	DUMPH(num_native_methods, DUMP_u16);

	DUMPH(num_bytes_classfiles, DUMP_u32);

	DUMPH(static_field_size, DUMP_u16);

  	DUMPH(main_class, DUMP_ClassID);

	DUMPHO(classes.cls_offset, DUMP_u32);
	DUMPHO(interfaces.intf_offset, DUMP_u32);
	DUMPHO(clinits.clinit_offset, DUMP_u32);
	DUMPHO(fields.fld_offset, DUMP_u32);
	DUMPHO(methods.meth_offset, DUMP_u32);
	DUMPHO(constants.const_offset, DUMP_u32);
	DUMPHO(native_table.natv_offset, DUMP_u32);
	DUMPHO(names.names_offset, DUMP_u32);

	printf("\n");
}

void
dump_classes(Dump_info *dinfop)
{
#define DUMPCL(fname, t) \
	dump_val(dinfop, &(fdclsp->fname), t, #fname);
#define DUMPAR(fname, t) \
	dump_val(dinfop, &(((FDArray *)fdclsp)->fname), t, #fname);

	FDHeader *fdbuf = (FDHeader *)dinfop->fd_buffer;
	FDClass *fdclsp;
	/*FD_Array *fdarrp; */
	int num_classes;
	int i;

	num_classes = fdbuf->num_classes;
	fdclsp = fdbuf->classes.clsp;
	for (i = 0; i < num_classes; i++, fdclsp++) {
		if ((fdclsp->access_flags & ATT_INTERFACE) == ATT_INTERFACE) {
			printf("%10c interface %d\n", ' ', i);
		} else if (IS_ARRAY(fdclsp)) {
			printf("%10c array %d\n", ' ', i);
		} else {
			printf("%10c class %d\n", ' ', i);
		}
		DUMPCL(name, DUMP_ClassNameID);
		DUMPCL(super_name, DUMP_ClassID);

		DUMPCL(access_flags, DUMP_x16);
		DUMPCL(flags, DUMP_x8);
		DUMPCL(num_interfaces, DUMP_u8);

		DUMPCL(num_fields, DUMP_u16);
		DUMPCL(num_methods, DUMP_u16);

		DUMPCL(num_consts, DUMP_u16);
		DUMPCL(num_str_consts, DUMP_u16);

		DUMPCL(instance_size, DUMP_u8);
		DUMPCL(depth, DUMP_u8);
		DUMPCL(num_instance_obj_fields, DUMP_u8);
		DUMPCL(num_static_obj_fields, DUMP_u8);

		DUMPCL(instance_flds_offset, DUMP_u16);
		DUMPCL(static_flds_offset, DUMP_u16);

		DUMPCL(first_field_index, DUMP_FieldID);
		DUMPCL(first_method_index, DUMP_MethodID);

		DUMPCL(first_interface_index, DUMP_i16);
		DUMPCL(constant_bytes, DUMP_u16);

		DUMPCL(hash_id, DUMP_x32);
		DUMPCL(fd_buffer_id, DUMP_u16);

		if (!IS_ARRAY(fdclsp)) {
			DUMPCL(constants_offset, DUMP_u32);
		} else {
			DUMPAR(depth, DUMP_u8);
			DUMPAR(elem_type, DUMP_ClassID);
			DUMPAR(base_type, DUMP_ClassID);
		}
		DUMPCL(super_hash, DUMP_x32);
	}

/* TODO */
#if 0
#define DUMPAR(fname, t) \
	dump_val(dinfop, &(fdarrp->fname), t, #fname);

	fdarrp = (FD_Array *)fdclsp;
	for (i = 0; i < fdbuf->num_arrays; i++, fdarrp++) {
		printf("%10c array %d\n", ' ', i + num_classes);
		DUMPAR(cls_heapID, DUMP_ClassNameID);
		if ((fdarrp->clsFlags & ATT_ARRAYISPRIM) && (fdarrp->depth == 1)) {
			DUMPAR(super, DUMP_ArrayID);
		} else {
			DUMPAR(super, DUMP_ClassID);
		}

		DUMPAR(clsFlags, DUMP_u8);
		DUMPAR(depth, DUMP_i8);
			/* Todo: correctly interpret primitive arrays */

		if (fdarrp->clsFlags & ATT_ARRAYISPRIM) {
			DUMPAR(baseType, DUMP_ArrayID);
		} else {
			DUMPAR(super, DUMP_ClassID);
		}
	}
#endif
	printf("\n");
}

/*
 * Dump the lists of interfaces implemented by other classes
 */
void
dump_interfaces(Dump_info *dinfop)
{
	FDHeader *fdbuf = FDBUF(dinfop->fd_buffer);
	int i;
	int len;
	ClassID *interfaces;

	len = fdbuf->num_interfaces;
	interfaces = fdbuf->interfaces.intfp;
	printf("%10c Implemented Interfaces (%d)\n", ' ', len);
	for (i = 0; i < len; i++, interfaces++) {
		dump_val(dinfop, interfaces, DUMP_ClassID, "");
	}
	printf("\n");
}

/*
 * Dump the list of classes that need to be initialized at startup
 */
void
dump_clinits(Dump_info *dinfop)
{
	FDHeader *fdbuf = FDBUF(dinfop->fd_buffer);
	int i;
	int len;
	ClassID *clinits;

	len = fdbuf->num_clinits;
	clinits = fdbuf->clinits.clinitp;
	printf("%10c Classes to initialize (%d)\n", ' ', len);
	for (i = 0; i < len; i++, clinits++) {
		dump_val(dinfop, clinits, DUMP_ClassID, "");
	}
	printf("\n");
}

void
dump_fields(Dump_info *dinfop)
{
	FDHeader *fdbuf = FDBUF(dinfop->fd_buffer);
	int i;
	int len;
	FDField *fldp = fdbuf->fields.fldp;

	len = fdbuf->num_fields;

#define DUMPFLD(fname, t) \
	dump_val(dinfop, &(fldp->fname), t, #fname);

	for (i = 0; i < len; i++) {
		printf("%10c field %d\n", ' ', i);
		DUMPFLD(name, DUMP_FieldNameID);
		DUMPFLD(sig, DUMP_x16); /* TODO */
		DUMPFLD(flags, DUMP_x16);
		DUMPFLD(offset, DUMP_u16);
		DUMPFLD(owner_cls, DUMP_ClassID);
		DUMPFLD(hash, DUMP_x32);
		DUMPFLD(owner_cls_hash, DUMP_x32);
		fldp = (FDField *)((u8 *)fldp + SIZEOF_FDFIELD);
	}
	printf("\n");
}

void
dump_methods(Dump_info *dinfop)
{
	FDHeader *fdbuf = FDBUF(dinfop->fd_buffer);
	int i;
	int len;
	FDMethod *methp = fdbuf->methods.methp;

	len = fdbuf->num_methods;

#define DUMPMETH(fname, t) \
	dump_val(dinfop, &(methp->fname), t, #fname);

	for (i = 0; i < len; i++, methp++) {
		printf("%10c method %d\n", ' ', i);
		DUMPMETH(meth_prop.name_id.name, DUMP_MethodNameID);
		DUMPMETH(meth_prop.name_id.sig, DUMP_MethodSigID);
		DUMPMETH(flags, DUMP_x16);

		DUMPMETH(num_exceptions, DUMP_u8);
		DUMPMETH(num_args, DUMP_u8);
		DUMPMETH(num_locals, DUMP_u8);
		DUMPMETH(max_stack, DUMP_u8);
		DUMPMETH(owner_cls, DUMP_ClassID);

		if ((methp->flags & ATT_NATIVE) == ATT_NATIVE) {
			DUMPMETH(code.native_index, DUMP_i32);
		} else {
			DUMPMETH(code.code_offset, DUMP_i32);
		}
	    DUMPMETH(name_hash, DUMP_x32);
	    DUMPMETH(sig_hash, DUMP_x32);
		DUMPMETH(owner_cls_hash, DUMP_x32);
		DUMPMETH(fd_buffer_id, DUMP_u16);
	}
	printf("\n");
}

void
dump_bytecodes(Dump_info *dinfop)
{
	FDHeader *fdbuf = FDBUF(dinfop->fd_buffer);
	int i;
	int e;
	int b;
	int len;
	FDMethod *methp = fdbuf->methods.methp;
	CodeHeader *codep;
	ExceptionEntry *excp;
	u8 *bytecodep;
	u8 *save_bytecodep;
	u32 curr_addr;
	FDClass *clsp;
	u32 *consts;
	ClassID first_cls;

	clsp = fdbuf->classes.clsp;
	consts = fdbuf->constants.constp;
	len = fdbuf->num_methods;
	first_cls = clsp->name;
	for (i = 0; i < len; i++, methp++) {
		if (methp->flags & ATT_NATIVE) {
			continue;
		}
		if (methp->owner_cls < first_cls) {
			continue;
		}
		if (methp->code.code_offset == 0) {
			continue;
		}
		codep = (CodeHeader *)((char *)methp + methp->code.code_offset);

#define DUMPCODE(fname, t) \
		dump_val(dinfop, &(codep->fname), t, #fname);

		if (dinfop->dump_names) {
			printf("%10c code for method %d, %s.%s\n", ' ', i,
				get_tree_node(dinfop->fdg->cls_tree,
									GET_CLASS(dinfop, methp->owner_cls)->name),
				get_tree_node(dinfop->fdg->fld_meth_tree, methp->meth_prop.name_id.name));
		} else {
			printf("%10c code for method %d, %hd.%hd\n", ' ', i,
				GET_CLASS(dinfop, methp->owner_cls)->name,
				methp->meth_prop.name_id.name);
		}
		DUMPCODE(code_len, DUMP_u16);

		if (methp->num_exceptions > 0) {

#define DUMPEX(fname, t) \
		dump_val(dinfop, &(excp->fname), t, #fname);

			excp = (ExceptionEntry *)(codep + 1);
			for (e = 0; e < methp->num_exceptions; e++, excp++) {
				DUMPEX(start_pc, DUMP_u16);
				DUMPEX(end_pc, DUMP_u16);
				DUMPEX(handler_pc, DUMP_u16);
				DUMPEX(catch_type, DUMP_ClassID);
			}
			bytecodep = (u8 *)excp;
		} else {
			bytecodep = (u8 *)(codep + 1);
		}
		if (codep->code_len == 0) {
			continue;
		}
		curr_addr = dinfop->base_address;
		curr_addr += ((char *)bytecodep - (char *)dinfop->fd_buffer);
		save_bytecodep = bytecodep;
		for (b = 0; b < codep->code_len; b++, curr_addr++, bytecodep++) {
			if ((b % 16) == 0) {
				printf("\n0x%08lx", curr_addr);
			}
			printf(" %02x", *bytecodep);
		}
		if (dinfop->do_disassemble) {
			printf("\n\n");
			disassemble(dinfop, save_bytecodep, codep->code_len,
				consts + GET_CLASS(dinfop, methp->owner_cls)->constants_offset);
		}
		printf("\n\n");

	}
}

int
get_opcode_len(u8 *first_opcodep, u8 *curr_opcodep)
{
	u8 opcode;
	int op_len;
	i32 low;
	i32 high;
	i32 cnt;
	u8 *switchp;

	opcode = *curr_opcodep;
	op_len = opcode_length[opcode];
	if (opcode == opc_wide) {
		op_len = (curr_opcodep[1] == opc_iinc) ? 6 : 4;
	} else if (op_len == 0) {
		switchp = first_opcodep + ROUNDUP4(curr_opcodep + 1 - first_opcodep);
		/* switch instruction */
		if (opcode == opc_tableswitch) {
			switchp += 4;
			switchp = read_u32((u32 *)&low, switchp);
			switchp = read_u32((u32 *)&high, switchp);
			switchp -= 12;
			switchp += (4 + (high - low)) * sizeof(i32);
		} else {
			/* lookupswitch */
			switchp += 4;
			switchp = read_u32((u32 *)&cnt, switchp);
			switchp -= 8;
			switchp += (2 + cnt * 2) * sizeof(i32);
		}
		op_len = (switchp - curr_opcodep);
	}
	return op_len;
}

void
disassemble(Dump_info *dinfop, u8 *bytecodep, u16 code_len, u32 *consts)
{
	int i;
	u8 *end_codep;
	u8 opcode;
	int jpc;
	u8 *start_codep;
	int opcode_len;
	int is_wide = 0;
	MethodID meth;
	FDMethod *methtab = FDBUF(dinfop->fd_buffer)->methods.methp;
	FDMethod *methp;
	u32 curr_addr;
	i16 offset;

	start_codep = bytecodep;
	end_codep = bytecodep + code_len;
	jpc = 0;

	while (bytecodep < end_codep) {
		opcode = *bytecodep;
		curr_addr = ((char *)bytecodep - (char *)dinfop->fd_buffer);
		if (dinfop->base_address != 0) {
			curr_addr += dinfop->base_address;
		}
		printf("0x%08lx ", curr_addr);
		printf("%2c%4x ", ' ', jpc);
		opcode_len = get_opcode_len(start_codep, bytecodep);
		/* print first 3 bytes of instruction, pad if len < 3 */
		for (i = 0; i < opcode_len; i++) {
			printf("%.2x ", bytecodep[i]);
		}
		for (; i < 3; i++) {
			printf("%2c ", ' ');
		}
		if (opcode == opc_wide) {
			printf("wide ");
			is_wide = 1;
		}
		printf("%-16s ", opnames[opcode]);

			/* Print out extra info, where applicable */
		switch (opcode) {

		case opc_iload:
		case opc_istore:
		case opc_lload:
		case opc_lstore:
		case opc_fload:
		case opc_fstore:
		case opc_dload:
		case opc_dstore:
		case opc_aload:
		case opc_astore:
		case opc_ret:
			if (is_wide) {
				printf("_w %d", (bytecodep[2] << 8) | bytecodep[3]);
			} else {
				printf(" %d", bytecodep[1]);
			}
			break;

		case opc_iinc:
			if (is_wide) {
				printf("_w at %d by %d", (bytecodep[2] << 8) | bytecodep[3],
							(bytecodep[4] << 8) | bytecodep[5]);
			} else {
				printf(" at %d by %d", bytecodep[1], bytecodep[2]);
			}
			break;

		case opc_ldc:
			printf(" val %ld = %#.8lx ",
				*(consts + bytecodep[1]),
				*(consts + bytecodep[1]));
			break;

		case opc_ldc_String:
			{
				u16 str_len;
				u8 *str;

				str = (u8 *)(consts + bytecodep[1]) + *(consts + bytecodep[1]);
				read_u16(&str_len, str-2);
				printf(" val %ld = \"%.*s\"",
					*(consts + bytecodep[1]), str_len, str);

				break;
			}

		case opc_invokevirtual:
		case opc_invokenonvirtual:
		case opc_invokestatic:
		case opc_invokeinterface:
			meth = (bytecodep[1] << 8) | bytecodep[2];
			methp = methtab + meth;
			if (dinfop->dump_names) {
				printf("%s.%s [%d]",
					get_tree_node(dinfop->fdg->cls_tree, methp->owner_cls),
					get_tree_node(dinfop->fdg->fld_meth_tree, methp->meth_prop.name_id.name),
					meth);
			} else {
				printf("%hd.%hd [%d]",
					GET_CLASS(dinfop, methp->owner_cls)->name,
					methp->meth_prop.name_id.name, meth);
			}
			break;
		case opc_ifeq:
		case opc_ifne:
		case opc_iflt:
		case opc_ifge:
		case opc_ifgt:
		case opc_ifle:
		case opc_if_icmpeq:
		case opc_if_icmpne:
		case opc_if_icmplt:
		case opc_if_icmpge:
		case opc_if_icmpgt:
		case opc_if_icmple:
		case opc_if_acmpeq:
		case opc_if_acmpne:
		case opc_goto:
			offset = (bytecodep[1] << 8) | bytecodep[2];
			printf("%x", jpc + offset);
			break;
		/* TODO - lots more extra info to print */
		default:
			break;
		}

		jpc += opcode_len;
		bytecodep += opcode_len;
		printf("\n");

	}

}

void
dump_constants(Dump_info *dinfop)
{
	FDHeader *fdbuf = (FDHeader *)dinfop->fd_buffer;
	FDClass *fdclsp;
	int num_classes;
	int i;
	int j;
	u32 *const_start;
	u32 *consts;

	num_classes = fdbuf->num_classes;
	fdclsp = fdbuf->classes.clsp;
	const_start = fdbuf->constants.constp;
	for (i = 0; i < num_classes; i++, fdclsp++) {
		if (fdclsp->num_consts == 0) {
			continue;
		}
		if (dinfop->dump_names) {
			printf("%10c constants for class %d %s\n", ' ', i,
							get_tree_node(dinfop->fdg->cls_tree, fdclsp->name));
		} else {
			printf("%10c constants for class %d %hd\n", ' ', i,
							fdclsp->name);
		}
		consts = (u32 *)(const_start + fdclsp->constants_offset);
		for (j = 0; j < fdclsp->num_consts; j++, consts++) {
			dump_val(dinfop, consts, DUMP_x32, "");
		}
		/* For now, don't try to dump out the string values */
#if 0
		consts = (u32 *)(const_start + fdclsp->constants_offset);
		for (j = 0; j < fdclsp->num_consts; j++, consts++) {
				/* Offset in bytes from current constant location */
			offset = (j * sizeof(u32)) + *consts;
			if ((offset > (fdclsp->num_consts * sizeof(u32))) &&
							(offset < fdclsp->constant_bytes)) {
				dump_val(dinfop, (u8 *)(consts) + *consts - 2,
														DUMP_ldc_string, "");

			}
		}
#endif
	}
}

void
dump_native_hash(Dump_info *dinfop)
{
	int i;
	int m;
	FDHeader *fdbuf = (FDHeader *)dinfop->fd_buffer;
	u32 *natvhashp;
	FDMethod *meths;

	printf("\nNative Hash Values\n");
	natvhashp = fdbuf->native_table.natvhashp;
	meths = fdbuf->methods.methp;
	m = 0;
	for (i = 0; i < fdbuf->num_native_methods; i++, natvhashp++) {
		for (; m < fdbuf->num_methods; m++) {
			if (((meths[m].flags & ATT_NATIVE) == ATT_NATIVE) &&
					(meths[m].code.native_index == i)) {
				break;
			}
		}
		if (dinfop->dump_names) {
			dump_val(dinfop, natvhashp, DUMP_x32,
					(const char*)get_tree_node(dinfop->fdg->fld_meth_tree, meths[m].meth_prop.name_id.name));
		} else {
			dump_val(dinfop, natvhashp, DUMP_x32, "");
		}
	}
	printf("\n");
}


void
dump_base_classes_hash(Dump_info *dinfop)
{
	u32 i;
	FDHeader *fdbuf = (FDHeader *)dinfop->fd_buffer;
	u32 *basehashp;

	printf("\nBase Classes Hash Values\n");
	basehashp = fdbuf->base_classes_table.base_classes_hash_table_p;
	for (i = 0; i < fdbuf->num_base_classes; i++, basehashp++)
    {
        dump_val(dinfop, basehashp, DUMP_x32, "");
	}
	printf("\n");
}



void
dump_trees(Dump_info *dinfop)
{
	i16 i;
	i16 len;

	printf("Tree nodes: %d bytes\n", (sizeof(u16) * 6) +
			((dinfop->fdg->cls_tree->num_base_nodes +
			dinfop->fdg->fld_meth_tree->num_base_nodes +
			dinfop->fdg->meth_sig_tree->num_base_nodes) * sizeof(TreeNode)));
	printf("Tree data: %d bytes\n",
		((u8 *)(((FDHeader *)dinfop->fd_buffer)->classes.clsp) +
		((FDHeader *)dinfop->fd_buffer)->fd_size + dinfop->name_size) -
			(u8 *)dinfop->fdg->buf.base_data - sizeof(FDHeader));

	printf("Class Tree\n");
	len = dinfop->fdg->cls_tree->used_nodes +
			dinfop->fdg->cls_tree->num_base_nodes;
	for (i = 0; i < len; i++) {
		printf("[%d] %s\n", i, get_tree_node(dinfop->fdg->cls_tree, i));
	}
	printf("\n");

	printf("Field & Method Name Tree\n");
	len = dinfop->fdg->fld_meth_tree->used_nodes +
			dinfop->fdg->fld_meth_tree->num_base_nodes;
	for (i = 0; i < len; i++) {
		printf("[%d] %s\n", i, get_tree_node(dinfop->fdg->fld_meth_tree, i));
	}
	printf("\n");

	printf("Method Sig Tree\n");
	len = dinfop->fdg->meth_sig_tree->used_nodes +
			dinfop->fdg->meth_sig_tree->num_base_nodes;
	for (i = 0; i < len; i++) {
		printf("[%d] %s\n", i, get_tree_node(dinfop->fdg->meth_sig_tree, i));
	}
	printf("\n\n");
}

void
dump_lists(Dump_info *dinfop)
{
	int i;
	FDHeader *fdbuf = (FDHeader *)dinfop->fd_buffer;
	int len;
	FDClass *fdclsp;
	FDField *fldp;
	FDMethod *methp;
	int num_classes;

	printf("Classes\n");
	num_classes = len = fdbuf->num_classes;
	fdclsp = fdbuf->classes.clsp;
	for (i = 0; i < len; i++, fdclsp++) {
		printf("[%d] %s\n", i, get_tree_node(dinfop->fdg->cls_tree,
												fdclsp->name));
	}
	printf("\n");

	printf("Fields\n");
	len = fdbuf->num_fields;
	fldp = fdbuf->fields.fldp;
	for (i = 0; i < len; i++) {
		printf("[%d] %s\n", i, get_tree_node(dinfop->fdg->fld_meth_tree,
												fldp->name));
		fldp = (FDField *)((u8 *)fldp + SIZEOF_FDFIELD);
	}
	printf("\n");

	printf("Methods\n");
	len = fdbuf->num_methods;
	methp = fdbuf->methods.methp;
	fdclsp = fdbuf->classes.clsp;
	for (i = 0; i < len; i++, methp++) {
		printf("[%d] %s.%s\n", i,
			get_tree_node(dinfop->fdg->cls_tree,
									(methp->owner_cls)),
			get_tree_node(dinfop->fdg->fld_meth_tree, methp->meth_prop.name_id.name));
	}
	printf("\n\n");
}

void
dump_new_fd_buffer_releasemode(FDGlobals *gp, int do_disassemble, int dump_names,
					u32 base_address, i32 name_size)
{
	Dump_info dinfo;
	Dump_info *dinfop = &dinfo;
	memset(&dinfo, 0, sizeof(dinfo));
	dinfo.fd_buffer = (u8 *)gp->fd_buffers[gp->next_buffer_id-1];
	dinfo.fd_size = gp->fd_buffers[gp->next_buffer_id-1]->fd_size;
	dinfo.do_disassemble = do_disassemble;
	dinfo.base_address = base_address;
	dinfo.dump_names = dump_names;
	dinfo.fdg = gp;
	dinfo.name_size = name_size;
    dump_stats_release(dinfop);
}
void
dump_new_fd_buffer(FDGlobals *gp, int do_disassemble, int dump_names,
					u32 base_address, i32 name_size)
{
	Dump_info dinfo;
	Dump_info *dinfop = &dinfo;

	memset(&dinfo, 0, sizeof(dinfo));
	dinfo.fd_buffer = (u8 *)gp->fd_buffers[gp->next_buffer_id-1];
	dinfo.fd_size = gp->fd_buffers[gp->next_buffer_id-1]->fd_size;
	dinfo.do_disassemble = do_disassemble;
	dinfo.base_address = base_address;
	dinfo.dump_names = dump_names;
	dinfo.fdg = gp;
	dinfo.name_size = name_size;

    dump_stats_release(dinfop);
	dump_stats(dinfop);
	dump_header(dinfop);
	dump_classes(dinfop);
	dump_interfaces(dinfop);
	dump_clinits(dinfop);
	dump_fields(dinfop);
	dump_methods(dinfop);
	dump_bytecodes(dinfop);
	dump_constants(dinfop);
	dump_native_hash(dinfop);
    dump_base_classes_hash(dinfop);
	if (dinfop->dump_names) {
		dump_trees(dinfop);
		dump_lists(dinfop);
	}
}
