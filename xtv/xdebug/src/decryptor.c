#include <stdio.h>
#include <string.h>
#include "xdebug.h"
#include "general.h"

#ifdef WIN32
#include <io.h>
#include <fcntl.h>
#endif

/* Compiling on Windows: 
cl /W4 /I..\inc /I..\..\..\include /I..\..\inc /D"XTVSER_CONFIG_PLATFORM_PC" /DWIN32 decryptor.c
*/
/* Compiling on Linux:
gcc -I..\inc -I..\..\..\include -I..\..\inc -D"XTVSER_CONFIG_PLATFORM_PC" decryptor.c
*/

#define MAX_BUF_CHECK	(XDEBUG_MAX_MSG_LEN * 3)

int             KeyArr[MAX_KEYS] = KEYS_ARRAY;
int             KeysNum;
char            EncArray[MAX_KEYS][ASCII_LENGTH];
int             Line_Pos;
int             Print_Warning = 0;

static char    *Version = "1.0.6";
#ifdef XDEBUG_MAX_MSG_LEN
#undef XDEBUG_MAX_MSG_LEN
#endif
#define XDEBUG_MAX_MSG_LEN 253

/* CQ - handle (legal) garbage in the middle if there's an assert */
#undef MAX_OUT_OF_SYNC
#define MAX_OUT_OF_SYNC 0xFFFFFFFF



XSTATUS EncInit()
/*!<
\Description: inititialze encryption variables
\Parameters:
\Returns: XSTATUS_OK
\*---------------------------------------------------------------------------*/
{
	int             i,
	                j;

	int             num = sizeof (KeyArr) / sizeof (KeyArr[0]);

	if (num > MAX_KEYS)
		return XSTATUS_ERROR;

	KeysNum = num;

	for (j = 0; j < KeysNum; j++) {
		for (i = 0; i < ASCII_LENGTH; i++) {
			EncArray[j][i] = (char) i;
		}
		for (i = 0; i < CHR_RANGE; i++) {
			EncArray[j][i + FIRST_PRINTABLE_CHR] = (char) ((((i - KeyArr[j]) + CHR_RANGE) % CHR_RANGE) + FIRST_PRINTABLE_CHR);
		}
	}

	return XSTATUS_OK;
}

void DecriptBuffer(int len, XUCHAR * msg)
{
	int             i,
	                j;

	for (i = len - 1; i >= 0; i--) {
		if (msg[i] >= 32 && msg[i] <= LAST_PRINTABLE_CHR) {

			j = i % KeysNum;
			msg[i] = (EncArray[j][msg[i]]);
		} else {
			msg[i] = ' ';
		}
	}
}

int Read_Buf(FILE * in_fp, XUCHAR * buf_msg, XULONG * level_flags)
{
	int             som,
	                l_f,
	                c;
	int             msg_len;
	char            lost_msg[MAX_BUF_CHECK];
	int             read_size = 0;
	int             i;

	som = fgetc(in_fp);

	if (som == EOF && (feof(in_fp) || ferror(in_fp)))
		return EOF;

	if (som == '\n')
		Line_Pos++;

	if (som != XDEBUG_SOM) {
		lost_msg[read_size++] = (char) som;
		while ((som = fgetc(in_fp)) != EOF) {

			if (som == XDEBUG_SOM)
				break;

			if (som == '\n')
				Line_Pos++;

			lost_msg[read_size++] = (char) som;

			if (read_size >= MAX_BUF_CHECK)
				break;
		}
	}
	if (som == EOF && (feof(in_fp) || ferror(in_fp))) {
		return EOF;
	}
	if (read_size) {

		if (lost_msg[0] != '\n' && lost_msg[read_size - 1] != '\n' && lost_msg[0] != ' ') {
			lost_msg[read_size] = '\0';
			if (Print_Warning)
				fprintf(stderr, "Warning: Read_Buf: line=%d, out of sync3 lost size=%d <%s>\n\n", Line_Pos, read_size, lost_msg);
		}
		if (read_size >= MAX_BUF_CHECK)
			return read_size;
	}

	msg_len = fgetc(in_fp);

	if (msg_len == EOF && (feof(in_fp) || ferror(in_fp))) {
		return EOF;
	}

	*level_flags = 0;
	for (i = 0; i < XDEBUG_MSG_LEVEL_FLAGS_SIZE; i++) {

		if ((l_f = fgetc(in_fp)) == EOF && (feof(in_fp) || ferror(in_fp))) {
			return EOF;
		}
		*level_flags |= ((XULONG) l_f) << i * 8;
	}
	/* Add 1 for the '\n' */
	for (i = 0; i < msg_len + 1; i++) {

		if ((c = fgetc(in_fp)) == EOF && (feof(in_fp) || ferror(in_fp))) {
			return EOF;
		}
		if (c == '\n')
			Line_Pos++;

		buf_msg[i] = (XUCHAR) c;
	}
	if (msg_len == XDEBUG_MAX_MSG_LEN && buf_msg[msg_len] != '\n') {
		/* Check back for EOM should be '\n' and all blanks before that */

		i = msg_len - 1;
		while (i > 0 && buf_msg[i] == ' ') {
			i--;
		}
		if (buf_msg[i] != '\n') {
			buf_msg[msg_len + 1] = '\0';
			fprintf(stderr, "Read_Buf: line=%d, size=%d, out of sync2 missing (NL)=<%s>\n\n", Line_Pos, msg_len, buf_msg);
			return XDEBUG_MAX_MSG_LEN + 1;
		}
		msg_len = i;
	}
	if (buf_msg[msg_len] != '\n') {
		buf_msg[msg_len + 1] = '\0';
		fprintf(stderr, "Read_Buf: line=%d, size=%d, out of sync1 missing TAIL (NL)=<%s>\n\n", Line_Pos, msg_len, buf_msg);
		return XDEBUG_MAX_MSG_LEN + 1;
	}
	buf_msg[msg_len + 1] = '\0';
	return msg_len;
}
int main(int argc, char **argv)
{

	int             i;
	FILE           *in_fp = NULL;
	FILE           *out_fp = NULL;
	char            out_name[128];
	XULONG          level_flags;
	XUCHAR          buf_msg[MAX_BUF_CHECK];
	int             msg_len;
	int             out_of_sync = 0;
	int             total_out_of_sync = 0;

	fprintf(stderr, "%s version=<%s>\n", argv[0], Version);
	if (argc < 2) {
		fprintf(stderr, "Usage: %s debug_file1 ...\n	e.g. %s DBG_0.LOG DBG_1.LOG\n", argv[0], argv[0]);
	}
	if (EncInit() != XSTATUS_OK) {
		fprintf(stderr, "ERROR: EncInit() return error - please check\n");
		return (1);
	}
	if (!strcmp(argv[1], "-w")) {

		Print_Warning++;
		i = 2;
	} else {
		i = 1;
	}

	for (; i < argc; i++) {
		if (strcmp(argv[i], "-") == 0) {
			in_fp = stdin;
			out_fp = stdout;
		}
		if (in_fp == NULL && (in_fp = fopen(argv[i], "rb")) == NULL) {

			fprintf(stderr, "ERROR: fail to open input file <%s>\n", argv[i]);
			continue;
		}

		if (out_fp == stdout) {
			sprintf(out_name, "stdin");
		} else {
			unsigned int    j;
			for (j = strlen(argv[i]); (argv[i][j] != '.') && (j > 0); j--) ;
			if ((j != 0) && (j != strlen(argv[i]))) {
				argv[i][j] = '\0';
				sprintf(out_name, "%s.decrypted.%s", argv[i], argv[i] + j + 1);
			} else {
				sprintf(out_name, "%s.decrypted", argv[i]);
			}
		}

		if (out_fp == NULL && (out_fp = fopen(out_name, "w")) == NULL) {

			fprintf(stderr, "ERROR: fail to write to output file <%s>\n", out_name);
			continue;
		}
#ifdef WIN32
		if (setmode(fileno(stdin), O_BINARY) == -1) {
			perror("Cannot set stdin to binary mode");
			return 1;
		}
#endif

		out_of_sync = 0;
		total_out_of_sync = 0;
		Line_Pos = 0;
		while ((msg_len = Read_Buf(in_fp, buf_msg, &level_flags)) != EOF) {

			if (msg_len > XDEBUG_MAX_MSG_LEN) {

				if (out_of_sync++ > MAX_OUT_OF_SYNC) {

					fprintf(stderr, "Too many(%d) out of sync msgs in a row, bailing out...\n", out_of_sync);
					fprintf(stderr, "\n\nPlease make sure the file is the NEW DBG format\n\n");
					fprintf(stderr, "Verify that the first line in the DBG file has the string '#### XDEBUG'\n\n");
					break;
				}
				total_out_of_sync++;
				continue;
			}
			out_of_sync = 0;

			if (!(level_flags & XDEBUG_NO_ENCRYPT_FLAG))
				DecriptBuffer(msg_len, buf_msg);

			fprintf(out_fp, (char *) buf_msg);

		}
		if (total_out_of_sync == 0)
			fprintf(stderr, "Complete decryption of <%s> successfully \n", out_name);
		else {
			if (out_of_sync >= MAX_OUT_OF_SYNC) {
				fprintf(stderr, "Failed to decrypt <%s>, exit with %d errors\n", out_name, total_out_of_sync);
			} else {
				fprintf(stderr, "Complete decryption of <%s> with %d errors\n", out_name, total_out_of_sync);
			}
		}

		if (out_fp != stdout) {
			fclose(out_fp);
		}
		out_fp = NULL;
		if (in_fp != stdin) {
			fclose(in_fp);
		}
		in_fp = NULL;
	}
	return 0;
}
