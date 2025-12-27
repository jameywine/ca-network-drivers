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
/*
 * aal_l3_pe.h: Hardware Abstraction Layer for Egress L3 If table to access hardware regsiters
 *
 */
#ifndef __AAL_L3_PE_H__
#define __AAL_L3_PE_H__

#include "ca_types.h"
#include "aal_table.h"

/***************************************************************************
 * PPPoE encapsulation
 ***************************************************************************/

int aal_l3pe_pppoe_cfg_set(unsigned char code, unsigned char ver_type);
int aal_l3pe_pppoe_cfg_get(unsigned char *code, unsigned char *ver_type);
int aal_l3pe_pppoe_ipv4_prot_set(unsigned short prot);
int aal_l3pe_pppoe_ipv4_prot_get(unsigned short *prot);
int aal_l3pe_pppoe_ipv6_prot_set(unsigned short prot);
int aal_l3pe_pppoe_ipv6_prot_get(unsigned short *prot);

/***************************************************************************
 * PE configuration
 ***************************************************************************/
#if 0
int aal_l3pe_dsl_tbl_clear(void);
int aal_l3pe_6rd_tbl_clear(void);
#endif

int aal_l3pe_pe_stomp_crc_set(bool mode);
int aal_l3pe_pe_stomp_crc_get(bool *mode);

int aal_l3pe_pe_bypass_crc_set(bool mode);
int aal_l3pe_pe_bypass_crc_get(bool *mode);

int aal_l3pe_pe_ignore_tqm_fe_rdy_set(bool mode);
int aal_l3pe_pe_ignore_tqm_fe_rdy_get(bool *mode);


/***************************************************************************
 * MTU
 ***************************************************************************/

int aal_l3pe_mtu_size_set(unsigned int idx, unsigned int mtu);
int aal_l3pe_mtu_size_get(unsigned int idx, unsigned int *mtu);

int aal_l3pe_mtu_size_add(/*CODEGEN_IGNORE_TAG*/unsigned int mtu, unsigned int *idx);
int aal_l3pe_mtu_size_del(/*CODEGEN_IGNORE_TAG*/unsigned int idx);
int aal_l3pe_mtu_size_lookup(/*CODEGEN_IGNORE_TAG*/unsigned int mtu, unsigned int *idx);


/***************************************************************************
 * Mirror
 ***************************************************************************/

int aal_l3pe_mirror_set(unsigned int ldpid, unsigned int cos, unsigned int fifo_high_thold, unsigned int fifo_low_thold);
int aal_l3pe_mirror_len_set(unsigned int len);

/***************************************************************************
 * Config - Dual Header Registers
 ***************************************************************************/

#define L3PE_DUAL_MAP_SINGLE_INTF(idx)	(idx+16)
#define L3PE_DUAL_HDR_GRE_ACK_MAX 16
#define L3PE_DUAL_HDR_GRE_SEQ_MAX 16
#define L3PE_DUAL_HDR_IPV4_ID_MAX 16
int aal_l3pe_gre_ack_set(unsigned int idx, unsigned int gre_ack);
int aal_l3pe_gre_ack_get(unsigned int idx, unsigned int *gre_ack);
int aal_l3pe_gre_seq_set(unsigned int idx, unsigned int gre_seq);
int aal_l3pe_gre_seq_get(unsigned int idx, unsigned int *gre_seq);
int aal_l3pe_ipv4_id_set(unsigned int idx, unsigned short ipv4_id);
int aal_l3pe_ipv4_id_get(unsigned int idx, unsigned short *ipv4_id);
int aal_l3pe_vxlan_hash1_sport_range_set(unsigned short min_sport, unsigned short max_sport);
int aal_l3pe_vxlan_hash1_sport_range_get(unsigned short *min_sport, unsigned short *max_sport); 

typedef enum l3pe_vxlan_hash2Ptn_s
{
	L3PE_VXLAN_HASH2_PTN_SPORT = 0,
	L3PE_VXLAN_HASH2_PTN_DPORT,
	L3PE_VXLAN_HASH2_PTN_SIP,
	L3PE_VXLAN_HASH2_PTN_DIP,
	L3PE_VXLAN_HASH2_PTN_END,
}l3pe_vxlan_hash2Ptn_t;
int aal_l3pe_vxlan_hash2_ptn_set(l3pe_vxlan_hash2Ptn_t ptnType, unsigned int code);
int aal_l3pe_vxlan_hash2_ptn_get(l3pe_vxlan_hash2Ptn_t ptnType, unsigned int *code);


/***************************************************************************
 * Config - Dual Header Table
 ***************************************************************************/


#define L3PE_DUAL_TBL_ENTRY_MAX 16
#define L3PE_DUAL_CONTENT_TBL_BUFF_SIZE_MAX 64
typedef struct _l3pe_dual_tbl_entry_s {

	ca_uint32_t	data0	: 32;
	ca_uint32_t	data1	: 32;
	ca_uint32_t	data2	: 32;
	ca_uint32_t	data3	: 32;
	ca_uint32_t	data4	: 32;
	ca_uint32_t	data5	: 32;
	ca_uint32_t	data6	: 32;
	ca_uint32_t	data7	: 32;
	ca_uint32_t	data8	: 32;
	ca_uint32_t	data9	: 32;
	ca_uint32_t	data10	: 32;
	ca_uint32_t	data11	: 32;
	ca_uint32_t	data12	: 32;
	ca_uint32_t	data13	: 32;
	ca_uint32_t	data14	: 32;
	ca_uint32_t	data15	: 32;
} __attribute__((packed)) _l3pe_dual_tbl_entry_t;

typedef struct l3pe_dual_tbl_entry_s {
	unsigned char buff[L3PE_DUAL_CONTENT_TBL_BUFF_SIZE_MAX];
} l3pe_dual_tbl_entry_t;

int aal_pe_dual_content_entry_add (
CA_IN	unsigned int		idx,
CA_IN	l3pe_dual_tbl_entry_t *dual_buff_entry);

int aal_pe_dual_content_entry_del (
CA_IN	unsigned int		idx);

int aal_pe_dual_content_entry_get (
CA_IN	unsigned int		idx,
CA_OUT	l3pe_dual_tbl_entry_t *dual_buff_entry);

int aal_pe_dual_content_table_flush(void);

int aal_l3pe_dual_content_tbl_init(void);
void aal_l3pe_dual_content_tbl_exit(void);
int __l3pe_dual_tbl_entry_add(void *entry, unsigned int *rslt_idx);
int __l3pe_dual_tbl_entry_add_by_idx(void *entry, unsigned int idx);
int __l3pe_dual_tbl_entry_del(unsigned int idx);
int __l3pe_dual_tbl_entry_set(unsigned int idx, void *entry);
int __l3pe_dual_tbl_entry_get(void *entry, unsigned int *rslt_idx);
int __l3pe_dual_tbl_entry_get_by_idx(unsigned int idx, void *entry);
int __l3pe_dual_tbl_table_flush(void);
int __l3pe_dual_tbl_get_avail_count(void);
void __l3pe_dual_tbl_entry_print(unsigned int start_idx, int count);


/***************************************************************************
 * Config - Dual Header Control Table
 ***************************************************************************/




#define L3PE_DUAL_CONTROL_TBL_ENTRY_MAX 16

typedef struct l3pe_dual_control_tbl_entry_s {

	/*word 0-3 */
	ca_uint32_t	dual_ctrl_mc_mac_map			: 1; /*bits [0:0]*/
	ca_uint32_t	dual_ctrl_tos_hsh_sel			: 1; /*bits [1:1]*/
	ca_uint32_t	dual_ctrl_inr_to_out_fld		: 8; /*bits [9:2]*/
	ca_uint32_t	dual_ctrl_vxlan_sp_ost			: 7; /*bits [16:10]*/
	ca_uint32_t	dual_ctrl_l4sum_rec				: 1; /*bits [17:17]*/
	ca_uint32_t dual_ctrl_dsl_mc_chk			: 1; /*bits [18:18]*/
	ca_uint32_t dual_ctrl_dsl_uc_chk			: 3; /*bits [21:19]*/
	ca_uint32_t	dual_ctrl_6rd_dip_suf_str_bit	: 6; /*bits [27:22]*/
	ca_uint32_t	dual_ctrl_6rd_dip_pre_len		: 5; /*bits [32:28]*/
	ca_uint32_t	dual_ctrl_map_drf_ver			: 1; /*bits [33:33]*/
	ca_uint32_t	dual_ctrl_mapt_pre_len			: 3; /*bits [36:34]*/
	ca_uint32_t	dual_ctrl_rep_ip_ttl			: 1; /*bits [37:37]*/
	ca_uint32_t	dual_ctrl_rep_ip_ptc			: 1; /*bits [38:38]*/
	ca_uint32_t	dual_ctrl_rep_ip_len_diff		: 7; /*bits [45:39]*/
	ca_uint32_t	dual_ctrl_rep_ip_len			: 1; /*bits [46:46]*/
	ca_uint32_t	dual_ctrl_rep_ip_ecn_en			: 1; /*bits [47:47]*/
	ca_uint32_t dual_ctrl_rep_ip_dscp_en 		: 1; /*bits [48:48]*/
	ca_uint32_t	dual_ctrl_ip6_oft				: 7; /*bits [55:49]*/
	ca_uint32_t	dual_ctrl_gre_mod_fld			: 2; /*bits [57:56]*/
	ca_uint32_t	dual_ctrl_gre_seq_ack_ost		: 7; /*bits [64:58]*/
	ca_uint32_t	dual_ctrl_ip4_ost				: 7; /*bits [71:65]*/
	ca_uint32_t	dual_ctrl_rep_len_diff2			: 7; /*bits [78:72]*/
	ca_uint32_t	dual_ctrl_rep_len_ost2			: 7; /*bits [85:79]*/
	ca_uint32_t	dual_ctrl_rep_len_diff1			: 7; /*bits [92:86]*/
	ca_uint32_t	dual_ctrl_rep_len_ost1			: 7; /*bits [99:93]*/
	ca_uint32_t	dual_ctrl_rep_ip_ver			: 1; /*bits [100:100]*/
	ca_uint32_t	dual_ctrl_rep_ip_en				: 1; /*bits [101:101]*/
	ca_uint32_t	dual_ctrl_ppp_ip_ver_ost		: 7; /*bits [108:102]*/
	ca_uint32_t	dual_ctrl_mtu_diff				: 7; /*bits [115:109]*/
	ca_uint32_t	dual_ctrl_hdr_len				: 7; /*bits [122:116]*/
	ca_uint32_t	dual_ctrl_hdr_fmt				: 2; /*bits [124:123]*/
	ca_uint32_t	dual_ctrl_rep_len_diff2_pad_ctrl	: 1; /*bits [125:125]*/
	ca_uint32_t	dual_ctrl_rep_len_diff1_pad_ctrl	: 1; /*bits [126:126]*/
	ca_uint32_t	dual_ctrl_rep_ip_len_diff_pad_ctrl	: 1; /*bits [127:127]*/


	
	/*word 4-15*/
	ca_uint32_t rsvd4 							: 32;
	ca_uint32_t rsvd5 							: 32;
	ca_uint32_t rsvd6 							: 32;
	ca_uint32_t rsvd7 							: 32;
	ca_uint32_t rsvd8 							: 32;
	ca_uint32_t rsvd9 							: 32;
	ca_uint32_t rsvd10 							: 32;
	ca_uint32_t rsvd11 							: 32;
	ca_uint32_t rsvd12 							: 32;
	ca_uint32_t rsvd13 							: 32;
	ca_uint32_t rsvd14 							: 32;
	ca_uint32_t rsvd15 							: 32;

	
} __attribute__((packed)) l3pe_dual_control_tbl_entry_t;

int aal_pe_dual_control_entry_add (
CA_IN	unsigned int		idx,
CA_OUT	l3pe_dual_control_tbl_entry_t *entry);

int aal_pe_dual_control_entry_del (
CA_IN	unsigned int		idx);

int aal_pe_dual_control_entry_get (
CA_IN	unsigned int		idx,
CA_OUT	l3pe_dual_control_tbl_entry_t *entry);

int aal_pe_dual_control_table_flush(void);

int aal_l3pe_dual_control_tbl_init(void);
void aal_l3pe_dual_control_tbl_exit(void);
int __l3pe_dual_control_tbl_entry_add(void *entry, unsigned int *rslt_idx);
int __l3pe_dual_control_tbl_entry_add_by_idx(void *entry, unsigned int idx);
int __l3pe_dual_control_tbl_entry_del(unsigned int idx);
int __l3pe_dual_control_tbl_entry_set(unsigned int idx, void *entry);
int __l3pe_dual_control_tbl_entry_get(void *entry, unsigned int *rslt_idx);
int __l3pe_dual_control_tbl_entry_get_by_idx(unsigned int idx, void *entry);
int __l3pe_dual_control_tbl_table_flush(void);
int __l3pe_dual_control_tbl_get_avail_count(void);
void __l3pe_dual_control_tbl_entry_print(unsigned int start_idx, int count);


/***************************************************************************
 * Config - Dual Header FMR Table
 ***************************************************************************/


#define L3PE_DUAL_FMR_TBL_ENTRY_MAX 3
#define L3PE_DUAL_FMR_TBL_BUFF_SIZE_MAX 8
typedef struct _l3pe_dual_FMR_tbl_entry_s {

	/*word 0-3*/
	ca_uint32_t	fmr_pre_addr_l;				/*bits [31:0]*/
	ca_uint32_t	fmr_pre_addr_h;				/*bits [63:31]*/
	ca_uint32_t	fmr_psid_str_ost	: 4;	/*bits [67:64]*/
	ca_uint32_t	fmr_psid_end_ost	: 4;	/*bits [71:68]*/
	ca_uint32_t	fmr_psid_refill		: 1;	/*bits [72:72]*/
	ca_uint32_t	fmr_pref_len		: 7;	/*bits [79:73]*/
	ca_uint32_t	fmr_drf_ver			: 1;	/*bits [80:80]*/
	ca_uint32_t	rsvd0_2				: 15;	/*bits [95:81]*/

	/*word 3-15*/
	ca_uint32_t rsvd3 				: 32;
	ca_uint32_t rsvd4 				: 32;
	ca_uint32_t rsvd5 				: 32;
	ca_uint32_t rsvd6 				: 32;
	ca_uint32_t rsvd7 				: 32;
	ca_uint32_t rsvd8 				: 32;
	ca_uint32_t rsvd9 				: 32;
	ca_uint32_t rsvd10 				: 32;
	ca_uint32_t rsvd11 				: 32;
	ca_uint32_t rsvd12 				: 32;
	ca_uint32_t rsvd13 				: 32;
	ca_uint32_t rsvd14 				: 32;
	ca_uint32_t rsvd15 				: 32;
	
} __attribute__((packed)) _l3pe_dual_FMR_tbl_entry_t;

typedef struct l3pe_dual_FMR_tbl_entry_s {
	unsigned char fmr_pre_addr[L3PE_DUAL_FMR_TBL_BUFF_SIZE_MAX];
	ca_uint32_t	fmr_psid_str_ost	: 4;	/*bits [67:64]*/
	ca_uint32_t	fmr_psid_end_ost	: 4;	/*bits [71:68]*/
	ca_uint32_t	fmr_psid_refill		: 1;	/*bits [72:72]*/
	ca_uint32_t	fmr_pref_len		: 7;	/*bits [79:73]*/
	ca_uint32_t	fmr_drf_ver			: 1;	/*bits [80:80]*/
	ca_uint32_t	fmr_resv			: 7;	/*bits [87:81]*/
} l3pe_dual_FMR_tbl_entry_t;

typedef enum {
	DUL_CTRL_POP_L2 = 0, 	// 0
	DUL_CTRL_POP_VLAN,     	// 1
	DUL_CTRL_POP_IP,     	// 2
	DUL_CTRL_POP_L2_PLUS,   // 3
	DUL_CTRL_POP_L3,     	// 4
	DUL_CTRL_POP_QOS,     	// 5
	DUL_CTRL_POP_L4,     	// 6
	DUL_CTRL_POP_PORT,     	// 7
} l3pe_dual_tbl_ctrl_protocol_t;
	
int aal_pe_dual_fmr_entry_add (
CA_IN	unsigned int		idx,
CA_IN	l3pe_dual_FMR_tbl_entry_t *dual_FMR_entry);

int aal_pe_dual_fmr_entry_del (
CA_IN	unsigned int		idx);

int aal_pe_dual_fmr_entry_get (
CA_IN	unsigned int		idx,
CA_OUT	l3pe_dual_FMR_tbl_entry_t *entry);

int aal_pe_dual_fmr_table_flush(void);

int aal_l3pe_dual_fmr_tbl_init(void);
void aal_l3pe_dual_fmr_tbl_exit(void);
int __l3pe_dual_fmr_tbl_entry_add(void *entry, unsigned int *rslt_idx);
int __l3pe_dual_fmr_tbl_entry_add_by_idx(void *entry, unsigned int idx);
int __l3pe_dual_fmr_tbl_entry_del(unsigned int idx);
int __l3pe_dual_fmr_tbl_entry_set(unsigned int idx, void *entry);
int __l3pe_dual_fmr_tbl_entry_get(void *entry, unsigned int *rslt_idx);
int __l3pe_dual_fmr_tbl_entry_get_by_idx(unsigned int idx, void *entry);
int __l3pe_dual_fmr_tbl_table_flush(void);
int __l3pe_dual_fmr_tbl_get_avail_count(void);
void __l3pe_dual_fmr_tbl_entry_print(unsigned int start_idx, int count);

/***************************************************************************
 * Counter
 ***************************************************************************/

/* all counter of DROP_SRC_XXX */
#define L3PE_CNTR_DROP_SRC_ENTRY_MAX	64
#define L3PE_CNTR_DROP_SRC_DATA_REG_NUM	2

/* all counter of RX */
#define L3PE_CNTR_RX_ENTRY_MAX		128
#define L3PE_CNTR_RX_DATA_REG_NUM	8

/* all coutner of TX */
#define L3PE_CNTR_TX_ENTRY_MAX		128
#define L3PE_CNTR_TX_DATA_REG_NUM	7

/* L3FE_PE_MIB_CFG.counter_wrap_around */
#define L3PE_MODE_DROP_SRC_PKT		BIT(0)
#define L3PE_MODE_DROP_SRC_BYTE		BIT(1)
#define L3PE_MODE_RX_BYTE		BIT(2)
#define L3PE_MODE_RX_UC_PKT		BIT(3)
#define L3PE_MODE_RX_NUC_PKT		BIT(4)
#define L3PE_MODE_RX_DROP_BYTE		BIT(5)
#define L3PE_MODE_RX_DROP_PKT		BIT(6)
#define L3PE_MODE_RX_ERR_PKT		BIT(7)
#define L3PE_MODE_TX_BYTE		BIT(8)
#define L3PE_MODE_TX_UC_PKT		BIT(9)
#define L3PE_MODE_TX_NUC_PKT		BIT(10)
#define L3PE_MODE_TX_DROP_BYTE		BIT(11)
#define L3PE_MODE_TX_DROP_PKT		BIT(12)
#define L3PE_MODE_MASK			(BIT_MASK(13) - 1)

/* counter mode for each bit in L3FE_PE_MIB_CFG.counter_wrap_around */
typedef enum {
	L3PE_CNTR_MODE_STOP = 0,	/* stop the counter when it overflows */
	L3PE_CNTR_MODE_WRAP = 1,	/* wrap around the counter when it overflows */
} l3pe_cntr_mode_e;

/* L3FE_PE_MIB_CFG.counter_clear */
#define L3PE_CLEAR_DROP_SRC_PKT		BIT(0)
#define L3PE_CLEAR_DROP_SRC_BYTE	BIT(1)
#define L3PE_CLEAR_RX			BIT(2)
#define L3PE_CLEAR_TX			BIT(3)
#define L3PE_CLEAR_MASK			(BIT_MASK(4) - 1)

typedef struct {
	ca_uint64_t	drop_src_pkt	: 64;
} __attribute__((packed)) l3pe_cntr_drop_src_pkt_t;

typedef struct {
	ca_uint64_t	drop_src_byte	: 64;
} __attribute__((packed)) l3pe_cntr_drop_src_byte_t;

typedef struct {
	ca_uint64_t	byte		: 64;	/* Rx byte */
	ca_uint64_t	uc_pkt		: 32;	/* Unicast pkt count */
	ca_uint64_t	nuc_pkt		: 32;	/* None-Unicast pkt count */
	ca_uint64_t	drop_byte	: 64;	/* Droped byte */
	ca_uint64_t	drop_pkt	: 32;	/* Dropped pkt count */
	ca_uint64_t	error_pkt	: 32;	/* Error pkt count */
} __attribute__((packed)) l3pe_cntr_rx_t;

typedef struct {
	ca_uint64_t	byte		: 64;	/* Tx byte */
	ca_uint64_t	uc_pkt		: 32;	/* Unicast pkt count */
	ca_uint64_t	nuc_pkt		: 32;	/* None-Unicast pkt count */
	ca_uint64_t	drop_byte	: 64;	/* Dropped byte */
	ca_uint64_t	drop_pkt	: 32;	/* Dropped pkt count */
} __attribute__((packed)) l3pe_cntr_tx_t;

int aal_l3pe_cntr_drop_src_pkt_set(ca_device_id_t device_id, unsigned int idx, ca_uint64 count);
int aal_l3pe_cntr_drop_src_pkt_get(ca_device_id_t device_id, unsigned int idx, ca_uint64 *count);

int aal_l3pe_cntr_drop_src_byte_set(ca_device_id_t device_id, unsigned int idx, ca_uint64 count);
int aal_l3pe_cntr_drop_src_byte_get(ca_device_id_t device_id, unsigned int idx, ca_uint64 *count);

int aal_l3pe_cntr_rx_set(ca_device_id_t device_id, unsigned int idx, l3pe_cntr_rx_t *data);
int aal_l3pe_cntr_rx_get(ca_device_id_t device_id, unsigned int idx, l3pe_cntr_rx_t *data);

int aal_l3pe_cntr_tx_set(ca_device_id_t device_id, unsigned int idx, l3pe_cntr_tx_t *data);
int aal_l3pe_cntr_tx_get(ca_device_id_t device_id, unsigned int idx, l3pe_cntr_tx_t *data);

int aal_l3pe_cntr_drop_src_pkt_clear(ca_device_id_t device_id);
int aal_l3pe_cntr_drop_src_byte_clear(ca_device_id_t device_id);
int aal_l3pe_cntr_rx_clear(ca_device_id_t device_id);
int aal_l3pe_cntr_tx_clear(ca_device_id_t device_id);

int aal_l3pe_cntr_cfg_set(ca_device_id_t device_id, ca_uint32_t cntr_mode);
int aal_l3pe_cntr_cfg_get(ca_device_id_t device_id, ca_uint32_t *cntr_mode);

/***************************************************************************
 * Initialization
 ***************************************************************************/

int aal_l3pe_init(void);

int aal_l3pe_pe_gemid_map_set(bool mode);
int aal_l3pe_pe_ldpid_base_set(ca_uint32_t ldpid_base);
int aal_l3pe_pe_mtu_failed_ldpid_set(ca_uint32_t ldpid);
int aal_l3pe_pe_mtu_failed_ldpid_get(ca_uint32_t *ldpid);
int aal_l3pe_pe_mtu_failed_cos_set(ca_uint32_t cos);
int aal_l3pe_pe_mtu_failed_cos_get(ca_uint32_t *cos);
int aal_l3pe_pe_pad_ctrl_set(ca_uint32_t pad_ctrl);
int aal_l3pe_pe_pad_ctrl_get(ca_uint32_t *pad_ctrl);

#endif /* __AAL_L3_PE_H__ */
