/*
 * Copyright (c) Cortina-Access Limited 2015.  All rights reserved.
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA  02111-1307  USA
 */
#ifndef __CA_NI_TX_H__
#define __CA_NI_TX_H__

#include <linux/netdevice.h>

#include "ca_ni_common.h"
#include "rx.h"
#include "ptp.h"

#ifdef CA_BIG_ENDIAN
#define CRCPOLY_BE                                              0x04c11db7
#else /* CA_LITTLE_ENDIAN */
#define CRCPOLY_LE                                              0xedb88320
#endif

//#define CA_NI_DMA_LSO_TXQ_NUM		6       /* Maximum is 8 */
#define CA_NI_DMA_LSO_TXQ_IDX		0
#define CA_NI_DMA_LSO_CA_TX_TXQ_IDX	7	/* TX queue ID 7 has highest priority */
#define CA_PE_DMA_LSO_TXQ_IDX		6

#define RTL8277C_DMA_LSO_TX_HP11_SUPPORT

typedef enum ca_ni_dmalso_vp_e
{
	CA_NI_DMALSO_VP_0=0,		// reserved
	CA_NI_DMALSO_VP_1,		// ARM - CPU[1]
	CA_NI_DMALSO_VP_2,		// ARM - CPU[2]
	CA_NI_DMALSO_VP_3,		// ARM - CPU[3]
	CA_NI_DMALSO_VP_4,
	CA_NI_DMALSO_VP_5,
	CA_NI_DMALSO_VP_6,
	CA_NI_DMALSO_VP_7,
	CA_NI_DMALSO_VP_8,		// ARM - CPU[0]
	CA_NI_DMALSO_VP_9,
	CA_NI_DMALSO_VP_10,
	CA_NI_DMALSO_VP_11,		// PE - PE1 
}ca_ni_dmalso_vp_t;

#if defined(CONFIG_NE_TX_LLID_MAP)
#define CA_NI_TX_SRC_MAC_LLID_MAP_MAX   16
#endif

#define CA_NI_RWPTR_ADVANCE_ONE(x, max)       ((x == (max -1)) ? 0 : x+1)
#define CA_NI_RWPTR_ADVANCE_N(x, max, n)       ((x >= (max -n)) ? n-(max-x) : x+n)
#define CA_NI_TX_FINIDHED_PTR_RESERVE_NUM		2

/* struct used for Management mode */
struct ca_ni_priv {
        ca_uint64  rx_xram_base_addr;
        ca_uint64  rx_xram_end_addr;
        ca_uint32  rx_xram_start;
        ca_uint32  rx_xram_end;
        ca_uint64  tx_xram_base_addr;
        ca_uint64  tx_xram_end_addr;
        ca_uint32  tx_xram_start;
        ca_uint32  tx_xram_end;
};

typedef volatile union {
  struct {
    ca_uint32 next_link            : 10 ; /* bits  9: 0 */
    ca_uint32 bytes_valid          :  4 ; /* bits 13:10 */
    ca_uint32 reserved             : 16 ; /* bits 29:14 */
    ca_uint32 hdr_a                :  1 ; /* bits 30:30 */
    ca_uint32 ownership            :  1 ; /* bits 31:31 */
  } bf ;
  ca_uint32     wrd ;
} NI_HEADER_X_T;

typedef volatile union {
  struct {
    ca_uint32 packet_size       : 14 ; /* bits 13:0 */
    ca_uint32 byte_valid        :  4 ; /* bits 17:14 */
    ca_uint32 pfc               :  1 ; /* bits 18:18 */
    ca_uint32 valid             :  1 ; /* bits 19:19 */
    ca_uint32 drop              :  1 ; /* bits 20:20 */
    ca_uint32 runt              :  1 ; /* bits 21:21 */
    ca_uint32 oversize          :  1 ; /* bits 22:22 */
    ca_uint32 jumbo             :  1 ; /* bits 23:23 */
    ca_uint32 link_status       :  1 ; /* bits 24:24 */
    ca_uint32 jabber            :  1 ; /* bits 25:25 */
    ca_uint32 crc_error         :  1 ; /* bits 26:26 */
    ca_uint32 pause             :  1 ; /* bits 27:27 */
    ca_uint32 oam               :  1 ; /* bits 28:28 */
    ca_uint32 unknown_opcode    :  1 ; /* bits 29:29 */
    ca_uint32 multicast         :  1 ; /* bits 30:30 */
    ca_uint32 broadcast         :  1 ; /* bits 31:31 */
  } bf ;
  ca_uint32     wrd ;
} NI_PACKET_STATUS_T;

typedef union {
        u32 wrd;
        struct bit_9009c {
                u32 rptr                : 13;   /* bits 12:0  */
                u32 reserved            : 19;   /* bits 31:13 */
        } bf;
} dma_rptr_t;

/*
 * DMA LSO Tx Description Word 0
 */

#define CA_NI_DMA_LSO_HEADER_A_EXIST	0x81000000	/* HP1:HP0=01 header_a exists, 10 header_a and header_cpu exists */
#define CA_NI_DMA_LSO_SOF_BIT         	0x40000000      /* 10: first descriptor */
#define CA_NI_DMA_LSO_EOF_BIT         	0x20000000      /* 01: last descriptor  */
#define CA_NI_DMA_LSO_ONE_BIT         	0x60000000      /* 11: only one descriptor */
#define CA_NIDMA_LSO_LINK_BIT        	0x00000000      /* 00: link descriptor  */

#define CA_NI_DMA_LSO_SOF           	0x2	/* 10: first descriptor */
#define CA_NI_DMA_LSO_EOF 		0x1	/* 01: last descriptor  */

typedef union {
        u32 wrd;
        struct bit_038 {
                u32 buf_addr;                   /* bits 31:0 */
        } bf;
} dma_txdesc_0_t;

typedef union {
        u32 wrd;
        struct bit_03c {
                u32 buf_addr_39_32      : 8;    /* bits 7:0 */
                u32 buf_len             : 16;   /* bits 23:8 */
                u32 hp0                 : 1;    /* bits 24 */
                u32 fbm                 : 1;    /* bits 25 */
                u32 fbm_pool_id         : 3;    /* bits 28:26 */
                u32 sop_eop             : 2;    /* bits 30:29 */
                u32 hp1                 : 1;    /* bits 31 */
        } bf;
        struct {
				u32 fe_bypass   		: 1;	/* bits 0 */
                u32 dev_id              : 7;    /* bits 7:1 */
                u32 buf_len             : 14;   /* bits 21:8 */
                u32 mode                : 1;    /* bits 22, always 0 */
                u32 dest_sel            : 1;    /* bits 23 */
                u32 hp0                 : 1;    /* bits 24, always 1 */
                u32 source              : 6;    /* bits 25:30 */
                u32 hp1                 : 1;    /* bits 31, always 1 */
        } bf_wifi_hwlookup;
        struct {
                u32 stream_id           : 8;    /* bits 7:0 */
                u32 buf_len             : 11;   /* bits 18:8 */
                u32 chk_sel             : 3;    /* bits 21:19 */
                u32 mode                : 1;    /* bits 22, always 1 */
                u32 direct              : 1;    /* bits 23, always 1 */
                u32 hp0                 : 1;    /* bits 24, always 1 */
                u32 aft_fib             : 6;    /* bits 25:30 */
                u32 hp1                 : 1;    /* bits 31, always 1 */
        } bf_direct_tx_wan;
        struct {
                u32 rsv                 : 1;    /* bits 0 */
                u32 dest                : 4;    /* bits 4:1 */
                u32 cos                 : 3;    /* bits 7:5 */
                u32 buf_len             : 11;   /* bits 18:8 */
                u32 chk_sel             : 3;    /* bits 21:19 */
                u32 mode                : 1;    /* bits 22, always 1 */
                u32 direct              : 1;    /* bits 23, always 0 */
                u32 hp0                 : 1;    /* bits 24, always 1 */
                u32 aft_fib             : 6;    /* bits 25:30 */
                u32 hp1                 : 1;    /* bits 31, always 1 */
        } bf_direct_tx_lan;
} dma_txdesc_1_t;

#ifndef __BIT
#define __BIT(x)                (1 << (x))
#endif
#define CA_NI_LSO_SEGMENT_EN          __BIT(25)
#define CA_NI_LSO_IPV4_FRAGMENT_EN    __BIT(26)
#define CA_NI_LSO_IPV6_FREGMENT_EN    __BIT(27)
#define CA_NI_LSO_TCP_CHECKSUM_EN     __BIT(28)
#define CA_NI_LSO_UDP_CHECKSUM_EN     __BIT(29)
#define CA_NI_LSO_BYPASS_EN           __BIT(30)
#define CA_NI_LSO_IP_LENFIX_EN        __BIT(31)

typedef union {
        u32 wrd;
        struct bit_040 {
                u32 segment_size        : 14;    /* bits 13:0 */
                u32 keep_txCon_lsopara	: 1;     /* bits 14:14 */ //reserved
                u32 dma_aft_l2fib_enable: 1;	 /* bits 15:15 */ //reserved
                u32 dma_aft_l2fib_index	: 6;	 /* bits 21:16 */ //reserved
                u32 tx_no_hdr_chk_dis   : 1;     /* bits 22:22 */ //reserved
                u32 reserved            : 1;     /* bits 23:23 */
                u32 unknown_tag_en      : 1;     /* bits 24:24 */
                u32 segment_en          : 1;     /* bits 25:25 */
                u32 ipv4_en             : 1;     /* bits 26:26 */
                u32 ipv6_en             : 1;     /* bits 27:27 */
                u32 tcp_en              : 1;     /* bits 28:28 */
                u32 udp_en              : 1;     /* bits 29:29 */
                u32 bypass_en           : 1;     /* bits 30:30 */
                u32 lenfix_en           : 1;     /* bits 31:31 */
        } bf;
} dma_lsopara_0_t;

typedef union {
	u32 wrd;
	struct bit_044 {
		u32 packet_size        : 16;     /* bits 15:0 */
		u32 reserved           : 16;     /* bits 31:16 */
	} bf;
} dma_lsopara_1_t;

typedef struct {
	dma_txdesc_0_t  word0;
	dma_txdesc_1_t  word1;
} dma_txdesc_t;

typedef struct {
	dma_lsopara_0_t lso_word0;
	dma_lsopara_1_t lso_word1;
	HEADER_A_T	header_a;
	HEADER_CPU_T    header_cpu;
} dma_txbuf_t;

typedef ca_status_t (*ni_cb_fn_xmit_done)(
	void * cookie,	void * pkt);

typedef struct {
	u32 rptr_reg;
	u32 wptr_reg;
	dma_txdesc_t *desc_base;
	dma_addr_t   desc_dma_addr;
	dma_txbuf_t  *buf_base;
	dma_addr_t   buf_dma_addr;
	u32 total_desc_num;
	u16 wptr;
	u16 rptr;
	unsigned short finished_idx;
	struct sk_buff *tx_skb[CA_NI_DMA_LSO_TXDESC_NUM];
	ni_cb_fn_xmit_done xmit_done_cb_fn[CA_NI_DMA_LSO_TXDESC_NUM];
	void *xmit_done_cookie[CA_NI_DMA_LSO_TXDESC_NUM];
	unsigned long total_finished;
	unsigned long intr_cnt;
	spinlock_t lock;
} dma_swtxq_t;

typedef union {
	ca_uint64 longlong;
	struct bit {
		ca_uint8_t txq_index;
		ca_uint8_t ldpid;
		ca_uint8_t mcgid;
		ca_uint8_t lspid;
		ca_uint8_t is_from_ca_tx:1;
		ca_uint8_t bypass_fwd_engine:1;
		ca_uint8_t cb_fn_mask:1;
		ca_uint8_t flow_id_set:1;
		ca_uint64_t sw_id;
	} bf;
} ni_tx_core_config_t;

typedef struct {
	ca_uint16_t flow_id;
	ca_uint16_t stream_id;
	ca_uint8_t go_9th_queue;
	ca_uint8_t dma_aft_l2fib_enable;
	ca_uint8_t dma_aft_l2fib_index;
	ni_tx_core_config_t core_config;
	ni_cb_fn_xmit_done xmit_done_cb_fn;
	void * cb_cookie;
	ca_uint8_t bypass_lso:1;
	ca_uint8_t force_def_tx_en:1;
	ca_ptp_cmd_t    ptp_tx_cmd;                       /* command to HW for PTP msg send */
	ca_pkt_type_t   pkt_type;
	dma_lsopara_0_t lso_para0;
} ca_ni_tx_config_t;

#if defined(CONFIG_NE_TX_LLID_MAP)
typedef struct ca_ni_tx_src_mac_llid_map_t{
        ca_uint32_t     valid;
        ca_mac_addr_t   source_mac;
        ca_uint32_t     llid;
} ca_ni_tx_src_mac_llid_map_t;

extern ca_ni_tx_src_mac_llid_map_t ca_ni_tx_src_mac_llid_map[CA_NI_TX_SRC_MAC_LLID_MAP_MAX];
#endif

typedef enum {
	RTK_TX_CHKSUM_SEL_DISABLE=0,
	RTK_TX_CHKSUM_SEL_AUTO,
	RTK_TX_CHKSUM_SEL_IPV4,
	RTK_TX_CHKSUM_SEL_IPV4_TCP,
	RTK_TX_CHKSUM_SEL_IPV4_UDP,
	RTK_TX_CHKSUM_SEL_IPV6_TCP,
	RTK_TX_CHKSUM_SEL_IPV6_UDP,
}rtk_tx_dma_lso_checksum_selection_t;

typedef enum {
	RTK_TX_MODE_DEFAULT=0,
	RTK_TX_MODE_DIRECT_TX_WAN,
	RTK_TX_MODE_DIRECT_TX_LAN,
	RTK_TX_MODE_WIFI_HW_LOOKUP,
	RTK_TX_MODE_DEFAULT_PATH_VERIFY,	//FPGA verify only
}rtk_tx_dma_lso_mode_t;

extern int dma_lso_vp10_irq, dma_lso_vp11_irq;

netdev_tx_t __ca_ni_start_xmit(struct sk_buff *skb, struct net_device *dev, ca_ni_tx_config_t *tx_config);
void ca_ni_init_tx_dma_lso(struct platform_device *pdev);
void ca_ni_cleanup_tx_dma_lso(struct platform_device *pdev);
#if LINUX_VERSION_CODE < KERNEL_VERSION(4,15,0)
void ca_ni_tx_completion_timer_cb(unsigned long data);
#else
void ca_ni_tx_completion_timer_cb(struct timer_list *t);
#endif
void cancel_tx_completion_timer(struct net_device *dev);
void ca_ni_reset_tx_ring(void);
int ca_ni_mgmt_start_xmit(struct sk_buff *skb, struct net_device *dev, int txq_index, int ldpid);
int ca_ni_mgmt_send_packet(u8 *pkt_data, int length);
netdev_tx_t __ca_ni_start_xmit_buf(struct sk_buff *skb, struct net_device *dev,
       ca_ni_tx_config_t *tx_config);
netdev_tx_t __ca_ni_start_xmit_buf_for_fc_dirTx(void * buf0, int len0, struct sk_buff *skb, ca_ni_tx_config_t *tx_config);
netdev_tx_t __ca_ni_start_xmit_buf_for_fc_wifi_hw_lookup(void * buf0, int len0, struct sk_buff *skb, ca_ni_tx_config_t *tx_config);
netdev_tx_t ca_ni_debugStart_xmit_buf(
    void * buf0, int len0, dma_txbuf_t *tx_headers, dma_txbuf_t *header_mask);
netdev_tx_t __rtk_ni_start_xmit(struct sk_buff *skb ,HEADER_A_T *p_ni_header_a ,HEADER_CPU_T *p_header_cpu ,dma_lsopara_0_t* p_lso_para0 ,dma_lsopara_1_t* p_lso_para1,int oneDesc);
#endif /* __CA_NI_TX_H__ */

