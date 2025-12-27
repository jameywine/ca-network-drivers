#include <generated/autoconf.h>
#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/compiler.h>
#include <linux/netdevice.h>
#include <linux/etherdevice.h>
#include <linux/init.h>
#include <linux/pci.h>
#include <linux/delay.h>
#include <linux/ethtool.h>
#include <linux/mii.h>
#include <linux/in.h>
#include <linux/if_vlan.h>
#include <linux/crc32.h>
#include <linux/inet.h>
#include <linux/if_pppox.h>
#include <linux/ppp_defs.h>
#include <linux/icmp.h>
#include <linux/igmp.h>
#include <net/ipv6.h>
#include <net/tcp.h>
#include <net/udp.h>
#include <net/ip6_checksum.h>
#include <asm/io.h>
#include <asm/uaccess.h>
#include <linux/slab.h>
#include <net/xfrm.h>
#include <linux/proc_fs.h>
#include <bspchip.h>
#include "ca_ni.h"
#include "rtk_ni_test.h"

#undef __IRAM_NIC
#define __IRAM_NIC __attribute__ ((__section__(".iram-fwd")))

extern struct rtk_ni_test_private rtk_ni_test_priv;
extern int __rtk_ni_test_init(void);
extern int __rtk_ni_test_exit(void);
extern int __rtk_ni_test_start_xmit(struct sk_buff *skb);
extern int __tx_info_n_read(struct seq_file *seq, void *v);
extern int __tx_info_n_write(struct file *filp, char *buf, size_t count, loff_t *offp);
extern int __rx_info_read(struct seq_file *seq, void *v);	
extern int __flow_write(struct file *filp, char *buf, size_t count, loff_t *offp);

static int rtk_ni_test_start_xmit(struct sk_buff *skb)
{
	return __rtk_ni_test_start_xmit(skb);
}

static int tx_info_read(struct seq_file *seq, void *v)
{
	int i;

	for(i=0 ; i<RTK_NI_TEST_TOTAL_TXINFO_NUM ; i++)
	{
		seq_printf(seq, "[%d] %s -----> txinfo_%d\n", i, rtk_ni_test_txinfo_mapping_table[i].name, rtk_ni_test_txinfo_mapping_table[i].txinfo_index);
	}

	return (0);
}

static int tx_info_write(struct file *filp, char *buf, size_t count, loff_t *offp)
{
	printk("%s-%d: enter\n", __func__, __LINE__);
	// TODO: implement later if neccesary
	return count;
}

static int tx_info_n_read(struct seq_file *seq, void *v)
{
	return __tx_info_n_read(seq, v);
}

static int tx_info_n_write(struct file *filp, char *buf, size_t count, loff_t *offp)
{
	return __tx_info_n_write(filp, buf, count, offp);
}

static int rx_info_read(struct seq_file *seq, void *v)
{
	return __rx_info_read(seq, v);
}

static int rx_info_write(struct file *filp, char *buf, size_t count, loff_t *offp)
{
	printk("%s-%d: enter\n", __func__, __LINE__);
	// TODO: implement later if neccesary
	return count;
}

static int dbg_level_read(struct seq_file *seq, void *v) 
{
	seq_printf(seq, "[debug_enable = 0x%08x]\n", rtk_ni_test_priv.debug_level);
	seq_printf(seq, "RTK_NI_TEST_PRINT_NOTHING\t0x%08x\n", RTK_NI_TEST_PRINT_NOTHING);
	seq_printf(seq, "RTK_NI_TEST_SKB_RX\t\t0x%08x\n", RTK_NI_TEST_SKB_RX);
	seq_printf(seq, "RTK_NI_TEST_SKB_TX\t\t0x%08x\n", RTK_NI_TEST_SKB_TX);
	seq_printf(seq, "RTK_NI_TEST_RXINFO\t\t0x%08x\n", RTK_NI_TEST_RXINFO);
	seq_printf(seq, "RTK_NI_TEST_TXINFO\t\t0x%08x\n", RTK_NI_TEST_TXINFO);
	seq_printf(seq, "RTK_NI_TEST_RX_TRACE\t\t0x%08x\n", RTK_NI_TEST_RX_TRACE);
	seq_printf(seq, "RTK_NI_TEST_TX_TRACE\t\t0x%08x\n", RTK_NI_TEST_TX_TRACE);
	seq_printf(seq, "RTK_NI_TEST_RX_WARN\t\t0x%08x\n", RTK_NI_TEST_RX_WARN);
	seq_printf(seq, "RTK_NI_TEST_TX_WARN\t\t0x%08x\n", RTK_NI_TEST_TX_WARN);
	seq_printf(seq, "RTK_NI_TEST_OTHERS\t\t0x%08x\n", RTK_NI_TEST_OTHERS);
	
	return (0);
}

static int dbg_level_write(struct file *filp, char *buf, size_t count, loff_t *offp)
{
	static struct rtk_ni_test_private *data;
	unsigned char tmpBuf[16] = {0};
	int len = (count > 15) ? 15 : count;
	data=PDE_DATA(file_inode(filp));
	if(!(data)){
		printk(KERN_INFO "Null data");
		return (0);
	}
	
	if (buf && !copy_from_user(tmpBuf, buf, len))
	{
		data->debug_level = simple_strtoul(tmpBuf, NULL, 16);
		printk("write debug_enable to 0x%08x\n", data->debug_level);
		return count;
	}
	return -EFAULT;
}

static int dbg_times_read(struct seq_file *seq, void *v) 
{
	seq_printf(seq, "[debug_times = %d times]\n", rtk_ni_test_priv.debug_times);
	return (0);
}

static int dbg_times_write(struct file *filp, char *buf, size_t count, loff_t *offp)
{
	static struct rtk_ni_test_private *data;
	unsigned char tmpBuf[16] = {0};
	int len = (count > 15) ? 15 : count;
	data=PDE_DATA(file_inode(filp));
	if(!(data)){
		printk(KERN_INFO "Null data");
		return (0);
	}
	
	if (buf && !copy_from_user(tmpBuf, buf, len))
	{
		data->debug_times = simple_strtoul(tmpBuf, NULL, 10);
		printk("write debug_times to %d times\n", data->debug_times);
		return count;
	}
	return -EFAULT;
}

static int rx_portmask_read(struct seq_file *seq, void *v) 
{
	seq_printf(seq, "[rx_portmask = 0x%08x]\n", rtk_ni_test_priv.rx_portmask);
	return (0);
}

static int rx_portmask_write(struct file *filp, char *buf, size_t count, loff_t *offp)
{
	static struct rtk_ni_test_private *data;
	unsigned char tmpBuf[16] = {0};
	int len = (count > 15) ? 15 : count;
	data=PDE_DATA(file_inode(filp));
	if(!(data)){
		printk(KERN_INFO "Null data");
		return (0);
	}
	
	if (buf && !copy_from_user(tmpBuf, buf, len))
	{
		data->rx_portmask = simple_strtoul(tmpBuf, NULL, 16);
		printk("write rx_portmask to 0x%08x\n", data->rx_portmask);
		return count;
	}
	return -EFAULT;
}

static int rx2tx_read(struct seq_file *seq, void *v) 
{
	seq_printf(seq, "[rx2tx = %d]\n", rtk_ni_test_priv.rx2tx);
	return (0);
}

static int rx2tx_write(struct file *filp, char *buf, size_t count, loff_t *offp)
{
	static struct rtk_ni_test_private *data;
	unsigned char tmpBuf[16] = {0};
	int len = (count > 15) ? 15 : count;
	data=PDE_DATA(file_inode(filp));
	if(!(data)){
		printk(KERN_INFO "Null data");
		return (0);
	}
	
	if (buf && !copy_from_user(tmpBuf, buf, len))
	{
		data->rx2tx = simple_strtoul(tmpBuf, NULL, 10);
		printk("write rx2tx to %d\n", data->rx2tx);
		return count;
	}
	return -EFAULT;
}

static int rx2txl34csreset_read(struct seq_file *seq, void *v) 
{
	seq_printf(seq, "[rx2txl34csreset = %d]\n", rtk_ni_test_priv.rx2txl34csreset);
	return (0);
}

static int rx2txl34csreset_write(struct file *filp, char *buf, size_t count, loff_t *offp)
{
	static struct rtk_ni_test_private *data;
	unsigned char tmpBuf[16] = {0};
	int len = (count > 15) ? 15 : count;
	data=PDE_DATA(file_inode(filp));
	if(!(data)){
		printk(KERN_INFO "Null data");
		return (0);
	}
	
	if (buf && !copy_from_user(tmpBuf, buf, len))
	{
		data->rx2txl34csreset = simple_strtoul(tmpBuf, NULL, 10);
		printk("write rx2txl34csreset to %d\n", data->rx2txl34csreset);
		return count;
	}
	return -EFAULT;
}

static int local2tx_build_ethernet(rtk_ni_test_local2tx_t *local2tx_p, struct sk_buff *skb, int *current_ptr)
{
	//DA
	if(local2tx_p->flag&RTK_NI_TEST_LOCAL2TX_FLAG_DA)
	{
		TX_TRACE("RTK_NI_TEST_LOCAL2TX_FLAG_DA\n");
		memcpy(skb->data+(*current_ptr), &local2tx_p->da[0], sizeof(local2tx_p->da));
		(*current_ptr) += sizeof(local2tx_p->da);
	}
	else
	{
		skb->data[(*current_ptr)++] = 0x00;
		skb->data[(*current_ptr)++] = 0x11;
		skb->data[(*current_ptr)++] = 0x11;
		skb->data[(*current_ptr)++] = 0x11;
		skb->data[(*current_ptr)++] = 0x11;
		skb->data[(*current_ptr)++] = 0x11;
	}
	//SA
	if(local2tx_p->flag&RTK_NI_TEST_LOCAL2TX_FLAG_SA)
	{
		TX_TRACE("RTK_NI_TEST_LOCAL2TX_FLAG_SA\n");
		memcpy(skb->data+(*current_ptr), &local2tx_p->sa[0], sizeof(local2tx_p->sa));
		(*current_ptr) += sizeof(local2tx_p->da);
	}
	else
	{
		skb->data[(*current_ptr)++] = 0x00;
		skb->data[(*current_ptr)++] = 0x22;
		skb->data[(*current_ptr)++] = 0x22;
		skb->data[(*current_ptr)++] = 0x22;
		skb->data[(*current_ptr)++] = 0x22;
		skb->data[(*current_ptr)++] = 0x22;
	}
	//SVLAN
	if(local2tx_p->flag&RTK_NI_TEST_LOCAL2TX_FLAG_SVLAN)
	{
		TX_TRACE("RTK_NI_TEST_LOCAL2TX_FLAG_SVLAN\n");
		*((unsigned short *) (skb->data+(*current_ptr))) = htons(0x88a8);
		(*current_ptr) += 2;
		if(local2tx_p->flag&RTK_NI_TEST_LOCAL2TX_FLAG_SVLAN_PRI)
		{
			if(local2tx_p->flag&RTK_NI_TEST_LOCAL2TX_FLAG_SVLAN_VID)
			{
				skb->data[(*current_ptr)++] = (local2tx_p->svlan_pri<<5)|((local2tx_p->svlan_vid&0xf00)>>8);
			}
			else
				skb->data[(*current_ptr)++] = (local2tx_p->svlan_pri<<5);
		}
		else
			(*current_ptr)++;
		if(local2tx_p->flag&RTK_NI_TEST_LOCAL2TX_FLAG_SVLAN_VID)
		{
			skb->data[(*current_ptr)++] = (local2tx_p->svlan_vid&0xff);
		}
		else
			(*current_ptr)++;
	}
	//CVLAN
	if(local2tx_p->flag&RTK_NI_TEST_LOCAL2TX_FLAG_CVLAN)
	{
		TX_TRACE("RTK_NI_TEST_LOCAL2TX_FLAG_CVLAN\n");
		*((unsigned short *) (skb->data+(*current_ptr))) = htons(0x8100);
		(*current_ptr) += 2;
		if(local2tx_p->flag&RTK_NI_TEST_LOCAL2TX_FLAG_CVLAN_PRI)
		{
			if(local2tx_p->flag&RTK_NI_TEST_LOCAL2TX_FLAG_CVLAN_VID)
			{
				skb->data[(*current_ptr)++] = (local2tx_p->cvlan_pri<<5)|((local2tx_p->cvlan_vid&0xf00)>>8);
			}
			else
				skb->data[(*current_ptr)++] = (local2tx_p->cvlan_pri<<5);
		}
		else
			(*current_ptr)++;
		if(local2tx_p->flag&RTK_NI_TEST_LOCAL2TX_FLAG_CVLAN_VID)
		{
			skb->data[(*current_ptr)++] = (local2tx_p->cvlan_vid&0xff);
		}
		else
			(*current_ptr)++;
	}
	//Ethertype
	if(local2tx_p->flag&RTK_NI_TEST_LOCAL2TX_FLAG_PPPOE)
	{
		TX_TRACE("RTK_NI_TEST_LOCAL2TX_FLAG_PPPOE\n");
		*((unsigned short *) (skb->data+(*current_ptr))) = htons(ETH_P_PPP_SES);
	}
	else if(local2tx_p->flag&RTK_NI_TEST_LOCAL2TX_FLAG_IPVER
		&& (local2tx_p->ipver == 4 || local2tx_p->ipver == 6))
	{
		TX_TRACE("RTK_NI_TEST_LOCAL2TX_FLAG_IPVER\n");
		if(local2tx_p->ipver == 4)
			*((unsigned short *) (skb->data+(*current_ptr))) = htons(ETH_P_IP);
		else
			*((unsigned short *) (skb->data+(*current_ptr))) = htons(ETH_P_IPV6);
	}
	else if(local2tx_p->flag&RTK_NI_TEST_LOCAL2TX_FLAG_ETHERTYPE)
	{
		TX_TRACE("RTK_NI_TEST_LOCAL2TX_FLAG_ETHERTYPE\n");
		*((unsigned short *) (skb->data+(*current_ptr))) = htons(local2tx_p->ethertype);
	}
	else
	{
		TX_TRACE("DEFAULT_ETHERTYPE_0x0800\n");
		*((unsigned short *) (skb->data+(*current_ptr))) = htons(ETH_P_IP);
	}
	(*current_ptr) += sizeof(local2tx_p->ethertype);
	skb->protocol = local2tx_p->ethertype;
	
	return (0);
}

static int local2tx_build_pppoe(rtk_ni_test_local2tx_t *local2tx_p, struct sk_buff *skb, int *current_ptr)
{
	if(local2tx_p->flag&RTK_NI_TEST_LOCAL2TX_FLAG_PPPOE)
	{
		TX_TRACE("RTK_NI_TEST_LOCAL2TX_FLAG_PPPOE\n");
		local2tx_p->pppoehdr = (skb->data+(*current_ptr));
		local2tx_p->ppphdr = &(rtk_ni_test_priv.local2tx.pppoehdr->tag);
		local2tx_p->pppoehdr->ver = 0x1;
		local2tx_p->pppoehdr->type = 0x1;
		local2tx_p->pppoehdr->code = 0x0;
		local2tx_p->pppoehdr->sid = htons(0x22);
		if(local2tx_p->flag&RTK_NI_TEST_LOCAL2TX_FLAG_PPPOE_HDR_LEN)
			local2tx_p->pppoehdr->length = local2tx_p->pppoe_hdr_len;
		else
		local2tx_p->pppoehdr->length = htons(local2tx_p->frame_len - ((*current_ptr) + sizeof(struct pppoe_hdr)));
		if(local2tx_p->flag&RTK_NI_TEST_LOCAL2TX_FLAG_IPVER)
		{
			if(local2tx_p->ipver == 4)
				local2tx_p->ppphdr->ppp_proto = htons(PPP_IP);
			else if(local2tx_p->ipver == 6)
				local2tx_p->ppphdr->ppp_proto = htons(PPP_IPV6);
		}
		(*current_ptr) += (sizeof(struct pppoe_hdr) + sizeof(struct rtk_ni_test_ppp_header_t));
	}

	return (0);
}

static int local2tx_build_network_layer(rtk_ni_test_local2tx_t *local2tx_p, struct sk_buff *skb, int *current_ptr)
{
	int i;
	
	if(local2tx_p->flag&RTK_NI_TEST_LOCAL2TX_FLAG_IPVER)
	{
		TX_TRACE("RTK_NI_TEST_LOCAL2TX_FLAG_IPVER\n");
		if(!(local2tx_p->flag&RTK_NI_TEST_LOCAL2TX_FLAG_L3CS_HW_OFFLOAD_DISABLE))
		{
			TX_TRACE("!RTK_NI_TEST_LOCAL2TX_FLAG_L3CS_HW_OFFLOAD_DISABLE\n");
			//skb->network_header = (skb->data+(*current_ptr)) - skb->head;
			skb_set_network_header(skb, (*current_ptr));
			skb->ip_summed = CHECKSUM_COMPLETE;
		}
		if(local2tx_p->ipver == 4)
		{
			local2tx_p->iphdr = (skb->data+(*current_ptr));
			local2tx_p->iphdr->version = 4;
			local2tx_p->iphdr->ihl = 5;
			if(local2tx_p->flag&RTK_NI_TEST_LOCAL2TX_FLAG_IPV4_TOTAL_LENGTH)
			{
				TX_TRACE("RTK_NI_TEST_LOCAL2TX_FLAG_IPV4_TOTAL_LENGTH\n");
				local2tx_p->iphdr->tot_len = htons(local2tx_p->ipv4_total_length);
			}
			else
			{
				local2tx_p->iphdr->tot_len = htons(local2tx_p->frame_len - (*current_ptr));
			}
			if(local2tx_p->flag&RTK_NI_TEST_LOCAL2TX_FLAG_IPV4_FLAGS_OFFSET)
			{
				TX_TRACE("RTK_NI_TEST_LOCAL2TX_FLAG_IPV4_FLAGS_OFFSET\n");
				local2tx_p->iphdr->frag_off = htons(local2tx_p->ipv4_flags_offset);
			}
			local2tx_p->iphdr->ttl = 64;
			if(local2tx_p->flag&RTK_NI_TEST_LOCAL2TX_FLAG_L4PROTO)
				local2tx_p->iphdr->protocol = local2tx_p->l4proto;
			local2tx_p->iphdr->check = 0;
			if(local2tx_p->flag&RTK_NI_TEST_LOCAL2TX_FLAG_IPV4_SIP)
			{
				TX_TRACE("RTK_NI_TEST_LOCAL2TX_FLAG_IPV4_SIP\n");
				local2tx_p->iphdr->saddr = local2tx_p->ipv4_sip;
			}
			if(local2tx_p->flag&RTK_NI_TEST_LOCAL2TX_FLAG_IPV4_DIP)
			{
				TX_TRACE("RTK_NI_TEST_LOCAL2TX_FLAG_IPV4_DIP\n");
				local2tx_p->iphdr->daddr = local2tx_p->ipv4_dip;
			}
			(*current_ptr) += sizeof(struct iphdr);
			if(local2tx_p->flag&RTK_NI_TEST_LOCAL2TX_FLAG_IPV4_OPTION_TYPE
				&& local2tx_p->flag&RTK_NI_TEST_LOCAL2TX_FLAG_IPV4_OPTION_LENGTH)
			{
				TX_TRACE("RTK_NI_TEST_LOCAL2TX_FLAG_IPV4_OPTION_TYPE\n");
				TX_TRACE("RTK_NI_TEST_LOCAL2TX_FLAG_IPV4_OPTION_LENGTH\n");
				local2tx_p->ipopt = (skb->data+(*current_ptr));
				local2tx_p->ipopt->type = local2tx_p->ipv4_option_type;
				local2tx_p->ipopt->length = local2tx_p->ipv4_option_length;
				local2tx_p->iphdr->ihl += (local2tx_p->ipv4_option_length/4);
				(*current_ptr) += local2tx_p->ipv4_option_length;
			}
		}
		else if(local2tx_p->ipver == 6)
		{
			local2tx_p->ipv6hdr = (skb->data+(*current_ptr));
			local2tx_p->ipv6hdr->version = 6;
			if(local2tx_p->flag&RTK_NI_TEST_LOCAL2TX_FLAG_IPV6_PAYLOAD_LENGTH)
			{
				TX_TRACE("RTK_NI_TEST_LOCAL2TX_FLAG_IPV6_PAYLOAD_LENGTH\n");
				local2tx_p->ipv6hdr->payload_len = htons(local2tx_p->ipv6_payload_length);
			}
			else
			{
			local2tx_p->ipv6hdr->payload_len = htons(local2tx_p->frame_len - ((*current_ptr) + sizeof(struct ipv6hdr)));
			}

			if(local2tx_p->flag&RTK_NI_TEST_LOCAL2TX_FLAG_IPV6_NEXTHOP)
			{
				local2tx_p->ipv6hdr->hop_limit = local2tx_p->ipv6_nexthop;
			}
			else
			{
				local2tx_p->ipv6hdr->hop_limit = 255;
			}
			if(local2tx_p->flag&RTK_NI_TEST_LOCAL2TX_FLAG_IPV6_SIP)
			{
				TX_TRACE("RTK_NI_TEST_LOCAL2TX_FLAG_IPV6_SIP\n");
				memcpy(&(local2tx_p->ipv6hdr->saddr), &local2tx_p->ipv6_sip[0], 16);
			}
			if(local2tx_p->flag&RTK_NI_TEST_LOCAL2TX_FLAG_IPV6_DIP)
			{
				TX_TRACE("RTK_NI_TEST_LOCAL2TX_FLAG_IPV6_DIP\n");
				memcpy(&(local2tx_p->ipv6hdr->daddr), &local2tx_p->ipv6_dip[0], 16);
			}
			(*current_ptr) += sizeof(struct ipv6hdr);
			if(local2tx_p->flag&RTK_NI_TEST_LOCAL2TX_FLAG_IPV6_EXTENSION_HDR_NUM)
			{
				TX_TRACE("RTK_NI_TEST_LOCAL2TX_FLAG_IPV6_EXTENSION_HDR_NUM\n");
				struct rtk_ni_test_ipv6_extension_header_t *ip6_ext_hdr_p;
				local2tx_p->ipv6hdr->nexthdr=local2tx_p->ipv6_extension_header_type[0];
				for(i=0 ; i<local2tx_p->ipv6_extension_header_num ; i++)
				{	
					ip6_ext_hdr_p = (skb->data+(*current_ptr));
					if(i != local2tx_p->ipv6_extension_header_num-1)
						ip6_ext_hdr_p->type = local2tx_p->ipv6_extension_header_type[i+1];
					else if(local2tx_p->flag&RTK_NI_TEST_LOCAL2TX_FLAG_L4PROTO && local2tx_p->l4proto)
						ip6_ext_hdr_p->type = local2tx_p->l4proto;
					ip6_ext_hdr_p->length = local2tx_p->ipv6_extension_header_length[i];
					(*current_ptr) += sizeof(struct rtk_ni_test_ipv6_extension_header_t)+(local2tx_p->ipv6_extension_header_length[i]*8);
				}
			}
			else if(local2tx_p->flag&RTK_NI_TEST_LOCAL2TX_FLAG_L4PROTO && local2tx_p->l4proto)
			{
				local2tx_p->ipv6hdr->nexthdr = local2tx_p->l4proto;
			}

		}

		// Calculate & save L3CS
		if(local2tx_p->iphdr)
			local2tx_p->l3cs_answer = ip_fast_csum((char *) local2tx_p->iphdr, local2tx_p->iphdr->ihl);
	}

	return (0);
}

static int local2tx_build_transport_layer(rtk_ni_test_local2tx_t *local2tx_p, struct sk_buff *skb, int *current_ptr)
{
	unsigned char	*icmpv6_option;
	
	if(local2tx_p->flag&RTK_NI_TEST_LOCAL2TX_FLAG_L4PROTO)
	{
		TX_TRACE("RTK_NI_TEST_LOCAL2TX_FLAG_L4PROTO\n");
		//skb->transport_header = (skb->data+(*current_ptr)) - skb->head;
		skb_set_transport_header(skb, (*current_ptr));
		switch(local2tx_p->l4proto)
		{
			case RTK_NI_TEST_L4PROTO_TCP:				
				TX_TRACE("RTK_NI_TEST_L4PROTO_TCP\n");
				local2tx_p->tcphdr = (skb->data+(*current_ptr));
				local2tx_p->tcphdr->source = htons(1000);
				local2tx_p->tcphdr->dest = htons(2000);
				local2tx_p->tcphdr->seq = htonl(6666);
				local2tx_p->tcphdr->ack_seq = htonl(7777);
				if(local2tx_p->flag&RTK_NI_TEST_LOCAL2TX_FLAG_L4PROTO_TCP_DATA_OFFSET)
					local2tx_p->tcphdr->doff = local2tx_p->l4proto_tcp_data_offset;
				else
					local2tx_p->tcphdr->doff = 5;
				if(local2tx_p->flag&RTK_NI_TEST_LOCAL2TX_FLAG_L4PROTO_TCP_FLAG)
				{
					if(local2tx_p->l4proto_tcp_flag&(1<<RTK_NI_TEST_L4PROTO_TCP_FLAG_CWR))
						local2tx_p->tcphdr->cwr = 1;
					if(local2tx_p->l4proto_tcp_flag&(1<<RTK_NI_TEST_L4PROTO_TCP_FLAG_ECE))
						local2tx_p->tcphdr->ece = 1;
					if(local2tx_p->l4proto_tcp_flag&(1<<RTK_NI_TEST_L4PROTO_TCP_FLAG_URG))
						local2tx_p->tcphdr->urg = 1;
					if(local2tx_p->l4proto_tcp_flag&(1<<RTK_NI_TEST_L4PROTO_TCP_FLAG_ACK))
						local2tx_p->tcphdr->ack = 1;
					if(local2tx_p->l4proto_tcp_flag&(1<<RTK_NI_TEST_L4PROTO_TCP_FLAG_PSH))
						local2tx_p->tcphdr->psh = 1;
					if(local2tx_p->l4proto_tcp_flag&(1<<RTK_NI_TEST_L4PROTO_TCP_FLAG_RST))
						local2tx_p->tcphdr->rst = 1;
					if(local2tx_p->l4proto_tcp_flag&(1<<RTK_NI_TEST_L4PROTO_TCP_FLAG_SYN))
						local2tx_p->tcphdr->syn = 1;
					if(local2tx_p->l4proto_tcp_flag&(1<<RTK_NI_TEST_L4PROTO_TCP_FLAG_FIN))
						local2tx_p->tcphdr->fin = 1;
				}
				else
				{
					local2tx_p->tcphdr->fin = 0;
					local2tx_p->tcphdr->syn = 0;
					local2tx_p->tcphdr->rst = 0;
					local2tx_p->tcphdr->psh = 0;
					local2tx_p->tcphdr->ack = 1;
					local2tx_p->tcphdr->urg = 0;
					local2tx_p->tcphdr->ece = 0;
					local2tx_p->tcphdr->cwr = 0;
				}
				local2tx_p->tcphdr->window = htons(3592);
				local2tx_p->tcphdr->check = htons(0);
				local2tx_p->tcphdr->urg_ptr = htons(0);
				(*current_ptr) += sizeof(struct tcphdr);
				break;
			case RTK_NI_TEST_L4PROTO_UDP:
				TX_TRACE("RTK_NI_TEST_L4PROTO_UDP\n");
				local2tx_p->udphdr = (skb->data+(*current_ptr));
				local2tx_p->udphdr->source = htons(0);
				local2tx_p->udphdr->dest = htons(0);
				if(local2tx_p->flag&RTK_NI_TEST_LOCAL2TX_FLAG_L4PROTO_UDP_LENGTH)
					local2tx_p->udphdr->len = local2tx_p->l4proto_udp_length;
				else
					local2tx_p->udphdr->len = htons(local2tx_p->frame_len - (*current_ptr));
				
				if(!(local2tx_p->flag&RTK_NI_TEST_LOCAL2TX_FLAG_L4CS_HW_OFFLOAD_DISABLE))
				{
					TX_TRACE("RTK_NI_TEST_LOCAL2TX_FLAG_L4CS_HW_OFFLOAD_DISABLE\n");
					local2tx_p->udphdr->check = htons(0x1111); // NI driver tuggle udp_en only when check != 0
				}
				else
				{
					local2tx_p->udphdr->check = htons(0);
				}
				
				(*current_ptr) += sizeof(struct udphdr);
				break;
			case RTK_NI_TEST_L4PROTO_ICMP:
				TX_TRACE("RTK_NI_TEST_L4PROTO_ICMP\n");
				local2tx_p->icmphdr = (skb->data+(*current_ptr));
				local2tx_p->icmphdr->type = 8;
				local2tx_p->icmphdr->code = 0;
				local2tx_p->icmphdr->checksum = htons(0);
				local2tx_p->icmphdr->un.echo.id = htons(0xa);
				local2tx_p->icmphdr->un.echo.sequence = htons(0xb);
				(*current_ptr) += sizeof(struct icmphdr);
				break;
			case RTK_NI_TEST_L4PROTO_ICMPV6:				
				TX_TRACE("RTK_NI_TEST_L4PROTO_ICMPV6\n");
				local2tx_p->icmp6hdr = (skb->data+(*current_ptr));
				local2tx_p->icmp6hdr->icmp6_type = 133;
				local2tx_p->icmp6hdr->icmp6_code = 0;
				local2tx_p->icmp6hdr->icmp6_cksum = htons(0);
				local2tx_p->icmp6hdr->icmp6_dataun.un_data32[0] = 0;
				(*current_ptr) += sizeof(struct icmp6hdr);
				icmpv6_option = (skb->data+(*current_ptr));
				*(icmpv6_option+0) = 0x1;*(icmpv6_option+1) = 0x1;
				*(icmpv6_option+2) = 0x0;*(icmpv6_option+3) = 0x1;
				*(icmpv6_option+4) = 0x1;*(icmpv6_option+5) = 0x1;
				*(icmpv6_option+6) = 0x1;*(icmpv6_option+7) = 0x1;
				(*current_ptr) += 8;
				/*if
((*current_ptr)+8 <= local2tx_p->frame_len)
					(*current_ptr) += 8;
				local2tx_p->frame_len = (*current_ptr);*/		
				break;
			case RTK_NI_TEST_L4PROTO_IGMP:
				TX_TRACE("RTK_NI_TEST_L4PROTO_IGMP\n");
				local2tx_p->igmphdr = (skb->data+(*current_ptr));
				local2tx_p->igmphdr->type = 0x16;
				local2tx_p->igmphdr->code = 0x0;
				local2tx_p->igmphdr->csum = htons(0);
				local2tx_p->igmphdr->group = in_aton("234.2.3.4");
				(*current_ptr) += sizeof(struct igmphdr);		
				break;
			default:
				break;
		}
	}
	return (0);
}

static int local2tx_build_fragmentation(rtk_ni_test_local2tx_t *local2tx_p, struct sk_buff *skb, int *current_ptr)
{
	unsigned int remain_frame_len = skb->len;
	unsigned int current_frame_offset = 0;
	unsigned int total_buffer_len = 0;
	int i, datalen;
	
	if(local2tx_p->flag&RTK_NI_TEST_LOCAL2TX_FLAG_NR_FRAGS)
	{
		TX_TRACE("RTK_NI_TEST_LOCAL2TX_FLAG_NR_FRAGS\n");

		for(i=0 ; i<(local2tx_p->nr_frags-1) ; i++)
		{
			if(i==0)
			{
				total_buffer_len += local2tx_p->frag0_size;
			}
			else
			{
				total_buffer_len += local2tx_p->frags[i-1].size;
			}
		}

		if(total_buffer_len >= skb->len)
		{
			printk("%s-%d: ERROR: test case error ? (nr_frags=%d, total_buffer_len=%d, skb->len=%d)\n", __func__, __LINE__, local2tx_p->nr_frags, total_buffer_len, skb->len);
			return (-1);
		}
		
		skb_shinfo(skb)->nr_frags = (local2tx_p->nr_frags-1);
		for(i=0 ; i<local2tx_p->nr_frags ; i++)
		{
			if(i==0)
			{
				skb->data_len = local2tx_p->frame_len - local2tx_p->frag0_size;
				remain_frame_len -= local2tx_p->frag0_size;
				TX_TRACE("RTK_NI_TEST_LOCAL2TX_FLAG_NR_FRAGS[0]=%d\n", local2tx_p->frag0_size);
				TX_TRACE("RTK_NI_TEST_LOCAL2TX_FLAG_NR_FRAGS_d[0]=%p\n", skb->data);
			}
			else
			{
				if(i==(local2tx_p->nr_frags-1))
				{
					datalen = remain_frame_len;
					skb_frag_size_set(&skb_shinfo(skb)->frags[i-1], datalen);
					TX_TRACE("RTK_NI_TEST_LOCAL2TX_FLAG_NR_FRAGS[%d]=%d\n", i, datalen);
				}
				else
				{
					datalen = local2tx_p->frags[i-1].size;
					skb_frag_size_set(&skb_shinfo(skb)->frags[i-1], datalen);
					remain_frame_len -= datalen;
					TX_TRACE("RTK_NI_TEST_LOCAL2TX_FLAG_NR_FRAGS[%d]=%d\n", i, datalen);
				}

				int node = numa_node_id();
				local2tx_p->page = alloc_pages_node(node, GFP_KERNEL | __GFP_ZERO, 0);
				if (!local2tx_p->page)
				{
					printk("%s-%d: ERROR: alloc_pages_node FAIL.\n", __func__, __LINE__);
					return (-1);
				}
				if(i==1)
				{
					get_page(local2tx_p->page);
					skb_frag_set_page(skb, (i-1), local2tx_p->page);
					current_frame_offset += local2tx_p->frag0_size;
					memcpy(page_address(local2tx_p->page), (skb->data + current_frame_offset), skb_shinfo(skb)->frags[i-1].size);
					TX_TRACE("RTK_NI_TEST_LOCAL2TX_FLAG_NR_FRAGS_d[%d]=%p (offset=%d)\n", i, page_address(local2tx_p->page), current_frame_offset);
					if (rtk_ni_test_priv.debug_level&RTK_NI_TEST_SKB_TX && rtk_ni_test_priv.debug_times)
					{
						memDump(page_address(local2tx_p->page), (skb_shinfo(skb)->frags[i-1].size > NUM2PRINT)?NUM2PRINT : skb_shinfo(skb)->frags[i-1].size, "", RTK_NI_TEST_MEM_DUMP_FORMAT_ALL);
					}
				}
				else if(i != (local2tx_p->nr_frags-1))
				{
					get_page(local2tx_p->page);
					skb_frag_set_page(skb, (i-1), local2tx_p->page);
					current_frame_offset += skb_shinfo(skb)->frags[i-2].size;
					memcpy(page_address(local2tx_p->page), (skb->data + current_frame_offset), skb_shinfo(skb)->frags[i-1].size);
					TX_TRACE("RTK_NI_TEST_LOCAL2TX_FLAG_NR_FRAGS_d[%d]=%p (offset=%d)\n", i, page_address(local2tx_p->page), current_frame_offset);
					if (rtk_ni_test_priv.debug_level&RTK_NI_TEST_SKB_TX && rtk_ni_test_priv.debug_times)
					{
						memDump(page_address(local2tx_p->page), (skb_shinfo(skb)->frags[i-1].size > NUM2PRINT)?NUM2PRINT : skb_shinfo(skb)->frags[i-1].size, "", RTK_NI_TEST_MEM_DUMP_FORMAT_ALL);
					}
				}
				else
				{
					get_page(local2tx_p->page);
					skb_frag_set_page(skb, (i-1), local2tx_p->page);
					current_frame_offset = (skb->len - remain_frame_len);
					memcpy(page_address(local2tx_p->page), (skb->data + current_frame_offset), skb_shinfo(skb)->frags[i-1].size);
					TX_TRACE("RTK_NI_TEST_LOCAL2TX_FLAG_NR_FRAGS_d[%d]=%p (offset=%d)\n", i, page_address(local2tx_p->page), current_frame_offset);
					if (rtk_ni_test_priv.debug_level&RTK_NI_TEST_SKB_TX && rtk_ni_test_priv.debug_times)
					{
						memDump(page_address(local2tx_p->page), (skb_shinfo(skb)->frags[i-1].size > NUM2PRINT)?NUM2PRINT : skb_shinfo(skb)->frags[i-1].size, "", RTK_NI_TEST_MEM_DUMP_FORMAT_ALL);
					}
				}
				skb_shinfo(skb)->frags[i-1].page_offset = 0;
			}
		}
	}
	
	return (0);
}

static int local2tx_calculate_and_save_l4cs(rtk_ni_test_local2tx_t *local2tx_p, struct sk_buff *skb)
{
	__wsum csum = 0;
	if(local2tx_p->tcphdr || local2tx_p->udphdr 
|| local2tx_p->icmphdr || local2tx_p->icmp6hdr || local2tx_p->igmphdr)
	{
		int offset = skb_transport_offset(skb);	
		unsigned short temp_l4cs;
		int hlen = skb->len - offset;
		struct in6_addr *saddr6;
		struct in6_addr *daddr6;
		__be32	saddr;
		__be32	daddr;

		if(local2tx_p->tcphdr)
		{
			if(local2tx_p->ipver == 4)
			{
				saddr = local2tx_p->iphdr->saddr;
				daddr = local2tx_p->iphdr->daddr;
				temp_l4cs = ntohs(local2tx_p->tcphdr->check);
				local2tx_p->tcphdr->check = htons(0);
				csum = skb_checksum(skb, offset, hlen, 0);
				local2tx_p->l4cs_answer = csum_tcpudp_magic(saddr, daddr,
								hlen, IPPROTO_TCP, csum);
				local2tx_p->tcphdr->check = htons(temp_l4cs);
			}
			else if(local2tx_p->ipver == 6)
			{
				saddr6 = &(local2tx_p->ipv6hdr->saddr);
				daddr6 = &(local2tx_p->ipv6hdr->daddr);
				temp_l4cs = ntohs(local2tx_p->tcphdr->check);
				local2tx_p->tcphdr->check = htons(0);
				csum = skb_checksum(skb, offset, hlen, 0);
				local2tx_p->l4cs_answer = csum_ipv6_magic(saddr6, daddr6,
						  hlen, IPPROTO_TCP, csum);
				local2tx_p->tcphdr->check = htons(temp_l4cs);
			}
		}
		else if(local2tx_p->udphdr)
		{
			int len;
			len = ntohs(local2tx_p->udphdr->len);
			
			if(local2tx_p->ipver == 4)
			{
				struct sk_buff *frags;
				skb_walk_frags(skb, frags) {
					csum = csum_add(csum, frags->csum);
					hlen -= frags->len;
				}
				saddr = local2tx_p->iphdr->saddr;
				daddr = local2tx_p->iphdr->daddr;
				temp_l4cs = ntohs(local2tx_p->udphdr->check);
				local2tx_p->udphdr->check = htons(0);
				csum = skb_checksum(skb, offset, hlen, 0);
				local2tx_p->l4cs_answer = udp_v4_check(len, saddr, daddr, csum);
				local2tx_p->udphdr->check = htons(temp_l4cs);
			}
			else if(local2tx_p->ipver == 6)
			{
				saddr6 = &(local2tx_p->ipv6hdr->saddr);
				daddr6 = &(local2tx_p->ipv6hdr->daddr);
				temp_l4cs = ntohs(local2tx_p->udphdr->check);
				local2tx_p->udphdr->check = htons(0);
				csum = skb_checksum(skb, offset, hlen, 0);
				local2tx_p->l4cs_answer = udp_v6_check(len, saddr6, daddr6, csum);
				local2tx_p->udphdr->check = htons(temp_l4cs);
			}
		}
		else if(local2tx_p->icmphdr)
		{
			csum = csum_partial((void *)local2tx_p->icmphdr, (skb->len-offset), csum);
			local2tx_p->l4cs_answer = csum_fold(csum);
		}
		else if(local2tx_p->icmp6hdr && local2tx_p->ipver == 6)
		{
			// TODO: still have some issue here
			saddr6 = &(local2tx_p->ipv6hdr->saddr);
			daddr6 = &(local2tx_p->ipv6hdr->daddr);
			temp_l4cs = ntohs(local2tx_p->icmp6hdr->icmp6_cksum);
			local2tx_p->icmp6hdr->icmp6_cksum = 0;
			csum = csum_partial(local2tx_p->icmp6hdr, sizeof(struct icmp6hdr), csum);
			local2tx_p->l4cs_answer = csum_ipv6_magic(saddr6, daddr6,
								  hlen, IPPROTO_ICMPV6, csum);
			local2tx_p->icmp6hdr->icmp6_cksum = htons(temp_l4cs);
		}
		else if(local2tx_p->igmphdr)
		{
			local2tx_p->l4cs_answer = ip_compute_csum((void *)local2tx_p->igmphdr, sizeof(struct igmphdr));
		}
	}

	return (0);
}

static struct sk_buff * local2tx_build_packet(rtk_ni_test_local2tx_t *local2tx_p)
{
	unsigned char rdmPayload;
	struct sk_buff *skb = NULL;	
	unsigned int payload_data;
	int current_ptr;
	int i;
	struct file *f;
	mm_segment_t old_fs;
	ssize_t ret;
	loff_t pos = 0;
	unsigned char buf[4];
	
	skb = dev_alloc_skb(local2tx_p->frame_len);
	if(skb == NULL)
		return NULL;

	if(local2tx_p->load_local_pkt == 1)
	{
		current_ptr = 0;
		memset(skb->data, 0, local2tx_p->frame_len);

		old_fs = get_fs();//Save the current FS segment
		set_fs(get_ds());
		f=filp_open("/tmp/lanpkt",O_RDONLY ,0644);
		if(IS_ERR(f))
		{
			printk("can't open /tmp/lanpkt\n");
		}
		else
		{
			while(1)
			{
				ret=vfs_read(f, (char *)buf, 3, &pos);
				if(ret>0)
				{
					f->f_pos = pos;
					if(simple_strtoul(buf,NULL,16) > 0xff)
					{
						printk("illegal byte %x\n",simple_strtoul(buf,NULL,16));
						break;
					}
					else
					{
					   skb->data[current_ptr++] = simple_strtoul(buf,NULL,16);
					}
					continue;
				}
				break;
			}

			filp_close(f, NULL);
		}

		set_fs(old_fs); //Reset to save fs

		skb_put(skb, local2tx_p->frame_len);
	}
	else
	{
		local2tx_p->pppoehdr = NULL;
		local2tx_p->ppphdr = NULL;
		local2tx_p->iphdr = NULL;
		local2tx_p->ipv6hdr = NULL;
		local2tx_p->l3cs_answer = 0;
		local2tx_p->l4cs_answer = 0;
		local2tx_p->crc_answer = 0;
		current_ptr = 0;
		memset(skb->data, 0, local2tx_p->frame_len);

		/*Ethernet*/
		local2tx_build_ethernet(local2tx_p, skb, &current_ptr);
		/*PPPoE*/
		local2tx_build_pppoe(local2tx_p, skb, &current_ptr);
		/*Network layer*/
		local2tx_build_network_layer(local2tx_p, skb, &current_ptr);
		/*Transport layer*/
		local2tx_build_transport_layer(local2tx_p, skb, &current_ptr);
		//Payload
		payload_data = 0;
		for(i=current_ptr ; i<local2tx_p->frame_len ; i++)
		{
			if (local2tx_p->payload_random_mode)
			{
				get_random_bytes(&rdmPayload, sizeof(rdmPayload));
				skb->data[current_ptr++] = (unsigned char)(rdmPayload&0xff);
			}
			else
				skb->data[current_ptr++] = (unsigned char)(payload_data&0xff);
			payload_data++;
		}

		skb_put(skb, local2tx_p->frame_len);

		/*Fragmentation*/
		local2tx_build_fragmentation(local2tx_p, skb, &current_ptr);

		// Calculate & save L4CS
		local2tx_calculate_and_save_l4cs(local2tx_p, skb);
	}
	
	return skb;
}

static int local2tx_read(struct seq_file *seq, void *v) 
{
	rtk_ni_test_local2tx_t *local2tx_p = &rtk_ni_test_priv.local2tx;
	int i;
	
	seq_printf(seq, "[count = %d]\n", local2tx_p->count);
	if(local2tx_p->flag&RTK_NI_TEST_LOCAL2TX_FLAG_FRAME_LEN)
	{
		seq_printf(seq, "frame_len=%d\n", local2tx_p->frame_len);
	}
	if(local2tx_p->flag&RTK_NI_TEST_LOCAL2TX_FLAG_SA)
	{
		seq_printf(seq, "sa=%02X:%02X:%02X:%02X:%02X:%02X\n", local2tx_p->sa[0], local2tx_p->sa[1], local2tx_p->sa[2], local2tx_p->sa[3], local2tx_p->sa[4], local2tx_p->sa[5]);
	}
	if(local2tx_p->flag&RTK_NI_TEST_LOCAL2TX_FLAG_DA)
	{
		seq_printf(seq, "da=%02X:%02X:%02X:%02X:%02X:%02X\n", local2tx_p->da[0], local2tx_p->da[1], local2tx_p->da[2], local2tx_p->da[3], local2tx_p->da[4], local2tx_p->da[5]);
	}
	if(local2tx_p->flag&RTK_NI_TEST_LOCAL2TX_FLAG_CVLAN)
	{
		seq_printf(seq, "cvlan\n");
	}
	if(local2tx_p->flag&RTK_NI_TEST_LOCAL2TX_FLAG_CVLAN_PRI)
	{
		seq_printf(seq, "cvlan_pri=%d\n", local2tx_p->cvlan_pri);
	}
	if(local2tx_p->flag&RTK_NI_TEST_LOCAL2TX_FLAG_CVLAN_VID)
	{
		seq_printf(seq, "cvlan_vid=%d\n", local2tx_p->cvlan_vid);
	}
	if(local2tx_p->flag&RTK_NI_TEST_LOCAL2TX_FLAG_SVLAN)
	{
		seq_printf(seq, "svlan\n");
	}
	if(local2tx_p->flag&RTK_NI_TEST_LOCAL2TX_FLAG_SVLAN_PRI)
	{
		seq_printf(seq, "svlan_pri=%d\n", local2tx_p->svlan_pri);
	}
	if(local2tx_p->flag&RTK_NI_TEST_LOCAL2TX_FLAG_SVLAN_VID)
	{
		seq_printf(seq, "svlan_vid=%d\n", local2tx_p->svlan_vid);
	}
	if(local2tx_p->flag&RTK_NI_TEST_LOCAL2TX_FLAG_ETHERTYPE)
	{
		seq_printf(seq, "ethertype=0x%04X\n", local2tx_p->ethertype);
	}
	if(local2tx_p->flag&RTK_NI_TEST_LOCAL2TX_FLAG_PPPOE)
	{
		seq_printf(seq, "pppoe\n");
		if(local2tx_p->flag&RTK_NI_TEST_LOCAL2TX_FLAG_PPPOE_HDR_LEN)
		{
			seq_printf(seq, "pppoe_hdr_len=%d\n", local2tx_p->pppoe_hdr_len);
		}
	}
	if(local2tx_p->flag&RTK_NI_TEST_LOCAL2TX_FLAG_IPVER)
	{
		seq_printf(seq, "ipver=%d\n", local2tx_p->ipver);
	}
	if(local2tx_p->flag&RTK_NI_TEST_LOCAL2TX_FLAG_IPV4_SIP)
	{
		seq_printf(seq, "ipv4_sip=%pI4\n", &(local2tx_p->ipv4_sip));
	}
	if(local2tx_p->flag&RTK_NI_TEST_LOCAL2TX_FLAG_IPV4_DIP)
	{
		seq_printf(seq, "ipv4_dip=%pI4\n", &(local2tx_p->ipv4_dip));
	}
	if(local2tx_p->flag&RTK_NI_TEST_LOCAL2TX_FLAG_IPV4_TOTAL_LENGTH)
	{
		seq_printf(seq, "ipv4_total_length=%d\n", local2tx_p->ipv4_total_length);
	}
	if(local2tx_p->flag&RTK_NI_TEST_LOCAL2TX_FLAG_IPV4_FLAGS_OFFSET)
	{
		seq_printf(seq, "ipv4_flags_offset=0x%04X (DF=%d MF=%d offset=%d)\n", local2tx_p->ipv4_flags_offset
			, rtk_ni_test_priv.local2tx.ipv4_flags_offset&(1<<14) ? 1:0, local2tx_p->ipv4_flags_offset&(1<<13) ? 1:0, local2tx_p->ipv4_flags_offset&0x1fff);
	}
	if(local2tx_p->flag&RTK_NI_TEST_LOCAL2TX_FLAG_IPV4_OPTION_TYPE)
	{
		seq_printf(seq, "ipv4_option_type=0x%02X\n", local2tx_p->ipv4_option_type);
	}
	if(local2tx_p->flag&RTK_NI_TEST_LOCAL2TX_FLAG_IPV4_OPTION_LENGTH)
	{
		seq_printf(seq, "ipv4_option_length=%d\n", local2tx_p->ipv4_option_length);
	}
	if(local2tx_p->flag&RTK_NI_TEST_LOCAL2TX_FLAG_IPV6_NEXTHOP)
	{
		seq_printf(seq, "ipv6_nexthop=%d\n", local2tx_p->ipv6_nexthop);
	}
	if(local2tx_p->flag&RTK_NI_TEST_LOCAL2TX_FLAG_IPV6_SIP)
	{
		seq_printf(seq, "ipv6_sip=%pI6\n", &(local2tx_p->ipv6_sip));
	}
	if(local2tx_p->flag&RTK_NI_TEST_LOCAL2TX_FLAG_IPV6_DIP)
	{
		seq_printf(seq, "ipv6_dip=%pI6\n", &(local2tx_p->ipv6_dip));
	}
	if(local2tx_p->flag&RTK_NI_TEST_LOCAL2TX_FLAG_IPV6_PAYLOAD_LENGTH)
	{
		seq_printf(seq, "ipv6_payload_length=%d\n", local2tx_p->ipv6_payload_length);
	}
	if(local2tx_p->flag&RTK_NI_TEST_LOCAL2TX_FLAG_IPV6_EXTENSION_HDR_NUM)
	{
		seq_printf(seq, "ipv6_extension_header_num=%d\n", local2tx_p->ipv6_extension_header_num);
		seq_printf(seq, "ipv6_extension_header_index=%d\n", local2tx_p->ipv6_extension_header_index);
		for(i=0 ; i<local2tx_p->ipv6_extension_header_num ; i++)
		{
			seq_printf(seq, "ipv6_extension_header_type[%d]=%d\n", i, local2tx_p->ipv6_extension_header_type[i]);
			seq_printf(seq, "ipv6_extension_header_length[%d]=%d\n", i, local2tx_p->ipv6_extension_header_length[i]);
		}
	}
	if(local2tx_p->flag&RTK_NI_TEST_LOCAL2TX_FLAG_L4PROTO)
	{
		seq_printf(seq, "l4proto=");
		if(local2tx_p->l4proto == RTK_NI_TEST_L4PROTO_TCP)
		{
			seq_printf(seq, "TCP\n");
			if(local2tx_p->flag&RTK_NI_TEST_LOCAL2TX_FLAG_L4PROTO_TCP_DATA_OFFSET)
			{
				seq_printf(seq, "l4proto_tcp_data_offset=%d \n", local2tx_p->l4proto_tcp_data_offset);
			}
			if(local2tx_p->flag&RTK_NI_TEST_LOCAL2TX_FLAG_L4PROTO_TCP_FLAG)
			{
				seq_printf(seq, "l4proto_tcp_flag=");
				if(local2tx_p->l4proto_tcp_flag&(1<<RTK_NI_TEST_L4PROTO_TCP_FLAG_CWR))
					seq_printf(seq, "CWR.");
				if(local2tx_p->l4proto_tcp_flag&(1<<RTK_NI_TEST_L4PROTO_TCP_FLAG_ECE))
					seq_printf(seq, "ECE.");
				if(local2tx_p->l4proto_tcp_flag&(1<<RTK_NI_TEST_L4PROTO_TCP_FLAG_URG))
					seq_printf(seq, "URG.");
				if(local2tx_p->l4proto_tcp_flag&(1<<RTK_NI_TEST_L4PROTO_TCP_FLAG_ACK))
					seq_printf(seq, "ACK.");
				if(local2tx_p->l4proto_tcp_flag&(1<<RTK_NI_TEST_L4PROTO_TCP_FLAG_PSH))
					seq_printf(seq, "PSH.");
				if(local2tx_p->l4proto_tcp_flag&(1<<RTK_NI_TEST_L4PROTO_TCP_FLAG_RST))
					seq_printf(seq, "RST.");
				if(local2tx_p->l4proto_tcp_flag&(1<<RTK_NI_TEST_L4PROTO_TCP_FLAG_SYN))
					seq_printf(seq, "SYN.");
				if(local2tx_p->l4proto_tcp_flag&(1<<RTK_NI_TEST_L4PROTO_TCP_FLAG_FIN))
					seq_printf(seq, "FIN.");
				seq_printf(seq, "\n");
			}
		}
		else if(local2tx_p->l4proto == RTK_NI_TEST_L4PROTO_UDP)
		{
			seq_printf(seq, "UDP\n");
			if(local2tx_p->flag&RTK_NI_TEST_LOCAL2TX_FLAG_L4PROTO_UDP_LENGTH)
			{
				seq_printf(seq, "l4proto_udp_length=%d \n", local2tx_p->l4proto_udp_length);
			}
		}
		else if(local2tx_p->l4proto == RTK_NI_TEST_L4PROTO_ICMP)
			seq_printf(seq, "ICMP\n");
		else if(local2tx_p->l4proto == RTK_NI_TEST_L4PROTO_ICMPV6)
			seq_printf(seq, "ICMPV6\n");
		else if(local2tx_p->l4proto == RTK_NI_TEST_L4PROTO_IGMP)
			seq_printf(seq, "IGMP\n");
		else
			seq_printf(seq, "<none>\n");
	}
	if(local2tx_p->flag&RTK_NI_TEST_LOCAL2TX_FLAG_L3CS_HW_OFFLOAD_DISABLE)
	{
		seq_printf(seq, "l3cs_hw_offload_disable\n");
	}
	if(local2tx_p->flag&RTK_NI_TEST_LOCAL2TX_FLAG_L4CS_HW_OFFLOAD_DISABLE)
	{
		seq_printf(seq, "l4cs_hw_offload_disable\n");
	}
	if(local2tx_p->flag&RTK_NI_TEST_LOCAL2TX_FLAG_NR_FRAGS)
	{
		seq_printf(seq, "nr_frags=%d\n", local2tx_p->nr_frags);
		for(i=0 ; i<local2tx_p->nr_frags ; i++)
		{
			if(i==0)
				seq_printf(seq, "frag[0]=%d\n", local2tx_p->frag0_size);
			else if(i != (local2tx_p->nr_frags-1))
				seq_printf(seq, "frag[%d]=%d\n", i, local2tx_p->frags[i-1].size);
			else
				seq_printf(seq, "frag[%d]=remain_length\n", i);
		}
	}
	if(local2tx_p->iphdr)
	{
		seq_printf(seq, "L3CS=%02X %02X\n", (ntohs(local2tx_p->l3cs_answer)&0xff00)>>8
			, (ntohs(local2tx_p->l3cs_answer)&0xff));
	}
	if(local2tx_p->tcphdr || local2tx_p->udphdr || local2tx_p->icmphdr || local2tx_p->icmp6hdr || local2tx_p->igmphdr)
	{
		seq_printf(seq, "L4CS=%02X %02X\n", (ntohs(local2tx_p->l4cs_answer)&0xff00)>>8
			, (ntohs(local2tx_p->l4cs_answer)&0xff));
	}
	seq_printf(seq, "frame_len_random_mode=%s\n", local2tx_p->frame_len_random_mode ? "Enabled":"Disabled");
	seq_printf(seq, "payload_random_mode=%s\n", local2tx_p->payload_random_mode ? "Enabled":"Disabled");
	return (0);
}

static int local2tx_write(struct file *filp, char *buf, size_t count, loff_t *offp)
{
	static struct rtk_ni_test_private *data;
	struct sk_buff *skb = NULL;
	char tmpbuf[64];
	char *strptr;
	char *fieldptr,*valueptr;
	unsigned long long value64;
	unsigned int value, value1, i,j;
	unsigned int rdmFrameLen = 0;

	data=PDE_DATA(file_inode(filp));
	if(!(data)){
		printk(KERN_INFO "Null data");
		return count;
	}

	if (buf && !copy_from_user(tmpbuf, buf, count)) {
		tmpbuf[count-1] = '\0';
		strptr=tmpbuf;
		fieldptr = strsep(&strptr," ");
		if(fieldptr == NULL)
		{
			goto errout;
		}

		if(!strcmp(fieldptr,"start"))
		{
			if (!data->local2tx.frame_len_random_mode)
			{
				TX_TRACE("start transmit packet %d times with frame_len %d.\n", data->local2tx.count, data->local2tx.frame_len);
			}
			for(i=0 ; i<data->local2tx.count ; i++)
			{
				if (data->local2tx.frame_len_random_mode)
				{
					get_random_bytes(&rdmFrameLen, sizeof(rdmFrameLen));
					data->local2tx.frame_len = 60 + (rdmFrameLen%1441);
					TX_TRACE("start transmit #%d packet with frame_len %d.\n", i, data->local2tx.frame_len);
				}
				if((skb = local2tx_build_packet(&data->local2tx)) == NULL)
				{
					printk("local2tx_build_packet FAIL.\n");
					goto errout;
				}
				if(i==0 && data->local2tx.load_local_pkt == 1)
				{
					for(j=0;j< data->local2tx.frame_len;j++)
					{
						printk("%02x ",skb->data[j]);
						if((i+1)%16 == 0)
							printk("\n");
					}
					printk("\n");
				}
				if(i==0 && data->local2tx.load_local_pkt == 2)
				{
					int current_ptr;
					mm_segment_t old_fs;
					struct file *f;
					ssize_t ret;
					loff_t pos = 0;
	
					memset(skb->data, 0, data->local2tx.frame_len);
					current_ptr = 0;

					old_fs = get_fs();//Save the current FS segment
					set_fs(get_ds());
					f=filp_open("/tmp/lanpkt",O_RDONLY ,0644);
					if(IS_ERR(f))
					{
						printk("can't open /tmp/lanpkt\n");
					}
					else
					{
						while(1 && current_ptr<data->local2tx.frame_len)
						{
							ret=vfs_read(f, (char *)buf, 3, &pos);
							if(ret>0)
							{
								f->f_pos = pos;
								if(simple_strtoul(buf,NULL,16) > 0xff)
								{
									printk("illegal byte %x\n",simple_strtoul(buf,NULL,16));
									break;
								}
								else
								{
								   skb->data[current_ptr++] = simple_strtoul(buf,NULL,16);
								}
								continue;
							}
							break;
						}

						filp_close(f, NULL);
					}

					set_fs(old_fs); //Reset to save fs
					
					for(j=0;j< data->local2tx.frame_len;j++)
					{
						printk("%02x ",skb->data[j]);
						if((i+1)%16 == 0)
							printk("\n");
					}
					printk("\n");
					//skb->ip_summed = CHECKSUM_NONE;
				}
				rtk_ni_test_start_xmit(skb);
			}
		}
		else if(!strcmp(fieldptr,"default"))
		{
			printk("set local2tx to default.\n");
			memset(&data->local2tx, 0, sizeof(rtk_ni_test_local2tx_t));
			data->local2tx.flag = 0;
		}
		else
		{
			valueptr = strsep(&strptr," ");
			if(valueptr == NULL)
			{
				goto errout;
			}

			if(!strcmp(fieldptr,"sw_id"))
			{
				value64 = simple_strtoll(valueptr, NULL, 0);
			}
			else
			{
				value = simple_strtol(valueptr, NULL, 0);
			}
			
			printk("set field: %s, value %s\n",fieldptr, valueptr);

			if(!strcmp(fieldptr,"count"))
			{
				data->local2tx.count = value;
			}
			else if(!strcmp(fieldptr,"frame_len"))
			{
#if 0
				if(value < 60)
				{
					printk("%s-%d: ERROR: should be >= 64\n", __func__, __LINE__);
					goto errout;
				}
#endif
				data->local2tx.frame_len = value;
				data->local2tx.flag |= RTK_NI_TEST_LOCAL2TX_FLAG_FRAME_LEN;
			}
			else if(!strcmp(fieldptr,"frame_len_random_mode"))
			{
				data->local2tx.frame_len_random_mode = value;
			}
			else if(!strcmp(fieldptr,"payload_random_mode"))
			{
				data->local2tx.payload_random_mode = value;
			}
			else if(!strcmp(fieldptr,"random_mode"))
			{
				data->local2tx.frame_len_random_mode = value;
				data->local2tx.payload_random_mode = value;
			}
			else if(!strcmp(fieldptr,"sa"))
			{
				if(sscanf(valueptr, "%02x:%02x:%02x:%02x:%02x:%02x", &data->local2tx.sa[0], &data->local2tx.sa[1], &data->local2tx.sa[2], &data->local2tx.sa[3], &data->local2tx.sa[4], &data->local2tx.sa[5]) != 6 ||
					sscanf(valueptr, "%02X:%02X:%02X:%02X:%02X:%02X", &data->local2tx.sa[0], &data->local2tx.sa[1], &data->local2tx.sa[2], &data->local2tx.sa[3], &data->local2tx.sa[4], &data->local2tx.sa[5]) != 6)
				{
					printk("%s-%d: ERROR: should be xx:xx:xx:xx:xx:xx format\n", __func__, __LINE__);
					goto errout;
				}
				data->local2tx.flag |= RTK_NI_TEST_LOCAL2TX_FLAG_SA;
			}
			else if(!strcmp(fieldptr,"da"))
			{
				if(sscanf(valueptr, "%02x:%02x:%02x:%02x:%02x:%02x", &data->local2tx.da[0], &data->local2tx.da[1], &data->local2tx.da[2], &data->local2tx.da[3], &data->local2tx.da[4], &data->local2tx.da[5]) != 6 ||
					sscanf(valueptr, "%02X:%02X:%02X:%02X:%02X:%02X", &data->local2tx.da[0], &data->local2tx.da[1], &data->local2tx.da[2], &data->local2tx.da[3], &data->local2tx.da[4], &data->local2tx.da[5]) != 6)
				{
					printk("%s-%d: ERROR: should be xx:xx:xx:xx:xx:xx format\n", __func__, __LINE__);
					goto errout;
				}
				data->local2tx.flag |= RTK_NI_TEST_LOCAL2TX_FLAG_DA;
			}
			else if(!strcmp(fieldptr,"cvlan"))
			{
				if(value)
					data->local2tx.flag |= RTK_NI_TEST_LOCAL2TX_FLAG_CVLAN;
				else
					data->local2tx.flag &= ~RTK_NI_TEST_LOCAL2TX_FLAG_CVLAN;
			}
			else if(!strcmp(fieldptr,"svlan"))
			{
				if(value)
					data->local2tx.flag |= RTK_NI_TEST_LOCAL2TX_FLAG_SVLAN;
				else
					data->local2tx.flag &= ~RTK_NI_TEST_LOCAL2TX_FLAG_SVLAN;
			}
			else if(!strcmp(fieldptr,"cvlan_pri"))
			{
				if(value > 7)
				{
					printk("%s-%d: ERROR: should be 0~7\n", __func__, __LINE__);
					goto errout;
				}
				data->local2tx.cvlan_pri = value;
				data->local2tx.flag |= RTK_NI_TEST_LOCAL2TX_FLAG_CVLAN_PRI;
			}
			else if(!strcmp(fieldptr,"svlan_pri"))
			{				
				if(value > 7)
				{
					printk("%s-%d: ERROR: should be 0~7\n", __func__, __LINE__);
					goto errout;
				}
				data->local2tx.svlan_pri = value;
				data->local2tx.flag |= RTK_NI_TEST_LOCAL2TX_FLAG_SVLAN_PRI;
			}
			else if(!strcmp(fieldptr,"cvlan_vid"))
			{
				if(value > 4095)
				{
					printk("%s-%d: ERROR: should be 0~4095\n", __func__, __LINE__);
					goto errout;
				}
				data->local2tx.cvlan_vid = value;
				data->local2tx.flag |= RTK_NI_TEST_LOCAL2TX_FLAG_CVLAN_VID;
			}
			else if(!strcmp(fieldptr,"svlan_vid"))
			{
				if(value > 4095)
				{
					printk("%s-%d: ERROR: should be 0~4095\n", __func__, __LINE__);
					goto errout;
				}
				data->local2tx.svlan_vid = value;
				data->local2tx.flag |= RTK_NI_TEST_LOCAL2TX_FLAG_SVLAN_VID;
			}
			else if(!strcmp(fieldptr,"pppoe"))
			{
				if(value)
					data->local2tx.flag |= RTK_NI_TEST_LOCAL2TX_FLAG_PPPOE;
				else
					data->local2tx.flag &= ~RTK_NI_TEST_LOCAL2TX_FLAG_PPPOE;
			}
			else if(!strcmp(fieldptr,"pppoe_hdr_len"))
			{
				if(value >= (1<<16))
				{
					printk("%s-%d: ERROR: over range\n", __func__, __LINE__);
					goto errout;
				}
				data->local2tx.pppoe_hdr_len = value;
				data->local2tx.flag |= RTK_NI_TEST_LOCAL2TX_FLAG_PPPOE_HDR_LEN;
			}
			else if(!strcmp(fieldptr,"ethertype"))
			{
				if(value >= (1<<16))
				{
					printk("%s-%d: ERROR: over range\n", __func__, __LINE__);
					goto errout;
				}
				data->local2tx.ethertype = value&0xffff;				
				data->local2tx.flag |= RTK_NI_TEST_LOCAL2TX_FLAG_ETHERTYPE;
			}
			else if(!strcmp(fieldptr,"ipver"))
			{
				if(value != 4 && value != 6)
				{
					printk("%s-%d: ERROR: should be 4 or 6\n", __func__, __LINE__);
					goto errout;
				}
				data->local2tx.ipver = value;
				data->local2tx.flag |= RTK_NI_TEST_LOCAL2TX_FLAG_IPVER;
			}
			else if(!strcmp(fieldptr,"ipv4_sip"))
			{
				data->local2tx.ipv4_sip = in_aton(valueptr);
				data->local2tx.flag |= RTK_NI_TEST_LOCAL2TX_FLAG_IPV4_SIP;
			}
			else if(!strcmp(fieldptr,"ipv4_dip"))
			{
				data->local2tx.ipv4_dip = in_aton(valueptr);
				data->local2tx.flag |= RTK_NI_TEST_LOCAL2TX_FLAG_IPV4_DIP;
			}
			else if(!strcmp(fieldptr,"ipv4_total_length"))
			{
				data->local2tx.ipv4_total_length = value;
				data->local2tx.flag |= RTK_NI_TEST_LOCAL2TX_FLAG_IPV4_TOTAL_LENGTH;
			}
			else if(!strcmp(fieldptr,"ipv4_flags_offset"))
			{
				data->local2tx.ipv4_flags_offset = value;
				data->local2tx.flag |= RTK_NI_TEST_LOCAL2TX_FLAG_IPV4_FLAGS_OFFSET;
			}
			else if(!strcmp(fieldptr,"ipv4_option_type"))
			{
				data->local2tx.ipv4_option_type = value;
				data->local2tx.flag |= RTK_NI_TEST_LOCAL2TX_FLAG_IPV4_OPTION_TYPE;
			}
			else if(!strcmp(fieldptr,"ipv4_option_length"))
			{
				if(value%4)
				{
					printk("%s-%d: ERROR: should be multiple of 4\n", __func__, __LINE__);
					goto errout;
				}
				data->local2tx.ipv4_option_length = value;
				data->local2tx.flag |= RTK_NI_TEST_LOCAL2TX_FLAG_IPV4_OPTION_LENGTH;
			}
			else if(!strcmp(fieldptr,"ipv6_nexthop"))
			{
				data->local2tx.ipv6_nexthop= value;
				data->local2tx.flag |= RTK_NI_TEST_LOCAL2TX_FLAG_IPV6_NEXTHOP;
			}
			else if(!strcmp(fieldptr,"ipv6_sip"))
			{
				in6_pton(valueptr,-1,&(data->local2tx.ipv6_sip),-1,NULL);
				data->local2tx.flag |= RTK_NI_TEST_LOCAL2TX_FLAG_IPV6_SIP;
			}
			else if(!strcmp(fieldptr,"ipv6_dip"))
			{
				in6_pton(valueptr,-1,&(data->local2tx.ipv6_dip),-1,NULL);
				data->local2tx.flag |= RTK_NI_TEST_LOCAL2TX_FLAG_IPV6_DIP;
			}
			else if(!strcmp(fieldptr,"ipv6_payload_length"))
			{
				data->local2tx.ipv6_payload_length = value;
				data->local2tx.flag |= RTK_NI_TEST_LOCAL2TX_FLAG_IPV6_PAYLOAD_LENGTH;
			}
			else if(!strcmp(fieldptr,"ipv6_extension_header_num"))
			{
				if(value > RTK_NI_TEST_MAX_IPV6_EXTENTION_HDR_NUM)
				{
					printk("%s-%d: ERROR: over range\n", __func__, __LINE__);
					goto errout;
				}
				data->local2tx.ipv6_extension_header_num = value;
				data->local2tx.flag |= RTK_NI_TEST_LOCAL2TX_FLAG_IPV6_EXTENSION_HDR_NUM;
			}
			else if(!strcmp(fieldptr,"ipv6_extension_header_index"))
			{
				if(value >= data->local2tx.ipv6_extension_header_num || !data->local2tx.ipv6_extension_header_num)
				{
					printk("%s-%d: ERROR: over range\n", __func__, __LINE__);
					goto errout;
				}
				data->local2tx.ipv6_extension_header_index = value;
			}
			else if(!strcmp(fieldptr,"ipv6_extension_header_type"))
			{
				if(value&(1<<8))
				{
					printk("%s-%d: ERROR: over range\n", __func__, __LINE__);
					goto errout;
				}
				data->local2tx.ipv6_extension_header_type[data->local2tx.ipv6_extension_header_index] = value;
			}
			else if(!strcmp(fieldptr,"ipv6_extension_header_length"))
			{
				if(value&(1<<8))
				{
					printk("%s-%d: ERROR: over range\n", __func__, __LINE__);
					goto errout;
				}
				data->local2tx.ipv6_extension_header_length[data->local2tx.ipv6_extension_header_index] = value;
			}
			else if(!strcmp(fieldptr,"l4proto"))
			{
				if(!strcmp(valueptr, "TCP"))
				{
					data->local2tx.l4proto = RTK_NI_TEST_L4PROTO_TCP;
					data->local2tx.flag |= RTK_NI_TEST_LOCAL2TX_FLAG_L4PROTO;
				}
				else if(!strcmp(valueptr, "UDP"))
				{
					data->local2tx.l4proto = RTK_NI_TEST_L4PROTO_UDP;
					data->local2tx.flag |= RTK_NI_TEST_LOCAL2TX_FLAG_L4PROTO;
				}
				else if(!strcmp(valueptr, "ICMP"))
				{
					data->local2tx.l4proto = RTK_NI_TEST_L4PROTO_ICMP;
					data->local2tx.flag |= RTK_NI_TEST_LOCAL2TX_FLAG_L4PROTO;
				}
				else if(!strcmp(valueptr, "ICMPV6"))
				{
					data->local2tx.l4proto = RTK_NI_TEST_L4PROTO_ICMPV6;
					data->local2tx.flag |= RTK_NI_TEST_LOCAL2TX_FLAG_L4PROTO;
				}
				else if(!strcmp(valueptr, "IGMP"))
				{
					data->local2tx.l4proto = RTK_NI_TEST_L4PROTO_IGMP;
					data->local2tx.flag |= RTK_NI_TEST_LOCAL2TX_FLAG_L4PROTO;
				}
				else if(!strcmp(valueptr, "NONE"))
				{
					data->local2tx.l4proto = 0;
					data->local2tx.flag &= ~RTK_NI_TEST_LOCAL2TX_FLAG_L4PROTO;
				}
				else
				{
					printk("%s-%d: ERROR: l4proto not support\n", __func__, __LINE__);
					goto errout;
				}
			}
			else if(!strcmp(fieldptr,"l4proto_tcp_data_offset"))
			{
				if(value&(1<<4))
				{
					printk("%s-%d: ERROR: over range\n", __func__, __LINE__);
					goto errout;
				}
				data->local2tx.l4proto_tcp_data_offset = value;
				data->local2tx.flag |= RTK_NI_TEST_LOCAL2TX_FLAG_L4PROTO_TCP_DATA_OFFSET;
			}
			else if(!strcmp(fieldptr,"l4proto_tcp_flag"))
			{
				if(!strcmp(valueptr, "CWR"))
				{
					data->local2tx.l4proto_tcp_flag |= (1<<RTK_NI_TEST_L4PROTO_TCP_FLAG_CWR);
					data->local2tx.flag |= RTK_NI_TEST_LOCAL2TX_FLAG_L4PROTO_TCP_FLAG;
				}
				else if(!strcmp(valueptr, "ECE"))
				{
					data->local2tx.l4proto_tcp_flag |= (1<<RTK_NI_TEST_L4PROTO_TCP_FLAG_ECE);
					data->local2tx.flag |= RTK_NI_TEST_LOCAL2TX_FLAG_L4PROTO_TCP_FLAG;
				}
				else if(!strcmp(valueptr, "URG"))
				{
					data->local2tx.l4proto_tcp_flag |= (1<<RTK_NI_TEST_L4PROTO_TCP_FLAG_URG);
					data->local2tx.flag |= RTK_NI_TEST_LOCAL2TX_FLAG_L4PROTO_TCP_FLAG;
				}
				else if(!strcmp(valueptr, "ACK"))
				{
					data->local2tx.l4proto_tcp_flag |= (1<<RTK_NI_TEST_L4PROTO_TCP_FLAG_ACK);
					data->local2tx.flag |= RTK_NI_TEST_LOCAL2TX_FLAG_L4PROTO_TCP_FLAG;
				}
				else if(!strcmp(valueptr, "PSH"))
				{
					data->local2tx.l4proto_tcp_flag |= (1<<RTK_NI_TEST_L4PROTO_TCP_FLAG_PSH);
					data->local2tx.flag |= RTK_NI_TEST_LOCAL2TX_FLAG_L4PROTO_TCP_FLAG;
				}
				else if(!strcmp(valueptr, "RST"))
				{
					data->local2tx.l4proto_tcp_flag |= (1<<RTK_NI_TEST_L4PROTO_TCP_FLAG_RST);
					data->local2tx.flag |= RTK_NI_TEST_LOCAL2TX_FLAG_L4PROTO_TCP_FLAG;
				}
				else if(!strcmp(valueptr, "SYN"))
				{
					data->local2tx.l4proto_tcp_flag |= (1<<RTK_NI_TEST_L4PROTO_TCP_FLAG_SYN);
					data->local2tx.flag |= RTK_NI_TEST_LOCAL2TX_FLAG_L4PROTO_TCP_FLAG;
				}
				else if(!strcmp(valueptr, "FIN"))
				{
					data->local2tx.l4proto_tcp_flag |= (1<<RTK_NI_TEST_L4PROTO_TCP_FLAG_FIN);
					data->local2tx.flag |= RTK_NI_TEST_LOCAL2TX_FLAG_L4PROTO_TCP_FLAG;
				}
				else if(!strcmp(valueptr, "NONE"))
				{
					data->local2tx.l4proto_tcp_flag = 0;
					data->local2tx.flag &= ~RTK_NI_TEST_LOCAL2TX_FLAG_L4PROTO_TCP_FLAG;
				}
				else
				{
					printk("%s-%d: ERROR: l4proto_tcp_flag not support\n", __func__, __LINE__);
					goto errout;
				}
			}
			else if(!strcmp(fieldptr,"l4proto_udp_length"))
			{
				if(value&(1<<16))
				{
					printk("%s-%d: ERROR: over range\n", __func__, __LINE__);
					goto errout;
				}
				data->local2tx.l4proto_udp_length = value;
				data->local2tx.flag |= RTK_NI_TEST_LOCAL2TX_FLAG_L4PROTO_UDP_LENGTH;
			}
			else if(!strcmp(fieldptr,"l3cs_hw_offload_disable"))
			{
				if(value)
					data->local2tx.flag |= RTK_NI_TEST_LOCAL2TX_FLAG_L3CS_HW_OFFLOAD_DISABLE;
				else
					data->local2tx.flag &= ~RTK_NI_TEST_LOCAL2TX_FLAG_L3CS_HW_OFFLOAD_DISABLE;
			}
			else if(!strcmp(fieldptr,"l4cs_hw_offload_disable"))
			{
				if(value)
					data->local2tx.flag |= RTK_NI_TEST_LOCAL2TX_FLAG_L4CS_HW_OFFLOAD_DISABLE;
				else
					data->local2tx.flag &= ~RTK_NI_TEST_LOCAL2TX_FLAG_L4CS_HW_OFFLOAD_DISABLE;
			}
			else if(!strcmp(fieldptr,"load_local_pkt"))
			{
				data->local2tx.load_local_pkt = value;
			}
			else if(!strcmp(fieldptr,"nr_frags"))
			{
				if(value<0 || value>MAX_SKB_FRAGS)
				{
					printk("%s-%d: ERROR: over range\n", __func__, __LINE__);
					goto errout;
				}
				
				if(value)
				{
					data->local2tx.flag |= RTK_NI_TEST_LOCAL2TX_FLAG_NR_FRAGS;
					data->local2tx.nr_frags = value;
				}
				else
				{
					data->local2tx.flag &= ~RTK_NI_TEST_LOCAL2TX_FLAG_NR_FRAGS;
					data->local2tx.nr_frags = 0;
				}
			}
			else if(!strcmp(fieldptr,"build_frags"))
			{
				if(value<0 || value>data->local2tx.nr_frags)
				{
					printk("%s-%d: ERROR: over range\n", __func__, __LINE__);
					goto errout;
				}

				valueptr = strsep(&strptr," ");
				if(valueptr == NULL)
				{
					goto errout;
				}
				
				value1 = simple_strtol(valueptr, NULL, 0);

				if(value1==0)
				{
					printk("%s-%d: ERROR: over range\n", __func__, __LINE__);
					goto errout;
				}

				if(value == 0)
				{
					data->local2tx.frag0_size = value1;
				}	
				else
					data->local2tx.frags[value-1].size = value1;
			}
			else
				goto errout;
		}
		
		return count;
	}
	else
	{
errout:
		printk("%s error\n", __func__);
		printk("count\n");
		printk("frame_len\n");
		printk("sa\n");
		printk("da\n");
		printk("cvlan\n");
		printk("svlan\n");
		printk("cvlan_pri\n");
		printk("svlan_pri\n");
		printk("cvlan_vid\n");
		printk("svlan_vid\n");
		printk("pppoe\n");
		printk("ipver\n");
		printk("ethertype\n");
		printk("ipv4_sip\n");
		printk("ipv4_dip\n");
		printk("ipv4_flags_offset\n");
		printk("ipv4_total_length\n");
		printk("ipv4_option_type\n");
		printk("ipv4_option_length\n");
		printk("ipv6_nexthop\n");
		printk("ipv6_sip\n");
		printk("ipv6_dip\n");
		printk("ipv6_payload_length\n");
		printk("ipv6_extension_header_num\n");
		printk("ipv6_extension_header_index\n");
		printk("ipv6_extension_header_type\n");
		printk("ipv6_extension_header_length\n");
		printk("l4proto\n");
		printk("l4proto_tcp_data_offset\n");
		printk("l4proto_tcp_flag\n");
		printk("l4proto_udp_length\n");
		printk("l3cs_hw_offload_disable\n");
		printk("l4cs_hw_offload_disable\n");
		printk("load_local_pkt\n");
		printk("nr_frags\n");
		printk("build_frags\n");
		printk("frame_len_random_mode\n");
		printk("payload_random_mode\n");
	}
	
	return count;
}

static int txapi_read(struct seq_file *seq, void *v) 
{
	int i;
	
	seq_printf(seq, "[txapi = %pF]\n", rtk_ni_test_priv.tx_api[rtk_ni_test_priv.tx_api_idx]);
	for(i=0 ; i<RTK_NI_TEST_MAX_TX_API_NUM ; i++)
	{
		if(rtk_ni_test_priv.tx_api[i])
			seq_printf(seq, "[%d] %pF\n", i, rtk_ni_test_priv.tx_api[i]);
	}
	return (0);
}

static int txapi_write(struct file *filp, char *buf, size_t count, loff_t *offp)
{
	static struct rtk_ni_test_private *data;
	unsigned char tmpBuf[16] = {0};
	int len = (count > 15) ? 15 : count;
	unsigned int tx_api_index;
	
	data=PDE_DATA(file_inode(filp));
	if(!(data)){
		printk(KERN_INFO "Null data");
		return (0);
	}
	
	if (buf && !copy_from_user(tmpBuf, buf, len))
	{
		tx_api_index = simple_strtoul(tmpBuf, NULL, 10);
		if(tx_api_index>=0 && tx_api_index<RTK_NI_TEST_MAX_TX_API_NUM)
		{
			data->tx_api_idx = tx_api_index;
			if(data->tx_api[data->tx_api_idx])
				printk("write txapi to %pF\n", data->tx_api[data->tx_api_idx]);
			else
				printk("not support APIs in list.\n");
		}
		return count;
	}
	return -EFAULT;
}

static int rxqos_read(struct seq_file *seq, void *v) 
{
	int i;
	
	seq_printf(seq, "[rxqos = %d]\n", rtk_ni_test_priv.rxqos);
	for(i=0 ; i<RTK_NI_TEST_MAX_RX_QOS_QUEUE_NUM ; i++)
	{
		seq_printf(seq, "queue_%d_packet_count=%lld\n", i, rtk_ni_test_priv.rxqos_stat_pkt_cnt[i]);
		seq_printf(seq, "queue_%d_byte_count=%lld\n", i, rtk_ni_test_priv.rxqos_stat_byte_cnt[i]);
	}
	return (0);
}

static int rxqos_write(struct file *filp, char *buf, size_t count, loff_t *offp)
{
	static struct rtk_ni_test_private *data;
	struct sk_buff *skb = NULL;
	char tmpbuf[64];
	char *strptr;
	char *fieldptr,*valueptr;
	unsigned long long value64;
	unsigned int value, value1, i,j;

	data=PDE_DATA(file_inode(filp));
	if(!(data)){
		printk(KERN_INFO "Null data");
		return count;
	}

	if (buf && !copy_from_user(tmpbuf, buf, count)) {
		tmpbuf[count-1] = '\0';
		strptr=tmpbuf;
		fieldptr = strsep(&strptr," ");
		if(fieldptr == NULL)
		{
			goto errout;
		}

		if(!strcmp(fieldptr,"rxqos_stat_reset"))
		{
			memset(&data->rxqos_stat_pkt_cnt[0], 0, sizeof(data->rxqos_stat_pkt_cnt));
			memset(&data->rxqos_stat_byte_cnt[0], 0, sizeof(data->rxqos_stat_byte_cnt));
		}
		else
		{
			valueptr = strsep(&strptr," ");
			if(valueptr == NULL)
			{
				goto errout;
			}
			
			value = simple_strtol(valueptr, NULL, 0);
			if(!strcmp(fieldptr,"rxqos"))
			{
				data->rxqos = !!value;
			}
		}
	}
	else
	{
errout:
		printk("%s error\n", __func__);
		printk("rxqos\n");
		printk("rxqos_stat_reset\n");
	}
	
	return count;
}

static int flow_read(struct seq_file *seq, void *v) 
{
	seq_printf(seq, "flow_idx = %d\n", rtk_ni_test_priv.flow_info.index);

	seq_printf(seq, "[KEY]\n");
	seq_printf(seq, "key_sport: %d\n", rtk_ni_test_priv.flow_info.key_sport);
	seq_printf(seq, "key_ip_protocol: %d\n", rtk_ni_test_priv.flow_info.key_ip_protocol);
	seq_printf(seq, "key_ip_sa: 0x%x\n", rtk_ni_test_priv.flow_info.key_ip_sa);
	seq_printf(seq, "key_ip_da: 0x%x\n", rtk_ni_test_priv.flow_info.key_ip_da);
	seq_printf(seq, "key_l4_sport: %d\n", rtk_ni_test_priv.flow_info.key_l4_sport);
	seq_printf(seq, "key_l4_dport: %d\n", rtk_ni_test_priv.flow_info.key_l4_dport);

	seq_printf(seq, "[ACTION]\n");
		if(rtk_ni_test_priv.flow_info.act_dport_msk)
	seq_printf(seq, "act_dport: %d\n", rtk_ni_test_priv.flow_info.act_dport);
	if(rtk_ni_test_priv.flow_info.act_dscp_msk)
		seq_printf(seq, "act_dscp: %d\n", rtk_ni_test_priv.flow_info.act_dscp);
	if(rtk_ni_test_priv.flow_info.act_sw_id_msk)
		seq_printf(seq, "act_sw_id: %d\n", rtk_ni_test_priv.flow_info.act_sw_id);

	return (0);
}

static int flow_write(struct file *filp, char *buf, size_t count, loff_t *offp)
{
	static struct rtk_ni_test_private *data;
	char tmpbuf[64];
	char *strptr;
	char *fieldptr,*valueptr;

	data=PDE_DATA(file_inode(filp));
	if(!(data)){
		printk(KERN_INFO "Null data");
		return count;
	}

	if (buf && !copy_from_user(tmpbuf, buf, count)) {
		tmpbuf[count-1] = '\0';
		strptr=tmpbuf;
		fieldptr = strsep(&strptr," ");
		if(fieldptr == NULL)
		{
			goto errout;
		}

		if(!strcmp(fieldptr,"add"))
		{
			__flow_write(filp, buf, count, offp);
		}
		else if((!strcmp(fieldptr,"del")) || (!strcmp(fieldptr,"default")))
		{
			data->flow_info.key_ip_protocol = 0;
			__flow_write(filp, buf, count, offp);
			memset(&data->flow_info, 0, sizeof(rtk_ni_test_flowinfo_t));
		}
		else
		{
			valueptr = strsep(&strptr," ");
			if(valueptr == NULL)
			{
				goto errout;
			}

			printk("set field: %s, value %s\n",fieldptr, valueptr);

			if(!strcmp(fieldptr,"key_sport"))
			{
				data->flow_info.key_sport = simple_strtol(valueptr, NULL, 0);
			}
			else if(!strcmp(fieldptr,"key_ip_protocol"))
			{
				data->flow_info.key_ip_protocol = simple_strtol(valueptr, NULL, 0);
			}
			else if(!strcmp(fieldptr,"key_ip_sa"))
			{
				data->flow_info.key_ip_sa = in_aton(valueptr);
			}
			else if(!strcmp(fieldptr,"key_ip_da"))
			{
				data->flow_info.key_ip_da = in_aton(valueptr);
			}
			else if(!strcmp(fieldptr,"key_l4_sport"))
			{
				data->flow_info.key_l4_sport = simple_strtol(valueptr, NULL, 0);
			}
			else if(!strcmp(fieldptr,"key_l4_dport"))
			{
				data->flow_info.key_l4_dport = simple_strtol(valueptr, NULL, 0);
			}
			else if(!strcmp(fieldptr,"act_dport"))
			{
				data->flow_info.act_dport = simple_strtol(valueptr, NULL, 0);
				data->flow_info.act_dport_msk = 1;
			}
			else if(!strcmp(fieldptr,"act_dscp"))
			{
				data->flow_info.act_dscp = simple_strtol(valueptr, NULL, 0);
				data->flow_info.act_dscp_msk = 1;
			}
			else if(!strcmp(fieldptr,"act_sw_id"))
			{
				data->flow_info.act_sw_id[0] = simple_strtol(valueptr, NULL, 0);
				data->flow_info.act_sw_id_msk = 1;
			}
			else
				goto errout;
		}

		return count;
	}
	else
	{
errout:
		printk("%s error\n", __func__);
		printk("[OPERATION]\n");
		printk("add\n");
		printk("del\n");
		printk("default\n");
		printk("[KEY]\n");
		printk("key_sport\n");
		printk("key_ip_protocol\n");
		printk("key_ip_sa\n");
		printk("key_ip_da\n");
		printk("key_l4_sport\n");
		printk("key_l4_dport\n");
		printk("[ACTION]\n");
		printk("act_dport\n");
		printk("act_dscp\n");
		printk("act_sw_id\n");
	}

	return count;
}

struct proc_dir_entry *rtk_ni_test_proc_dir=NULL;

static int rx_info_open(struct inode *inode, struct file *file)
{
	return single_open(file, rx_info_read, inode->i_private);
}
static const struct file_operations rxinfo_fops = {
	.owner = THIS_MODULE,
	.open = rx_info_open,
	.read = seq_read,
	.write = rx_info_write,
	.llseek = seq_lseek,
	.release = single_release,
};

static int tx_info_open(struct inode *inode, struct file *file)
{
	return single_open(file, tx_info_read, inode->i_private);
}
static const struct file_operations txinfo_fops = {
	.owner = THIS_MODULE,
	.open = tx_info_open,
	.read = seq_read,
	.write = tx_info_write,
	.llseek = seq_lseek,
	.release = single_release,
};

static int tx_info_n_open(struct inode *inode, struct file *file)
{
	return single_open(file, tx_info_n_read, (void *) file);
}
static const struct file_operations txinfo_n_fops = {
	.owner = THIS_MODULE,
	.open = tx_info_n_open,
	.read = seq_read,
	.write = tx_info_n_write,
	.llseek = seq_lseek,
	.release = single_release,
};

static int dbg_level_open(struct inode *inode, struct file *file)
{
	return single_open(file, dbg_level_read, inode->i_private);
}
static const struct file_operations dbglevel_fops = {
	.owner = THIS_MODULE,
	.open = dbg_level_open,
	.read = seq_read,
	.write = dbg_level_write,
	.llseek = seq_lseek,
	.release = single_release,
};

static int dbg_times_open(struct inode *inode, struct file *file)
{
	return single_open(file, dbg_times_read, inode->i_private);
}

static const struct file_operations dbgtimes_fops = {
	.owner = THIS_MODULE,
	.open = dbg_times_open,
	.read = seq_read,
	.write = dbg_times_write,
	.llseek = seq_lseek,
	.release = single_release,
};

static int rx_portmask_open(struct inode *inode, struct file *file)
{
	return single_open(file, rx_portmask_read, inode->i_private);
}
static const struct file_operations rx_portmask_fops = {
	.owner = THIS_MODULE,
	.open = rx_portmask_open,
	.read = seq_read,
	.write = rx_portmask_write,
	.llseek = seq_lseek,
	.release = single_release,
};

static int rx2tx_open(struct inode *inode, struct file *file)
{
	return single_open(file, rx2tx_read, inode->i_private);
}
static const struct file_operations rx2tx_fops = {
	.owner = THIS_MODULE,
	.open = rx2tx_open,
	.read = seq_read,
	.write = rx2tx_write,
	.llseek = seq_lseek,
	.release = single_release,
};

static int rx2txl34csreset_open(struct inode *inode, struct file *file)
{
	return single_open(file, rx2txl34csreset_read, inode->i_private);
}
static const struct file_operations rx2txl34csreset_fops = {
	.owner = THIS_MODULE,
	.open = rx2txl34csreset_open,
	.read = seq_read,
	.write = rx2txl34csreset_write,
	.llseek = seq_lseek,
	.release = single_release,
};

static int local2tx_open(struct inode *inode, struct file *file)
{
	return single_open(file, local2tx_read, inode->i_private);
}
static const struct file_operations local2tx_fops = {
	.owner = THIS_MODULE,
	.open = local2tx_open,
	.read = seq_read,
	.write = local2tx_write,
	.llseek = seq_lseek,
	.release = single_release,
};

static int txapi_open(struct inode *inode, struct file *file)
{
	return single_open(file, txapi_read, inode->i_private);
}
static const struct file_operations txapi_fops = {
	.owner = THIS_MODULE,
	.open = txapi_open,
	.read = seq_read,
	.write = txapi_write,
	.llseek = seq_lseek,
	.release = single_release,
};

static int rxqos_open(struct inode *inode, struct file *file)
{
	return single_open(file, rxqos_read, inode->i_private);
}
static const struct file_operations rxqos_fops = {
	.owner = THIS_MODULE,
	.open = rxqos_open,
	.read = seq_read,
	.write = rxqos_write,
	.llseek = seq_lseek,
	.release = single_release,
};

static int flow_open(struct inode *inode, struct file *file)
{
	return single_open(file, flow_read, inode->i_private);
}
static const struct file_operations flow_fops = {
	.owner = THIS_MODULE,
	.open = flow_open,
	.read = seq_read,
	.write = flow_write,
	.llseek = seq_lseek,
	.release = single_release,
};

static void rtk_ni_test_proc_init(void){

	unsigned char procName[128];
	int i;
	
	if(rtk_ni_test_proc_dir==NULL)
		rtk_ni_test_proc_dir = proc_mkdir(RTK_NI_TEST_PROC_DIR_NAME, NULL);
	if(rtk_ni_test_proc_dir)
	{
		proc_create_data("rxinfo", 0, rtk_ni_test_proc_dir, &rxinfo_fops, &rtk_ni_test_priv);
		proc_create_data("txinfo", 0, rtk_ni_test_proc_dir, &txinfo_fops, &rtk_ni_test_priv);
		for(i=0 ; i<RTK_NI_TEST_TOTAL_TXINFO_NUM ; i++)
		{
			sprintf(procName, "txinfo_%d", i);
			proc_create_data(procName, 0, rtk_ni_test_proc_dir, &txinfo_n_fops, &rtk_ni_test_priv.tx_info[i]);
		}
		proc_create_data("dbglevel", 0, rtk_ni_test_proc_dir, &dbglevel_fops, &rtk_ni_test_priv);
		proc_create_data("dbgtimes", 0, rtk_ni_test_proc_dir, &dbgtimes_fops, &rtk_ni_test_priv);
		proc_create_data("rx_portmask", 0, rtk_ni_test_proc_dir, &rx_portmask_fops, &rtk_ni_test_priv);
		proc_create_data("rx2tx", 0, rtk_ni_test_proc_dir, &rx2tx_fops, &rtk_ni_test_priv);
		proc_create_data("rx2txl34csreset", 0, rtk_ni_test_proc_dir, &rx2txl34csreset_fops, &rtk_ni_test_priv);
		proc_create_data("local2tx", 0, rtk_ni_test_proc_dir, &local2tx_fops, &rtk_ni_test_priv);
		proc_create_data("txapi", 0, rtk_ni_test_proc_dir, &txapi_fops, &rtk_ni_test_priv);
		proc_create_data("rxqos", 0, rtk_ni_test_proc_dir, &rxqos_fops, &rtk_ni_test_priv);
		proc_create_data("flow", 0, rtk_ni_test_proc_dir, &flow_fops, &rtk_ni_test_priv);
	}
}

static int __init rtk_ni_test_init(void)
{
	__rtk_ni_test_init();
	rtk_ni_test_proc_init();	
	return (0);
}

static void __exit rtk_ni_test_exit(void)
{
	printk("exit RTK NI test module\n");
	__rtk_ni_test_exit();
	if(rtk_ni_test_proc_dir!=NULL)
		proc_remove(rtk_ni_test_proc_dir);
}

module_init(rtk_ni_test_init);
module_exit(rtk_ni_test_exit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Sam Hsu <sam_hsu@realtek.com>");

