#include <stdio.h>
#include <string.h>

char* self = 0;

void usage()
{
  printf("Usage:\n%s <Config File Path> <Header file name> <Array name>\n\n", self);
}

void bail_out(const char* s1, const char* s2)
{
  fprintf(stderr, "%s: FATAL ERROR:\n%s%s\n", self, s1, s2);
  exit(1);
}

int main(int argc, char** argv)
{
  FILE *fi, *fo;
  int c, i;

  self = argv[0];

  if (argc != 4) {
    usage();
    return 1;
  }

  if ((fi = fopen(argv[1], "rb")) == 0)
    bail_out("Cannot open input file ", argv[1]);

  if ((fo = fopen(argv[2], "w")) == 0)
    bail_out("Cannot open file to write", argv[2]);  

  fprintf(fo, "#ifndef _%s_\n", argv[3]);
  fprintf(fo, "#define _%s_\n\n", argv[3]);
  fprintf(fo, "extern char %s[];\n",argv[3]);
  fprintf(fo, "char %s[] = {\n", argv[3]);

  if ((c = fgetc(fi)) != EOF) {       
	fprintf(fo, c<16 ? "  0x%x" : " 0x%x", (unsigned char)c);
  }
 
  i = 1;
  while ((c = fgetc(fi)) != EOF) {
    if (i < 12)
      fprintf(fo, c<16 ? ",  0x%x" : ", 0x%x", (unsigned char)c);
    else {
      fprintf(fo, c<16 ? ",\n  0x%x" : ",\n 0x%x", (unsigned char)c);
      i = 0;
    }
    i++;
  }
  fprintf(fo, " };\n\n");

  fprintf(fo, "#endif    /*_%s_*/\n", argv[3]);

  //printf("converted %s\n", argv[1]);

  return 0;
}
