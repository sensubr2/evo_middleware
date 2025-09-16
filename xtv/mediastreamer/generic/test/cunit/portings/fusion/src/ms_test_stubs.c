#include <unistd.h>

void LRT_CTL_Sleep(int delay);

void LRT_CTL_Sleep(int delay)
{
    usleep(delay * 1000);
}
