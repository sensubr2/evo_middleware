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

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#include "../zlib/unzip.h"

#define DEFINE_CORE_NAMES
#define DEFINE_INCL_NAMES
#define NEED_BASIC_TYPES
#ifdef CLASS_LOADING
#define LOAD_CHECKS
#endif

#include "errs.h"
#include "load.h"
#include "fdcon.h"
#include "fddump.h"
#include "prune.h"
#include "reheat.h"

#define EPGE_VERSION_STRING_NAME "EPGENGINE_VERSION_STRING"
#define ISDIGIT(c) ((c) >= '0' && (c) <= '9')
fdcon_globals g;
int do_reheat = 0; /* reheat option added */
u32 preprune_classes;

//#define PRMSG printf
#define PRMSG if (0) printf

FDerr
init_fdcon_globals(fdcon_globals *gp)
{
	memset(gp, 0, sizeof(*gp));
	gp->verbose_level = VERBOSE_NORMAL;
	gp->enable_names = 1;
	gp->dump_names = 1;
	gp->enable_reflection = 0;
	loader_init(&gp->fdg);
	return ERR_none;
}

/*
 * CRC algorithm taken from original FD code.
 */
u32 crc32_table[256];
#define CRC32_POLY 0x04c11db7
u32 crc_inited = 0;

#define VERSION_FILE_PATH_SIZE 256
#define MAX_CHARS_IN_ONE_LINE 256
#define MAX_CHAR_IN_VMVERSION 64
static char *VMVersion_file_path = NULL;
static int basefdr = 0;
unsigned int vmversion = 0;


unsigned int getVMVersion()
{
    return vmversion;
}

void
init_crc32()
{
	int i, j;
	u32 c;
	u32 poly = CRC32_POLY;

	for (i = 0; i < 256; i++) {
		for (c = (u32)(i << 24), j = 8; j > 0; --j) {
			c = (c << 1) ^ (c & 0x80000000 ? poly : 0);
		}
		crc32_table[i] = c;
	}
	crc_inited = 1;
}

u32
fd_crc32(u8 *buf, u32 len)
{
	u8 *p = buf;
	u32 crc;
	u32 *tab = crc32_table;

	if (crc_inited == 0) {
		init_crc32();
	}
	crc = 0xffffffff;
	while (len--) {
		crc = (crc << 8) ^ tab[(crc >> 24) ^ *p++];
	}
	return ~crc;
}

int
ends_with(char *str, char *suffix)
{
	int str_len;
	int suffix_len;

	str_len = strlen(str);
	suffix_len = strlen(suffix);
	if (suffix_len > str_len) {
		return 0;
	}
	str += (str_len - suffix_len);
	if (strcmp(str, suffix) == 0) {
		return 1;
	}
	return 0;
}

void
line(char *option, char *msg)
{
	printf("  %-20s%s\n", option, msg);
}

void
usage()
{
    /* JCW (NDS) added version info to output */
	printf("FDCON version %d.%d options (FDR version %d.%d)\n\n", FDCON_MAJOR_VERSION, FDCON_MINOR_VERSION, FD_MAJOR_VERSION, FD_MINOR_VERSION);
	line("-m main_class", "Name of main Java class for application");
	line("-n fd_name", "Name of created FD file (no extension)");
	line("-cp classpath", "List of paths used to search for class files");
	line("-b base_fd", "Name of base FD file for incremental concentration");
/* JamesW FDCON 2.4 ONLY supports incremental FDR 	line("-p", "Enable pruning"); */
/* JamesW FDCON 2.4 ONLY supports incremental FDR	line("-i incl_file", "File containing classes/methods to not prune"); */
	line("-N", "Don't include name information in FD file");
	line("-le", "Save the FD file in little endian format");
	line("-be", "Save the FD file in big endian format (default)");
	line("-nf", "Do not emit static final constants");
	line("-h header_name", "Generate FD header file named header_name\n");
	line("-r", "Output ReHeat file for JDWP debugger support\n");
	line("-d", "Dump FD file description to stdout; WARNING! slow, lots of output");
	line("-c", "Disassemble methods when dumping (only valid with -d)");
	line("-a base_addr", "Starting address of FD buffer when dumping");
	line("-q", "Quiet mode");
	line("-v", "Verbose mode");
	line("-?", "Show options");
}

FDerr
read_args(int argc, char *argv[], fdcon_globals *gp)
{
	int i;
	int j;
    int fBuildBaseFdr = 0;

	for (i = 1; i < argc; i++) {
		if (argv[i][0] != '-') {
			break;
		}
		if (strcmp(argv[i], "-a") == 0) {
			if ((i+1) >= argc) {
				fprintf(stderr, "-a option requires an argument\n");
				usage();
				return ERR_bad_args;
			}
			++i;
			gp->base_address = strtoul(argv[i], 0, 16);
		} else if (strcmp(argv[i], "-b") == 0) {
			if ((i+1) >= argc) {
				fprintf(stderr, "-b option requires an argument\n");
				usage();
				return ERR_bad_args;
			}
			++i;
			gp->base_fd_file = argv[i];
		} else if (strcmp(argv[i], "-m") == 0) {
			if ((i+1) >= argc) {
				fprintf(stderr, "-m option requires an argument\n");
				usage();
				return ERR_bad_args;
			}
			++i;
			gp->main_class = argv[i];
		} else if (strcmp(argv[i], "-n") == 0) {
			if ((i+1) >= argc) {
				fprintf(stderr, "-n option requires an argument\n");
				usage();
				return ERR_bad_args;
			}
			++i;
			gp->fd_name = argv[i];
		} else if (strcmp(argv[i], "-i") == 0) {
/* JamesW FDCON 2.4 ONLY supports incremental FDR
			if ((i+1) >= argc) {
				fprintf(stderr, "-i option requires an argument\n");
				usage();
				return ERR_bad_args;
			}
			++i;
			gp->incl_file = argv[i];
*/
            ++i;
			fprintf(stderr, "Error : -i option no longer supported\n");
			usage();
			return ERR_bad_args;
		} else if (strcmp(argv[i], "-h") == 0) {
			if ((i+1) >= argc) {
				fprintf(stderr, "-h option requires an argument\n");
				usage();
				return ERR_bad_args;
			}
			++i;
			gp->header_name = argv[i];
		} else if (strcmp(argv[i], "-cp") == 0) {
			if ((i+1) >= argc) {
				fprintf(stderr, "-cp option requires an argument\n");
				usage();
				return ERR_bad_args;
			}
			++i;
			gp->cp_str = argv[i];
		} else if (strcmp(argv[i], "-p") == 0) {
/* JamesW FDCON 2.4 ONLY supports incremental FDR
			gp->prune_kind = PRUNE_FULL;
*/
			fprintf(stderr, "Error : -p option no longer supported\n");
			usage();
			return ERR_bad_args;
		} else if (strcmp(argv[i], "-be") == 0) {
			gp->byte_order = FDCON_BIG_ENDIAN;
		} else if (strcmp(argv[i], "-le") == 0) {
			gp->byte_order = FDCON_LITTLE_ENDIAN;
		} else if (strcmp(argv[i], "-nf") == 0) {
			gp->skip_finals = 1;
		} else if (strcmp(argv[i], "-N") == 0) {
			gp->enable_names = 0;
		} else if (strcmp(argv[i], "-R") == 0) {
			gp->enable_reflection = 1;
		} else if (strcmp(argv[i], "-c") == 0) {
			gp->do_disassemble = 1;
		} else if (strcmp(argv[i], "-d") == 0) {
			gp->do_dump = 1;
		} else if (strcmp(argv[i], "-r") == 0) {
			do_reheat = 1;
		} else if (strcmp(argv[i], "-q") == 0) {
			gp->verbose_level = VERBOSE_NONE;
		} else if (strcmp(argv[i], "-v") == 0) {
			gp->verbose_level = VERBOSE_INFO;
		} else if (strcmp(argv[i], "-?") == 0) {
			usage();
			return ERR_bad_args;
		} else if (strcmp(argv[i], "-buildbase") == 0) {
		if ((argv[i+1][0] == '-') || ((i+1) >= argc)) {
                fprintf(stderr, "-buildbase option requires an argument <Version file path>\n");
                return ERR_bad_args;
            }
            ++i;
            VMVersion_file_path = (char *)malloc(VERSION_FILE_PATH_SIZE);
            strcpy(VMVersion_file_path, argv[i]);
            basefdr = 1;
            fBuildBaseFdr = 1;
		} else {
			fprintf(stderr, "Unrecognized option: -%s\n", argv[i]);
			usage();
			return ERR_bad_args;
		}
	}

	/* Dipankar Dey (NDS India) for reflection support, if name information is enabled
	   then nothing to be done in fdr file */
	if((gp->enable_reflection == 1) && (gp->enable_names == 1)) {
		gp->enable_reflection = 0;
	}
	
    /* JamesW FDCON 2.4 ONLY supports incremental FDR - therefore -b must be specified! */

    if ((!fBuildBaseFdr) &&  (gp->base_fd_file == NULL))
    {
        /* -buildbase is a "hidden" option - doesn't appear in usage text. Set when creating a base
           FDR from classes.zip. In this case a missing -b is quite OK! 
           
           This option can also be used when specifying an existing .fdr file
           for use with the -d switch when no base .fdr is used. */
		fprintf(stderr, "\nError : A base FDR must be specified with -b\n");
        return ERR_bad_args;
    }

	if ((gp->prune_kind == PRUNE_FULL) && (gp->base_fd_file != 0)) {
		fprintf(stderr, 
				"Error: Pruning not supported for incremental FD files\n");
		return ERR_bad_args;
	}

	if (i == argc) {
		/* It's only OK to have to arguments if both main_class and cp */
		/* are set. Otherwise, it's an error. */
		if ((gp->main_class != 0) && (gp->cp_str != 0)) {
			return ERR_none;
		} else {
			if (gp->do_dump) {
				fprintf(stderr, "Must specify FD file to dump\n");
			} else {
				fprintf(stderr, "Must specify files to concentrate\n");
			}
			return ERR_bad_args;
		}
	} 
	gp->input_files = (char **)malloc((argc - i) * sizeof(char *));
	j = 0;
	for (; i < argc; i++) {
		gp->input_files[j++] = argv[i];
	}
	gp->num_input_files = j;
	gp->input_zip_files = (unzFile *)(malloc(gp->num_input_files * 
													sizeof(unzFile)));
	return ERR_none;
}

/*
 * Read in the exclusion file
 */

/*
 * Now that the command line arguments are read in, parse them and do
 * needed setup and consistency checks.
 */
FDerr
parse_args(fdcon_globals *gp)
{
	char *cp;
	int i;

		/* Parse the classpath */
	if (gp->cp_str != 0) {
		cp = gp->cp_str;
		while (*cp == CP_SEPARATOR) {
			++cp;
		}
		if (*cp) {
			gp->num_classpath = 1;
		}

		while (*cp) {
			if (*cp == CP_SEPARATOR) {
				if ((*(cp+1) != 0) && (*(cp+1) != CP_SEPARATOR)) {
					++gp->num_classpath;
				}
			}
			++cp;
		}
		if (gp->num_classpath == 0) {
			fprintf(stderr, "Must specify files or directories with -cp\n");
			return ERR_bad_args;
		}
		gp->classpath = (char **)malloc(gp->num_classpath * sizeof(char *));
		gp->zip_cp_files = 
					(unzFile *)malloc(gp->num_classpath * sizeof(unzFile));
		cp = gp->cp_str;
		while (*cp == CP_SEPARATOR) {
			++cp;
		}
		i = 0;
		gp->classpath[i] = cp;
		while (*cp) {
			if (*cp == CP_SEPARATOR) {
				*cp = 0;
				if ((*(cp+1) != 0) && (*(cp+1) != CP_SEPARATOR)) {
					gp->classpath[++i] = cp + 1;
				}
			}
			++cp;
		}
		for (i = 0; i < gp->num_classpath; i++) {
			if (ends_with(gp->classpath[i], ".zip") || 	
								ends_with(gp->classpath[i], ".jar")) {
				gp->zip_cp_files[i] = unzOpen(gp->classpath[i]);
				if (!gp->zip_cp_files[i]) {
					fprintf(stderr, "Error opening archive file %s\n", 
									gp->classpath[i]);
					return ERR_bad_args;
				}
			} else {
				gp->zip_cp_files[i] = 0;
			}
		}
	}

	if (FD_BIG_ENDIAN && (gp->byte_order == FDCON_LITTLE_ENDIAN)) {
		gp->must_byteswap = 1;
	}
	if (FD_LITTLE_ENDIAN && (gp->byte_order == FDCON_BIG_ENDIAN)) {
		gp->must_byteswap = 1;
	}
	
	return ERR_none;
}

/*
 * Read in the inclusion text file into an array of strings, one string
 * for each line
 */
FDerr
read_inclusion_file(fdcon_globals *gp)
{
	long int fsize;
	FILE *fp;
	char *data;
	long int num_lines;
	long int i;
	long int cp_i;
	char **lines;
	char *cp;

	fp = fopen(gp->incl_file, "rb");
	if (!fp) {
		fprintf(stderr, "Failed to open inclusion file %s\n", gp->incl_file);
		return ERR_parse_inclusion;
	}
	fseek(fp, 0, SEEK_END);
	fsize = ftell(fp);
	rewind(fp);

	data = (char *)malloc(fsize);
	if (!data) {
		return ERR_parse_inclusion;
	}
	if ((long)fread(data, 1, fsize, fp) != fsize) {
		free(data);
		fclose(fp);
		return ERR_parse_inclusion;
	}
	fclose(fp);

	num_lines = 0;
	i = 0;
	while (i < fsize) {
		if (data[i] < ' ') {
			++num_lines;
			data[i] = 0;
			i++;
			while ((i < fsize) && (data[i] < ' ')) {
				data[i++] = 0;
			}
		} else {
			i++;
		}
	}
	lines = (char **)malloc(sizeof(char *) * (num_lines+1));
	if (!lines) {
		free(data);
		return ERR_parse_inclusion;
	}

	i = 0;
	cp = data;
	cp_i = 0;
	while (i < num_lines) {
		lines[i] = cp;
		cp_i += strlen(cp);
		cp += strlen(cp);
		while ((cp_i < fsize) && (*cp == 0)) {
			++cp;
			++cp_i;
		}
		++i;
	}
	lines[i] = 0;

	/*
	for (i = 0; i < num_lines; i++) {
		printf("[%ld] %s\n", i, lines[i]);
	}
	*/
	gp->user_incl_list = lines;
	return ERR_none;
}

/* An array of text strings is passed to this routine.  The text strings are
 * treated as read-only data, so copies of each line are made before
 * modifying them.
 * Leading whitespace and blank lines are skipped.  Lines can be commented
 * with a leading '#' character.
 * Lines starting with '+' add either a class or a method
 * Lines starting with '@' add just a class, but not any of its methods
 */
FDerr
parse_inclusion_list(fdcon_globals *gp, char *list[])
{
	char *cp;
	int len;
	int i;
	char *name;
	int li;
	InclEntry *tail;
	InclEntry *entry;
	char kind;
#ifdef LOAD_CHECKS
	FDerr err;
#endif

	tail = gp->incl_tail;

	li = 0;
	while (list[li] != 0) {
		cp = (char *)malloc(strlen(list[li]) + 1);
		if (!cp) {
			return ERR_parse_inclusion;
		}
		strcpy(cp, list[li]);
		len = strlen(cp);
		i = 0;
		PRMSG("parsing line: %s\n", list[li]);
				/* skip leading whitespace */
		while ((i < len) && isspace(*cp)) {
			++i;
			++cp;
		}
				/* skip blank lines */
		if (i == len) {
			PRMSG("skipping empty line %d\n", li);
			++li;
			continue;
		}
				/* skip commented lines */
		if (*cp == '#') {
			PRMSG("skipping commented line %s\n", list[li]);
			++li;
			continue;
		} else if (*cp == '+') {
			PRMSG("got addition line\n");
			kind = *cp;
		} else if (*cp == '@') {
			kind = *cp;
		} else {
			fprintf(stderr, "Invalid line in inclusion file:\n%s\n", list[li]);
			return ERR_parse_inclusion;
		}
		++cp;
		++i;
		name = cp;
		PRMSG("name = %s, i = %d, cp = %s\n", name, i, cp);
		while ((i < len) && ((*cp != '.') && (*cp != ','))) {
			++i;
			++cp;
		}
		if (i == len) {
			/* We have a class name by itself */
			PRMSG("Only a class name %s ", name);
			entry = (InclEntry *)malloc(sizeof(InclEntry));
			if (kind == '@') {
				PRMSG("Adding class\n");
				entry->type = INCL_ADD_CLS;
			} else {
				PRMSG("Adding whole class\n");
				entry->type = INCL_ADD_WHOLE_CLS;
			}
			entry->class_id = find_tree_str(gp->fdg.cls_tree, (u8*)name);
			if (entry->class_id == INVALID_ID_U16) {
				fprintf(stderr, "Warning: Inclusion class %s was never loaded"
					", ignoring inclusion line\n", name);
				free(entry);
			} else {
				entry->id_name = INVALID_ID_U16;
				entry->id_sig = INVALID_ID_U16;
				entry->next = 0;
				tail->next = entry;
				tail = entry;
			}
		} else if (*cp == '.') {
			PRMSG("Class + method %s, ", name);
			*cp = 0;
			entry = (InclEntry *)malloc(sizeof(InclEntry));
			entry->type = INCL_ADD_METH;
			entry->class_id = find_tree_str(gp->fdg.cls_tree, (u8*)name);
			++cp;
			++i;
			name = cp;
			while ((i < len) && (*cp != '(')) {
				++i;
				++cp;
			}
			if (*cp == '(') {
#ifdef LOAD_CHECKS
				err = check_method_desc((u8*)cp, 0);
				if (err != ERR_none) {
					fprintf(stderr, "Invalid line in inclusion file:\n%s\n", 
																	list[li]);
					return ERR_parse_inclusion;
				}
#endif
				*cp = 0;
				PRMSG("meth name = %s, ", name);
				entry->id_name = find_tree_str(gp->fdg.fld_meth_tree, (u8*)name);
				*cp = '(';
				PRMSG("meth sig = %s\n", cp);
				entry->id_sig = find_tree_str(gp->fdg.meth_sig_tree, (u8*)cp);
			} else if (i == len) {
				PRMSG("only meth name = %s\n", name);
#ifdef LOAD_CHECKS
				err = check_method_name((u8*)name, 0);
				if (err != ERR_none) {
					fprintf(stderr, "Invalid line in inclusion file:\n%s\n", 
																	list[li]);
					return ERR_parse_inclusion;
				}
#endif
				entry->id_name = find_tree_str(gp->fdg.fld_meth_tree, (u8*)name);
				entry->id_sig = INVALID_ID_U16;
			} else {
				fprintf(stderr, "Invalid line %s\n", list[li]);
				return ERR_parse_inclusion;
			}
			entry->next = 0;
			tail->next = entry;
			tail = entry;
		} else if (*cp == ',') {
			PRMSG("Class + field %s\n", name);
		}
		++li;
	}
	gp->incl_tail = tail;

	return ERR_none;
}

/*
 * Attempt to open a FD file with the name supplied by fname.
 * A buffer containing the FD file is dynamically allocated (must be
 * freed later), and the magic number is checked to make sure it at least
 * somewhat looks like a FD file
 */
FDHeader *
open_fd_file(fdcon_globals *gp, char *fname)
{
	FILE *fp;
	FILE *fpn;
	long int fsize;
	u8 *data;
	FDHeader *fdbuf;

	gp->name_size = 0;
	fp = fopen(fname, "rb");
	if (!fp) {
		return 0;
	}
	
	fseek(fp, 0, SEEK_END);
	fsize = ftell(fp);

	fname[strlen(fname)-1] = 'n';
	fpn = fopen(fname, "rb");
	if (fpn) {
		fseek(fpn, 0, SEEK_END);
		gp->name_size = ftell(fpn);
	}

	data = (u8 *)malloc(fsize+gp->name_size);
	if (!data) {
		fclose(fp);
		if (fpn) {
			fclose(fpn);
		}
		return 0;
	}
	rewind(fp);
	if (fpn) {
		rewind(fpn);
	}
	if ((long)fread(data, 1, fsize, fp) != fsize) {
		free(data);
		fclose(fp);
		return 0;
	}
	fclose(fp);
	fdbuf = (FDHeader *)data;
	if ((fdbuf->names.names_offset == 0) && (gp->name_size > 0)) {
		if ((long)fread(data+fsize, 1, gp->name_size, fpn) != gp->name_size) {
			free(data);
			fclose(fpn);
			return 0;
		}
	}
    if(basefdr == 0)
    {
        /* Building application fdr. The base FDR version used for the compilation is updated. */
        vmversion = fdbuf->vm_version;
    }

	if ((fdbuf->magic != FD_MAGIC) &&
								(fdbuf->magic != FD_MAGIC_SWAP)) {
		free(data);
		return 0;
	}

	if ((fdbuf->names.names_offset == 0) && (gp->name_size > 0)) {
		fdbuf->names.names_offset = fsize;
	}

	if ((fdbuf->byte_order == HEADER_BIG_ENDIAN) && (FD_LITTLE_ENDIAN)) {
		if (gp->name_size > 0) {
			swap_u32(&fdbuf->names.names_offset);
		}
		byteswap_fd_buffer(fdbuf, TO_MY_ENDIANNESS);
	} else if ((fdbuf->byte_order == HEADER_LITTLE_ENDIAN) && (FD_BIG_ENDIAN)) {
		if (gp->name_size > 0) {
			swap_u32(&fdbuf->names.names_offset);
		}
		byteswap_fd_buffer(fdbuf, TO_MY_ENDIANNESS);
	}

	return fdbuf;
}

FDerr
add_core_classes(NameTree *cls_tree, NameTree *fld_meth_tree, 
					NameTree *meth_sig_tree)
{
	int i;
	int len;
	u16 classId;

	len = sizeof(core_classes) / sizeof(core_classes[0]);
	for (i = 0; i < len; i++) {
		classId = add_tree_node(cls_tree, (u8*)core_classes[i]);
		if(do_reheat)
		{
			u32 clsHash = ClassID2NameHash((u16)(classId+1));
			AddClassNameToReHeat(clsHash, core_classes[i]);
		}
	}

	len = sizeof(core_method_names) / sizeof(core_method_names[0]);
	for (i = 0; i < len; i++) {
		add_tree_node(fld_meth_tree, (u8*)core_method_names[i]);
	}

	len = sizeof(core_method_sigs) / sizeof(core_method_sigs[0]);
	for (i = 0; i < len; i++) {
		add_tree_node(meth_sig_tree, (u8*)core_method_sigs[i]);
	}

	return ERR_none;
}

FDerr
add_input_files(fdcon_globals *gp)
{
	int i;
	int len;
	unzFile z;
	char fname[1024];

	len = gp->num_input_files;
	for (i = 0; i < len; i++) {
		if (ends_with(gp->input_files[i], ".zip") || 
								(ends_with(gp->input_files[i], ".jar"))) {
			z = gp->input_zip_files[i] = unzOpen(gp->input_files[i]);
			if (!z) {
				goto zip_err;
			}
			if (unzGoToFirstFile(z) != UNZ_OK) {
				goto zip_err;
			}
			while (1) {
				unzGetCurrentFileInfo(z, 0, fname, sizeof(fname), 0, 0, 0, 0);
				if (ends_with(fname, ".class")) {
					*strrchr(fname, '.') = 0;
					add_class_name(&(gp->fdg), (u8*)fname);
				}
				if (unzGoToNextFile(z) == UNZ_END_OF_LIST_OF_FILE) {
					break;
				}
			}
		} else {
			fprintf(stderr, "Only zip and jar files supported as arguments\n");
			return ERR_bad_args;
		}
	}

	return ERR_none;

zip_err:
	fprintf(stderr, "Error reading zip file %s\n", gp->input_files[i]);
	return ERR_zip;
}

FDerr
register_base_fd(fdcon_globals *gp)
{
	FDHeader *fdbuf;
	char rheFileName[256];

	fdbuf = open_fd_file(gp, gp->base_fd_file);
	if (!fdbuf) {
		fprintf(stderr, "Failed to open base FD file %s\n", gp->base_fd_file);
		return ERR_open_base_fd;
	}
	/* need to initialize name trees with name data in FD file */
	if ((fdbuf->names.names_offset == 0) && (gp->dump_names != 0)) {
		fprintf(stderr, "Base FD must contain name info!\n");
		return ERR_open_base_fd;
	}
	convert_fdbuf_to_pointers(fdbuf, fdbuf);
	init_base_classes(&gp->fdg, fdbuf, 0);
	if(do_reheat)
	{
		strcpy(rheFileName, gp->base_fd_file);
		strcpy(&rheFileName[strlen(rheFileName)-3], "rhe");
		ReadReheatFile(rheFileName);
	}

	return ERR_none;
}

/*
 * Search in input files first, then through files/dirs in the classpath
 */
u8 *
find_class_file(fdcon_globals *gp, u8 *cname, u32 *size, u8 **fname)
{
	int i;
	unzFile z;
	FILE *f;
	char *zfname = 0;
	char *dfname = 0;
	unz_file_info finfo;
	u8 *raw_class = 0;
	int bytes_read;
	char szCurrentFileName[256+1] = {0};
	int err = 0;	

	zfname = (char *)malloc(strlen((const char*)cname) + strlen(".class") + 1);
	sprintf(zfname, "%s.class", cname);

	for (i = 0; i < gp->num_input_files; i++) {
		z = gp->input_zip_files[i];
		err = unzGoToNextFile(z);
		if(err == UNZ_OK)
		{
			unzGetCurrentFileInfo(z, &finfo, szCurrentFileName, sizeof(szCurrentFileName), 0, 0, 0, 0);
			err = unzStringFileNameCompare(szCurrentFileName, zfname, 0);
		}
		
		if(err != UNZ_OK)
		{
			if (gp->verbose_level >= VERBOSE_INFO) {
				printf("find_class_file going back to default search for class[%s] \n",zfname);
			}
			err = unzLocateFile(z, zfname, 0);
			if(err == UNZ_OK) {
				unzGetCurrentFileInfo(z, &finfo, 0, 0, 0, 0, 0, 0);
			}
		}
		
		
		if (err == UNZ_OK) {
			if (unzOpenCurrentFile(z) == UNZ_OK) {
				raw_class = (u8 *)malloc(finfo.uncompressed_size);
				bytes_read = unzReadCurrentFile(z, raw_class, 
												finfo.uncompressed_size);
				unzCloseCurrentFile(z);
				if (bytes_read == (long)finfo.uncompressed_size) {
					*fname = (u8*)gp->input_files[i];
					*size = bytes_read;
					free(zfname);
					return raw_class;
				} else {
					free(raw_class);
				}
			}
		}
	}
	for (i = 0; i < gp->num_classpath; i++) {
		z = gp->zip_cp_files[i];
		if (!z) {
			dfname = (char *)malloc(strlen((const char*)gp->classpath[i]) + strlen((const char*)cname) +
							strlen(".class") + 2);
			
			sprintf(dfname, "%s/%s.class", gp->classpath[i], cname);
			f = fopen(dfname, "rb");
			if (!f) {
				free(dfname);
				continue;
			}
			fseek(f, 0, SEEK_END);
			bytes_read = ftell(f);
			raw_class = (u8 *)malloc(bytes_read);
			rewind(f);
			fread(raw_class, 1, bytes_read, f);
			fclose(f);
			free(dfname);
			*fname = (u8*)gp->classpath[i];
			*size = bytes_read;
			return raw_class;
		} else {
			if (unzLocateFile(z, zfname, 0) == UNZ_OK) {
				unzGetCurrentFileInfo(z, &finfo, 0, 0, 0, 0, 0, 0);
				if (unzOpenCurrentFile(z) == UNZ_OK) {
					raw_class = (u8 *)malloc(finfo.uncompressed_size);
					bytes_read = unzReadCurrentFile(z, raw_class, 
													finfo.uncompressed_size);
					unzCloseCurrentFile(z);
					if (bytes_read == (long)finfo.uncompressed_size) {
						*fname = (u8*)gp->classpath[i];
						*size = bytes_read;
						free(zfname);
						return raw_class;
					} else {
						free(raw_class);
					}
				}
			}
		}
	}
	return raw_class;
}

/* JamesW added : print vaguely useful error messages as opposed to just a code! */
void printLoadErrorMessage (FDerr err)
{
    char *errorStr = "Unknown error";
    switch (err)
    {
        case ERR_load_abstract_native_code:
            /* 1000 */
            errorStr = "Abstract native method";
            break;
	    case ERR_load_class_flags: 
            /* 1001 */
            errorStr = "Class has invalid modifier flags";
            break;
	    case ERR_load_field_flags: 
            /* 1002 */
            errorStr = "Field has invalid modifier flags";
            break;
	    case ERR_load_method_flags: 
            /* 1003 */
            errorStr = "Method has invalid modifier flags";
            break;
	    case ERR_load_class_name: 
            /* 1004 */
            errorStr = "Invalid class name";
            break;
	    case ERR_load_method_name: 
            /* 1005 */
            errorStr = "Invalid method name";
            break;
	    case ERR_load_field_name: 
            /* 1006 */
            errorStr = "Invalid field name";
            break;
	    case ERR_load_constant_pool_count: 
            /* 1007 */
            errorStr = "Invalid constant pool count";
            break;
	    case ERR_load_ct_utf8: 
            /* 1008 */
            errorStr = "Invalid UTF8 string";
            break;
	    case ERR_load_super_object: 
            /* 1009 */
            errorStr = "Invalid super object";
            break;
	    case ERR_load_super_array: 
            /* 1010 */
            errorStr = "Invalid super object";
            break;
	    case ERR_load_magic: 
            /* 1011 */
            errorStr = "Class has invalid magic number";
            break;
	    case ERR_load_major_version: 
            /* 1012 */
            errorStr = "Class has invalid major version number";
            break;
	    case ERR_load_minor_version: 
            /* 1013 */
            errorStr = "Class has invalid minor version number";
            break;
	    case ERR_load_invalid_ct_tag: 
            /* 1014 */
            errorStr = "Invalid constant type (floating point types are not supported)";
            break;
	    case ERR_load_extra_info: 
            /* 1015 */
            errorStr = "Invalid extra information in class";
            break;
	    case ERR_load_interface:
            /* 1016 */
            errorStr = "Class has interface flag";
            break;
	    case ERR_load_method_desc: 
            /* 1017 */
            errorStr = "Invalid method signature";
            break;
	    case ERR_load_method_duplicate: 
            /* 1018 */
            errorStr = "Duplicate method name";
            break;
	    case ERR_load_field_name_duplicate: 
            /* 1019 */
            errorStr = "Duplicate field name";
            break;
	    case ERR_load_method_code_length: 
            /* 1020 */
            errorStr = "Invalid method code length";
            break;
	    case ERR_load_field_desc: 
            /* 1021 */
            errorStr = "Invalid field description";
            break;
	    case ERR_load_dfa_wrong_ct_tag: 
            /* 1022 */
            errorStr = "load_dfa_wrong_ct_tag";
            break;
	    case ERR_load_dfa_invalid_ct_index: 
            /* 1023 */
            errorStr = "load_dfa_invalid_ct_index";
            break;
	    case ERR_load_duplicate_attribute: 
            /* 1024 */
            errorStr = "Duplicate attribute";
            break;
	    case ERR_load_field_constant_a: 
            /* 1025 */
            errorStr = "load_field_constant_a";
            break;
	    case ERR_load_method_code:
            /* 1026 */
            errorStr = "Error loading method code";
            break;
	    case ERR_load_file_size: 
            /* 1027 */
            errorStr = "Invalid file size";
            break;
    }
    fprintf (stderr, errorStr);
    fprintf (stderr, "\n");
}

FDerr
load_classes(fdcon_globals *gp)
{
	u16 i;
	u8 *cls_name;
	PreconClass *clsp;
	u8 *cls_data;
	u32 cls_size;
	u8 *cls_fname;
	u16 num_base;
	FDerr err;

	gp->fdg.curr_load_info->load_state = LOAD_IN_PRECON;
	i = gp->fdg.curr_load_info->first_cls_id; 
	num_base = gp->fdg.cls_tree->num_base_nodes;
	for (; i < (num_base + gp->fdg.cls_tree->used_nodes); i++) {
		cls_name = get_tree_node(gp->fdg.cls_tree, i);
		if (cls_name[0] == SIG_ARRAY) {
			clsp = preconcentrate_array(&gp->fdg, i, cls_name);
		} else {
			cls_data = find_class_file(gp, cls_name, &cls_size, &cls_fname);
			if (!cls_data) {
				fprintf(stderr, "Failed to load class %s\n", cls_name);
				return ERR_cload_fail;
			}
			clsp = preconcentrate_class(&gp->fdg, i, cls_data, cls_size, 
										cls_name, &err);
            if (err != ERR_none)
            {
                printLoadErrorMessage (err);
            }
			free(cls_data);
		}
			/* Get class name again, since the shared buffer may have been */
			/* reallocated due to concentration, invalidiating the old ptr */
		cls_name = get_tree_node(gp->fdg.cls_tree, i);
		if (!clsp) {
			fprintf(stderr, "Failed to precon class %s, %d\n", cls_name, err);
			if (err == ERR_none) {
				err = ERR_cload_fail;
			}
			return err;
		}
		if (add_class_to_list(&gp->fdg, clsp) != 0) {
			fprintf(stderr, "Ran out of memory loading class %s\n",
														cls_name);
			return ERR_cload_fail;
		}
		if ((gp->verbose_level >= VERBOSE_INFO) && (cls_name[0] != SIG_ARRAY)) {
			printf("(Loaded %s from %s, %ld bytes)\n", cls_name, cls_fname,
							cls_size);
		}
	}
	if (gp->verbose_level >= VERBOSE_INFO) {
		printf("Loaded %3ld classes\n", gp->fdg.curr_load_info->total_classes);
		printf("       %3ld fields\n", gp->fdg.curr_load_info->total_fields);
		printf("       %3ld methods\n", gp->fdg.curr_load_info->total_methods);
		printf("       %3ld interfaces\n", 
									gp->fdg.curr_load_info->total_interfaces);
		printf("       %3ld bytecodes\n", 
									gp->fdg.curr_load_info->total_bytecode);
		printf("       %3ld constants\n", 
									gp->fdg.curr_load_info->total_constants);
		printf("Predict FD file will be %ld bytes\n",
			gp->fdg.curr_load_info->total_classes * sizeof(FDClass) +
			gp->fdg.curr_load_info->total_fields * SIZEOF_FDFIELD +
			gp->fdg.curr_load_info->total_methods * sizeof(FDMethod) +
			gp->fdg.curr_load_info->total_interfaces * sizeof(ClassID) +
			gp->fdg.curr_load_info->total_bytecode +
			gp->fdg.curr_load_info->total_constants +
			sizeof(FDHeader));
	}

	return ERR_none;
}

int
write_i16(fdcon_globals *gp, u16 *data, FILE *fp)
{
	i16 tmp;
	int wrote;

	if (gp->must_byteswap) {
		((u8 *)(&tmp))[1] = ((u8 *)data)[0];
		((u8 *)(&tmp))[0] = ((u8 *)data)[1];
		wrote = fwrite(&tmp, sizeof(i16), 1, fp);
	} else {
		wrote = fwrite(data, sizeof(i16), 1, fp);
	}
	if (wrote != 1) {
		return -1;
	}
	return 0;
}

int
write_u32(fdcon_globals *gp, u32 *data, FILE *fp)
{
	u32 tmp;
	int wrote;

	if (gp->must_byteswap) {
		((u8 *)(&tmp))[3] = ((u8 *)data)[0];
		((u8 *)(&tmp))[2] = ((u8 *)data)[1];
		((u8 *)(&tmp))[1] = ((u8 *)data)[2];
		((u8 *)(&tmp))[0] = ((u8 *)data)[3];
		wrote = fwrite(&tmp, sizeof(u32), 1, fp);
	} else {
		wrote = fwrite(data, sizeof(u32), 1, fp);
	}
	if (wrote != 1) {
		return -1;
	}
	return 0;
}

int 
write_tree_nodes(fdcon_globals *gp, TreeNode *nodes, int num_nodes, FILE *fp)
{
    int i;
    int ret;
    for (i=0; i < num_nodes; i++)
    {
        ret = write_i16(gp, &nodes[i].left, fp);
        if (ret == 0)
        {
            write_i16(gp, &nodes[i].right, fp);
            if (ret == 0)
            {
                write_u32(gp, &nodes[i].offset, fp);
                if (ret == 0)
                {
                    ret = write_u32(gp, &nodes[i].hash, fp);
                }
            }
        }
    }
    return ret;
}

int
dump_full_names(fdcon_globals *g, FILE *fp)
{
	int wrote;
	NameTree *tmp_tree;

	wrote = write_i16(g, &g->fdg.cls_tree->used_nodes, fp);
	if (wrote) {
		return -1;
	}
	wrote = write_i16(g, &g->fdg.cls_tree->top_node, fp);
	if (wrote) {
		return -1;
	}
	wrote = write_i16(g, &g->fdg.fld_meth_tree->used_nodes, fp);
	if (wrote) {
		return -1;
	}
	wrote = write_i16(g, &g->fdg.fld_meth_tree->top_node, fp);
	if (wrote) {
		return -1;
	}
	wrote = write_i16(g, &g->fdg.meth_sig_tree->used_nodes, fp);
	if (wrote) {
		return -1;
	}
	wrote = write_i16(g, &g->fdg.meth_sig_tree->top_node, fp);
	if (wrote) {
		return -1;
	}

	tmp_tree = g->fdg.cls_tree;
	wrote = write_tree_nodes(g, tmp_tree->nodes, tmp_tree->used_nodes, fp);
	if (wrote) {
		return -1;
	}
	tmp_tree = g->fdg.fld_meth_tree;
	wrote = write_tree_nodes(g, tmp_tree->nodes, tmp_tree->used_nodes, fp);
	if (wrote) {
		return -1;
	}
	tmp_tree = g->fdg.meth_sig_tree;
	wrote = write_tree_nodes(g, tmp_tree->nodes, tmp_tree->used_nodes, fp);
	if (wrote) {
		return -1;
	}
	wrote = fwrite(tmp_tree->buf->data, sizeof(u8), tmp_tree->buf->used, fp);
	if ((u32)wrote != tmp_tree->buf->used) {
		return -1;
	}
	return 0;
}

int
dump_names_to_file(fdcon_globals *g) 
{
	char *fname;
	char *fdname;
	FILE *fp;

	fdname = (char *)(g->fd_name ? g->fd_name : "classes");
	fname = (char *)malloc(strlen(fdname) + strlen(".fdn") + 1);

	sprintf(fname, "%s.fdn", fdname);
	fp = fopen(fname, "wb");
	if (!fp) {
		fprintf(stderr, "Failed to open output FD names file %s\n", fname);
		free(fname);
		return -1;
	}
	free(fname);

	if (dump_full_names(g, fp) != 0) {
		return -1;
	}
	fclose(fp);
	return 0;
}

void
save_rh_file(fdcon_globals *g)
{
	char *fdname;
	char *fname;
	FILE *fp;
	fdname = (char *)(g->fd_name ? g->fd_name : "classes");
	fname = (char *)malloc(strlen(fdname) + strlen(".rhe") + 1);
	sprintf(fname, "%s.rhe", fdname);
	fp = fopen(fname, "wb");
	if (!fp) {
		fprintf(stderr, "Failed to open output reheat file %s\n", fname);
		free(fname);
		return;
	}
	free(fname);
	if(do_reheat) WriteReHeatFile(fp);
	fclose(fp);
	return;
}
void
save_fd_file(fdcon_globals *g)
{
	char *fdname;
	char *fname;
	FILE *fp;
	size_t wrote;
	u32 fd_size;
	FDHeader *fdbuf;

	fdname = (char *)(g->fd_name ? g->fd_name : "classes");
	fname = (char *)malloc(strlen(fdname) + strlen(".fdr") + 1);

	sprintf(fname, "%s.fdr", fdname);
	fp = fopen(fname, "wb");
	if (!fp) {
		fprintf(stderr, "Failed to open output FD file %s\n", fname);
		free(fname);
		return;
	}
	free(fname);
	if (!g->fdg.fd_buffers) {
		fprintf(stderr, "No FD buffer available to dump!\n");
		return;
	}
	
	fdbuf = g->fdg.fd_buffers[g->fdg.curr_load_info->fd_buffer_id];
	convert_fdbuf_to_offsets(fdbuf, fdbuf);

	fd_size = fdbuf->fd_size;
	if (g->enable_names) {
		fdbuf->flags |= HEADER_NAME_TREES;
		fdbuf->fd_size += sizeof(i16) * 6;
		fdbuf->fd_size += 
			sizeof(TreeNode) * (g->fdg.cls_tree->used_nodes +
						g->fdg.fld_meth_tree->used_nodes +
						g->fdg.meth_sig_tree->used_nodes);
		fdbuf->fd_size += g->fdg.cls_tree->buf->used;
		fdbuf->names.names_offset = fd_size;
	} else {
		fdbuf->names.names_offset = 0;
	}
	if (g->byte_order == FDCON_BIG_ENDIAN) {
		fdbuf->byte_order = HEADER_BIG_ENDIAN;
	} else if (g->byte_order == FDCON_LITTLE_ENDIAN) {
		fdbuf->byte_order = HEADER_LITTLE_ENDIAN;
	}
	if (g->fdg.fd_buffers[0] != fdbuf) {
		fdbuf->base_crc = g->fdg.fd_buffers[0]->crc;
	} else {
		fdbuf->base_crc = 0;
	}
	fdbuf->crc = fd_crc32(((u8 *)fdbuf) + (8 * sizeof(u32)), 
							fd_size - (8 * sizeof(u32)));

	if (g->must_byteswap) {
		byteswap_fd_buffer(fdbuf, TO_OTHER_ENDIANNESS);
	}

	wrote = fwrite(fdbuf, fd_size, 1, fp);
	if (wrote != 1) {
		fprintf(stderr, "Failed to write entire FD buffer!\n");
		return;
	}
	if (g->enable_names) {
		/* Need to dump either full name info or incremental name info */
		if (dump_full_names(g, fp) != 0) {
			fprintf(stderr, "Failed to write name information!\n");
		}
	} else {
		/* Dump names into separate .fdn file */
		if (dump_names_to_file(g) != 0) {
			fprintf(stderr, "Failed to write name information to separate "
							"file!\n");
		}
	}

	fclose(fp);
}

void
save_fd_header_file(fdcon_globals *g)
{
	char *fdname;
	char *fname;
	long int fd_size;
	FILE *fp;
	FILE *outp;
	int c1, c2, c3, c4;
	int p;
	int cols;
	u32 val;

	fdname = (char *)(g->fd_name ? g->fd_name : "classes");
	fname = (char *)malloc(strlen(fdname) + strlen(".fdr") + 1);

	sprintf(fname, "%s.fdr", fdname);
	fp = fopen(fname, "rb");
	if (!fp) {
		fprintf(stderr, "Failed to open FD file %s\n", fname);
		free(fname);
		return;
	}
	if (fseek(fp, 0, SEEK_END)) {
		fprintf(stderr, "Failed fseek on FD file %s\n", fname);
		free(fname);
		return;
	}
	fd_size = ftell(fp);
	rewind(fp);
	free(fname);

	outp = fopen(g->header_name, "w");
	if (!outp) {
		fprintf(stderr, "Could not open header file %s for writing\n",
					g->header_name);
		return;
	}
	
	fprintf(outp, "const u32 fd_rom_data[] = {\n");

	p = 0;
	cols = 3;
	while ((c1 = getc(fp)) != EOF) {
		val = 0;
		c2 = getc(fp);
		if (c2 == EOF) {
			c2 = 0;
			c3 = 0;
			c4 = 0;
		} else {
			c3 = getc(fp);
			if (c3 == EOF) {
				c3 = 0;
				c4 = 0;
			} else {
				c4 = getc(fp);
				if (c4 == EOF) {
					c4 = 0;
				}
			}
		}
        /* Note - this only works when building on a little endian machine - will require more logic
           if building on a big endian machine. */
        if (g->byte_order == FDCON_LITTLE_ENDIAN)
        {
            fprintf(outp, "%s0x%08x", (p % cols) ? ", " : ",\n"+2*!p, c4<<24|c3<<16|c2<<8|c1);
        }
        else
        {
            fprintf(outp, "%s0x%08x", (p % cols) ? ", " : ",\n"+2*!p, c1<<24|c2<<16|c3<<8|c4);
        }

		++p;
	}

	fprintf(outp, "\n};\n\n");
	fprintf(outp, "unsigned long int rom_data_size = %d;\n", p*4);
	fclose(fp);
	fclose(outp);
}

//#define DEBUG_NAMETREES
#ifdef DEBUG_NAMETREES
static void printtree(const TreeNode*tree,i16 node, const char*names,
                      const char*pre, const char*preL,const char*preC,const char*preR){
    /* ascii-art picture of tree.  "left" node at top, "right" node at bottom */
    int len;
    char*newpre=NULL;
    if(tree[node].left>=0||tree[node].right>=0){
        len=strlen(pre);
        newpre=malloc(len+4); /* prefix of up to 3 characters, plus final \0 */
        if(!newpre){
            printf("%s%s**OUT OF MEMORY**\n",pre,preC);
            return;
        }
        strcpy(newpre,pre);
    }
    if(tree[node].left>=0){
        strcpy(newpre+len,preL);
        printtree(tree,tree[node].left, names, newpre, "   ",
                                                       " ,-",
                                                       " | ");
        printf("%s%s"                                  " |"   "\n",pre,preL);
    }
    printf("%s%s"                                      "[%d] %s\n",pre,preC,
           node,names+tree[node].offset);
    if(tree[node].right>=0){
        printf("%s%s"                                  " |"   "\n",pre,preR);
        strcpy(newpre+len,preR);
        printtree(tree,tree[node].right,names, newpre, " | ",
                                                       " `-",
                                                       "   ");
    }                          /* tree looks like this: ^^^ */
    if(newpre) free(newpre);
}
#endif //DEBUG_NAMETREES

static void edit_classname(const FDHeader*fdbuf, u32 hash,const char*name, i16 node,i16 base){
    /* called from tree_to_list to fix up the name field in FDClass (and corresponding owner_cls
       in other structures */
    FDField *fldp =fdbuf->fields.fldp;
    FDClass *clsp =fdbuf->classes.clsp;
	FDMethod*methp=fdbuf->methods.methp;
    u16 i;

#if 0 //not currently used
    for(i=0; i<fdbuf->num_classes; ++i,++clsp){
        //printf(" hash[%d/%d]=%08x hash=%08x\n",i,fdbuf->num_classes,clsp->hash_id,hash);
        if(clsp->hash_id==hash){
            //printf(" edit clsp[%d]->name from %d to %d+%d=%d\n",i,clsp->name,node,base,node+base);
            /* no longer need to do this, now base_nodes is being synthesised?
            clsp->name=node+base; */
            break;
        }
    }
#endif
    for(i=0; i<fdbuf->num_methods; ++i,++methp){
        if(methp->owner_cls_hash==hash){
            //printf(" edit methp[%d]->owner_cls from %d to %d+%d=%d\n",i,methp->owner_cls,node,base,node+base);
            methp->owner_cls=node+base;
        }
    }

    for(i=0; i<fdbuf->num_fields; ++i,++fldp){
        if(fldp->owner_cls_hash==hash){
            //printf(" edit fldp[%d]->name from %d to %d+%d=%d\n",i,fldp->name,node,base,node+base);
            fldp->owner_cls=node+base;
            break;
        }
    }
}

static void edit_fieldname(const FDHeader*fdbuf, u32 hash,const char*name, i16 node,i16 base){
    /* called from tree_to_list to fix up the name field in FDField and FDMethod */
    FDField *fldp =fdbuf->fields.fldp;
	FDMethod*methp=fdbuf->methods.methp;
    u16 i;

    for(i=0; i<fdbuf->num_fields; ++i,++fldp){
        u32 fullhash=fldp->owner_cls_hash; //hash for fields includes classname
        const char*ptr;
        for(ptr=name;*ptr;++ptr) fullhash=fullhash*131 + *ptr;
        if(fldp->hash==fullhash){
            //printf(" edit fldp[%d]->name from %d to %d+%d=%d\n",i,fldp->name,node,base,node+base);
            fldp->name=node+base;
            break;
        }
    }

	for(i=0; i<fdbuf->num_methods; ++i,++methp){
        if(methp->name_hash==hash){
            //printf(" edit methp[%d]->name from %d to %d+%d=%d\n",i,methp->name,node,base,node+base);
			methp->meth_prop.name_id.name = node+base;
        }
    }
}

static void walktree(const FDHeader*fdbuf,const char*names,
                     const TreeNode*tree,i16 treesize,i16 base,
                     void (*fn)(const FDHeader*fdbuf,
                                u32 hash,const char*name,
                                i16 node,i16 base))
{
    /* walk through the tree, calling given function on each node.  As nodes
       are stored sequentially, this need not be recursive. */
    i16 i;
    for(i=0;i<treesize;++i){
        //printf("walktree: %d %08x \"%s\" %d\n",i,tree[i].hash,names+tree[i].offset,i);
        fn(fdbuf, tree[i].hash,names+tree[i].offset, i,base);
    }
}

static TreeNode*maketree(u16 nodes){
    /* create a new tree of the given size, with dummy nodes */
    TreeNode*t=(TreeNode*)malloc(sizeof(TreeNode)*nodes);
    int i;
    
    for(i=0;i<nodes;++i){
        t[i].left=t[i].right=INVALID_ID_U16;
        t[i].offset=0xffffffff;
        t[i].hash=0;
    }

    return t;
}

static void tree_to_list(const FDHeader *fdbuf,const fdcon_globals*gp){
    /* Name lists in fdr file contain indices from original tree, even though
       the incremental fdr file's name tree only contains names it needs.
       Therefore we reconstruct as much data as possible, based on the hash
       values. */
    FDClass *clsp =fdbuf->classes.clsp;
    FDField *fldp =fdbuf->fields.fldp;
	FDMethod*methp=fdbuf->methods.methp;
    u16 base;

    /* Initialise everything to an invalid value, before rebuilding as much
       as possible */

/*  Doesn't seem to work properly.  By not doing this, some non-found entries
    may get the wrong value.  But I've not managed to produce such wrong
    behaviour, so we can probably get away with commenting this out for now.

    u16 i;
    for(i=0; i<fdbuf->num_classes; ++i,++clsp)  clsp ->name=-1;
    for(i=0; i<fdbuf->num_fields;  ++i,++fldp)  fldp ->name=-1;
    for(i=0; i<fdbuf->num_methods; ++i,++methp) methp->name=methp->owner_cls=-1;
*/
    base=0;
    if(gp->fdg.cls_tree->base_nodes){
        walktree(fdbuf,
                 (const char*)gp->fdg.cls_tree->buf->base_data,
                 gp->fdg.cls_tree->base_nodes,
                 gp->fdg.cls_tree->num_base_nodes,0,
                 edit_classname);
        base=gp->fdg.cls_tree->num_base_nodes;
    }
    if(gp->fdg.cls_tree->nodes){
        walktree(fdbuf,
                 (const char*)gp->fdg.cls_tree->buf->data,
                 gp->fdg.cls_tree->nodes,
                 gp->fdg.cls_tree->max_nodes,base,
                 edit_classname);
    }
    base=0;
    if(gp->fdg.fld_meth_tree->base_nodes){
        walktree(fdbuf,
                 (const char*)gp->fdg.fld_meth_tree->buf->base_data,
                 gp->fdg.fld_meth_tree->base_nodes,
                 gp->fdg.fld_meth_tree->num_base_nodes,0,
                 edit_fieldname);
        base=gp->fdg.fld_meth_tree->num_base_nodes;
    }
    if(gp->fdg.fld_meth_tree->nodes){
        walktree(fdbuf,
                 (const char*)gp->fdg.fld_meth_tree->buf->data,
                 gp->fdg.fld_meth_tree->nodes,
                 gp->fdg.fld_meth_tree->max_nodes,base,
                 edit_fieldname);
    }
}

#ifdef DEBUG_NAMETREES
static void show_nametree(const char*name,const NameTree*nt){
    printf("%s=",name);
    if(nt){
        printf("{\n");
        printf("  max_nodes     =%d\n",    nt->max_nodes);
        printf("  used_nodes    =%d\n",    nt->used_nodes);
        printf("  top_node      =%d\n",    nt->top_node);
        printf("  top_base_node =%d\n",    nt->top_base_node);
        printf("  num_base_nodes=%d\n",    nt->num_base_nodes);
        printf("  nodes         =0x%08x\n",nt->nodes);
        printf("  base_nodes    =0x%08x\n",nt->base_nodes);
        printf("  buf           =");
        if(nt->buf){
            printf("{\n");
            printf("    size          =%d\n",  nt->buf->size);
            printf("    used          =%d\n",  nt->buf->used);
            printf("    data          =%08x\n",nt->buf->data);
            printf("    base_data     =%08x\n",nt->buf->base_data);
            printf("  }\n");
        }else{
            printf("NULL\n");
        }
        printf("}\n");
    }else{
        printf("NULL\n");
    }
}

static void show_nametrees(const fdcon_globals *gp){
    if(gp->fdg.cls_tree!=&gp->fdg.the_cls_tree)
        show_nametree("cls_tree",gp->fdg.cls_tree);
    else printf("cls_tree=&the_cls_tree\n");
    if(gp->fdg.fld_meth_tree!=&gp->fdg.the_fld_meth_tree)
        show_nametree("fld_meth_tree",gp->fdg.fld_meth_tree);
    else printf("fld_meth_tree=&the_fld_meth_tree\n");
    if(gp->fdg.meth_sig_tree!=&gp->fdg.the_meth_sig_tree)
        show_nametree("meth_sig_tree",gp->fdg.meth_sig_tree);
    else printf("meth_sig_tree=&the_meth_sig_tree\n");
    show_nametree("the_cls_tree",&gp->fdg.the_cls_tree);
    show_nametree("the_fld_meth_tree",&gp->fdg.the_fld_meth_tree);
    show_nametree("the_meth_sig_tree",&gp->fdg.the_meth_sig_tree);
}
#endif //DEBUG_NAMETREES

static u16 lowest(const FDHeader*fdbuf,const NameTree*nt){
    /* Name tree is numbered from 0, but list is numbered to follow on from
       the base nametree.  So to find the lowest number available for use,
       look through both, comparing hash values, until a match is found.  The
       difference should be the value we need.  (If no hash matches, then just
       return 0, and hope for the best.) */
    i16 i,j;
    for(i=0;i<nt->num_base_nodes;++i){
        const char*name=(const char*)(nt->buf->base_data + nt->base_nodes[i].offset);

        for(j=0; j<fdbuf->num_fields; ++j){
            FDField*fldp=fdbuf->fields.fldp+j;
            /* can't use hash value from the node, as we need to include classname */
            u32 hash=fldp->owner_cls_hash;
            const char*ptr;
            for(ptr=name; *ptr; ++ptr) hash=hash*131 + *ptr;
            if(fldp->hash==hash){
                return fldp->name-i;
            }
        }
    }
    return 0;
}

static void fixtree(NameTree*nt,u16 n){
    if(!nt->nodes&&nt->base_nodes){
        /* If we've only got base_nodes, then move them
           to nodes, and create n new base-nodes. */
#ifdef DEBUG_NAMETREES
        //printtree(nt->base_nodes,nt->top_base_node,nt->buf->base_data,"","","","");
#endif
        nt->nodes=nt->base_nodes;
        nt->max_nodes=nt->used_nodes=nt->num_base_nodes;
        nt->top_node=nt->top_base_node;
        if(!nt->buf->data) nt->buf->data=nt->buf->base_data;
        nt->base_nodes=maketree(n);
        nt->top_base_node=0;
        nt->num_base_nodes=n;
    }
}


FDerr
dump_input_file(fdcon_globals *gp)
{
	FDHeader *fdbuf;

	fdbuf = open_fd_file(gp, gp->input_files[0]);
	if (!fdbuf) {
		fprintf(stderr, "Failed to open FD file %s\n", gp->input_files[0]);
		return ERR_open_base_fd;
	}

	convert_fdbuf_to_pointers(fdbuf, fdbuf);

	if (gp->base_fd_file != 0) {
		if (register_base_fd(gp) != ERR_none) {
			fprintf(stderr, "Error loading base FreezeDry file\n");
			return ERR_open_base_fd;
		}
		if (add_fdbuf_to_list(&gp->fdg, fdbuf) != ERR_none) {
			return ERR_open_base_fd;
		}
		if (add_classes_to_list(&gp->fdg, fdbuf) != ERR_none) {
			return ERR_open_base_fd;
		}
		/* Need to add names to heap */
		if (fdbuf->names.namesp != 0) {
			if (load_incremental_names(&gp->fdg, fdbuf) != ERR_none) {
				return ERR_open_base_fd;
			}
		}
	} else {
		if (init_base_classes(&gp->fdg, fdbuf, 0) != ERR_none) {
			fprintf(stderr, "Error loading FD file!\n");
			return ERR_open_base_fd;
		}
	}

#ifdef DEBUG_NAMETREES
    //show_nametrees(gp);
#endif

    if(fdbuf->names.names_offset && !gp->base_fd_file){
        fixtree(gp->fdg.cls_tree,     (u16)fdbuf->num_base_classes);
        fixtree(gp->fdg.fld_meth_tree,lowest(fdbuf,gp->fdg.fld_meth_tree));
    }else if(!fdbuf->names.names_offset && gp->base_fd_file){
        tree_to_list(fdbuf,gp);
    }

	dump_new_fd_buffer(&gp->fdg, gp->do_disassemble, gp->dump_names, 
						gp->base_address, gp->name_size);

	return ERR_none;
}

void
mark_included_entry(FDHeader *fdbuf, InclEntry *incl,
					int *used_classes, int *used_fields, 
					int *used_methods, ClassID *class_stack)
{
}

void
push_class(fdcon_globals *gp, IDStack **method_stack, int *used_methods,
			ClassID **class_stack, int *used_classes, ClassID cls);
/* 
 * Add a previously unused class to the class stack.  If the class
 * has a static initializer, do a find_and_mark on that method
 */

/* take a class and a method name/sig and first find the method in
 * the class, put that method on the stack and mark as used, if not
 * used already.  then, go through subclasses of supplied class and
 * mark any other methods with the same name/sig.
 */
void
find_and_mark(fdcon_globals *gp, IDStack **method_stack, int *used_methods, 
				ClassID **class_stack, int *used_classes, 
				ClassID cls, u16 name, i16 sig, u16 index)
{
	PreconClass *clsp;
	PreconMethod *methp;
	u16 len;
	u16 global_mi;
	u16 *kids;

	clsp = (PreconClass *)gp->fdg.classes[cls];
	methp = PRECON_METHODS(clsp);
	len = clsp->num_methods;
	
	if (name == INVALID_ID_U16) {
		/* index was supplied */
		methp += index;
		name = methp->name;
		sig = methp->type;
	} else {
		for (index = 0; index < len; index++, methp++) {
			if ((methp->name == (u16)name) && (methp->type == (u16)sig)) {
				break;
			}
		}
	}

	if (index == len) {
		/* Didn't find the method - return */
		return;
	}

	/* At this point, both index and name/sig should be set */
	global_mi = index + clsp->first_method_index;
	if (used_methods[global_mi] == 0) {
		PRMSG("Keeping method %s.%s%s\n", 
				get_tree_node(gp->fdg.cls_tree, cls),
				get_tree_node(gp->fdg.fld_meth_tree, name),
				get_tree_node(gp->fdg.meth_sig_tree, sig));
		used_methods[global_mi] = 1;
		(*method_stack)->class_id = cls;
		(*method_stack)->id_index = index;
		(*method_stack)++;
		if (used_classes[cls] == 0) {
			push_class(gp, method_stack, used_methods,
					class_stack, used_classes, cls);
		}
	}
	PRMSG("kids of cls %d/%s is %p\n", cls,
				get_tree_node(gp->fdg.cls_tree, cls), gp->kids_ptrs[cls]);
	PRMSG("methp->name = %s methp->flags = %x, final = %d\n", 
			get_tree_node(gp->fdg.fld_meth_tree, methp->name),
			methp->flags, (methp->flags & ATT_FINAL));

	if ((name != METHNAME_INIT) && (gp->kids_ptrs[cls] != 0) &&
								((methp->flags & ATT_FINAL) != ATT_FINAL)) {
		kids = gp->kids_ptrs[cls];
		while (*kids) {
			PRMSG("Recursing on kid %s of class %s\n",
					get_tree_node(gp->fdg.cls_tree, *kids),
					get_tree_node(gp->fdg.cls_tree, cls));
			find_and_mark(gp, method_stack, used_methods, 
							class_stack, used_classes, (ClassID)*kids,
							name, sig, 0);
			++kids;
		}
	}
}

void
push_class(fdcon_globals *gp, IDStack **method_stack, int *used_methods,
			ClassID **class_stack, int *used_classes, ClassID cls)
{
	PreconClass *clsp;

	*(*class_stack) = cls;
	(*class_stack)++;
	used_classes[cls] = 1;

	PRMSG("push_class for %d %s\n", cls, get_tree_node(gp->fdg.cls_tree, cls));
	clsp = (PreconClass *)gp->fdg.classes[cls];
	if (((clsp->flags & CLS_FLAG_ARRAY) != CLS_FLAG_ARRAY) &&
						(clsp->clinit_index != INVALID_INDEX)) {
		PRMSG("saving clinit for class %d %s\n", cls,
			get_tree_node(gp->fdg.cls_tree, cls));
		find_and_mark(gp, method_stack, used_methods,
						class_stack, used_classes,
						cls, 
						INVALID_ID_U16, INVALID_ID_U16,
						clsp->clinit_index);
	}
}

/*
 * Create brand new name trees that only contain values for the classes
 * and methods that are not being pruned.  Also, update the global classes
 * list, removing all classes which are being pruned.
 */
FDerr
reset_name_trees(fdcon_globals *gp, int *used_classes, int *used_methods,
					int *used_fields)
{
	u8 *buffer;
	ClassID *class_map;
	MethodID *fld_meth_map;
	NameID *meth_sig_map;
	i16 old_num_classes;
	u16 old_num_fld_meth;
	u16 old_num_meth_sig;
	u16 new_num_classes;
	u16 new_num_methods;
	u16 new_num_fields;
	i32 new_num_constants;
	i16 i;
	i16 len;
	ClassID new_cls_id;
	FDLoadInfo *info;
	PreconClass *pc;

	buffer = (u8 *)malloc(gp->fdg.buf.size);
	if (!buffer) {
		return ERR_prune_reset_trees;
	}
	gp->buf.data = buffer;
	gp->buf.size = gp->fdg.buf.size;
	gp->buf.used = 0;
	gp->cls_tree = &(gp->the_cls_tree);
	gp->fld_meth_tree = &(gp->the_fld_meth_tree);
	gp->meth_sig_tree = &(gp->the_meth_sig_tree);

	old_num_classes = gp->fdg.cls_tree->used_nodes;
	old_num_fld_meth = gp->fdg.fld_meth_tree->used_nodes;
	old_num_meth_sig = gp->fdg.meth_sig_tree->used_nodes;

	if (init_tree(gp->cls_tree, &gp->buf, 
							(i16)gp->fdg.curr_load_info->total_classes)) {
		return ERR_prune_reset_trees;
	}
	if (init_tree(gp->fld_meth_tree, &gp->buf,
							(u16)(gp->fdg.curr_load_info->total_methods +
									gp->fdg.curr_load_info->total_fields))) {
		return ERR_prune_reset_trees;
	}
	if (init_tree(gp->meth_sig_tree, &gp->buf,
							(u16)gp->fdg.curr_load_info->total_methods)) {
		return ERR_prune_reset_trees;
	}

	class_map = (ClassID *)malloc(sizeof(ClassID) * old_num_classes);
	fld_meth_map = (MethodID *)malloc(sizeof(MethodID) * old_num_fld_meth);
	meth_sig_map = (NameID *)malloc(sizeof(NameID) * old_num_meth_sig);
	memset(class_map, INVALID_ID_U16, sizeof(ClassID) * old_num_classes);
	memset(fld_meth_map, INVALID_ID_U16, sizeof(MethodID) * old_num_fld_meth);
	memset(meth_sig_map, INVALID_ID_U16, sizeof(NameID) * old_num_meth_sig);
	info = gp->fdg.curr_load_info;
	new_num_classes = 0;
	new_num_methods = 0;
	new_num_fields = 0;
	new_num_constants = 0;
	info->total_interfaces = 0;
	info->total_clinits = 0;
	info->total_bytecode = 0;
	info->total_constants = 0;
	info->total_native_methods = 0;
	info->total_fields = 0;

		/* For the first FD buffer, need to make sure the trees are */
		/* prepopulated */
	if (info->first_cls_id == 0) {
		if (add_core_classes(gp->cls_tree, gp->fld_meth_tree, 
											gp->meth_sig_tree) != ERR_none) {
			return ERR_prune_reset_trees;
		}
	}

	len = info->first_cls_id + (short)info->total_classes;
	for (i = info->first_cls_id; i < len; i++) {
		pc = (PreconClass *)gp->fdg.classes[i];
		if (used_classes[i-info->first_cls_id] != 0) {
			new_cls_id = add_tree_node(gp->cls_tree, 
								get_tree_node(gp->fdg.cls_tree, pc->name));
		
			if(do_reheat)
			{
				unsigned int clsHash = ClassID2NameHash((u16)(new_cls_id+1));
				AddClassNameToReHeat(clsHash, (char*)get_tree_node(gp->fdg.cls_tree, pc->name));
			}
			
			new_cls_id += info->first_cls_id;
			gp->fdg.classes[new_cls_id] = (FDClass *)pc;
			++new_num_classes;
			class_map[i-info->first_cls_id] = new_cls_id;
		} else {
			/* Class is not used */
			free(pc);
		}
	}
	for (i = 0; i < (short)info->total_classes; i++) {
		PRMSG("class_map[%d] = %d\n", i, class_map[i]);
	}
	info->total_classes = new_num_classes;
	len = (short)new_num_classes;

		/* Convert all tree ids to their new IDs */
	for (i = info->first_cls_id; i < len; i++) {
		u16 di;
		pc = (PreconClass *)gp->fdg.classes[i];
		pc->name = class_map[pc->name];
		PRMSG("pruning class %s\n", get_tree_node(gp->cls_tree, pc->name));
		if (pc->super_name != INVALID_ID_U16) {
			pc->super_name = class_map[pc->super_name];
		}
		if ((pc->flags & CLS_FLAG_ARRAY) == CLS_FLAG_ARRAY) {
			PreconArray *pa = (PreconArray *)pc;
			pa->elem_type = class_map[pa->elem_type];
			pa->base_type = class_map[pa->base_type];
		} else if (pc->clinit_index != INVALID_INDEX) {
			info->total_clinits++;
		}
		info->total_interfaces += pc->num_interfaces;
		if (pc->num_interfaces > 0) {
			NameID *intfs = PRECON_INTERFACES(pc);
			for (di = 0; di < pc->num_interfaces; di++, intfs++) {
				*intfs = class_map[*intfs];
			}
		}

			/* TODO: prune fields */
		if ((pc->num_fields < INVALID_ID_U16) && (pc->num_fields != 0)) {
			PreconField *flds = PRECON_FIELDS(pc);
			for (di = 0; di < pc->num_fields; di++, flds++) {
				flds->name = add_tree_node(gp->fld_meth_tree,
							get_tree_node(gp->fdg.fld_meth_tree, flds->name));
				if ((flds->flags & ATT_IS_OBJ) == ATT_IS_OBJ) {
					flds->sig = class_map[flds->sig];
				}
			}
			pc->first_field_index = new_num_fields;
			new_num_fields += pc->num_fields;
		}

		if ((pc->num_methods < INVALID_ID_U16) && (pc->num_methods != 0)) {
			PreconMethod *meths = PRECON_METHODS(pc);
			PreconMethod *new_meths = meths;
			u16 new_cls_methods = 0;
			PRMSG("looking at %d methods\n", pc->num_methods);
			for (di = 0; di < pc->num_methods; di++, meths++) {
				if (used_methods[di+pc->first_method_index] != 0) {
					*new_meths = *meths;
					new_meths->name = add_tree_node(gp->fld_meth_tree,
						get_tree_node(gp->fdg.fld_meth_tree, new_meths->name));
					new_meths->type = add_tree_node(gp->meth_sig_tree,
						get_tree_node(gp->fdg.meth_sig_tree, new_meths->type));

					PRMSG("keeping method %s.%s.%s\n",
						get_tree_node(gp->cls_tree, pc->name),
						get_tree_node(gp->fld_meth_tree, new_meths->name),
						get_tree_node(gp->meth_sig_tree, new_meths->type));

					if ((new_meths->flags & ATT_NATIVE) == ATT_NATIVE) {
						info->total_native_methods++;
					}
					if (new_meths->exceptions_offset != INVALID_OFFSET) {
						new_meths->exceptions_offset += 
								(u32)((u8 *)meths - (u8 *)new_meths);
					}
					
					if (new_meths->name == METHNAME_CLINIT) {
						pc->clinit_index = new_cls_methods;
					}

					if (new_meths->code_len != 0) {
						new_meths->code_offset += 
								(u32)((u8 *)meths - (u8 *)new_meths);
						new_meths->refs_offset += 
								(u32)((u8 *)meths - (u8 *)new_meths);
						new_meths->smaps_offset += 
								(u32)((u8 *)meths - (u8 *)new_meths);
					}

					if (new_meths->num_exceptions > 0) {
						ExceptionEntry *exceps = PRECON_METH_EXCEPS(new_meths);
						u16 ei;
						for (ei = 0; ei < new_meths->num_exceptions; ei++,	
																exceps++) {
							if (exceps->catch_type != INVALID_ID_U16) {
								exceps->catch_type = 
												class_map[exceps->catch_type];
							}
						}
						info->total_bytecode += 
								new_meths->code_offset - 
								new_meths->exceptions_offset;
					}

					if (new_meths->ref_count > 0) {
						CPRef *refs = PRECON_METH_REFS(new_meths);
						u16 ri;
						ClassID new_cls;
						for (ri = 0; ri < new_meths->ref_count; ri++, refs++) {

							new_cls = class_map[REF_CLS(refs)];
							CLR_REF_CLASS(refs);
							SET_REF_CLASS(refs, new_cls);
							if ((REF_KIND(refs) == REF_METHOD) ||
									(REF_KIND(refs) == REF_FIELD)) {
								refs->ref_val.name = add_tree_node(
									gp->fld_meth_tree, 
									get_tree_node(gp->fdg.fld_meth_tree, 
														refs->ref_val.name));
								if (REF_KIND(refs) == REF_FIELD) {
									if (refs->ref_sig >= 0) {
										/* not a primitive type */
										refs->ref_sig = 
											class_map[refs->ref_sig];
									}
								}
							}
							if (REF_KIND(refs) == REF_METHOD) {
								refs->ref_sig = add_tree_node(
									gp->meth_sig_tree, 
									get_tree_node(gp->fdg.meth_sig_tree, 
														refs->ref_sig));
							}
						}
					}
					if (new_meths->code_len > 0) {
						info->total_bytecode +=
							ROUNDUP2((new_meths->code_len + 
										sizeof(CodeHeader)));
					}
					++new_meths;
					++new_cls_methods;
				} else {
					/* unused method */
					PRMSG("skipping unused method %s.%s.%s\n",
						get_tree_node(gp->cls_tree, pc->name),
						get_tree_node(gp->fdg.fld_meth_tree, meths->name),
						get_tree_node(gp->fdg.meth_sig_tree, meths->type));
					meths->name = INVALID_ID_U16;
				}
			}
			pc->first_method_index = new_num_methods;
			new_num_methods += new_cls_methods;
			pc->num_methods = new_cls_methods;
		}

		if (pc->num_consts > 0) {
			info->total_constants += pc->bytes_used - pc->constants_offset;
			new_num_constants += pc->num_consts;
		}
	}
	info->total_methods = new_num_methods;
	info->total_fields = new_num_fields;
	info->total_num_constants = new_num_constants;
	/* TODO: actually free old trees */
	gp->fdg.buf = gp->buf;
	gp->fdg.the_cls_tree = gp->the_cls_tree;
	gp->fdg.the_fld_meth_tree = gp->the_fld_meth_tree;
	gp->fdg.the_meth_sig_tree = gp->the_meth_sig_tree;

	return ERR_none;
}

/*
 * - mark all classes and methods that we want to keep around
 * - determine set of classes being used
 * - remove all unreferenced methods from classes
 * - determine new class ID's based on what classes are removed
 * - update all references to use new class IDs
 * - create new name trees (?)
 */
int
prune_classes(fdcon_globals *gp)
{
	InclEntry *incl;
	int *used_classes;
	int *used_methods;
	int *used_fields;
	ClassID *class_stack;
	ClassID *class_base;
	IDStack *method_stack;
	IDStack *field_stack;
	IDStack *method_base;
	u16 mi;
	u16 i;
	FDLoadInfo *info;
	PreconClass *clsp;
	PreconMethod *methp;
	CPRef *meth_refs;
	int have_work = 1;

	create_subclass_tree(gp);

	incl = gp->incl_head;
	info = gp->fdg.curr_load_info;

	used_classes = (int *)malloc(sizeof(int) * info->total_classes);
	used_methods = (int *)malloc(sizeof(int) * info->total_methods);
	used_fields = (int *)malloc(sizeof(int) * info->total_fields);
	class_stack = (ClassID *)malloc(sizeof(int) * info->total_classes);
	method_stack = (IDStack *)malloc(sizeof(IDStack) * info->total_methods);
	field_stack = (IDStack *)malloc(sizeof(IDStack) * info->total_fields);
	memset(used_classes,  0, sizeof(int) * info->total_classes);
	memset(class_stack,  0, sizeof(int) * info->total_classes);
	memset(used_methods,  0, sizeof(int) * info->total_methods);
	memset(method_stack, 0, sizeof(IDStack) * info->total_methods);
	memset(used_fields,  0, sizeof(int) * info->total_fields);
	memset(field_stack, 0, sizeof(IDStack) * info->total_fields);
	method_base = method_stack;
	class_base = class_stack;

	while (incl) {
		switch (incl->type) {
			case INCL_ADD_METH:
				if (incl->id_name == INVALID_ID_U16) {
				} else if (incl->id_sig == INVALID_ID_U16) {
				} else {
					/* We have all three fields */
					
					find_and_mark(gp, &method_stack, used_methods,
									&class_stack, used_classes,
									incl->class_id, incl->id_name,
									incl->id_sig, 0);
				}
				break;
			case INCL_ADD_CLS:
				PRMSG("Keeping class %d\n", incl->class_id);
				if (used_classes[incl->class_id] == 0) {
					used_classes[incl->class_id] = 2;
				PRMSG("pushing class %d %s\n", incl->class_id, get_tree_node(gp->fdg.cls_tree, incl->class_id));
					*class_stack++ = (ClassID)incl->class_id;
					clsp = (PreconClass *)gp->fdg.classes[incl->class_id];
					if (((clsp->flags & CLS_FLAG_ARRAY) != CLS_FLAG_ARRAY) &&
								(clsp->clinit_index != INVALID_INDEX)) {
					PRMSG("saving clinit for class %d %s\n", incl->class_id,
						get_tree_node(gp->fdg.cls_tree, incl->class_id));
						find_and_mark(gp, &method_stack, used_methods,
										&class_stack, used_classes,
										incl->class_id, 
										INVALID_ID_U16, INVALID_ID_U16,
										clsp->clinit_index);
					}
				}
				break;
			case INCL_ADD_WHOLE_CLS:
				PRMSG("Keeping whole class %d\n", incl->class_id);
				if (used_classes[incl->class_id] == 0) {
					used_classes[incl->class_id] = 2;
				PRMSG("pushing class %d %s\n", incl->class_id, get_tree_node(gp->fdg.cls_tree, incl->class_id));
					*class_stack++ = (ClassID)incl->class_id;
					clsp = (PreconClass *)gp->fdg.classes[incl->class_id];
					for (mi = 0; mi < clsp->num_methods; mi++) {
						find_and_mark(gp, &method_stack, used_methods,
										&class_stack, used_classes,
										incl->class_id, 
										INVALID_ID_U16, INVALID_ID_U16,
										mi);
					}
				}
				break;
		}
		incl = incl->next;
	}

	while (have_work) {
		have_work = 0;
	/* Go through method stack, examining methods on the stack and pushing */
	/* on new ones as necessary. */
	while (method_stack > method_base) {
		have_work = 1;
		--method_stack;
		clsp = (PreconClass *)gp->fdg.classes[method_stack->class_id];
			
		if (used_classes[method_stack->class_id] == 0) {
			push_class(gp, &method_stack, used_methods,
					&class_stack, used_classes, method_stack->class_id);
		}

		methp = PRECON_METHODS(clsp);
		methp += method_stack->id_index;
		PRMSG("looking at refs of method %s.%s%s\n",
						get_tree_node(gp->fdg.cls_tree, clsp->name),
						get_tree_node(gp->fdg.fld_meth_tree, methp->name),
						get_tree_node(gp->fdg.meth_sig_tree, methp->type));
		meth_refs = PRECON_METH_REFS(methp);
		for (mi = 0; mi < methp->ref_count; mi++, meth_refs++) {
			if (REF_KIND(meth_refs) == REF_METHOD) {
				find_and_mark(gp, &method_stack, used_methods, 
								&class_stack, used_classes,
								REF_CLS(meth_refs), meth_refs->ref_val.name,
								meth_refs->ref_sig, 0);
			} else if (REF_KIND(meth_refs) == REF_FIELD) {
				if (meth_refs->ref_sig >= 0) {
					if (used_classes[meth_refs->ref_sig] == 0) {
						push_class(gp, &method_stack, used_methods,
							&class_stack, used_classes, meth_refs->ref_sig);
					}
				}
			}
		}

	}

	/* Now go through the class stack, making sure that even classes */
	/* not directly referred to by methods are also included */
	while (class_stack > class_base) {
		have_work = 1;
		--class_stack;
		clsp = (PreconClass *)gp->fdg.classes[*class_stack];
		PRMSG("popped class %d %s\n", *class_stack, get_tree_node(gp->fdg.cls_tree, *class_stack));
		if (IS_ARRAY(clsp)) {
			if (used_classes[((PreconArray *)clsp)->elem_type] == 0) {
				push_class(gp, &method_stack, used_methods,
						&class_stack, used_classes, 
						((PreconArray *)clsp)->elem_type);
			}
			continue;
		}
		if (( (clsp->super_name < INVALID_ID_U16) && (clsp->super_name != 0) ) &&
									(used_classes[clsp->super_name] == 0)) {
			push_class(gp, &method_stack, used_methods,
					&class_stack, used_classes, clsp->super_name);
		}
		if (clsp->num_interfaces > 0) {
			NameID *intfs;
			intfs = PRECON_INTERFACES(clsp);
			for (i = 0; i < clsp->num_interfaces; i++, intfs++) {
				if (used_classes[*intfs] == 0) {
					push_class(gp, &method_stack, used_methods,
							&class_stack, used_classes, *intfs);
				}
			}
		}
		if ((clsp->num_fields < INVALID_ID_U16) && (clsp->num_fields != 0)) {
			PreconField *flds;

			flds = PRECON_FIELDS(clsp);
			for (i = 0; i < clsp->num_fields; i++, flds++) {
				if (IS_OBJECT(flds->flags) && (used_classes[flds->sig] == 0)) {
					push_class(gp, &method_stack, used_methods,
							&class_stack, used_classes, flds->sig);
				}
			}
		}

		if ((clsp->num_methods < INVALID_ID_U16) && (clsp->num_methods != 0)) {
			PreconMethod *meths;
			CPRef *refs;
			ExceptionEntry *exceps;

			meths = PRECON_METHODS(clsp);
			for (i = 0; i < clsp->num_methods; i++, meths++) {
				if (used_methods[i+clsp->first_method_index] == 0) {
					continue;
				}

				refs = ((meths->ref_count != 0) && (meths->ref_count < INVALID_ID_U16)) ? PRECON_METH_REFS(meths) : 0;
				for (mi = 0; mi < meths->ref_count; mi++, refs++) {
					if (REF_KIND(refs) <= REF_METHOD) {
						if (used_classes[REF_CLS(refs)] == 0) {
							push_class(gp, &method_stack, used_methods,
									&class_stack, used_classes, 
									REF_CLS(refs));
						}
					}
				}
					/* This may be unnecessary - the bytecode will bring */
					/* in any methods that actually create exceptions */
				exceps = (meths->num_exceptions > 0) ?
									PRECON_METH_EXCEPS(meths) : 0;
				for (mi = 0; mi < meths->num_exceptions; mi++, exceps++) {
					if (exceps->catch_type != INVALID_ID_U16) {
						if (used_classes[exceps->catch_type] == 0) {
							push_class(gp, &method_stack, used_methods,
									&class_stack, used_classes, 
									exceps->catch_type);
						}
					}
				}
			}
		}
	}
	}
	/* TODO: mark as unused any classes that aren't base classes, yet */
	/* don't have any methods marked */
	for (i = 0; i < info->total_classes; i++) {
		if (used_classes[i] > 0) {
			PRMSG("Keeping class %d %s\n", i, get_tree_node(gp->fdg.cls_tree, i));
		} else {
			PRMSG("Pruning class %d %s\n", i, get_tree_node(gp->fdg.cls_tree, i));
		}
	}
	reset_name_trees(gp, used_classes, used_methods, used_fields);

	return 0;
}



int skipNumerals(char *str)
{
	int i = 0;
	for(i = 0; str[i] != '\0'; i++)
	{
		if(! ISDIGIT(str[i]))
		{
			break;
		}
	}
	return i;
}
/*For a version string of the format Major.Mid.Min.Minimum or Major.Mid.Min*/
unsigned int getVersionNumber_old(char *versionString)
{
	unsigned int ret = 0;
	int index = 0;
	unsigned int major_ver, mid_ver,min_ver, minimum_ver = 0;
	char *tempStr = versionString;

	if((index = skipNumerals(tempStr)) != 0)
	{
		tempStr = tempStr + index;
		if( tempStr[0] == '.' && ((index = skipNumerals(tempStr + 1))) != 0)
		{
			tempStr = tempStr + index + 1;
			if(tempStr[0] == '.' && ((index = skipNumerals(tempStr + 1))) != 0)
			{
				tempStr = tempStr + index + 1;
				if(tempStr[0] == '\0') /*No minimum version*/
				{
					sscanf(versionString, "%u.%u.%u", &major_ver, &mid_ver, &min_ver);
/*					ret = (major_ver << 24) | (mid_ver << 16 )| (min_ver << 8) | 0; */
					ret = (0 << 24) | (min_ver << 16 )| (mid_ver << 8) | (major_ver); /*For readability .expect the compiler to optimize this*/
					printf("FDCON_LOGS:major = %u mid = %u minor = %u ret = %x \n", major_ver, mid_ver, min_ver, ret );
				}
				else if(tempStr[0] == '_' && ((index = skipNumerals(tempStr + 1))) != 0)
				{
					sscanf(versionString, "%u.%u.%u_%u", &major_ver, &mid_ver, &min_ver, &minimum_ver);
					/*ret = (major_ver << 24 )| (mid_ver << 16 )| (min_ver << 8) | minimum_ver;*/
					ret = (minimum_ver << 24 )| (min_ver << 16 )| (mid_ver << 8) | major_ver;
					printf("FDCON_LOGS:major = %u mid = %u minor = %u  mini = %x Ret = %x \n", major_ver, mid_ver, min_ver , minimum_ver, ret);
				}
			}
		}
	}
	return ret;
}
int isWhiteSpace(char ch)
{
	int ret = 0;
	switch(ch)
	{
		case '\n':
		case '\t':
		case ' ':
			ret = 1;
			break;
	}
	return ret;
}

/*For a version string of the CI.XXXX*/
unsigned int getVersionNumber_new(char *versionString)
{
	unsigned int ret = 0;

	if( !strncmp(versionString, "CI.", 3))
	{
		ret = (unsigned int)atoi(versionString + 3);/*Expects a +ve number*/
	}
	return ret;
}

void ReadVMVersionfromVersionfile()
{
	FILE *file = NULL;
	char VMVersion[MAX_CHAR_IN_VMVERSION];
	char line[MAX_CHARS_IN_ONE_LINE]; /* or other suitable maximum line size */
	int versionIndex = -1;
	int i = 0;
	vmversion = 0;

	if(VMVersion_file_path != NULL)
	{
		file = fopen((const char *)VMVersion_file_path, "rb");
		if ( file != NULL )
		{
			/* Read version file contents line by line*/
			while ( versionIndex == -1 && fgets ( line, sizeof(line), file ) != NULL) /* read a line */
			{
				char *temp = NULL;
				versionIndex = -1;
			/*	printf("FDCON_LOGS:Reading line = %s \n", line);*/
				temp = strstr(line, EPGE_VERSION_STRING_NAME);
				if(temp != NULL)
				{
    					memset(VMVersion, 0, MAX_CHAR_IN_VMVERSION);
					for(i = 0; temp[i] != '\0'; i++)
					{
						if(temp[i] == '\\') /*version spanning across multiple lines*/
						{
							fgets ( line, sizeof(line), file ); /*start afresh with the next line*/
							temp=line;
							i=0;
						}
						else if(temp[i] == '\"')/*starting or closing quote*/
						{
							versionIndex ++;
							if(versionIndex != 0)/*closing quotes.Finished copyng*/
							{
								VMVersion[versionIndex - 1] = '\0';
								break;
							}
						}
						else
						{
							if(versionIndex >= 0 && !isWhiteSpace(temp[i]))/*text in between quotes*/
							{
								VMVersion[versionIndex ++] = temp[i];
							}
						}
					}/*end of while*/
				}/*end of if(temp != NULL)*/
			/*	printf("FDCON_LOGS:VMVersion String = %s \n", VMVersion);*/
			}/*while file read*/
			fclose(file);
		}/*file != NULL*/
		else
		{
			fprintf(stderr, "Version file opening failed\n");
		}
		printf("FDCON_LOGS:VMVersion String = %s \n", VMVersion);
		if((vmversion = getVersionNumber_new(VMVersion)) == 0) /*Fall back*/
		{
			vmversion = getVersionNumber_old(VMVersion);
		}
	}/*end of version file path.*/
}




unsigned int ClassID2NameHash(u16 classID)
{
	NameTree* tree = g.fdg.cls_tree;
	classID--;

	if(classID < tree->num_base_nodes)
		return tree->base_nodes[classID].hash;
	else
		return tree->nodes[classID - tree->num_base_nodes].hash;
}

int
main(int argc, char *argv[])
{
	FDerr err;
	NameID main_clsid;

	if (init_fdcon_globals(&g) != ERR_none) {
		fprintf(stderr, "Error initializing global structures\n");
		return -1;
	}

	if (read_args(argc, argv, &g) != ERR_none) {
		return -1;
	}

	if (parse_args(&g) != ERR_none) {
		return -1;
	}

	if (g.do_dump) {
		if ((g.num_input_files > 0) && ends_with(g.input_files[0], ".fdr")) {
            /* Use the -buildbase option (as well as -d) if dumping an existing .fdr file
               without a corresponding base .fdr.  Or just use -b to specify the base. */
			if (dump_input_file(&g) != ERR_none) {
				fprintf(stderr, "Error dumping input file %s\n", 
														g.input_files[0]);
				return -1;
			}
			return 0;
		}
	}

	if (g.base_fd_file != 0) {
		if (register_base_fd(&g) != ERR_none) {
			fprintf(stderr, "Error loading base FreezeDry file\n");
			return -1;
		}
		if (loader_start(&g.fdg) != ERR_none) {
			fprintf(stderr, "Error starting the class loader\n");
			return -1;
		}
	} else {
		if (loader_start(&g.fdg) != ERR_none) {
			fprintf(stderr, "Error starting the class loader\n");
			return -1;
		}
		if (add_core_classes(g.fdg.cls_tree, g.fdg.fld_meth_tree,
										g.fdg.meth_sig_tree) != ERR_none) {
			fprintf(stderr, "Error loading core classes\n");
			return -1;
		}
	}
	if (g.num_input_files > 0) {
		if (add_input_files(&g) != ERR_none) {
			fprintf(stderr, "Error loading initial class files\n");
			return -1;
		}
	}
	if (g.main_class != 0) {
		main_clsid = add_class_name(&(g.fdg), (u8*)g.main_class);
		if (main_clsid == INVALID_ID_U16) {
			fprintf(stderr, "Invalid name for main class: %s\n",
													g.main_class);
		}
	}

	g.fdg.curr_load_info->skip_finals = g.skip_finals;

	if (load_classes(&g) != ERR_none) {
		fprintf(stderr, "Error loading classes\n");
		return -1;
	}
	preprune_classes = g.fdg.curr_load_info->total_classes;

	if (g.prune_kind > PRUNE_NONE) {

		if (g.main_class == 0) {
			fprintf(stderr, "Pruning is only allowed when a main class is "
					"specified\n");
			return -1;
		}
		g.incl_head = (InclEntry *)malloc(sizeof(InclEntry));
		if (!g.incl_head) {
			return -1;
		}
		g.incl_head->type = INCL_ADD_METH;
		g.incl_head->class_id = find_tree_str(g.fdg.cls_tree, (u8*)g.main_class);
		g.incl_head->id_name = METHNAME_MAIN;
		g.incl_head->id_sig = METHSIG_STRING_ARR;
		g.incl_head->next = 0;
		g.incl_tail = g.incl_head;
		err = parse_inclusion_list(&g, base_inclusions);
		if (err != ERR_none) {
			return err;
		}

		if (g.incl_file) {
			err = read_inclusion_file(&g);
			if (err != ERR_none) {
				return err;
			}
			err = parse_inclusion_list(&g, g.user_incl_list);
			if (err != ERR_none) {
				return err;
			}
		}

		/* Prune */
		/* Remove unused methods from each PreconClass */
		/* In the future, also remove unused fields from each PreconClass */
		if (prune_classes(&g) != 0) {
			fprintf(stderr, "Error pruning\n");
			return -1;
		}
	}
		
	/* someday -- not yet */
	/*
	if (verify_classes(&g.fdg) == 0) {
		fprintf(stderr, "Failed to verify the class files\n");
		return -1;
	}
	*/
		/* This is an incremental buffer - need to do extra steps */
		/* Probably best to count external refs after pruning */
	if ((g.fdg.curr_load_info->first_cls_id < INVALID_ID_U16) && (g.fdg.curr_load_info->first_cls_id != 0)) {
		count_external_refs(&g.fdg);
	}
    if(basefdr == 1)
    {
        if(VMVersion_file_path != NULL)
        {
            ReadVMVersionfromVersionfile();
            free(VMVersion_file_path);
            VMVersion_file_path = NULL;
        }
    }

	if (concentrate_fd_buffer(&g.fdg, g.main_class, g.enable_reflection) != 0) {
		fprintf(stderr, "Error concentrating FD buffer!\n");
		return -1;
	}
	if (g.verbose_level >= VERBOSE_INFO) {
		printf("%d words of static data\n", 
								g.fdg.curr_load_info->total_static_size);
	}

	if (g.do_dump) {
		dump_new_fd_buffer(&g.fdg, g.do_disassemble, g.dump_names, 
							g.base_address, g.name_size);
	}

	dump_new_fd_buffer_releasemode(&g.fdg, g.do_disassemble, g.dump_names,
							g.base_address, g.name_size);
	save_fd_file(&g);
	if(do_reheat)
	{
		save_rh_file(&g);
	}
	
	if (g.header_name != 0) {
		save_fd_header_file(&g);
	}

	/* We must sort fields before we concentrate */
	/* Could we also compute field offsets and class order before we */
	/* concentrate?  It will save later passes over the classes */

	return 0;
}
