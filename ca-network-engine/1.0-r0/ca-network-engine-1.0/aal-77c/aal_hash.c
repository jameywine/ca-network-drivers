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
 * aal_hash.c: Hardware Abstraction Layer for Hash Engine to access hardware regsiters
 *
 */
#include <generated/ca_ne_autoconf.h>
#include <linux/crc32.h>
#include <linux/crc16.h>
#include <linux/sched.h>
#include <soc/cortina/cortina-soc.h>
#include "scfg.h"
#include "asm/io.h"
#include "aal_common.h"
#include "aal_table.h"
#include "aal_l3qm.h"
#include "aal_hash.h"
#include "ca_mut.h"
#include "ca_aal_proc.h"
#include "osal_misc.h"

#define DBG(x) {if (ca_aal_debug & AAL_DBG_HASH) x;}
#define TABLE_TRY_TIMEOUT	1000

#include "aal_l3fe.h"

static unsigned int g_aging_time;		/* time unit is second */
static unsigned int g_aging_granularity;	/* Should be same as the value in HW reg */
static unsigned int g_max_aging_time;		/* max aging time in second */
static unsigned int g_hw_ht_size = 0;					/* hash table size (i.e.L3FE_FE_L3E_HS_HASH_INI.ht_size)*/
static unsigned int g_ht_size = HASH_HT_SIZE_NUM_64K;		/* hash table size (i.e. 512/1k/2k/4k/8k/16k/32k/64k)*/
static unsigned int g_hb_size = HASH_HB_SIZE_CONF_32;		/* hash bucket size (i.e. L3FE_FE_L3E_HS_HASH_INI.hb_size)*/
static unsigned int g_ct_size = HASH_CT_SIZE_NUM_2K;		/* cache hash table size (i.e. 0/256/512/1k/2k)*/ //note. gen1 and gen2 record L3FE_FE_L3E_HS_CACHE_INI.ct_size
static unsigned int g_ha_width = HASH_HA_WIDTH_CONF_1024;	/* hash action width (i.e. L3FE_FE_L3E_HS_HASH_INI.ha_width)*/
static unsigned int g_ca_width = HASH_HA_WIDTH_CONF_1024;	/* cache action width (i.e. L3FE_FE_L3E_HS_CACHE_INI_t.ca_width)*/// should be same as g_ha_width
static unsigned int g_da_width = HASH_HA_WIDTH_CONF_1024;	/* default action width (i.e. L3FE_FE_L3E_HS_DEFAULT_INI.da_width)*/
static unsigned int g_oa_width = HASH_HA_WIDTH_CONF_1024;	/* overflow action width (i.e. L3FE_FE_L3E_HS_OVERFLOW_INI.oa_width)*/
static unsigned int g_ct_fib_mode = HASH_CACHE_FIB_MODE_SHARED_SRAM;	/*cache action mode*/


/* HW provide 64, 128, 192, 256, 384, 512, 768, 1024 bits space for hash action */
static const size_t ha_width_array[8] = /* bytes */
	{HASH_HA_WIDTH_BYTES_64 /* 64/8 */, HASH_HA_WIDTH_BYTES_128 /* 128/8 */, HASH_HA_WIDTH_BYTES_192 /* 192/8 */, HASH_HA_WIDTH_BYTES_256 /* 256/8 */,
	HASH_HA_WIDTH_BYTES_384 /* 384/8 */, HASH_HA_WIDTH_BYTES_512 /* 512/8 */, HASH_HA_WIDTH_BYTES_768 /* 768/8 */, HASH_HA_WIDTH_BYTES_1024 /* 1024/8 */};

static const size_t hb_width_array[4] = /* entries */
	{4, 8, 16, 32};

static aal_table_t hash_tbl_table;
static aal_table_t cache_hash_table;
static aal_table_t cache_hash_action_table;
static aal_table_t overflow_tbl_table;
static aal_table_t overflow_action_table;
static aal_table_t hash_action_table;
static aal_table_t hash_age_table;
static aal_table_t mask_tbl_table;
static aal_table_t default_action_table;
static aal_table_t npt6_prefix_addr_table;
static aal_table_t l3fe_aqm_flow_stat_tbl;


static aal_l3qm_l3fe_main_hash_info_t l3fe_main_hash_info;

static unsigned long hash_overflow_hash_fib_virtual_addr;
static uint32_t hash_overflow_hash_fib_phy_addr;
static uint16_t hash_overflow_hash_fib_length;
static uint16_t hash_overflow_hash_fib_count;

static unsigned long hash_default_hash_fib_virtual_addr;
static uint32_t hash_default_hash_fib_phy_addr;
static uint16_t hash_default_hash_fib_length;
static uint16_t hash_default_hash_fib_count;

static unsigned long hash_cache_fib_virtual_addr;
static uint32_t hash_cache_fib_phy_addr;
static uint16_t hash_cache_fib_length;
static uint16_t hash_cache_fib_count;

static unsigned long hash_table_virtual_addr;
static uint32_t hash_table_phy_addr;
static uint16_t hash_table_entry_length;
static uint32_t hash_table_entry_count;

static unsigned long hash_action_table_virtual_addr;
static uint32_t hash_action_table_phy_addr;
static uint16_t hash_action_table_entry_length;
static uint32_t hash_action_table_entry_count;
//static uint32_t hash_key_select = 0;

uint32_t hash_key_select[HASH_PROFILE_MAX] = {0};
uint32_t hash_tuple_sp_cfg[HASH_PROFILE_MAX] = {0};
uint32_t hash_tuple_dp_cfg[HASH_PROFILE_MAX] = {0};
uint32_t hash_tuple_sip_cfg[HASH_PROFILE_MAX] = {0};
uint32_t hash_tuple_dip_cfg[HASH_PROFILE_MAX] = {0};

static ca_boolean_t cache_hash_enabled = FALSE; /* Stage 3 Allocation Enable */
static ca_boolean_t cache_hash_replacement_enabled = FALSE;
static ca_boolean_t cache_hash_stage3_loc = FALSE;
static ca_boolean_t cache_hash_stage2_allocation_enabled = FALSE; /* Stage 2 Allocation Enable */
static uint8_t cache_hash_stage2_allocation_pri = 0; /* s2_ra_pri[1:0] Stage 2 Allocation Priority Bits*/
static ca_boolean_t cache_hash_age0_hit_enabled = FALSE; /* If cache age0 can hit*/

static uint16_t cache_hash_age_ut_t0 = 0xffff;
static uint16_t cache_hash_age_ut_t1 = 0xffff;
static uint16_t cache_hash_age_ut_t2 = 0xffff;
static uint16_t cache_hash_age_ut_t3 = 0xffff;

static uint8_t axi_read_outtrans_num = 0xf;
static uint8_t axi_write_outtrans_num = 0xf;

static uint32_t ip_ecn_support = 0;
static uint8_t flow_support = 0;
static uint8_t hash_flow_naptv6_support_mode = 0;
static uint8_t hash_flow_cache_fib_internal_sram_mode = 0;
static uint8_t hash_flow_default_fib_internal_reg_mode = 0;

extern ca_uint8_t l3qm_ldpid_to_pon_port_map_offset;

static int __mask_tbl_entry_add(void *entry, unsigned int *rslt_idx);
static int __mask_tbl_entry_get(void *entry, unsigned int *rslt_idx);
static int __mask_tbl_entry_get_by_idx(unsigned int idx, void *entry);
static int __mask_tbl_entry_del(unsigned int idx);
static int __default_action_entry_add(void *entry, unsigned int *rslt_idx);
static int __default_action_entry_get(void *entry, unsigned int *rslt_idx);
static int __hash_tbl_entry_get_by_idx(unsigned int idx, void *entry);
static int __npt6_prefix_addr_entry_add(void *entry, unsigned int *rslt_idx);
static int __npt6_prefix_addr_entry_get(void *entry, unsigned int *rslt_idx);
static int __npt6_prefix_addr_entry_del(unsigned int idx);
static int __npt6_prefix_addr_entry_get_by_idx(unsigned int idx, void *entry);
unsigned int _hash_bucket_size_get(void);

int aal_hash_cache_init(unsigned int ct_size);

/* crc16_mask[HB_SIZE][HT_SIZE]
 *   Mask with hash's crc16 for the bucket index.
 *   HB_SIZE: 0~3 for bucket size 4, 8, 16, 32.
 *   HT_SIZE: 0~7 for hash table size 512, 1k, 2k, 4k, 8k, 16k, 32k, 64k.
 *   See the MAS file, figure 19: Configuration of Main Hash Table Sizes, for detail.
 */
static u16 crc16_mask[4][8] = {
	{ 0xfe00, 0xff00, 0xff80, 0xffc0, 0xffe0, 0xfff0, 0xfff8, 0xfffc },
	{ 0xfc00, 0xfe00, 0xff00, 0xff80, 0xffc0, 0xffe0, 0xfff0, 0xfff8 },
	{ 0xf800, 0xfc00, 0xfe00, 0xff00, 0xff80, 0xffc0, 0xffe0, 0xfff0 },
	{ 0xf000, 0xf800, 0xfc00, 0xfe00, 0xff00, 0xff80, 0xffc0, 0xffe0 }};


/***************************************************************************
 * internal functions
 ***************************************************************************/
static void dump_HS_ACTGRP_DEFAULT(hash_action_default_t *act)
{
	printk(KERN_INFO "<Group 16, Policer>\n");
	printk(KERN_INFO " pol_vld: %d, qos_premark: %d, pol_all_bypass: %d, pol_en: %d\n",
		act->pol_vld, act->qos_premark, act->pol_all_bypass, act->pol_en);
	printk(KERN_INFO " pol_base: %d, pol_sel: %d, pol_table_sel: %d, pol_grp_en: %d, pol_grp_id: %d\n",
		act->pol_base, act->pol_sel, act->pol_table_sel, act->pol_grp_en, act->pol_grp_id);

	printk(KERN_INFO "<Group 18, Dest Port ID>\n");
	printk(KERN_INFO " mrr_vld: %d, mrr_en: %d, no_drop_vld: %d, no_drop: %d\n",
		act->mrr_vld, act->mrr_en, act->no_drop_vld, act->no_drop);
	printk(KERN_INFO " dpid_vld: %d, dpid_pri: %d, permit: %d, deepq: %d, mcgid/ldpid(10): 0x%03x, mc: %d\n",
		act->dpid_vld, act->dpid_pri, act->permit, act->deepq, act->mcgid, act->mc);

	printk(KERN_INFO "<Group 19, Control>\n");
	printk(KERN_INFO " chk_msk_ptr(6): 0x%02x, cache_ctrl(2): %d\n", act->chk_msk_ptr, act->cache_ctrl);
	printk(KERN_INFO " pop_l3_vld: %d, pop_l3_chk_ecn_en: %d, pop_l3_en: %d\n", act->pop_l3_vld, act->pop_l3_chk_ecn_en, act->pop_l3_en);
	printk(KERN_INFO " keep_ts_vld: %d, keep_ts_en: %d\n", act->keep_ts_vld, act->keep_ts_en);
	printk(KERN_INFO " keep_orig_pkt_vld: %d, keep_orig_pkt: %d\n", act->keep_orig_pkt_vld, act->keep_orig_pkt);
	printk(KERN_INFO " t2_ctrl_vld: %d, t2_ctrl: 0x%x\n", act->t2_ctrl_vld, act->t2_ctrl);
	printk(KERN_INFO " stage2_ctrl_vld: %d, stage2_ctrl: %d\n", act->stage2_ctrl_vld, act->stage2_ctrl);
	printk(KERN_INFO " igr_l3_if_idx_vld: %d, igr_l3_if_idx: %d\n", act->igr_l3_if_idx_vld, act->igr_l3_if_idx);
	printk(KERN_INFO " egr_l3_if_idx_vld: %d, egr_l3_if_idx: %d\n", act->igr_l3_if_idx_vld, act->igr_l3_if_idx);
}

static void dump_HS_ACTGRP_FLOW_NORMAL_MODE(hash_action_flow_normal_mode_t *act)
{
	printk(KERN_INFO "<Group 18, Dest Port ID>\n");
	printk(KERN_INFO " mrr_vld: %d, mrr_en: %d, no_drop_vld: %d, no_drop: %d\n",
		act->mrr_vld, act->mrr_en, act->no_drop_vld, act->no_drop);
	printk(KERN_INFO " dpid_vld: %d, dpid_pri: %d, permit: %d, deepq: %d, mcgid/ldpid(10): 0x%03x, mc: %d\n",
		act->dpid_vld, act->dpid_pri, act->permit, act->deepq, act->mcgid, act->mc);

	printk(KERN_INFO "<Group 20, Indexed>\n");
	printk(KERN_INFO " mdata_byte_vld(1): %d, mdata_byte(8): 0x%02x\n", act->mdata_byte_vld, act->mdata_byte);
	printk(KERN_INFO " l3_if_vld1(1): %d, igr_l3_if_idx1(6): %d, egr_l3_if_idx1(6): %d, l3_if_counter_en(1): %d, smac_trans(1): %d\n", act->l3_if_vld1, act->igr_l3_if_idx1, act->egr_l3_if_idx1, act->l3_if_counter_en, act->smac_trans);
	printk(KERN_INFO " ip_ttl_dec1(1): %d, ip_ttl_zero_discard_en1(1): %d\n", act->ip_ttl_dec1, act->ip_ttl_zero_discard_en1);
	printk(KERN_INFO " ip_addr_vld(1): %d, ip_type(1): %d, ip_addr_napt6(1): %d\n", act->ip_addr_vld, act->ip_type, act->ip_addr_napt6);
	printk(KERN_INFO " ip_addr(32): 0x%08x, l4_port(16): 0x%04x\n", act->ip_addr, act->l4_port);
	printk(KERN_INFO " mac_da_idx_vld(1): %d, mac_da_idx(13): %d\n", act->mac_da_idx_vld, act->mac_da_idx);
	printk(KERN_INFO " chk_msk_ptr1(6): %d, cache_ctrl1(2): %d\n", act->chk_msk_ptr1, act->cache_ctrl1);
	printk(KERN_INFO " pop_l3_vld1(1): %d, pop_l3_chk_ecn_en1(1): %d, pop_l3_en1(1): %d\n", act->pop_l3_vld1, act->pop_l3_chk_ecn_en1, act->pop_l3_en1);
	printk(KERN_INFO " t2_ctrl_vld1(1): %d, t2_ctrl1(4): %d, ldpid_offset_msb(1): %d\n", act->t2_ctrl_vld1, act->t2_ctrl1, act->ldpid_offset_msb);
	printk(KERN_INFO " ip_dscp_update_en1(1): %d, ip_dscp1(6): %d, cos_update_en(1): %d, cos1(3): %d\n", act->ip_dscp_update_en1, act->ip_dscp1, act->cos_update_en, act->cos1);
	printk(KERN_INFO " inner_802_1p_update_en(1): %d, inner_802_1p1(3): %d, top_802_1p_update_en(1): %d, top_802_1p1(3): %d\n", act->inner_802_1p_update_en, act->inner_802_1p1, act->top_802_1p_update_en, act->top_802_1p1);
	printk(KERN_INFO " pol_vld1(1): %d, pol_en1(1): %d, pol_id1(8): %d\n", act->pol_vld1, act->pol_en1, act->pol_id1);
	printk(KERN_INFO " pol2_id_enable1(1): %d, pol2_id1(6): %d, pol3_id_enable1(1): %d, pol3_id1(6): %d\n", act->pol2_id_enable1, act->pol2_id1, act->pol3_id_enable1, act->pol3_id1);
	printk(KERN_INFO " vlan_vld1(1): %d, vlan_cnt1(2): %d\n", act->vlan_vld1, act->vlan_cnt1);
	printk(KERN_INFO " inner_tpid_enc1(3): %d, inner_vid1(12): 0x%03x, inner_dei1(1): %d\n", act->inner_tpid_enc1, act->inner_vid1, act->inner_dei1);
	printk(KERN_INFO " top_tpid_enc1(3): %d, top_vid1(12): 0x%03x, top_dei1(1): %d\n", act->top_tpid_enc1, act->top_vid1, act->top_dei1);
	printk(KERN_INFO " pppoe_vld1(1): %d, pppoe_set1(1): %d\n", act->pppoe_vld1, act->pppoe_set1);
	printk(KERN_INFO " ip_mtu_enc_vld1(1): %d, ip_mtu_enc1(2): %d\n", act->ip_mtu_enc_vld1, act->ip_mtu_enc1);
	printk(KERN_INFO " modify_vlan_only_vld(1): %d, modify_vlan_only(1): %d\n", act->modify_vlan_only_vld, act->modify_vlan_only);
	printk(KERN_INFO " six_rd_dip_remap_or_fmr_idx_vld(1): %d, six_rd_dip_remap_or_fmr_idx(2): %d\n", act->six_rd_dip_remap_or_fmr_idx_vld, act->six_rd_dip_remap_or_fmr_idx);
	printk(KERN_INFO " vxlan_sport_update_en(1): %d, vxlan_sport_msb15(6): 0x%2X (vxlan_sport: 0x%04X)\n", act->vxlan_sport_update_en, act->vxlan_sport_msb15, (act->vxlan_sport_msb15<<10)|(act->six_rd_dip_remap_or_fmr_idx<<8)|(act->mdata_byte));

	{
		uint32_t gemMapMode = 0, tcont_id = 0, vxlan_sport = 0;
		printk(KERN_INFO "\033[1;37;41m[SW DEBUG INFO]\033[0m");
		gemMapMode = (act->t2_ctrl_vld1<<3) | (act->pop_l3_en1<<2) | (act->pop_l3_chk_ecn_en1<<1) | (act->pop_l3_vld1<<0);
		if(gemMapMode == 1)
		{
			// tcont id. hdra.ldpid[5:0] <= CSR_ldpid_base[5:0] + {ldpid_offset_msb, hdri.t2_ctrl[3:0]};
			tcont_id = ((act->ldpid_offset_msb<<4) | (act->t2_ctrl1<<0)) + l3qm_ldpid_to_pon_port_map_offset;;
			printk(KERN_INFO " gemMapMode: %d, ldpid(tcont_id): 0x%X, flowid(gemid): %d\n", gemMapMode, tcont_id, act->mcgid);
		}
		else
			printk(KERN_INFO " gemMapMode: %d\n", gemMapMode);
	}
}

static void dump_HS_ACTGRP_FLOW_NAPTV6_MODE(hash_action_flow_naptv6_mode_t *act)
{
	printk(KERN_INFO "<Group 18, Dest Port ID>\n");
	printk(KERN_INFO " mrr_vld: %d, mrr_en: %d, no_drop_vld: %d, no_drop: %d\n",
		act->mrr_vld, act->mrr_en, act->no_drop_vld, act->no_drop);
	printk(KERN_INFO " dpid_vld: %d, dpid_pri: %d, permit: %d, deepq: %d, mcgid/ldpid(10): 0x%03x, mc: %d\n",
		act->dpid_vld, act->dpid_pri, act->permit, act->deepq, act->mcgid, act->mc);

	printk(KERN_INFO "<Group 20, Indexed>\n");
	printk(KERN_INFO " mdata_byte_vld(1): %d, mdata_byte(8): 0x%02x\n", act->mdata_byte_vld, act->mdata_byte);
	printk(KERN_INFO " l3_if_vld1(1): %d, igr_l3_if_idx1(6): %d, egr_l3_if_idx1(6): %d, l3_if_counter_en(1): %d, smac_trans(1): %d\n", act->l3_if_vld1, act->igr_l3_if_idx1, act->egr_l3_if_idx1, act->l3_if_counter_en, act->smac_trans);
	printk(KERN_INFO " ip_ttl_dec1(1): %d, ip_ttl_zero_discard_en1(1): %d\n", act->ip_ttl_dec1, act->ip_ttl_zero_discard_en1);
	printk(KERN_INFO " ip_addr_vld(1): %d, ip_type(1): %d, ip_addr_napt6(1): %d\n", act->ip_addr_vld, act->ip_type, act->ip_addr_napt6);
	printk(KERN_INFO " ip_addr(32): 0x%08x, l4_port(16): 0x%04x\n", act->ip_addr, act->l4_port);
	printk(KERN_INFO " mac_da_idx_vld(1): %d, mac_da_idx(13): %d\n", act->mac_da_idx_vld, act->mac_da_idx);
	printk(KERN_INFO " chk_msk_ptr1(6): %d, cache_ctrl1(2): %d\n", act->chk_msk_ptr1, act->cache_ctrl1);
	printk(KERN_INFO " pop_l3_vld1(1): %d, pop_l3_chk_ecn_en1(1): %d, pop_l3_en1(1): %d\n", act->pop_l3_vld1, act->pop_l3_chk_ecn_en1, act->pop_l3_en1);
	printk(KERN_INFO " t2_ctrl_vld1(1): %d, t2_ctrl1(4): %d, ldpid_offset_msb(1): %d\n", act->t2_ctrl_vld1, act->t2_ctrl1, act->ldpid_offset_msb);
	printk(KERN_INFO " ip_dscp_update_en1(1): %d, ip_dscp1(6): %d, cos_update_en(1): %d, cos1(3): %d\n", act->ip_dscp_update_en1, act->ip_dscp1, act->cos_update_en, act->cos1);
	printk(KERN_INFO " inner_802_1p_update_en(1): %d, inner_802_1p1(3): %d, top_802_1p_update_en(1): %d, top_802_1p1(3): %d\n", act->inner_802_1p_update_en, act->inner_802_1p1, act->top_802_1p_update_en, act->top_802_1p1);
	printk(KERN_INFO " pol_vld1(1): %d, pol_en1(1): %d, pol_id1(8): %d\n", act->pol_vld1, act->pol_en1, act->pol_id1);
	printk(KERN_INFO " pol2_id_enable1(1): %d, pol2_id1(6): %d, pol3_id_enable1(1): %d, pol3_id1(6): %d\n", act->pol2_id_enable1, act->pol2_id1, act->pol3_id_enable1, act->pol3_id1);
	printk(KERN_INFO " vlan_vld1(1): %d, vlan_cnt1(2): %d\n", act->vlan_vld1, act->vlan_cnt1);
	printk(KERN_INFO " inner_tpid_enc1(3): %d, inner_vid1(12): 0x%03x, inner_dei1(1): %d\n", act->inner_tpid_enc1, act->inner_vid1, act->inner_dei1);
	printk(KERN_INFO " top_tpid_enc1(3): %d, top_vid1(12): 0x%03x, top_dei1(1): %d\n", act->top_tpid_enc1, act->top_vid1, act->top_dei1);
	printk(KERN_INFO " pppoe_vld1(1): %d, pppoe_set1(1): %d\n", act->pppoe_vld1, act->pppoe_set1);
	printk(KERN_INFO " ip_mtu_enc_vld1(1): %d, ip_mtu_enc1(2): %d\n", act->ip_mtu_enc_vld1, act->ip_mtu_enc1);
	printk(KERN_INFO " modify_vlan_only_vld(1): %d, modify_vlan_only(1): %d\n", act->modify_vlan_only_vld, act->modify_vlan_only);
	printk(KERN_INFO " six_rd_dip_remap_or_fmr_idx_vld(1): %d, six_rd_dip_remap_or_fmr_idx(2): %d\n", act->six_rd_dip_remap_or_fmr_idx_vld, act->six_rd_dip_remap_or_fmr_idx);
	printk(KERN_INFO " vxlan_sport_update_en(1): %d, vxlan_sport_msb15(6): 0x%2X (vxlan_sport: 0x%04X)\n", act->vxlan_sport_update_en, act->vxlan_sport_msb15, (act->vxlan_sport_msb15<<10)|(act->six_rd_dip_remap_or_fmr_idx<<8)|(act->mdata_byte));

	printk(KERN_INFO "<Group 24, IP addr h 96>\n");
	printk(KERN_INFO " ip_addr_h_96_vld(1): %d, ip_addr_h_96_3(32): 0x%08x, ip_addr_h_96_2(32): 0x%08x, ip_addr_h_96_1(32): 0x%08x\n", act->ip_addr_h_96_vld, act->ip_addr_h_96_3, act->ip_addr_h_96_2, act->ip_addr_h_96_1);

	{
		uint32_t gemMapMode = 0, tcont_id = 0, vxlan_sport = 0;
		printk(KERN_INFO "\033[1;37;41m[SW DEBUG INFO]\033[0m");
		gemMapMode = (act->t2_ctrl_vld1<<3) | (act->pop_l3_en1<<2) | (act->pop_l3_chk_ecn_en1<<1) | (act->pop_l3_vld1<<0);
		if(gemMapMode == 1)
		{
			// tcont id. hdra.ldpid[5:0] <= CSR_ldpid_base[5:0] + {ldpid_offset_msb, hdri.t2_ctrl[3:0]};
			tcont_id = ((act->ldpid_offset_msb<<4) | (act->t2_ctrl1<<0)) + l3qm_ldpid_to_pon_port_map_offset;;
			printk(KERN_INFO " gemMapMode: %d, ldpid(tcont_id): 0x%X, flowid(gemid): %d\n", gemMapMode, tcont_id, act->mcgid);
		}
		else
			printk(KERN_INFO " gemMapMode: %d\n", gemMapMode);
	}
}


int hash_action_dump(unsigned int act_grp_mask, hash_hash_action_entry_t *act_entry)
{
	if (act_entry == NULL) return AAL_E_NULLPTR;

	switch (act_grp_mask) {
		case ACTGRP_L3_DEFAULT:
			dump_HS_ACTGRP_DEFAULT((hash_action_default_t *) act_entry);
			break;

		case ACTGRP_HASH_TYPE0_FLOW_NORNAL_MODE:
			dump_HS_ACTGRP_FLOW_NORMAL_MODE((hash_action_flow_normal_mode_t *)act_entry);
			break;

		case ACTGRP_HASH_TYPE0_FLOW_NAPTV6_MODE:
			dump_HS_ACTGRP_FLOW_NAPTV6_MODE((hash_action_flow_naptv6_mode_t *)act_entry);
			break;
			
		default:
			printk(KERN_INFO "Unknown action group mask 0x%08x\n", (unsigned int) act_grp_mask);
			break;
	}
	return AAL_E_OK;
}

static int hash_action_group_check(aal_hash_action_t *hash_act, uint32_t act_grp)
{
	uint32_t mask=0;

	if (hash_act == NULL)
		return AAL_E_NULLPTR;

	if(hash_act->ip_addr_h_96_vld)
		mask |= ACTION_GROUP_24;

	if(hash_act->pol23_vld)
		mask |= ACTION_GROUP_22;

	if(hash_act->modify_vlan_only_vld || hash_act->six_rd_dip_remap_or_fmr_idx_vld ||
		hash_act->vxlan_sport_update_en ||
		hash_act->ip_mtu_enc_vld1 || hash_act->pppoe_set1 || hash_act->vlan_vld1 || hash_act->pol_vld1 ||
		hash_act->cos_update_en || hash_act->top_802_1p_update_en || hash_act->inner_802_1p_update_en || hash_act->ip_dscp_update_en1 ||
		hash_act->ip_addr_vld || hash_act->mac_da_idx_vld || hash_act->l3_if_vld1 || hash_act->mdata_byte_vld || hash_act->smac_trans)
		mask |= ACTION_GROUP_20;
	if (hash_act->t2_ctrl_vld || hash_act->igr_l3_if_idx || hash_act->egr_l3_if_idx ||
		hash_act->stage2_ctrl_vld || hash_act->keep_orig_pkt_vld ||
		hash_act->keep_ts_vld || hash_act->pop_l3_vld)
		mask |= ACTION_GROUP_19;

	if (hash_act->dpid_vld || hash_act->no_drop_vld || hash_act->mrr_vld)
		mask |= ACTION_GROUP_18;

	if (hash_act->cos_sel || hash_act->top_802_1p_sel || hash_act->inner_802_1p_sel || hash_act->ip_dscp_update_en ||
		hash_act->ip_dscp_markdown_vld || hash_act->ip_tos_vld || hash_act->ip_ecn_vld)
		mask |= ACTION_GROUP_17;

	if (hash_act->pol_vld)
		mask |= ACTION_GROUP_16;

	if (hash_act->mdata_w_vld_3)
		mask |= ACTION_GROUP_15;

	if (hash_act->mdata_w_vld_2)
		mask |= ACTION_GROUP_14;

	if (hash_act->mdata_w_vld_1)
		mask |= ACTION_GROUP_13;

	if (hash_act->mdata_w_vld_0)
		mask |= ACTION_GROUP_12;

	if (hash_act->mac_da_vld)
		mask |= ACTION_GROUP_11;

	if (hash_act->mac_sa_vld)
		mask |= ACTION_GROUP_10;

	if (hash_act->vlan_vld)
		mask |= ACTION_GROUP_09;

	if (hash_act->l3_egress_if_vld || hash_act->l2_format_vld || hash_act->ip_mtu_enc_vld || hash_act->ip_ttl_vld)
		mask |= ACTION_GROUP_08;

	if (hash_act->pppoe_set)
		mask |= ACTION_GROUP_07;

	if (hash_act->ip_sa_h_vld)
		mask |= ACTION_GROUP_06;

	if (hash_act->ip_sa_l_vld)
		mask |= ACTION_GROUP_05;

	if (hash_act->ip_da_h_vld)
		mask |= ACTION_GROUP_04;

	if (hash_act->ip_da_l_vld)
		mask |= ACTION_GROUP_03;

	if (hash_act->l4_sp_vld)
		mask |= ACTION_GROUP_02;

	if (hash_act->l4_dp_vld)
		mask |= ACTION_GROUP_01;


	/* check action group */
	if (mask == (mask & act_grp))
		return AAL_E_OK;
	else
	{
		DBG(printk("%s:%d hash action do not match hash group, action group from hash action: 0x%08x, supposed action group: 0x%08x\n", __func__, __LINE__, mask, act_grp));
		return CA_E_NOT_SUPPORT;
	}
}


static void convert_act_flow_nomal_mode(aal_hash_action_t *act1, hash_action_flow_normal_mode_t *act2)
{
	/* group 18 */
	act2->mrr_vld = act1->mrr_vld;
	act2->mrr_en = act1->mrr_en;
	act2->no_drop_vld = act1->no_drop_vld;
	act2->no_drop = act1->no_drop;
	act2->dpid_vld = act1->dpid_vld;
	act2->dpid_pri = act1->dpid_pri;
	act2->permit = act1->permit;
	act2->deepq = act1->deepq;
	act2->mcgid = act1->mcgid;
	act2->mc = act1->mc;

	/* group 20 */
	act2->mdata_byte_vld = act1->mdata_byte_vld;
	act2->mdata_byte = act1->mdata_byte;
	act2->l3_if_vld1 = act1->l3_if_vld1;
	act2->smac_trans = act1->smac_trans;
	act2->igr_l3_if_idx1 = act1->igr_l3_if_idx1;
	act2->egr_l3_if_idx1 = act1->egr_l3_if_idx1;
	act2->l3_if_counter_en = act1->l3_if_counter_en;
	act2->ip_ttl_dec1 = act1->ip_ttl_dec1;
	act2->ip_ttl_zero_discard_en1 = act1->ip_ttl_zero_discard_en1;
	act2->ip_addr_vld = act1->ip_addr_vld;
	act2->ip_type = act1->ip_type;
	act2->ip_addr = act1->ip_addr;
	act2->ip_addr_napt6 = act1->ip_addr_napt6;
	act2->mac_da_idx_vld = act1->mac_da_idx_vld;
	act2->mac_da_idx = act1->mac_da_idx;
	act2->chk_msk_ptr1 = act1->chk_msk_ptr1;
	act2->cache_ctrl1 = act1->cache_ctrl1;
	act2->pop_l3_vld1 = act1->pop_l3_vld1;
	act2->pop_l3_chk_ecn_en1 = act1->pop_l3_chk_ecn_en1;
	act2->pop_l3_en1 = act1->pop_l3_en1;
	act2->t2_ctrl_vld1 = act1->t2_ctrl_vld1;
	act2->t2_ctrl1 = act1->t2_ctrl1;
	act2->ldpid_offset_msb = act1->ldpid_offset_msb;
	act2->ip_dscp_update_en1 = act1->ip_dscp_update_en1;
	act2->ip_dscp1 = act1->ip_dscp1;
	act2->cos_update_en = act1->cos_update_en;
	act2->cos1 = act1->cos1;
	act2->inner_802_1p_update_en = act1->inner_802_1p_update_en;
	act2->inner_802_1p1 = act1->inner_802_1p1;
	act2->top_802_1p_update_en = act1->top_802_1p_update_en;
	act2->top_802_1p1 = act1->top_802_1p1;
	act2->inner_dei1 = act1->inner_dei1;
	act2->inner_vid1 = act1->inner_vid1;
	act2->inner_tpid_enc1 = act1->inner_tpid_enc1;
	act2->top_dei1 = act1->top_dei1;
	act2->top_vid1 = act1->top_vid1;
	act2->top_tpid_enc1 = act1->top_tpid_enc1;
	act2->vlan_cnt1 = act1->vlan_cnt1;
	act2->vlan_vld1 = act1->vlan_vld1;
	act2->pol_vld1 = act1->pol_vld1;
	act2->pol_en1 = act1->pol_en1;
	act2->pol_id1 = act1->pol_id1;
	act2->pol2_id_enable1 = act1->pol2_id_enable1;
	act2->pol2_id1 = act1->pol2_id1;
	act2->pol3_id_enable1 = act1->pol3_id_enable1;
	act2->pol3_id1 = act1->pol3_id1;
	act2->pppoe_vld1 = act1->pppoe_vld1;
	act2->pppoe_set1 = act1->pppoe_set1;
	act2->l4_port = act1->l4_port;
	act2->ip_mtu_enc_vld1 = act1->ip_mtu_enc_vld1;
	act2->ip_mtu_enc1 = act1->ip_mtu_enc1;
	act2->modify_vlan_only_vld = act1->modify_vlan_only_vld;
	act2->modify_vlan_only = act1->modify_vlan_only;
	act2->six_rd_dip_remap_or_fmr_idx_vld = act1->six_rd_dip_remap_or_fmr_idx_vld;
	act2->six_rd_dip_remap_or_fmr_idx = act1->six_rd_dip_remap_or_fmr_idx;
	act2->vxlan_sport_msb15 = act1->vxlan_sport_msb15;
	act2->vxlan_sport_update_en = act1->vxlan_sport_update_en;
}

static void convert_act_flow_naptv6_mode(aal_hash_action_t *act1, hash_action_flow_naptv6_mode_t *act2)
{
	/* group 18 */
	act2->mrr_vld = act1->mrr_vld;
	act2->mrr_en = act1->mrr_en;
	act2->no_drop_vld = act1->no_drop_vld;
	act2->no_drop = act1->no_drop;
	act2->dpid_vld = act1->dpid_vld;
	act2->dpid_pri = act1->dpid_pri;
	act2->permit = act1->permit;
	act2->deepq = act1->deepq;
	act2->mcgid = act1->mcgid;
	act2->mc = act1->mc;

	/* group 20 */
	act2->mdata_byte_vld = act1->mdata_byte_vld;
	act2->mdata_byte = act1->mdata_byte;
	act2->l3_if_vld1 = act1->l3_if_vld1;
	act2->smac_trans = act1->smac_trans;
	act2->igr_l3_if_idx1 = act1->igr_l3_if_idx1;
	act2->egr_l3_if_idx1 = act1->egr_l3_if_idx1;
	act2->l3_if_counter_en = act1->l3_if_counter_en;
	act2->ip_ttl_dec1 = act1->ip_ttl_dec1;
	act2->ip_ttl_zero_discard_en1 = act1->ip_ttl_zero_discard_en1;
	act2->ip_addr_vld = act1->ip_addr_vld;
	act2->ip_type = act1->ip_type;
	act2->ip_addr = act1->ip_addr;
	act2->ip_addr_napt6 = act1->ip_addr_napt6;
	act2->mac_da_idx_vld = act1->mac_da_idx_vld;
	act2->mac_da_idx = act1->mac_da_idx;
	act2->chk_msk_ptr1 = act1->chk_msk_ptr1;
	act2->cache_ctrl1 = act1->cache_ctrl1;
	act2->pop_l3_vld1 = act1->pop_l3_vld1;
	act2->pop_l3_chk_ecn_en1 = act1->pop_l3_chk_ecn_en1;
	act2->pop_l3_en1 = act1->pop_l3_en1;
	act2->t2_ctrl_vld1 = act1->t2_ctrl_vld1;
	act2->t2_ctrl1 = act1->t2_ctrl1;
	act2->ldpid_offset_msb = act1->ldpid_offset_msb;
	act2->ip_dscp_update_en1 = act1->ip_dscp_update_en1;
	act2->ip_dscp1 = act1->ip_dscp1;
	act2->cos_update_en = act1->cos_update_en;
	act2->cos1 = act1->cos1;
	act2->inner_802_1p_update_en = act1->inner_802_1p_update_en;
	act2->inner_802_1p1 = act1->inner_802_1p1;
	act2->top_802_1p_update_en = act1->top_802_1p_update_en;
	act2->top_802_1p1 = act1->top_802_1p1;
	act2->inner_dei1 = act1->inner_dei1;
	act2->inner_vid1 = act1->inner_vid1;
	act2->inner_tpid_enc1 = act1->inner_tpid_enc1;
	act2->top_dei1 = act1->top_dei1;
	act2->top_vid1 = act1->top_vid1;
	act2->top_tpid_enc1 = act1->top_tpid_enc1;
	act2->vlan_cnt1 = act1->vlan_cnt1;
	act2->vlan_vld1 = act1->vlan_vld1;
	act2->pol_vld1 = act1->pol_vld1;
	act2->pol_en1 = act1->pol_en1;
	act2->pol_id1 = act1->pol_id1;
	act2->pol2_id_enable1 = act1->pol2_id_enable1;
	act2->pol2_id1 = act1->pol2_id1;
	act2->pol3_id_enable1 = act1->pol3_id_enable1;
	act2->pol3_id1 = act1->pol3_id1;
	act2->pppoe_vld1 = act1->pppoe_vld1;
	act2->pppoe_set1 = act1->pppoe_set1;
	act2->l4_port = act1->l4_port;
	act2->ip_mtu_enc_vld1 = act1->ip_mtu_enc_vld1;
	act2->ip_mtu_enc1 = act1->ip_mtu_enc1;
	act2->modify_vlan_only_vld = act1->modify_vlan_only_vld;
	act2->modify_vlan_only = act1->modify_vlan_only;
	act2->six_rd_dip_remap_or_fmr_idx_vld = act1->six_rd_dip_remap_or_fmr_idx_vld;
	act2->six_rd_dip_remap_or_fmr_idx = act1->six_rd_dip_remap_or_fmr_idx;
	act2->vxlan_sport_msb15 = act1->vxlan_sport_msb15;
	act2->vxlan_sport_update_en = act1->vxlan_sport_update_en;

	/* group 24 */
	act2->ip_addr_h_96_vld = act1->ip_addr_h_96_vld;
	act2->ip_addr_h_96_1 = act1->ip_addr_h_96_1;
	act2->ip_addr_h_96_2 = act1->ip_addr_h_96_2;
	act2->ip_addr_h_96_3 = act1->ip_addr_h_96_3;

}


static int convert_to_hash_action_entry(uint32_t act_grp_mask, aal_hash_action_t *act, hash_hash_action_entry_t *hash_action_entry)
{
	if (act == NULL || hash_action_entry == NULL)
		return AAL_E_NULLPTR;

	if (act_grp_mask == ACTGRP_HASH_TYPE0_FLOW_NORNAL_MODE) {
		hash_action_flow_normal_mode_t *ptr = (hash_action_flow_normal_mode_t *)hash_action_entry;
		convert_act_flow_nomal_mode(act, ptr);
	}
	else if (act_grp_mask == ACTGRP_HASH_TYPE0_FLOW_NAPTV6_MODE) {
		hash_action_flow_naptv6_mode_t *ptr = (hash_action_flow_naptv6_mode_t *)hash_action_entry;
		convert_act_flow_naptv6_mode(act, ptr);
	}
	else 
	{
		return CA_E_NOT_SUPPORT;
	}
	return AAL_E_OK;
}

/* Set entry to HW from SW cached entry. */
static int _hash_hw_entry_set(aal_table_t *table, unsigned int idx)
{
	unsigned int *ptr;
	int i, j;
	unsigned int val = 0;

	if (table == NULL || table->entry == NULL) return AAL_E_TBLNOTEXIST;
	if (idx >= table->max_entry) return AAL_E_OUTRANGE;

	ptr = table->entry[idx].data;

	if (table->table_id == AAL_TABLE_HASH_MASK_TBL ||
		table->table_id == AAL_TABLE_HASH_OVERFLOW_TBL)
		;
	else
		return AAL_E_TBLNOTEXIST;

	for (i = 0; i < table->data_reg_num; i++)
		CA_NE_REG_WRITE(ptr[i], table->access_reg + ((table->data_reg_num - i) << 2));

	j = i; /* keep ptr index.*/

	val |= 1 << 30; /* op is write */
	val |= 1 << 31; /* status */
	val |= idx;
	CA_NE_REG_WRITE(val, table->access_reg);

	i = 0;
	do {
		val = CA_NE_REG_READ(table->access_reg);
	} while (((1 << 31) & val) && (++i < TABLE_TRY_TIMEOUT));
	if (i >= TABLE_TRY_TIMEOUT)
		return AAL_E_ACCESSINCOMP;	/* ACCESS can't complete */

	if (table->table_id == AAL_TABLE_HASH_MASK_TBL) {
		/* mask needs to write upper 128-bit */
		for (i = 0; i < table->data_reg_num; i++, j++)
			CA_NE_REG_WRITE(ptr[j], table->access_reg + ((table->data_reg_num - i) << 2));
		val = 0;
		val |= 1 << 30; /* op is write */
		val |= 1 << 31; /* status */
		val |= 1 << 6; /* addr[6] = 1 for upper 128-bit */
		val |= idx;
		CA_NE_REG_WRITE(val, table->access_reg);

		i = 0;
		do {
			val = CA_NE_REG_READ(table->access_reg);
		} while (((1 << 31) & val) && (++i < TABLE_TRY_TIMEOUT));
		if (i >= TABLE_TRY_TIMEOUT)
			return AAL_E_ACCESSINCOMP;	/* ACCESS can't complete */
	}

	return AAL_E_OK;
}

/* Get entry from HW directly; some table entry requires to read 2 or more times. */
static int __hash_hw_entry_get(aal_table_t *table, unsigned int idx, void *data)
{
	int i, j;
	unsigned int val = 0;
	unsigned int *ptr = (unsigned int *) data;

	if (data == NULL) return AAL_E_NULLPTR;
	if (table == NULL || table->entry == NULL) return AAL_E_TBLNOTEXIST;

	if (table->entry[idx].data == NULL &&
		table->table_id != AAL_TABLE_CACHE_HASH_TBL)
		return AAL_E_ENTRYNOTFOUND;

	if (idx >= table->max_entry) return AAL_E_OUTRANGE;

	if (table->table_id == AAL_TABLE_HASH_MASK_TBL ||
		table->table_id == AAL_TABLE_HASH_OVERFLOW_TBL ||
		table->table_id == AAL_TABLE_CACHE_HASH_TBL ||
		table->table_id == AAL_TABLE_HASH_AGE_TBL)
		;
	else
		return AAL_E_TBLNOTEXIST;

	val |= 0 << 30; /* op is read */
	val |= 1 << 31;
	val |= idx;
	CA_NE_REG_WRITE(val, table->access_reg);

	i = 0;
	do {
		val = CA_NE_REG_READ(table->access_reg);
	} while (((1 << 31) & val) && (++i < TABLE_TRY_TIMEOUT));
	if (i >= TABLE_TRY_TIMEOUT)
		return AAL_E_ACCESSINCOMP;	/* ACCESS can't complete */

	for (i = 0; (i < table->data_reg_num) && (i < (table->entry_size + 4 - 1) / 4); i++)
		ptr[i] = CA_NE_REG_READ(table->access_reg + ((table->data_reg_num - i) << 2));

	if (table->table_id == AAL_TABLE_HASH_MASK_TBL) {
		j = i; /* keep ptr index.*/
		val = 0;
		val |= 0 << 30; /* op is read */
		val |= 1 << 31;
		val |= 1 << 6; /* addr[6] = 1 for upper 128-bit */
		val |= idx;
		CA_NE_REG_WRITE(val, table->access_reg);

		i = 0;
		do {
			val = CA_NE_REG_READ(table->access_reg);
		} while (((1 << 31) & val) && (++i < TABLE_TRY_TIMEOUT));
		if (i >= TABLE_TRY_TIMEOUT)
			return AAL_E_ACCESSINCOMP;	/* ACCESS can't complete */

		for (i = 0; (i < table->data_reg_num) && ((i + 4) < (table->entry_size + 4 - 1) / 4); i++) {
			ptr[j++] = CA_NE_REG_READ(table->access_reg + ((table->data_reg_num - i) << 2));
		}
	}

	return AAL_E_OK;
}

static int __hash_hw_entry_clear(aal_table_t *table, unsigned int idx)
{
	unsigned int *ptr;
	int i;
	unsigned int val = 0;

	if (table == NULL || table->entry == NULL) return AAL_E_TBLNOTEXIST;
	if (idx >= table->max_entry) return AAL_E_OUTRANGE;

	ptr = table->entry[idx].data;

	if (table->table_id == AAL_TABLE_HASH_MASK_TBL ||
		table->table_id == AAL_TABLE_HASH_OVERFLOW_TBL)
		;
	else
		return AAL_E_TBLNOTEXIST;

	/*** write DATA reg, then trigger ACCESS reg to write ***/

	//debug_Aaron
	DBG(printk("%s: table->table_id=%d, table->access_reg=0x%x, table->data_reg_num=%d\n", __func__,
		table->table_id, table->access_reg, table->data_reg_num));

	for (i = 0; i < table->data_reg_num; i++) {
		DBG(printk("%s: i=%d, addr=0x%x\n", __func__, i, table->access_reg + ((table->data_reg_num - i) << 2)));
		CA_NE_REG_WRITE(0, table->access_reg + ((table->data_reg_num - i) << 2));
	}

	val |= 1 << 30; /* op is write */
	val |= 1 << 31;
	val |= idx;
	CA_NE_REG_WRITE(val, table->access_reg);

	i = 0;
	do {
		val = CA_NE_REG_READ(table->access_reg);
	} while (((1 << 31) & val) && (++i < TABLE_TRY_TIMEOUT));
	if (i >= TABLE_TRY_TIMEOUT)
		return AAL_E_ACCESSINCOMP;	/* ACCESS can't complete */

	if (table->table_id == AAL_TABLE_HASH_MASK_TBL) {
		for (i = 0; i < table->data_reg_num; i++) {
			DBG(printk("%s: i=%d, addr=0x%x\n", __func__, i, table->access_reg + ((table->data_reg_num - i) << 2)));
			CA_NE_REG_WRITE(0, table->access_reg + ((table->data_reg_num - i) << 2));
		}

		val = 0;
		val |= 1 << 30; /* op is write */
		val |= 1 << 31;
		val |= 1 << 6; /* addr[6] = 1 for upper 128-bit */
		val |= idx;
		CA_NE_REG_WRITE(val, table->access_reg);

		i = 0;
		do {
			val = CA_NE_REG_READ(table->access_reg);
		} while (((1 << 31) & val) && (++i < TABLE_TRY_TIMEOUT));
		if (i >= TABLE_TRY_TIMEOUT)
			return AAL_E_ACCESSINCOMP;	/* ACCESS can't complete */
	}

	return AAL_E_OK;
}

/*static int __hash_hw_table_flush(aal_table_t *table)
{
	int i;

	if (table == NULL || table->entry == NULL) return AAL_E_TBLNOTEXIST;

	for (i = 0; i < table->max_entry; i++)
		__hash_hw_entry_clear(table, i);

	return AAL_E_OK;
}*/

static int _hash_ddr_entry_set(aal_table_t *table, unsigned int idx)
{
	unsigned int *ptr;
	void *src, *dest_virt;
	size_t data_len;
	uint32_t *main_hash_table_ptr;
	aal_hash_value_t *hash_entry;
	u64 offset = 0;
	unsigned int action_width;

	if (table == NULL || table->entry == NULL) return AAL_E_TBLNOTEXIST;

	if(idx >= table->max_entry) return AAL_E_OUTRANGE;

	ptr = table->entry[idx].data;

	switch (table->table_id) {
	case AAL_TABLE_HASH_HASH_TBL:
		main_hash_table_ptr = (uint32_t *) hash_table_virtual_addr;
		hash_entry = (aal_hash_value_t *) ptr;
		//debug_Aaron
		DBG(printk("%s: hash_entry->crc32 = 0x%x, hash_table_phy_addr = 0x%x, main_hash_table_ptr = %p\n", __func__,
			hash_entry->crc32, hash_table_phy_addr, main_hash_table_ptr));
		main_hash_table_ptr[idx] = hash_entry->crc32;
		return AAL_E_OK;
	case AAL_TABLE_HASH_HASH_ACTION:
		dest_virt = (void *) hash_action_table_virtual_addr;
		action_width = g_ha_width;
		break;
	case AAL_TABLE_HASH_OVERFLOW_ACTION:
		dest_virt = (void *) hash_overflow_hash_fib_virtual_addr;
		action_width = g_oa_width;
		break;
	case AAL_TABLE_HASH_DEFAULT_ACTION:
		dest_virt = (void *) hash_default_hash_fib_virtual_addr;
		action_width = g_da_width;
		break;
	default:
		return AAL_E_TBLNOTEXIST;
	}

	/* for HASH_ACTION OVERFLOW_ACTION and DEFAULT_ACTION */
	src = (void *) ptr;
	data_len = ha_width_array[action_width];
	offset = idx * data_len;
	//debug_Aaron
	DBG(printk("%s: idx = %u, dest_virt = 0x%p, src = 0x%p, data_len = %zu, offset = %llu\n", __func__,
	idx, dest_virt, src, data_len, offset));
	memcpy(dest_virt + offset, src, data_len);

	return AAL_E_OK;
}

static int _hash_ddr_entry_get(aal_table_t *table, unsigned int idx, unsigned int *ptr)
{
	void *dest, *src_virt;
	size_t data_len;
	uint32_t *main_hash_table_ptr;
	aal_hash_value_t *hash_entry;
	u64 offset = 0;
	unsigned int action_width;

	if (table == NULL || table->entry == NULL) return AAL_E_TBLNOTEXIST;

	if (table->entry[idx].data == NULL &&
		table->table_id != AAL_TABLE_CACHE_HASH_ACTION_TBL)
		return AAL_E_ENTRYNOTFOUND;

	if(idx >= table->max_entry) return AAL_E_OUTRANGE;

	//ptr = table->entry[idx].data;

	switch (table->table_id) {
	case AAL_TABLE_HASH_HASH_TBL:
		main_hash_table_ptr = (uint32_t *) hash_table_virtual_addr;
		hash_entry = (aal_hash_value_t *) ptr;
		//debug_Aaron
		DBG(printk("%s: hash_entry->crc32 = 0x%x, hash_table_phy_addr = 0x%x, main_hash_table_ptr = %p\n", __func__,
		hash_entry->crc32, hash_table_phy_addr, main_hash_table_ptr));
		/* get crc32 from main hash table */
		hash_entry->crc32 = main_hash_table_ptr[idx];
		return AAL_E_OK;
	case AAL_TABLE_HASH_HASH_ACTION:
		src_virt = (void *) hash_action_table_virtual_addr;
		action_width = g_ha_width;
		break;
	case AAL_TABLE_HASH_OVERFLOW_ACTION:
		src_virt = (void *) hash_overflow_hash_fib_virtual_addr;
		action_width = g_oa_width;
		break;
	case AAL_TABLE_HASH_DEFAULT_ACTION:
		src_virt = (void *) hash_default_hash_fib_virtual_addr;
		action_width = g_da_width;
		break;
	case AAL_TABLE_CACHE_HASH_ACTION_TBL:
		src_virt = (void *) hash_cache_fib_virtual_addr;
		action_width = g_ca_width;
		break;
	default:
		return AAL_E_TBLNOTEXIST;
	}

	/* for HASH_ACTION OVERFLOW_ACTION and DEFAULT_ACTION */
	dest= (void *) ptr;
	data_len = ha_width_array[action_width];
	offset = idx * data_len;
	//debug_Aaron
	DBG(printk("%s: idx = %u, dest = 0x%p, src_virt = 0x%p, data_len = %zu, offset = %llu\n", __func__,
	idx, dest, src_virt, data_len, offset));
	memcpy(dest, src_virt + offset, data_len);

	return AAL_E_OK;
}

static int _hash_ddr_entry_clear(aal_table_t *table, unsigned int idx)
{
	unsigned int *ptr;
	void *dest_virt;
	size_t data_len;
	uint32_t *main_hash_table_ptr;
	u64 offset = 0;
	unsigned int action_width;

	if (table == NULL || table->entry == NULL) return AAL_E_TBLNOTEXIST;

	if(idx >= table->max_entry) return AAL_E_OUTRANGE;

	ptr = table->entry[idx].data;

	switch (table->table_id) {
	case AAL_TABLE_HASH_HASH_TBL:
		main_hash_table_ptr = (uint32_t *) hash_table_virtual_addr;
		//debug_Aaron
		DBG(printk("%s: hash_idx = 0x%x, hash_table_phy_addr = 0x%x, main_hash_table_ptr = %p\n", __func__,
		idx, hash_table_phy_addr, main_hash_table_ptr));
		main_hash_table_ptr[idx] = 0;
		return AAL_E_OK;
	case AAL_TABLE_HASH_HASH_ACTION:
		dest_virt = (void *) hash_action_table_virtual_addr;
		action_width = g_ha_width;
		break;
	case AAL_TABLE_HASH_OVERFLOW_ACTION:
		dest_virt = (void *) hash_overflow_hash_fib_virtual_addr;
		action_width = g_oa_width;
		break;
	case AAL_TABLE_HASH_DEFAULT_ACTION:
		dest_virt = (void *) hash_default_hash_fib_virtual_addr;
		action_width = g_da_width;
		break;
	default:
		return AAL_E_TBLNOTEXIST;
	}

	/* for HASH_ACTION OVERFLOW_ACTION and DEFAULT_ACTION */
	data_len = ha_width_array[action_width];
	offset = idx * data_len;
	//debug_Aaron
	DBG(printk("%s: idx = %u, dest_virt = 0x%p, data_len = %zu, offset = %llu\n", __func__,
	idx, dest_virt, data_len, offset));
	memset(dest_virt + offset, 0, data_len);

	return AAL_E_OK;
}

/*static int __hash_ddr_table_flush(aal_table_t *table)
{
	int i;

	if (table == NULL || table->entry == NULL) return AAL_E_TBLNOTEXIST;

	for (i = 0; i < table->max_entry; i++)
		_hash_ddr_entry_clear(table, i);

	return AAL_E_OK;
}*/

/* For copying data into hash_hash_action_entry_t,
 * or copying hash_hash_action_entry_t into data.
 *
 * HW provide 64, 128, 192, 256, 384, 512, 768, 1024 bits space for hash action,
 * actual data content and size of hash action is unknown.
 *
 * data_len: actual size of hash action. Not size of hash_hash_action_entry_t.
 */
static void *__memcpy_hash_action(void *dest, void *src, size_t data_len)
{
	size_t final_len;

	final_len = min(ha_width_array[g_ha_width], data_len);

	return memcpy(dest, src, final_len);
}

/***************************************************************************
 * Hash misc
 ***************************************************************************/
/* if using memset in sram, alignment fault will occur. So use variable assignment to avoid this. */
int _hash_memset(void *dest, u8 c, size_t data_len){
	u8 *dest8;
	int i;

	dest8 = (u8 *) dest;
	for (i = 0; i < data_len; i++) {
		*dest8++ = c;
	}

	return AAL_E_OK;
}

/* 1. Reset all ages and valid bits in Hash Table and Overflow Table
	2. Reset all tables in DDR */
int aal_hash_mem_init(void)
{
	L3FE_FE_L3E_HS_MEM_INI_t val;
	int i;
	size_t data_len;

	memset((void *) &val, 0, sizeof(val));

	val.bf.req_sts = 0x1;
	CA_NE_REG_WRITE(val.wrd, L3FE_FE_L3E_HS_MEM_INI);

	i = 0;
	do {
		val.wrd = CA_NE_REG_READ(L3FE_FE_L3E_HS_MEM_INI);
	} while ((0x1 & val.bf.req_sts) && (++i < TABLE_TRY_TIMEOUT));
	if (i >= TABLE_TRY_TIMEOUT)
		return AAL_E_ACCESSINCOMP;	/* ACCESS can't complete */

	/*2. Reset all tables in DDR and SRAM */
	data_len = hash_overflow_hash_fib_count * hash_overflow_hash_fib_length;
	printk("%s: hash_overflow_fib data_len=0x%zx, hash_overflow_fib_virtual_addr=0x%p\n", __func__,
			data_len, (void *)hash_overflow_hash_fib_virtual_addr);
	_hash_memset((void *) hash_overflow_hash_fib_virtual_addr, 0, data_len);
	overflow_tbl_table.max_entry = hash_overflow_hash_fib_count;
	overflow_action_table.max_entry = hash_overflow_hash_fib_count;

	if(!hash_flow_default_fib_internal_reg_mode)
	{
		data_len = hash_default_hash_fib_count * hash_default_hash_fib_length;
		printk("%s: hash_default_fib data_len=0x%zx, hash_default_fib_virtual_addr=0x%p\n", __func__,
				data_len, (void *)hash_default_hash_fib_virtual_addr);
		_hash_memset((void *) hash_default_hash_fib_virtual_addr, 0, data_len);
	}

	data_len = hash_action_table_entry_count * hash_action_table_entry_length;
	printk("%s: hash_main_fib data_len=0x%zx, hash_action_table_virtual_addr=0x%p\n", __func__,
			data_len, (void *)hash_action_table_virtual_addr);
	_hash_memset((void *) hash_action_table_virtual_addr, 0, data_len);

	data_len = hash_table_entry_count * hash_table_entry_length;
	printk("%s: hash_main_hash data_len=0x%zx, hash_table_virtual_addr=0x%p\n", __func__,
			data_len, (void *)hash_table_virtual_addr);
	_hash_memset((void *) hash_table_virtual_addr, 0, data_len);

	if(!hash_flow_cache_fib_internal_sram_mode)
	{
		data_len = hash_cache_fib_count * hash_cache_fib_length;
		printk("%s: hash_cache_fib data_len=0x%zx, hash_cache_fib_virtual_addr=0x%p\n", __func__,
				data_len, (void *)hash_cache_fib_virtual_addr);
		_hash_memset((void *) hash_cache_fib_virtual_addr, 0, data_len);
		cache_hash_action_table.max_entry = hash_cache_fib_count;
	}

	return AAL_E_OK;
}

/* Register FE_L3E_HS_HASH_INI */
int _hash_misc_init(bool if_crc_ntfy_en)
{
	ca_status_t ret = AAL_E_OK;
	L3FE_FE_L3E_HS_HASH_INI_t hash_ini;

	hash_ini.wrd = CA_NE_REG_READ(L3FE_FE_L3E_HS_HASH_INI);

	if(hash_flow_default_fib_internal_reg_mode)
		hash_ini.bf.def_reg = 1;
	else
		hash_ini.bf.def_reg = 0;

	/* if_crc_ntfy_en is TRUE:
		enable crc16 of type 0 store at meta data [31:16]
		enable crc32 of type 0 store at meta data [63:32]*/
	if(if_crc_ntfy_en)
		hash_ini.bf.crc_ntfy_en = 1;
	else
		hash_ini.bf.crc_ntfy_en = 0;

	printk("%s: HASH default fib: %s, crc_ntfy_en: %s\n", __func__,
	hash_flow_default_fib_internal_reg_mode?"internal register mode":"shared SRAM mode",
	if_crc_ntfy_en?"enable":"disable");
	CA_NE_REG_WRITE(hash_ini.wrd, L3FE_FE_L3E_HS_HASH_INI);
	return ret;
}

int aal_hash_hash_table_size_set(uint32_t hashTbl_size, uint32_t hashBucket_size, uint32_t hashAction_width)
{
	L3FE_FE_L3E_HS_HASH_INI_t hash_ini;

	printk("%s: hashTbl_size = %d, hashBucket_size = %d, hashAction_width = %d\n", __func__, hashTbl_size, hashBucket_size, hashAction_width);

	hash_ini.wrd = CA_NE_REG_READ(L3FE_FE_L3E_HS_HASH_INI);

	switch(hashTbl_size)
	{
		case HASH_HT_SIZE_NUM_512:
			hash_ini.bf.ht_size = HASH_HT_SIZE_CONF_512;
			break;
		case HASH_HT_SIZE_NUM_1K:
			hash_ini.bf.ht_size = HASH_HT_SIZE_CONF_1K;
			break;
		case HASH_HT_SIZE_NUM_2K:
			hash_ini.bf.ht_size = HASH_HT_SIZE_CONF_2K;
			break;
		case HASH_HT_SIZE_NUM_4K:
			hash_ini.bf.ht_size = HASH_HT_SIZE_CONF_4K;
			break;
		case HASH_HT_SIZE_NUM_8K:
			hash_ini.bf.ht_size = HASH_HT_SIZE_CONF_8K;
			break;
		case HASH_HT_SIZE_NUM_16K:
			hash_ini.bf.ht_size = HASH_HT_SIZE_CONF_16K;
			break;
		case HASH_HT_SIZE_NUM_32K:
			hash_ini.bf.ht_size = HASH_HT_SIZE_CONF_32K;
			break;
		case HASH_HT_SIZE_NUM_64K:
			hash_ini.bf.ht_size = HASH_HT_SIZE_CONF_64K;
			break;
		default:
			printk("%s: AAL_E_INVALID: Wrong value: hashTbl_size = %d\n", __func__, hashTbl_size);
			return AAL_E_INVALID;
	}
	printk("%s: hash_ini.bf.ht_size = %d\n", __func__, hash_ini.bf.ht_size);

	switch(hashBucket_size)
	{
		case HASH_HB_SIZE_NUM_4:
			hash_ini.bf.hb_size = HASH_HB_SIZE_CONF_4;
			break;
		case HASH_HB_SIZE_NUM_8:
			hash_ini.bf.hb_size = HASH_HB_SIZE_CONF_8;
			break;
		case HASH_HB_SIZE_NUM_16:
			hash_ini.bf.hb_size = HASH_HB_SIZE_CONF_16;
			break;
		case HASH_HB_SIZE_NUM_32:
			hash_ini.bf.hb_size = HASH_HB_SIZE_CONF_32;
			break;
		default:
			printk("%s: AAL_E_INVALID: Wrong value: hashBucket_size = %d\n", __func__, hashBucket_size);
			return AAL_E_INVALID;
	}
	printk("%s: hash_ini.bf.hb_size = %d\n", __func__, hash_ini.bf.hb_size);


	switch(hashAction_width)
	{
		case HASH_HA_WIDTH_BITS_64:
			hash_ini.bf.ha_width = HASH_HA_WIDTH_CONF_64;
			break;
		case HASH_HA_WIDTH_BITS_128:
			hash_ini.bf.ha_width = HASH_HA_WIDTH_CONF_128;
			break;
		case HASH_HA_WIDTH_BITS_192:
			hash_ini.bf.ha_width = HASH_HA_WIDTH_CONF_192;
			break;
		case HASH_HA_WIDTH_BITS_256:
			hash_ini.bf.ha_width = HASH_HA_WIDTH_CONF_256;
			break;
		case HASH_HA_WIDTH_BITS_384:
			hash_ini.bf.ha_width = HASH_HA_WIDTH_CONF_384;
			break;
		case HASH_HA_WIDTH_BITS_512:
			hash_ini.bf.ha_width = HASH_HA_WIDTH_CONF_512;
			break;
		case HASH_HA_WIDTH_BITS_768:
			hash_ini.bf.ha_width = HASH_HA_WIDTH_CONF_768;
			break;
		case HASH_HA_WIDTH_BITS_1024:
			hash_ini.bf.ha_width = HASH_HA_WIDTH_CONF_1024;
			break;
		default:
			printk("%s: AAL_E_INVALID: Wrong value: hashAction_width = %d\n", __func__, hashAction_width);
			return AAL_E_INVALID;
	}
	printk("%s: hash_ini.bf.ha_width = %d\n", __func__, hash_ini.bf.ha_width);

	CA_NE_REG_WRITE(hash_ini.wrd, L3FE_FE_L3E_HS_HASH_INI);

	g_hw_ht_size = hash_ini.bf.ht_size;
	g_ht_size = hashTbl_size;
	g_hb_size = hash_ini.bf.hb_size;
	g_ha_width = hash_ini.bf.ha_width;

	return AAL_E_OK;
}

int aal_hash_hash_table_size_get(uint32_t *hashTbl_size, uint32_t *hashBucket_size, uint32_t *hashAction_width)
{
	L3FE_FE_L3E_HS_HASH_INI_t hash_ini;
	
	hash_ini.wrd = CA_NE_REG_READ(L3FE_FE_L3E_HS_HASH_INI);

	switch(hash_ini.bf.ht_size)
	{
		case HASH_HT_SIZE_CONF_512:
			*hashTbl_size = HASH_HT_SIZE_NUM_512;
			break;
		case HASH_HT_SIZE_CONF_1K:
			*hashTbl_size = HASH_HT_SIZE_NUM_1K;
			break;
		case HASH_HT_SIZE_CONF_2K:
			*hashTbl_size = HASH_HT_SIZE_NUM_2K;
			break;
		case HASH_HT_SIZE_CONF_4K:
			*hashTbl_size = HASH_HT_SIZE_NUM_4K;
			break;
		case HASH_HT_SIZE_CONF_8K:
			*hashTbl_size = HASH_HT_SIZE_NUM_8K;
			break;
		case HASH_HT_SIZE_CONF_16K:
			*hashTbl_size = HASH_HT_SIZE_NUM_16K;
			break;
		case HASH_HT_SIZE_CONF_32K:
			*hashTbl_size = HASH_HT_SIZE_NUM_32K;
			break;
		case HASH_HT_SIZE_CONF_64K:
			*hashTbl_size = HASH_HT_SIZE_NUM_64K;
			break;
	}

	switch(hash_ini.bf.hb_size)
	{
		case HASH_HB_SIZE_CONF_4:
			*hashBucket_size = HASH_HB_SIZE_NUM_4;
			break;
		case HASH_HB_SIZE_CONF_8:
			*hashBucket_size = HASH_HB_SIZE_NUM_8;
			break;
		case HASH_HB_SIZE_CONF_16:
			*hashBucket_size = HASH_HB_SIZE_NUM_16;
			break;
		case HASH_HB_SIZE_CONF_32:
			*hashBucket_size = HASH_HB_SIZE_NUM_32;
			break;
	}

	switch(hash_ini.bf.ha_width)
	{
		case HASH_HA_WIDTH_CONF_64:
			*hashAction_width = HASH_HA_WIDTH_BITS_64;
			break;
		case HASH_HA_WIDTH_CONF_128:
			*hashAction_width = HASH_HA_WIDTH_BITS_128;
			break;
		case HASH_HA_WIDTH_CONF_192:
			*hashAction_width = HASH_HA_WIDTH_BITS_192;
			break;
		case HASH_HA_WIDTH_CONF_256:
			*hashAction_width = HASH_HA_WIDTH_BITS_256;
			break;
		case HASH_HA_WIDTH_CONF_384:
			*hashAction_width = HASH_HA_WIDTH_BITS_384;
			break;
		case HASH_HA_WIDTH_CONF_512:
			*hashAction_width = HASH_HA_WIDTH_BITS_512;
			break;
		case HASH_HA_WIDTH_CONF_768:
			*hashAction_width = HASH_HA_WIDTH_BITS_768;
			break;
		case HASH_HA_WIDTH_CONF_1024:
			*hashAction_width = HASH_HA_WIDTH_BITS_1024;
			break;
	}
	return AAL_E_OK;
}

int aal_hash_hash_overflow_table_size_get(uint16_t *hashOfTbl_size)
{
	*hashOfTbl_size = hash_overflow_hash_fib_count;
	return AAL_E_OK;
}

int aal_hash_cache_table_size_set(uint32_t cacheTbl_size, uint32_t cacheAction_width, hash_cache_fib_mode_select_t cache_fib_mode)
{
	L3FE_FE_L3E_HS_CACHE_INI_t hash_cache_ini;

	hash_cache_ini.wrd = CA_NE_REG_READ(L3FE_FE_L3E_HS_CACHE_INI);
	switch(cacheTbl_size)
	{
		case HASH_CT_NUM_DISABLE:
			hash_cache_ini.bf.ct_size = HASH_CT_CONF_DISABLE;
			break;
		case HASH_CT_SIZE_NUM_256:
			hash_cache_ini.bf.ct_size = HASH_CT_SIZE_CONF_256;
			break;
		case HASH_CT_SIZE_NUM_512:
			hash_cache_ini.bf.ct_size = HASH_CT_SIZE_CONF_512;
			break;
		case HASH_CT_SIZE_NUM_1K:
			hash_cache_ini.bf.ct_size = HASH_CT_SIZE_CONF_1K;
			break;
		case HASH_CT_SIZE_NUM_2K:
			hash_cache_ini.bf.ct_size = HASH_CT_SIZE_CONF_2K;
			break;
		default:
			printk("%s: AAL_E_INVALID: Wrong value: hashCacheTbl_size = %d\n", __func__, cacheTbl_size);
			return AAL_E_INVALID;
	}
	switch(cacheAction_width)
	{
		case HASH_HA_WIDTH_BITS_64:
			hash_cache_ini.bf.ca_width = HASH_HA_WIDTH_CONF_64;
			break;
		case HASH_HA_WIDTH_BITS_128:
			hash_cache_ini.bf.ca_width = HASH_HA_WIDTH_CONF_128;
			break;
		case HASH_HA_WIDTH_BITS_192:
			hash_cache_ini.bf.ca_width = HASH_HA_WIDTH_CONF_192;
			break;
		case HASH_HA_WIDTH_BITS_256:
			hash_cache_ini.bf.ca_width = HASH_HA_WIDTH_CONF_256;
			break;
		case HASH_HA_WIDTH_BITS_384:
			hash_cache_ini.bf.ca_width = HASH_HA_WIDTH_CONF_384;
			break;
		case HASH_HA_WIDTH_BITS_512:
			hash_cache_ini.bf.ca_width = HASH_HA_WIDTH_CONF_512;
			break;
		case HASH_HA_WIDTH_BITS_768:
			hash_cache_ini.bf.ca_width = HASH_HA_WIDTH_CONF_768;
			break;
		case HASH_HA_WIDTH_BITS_1024:
			hash_cache_ini.bf.ca_width = HASH_HA_WIDTH_CONF_1024;
			break;
		default:
			printk("%s: AAL_E_INVALID: Wrong value: cacheAction_width = %d\n", __func__, cacheAction_width);
			return AAL_E_INVALID;
	}

	if(cache_fib_mode == HASH_CACHE_FIB_MODE_SHARED_SRAM)
		printk("%s: hach cache mode: SHARED_SRAM, cacheTbl_size = %d, cacheAction_width = %d\n", __func__, cacheTbl_size, cacheAction_width);

	else if(cache_fib_mode == HASH_CACHE_FIB_MODE_INTERNAL_SRAM)
	{
		printk("%s: hach cache mode: INTERNAL_SRAM, cacheTbl_size = %d, cacheAction_width = %d\n", __func__, cacheTbl_size, INTERNAL_SRAM_CACHE_FIB_LENGTH);
		hash_cache_ini.bf.fib_sram = 1;
	}
	else if(cache_fib_mode == HASH_CACHE_FIB_MODE_INTERNAL_SRAM_HALF_ENTRY)
	{
		printk("%s: hach cache mode: INTERNAL_SRAM_HALF_ENTRY, cacheTbl_size = %d/2, cacheAction_width = %d\n", __func__, cacheTbl_size, INTERNAL_SRAM_HALF_ENTRY_CACHE_FIB_LENGTH);
		hash_cache_ini.bf.fib_sram = 1;
		hash_cache_ini.bf.cache_half = 1;
	}
	else
	{
		return AAL_E_INVALID;
	}

	CA_NE_REG_WRITE(hash_cache_ini.wrd, L3FE_FE_L3E_HS_CACHE_INI);
	printk("%s: hash_cache_ini.bf.ct_size = %d\n", __func__, hash_cache_ini.bf.ct_size);
	printk("%s: hash_cache_ini.bf.ca_width = %d\n", __func__, hash_cache_ini.bf.ca_width);
	printk("%s: hash_cache_ini.bf.fib_sram = %d\n", __func__, hash_cache_ini.bf.fib_sram);		//don't care
	printk("%s: hash_cache_ini.bf.cache_half = %d\n", __func__, hash_cache_ini.bf.cache_half);	//don't care

	g_ct_size = cacheTbl_size;
	g_ca_width = hash_cache_ini.bf.ca_width;
	g_ct_fib_mode = cache_fib_mode;

	aal_hash_cache_age0_hit_set(TRUE);

	return AAL_E_OK;
}

int aal_hash_cache_table_size_get(uint32_t *cacheTbl_size, uint32_t *cacheAction_width, hash_cache_fib_mode_select_t *cache_fib_mode)
{
	L3FE_FE_L3E_HS_CACHE_INI_t hash_cache_ini;

	hash_cache_ini.wrd = CA_NE_REG_READ(L3FE_FE_L3E_HS_CACHE_INI);

	if(hash_cache_ini.bf.fib_sram)
	{
		if(hash_cache_ini.bf.cache_half)
		{
			*cache_fib_mode = HASH_CACHE_FIB_MODE_INTERNAL_SRAM_HALF_ENTRY;
			*cacheAction_width = INTERNAL_SRAM_HALF_ENTRY_CACHE_FIB_LENGTH;
		}
		else
		{
			*cache_fib_mode = HASH_CACHE_FIB_MODE_INTERNAL_SRAM;
			*cacheAction_width = INTERNAL_SRAM_CACHE_FIB_LENGTH;
		}
	}
	else
	{
		*cache_fib_mode = HASH_CACHE_FIB_MODE_SHARED_SRAM;
		switch(hash_cache_ini.bf.ca_width)
		{
			case HASH_HA_WIDTH_CONF_64:
				*cacheAction_width = HASH_HA_WIDTH_BITS_64;
				break;
			case HASH_HA_WIDTH_CONF_128:
				*cacheAction_width = HASH_HA_WIDTH_BITS_128;
				break;
			case HASH_HA_WIDTH_CONF_192:
				*cacheAction_width = HASH_HA_WIDTH_BITS_192;
				break;
			case HASH_HA_WIDTH_CONF_256:
				*cacheAction_width = HASH_HA_WIDTH_BITS_256;
				break;
			case HASH_HA_WIDTH_CONF_384:
				*cacheAction_width = HASH_HA_WIDTH_BITS_384;
				break;
			case HASH_HA_WIDTH_CONF_512:
				*cacheAction_width = HASH_HA_WIDTH_BITS_512;
				break;
			case HASH_HA_WIDTH_CONF_768:
				*cacheAction_width = HASH_HA_WIDTH_BITS_768;
				break;
			case HASH_HA_WIDTH_CONF_1024:
				*cacheAction_width = HASH_HA_WIDTH_BITS_1024;
				break;
		}
	}

	switch(hash_cache_ini.bf.ct_size)
	{
		case HASH_CT_CONF_DISABLE:
			*cacheTbl_size = HASH_CT_NUM_DISABLE;
			break;
		case HASH_CT_SIZE_CONF_256:
			*cacheTbl_size = HASH_CT_SIZE_NUM_256;
			break;
		case HASH_CT_SIZE_CONF_512:
			*cacheTbl_size = HASH_CT_SIZE_NUM_512;
			break;
		case HASH_CT_SIZE_CONF_1K:
			*cacheTbl_size = HASH_CT_SIZE_NUM_1K;
			break;
		case HASH_CT_SIZE_CONF_2K:
			*cacheTbl_size = HASH_CT_SIZE_NUM_2K;
			break;
		default://5,6,7
			*cacheTbl_size = HASH_CT_SIZE_NUM_2K;
	}
	return AAL_E_OK;
}

int aal_hash_cache_age0_hit_set(bool if_cache_age0_hit)
{
	L3FE_FE_L3E_HS_CACHE_INI_t hash_cache_ini;

	hash_cache_ini.wrd = CA_NE_REG_READ(L3FE_FE_L3E_HS_CACHE_INI);

	if(if_cache_age0_hit)
		hash_cache_ini.bf.cache_age0_hit = 1;
	else
		hash_cache_ini.bf.cache_age0_hit = 0;

	CA_NE_REG_WRITE(hash_cache_ini.wrd, L3FE_FE_L3E_HS_CACHE_INI);
	printk("%s: hash_cache_ini.bf.cache_age0_hit = %d\n", __func__, hash_cache_ini.bf.cache_age0_hit);

	cache_hash_age0_hit_enabled = if_cache_age0_hit;

	return AAL_E_OK;
}

int aal_hash_cache_age0_hit_get(bool *if_cache_age0_hit)
{
	L3FE_FE_L3E_HS_CACHE_INI_t hash_cache_ini;

	hash_cache_ini.wrd = CA_NE_REG_READ(L3FE_FE_L3E_HS_CACHE_INI);

	if(hash_cache_ini.bf.cache_age0_hit)
		*if_cache_age0_hit = TRUE;
	else
		*if_cache_age0_hit = FALSE;

	return AAL_E_OK;
}

int aal_hash_hash_dafAction_size_set(uint32_t defAction_width)
{
	L3FE_FE_L3E_HS_DEFAULT_INI_t defAct_ini;

	defAct_ini.wrd = 0;

	if(hash_flow_default_fib_internal_reg_mode)
	{
		// do nothing!
	}
	else
	{
		switch(defAction_width)
		{
			case HASH_HA_WIDTH_BITS_64:
				defAct_ini.bf.da_width = HASH_HA_WIDTH_CONF_64;
				break;
			case HASH_HA_WIDTH_BITS_128:
				defAct_ini.bf.da_width = HASH_HA_WIDTH_CONF_128;
				break;
			case HASH_HA_WIDTH_BITS_192:
				defAct_ini.bf.da_width = HASH_HA_WIDTH_CONF_192;
				break;
			case HASH_HA_WIDTH_BITS_256:
				defAct_ini.bf.da_width = HASH_HA_WIDTH_CONF_256;
				break;
			case HASH_HA_WIDTH_BITS_384:
				defAct_ini.bf.da_width = HASH_HA_WIDTH_CONF_384;
				break;
			case HASH_HA_WIDTH_BITS_512:
				defAct_ini.bf.da_width = HASH_HA_WIDTH_CONF_512;
				break;
			case HASH_HA_WIDTH_BITS_768:
				defAct_ini.bf.da_width = HASH_HA_WIDTH_CONF_768;
				break;
			case HASH_HA_WIDTH_BITS_1024:
				defAct_ini.bf.da_width = HASH_HA_WIDTH_CONF_1024;
				break;
			default:
				printk("%s: AAL_E_INVALID: Wrong value: defAction_width = %d\n", __func__, defAction_width);
				return AAL_E_INVALID;
		}

		CA_NE_REG_WRITE(defAct_ini.wrd, L3FE_FE_L3E_HS_DEFAULT_INI);

		g_da_width = defAct_ini.bf.da_width;
	}

	return AAL_E_OK;
}


int aal_hash_hash_dafAction_size_get(uint32_t *defAction_width)
{
	L3FE_FE_L3E_HS_DEFAULT_INI_t defAct_ini;

	if(hash_flow_default_fib_internal_reg_mode)
	{
		*defAction_width = INTERNAL_REG_DEFAULT_FIB_PER_ENTRY_BITS;
	}
	else
	{
		defAct_ini.wrd = CA_NE_REG_READ(L3FE_FE_L3E_HS_DEFAULT_INI);
		switch(defAct_ini.bf.da_width)
		{
			case HASH_HA_WIDTH_CONF_64:
				*defAction_width = HASH_HA_WIDTH_BITS_64;
				break;
			case HASH_HA_WIDTH_CONF_128:
				*defAction_width = HASH_HA_WIDTH_BITS_128;
				break;
			case HASH_HA_WIDTH_CONF_192:
				*defAction_width = HASH_HA_WIDTH_BITS_192;
				break;
			case HASH_HA_WIDTH_CONF_256:
				*defAction_width = HASH_HA_WIDTH_BITS_256;
				break;
			case HASH_HA_WIDTH_CONF_384:
				*defAction_width = HASH_HA_WIDTH_BITS_384;
				break;
			case HASH_HA_WIDTH_CONF_512:
				*defAction_width = HASH_HA_WIDTH_BITS_512;
				break;
			case HASH_HA_WIDTH_CONF_768:
				*defAction_width = HASH_HA_WIDTH_BITS_768;
				break;
			case HASH_HA_WIDTH_CONF_1024:
				*defAction_width = HASH_HA_WIDTH_BITS_1024;
				break;
		}
	}

	return AAL_E_OK;
}

int aal_hash_hash_overflowAction_size_set(uint32_t overflowAction_width)
{
	L3FE_FE_L3E_HS_OVERFLOW_INI_t overflowAct_ini;

	overflowAct_ini.wrd = 0;;

	switch(overflowAction_width)
	{
		case HASH_HA_WIDTH_BITS_64:
			overflowAct_ini.bf.oa_width = HASH_HA_WIDTH_CONF_64;
			break;
		case HASH_HA_WIDTH_BITS_128:
			overflowAct_ini.bf.oa_width = HASH_HA_WIDTH_CONF_128;
			break;
		case HASH_HA_WIDTH_BITS_192:
			overflowAct_ini.bf.oa_width = HASH_HA_WIDTH_CONF_192;
			break;
		case HASH_HA_WIDTH_BITS_256:
			overflowAct_ini.bf.oa_width = HASH_HA_WIDTH_CONF_256;
			break;
		case HASH_HA_WIDTH_BITS_384:
			overflowAct_ini.bf.oa_width = HASH_HA_WIDTH_CONF_384;
			break;
		case HASH_HA_WIDTH_BITS_512:
			overflowAct_ini.bf.oa_width = HASH_HA_WIDTH_CONF_512;
			break;
		case HASH_HA_WIDTH_BITS_768:
			overflowAct_ini.bf.oa_width = HASH_HA_WIDTH_CONF_768;
			break;
		case HASH_HA_WIDTH_BITS_1024:
			overflowAct_ini.bf.oa_width = HASH_HA_WIDTH_CONF_1024;
			break;
		default:
			printk("%s: AAL_E_INVALID: Wrong value: overflowAction_width = %d\n", __func__, overflowAction_width);
			return AAL_E_INVALID;
	}

	CA_NE_REG_WRITE(overflowAct_ini.wrd, L3FE_FE_L3E_HS_OVERFLOW_INI);

	g_oa_width = overflowAct_ini.bf.oa_width;

	return AAL_E_OK;
}


int aal_hash_hash_overflowAction_size_get(uint32_t *overflowAction_width)
{
	L3FE_FE_L3E_HS_OVERFLOW_INI_t overflowAct_ini;

	overflowAct_ini.wrd = CA_NE_REG_READ(L3FE_FE_L3E_HS_OVERFLOW_INI);

	switch(overflowAct_ini.bf.oa_width)
	{
		case HASH_HA_WIDTH_CONF_64:
			*overflowAction_width = HASH_HA_WIDTH_BITS_64;
			break;
		case HASH_HA_WIDTH_CONF_128:
			*overflowAction_width = HASH_HA_WIDTH_BITS_128;
			break;
		case HASH_HA_WIDTH_CONF_192:
			*overflowAction_width = HASH_HA_WIDTH_BITS_192;
			break;
		case HASH_HA_WIDTH_CONF_256:
			*overflowAction_width = HASH_HA_WIDTH_BITS_256;
			break;
		case HASH_HA_WIDTH_CONF_384:
			*overflowAction_width = HASH_HA_WIDTH_BITS_384;
			break;
		case HASH_HA_WIDTH_CONF_512:
			*overflowAction_width = HASH_HA_WIDTH_BITS_512;
			break;
		case HASH_HA_WIDTH_CONF_768:
			*overflowAction_width = HASH_HA_WIDTH_BITS_768;
			break;
		case HASH_HA_WIDTH_CONF_1024:
			*overflowAction_width = HASH_HA_WIDTH_BITS_1024;
			break;
	}

	return AAL_E_OK;
}

int aal_hash_actionGrpBitmask_get(hash_actgroup_type_t actionGrpType, uint32_t *actBitmask)
{
	*actBitmask = 0;
	if(actionGrpType == HASH_ACTGROUP_TYPE_FLOW)
	{
		if(hash_flow_naptv6_support_mode)
			*actBitmask = ACTGRP_HASH_TYPE0_FLOW_NAPTV6_MODE;
		else
			*actBitmask = ACTGRP_HASH_TYPE0_FLOW_NORNAL_MODE;
	}
	else if(actionGrpType == HASH_ACTGROUP_TYPE_DEFAULT)
		*actBitmask = ACTGRP_L3_DEFAULT;
	else if(actionGrpType == HASH_ACTGROUP_TYPE_HASHTYPE1)
		*actBitmask = ACTGRP_HASH_TYPE1_FIB;
	else
		return AAL_E_INVALID;

	return AAL_E_OK;
}


int aal_hash_actionGrpBitmask_length_get(uint32_t actBitmask, uint32_t *bits)
{
	*bits = 0;
	if (actBitmask & ACTION_GROUP_00) *bits += ACTION_GROUP_00_BITS;
	if (actBitmask & ACTION_GROUP_01) *bits += ACTION_GROUP_01_BITS;
	if (actBitmask & ACTION_GROUP_02) *bits += ACTION_GROUP_02_BITS;
	if (actBitmask & ACTION_GROUP_03) *bits += ACTION_GROUP_03_BITS;
	if (actBitmask & ACTION_GROUP_04) *bits += ACTION_GROUP_04_BITS;
	if (actBitmask & ACTION_GROUP_05) *bits += ACTION_GROUP_05_BITS;
	if (actBitmask & ACTION_GROUP_06) *bits += ACTION_GROUP_06_BITS;
	if (actBitmask & ACTION_GROUP_07) *bits += ACTION_GROUP_07_BITS;
	if (actBitmask & ACTION_GROUP_08) *bits += ACTION_GROUP_08_BITS;
	if (actBitmask & ACTION_GROUP_09) *bits += ACTION_GROUP_09_BITS;
	if (actBitmask & ACTION_GROUP_10) *bits += ACTION_GROUP_10_BITS;
	if (actBitmask & ACTION_GROUP_11) *bits += ACTION_GROUP_11_BITS;
	if (actBitmask & ACTION_GROUP_12) *bits += ACTION_GROUP_12_BITS;
	if (actBitmask & ACTION_GROUP_13) *bits += ACTION_GROUP_13_BITS;
	if (actBitmask & ACTION_GROUP_14) *bits += ACTION_GROUP_14_BITS;
	if (actBitmask & ACTION_GROUP_15) *bits += ACTION_GROUP_15_BITS;
	if (actBitmask & ACTION_GROUP_16) *bits += ACTION_GROUP_16_BITS;
	if (actBitmask & ACTION_GROUP_17) *bits += ACTION_GROUP_17_BITS;
	if (actBitmask & ACTION_GROUP_18) *bits += ACTION_GROUP_18_BITS;
	if (actBitmask & ACTION_GROUP_19) *bits += ACTION_GROUP_19_BITS;
	if (actBitmask & ACTION_GROUP_20) *bits += ACTION_GROUP_20_BITS;
	if (actBitmask & ACTION_GROUP_21) *bits += ACTION_GROUP_21_BITS;
	if (actBitmask & ACTION_GROUP_22) *bits += ACTION_GROUP_22_BITS;
	if (actBitmask & ACTION_GROUP_24) *bits += ACTION_GROUP_24_BITS;

	return AAL_E_OK;
}

int aal_hash_key_selection(uint32_t profile_id)
{
	if(hash_key_select[profile_id] >= HASH_KEY_SEL_MAX)	return AAL_E_INVALID;
	CA_NE_REG_WRITE(hash_key_select[profile_id], L3FE_FE_L3E_HS_PF_0_KEY + profile_id*L3FE_FE_L3E_HS_PF_0_KEY_STRIDE);
	CA_NE_REG_WRITE(hash_tuple_sp_cfg[profile_id], L3FE_FE_L3E_HS_PF_0_TPL_SP + profile_id*L3FE_FE_L3E_HS_PF_0_TPL_SP_STRIDE);
	CA_NE_REG_WRITE(hash_tuple_dp_cfg[profile_id], L3FE_FE_L3E_HS_PF_0_TPL_DP + profile_id*L3FE_FE_L3E_HS_PF_0_TPL_DP_STRIDE);
	CA_NE_REG_WRITE(hash_tuple_sip_cfg[profile_id], L3FE_FE_L3E_HS_PF_0_TPL_SIP + profile_id*L3FE_FE_L3E_HS_PF_0_TPL_SIP_STRIDE);
	CA_NE_REG_WRITE(hash_tuple_dip_cfg[profile_id], L3FE_FE_L3E_HS_PF_0_TPL_DIP + profile_id*L3FE_FE_L3E_HS_PF_0_TPL_DIP_STRIDE);

	return AAL_E_OK;
}

/* refresh sw setting from hw registers */
int aal_hash_key_sw_reload(void)
{
	int profile_id =0;

	for(profile_id = HASH_PROFILE_0; profile_id < HASH_PROFILE_MAX; profile_id++) {
		hash_key_select[profile_id] = CA_NE_REG_READ(L3FE_FE_L3E_HS_PF_0_KEY + profile_id*L3FE_FE_L3E_HS_PF_0_KEY_STRIDE);
		hash_tuple_sp_cfg[profile_id] = CA_NE_REG_READ(L3FE_FE_L3E_HS_PF_0_TPL_SP + profile_id*L3FE_FE_L3E_HS_PF_0_TPL_SP_STRIDE);
		hash_tuple_dp_cfg[profile_id] = CA_NE_REG_READ(L3FE_FE_L3E_HS_PF_0_TPL_DP + profile_id*L3FE_FE_L3E_HS_PF_0_TPL_DP_STRIDE);
		hash_tuple_sip_cfg[profile_id] = CA_NE_REG_READ(L3FE_FE_L3E_HS_PF_0_TPL_SIP + profile_id*L3FE_FE_L3E_HS_PF_0_TPL_SIP_STRIDE);
		hash_tuple_dip_cfg[profile_id] = CA_NE_REG_READ(L3FE_FE_L3E_HS_PF_0_TPL_DIP + profile_id*L3FE_FE_L3E_HS_PF_0_TPL_DIP_STRIDE);
	}
	return AAL_E_OK;
}

ca_status_t aal_hash_default_action_add(hash_default_action_entry_t *default_action, uint32_t *default_action_idx, uint32_t default_action_mask)
{
	int ret;
	L3FE_FE_L3E_HS_DEFAULT_ACTION_0_t action_val;
	ret = aal_entry_add(AAL_TABLE_HASH_DEFAULT_ACTION, default_action, default_action_idx);
	if ((ret != AAL_E_OK) && (ret != AAL_E_EXIST)) return ret;

	default_action_table.entry[*default_action_idx].local_data = default_action_mask;

	memset((void *) &action_val, 0, sizeof(action_val));
	action_val.bf.a_mask = default_action_mask;
	action_val.bf.fetch_sz = g_da_width;
	CA_NE_REG_WRITE(action_val.wrd, L3FE_FE_L3E_HS_DEFAULT_ACTION_0 + (*default_action_idx) * L3FE_FE_L3E_HS_DEFAULT_ACTION_0_STRIDE);
	return AAL_E_OK;
}

ca_status_t aal_hash_default_action_del(uint32_t default_action_idx)
{
	int ret;
	L3FE_FE_L3E_HS_DEFAULT_ACTION_0_t action_val;
	ret = aal_entry_del(AAL_TABLE_HASH_DEFAULT_ACTION, default_action_idx);
	if (ret != AAL_E_OK) return ret;

	default_action_table.entry[default_action_idx].local_data = 0;

	memset((void *) &action_val, 0, sizeof(action_val));
	CA_NE_REG_WRITE(action_val.wrd, L3FE_FE_L3E_HS_DEFAULT_ACTION_0 + default_action_idx * L3FE_FE_L3E_HS_DEFAULT_ACTION_0_STRIDE);
	return AAL_E_OK;
}



/***************************************************************************
 * Hash Profile
 ***************************************************************************/

/* Initialize the profile.
 * This must run after setting hash table size (aal_hash_hash_table_size_set).
 */
int aal_hash_profile_init(uint32_t profile_id, uint8_t EmpMiss_defAct_idx, uint8_t ageMiss_defAct_idx, uint32_t type0_action_mask, uint32_t type1_action_mask)
{
	L3FE_FE_L3E_HS_PROFILE0_INI_t profile_ini;
	L3FE_FE_L3E_HS_PROFILE0_TYPE0_ACTION_t profile_action;

	if(profile_id >= HASH_PROFILE_MAX )
	{
		printk("%s:%d profile_id=[%d] does not exist.\n", __func__, __LINE__, profile_id);
		return AAL_E_OUTRANGE;
	}

	// default action index configuration
	memset((void *) &profile_ini, 0, sizeof(profile_ini));
	profile_ini.bf.default_sel_0e = EmpMiss_defAct_idx;
	profile_ini.bf.default_sel_1e = EmpMiss_defAct_idx;
	profile_ini.bf.default_sel_0a = ageMiss_defAct_idx;
	profile_ini.bf.default_sel_1a = ageMiss_defAct_idx;
	CA_NE_REG_WRITE(profile_ini.wrd, L3FE_FE_L3E_HS_PROFILE0_INI + profile_id * L3FE_FE_L3E_HS_PROFILE0_INI_STRIDE);

	// type-0 fib configuration
	memset((void *) &profile_action, 0, sizeof(profile_action));
	profile_action.bf.a_mask = type0_action_mask;
	profile_action.bf.fetch_sz = g_ha_width;
	CA_NE_REG_WRITE(profile_action.wrd, L3FE_FE_L3E_HS_PROFILE0_TYPE0_ACTION
		+ profile_id * L3FE_FE_L3E_HS_PROFILE0_TYPE0_ACTION_STRIDE);

	// type-1 fib configuration
	memset((void *) &profile_action, 0, sizeof(profile_action));
	profile_action.bf.a_mask = type1_action_mask;
	profile_action.bf.fetch_sz = g_ha_width;
	CA_NE_REG_WRITE(profile_action.wrd, L3FE_FE_L3E_HS_PROFILE0_TYPE0_ACTION
		+ profile_id * L3FE_FE_L3E_HS_PROFILE0_TYPE0_ACTION_STRIDE + 4);

	aal_hash_key_selection(profile_id);

	return AAL_E_OK;
}

int aal_hash_profile_defAct_update(uint32_t profile_id, uint8_t EmpMiss_defAct_idx, uint8_t ageMiss_defAct_idx)
{
	L3FE_FE_L3E_HS_PROFILE0_INI_t profile_ini;

	if(profile_id >= HASH_PROFILE_MAX )
	{
		printk("%s:%d profile_id=[%d] does not exist.\n", __func__, __LINE__, profile_id);
		return AAL_E_OUTRANGE;
	}

	// default action index configuration
	profile_ini.wrd = CA_NE_REG_READ(L3FE_FE_L3E_HS_PROFILE0_INI + profile_id * L3FE_FE_L3E_HS_PROFILE0_INI_STRIDE);
	profile_ini.bf.default_sel_0e = EmpMiss_defAct_idx;
	profile_ini.bf.default_sel_1e = EmpMiss_defAct_idx;
	profile_ini.bf.default_sel_0a = ageMiss_defAct_idx;
	profile_ini.bf.default_sel_1a = ageMiss_defAct_idx;
	CA_NE_REG_WRITE(profile_ini.wrd, L3FE_FE_L3E_HS_PROFILE0_INI + profile_id * L3FE_FE_L3E_HS_PROFILE0_INI_STRIDE);
	return AAL_E_OK;
}


int aal_hash_profile_tuple_add(
	uint32_t profile_id,
	aal_hash_tuple_type_e tuple_type,
	uint8_t priority,
	aal_hash_mask_t hash_mask,
	uint8_t *mask_id,
	uint8_t *tuple_idx) {

	L3FE_FE_L3E_HS_PROFILE0_TUPLE0_t tuple;
	L3FE_FE_L3E_HS_PROFILE0_INI_t profile_ini;
	unsigned int tpl_num = 0;
	int ret;
	
	if(tuple_idx == NULL)
		return AAL_E_NULLPTR;
	
	memset((void *) &profile_ini, 0, sizeof(profile_ini));
	memset((void *) &tuple, 0, sizeof(tuple));

	if(profile_id >= HASH_PROFILE_MAX )
	{
		printk("%s:%d profile_id=[%d] does not exist.\n", __func__, __LINE__, profile_id);
		return AAL_E_OUTRANGE;
	}

	ret = aal_entry_add(AAL_TABLE_HASH_MASK_TBL, &hash_mask, mask_id);
	if ((ret != AAL_E_OK) && (ret != AAL_E_EXIST))
	{
		printk("%s:%d Hash mask add failed, ret = %d\n", __func__, __LINE__, ret);
		return ret;
	}

	profile_ini.wrd = CA_NE_REG_READ(L3FE_FE_L3E_HS_PROFILE0_INI + profile_id * L3FE_FE_L3E_HS_PROFILE0_INI_STRIDE);

	tpl_num = profile_ini.bf.tpl_num;
	DBG(printk("%s:%d Profile %d before adding: tpl_num = %d\n", __func__, __LINE__, profile_id, tpl_num));
	
	if(tpl_num == NUM_TUPLE) {
		printk("%s:%d Hash tuple is FULL. profile id = %d\n", __func__, __LINE__, profile_id);
		return AAL_E_TBLFULL;
	}

	/* add a tuple */
	tuple.bf.maskptr = (*mask_id) & 0x3f;
	tuple.bf.pri = priority & 0x7;
	tuple.bf.type = tuple_type & 0x1;
	CA_NE_REG_WRITE(tuple.wrd, L3FE_FE_L3E_HS_PROFILE0_TUPLE0 + profile_id * L3FE_FE_L3E_HS_PROFILE0_TUPLE0_STRIDE + tpl_num * 4);

	*tuple_idx = tpl_num;
	tpl_num++;

	DBG(printk("%s:%d Profile %d after adding: tpl_num = %d\n", __func__, __LINE__, profile_id, tpl_num));

	profile_ini.bf.tpl_num = tpl_num & 0xf;
	CA_NE_REG_WRITE(profile_ini.wrd, L3FE_FE_L3E_HS_PROFILE0_INI + profile_id * L3FE_FE_L3E_HS_PROFILE0_INI_STRIDE);

	return AAL_E_OK;
}

int aal_hash_profile_tuple_del(
	uint32_t profile_id,
	uint8_t tuple_idx) {

	L3FE_FE_L3E_HS_PROFILE0_TUPLE0_t tuple, tuple_tmp;
	L3FE_FE_L3E_HS_PROFILE0_INI_t profile_ini;
	unsigned int i, tpl_num = 0, prev_hw_tpl_idx = 0;

	if(tuple_idx >= NUM_TUPLE)
		return AAL_E_OUTRANGE;

	if(profile_id >= HASH_PROFILE_MAX )
	{
		printk("%s:%d profile_id=[%d] does not exist.\n", __func__, __LINE__, profile_id);
		return AAL_E_OUTRANGE;
	}

	memset((void *) &profile_ini, 0, sizeof(profile_ini));
	memset((void *) &tuple, 0, sizeof(tuple));


	profile_ini.wrd = CA_NE_REG_READ(L3FE_FE_L3E_HS_PROFILE0_INI + profile_id * L3FE_FE_L3E_HS_PROFILE0_INI_STRIDE);

	tpl_num = profile_ini.bf.tpl_num;
	DBG(printk("%s:%d Profile %d before deletion: tpl_num = %d\n", __func__, __LINE__, profile_id, tpl_num));

	if(tuple_idx >=  tpl_num) 
	{
		printk("%s:%d tuple of the profile does not exist. tuple_idx = %d\n", __func__, __LINE__, tuple_idx);
		return AAL_E_ENTRYNOTFOUND;
	} 
 
	for (i = (tuple_idx+1), prev_hw_tpl_idx = tuple_idx ; i < tpl_num; i++, prev_hw_tpl_idx++) {
		tuple_tmp.wrd = CA_NE_REG_READ(L3FE_FE_L3E_HS_PROFILE0_TUPLE0 + profile_id * L3FE_FE_L3E_HS_PROFILE0_TUPLE0_STRIDE + i * 4);
		/* copy the hw tuple entry to the front */
		CA_NE_REG_WRITE(tuple_tmp.wrd, L3FE_FE_L3E_HS_PROFILE0_TUPLE0 + profile_id * L3FE_FE_L3E_HS_PROFILE0_TUPLE0_STRIDE + prev_hw_tpl_idx * 4);
	}
	/* deleting hw tuple entry */
	CA_NE_REG_WRITE(tuple.wrd, L3FE_FE_L3E_HS_PROFILE0_TUPLE0 + profile_id * L3FE_FE_L3E_HS_PROFILE0_TUPLE0_STRIDE + prev_hw_tpl_idx * 4);

	/* decreasing profile tpl_num */
	tpl_num--;

	DBG(printk("%s:%d Profile %d after deletion: tpl_num = %d\n", __func__, __LINE__, profile_id, tpl_num));

	profile_ini.bf.tpl_num = tpl_num;
	CA_NE_REG_WRITE(profile_ini.wrd, L3FE_FE_L3E_HS_PROFILE0_INI + profile_id * L3FE_FE_L3E_HS_PROFILE0_INI_STRIDE);

	return AAL_E_OK;
}

/***************************************************************************
 * Hash Aging
 ***************************************************************************/

extern uint32_t l3fe_main_hash_action_cache_fib_count;


/* Set global aging time in seconds. */
int aal_hash_aging_timer_set(unsigned int time)
{
	uint64_t quotient;
	uint32_t remainder;
	struct ca_soc_data soc_data;

	L3FE_FE_L3E_HS_CACHE_AGE32_t cache_age_32;
	L3FE_FE_L3E_HS_CACHE_AGE10_t cache_age_10;
	uint64_t cache_unit_ticks; /* each tick is 256 clocks; see description of L3FE_FE_L3E_HS_CACHE_AGE32_t */

	if (time > g_max_aging_time) return AAL_E_OUTRANGE;

	if ((ca_soc_data_get(&soc_data) != 0) || (soc_data.core_clk == 0))
		soc_data.core_clk = 250000000; /* assume core clk 250MHz */

	g_aging_time = time;

#if 0
	/* ARM32 compiler calls __aeabi_uldivmod to divide 64-bit numbers, but Linux doesn't provide the function. */
	g_aging_granularity = (uint32_t) ((uint64_t) time * soc_data.core_clk / HASH_AGING_UNIT / HASH_AGING_START) & 0x3FFFFFFF;
#else
	ca_div((uint64_t) time * soc_data.core_clk, HASH_AGING_UNIT * HASH_AGING_START, &quotient, &remainder);
	g_aging_granularity = (uint32_t) quotient & 0x3FFFFFFF;
#endif
	DBG(printk("%s:%d time = 0x%x g_aging_granularity = 0x%x\n", __func__, __LINE__, time, g_aging_granularity));
	CA_NE_REG_WRITE(g_aging_granularity, L3FE_FE_L3E_HS_AGING_GRANULARITY);

	/* Update cache aging time if necessary because:
	 * 1. If cache aging time is much longer than hash aging time, cache hash entry may be not expired while hash entry is expired.
	 * 2. Total hash age interval is HASH_AGING_START, this may decrease 1 but cache hash age does not.
	 *    So for safe, cache_aging_time must not exceed hash_aging_time * (HASH_AGING_START - 1) / HASH_AGING_START.
	 *
	 * cache_aging_time_in_second = (1/core_clk)*CACHE_HASH_AGING_UNIT * L3FE_FE_L3E_HS_CACHE_AGE.ut * CFG_ID_L3FE_MAIN_HASH_ACTION_CACHE_FIB_COUNT * CACHE_HASH_AGING_START
	 */

	ca_div((uint64_t) time * soc_data.core_clk * (HASH_AGING_START - 1), HASH_AGING_START * CACHE_HASH_AGING_UNIT * CACHE_HASH_AGING_START * l3fe_main_hash_action_cache_fib_count, &quotient, &remainder);
	cache_unit_ticks = (quotient > 65535) ? 65535 : quotient;

	cache_age_10.bf.ut_t0 = cache_unit_ticks;
	cache_age_10.bf.ut_t1 = cache_unit_ticks;
	cache_age_32.bf.ut_t2 = cache_unit_ticks;
	cache_age_32.bf.ut_t3 = cache_unit_ticks;

	CA_NE_REG_WRITE(cache_age_10.wrd, L3FE_FE_L3E_HS_CACHE_AGE10);
	CA_NE_REG_WRITE(cache_age_32.wrd, L3FE_FE_L3E_HS_CACHE_AGE32);

	return AAL_E_OK;
}

/* Get global aging time in seconds.
 * it may not same as original input due to truncated calculation.
 */
int aal_hash_aging_timer_get(unsigned int *time)
{
	*time = g_aging_time;
	//*time = (uint32_t) ((uint64_t) g_aging_granularity * HASH_AGING_UNIT * HASH_AGING_START / soc_data.core_clk);

	return AAL_E_OK;
}

/* Get granularity from HW register; the unit is ticks. */
int aal_hash_current_granularity_get(unsigned int *granularity)
{
	*granularity = CA_NE_REG_READ(L3FE_FE_L3E_HS_AGING_GRANULARITY);
	return AAL_E_OK;
}

int aal_hash_age_set(aal_table_e table_id, unsigned int idx, unsigned int age)
{
	aal_table_t *table = NULL;
	aal_hash_age_t ages;
	unsigned int bucket, slot;
	unsigned int addr = 0;
	int i;
	
	if (table_id == AAL_TABLE_HASH_HASH_TBL) {
		table = &hash_tbl_table;
		bucket = (idx >> 5) & 0x7ff;
		slot = idx & 0x1f;
		addr |= bucket;
		addr |= (0 << 11); /* Hash Age Table */
	} else if (table_id == AAL_TABLE_HASH_OVERFLOW_TBL) {
		table = &overflow_tbl_table;
		bucket = (idx >> 5) & 0x7;
		slot = idx & 0x1f;
		addr |= bucket;
		addr |= (1 << 11); /* Overflow Age Table */
	} else {
		return AAL_E_OPNOTSUPP;
	}

	if (age > HASH_AGING_STATIC) return AAL_E_OUTRANGE;
	if (idx >= table->max_entry) return AAL_E_OUTRANGE;

	/* set addr to ACCESS reg, then read ages from DATA reg */

	addr |= 0 << 30; /* op is read */
	addr |= 1 << 31;
	DBG(printk("%s:%d addr=0x%08x, bucket=%u, slot=%u\n", __func__, __LINE__, addr, bucket, slot););
	CA_NE_REG_WRITE(addr, L3FE_FE_L3E_HS_HASH_AGE_MEM_ACCESS);

	i = 0;
	do {
		addr = CA_NE_REG_READ(L3FE_FE_L3E_HS_HASH_AGE_MEM_ACCESS);
	} while (((1 << 31) & addr) && (++i < TABLE_TRY_TIMEOUT));
	if (i >= TABLE_TRY_TIMEOUT)
		return AAL_E_ACCESSINCOMP;	/* ACCESS can't complete */

	/* slot 0~7 is in DATA reg 0, slot 8~15 is in DATA reg 1,
		slot 16~23 is in DATA reg 3, slot 24~31 is in DATA reg 4 */
	ages.wrd = CA_NE_REG_READ(L3FE_FE_L3E_HS_HASH_AGE_MEM_DATA0 - ((slot >> 3) << 2));
	DBG(printk("%s:%d ages.wrd = 0x%x \n", __func__, __LINE__, ages.wrd););
	/* update age into ages */
	switch (slot & 0x7) {
	case 0:
		ages.bf.slot_0 = age;
		break;

	case 1:
		ages.bf.slot_1 = age;
		break;

	case 2:
		ages.bf.slot_2 = age;
		break;

	case 3:
		ages.bf.slot_3 = age;
		break;

	case 4:
		ages.bf.slot_4 = age;
		break;

	case 5:
		ages.bf.slot_5 = age;
		break;

	case 6:
		ages.bf.slot_6 = age;
		break;

	case 7:
		ages.bf.slot_7 = age;
		break;
	};

	/* set addr to ACCESS reg, then write ages to DATA reg */

	/* slot 0~7 is in DATA reg 0, slot 8~15 is in DATA reg 1,
		slot 16~23 is in DATA reg 3, slot 24~31 is in DATA reg 4 */
	CA_NE_REG_WRITE(ages.wrd, L3FE_FE_L3E_HS_HASH_AGE_MEM_DATA0 - ((slot >> 3) << 2));
	DBG(printk("%s:%d ages.wrd = 0x%x \n", __func__, __LINE__, ages.wrd););
	addr |= 1 << 30; /* op is write */
	addr |= 1 << 31;

	CA_NE_REG_WRITE(addr, L3FE_FE_L3E_HS_HASH_AGE_MEM_ACCESS);

	i = 0;
	do {
		addr = CA_NE_REG_READ(L3FE_FE_L3E_HS_HASH_AGE_MEM_ACCESS);
	} while (((1 << 31) & addr) && (++i < TABLE_TRY_TIMEOUT));
	if (i >= TABLE_TRY_TIMEOUT)
		return AAL_E_ACCESSINCOMP;	/* ACCESS can't complete */

	return AAL_E_OK;
}

int aal_hash_age_get(aal_table_e table_id, unsigned int idx, unsigned int *age, unsigned int *time)
{
	aal_table_t *table = NULL;
	aal_hash_age_t ages;
	unsigned int granularity;
	unsigned int bucket, slot;
	unsigned int addr = 0;
	int i;

	uint64_t quotient;
	uint32_t remainder;
	struct ca_soc_data soc_data;

	if (table_id == AAL_TABLE_HASH_HASH_TBL) {
		table = &hash_tbl_table;
		bucket = (idx >> 5) & 0x7ff;
		slot = idx & 0x1f;
		addr |= bucket;
		addr |= (0 << 11); /* Hash Age Table */
	} else if (table_id == AAL_TABLE_HASH_OVERFLOW_TBL) {
		table = &overflow_tbl_table;
		bucket = (idx >> 5) & 0x1;
		slot = idx & 0x1f;
		addr |= bucket;
		addr |= (1 << 11); /* Overflow Age Table */
	} else {
		return AAL_E_OPNOTSUPP;
	}

	if (idx >= table->max_entry) return AAL_E_OUTRANGE;

	DBG(printk("%s:%d addr=0x%08x, bucket=%u, slot=%u\n", __func__, __LINE__, addr, bucket, slot););
	aal_hash_current_granularity_get(&granularity);


	/* set addr to ACCESS reg, then read ages from DATA reg */

	addr |= 0 << 30; // op is read
	addr |= 1 << 31;

	CA_NE_REG_WRITE(addr, L3FE_FE_L3E_HS_HASH_AGE_MEM_ACCESS);

	i = 0;
	do {
		addr = CA_NE_REG_READ(L3FE_FE_L3E_HS_HASH_AGE_MEM_ACCESS);
	} while (((1 << 31) & addr) && (++i < TABLE_TRY_TIMEOUT));
	if (i >= TABLE_TRY_TIMEOUT)
		return AAL_E_ACCESSINCOMP;	/* ACCESS can't complete */

	/* slot 0~7 is in DATA reg 0, slot 8~15 is in DATA reg 1,
		slot 16~23 is in DATA reg 3, slot 24~31 is in DATA reg 4 */
	ages.wrd = CA_NE_REG_READ(L3FE_FE_L3E_HS_HASH_AGE_MEM_DATA0 - ((slot >> 3) << 2));
	DBG(printk("%s:%d ages.wrd = 0x%x \n", __func__, __LINE__, ages.wrd););
	/* update age into ages */

	switch (slot & 0x7) {
	case 0:
		*age = ages.bf.slot_0;
		break;

	case 1:
		*age = ages.bf.slot_1;
		break;

	case 2:
		*age = ages.bf.slot_2;
		break;

	case 3:
		*age = ages.bf.slot_3;
		break;

	case 4:
		*age = ages.bf.slot_4;
		break;

	case 5:
		*age = ages.bf.slot_5;
		break;

	case 6:
		*age = ages.bf.slot_6;
		break;

	case 7:
		*age = ages.bf.slot_7;
		break;
	};

	/* calculate the time */

	if ((*age == HASH_AGING_STATIC) || (*age == HASH_AGING_INVALID)) {
		*time = 0;
	} else {
		if ((ca_soc_data_get(&soc_data) != 0) || (soc_data.core_clk == 0))
			soc_data.core_clk = 250000000; /* assume core clk 250MHz */

#if 0
		/* ARM32 compiler calls __aeabi_uldivmod to divide 64-bit numbers, but Linux doesn't provide the function. */
		*time = (uint32_t) ((uint64_t) ((*age - 1) * g_aging_granularity + granularity) * HASH_AGING_UNIT / soc_data.core_clk);
#else
		ca_div((uint64_t) ((*age - 1) * g_aging_granularity + granularity) * HASH_AGING_UNIT, soc_data.core_clk, &quotient, &remainder);
		*time = (uint32_t) quotient;
#endif
	}

	return AAL_E_OK;
}

// support read and clear; 32 entries as one group
int aal_hash_traffic_status_get(aal_table_e table_id, unsigned int idx, unsigned int *trfStatus)
{
	aal_table_t *table = NULL;
	aal_hash_age_t ages;
	unsigned int bucket, slot;
	unsigned int addr = 0;
	int i, j, ageValue;

	if (table_id == AAL_TABLE_HASH_HASH_TBL) {
		table = &hash_tbl_table;
		bucket = (idx >> 5) & 0x7ff;
		slot = idx & 0x1f;
		addr |= bucket;
		addr |= (0 << 11); /* Hash Age Table */
	} else if (table_id == AAL_TABLE_HASH_OVERFLOW_TBL) {
		table = &overflow_tbl_table;
		bucket = (idx >> 5) & 0x1;
		slot = idx & 0x1f;
		addr |= bucket;
		addr |= (1 << 11); /* Overflow Age Table */
	} else {
		return AAL_E_OPNOTSUPP;
	}

	if(slot!=0) return AAL_E_INVALID;		// treat each 32 entries as one group, only support input with the first one index of each group.

	if (idx >= table->max_entry) return AAL_E_OUTRANGE;

	*trfStatus = 0;		// init

	DBG(printk("%s:%d addr=0x%08x, bucket=%u, slot=%u\n", __func__, __LINE__, addr, bucket, slot););

	// ============ step1: read traffic status ============ 
	/* set addr to ACCESS reg, then read ages from DATA reg */

	addr |= 0 << 30; // op is read
	addr |= 1 << 31;

	CA_NE_REG_WRITE(addr, L3FE_FE_L3E_HS_HASH_AGE_MEM_ACCESS);

	i = 0;
	do {
		addr = CA_NE_REG_READ(L3FE_FE_L3E_HS_HASH_AGE_MEM_ACCESS);
	} while (((1 << 31) & addr) && (++i < TABLE_TRY_TIMEOUT));
	if (i >= TABLE_TRY_TIMEOUT)
		return AAL_E_ACCESSINCOMP;	/* ACCESS can't complete */

	/* slot 0~7 is in DATA reg 0, slot 8~15 is in DATA reg 1,
		slot 16~23 is in DATA reg 3, slot 24~31 is in DATA reg 4 */

	for(i = 0; i < 4; i++)		// data reg[i]
	{
		ages.wrd = CA_NE_REG_READ(L3FE_FE_L3E_HS_HASH_AGE_MEM_DATA0 - (i << 2));

		for(j = 0; j < 8; j++)	// slot[j]
		{
			switch (j) {
			case 0:
				ageValue = ages.bf.slot_0;
				ages.bf.slot_0 =  (ageValue == HASH_AGING_0)?HASH_AGING_0:HASH_AGING_1;		// clear
				break;

			case 1:
				ageValue = ages.bf.slot_1;
				ages.bf.slot_1 =  (ageValue == HASH_AGING_0)?HASH_AGING_0:HASH_AGING_1;		// clear
				break;

			case 2:
				ageValue = ages.bf.slot_2;
				ages.bf.slot_2 =  (ageValue == HASH_AGING_0)?HASH_AGING_0:HASH_AGING_1;		// clear
				break;

			case 3:
				ageValue = ages.bf.slot_3;
				ages.bf.slot_3 =  (ageValue == HASH_AGING_0)?HASH_AGING_0:HASH_AGING_1;		// clear
				break;

			case 4:
				ageValue = ages.bf.slot_4;
				ages.bf.slot_4 =  (ageValue == HASH_AGING_0)?HASH_AGING_0:HASH_AGING_1;		// clear
				break;

			case 5:
				ageValue = ages.bf.slot_5;
				ages.bf.slot_5 =  (ageValue == HASH_AGING_0)?HASH_AGING_0:HASH_AGING_1;		// clear
				break;

			case 6:
				ageValue = ages.bf.slot_6;
				ages.bf.slot_6 =  (ageValue == HASH_AGING_0)?HASH_AGING_0:HASH_AGING_1;		// clear
				break;

			case 7:
				ageValue = ages.bf.slot_7;
				ages.bf.slot_7 =  (ageValue == HASH_AGING_0)?HASH_AGING_0:HASH_AGING_1;		// clear
				break;
			};

			if(ageValue>HASH_AGING_1)				// active flow!
				*trfStatus |= ((0x1 << (i<<3))<<j);
		}
		CA_NE_REG_WRITE(ages.wrd, L3FE_FE_L3E_HS_HASH_AGE_MEM_DATA0 - (i << 2));
		DBG(printk("%s:%d ages.wrd = 0x%x \n", __func__, __LINE__, ages.wrd););
	}

	// ============  step2: clear traffic status ============ 
	/* set addr to ACCESS reg, then write ages to DATA reg */

	addr |= 1 << 30; /* op is write */
	addr |= 1 << 31;

	CA_NE_REG_WRITE(addr, L3FE_FE_L3E_HS_HASH_AGE_MEM_ACCESS);

	i = 0;
	do {
		addr = CA_NE_REG_READ(L3FE_FE_L3E_HS_HASH_AGE_MEM_ACCESS);
	} while (((1 << 31) & addr) && (++i < TABLE_TRY_TIMEOUT));
	if (i >= TABLE_TRY_TIMEOUT)
		return AAL_E_ACCESSINCOMP;	/* ACCESS can't complete */

	return AAL_E_OK;
}

/***************************************************************************
 * AAL table, 	L3FE_FE_L3E_HS_MASK_MEM_MASK for Mask Table
 ***************************************************************************/

int aal_mask_tbl_entry_add(aal_hash_mask_t *entry, unsigned int *rslt_idx)
{
	return __mask_tbl_entry_add(entry, rslt_idx);
}

int aal_mask_tbl_entry_del(unsigned int rslt_idx)
{
	return __mask_tbl_entry_del(rslt_idx);
}

static int __mask_tbl_entry_add(void *entry, unsigned int *rslt_idx)
{
	aal_table_t *table = &mask_tbl_table;
	int i, ret;
	aal_entry_t *p_entry;

	if ((entry == NULL) || (rslt_idx == NULL) || (table->entry == NULL)) return AAL_E_NULLPTR;

	/* search if entry exists already */

	for (i = 0; i < table->max_entry; i++) {
		p_entry = sw_entry_get(table, i);
		if ( (p_entry != NULL) && (p_entry->data != NULL) && (!memcmp(p_entry->data, entry, table->entry_size)) ) {
			*rslt_idx = i; // return the existing mask index
			atomic_inc(&table->entry[*rslt_idx].refcnt);
			return AAL_E_EXIST;
		}
	}

	/* search empty space for entry */

	for (i = 0; i < table->max_entry; i++) {
		if (table->entry[i].data == NULL) {
			table->entry[i].data = ca_zalloc_trace(table->entry_size, GFP_ATOMIC, true);
			if (table->entry[i].data == NULL) {
				return AAL_E_NOMEM;
			}

			memcpy(table->entry[i].data, entry, table->entry_size);
			atomic_set(&table->entry[i].refcnt, 1);
			table->used_entry++;
			*rslt_idx = i;

			/* set to HW */
			if ((ret = _hash_hw_entry_set(table, *rslt_idx)) != AAL_E_OK) {
				return ret;
			}

			break;
		}
	}

	return AAL_E_OK;
}

static int __mask_tbl_entry_del(unsigned int idx)
{
	aal_table_t *table = &mask_tbl_table;
	int ret;

	if (idx >= table->max_entry) return AAL_E_OUTRANGE;
	if ((table->entry == NULL) || (table->entry[idx].data == NULL)) return AAL_E_ENTRYNOTFOUND;

	if (atomic_dec_and_test(&table->entry[idx].refcnt)) {
		if (table->entry[idx].data != NULL)
			ca_free_trace(table->entry[idx].data);
		table->entry[idx].data = NULL;
		table->used_entry--;

		/* clear HW */
		if ((ret = __hash_hw_entry_clear(table, idx)) != AAL_E_OK) {
			return ret;
		}
	}

	return AAL_E_OK;
}

static int __mask_tbl_entry_set(unsigned int idx, void *entry)
{
	aal_table_t *table = &mask_tbl_table;
	int ret;

	if (idx >= table->max_entry) return AAL_E_OUTRANGE;
	if (entry == NULL) return AAL_E_NULLPTR;
	if ((table->entry == NULL) || (table->entry[idx].data == NULL)) return AAL_E_ENTRYNOTFOUND;

	memcpy(table->entry[idx].data, entry, table->entry_size);

	/* set to HW */
	if ((ret = _hash_hw_entry_set(table, idx)) != AAL_E_OK) {
		return ret;
	}

	return AAL_E_OK;
}

static int __mask_tbl_entry_get(void *entry, unsigned int *rslt_idx)
{
	aal_table_t *table = &mask_tbl_table;
	unsigned int i, remaining_used = table->used_entry;

	if ((entry == NULL) || (rslt_idx == NULL)) return AAL_E_NULLPTR;
	if (table->entry == NULL) return AAL_E_ENTRYNOTFOUND;

	for (i = 0; i < table->max_entry; i++) {
		if (remaining_used == 0) {
			return AAL_E_ENTRYNOTFOUND;
		}

		if (table->entry[i].data != NULL) {
			remaining_used--;

			if (!memcmp(table->entry[i].data, entry, table->entry_size)) {
				*rslt_idx = i;
				return AAL_E_OK;
			}
		}
	}

	return AAL_E_ENTRYNOTFOUND;
}

static int __mask_tbl_entry_get_by_idx(unsigned int idx, void *entry)
{
	aal_table_t *table = &mask_tbl_table;

	DBG(printk("%s:%d entry pointer: 0x%p , index: %d\n", __func__, __LINE__, entry, idx));
	DBG(printk("%s:%d table->entry pointer: 0x%p \n", __func__, __LINE__, table->entry));
	if (entry == NULL) return AAL_E_NULLPTR;
	if (idx >= table->max_entry) return AAL_E_OUTRANGE;
	if ((table->entry == NULL) || (table->entry[idx].data == NULL)) return AAL_E_ENTRYNOTFOUND;

	memcpy(entry, table->entry[idx].data, table->entry_size);

	return AAL_E_OK;
}

static int __mask_tbl_table_flush(void)
{
	int i, ret;

	for (i = 0; i < mask_tbl_table.max_entry; i++) {
		ret = aal_entry_del(AAL_TABLE_HASH_MASK_TBL, i);
		if ((ret != AAL_E_OK) && (ret != AAL_E_ENTRYNOTFOUND))
			return ret;
	}

	return AAL_E_OK;
}

static int __mask_tbl_get_avail_count(void)
{
	return generic_get_avail_count(&mask_tbl_table);
}

static void __mask_tbl_entry_print(unsigned int start_idx, int count)
{
	aal_table_t *table = &mask_tbl_table;
	aal_hash_mask_t entry;
	int end_idx;
	int i, ret;
	unsigned int refcnt;

	if (start_idx >= table->max_entry) {
		printk(KERN_ERR "%s: Out of range! Max is %u, but start_idx is %u.\n", __func__, table->max_entry, start_idx);
		return;
	}

	if ((count < 0) || (start_idx + count > table->max_entry)) {
		end_idx = table->max_entry;
	} else {
		end_idx = start_idx + count;
	}

	printk(KERN_INFO "|===== Hash Mask Table ==================================================|\n");

	for (i = start_idx; i < end_idx; i++) {
		if (ca_aal_table_sw_cache) {
			ret = aal_entry_get_by_idx(AAL_TABLE_HASH_MASK_TBL, i, (void *) &entry);
		} else {
			ret = __hash_hw_entry_get(&mask_tbl_table, i, &entry);
		}
		if ((ret == AAL_E_ENTRYNOTRSVD) || (ret == AAL_E_ENTRYNOTFOUND) || (ret == AAL_E_NULLPTR)) {
			printk(KERN_INFO "| index %04d | NOT USED\n", i);
			printk(KERN_INFO "|------------------------------------------------------------------|\n");
		} else {
			refcnt = atomic_read(&table->entry[i].refcnt);
			printk(KERN_INFO "| index %04d | ref count %d\n", i, refcnt);

			printk(KERN_INFO "  Hash Control:\n");
			printk(KERN_INFO "    table_id %x, hkey_id %x, ctrl_set_id %x\n", entry.table_id, entry.hkey_id, entry.ctrl_set_id);

			printk(KERN_INFO "  Source Port ID\n");
			printk(KERN_INFO "    lspid %x, orig_lspid %x, mc_idx_vld %x\n", entry.lspid, entry.orig_lspid, entry.mc_idx_vld);

			printk(KERN_INFO "  Dest Port ID\n");
			printk(KERN_INFO "    mc %x, mcgid %03x\n", entry.mc, entry.mcgid);

			printk(KERN_INFO "  COS:\n");
			printk(KERN_INFO "    cos %x\n", entry.cos);

			printk(KERN_INFO "POL ID:\n");
			printk(KERN_INFO "  pol_id %d, pol_grp_id %d, qos_premark %d\n", entry.pol_id, entry.pol_grp_id, entry.qos_premark);

			printk(KERN_INFO "  MDATA:\n");
			printk(KERN_INFO "    mdata %016llx\n", entry.mdata);

			printk(KERN_INFO "  Special Packet:\n");
			printk(KERN_INFO "    spcl_pkt_enc %x, spcl_pkt_hdr_mtch %02x\n", entry.spcl_pkt_enc, entry.spcl_pkt_hdr_mtch);

			printk(KERN_INFO "  L2:\n");
			printk(KERN_INFO "    mac_da %02x, mac_da_an_sel %x, mac_da_ip_mc %x\n",
				entry.mac_da, entry.mac_da_an_sel, entry.mac_da_ip_mc);
			printk(KERN_INFO "    mac_da_rng %x, mac_da_rsvd %x\n", entry.mac_da_rng, entry.mac_da_rsvd);
			printk(KERN_INFO "    mac_sa %02x\n", entry.mac_sa);
			printk(KERN_INFO "    ethertype %x, ethertype_enc %x\n", entry.ethertype, entry.ethertype_enc);

			printk(KERN_INFO "  L2 Format:\n");
			printk(KERN_INFO "    len_encoded %x, pktlen_rng_match_vec %x, llc_snap %x, llc_type_enc %x\n",
				entry.len_encoded, entry.pktlen_rng_match_vec, entry.llc_snap, entry.llc_type_enc);

			printk(KERN_INFO "  VLAN:\n");
			printk(KERN_INFO "    vlan_cnt %x\n", entry.vlan_cnt);
			printk(KERN_INFO "    top_tpid_enc %x, top_vid %x, top_8021p %x, top_dei %x\n",
				entry.top_tpid_enc, entry.top_vid, entry.top_8021p, entry.top_dei);
			printk(KERN_INFO "    inner_tpid_enc %x, inner_vid %x, inner_8021p %x, inner_dei%x\n",
				entry.inner_tpid_enc, entry.inner_vid, entry.inner_8021p, entry.inner_dei);

			printk(KERN_INFO "  PPP / PPPoE:\n");
			printk(KERN_INFO "    pppoe_type %x, pppoe_code_enc %x, pppoe_session_id %x, ppp_protocol_enc %x\n",
				entry.pppoe_type, entry.pppoe_code_enc, entry.pppoe_session_id, entry.ppp_protocol_enc);

			printk(KERN_INFO "  L3:\n");
			printk(KERN_INFO "    ip_vld %x, ip_ver %x, ip_dscp %02x, ip_ecn %x\n",
				entry.ip_vld, entry.ip_ver, entry.ip_dscp, entry.ip_ecn);
			printk(KERN_INFO "    ip_protocol %x, ip_l4_type %x, \n", entry.ip_protocol, entry.ip_l4_type);
			printk(KERN_INFO "    ip_sa %03x, ip_da %03x\n", entry.ip_sa, entry.ip_da);
			printk(KERN_INFO "    ipv6_flow_lbl %x, ip_ttl %x, ip_options %x, ip_fragment_flag %x\n",
				entry.ipv6_flow_lbl, entry.ip_ttl, entry.ip_options, entry.ip_fragment_flag);
			printk(KERN_INFO "    ipv6_hbh %x, ipv6_rh %x, ipv6_doh %x\n", entry.ipv6_hbh, entry.ipv6_rh, entry.ipv6_doh);
			printk(KERN_INFO "    icmp_vld %x, icmp_type %x\n", entry.icmp_vld, entry.icmp_type);
			printk(KERN_INFO "    spi_vld %x, spi %x\n", entry.spi_vld, entry.spi);
			printk(KERN_INFO "    l3_chksum_err %x\n", entry.l3_chksum_err);

			printk(KERN_INFO "  L4:\n");
			printk(KERN_INFO "    l4_sp_exact_range %05x, l4_dp_exact_range %05x\n", entry.l4_sp_exact_range, entry.l4_dp_exact_range);
			printk(KERN_INFO "    tcp_rdp_ctrl %03x, l4_chksum_zero %x\n", entry.tcp_rdp_ctrl, entry.l4_chksum_zero);
			printk(KERN_INFO "|------------------------------------------------------------------|\n");

			cond_resched();
		}
	}
}

static aal_table_t mask_tbl_table = {
	.table_id = AAL_TABLE_HASH_MASK_TBL,
	.table_name = "HashEngine Mask Table",
	.max_entry = HASH_MASK_TBL_ENTRY_MAX,
	.used_entry = 0,
	.curr_ptr = 0,
	.entry_size = sizeof(aal_hash_mask_t),
	.access_reg = L3FE_FE_L3E_HS_MASK_MEM_ACCESS,
	.data_reg_num = 4,
	.op = {
		.entry_add = __mask_tbl_entry_add,
		.entry_add_by_idx = NULL,
		.entry_del = __mask_tbl_entry_del,
		.entry_set = __mask_tbl_entry_set,
		.entry_get = __mask_tbl_entry_get,
		.entry_get_by_idx = __mask_tbl_entry_get_by_idx,
		.table_flush = __mask_tbl_table_flush,
		.get_avail_count = __mask_tbl_get_avail_count,
		.entry_print = __mask_tbl_entry_print,
	},
};


/***************************************************************************
 * AAL table, FE_L3E_HS_IND_X for Hash Table
 ***************************************************************************/

static aal_table_t hash_tbl_table;

ca_status_t aal_hash_action_update (
	CA_IN	ca_device_id_t		device_id,
	CA_IN	aal_hash_action_t	*hash_action,
	CA_IN	aal_hash_tuple_type_e	hash_type,
	CA_IN	uint32_t		mask_id,
	CA_IN	uint32_t		profile_id,
	CA_OUT	uint32_t		hash_idx) {

	unsigned int hash_index;
	uint32_t act_grp;
	int ret;
	ca_status_t ret2;
	aal_hash_key_t *tmp_hash_key = NULL;
	aal_hash_mask_t mask_entry;
	hash_hash_action_entry_t hash_action_entry;

	// return if invalid
	if ((ret = aal_hashtbl_hash_key_get(hash_idx, &tmp_hash_key)) != AAL_E_OK) {
		DBG(printk(KERN_INFO "Can not get hash_key, index=%u.\n", hash_idx));
		return ret;
	}

	if(hash_type == TUPLE_TYPE_TYPE0)
	{
		if(hash_flow_naptv6_support_mode)
			act_grp = ACTGRP_HASH_TYPE0_FLOW_NAPTV6_MODE; // 8277C, all hash profile have the same action group
		else
			act_grp = ACTGRP_HASH_TYPE0_FLOW_NORNAL_MODE; // 8277C, all hash profile have the same action group
	}
	else if(hash_type == TUPLE_TYPE_TYPE1)
	{
		ret2 = CA_E_NOT_SUPPORT;
		printk("%s:%d not support type 1 hash tuple now.\n", __func__, __LINE__);
		goto _error_hash_add;
	}
	else
	{
		ret2 = CA_E_NOT_SUPPORT;
		printk("%s:%d unknown hash tuple type.\n", __func__, __LINE__);
		goto _error_hash_add;
	}
		

	/* get action group */
	ret = hash_action_group_check(hash_action, act_grp);
	if (ret != AAL_E_OK) {
		ret2 = CA_E_CONFLICT;
		goto _error_hash_add;
	}

	/* set chk_msk_ptr to avoid double check fail */
	if (act_grp & ACTION_GROUP_19) {
		hash_action->chk_msk_ptr = mask_id;
		hash_action->cache_ctrl = (hash_type == TUPLE_TYPE_TYPE1) ? 2 : 1;
	}
	
	if (act_grp & ACTION_GROUP_20) {
		hash_action->chk_msk_ptr1 = mask_id;
		hash_action->cache_ctrl1 = (hash_type == TUPLE_TYPE_TYPE1) ? 2 : 1;
	}

	ret = convert_to_hash_action_entry(act_grp, hash_action, &hash_action_entry);
	if (ret != AAL_E_OK) {
		DBG(printk("%s:%d Convert to hash action entry fail, error_code = %d\n", __func__, __LINE__, ret));
		ret2 = CA_E_NOT_SUPPORT;
		goto _error_hash_add;
	}
	DBG(hash_action_dump(act_grp, &hash_action_entry));

//	ret = __mask_tbl_entry_get_by_idx(mask_id, &mask_entry);
	ret = aal_entry_get_by_idx(AAL_TABLE_HASH_MASK_TBL, mask_id, &mask_entry);
	if (ret != AAL_E_OK) {
		printk("%s:%d Fail to get mask id =%d, error_code = %d\n",
			__func__, __LINE__, mask_id, ret);
		return CA_E_ERROR;
	}

	DBG(__mask_tbl_entry_print(mask_id, 1));


	if (hash_idx & HASH_HASH_IDX_OVERFLOW_FLAG) {
		/* in Overflow Table */
		hash_index = hash_idx & HASH_HASH_IDX_MASK;

		/* update hash action to Overflow Action Table */
		ret = aal_entry_add_by_idx(AAL_TABLE_HASH_OVERFLOW_ACTION, &hash_action_entry, hash_index);
		if (ret != AAL_E_OK) {
			aal_entry_del(AAL_TABLE_HASH_OVERFLOW_TBL, hash_index);
			ret2 = CA_E_INTERNAL;
			goto _error_hash_add;
		}

		overflow_action_table.entry[hash_index].local_data = act_grp;

	} else {
		/* in Hash Table */
		aal_hash_value_t hash_entry;
		memset((void *) &hash_entry, 0, sizeof(hash_entry));

		hash_index = hash_idx;
		ret = aal_entry_get_by_idx(AAL_TABLE_HASH_HASH_TBL, hash_index, (void *) &hash_entry);
		if(ret != AAL_E_OK) {
			printk("%s:%d __hash_tbl_entry_get_by_idx is failed. ret=%d\n", __func__, __LINE__, ret);
			return ret;
		}

		/* update hash action to Hash Action Table */
		ret = aal_entry_add_by_idx(AAL_TABLE_HASH_HASH_ACTION, &hash_action_entry, hash_index);
		if (ret != AAL_E_OK) {
			aal_entry_del(AAL_TABLE_HASH_HASH_TBL, hash_index);
			ret2 = CA_E_INTERNAL;
			goto _error_hash_add;
		}

		hash_action_table.entry[hash_index].local_data = act_grp;

		if(cache_hash_enabled)
		{
			ret = aal_hash_cache_invalidate(hash_index, hash_entry.crc16);
			if (ret != AAL_E_OK)
				DBG(printk("%s:%d aal_hash_cache_invalidate() error_code=%d\n", __func__, __LINE__, ret));
		}

	}

	return CA_E_OK;
	
_error_hash_add:
	if (tmp_hash_key != NULL)
		ca_free_trace(tmp_hash_key);

	return ret2;
}

ca_status_t aal_hash_value_cal(
CA_IN	ca_device_id_t		device_id,
CA_IN	aal_hash_key_t		*hash_key,
CA_IN	ca_uint32_t 	mask_id,
CA_IN	uint32_t		profile_id,
CA_OUT aal_hash_value_t *hash_value)
{
	aal_hash_mask_t mask_entry;

	int ret;

	if (hash_key == NULL || hash_value == NULL)
		return CA_E_PARAM;

	memset(hash_value, 0, sizeof(aal_hash_value_t));
	memset(&mask_entry, 0, sizeof(mask_entry));

	ret = aal_entry_get_by_idx(AAL_TABLE_HASH_MASK_TBL, mask_id, &mask_entry);
	if (ret != AAL_E_OK) {
		printk("%s:%d Fail to get mask id =%d, error_code = %d\n",
			__func__, __LINE__, mask_id, ret);
		return CA_E_ERROR;
	}

	DBG(__mask_tbl_entry_print(mask_id, 1));

#if 1 //can not be removed, or it will cause hash miss
	// follow 8277/8277B aal_hash_add(): set ctrl_set_id and table_id
	hash_key->ctrl_set_id = profile_id;
	hash_key->table_id = L3_HASH_ENGINE;
#endif

	/* calculate hash value */
	ret = hash_value_calculate(hash_key, &mask_entry, hash_value);
	if (ret != AAL_E_OK) {
		printk("%s:%d error_code = %d\n", __func__, __LINE__, ret);
		return CA_E_ERROR;
	}

	DBG(printk("%s:%d hash_value.crc32 = 0x%x\n", __func__, __LINE__, hash_value->crc32));
	DBG(printk("%s:%d hash_value.crc16 = 0x%x\n", __func__, __LINE__, hash_value->crc16));
	DBG(printk("%s:%d hash_value.xor32 = 0x%x\n", __func__, __LINE__, hash_value->xor32));

	return CA_E_OK;
}

ca_status_t aal_hash_add_with_no_crc_calulate (
CA_IN	ca_device_id_t		device_id,
CA_IN	aal_hash_key_t		*hash_key,
CA_IN	aal_hash_value_t	hash_value,
CA_IN	bool				if_hash_value_xor32_val,
CA_IN	aal_hash_action_t	*hash_action,
CA_IN	aal_hash_tuple_type_e	hash_type,
CA_IN	aal_hash_aging_e	hash_age,
CA_IN	uint32_t		mask_id,
CA_IN	uint32_t		profile_id,
CA_OUT	uint32_t		*hash_idx)
{
	hash_hash_action_entry_t hash_action_entry;
	uint32_t act_grp;
	aal_hash_key_t *tmp_hash_key = NULL;

	int ret;
	ca_status_t ret2 = CA_E_OK;
	int overflow = false;

	if (hash_key == NULL || hash_action == NULL || hash_idx == NULL)
		return CA_E_ERROR;

	memset(&hash_action_entry, 0, sizeof(hash_action_entry));

	/* Note. Hash key here is just for aal hash entry SW info.
	   The setting of the following fields should also be set when calculating CRC16/CRC32*/
	{
#if 1 //can not be removed, or it will cause hash miss
		// follow aal_hash_add() 8277/8277B: set ctrl_set_id and table_id
		hash_key->ctrl_set_id = profile_id;
		hash_key->table_id = L3_HASH_ENGINE;
#endif
	}

	if(hash_type == TUPLE_TYPE_TYPE0)
	{
		if(hash_flow_naptv6_support_mode)
			act_grp = ACTGRP_HASH_TYPE0_FLOW_NAPTV6_MODE; // 8277C, all hash profile have the same action group
		else
			act_grp = ACTGRP_HASH_TYPE0_FLOW_NORNAL_MODE; // 8277C, all hash profile have the same action group
	}
	else if(hash_type == TUPLE_TYPE_TYPE1)
	{
		ret2 = CA_E_NOT_SUPPORT;
		printk("%s:%d not support type 1 hash tuple now.\n", __func__, __LINE__);
		goto _error_hash_add;
	}
	else
	{
		ret2 = CA_E_NOT_SUPPORT;
		printk("%s:%d unknown hash tuple type.\n", __func__, __LINE__);
		goto _error_hash_add;
	}
		

	/* get action group */
	ret = hash_action_group_check(hash_action, act_grp);
	if (ret != AAL_E_OK) {
		ret2 = CA_E_CONFLICT;
		goto _error_hash_add;
	}

	/* set chk_msk_ptr to avoid double check fail */
	if (act_grp & ACTION_GROUP_19) {
		hash_action->chk_msk_ptr = mask_id;
		hash_action->cache_ctrl = (hash_type == TUPLE_TYPE_TYPE1) ? 2 : 1;
	}

	if (act_grp & ACTION_GROUP_20) {
		hash_action->chk_msk_ptr1 = mask_id;
		hash_action->cache_ctrl1 = (hash_type == TUPLE_TYPE_TYPE1) ? 2 : 1;
	}

	if (act_grp & ACTION_GROUP_21) {
		if(!if_hash_value_xor32_val)
		{
			//fib[20].chk_hash_val need hash xor32 info
			ret2 = CA_E_NOT_SUPPORT;
			printk("%s:%d no xor32 info bit fib[21] is enabled.\n", __func__, __LINE__);
			goto _error_hash_add;
		}
		hash_action->chk_hash_vld = 1;
		hash_action->chk_hash_val = ((hash_value.xor32 & 0xFFFF0000)>>16) | ((hash_value.xor32 & 0x0000FFFF)<<16);
		//hash_action->chk_hash_val = hash_value.xor32; 
		DBG(printk("%s:%d hash_value.xor32 = 0x%x\n", __func__, __LINE__, hash_action->chk_hash_val));
	}

	ret = convert_to_hash_action_entry(act_grp, hash_action, &hash_action_entry);
	if (ret != AAL_E_OK) {
		DBG(printk("%s:%d Convert to hash action entry fail, error_code = %d\n", __func__, __LINE__, ret));
		ret2 = CA_E_NOT_SUPPORT;
		goto _error_hash_add;
	}
	DBG(hash_action_dump(act_grp, &hash_action_entry));

	if ((tmp_hash_key = ca_malloc_trace(sizeof(aal_hash_key_t), GFP_ATOMIC, true)) == NULL) {
		printk(KERN_ERR "%s: Fail to allocate memory.\n", __func__);
		return AAL_E_NOMEM;
	}
	memcpy(tmp_hash_key, hash_key, sizeof(aal_hash_key_t));

	/* add hash value to Hash Table */
	ret = aal_entry_add(AAL_TABLE_HASH_HASH_TBL, &hash_value, hash_idx);
	if (ret != AAL_E_OK) {
		if (ret == AAL_E_TBLFULL) {
			/* add to Overflow Table */
			aal_overflow_hash_t overflow_hash;
			memset((void *)&overflow_hash, 0, sizeof(aal_overflow_hash_t));
			overflow_hash.crc32 = hash_value.crc32;
			overflow_hash.crc16 = hash_value.crc16;
			overflow_hash.profile = profile_id;
			overflow = true;
			ret = aal_entry_add(AAL_TABLE_HASH_OVERFLOW_TBL, (void *)&overflow_hash, hash_idx);
			if (ret != AAL_E_OK) {
				DBG(printk("%s:%d Overflow table error_code = %d\n", __func__, __LINE__, ret));
				if (ret == AAL_E_TBLFULL) {
					DBG(hash_key_dump(hash_key));
					ret2 = CA_E_FULL;
				} else if (ret == AAL_E_EXIST) {
					ret2 = CA_E_EXISTS;
					ret = aal_hash_age_set(AAL_TABLE_HASH_OVERFLOW_TBL, *hash_idx, hash_age);
					if (ret != AAL_E_OK)
						DBG(printk("%s:%d Fail to set age for overflow hash entry index %d\n", __func__, __LINE__, *hash_idx));
					*hash_idx = *hash_idx | HASH_HASH_IDX_OVERFLOW_FLAG;
				} else {
					/* unexpected error */
					ret2 = CA_E_ERROR;
				}
				goto _error_hash_add;
			}
		} else if (ret == AAL_E_EXIST) {
			DBG(printk("%s:%d Main Hash table CA_E_EXISTS error_code = %d\n", __func__, __LINE__, ret));
			ret2 = CA_E_EXISTS;
			ret = aal_hash_age_set(AAL_TABLE_HASH_HASH_TBL, *hash_idx, hash_age);
			if (ret != AAL_E_OK)
				DBG(printk("%s:%d Fail to set age for hash entry index %d\n", __func__, __LINE__, *hash_idx));
			goto _error_hash_add;
		} else {
			printk("%s:%d Main Hash table CA_E_ERROR error_code = %d\n", __func__, __LINE__, ret);
			/* unexpected error */
			ret2 = CA_E_ERROR;
			goto _error_hash_add;
		}
	}

	if (overflow == false) {

		/* add hash action to Hash Action Table */
		ret = aal_entry_add_by_idx(AAL_TABLE_HASH_HASH_ACTION, &hash_action_entry, *hash_idx);
		if (ret != AAL_E_OK) {
			aal_entry_del(AAL_TABLE_HASH_HASH_TBL, *hash_idx);
			ret2 = CA_E_INTERNAL;
			goto _error_hash_add;
		}

		hash_action_table.entry[*hash_idx].local_data = act_grp;

		/* set age to enable the hash entry in Hash Table */
		ret = aal_hash_age_set(AAL_TABLE_HASH_HASH_TBL, *hash_idx, hash_age);
		if (ret != AAL_E_OK) {
			aal_entry_del(AAL_TABLE_HASH_HASH_ACTION, *hash_idx);
			aal_entry_del(AAL_TABLE_HASH_HASH_TBL, *hash_idx);
			ret2 = CA_E_INTERNAL;
			goto _error_hash_add;
		}

		ret = aal_hashtbl_hash_key_set(*hash_idx, tmp_hash_key);
		if (ret != AAL_E_OK) {
			printk(KERN_ERR "%s: Fail to set hash_key %p to hash index %u. (ret %d)\n", __func__, tmp_hash_key, *hash_idx, ret);
			aal_entry_del(AAL_TABLE_HASH_HASH_ACTION, *hash_idx);
			aal_entry_del(AAL_TABLE_HASH_HASH_TBL, *hash_idx);
			goto _error_hash_add;
		}

	} else { /* overflow case */

		/* add hash action to Overflow Action Table */
		ret = aal_entry_add_by_idx(AAL_TABLE_HASH_OVERFLOW_ACTION, &hash_action_entry, *hash_idx);
		if (ret != AAL_E_OK) {
			aal_entry_del(AAL_TABLE_HASH_OVERFLOW_TBL, *hash_idx);
			ret2 = CA_E_INTERNAL;
			goto _error_hash_add;
		}

		overflow_action_table.entry[*hash_idx].local_data = act_grp;

		/* set age to enable the hash entry in Overflow Table */
		ret = aal_hash_age_set(AAL_TABLE_HASH_OVERFLOW_TBL, *hash_idx, hash_age);
		if (ret != AAL_E_OK) {
			aal_entry_del(AAL_TABLE_HASH_OVERFLOW_ACTION, *hash_idx);
			aal_entry_del(AAL_TABLE_HASH_OVERFLOW_TBL, *hash_idx);
			ret2 = CA_E_INTERNAL;
			goto _error_hash_add;
		}

		*hash_idx = *hash_idx | HASH_HASH_IDX_OVERFLOW_FLAG;

		ret = aal_hashtbl_hash_key_set(*hash_idx, tmp_hash_key);
		if (ret != AAL_E_OK) {
			printk(KERN_ERR "%s: Fail to set hash_key %p to hash index %u. (ret %d)\n", __func__, tmp_hash_key, *hash_idx, ret);
			aal_entry_del(AAL_TABLE_HASH_OVERFLOW_ACTION, (*hash_idx & HASH_HASH_IDX_MASK));
			aal_entry_del(AAL_TABLE_HASH_OVERFLOW_TBL, (*hash_idx & HASH_HASH_IDX_MASK));
			ret2 = CA_E_INTERNAL;
			goto _error_hash_add;
		}
	}

	if (overflow == true) {
		DBG(printk(KERN_INFO "Hash is added to Overflow Table / Overflow Action Table, index=%u.\n", *hash_idx));
	} else {
		DBG(printk(KERN_INFO "Hash is added to Hash Table / Action Table, index=%u.\n", *hash_idx));
	}

	return CA_E_OK;

_error_hash_add:
	if (tmp_hash_key != NULL)
		ca_free_trace(tmp_hash_key);

	return ret2;
}


ca_status_t aal_hash_add (
CA_IN	ca_device_id_t		device_id,
CA_IN	aal_hash_key_t		*hash_key,
CA_IN	aal_hash_action_t	*hash_action,
CA_IN	aal_hash_tuple_type_e	hash_type,
CA_IN	aal_hash_aging_e	hash_age,
CA_IN	uint32_t		mask_id,
CA_IN	uint32_t		profile_id,
CA_OUT	uint32_t		*hash_idx) {
	int ret;
	aal_hash_value_t hash_value;

	ret = aal_hash_value_cal(device_id, hash_key, mask_id, profile_id, &hash_value);
	if(ret)
	{
		printk("%s:%d error_code = %d\n", __func__, __LINE__, ret);
		return ret;
	}
	return aal_hash_add_with_no_crc_calulate(device_id, hash_key, hash_value, TRUE, hash_action, hash_type, hash_age, mask_id, profile_id, hash_idx);
}

ca_status_t aal_hash_add_with_no_crc_calulate_by_idx (
CA_IN	ca_device_id_t		device_id,
CA_IN	aal_hash_key_t		*hash_key,
CA_IN	aal_hash_value_t	hash_value,
CA_IN	bool				if_hash_value_xor32_val,
CA_IN	aal_hash_action_t	*hash_action,
CA_IN	aal_hash_tuple_type_e	hash_type,
CA_IN	aal_hash_aging_e	hash_age,
CA_IN	uint32_t		mask_id,
CA_IN	uint32_t		profile_id,
CA_OUT	uint32_t		hash_idx)
{
	hash_hash_action_entry_t hash_action_entry;
	uint32_t act_grp;
	aal_hash_key_t *tmp_hash_key = NULL;
	int ret;
	ca_status_t ret2 = CA_E_OK;


	if (hash_key == NULL || hash_action == NULL)
		return CA_E_ERROR;

	memset(&hash_action_entry, 0, sizeof(hash_action_entry));

	/* Note. Hash key here is just for aal hash entry SW info.
	   The setting of the following fields should also be set when calculating CRC16/CRC32*/
	{
#if 1 //can not be removed, or it will cause hash miss
		// follow aal_hash_add() 8277/8277B: set ctrl_set_id and table_id
		hash_key->ctrl_set_id = profile_id;
		hash_key->table_id = L3_HASH_ENGINE;
#endif
	}

	if(hash_type == TUPLE_TYPE_TYPE0)
	{
		if(hash_flow_naptv6_support_mode)
			act_grp = ACTGRP_HASH_TYPE0_FLOW_NAPTV6_MODE; // 8277C, all hash profile have the same action group
		else
			act_grp = ACTGRP_HASH_TYPE0_FLOW_NORNAL_MODE; // 8277C, all hash profile have the same action group
	}
	else if(hash_type == TUPLE_TYPE_TYPE1)
	{
		ret2 = CA_E_NOT_SUPPORT;
		printk("%s:%d not support type 1 hash tuple now.\n", __func__, __LINE__);
		goto _error_hash_add;
	}
	else
	{
		ret2 = CA_E_NOT_SUPPORT;
		printk("%s:%d unknown hash tuple type.\n", __func__, __LINE__);
		goto _error_hash_add;
	}

	/* get action group */
	ret = hash_action_group_check(hash_action, act_grp);
	if (ret != AAL_E_OK) {
		ret2 = CA_E_CONFLICT;
		goto _error_hash_add;
	}

	/* set chk_msk_ptr to avoid double check fail */
	if (act_grp & ACTION_GROUP_19) {
		hash_action->chk_msk_ptr = mask_id;
		hash_action->cache_ctrl = (hash_type == TUPLE_TYPE_TYPE1) ? 2 : 1;
	}

	if (act_grp & ACTION_GROUP_20) {
		hash_action->chk_msk_ptr1 = mask_id;
		hash_action->cache_ctrl1 = (hash_type == TUPLE_TYPE_TYPE1) ? 2 : 1;
	}

	if (act_grp & ACTION_GROUP_21) {
		if(!if_hash_value_xor32_val)
		{
			//fib[20].chk_hash_val need hash xor32 info
			ret2 = CA_E_NOT_SUPPORT;
			printk("%s:%d no xor32 info bit fib[21] is enabled.\n", __func__, __LINE__);
			goto _error_hash_add;
		}
		hash_action->chk_hash_vld = 1;
		hash_action->chk_hash_val = ((hash_value.xor32 & 0xFFFF0000)>>16) | ((hash_value.xor32 & 0x0000FFFF)<<16);
		//hash_action->chk_hash_val = hash_value.xor32;
		DBG(printk("%s:%d hash_value.xor32 = 0x%x\n", __func__, __LINE__, hash_action->chk_hash_val));
	}

	ret = convert_to_hash_action_entry(act_grp, hash_action, &hash_action_entry);
	if (ret != AAL_E_OK) {
		DBG(printk("%s:%d Convert to hash action entry fail, error_code = %d\n", __func__, __LINE__, ret));
		ret2 = CA_E_NOT_SUPPORT;
		goto _error_hash_add;
	}
	DBG(hash_action_dump(act_grp, &hash_action_entry));

	if ((tmp_hash_key = ca_malloc_trace(sizeof(aal_hash_key_t), GFP_ATOMIC, true)) == NULL) {
		printk(KERN_ERR "%s: Fail to allocate memory.\n", __func__);
		return AAL_E_NOMEM;
	}
	memcpy(tmp_hash_key, hash_key, sizeof(aal_hash_key_t));

	/* add hash value to Hash Table */
	if (hash_idx & HASH_HASH_IDX_OVERFLOW_FLAG)
	{
		/* add to Overflow Table */
		aal_overflow_hash_t overflow_hash;
		memset((void *)&overflow_hash, 0, sizeof(aal_overflow_hash_t));
		overflow_hash.crc32 = hash_value.crc32;
		overflow_hash.crc16 = hash_value.crc16;
		overflow_hash.profile = profile_id;
		ret = aal_entry_add_by_idx(AAL_TABLE_HASH_OVERFLOW_TBL, (void *)&overflow_hash, (hash_idx & HASH_HASH_IDX_MASK));
		if (ret != AAL_E_OK) {
			DBG(printk("%s:%d Overflow table error_code = %d\n", __func__, __LINE__, ret));
			if(ret == AAL_E_EXIST)
			{
				ret2 = CA_E_EXISTS;
				ret = aal_hash_age_set(AAL_TABLE_HASH_OVERFLOW_TBL, (hash_idx & HASH_HASH_IDX_MASK), hash_age);
				if (ret != AAL_E_OK)
					DBG(printk("%s:%d Fail to set age for overflow hash entry index %d\n", __func__, __LINE__, (hash_idx & HASH_HASH_IDX_MASK)));
			}
			else if(ret == AAL_E_ENTRY_USED)
			{
				ret2 = CA_E_CONFLICT;
			}
			else
			{
				/* unexpected error */
				ret2 = CA_E_ERROR;
			}
			goto _error_hash_add;
		}

		/* add hash action to Overflow Action Table */
		ret = aal_entry_add_by_idx(AAL_TABLE_HASH_OVERFLOW_ACTION, &hash_action_entry, (hash_idx & HASH_HASH_IDX_MASK));
		if (ret != AAL_E_OK) {
			aal_entry_del(AAL_TABLE_HASH_OVERFLOW_TBL, (hash_idx & HASH_HASH_IDX_MASK));
			ret2 = CA_E_INTERNAL;
			goto _error_hash_add;
		}

		overflow_action_table.entry[(hash_idx & HASH_HASH_IDX_MASK)].local_data = act_grp;

		/* set age to enable the hash entry in Overflow Table */
		ret = aal_hash_age_set(AAL_TABLE_HASH_OVERFLOW_TBL, (hash_idx & HASH_HASH_IDX_MASK), hash_age);
		if (ret != AAL_E_OK) {
			aal_entry_del(AAL_TABLE_HASH_OVERFLOW_ACTION, (hash_idx & HASH_HASH_IDX_MASK));
			aal_entry_del(AAL_TABLE_HASH_OVERFLOW_TBL, (hash_idx & HASH_HASH_IDX_MASK));
			ret2 = CA_E_INTERNAL;
			goto _error_hash_add;
		}

		ret = aal_hashtbl_hash_key_set(hash_idx, tmp_hash_key);
		if (ret != AAL_E_OK) {
			printk(KERN_ERR "%s: Fail to set hash_key %p to hash index %u. (ret %d)\n", __func__, tmp_hash_key, (hash_idx & HASH_HASH_IDX_MASK), ret);
			aal_entry_del(AAL_TABLE_HASH_OVERFLOW_ACTION, (hash_idx & HASH_HASH_IDX_MASK));
			aal_entry_del(AAL_TABLE_HASH_OVERFLOW_TBL, (hash_idx & HASH_HASH_IDX_MASK));
			ret2 = CA_E_INTERNAL;
			goto _error_hash_add;
		}
		DBG(printk(KERN_INFO "Hash is added to Overflow Table / Overflow Action Table, index=%u.\n", hash_idx));
	}
	else
	{
		/* add to MainHash Table */
		ret = aal_entry_add_by_idx(AAL_TABLE_HASH_HASH_TBL, &hash_value, hash_idx);
		if (ret != AAL_E_OK) {
			DBG(printk("%s:%d Main Hash table error_code = %d\n", __func__, __LINE__, ret));
			if(ret == AAL_E_EXIST)
			{
				ret2 = CA_E_EXISTS;
				ret = aal_hash_age_set(AAL_TABLE_HASH_HASH_TBL, hash_idx, hash_age);
				if (ret != AAL_E_OK)
					DBG(printk("%s:%d Fail to set age for hash entry index %d\n", __func__, __LINE__, hash_idx));
			}
			else if(ret == AAL_E_ENTRY_USED)
			{
				ret2 = CA_E_CONFLICT;
			}
			else
			{
				/* unexpected error */
				ret2 = CA_E_ERROR;
			}
			goto _error_hash_add;
		}

		/* add hash action to Hash Action Table */
		ret = aal_entry_add_by_idx(AAL_TABLE_HASH_HASH_ACTION, &hash_action_entry, hash_idx);
		if (ret != AAL_E_OK) {
			aal_entry_del(AAL_TABLE_HASH_HASH_TBL, hash_idx);
			ret2 = CA_E_INTERNAL;
			goto _error_hash_add;
		}

		hash_action_table.entry[hash_idx].local_data = act_grp;

		/* set age to enable the hash entry in Hash Table */
		ret = aal_hash_age_set(AAL_TABLE_HASH_HASH_TBL, hash_idx, hash_age);
		if (ret != AAL_E_OK) {
			aal_entry_del(AAL_TABLE_HASH_HASH_ACTION, hash_idx);
			aal_entry_del(AAL_TABLE_HASH_HASH_TBL, hash_idx);
			ret2 = CA_E_INTERNAL;
			goto _error_hash_add;
		}

		ret = aal_hashtbl_hash_key_set(hash_idx, tmp_hash_key);
		if (ret != AAL_E_OK) {
			printk(KERN_ERR "%s: Fail to set hash_key %p to hash index %u. (ret %d)\n", __func__, tmp_hash_key, hash_idx, ret);
			aal_entry_del(AAL_TABLE_HASH_HASH_ACTION, hash_idx);
			aal_entry_del(AAL_TABLE_HASH_HASH_TBL, hash_idx);
			goto _error_hash_add;
		}
		DBG(printk(KERN_INFO "Hash is added to Hash Table / Action Table, index=%u.\n", hash_idx));
	}

	return CA_E_OK;

_error_hash_add:
	if (tmp_hash_key != NULL)
		ca_free_trace(tmp_hash_key);

	return ret2;
}

ca_status_t aal_hash_add_by_idx (
CA_IN	ca_device_id_t		device_id,
CA_IN	aal_hash_key_t		*hash_key,
CA_IN	aal_hash_action_t	*hash_action,
CA_IN	aal_hash_tuple_type_e	hash_type,
CA_IN	aal_hash_aging_e	hash_age,
CA_IN	uint32_t		mask_id,
CA_IN	uint32_t		profile_id,
CA_OUT	uint32_t		hash_idx,
CA_OUT	aal_hash_value_t	*hash_value) {
	int ret;

	ret = aal_hash_value_cal(device_id, hash_key, mask_id, profile_id, hash_value);
	if(ret)
	{
		printk("%s:%d error_code = %d\n", __func__, __LINE__, ret);
		return ret;
	}
	return aal_hash_add_with_no_crc_calulate_by_idx(device_id, hash_key, *hash_value, TRUE, hash_action, hash_type, hash_age, mask_id, profile_id, hash_idx);
}


ca_status_t aal_hash_delete (
CA_IN	ca_device_id_t		device_id,
CA_IN	uint32_t		hash_idx){

	unsigned int hash_index;
	int ret;
	aal_hash_key_t *tmp_hash_key = NULL;

	if ((ret = aal_hashtbl_hash_key_get(hash_idx, &tmp_hash_key)) != AAL_E_OK) {
		DBG(printk(KERN_INFO "Can not get hash_key, index=%u.\n", hash_idx));
	}
	if (tmp_hash_key != NULL) {
		ca_free_trace(tmp_hash_key);
		aal_hashtbl_hash_key_set(hash_idx, NULL);
	}

	/* G3_hash 3.3.2 Hash Entry Removal
		(1) Write Main Hash table directly, clearing the 32-bit field to zeros
			Main Action entry is don't-care.
		(2) Invalidate the cache entry */

	if (hash_idx & HASH_HASH_IDX_OVERFLOW_FLAG) {
		/* in Overflow Table */
		hash_overflow_action_entry_t hash_entry;
		memset((void *) &hash_entry, 0, sizeof(hash_entry));

		hash_index = hash_idx & HASH_HASH_IDX_MASK;

		ret = aal_entry_get_by_idx(AAL_TABLE_HASH_OVERFLOW_TBL, hash_index, (void *) &hash_entry);
		if(ret == AAL_E_ENTRYNOTFOUND) {
			DBG(printk("%s:%d __hash_tbl_entry_get_by_idx is failed. ret=%d\n", __func__, __LINE__, ret));
			return ret;
		}

		ret = aal_entry_del(AAL_TABLE_HASH_OVERFLOW_ACTION, hash_index);
		if (ret != AAL_E_OK) {
			printk("%s:%d aal_entry_del is failed. ret=%d\n", __func__, __LINE__, ret);
			return CA_E_ERROR;
		}

		ret = aal_entry_del(AAL_TABLE_HASH_OVERFLOW_TBL, hash_index);
		if (ret != AAL_E_OK) {
			printk("%s:%d aal_entry_del is failed. ret=%d\n", __func__, __LINE__, ret);
			return CA_E_ERROR;
		}

		ret = aal_hash_age_set(AAL_TABLE_HASH_OVERFLOW_TBL, hash_index, HASH_AGING_INVALID);
		if (ret != AAL_E_OK) {
			printk("%s:%d aal_hash_age_set is failed. ret=%d\n", __func__, __LINE__, ret);
			return CA_E_ERROR;
		}

	} else {
		/* in Hash Table */
		aal_hash_value_t hash_entry;
		memset((void *) &hash_entry, 0, sizeof(hash_entry));

		hash_index = hash_idx;

		ret = aal_entry_get_by_idx(AAL_TABLE_HASH_HASH_TBL, hash_index, (void *) &hash_entry);
		if(ret == AAL_E_ENTRYNOTFOUND) {
			DBG(printk("%s:%d __hash_tbl_entry_get_by_idx is failed. ret=%d\n", __func__, __LINE__, ret));
			return ret;
		}

		ret = aal_hash_age_set(AAL_TABLE_HASH_HASH_TBL, hash_index, HASH_AGING_INVALID);
		if (ret != AAL_E_OK) {
			printk("%s:%d aal_hash_age_set is failed. ret=%d\n", __func__, __LINE__, ret);
			return CA_E_ERROR;
		}

		ret = aal_entry_del(AAL_TABLE_HASH_HASH_ACTION, hash_index);
		if (ret != AAL_E_OK) {
			printk("%s:%d aal_entry_del is failed. ret=%d\n", __func__, __LINE__, ret);
			return CA_E_ERROR;
		}

		ret = aal_entry_del(AAL_TABLE_HASH_HASH_TBL, hash_index);
		if (ret != AAL_E_OK) {
			printk("%s:%d aal_entry_del is failed. ret=%d\n", __func__, __LINE__, ret);
			return CA_E_ERROR;
		}

		if( cache_hash_enabled ) {
			ret = aal_hash_cache_invalidate(hash_index, hash_entry.crc16);
			if (ret != AAL_E_OK)
				DBG(printk("%s:%d aal_hash_cache_invalidate() error_code=%d\n", __func__, __LINE__, ret));
		}

	}

	return CA_E_OK;

}

ca_status_t aal_hash_flush (
CA_IN	ca_device_id_t		device_id){

	uint32_t hash_idx;
	unsigned int hash_index;
	int ret;
	aal_hash_key_t *tmp_hash_key = NULL;

	for(hash_idx = 0 ; hash_idx < (hash_tbl_table.max_entry + overflow_tbl_table.max_entry) ; hash_idx++)
	{
		tmp_hash_key = NULL;

		if ((ret = aal_hashtbl_hash_key_get(hash_idx, &tmp_hash_key)) != AAL_E_OK) {
			//DBG(printk(KERN_INFO "Can not get hash_key, index=%u.\n", hash_idx));
		}
		
		if (tmp_hash_key != NULL) {
			ca_free_trace(tmp_hash_key);
			aal_hashtbl_hash_key_set(hash_idx, NULL);
		}
		
		/* G3_hash 3.3.2 Hash Entry Removal
			(1) Write Main Hash table directly, clearing the 32-bit field to zeros
				Main Action entry is don't-care.
			(2) Invalidate the cache entry */

		if (hash_idx & HASH_HASH_IDX_OVERFLOW_FLAG) {
			/* in Overflow Table */
			hash_index = hash_idx & HASH_HASH_IDX_MASK;

			ret = aal_entry_del(AAL_TABLE_HASH_OVERFLOW_ACTION, hash_index);
			if ((ret != AAL_E_OK) && (ret != AAL_E_ENTRYNOTFOUND)) {
				printk("%s:%d aal_entry_del is failed. hash_index = %d ret=%d\n", __func__, __LINE__, hash_index, ret);
				return CA_E_ERROR;
			}

			ret = aal_entry_del(AAL_TABLE_HASH_OVERFLOW_TBL, hash_index);
			if ((ret != AAL_E_OK) && (ret != AAL_E_ENTRYNOTFOUND)) {
				printk("%s:%d aal_entry_del is failed. ret=%d\n", __func__, __LINE__, ret);
				return CA_E_ERROR;
			}

			ret = aal_hash_age_set(AAL_TABLE_HASH_OVERFLOW_TBL, hash_index, HASH_AGING_INVALID);
			if ((ret != AAL_E_OK) && (ret != AAL_E_ENTRYNOTFOUND)) {
				printk("%s:%d aal_hash_age_set is failed. ret=%d\n", __func__, __LINE__, ret);
				return CA_E_ERROR;
			}

		} else {
			/* in Hash Table */
			aal_hash_value_t hash_entry;
			memset((void *) &hash_entry, 0, sizeof(hash_entry));

			hash_index = hash_idx;

			ret = aal_entry_get_by_idx(AAL_TABLE_HASH_HASH_TBL, hash_index, (void *) &hash_entry);
			if(ret == AAL_E_ENTRYNOTFOUND) {
				continue;
			}

			ret = aal_hash_age_set(AAL_TABLE_HASH_HASH_TBL, hash_index, HASH_AGING_INVALID);
			if ((ret != AAL_E_OK) && (ret != AAL_E_ENTRYNOTFOUND)) {
				printk("%s:%d aal_hash_age_set is failed. ret=%d\n", __func__, __LINE__, ret);
				return CA_E_ERROR;
			}

			ret = aal_entry_del(AAL_TABLE_HASH_HASH_ACTION, hash_index);
			if ((ret != AAL_E_OK) && (ret != AAL_E_ENTRYNOTFOUND)) {
				printk("%s:%d aal_entry_del is failed. ret=%d\n", __func__, __LINE__, ret);
				return CA_E_ERROR;
			}

			ret = aal_entry_del(AAL_TABLE_HASH_HASH_TBL, hash_index);
			if ((ret != AAL_E_OK) && (ret != AAL_E_ENTRYNOTFOUND)) {
				printk("%s:%d aal_entry_del is failed. ret=%d\n", __func__, __LINE__, ret);
				return CA_E_ERROR;
			}

			if( cache_hash_enabled ) {
				ret = aal_hash_cache_invalidate(hash_index, hash_entry.crc16);
				if ((ret != AAL_E_OK) && (ret != AAL_E_ENTRYNOTFOUND))
					DBG(printk("%s:%d aal_hash_cache_invalidate() error_code=%d\n", __func__, __LINE__, ret));
			}

		}
	}

	return CA_E_OK;

}

int aal_hash_flow_entry_show(
CA_IN	uint32_t	hash_idx)
{
	uint32_t crc32;
	uint16_t crc16;
	unsigned int hash_index;
	aal_table_t *hash_table;
	aal_table_t *hash_act_table;
	unsigned int age, time_sec;
	aal_hash_key_t *hash_key = NULL;
	hash_hash_action_entry_t *hash_fib = NULL;
	hash_overflow_action_entry_t hw_fib_overflow_entry = {0};
	hash_hash_action_entry_t hw_fib_hash_entry = {0};
	int ret;

	if(hash_idx & HASH_HASH_IDX_OVERFLOW_FLAG)
	{
		aal_overflow_hash_t hw_key_entry = {0};
		//overflow entry
		hash_index = hash_idx & HASH_HASH_IDX_MASK;
		hash_table = &overflow_tbl_table;
		hash_act_table = &overflow_action_table;

		if((hash_index >= hash_table->max_entry) || (hash_index >= hash_act_table->max_entry))
		{
			return AAL_E_OUTRANGE;
		}
		ret = __hash_hw_entry_get(&overflow_tbl_table, hash_index, (void *)&hw_key_entry);
		if((ret == AAL_E_ENTRYNOTRSVD) || (ret == AAL_E_ENTRYNOTFOUND) || (ret == AAL_E_NULLPTR))
		{
			printk(KERN_INFO "[index \033[0m%04d\033[0m]: KEY NOT USED\n", hash_idx);
			return ret;
		}

		ret = _hash_ddr_entry_get(&overflow_action_table, hash_index, (unsigned int *)&hw_fib_overflow_entry);
		if((ret == AAL_E_ENTRYNOTRSVD) || (ret == AAL_E_ENTRYNOTFOUND) || (ret == AAL_E_NULLPTR))
		{
			printk(KERN_INFO "[index \033[0m%04d\033[0m]: FIB NOT USED\n", hash_idx);
			return ret;
		}
		crc32 = hw_key_entry.crc32;
		crc16 = hw_key_entry.crc16;
		hash_fib = (hash_hash_action_entry_t *)&hw_fib_overflow_entry;
	}
	else
	{
		aal_hash_value_t hw_key_entry = {0}, sw_hash_entry = {0};
		// main hash enrty
		hash_index = hash_idx;
		hash_table = &hash_tbl_table;
		hash_act_table = &hash_action_table;

		if((hash_index >= hash_table->max_entry) || (hash_index >= hash_act_table->max_entry))
		{
			return AAL_E_OUTRANGE;
		}
		ret = _hash_ddr_entry_get(&hash_tbl_table, hash_index, (unsigned int *)&hw_key_entry);
		if((ret == AAL_E_ENTRYNOTRSVD) || (ret == AAL_E_ENTRYNOTFOUND) || (ret == AAL_E_NULLPTR))
		{
			printk(KERN_INFO "[index \033[0m%04d\033[0m]: KEY NOT USED\n", hash_idx);
			return ret;
		}

		ret = _hash_ddr_entry_get(&hash_action_table, hash_index, (unsigned int *)&hw_fib_hash_entry);
		if ((ret == AAL_E_ENTRYNOTRSVD) || (ret == AAL_E_ENTRYNOTFOUND) || (ret == AAL_E_NULLPTR))
		{
			printk(KERN_INFO "[index \033[0m%04d\033[0m]: FIB NOT USED\n", hash_idx);
			return ret;
		}
		crc32 = hw_key_entry.crc32;
#if 0 // hw mainhash stores only CRC32
		//crc16 = hw_key_entry.crc16;
#else
		ret = aal_entry_get_by_idx(AAL_TABLE_HASH_HASH_TBL, hash_index, (void *) &sw_hash_entry);
		if(ret != AAL_E_OK) {
			printk("%s:%d get SW hash entry failed. ret=%d\n", __func__, __LINE__, ret);
		}
		crc16 = sw_hash_entry.crc16;
#endif
		hash_fib = &hw_fib_hash_entry;
	}

	printk(KERN_INFO "[index \033[1;33m%04d\033[0m]\n", hash_idx);
	printk(KERN_INFO "----- KEY -----\n");
	/* get aging of each entry */
	ret = aal_hash_age_get(hash_table->table_id, hash_index, &age, &time_sec);
	if (ret != AAL_E_OK) {
		printk(KERN_INFO "ERROR! Fail to get aging of hash_idx %d. (ret=%d)\n", hash_idx, ret);
	}
	printk(KERN_INFO "crc16 0x%04x, crc32 0x%08x\n", crc16, crc32);
	printk(KERN_INFO "age %d [%s], approximate %u seconds\n",
		age,
		(age == HASH_AGING_STATIC) ? "STATIC" : ((age == HASH_AGING_INVALID) ? "EXPIRED" : "AGING"),
		time_sec);

	hash_key = (aal_hash_key_t *) hash_table->entry[hash_index].local_data;
	if (hash_key != NULL)
		hash_key_dump(hash_key);
	else
		printk(KERN_INFO "\nLocal data of this entry does not contain hash key.\n");

	printk(KERN_INFO "----- FIB -----\n");
	if (hash_fib != NULL)
		hash_action_dump((unsigned int) hash_act_table->entry[hash_index].local_data, hash_fib);
	else
		printk(KERN_INFO "\nLocal data of this entry does not contain hash key.\n");

	return AAL_E_OK;
}

int aal_hash_flow_entry_show_all()
{
	uint32_t i;
	aal_table_t *hash_table;

	// show main hash entries
	hash_table = &hash_tbl_table;
	for(i = 0 ; i < hash_table->max_entry ; i++)
	{
		if (hash_table->entry[i].data == NULL)
			continue;
		aal_hash_flow_entry_show(i);
	}

	// show overflow hash entries
	hash_table = &overflow_tbl_table;
	for(i = 0 ; i < hash_table->max_entry ; i++)
	{
		if (hash_table->entry[i].data == NULL)
			continue;
		aal_hash_flow_entry_show((i & HASH_HASH_IDX_MASK)|HASH_HASH_IDX_OVERFLOW_FLAG);
	}

	return AAL_E_OK;
}

/*
	For verification, support aal_hash_action_mode_set() to support dynamic change hash_flow_naptv6_support_mode.
	aal_hash_action_mode_set() change register configuration only.
	hash profile should be re-initialed after calling aal_hash_action_mode_set();
*/
ca_status_t aal_hash_action_mode_set (
CA_IN	ca_device_id_t		device_id,
CA_IN hash_type0_flow_action_mode_t mode){
	uint32_t hashActWidth, overflowActWidth;
	int ret;

	if(mode == HASH_TYPE0_FLOW_ACTION_MODE_NAPTV6)
		hash_flow_naptv6_support_mode = 1;
	else
		hash_flow_naptv6_support_mode = 0;

	if(hash_flow_naptv6_support_mode)
	{
		hashActWidth = HASH_HA_WIDTH_BITS_384;
		overflowActWidth = HASH_HA_WIDTH_BITS_384;
	}
	else
	{
		hashActWidth = HASH_HA_WIDTH_BITS_256;
		overflowActWidth = HASH_HA_WIDTH_BITS_256;
	}

	ret = aal_hash_hash_table_size_set(hash_table_entry_count, _hash_bucket_size_get(), hashActWidth);
	if (ret != AAL_E_OK) {
		printk("%s:%d: Fail to initial Main Hash Table. (ret %d)\n", __func__, __LINE__, ret);
		return ret;
	}

	ret = aal_hash_cache_init(hash_cache_fib_count);
	if (ret != AAL_E_OK) {
		printk("%s:%d: Fail to initial Cache Hash Table. (ret %d)\n", __func__, __LINE__, ret);
		return ret;
	}

	ret = aal_hash_hash_overflowAction_size_set(overflowActWidth);
	if (ret != AAL_E_OK) {
		printk("%s:%d: Fail to overflow Cache Hash Table. (ret %d)\n", __func__, __LINE__, ret);
		return ret;
	}

	return AAL_E_OK;
}

ca_status_t aal_hash_action_mode_get (
CA_IN	ca_device_id_t		device_id,
CA_OUT hash_type0_flow_action_mode_t *mode){
	if(hash_flow_naptv6_support_mode)
		*mode = HASH_TYPE0_FLOW_ACTION_MODE_NAPTV6;
	else
		*mode = HASH_TYPE0_FLOW_ACTION_MODE_NORMAL;
	return CA_E_OK;
}

ca_status_t aal_hash_npt6_prefix_addr_entry_add (
CA_IN	ca_device_id_t		device_id,
CA_IN	hash_npt6_prefix_addr_entry_t *prefix,
CA_OUT	unsigned int		*rslt_idx){
	if(__npt6_prefix_addr_entry_get(prefix, rslt_idx) == AAL_E_OK)
	{
		return CA_E_OK;
	}
	return __npt6_prefix_addr_entry_add(prefix, rslt_idx);
}

ca_status_t aal_hash_npt6_prefix_addr_entry_del (
CA_IN	ca_device_id_t		device_id,
CA_IN	unsigned int		idx){
	return __npt6_prefix_addr_entry_del(idx);
}

ca_status_t aal_hash_npt6_prefix_addr_entry_get (
CA_IN	ca_device_id_t		device_id,
CA_IN	unsigned int		idx,
CA_OUT	hash_npt6_prefix_addr_entry_t *prefix){
	return __npt6_prefix_addr_entry_get_by_idx(idx, prefix);
}


/* Set address of hash key to AAL local_data.
 * Parameter:
 *   hash_idx: It represents the hash_key is in Hash Table or Overflow Table.
 *   hash_key: Pointer of hash key.
 */
int aal_hashtbl_hash_key_set(unsigned int hash_idx, aal_hash_key_t *hash_key)
{
	aal_table_t *table = NULL;
	unsigned int idx = hash_idx & HASH_HASH_IDX_MASK;

	table = (hash_idx & HASH_HASH_IDX_OVERFLOW_FLAG) ? &overflow_tbl_table : &hash_tbl_table;

	if (table->entry == NULL) return AAL_E_NULLPTR;
	if (idx >= table->max_entry) return AAL_E_OUTRANGE;
	if (table->entry[idx].data == NULL) return AAL_E_ENTRYNOTFOUND;

	table->entry[idx].local_data = (unsigned long) hash_key;

	return AAL_E_OK;
}

/* Get hash key from AAL local_data.
 * Parameter:
 *   hash_idx: It represents the hash_key is in Hash Table or Overflow Table.
 *   hash_key: Returned hash key.
 */
int aal_hashtbl_hash_key_get(unsigned int hash_idx, aal_hash_key_t **hash_key)
{
	aal_table_t *table = NULL;
	unsigned int idx = hash_idx & HASH_HASH_IDX_MASK;

	table = (hash_idx & HASH_HASH_IDX_OVERFLOW_FLAG) ? &overflow_tbl_table : &hash_tbl_table;

	if (hash_key == NULL) return AAL_E_NULLPTR;
	if (table->entry == NULL) return AAL_E_NULLPTR;
	if (idx >= table->max_entry) return AAL_E_OUTRANGE;
	if (table->entry[idx].data == NULL) return AAL_E_ENTRYNOTFOUND;

	*hash_key = (aal_hash_key_t *) table->entry[idx].local_data;

	return AAL_E_OK;
}

static int __hash_tbl_entry_add(void *entry, unsigned int *rslt_idx)
{
	aal_table_t *table = &hash_tbl_table;
	unsigned int start, end;
	u16 mask = crc16_mask[g_hb_size][g_hw_ht_size];
	unsigned int bucket_size = hb_width_array[g_hb_size];
	aal_hash_value_t *orig_data;
	aal_hash_value_t *new_data = entry;
	int i, ret;

	if ((entry == NULL) || (rslt_idx == NULL) || (table->entry == NULL)) return AAL_E_NULLPTR;

	/* If bucket size = 32 (2^5), start = crc16[15:5] */
	start = new_data->crc16 & mask;
	/* adjust start point according to hash table size */
	/*	Assume bucket size = 32 (2^5)
	*	ht_size:
	*	0: 512-entry => start = crc16[15:12]
	*	1: 1K-entry => start = crc16[15:11]
	*	2: 2K-entry => start = crc16[15:10]
	*	3: 4K-entry => start = crc16[15:9]
	*	4: 8K-entry => start = crc16[15:8]
	*	5: 16K-entry => start = crc16[15:7]
	*	6: 32K-entry => start = crc16[15:6]
	*	7: 64K-entry (only support in G3) => start = crc16[15:5]
	*/
	start = start >> (7 - g_hw_ht_size);
	end = start + bucket_size - 1;

	DBG(printk("%s:%d: start = 0x%x, end = 0x%x, bucket_size = %d, mask = 0x%x\n",
				__func__, __LINE__, start, end, bucket_size, mask));

	/* Search the bucket to see if entry is added already.
	 * Only compare the crc32 value because HW only stores crc32.
	 */
	for (i = start; i <= end; i++) {
		orig_data = table->entry[i].data;
		if ((orig_data != NULL) && (orig_data->crc32 == new_data->crc32)) {
			*rslt_idx = i; /* return the existing hash entry index */
			return AAL_E_EXIST;
		}
	}

	/* cache hash only stores crc16[12:0] and cache invalidate only compares crc16[12:0] and slot.
	 * If crc16[12:0] and slot are both 0, and cache_hash_age0_hit_enabled is enabled.
	 * The HW may choose empty entries (all fields are 0) to clear.
	 * Thus, if crc16[12:0] is 0, prevent its slot to be 0.
	 */
	if(cache_hash_age0_hit_enabled && !(new_data->crc16 & (0x1fff)))
		start += 1;

	/* search empty entry to add */
	for (i = start; i <= end; i++) {
		if (table->entry[i].data == NULL) {
			table->entry[i].data = ca_zalloc_trace(table->entry_size, GFP_ATOMIC, true);
			memcpy(table->entry[i].data, entry, table->entry_size);	// TODO: should only copy crc32?
			atomic_set(&table->entry[i].refcnt, 1);
			table->used_entry++;
			*rslt_idx = i;

			DBG(printk("%s:%d: crc32 = 0x%08x, crc16 = 0x%04x, rslt_idx = %d\n",
				__func__, __LINE__, new_data->crc32, new_data->crc16, *rslt_idx));
			/* set to HASH TABLE in DDR  */
			ret = _hash_ddr_entry_set(table, i);

			return ret;
		}
	}

	return AAL_E_TBLFULL;
}

static int __hash_tbl_entry_add_by_idx(void *entry, unsigned int idx)
{
	aal_table_t *table = &hash_tbl_table;
	unsigned int start, end;
	u16 mask = crc16_mask[g_hb_size][g_hw_ht_size];
	unsigned int bucket_size = hb_width_array[g_hb_size];
	aal_hash_value_t *orig_data;
	aal_hash_value_t *new_data = entry;
	int ret;

	if (idx >= table->max_entry) return AAL_E_OUTRANGE;
	if ((entry == NULL) || (table->entry == NULL)) return AAL_E_NULLPTR;

	/*** check if hash index valid ***/
	/* If bucket size = 32 (2^5), start = crc16[15:5] */
	start = new_data->crc16 & mask;
	/* adjust start point according to hash table size */
	/*	Assume bucket size = 32 (2^5)
	*	ht_size:
	*	0: 512-entry => start = crc16[15:12]
	*	1: 1K-entry => start = crc16[15:11]
	*	2: 2K-entry => start = crc16[15:10]
	*	3: 4K-entry => start = crc16[15:9]
	*	4: 8K-entry => start = crc16[15:8]
	*	5: 16K-entry => start = crc16[15:7]
	*	6: 32K-entry => start = crc16[15:6]
	*	7: 64K-entry (only support in G3) => start = crc16[15:5]
	*/
	start = start >> (7 - g_hw_ht_size);
	end = start + bucket_size - 1;

	if((idx < start) || (idx > end))
	{
		DBG(printk("%s:%d:invalid hash index(0x%x): start = 0x%x, end = 0x%x, bucket_size = %d, mask = 0x%x\n",
				__func__, __LINE__, idx, start, end, bucket_size, mask));
		return AAL_E_OUTRANGE;
	}
	/* cache hash only stores crc16[12:0] and cache invalidate only compares crc16[12:0] and slot.
	 * If crc16[12:0] and slot are both 0, and cache_hash_age0_hit_enabled is enabled.
	 * The HW may choose empty entries (all fields are 0) to clear.
	 * Thus, if crc16[12:0] is 0, prevent its slot to be 0.
	 */
	if(cache_hash_age0_hit_enabled && !(new_data->crc16 & (0x1fff)) && (idx == start))
	{
		printk(KERN_ERR "%s: HW issue. crc16[12:0] and slot are both 0 can not be suppot, hash index = 0x%x\n", __func__, idx);	
		return AAL_E_INVALID;
	}

	if (table->entry[idx].data != NULL)
	{
		orig_data = table->entry[idx].data;
		if(orig_data->crc32 == new_data->crc32)
			return AAL_E_EXIST;
		else
			return AAL_E_ENTRY_USED;
	}
	table->entry[idx].data = ca_zalloc_trace(table->entry_size, GFP_ATOMIC, true);
	memcpy(table->entry[idx].data, entry, table->entry_size); // TODO: should only copy crc32?
	atomic_set(&table->entry[idx].refcnt, 1);
	table->used_entry++;
	DBG(printk("%s:%d: crc32 = 0x%08x, crc16 = 0x%04x, idx = %d\n",
		__func__, __LINE__, new_data->crc32, new_data->crc16, idx));
	/* set to HASH TABLE in DDR  */
	ret = _hash_ddr_entry_set(table, idx);

	return ret;
}

static int __hash_tbl_entry_del(unsigned int idx)
{
	aal_table_t *table = &hash_tbl_table;
	int ret;

	if (idx >= table->max_entry) return AAL_E_OUTRANGE;
	if ((table->entry == NULL) || (table->entry[idx].data == NULL)) return AAL_E_ENTRYNOTFOUND;


	if (atomic_dec_and_test(&table->entry[idx].refcnt)) {
		if (table->entry[idx].data != NULL)
			ca_free_trace(table->entry[idx].data);
		table->entry[idx].data = NULL;
		table->used_entry--;

		/* clear entry in DDR */
		if ((ret = _hash_ddr_entry_clear(table, idx)) != AAL_E_OK) {
			return ret;
		}
	}

	return AAL_E_OK;
}

static int __hash_tbl_entry_set(unsigned int idx, void *entry)
{
	aal_table_t *table = &hash_tbl_table;
	int ret;

	if (idx >= table->max_entry) return AAL_E_OUTRANGE;
	if (entry == NULL) return AAL_E_NULLPTR;
	if ((table->entry == NULL) || (table->entry[idx].data == NULL)) return AAL_E_ENTRYNOTFOUND;

	// TODO: should check crc16?
	memcpy(table->entry[idx].data, entry, table->entry_size);

	/* set to HASH TABLE in DDR */
	if ((ret = _hash_ddr_entry_set(table, idx)) != AAL_E_OK) {
		return ret;
	}

	return AAL_E_OK;
}

static int __hash_tbl_entry_get(void *entry, unsigned int *rslt_idx)
{
	aal_table_t *table = &hash_tbl_table;
	unsigned int start, end;
	u16 mask = crc16_mask[g_hb_size][g_hw_ht_size];
	unsigned int bucket_size = hb_width_array[g_hb_size];
	aal_hash_value_t *iter_data;
	aal_hash_value_t *data = entry;
	int i;

	if ((entry == NULL) || (rslt_idx == NULL)) return AAL_E_NULLPTR;
	if (table->entry == NULL) return AAL_E_ENTRYNOTFOUND;

	start = data->crc16 & mask;
	start = start >> (7 - g_hw_ht_size);
	end = start + bucket_size - 1;

	for (i = start; i <= end; i++) {
		iter_data = table->entry[i].data;
		if ((iter_data != NULL) && (iter_data->crc32 == data->crc32)) {
			*rslt_idx = i;
			return AAL_E_OK;
		}
	}

	return AAL_E_ENTRYNOTFOUND;
}

static int __hash_tbl_entry_get_by_idx(unsigned int idx, void *entry)
{
	aal_table_t *table = &hash_tbl_table;

	if (entry == NULL) return AAL_E_NULLPTR;
	if (idx >= table->max_entry) return AAL_E_OUTRANGE;
	if ((table->entry == NULL) || (table->entry[idx].data == NULL)) return AAL_E_ENTRYNOTFOUND;

	memcpy(entry, table->entry[idx].data, table->entry_size);

	return AAL_E_OK;
}

static int __hash_tbl_table_flush(void)
{
	int i, ret;

	for (i = 0; i < hash_tbl_table.max_entry; i++) {
		ret = __hash_tbl_entry_del(i);
		if ((ret != AAL_E_OK) && (ret != AAL_E_ENTRYNOTFOUND))
			return ret;
	}

	return AAL_E_OK;
}

static int __hash_tbl_get_avail_count(void)
{
	return generic_get_avail_count(&hash_tbl_table);
}

static void __hash_tbl_entry_print(unsigned int start_idx, int count)
{
	aal_table_t *table = &hash_tbl_table;
	aal_hash_value_t entry;
	int end_idx;
	int i, ret;
	unsigned int refcnt;
	aal_hash_key_t *hash_key = NULL;
	unsigned int age, time_sec;

	if (start_idx >= table->max_entry) {
		printk(KERN_ERR "%s: Out of range! Max is %u, but start_idx is %u.\n", __func__, table->max_entry, start_idx);
		return;
	}

	if ((count < 0) || (start_idx + count > table->max_entry)) {
		end_idx = table->max_entry;
	} else {
		end_idx = start_idx + count;
	}

	printk(KERN_INFO "|===== Hash Hash Table (empty means entry is unused) ======================================|\n");

	for (i = start_idx; i < end_idx; i++) {
		/* get aging of each entry */
		ret = aal_hash_age_get(table->table_id, i, &age, &time_sec);
		if (ret != AAL_E_OK) {
			printk(KERN_INFO "ERROR! Fail to get aging of hash_idx %d. (ret=%d)\n", i, ret);
		}

		/* get each hash entry */
		ret = aal_entry_get_by_idx(AAL_TABLE_HASH_HASH_TBL, i, (void *) &entry);
		if (!ca_aal_table_sw_cache && ret == AAL_E_OK) { /* Get CRC32 value in DDR */
			ret = _hash_ddr_entry_get(&hash_tbl_table, i, (unsigned int *)&entry);
		}
		if ((ret == AAL_E_ENTRYNOTRSVD) || (ret == AAL_E_ENTRYNOTFOUND) || (ret == AAL_E_NULLPTR)) {
			/* Don't print anything */
		} else {
			refcnt = atomic_read(&table->entry[i].refcnt);

			printk(KERN_INFO "index %04d, ref count %d\n", i, refcnt);
			printk(KERN_INFO "valid %d, crc16 0x%04x, crc32 0x%08x\n", entry.valid, entry.crc16, entry.crc32);
			printk(KERN_INFO "local_data 0x%016lx\n", table->entry[i].local_data);
			printk(KERN_INFO "age %d [%s], approximate %u seconds\n",
				age,
				(age == HASH_AGING_STATIC) ? "STATIC" : ((age == HASH_AGING_INVALID) ? "EXPIRED" : "AGING"),
				time_sec);

			hash_key = (aal_hash_key_t *) table->entry[i].local_data;
			if (hash_key != NULL)
				hash_key_dump(hash_key);
			else
				printk(KERN_INFO "\nLocal data of this entry does not contain hash key.\n");

			printk(KERN_INFO "|------------------------------------------------------------------|\n");
		}
		cond_resched();
	}
}

static aal_table_t hash_tbl_table = {
	.table_id = AAL_TABLE_HASH_HASH_TBL,
	.table_name = "HashEngine Hash Table",
	.max_entry = HASH_HASH_TBL_ENTRY_MAX,
	.used_entry = 0,
	.curr_ptr = 0,
	.entry_size = sizeof(aal_hash_value_t),
	.data_reg_num = 1,
	.op = {
		.entry_add = __hash_tbl_entry_add,
		.entry_add_by_idx = __hash_tbl_entry_add_by_idx,
		.entry_del = __hash_tbl_entry_del,
		.entry_set = __hash_tbl_entry_set,
		.entry_get = __hash_tbl_entry_get,
		.entry_get_by_idx = __hash_tbl_entry_get_by_idx,
		.table_flush = __hash_tbl_table_flush,
		.get_avail_count = __hash_tbl_get_avail_count,
		.entry_print = __hash_tbl_entry_print,
	},
};

int _l3fe_main_hash_info_get(void){

	memset(&l3fe_main_hash_info, 0, sizeof(aal_l3qm_l3fe_main_hash_info_t));

	aal_l3qm_get_l3fe_main_hash_action_info(&l3fe_main_hash_info);

	hash_overflow_hash_fib_virtual_addr = l3fe_main_hash_info.overflow_action_start_virt_addr;
	hash_overflow_hash_fib_phy_addr = l3fe_main_hash_info.overflow_action_start_phy_addr;
	hash_overflow_hash_fib_length = l3fe_main_hash_info.overflow_hash_fib_length;
	hash_overflow_hash_fib_count = l3fe_main_hash_info.overflow_hash_fib_count;

	hash_default_hash_fib_virtual_addr = l3fe_main_hash_info.default_action_start_virt_addr;
	hash_default_hash_fib_phy_addr = l3fe_main_hash_info.default_action_start_phy_addr;
	hash_default_hash_fib_length = l3fe_main_hash_info.default_hash_fib_length;
	hash_default_hash_fib_count = l3fe_main_hash_info.default_hash_fib_count;

	hash_cache_fib_virtual_addr = l3fe_main_hash_info.action_cache_start_virt_addr;
	hash_cache_fib_phy_addr = l3fe_main_hash_info.action_cache_start_phy_addr;
	hash_cache_fib_length = l3fe_main_hash_info.action_cache_fib_length;
	hash_cache_fib_count = l3fe_main_hash_info.action_cache_fib_count;

	hash_table_virtual_addr = l3fe_main_hash_info.hash_table_start_virt_addr;
	hash_table_phy_addr = l3fe_main_hash_info.hash_table_start_phy_addr;
	hash_table_entry_length = l3fe_main_hash_info.table_entry_length;
	hash_table_entry_count = l3fe_main_hash_info.table_entry_count;

	hash_action_table_virtual_addr = l3fe_main_hash_info.action_table_start_virt_addr;
	hash_action_table_phy_addr = l3fe_main_hash_info.action_table_start_phy_addr;
	hash_action_table_entry_length = l3fe_main_hash_info.action_table_entry_length;
	hash_action_table_entry_count = l3fe_main_hash_info.action_table_entry_count;

	return AAL_E_OK;
}

unsigned int _hash_bucket_size_get(void) {
	uint32_t bucket_size = 0;
	ca_status_t ret;

	ret = aal_scfg_read(CFG_ID_MAIN_HASH_BUCKET_SIZE, 1, &bucket_size);

	if( ret != CA_E_OK)
	{
		printk("%s:%d Hash bucket size from scfg file is WRONG value %d\n",
				__func__, __LINE__, bucket_size);
		return 8;
	}
	return bucket_size;
}

unsigned int aal_hash_axi_read_write_outtrans_num_set(
	uint8_t axi_read_outtrans_num,
	uint8_t axi_write_outtrans_num)
{
	L3FE_AXIM2_CONFIG_t config;

	config.wrd = CA_NE_REG_READ(L3FE_AXIM2_CONFIG);

	config.bf.axi_write_outtrans_num = axi_write_outtrans_num & 0xf;
	config.bf.axi_read_outtrans_num = axi_read_outtrans_num & 0xf;

	CA_NE_REG_WRITE(config.wrd, L3FE_AXIM2_CONFIG);

	return AAL_E_OK;
}

aal_hash_dbl_chk_fail_ctrl_t aal_hash_dbl_chk_fail_ctrl_type0 = {
	.dpid = AAL_LPORT_CPU_0,
	.dpid_vld = 1,
	.bypass_next = 1,
};

aal_hash_dbl_chk_fail_ctrl_t aal_hash_dbl_chk_fail_ctrl_type1= {
	.dpid = AAL_LPORT_CPU_0,
	.dpid_vld = 1,
	.bypass_next = 1,
};

unsigned int aal_hash_dbl_chk_fail_ctrl_set(void)
{
	L3FE_FE_L3E_HS_CHK_FAIL_CTRL_t config;

	memset((void *) &config, 0, sizeof(L3FE_FE_L3E_HS_CHK_FAIL_CTRL_t));

	config.bf.type0 = *(uint8_t *) &aal_hash_dbl_chk_fail_ctrl_type0;
	config.bf.type1 = *(uint8_t *) &aal_hash_dbl_chk_fail_ctrl_type1;

	CA_NE_REG_WRITE(config.wrd, L3FE_FE_L3E_HS_CHK_FAIL_CTRL);

	return AAL_E_OK;
}

#define SET_BIT(x, n) ( (x) |= (1<< (n)) )
#define CLR_BIT(x, n) ( (x) &= (~(1<< (n))))

unsigned int aal_hash_hw_patch_set(void)
{
	L3FE_FE_L3E_HS_RSV0_t hs_rsv0;
	L3FE_FE_L3E_HS_RSV1_t hs_rsv1;
	L3FE_GLB_TE_OPTION_t te_option;

	memset((void *) &hs_rsv0, 0, sizeof(L3FE_FE_L3E_HS_RSV0_t));
	memset((void *) &hs_rsv1, 0, sizeof(L3FE_FE_L3E_HS_RSV1_t));
	memset((void *) &te_option, 0, sizeof(L3FE_GLB_TE_OPTION_t));

	hs_rsv0.wrd = CA_NE_REG_READ(L3FE_FE_L3E_HS_RSV0);
	SET_BIT(hs_rsv0.bf.rsv, 31); // [31]: crc_offload patch
	SET_BIT(hs_rsv0.bf.rsv, 0); // [2:0]: he_wrapper_dmar_rreq.stg1_rreq_req (to avoid axi deadlock)
	CA_NE_REG_WRITE(hs_rsv0.wrd, L3FE_FE_L3E_HS_RSV0);

	SET_BIT(hs_rsv1.bf.rsv, 0); // [0]: extended control of he_wrapper_dmar_rreq.x_limit_id_1
	CA_NE_REG_WRITE(hs_rsv1.wrd, L3FE_FE_L3E_HS_RSV1);

	return AAL_E_OK;
}


int _hash_tbls_init(void)
{
	int ret;
	unsigned int val = 0;
	uint32_t hashActWidth, overflowActWidth;
	bool if_crc_ntfy_en;

	aal_scfg_read(CFG_ID_L3FE_MAIN_HASH_FLOW_ACTION_GRP24_SUPPORT, 1, &hash_flow_naptv6_support_mode);
	aal_scfg_read(CFG_ID_L3FE_MAIN_HASH_DEFAULT_HASH_FIB_REG_MODE, 1, &hash_flow_default_fib_internal_reg_mode);
	aal_scfg_read(CFG_ID_L3FE_MAIN_HASH_CACHE_FIB_INTER_SRAM_MODE, 1, &hash_flow_cache_fib_internal_sram_mode);
	aal_scfg_read(CFG_ID_IP_ECN_SUPPORT, 1, &ip_ecn_support);
	aal_scfg_read(CFG_ID_FLOW_SUPPORT, 1, &flow_support);
	aal_scfg_read(CFG_ID_L3FE_MAIN_HASH_KEY_SELECTION, HASH_PROFILE_MAX*sizeof(uint32_t), &hash_key_select);
	aal_scfg_read(CFG_ID_L3FE_MAIN_HASH_TPL_SP, HASH_PROFILE_MAX*sizeof(uint32_t), &hash_tuple_sp_cfg);
	aal_scfg_read(CFG_ID_L3FE_MAIN_HASH_TPL_DP, HASH_PROFILE_MAX*sizeof(uint32_t), &hash_tuple_dp_cfg);
	aal_scfg_read(CFG_ID_L3FE_MAIN_HASH_TPL_SIP, HASH_PROFILE_MAX*sizeof(uint32_t), &hash_tuple_sip_cfg);
	aal_scfg_read(CFG_ID_L3FE_MAIN_HASH_TPL_DIP, HASH_PROFILE_MAX*sizeof(uint32_t), &hash_tuple_dip_cfg);

	if(hash_flow_default_fib_internal_reg_mode)
	{
		// not support internal register mode default fib (internal register mode default fib may cause AXI hang => system block)
		printk("\033[1;33;41m%s:%d: not support internal register mode default fib!!! Change to share SRAM mode.\033[0m\n", __func__, __LINE__);
		hash_flow_default_fib_internal_reg_mode = 0;
	}

	_l3fe_main_hash_info_get();

	/*register tables*/
	{
		ret = __aal_table_register(AAL_TABLE_HASH_MASK_TBL, &mask_tbl_table);
		if (ret != AAL_E_OK) {
			printk("%s:%d: Fail to register Hash Mask Table. (ret %d)\n", __func__, __LINE__, ret);
			return ret;
		}

		ret = __aal_table_register(AAL_TABLE_HASH_AGE_TBL, &hash_age_table);
		if (ret != AAL_E_OK) {
			printk("%s:%d: Fail to register Hash Age Table. (ret %d)\n", __func__, __LINE__, ret);
			return ret;
		}

		ret = __aal_table_register(AAL_TABLE_HASH_HASH_TBL, &hash_tbl_table);
		if (ret != AAL_E_OK) {
			printk("%s:%d: Fail to register Main Hash Table. (ret %d)\n", __func__, __LINE__, ret);
			return ret;
		}

		ret = __aal_table_register(AAL_TABLE_HASH_HASH_ACTION, &hash_action_table);
		if (ret != AAL_E_OK) {
			printk("%s:%d: Fail to register Main Hash Action Table. (ret %d)\n", __func__, __LINE__, ret);
			return ret;
		}

		ret = __aal_table_register(AAL_TABLE_CACHE_HASH_TBL, &cache_hash_table);
		if (ret != AAL_E_OK) {
			printk("%s:%d: Fail to register Cache Hash Table. (ret %d)\n", __func__, __LINE__, ret);
			return ret;
		}

		ret = __aal_table_register(AAL_TABLE_CACHE_HASH_ACTION_TBL, &cache_hash_action_table);
		if (ret != AAL_E_OK) {
			printk("%s:%d: Fail to register Cache Hash Action Table. (ret %d)\n", __func__, __LINE__, ret);
			return ret;
		}

		ret = __aal_table_register(AAL_TABLE_HASH_OVERFLOW_TBL, &overflow_tbl_table);
		if (ret != AAL_E_OK) {
			printk("%s:%d: Fail to register Overflow Hash Table. (ret %d)\n", __func__, __LINE__, ret);
			return ret;
		}

		ret = __aal_table_register(AAL_TABLE_HASH_OVERFLOW_ACTION, &overflow_action_table);
		if (ret != AAL_E_OK) {
			printk("%s:%d: Fail to register Overflow Hash Action Table. (ret %d)\n", __func__, __LINE__, ret);
			return ret;
		}

		if(hash_flow_default_fib_internal_reg_mode)
			default_action_table.max_entry = INTERNAL_REG_DEFAULT_FIB_ENTRY_CNT;
		else
			default_action_table.max_entry = HASH_DEFAULT_ACTION_ENTRY_MAX;
		ret = __aal_table_register(AAL_TABLE_HASH_DEFAULT_ACTION, &default_action_table);
		if (ret != AAL_E_OK) {
			printk("%s:%d: Fail to register Default Hash Action Table. (ret %d)\n", __func__, __LINE__, ret);
			return ret;
		}

		spin_lock_init(&(npt6_prefix_addr_table.lock)); //nptv6 table operation use aal generic table API, initial lock here
		ret = __aal_table_register(AAL_TABLE_HASH_NPT6_PREFIX_ADDR, &npt6_prefix_addr_table);
		if (ret != AAL_E_OK) {
			printk("%s:%d: Fail to register npt6 prefix address Table. (ret %d)\n", __func__, __LINE__, ret);
			return ret;
		}

		ret = __aal_table_register(AAL_TABLE_L3FE_AQM_FLOW_STAT_TBL, &l3fe_aqm_flow_stat_tbl);
		if (ret != AAL_E_OK) {
			printk("%s:%d: Fail to register AQM flow statistic Table. (ret %d)\n", __func__, __LINE__, ret);
			return ret;
		}
	}

	/*based address init*/
	{
		//=== base address of hash table ===
		{
			val = hash_table_phy_addr;
			CA_NE_REG_WRITE(val, L3FE_FE_L3E_HS_BA_MH0);
			//val = 0x1; /* for ACE */
			//CA_NE_REG_WRITE(val, L3FE_FE_L3E_HS_BA_MH1);
		}

		//=== base address of hash action table ===
		{
			val = hash_action_table_phy_addr;
			CA_NE_REG_WRITE(val, L3FE_FE_L3E_HS_BA_MA0);
			//val = 0x1; /* for ACE */
			//CA_NE_REG_WRITE(val, L3FE_FE_L3E_HS_BA_MA1);
		}

		//=== base address of overflow action table ===
		{
			val = hash_overflow_hash_fib_phy_addr;
			CA_NE_REG_WRITE(val, L3FE_FE_L3E_HS_BA_OA0);
			//val = 0x1; /* for ACE */
			//CA_NE_REG_WRITE(val, L3FE_FE_L3E_HS_BA_OA1);
		}

		//=== base address of default action table ===
		if(!hash_flow_default_fib_internal_reg_mode)
		{
			val = hash_default_hash_fib_phy_addr;
			CA_NE_REG_WRITE(val, L3FE_FE_L3E_HS_BA_DA0);
			//val = 0x1; /* for ACE */
			//CA_NE_REG_WRITE(val, L3FE_FE_L3E_HS_BA_DA1);
		}

		//=== base address of cache action table ===
		if(!hash_flow_cache_fib_internal_sram_mode)
		{
			val = hash_cache_fib_phy_addr;
			CA_NE_REG_WRITE(val, L3FE_FE_L3E_HS_BA_CA0);
			//val = 0x1; /* for ACE */
			//CA_NE_REG_WRITE(val, L3FE_FE_L3E_HS_BA_CA1);
		}
	}

	if(hash_flow_naptv6_support_mode)
	{
		hashActWidth = HASH_HA_WIDTH_BITS_384;
		overflowActWidth = HASH_HA_WIDTH_BITS_384;
	}
	else
	{
		hashActWidth = HASH_HA_WIDTH_BITS_256;
		overflowActWidth = HASH_HA_WIDTH_BITS_256;
	}
	ret = aal_hash_hash_table_size_set(hash_table_entry_count, _hash_bucket_size_get(), hashActWidth);
	if (ret != AAL_E_OK) {
		printk("%s:%d: Fail to initial Main Hash Table. (ret %d)\n", __func__, __LINE__, ret);
		return ret;
	}

	ret = aal_hash_cache_init(hash_cache_fib_count);
	if (ret != AAL_E_OK) {
		printk("%s:%d: Fail to initial Cache Hash Table. (ret %d)\n", __func__, __LINE__, ret);
		return ret;
	}

	ret = aal_hash_hash_overflowAction_size_set(overflowActWidth);
	if (ret != AAL_E_OK) {
		printk("%s:%d: Fail to overflow Cache Hash Table. (ret %d)\n", __func__, __LINE__, ret);
		return ret;
	}

	ret = aal_hash_hash_dafAction_size_set(hash_default_hash_fib_length<<3/*bits*/);
	if (ret != AAL_E_OK) {
		printk("%s:%d: Fail to Default Cache Hash Table. (ret %d)\n", __func__, __LINE__, ret);
		return ret;
	}

	if_crc_ntfy_en = 1;// enable crc16 of type 0 store at meta data [31:16] and crc32 of type 0 store at meta data [63:32]
	_hash_misc_init(if_crc_ntfy_en);

	aal_hash_axi_read_write_outtrans_num_set(axi_read_outtrans_num, axi_write_outtrans_num);

	aal_hash_dbl_chk_fail_ctrl_set();

	aal_hash_hw_patch_set();

	return AAL_E_OK;
}

void _hash_tbls_exit(void)
{
	__aal_table_unregister(AAL_TABLE_HASH_MASK_TBL);
	__aal_table_unregister(AAL_TABLE_HASH_AGE_TBL);
	__aal_table_unregister(AAL_TABLE_HASH_HASH_TBL);
	__aal_table_unregister(AAL_TABLE_HASH_HASH_ACTION);
	__aal_table_unregister(AAL_TABLE_CACHE_HASH_TBL);
	__aal_table_unregister(AAL_TABLE_CACHE_HASH_ACTION_TBL);
	__aal_table_unregister(AAL_TABLE_HASH_OVERFLOW_TBL);
	__aal_table_unregister(AAL_TABLE_HASH_OVERFLOW_ACTION);
	__aal_table_unregister(AAL_TABLE_HASH_DEFAULT_ACTION);
}

/***************************************************************************
 * AAL table, FE_L3E_HS_IND_X for Overflow Table
 ***************************************************************************/

static aal_table_t overflow_tbl_table;

static int __overflow_tbl_entry_add(void *entry, unsigned int *rslt_idx)
{
	aal_table_t *table = &overflow_tbl_table;
	int i, ret;
	if ((entry == NULL) || (rslt_idx == NULL) || (table->entry == NULL)) return AAL_E_NULLPTR;

	/* Search the bucket to see if entry is added already */
	for (i = 0; i < table->max_entry; i++) {
		if ( (table->entry[i].data != NULL) && (!memcmp(table->entry[i].data, entry, table->entry_size)) ) {
			*rslt_idx = i; /* return the existing hash entry index */
			return AAL_E_EXIST;
		}
	}

	/* search empty entry to add */
	for (i = 0; i < table->max_entry; i++) {
		if (table->entry[i].data == NULL) {
			table->entry[i].data = ca_zalloc_trace(table->entry_size, GFP_ATOMIC, true);
			memcpy(table->entry[i].data, entry, table->entry_size);
			atomic_set(&table->entry[i].refcnt, 1);
			table->used_entry++;
			*rslt_idx = i;

			/* set to HW */
			ret = _hash_hw_entry_set(table, i);

			return AAL_E_OK;
		}
	}

	return AAL_E_TBLFULL;
}

static int __overflow_tbl_entry_add_by_idx(void *entry, unsigned int idx)
{
	aal_table_t *table = &overflow_tbl_table;
	int ret;

	if(idx >= table->max_entry) return AAL_E_OUTRANGE;
	if((entry == NULL) || (table->entry == NULL)) return AAL_E_NULLPTR;

	if(table->entry[idx].data != NULL)
	{
		if(!memcmp(table->entry[idx].data, entry, table->entry_size))
			return AAL_E_EXIST;
		else
			return AAL_E_ENTRY_USED;
	}

	table->entry[idx].data = ca_zalloc_trace(table->entry_size, GFP_ATOMIC, true);
	memcpy(table->entry[idx].data, entry, table->entry_size);
	atomic_set(&table->entry[idx].refcnt, 1);
	table->used_entry++;

	/* set to HW */
	ret = _hash_hw_entry_set(table, idx);
	return ret;
}


static int __overflow_tbl_entry_del(unsigned int idx)
{
	aal_table_t *table = &overflow_tbl_table;
	int ret;

	if (idx >= table->max_entry) return AAL_E_OUTRANGE;
	if ((table->entry == NULL) || (table->entry[idx].data == NULL)) return AAL_E_ENTRYNOTFOUND;

	if (atomic_dec_and_test(&table->entry[idx].refcnt)) {
		if (table->entry[idx].data != NULL)
			ca_free_trace(table->entry[idx].data);
		table->entry[idx].data = NULL;
		table->used_entry--;

		/* clear HW */
		if ((ret = __hash_hw_entry_clear(table, idx)) != AAL_E_OK) {
			return ret;
		}
	}

	return AAL_E_OK;
}

static int __overflow_tbl_entry_set(unsigned int idx, void *entry)
{
	aal_table_t *table = &overflow_tbl_table;
	int ret;

	if (idx >= table->max_entry) return AAL_E_OUTRANGE;
	if (entry == NULL) return AAL_E_NULLPTR;
	if ((table->entry == NULL) || (table->entry[idx].data == NULL)) return AAL_E_ENTRYNOTFOUND;

	memcpy(table->entry[idx].data, entry, table->entry_size);

	/* set to HW */
	if ((ret = _hash_hw_entry_set(table, idx)) != AAL_E_OK) {
		return ret;
	}

	return AAL_E_OK;
}

static int __overflow_tbl_entry_get(void *entry, unsigned int *rslt_idx)
{
	aal_table_t *table = &overflow_tbl_table;
	unsigned int i, remaining_used = table->used_entry;

	if ((entry == NULL) || (rslt_idx == NULL)) return AAL_E_NULLPTR;
	if (table->entry == NULL) return AAL_E_ENTRYNOTFOUND;

	for (i = 0; i < table->max_entry; i++) {
		if (remaining_used == 0) {
			return AAL_E_ENTRYNOTFOUND;
		}

		if (table->entry[i].data != NULL) {
			remaining_used--;

			if (!memcmp(table->entry[i].data, entry, table->entry_size)) {
				*rslt_idx = i;
				return AAL_E_OK;
			}
		}
	}

	return AAL_E_ENTRYNOTFOUND;
}

static int __overflow_tbl_entry_get_by_idx(unsigned int idx, void *entry)
{
	aal_table_t *table = &overflow_tbl_table;

	if (entry == NULL) return AAL_E_NULLPTR;
	if (idx >= table->max_entry) return AAL_E_OUTRANGE;
	if ((table->entry == NULL) || (table->entry[idx].data == NULL)) return AAL_E_ENTRYNOTFOUND;

	memcpy(entry, table->entry[idx].data, table->entry_size);

	return AAL_E_OK;
}

static int __overflow_tbl_table_flush(void)
{
	int i, ret;

	for (i = 0; i < overflow_tbl_table.max_entry; i++) {
		ret = __overflow_tbl_entry_del(i);
		if ((ret != AAL_E_OK) && (ret != AAL_E_ENTRYNOTFOUND))
			return ret;
	}

	return AAL_E_OK;
}

static int __overflow_tbl_get_avail_count(void)
{
	return generic_get_avail_count(&overflow_tbl_table);
}

static void __overflow_tbl_entry_print(unsigned int start_idx, int count)
{
	aal_table_t *table = &overflow_tbl_table;
	aal_overflow_hash_t entry;
	int end_idx;
	int i, ret;
	unsigned int refcnt;
	aal_hash_key_t *hash_key = NULL;
	unsigned int age, time_sec;

	if (start_idx >= table->max_entry) {
		printk(KERN_ERR "%s: Out of range! Max is %u, but start_idx is %u.\n", __func__, table->max_entry, start_idx);
		return;
	}

	if ((count < 0) || (start_idx + count > table->max_entry)) {
		end_idx = table->max_entry;
	} else {
		end_idx = start_idx + count;
	}

	printk(KERN_INFO "|===== Hash Overflow Table ==================================================|\n");

	for (i = start_idx; i < end_idx; i++) {
		/* get aging of each entry */
		ret = aal_hash_age_get(table->table_id, i, &age, &time_sec);
		if (ret != AAL_E_OK) {
			printk(KERN_INFO "ERROR! Fail to get aging of hash_idx %d. (ret=%d)\n", i, ret);
		}

		/* get each hash entry */
		if (ca_aal_table_sw_cache) {
			ret = __overflow_tbl_entry_get_by_idx(i, (void *) &entry);
		} else {
			ret = __hash_hw_entry_get(&overflow_tbl_table, i, (void *)&entry);
		}
		if ((ret == AAL_E_ENTRYNOTRSVD) || (ret == AAL_E_ENTRYNOTFOUND) || (ret == AAL_E_NULLPTR)) {
			printk(KERN_INFO "index %04d, NOT USED\n", i);
		} else {
			refcnt = atomic_read(&table->entry[i].refcnt);

			printk(KERN_INFO "index %04d, ref count %d\n", i, refcnt);
			printk(KERN_INFO "profile %d, crc16 0x%04x, crc32 0x%08x\n", entry.profile, entry.crc16, entry.crc32);
			printk(KERN_INFO "local_data 0x%016lx\n", table->entry[i].local_data);
			printk(KERN_INFO "age %d [%s], approximate %u seconds\n",
				age,
				(age == HASH_AGING_STATIC) ? "STATIC" : ((age == HASH_AGING_INVALID) ? "EXPIRED" : "AGING"),
				time_sec);

			hash_key = (aal_hash_key_t *) table->entry[i].local_data;
			if (hash_key != NULL)
				hash_key_dump(hash_key);
			else
				printk(KERN_INFO "\nLocal data of this entry does not contain hash key.\n");
		}
		printk(KERN_INFO "|------------------------------------------------------------------|\n");
		cond_resched();
	}
}

static aal_table_t overflow_tbl_table = {
	.table_id = AAL_TABLE_HASH_OVERFLOW_TBL,
	.table_name = "HashEngine Overflow Table",
	.max_entry = HASH_OVERFLOW_TBL_ENTRY_MAX,
	.used_entry = 0,
	.curr_ptr = 0,
	.entry_size = sizeof(aal_overflow_hash_t),
	.access_reg = L3FE_FE_L3E_HS_OVERFLOW_HASH_ACCESS,
	.data_reg_num = 2,
	.op = {
		.entry_add = __overflow_tbl_entry_add,
		.entry_add_by_idx = __overflow_tbl_entry_add_by_idx,
		.entry_del = __overflow_tbl_entry_del,
		.entry_set = __overflow_tbl_entry_set,
		.entry_get = __overflow_tbl_entry_get,
		.entry_get_by_idx = __overflow_tbl_entry_get_by_idx,
		.table_flush = __overflow_tbl_table_flush,
		.get_avail_count = __overflow_tbl_get_avail_count,
		.entry_print = __overflow_tbl_entry_print,
	},
};


/***************************************************************************
 * AAL table, FE_L3E_HS_IND_X for Hash Action
 ***************************************************************************/

static int __hash_action_entry_add(void *entry, unsigned int *rslt_idx)
{
	aal_table_t *table = &hash_action_table;
	int i, ret = AAL_E_OK;

	if ((entry == NULL) || (rslt_idx == NULL) || (table->entry == NULL)) return AAL_E_NULLPTR;

	/* Search the bucket to see if entry is added already */
	for (i = 0; i < table->max_entry; i++) {
		if ( (table->entry[i].data != NULL) && (!memcmp(table->entry[i].data, entry, table->entry_size)) ) {
			*rslt_idx = i; /* return the existing hash action entry index */
			return AAL_E_EXIST;
		}
	}

	/* search empty entry to add */
	for (i = 0; i < table->max_entry; i++) {
		if (table->entry[i].data == NULL) {
			table->entry[i].data = ca_zalloc_trace(table->entry_size, GFP_ATOMIC, true);
			memcpy(table->entry[i].data, entry, table->entry_size);
			atomic_set(&table->entry[i].refcnt, 1);
			table->used_entry++;
			*rslt_idx = i;

			/* set to HW */
			ret = _hash_ddr_entry_set(table, i);

			return AAL_E_OK;
		}
	}

	ret = AAL_E_TBLFULL;
	return ret;
}

static int __hash_action_entry_add_by_idx(void *entry, unsigned int idx)
{
	aal_table_t *table = &hash_action_table;
	int ret;

	if (idx >= table->max_entry) return AAL_E_OUTRANGE;
	if (entry == NULL) return AAL_E_NULLPTR;

	if (table->entry[idx].data != NULL) {
		// support entry update
		table->used_entry--;
		goto ENTRY_UPDATE;
	}

	table->entry[idx].data = ca_zalloc_trace(table->entry_size, GFP_ATOMIC, true);
ENTRY_UPDATE:
	memcpy(table->entry[idx].data, entry, table->entry_size);
	atomic_set(&table->entry[idx].refcnt, 1);
	table->used_entry++;

	/* set to HW */
	if ((ret = _hash_ddr_entry_set(table, idx)) != AAL_E_OK) {
		return ret;
	}

	return AAL_E_OK;
}

static int __hash_action_entry_del(unsigned int idx)
{
	aal_table_t *table = &hash_action_table;
	int ret;

	if (idx >= table->max_entry) return AAL_E_OUTRANGE;
	if ((table->entry == NULL) || (table->entry[idx].data == NULL)) return AAL_E_ENTRYNOTFOUND;

	if (atomic_dec_and_test(&table->entry[idx].refcnt)) {
		if (table->entry[idx].data != NULL)
			ca_free_trace(table->entry[idx].data);
		table->entry[idx].data = NULL;
		table->used_entry--;

		/* clear entry in DDR */
		if ((ret = _hash_ddr_entry_clear(table, idx)) != AAL_E_OK) {
			return ret;
		}
	}
	return AAL_E_OK;
}

static int __hash_action_entry_set(unsigned int idx, void *entry)
{
	aal_table_t *table = &hash_action_table;
	int ret;

	if (idx >= table->max_entry) return AAL_E_OUTRANGE;
	if (entry == NULL) return AAL_E_NULLPTR;
	if ((table->entry == NULL) || (table->entry[idx].data == NULL)) return AAL_E_ENTRYNOTFOUND;

	memcpy(table->entry[idx].data, entry, table->entry_size);

	/* set to HW */
	if ((ret = _hash_ddr_entry_set(table, idx)) != AAL_E_OK) {
		return ret;
	}

	return AAL_E_OK;
}

static int __hash_action_entry_get(void *entry, unsigned int *rslt_idx)
{
	aal_table_t *table = &hash_action_table;
	unsigned int i, remaining_used = table->used_entry;

	if ((entry == NULL) || (rslt_idx == NULL)) return AAL_E_NULLPTR;
	if (table->entry == NULL) return AAL_E_ENTRYNOTFOUND;

	for (i = 0; i < table->max_entry; i++) {
		if (remaining_used == 0) {
			return AAL_E_ENTRYNOTFOUND;
		}

		if (table->entry[i].data != NULL) {
			remaining_used--;

			if (!memcmp(table->entry[i].data, entry, table->entry_size)) {
				*rslt_idx = i;
				return AAL_E_OK;
			}
		}
	}

	return AAL_E_ENTRYNOTFOUND;
}

static int __hash_action_entry_get_by_idx(unsigned int idx, void *entry)
{
	aal_table_t *table = &hash_action_table;

	if (entry == NULL) return AAL_E_NULLPTR;
	if (idx >= table->max_entry) return AAL_E_OUTRANGE;
	if ((table->entry == NULL) || (table->entry[idx].data == NULL)) return AAL_E_ENTRYNOTFOUND;

	memcpy(entry, table->entry[idx].data, table->entry_size);

	return AAL_E_OK;
}

static int __hash_action_table_flush(void)
{
	int i, ret;

	for (i = 0; i < hash_action_table.max_entry; i++) {
		ret = __hash_action_entry_del(i);
		if ((ret != AAL_E_OK) && (ret != AAL_E_ENTRYNOTFOUND))
			return ret;
	}

	return AAL_E_OK;
}

static int __hash_action_get_avail_count(void)
{
	return generic_get_avail_count(&hash_action_table);
}

static void __hash_action_entry_print(unsigned int start_idx, int count)
{
	aal_table_t *table = &hash_action_table;
	hash_hash_action_entry_t entry={0};
	int end_idx;
	int i, ret;
	unsigned int refcnt;

	if (start_idx >= table->max_entry) {
		printk(KERN_ERR "%s: Out of range! Max is %u, but start_idx is %u.\n", __func__, table->max_entry, start_idx);
		return;
	}

	if ((count < 0) || (start_idx + count > table->max_entry)) {
		end_idx = table->max_entry;
	} else {
		end_idx = start_idx + count;
	}

	printk(KERN_INFO "|===== Hash Action Table (empty means entry is unused) =======================================|\n");

	for (i = start_idx; i < end_idx; i++) {
		if (ca_aal_table_sw_cache) {
			ret = __hash_action_entry_get_by_idx(i, (void *) &entry);
		} else {
			ret = _hash_ddr_entry_get(&hash_action_table, i, (unsigned int *)&entry);
		}
		if ((ret == AAL_E_ENTRYNOTRSVD) || (ret == AAL_E_ENTRYNOTFOUND) || (ret == AAL_E_NULLPTR)) {
			/* Don't print anything */
		} else {
			refcnt = atomic_read(&table->entry[i].refcnt);
			printk(KERN_INFO "| index %04d | ref count %d\n", i, refcnt);
			printk(KERN_INFO "local_data 0x%016lx\n", table->entry[i].local_data);
			printk(KERN_INFO "raw_data %016llx %016llx %016llx %016llx %016llx %016llx %016llx %016llx\n",
					entry.reserved_7, entry.reserved_6, entry.reserved_5, entry.reserved_4,
					entry.reserved_3, entry.reserved_2, entry.reserved_1, entry.reserved_0);

			/* action group mask is stored in local_data of each entry */
			hash_action_dump((unsigned int) table->entry[i].local_data, &entry);

			printk(KERN_INFO "|------------------------------------------------------------------|\n");
		}
		cond_resched();
	}
}

static aal_table_t hash_action_table = {
	.table_id = AAL_TABLE_HASH_HASH_ACTION,
	.table_name = "HashEngine Hash Action Table",
	.max_entry = HASH_HASH_ACTION_ENTRY_MAX,
	.used_entry = 0,
	.curr_ptr = 0,
	.entry_size = sizeof(hash_hash_action_entry_t),
	.data_reg_num = 6,
	.op = {
		.entry_add = __hash_action_entry_add,
		.entry_add_by_idx = __hash_action_entry_add_by_idx,
		.entry_del = __hash_action_entry_del,
		.entry_set = __hash_action_entry_set,
		.entry_get = __hash_action_entry_get,
		.entry_get_by_idx = __hash_action_entry_get_by_idx,
		.table_flush = __hash_action_table_flush,
		.get_avail_count = __hash_action_get_avail_count,
		.entry_print = __hash_action_entry_print,
	},
};

/***************************************************************************
 * AAL table, FE_L3E_HS_IND_X for Overflow Action
 ***************************************************************************/

static int __overflow_action_entry_add_by_idx(void *entry, unsigned int idx)
{
	aal_table_t *table = &overflow_action_table;
	int ret;

	if (idx >= table->max_entry) return AAL_E_OUTRANGE;
	if (entry == NULL) return AAL_E_NULLPTR;

	if (table->entry[idx].data != NULL) {
		// support entry update
		table->used_entry--;
		goto ENTRY_UPDATE;
	}

	table->entry[idx].data = ca_zalloc_trace(table->entry_size, GFP_ATOMIC, true);
ENTRY_UPDATE:
	memcpy(table->entry[idx].data, entry, table->entry_size);
	atomic_set(&table->entry[idx].refcnt, 1);
	table->used_entry++;

	/* set to HW */
	if ((ret = _hash_ddr_entry_set(table, idx)) != AAL_E_OK) {
		return ret;
	}

	return AAL_E_OK;
}

static int __overflow_action_entry_del(unsigned int idx)
{
	aal_table_t *table = &overflow_action_table;
	int ret;

	if (idx >= table->max_entry) return AAL_E_OUTRANGE;
	if ((table->entry == NULL) || (table->entry[idx].data == NULL)) return AAL_E_ENTRYNOTFOUND;

	if (atomic_dec_and_test(&table->entry[idx].refcnt)) {
		if (table->entry[idx].data != NULL)
			ca_free_trace(table->entry[idx].data);
		table->entry[idx].data = NULL;
		table->used_entry--;

		/* clear entry in DDR */
		if ((ret = _hash_ddr_entry_clear(table, idx)) != AAL_E_OK) {
			return ret;
		}
	}

	return AAL_E_OK;
}

static int __overflow_action_entry_set(unsigned int idx, void *entry)
{
	aal_table_t *table = &overflow_action_table;
	int ret;

	if (idx >= table->max_entry) return AAL_E_OUTRANGE;
	if (entry == NULL) return AAL_E_NULLPTR;
	if ((table->entry == NULL) || (table->entry[idx].data == NULL)) return AAL_E_ENTRYNOTFOUND;

	memcpy(table->entry[idx].data, entry, table->entry_size);

	/* set to HW */
	if ((ret = _hash_ddr_entry_set(table, idx)) != AAL_E_OK) {
		return ret;
	}

	return AAL_E_OK;
}

static int __overflow_action_entry_get(void *entry, unsigned int *rslt_idx)
{
	aal_table_t *table = &overflow_action_table;
	unsigned int i, remaining_used = table->used_entry;

	if ((entry == NULL) || (rslt_idx == NULL)) return AAL_E_NULLPTR;
	if (table->entry == NULL) return AAL_E_ENTRYNOTFOUND;

	for (i = 0; i < table->max_entry; i++) {
		if (remaining_used == 0) {
			return AAL_E_ENTRYNOTFOUND;
		}

		if (table->entry[i].data != NULL) {
			remaining_used--;

			if (!memcmp(table->entry[i].data, entry, table->entry_size)) {
				*rslt_idx = i;
				return AAL_E_OK;
			}
		}
	}

	return AAL_E_ENTRYNOTFOUND;
}

static int __overflow_action_entry_get_by_idx(unsigned int idx, void *entry)
{
	aal_table_t *table = &overflow_action_table;

	if (entry == NULL) return AAL_E_NULLPTR;
	if (idx >= table->max_entry) return AAL_E_OUTRANGE;
	if ((table->entry == NULL) || (table->entry[idx].data == NULL)) return AAL_E_ENTRYNOTFOUND;

	memcpy(entry, table->entry[idx].data, table->entry_size);

	return AAL_E_OK;
}

static int __overflow_action_table_flush(void)
{
	int i, ret;

	for (i = 0; i < overflow_action_table.max_entry; i++) {
		ret = __overflow_action_entry_del(i);
		if ((ret != AAL_E_OK) && (ret != AAL_E_ENTRYNOTFOUND))
			return ret;
	}

	return AAL_E_OK;
}

static int __overflow_action_get_avail_count(void)
{
	return generic_get_avail_count(&overflow_action_table);
}

static void __overflow_action_entry_print(unsigned int start_idx, int count)
{
	aal_table_t *table = &overflow_action_table;
	hash_overflow_action_entry_t entry;
	int end_idx;
	int i, ret;
	unsigned int refcnt;

	if (start_idx >= table->max_entry) {
		printk(KERN_ERR "%s: Out of range! Max is %u, but start_idx is %u.\n", __func__, table->max_entry, start_idx);
		return;
	}

	if ((count < 0) || (start_idx + count > table->max_entry)) {
		end_idx = table->max_entry;
	} else {
		end_idx = start_idx + count;
	}

	printk(KERN_INFO "|===== Hash Overflow Action Table ==================================================|\n");

	for (i = start_idx; i < end_idx; i++) {
		if (ca_aal_table_sw_cache) {
			ret = __overflow_action_entry_get_by_idx(i, (void *) &entry);
		} else {
			ret = _hash_ddr_entry_get(&overflow_action_table, i, (unsigned int *)&entry);
		}
		if ((ret == AAL_E_ENTRYNOTRSVD) || (ret == AAL_E_ENTRYNOTFOUND) || (ret == AAL_E_NULLPTR)) {
			printk(KERN_INFO "| index %04d | NOT USED\n", i);
		} else {
			refcnt = atomic_read(&table->entry[i].refcnt);
			printk(KERN_INFO "| index %04d | ref count %d\n", i, refcnt);
			printk(KERN_INFO "local_data 0x%016lx\n", table->entry[i].local_data);
			printk(KERN_INFO "raw_data %016llx %016llx %016llx %016llx %016llx %016llx %016llx %016llx\n",
					entry.reserved_7, entry.reserved_6, entry.reserved_5, entry.reserved_4,
					entry.reserved_3, entry.reserved_2, entry.reserved_1, entry.reserved_0);

			/* action group mask is stored in local_data of each entry */
			hash_action_dump((unsigned int) table->entry[i].local_data, (hash_hash_action_entry_t *)&entry);
		}
		printk(KERN_INFO "|------------------------------------------------------------------|\n");
		cond_resched();
	}
}

static aal_table_t overflow_action_table = {
	.table_id = AAL_TABLE_HASH_OVERFLOW_ACTION,
	.table_name = "HashEngine Overflow Action Table",
	.max_entry = HASH_OVERFLOW_ACTION_ENTRY_MAX,
	.used_entry = 0,
	.curr_ptr = 0,
	.entry_size = sizeof(hash_overflow_action_entry_t),
	.data_reg_num = 6,
	.op = {
		.entry_add = NULL,
		.entry_add_by_idx = __overflow_action_entry_add_by_idx,
		.entry_del = __overflow_action_entry_del,
		.entry_set = __overflow_action_entry_set,
		.entry_get = __overflow_action_entry_get,
		.entry_get_by_idx = __overflow_action_entry_get_by_idx,
		.table_flush = __overflow_action_table_flush,
		.get_avail_count = __overflow_action_get_avail_count,
		.entry_print = __overflow_action_entry_print,
	},
};


/***************************************************************************
 * AAL table, FE_L3E_HS_IND_X for Default Action
 ***************************************************************************/
static int __default_action_entry_add(void *entry, unsigned int *rslt_idx)
{
	aal_table_t *table = &default_action_table;
	int i, j, ret = AAL_E_OK;
	uint32_t *pData;
	uint32_t regOff;

	if ((entry == NULL) || (rslt_idx == NULL) || (table->entry == NULL)) return AAL_E_NULLPTR;


	/* Search the bucket to see if entry is added already */
	for (i = 0; i < table->max_entry; i++) {
		if ( (table->entry[i].data != NULL) && (!memcmp(table->entry[i].data, entry, table->entry_size)) ) {
			*rslt_idx = i; /* return the existing default action entry index */
			atomic_inc(&table->entry[*rslt_idx].refcnt);
			return AAL_E_EXIST;
		}
	}

	/* search empty entry to add */
	for (i = 0; i < table->max_entry; i++) {
		if (table->entry[i].data == NULL) {
			table->entry[i].data = ca_zalloc_trace(table->entry_size, GFP_ATOMIC, true);
			memcpy(table->entry[i].data, entry, table->entry_size);
			atomic_set(&table->entry[i].refcnt, 1);
			table->used_entry++;
			*rslt_idx = i;

			/* set to HW */
			if(hash_flow_default_fib_internal_reg_mode)
			{
				pData = table->entry[i].data;
				for(j = 0 ; j < INTERNAL_REG_DEFAULT_FIB_PER_ENTRY_REG_CNT ; j++)
				{
					regOff = ((i*INTERNAL_REG_DEFAULT_FIB_PER_ENTRY_REG_CNT) + j) << 2;
					CA_NE_REG_WRITE(*(pData+j), L3FE_FE_L3E_HS_DEF_REG0_ETY0 + regOff);
				}
			}
			else
				ret = _hash_ddr_entry_set(table, i);
			return AAL_E_OK;
		}
	}

	ret = AAL_E_TBLFULL;
	return ret;
}

#if 0
static int __default_action_entry_add_by_idx(void *entry, unsigned int idx)
{
	unsigned long flags;
	aal_table_t *table = &default_action_table;
	int ret;

	if (idx >= table->max_entry) return AAL_E_OUTRANGE;
	if (entry == NULL) return AAL_E_NULLPTR;

	if (table->entry[idx].data != NULL) {
		return AAL_E_ENTRY_USED;
	}

	table->entry[idx].data = ca_zalloc_trace(table->entry_size, GFP_ATOMIC, true);
	memcpy(table->entry[idx].data, entry, table->entry_size);
	atomic_set(&table->entry[idx].refcnt, 1);
	table->used_entry++;

	/* set to HW */
	if ((ret = _hash_ddr_entry_set(table, idx)) != AAL_E_OK) {
		return ret;
	}

	return AAL_E_OK;
}
#endif

static int __default_action_entry_del(unsigned int idx)
{
	aal_table_t *table = &default_action_table;
	int ret;
	uint32_t i, regOff;

	if (idx >= table->max_entry) return AAL_E_OUTRANGE;
	if ((table->entry == NULL) || (table->entry[idx].data == NULL)) return AAL_E_ENTRYNOTFOUND;

	if (atomic_dec_and_test(&table->entry[idx].refcnt)) {
		if (table->entry[idx].data != NULL)
			ca_free_trace(table->entry[idx].data);
		table->entry[idx].data = NULL;
		table->used_entry--;

		if(hash_flow_default_fib_internal_reg_mode)
		{
			for(i = 0 ; i < INTERNAL_REG_DEFAULT_FIB_PER_ENTRY_REG_CNT ; i++)
			{
				regOff = ((idx*INTERNAL_REG_DEFAULT_FIB_PER_ENTRY_REG_CNT) + i) << 2;
				CA_NE_REG_WRITE(0, L3FE_FE_L3E_HS_DEF_REG0_ETY0 + regOff);
				return AAL_E_OK;
			}
		}
		else
		{
			/* clear entry in DDR */
			if ((ret = _hash_ddr_entry_clear(table, idx)) != AAL_E_OK) {
				return ret;
			}
		}
	}

	return AAL_E_OK;
}

static int __default_action_entry_set(unsigned int idx, void *entry)
{
	aal_table_t *table = &default_action_table;
	int ret;
	uint32_t i, regOff;
	uint32_t *pData;

	if (idx >= table->max_entry) return AAL_E_OUTRANGE;
	if (entry == NULL) return AAL_E_NULLPTR;
	if ((table->entry == NULL) || (table->entry[idx].data == NULL)) return AAL_E_ENTRYNOTFOUND;

	memcpy(table->entry[idx].data, entry, table->entry_size);

	/* set to HW */
	if(hash_flow_default_fib_internal_reg_mode)
	{
		pData = table->entry[idx].data;
		for(i = 0 ; i < INTERNAL_REG_DEFAULT_FIB_PER_ENTRY_REG_CNT ; i++)
		{
			regOff = ((idx*INTERNAL_REG_DEFAULT_FIB_PER_ENTRY_REG_CNT) + i) << 2;
			CA_NE_REG_WRITE(*(pData+i), L3FE_FE_L3E_HS_DEF_REG0_ETY0 + regOff);
		}
	}
	else
	{
		if ((ret = _hash_ddr_entry_set(table, idx)) != AAL_E_OK) {
			return ret;
		}
	}

	return AAL_E_OK;
}

static int __default_action_entry_get(void *entry, unsigned int *rslt_idx)
{
	aal_table_t *table = &default_action_table;
	unsigned int i, remaining_used = table->used_entry;

	if ((entry == NULL) || (rslt_idx == NULL)) return AAL_E_NULLPTR;
	if (table->entry == NULL) return AAL_E_ENTRYNOTFOUND;

	for (i = 0; i < table->max_entry; i++) {
		if (remaining_used == 0) {
			return AAL_E_ENTRYNOTFOUND;
		}

		if (table->entry[i].data != NULL) {
			remaining_used--;

			if (!memcmp(table->entry[i].data, entry, table->entry_size)) {
				*rslt_idx = i;
				return AAL_E_OK;
			}
		}
	}

	return AAL_E_ENTRYNOTFOUND;
}

static int __default_action_entry_get_by_idx(unsigned int idx, void *entry)
{
	aal_table_t *table = &default_action_table;

	if (entry == NULL) return AAL_E_NULLPTR;
	if (idx >= table->max_entry) return AAL_E_OUTRANGE;
	if ((table->entry == NULL) || (table->entry[idx].data == NULL)) return AAL_E_ENTRYNOTFOUND;

	memcpy(entry, table->entry[idx].data, table->entry_size);

	return AAL_E_OK;
}

static int __default_action_table_flush(void)
{
	int i, ret;

	for (i = 0; i < default_action_table.max_entry; i++) {
		ret = __default_action_entry_del(i);
		if ((ret != AAL_E_OK) && (ret != AAL_E_ENTRYNOTFOUND))
			return ret;
	}

	return AAL_E_OK;
}

static int __default_action_get_avail_count(void)
{
	return generic_get_avail_count(&default_action_table);
}

static void __default_action_entry_print(unsigned int start_idx, int count)
{
	aal_table_t *table = &default_action_table;
	hash_hash_action_entry_t entry;
	int end_idx;
	int i, ret = AAL_E_OK;
	unsigned int refcnt;
	uint32_t j, regOff;
	uint32_t* pData;

	if (start_idx >= table->max_entry) {
		printk(KERN_ERR "%s: Out of range! Max is %u, but start_idx is %u.\n", __func__, table->max_entry, start_idx);
		return;
	}

	if ((count < 0) || (start_idx + count > table->max_entry)) {
		end_idx = table->max_entry;
	} else {
		end_idx = start_idx + count;
	}

	printk(KERN_INFO "|===== Hash Default Action Table ==================================================|\n");

	for (i = start_idx; i < end_idx; i++) {
		if (ca_aal_table_sw_cache) {
			ret = aal_entry_get_by_idx(AAL_TABLE_HASH_DEFAULT_ACTION, i, (void *) &entry);
		} else {
			if(hash_flow_default_fib_internal_reg_mode)
			{
				pData = (uint32_t *)(&entry);
				for(j = 0 ; j < INTERNAL_REG_DEFAULT_FIB_PER_ENTRY_REG_CNT ; j++)
				{
					regOff = ((i*INTERNAL_REG_DEFAULT_FIB_PER_ENTRY_REG_CNT) + j) << 2;
					*(pData+j) = CA_NE_REG_READ(L3FE_FE_L3E_HS_DEF_REG0_ETY0 + regOff);
				}
			}
			else
				ret = _hash_ddr_entry_get(&default_action_table, i, (unsigned int *)&entry);
		}
		if ((ret == AAL_E_ENTRYNOTRSVD) || (ret == AAL_E_ENTRYNOTFOUND) || (ret == AAL_E_NULLPTR)) {
			printk(KERN_INFO "| index %04d | NOT USED\n", i);
		} else {
			refcnt = atomic_read(&table->entry[i].refcnt);
			printk(KERN_INFO "| index %04d | ref count %d\n", i, refcnt);
			printk(KERN_INFO "local_data 0x%016lx\n", table->entry[i].local_data);
			printk(KERN_INFO "raw_data %016llx %016llx %016llx %016llx %016llx %016llx %016llx %016llx\n",
					entry.reserved_7, entry.reserved_6, entry.reserved_5, entry.reserved_4,
					entry.reserved_3, entry.reserved_2, entry.reserved_1, entry.reserved_0);

			/* action group mask is stored in local_data of each entry */
			hash_action_dump((unsigned int) table->entry[i].local_data, (hash_hash_action_entry_t *)&entry);
		}
		printk(KERN_INFO "|------------------------------------------------------------------|\n");
		cond_resched();
	}
}

static aal_table_t default_action_table = {
	.table_id = AAL_TABLE_HASH_DEFAULT_ACTION,
	.table_name = "HashEngine Default Action Table",
	.max_entry = 0, // HASH_DEFAULT_ACTION_ENTRY_MAX or INTERNAL_REG_DEFAULT_FIB_ENTRY_CNT (according to SCFG config) , initial at _hash_tbls_init
	.used_entry = 0,
	.curr_ptr = 0,
	.entry_size = sizeof(hash_default_action_entry_t),
	.data_reg_num = 6,
	.op = {
		.entry_add = __default_action_entry_add,
		.entry_add_by_idx = NULL,
		.entry_del = __default_action_entry_del,
		.entry_set = __default_action_entry_set,
		.entry_get = __default_action_entry_get,
		.entry_get_by_idx = __default_action_entry_get_by_idx,
		.table_flush = __default_action_table_flush,
		.get_avail_count = __default_action_get_avail_count,
		.entry_print = __default_action_entry_print,
	},
};

/***************************************************************************
 * Hash Engine Initialization
 ***************************************************************************/

int aal_hash_cache_invalidate(unsigned int hash_idx, unsigned int hash_crc16)
{
	int i;
	unsigned int slot;
	L3FE_FE_L3E_HS_CACHE_CTRL_t cache_ctrl;
	L3FE_FE_L3E_HS_CACHE_CTRL_REQ_t cache_ctrl_req;
	L3FE_FE_L3E_HS_CACHE_CTRL_STS_t cache_ctrl_sts;

	memset((void *) &cache_ctrl, 0, sizeof(cache_ctrl));
	memset((void *) &cache_ctrl_req, 0, sizeof(cache_ctrl_req));
	memset((void *) &cache_ctrl_sts, 0, sizeof(cache_ctrl_sts));

	slot = hash_idx & (hb_width_array[g_hb_size] - 1);

	cache_ctrl.bf.crc16 = hash_crc16;
	cache_ctrl.bf.slot = slot & 0x1f;
	cache_ctrl.bf.cmd = 0x1; /* 1: Cache Invalidate One Entry */

	CA_NE_REG_WRITE(cache_ctrl.wrd, L3FE_FE_L3E_HS_CACHE_CTRL);

	/* check the ctrl is idle */
	i = 0;
	do {
		cache_ctrl_req.wrd = CA_NE_REG_READ(L3FE_FE_L3E_HS_CACHE_CTRL_REQ);
	} while ((0x1 & cache_ctrl_req.bf.req_sts) && (++i < TABLE_TRY_TIMEOUT));
	if (i >= TABLE_TRY_TIMEOUT)
		return AAL_E_ACCESSINCOMP;	/* ACCESS can't complete */

	/* Writing-1 to req_sts will trigger command request. */
	cache_ctrl_req.bf.req_sts = 0x1;
	CA_NE_REG_WRITE(cache_ctrl_req.wrd, L3FE_FE_L3E_HS_CACHE_CTRL_REQ);

	/* wait for it to be completed */
	i = 0;
	do {
		cache_ctrl_req.wrd = CA_NE_REG_READ(L3FE_FE_L3E_HS_CACHE_CTRL_REQ);
	} while ((0x1 & cache_ctrl_req.bf.req_sts) && (++i < TABLE_TRY_TIMEOUT));
	if (i >= TABLE_TRY_TIMEOUT)
		return AAL_E_ACCESSINCOMP;	/* ACCESS can't complete */

	cache_ctrl_sts.wrd = CA_NE_REG_READ(L3FE_FE_L3E_HS_CACHE_CTRL_STS);

	if (ca_aal_debug & AAL_DBG_HASH) {
		if(cache_ctrl_sts.bf.err_nch)
			printk("Hash Cache Invalidate: the hash entry is not cached. This is a non-fatal error.\n");
		else
			printk("Hash Cache Invalidate: cache_ctrl_sts: 0x%x\n", cache_ctrl_sts.wrd);
	}
	return AAL_E_OK;

}

int aal_hash_cache_allocation(
	unsigned int hash_idx,
	unsigned int hash_crc16,
	unsigned char loc,
	unsigned char age,
	unsigned char priority)
{
	int i;
	unsigned int slot;
	L3FE_FE_L3E_HS_CACHE_CTRL_t cache_ctrl;
	L3FE_FE_L3E_HS_CACHE_CTRL_REQ_t cache_ctrl_req;
	L3FE_FE_L3E_HS_CACHE_CTRL_STS_t cache_ctrl_sts;

	memset((void *) &cache_ctrl, 0, sizeof(cache_ctrl));
	memset((void *) &cache_ctrl_req, 0, sizeof(cache_ctrl_req));
	memset((void *) &cache_ctrl_sts, 0, sizeof(cache_ctrl_sts));

	slot = hash_idx & (hb_width_array[g_hb_size] - 1);

	cache_ctrl.bf.slot = slot & 0x1f;		/* slot[4:0] */
	cache_ctrl.bf.crc16 = hash_crc16;	/* crc16[15:0] */
	cache_ctrl.bf.loc = loc & 0x1;		/* loc[0] */
	cache_ctrl.bf.age = age & 0x3;		/* age[1:0] */
	cache_ctrl.bf.pri = priority & 0x3;	/* pri[1:0] */

	cache_ctrl.bf.cmd = 0x0; /* 0: Cache Allocation (one entry) */

	CA_NE_REG_WRITE(cache_ctrl.wrd, L3FE_FE_L3E_HS_CACHE_CTRL);

	/* check the ctrl is idle */
	i = 0;
	do {
		cache_ctrl_req.wrd = CA_NE_REG_READ(L3FE_FE_L3E_HS_CACHE_CTRL_REQ);
	} while ((0x1 & cache_ctrl_req.bf.req_sts) && (++i < TABLE_TRY_TIMEOUT));
	if (i >= TABLE_TRY_TIMEOUT)
		return AAL_E_ACCESSINCOMP;	/* ACCESS can't complete */

	/* Writing-1 to req_sts will trigger command request. */
	cache_ctrl_req.bf.req_sts = 0x1;
	CA_NE_REG_WRITE(cache_ctrl_req.wrd, L3FE_FE_L3E_HS_CACHE_CTRL_REQ);

	/* wait for it to be completed */
	i = 0;
	do {
		cache_ctrl_req.wrd = CA_NE_REG_READ(L3FE_FE_L3E_HS_CACHE_CTRL_REQ);
	} while ((0x1 & cache_ctrl_req.bf.req_sts) && (++i < TABLE_TRY_TIMEOUT));
	if (i >= TABLE_TRY_TIMEOUT)
		return AAL_E_ACCESSINCOMP;	/* ACCESS can't complete */

	cache_ctrl_sts.wrd = CA_NE_REG_READ(L3FE_FE_L3E_HS_CACHE_CTRL_STS);

	if (ca_aal_debug & AAL_DBG_HASH) {
		if(cache_ctrl_sts.bf.sts_evict)
			printk("Cache Allocation Success: One cache entry with lower priority is evicted.\n");

		//debug_Aaron
		printk("Cache Allocation Matched Cache Entry's loc: %d\n", cache_ctrl_sts.bf.sts_match_loc);

		if(cache_ctrl_sts.bf.sts_match)
			printk("Cache Allocation Success: This hash entry has been cached already.\n");

		if(cache_ctrl_sts.bf.err_free)
			printk("Cache Allocation Error: there is no available way.\n");

		if(cache_ctrl_sts.bf.err_hash)
			printk("Cache Allocation Error: It is an invalid hash entry.\n");
	}

	return AAL_E_OK;

}

int aal_hash_cache_hash_index_get(
CA_IN	unsigned int hash_idx,
CA_OUT	unsigned int *cache_hash_idx)
{
	int i, cache_base_idx;
	int aal_ret = AAL_E_OK;
	aal_hash_value_t mainhash_sw_entry;
	aal_cache_hash_t cache_entry;
	unsigned int slot = (hash_idx & (hb_width_array[g_hb_size] - 1));

	if(cache_hash_idx==NULL)
		return AAL_E_INVALID;
	if(aal_entry_get_by_idx(AAL_TABLE_HASH_HASH_TBL, hash_idx, &mainhash_sw_entry) != AAL_E_OK)
		return AAL_E_INVALID;

	//search cache index
	{
		if(g_ct_fib_mode == HASH_CACHE_FIB_MODE_INTERNAL_SRAM_HALF_ENTRY)
			cache_base_idx = mainhash_sw_entry.crc16 & 0x7FFFFFFF;
		else
			cache_base_idx = mainhash_sw_entry.crc16;
		switch(g_ct_size)
		{
			case HASH_CT_SIZE_NUM_2K:
				cache_base_idx = cache_base_idx >> 10;
				break;
			case HASH_CT_SIZE_NUM_1K:
				cache_base_idx = cache_base_idx >> 11;
				break;
			case HASH_CT_SIZE_NUM_512:
				cache_base_idx = cache_base_idx >> 12;
				break;
			case HASH_CT_SIZE_NUM_256:
				cache_base_idx = cache_base_idx >> 13;
				break;
			default:
				return AAL_E_ACCESSINCOMP;
		}
		cache_base_idx = cache_base_idx << 5;
		// search 32 way cache entry to get cache index
		for(i = 0 ; i < 32 ; i++)
		{
			aal_ret = aal_entry_get_by_idx(AAL_TABLE_CACHE_HASH_TBL, (cache_base_idx + i), &cache_entry);

			if(aal_ret == AAL_E_OK)
			{
				if((cache_entry.cache_key.crc32 == mainhash_sw_entry.crc32)
					&& (cache_entry.cache_key.crc16 == (mainhash_sw_entry.crc16&0x1FFF))
					&& (cache_entry.cache_key.slot == slot))
				{
					*cache_hash_idx = (cache_base_idx + i);
					return AAL_E_OK;
				}
			}
		}
	}

	return AAL_E_ENTRYNOTFOUND;
}


int aal_hash_cache_aqm_static_entry_add(
CA_IN	unsigned int hash_idx,
CA_OUT	unsigned int *cache_hash_idx)
{
	int i, ret = AAL_E_OK, cache_base_idx;
	int aal_ret = AAL_E_OK;
	aal_hash_value_t mainhash_sw_entry;
	aal_cache_hash_t cache_entry;
	l3fe_hash_aqm_flow_mib_tbl_entry_t aqm_flow_mib;
	unsigned int slot;
	bool if_cache_find = FALSE;
	L3FE_FE_L3E_HS_CACHE_CTRL_t cache_ctrl;
	L3FE_FE_L3E_HS_CACHE_CTRL_REQ_t cache_ctrl_req;
	L3FE_FE_L3E_HS_CACHE_CTRL_STS_t cache_ctrl_sts;

	if(cache_hash_idx==NULL)
		return AAL_E_INVALID;
	if(aal_entry_get_by_idx(AAL_TABLE_HASH_HASH_TBL, hash_idx, &mainhash_sw_entry) != AAL_E_OK)
		return AAL_E_INVALID;

	memset((void *) &cache_ctrl, 0, sizeof(cache_ctrl));
	memset((void *) &cache_ctrl_req, 0, sizeof(cache_ctrl_req));
	memset((void *) &cache_ctrl_sts, 0, sizeof(cache_ctrl_sts));

	slot = hash_idx & (hb_width_array[g_hb_size] - 1);

	cache_ctrl.bf.slot = slot & 0x1f;				/* slot[4:0] */
	cache_ctrl.bf.crc16 = mainhash_sw_entry.crc16;	/* crc16[15:0] */
	cache_ctrl.bf.loc = 1;							/* 1: Check_Action is cached */
	cache_ctrl.bf.age = 3;							/* 3: lock down entry, never aged out */
	cache_ctrl.bf.pri = 3;
	cache_ctrl.bf.cmd = 0x0;						/* 0: Cache Allocation (one entry) */

	CA_NE_REG_WRITE(cache_ctrl.wrd, L3FE_FE_L3E_HS_CACHE_CTRL);

	/* check the ctrl is idle */
	i = 0;
	do {
		cache_ctrl_req.wrd = CA_NE_REG_READ(L3FE_FE_L3E_HS_CACHE_CTRL_REQ);
	} while ((0x1 & cache_ctrl_req.bf.req_sts) && (++i < TABLE_TRY_TIMEOUT));
	if (i >= TABLE_TRY_TIMEOUT)
		return AAL_E_ACCESSINCOMP;	/* ACCESS can't complete */

	/* Writing-1 to req_sts will trigger command request. */
	cache_ctrl_req.bf.req_sts = 0x1;
	CA_NE_REG_WRITE(cache_ctrl_req.wrd, L3FE_FE_L3E_HS_CACHE_CTRL_REQ);

	/* wait for it to be completed */
	i = 0;
	do {
		cache_ctrl_req.wrd = CA_NE_REG_READ(L3FE_FE_L3E_HS_CACHE_CTRL_REQ);
	} while ((0x1 & cache_ctrl_req.bf.req_sts) && (++i < TABLE_TRY_TIMEOUT));
	if (i >= TABLE_TRY_TIMEOUT)
		return AAL_E_ACCESSINCOMP;	/* ACCESS can't complete */

	cache_ctrl_sts.wrd = CA_NE_REG_READ(L3FE_FE_L3E_HS_CACHE_CTRL_STS);

	/*if (ca_aal_debug & AAL_DBG_HASH)*/ {
		if(cache_ctrl_sts.bf.sts_evict)
			printk("Cache Allocation Success: One cache entry with lower priority is evicted.\n");

		printk("Cache Allocation Matched Cache Entry's loc: %d\n", cache_ctrl_sts.bf.sts_match_loc);

		if(cache_ctrl_sts.bf.sts_match)
			printk("Cache Allocation Success: This hash entry has been cached already.\n");

		if(cache_ctrl_sts.bf.err_free)
		{
			printk("Cache Allocation Error: there is no available way.\n");
			ret = AAL_E_TBLFULL;
		}

		if(cache_ctrl_sts.bf.err_hash)
		{
			printk("Cache Allocation Error: It is an invalid hash entry.\n");
			ret = AAL_E_INVALID;
		}
	}

	if(ret == AAL_E_OK)
	{
		if(g_ct_fib_mode == HASH_CACHE_FIB_MODE_INTERNAL_SRAM_HALF_ENTRY)
			cache_base_idx = mainhash_sw_entry.crc16 & 0x7FFFFFFF;
		else
			cache_base_idx = mainhash_sw_entry.crc16;
		switch(g_ct_size)
		{
			case HASH_CT_SIZE_NUM_2K:
				cache_base_idx = cache_base_idx >> 10;
				break;
			case HASH_CT_SIZE_NUM_1K:
				cache_base_idx = cache_base_idx >> 11;
				break;
			case HASH_CT_SIZE_NUM_512:
				cache_base_idx = cache_base_idx >> 12;
				break;
			case HASH_CT_SIZE_NUM_256:
				cache_base_idx = cache_base_idx >> 13;
				break;
			default:
				return AAL_E_ACCESSINCOMP;
		}
		cache_base_idx = cache_base_idx << 5;
		// search 32 way cache entry to get cache index
		for(i = 0 ; i < 32 ; i++)
		{
			aal_ret = aal_entry_get_by_idx(AAL_TABLE_CACHE_HASH_TBL, (cache_base_idx + i), &cache_entry);

			if(aal_ret == AAL_E_OK)
			{
				if((cache_entry.cache_key.crc32 == mainhash_sw_entry.crc32)
					&& (cache_entry.cache_key.crc16 == (mainhash_sw_entry.crc16&0x1FFF))
					&& (cache_entry.cache_key.slot == slot))
				{
					if_cache_find = TRUE;
					*cache_hash_idx = (cache_base_idx + i);
				}
			}
		}
	}
	if(if_cache_find)
	{
		memset((void *) &aqm_flow_mib, 0, sizeof(aqm_flow_mib));
		aal_l3fe_hash_aqm_flow_mib_entry_set(*cache_hash_idx, &aqm_flow_mib);
		ret = AAL_E_OK;
	}
	else
		ret = AAL_E_ENTRYNOTFOUND;

	return ret;

}


/* L3FE_FE_L3E_HS_CACHE_CNT: Cache Utilization Counter */
ca_status_t aal_hash_cache_count_get(
CA_IN	ca_device_id_t	device_id,
CA_OUT	uint32_t	*ut_cnt)
{
	if(ut_cnt == NULL) return AAL_E_NULLPTR;

	*ut_cnt = CA_NE_REG_READ(L3FE_FE_L3E_HS_CACHE_CNT);

	printk("%s: hash_tbl_table.used_entry = %u \n", __func__, hash_tbl_table.used_entry);
	printk("%s: hash_action_table.used_entry = %u \n", __func__, hash_action_table.used_entry);
	printk("%s: overflow_tbl_table.used_entry = %u \n", __func__, overflow_tbl_table.used_entry);
	printk("%s: overflow_action_table.used_entry = %u \n", __func__, overflow_action_table.used_entry);
	printk("%s: default_action_table.used_entry = %u \n", __func__, default_action_table.used_entry);
	printk("%s: mask_tbl_table.used_entry = %u \n", __func__, mask_tbl_table.used_entry);
	//debug_Aaron
	printk("%s: Cache Utilization Counter = %u \n", __func__, *ut_cnt);

	return CA_E_OK;
}

int aal_hash_cache_init(unsigned int ct_size)
{
	uint32_t cacheActWidth;
	L3FE_FE_L3E_HS_CACHE_MISC_t cache_misc;
	L3FE_FE_L3E_HS_CACHE_AGE32_t cache_age_32;
	L3FE_FE_L3E_HS_CACHE_AGE10_t cache_age_10;
	hash_cache_fib_mode_select_t cache_fib_mode;

	memset((void *) &cache_misc, 0, sizeof(cache_misc));
	memset((void *) &cache_age_32, 0, sizeof(cache_age_32));
	memset((void *) &cache_age_10, 0, sizeof(cache_age_10));

	if(hash_flow_cache_fib_internal_sram_mode)
	{
		if(hash_flow_naptv6_support_mode)
		{
			cache_fib_mode = HASH_CACHE_FIB_MODE_INTERNAL_SRAM_HALF_ENTRY;
			cacheActWidth = HASH_HA_WIDTH_BITS_384; // cacheActWidth_conf don't care
		}
		else
		{
			cache_fib_mode = HASH_CACHE_FIB_MODE_INTERNAL_SRAM;
			cacheActWidth = HASH_HA_WIDTH_BITS_256; // cacheActWidth_conf don't care
		}
	}
	else
	{
		cache_fib_mode = HASH_CACHE_FIB_MODE_SHARED_SRAM;
		if(hash_flow_naptv6_support_mode)
			cacheActWidth = HASH_HA_WIDTH_BITS_384;
		else
			cacheActWidth= HASH_HA_WIDTH_BITS_256;
	}

	if(aal_hash_cache_table_size_set(ct_size, cacheActWidth, cache_fib_mode))
		 return AAL_E_INVALID;

	/* should get it from scfg */
	cache_hash_enabled = TRUE;
	cache_hash_replacement_enabled = TRUE;

	cache_misc.bf.s3_ra_en = cache_hash_enabled;
	cache_misc.bf.s3_loc_n = cache_hash_stage3_loc;
	cache_misc.bf.crep_en = cache_hash_replacement_enabled;
	cache_misc.bf.s2_ra_pri = cache_hash_stage2_allocation_pri & 0x3;
	cache_misc.bf.s2_ra_en = cache_hash_stage2_allocation_enabled;

	CA_NE_REG_WRITE(cache_misc.wrd, L3FE_FE_L3E_HS_CACHE_MISC);

	cache_age_10.bf.ut_t0 = cache_hash_age_ut_t0;
	cache_age_10.bf.ut_t1 = cache_hash_age_ut_t1;
	cache_age_32.bf.ut_t2 = cache_hash_age_ut_t2;
	cache_age_32.bf.ut_t3 = cache_hash_age_ut_t3;

	CA_NE_REG_WRITE(cache_age_10.wrd, L3FE_FE_L3E_HS_CACHE_AGE10);
	CA_NE_REG_WRITE(cache_age_32.wrd, L3FE_FE_L3E_HS_CACHE_AGE32);

	return AAL_E_OK;
}

void aal_hash_mask_unmask(aal_hash_mask_t *mask)
{
	if (mask == NULL) return;
	memset(mask, -1, sizeof(aal_hash_mask_t));
	mask->ip_sa = 0;
	mask->ip_da = 0;
	mask->ip_ttl = 0;
}

int aal_hash_init(void)
{
	uint64_t quotient;
	uint32_t remainder;
	struct ca_soc_data soc_data;

	aal_hash_mem_init();

	if ((ca_soc_data_get(&soc_data) != 0) || (soc_data.core_clk == 0))
		soc_data.core_clk = 250000000; /* assume core clk 250MHz */
#if 0
	/* ARM32 compiler calls __aeabi_uldivmod to divide 64-bit numbers, but Linux doesn't provide the function. */
	g_max_aging_time = ((uint64_t) 0x3FFFFFFF * HASH_AGING_UNIT * HASH_AGING_START / soc_data.core_clk);
#else
	ca_div((uint64_t) 0x3FFFFFFF * HASH_AGING_UNIT * HASH_AGING_START, soc_data.core_clk, &quotient, &remainder);
	g_max_aging_time = (unsigned int) quotient;
#endif

	return AAL_E_OK;
}

/* debugging purpose */
ca_status_t aal_hash_crc_hw_offload (
CA_IN	ca_device_id_t	device_id,
CA_IN	L3FE_HDR_I_t	*hdr_i,
CA_IN	uint32_t	mask_id,
CA_OUT	uint32_t	*crc32,
CA_OUT	uint16_t	*crc16)
{
	unsigned int val = 0, i = 0;
	unsigned int *hdr_i_val = (unsigned int *) hdr_i;

	/*
	*	L3FE_FE_L3E_HS_SWO_IDX [IDX]
	*	0: Header-I [31:0] (RW)
	*	1: Header-I [63:32] (RW)
	*	...
	*	32: Mask-Pointer [5:0] (RW)
	*	33: CRC32 (RO)
	*	34: CRC16 (RO)
	*	35: Hash Tuple[31:0] (RO)
	*	36: Hash Tuple[63:32] (RO)
	*	...
	*/

	CA_NE_REG_WRITE(val, L3FE_FE_L3E_HS_SWO_IDX);
	for(i = 0; (i * 4) < sizeof(L3FE_HDR_I_t); i++){
		DBG(printk("%s:%d hdr_i_val[%d] = 0x%x\n", __func__, __LINE__, i,  hdr_i_val[i]));
		CA_NE_REG_WRITE(hdr_i_val[i], L3FE_FE_L3E_HS_SWO_DAT);
	}
	DBG(printk("%s:%d Finish hdr_i idx = %d\n", __func__, __LINE__, i));

	/* SWO_DAT[32]: mask pointer */
	CA_NE_REG_WRITE(mask_id, L3FE_FE_L3E_HS_SWO_DAT);

	i = 0;
	do {
		val = CA_NE_REG_READ(L3FE_FE_L3E_HS_SWO_CTRL);
	} while ((0x1 & val) && (++i < TABLE_TRY_TIMEOUT));
	if (i >= TABLE_TRY_TIMEOUT)
		return AAL_E_ACCESSINCOMP;	/* ACCESS can't complete */

	val = 1; /* Writing-1 to request CRC calculation. */
	CA_NE_REG_WRITE(val, L3FE_FE_L3E_HS_SWO_CTRL);

	do {
		val = CA_NE_REG_READ(L3FE_FE_L3E_HS_SWO_CTRL);
	} while ((0x1 & val) && (++i < TABLE_TRY_TIMEOUT));
	if (i >= TABLE_TRY_TIMEOUT)
		return AAL_E_ACCESSINCOMP;	/* ACCESS can't complete */

	val = 0; 	/* write index to 0 and read from index 0*/
	CA_NE_REG_WRITE(val, L3FE_FE_L3E_HS_SWO_IDX);

	for(i = 0; i < (1 << 6); i++) {
		val = CA_NE_REG_READ(L3FE_FE_L3E_HS_SWO_DAT);

		switch( i ) {
		case 32:
			DBG(printk("%s:%d mask pointer: 0x%x\n", __func__, __LINE__, val));
			break;
		case 33:
			DBG(printk("%s:%d CRC32: 0x%x\n", __func__, __LINE__, val));
			*crc32 = val;
			break;
		case 34:
			DBG(printk("%s:%d CRC16: 0x%x\n", __func__, __LINE__, val));
			*crc16 = (uint16_t) (val & 0xffff);
			break;
		default:
			if (ca_aal_debug & AAL_DBG_HASH) {
				if (i < 33)
					printk("%s:%d Input HDR_I[%d] = 0x%x\n", __func__, __LINE__, i, val);
				else
					printk("%s:%d Output Hash Tuple[%d] = 0x%x\n", __func__, __LINE__, i - 35, val);
			}
			break;
		}
	}

	return CA_E_OK;
}


/* unit test */
ca_status_t aal_hash_crc_sw_hw_calc_check (
CA_IN	aal_hash_key_t *hash_key,
CA_IN	uint32_t	mask_id,
CA_IN	uint32_t	sw_crc32,
CA_IN	uint16_t	sw_crc16) {
	uint32_t	hw_crc32;
	uint16_t	hw_crc16;
	L3FE_HDR_I_t	hdr_i;

	memset(&hdr_i, 0, sizeof(L3FE_HDR_I_t));

	hdr_i.l4_dp = hash_key->l4_dp_exact_range;
	hdr_i.l4_sp = hash_key->l4_sp_exact_range;
	hdr_i.ip_da_0 = hash_key->ip_da_0;
	hdr_i.ip_da_1 = hash_key->ip_da_1;
	hdr_i.ip_da_2 = hash_key->ip_da_2;
	hdr_i.ip_da_3 = hash_key->ip_da_3;
	hdr_i.ip_sa_0 = hash_key->ip_sa_0;
	hdr_i.ip_sa_1 = hash_key->ip_sa_1;
	hdr_i.ip_sa_2 = hash_key->ip_sa_2;
	hdr_i.ip_sa_3 = hash_key->ip_sa_3;
	hdr_i.ip_protocol= hash_key->ip_protocol;
	hdr_i.ip_vld = hash_key->ip_vld;
	hdr_i.ip_ver =  hash_key->ip_ver;
	hdr_i.t2_ctrl=  hash_key->ctrl_set_id;

	aal_hash_crc_hw_offload(0, &hdr_i, mask_id, &hw_crc32, &hw_crc16);

	if (ca_aal_debug & AAL_DBG_HASH) {
		if(hw_crc32 != sw_crc32 || hw_crc16 != sw_crc16)
			printk("%s:%d: CRC check is failed! hw_crc32=0x%08x, sw_crc32=0x%08x, hw_crc16=0x%04x, sw_crc16=0x%04x\n",
				__func__, __LINE__, hw_crc32, sw_crc32, hw_crc16, sw_crc16);
		else
			printk("%s:%d: CRC check OK! hw_crc32=0x%08x, sw_crc32=0x%08x, hw_crc16=0x%04x, sw_crc16=0x%04x\n",
				__func__, __LINE__, hw_crc32, sw_crc32, hw_crc16, sw_crc16);
	}

	return CA_E_OK;
}

/* cache_hash_table */
static int __cache_hash_tbl_entry_get_by_idx(unsigned int idx, void *entry)
{
	uint32_t table_size;


	if (entry == NULL) return AAL_E_NULLPTR;

	if(g_ct_fib_mode == HASH_CACHE_FIB_MODE_INTERNAL_SRAM_HALF_ENTRY)
		table_size = g_ct_size/2;
	else
		table_size = g_ct_size;

	if (idx >= table_size) return AAL_E_OUTRANGE;

	return __hash_hw_entry_get(&cache_hash_table, idx, entry);
}


static void __cache_hash_tbl_entry_print(unsigned int start_idx, int count)
{
	aal_table_t *table = &cache_hash_table;
	aal_cache_hash_t entry;
	int end_idx;
	int i, ret;
	unsigned int refcnt;
	uint32_t table_size;

	if(g_ct_fib_mode == HASH_CACHE_FIB_MODE_INTERNAL_SRAM_HALF_ENTRY)
		table_size = g_ct_size/2;
	else
		table_size = g_ct_size;

	if (start_idx >= table_size) {
		printk(KERN_ERR "%s: Out of range! Max is %u, but start_idx is %u.\n", __func__, table_size, start_idx);
		return;
	}

	if ((count < 0) || (start_idx + count > table_size)) {
		end_idx = table_size;
	} else {
		end_idx = start_idx + count;
	}

	printk(KERN_INFO "|===== Cache Hash Table ==================================================|\n");
	printk(KERN_INFO "| real table size: %d\n", table_size);

	for (i = start_idx; i < end_idx; i++) {
		ret = __hash_hw_entry_get(&cache_hash_table, i, &entry);
		if ((ret == AAL_E_ENTRYNOTRSVD) || (ret == AAL_E_ENTRYNOTFOUND) || (ret == AAL_E_NULLPTR)) {
			printk(KERN_INFO "| index %04d | NOT USED\n", i);
			printk(KERN_INFO "|------------------------------------------------------------------|\n");
		} else {
			refcnt = atomic_read(&table->entry[i].refcnt);

			printk(KERN_INFO "| index    %04d | ref count %d\n", i, refcnt);
			printk(KERN_INFO "| crc32    0x%08x\n", entry.cache_key.crc32);
			printk(KERN_INFO "| crc16    0x%04x\n", entry.cache_key.crc16);
			printk(KERN_INFO "| slot     0x%x\n", entry.cache_key.slot);
			printk(KERN_INFO "| location 0x%x\n", entry.cache_key.location);
			printk(KERN_INFO "| pri      0x%x\n", entry.cache_key.pri);
			printk(KERN_INFO "| age      0x%x\n", entry.cache_key.age);
			printk(KERN_INFO "|------------------------------------------------------------------|\n");
			cond_resched();
		}
	}
}

static aal_table_t cache_hash_table = {
	.table_id = AAL_TABLE_CACHE_HASH_TBL,
	.table_name = "HashEngine Cache Hash Table",
	.max_entry = HASH_HASH_CACHE_ENTRY_MAX,
	.used_entry = 0,
	.curr_ptr = 0,
	.entry_size =  sizeof(aal_cache_hash_t),
	.access_reg = L3FE_FE_L3E_HS_CACHE_HASH_ACCESS,
	.data_reg_num = 7,
	.op = {
		.entry_add = NULL,
		.entry_add_by_idx = NULL,
		.entry_del = NULL,
		.entry_set = NULL,
		.entry_get = NULL,
		.entry_get_by_idx = __cache_hash_tbl_entry_get_by_idx,
		.table_flush = NULL,
		.get_avail_count = NULL,
		.entry_print = __cache_hash_tbl_entry_print,
	},
};

/* cache_hash_action_table */

static int __hash_cache_action_internalSram_hw_entry_get(unsigned int idx, unsigned int *pData, bool if_half_mode)
{
	int i, j;
	unsigned int val = 0;
	unsigned int *ptr = (unsigned int *) pData;
	uint32_t access_reg = L3FE_FE_L3E_HS_CACHE_HASH_ACCESS;
	uint32_t data_reg_num = 7;

	if (pData == NULL) return AAL_E_NULLPTR;
	if(if_half_mode)
	{
		if (idx >= (HASH_HASH_CACHE_ENTRY_MAX/2)) return AAL_E_OUTRANGE;
	}
	else
	{
		if (idx >= HASH_HASH_CACHE_ENTRY_MAX) return AAL_E_OUTRANGE;
	}

	val |= 0 << 30; /* op is read */
	val |= 1 << 31;
	val |= 1 << 11;	/* cache fib table, table width is 224*/
	val |= idx;
	CA_NE_REG_WRITE(val, access_reg);

	i = 0;
	do {
		val = CA_NE_REG_READ(access_reg);
	} while (((1 << 31) & val) && (++i < TABLE_TRY_TIMEOUT));
	if (i >= TABLE_TRY_TIMEOUT)
		return AAL_E_ACCESSINCOMP;	/* ACCESS can't complete */

	for (i = 0; i < data_reg_num; i++)
		ptr[i] = CA_NE_REG_READ(L3FE_FE_L3E_HS_CACHE_HASH_ACCESS + ((data_reg_num - i) << 2));

	if (if_half_mode) {
		j = i; /* keep ptr index.*/
		val = 0;
		val |= 0 << 30; /* op is read */
		val |= 1 << 31;
		val |= 1 << 11;	/* cache fib table, table width is 224*/
		val |= 1 << 10; /* addr[10] = 1 for upper 224-bit */
		val |= idx;
		CA_NE_REG_WRITE(val, L3FE_FE_L3E_HS_CACHE_HASH_ACCESS);

		i = 0;
		do {
			val = CA_NE_REG_READ(L3FE_FE_L3E_HS_CACHE_HASH_ACCESS);
		} while (((1 << 31) & val) && (++i < TABLE_TRY_TIMEOUT));
		if (i >= TABLE_TRY_TIMEOUT)
			return AAL_E_ACCESSINCOMP;	/* ACCESS can't complete */

		for (i = 0; i < data_reg_num; i++) {
			ptr[j++] = CA_NE_REG_READ(access_reg + ((data_reg_num - i) << 2));
		}
	}

	return AAL_E_OK;
}
static void __cache_hash_action_tbl_entry_print_internalSram(unsigned int start_idx, int count)
{
	uint32_t table_size;
	int end_idx;
	int i, ret;
	hash_hash_action_entry_t entry;

	memset(&entry, 0, sizeof(entry));

	if(g_ct_fib_mode == HASH_CACHE_FIB_MODE_INTERNAL_SRAM_HALF_ENTRY)
	{
		table_size = g_ct_size/2;
		if (start_idx >= table_size)
		{
			printk(KERN_ERR "%s: Out of range! Max is %u, but start_idx is %u.\n", __func__, table_size, start_idx);
			return;
		}

		if ((count < 0) || (start_idx + count > table_size))
			end_idx = table_size;
		else
			end_idx = start_idx + count;

		printk(KERN_INFO "|===== Cache Hash Action Table ==================================================|\n");
		printk(KERN_INFO "| real table size: %d (internal SRAM mode, half_entry_mode: 1)\n", table_size);

		for (i = start_idx; i < end_idx; i++)
		{
			ret = __hash_cache_action_internalSram_hw_entry_get(i, (unsigned int *)&entry, TRUE);
			if(ret)
			{
				printk(KERN_INFO "| index %04d | internal SRAM reg failed\n", i);
				printk(KERN_INFO "|------------------------------------------------------------------|\n");
			}
			else
			{
				printk(KERN_INFO "| index    %04d\n", i);
				printk(KERN_INFO "| QWORD0     0x%llx\n", entry.reserved_0);
				printk(KERN_INFO "| QWORD1     0x%llx\n", entry.reserved_1);
				printk(KERN_INFO "| QWORD2     0x%llx\n", entry.reserved_2);
				printk(KERN_INFO "| QWORD3     0x%llx\n", entry.reserved_3);
				printk(KERN_INFO "| QWORD4     0x%llx\n", entry.reserved_4);
				printk(KERN_INFO "| QWORD5     0x%llx\n", entry.reserved_5);
				printk(KERN_INFO "| QWORD6     0x%llx\n", entry.reserved_6);
				printk(KERN_INFO "| QWORD7     0x%llx\n", entry.reserved_7);

				//8277C: all flow action use the same actio group mask, print detailed cache action
				if(hash_flow_naptv6_support_mode)
					dump_HS_ACTGRP_FLOW_NAPTV6_MODE((hash_action_flow_naptv6_mode_t *)&entry);
				else
					dump_HS_ACTGRP_FLOW_NORMAL_MODE((hash_action_flow_normal_mode_t *)&entry);

				printk(KERN_INFO "|------------------------------------------------------------------|\n");
			}
		}
	}
	else if(g_ct_fib_mode == HASH_CACHE_FIB_MODE_INTERNAL_SRAM)
	{
		table_size = g_ct_size;
		if (start_idx >= table_size)
		{
			printk(KERN_ERR "%s: Out of range! Max is %u, but start_idx is %u.\n", __func__, table_size, start_idx);
			return;
		}

		if ((count < 0) || (start_idx + count > table_size))
			end_idx = table_size;
		else
			end_idx = start_idx + count;

		printk(KERN_INFO "|===== Cache Hash Action Table ==================================================|\n");
		printk(KERN_INFO "| real table size: %d (internal SRAM mode, half_entry_mode: 0)\n", table_size);

		for (i = start_idx; i < end_idx; i++)
		{
			ret = __hash_cache_action_internalSram_hw_entry_get(i, (unsigned int *)&entry, FALSE);
			if(ret)
			{
				printk(KERN_INFO "| index %04d | internal SRAM reg failed\n", i);
				printk(KERN_INFO "|------------------------------------------------------------------|\n");
			}
			else
			{
				printk(KERN_INFO "| index    %04d\n", i);
				printk(KERN_INFO "| QWORD0     0x%llx\n", entry.reserved_0);
				printk(KERN_INFO "| QWORD1     0x%llx\n", entry.reserved_1);
				printk(KERN_INFO "| QWORD2     0x%llx\n", entry.reserved_2);
				printk(KERN_INFO "| QWORD3     0x%llx\n", entry.reserved_3);
				printk(KERN_INFO "| QWORD4     0x%llx\n", entry.reserved_4);
				printk(KERN_INFO "| QWORD5     0x%llx\n", entry.reserved_5);
				printk(KERN_INFO "| QWORD6     0x%llx\n", entry.reserved_6);
				printk(KERN_INFO "| QWORD7     0x%llx\n", entry.reserved_7);

				//8277C: all flow action use the same actio group mask, print detailed cache action
				if(hash_flow_naptv6_support_mode)
					dump_HS_ACTGRP_FLOW_NAPTV6_MODE((hash_action_flow_naptv6_mode_t *)&entry);
				else
					dump_HS_ACTGRP_FLOW_NORMAL_MODE((hash_action_flow_normal_mode_t *)&entry);

				printk(KERN_INFO "|------------------------------------------------------------------|\n");
			}
		}
	}
	else
		printk(KERN_ERR "%s: Configuration mismatched!\n", __func__);
}

static void __cache_hash_action_tbl_entry_print_shareSram(unsigned int start_idx, int count)
{
	aal_table_t *table = &cache_hash_action_table;
	hash_hash_action_entry_t entry;
	int end_idx;
	int i, ret;
	unsigned int refcnt;

	memset(&entry, 0, sizeof(entry));

	if (start_idx >= g_ct_size) {
		printk(KERN_ERR "%s: Out of range! Max is %u, but start_idx is %u.\n", __func__, g_ct_size, start_idx);
		return;
	}

	if ((count < 0) || (start_idx + count > g_ct_size)) {
		end_idx = g_ct_size;
	} else {
		end_idx = start_idx + count;
	}

	printk(KERN_INFO "|===== Cache Hash Action Table ==================================================|\n");
	printk(KERN_INFO "| real table size: %d (shared SRAM mode)\n", g_ct_size);

	for (i = start_idx; i < end_idx; i++) {
		ret = _hash_ddr_entry_get(&cache_hash_action_table, i, (unsigned int *)&entry);
		if ((ret == AAL_E_ENTRYNOTRSVD) || (ret == AAL_E_ENTRYNOTFOUND) || (ret == AAL_E_NULLPTR)) {
			printk(KERN_INFO "| index %04d | NOT USED\n", i);
			printk(KERN_INFO "|------------------------------------------------------------------|\n");
		} else {
			refcnt = atomic_read(&table->entry[i].refcnt);

			printk(KERN_INFO "| index    %04d | ref count %d\n", i, refcnt);
			printk(KERN_INFO "| QWORD0     0x%llx\n", entry.reserved_0);
			printk(KERN_INFO "| QWORD1     0x%llx\n", entry.reserved_1);
			printk(KERN_INFO "| QWORD2     0x%llx\n", entry.reserved_2);
			printk(KERN_INFO "| QWORD3     0x%llx\n", entry.reserved_3);
			printk(KERN_INFO "| QWORD4     0x%llx\n", entry.reserved_4);
			printk(KERN_INFO "| QWORD5     0x%llx\n", entry.reserved_5);
			printk(KERN_INFO "| QWORD6     0x%llx\n", entry.reserved_6);
			printk(KERN_INFO "| QWORD7     0x%llx\n", entry.reserved_7);

			//8277C: all flow action use the same actio group mask, print detailed cache action
			if(hash_flow_naptv6_support_mode)
				dump_HS_ACTGRP_FLOW_NAPTV6_MODE((hash_action_flow_naptv6_mode_t *)&entry);
			else
				dump_HS_ACTGRP_FLOW_NORMAL_MODE((hash_action_flow_normal_mode_t *)&entry);

			printk(KERN_INFO "|------------------------------------------------------------------|\n");

			cond_resched();
		}
	}
}

static void __cache_hash_action_tbl_entry_print(unsigned int start_idx, int count)
{
	if(hash_flow_cache_fib_internal_sram_mode)
		__cache_hash_action_tbl_entry_print_internalSram(start_idx, count);
	else
		__cache_hash_action_tbl_entry_print_shareSram(start_idx, count);
}


static aal_table_t cache_hash_action_table = {
	.table_id = AAL_TABLE_CACHE_HASH_ACTION_TBL,
	.table_name = "HashEngine Cache Hash Action Table",
	.max_entry = HASH_HASH_CACHE_ENTRY_MAX,
	.used_entry = 0,
	.curr_ptr = 0,
	.entry_size =  sizeof(hash_hash_action_entry_t),
	.data_reg_num = 2,
	.op = {
		.entry_add = NULL,
		.entry_add_by_idx = NULL,
		.entry_del = NULL,
		.entry_set = NULL,
		.entry_get = NULL,
		.entry_get_by_idx = NULL,
		.table_flush = NULL,
		.get_avail_count = NULL,
		.entry_print = __cache_hash_action_tbl_entry_print,
	},
};


/* hash_age_table */
static void __hash_age_tbl_entry_print(unsigned int start_idx, int count)
{
	aal_table_t *table = &hash_age_table;
	aal_hash_age_tbl_t entry;
	int end_idx;
	int i, ret;
	unsigned int refcnt;

	if (start_idx >= table->max_entry) {
		printk(KERN_ERR "%s: Out of range! Max is %u, but start_idx is %u.\n", __func__, table->max_entry, start_idx);
		return;
	}

	if ((count < 0) || (start_idx + count > table->max_entry)) {
		end_idx = table->max_entry;
	} else {
		end_idx = start_idx + count;
	}

	printk(KERN_INFO "|===== Hash Age Table ==================================================|\n");

	for (i = start_idx; i < end_idx; i++) {
		ret = __hash_hw_entry_get(&hash_age_table, i, (void *)&entry);
		if ((ret == AAL_E_ENTRYNOTRSVD) || (ret == AAL_E_ENTRYNOTFOUND) || (ret == AAL_E_NULLPTR)) {
			printk(KERN_INFO "| index %04d | NOT USED\n", i);
			printk(KERN_INFO "|------------------------------------------------------------------|\n");
		} else {
			refcnt = atomic_read(&table->entry[i].refcnt);

			printk(KERN_INFO "| index    %04d | ref count %d\n", i, refcnt);
			if(entry.age0.wrd != 0)
				printk(KERN_INFO "| entry.age0.wrd 0x%08x\n", entry.age0.wrd);
			if(entry.age1.wrd != 0)
				printk(KERN_INFO "| entry.age1.wrd 0x%08x\n", entry.age1.wrd);
			if(entry.age2.wrd != 0)
				printk(KERN_INFO "| entry.age2.wrd 0x%08x\n", entry.age2.wrd);
			if(entry.age3.wrd != 0)
				printk(KERN_INFO "| entry.age3.wrd 0x%08x\n", entry.age3.wrd);
			printk(KERN_INFO "|------------------------------------------------------------------|\n");
			cond_resched();
		}
	}
}

static aal_table_t hash_age_table = {
	.table_id = AAL_TABLE_HASH_AGE_TBL,
	.table_name = "HashEngine Hash Age Table",
	.max_entry = HASH_HASH_TBL_ENTRY_MAX / 32,
	.used_entry = 0,
	.curr_ptr = 0,
	.entry_size =  sizeof(aal_hash_age_tbl_t),
	.access_reg = L3FE_FE_L3E_HS_HASH_AGE_MEM_ACCESS,
	.data_reg_num = 4,
	.op = {
		.entry_add = NULL,
		.entry_add_by_idx = NULL,
		.entry_del = NULL,
		.entry_set = NULL,
		.entry_get = NULL,
		.entry_get_by_idx = NULL,
		.table_flush = NULL,
		.get_avail_count = NULL,
		.entry_print = __hash_age_tbl_entry_print,
	},
};

/***************************************************************************
 * AAL table, NPTv6 prefix address table
 ***************************************************************************/
static int __npt6_prefix_addr_entry_add(void *entry, unsigned int *rslt_idx)
{
	aal_table_t *pTable = &npt6_prefix_addr_table;
	return generic_entry_add(pTable, entry, rslt_idx);
}

static int __npt6_prefix_addr_entry_add_by_idx(void *entry, unsigned int idx)
{
	aal_table_t *pTable = &npt6_prefix_addr_table;
	return generic_entry_add_by_idx(pTable, entry, idx);
}

static int __npt6_prefix_addr_entry_del(unsigned int idx)
{
	aal_table_t *pTable = &npt6_prefix_addr_table;
	return generic_entry_del(pTable, idx);
}

static int __npt6_prefix_addr_entry_get(void *entry, unsigned int *rslt_idx)
{
	aal_table_t *pTable = &npt6_prefix_addr_table;
	return generic_entry_get(pTable, entry, rslt_idx);
}

static int __npt6_prefix_addr_entry_get_by_idx(unsigned int idx, void *entry)
{
	aal_table_t *pTable = &npt6_prefix_addr_table;
	return generic_entry_get_by_idx(pTable, idx, entry);
}

static int __npt6_prefix_addr_tbl_flush(void)
{
	aal_table_t *pTable = &npt6_prefix_addr_table;
	return generic_table_flush(pTable);
}

static int __npt6_prefix_addr_tbl_get_avail_count(void)
{
	aal_table_t *pTable = &npt6_prefix_addr_table;
	return generic_get_avail_count(pTable);
}

static void __npt6_prefix_addr_entry_print(unsigned int start_idx, int count)
{
	aal_table_t *pTable = &npt6_prefix_addr_table;
	hash_npt6_prefix_addr_entry_t entry;
	int end_idx;
	int i, ret;
	unsigned int refcnt;

	if (start_idx >= pTable->max_entry)
	{
		printk(KERN_ERR "%s: Out of range! Max is %u, but start_idx is %u.\n", __func__, pTable->max_entry, start_idx);
		return;
	}

	if ((count < 0) || (start_idx + count > pTable->max_entry))
		end_idx = pTable->max_entry;
	else
		end_idx = start_idx + count;

	printk(KERN_INFO "|===== %s ==================================================|\n", pTable->table_name);

	for (i = start_idx; i < end_idx; i++)
	{
		if (ca_aal_table_sw_cache)
			ret = pTable->op.entry_get_by_idx(i, &entry);
		else
			ret = pTable->hw_entry_get(pTable, i, &entry);

		if ((ret == AAL_E_ENTRYNOTRSVD) || (ret == AAL_E_ENTRYNOTFOUND) || (ret == AAL_E_NULLPTR))
			printk(KERN_INFO "index %04d, NOT USED\n", i);
		else
		{
			refcnt = atomic_read(&pTable->entry[i].refcnt);
			printk(KERN_INFO "index %04d, ref count %d\n", i, refcnt);
			printk(KERN_INFO "prefix(64) = 0x%016llx\n", entry.ipv6_prefix);
		}
		printk(KERN_INFO "|------------------------------------------------------------------|\n");
	}
}


static int __npt6_prefix_addr_hw_entry_set(aal_table_t *table, unsigned int idx)
{
	uint32_t *ptr;
	int i;

	if (table == NULL || table->entry == NULL) return AAL_E_TBLNOTEXIST;
	if (idx >= table->max_entry) return AAL_E_OUTRANGE;
	if (table->entry[idx].data == NULL) return AAL_E_NULLPTR;

	ptr = table->entry[idx].data;

	/* write the value to the registers */
	for (i = 0; i < table->data_reg_num ; i++)
		CA_NE_REG_WRITE(*(ptr+i), L3FE_FE_L3E_HS_NPT6_REG0_ETY0 + (((idx * table->data_reg_num) + i)<<2));

	return AAL_E_OK;
}

static int __npt6_prefix_addr_hw_entry_get(aal_table_t *table, unsigned int idx, void *data)
{
	uint32_t *ptr;
	int i;

	if (table == NULL || table->entry == NULL) return AAL_E_TBLNOTEXIST;
	if (idx >= table->max_entry) return AAL_E_OUTRANGE;
	if (data == NULL) return AAL_E_NULLPTR;

	ptr = data;

	/* write the value to the registers */
	for (i = 0; i < table->data_reg_num ; i++)
		*(ptr+i) = CA_NE_REG_READ(L3FE_FE_L3E_HS_NPT6_REG0_ETY0 + (((idx * table->data_reg_num) + i)<<2));

	return AAL_E_OK;
}


static int __npt6_prefix_addr_hw_entry_clear(aal_table_t *table, unsigned int idx)
{
	/* Do nothing, don't need to clear data. */
	return AAL_E_OK;
}

static aal_table_t npt6_prefix_addr_table = {
	.table_id = AAL_TABLE_HASH_NPT6_PREFIX_ADDR,
	.table_name = "HashEngine NPTv6 Prefix Addr Table",
	.max_entry = HASH_NPT6_PREFIX_ADDR_MAX,
	.used_entry = 0,
	.curr_ptr = 0,
	.entry_size =  sizeof(hash_npt6_prefix_addr_entry_t),
	.data_reg_num = 2,
	.op = {
		.entry_add = __npt6_prefix_addr_entry_add,
		.entry_add_by_idx = __npt6_prefix_addr_entry_add_by_idx,
		.entry_del = __npt6_prefix_addr_entry_del,
		.entry_set = NULL,
		.entry_get = __npt6_prefix_addr_entry_get,
		.entry_get_by_idx = __npt6_prefix_addr_entry_get_by_idx,
		.table_flush = __npt6_prefix_addr_tbl_flush,
		.get_avail_count = __npt6_prefix_addr_tbl_get_avail_count,
		.entry_print = __npt6_prefix_addr_entry_print,
	},
	.hw_entry_set = __npt6_prefix_addr_hw_entry_set,
	.hw_entry_get = __npt6_prefix_addr_hw_entry_get,
	.hw_entry_clear = __npt6_prefix_addr_hw_entry_clear,
};

EXPORT_SYMBOL(aal_hash_mask_unmask);
EXPORT_SYMBOL(aal_hash_age_get);
EXPORT_SYMBOL(aal_hash_age_set);
EXPORT_SYMBOL(aal_hash_aging_timer_get);
EXPORT_SYMBOL(aal_hash_aging_timer_set);
EXPORT_SYMBOL(aal_hash_hash_overflow_table_size_get);
EXPORT_SYMBOL(aal_hash_hash_table_size_get);
EXPORT_SYMBOL(aal_hash_hash_table_size_set);
EXPORT_SYMBOL(aal_hash_cache_table_size_set);
EXPORT_SYMBOL(aal_hash_cache_table_size_get);
EXPORT_SYMBOL(aal_hash_cache_age0_hit_set);
EXPORT_SYMBOL(aal_hash_cache_age0_hit_get);
EXPORT_SYMBOL(aal_hash_hash_dafAction_size_set);
EXPORT_SYMBOL(aal_hash_hash_dafAction_size_get);
EXPORT_SYMBOL(aal_hash_hash_overflowAction_size_set);
EXPORT_SYMBOL(aal_hash_hash_overflowAction_size_get);
EXPORT_SYMBOL(aal_hash_action_update);
EXPORT_SYMBOL(aal_hash_value_cal);
EXPORT_SYMBOL(aal_hash_add_with_no_crc_calulate);
EXPORT_SYMBOL(aal_hash_add);
EXPORT_SYMBOL(aal_hash_add_with_no_crc_calulate_by_idx);
EXPORT_SYMBOL(aal_hash_add_by_idx);
EXPORT_SYMBOL(aal_hash_delete);
EXPORT_SYMBOL(aal_hash_flush);
EXPORT_SYMBOL(aal_hash_flow_entry_show);
EXPORT_SYMBOL(aal_hash_flow_entry_show_all);
EXPORT_SYMBOL(aal_hash_action_mode_set);
EXPORT_SYMBOL(aal_hash_action_mode_get);
EXPORT_SYMBOL(aal_hash_npt6_prefix_addr_entry_add);
EXPORT_SYMBOL(aal_hash_npt6_prefix_addr_entry_del);
EXPORT_SYMBOL(aal_hash_npt6_prefix_addr_entry_get);
EXPORT_SYMBOL(aal_hash_actionGrpBitmask_get);
EXPORT_SYMBOL(aal_hash_actionGrpBitmask_length_get);
EXPORT_SYMBOL(aal_hash_profile_init);
EXPORT_SYMBOL(aal_hash_profile_defAct_update);
EXPORT_SYMBOL(aal_hash_profile_tuple_add);
EXPORT_SYMBOL(aal_hash_profile_tuple_del);
EXPORT_SYMBOL(aal_hash_default_action_add);
EXPORT_SYMBOL(aal_hash_default_action_del);
EXPORT_SYMBOL(aal_hash_cache_count_get);
EXPORT_SYMBOL(aal_hash_crc_hw_offload);
EXPORT_SYMBOL(aal_hash_traffic_status_get);
EXPORT_SYMBOL(aal_hash_cache_invalidate);
EXPORT_SYMBOL(aal_hash_cache_allocation);
EXPORT_SYMBOL(aal_hash_cache_aqm_static_entry_add);
EXPORT_SYMBOL(aal_hash_cache_hash_index_get);

/*===== for HW verification use only =====*/
EXPORT_SYMBOL(aal_hash_key_sw_reload);
/*========================================*/

/***************************************************************************
 * AQM AAL table
 ***************************************************************************/
int aal_l3fe_hash_aqm_cfg_set(l3fe_hash_aqm_cfg_t aqm_cfg)
{
	L3FE_FE_L3E_HS_AQM_SET_t val;
	
	val.bf.en			= aqm_cfg.aqm_enable;
	val.bf.cnt_md		= aqm_cfg.mib_mode;
	val.bf.act_tp		= aqm_cfg.action_type;
	val.bf.cos_en		= aqm_cfg.cos_enable_mask;
	val.bf.sml_cos		= aqm_cfg.small_cos;
	val.bf.mid_cos		= aqm_cfg.middle_cos;
	val.bf.big_cos		= aqm_cfg.big_cos;
	val.bf.mid_on_prot	= aqm_cfg.middle_protocol_mask;
	val.bf.big_on_prot	= aqm_cfg.big_protocol_mask;
	
	CA_NE_REG_WRITE(val.wrd, L3FE_FE_L3E_HS_AQM_SET);
	
	return AAL_E_OK;
}

int aal_l3fe_hash_aqm_cfg_get(l3fe_hash_aqm_cfg_t *aqm_cfg)
{
	L3FE_FE_L3E_HS_AQM_SET_t val;

	if (aqm_cfg == NULL) return AAL_E_NULLPTR;
	
	val.wrd = CA_NE_REG_READ(L3FE_FE_L3E_HS_AQM_SET);

	aqm_cfg->aqm_enable				= val.bf.en;
	aqm_cfg->mib_mode				= val.bf.cnt_md;
	aqm_cfg->action_type			= val.bf.act_tp;
	aqm_cfg->cos_enable_mask		= val.bf.cos_en;
	aqm_cfg->small_cos				= val.bf.sml_cos;
	aqm_cfg->middle_cos				= val.bf.mid_cos;
	aqm_cfg->big_cos				= val.bf.big_cos;
	aqm_cfg->middle_protocol_mask	= val.bf.mid_on_prot;
	aqm_cfg->big_protocol_mask		= val.bf.big_on_prot;

	if(ca_aal_debug & AAL_DBG_TABLE_RAW)
		printk("\n%08x: %08x \n", L3FE_FE_L3E_HS_AQM_SET, val.wrd);
	
	return AAL_E_OK;
}

int aal_l3fe_hash_aqm_timer_cfg_set(l3fe_hash_aqm_timer_cfg_t aqm_timer_cfg)
{
	L3FE_FE_L3E_HS_AQM_INTER_t val;
	
	val.bf.pkt_sft		= aqm_timer_cfg.pktSize_window_shift;
	val.bf.entry		= aqm_timer_cfg.timer_interval;
	val.bf.bcnt_sft		= aqm_timer_cfg.byteCnt_weight_shift;
	
	CA_NE_REG_WRITE(val.wrd, L3FE_FE_L3E_HS_AQM_INTER);
	
	return AAL_E_OK;
}


int aal_l3fe_hash_aqm_timer_cfg_get(l3fe_hash_aqm_timer_cfg_t *aqm_timer_cfg)
{
	L3FE_FE_L3E_HS_AQM_INTER_t val;

	if (aqm_timer_cfg == NULL) return AAL_E_NULLPTR;
	
	val.wrd = CA_NE_REG_READ(L3FE_FE_L3E_HS_AQM_INTER);

	aqm_timer_cfg->pktSize_window_shift 		= val.bf.pkt_sft;
	aqm_timer_cfg->timer_interval				= val.bf.entry;
	aqm_timer_cfg->byteCnt_weight_shift			= val.bf.bcnt_sft;

	if(ca_aal_debug & AAL_DBG_TABLE_RAW)
		printk("\n%08x: %08x \n", L3FE_FE_L3E_HS_AQM_INTER, val.wrd);
	
	return AAL_E_OK;
}


int aal_l3fe_hash_aqm_middle_cfg_set(l3fe_hash_aqm_middle_cfg_t aqm_mid_cfg)
{
	L3FE_FE_L3E_HS_AQM_MID_t val;
	
	val.bf.on_thr		= aqm_mid_cfg.byteCnt_threshold_on;
	val.bf.off_thr		= aqm_mid_cfg.byteCnt_threshold_off;
	val.bf.on_thr_size 	= aqm_mid_cfg.pktSize_threshold_on;
	
	CA_NE_REG_WRITE(val.wrd, L3FE_FE_L3E_HS_AQM_MID);
	
	return AAL_E_OK;
}


int aal_l3fe_hash_aqm_middle_cfg_get(l3fe_hash_aqm_middle_cfg_t *aqm_mid_cfg)
{
	L3FE_FE_L3E_HS_AQM_MID_t val;

	if (aqm_mid_cfg == NULL) return AAL_E_NULLPTR;
	
	val.wrd = CA_NE_REG_READ(L3FE_FE_L3E_HS_AQM_MID);

	aqm_mid_cfg->byteCnt_threshold_on 		= val.bf.on_thr;
	aqm_mid_cfg->byteCnt_threshold_off		= val.bf.off_thr;
	aqm_mid_cfg->pktSize_threshold_on 		= val.bf.on_thr_size;

	if(ca_aal_debug & AAL_DBG_TABLE_RAW)
		printk("\n%08x: %08x \n", L3FE_FE_L3E_HS_AQM_MID, val.wrd);
	
	return AAL_E_OK;
}


int aal_l3fe_hash_aqm_big_cfg_set(l3fe_hash_aqm_big_cfg_t aqm_big_cfg)
{
	L3FE_FE_L3E_HS_AQM_BIG_t val;
	
	val.bf.on_thr		= aqm_big_cfg.byteCnt_threshold_on;
	val.bf.off_thr		= aqm_big_cfg.byteCnt_threshold_off;
	val.bf.on_thr_size	= aqm_big_cfg.pktSize_threshold_on;
	
	CA_NE_REG_WRITE(val.wrd, L3FE_FE_L3E_HS_AQM_BIG);
	
	return AAL_E_OK;
}


int aal_l3fe_hash_aqm_big_cfg_get(l3fe_hash_aqm_big_cfg_t *aqm_big_cfg)
{
	L3FE_FE_L3E_HS_AQM_BIG_t val;

	if (aqm_big_cfg == NULL) return AAL_E_NULLPTR;
	
	val.wrd = CA_NE_REG_READ(L3FE_FE_L3E_HS_AQM_BIG);

	aqm_big_cfg->byteCnt_threshold_on		= val.bf.on_thr;
	aqm_big_cfg->byteCnt_threshold_off		= val.bf.off_thr;
	aqm_big_cfg->pktSize_threshold_on		= val.bf.on_thr_size;

	if(ca_aal_debug & AAL_DBG_TABLE_RAW)
		printk("\n%08x: %08x \n", L3FE_FE_L3E_HS_AQM_BIG, val.wrd);
	
	return AAL_E_OK;
}

int __l3fe_hash_aqm_flow_stat_hw_entry_set_directly(aal_table_t *table, unsigned int idx, void *data)
{
	int i;
	uint32_t val = 0;
	unsigned int *ptr;
	ca_device_id_t device_id=0;

	if (table == NULL || table->entry == NULL) return AAL_E_TBLNOTEXIST;
	if (idx >= table->max_entry) return AAL_E_OUTRANGE;
	if (data == NULL) return AAL_E_NULLPTR;

	ptr = data;
	/* write the value to the specific data registers */
	for (i = 0; i < table->data_reg_num ; i++)
		ca_ne_reg_write(device_id, ptr[i], table->access_reg + ((table->data_reg_num - i) << 2));

	/* start the write access (prepare access register) */
	val |= 1 << 31;		/* set access to start */
	val |= 1 << 30;		/* set rbw to write */
	val |= 0x2 << 11;	/* aqm table */
	val |= (idx&0x7ff);
	ca_ne_reg_write(device_id, val, table->access_reg);
	//printk("\033[1;33;41m[WARNING] reg=0x%x val=0x%x\033[0m\n", table->access_reg, val);
	/* wait write complete */
	i = 0;
	do {
		val = ca_ne_reg_read(device_id, table->access_reg);
	} while (((1 << 31) & val) && (++i < TABLE_TRY_TIMEOUT));
	if (i >= TABLE_TRY_TIMEOUT)
		return AAL_E_ACCESSINCOMP;	/* ACCESS can't complete */

	return AAL_E_OK;
} /* hw_entry_set */

int __l3fe_hash_aqm_flow_stat_hw_entry_set(aal_table_t *table, unsigned int idx)
{
	int i;
	uint32_t val = 0;
	unsigned int *ptr;
	ca_device_id_t device_id=0;

	if (table == NULL || table->entry == NULL) return AAL_E_TBLNOTEXIST;
	if (idx >= table->max_entry) return AAL_E_OUTRANGE;
	if (table->entry[idx].data == NULL) return AAL_E_NULLPTR;

	ptr = table->entry[idx].data;
	/* write the value to the specific data registers */
	for (i = 0; i < table->data_reg_num ; i++)
		ca_ne_reg_write(device_id, ptr[i], table->access_reg + ((table->data_reg_num - i) << 2));

	/* start the write access (prepare access register) */
	val |= 1 << 31;		/* set access to start */
	val |= 1 << 30;		/* set rbw to write */
	val |= 0x2 << 11;	/* aqm table */
	val |= (idx&0x7ff);
	ca_ne_reg_write(device_id, val, table->access_reg);
	//printk("\033[1;33;41m[WARNING] reg=0x%x val=0x%x\033[0m\n", table->access_reg, val);
	/* wait write complete */
	i = 0;
	do {
		val = ca_ne_reg_read(device_id, table->access_reg);
	} while (((1 << 31) & val) && (++i < TABLE_TRY_TIMEOUT));
	if (i >= TABLE_TRY_TIMEOUT)
		return AAL_E_ACCESSINCOMP;	/* ACCESS can't complete */

	return AAL_E_OK;
} /* hw_entry_set */

int __l3fe_hash_aqm_flow_stat_hw_entry_get(aal_table_t *table, unsigned int idx, void *data)
{
	int i;
	uint32_t val = 0;
	unsigned int *ptr;
	ca_device_id_t device_id=0;

	if (table == NULL || table->entry == NULL) return AAL_E_TBLNOTEXIST;
	if (idx >= table->max_entry) return AAL_E_OUTRANGE;
	if (data == NULL) return AAL_E_NULLPTR;

	ptr = data;

	/* start the read access (prepare access register) */
	val |= 1 << 31;		/* set access to start */
	val |= 0 << 30;		/* set rbw to read */
	val |= 0x2 << 11;	/* aqm table */
	val |= (idx&0x7ff);
	ca_ne_reg_write(device_id, val, table->access_reg);
	//printk("\033[1;33;41m[WARNING] reg=0x%x val=0x%x\033[0m\n", table->access_reg, val);
	/* wait write complete */
	i = 0;
	do {
		val = ca_ne_reg_read(device_id, table->access_reg);
	} while (((1 << 31) & val) && (++i < TABLE_TRY_TIMEOUT));
	if (i >= TABLE_TRY_TIMEOUT)
		return AAL_E_ACCESSINCOMP;	/* ACCESS can't complete */

	for (i = 0; i < table->data_reg_num; i++)
		ptr[i] = ca_ne_reg_read(device_id, table->access_reg + ((table->data_reg_num - i) << 2));

	extern uint32_t ca_aal_debug;
	if(ca_aal_debug & AAL_DBG_TABLE_RAW)
	{
		int showEntry=0;
		for (i = 1; i < table->data_reg_num+1 ; i++)
		{
			if(ca_ne_reg_read(device_id, table->access_reg + (i << 2))!=0)
				showEntry=1;
		}

		if(showEntry)
		{
			for (i = 1; i < table->data_reg_num+1 ; i++)
			{
				if(i%4==1)
					printk("\n%08x: ",table->access_reg+(i<<2));
				printk("%08x ",ca_ne_reg_read(device_id, table->access_reg + (i << 2)));
			}
				printk("\n");
		}
	}


	return AAL_E_OK;
}

int __l3fe_hash_aqm_flow_stat_hw_entry_clear(aal_table_t *table, unsigned int idx)
{
	int i;
	uint32_t val = 0;
	ca_device_id_t device_id;

	if (table == NULL || table->entry == NULL) return AAL_E_TBLNOTEXIST;
	if (idx >= table->max_entry) return AAL_E_OUTRANGE;

	device_id = (table->table_id < __AAL_TABLE_8279_START__) ? 0 : 1;

	/* write the value to the specific data registers */
	for (i = 0; i < table->data_reg_num ; i++)
		ca_ne_reg_write(device_id, 0, table->access_reg + ((table->data_reg_num - i) << 2));

	/* start the write access (prepare access register) */
	val |= 1 << 31;		/* set access to start */
	val |= 1 << 30;		/* set rbw to write */
	val |= 0x2 << 11;	/* aqm table */
	val |= (idx&0x7ff);
	ca_ne_reg_write(device_id, val, table->access_reg);

	/* wait write complete */
	i = 0;
	do {
		val = ca_ne_reg_read(device_id, table->access_reg);
	} while (((1 << 31) & val) && (++i < TABLE_TRY_TIMEOUT));
	if (i >= TABLE_TRY_TIMEOUT)
		return AAL_E_ACCESSINCOMP;	/* ACCESS can't complete */

	return AAL_E_OK;

} /* hw_entry_clear */


int __l3fe_hash_aqm_flow_stat_tbl_entry_add(void *entry, unsigned int *rslt_idx)
{
	return generic_entry_add(&l3fe_aqm_flow_stat_tbl, entry, rslt_idx);
}

int __l3fe_hash_aqm_flow_stat_tbl_entry_add_by_idx(void *entry, unsigned int idx)
{
	return generic_entry_add_by_idx(&l3fe_aqm_flow_stat_tbl, entry, idx);
}

int __l3fe_hash_aqm_flow_stat_tbl_entry_del(unsigned int idx)
{
	return generic_entry_del(&l3fe_aqm_flow_stat_tbl, idx);
}

int __l3fe_hash_aqm_flow_stat_tbl_entry_set(unsigned int idx, void *entry)
{
	return generic_entry_set(&l3fe_aqm_flow_stat_tbl, idx, entry);
}

int __l3fe_hash_aqm_flow_stat_tbl_entry_get(void *entry, unsigned int *rslt_idx)
{
	return generic_entry_get(&l3fe_aqm_flow_stat_tbl, entry, rslt_idx);
}

int __l3fe_hash_aqm_flow_stat_tbl_entry_get_by_idx(unsigned int idx, void *entry)
{
	return generic_entry_get_by_idx(&l3fe_aqm_flow_stat_tbl, idx, entry);
}

int __l3fe_hash_aqm_flow_stat_tbl_table_flush(void)
{
	return generic_table_flush(&l3fe_aqm_flow_stat_tbl);
}

int __l3fe_hash_aqm_flow_stat_tbl_get_avail_count(void)
{
	return generic_get_avail_count(&l3fe_aqm_flow_stat_tbl);
}

static char* aqm_flow_type_Name[4] = { "Small", "Middle", "Big", "Error type"};
static char* aqm_flow_proto_Name[4] = { "Invalid", "Tcp", "Udp", "Other"};
void __l3fe_hash_aqm_flow_stat_tbl_entry_print(unsigned int start_idx, int count)
{
	aal_table_t *table = &l3fe_aqm_flow_stat_tbl;
	l3fe_hash_aqm_cfg_t aqm_cfg;
	int end_idx;
	int i, ret;
	unsigned int refcnt;


	if (start_idx >= L3FE_AQM_FLOW_STAT_MAX) {
		printk(KERN_ERR "%s: Out of range!\n", __func__);
		return;
	}

	if ((count < 0) || (start_idx + count > L3FE_AQM_FLOW_STAT_MAX)) {
		end_idx = L3FE_AQM_FLOW_STAT_MAX;
	} else {
		end_idx = start_idx + count;
	}

	ret = aal_l3fe_hash_aqm_cfg_get(&aqm_cfg);
	if(ret!=AAL_E_OK)
	{
		printk(KERN_INFO "\033[1;33;41m[WARNING] Fail to get aqm cfg !!, ret=%d \033[0m\n", ret);
		return;
	}
	else
	{
		if(aqm_cfg.aqm_enable==0 && aqm_cfg.mib_mode==1) // mib mode
		{
			l3fe_hash_aqm_flow_mib_tbl_entry_t mib_entry;
			
			printk(KERN_INFO "|===== AQM flow mib Table ==================================================|\n");

			for (i = start_idx; i < end_idx; i++) {
				if (ca_aal_table_sw_cache) {
					ret = __l3fe_hash_aqm_flow_stat_tbl_entry_get_by_idx(i, &mib_entry);
				} else {
					ret = __l3fe_hash_aqm_flow_stat_hw_entry_get(&l3fe_aqm_flow_stat_tbl, i, &mib_entry);
				}
				if ((ret == AAL_E_ENTRYNOTRSVD) || (ret == AAL_E_ENTRYNOTFOUND) || (ret == AAL_E_NULLPTR)) {
					printk(KERN_INFO "index %04d, NOT USED\n", i);
				} else {
					refcnt = atomic_read(&table->entry[i].refcnt);	
						
					printk(KERN_INFO "index %04d, ref count %d\n", i, refcnt);
					printk(KERN_INFO "byteCnt 	= %d(0x%x)\n", mib_entry.byteCnt, mib_entry.byteCnt);
					printk(KERN_INFO "pktCnt 	= %d(0x%x)\n", mib_entry.pktCnt, mib_entry.pktCnt);	
					
				} /* if (ret == AAL_E_XXX) */
				printk(KERN_INFO "|------------------------------------------------------------------|\n");
				cond_resched();
			}
		}
		else // aqm mode
		{
			l3fe_hash_aqm_flow_stat_tbl_entry_t stat_entry;
			
			printk(KERN_INFO "|===== AQM flow statistic Table ==================================================|\n");

			for (i = start_idx; i < end_idx; i++) {
				if (ca_aal_table_sw_cache) {
					ret = __l3fe_hash_aqm_flow_stat_tbl_entry_get_by_idx(i, &stat_entry);
				} else {
					ret = __l3fe_hash_aqm_flow_stat_hw_entry_get(&l3fe_aqm_flow_stat_tbl, i, &stat_entry);
				}
				if ((ret == AAL_E_ENTRYNOTRSVD) || (ret == AAL_E_ENTRYNOTFOUND) || (ret == AAL_E_NULLPTR)) {
					printk(KERN_INFO "index %04d, NOT USED\n", i);
				} else {
					refcnt = atomic_read(&table->entry[i].refcnt);	
						
					printk(KERN_INFO "index %04d, ref count %d\n", i, refcnt);
					printk(KERN_INFO "flow_proto = %s\n", aqm_flow_proto_Name[stat_entry.flow_proto]);
					printk(KERN_INFO "flow_type = %s\n", aqm_flow_type_Name[stat_entry.flow_type]);
					printk(KERN_INFO "cur_byteCnt = %d(0x%x)\n", stat_entry.cur_byteCnt, stat_entry.cur_byteCnt);
					printk(KERN_INFO "avg_byteCnt = %d(0x%x)\n", stat_entry.avg_byteCnt, stat_entry.avg_byteCnt);	
					printk(KERN_INFO "win_pktSize = %d(0x%x)\n", stat_entry.window_pktSize, stat_entry.window_pktSize);
				} /* if (ret == AAL_E_XXX) */
				printk(KERN_INFO "|------------------------------------------------------------------|\n");
				cond_resched();
			}
		}
	}

	return;
}

static aal_table_t l3fe_aqm_flow_stat_tbl = {
	.table_id = AAL_TABLE_L3FE_AQM_FLOW_STAT_TBL,
	.table_name = "L3FE AQM FLOW STAT/MIB TABLE",
	.max_entry = L3FE_AQM_FLOW_STAT_MAX,
	.used_entry = 0,
	.curr_ptr = 0,
	.entry_size = sizeof(l3fe_hash_aqm_flow_stat_tbl_entry_t),
	.access_reg = L3FE_FE_L3E_HS_CACHE_HASH_ACCESS,
	.data_reg_num = 7,
	.op = {
		.entry_add 			= __l3fe_hash_aqm_flow_stat_tbl_entry_add,
		.entry_add_by_idx 	= __l3fe_hash_aqm_flow_stat_tbl_entry_add_by_idx,
		.entry_del 			= __l3fe_hash_aqm_flow_stat_tbl_entry_del,
		.entry_set 			= __l3fe_hash_aqm_flow_stat_tbl_entry_set,
		.entry_get 			= __l3fe_hash_aqm_flow_stat_tbl_entry_get,
		.entry_get_by_idx 	= __l3fe_hash_aqm_flow_stat_tbl_entry_get_by_idx,
		.table_flush 		= __l3fe_hash_aqm_flow_stat_tbl_table_flush,
		.get_avail_count 	= __l3fe_hash_aqm_flow_stat_tbl_get_avail_count,
		.entry_print 		= __l3fe_hash_aqm_flow_stat_tbl_entry_print,
	},
	.hw_entry_set	= __l3fe_hash_aqm_flow_stat_hw_entry_set,
	.hw_entry_get	= __l3fe_hash_aqm_flow_stat_hw_entry_get,
	.hw_entry_clear = __l3fe_hash_aqm_flow_stat_hw_entry_clear,
};

//AQM statistic api
int aal_l3fe_hash_aqm_flow_stat_entry_add (
CA_IN	unsigned int		idx,
CA_OUT	l3fe_hash_aqm_flow_stat_tbl_entry_t *entry){
	return __l3fe_hash_aqm_flow_stat_tbl_entry_add_by_idx(entry, idx);
}

int aal_l3fe_hash_aqm_flow_stat_entry_set (
CA_IN	unsigned int		idx,
CA_OUT	l3fe_hash_aqm_flow_stat_tbl_entry_t *entry){
	return __l3fe_hash_aqm_flow_stat_hw_entry_set_directly(&l3fe_aqm_flow_stat_tbl, idx, entry);
}

int aal_l3fe_hash_aqm_flow_stat_entry_del (
CA_IN	unsigned int		idx){
	return __l3fe_hash_aqm_flow_stat_tbl_entry_del(idx);
}

int aal_l3fe_hash_aqm_flow_stat_entry_get (
CA_IN	unsigned int		idx,
CA_OUT	l3fe_hash_aqm_flow_stat_tbl_entry_t *entry){
	return __l3fe_hash_aqm_flow_stat_hw_entry_get(&l3fe_aqm_flow_stat_tbl, idx, entry);
}

int aal_l3fe_hash_aqm_flow_stat_table_flush(void)
{
	return __l3fe_hash_aqm_flow_stat_tbl_table_flush();
}

//AQM mib api
int aal_l3fe_hash_aqm_flow_mib_entry_add (
CA_IN	unsigned int		idx,
CA_OUT	l3fe_hash_aqm_flow_mib_tbl_entry_t *entry){
	return __l3fe_hash_aqm_flow_stat_tbl_entry_add_by_idx(entry, idx);
}

int aal_l3fe_hash_aqm_flow_mib_entry_set (
CA_IN	unsigned int		idx,
CA_OUT	l3fe_hash_aqm_flow_mib_tbl_entry_t *entry){
	return __l3fe_hash_aqm_flow_stat_hw_entry_set_directly(&l3fe_aqm_flow_stat_tbl, idx, entry);
}

int aal_l3fe_hash_aqm_flow_mib_entry_del (
CA_IN	unsigned int		idx){
	return __l3fe_hash_aqm_flow_stat_tbl_entry_del(idx);
}

int aal_l3fe_hash_aqm_flow_mib_entry_get (
CA_IN	unsigned int		idx,
CA_OUT	l3fe_hash_aqm_flow_mib_tbl_entry_t *entry){
	return __l3fe_hash_aqm_flow_stat_hw_entry_get(&l3fe_aqm_flow_stat_tbl, idx, entry);
}

int aal_l3fe_hash_aqm_flow_mib_table_flush(void)
{
	return __l3fe_hash_aqm_flow_stat_tbl_table_flush();
}


EXPORT_SYMBOL(aal_l3fe_hash_aqm_cfg_set);
EXPORT_SYMBOL(aal_l3fe_hash_aqm_cfg_get);
EXPORT_SYMBOL(aal_l3fe_hash_aqm_timer_cfg_set);
EXPORT_SYMBOL(aal_l3fe_hash_aqm_timer_cfg_get);
EXPORT_SYMBOL(aal_l3fe_hash_aqm_middle_cfg_set);
EXPORT_SYMBOL(aal_l3fe_hash_aqm_middle_cfg_get);
EXPORT_SYMBOL(aal_l3fe_hash_aqm_big_cfg_set);
EXPORT_SYMBOL(aal_l3fe_hash_aqm_big_cfg_get);
//EXPORT_SYMBOL(aal_l3fe_hash_aqm_flow_stat_entry_add);
EXPORT_SYMBOL(aal_l3fe_hash_aqm_flow_stat_entry_set);
//EXPORT_SYMBOL(aal_l3fe_hash_aqm_flow_stat_entry_del);
EXPORT_SYMBOL(aal_l3fe_hash_aqm_flow_stat_entry_get);
//EXPORT_SYMBOL(aal_l3fe_hash_aqm_flow_stat_table_flush);
//EXPORT_SYMBOL(aal_l3fe_hash_aqm_flow_mib_entry_add);
EXPORT_SYMBOL(aal_l3fe_hash_aqm_flow_mib_entry_set);
//EXPORT_SYMBOL(aal_l3fe_hash_aqm_flow_mib_entry_del);
EXPORT_SYMBOL(aal_l3fe_hash_aqm_flow_mib_entry_get);
//EXPORT_SYMBOL(aal_l3fe_hash_aqm_flow_mib_table_flush);



