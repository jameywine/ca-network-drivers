#ifndef __CA_RTK_FUNC_H__
#define __CA_RTK_FUNC_H__

#if defined(CONFIG_RTK_NIC_RX_HOOK) || defined(CONFIG_RTK_NIC_TX_HOOK)
#include "ca-ne-rtk/ethctl_implement.h"
#endif

#ifdef CONFIG_RTK_HOST_SPEEDUP
#if LINUX_VERSION_CODE < KERNEL_VERSION(5,6,0)
#include "../../../../../linux-4.4.x/net/ipv4/ip_speedup.h"
#else
#include "../../../../../linux-5.10.x/net/ipv4/ip_speedup.h"
#endif
#include <net/tcp.h>
#include "ca_ext.h"
#endif

#ifdef CONFIG_RTL_ETH_RECYCLED_SKB
void init_recycle_eth_skb_buf(unsigned int ring_size, unsigned int max_size);
struct sk_buff *dev_alloc_skb_recy_eth(unsigned int size);
struct sk_buff *recycle_skb_swap(struct sk_buff *skb);
#endif

#ifdef CONFIG_RTK_CA_NE_SKB_LIMIT
/* 10 sec, printk 1 time */
#define LUNA_G3_PRINTK_TIMED_RATELIMIT                          static unsigned long int tj;if (printk_timed_ratelimit(&tj, 10000))
	
#define LUNA_G3_NETDEV_ALLOC_SKB_LIMIT                          if (rtk_netdev_alloc_skb_limit()){      return NULL; }

#if LINUX_VERSION_CODE < KERNEL_VERSION(5,6,0)
extern const struct file_operations fops_ni_skb_disable;
#else
extern const struct proc_ops fops_ni_skb_disable;
#endif
extern int rtk_netdev_alloc_skb_limit(void);

#else
	
#define LUNA_G3_PRINTK_TIMED_RATELIMIT
#define LUNA_G3_NETDEV_ALLOC_SKB_LIMIT

#endif


#endif

