#include <generated/ca_ne_autoconf.h>
#include <linux/proc_fs.h>
//#include <asm/uaccess.h>
#include <linux/uaccess.h>
#include <linux/seq_file.h>
#include <linux/version.h>
#include <soc/cortina/cortina-soc.h>
#include "ca_types.h"

#define RTK_SKB_DEBUG  0
#ifndef pr_fmt
#define pr_fmt(fmt)     KBUILD_MODNAME ":%s:%d: " fmt, __func__, __LINE__
#endif
unsigned long ni_dynamic_alloc_skb_disable = 0;
#define K(x) ((x) << (PAGE_SHIFT - 10))
extern long si_mem_available(void);
extern int min_free_kbytes;

int rtk_netdev_alloc_skb_limit(void){
        unsigned long free_page;
        if(ni_dynamic_alloc_skb_disable){
                return 0;
        }
        free_page = si_mem_available();

        if (K(free_page) < min_free_kbytes)     {
                printk_ratelimited("[%s %d] %lu, %lu\n", __func__, __LINE__, K(free_page), min_free_kbytes);
                return 1;
        }
        return 0;
}

static int ni_skb_disable_show(struct seq_file *m, void *v)
{

        seq_printf(m, "allocate dynamic skb: %s\n", ni_dynamic_alloc_skb_disable?"Disabled":"Enabled");

        return 0;
}

static int ni_skb_disable_proc_open(struct inode *inode, struct file *file)
{
        return single_open(file, ni_skb_disable_show, (void *) file);
}

static ssize_t ni_skb_disable_write(struct file *file, const char __user *buff, size_t len, loff_t *ppos)
{
        char                    tmpbuf[64];

        if (buff && !copy_from_user(tmpbuf, buff, len))
        {
                tmpbuf[len] = '\0';
                ni_dynamic_alloc_skb_disable=simple_strtoul(tmpbuf, NULL, 0);
                //printk("ni_skb_disable_kb = %lu\n", ni_skb_disable_kb);
        }
        else
        {
                printk("ni_skb_disable_write operation is wrong\n");
        }

        return len;
}

#if LINUX_VERSION_CODE < KERNEL_VERSION(5,6,0)
const struct file_operations fops_ni_skb_disable __read_mostly = {
        .owner          = THIS_MODULE,
        .open           = ni_skb_disable_proc_open,
        .read           = seq_read,
        .write          = ni_skb_disable_write,
        .release	= single_release,
};
#else
const struct proc_ops fops_ni_skb_disable __read_mostly = {
	.proc_open           = ni_skb_disable_proc_open,
	.proc_read           = seq_read,
	.proc_write          = ni_skb_disable_write,
	.proc_release        = single_release,
};
#endif

