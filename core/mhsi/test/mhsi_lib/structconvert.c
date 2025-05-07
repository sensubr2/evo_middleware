#include <stdio.h>
#include <string.h>


int Write_Struct_Format( FILE *pFile,FILE *pDestFile, char** argv );
void usage(void);

char* self = 0;

void usage(void)
{
  printf("Usage:\n%s <Config File Path> <Header file name> <Struct Name> <Array name>\n\n", self);
}

int main(int argc, char** argv)
{
    FILE *pFile, *pDestFile;

    self = argv[0];

    if (argc != 5) {
      usage();
      return 1;
    }

    pFile = fopen(argv[1],"r");

    if ( NULL != pFile )
    {
        pDestFile = fopen(argv[2],"w");
        if ( NULL != pDestFile )
        {
            Write_Struct_Format( pFile, pDestFile, argv );

            fclose( pDestFile );
        }
        fclose( pFile );

    }

    return 0;
}

int Write_Struct_Format( FILE *pFile,FILE *pDestFile, char** argv )
{
    int c,count;
    unsigned char acTagName[100],acTagValue[60];

    if ( NULL != pFile )
    {
        c = fgetc(pFile);

        fprintf(pDestFile, "#ifndef __%s__\n", argv[4]);
        fprintf(pDestFile, "#define __%s__\n\n", argv[4]);
        fprintf(pDestFile, "\n%s %s[] = {\n", argv[3], argv[4]);

        while(c!=EOF)
        {
            if((c=='\n')||(c=='\r'))
            {
                /* Nothing to do */
            }
            else if((c==';')||(c==' ')||(c=='[')||(c=='#')) /* Move to next line */
            {
                while((c!=EOF)&&(c!='\n')&&(c!='\r'))
                {
                    c = fgetc(pFile);
                }
            }
            else    /* Read the tag value */
            {
                count = 0;

                while((c!=EOF)&&((c!=' ')&&(c!='=')))
                {
                    acTagName[count] = c;
                    count++;
                    c = fgetc(pFile);
                }
                acTagName[count] = '\0';

                while((c!=EOF)&&((' '==c)||('='==c)))
                {
                    c = fgetc(pFile);
                }

                count = 0;
                while((c!=EOF)&&('\n'!=c)&&(c!='\r'))
                {
                    acTagValue[count] = c;
                    count++;
                    c = fgetc(pFile);
                }
                acTagValue[count] = '\0';

                fprintf(pDestFile,"{\"%s\",(void*)%s},\n",acTagName,acTagValue);
            }

            if(c!=EOF)
            {
                c = fgetc(pFile);
            }
        }
        fprintf(pDestFile,"{\"NULL\",0}\n");
        fprintf(pDestFile, " };\n\n");
        fprintf(pDestFile, "#endif    /*_%s_*/\n", argv[3]);
    }
}
