#ifndef RL6706_RTL8277C_TEST_H
#define RL6706_RTL8277C_TEST_H

int nic_register_rxhook(int portmask,int priority,p2rfunc_t rx);
int nic_unregister_rxhook(int portmask,int priority,p2rfunc_t rx);
int nic_register_txfunc(p2tfunc_t pfunc);
int nic_register_txfunc_default(void);
netdev_tx_t nic_egress_start_xmit(struct sk_buff *skb, struct net_device *dev, ca_ni_tx_config_t *tx_config);

#define RTK_NI_TEST_MAC_PORT_CPU	0x10

enum RTK_NI_TEST_TXINFOFLAG{
	RTK_NI_TEST_TXINFOFLAG_FLOW_ID = (1<<0),
	RTK_NI_TEST_TXINFOFLAG_GO_9TH_QUEUE = (1<<1),
	RTK_NI_TEST_TXINFOFLAG_TXQ_INDEX = (1<<2),
	RTK_NI_TEST_TXINFOFLAG_LDPID = (1<<3),
	RTK_NI_TEST_TXINFOFLAG_LSPID = (1<<4),
	RTK_NI_TEST_TXINFOFLAG_IS_FROM_CA_TX = (1<<5),
	RTK_NI_TEST_TXINFOFLAG_BYPASS_FWD_ENGINE = (1<<6),
	RTK_NI_TEST_TXINFOFLAG_CB_FN_MASK = (1<<7),
	RTK_NI_TEST_TXINFOFLAG_FLOW_ID_SET = (1<<8),
	RTK_NI_TEST_TXINFOFLAG_SW_ID = (1<<9),
	RTK_NI_TEST_TXINFOFLAG_XMIT_DONE_CB_FN = (1<<10),
	RTK_NI_TEST_TXINFOFLAG_BYPASS_LSO = (1<<11),
	RTK_NI_TEST_TXINFOFLAG_PTP_TX_TYPE = (1<<12),
	RTK_NI_TEST_TXINFOFLAG_UDP_CHECKSUM_OFFSET = (1<<13),
	RTK_NI_TEST_TXINFOFLAG_MODIFIED_FIELD_OFFSET = (1<<14),
	RTK_NI_TEST_TXINFOFLAG_TX_CMD = (1<<15),
	RTK_NI_TEST_TXINFOFLAG_CORRECTION_SELECT = (1<<16),
	RTK_NI_TEST_TXINFOFLAG_PKT_TYPE = (1<<17),
	RTK_NI_TEST_TXINFOFLAG_DMA_AFT_FIB_EN = (1<<18),
	RTK_NI_TEST_TXINFOFLAG_DMA_AFT_FIB_INDEX = (1<<19),
	RTK_NI_TEST_TXINFOFLAG_FORCE_DEF_TX_EN = (1<<20),
};

enum RTK_NI_TEST_HDR_A_FLAG{
	RTK_NI_TEST_HDR_A_FLAG_COS = (1<<0),
	RTK_NI_TEST_HDR_A_FLAG_LDPID = (1<<1),
	RTK_NI_TEST_HDR_A_FLAG_LSPID = (1<<2),
	RTK_NI_TEST_HDR_A_FLAG_PKT_SIZE = (1<<3),
	RTK_NI_TEST_HDR_A_FLAG_FE_BYPASS = (1<<4),
	RTK_NI_TEST_HDR_A_FLAG_HDR_TYPE = (1<<5),
	RTK_NI_TEST_HDR_A_FLAG_MCGID = (1<<6),
	RTK_NI_TEST_HDR_A_FLAG_DROP_CODE = (1<<7),
	RTK_NI_TEST_HDR_A_FLAG_RX_PKT_TYPE = (1<<8),
	RTK_NI_TEST_HDR_A_FLAG_NO_DROP = (1<<9),
	RTK_NI_TEST_HDR_A_FLAG_MIRROR = (1<<10),
	RTK_NI_TEST_HDR_A_FLAG_MARK = (1<<11),
	RTK_NI_TEST_HDR_A_FLAG_POL_EN = (1<<12),
	RTK_NI_TEST_HDR_A_FLAG_POL_ID = (1<<13),
	RTK_NI_TEST_HDR_A_FLAG_POL_GROUP_ID = (1<<14),
	RTK_NI_TEST_HDR_A_FLAG_GRP_ID = (1<<15),
	RTK_NI_TEST_HDR_A_FLAG_DEEP_Q = (1<<16),
	RTK_NI_TEST_HDR_A_FLAG_CPU_FLG = (1<<17),
	RTK_NI_TEST_HDR_A_FLAG_CMD_ASEL = (1<<18),
	RTK_NI_TEST_HDR_A_FLAG_CMD_OP = (1<<19),
	RTK_NI_TEST_HDR_A_FLAG_CMD_MODE = (1<<20),
	RTK_NI_TEST_HDR_A_FLAG_PTP_TYPE = (1<<21),
	RTK_NI_TEST_HDR_A_FLAG_CMD_OFFSET = (1<<22),
	RTK_NI_TEST_HDR_A_FLAG_UDP_CHECKSUM_OFFSET = (1<<23),
};

enum RTK_NI_TEST_PARA_0_FLAG{
	RTK_NI_TEST_PARA_0_FLAG_SEGMENT_SIZE = (1<<0),
	RTK_NI_TEST_PARA_0_FLAG_KEEP_TXCON_LSOPARA = (1<<1),
	RTK_NI_TEST_PARA_0_FLAG_DMA_AFT_L2FIB_ENABLE = (1<<2),
	RTK_NI_TEST_PARA_0_FLAG_DMA_AFT_L2FIB_INDEX = (1<<3),
	RTK_NI_TEST_PARA_0_FLAG_UNKNOWN_TAG_EN = (1<<4),
	RTK_NI_TEST_PARA_0_FLAG_SEGMENT_EN = (1<<5),
	RTK_NI_TEST_PARA_0_FLAG_IPV4_EN = (1<<6),
	RTK_NI_TEST_PARA_0_FLAG_IPV6_EN = (1<<7),
	RTK_NI_TEST_PARA_0_FLAG_TCP_EN = (1<<8),
	RTK_NI_TEST_PARA_0_FLAG_UDP_EN = (1<<9),
	RTK_NI_TEST_PARA_0_FLAG_BYPASS_EN = (1<<10),
	RTK_NI_TEST_PARA_0_FLAG_LENFIX_EN = (1<<11),
	RTK_NI_TEST_PARA_0_FLAG_TX_NO_HDR_CHK_DIS = (1<<12),
};

enum RTK_NI_TEST_PARA_1_FLAG{
	RTK_NI_TEST_PARA_1_FLAG_PACKET_SIZE = (1<<0),
};

typedef struct rtk_ni_dma_hdrinfo {
	unsigned int one_desc;
	unsigned int header_a_flag;
	HEADER_A_T header_a;
	unsigned int lso_para0_flag;
	dma_lsopara_0_t lso_para0;
	unsigned int lso_para1_flag;
	dma_lsopara_1_t lso_para1;
} rtk_ni_dma_hdrinfo_t;

typedef struct rtk_ni_test_txinfo {
	ca_ni_tx_config_t tx_info;
	unsigned int tx_info_flag;
	rtk_ni_dma_hdrinfo_t dma_hdr;
} rtk_ni_test_txinfo_t;

typedef struct rtk_ni_test_nic_hook_private
{
	ca_uint8_t *save_skb_data;
	ca_mac_addr_t sa_mac;
	ca_mac_addr_t da_mac;
	HEADER_A_T hdr_a;
	HEADER_CPU_T hdr_cpu;
	HEADER_PTP_T hdr_ptp;
	struct sk_buff *save_skb;
}rtk_ni_test_nic_hook_private_t ;

#endif
