
#include <stdio.h>
#include <stdlib.h>
#include <io.h>

FILE	*fptr	=	NULL;

typedef struct tagEntry
{
	struct tagEntry *m_next;
	char   *baseName;
} Entry;

Entry *list = NULL;
Entry *folders = NULL;

void writeOutput( void )
{
	Entry *entry = list;
	Entry *next = NULL;
	int	ii,i = 0;

	i = 0;
	while ( entry )
	{
		if ( ( i % 10 )  == 0 ) fprintf( fptr, "SOURCES%d = \\\n",i/10);
		fprintf(fptr, "\t\t%s.java%s\n", entry->baseName, entry->m_next && ((i % 10)!=9) ? "\t\\" : "" );
		i++;
		entry = entry->m_next;
	}


	i = 0;
	entry = list;
	while ( entry )
	{
		next = entry->m_next;
		if ( ( i % 10 )  == 0 ) fprintf( fptr, "CLASSES%d = \\\n",i/10);
		fprintf(fptr, "\t\t%s.class%s\n", entry->baseName, entry->m_next && ((i%10)!=9)? "\t\\" : "" );
		i++;
		free( entry );
		entry = next;
	}


	for ( ii = 0; ii < i; ii+=10 )
	{
		fprintf(fptr,"$(CLASSES%d) : $(SOURCES%d)\n", ii/10, ii/10 );
	}
	fprintf(fptr,"\n");

	fprintf(fptr,"CLASSES = ");
	for ( ii = 0; ii < i; ii+=10 )
	{
		fprintf(fptr,"$(CLASSES%d) ", ii/10 );
	}
	fprintf(fptr,"\n");



	fprintf( fptr, "FOLDERS = " );
	entry = folders;
	while ( entry )
	{
		fprintf( fptr, "\t\\\n\t\t%s", entry->baseName );
		entry = entry->m_next;
	}
	fprintf( fptr, "\n\n");

	fprintf( fptr, "PACKAGES = " );
	entry = folders;
	while ( entry )
	{
		for( i = 0; i < strlen( entry->baseName ); i++ )
		{
			if ( entry->baseName[i] == '\\' ) entry->baseName[i] = '.';
		}
		next = entry->m_next;
		fprintf( fptr, "\t\\\n\t\t%s", entry->baseName );
		free( entry );
		entry = next;
	}
	fprintf( fptr, "\n\n");

}

void AddEntryList( char *base, char *name )
{
	int l = 0;
	Entry	*entry = (Entry *)malloc( sizeof(Entry) );

	if ( base ) l = strlen( base );
	l=l+strlen(name);
	l+=2;

	entry->baseName = (char *)malloc( l );
	if ( base ) sprintf( entry->baseName, "%s\\", base );
	else entry->baseName[0] = '\0';

	strcat( entry->baseName, name );

	l = strlen( entry->baseName );
	entry->baseName[l-5] = '\0';

	entry->m_next = list;
	list = entry;
}

void AddEntryFolders( char *name )
{
	int l = 0;
	Entry	*entry = (Entry *)malloc( sizeof(Entry) );

	l=strlen(name);
	l+=2;
	entry->baseName = (char *)malloc( l );
	strcpy( entry->baseName, name );

	entry->m_next = folders;
	folders = entry;
}

void walkDirectory( char *basePath )
{
	struct _finddata_t findData;
	long	searchHandle = -1;
	int		fileCount = 0;

	searchHandle = _findfirst( "*.java", &findData );
	if ( searchHandle != -1 )
	{
		do
		{
			if ( ( findData.attrib & _A_SUBDIR ) == 0 )
			{
				AddEntryList( basePath, findData.name );
				fileCount++;
			}
		} while ( _findnext( searchHandle, &findData ) == 0 );

		_findclose( searchHandle );
	}

	searchHandle = _findfirst( "*.*", &findData );
	if ( searchHandle != -1 )
	{
		do
		{
			if ( ( findData.attrib & _A_SUBDIR ) )
			{
				if (strcmp( findData.name, "." ))
				{
					if (strcmp( findData.name, ".." ))
					{
						int l = 0;
						char	*destPath = NULL;
						if ( basePath )
						{
							l = strlen( basePath );
						}
						l+=strlen( findData.name );
						l+=2;

						destPath = (char *)malloc( l );
						destPath[0] = '\0';
						if ( basePath )
						{
							sprintf( destPath, "%s\\", basePath );
						}
						strcat( destPath, findData.name );
						_chdir( findData.name );
						walkDirectory( destPath );
						_chdir( ".." );
						free( destPath );
					}
				}
			}
		} while ( _findnext( searchHandle, &findData ) == 0 );

		_findclose( searchHandle );
	}

	if ( fileCount )
	{
		if ( basePath ) AddEntryFolders( basePath );
	}	
}

int main( int argc, char **argv )
{

	if ( argc != 2 )
	{
		printf("Syntax: scanlib.exe <outputFilename>\n");
		return 1;
	}

	fptr = fopen( argv[1], "wb" );
	if ( fptr == NULL )
	{
		printf("Failed to open output file\n");
		return 2;
	}

	walkDirectory(NULL);

	writeOutput();
	
	fclose( fptr );
	return 0;
}

