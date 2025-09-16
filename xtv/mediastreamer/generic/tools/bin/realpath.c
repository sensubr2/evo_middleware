#include <stdlib.h>
#include <limits.h>

int main(int argc, void **args)
{
    static char resolved[PATH_MAX];

    if (argc != 2)
    {
	printf("Usage %s <file_name>\n", args[0]);
	return -1;
    }
    printf("%s\n", realpath(args[1], resolved));
    
    return 0; 
}
