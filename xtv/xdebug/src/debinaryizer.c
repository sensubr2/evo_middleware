#include <stdio.h>
#include <string.h>

#define FALSE (0)
#define TRUE (~FALSE)

/* Compiling on Windows: 
cl /W4 debinaryizer.c
*/
/* Compiling on Linux:
gcc debinaryizer.c
*/

static char    *Version = "1.0.0";

int main(int argc, char **argv)
{

	int             i;
			unsigned int    j;
	FILE           *in_fp;
	FILE           *out_fp;
	char            out_name[128];
	int             c;
	char            out[256];
	int             stat;
	int             gotNL = FALSE;

	fprintf(stderr, "%s version=<%s>\n", argv[0], Version);

	if (argc < 2) {
		fprintf(stderr, "Usage: %s debug_file1 ...\n	e.g. %s DBG_0.LOG DBG_1.LOG\n", argv[0], argv[0]);
	}

	for (i = 1; i < argc; i++) {
		if ((in_fp = fopen(argv[i], "rb")) == NULL) {
			fprintf(stderr, "ERROR: fail to open input file <%s>\n", argv[i]);
			continue;
		}

		for (j = strlen(argv[i]); (argv[i][j] != '.') && (j > 0); j--) ;

		if ((j != 0) && (j != strlen(argv[i]))) {
			argv[i][j] = '\0';
			sprintf(out_name, "%s.debinaried.%s", argv[i], argv[i] + j + 1);
		} else {
			sprintf(out_name, "%s.debinaried", argv[i]);
		}


		if ((out_fp = fopen(out_name, "w")) == NULL) {
			fprintf(stderr, "ERROR: fail to write to output file <%s>\n", out_name);
			continue;
		}

		memset(out, 0, sizeof (out));
		while ((c = fgetc(in_fp)) != EOF) {
			if (c == 0xA5) {
				gotNL = FALSE;
				stat = fseek(in_fp, 5, SEEK_CUR);
			} else if ((c >= 32) && (c <= 127) || (c == '\t') || (c == 0x86) || (c == 0x87)) {	/* Printable, Tab, DVB */
				gotNL = FALSE;
				out[strlen(out)] = (char) c;
			} else if ((c == '\r') || (c == '\n')) {
				if (!gotNL) {
					gotNL = TRUE;
					out[strlen(out)] = '\n';
					fprintf(out_fp, out);
					memset(out, 0, sizeof (out));
				}
			} else {
				gotNL = FALSE;
				fprintf(stderr, "Skipping unexpected binary 0x%X (%c)\n", c, (char) c);
			}
		}

		fclose(out_fp);
		fclose(in_fp);
	}
	return 0;
}
