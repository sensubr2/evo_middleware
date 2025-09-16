#if !defined( _GETINT4_ )
 #define _GETINT4_
/*
uint getInt(    char *s,    // Prompt
                uint def,   // Default
                uint min,   // Minimum
                uint max );  // Maximum

*/
uint getInt4(    char *s,    // Prompt
                uint def,   // Default
                uint min,   // Minimum
                uint max )  // Maximum
{
    unsigned char in[10];
    while (1)
    {
        printf( "%s [%d]:", s, def );
        (void) fgets(in, sizeof(in), stdin);
        if( 0 == strlen(in) )   // Just Return
        {
            return def;
        }
        sscanf( in, "%d", &def );
        if( def >= min && def <= max )
        {
            break;
        }
    }
    return def ;
}
#endif
