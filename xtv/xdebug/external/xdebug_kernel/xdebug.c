#include <linux/module.h>
#include <linux/config.h>
#include <linux/init.h>
#include <linux/fs.h>
#include <linux/mm.h>
#include <asm/io.h>

/* This module implements a character device which can be mmaped from user space to provide access to a given physical address. If the size is not exact, the mmap will fail */

/* Definitions */
#define VERSION_STR "1.0.0"
#define XDEBUG_MAJOR 32
#define XDEBUG_NAME "xdebug"

/* Global module information */
MODULE_AUTHOR("Mike Miller - NDS Israel");
MODULE_LICENSE("Proprietary");
MODULE_VERSION(VERSION_STR);
MODULE_DESCRIPTION("Provides support for XDebug to access direct memory");

/* Prototypes */
static int      xdebug_release(struct inode *inode, struct file *file);
static int      xdebug_open(struct inode *inode, struct file *file);
static int      xdebug_mmap(struct file *filp, struct vm_area_struct *vma);
static unsigned long xdebug_address = 0;
static unsigned long xdebug_size = 0;

module_param(xdebug_address, long, 0000);
MODULE_PARM_DESC(xdebug_address, "Starting address for the XDebug buffer");
module_param(xdebug_size, long, 0000);
MODULE_PARM_DESC(xdebug_address, "Size of the XDebug buffer");

/* Variables */
static const char *xdebug_version = "@(#) XDebug Support version " VERSION_STR " " __DATE__ " " __TIME__;
static void    *xdebug_buffer_pt = NULL;
static struct file_operations xdebug_fops = {
	.owner = THIS_MODULE,
	.llseek = NULL,
	.read = NULL,
	.write = NULL,
	.readdir = NULL,
	.poll = NULL,
	.ioctl = NULL,
	.mmap = xdebug_mmap,
	.open = xdebug_open,
	.flush = NULL,
	.release = xdebug_release,
	.fsync = NULL,
	.fasync = NULL,
	.lock = NULL,
	.readv = NULL,
	.writev = NULL,
};

static int __init xdebug_init(void)
{
	int             i = 0;
	printk(KERN_NOTICE "Loading XDebug support module version %s\n", xdebug_version);

	/* Make sure we have all needed parameters */
	if (xdebug_address == 0) {
	    printk(KERN_ERR "Missing Parameter: xdebug_address = <address>\n");
	    i = 1;
	}
	if (xdebug_size == 0) {
	    printk(KERN_ERR "Missing Parameter: xdebug_size = <size>\n");
	    i = 1;
	}
	if (i) {
	    return 1;
	}

	i = register_chrdev(XDEBUG_MAJOR, XDEBUG_NAME, &xdebug_fops);
	if (i < 0) {
		printk(KERN_ERR "Device couldn't be registered!");
		return 1;
	}

	xdebug_buffer_pt = ioremap_nocache(xdebug_address, xdebug_size);
	if (xdebug_buffer_pt == NULL) {
		printk(KERN_ERR "Unable to map memory\n");
		return 1;
	}
	printk(KERN_INFO "ioremap returned %p for 0x%08lX bytes at 0x%08lX\n", xdebug_buffer_pt, xdebug_size, xdebug_address);
	printk(KERN_NOTICE "Ready. Make sure to run mknod /dev/xdebug c %d 0\n", XDEBUG_MAJOR);

	return 0;
}

static void __exit xdebug_exit(void)
{
	printk(KERN_NOTICE "Unloading XDebug support module\n");

	unregister_chrdev(XDEBUG_MAJOR, XDEBUG_NAME);

	if (xdebug_buffer_pt != NULL) {
		printk(KERN_INFO "Unmapping memory at %p\n", xdebug_buffer_pt);
		iounmap(xdebug_buffer_pt);
	} else {
		printk(KERN_ERR "No memory to unmap!\n");
	}
	return;
}

static int xdebug_open(struct inode *inode, struct file *file)
{
	/* Nothing to do here */
	return 0;
}

static int xdebug_release(struct inode *inode, struct file *file)
{
	/* Nothing to do here */
	return 0;
}

static int xdebug_mmap(struct file *filp, struct vm_area_struct *vma)
{
	int             ret;
	unsigned long   phys_addr;

	if (xdebug_buffer_pt == NULL) {
		printk(KERN_ERR "Memory not mapped!\n");
		return -EAGAIN;
	}

	/* Make sure the user asked for the right amount of a memory */
	if ((vma->vm_end - vma->vm_start) != xdebug_size) {
		printk(KERN_ERR "Error: sizes don't match (buffer size = 0x%08lX (%lu), requested size = 0x%08lX (%lu))\n", xdebug_size, xdebug_size, vma->vm_end - vma->vm_start, vma->vm_end - vma->vm_start);
		return -EAGAIN;
	}

	/* Convert to a physical address that can be remapped */
	phys_addr = virt_to_phys(xdebug_buffer_pt) >> PAGE_SHIFT;

	printk(KERN_INFO "Physical address of xdebug_buffer_pt (%p) is 0x%08lX\n", xdebug_buffer_pt, phys_addr << PAGE_SHIFT);

	/* Remap the physical address into the userspace memory */
	ret = io_remap_pfn_range(vma, vma->vm_start, phys_addr, vma->vm_end - vma->vm_start, PAGE_SHARED);
	if (ret != 0) {
		printk(KERN_ERR "Error in calling remap_pfn_range: returned %d\n", ret);
		return -EAGAIN;
	}
	return 0;
}

module_init(xdebug_init);
module_exit(xdebug_exit);
