
/* Author Yair Mirksy */
 
#include <linux/config.h>
#ifdef CONFIG_SMP
# define __SMP__
#endif

#include <linux/module.h>
#include <linux/init.h>
//#include <linux/kernel.h> /* printk() */
//#include <linux/types.h>  /* size_t */
//#include <linux/wait.h>
//#include <asm/atomic.h>
//#include <linux/kdev_t.h>
#include <linux/proc_fs.h>

MODULE_LICENSE("NDS");

#define UNITS 100               /* 1 - Milli ; 1000 - micro ; etc.. */

unsigned long ticks_per_milli;
unsigned long units_32_bit;

unsigned long DivAndMul(unsigned long x, unsigned long div, unsigned long mul)
{
    return x / div * mul + ((x % div) * mul)/div;
}

unsigned long GetTimeInUnits(void)
{
    static unsigned long time_high = 0;
    static unsigned long last_time_low = -1;

    unsigned long time_low; 
    
    asm volatile ("mfc0\t %0,$9" : "=r"(time_low));

    if (time_low < last_time_low)
    {
	time_high++;
    }
    last_time_low = time_low;

    return DivAndMul(time_low,ticks_per_milli,UNITS) + 
	time_high * units_32_bit;

}

int hi_res_time_read(char *buf, char **start, off_t offset,
		     int count, int *eof, void *data)
{
    unsigned long *p = (unsigned long *) (buf);
    
    *p = GetTimeInUnits();
    *start = (char *)buf;
 
    *eof = 0;

    return sizeof(*p);
}

int hi_res_time_read_ascii(char *buf, char **start, off_t offset,
		     int count, int *eof, void *data)
{
    int i;
    int length = 0;
    unsigned long time = GetTimeInUnits();

    
    while (time != 0)
    {
	buf[length] = (time % 10) + '0';
	time /= 10;
	length++;
    }

    for (i=0; i< length/2;i++)
    {
	char temp;
	temp = buf[i];
	buf[i] = buf[length-i-1];
	buf[length-i-1] = temp;
    }

    buf[length]='\n';
    length++;
    buf[length]=0; 
    
    *eof = 0;
    return length+1; 
}

int hi_res_time_init(void)
{
    int j;
    unsigned long start;
    unsigned long end;

    /* tight busy loop for 1 second to determine HZ of mips control register 9 */

    printk ("high_res_timer about to test ticks per second\n");

    do              /* timer may overlap -> if so have another go */
    {
	asm volatile ("mfc0\t %0,$9" : "=r"(start));
	
	j = jiffies + 1*HZ;          /* j's value is one second in the future */

	while (j > jiffies);         /* tight loop for 1 second */

	asm volatile ("mfc0\t %0,$9" : "=r"(end));
	
 
    } while (end < start);

    ticks_per_milli = (end - start) / 1000;
   
    units_32_bit = DivAndMul(0xFFFFFFFF,ticks_per_milli,UNITS);
    

    printk ("high_res_timer found %lu ticks per milli\n", ticks_per_milli);
   
    create_proc_read_entry("high_res_time", 
                       0    /* default mode */,
                       NULL /* parent dir */, 
                       hi_res_time_read, 
                       NULL /* client data */);
    
    create_proc_read_entry("high_res_time_ascii", 
                       0    /* default mode */,
                       NULL /* parent dir */, 
                       hi_res_time_read_ascii, 
                       NULL /* client data */);

 
    printk ("hi_res_time: loaded. Added /proc/high_res_time and /proc/high_res_time_ascii\n");
   
    return 0;
}

void hi_res_time_cleanup(void)
{
    remove_proc_entry("high_res_time",0);    
    remove_proc_entry("high_res_time_ascii",0);
    printk ("hi_res_time: unloaded\n");
}

module_init(hi_res_time_init);
module_exit(hi_res_time_cleanup);
