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
#include <asm/io.h>
#include <asm/uaccess.h>
#include <linux/slab.h>
#include <net/xfrm.h>
#include <linux/proc_fs.h>
#include <bspchip.h>
#include "ca_ni.h"
#include "rtk_ni_test.h"
#include "rl6706_rtl8277c_test.h"
#include "aal_l3qm.h"
#include "aal_common.h"
#include "ca_mut.h"
#include "ca_ext.h"
#include "flow.h"
#include "aal_hash.h"
#undef __IRAM_NIC
#define __IRAM_NIC __attribute__ ((__section__(".iram-fwd")))

struct rtk_ni_test_private rtk_ni_test_priv = {0};
EXPORT_SYMBOL(rtk_ni_test_priv);

int __rx_info_read(struct seq_file *seq, void *v)
{
	HEADER_A_T *hdr_a;
	HEADER_CPU_T *hdr_cpu;
	HEADER_PTP_T *hdr_ptp;
	
	seq_printf(seq, "da_mac=%02X:%02X:%02X:%02X:%02X:%02X\n", rtk_ni_test_priv.rx_info.da_mac[0]
		, rtk_ni_test_priv.rx_info.da_mac[1], rtk_ni_test_priv.rx_info.da_mac[2]
		, rtk_ni_test_priv.rx_info.da_mac[3], rtk_ni_test_priv.rx_info.da_mac[4]
		, rtk_ni_test_priv.rx_info.da_mac[5]);

	seq_printf(seq, "sa_mac=%02X:%02X:%02X:%02X:%02X:%02X\n", rtk_ni_test_priv.rx_info.sa_mac[0]
		, rtk_ni_test_priv.rx_info.sa_mac[1], rtk_ni_test_priv.rx_info.sa_mac[2]
		, rtk_ni_test_priv.rx_info.sa_mac[3], rtk_ni_test_priv.rx_info.sa_mac[4]
		, rtk_ni_test_priv.rx_info.sa_mac[5]);

	seq_printf(seq, "HEADER_A:\n");
	hdr_a = &rtk_ni_test_priv.rx_info.hdr_a;
	seq_printf(seq, "cos: %d\n", hdr_a->bits.cos);
	seq_printf(seq, "ldpid: %d\n", hdr_a->bits.ldpid);
	seq_printf(seq, "lspid: %d\n", hdr_a->bits.lspid);
	seq_printf(seq, "pkt_size: %d\n", hdr_a->bits.pkt_size);
	seq_printf(seq, "fe_bypass: %d\n", hdr_a->bits.fe_bypass);
	seq_printf(seq, "hdr_type: %d\n", hdr_a->bits.hdr_type);

	seq_printf(seq, "mcgid: %d\n", hdr_a->bits.bits_32_63.pkt_info.mcgid);
	seq_printf(seq, "drop_code: %d\n", hdr_a->bits.bits_32_63.pkt_info.drop_code);
	seq_printf(seq, "rx_pkt_type: %d\n", hdr_a->bits.bits_32_63.pkt_info.rx_pkt_type);
	seq_printf(seq, "no_drop: %d\n", hdr_a->bits.bits_32_63.pkt_info.no_drop);
	seq_printf(seq, "mirror: %d\n", hdr_a->bits.bits_32_63.pkt_info.mirror);
	seq_printf(seq, "mark: %d\n", hdr_a->bits.bits_32_63.pkt_info.mark);
	seq_printf(seq, "pol_en: %d\n", hdr_a->bits.bits_32_63.pkt_info.pol_en);
	seq_printf(seq, "pol_id: %d\n", hdr_a->bits.bits_32_63.pkt_info.pol_id);
	seq_printf(seq, "pol_grp_id: %d\n", hdr_a->bits.bits_32_63.pkt_info.pol_grp_id);
	seq_printf(seq, "deep_q: %d\n", hdr_a->bits.bits_32_63.pkt_info.deep_q);
	seq_printf(seq, "cpu_flg: %d\n", hdr_a->bits.bits_32_63.pkt_info.cpu_flg);

	seq_printf(seq, "ptp_info: %d\n", hdr_a->bits.bits_32_63.ptp_info.ptp_info);
	seq_printf(seq, "cpu_flg: %d\n", hdr_a->bits.bits_32_63.ptp_info.cpu_flg);

	seq_printf(seq, "cmd_asel: %d\n", hdr_a->bits.bits_32_63.ptp_cmd.cmd_asel);
	seq_printf(seq, "cmd_op: %d\n", hdr_a->bits.bits_32_63.ptp_cmd.cmd_op);
	seq_printf(seq, "cmd_mode: %d\n", hdr_a->bits.bits_32_63.ptp_cmd.cmd_mode);
	seq_printf(seq, "ptp_type: %d\n", hdr_a->bits.bits_32_63.ptp_cmd.ptp_type);
	seq_printf(seq, "cmd_offset: %d\n", hdr_a->bits.bits_32_63.ptp_cmd.cmd_offset);
	seq_printf(seq, "udp_cksum_offset: %d\n", hdr_a->bits.bits_32_63.ptp_cmd.udp_cksum_offset);
	seq_printf(seq, "cpu_flg: %d\n", hdr_a->bits.bits_32_63.ptp_cmd.cpu_flg);

	seq_printf(seq, "HEADER_CPU:\n");
	hdr_cpu = &rtk_ni_test_priv.rx_info.hdr_cpu;
	seq_printf(seq, "mdata_h: %d\n", hdr_cpu->mdata_uc.mdata_h);
	seq_printf(seq, "lpm_result: %d\n", hdr_cpu->mdata_uc.lpm_result);
	seq_printf(seq, "l3_egress_if_id: %d\n", hdr_cpu->mdata_uc.l3_egress_if_id);
	seq_printf(seq, "l3_ingress_if_id: %d\n", hdr_cpu->mdata_uc.l3_ingress_if_id);

	seq_printf(seq, "mdata_h: %d\n", hdr_cpu->mdata_mc.mdata_h);
	seq_printf(seq, "mc_fib_id: %d\n", hdr_cpu->mdata_mc.mc_fib_id);
	seq_printf(seq, "l3_egress_if_id: %d\n", hdr_cpu->mdata_mc.l3_egress_if_id);
	seq_printf(seq, "l3_ingress_if_id: %d\n", hdr_cpu->mdata_mc.l3_ingress_if_id);

	seq_printf(seq, "hash_dbl_chk_fail: %d\n", hdr_cpu->hdr_i_info.hash_dbl_chk_fail);
	seq_printf(seq, "hash_idx: %d\n", hdr_cpu->hdr_i_info.hash_idx);
	seq_printf(seq, "cls_action: %d\n", hdr_cpu->hdr_i_info.cls_action);
	seq_printf(seq, "fwd_vld: %d\n", hdr_cpu->hdr_i_info.fwd_vld);
	seq_printf(seq, "l2l3_flag: %d\n", hdr_cpu->hdr_i_info.l2l3_flag);
	seq_printf(seq, "l4_offset: %d\n", hdr_cpu->hdr_i_info.l4_offset);
	seq_printf(seq, "l3_offset: %d\n", hdr_cpu->hdr_i_info.l3_offset);

	seq_printf(seq, "mdata_h: 0x%x\n", hdr_cpu->mdata_raw.mdata_h);
	seq_printf(seq, "mdata_l: 0x%x\n", hdr_cpu->mdata_raw.mdata_l);

	seq_printf(seq, "HEADER_PTP:\n");
	hdr_ptp = &rtk_ni_test_priv.rx_info.hdr_ptp;
	seq_printf(seq, "correction_l: 0x%x\n", hdr_ptp->bits.correction_l);
	seq_printf(seq, "correction_h: 0x%x\n", hdr_ptp->bits.correction_h);
	seq_printf(seq, "rx_time_stamp: 0x%x\n", hdr_ptp->bits.rx_time_stamp);
	seq_printf(seq, "cmd_op: 0x%x\n", hdr_ptp->bits.cmd_op);
	seq_printf(seq, "cmd_asel: 0x%x\n", hdr_ptp->bits.cmd_asel);
	seq_printf(seq, "cmd_mode: 0x%x\n", hdr_ptp->bits.cmd_mode);
	seq_printf(seq, "cmd_rewrite: 0x%x\n", hdr_ptp->bits.cmd_rewrite);
	seq_printf(seq, "ptp_type: 0x%x\n", hdr_ptp->bits.ptp_type);
	seq_printf(seq, "udp_chksum_offset: 0x%x\n", hdr_ptp->bits.udp_chksum_offset);
	seq_printf(seq, "cmd_offset: 0x%x\n", hdr_ptp->bits.cmd_offset);

	if (rtk_ni_test_priv.rx_info.save_skb) {
		printk(seq, "Saved skb_data:\n");
		RX_SKB_DBG(rtk_ni_test_priv.rx_info.save_skb, RTK_NI_TEST_SKB_RX);
	}
	
	return (0);
}
EXPORT_SYMBOL(__rx_info_read);

int __tx_info_n_read(struct seq_file *seq, void *v)
{
	static struct rtk_ni_test_txinfo *data;
	struct file *file = seq->private;

	data=PDE_DATA(file_inode(file));
	if(!(data)){
		printk(KERN_INFO "Null data");
		return (0);
	}
	
	if(data->tx_info_flag 
		|| data->dma_hdr.header_a_flag 
		|| data->dma_hdr.lso_para0_flag
		|| data->dma_hdr.lso_para1_flag
	)
	{
		/*flow_id*/
		if(data->tx_info_flag&RTK_NI_TEST_TXINFOFLAG_FLOW_ID)
		{
			seq_printf(seq, "flow_id=%d\n", data->tx_info.flow_id);
		}
		/*go_9th_queue*/
		if(data->tx_info_flag&RTK_NI_TEST_TXINFOFLAG_GO_9TH_QUEUE)
		{
			seq_printf(seq, "go_9th_queue=%d\n", data->tx_info.go_9th_queue);
		}
		/*core_config*/
		seq_printf(seq, "core_config=0x%llx\n", data->tx_info.core_config.longlong);
		if(data->tx_info_flag&RTK_NI_TEST_TXINFOFLAG_TXQ_INDEX)
		{
			seq_printf(seq, "txq_index=%d\n", data->tx_info.core_config.bf.txq_index);
		}
		if(data->tx_info_flag&RTK_NI_TEST_TXINFOFLAG_LDPID)
		{
			seq_printf(seq, "ldpid=%d\n", data->tx_info.core_config.bf.ldpid);
		}
		if(data->tx_info_flag&RTK_NI_TEST_TXINFOFLAG_LSPID)
		{
			seq_printf(seq, "lspid=%d\n", data->tx_info.core_config.bf.lspid);
		}
		if(data->tx_info_flag&RTK_NI_TEST_TXINFOFLAG_IS_FROM_CA_TX)
		{
			seq_printf(seq, "is_from_ca_tx=%d\n", data->tx_info.core_config.bf.is_from_ca_tx);
		}
		if(data->tx_info_flag&RTK_NI_TEST_TXINFOFLAG_BYPASS_FWD_ENGINE)
		{
			seq_printf(seq, "bypass_fwd_engine=%d\n", data->tx_info.core_config.bf.bypass_fwd_engine);
		}
		if(data->tx_info_flag&RTK_NI_TEST_TXINFOFLAG_CB_FN_MASK)
		{
			seq_printf(seq, "cb_fn_mask=%d\n", data->tx_info.core_config.bf.cb_fn_mask);
		}
		if(data->tx_info_flag&RTK_NI_TEST_TXINFOFLAG_FLOW_ID_SET)
		{	
			seq_printf(seq, "flow_id_set=%d\n", data->tx_info.core_config.bf.flow_id_set);
		}
		if(data->tx_info_flag&RTK_NI_TEST_TXINFOFLAG_SW_ID)
		{
			seq_printf(seq, "sw_id=%lld\n", data->tx_info.core_config.bf.sw_id);
		}
		/*xmit_done_cb_fn*/
		if(data->tx_info_flag&RTK_NI_TEST_TXINFOFLAG_XMIT_DONE_CB_FN)
		{
			seq_printf(seq, "xmit_done_cb_fn=%p\n", data->tx_info.xmit_done_cb_fn);
		}
		/*bypass_lso*/
		if(data->tx_info_flag&RTK_NI_TEST_TXINFOFLAG_BYPASS_LSO)
		{
			seq_printf(seq, "bypass_lso=%d\n", data->tx_info.bypass_lso);
		}
		if(data->tx_info_flag&RTK_NI_TEST_TXINFOFLAG_FORCE_DEF_TX_EN)
		{
			seq_printf(seq, "force_def_tx_en=%d\n", data->tx_info.force_def_tx_en);
		}
		/*ptp_tx_cmd*/
		if(data->tx_info_flag&RTK_NI_TEST_TXINFOFLAG_PTP_TX_TYPE)
		{
			seq_printf(seq, "ptp_tx_type=%d\n", data->tx_info.ptp_tx_cmd.ptp_tx_type);
		}
		if(data->tx_info_flag&RTK_NI_TEST_TXINFOFLAG_UDP_CHECKSUM_OFFSET)
		{
			seq_printf(seq, "udp_checksum_offset=%d\n", data->tx_info.ptp_tx_cmd.udp_checksum_offset);
		}
		if(data->tx_info_flag&RTK_NI_TEST_TXINFOFLAG_MODIFIED_FIELD_OFFSET)
		{
			seq_printf(seq, "modified_field_offset=%d\n", data->tx_info.ptp_tx_cmd.modified_field_offset);
		}
		if(data->tx_info_flag&RTK_NI_TEST_TXINFOFLAG_TX_CMD)
		{
			seq_printf(seq, "tx_cmd=%d\n", data->tx_info.ptp_tx_cmd.tx_cmd);
		}
		if(data->tx_info_flag&RTK_NI_TEST_TXINFOFLAG_CORRECTION_SELECT)
		{
			seq_printf(seq, "correction_select=%d\n", data->tx_info.ptp_tx_cmd.correction_select);
		}
		/*pkt_type*/
		if(data->tx_info_flag&RTK_NI_TEST_TXINFOFLAG_PKT_TYPE)
		{
			seq_printf(seq, "pkt_type=%d\n", data->tx_info.pkt_type);
		}
		/*dma_aft_l2fib*/
		if(data->tx_info_flag&RTK_NI_TEST_TXINFOFLAG_DMA_AFT_FIB_EN)
		{
			seq_printf(seq, "dma_aft_l2fib_enable=%d\n", data->tx_info.dma_aft_l2fib_enable);
		}
		if(data->tx_info_flag&RTK_NI_TEST_TXINFOFLAG_DMA_AFT_FIB_INDEX)
		{
			seq_printf(seq, "dma_aft_l2fib_index=%d\n", data->tx_info.dma_aft_l2fib_index);
		}
		if(data->dma_hdr.lso_para0_flag&RTK_NI_TEST_PARA_0_FLAG_KEEP_TXCON_LSOPARA)
		{
			seq_printf(seq, "lsopara_0_keep_txCon_lsopara=%d\n", data->dma_hdr.lso_para0.bf.keep_txCon_lsopara);
		}
		if(data->dma_hdr.lso_para0_flag&RTK_NI_TEST_PARA_0_FLAG_DMA_AFT_L2FIB_ENABLE)
		{
			seq_printf(seq, "lsopara_0_dma_aft_l2fib_enable=%d\n", data->dma_hdr.lso_para0.bf.dma_aft_l2fib_enable);
		}
		if(data->dma_hdr.lso_para0_flag&RTK_NI_TEST_PARA_0_FLAG_DMA_AFT_L2FIB_INDEX)
		{
			seq_printf(seq, "lsopara_0_dma_aft_l2fib_index=%d\n", data->dma_hdr.lso_para0.bf.dma_aft_l2fib_index);
		}
		if(data->dma_hdr.lso_para0_flag&RTK_NI_TEST_PARA_0_FLAG_TX_NO_HDR_CHK_DIS)
		{
			seq_printf(seq, "lsopara_0_tx_no_hdr_chk_dis=%d\n", data->dma_hdr.lso_para0.bf.tx_no_hdr_chk_dis);
		}
		if(data->dma_hdr.lso_para0_flag&RTK_NI_TEST_PARA_0_FLAG_UNKNOWN_TAG_EN)
		{
			seq_printf(seq, "lsopara_0_unknown_tag_en=%d\n", data->dma_hdr.lso_para0.bf.unknown_tag_en);
		}
		if(data->dma_hdr.lso_para0_flag&RTK_NI_TEST_PARA_0_FLAG_SEGMENT_EN)
		{
			seq_printf(seq, "lsopara_0_segment_en=%d\n", data->dma_hdr.lso_para0.bf.segment_en);
		}
		if(data->dma_hdr.lso_para0_flag&RTK_NI_TEST_PARA_0_FLAG_IPV4_EN)
		{
			seq_printf(seq, "lsopara_0_ipv4_en=%d\n", data->dma_hdr.lso_para0.bf.ipv4_en);
		}
		if(data->dma_hdr.lso_para0_flag&RTK_NI_TEST_PARA_0_FLAG_IPV6_EN)
		{
			seq_printf(seq, "lsopara_0_ipv6_en=%d\n", data->dma_hdr.lso_para0.bf.ipv6_en);
		}
		if(data->dma_hdr.lso_para0_flag&RTK_NI_TEST_PARA_0_FLAG_TCP_EN)
		{
			seq_printf(seq, "lsopara_0_tcp_en=%d\n", data->dma_hdr.lso_para0.bf.tcp_en);
		}
		if(data->dma_hdr.lso_para0_flag&RTK_NI_TEST_PARA_0_FLAG_UDP_EN)
		{
			seq_printf(seq, "lsopara_0_udp_en=%d\n", data->dma_hdr.lso_para0.bf.udp_en);
		}
		if(data->dma_hdr.lso_para0_flag&RTK_NI_TEST_PARA_0_FLAG_BYPASS_EN)
		{
			seq_printf(seq, "lsopara_0_bypass_en=%d\n", data->dma_hdr.lso_para0.bf.bypass_en);
		}
		if(data->dma_hdr.lso_para0_flag&RTK_NI_TEST_PARA_0_FLAG_LENFIX_EN)
		{
			seq_printf(seq, "lsopara_0_lenfix_en=%d\n", data->dma_hdr.lso_para0.bf.lenfix_en);
		}
		if(data->dma_hdr.lso_para1_flag&RTK_NI_TEST_PARA_1_FLAG_PACKET_SIZE)
		{
			seq_printf(seq, "lsopara_1_packet_size=%d\n", data->dma_hdr.lso_para1.bf.packet_size);
		}
		if(data->dma_hdr.header_a_flag&RTK_NI_TEST_HDR_A_FLAG_COS)
		{
			seq_printf(seq, "hdra_cos=%d\n", data->dma_hdr.header_a.bits.cos);
		}
		if(data->dma_hdr.header_a_flag&RTK_NI_TEST_HDR_A_FLAG_LDPID)
		{
			seq_printf(seq, "hdra_ldpid=%d\n", data->dma_hdr.header_a.bits.ldpid);
		}
		if(data->dma_hdr.header_a_flag&RTK_NI_TEST_HDR_A_FLAG_LSPID)
		{
			seq_printf(seq, "hdra_lspid=%d\n", data->dma_hdr.header_a.bits.lspid);
		}
		if(data->dma_hdr.header_a_flag&RTK_NI_TEST_HDR_A_FLAG_PKT_SIZE)
		{
			seq_printf(seq, "hdra_pkt_size=%d\n", data->dma_hdr.header_a.bits.pkt_size);
		}
		if(data->dma_hdr.header_a_flag&RTK_NI_TEST_HDR_A_FLAG_FE_BYPASS)
		{
			seq_printf(seq, "hdra_fe_bypass=%d\n", data->dma_hdr.header_a.bits.fe_bypass);
		}
		if(data->dma_hdr.header_a_flag&RTK_NI_TEST_HDR_A_FLAG_HDR_TYPE)
		{
			seq_printf(seq, "hdra_hdr_type=%d\n", data->dma_hdr.header_a.bits.hdr_type);
		}
		if(data->dma_hdr.header_a_flag&RTK_NI_TEST_HDR_A_FLAG_MCGID)
		{
			seq_printf(seq, "hdra_mcgid=%d\n", data->dma_hdr.header_a.bits.bits_32_63.pkt_info.mcgid);
		}
		if(data->dma_hdr.header_a_flag&RTK_NI_TEST_HDR_A_FLAG_DROP_CODE)
		{
			seq_printf(seq, "hdra_drop_code=%d\n", data->dma_hdr.header_a.bits.bits_32_63.pkt_info.drop_code);
		}
		if(data->dma_hdr.header_a_flag&RTK_NI_TEST_HDR_A_FLAG_RX_PKT_TYPE)
		{
			seq_printf(seq, "hdra_rx_pkt_type=%d\n", data->dma_hdr.header_a.bits.bits_32_63.pkt_info.rx_pkt_type);
		}
		if(data->dma_hdr.header_a_flag&RTK_NI_TEST_HDR_A_FLAG_NO_DROP)
		{
			seq_printf(seq, "hdra_no_drop=%d\n", data->dma_hdr.header_a.bits.bits_32_63.pkt_info.no_drop);
		}
		if(data->dma_hdr.header_a_flag&RTK_NI_TEST_HDR_A_FLAG_MIRROR)
		{
			seq_printf(seq, "hdra_mirror=%d\n", data->dma_hdr.header_a.bits.bits_32_63.pkt_info.mirror);
		}
		if(data->dma_hdr.header_a_flag&RTK_NI_TEST_HDR_A_FLAG_MARK)
		{
			seq_printf(seq, "hdra_mark=%d\n", data->dma_hdr.header_a.bits.bits_32_63.pkt_info.mark);
		}
		if(data->dma_hdr.header_a_flag&RTK_NI_TEST_HDR_A_FLAG_POL_EN)
		{
			seq_printf(seq, "hdra_pol_en=%d\n", data->dma_hdr.header_a.bits.bits_32_63.pkt_info.pol_en);
		}
		if(data->dma_hdr.header_a_flag&RTK_NI_TEST_HDR_A_FLAG_POL_ID)
		{
			seq_printf(seq, "hdra_pol_id=%d\n", data->dma_hdr.header_a.bits.bits_32_63.pkt_info.pol_id);
		}
		if(data->dma_hdr.header_a_flag&RTK_NI_TEST_HDR_A_FLAG_POL_GROUP_ID)
		{
			seq_printf(seq, "hdra_pol_grp_id=%d\n", data->dma_hdr.header_a.bits.bits_32_63.pkt_info.pol_grp_id);
		}
		if(data->dma_hdr.header_a_flag&RTK_NI_TEST_HDR_A_FLAG_DEEP_Q)
		{
			seq_printf(seq, "hdra_deep_q=%d\n", data->dma_hdr.header_a.bits.bits_32_63.pkt_info.deep_q);
		}
		if(data->dma_hdr.header_a_flag&RTK_NI_TEST_HDR_A_FLAG_CPU_FLG)
		{
			seq_printf(seq, "hdra_cpu_flg=%d\n", data->dma_hdr.header_a.bits.bits_32_63.pkt_info.cpu_flg);
		}
		if(data->dma_hdr.header_a_flag&RTK_NI_TEST_HDR_A_FLAG_CMD_ASEL)
		{
			seq_printf(seq, "hdra_cmd_asel=%d\n", data->dma_hdr.header_a.bits.bits_32_63.ptp_cmd.cmd_asel);
		}
		if(data->dma_hdr.header_a_flag&RTK_NI_TEST_HDR_A_FLAG_CMD_OP)
		{
			seq_printf(seq, "hdra_cmd_op=%d\n", data->dma_hdr.header_a.bits.bits_32_63.ptp_cmd.cmd_op);
		}
		if(data->dma_hdr.header_a_flag&RTK_NI_TEST_HDR_A_FLAG_CMD_MODE)
		{
			seq_printf(seq, "hdra_cmd_mode=%d\n", data->dma_hdr.header_a.bits.bits_32_63.ptp_cmd.cmd_mode);
		}
		if(data->dma_hdr.header_a_flag&RTK_NI_TEST_HDR_A_FLAG_PTP_TYPE)
		{
			seq_printf(seq, "hdra_ptp_type=%d\n", data->dma_hdr.header_a.bits.bits_32_63.ptp_cmd.ptp_type);
		}
		if(data->dma_hdr.header_a_flag&RTK_NI_TEST_HDR_A_FLAG_CMD_OFFSET)
		{
			seq_printf(seq, "hdra_cmd_offset=%d\n", data->dma_hdr.header_a.bits.bits_32_63.ptp_cmd.cmd_offset);
		}
		if(data->dma_hdr.header_a_flag&RTK_NI_TEST_HDR_A_FLAG_UDP_CHECKSUM_OFFSET)
		{
			seq_printf(seq, "hdra_udp_cksum_offset=%d\n", data->dma_hdr.header_a.bits.bits_32_63.ptp_cmd.udp_cksum_offset);
		}
		if(data->dma_hdr.one_desc)
		{
			seq_printf(seq, "one_desc=%d\n", data->dma_hdr.one_desc);
		}
		
	}
	else
	{
		seq_printf(seq, "using default tx_info.\n");
	}
	
	return (0);
}
EXPORT_SYMBOL(__tx_info_n_read);

int __tx_info_n_write(struct file *filp, char *buf, size_t count, loff_t *offp)
{
	static struct rtk_ni_test_txinfo *data;
	char tmpbuf[64];
	char *strptr;
	char *fieldptr,*valueptr;
	unsigned long long value64;
	unsigned int value;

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
		
		if(strcmp(fieldptr,"default"))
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
			
			printk("set field: %s, value %d\n",fieldptr,value);
			
			if(!strcmp(fieldptr,"flow_id"))
			{
				data->tx_info_flag |= RTK_NI_TEST_TXINFOFLAG_FLOW_ID;
				data->tx_info.flow_id = value;
			}
			else if(!strcmp(fieldptr,"go_9th_queue"))
			{
				data->tx_info_flag |= RTK_NI_TEST_TXINFOFLAG_GO_9TH_QUEUE;
				data->tx_info.go_9th_queue = value;
			}
			else if(!strcmp(fieldptr,"txq_index"))
			{
				data->tx_info_flag |= RTK_NI_TEST_TXINFOFLAG_TXQ_INDEX;
				data->tx_info.core_config.bf.txq_index = value;
			}
			else if(!strcmp(fieldptr,"ldpid"))
			{
				data->tx_info_flag |= RTK_NI_TEST_TXINFOFLAG_LDPID;
				data->tx_info.core_config.bf.ldpid = value;
			}
			else if(!strcmp(fieldptr,"lspid"))
			{
				data->tx_info_flag |= RTK_NI_TEST_TXINFOFLAG_LSPID;
				data->tx_info.core_config.bf.lspid = value;
			}
			else if(!strcmp(fieldptr,"is_from_ca_tx"))
			{
				data->tx_info_flag |= RTK_NI_TEST_TXINFOFLAG_IS_FROM_CA_TX;
				data->tx_info.core_config.bf.is_from_ca_tx = value;
			}
			else if(!strcmp(fieldptr,"bypass_fwd_engine"))
			{
				data->tx_info_flag |= RTK_NI_TEST_TXINFOFLAG_BYPASS_FWD_ENGINE;
				data->tx_info.core_config.bf.bypass_fwd_engine = value;
			}
			else if(!strcmp(fieldptr,"cb_fn_mask"))
			{
				data->tx_info_flag |= RTK_NI_TEST_TXINFOFLAG_CB_FN_MASK;
				data->tx_info.core_config.bf.cb_fn_mask = value;
			}
			else if(!strcmp(fieldptr,"flow_id_set"))
			{
				data->tx_info_flag |= RTK_NI_TEST_TXINFOFLAG_FLOW_ID_SET;
				data->tx_info.core_config.bf.flow_id_set = value;
			}
			else if(!strcmp(fieldptr,"sw_id"))
			{
				data->tx_info_flag |= RTK_NI_TEST_TXINFOFLAG_SW_ID;
				data->tx_info.core_config.bf.sw_id = value64;
			}
			else if(!strcmp(fieldptr,"xmit_done_cb_fn"))
			{
				data->tx_info_flag |= RTK_NI_TEST_TXINFOFLAG_XMIT_DONE_CB_FN;
				data->tx_info.xmit_done_cb_fn = value;
			}
			else if(!strcmp(fieldptr,"bypass_lso"))
			{
				data->tx_info_flag |= RTK_NI_TEST_TXINFOFLAG_BYPASS_LSO;
				data->tx_info.bypass_lso = value;
			}
			else if(!strcmp(fieldptr,"force_def_tx_en"))
			{
				data->tx_info_flag |= RTK_NI_TEST_TXINFOFLAG_FORCE_DEF_TX_EN;
				data->tx_info.force_def_tx_en = value;
			}
			else if(!strcmp(fieldptr,"ptp_tx_type"))
			{
				data->tx_info_flag |= RTK_NI_TEST_TXINFOFLAG_PTP_TX_TYPE;
				data->tx_info.ptp_tx_cmd.ptp_tx_type = value;
			}
			else if(!strcmp(fieldptr,"udp_checksum_offset"))
			{
				data->tx_info_flag |= RTK_NI_TEST_TXINFOFLAG_UDP_CHECKSUM_OFFSET;
				data->tx_info.ptp_tx_cmd.udp_checksum_offset = value;
			}
			else if(!strcmp(fieldptr,"modified_field_offset"))
			{
				data->tx_info_flag |= RTK_NI_TEST_TXINFOFLAG_MODIFIED_FIELD_OFFSET;
				data->tx_info.ptp_tx_cmd.modified_field_offset = value;
			}
			else if(!strcmp(fieldptr,"tx_cmd"))
			{
				data->tx_info_flag |= RTK_NI_TEST_TXINFOFLAG_TX_CMD;
				data->tx_info.ptp_tx_cmd.tx_cmd = value;
			}
			else if(!strcmp(fieldptr,"correction_select"))
			{
				data->tx_info_flag |= RTK_NI_TEST_TXINFOFLAG_CORRECTION_SELECT;
				data->tx_info.ptp_tx_cmd.correction_select = value;
			}
			else if(!strcmp(fieldptr,"pkt_type"))
			{
				data->tx_info_flag |= RTK_NI_TEST_TXINFOFLAG_PKT_TYPE;
				data->tx_info.pkt_type = value;
			}
			else if(!strcmp(fieldptr,"lsopara_0_segment_size"))
			{
				data->dma_hdr.lso_para0_flag |= RTK_NI_TEST_PARA_0_FLAG_SEGMENT_SIZE;
				data->dma_hdr.lso_para0.bf.segment_size = value;
			}
			else if(!strcmp(fieldptr,"lsopara_0_keep_txCon_lsopara"))
			{
				data->dma_hdr.lso_para0_flag |= RTK_NI_TEST_PARA_0_FLAG_KEEP_TXCON_LSOPARA;
				data->dma_hdr.lso_para0.bf.keep_txCon_lsopara = value;
			}
			else if(!strcmp(fieldptr,"lsopara_0_dma_aft_l2fib_enable"))
			{
				data->dma_hdr.lso_para0_flag |= RTK_NI_TEST_PARA_0_FLAG_DMA_AFT_L2FIB_ENABLE;
				data->dma_hdr.lso_para0.bf.dma_aft_l2fib_enable = value;
			}
			else if(!strcmp(fieldptr,"lsopara_0_dma_aft_l2fib_index"))
			{
				data->dma_hdr.lso_para0_flag |= RTK_NI_TEST_PARA_0_FLAG_DMA_AFT_L2FIB_INDEX;
				data->dma_hdr.lso_para0.bf.dma_aft_l2fib_index = value;
			}
			else if(!strcmp(fieldptr,"lsopara_0_tx_no_hdr_chk_dis"))
			{
				data->dma_hdr.lso_para0_flag |= RTK_NI_TEST_PARA_0_FLAG_TX_NO_HDR_CHK_DIS;
				data->dma_hdr.lso_para0.bf.tx_no_hdr_chk_dis = value;
			}
			else if(!strcmp(fieldptr,"lsopara_0_unknown_tag_en"))
			{
				data->dma_hdr.lso_para0_flag |= RTK_NI_TEST_PARA_0_FLAG_UNKNOWN_TAG_EN;
				data->dma_hdr.lso_para0.bf.unknown_tag_en = value;
			}
			else if(!strcmp(fieldptr,"lsopara_0_segment_en"))
			{
				data->dma_hdr.lso_para0_flag |= RTK_NI_TEST_PARA_0_FLAG_SEGMENT_EN;
				data->dma_hdr.lso_para0.bf.segment_en = value;
			}
			else if(!strcmp(fieldptr,"lsopara_0_ipv4_en"))
			{
				data->dma_hdr.lso_para0_flag |= RTK_NI_TEST_PARA_0_FLAG_IPV4_EN;
				data->dma_hdr.lso_para0.bf.ipv4_en = value;
			}
			else if(!strcmp(fieldptr,"lsopara_0_ipv6_en"))
			{
				data->dma_hdr.lso_para0_flag |= RTK_NI_TEST_PARA_0_FLAG_IPV6_EN;
				data->dma_hdr.lso_para0.bf.ipv6_en = value;
			}
			else if(!strcmp(fieldptr,"lsopara_0_tcp_en"))
			{
				data->dma_hdr.lso_para0_flag |= RTK_NI_TEST_PARA_0_FLAG_TCP_EN;
				data->dma_hdr.lso_para0.bf.tcp_en = value;
			}
			else if(!strcmp(fieldptr,"lsopara_0_udp_en"))
			{
				data->dma_hdr.lso_para0_flag |= RTK_NI_TEST_PARA_0_FLAG_UDP_EN;
				data->dma_hdr.lso_para0.bf.udp_en = value;
			}
			else if(!strcmp(fieldptr,"lsopara_0_bypass_en"))
			{
				data->dma_hdr.lso_para0_flag |= RTK_NI_TEST_PARA_0_FLAG_BYPASS_EN;
				data->dma_hdr.lso_para0.bf.bypass_en = value;
			}
			else if(!strcmp(fieldptr,"lsopara_0_lenfix_en"))
			{
				data->dma_hdr.lso_para0_flag |= RTK_NI_TEST_PARA_0_FLAG_LENFIX_EN;
				data->dma_hdr.lso_para0.bf.lenfix_en = value;
			}
			else if(!strcmp(fieldptr,"lsopara_1_packet_size"))
			{
				data->dma_hdr.lso_para1_flag |= RTK_NI_TEST_PARA_1_FLAG_PACKET_SIZE;
				data->dma_hdr.lso_para1.bf.packet_size = value;
			}
			else if(!strcmp(fieldptr,"dma_aft_l2fib_enable"))
			{
				data->tx_info_flag |= RTK_NI_TEST_TXINFOFLAG_DMA_AFT_FIB_EN;
				data->tx_info.dma_aft_l2fib_enable = value;
			}
			else if(!strcmp(fieldptr,"dma_aft_l2fib_index"))
			{
				data->tx_info_flag |= RTK_NI_TEST_TXINFOFLAG_DMA_AFT_FIB_INDEX;
				data->tx_info.dma_aft_l2fib_index = value;
			}
			else if(!strcmp(fieldptr,"hdra_cos"))
			{
				data->dma_hdr.header_a_flag |= RTK_NI_TEST_HDR_A_FLAG_COS;
				data->dma_hdr.header_a.bits.cos = value;
			}
			else if(!strcmp(fieldptr,"hdra_ldpid"))
			{
				data->dma_hdr.header_a_flag |= RTK_NI_TEST_HDR_A_FLAG_LDPID;
				data->dma_hdr.header_a.bits.ldpid = value;
			}
			else if(!strcmp(fieldptr,"hdra_lspid"))
			{
				data->dma_hdr.header_a_flag |= RTK_NI_TEST_HDR_A_FLAG_LSPID;
				data->dma_hdr.header_a.bits.lspid = value;
			}
			else if(!strcmp(fieldptr,"hdra_pkt_size"))
			{
				data->dma_hdr.header_a_flag |= RTK_NI_TEST_HDR_A_FLAG_PKT_SIZE;
				data->dma_hdr.header_a.bits.pkt_size = value;
			}
			else if(!strcmp(fieldptr,"hdra_fe_bypass"))
			{
				data->dma_hdr.header_a_flag |= RTK_NI_TEST_HDR_A_FLAG_FE_BYPASS;
				data->dma_hdr.header_a.bits.fe_bypass = value;
			}
			else if(!strcmp(fieldptr,"hdra_hdr_type"))
			{
				data->dma_hdr.header_a_flag |= RTK_NI_TEST_HDR_A_FLAG_HDR_TYPE;
				data->dma_hdr.header_a.bits.hdr_type = value;
			}
			else if(!strcmp(fieldptr,"hdra_mcgid"))
			{
				data->dma_hdr.header_a_flag |= RTK_NI_TEST_HDR_A_FLAG_MCGID;
				data->dma_hdr.header_a.bits.bits_32_63.pkt_info.mcgid = value;
			}
			else if(!strcmp(fieldptr,"hdra_drop_code"))
			{
				data->dma_hdr.header_a_flag |= RTK_NI_TEST_HDR_A_FLAG_DROP_CODE;
				data->dma_hdr.header_a.bits.bits_32_63.pkt_info.drop_code = value;
			}
			else if(!strcmp(fieldptr,"hdra_rx_pkt_type"))
			{
				data->dma_hdr.header_a_flag |= RTK_NI_TEST_HDR_A_FLAG_RX_PKT_TYPE;
				data->dma_hdr.header_a.bits.bits_32_63.pkt_info.rx_pkt_type = value;
			}
			else if(!strcmp(fieldptr,"hdra_no_drop"))
			{
				data->dma_hdr.header_a_flag |= RTK_NI_TEST_HDR_A_FLAG_NO_DROP;
				data->dma_hdr.header_a.bits.bits_32_63.pkt_info.no_drop = value;
			}
			else if(!strcmp(fieldptr,"hdra_mirror"))
			{
				data->dma_hdr.header_a_flag |= RTK_NI_TEST_HDR_A_FLAG_MIRROR;
				data->dma_hdr.header_a.bits.bits_32_63.pkt_info.mirror = value;
			}
			else if(!strcmp(fieldptr,"hdra_mark"))
			{
				data->dma_hdr.header_a_flag |= RTK_NI_TEST_HDR_A_FLAG_MARK;
				data->dma_hdr.header_a.bits.bits_32_63.pkt_info.mark = value;
			}
			else if(!strcmp(fieldptr,"hdra_pol_en"))
			{
				data->dma_hdr.header_a_flag |= RTK_NI_TEST_HDR_A_FLAG_POL_EN;
				data->dma_hdr.header_a.bits.bits_32_63.pkt_info.pol_en = value;
			}
			else if(!strcmp(fieldptr,"hdra_pol_id"))
			{
				data->dma_hdr.header_a_flag |= RTK_NI_TEST_HDR_A_FLAG_POL_ID;
				data->dma_hdr.header_a.bits.bits_32_63.pkt_info.pol_id = value;
			}
			else if(!strcmp(fieldptr,"hdra_pol_grp_id"))
			{
				data->dma_hdr.header_a_flag |= RTK_NI_TEST_HDR_A_FLAG_POL_GROUP_ID;
				data->dma_hdr.header_a.bits.bits_32_63.pkt_info.pol_grp_id = value;
			}
			else if(!strcmp(fieldptr,"hdra_deep_q"))
			{
				data->dma_hdr.header_a_flag |= RTK_NI_TEST_HDR_A_FLAG_DEEP_Q;
				data->dma_hdr.header_a.bits.bits_32_63.pkt_info.deep_q = value;
			}
			else if(!strcmp(fieldptr,"hdra_cpu_flg"))
			{
				data->dma_hdr.header_a_flag |= RTK_NI_TEST_HDR_A_FLAG_CPU_FLG;
				data->dma_hdr.header_a.bits.bits_32_63.pkt_info.cpu_flg = value;
			}
			else if(!strcmp(fieldptr,"hdra_cmd_asel"))
			{
				data->dma_hdr.header_a_flag |= RTK_NI_TEST_HDR_A_FLAG_CMD_ASEL;
				data->dma_hdr.header_a.bits.bits_32_63.ptp_cmd.cmd_asel = value;
			}
			else if(!strcmp(fieldptr,"hdra_cmd_op"))
			{
				data->dma_hdr.header_a_flag |= RTK_NI_TEST_HDR_A_FLAG_CMD_OP;
				data->dma_hdr.header_a.bits.bits_32_63.ptp_cmd.cmd_op = value;
			}
			else if(!strcmp(fieldptr,"hdra_cmd_mode"))
			{
				data->dma_hdr.header_a_flag |= RTK_NI_TEST_HDR_A_FLAG_CMD_MODE;
				data->dma_hdr.header_a.bits.bits_32_63.ptp_cmd.cmd_mode = value;
			}
			else if(!strcmp(fieldptr,"hdra_ptp_type"))
			{
				data->dma_hdr.header_a_flag |= RTK_NI_TEST_HDR_A_FLAG_PTP_TYPE;
				data->dma_hdr.header_a.bits.bits_32_63.ptp_cmd.ptp_type = value;
			}
			else if(!strcmp(fieldptr,"hdra_cmd_offset"))
			{
				data->dma_hdr.header_a_flag |= RTK_NI_TEST_HDR_A_FLAG_CMD_OFFSET;
				data->dma_hdr.header_a.bits.bits_32_63.ptp_cmd.cmd_offset = value;
			}
			else if(!strcmp(fieldptr,"hdra_udp_cksum_offset"))
			{
				data->dma_hdr.header_a_flag |= RTK_NI_TEST_HDR_A_FLAG_UDP_CHECKSUM_OFFSET;
				data->dma_hdr.header_a.bits.bits_32_63.ptp_cmd.udp_cksum_offset = value;
			}
			else if(!strcmp(fieldptr,"one_desc"))
			{
				data->dma_hdr.one_desc = value;
			}
			else
			{
				goto errout;
			}
		}
		else
		{
			printk("set tx_info to default.\n");
			memset(&(data->tx_info), 0, sizeof(ca_ni_tx_config_t));
			data->tx_info_flag = 0;
			memset(&(data->dma_hdr.header_a), 0, sizeof(HEADER_A_T));
			data->dma_hdr.header_a_flag = 0;
			data->dma_hdr.one_desc = 0;
			memset(&(data->dma_hdr.lso_para0), 0, sizeof(dma_lsopara_0_t));
			data->dma_hdr.lso_para0_flag = 0;
			memset(&(data->dma_hdr.lso_para1), 0, sizeof(dma_lsopara_1_t));
			data->dma_hdr.lso_para1_flag = 0;
		}
		
		return count;
	}
	else
	{
errout:
		printk("%s error\n", __func__);
		printk("default\n");
		printk("flow_id\n");
		printk("go_9th_queue\n");
		printk("txq_index\n");
		printk("ldpid\n");
		printk("lspid\n");
		printk("is_from_ca_tx\n");
		printk("bypass_fwd_engine\n");
		printk("cb_fn_mask\n");
		printk("flow_id_set\n");
		printk("sw_id\n");
		printk("xmit_done_cb_fn\n");
		printk("bypass_lso\n");
		printk("force_def_tx_en\n");
		printk("ptp_tx_type\n");
		printk("udp_checksum_offset\n");
		printk("modified_field_offset\n");
		printk("tx_cmd\n");
		printk("pkt_type\n");
		printk("dma_aft_l2fib_enable\n");
		printk("dma_aft_l2fib_index\n");
		printk("lsopara_0_segment_size\n");
		printk("lsopara_0_keep_txCon_lsopara\n");
		printk("lsopara_0_dma_aft_l2fib_enable\n");
		printk("lsopara_0_dma_aft_l2fib_index\n");
		printk("lsopara_0_tx_no_hdr_chk_dis\n");
		printk("lsopara_0_unknown_tag_en\n");
		printk("lsopara_0_segment_en\n");
		printk("lsopara_0_ipv4_en\n");
		printk("lsopara_0_ipv6_en\n");
		printk("lsopara_0_tcp_en\n");
		printk("lsopara_0_udp_en\n");
		printk("lsopara_0_bypass_en\n");
		printk("lsopara_0_lenfix_en\n");
		printk("lsopara_1_packet_size\n");
		printk("hdra_cos\n");
		printk("hdra_ldpid\n");
		printk("hdra_lspid\n");
		printk("hdra_pkt_size\n");
		printk("hdra_fe_bypass\n");
		printk("hdra_hdr_type\n");
		printk("hdra_mcgid\n");
		printk("hdra_drop_code\n");
		printk("hdra_rx_pkt_type\n");
		printk("hdra_no_drop\n");
		printk("hdra_mirror\n");
		printk("hdra_mark\n");
		printk("hdra_pol_en\n");
		printk("hdra_pol_id\n");
		printk("hdra_pol_grp_id\n");
		printk("hdra_deep_q\n");
		printk("hdra_cpu_flg\n");
		printk("hdra_cmd_asel\n");
		printk("hdra_cmd_op\n");
		printk("hdra_cmd_mode\n");
		printk("hdra_ptp_type\n");
		printk("hdra_cmd_offset\n");
		printk("hdra_udp_cksum_offset\n");
	}
	
	return count;
}
EXPORT_SYMBOL(__tx_info_n_write);

int __flow_write(struct file *filp, char *buf, size_t count, loff_t *offp)
{
	uint32_t ret;
	aal_hash_key_t hash_key;
	aal_hash_action_t hash_action;
	aal_hash_aging_e hash_age = 0;
	uint32_t rtk8277_hash_age_idle = 1;
	int32_t mainHashIdx = 0;

	uint32_t profileIdx;
	uint32_t tupleIdx = 0;
	uint8_t tpid_idx;

	if(rtk_ni_test_priv.flow_info.index != 0xFFFFFFFF)
	{
		//ret = ca_flow_delete(0, rtk_ni_test_priv.flow_info.index);
		ret = aal_hash_delete(0, rtk_ni_test_priv.flow_info.index);
		if(ret != AAL_E_OK)
			printk(">>>>> Delete Main Hash flow[%d] fail, ret = 0x%x", rtk_ni_test_priv.flow_info.index, ret);
		else
			rtk_ni_test_priv.flow_info.index = 0xFFFFFFFF;
	}
	if(rtk_ni_test_priv.flow_info.key_ip_protocol == 0)
		return count;

	memset(&hash_key, 0, sizeof(hash_key));
	// hash action init
	memset(&hash_action, 0, sizeof(hash_action));

	{
		profileIdx = 0;
		/* hash key generation*/
		// === key: L2 ===
		hash_key.orig_lspid = rtk_ni_test_priv.flow_info.key_sport;

		

		// === key: L3 ===
		hash_key.ip_vld = TRUE;
		hash_key.ip_ver = 0;	// 1: IPv6, 0: IPv4
		hash_key.ip_protocol = rtk_ni_test_priv.flow_info.key_ip_protocol;	// 1: TCP, 0: UDP


		hash_key.ip_sa_0 = htonl(rtk_ni_test_priv.flow_info.key_ip_sa);
		hash_key.ip_da_0 = htonl(rtk_ni_test_priv.flow_info.key_ip_da);

		// === key: L4 ===
		hash_key.l4_sp_exact_range = rtk_ni_test_priv.flow_info.key_l4_sport;
		hash_key.l4_dp_exact_range = rtk_ni_test_priv.flow_info.key_l4_dport;

		/* hash action generation*/
		// === action: L3 ===
		if(rtk_ni_test_priv.flow_info.act_dscp_msk)
		{
			hash_action.ip_dscp_update_en1 = TRUE;
			hash_action.ip_dscp1 = rtk_ni_test_priv.flow_info.act_dscp;
		}
		if(rtk_ni_test_priv.flow_info.act_sw_id_msk){

			//wifi ssid
			hash_action.mdata_byte = rtk_ni_test_priv.flow_info.act_sw_id[0];
			hash_action.mdata_byte_vld = 1;
		}
		// forward by port
		hash_action.dpid_vld = TRUE;
		hash_action.permit = TRUE;
		hash_action.mcgid = rtk_ni_test_priv.flow_info.act_dport;
		hash_action.deepq = TRUE; //enable deepq
		hash_action.dpid_pri = 1;

	}

	ret = aal_hash_add(0, &hash_key, &hash_action, 0, 7, 0, profileIdx, &mainHashIdx);
	
	if (ret != CA_E_OK) {
		rtk_ni_test_priv.flow_info.index = 0xFFFFFFFF;
		printk("fail to add main hash entry. (ret=%d)\n", ret);
	}else if(ret == CA_E_OK){
		rtk_ni_test_priv.flow_info.index = mainHashIdx;
		printk(">>>>> Add Main Hash flow[%d]\n", mainHashIdx);
		aal_hash_age_set(AAL_TABLE_HASH_HASH_TBL, mainHashIdx, rtk8277_hash_age_idle);
	}
	

	return count;
}

EXPORT_SYMBOL(__flow_write);

static void rl6706_test_apply_txinfo(ca_ni_tx_config_t *tx_config, rtk_ni_test_txinfo_t test_txinfo)
{
	unsigned int tx_info_flag = test_txinfo.tx_info_flag;
	ca_ni_tx_config_t *tx_info = &test_txinfo.tx_info;
	unsigned int lso_para0_flag = test_txinfo.dma_hdr.lso_para0_flag;
	rtk_ni_dma_hdrinfo_t *dma_info = &test_txinfo.dma_hdr;
	
	if(tx_info_flag)
	{
		/*flow_id*/
		if(tx_info_flag&RTK_NI_TEST_TXINFOFLAG_FLOW_ID)
		{
			tx_config->flow_id = tx_info->flow_id;
		}
		/*go_9th_queue*/
		if(tx_info_flag&RTK_NI_TEST_TXINFOFLAG_GO_9TH_QUEUE)
		{
			tx_config->go_9th_queue = tx_info->go_9th_queue;
		}
		/*core_config*/
		if(tx_info_flag&RTK_NI_TEST_TXINFOFLAG_TXQ_INDEX)
		{
			tx_config->core_config.bf.txq_index = tx_info->core_config.bf.txq_index;
		}
		if(tx_info_flag&RTK_NI_TEST_TXINFOFLAG_LDPID)
		{
			tx_config->core_config.bf.ldpid = tx_info->core_config.bf.ldpid;
		}
		if(tx_info_flag&RTK_NI_TEST_TXINFOFLAG_LSPID)
		{
			tx_config->core_config.bf.lspid = tx_info->core_config.bf.lspid;
		}
		if(tx_info_flag&RTK_NI_TEST_TXINFOFLAG_IS_FROM_CA_TX)
		{
			tx_config->core_config.bf.is_from_ca_tx = tx_info->core_config.bf.is_from_ca_tx;
		}
		if(tx_info_flag&RTK_NI_TEST_TXINFOFLAG_BYPASS_FWD_ENGINE)
		{
			tx_config->core_config.bf.bypass_fwd_engine = tx_info->core_config.bf.bypass_fwd_engine;
		}
		if(tx_info_flag&RTK_NI_TEST_TXINFOFLAG_CB_FN_MASK)
		{
			tx_config->core_config.bf.cb_fn_mask = tx_info->core_config.bf.cb_fn_mask;
		}
		if(tx_info_flag&RTK_NI_TEST_TXINFOFLAG_FLOW_ID_SET)
		{
			tx_config->core_config.bf.flow_id_set = tx_info->core_config.bf.flow_id_set;
		}
		if(tx_info_flag&RTK_NI_TEST_TXINFOFLAG_SW_ID)
		{
			tx_config->core_config.bf.sw_id = tx_info->core_config.bf.sw_id;
		}
		/*xmit_done_cb_fn*/
		if(tx_info_flag&RTK_NI_TEST_TXINFOFLAG_XMIT_DONE_CB_FN)
		{
			tx_config->xmit_done_cb_fn = tx_info->xmit_done_cb_fn;
		}
		/*bypass_lso*/
		if(tx_info_flag&RTK_NI_TEST_TXINFOFLAG_BYPASS_LSO)
		{
			tx_config->bypass_lso = tx_info->bypass_lso;
		}
		if(tx_info_flag&RTK_NI_TEST_TXINFOFLAG_FORCE_DEF_TX_EN)
		{
			tx_config->force_def_tx_en = tx_info->force_def_tx_en;
		}
		/*ptp_tx_cmd*/
		if(tx_info_flag&RTK_NI_TEST_TXINFOFLAG_PTP_TX_TYPE)
		{
			tx_config->ptp_tx_cmd.ptp_tx_type = tx_info->ptp_tx_cmd.ptp_tx_type;
		}
		if(tx_info_flag&RTK_NI_TEST_TXINFOFLAG_UDP_CHECKSUM_OFFSET)
		{
			tx_config->ptp_tx_cmd.udp_checksum_offset = tx_info->ptp_tx_cmd.udp_checksum_offset;
		}
		if(tx_info_flag&RTK_NI_TEST_TXINFOFLAG_MODIFIED_FIELD_OFFSET)
		{
			tx_config->ptp_tx_cmd.modified_field_offset = tx_info->ptp_tx_cmd.modified_field_offset;
		}
		if(tx_info_flag&RTK_NI_TEST_TXINFOFLAG_TX_CMD)
		{
			tx_config->ptp_tx_cmd.tx_cmd = tx_info->ptp_tx_cmd.tx_cmd;
		}
		if(tx_info_flag&RTK_NI_TEST_TXINFOFLAG_CORRECTION_SELECT)
		{
			tx_config->ptp_tx_cmd.correction_select = tx_info->ptp_tx_cmd.correction_select;
		}
		/*pkt_type*/
		if(tx_info_flag&RTK_NI_TEST_TXINFOFLAG_PKT_TYPE)
		{
			tx_config->pkt_type = tx_info->pkt_type;
		}
		/*dma_aft_l2fib*/
		if(tx_info_flag&RTK_NI_TEST_TXINFOFLAG_DMA_AFT_FIB_EN)
		{
			tx_config->dma_aft_l2fib_enable = tx_info->dma_aft_l2fib_enable;
		}
		if(tx_info_flag&RTK_NI_TEST_TXINFOFLAG_DMA_AFT_FIB_INDEX)
		{
			tx_config->dma_aft_l2fib_index = tx_info->dma_aft_l2fib_index;
		}
	}
	else
	{
		TX_TRACE("using default tx_info.");
	}

	if(lso_para0_flag)
	{
		if(lso_para0_flag&RTK_NI_TEST_PARA_0_FLAG_SEGMENT_SIZE)
		{
			tx_config->lso_para0.bf.segment_size = dma_info->lso_para0.bf.segment_size;
		}
		if(lso_para0_flag&RTK_NI_TEST_PARA_0_FLAG_KEEP_TXCON_LSOPARA)
		{
			tx_config->lso_para0.bf.keep_txCon_lsopara = dma_info->lso_para0.bf.keep_txCon_lsopara;
		}
		if(lso_para0_flag&RTK_NI_TEST_PARA_0_FLAG_DMA_AFT_L2FIB_ENABLE)
		{
			tx_config->lso_para0.bf.dma_aft_l2fib_enable = dma_info->lso_para0.bf.dma_aft_l2fib_enable;
		}
		if(lso_para0_flag&RTK_NI_TEST_PARA_0_FLAG_DMA_AFT_L2FIB_INDEX)
		{
			tx_config->lso_para0.bf.dma_aft_l2fib_index = dma_info->lso_para0.bf.dma_aft_l2fib_index;
		}
		if(lso_para0_flag&RTK_NI_TEST_PARA_0_FLAG_TX_NO_HDR_CHK_DIS)
		{
			tx_config->lso_para0.bf.tx_no_hdr_chk_dis = dma_info->lso_para0.bf.tx_no_hdr_chk_dis;
		}
		if(lso_para0_flag&RTK_NI_TEST_PARA_0_FLAG_UNKNOWN_TAG_EN)
		{
			tx_config->lso_para0.bf.unknown_tag_en = dma_info->lso_para0.bf.unknown_tag_en;
		}
		if(lso_para0_flag&RTK_NI_TEST_PARA_0_FLAG_SEGMENT_EN)
		{
			tx_config->lso_para0.bf.segment_en = dma_info->lso_para0.bf.segment_en;
		}
		if(lso_para0_flag&RTK_NI_TEST_PARA_0_FLAG_IPV4_EN)
		{
			tx_config->lso_para0.bf.ipv4_en = dma_info->lso_para0.bf.ipv4_en;
		}
		if(lso_para0_flag&RTK_NI_TEST_PARA_0_FLAG_IPV6_EN)
		{
			tx_config->lso_para0.bf.ipv6_en = dma_info->lso_para0.bf.ipv6_en;
		}
		if(lso_para0_flag&RTK_NI_TEST_PARA_0_FLAG_TCP_EN)
		{
			tx_config->lso_para0.bf.tcp_en = dma_info->lso_para0.bf.tcp_en;
		}
		if(lso_para0_flag&RTK_NI_TEST_PARA_0_FLAG_UDP_EN)
		{
			tx_config->lso_para0.bf.udp_en = dma_info->lso_para0.bf.udp_en;
		}
		if(lso_para0_flag&RTK_NI_TEST_PARA_0_FLAG_BYPASS_EN)
		{
			tx_config->lso_para0.bf.bypass_en = dma_info->lso_para0.bf.bypass_en;
		}
		if(lso_para0_flag&RTK_NI_TEST_PARA_0_FLAG_LENFIX_EN)
		{
			tx_config->lso_para0.bf.lenfix_en = dma_info->lso_para0.bf.lenfix_en;
		}
	}
	else
	{
		TX_TRACE("using default tx_info.lso_para0");
	}
}

#if defined(CONFIG_LUNA_G3_SERIES) && defined(CONFIG_RTL_MULTI_LAN_DEV)
extern struct ca_ni_multi_lan_dev_table_entry ca_ni_multi_lan_dev_table[MAX_CA_NI_MULTI_LAN_DEV_NUM];
#define TOTAL_CA_NI_MULTI_LAN_DEV_NUM	((sizeof(ca_ni_multi_lan_dev_table))/(sizeof(struct ca_ni_multi_lan_dev_table_entry)))

static int rl6706_test_ca_ni_is_multi_lan_device(struct net_device *dev)
{
	unsigned int totalDev = TOTAL_CA_NI_MULTI_LAN_DEV_NUM;
	char* dev_name;
	int i;

	for (i = 0; i < totalDev; i++) {
		if (ca_ni_multi_lan_dev_table[i].dev_instant) {
			dev_name = ca_ni_multi_lan_dev_table[i].dev_instant->name;
		}
		else {
			printk("no dev_instant, strange.......\n");
			dev_name = ca_ni_multi_lan_dev_table[i].ifname;
		}
		if (!strcmp(dev_name, dev->name)) {
			return (1);
		}
	}
	return (0);
}
#endif

int rl6706_test_rx2txl34csreset(struct sk_buff *skb)
{
	struct iphdr *iphdr;
	struct ipv6hdr *ipv6hdr;
	struct tcphdr *tcphdr;
	struct udphdr *udphdr;
	char *current_ptr;
	__be16 proto;
	__be16 checksum = (rtk_ni_test_priv.rx2txl34csreset < 0xffff)?rtk_ni_test_priv.rx2txl34csreset:0;

	TX_TRACE("%s-%d enter", __func__, __LINE__);

	current_ptr = &(skb->data[ETH_ALEN*2]);
	skb_reset_mac_header(skb);
	proto = ntohs(*((__be16 *) current_ptr));
	if (proto==ETH_P_IP) {
		current_ptr += sizeof(proto);
		iphdr = (struct iphdr *)current_ptr;
		TX_TRACE("IPv4 header checksum reset (%02X %02X)", (ntohs(iphdr->check)&0xff00)>>8, (ntohs(iphdr->check)&0xff));
		iphdr->check = checksum;
		skb_set_network_header(skb, ETH_ALEN*2 + sizeof(proto));
		skb_set_transport_header(skb, ETH_ALEN*2 + sizeof(proto) + sizeof(struct iphdr));
		if(iphdr->protocol == RTK_NI_TEST_L4PROTO_TCP)
		{
			current_ptr += sizeof(struct iphdr);
			tcphdr = current_ptr;			
			TX_TRACE("TCP header checksum reset (%02X %02X)", (ntohs(tcphdr->check)&0xff00)>>8, (ntohs(tcphdr->check)&0xff));
			tcphdr->check = checksum;
		}
		else if(iphdr->protocol == RTK_NI_TEST_L4PROTO_UDP)
		{
			current_ptr += sizeof(struct iphdr);
			udphdr = current_ptr;
			TX_TRACE("UDP header checksum reset (%02X %02X)", (ntohs(udphdr->check)&0xff00)>>8, (ntohs(udphdr->check)&0xff));
			udphdr->check = checksum;
		}
	} else if (proto==ETH_P_IPV6) {
		TX_TRACE("It's an IPv6 packet");
		current_ptr += sizeof(proto);
		ipv6hdr = (struct ipv6hdr *)current_ptr;		
		skb_set_network_header(skb, ETH_ALEN*2 + sizeof(proto));
		skb_set_transport_header(skb, ETH_ALEN*2 + sizeof(proto) + sizeof(struct ipv6hdr));
		if(ipv6hdr->nexthdr == RTK_NI_TEST_L4PROTO_TCP)
		{
			current_ptr += sizeof(struct ipv6hdr);
			tcphdr = current_ptr;
			TX_TRACE("TCP header checksum reset (%02X %02X)", (ntohs(tcphdr->check)&0xff00)>>8, (ntohs(tcphdr->check)&0xff));
			tcphdr->check = checksum;
		}
		else if(ipv6hdr->nexthdr == RTK_NI_TEST_L4PROTO_UDP)
		{
			current_ptr += sizeof(struct ipv6hdr);
			udphdr = current_ptr;
			TX_TRACE("UDP header checksum reset (%02X %02X)", (ntohs(udphdr->check)&0xff00)>>8, (ntohs(udphdr->check)&0xff));
			udphdr->check = checksum;
		}
	}

	TX_TRACE("%s-%d exit", __func__, __LINE__);

	TX_SKB_DBG(skb, RTK_NI_TEST_SKB_TX);

	return (0);
}

int rl6706_test_dump_txinfo(ca_ni_tx_config_t *ca_tx_config)
{
	/*flow_id*/
	TX_TRACE("flow_id=%d", ca_tx_config->flow_id);
	/*go_9th_queue*/
	TX_TRACE("go_9th_queue=%d", ca_tx_config->go_9th_queue);
	/*core_config*/
	TX_TRACE("core_config=0x%llx", ca_tx_config->core_config.longlong);
	TX_TRACE("txq_index=%d", ca_tx_config->core_config.bf.txq_index);
	TX_TRACE("ldpid=%d", ca_tx_config->core_config.bf.ldpid);
	TX_TRACE("lspid=%d", ca_tx_config->core_config.bf.lspid);
	TX_TRACE("is_from_ca_tx=%d", ca_tx_config->core_config.bf.is_from_ca_tx);
	TX_TRACE("bypass_fwd_engine=%d", ca_tx_config->core_config.bf.bypass_fwd_engine);
	TX_TRACE("cb_fn_mask=%d", ca_tx_config->core_config.bf.cb_fn_mask);
	TX_TRACE("flow_id_set=%d", ca_tx_config->core_config.bf.flow_id_set);
	TX_TRACE("sw_id=%d", ca_tx_config->core_config.bf.sw_id);
	/*xmit_done_cb_fn*/
	TX_TRACE("xmit_done_cb_fn=%p", ca_tx_config->xmit_done_cb_fn);
	/*bypass_lso*/
	TX_TRACE("bypass_lso=%d", ca_tx_config->bypass_lso);
	TX_TRACE("force_def_tx_en=%d", ca_tx_config->force_def_tx_en);
	/*ptp_tx_cmd*/
	TX_TRACE("ptp_tx_type=%d", ca_tx_config->ptp_tx_cmd.ptp_tx_type);
	TX_TRACE("udp_checksum_offset=%d", ca_tx_config->ptp_tx_cmd.udp_checksum_offset);
	TX_TRACE("modified_field_offset=%d", ca_tx_config->ptp_tx_cmd.modified_field_offset);
	TX_TRACE("tx_cmd=%d", ca_tx_config->ptp_tx_cmd.tx_cmd);
	TX_TRACE("correction_select=%d", ca_tx_config->ptp_tx_cmd.correction_select);
	/*pkt_type*/
	TX_TRACE("pkt_type=%d", ca_tx_config->pkt_type);
	/*dma_aft_l2fib*/
	TX_TRACE("dma_aft_l2fib_enable=%d", ca_tx_config->dma_aft_l2fib_enable);
	TX_TRACE("dma_aft_l2fib_index=%d", ca_tx_config->dma_aft_l2fib_index);
	
	return (0);
}

struct net_device* ca_ni_decide_rx_device(ca_eth_private_t *cep, unsigned int phy_src_port);

int rl6706_test_nic_rxhook(struct napi_struct *napi, struct net_device *dev, struct sk_buff *skb, nic_hook_private_t *nh_priv)
{
	ca_eth_private_t *cep = netdev_priv(napi->dev);
	//ca_eth_private_t *cep = netdev_priv(skb->dev);
	struct net_device_stats *stats = &cep->dev->stats;
	ca_ni_tx_config_t ca_tx_config;
	u16 vid;
	int ret;
	ca_uint16_t ethertype;
	int vlan_offset,pkt_len;
	ca_uint8_t *tmp_ptr;
	struct sk_buff *temp_skb;

	spin_lock_bh(&rtk_ni_test_priv.rtk_ni_test_lock);

	if(!rtk_ni_test_priv.rx_portmask || rtk_ni_test_priv.rx_portmask&(1<<PORT_ID(nh_priv->hdr_a->bits.lspid)))
	{
		RX_TRACE("%s-%d: enter >>>>>>>>>>", __func__, __LINE__);
		RX_TRACE("%s-%d: dev=%s spa=%d", __func__, __LINE__, skb->dev->name, nh_priv->hdr_a->bits.lspid);

		if(rtk_ni_test_priv.rxqos) {
			if (skb->data[0] == 0x00 && skb->data[1] == 0xaa && skb->data[2] == 0xaa && skb->data[3] == 0xaa && skb->data[4] == 0xaa) {
				if ( skb->data[5] < RTK_NI_TEST_MAX_RX_QOS_QUEUE_NUM) 
				{
					RX_TRACE("%s-%d: packet from queue %d", __func__, __LINE__, skb->data[5]);
					rtk_ni_test_priv.rxqos_stat_pkt_cnt[skb->data[5]]++;
					rtk_ni_test_priv.rxqos_stat_byte_cnt[skb->data[5]] += skb->len;
				}
				else
				{
					RX_TRACE("%s-%d: packet from unexpected queue %d !", __func__, __LINE__, skb->data[5]);
				}
			}
		}

		if(rtk_ni_test_priv.rx_info.save_skb && !rtk_ni_test_priv.rx2tx) {
			dev_kfree_skb(rtk_ni_test_priv.rx_info.save_skb);
		}
		rtk_ni_test_priv.rx_info.save_skb = NULL;
	
		//memcpy(&rtk_ni_test_priv.rx_info, nh_priv, sizeof(nic_hook_private_t));
		memcpy(&rtk_ni_test_priv.rx_info.da_mac, nh_priv->da_mac, sizeof(ca_mac_addr_t));
		memcpy(&rtk_ni_test_priv.rx_info.sa_mac, nh_priv->sa_mac, sizeof(ca_mac_addr_t));
		memcpy(&rtk_ni_test_priv.rx_info.hdr_a, nh_priv->hdr_a, sizeof(HEADER_A_T));
		memcpy(&rtk_ni_test_priv.rx_info.hdr_cpu, nh_priv->hdr_cpu, sizeof(HEADER_CPU_T));
		memcpy(&rtk_ni_test_priv.rx_info.hdr_ptp, nh_priv->hdr_ptp, sizeof(HEADER_PTP_T));

		//rtk_ni_test_priv.rx_info.save_skb = dev_alloc_skb(skb->len);
		if (rtk_ni_test_priv.rx_info.save_skb)
		{
			memcpy(rtk_ni_test_priv.rx_info.save_skb->data, skb->data, (skb->len+ETH_HLEN)-skb->data_len);
			skb_put(rtk_ni_test_priv.rx_info.save_skb, skb->len-skb->data_len);
			RX_TRACE("%s-%d: Save SKB, len=%d", __func__, __LINE__, skb->len-skb->data_len);
			if (skb_shinfo(skb)->frag_list) {
				for (temp_skb = skb_shinfo(skb)->frag_list; temp_skb; temp_skb = temp_skb->next) {
					RX_TRACE("%s-%d: Save SKB in frag_list, len=%d", __func__, __LINE__, temp_skb->len);
					memcpy(rtk_ni_test_priv.rx_info.save_skb->data+rtk_ni_test_priv.rx_info.save_skb->len, temp_skb->data, temp_skb->len);
					skb_put(rtk_ni_test_priv.rx_info.save_skb, temp_skb->len);		
				}

			}
			RX_SKB_DBG(rtk_ni_test_priv.rx_info.save_skb, RTK_NI_TEST_SKB_RX);
		}
		else
		{
			RX_SKB_DBG(skb, RTK_NI_TEST_SKB_RX);
		}

		if(rtk_ni_test_priv.rx2tx)
		{
			memset(&ca_tx_config, 0, sizeof(ca_tx_config));
			ca_tx_config.core_config.bf.ldpid = PORT_ID(nh_priv->hdr_a->bits.lspid);
			ca_tx_config.core_config.bf.txq_index = 0;
			ca_tx_config.core_config.bf.lspid = RTK_NI_TEST_MAC_PORT_CPU;
			ca_tx_config.core_config.bf.is_from_ca_tx =  1;
			ca_tx_config.core_config.bf.bypass_fwd_engine =  1;

			rl6706_test_apply_txinfo(&ca_tx_config, rtk_ni_test_priv.tx_info[RTK_NI_TEST_TXINFO_INDEX_NORMAL]);

			if((nh_priv->hdr_a->bits.lspid >= 0x12 && nh_priv->hdr_a->bits.lspid <= 0x17)
				|| (nh_priv->hdr_a->bits.ldpid >= 0x12 && nh_priv->hdr_a->bits.ldpid <= 0x17))
			{
				rl6706_test_apply_txinfo(&ca_tx_config, rtk_ni_test_priv.tx_info[RTK_NI_TEST_TXINFO_INDEX_WIFI]);
			}
			
			rl6706_test_dump_txinfo(&ca_tx_config);

			if (rtk_ni_test_priv.rx_info.save_skb)
			{
				if(rtk_ni_test_priv.rx2txl34csreset)
				{
					TX_TRACE("clear L34 checksum.");
					rl6706_test_rx2txl34csreset(rtk_ni_test_priv.rx_info.save_skb);
				}
				rtk_ni_test_priv.rx_info.save_skb->dev = skb->dev;
				TX_SKB_DBG(rtk_ni_test_priv.rx_info.save_skb, RTK_NI_TEST_SKB_TX);
				rtk_ni_test_priv.tx_api[rtk_ni_test_priv.tx_api_idx](rtk_ni_test_priv.rx_info.save_skb, rtk_ni_test_priv.rx_info.save_skb->dev, &ca_tx_config);
				dev_kfree_skb(skb);
			}
			else
			{
				if(rtk_ni_test_priv.rx2txl34csreset)
				{
					TX_TRACE("clear L34 checksum.");
					rl6706_test_rx2txl34csreset(skb);
				}
				TX_SKB_DBG(skb, RTK_NI_TEST_SKB_TX);
				rtk_ni_test_priv.tx_api[rtk_ni_test_priv.tx_api_idx](skb, skb->dev, &ca_tx_config);
			}
		}
		else if((nh_priv->hdr_a->bits.lspid >= 0x12 && nh_priv->hdr_a->bits.lspid <= 0x17)
			&& (nh_priv->hdr_a->bits.ldpid >= 0x12 && nh_priv->hdr_a->bits.ldpid <= 0x17))
		{
			memset(&ca_tx_config, 0, sizeof(ca_tx_config));
			ca_tx_config.core_config.bf.ldpid = PORT_ID(nh_priv->hdr_a->bits.lspid);
			ca_tx_config.core_config.bf.txq_index = 0;
			ca_tx_config.core_config.bf.lspid = RTK_NI_TEST_MAC_PORT_CPU;
			ca_tx_config.core_config.bf.is_from_ca_tx =  1;
			ca_tx_config.core_config.bf.bypass_fwd_engine =  1;
		
			rl6706_test_apply_txinfo(&ca_tx_config, rtk_ni_test_priv.tx_info[RTK_NI_TEST_TXINFO_INDEX_WIFI]);

			rl6706_test_dump_txinfo(&ca_tx_config);

			TX_SKB_DBG(skb, RTK_NI_TEST_SKB_TX);

			rtk_ni_test_priv.tx_api[rtk_ni_test_priv.tx_api_idx](skb, skb->dev, &ca_tx_config);
		}
		else
		{
			spin_unlock_bh(&rtk_ni_test_priv.rtk_ni_test_lock);
			return RE8670_RX_CONTINUE;
			skb->protocol = eth_type_trans(skb, skb->dev);
			skb->pkt_type = PACKET_HOST;
			/* end of fill the sturcture of skb */
			//dump_port_cfg(&(cep->port_cfg));
			ca_skb_out(skb);

			if (unlikely(napi && ((dev->features) & NETIF_F_GRO))) {
				napi_gro_receive(napi, skb);
			}
			else{
				netif_receive_skb(skb);
			}
		}
	
		if(rtk_ni_test_priv.debug_times)
			rtk_ni_test_priv.debug_times--;
		RX_TRACE("%s-%d: exit <<<<<<<<<<", __func__, __LINE__);
	}
	else
	{
		spin_unlock_bh(&rtk_ni_test_priv.rtk_ni_test_lock);
		return RE8670_RX_CONTINUE;
		skb->protocol = eth_type_trans(skb, skb->dev);
		skb->pkt_type = PACKET_HOST;
		/* end of fill the sturcture of skb */
		//dump_port_cfg(&(cep->port_cfg));
		ca_skb_out(skb);

		if (unlikely(napi && ((dev->features) & NETIF_F_GRO))) {
			napi_gro_receive(napi, skb);
		}
		else{
			netif_receive_skb(skb);
		}
	}

	spin_unlock_bh(&rtk_ni_test_priv.rtk_ni_test_lock);
	
	return RE8670_RX_STOP_SKBNOFREE;
}

netdev_tx_t rtk_ni_start_xmit(struct sk_buff *skb, struct net_device *dev,ca_ni_tx_config_t *tx_config)
{
	dma_lsopara_0_t *p_lso_para0;
	dma_lsopara_1_t *p_lso_para1;
	HEADER_A_T *p_ni_header_a;
	int oneDesc;

	p_lso_para0 = &rtk_ni_test_priv.tx_info[RTK_NI_TEST_TXINFO_INDEX_NORMAL].dma_hdr.lso_para0;
	p_lso_para1 = &rtk_ni_test_priv.tx_info[RTK_NI_TEST_TXINFO_INDEX_NORMAL].dma_hdr.lso_para1;
	p_ni_header_a = &rtk_ni_test_priv.tx_info[RTK_NI_TEST_TXINFO_INDEX_NORMAL].dma_hdr.header_a;
	oneDesc = rtk_ni_test_priv.tx_info[RTK_NI_TEST_TXINFO_INDEX_NORMAL].dma_hdr.one_desc;
	if(p_lso_para0->wrd || p_lso_para1->wrd) 
	{
		TX_TRACE("%s-%d: user defined HEADER_A & LSO_PATA & oneDesc=%d", __func__, __LINE__, oneDesc);
		return __rtk_ni_start_xmit(skb, p_ni_header_a, NULL , p_lso_para0 , p_lso_para1, oneDesc);
	}
	else
	{
		TX_TRACE("%s-%d: user defined HEADER_A & oneDesc=%d", __func__, __LINE__, oneDesc);
		return __rtk_ni_start_xmit(skb, p_ni_header_a, NULL , NULL , NULL, oneDesc);
	}
}

netdev_tx_t rtk_ni_ndo_start_xmit(struct sk_buff *skb, struct net_device *dev,ca_ni_tx_config_t *tx_config)
{
	dma_lsopara_0_t *p_lso_para0;
	dma_lsopara_1_t *p_lso_para1;
	HEADER_A_T *p_ni_header_a;
	int oneDesc;

	skb->dev = dev_get_by_name(&init_net, "eth0.4");
	skb->dev->netdev_ops->ndo_start_xmit(skb, skb->dev);
}

static int rl6706_test_init(void)
{
	nic_register_rxhook(0x7f,RENIC_RXPRI_PATCH,rl6706_test_nic_rxhook);
	memset(&rtk_ni_test_priv, 0, sizeof(struct rtk_ni_test_private));
	spin_lock_init(&rtk_ni_test_priv.rtk_ni_test_lock);
	rtk_ni_test_priv.tx_api[0] = __ca_ni_start_xmit;
	rtk_ni_test_priv.tx_api[1] = __ca_ni_start_xmit_buf;
	rtk_ni_test_priv.tx_api[2] = rtk_ni_start_xmit;
	rtk_ni_test_priv.tx_api[3] = rtk_ni_ndo_start_xmit;
	return (0);
}

static int rl6706_test_exit(void)
{
	nic_unregister_rxhook(0x7f,RENIC_RXPRI_PATCH,rl6706_test_nic_rxhook);
	return (0);
}

static int rl6706_test_start_xmit(struct sk_buff *skb)
{
	ca_ni_tx_config_t ca_tx_config;

	if(skb == NULL)
	{
		TX_TRACE("skb==NULL return.");
		return -1;
	}

	memset(&ca_tx_config, 0, sizeof(ca_ni_tx_config_t));
	ca_tx_config.core_config.bf.ldpid = PORT_ID(0);
	ca_tx_config.core_config.bf.txq_index = 0;
	ca_tx_config.core_config.bf.lspid = RTK_NI_TEST_MAC_PORT_CPU;
	ca_tx_config.core_config.bf.is_from_ca_tx =  1;
	ca_tx_config.core_config.bf.bypass_fwd_engine =  1;

	rl6706_test_apply_txinfo(&ca_tx_config, rtk_ni_test_priv.tx_info[RTK_NI_TEST_TXINFO_INDEX_NORMAL]);

	rl6706_test_dump_txinfo(&ca_tx_config);

	if(skb->dev == NULL)
	{
		skb->dev = dev_get_by_name(&init_net, "eth0");
	}
	if(skb->dev)
	{
		TX_TRACE("skb->dev=%s", skb->dev->name);
	}

	TX_SKB_DBG(skb, RTK_NI_TEST_SKB_TX);

	rtk_ni_test_priv.tx_api[rtk_ni_test_priv.tx_api_idx](skb, skb->dev, &ca_tx_config);

	return (0);
}

int __rtk_ni_test_init(void)
{
	return rl6706_test_init();
}
EXPORT_SYMBOL(__rtk_ni_test_init);

int __rtk_ni_test_exit(void)
{
	return rl6706_test_exit();
}
EXPORT_SYMBOL(__rtk_ni_test_exit);

int __rtk_ni_test_start_xmit(struct sk_buff *skb)
{
	return rl6706_test_start_xmit(skb);
}
EXPORT_SYMBOL(__rtk_ni_test_start_xmit);

