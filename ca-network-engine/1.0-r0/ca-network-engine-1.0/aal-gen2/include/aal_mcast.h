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
 * aal_mcast.h: Hardware Abstraction Layer for Multicast to access hardware regsiters
 *
 */
#ifndef __AAL_MCAST_H__
#define __AAL_MCAST_H__

#include <soc/cortina/registers.h>

#define MCE_INDX_TBL_ENTRY_MAX		256
#define ARB_FIB_TBL_ENTRY_MAX		64
#define IM3E_MLDDA_ENTRY_MAX		256
#define IM3E_MLDSA_ENTRY_MAX		64
#if defined(CONFIG_LUNA_G3_SERIES)
#define SW_MCGID_TBL_ENTRY_MAX		1024
#define MCFIB_COS_CMD_EN 0
#define MCFIB_COS_CMD_DIS 1
#define L2FE_PE_MYMAC_MAX			8
#endif
#define L2_PE_MAC_SA_LAN_IDX		1

#define MC_RAW_ACCESS_EN 1


typedef struct {
	ca_uint64_t mc_vec		: 64;
} __attribute__((packed)) ni_mce_indx_tbl_entry_t;

typedef struct {
	ca_mac_addr_t mac_da;
	ca_uint32_t mac_cmd		: 1;
	ca_uint32_t dei			: 1;
	ca_uint32_t dei_cmd		: 1;
	ca_uint32_t dot1p		: 3;
	ca_uint32_t dot1p_cmd		: 2;
	ca_uint32_t sc_ind		: 1;
	ca_uint32_t vid			: 12;
	ca_uint32_t vlan_cmd		: 3;
	ca_uint32_t vlan_fltr_en	: 1;
	ca_uint32_t mcgid		: 10;
	ca_uint32_t mcgid_en		: 1;
	ca_uint32_t pol_id		: 9;
	ca_uint32_t pol_grp_id		: 3;
	ca_uint32_t pol_en		: 1;
	ca_uint32_t cos			: 3;
	ca_uint32_t ldpid		: 6;
	ca_uint32_t mac_sa_sel		: 3;
	ca_uint32_t mac_sa_cmd		: 1;
	ca_uint32_t permit_spid_en	: 1;
	ca_uint32_t wan_dst		: 1;
	ca_uint32_t cos_cmd		: 1;
	ca_uint32_t keep_o_lspid	: 1;
	ca_uint32_t ip_ttl_dec_cmd	: 1;
	ca_uint32_t ip_ttl_zero_fwd_ctrl: 2;
	ca_uint32_t rsvd		: 11;
} __attribute__((packed)) l2fe_arb_fib_tbl_entry_t;

typedef struct {
	ca_uint32_t	entry_valid	: 1;
	ca_uint32_t	mc_group_id	: 10;
	ca_uint32_t	v3_ind		: 1;
	ca_uint32_t	connection_id	: 8;
	ca_uint32_t	ipv6_da_0	: 32;
	ca_uint32_t	ipv6_da_1	: 32;
	ca_uint32_t	ipv6_da_2	: 32;
	ca_uint32_t	ipv6_da_3	: 32;
	ca_uint32_t	ipv6_flg	: 1;
	ca_uint32_t	vid		: 12;
	ca_uint32_t	vlan_sc_ind	: 1;
	ca_uint32_t	wan_ind		: 1;
	ca_uint32_t	reserved	: 29;
} __attribute__((packed)) im3e_mldda_entry_t;

typedef struct {
	ca_uint32_t	entry_valid	: 1;
	ca_uint32_t	mc_group_id	: 10;
	ca_uint32_t	ipv6_sa_0	: 32;
	ca_uint32_t	ipv6_sa_1	: 32;
	ca_uint32_t	ipv6_sa_2	: 32;
	ca_uint32_t	ipv6_sa_3	: 32;
	ca_uint32_t	connection_id	: 8;
	ca_uint32_t	reserved	: 13;
} __attribute__((packed)) im3e_mldsa_entry_t;

typedef struct {
	ca_mac_addr_t mac_addr;
	ca_uint32_t rsvd		: 16;
} __attribute__((packed)) l2fe_pe_my_mac_tbl_entry_t;

typedef enum {
	MC_L2 = 0,
	MC_L3 = 1,
	MC_OTHER = 2,
	MC_TYPE_MAX,
} mcgid_type_t;

typedef struct repl_key_s {
	ca_uint16_t ldpid;
	ca_uint16_t vlan_cmd;
	ca_uint16_t vlan;
#if defined(CONFIG_LUNA_G3_SERIES)	
	ca_uint16_t vpri:3;
	ca_uint16_t wifi_flowid:10;
#endif
	ca_uint16_t mac_da_cmd;
	ca_mac_addr_t mac_da;
	ca_uint16_t mac_sa_cmd;
	ca_uint16_t cos_cmd;
	ca_uint16_t cos;
	ca_uint16_t keep_o_lspid;
	ca_uint16_t mac_sa_sel;
} repl_key_t;


#if defined(CONFIG_LUNA_G3_SERIES)	
#define ACTION_VLAN_NOP 	0
#define ACTION_VLAN_PUSH 	1
#define ACTION_VLAN_POP 	2
#define ACTION_VLAN_SWAP 	3
#define ACTION_VLAN_POPALL 	4

#define ACTION_VPRI_FROM_ORIPKT				0
#define ACTION_VPRI_FROM_TABLE				1
#define ACTION_VPRI_FROM_VPRIMAPPING_TABLE	2
#define ACTION_VPRI_FROM_DSCPMAPPING_TABLE	3

typedef struct portForwardAction_s {
	ca_uint8_t  ldpid;
	ca_uint16_t src_port_filter_dis:1;	//source port filter 0:enable filter 1:disable filter
	ca_uint16_t topVlanType_svlan:1;	//Top vlan 0:Cvlan 1:Svlan
/*
	*vlan_cmd*
	ACTION_VLAN_NOP 				0:NOP 
	ACTION_VLAN_PUSH				1:push top vlan 
	ACTION_VLAN_POP 				2:pop top vlan 
	ACTION_VLAN_SWAP				3:swap top vlan 
	ACTION_VLAN_POPALL				4:pop all vlan	
*/
	ca_uint8_t  vlan_cmd;
	ca_uint16_t vlan:12;
/*
	*vpri_cmd*
	ACTION_VPRI_FROM_ORIPKT 			0:use original vpri if untag use (1) mode  
	ACTION_VPRI_FROM_TABLE				1:use table vpri 
	ACTION_VPRI_FROM_VPRIMAPPING_TABLE	2:use ingress vpri to egress vpri mapping tble if untag use (1) mode 
	ACTION_VPRI_FROM_DSCPMAPPING_TABLE	3:use tx dscp to egress vpri mapping table if is not ip packet use (2) mode else if untag use (1) mode 
*/
	ca_uint16_t vpri_cmd;			
	ca_uint16_t vpri:3;
	ca_uint16_t dei_cmd:1;				//0:NOP 1:use table dei
	ca_uint16_t dei:1;
	ca_uint16_t wifi_flowid:10;
	ca_uint16_t mac_sa_cmd:1;			//0:NOP 1:transfer to mac_sa
	ca_mac_addr_t mac_sa;
	ca_uint16_t cos_en:1;				//0:NOP using ori cos 1:useing table cos as new cos
	ca_uint16_t cos:3;
} portForwardAction_t;

#endif

typedef union {
  struct {

    ca_uint32_t ipv4_prog_addr_vld :  1 ;
    ca_uint32_t ipv4_sub_mask      :  1 ;
    ca_uint32_t ipv6_prog_addr_vld :  1 ;
    ca_uint32_t ipv6_sub_mask      :  1 ;
    ca_uint32_t ip                 :  1 ;
    ca_uint32_t ip6                :  1 ;
    ca_uint32_t rsrvd1             : 26 ;

  } s ;
  ca_uint32_t     u32 ;
} aal_mc_well_known_ip_cfg_mask_t;


typedef struct {
    ca_boolean_t ipv4_prog_addr_vld;
    ca_boolean_t ipv6_prog_addr_vld;
    ca_uint8_t   ipv4_sub_mask;
    ca_uint8_t   ipv6_sub_mask;
    ca_uint32_t  ip_addr; 
    ca_uint32_t  ip6_addr[4];
} aal_mc_well_known_ip_cfg_t;


int aal_mce_indx_init(void);
void aal_mce_indx_exit(void);

int aal_arb_fib_init(void);
void aal_arb_fib_exit(void);

int aal_im3e_control_set(/*CODEGEN_IGNORE_TAG*/L2FE_IM3E_CTRL_t *ctrl);
int aal_im3e_control_get(/*CODEGEN_IGNORE_TAG*/L2FE_IM3E_CTRL_t *ctrl);

int aal_im3e_mldda_init(void);
void aal_im3e_mldda_exit(void);

int aal_im3e_mldsa_init(void);
void aal_im3e_mldsa_exit(void);

#if defined(CONFIG_LUNA_G3_SERIES)
ca_boolean_t aal_mc_fake_vid_check(ca_uint16_t vid);
#endif

/* AAL helper functions */
ca_uint16_t aal_mc_fake_vid_get(/*CODEGEN_IGNORE_TAG*/ca_uint16_t wan_vid);
ca_uint16_t aal_mc_fake_vid_alloc(ca_uint16_t wan_vid);
void aal_mc_fake_vid_free(ca_uint16_t wan_vid);

ca_int16_t aal_mc_mcgid_alloc(void);
void aal_mc_mcgid_set_callback(ca_uint16_t mcgid, mcgid_type_t type, ca_int8_t *ptr);
ca_int8_t* aal_mc_mcgid_ptr_get(/*CODEGEN_IGNORE_TAG*/ca_uint16_t mcgid, mcgid_type_t type);

ca_int16_t aal_mc_fake_mcgid_alloc(mcgid_type_t type);
void aal_mc_fake_mcgid_set_callback(ca_uint16_t mcgid, mcgid_type_t type, ca_int8_t *ptr);
ca_int8_t* aal_mc_fake_mcgid_ptr_get(/*CODEGEN_IGNORE_TAG*/ca_uint16_t mcgid, mcgid_type_t type);

ca_status_t aal_mc_mcgid_free(ca_int16_t mcgid);
ca_status_t aal_mc_fake_mcgid_free(ca_int16_t mcgid, mcgid_type_t type);

ca_int16_t aal_mc_repl_bit_alloc(repl_key_t *key);
ca_int16_t aal_mc_repl_bit_get(/*CODEGEN_IGNORE_TAG*/repl_key_t *key);
ca_status_t aal_mc_repl_bit_free(ca_int16_t port_bit);

ca_int16_t aal_mce_repl_bit_alloc(l2fe_arb_fib_tbl_entry_t *key);
ca_int16_t aal_mce_repl_bit_get(/*CODEGEN_IGNORE_TAG*/l2fe_arb_fib_tbl_entry_t *key);
ca_status_t aal_mce_repl_bit_free(ca_int16_t port_bit);

ca_int16_t aal_mcgid_alloc(ni_mce_indx_tbl_entry_t *key);
ca_int16_t aal_mcgid_free_entry_alloc(void);
ca_int16_t aal_mcgid_get(/*CODEGEN_IGNORE_TAG*/ni_mce_indx_tbl_entry_t *key);
ca_status_t aal_mcgid_free(ca_int16_t mcgid);

void aal_umc_all_ports_drop(ca_boolean_t to_drop);

ca_int16_t aal_flooding_group_create(void);
ca_status_t aal_flooding_group_delete(
	ca_int16_t mcgid);
ca_status_t aal_flooding_port_add(
	ca_int16_t mcgid,
	ca_int16_t ldpid);
ca_status_t aal_flooding_port_delete(
	ca_int16_t mcgid,
	ca_int16_t ldpid);

ca_int16_t aal_flooding_fib_idx_alloc(void);
ca_status_t aal_flooding_fib_idx_free(ca_int16_t mc_fib_idx);
ca_status_t aal_flooding_mc_fib_add(ca_int16_t mcgid, ca_int16_t mc_fib_idx);
ca_status_t aal_flooding_mc_fib_delete(ca_int16_t mcgid, ca_int16_t mc_fib_idx);

#if defined(CONFIG_LUNA_G3_SERIES)
/*
	using example for developer:
	
	=====Alloc mcgid and add/del port:=====
	setup1. get a sw_mcgid
		-aal_sw_mcgid_alloc(&sw_mcgid);
	setup2.using sw_mcgid to adddel port action  
		-aal_port_forward_action_add(sw_mcgid,&action);
		-aal_port_forward_action_del(sw_mcgid,&action);
	setup3.apply to get hw_mcgid
		-aal_hw_mcgid_new(sw_mcgid,&new_hw_mcgid)
	setup4.update hw_mcgid to your fucntion configuration and keep original ori_hw_mcgid
		-ori_hw_mcgid=configuration.mcgid;
		-configuration.mcgid=new_hw_mcgid;
	setup5.free ori_hw_mcgid to de-reference
		-aal_hw_mcgid_free(sw_mcgid,ori_hw_mcgid);
		
	=====Free sw_mcgid======
	setup1.free your hw_mcgid first
		- aal_hw_mcgid_free(sw_mcgid,configuration.mcgid);
	setup2.free your sw_mcgid
		-aal_sw_mcgid_free(sw_mcgid);
*/
ca_status_t aal_sw_mcgid_alloc(ca_uint16_t *sw_mcgid);
ca_status_t aal_sw_mcgid_free(ca_uint16_t sw_mcgid);
ca_status_t aal_hw_mcgid_new(ca_uint16_t sw_mcgid ,ca_uint16_t *hw_mcgid);
ca_status_t aal_hw_mcgid_free(ca_uint16_t sw_mcgid ,ca_uint16_t hw_mcgid);
ca_status_t aal_port_forward_action_add(ca_uint16_t sw_mcgid ,portForwardAction_t *fwdAction);
ca_status_t aal_port_forward_action_del(ca_uint16_t sw_mcgid ,portForwardAction_t *fwdAction);
#endif

ca_status_t aal_l2fe_pe_my_mac_set(/*CODEGEN_IGNORE_TAG*/
	CA_IN ca_device_id_t dev,
	CA_IN ca_uint16_t entry_idx,
	CA_IN l2fe_pe_my_mac_tbl_entry_t *entry
);

#if defined(CONFIG_LUNA_G3_SERIES)
ca_status_t aal_l2fe_pe_my_mac_get(
	CA_IN ca_device_id_t dev,
	CA_IN ca_uint16_t *entry_idx,
	CA_IN l2fe_pe_my_mac_tbl_entry_t *entry
);

ca_status_t aal_l2fe_pe_my_mac_add(
	CA_IN ca_device_id_t dev,
	CA_IN ca_uint16_t *entry_idx,
	CA_IN l2fe_pe_my_mac_tbl_entry_t *entry
);
ca_status_t aal_l2fe_pe_my_mac_del(
	CA_IN ca_device_id_t dev,
	CA_IN ca_uint16_t entry_idx
);

#endif

/* AAL CLI debug functions */
ca_status_t aal_mc_ni_mce_indx_get(
	CA_IN ca_device_id_t dev,
	CA_IN ca_uint16_t entry_idx,
	CA_OUT ni_mce_indx_tbl_entry_t *entry
);

ca_status_t aal_mc_ni_mce_indx_set(
	CA_IN ca_device_id_t dev,
	CA_IN ca_uint16_t entry_idx,
	CA_IN ni_mce_indx_tbl_entry_t *entry
);

ca_status_t aal_mc_l2fe_arb_fib_get(
	CA_IN ca_device_id_t dev,
	CA_IN ca_uint16_t entry_idx,
	CA_OUT l2fe_arb_fib_tbl_entry_t *entry
);

ca_status_t aal_mc_l2fe_arb_fib_set(
	CA_IN ca_device_id_t dev,
	CA_IN ca_uint16_t entry_idx,
	CA_IN l2fe_arb_fib_tbl_entry_t *entry
);

ca_status_t aal_mc_im3e_mldda_get(
	CA_IN ca_device_id_t dev,
	CA_IN ca_uint16_t entry_idx,
	CA_OUT im3e_mldda_entry_t *entry
);

ca_status_t aal_mc_im3e_mldda_set(
	CA_IN ca_device_id_t dev,
	CA_IN ca_uint16_t entry_idx,
	CA_IN im3e_mldda_entry_t *entry
);

ca_status_t aal_mc_im3e_mldsa_get(
	CA_IN ca_device_id_t dev,
	CA_IN ca_uint16_t entry_idx,
	CA_OUT im3e_mldsa_entry_t *entry
);

ca_status_t aal_mc_im3e_mldsa_set(
	CA_IN ca_device_id_t dev,
	CA_IN ca_uint16_t entry_idx,
	CA_IN im3e_mldsa_entry_t *entry
);

ca_status_t aal_mc_well_known_ip_cfg_set(
    CA_IN ca_device_id_t       device_id,
    CA_IN aal_mc_well_known_ip_cfg_mask_t  ctrl_mask,
    CA_IN aal_mc_well_known_ip_cfg_t       *ctrl
);

ca_status_t aal_mc_well_known_ip_cfg_get(
    CA_IN ca_device_id_t       device_id,
    CA_IN aal_mc_well_known_ip_cfg_t       *ctrl
);


#endif /* __AAL_MCAST_H__ */
