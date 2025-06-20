#if (defined(BCM_MIPS32) && defined(__cplusplus)) ||((defined(ST20ICC) && defined(__cplusplus)) || (!defined(ST20ICC) && !defined(BCM_MIPS32) )) 
extern "C" 
{
const char *GetPSCLiteRcsId();
}
#endif
