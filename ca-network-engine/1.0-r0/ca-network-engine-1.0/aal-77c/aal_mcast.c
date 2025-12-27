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
 * aal_mcast.c: Hardware Abstraction Layer for Multicast to access hardware regsiters
 *
 */

#include <linux/sched.h>

#include <generated/ca_ne_autoconf.h>
#include "osal_common.h"
#include "aal_common.h"
#include "aal_table.h"
#include "aal_mcast.h"
#include "aal_port.h"
#include "aal_arb.h"
#include "vlan.h"
#include "ca_aal_proc.h"
#include "aal_l2_vlan.h"


SIZE_CHECK_ASSERT(sizeof(ni_mce_indx_tbl_entry_t) == 8);
SIZE_CHECK_ASSERT(sizeof(l2fe_arb_fib_tbl_entry_t) == 12);

#define DBG(x)			{ if (ca_aal_debug & AAL_DBG_MCAST) x; }


struct l2fe_pe_mymac_s {
	ca_mac_addr_t 	mac_addr;		//reverse mac
	ca_uint16_t 	myMac_refCnt;
};
struct l2fe_pe_mymac_s free_l2fe_pe_mymac_pool[L2FE_PE_MYMAC_MAX];	

struct aal_sw_mcgid_entry_s {
	ca_uint8_t valid;
	ca_uint16_t hwMcgid;
	ca_uint16_t prev_hwMcgid;
	ca_uint8_t hwMcgidNeedUpdate;	
	ni_mce_indx_tbl_entry_t tmpMcgidVector;
};
struct aal_sw_mcgid_entry_s  swMcgid[SW_MCGID_TBL_ENTRY_MAX];

static aal_table_t ni_mce_indx_table;
#define RESERVED_MEC_INDEX 0

ca_uint g_mcast_lock = 0;

#define __MCAST_LOCK()    \
        ca_spin_lock(g_mcast_lock)

#define __MCAST_UNLOCK()   \
        ca_spin_unlock(g_mcast_lock)



int aal_mce_indx_init(void)
{
	ni_mce_indx_tbl_entry_t entry;
	spin_lock_init(&ni_mce_indx_table.lock);
	memset(&swMcgid,0,sizeof(swMcgid));
	__aal_table_register(AAL_TABLE_MCE_INDX_TBL, &ni_mce_indx_table);
	//set index 0 to reserved
	memset(&entry,0,sizeof(entry));
	generic_entry_add_by_idx(&ni_mce_indx_table, (void*)&entry, RESERVED_MEC_INDEX);
	return CA_E_OK;
}

void aal_mce_indx_exit(void)
{
	__aal_table_unregister(AAL_TABLE_MCE_INDX_TBL);
}

static int aal_mce_indx_entry_add(void *entry, unsigned int *rslt_idx)
{
	aal_table_t *table = &ni_mce_indx_table;

	if ((entry == NULL) || (rslt_idx == NULL) || (table->entry == NULL)) return AAL_E_NULLPTR;

	return generic_entry_add(&ni_mce_indx_table, entry, rslt_idx);
}

static int aal_mce_indx_entry_add_by_idx(void *entry, unsigned int idx)
{
#if !MC_RAW_ACCESS_EN
	return AAL_E_OPNOTSUPP;
#else
	return generic_entry_add_by_idx(&ni_mce_indx_table, entry, idx);
#endif
}

static int aal_mce_indx_entry_del(unsigned int idx)
{
	return generic_entry_del(&ni_mce_indx_table, idx);
}

static int aal_mce_indx_entry_set(unsigned int idx, void *entry)
{
#if !MC_RAW_ACCESS_EN
	return AAL_E_OPNOTSUPP;
#else	
	return generic_entry_set(&ni_mce_indx_table, idx, entry);
#endif
}

static int aal_mce_indx_entry_get(void *entry, unsigned int *rslt_idx)
{
	return generic_entry_get(&ni_mce_indx_table, entry, rslt_idx);
}

static int aal_mce_indx_entry_get_by_idx(unsigned int idx, void *entry)
{
	return generic_entry_get_by_idx(&ni_mce_indx_table, idx, entry);
}

static void aal_mce_indx_used_entry_print(unsigned int start_idx, int count)
{
	aal_table_t *table = &ni_mce_indx_table;
	ni_mce_indx_tbl_entry_t entry;
	int i, ret;
	unsigned int refcnt;


	printk(KERN_INFO "|===== NI MCE INDX Table ==================================================|\n");

	for (i = 0; i < table->max_entry; i++) 
	{

		if (ca_aal_table_sw_cache) 
		{
			ret = aal_mce_indx_entry_get_by_idx(i, (void *)&entry);
		} else 
		{
			ret = hw_entry_get(&ni_mce_indx_table, i, &entry);
		}
		
		refcnt = atomic_read(&table->entry[i].refcnt);

		if(refcnt==0)
			continue;
		
		if ((ret == AAL_E_ENTRYNOTRSVD) || (ret == AAL_E_ENTRYNOTFOUND) || (ret == AAL_E_NULLPTR)) 
		{
			printk(KERN_INFO "| index %04d | NOT USED\n", i);
			printk(KERN_INFO "|------------------------------------------------------------------|\n");
		} 
		else 
		{
			refcnt = atomic_read(&table->entry[i].refcnt);
			printk(KERN_INFO "| index %04d | ref count %d\n", i, refcnt);
			printk(KERN_INFO "  |- replication bits: 0x%016llx\n", entry.mc_vec);
			printk(KERN_INFO "|------------------------------------------------------------------|\n");
			cond_resched();
		}
	}
}


static void aal_mce_indx_entry_print(unsigned int start_idx, int count)
{
	aal_table_t *table = &ni_mce_indx_table;
	ni_mce_indx_tbl_entry_t entry;
	int i, ret;
	unsigned int refcnt;

	if (start_idx >= table->max_entry) {
		printk(KERN_ERR "%s: Out of range! Max is %u, but start_idx is %u.\n", __func__, table->max_entry, start_idx);
		return;
	}

	printk(KERN_INFO "|===== NI MCE INDX Table ==================================================|\n");

	for (i = 0; i < count; i++) {
		if (start_idx + i >= table->max_entry)
			break;
		if (ca_aal_table_sw_cache) {
			ret = aal_mce_indx_entry_get_by_idx(start_idx + i, (void *)&entry);
		} else {
			ret = hw_entry_get(&ni_mce_indx_table, start_idx + i, &entry);
		}
		if ((ret == AAL_E_ENTRYNOTRSVD) || (ret == AAL_E_ENTRYNOTFOUND) || (ret == AAL_E_NULLPTR)) {
			printk(KERN_INFO "| index %04d | NOT USED\n", start_idx + i);
			printk(KERN_INFO "|------------------------------------------------------------------|\n");
		} else {
			refcnt = atomic_read(&table->entry[start_idx + i].refcnt);

			printk(KERN_INFO "| index %04d | ref count %d\n", start_idx + i, refcnt);
			printk(KERN_INFO "  |- replication bits: 0x%016llx\n", entry.mc_vec);
			printk(KERN_INFO "|------------------------------------------------------------------|\n");
			cond_resched();
		}
	}
}

#if !MC_RAW_ACCESS_EN
static aal_table_t ni_mce_indx_table = {
	.table_id = AAL_TABLE_MCE_INDX_TBL,
	.table_name = "Multicast Engine (MCE)",
	.max_entry = MCE_INDX_TBL_ENTRY_MAX,
	.used_entry = 0,
	.curr_ptr = 0,
	.entry_size = sizeof(ni_mce_indx_tbl_entry_t),
	.access_reg = NI_HV_MCE_INDX_LKUP_ACCESS,
	.data_reg_num = 2,
	.op = {
		.entry_add = aal_mce_indx_entry_add,
		.entry_add_by_idx = NULL,
		.entry_del = aal_mce_indx_entry_del,
		.entry_set = NULL,
		.entry_get = aal_mce_indx_entry_get,
		.entry_get_by_idx = aal_mce_indx_entry_get_by_idx,
		.table_flush = NULL,
		.get_avail_count = NULL,
		.entry_print = aal_mce_indx_entry_print,
		.used_entry_print= aal_mce_indx_used_entry_print,
	},
};
#else
static aal_table_t ni_mce_indx_table = {
	.table_id = AAL_TABLE_MCE_INDX_TBL,
	.table_name = "Multicast Engine (MCE)",
	.max_entry = MCE_INDX_TBL_ENTRY_MAX,
	.used_entry = 0,
	.curr_ptr = 0,
	.entry_size = sizeof(ni_mce_indx_tbl_entry_t),
	.access_reg = NI_HV_MCE_INDX_LKUP_ACCESS,
	.data_reg_num = 2,
	.op = {
		.entry_add = aal_mce_indx_entry_add,
		.entry_add_by_idx = aal_mce_indx_entry_add_by_idx,
		.entry_del = aal_mce_indx_entry_del,
		.entry_set = aal_mce_indx_entry_set,
		.entry_get = aal_mce_indx_entry_get,
		.entry_get_by_idx = aal_mce_indx_entry_get_by_idx,
		.table_flush = NULL,
		.get_avail_count = NULL,
		.entry_print = aal_mce_indx_entry_print,
		.used_entry_print= aal_mce_indx_used_entry_print,
	},
};
#endif

static aal_table_t l2fe_arb_fib_table;

int aal_arb_fib_init(void)
{
	spin_lock_init(&l2fe_arb_fib_table.lock);
	memset(&free_l2fe_pe_mymac_pool,0,sizeof(free_l2fe_pe_mymac_pool));
	return __aal_table_register(AAL_TABLE_ARB_FIB_TBL, &l2fe_arb_fib_table);
}

void aal_arb_fib_exit(void)
{
	__aal_table_unregister(AAL_TABLE_ARB_FIB_TBL);
}

static int aal_arb_fib_entry_add(void *entry, unsigned int *rslt_idx)
{
	aal_table_t *table = &l2fe_arb_fib_table;

	if ((entry == NULL) || (rslt_idx == NULL) || (table->entry == NULL)) return AAL_E_NULLPTR;

	return generic_entry_add(&l2fe_arb_fib_table, entry, rslt_idx);
}

static int aal_arb_fib_entry_add_by_idx(void *entry, unsigned int idx)
{
#if !MC_RAW_ACCESS_EN
	return AAL_E_OPNOTSUPP;
#else		
	return generic_entry_add_by_idx(&l2fe_arb_fib_table, entry, idx);
#endif
}

static int aal_arb_fib_entry_del(unsigned int idx)
{
	return generic_entry_del(&l2fe_arb_fib_table, idx);
}

static int aal_arb_fib_entry_set(unsigned int idx, void *entry)
{
#if !MC_RAW_ACCESS_EN
	return AAL_E_OPNOTSUPP;
#else		
	return generic_entry_set(&l2fe_arb_fib_table, idx, entry);
#endif
}

static int aal_arb_fib_entry_get(void *entry, unsigned int *rslt_idx)
{
	return generic_entry_get(&l2fe_arb_fib_table, entry, rslt_idx);
}

static int aal_arb_fib_entry_get_by_idx(unsigned int idx, void *entry)
{
	return generic_entry_get_by_idx(&l2fe_arb_fib_table, idx, entry);
}

static void aal_arb_fib_used_entry_print(unsigned int start_idx, int count)
{
	aal_table_t *table = &l2fe_arb_fib_table;
	l2fe_arb_fib_tbl_entry_t entry;
	int i, ret;
	unsigned int refcnt;


	printk(KERN_INFO "|===== L2FE MY MAC Table ==================================================|\n");
	for(i=0; i<L2FE_PE_MYMAC_MAX ;i++)
	{
		if(free_l2fe_pe_mymac_pool[i].myMac_refCnt)
		{
			printk(KERN_INFO "[%d] mac= %02x:%02x:%02x:%02x:%02x:%02x (ref:%d)\n",i,
				free_l2fe_pe_mymac_pool[i].mac_addr[5],
				free_l2fe_pe_mymac_pool[i].mac_addr[4],
				free_l2fe_pe_mymac_pool[i].mac_addr[3],
				free_l2fe_pe_mymac_pool[i].mac_addr[2],
				free_l2fe_pe_mymac_pool[i].mac_addr[1],
				free_l2fe_pe_mymac_pool[i].mac_addr[0],
				free_l2fe_pe_mymac_pool[i].myMac_refCnt);
		}
	}
	printk(KERN_INFO "|===== L2FE ARB MC FIB Table ==================================================|\n");

	for (i = 0; i < table->max_entry; i++) {

		if (ca_aal_table_sw_cache) {
			ret = aal_arb_fib_entry_get_by_idx( i, (void *)&entry);
		} else {
			ret = hw_entry_get(&l2fe_arb_fib_table,  i, (void *)&entry);
		}

		refcnt = atomic_read(&table->entry[ i].refcnt);
		if(refcnt==0)
			continue;
		
		if ((ret == AAL_E_ENTRYNOTRSVD) || (ret == AAL_E_ENTRYNOTFOUND) || (ret == AAL_E_NULLPTR)) {
			printk(KERN_INFO "| index %04d | NOT USED\n", i);
			printk(KERN_INFO "|------------------------------------------------------------------|\n");
		} else {
			refcnt = atomic_read(&table->entry[i].refcnt);

			printk(KERN_INFO "| index %04d | ref count %d\n", i, refcnt);
			printk(KERN_INFO "  |- wan_dst: %d (distined to %s)\n", entry.wan_dst,
					(entry.wan_dst)? "WAN": "LAN");
			printk(KERN_INFO "  |- permit_spid_en: %d (%s)\n", entry.permit_spid_en,
					(entry.permit_spid_en)? "NOP": "Drop source port loopback");
			printk(KERN_INFO "  |- mac_sa_cmd: %d (%s)\n", entry.mac_sa_cmd,
					(entry.mac_sa_cmd)? "swap":"old");
			printk(KERN_INFO "  |- mac_sa_sel: %d\n", entry.mac_sa_sel);
			if(entry.mac_sa_cmd)
			{
				printk(KERN_INFO "  |- mac= %02x:%02x:%02x:%02x:%02x:%02x (ref:%d)\n", 
					free_l2fe_pe_mymac_pool[entry.mac_sa_sel].mac_addr[5],
					free_l2fe_pe_mymac_pool[entry.mac_sa_sel].mac_addr[4],
					free_l2fe_pe_mymac_pool[entry.mac_sa_sel].mac_addr[3],
					free_l2fe_pe_mymac_pool[entry.mac_sa_sel].mac_addr[2],
					free_l2fe_pe_mymac_pool[entry.mac_sa_sel].mac_addr[1],
					free_l2fe_pe_mymac_pool[entry.mac_sa_sel].mac_addr[0],
					free_l2fe_pe_mymac_pool[entry.mac_sa_sel].myMac_refCnt);
			}

			printk(KERN_INFO "  |- ldpid: 0x%03x\n", entry.ldpid);
			printk(KERN_INFO "  |- cos_cmd: %s\n", entry.cos_cmd==MCFIB_COS_CMD_EN?"MCFIB_COS_CMD_EN":"MCFIB_COS_CMD_DIS");
			printk(KERN_INFO "  |- cos: 0x%03x\n", entry.cos);
			printk(KERN_INFO "  |- pol_id: 0x%03x\n", entry.pol_id);
			
			printk(KERN_INFO "  |- c_vlan_cmd: 0x%x (%s)\n", entry.c_vlan_cmd,
					(entry.c_vlan_cmd == 1)? "push":
					(entry.c_vlan_cmd == 2)? "pop":
					(entry.c_vlan_cmd == 3)? "swap":"nop");
			printk(KERN_INFO "  |- c_vid: 0x%03x\n", entry.c_vid);
			printk(KERN_INFO "  |- c_tpid_cmd: %d \n", entry.c_tpid_cmd);
			printk(KERN_INFO "  |- c_tpid_sel: %d \n", entry.c_tpid_sel);
			printk(KERN_INFO "  |- c_dot1p_cmd: %d\n", entry.c_dot1p_cmd);
			printk(KERN_INFO "  |- c_dot1p: %d \n", entry.c_dot1p);
			printk(KERN_INFO "  |- c_dei_cmd: %d \n", entry.c_dei_cmd);
			printk(KERN_INFO "  |- c_dei: %d \n", entry.c_dei);

			printk(KERN_INFO "  |- s_vlan_cmd: 0x%x (%s)\n", entry.s_vlan_cmd,
					(entry.s_vlan_cmd == 1)? "push":
					(entry.s_vlan_cmd == 2)? "pop":
					(entry.s_vlan_cmd == 3)? "swap":"nop");
			printk(KERN_INFO "  |- s_vid: 0x%03x\n", entry.s_vid);
			printk(KERN_INFO "  |- s_tpid_cmd: %d \n", entry.s_tpid_cmd);
			printk(KERN_INFO "  |- s_tpid_sel: %d \n", entry.s_tpid_sel);
			printk(KERN_INFO "  |- dot1p_cmd: %d \n", entry.dot1p_cmd);
			printk(KERN_INFO "  |- dot1p: %d \n", entry.dot1p);
			printk(KERN_INFO "  |- dei_cmd: %d \n", entry.dei_cmd);
			printk(KERN_INFO "  |- dei: %d \n", entry.dei);

			printk(KERN_INFO "  |- keep_o_lspid: %d \n", entry.keep_o_lspid);
			printk(KERN_INFO "  |- ip_ttl_dec_cmd: %d \n", entry.ip_ttl_dec_cmd);
			printk(KERN_INFO "  |- ip_ttl_zero_fwd_ctrl: %d \n", entry.ip_ttl_zero_fwd_ctrl);

			
			printk(KERN_INFO "|------------------------------------------------------------------|\n");
			cond_resched();
		}
	}
}


static void aal_arb_fib_entry_print(unsigned int start_idx, int count)
{
	aal_table_t *table = &l2fe_arb_fib_table;
	l2fe_arb_fib_tbl_entry_t entry;
	int i, ret;
	unsigned int refcnt;

	if (start_idx >= table->max_entry) {
		printk(KERN_ERR "%s: Out of range! Max is %u, but start_idx is %u.\n", __func__, table->max_entry, start_idx);
		return;
	}

	printk(KERN_INFO "|===== L2FE MY MAC Table ==================================================|\n");
	for(i=0; i<L2FE_PE_MYMAC_MAX ;i++)
	{
		if(free_l2fe_pe_mymac_pool[i].myMac_refCnt)
		{
			printk(KERN_INFO "[%d] mac= %02x:%02x:%02x:%02x:%02x:%02x (ref:%d)\n",i,
				free_l2fe_pe_mymac_pool[i].mac_addr[5],
				free_l2fe_pe_mymac_pool[i].mac_addr[4],
				free_l2fe_pe_mymac_pool[i].mac_addr[3],
				free_l2fe_pe_mymac_pool[i].mac_addr[2],
				free_l2fe_pe_mymac_pool[i].mac_addr[1],
				free_l2fe_pe_mymac_pool[i].mac_addr[0],
				free_l2fe_pe_mymac_pool[i].myMac_refCnt);
		}
	}
	printk(KERN_INFO "|===== L2FE ARB MC FIB Table ==================================================|\n");

	for (i = 0; i < count; i++) {
		if (start_idx + i >= table->max_entry)
			break;
		if (ca_aal_table_sw_cache) {
			ret = aal_arb_fib_entry_get_by_idx(start_idx + i, (void *)&entry);
		} else {
			ret = hw_entry_get(&l2fe_arb_fib_table, start_idx + i, (void *)&entry);
		}
		if ((ret == AAL_E_ENTRYNOTRSVD) || (ret == AAL_E_ENTRYNOTFOUND) || (ret == AAL_E_NULLPTR)) {
			printk(KERN_INFO "| index %04d | NOT USED\n", start_idx + i);
			printk(KERN_INFO "|------------------------------------------------------------------|\n");
		} else {
			refcnt = atomic_read(&table->entry[i].refcnt);

			printk(KERN_INFO "| index %04d | ref count %d\n", i, refcnt);
			printk(KERN_INFO "  |- wan_dst: %d (distined to %s)\n", entry.wan_dst,
					(entry.wan_dst)? "WAN": "LAN");
			printk(KERN_INFO "  |- permit_spid_en: %d (%s)\n", entry.permit_spid_en,
					(entry.permit_spid_en)? "NOP": "Drop source port loopback");
			printk(KERN_INFO "  |- mac_sa_cmd: %d (%s)\n", entry.mac_sa_cmd,
					(entry.mac_sa_cmd)? "swap":"old");
			printk(KERN_INFO "  |- mac_sa_sel: %d\n", entry.mac_sa_sel);
			if(entry.mac_sa_cmd)
			{
				printk(KERN_INFO "  |- mac= %02x:%02x:%02x:%02x:%02x:%02x (ref:%d)\n", 
					free_l2fe_pe_mymac_pool[entry.mac_sa_sel].mac_addr[5],
					free_l2fe_pe_mymac_pool[entry.mac_sa_sel].mac_addr[4],
					free_l2fe_pe_mymac_pool[entry.mac_sa_sel].mac_addr[3],
					free_l2fe_pe_mymac_pool[entry.mac_sa_sel].mac_addr[2],
					free_l2fe_pe_mymac_pool[entry.mac_sa_sel].mac_addr[1],
					free_l2fe_pe_mymac_pool[entry.mac_sa_sel].mac_addr[0],
					free_l2fe_pe_mymac_pool[entry.mac_sa_sel].myMac_refCnt);
			}

			printk(KERN_INFO "  |- ldpid: 0x%03x\n", entry.ldpid);
			printk(KERN_INFO "  |- cos_cmd: %s\n", entry.cos_cmd==MCFIB_COS_CMD_EN?"MCFIB_COS_CMD_EN":"MCFIB_COS_CMD_DIS");
			printk(KERN_INFO "  |- cos: 0x%03x\n", entry.cos);
			printk(KERN_INFO "  |- pol_id: 0x%03x\n", entry.pol_id);
			
			printk(KERN_INFO "  |- c_vlan_cmd: 0x%x (%s)\n", entry.c_vlan_cmd,
					(entry.c_vlan_cmd == 1)? "push":
					(entry.c_vlan_cmd == 2)? "pop":
					(entry.c_vlan_cmd == 3)? "swap":"nop");
			printk(KERN_INFO "  |- c_vid: 0x%03x\n", entry.c_vid);
			printk(KERN_INFO "  |- c_tpid_cmd: %d \n", entry.c_tpid_cmd);
			printk(KERN_INFO "  |- c_tpid_sel: %d \n", entry.c_tpid_sel);
			printk(KERN_INFO "  |- c_dot1p_cmd: %d\n", entry.c_dot1p_cmd);
			printk(KERN_INFO "  |- c_dot1p: %d \n", entry.c_dot1p);
			printk(KERN_INFO "  |- c_dei_cmd: %d \n", entry.c_dei_cmd);
			printk(KERN_INFO "  |- c_dei: %d \n", entry.c_dei);

			printk(KERN_INFO "  |- s_vlan_cmd: 0x%x (%s)\n", entry.s_vlan_cmd,
					(entry.s_vlan_cmd == 1)? "push":
					(entry.s_vlan_cmd == 2)? "pop":
					(entry.s_vlan_cmd == 3)? "swap":"nop");
			printk(KERN_INFO "  |- s_vid: 0x%03x\n", entry.s_vid);
			printk(KERN_INFO "  |- s_tpid_cmd: %d \n", entry.s_tpid_cmd);
			printk(KERN_INFO "  |- s_tpid_sel: %d \n", entry.s_tpid_sel);
			printk(KERN_INFO "  |- dot1p_cmd: %d \n", entry.dot1p_cmd);
			printk(KERN_INFO "  |- dot1p: %d \n", entry.dot1p);
			printk(KERN_INFO "  |- dei_cmd: %d \n", entry.dei_cmd);
			printk(KERN_INFO "  |- dei: %d \n", entry.dei);

			printk(KERN_INFO "  |- keep_o_lspid: %d \n", entry.keep_o_lspid);
			printk(KERN_INFO "  |- ip_ttl_dec_cmd: %d \n", entry.ip_ttl_dec_cmd);
			printk(KERN_INFO "  |- ip_ttl_zero_fwd_ctrl: %d \n", entry.ip_ttl_zero_fwd_ctrl);

			
			printk(KERN_INFO "|------------------------------------------------------------------|\n");
			cond_resched();
		}
	}
}

#if !MC_RAW_ACCESS_EN

static aal_table_t l2fe_arb_fib_table= {
	.table_id = AAL_TABLE_ARB_FIB_TBL,
	.table_name = "ARB FIB",
	.max_entry = ARB_FIB_TBL_ENTRY_MAX,
	.used_entry = 0,
	.curr_ptr = 0,
	.entry_size = sizeof(l2fe_arb_fib_tbl_entry_t),
	.access_reg = L2FE_ARB_MC_FIB_TBL_ACCESS,
	.data_reg_num = 3,
	.op = {
		.entry_add = aal_arb_fib_entry_add,
		.entry_add_by_idx = NULL,
		.entry_del = aal_arb_fib_entry_del,
		.entry_set = NULL,
		.entry_get = aal_arb_fib_entry_get,
		.entry_get_by_idx = aal_arb_fib_entry_get_by_idx,
		.table_flush = NULL,
		.get_avail_count = NULL,
		.entry_print = aal_arb_fib_entry_print,
		.used_entry_print = aal_arb_fib_used_entry_print,
	},
};

#else
static aal_table_t l2fe_arb_fib_table= {
	.table_id = AAL_TABLE_ARB_FIB_TBL,
	.table_name = "ARB FIB",
	.max_entry = ARB_FIB_TBL_ENTRY_MAX,
	.used_entry = 0,
	.curr_ptr = 0,
	.entry_size = sizeof(l2fe_arb_fib_tbl_entry_t),
	.access_reg = L2FE_ARB_MC_FIB_TBL_ACCESS,
	.data_reg_num = 3,
	.op = {
		.entry_add = aal_arb_fib_entry_add,
		.entry_add_by_idx = aal_arb_fib_entry_add_by_idx,
		.entry_del = aal_arb_fib_entry_del,
		.entry_set = aal_arb_fib_entry_set,
		.entry_get = aal_arb_fib_entry_get,
		.entry_get_by_idx = aal_arb_fib_entry_get_by_idx,
		.table_flush = NULL,
		.get_avail_count = NULL,
		.entry_print = aal_arb_fib_entry_print,
		.used_entry_print = aal_arb_fib_used_entry_print,
	},
};

#endif


aal_direct_table_t l2pe_my_mac_table = {
	.max_entry = 8,
	.first_reg = L2FE_PE_MY_MAC_LOW_0,
	.reg_num = 2,
	.reg_stride = 8
};


ca_status_t aal_l2fe_pe_my_mac_get(
	CA_IN ca_device_id_t dev,
	CA_IN ca_uint16_t *entry_idx,
	CA_IN l2fe_pe_my_mac_tbl_entry_t *entry
)
{
	int i,firstInvalid=-1;
	for(i=0 ;  i<L2FE_PE_MYMAC_MAX ; i++)
	{
		if(free_l2fe_pe_mymac_pool[i].myMac_refCnt)
		{
			if(memcmp(entry->mac_addr,free_l2fe_pe_mymac_pool[i].mac_addr,sizeof(entry->mac_addr))==0)
			{
				*entry_idx = i;
				return CA_E_OK;
			}
		}
	}
	return CA_E_NOT_FOUND;
	
}


ca_status_t aal_l2fe_pe_my_mac_add(
	CA_IN ca_device_id_t dev,
	CA_IN ca_uint16_t *entry_idx,
	CA_IN l2fe_pe_my_mac_tbl_entry_t *entry
)
{
	int i,firstInvalid=-1;
	for(i=0 ; i<L2FE_PE_MYMAC_MAX ;i++)
	{
		if(free_l2fe_pe_mymac_pool[i].myMac_refCnt)
		{
			if(memcmp(entry->mac_addr,free_l2fe_pe_mymac_pool[i].mac_addr,sizeof(entry->mac_addr))==0)
			{
				//we have same entry here add refCnt and return
				free_l2fe_pe_mymac_pool[i].myMac_refCnt++;
				*entry_idx = i;
				return CA_E_OK;
			}
		}
		else
		{
			if(firstInvalid==-1)
				firstInvalid=i;
		}
	}
	if(firstInvalid==-1 )
		return CA_E_FULL;

	memcpy(free_l2fe_pe_mymac_pool[firstInvalid].mac_addr,entry->mac_addr,sizeof(entry->mac_addr));
	free_l2fe_pe_mymac_pool[firstInvalid].myMac_refCnt=1;
	aal_direct_table_set(&l2pe_my_mac_table, firstInvalid, entry, AAL_TABLE_DIR_LOW_TO_HI);
	*entry_idx=firstInvalid;
	
	return CA_E_OK;
	
}

ca_status_t aal_l2fe_pe_my_mac_del(
	CA_IN ca_device_id_t dev,
	CA_IN ca_uint16_t entry_idx
)
{

	if(free_l2fe_pe_mymac_pool[entry_idx].myMac_refCnt)
	{
		free_l2fe_pe_mymac_pool[entry_idx].myMac_refCnt--;
		return CA_E_OK;
	}
	else
		return CA_E_NOT_FOUND;	
}



ca_status_t aal_l2fe_pe_my_mac_direct_set(ca_device_id_t dev,ca_uint16_t entry_idx,l2fe_pe_my_mac_tbl_entry_t *entry)
{
	return aal_direct_table_set(&l2pe_my_mac_table, entry_idx, entry, AAL_TABLE_DIR_LOW_TO_HI);
}

ca_status_t aal_l2fe_pe_my_mac_direct_get(ca_device_id_t dev,ca_uint16_t entry_idx,l2fe_pe_my_mac_tbl_entry_t *entry)
{
	return aal_direct_table_get(&l2pe_my_mac_table, entry_idx, entry, AAL_TABLE_DIR_LOW_TO_HI);
}


ca_status_t aal_mc_ni_mce_indx_get(
	CA_IN ca_device_id_t dev,
	CA_IN ca_uint16_t entry_idx,
	CA_OUT ni_mce_indx_tbl_entry_t *entry
)
{
	return hw_entry_get(&ni_mce_indx_table, entry_idx, entry);
};

ca_status_t aal_mc_ni_mce_indx_set(
	CA_IN ca_device_id_t dev,
	CA_IN ca_uint16_t entry_idx,
	CA_IN ni_mce_indx_tbl_entry_t *entry
)
{
	ni_mce_indx_tbl_entry_t tmp_entry;

	if (AAL_E_OK != aal_mce_indx_entry_get_by_idx(entry_idx, &tmp_entry))
		return aal_mce_indx_entry_add_by_idx(entry, entry_idx);
	else
		return aal_mce_indx_entry_set(entry_idx, entry);
};

ca_status_t aal_mc_l2fe_arb_fib_get(
	CA_IN ca_device_id_t dev,
	CA_IN ca_uint16_t entry_idx,
	CA_OUT l2fe_arb_fib_tbl_entry_t *entry
)
{
	return hw_entry_get(&l2fe_arb_fib_table, entry_idx, entry);
};

ca_status_t aal_mc_l2fe_arb_fib_set(
	CA_IN ca_device_id_t dev,
	CA_IN ca_uint16_t entry_idx,
	CA_IN l2fe_arb_fib_tbl_entry_t *entry
)
{
	l2fe_arb_fib_tbl_entry_t tmp_entry;

	if (AAL_E_OK != aal_arb_fib_entry_get_by_idx(entry_idx, &tmp_entry))
		return aal_arb_fib_entry_add_by_idx(entry, entry_idx);
	else
		return aal_arb_fib_entry_set(entry_idx, entry);
};


ca_status_t aal_mc_ni_mce_indx_dump(
	CA_IN ca_device_id_t dev,
	CA_IN ca_uint16_t entry_idx
)
{
	ni_mce_indx_tbl_entry_t entry;
	ca_status_t ret = 0;

	memset(&entry, 0, sizeof(entry));

	ret =  hw_entry_get(&ni_mce_indx_table, entry_idx, &entry);
	if(AAL_E_OK != ret)
		return CA_E_PARAM;

	ca_printf("-mcgid: %d vector: 0x%016llx\r\n", entry_idx, entry.mc_vec);
	return CA_E_OK;
};

ca_status_t aal_mc_well_known_ip_cfg_set(
    CA_IN ca_device_id_t       device_id,
    CA_IN aal_mc_well_known_ip_cfg_mask_t  ctrl_mask,
    CA_IN aal_mc_well_known_ip_cfg_t       *ctrl
)
{
    L2FE_PLE_MC_WELL_KNOWN_IP_CTRL_t  ip_ctrl;
    L2FE_PLE_MC_WELL_KNOWN_IPV4_t ip4_addr;
    L2FE_PLE_MC_WELL_KNOWN_IPV6_3_t ip6_addr3;
    L2FE_PLE_MC_WELL_KNOWN_IPV6_2_t ip6_addr2;
    L2FE_PLE_MC_WELL_KNOWN_IPV6_1_t ip6_addr1;
    L2FE_PLE_MC_WELL_KNOWN_IPV6_0_t ip6_addr0;

    AAL_ASSERT_RET(ctrl != NULL, CA_E_PARAM);

    __MCAST_LOCK();

    ip_ctrl.wrd = CA_L2FE_REG_READ(L2FE_PLE_MC_WELL_KNOWN_IP_CTRL);
    ip4_addr.wrd  = CA_L2FE_REG_READ(L2FE_PLE_MC_WELL_KNOWN_IPV4);
    ip6_addr3.wrd  = CA_L2FE_REG_READ(L2FE_PLE_MC_WELL_KNOWN_IPV6_3);
    ip6_addr2.wrd  = CA_L2FE_REG_READ(L2FE_PLE_MC_WELL_KNOWN_IPV6_2);
    ip6_addr1.wrd  = CA_L2FE_REG_READ(L2FE_PLE_MC_WELL_KNOWN_IPV6_1);
    ip6_addr0.wrd  = CA_L2FE_REG_READ(L2FE_PLE_MC_WELL_KNOWN_IPV6_0);

    if (ctrl_mask.s.ipv4_prog_addr_vld)
        ip_ctrl.bf.ipv4_prog_addr_vld = ctrl->ipv4_prog_addr_vld;
    if (ctrl_mask.s.ipv6_prog_addr_vld)
        ip_ctrl.bf.ipv6_prog_addr_vld = ctrl->ipv6_prog_addr_vld;
    if (ctrl_mask.s.ipv4_sub_mask)
        ip_ctrl.bf.ipv4_sub_mask = ctrl->ipv4_sub_mask;
    if (ctrl_mask.s.ipv6_sub_mask)
        ip_ctrl.bf.ipv6_sub_mask = ctrl->ipv6_sub_mask;

    CA_L2FE_REG_WRITE(ip_ctrl.wrd, L2FE_PLE_MC_WELL_KNOWN_IP_CTRL);
    if (ctrl_mask.s.ip)
    {
        ip4_addr.bf.addr = ctrl->ip_addr;
        CA_L2FE_REG_WRITE(ip4_addr.wrd, L2FE_PLE_MC_WELL_KNOWN_IPV4);
    }
    if (ctrl_mask.s.ip6)
    {
        ip6_addr3.bf.addr = ctrl->ip6_addr[3];
        CA_L2FE_REG_WRITE(ip6_addr3.wrd, L2FE_PLE_MC_WELL_KNOWN_IPV6_3);
        ip6_addr2.bf.addr = ctrl->ip6_addr[2];
        CA_L2FE_REG_WRITE(ip6_addr2.wrd, L2FE_PLE_MC_WELL_KNOWN_IPV6_2);
        ip6_addr1.bf.addr = ctrl->ip6_addr[1];
        CA_L2FE_REG_WRITE(ip6_addr1.wrd, L2FE_PLE_MC_WELL_KNOWN_IPV6_1);
        ip6_addr0.bf.addr = ctrl->ip6_addr[0];
        CA_L2FE_REG_WRITE(ip6_addr0.wrd, L2FE_PLE_MC_WELL_KNOWN_IPV6_0);
   }

    __MCAST_UNLOCK();

    return CA_E_OK;
}

ca_status_t aal_mc_well_known_ip_cfg_get(
    CA_IN ca_device_id_t       device_id,
    CA_IN aal_mc_well_known_ip_cfg_t       *ctrl
)
{
    L2FE_PLE_MC_WELL_KNOWN_IP_CTRL_t  ip_ctrl;
    L2FE_PLE_MC_WELL_KNOWN_IPV4_t ip4_addr;
    L2FE_PLE_MC_WELL_KNOWN_IPV6_3_t ip6_addr3;
    L2FE_PLE_MC_WELL_KNOWN_IPV6_2_t ip6_addr2;
    L2FE_PLE_MC_WELL_KNOWN_IPV6_1_t ip6_addr1;
    L2FE_PLE_MC_WELL_KNOWN_IPV6_0_t ip6_addr0;



    AAL_ASSERT_RET(ctrl != NULL, CA_E_PARAM);

    __MCAST_LOCK();

    ip_ctrl.wrd  = CA_L2FE_REG_READ(L2FE_PLE_MC_WELL_KNOWN_IP_CTRL);

    ctrl->ipv4_prog_addr_vld = ip_ctrl.bf.ipv4_prog_addr_vld;
    ctrl->ipv6_prog_addr_vld = ip_ctrl.bf.ipv6_prog_addr_vld;
    ctrl->ipv4_sub_mask = ip_ctrl.bf.ipv4_sub_mask;
    ctrl->ipv6_sub_mask = ip_ctrl.bf.ipv6_sub_mask;

    ip4_addr.wrd  = CA_L2FE_REG_READ(L2FE_PLE_MC_WELL_KNOWN_IPV4);
    ctrl->ip_addr = ip4_addr.bf.addr;
    ip6_addr3.wrd  = CA_L2FE_REG_READ(L2FE_PLE_MC_WELL_KNOWN_IPV6_3);
    ctrl->ip6_addr[3] = ip6_addr3.bf.addr;
    ip6_addr2.wrd  = CA_L2FE_REG_READ(L2FE_PLE_MC_WELL_KNOWN_IPV6_2);
    ctrl->ip6_addr[2] = ip6_addr2.bf.addr;
    ip6_addr1.wrd  = CA_L2FE_REG_READ(L2FE_PLE_MC_WELL_KNOWN_IPV6_1);
    ctrl->ip6_addr[1] = ip6_addr1.bf.addr;
    ip6_addr0.wrd  = CA_L2FE_REG_READ(L2FE_PLE_MC_WELL_KNOWN_IPV6_0);
    ctrl->ip6_addr[0] = ip6_addr0.bf.addr;


    __MCAST_UNLOCK();

    return CA_E_OK;
}


static void _array_reverse_copy(unsigned char *dst, unsigned char *src, unsigned int length)
{
	int i;

	for (i = 0; i < length; i++) {
		dst[i] = src[length - i - 1];
	}
}

ca_status_t _aal_arb_mc_fib_action_add(ca_uint16_t *fibIdx ,portForwardActionVlanExtend_t *fwdAction)
{
	//init to zero
	l2fe_arb_fib_tbl_entry_t arb_fib_entry = {0};
	unsigned int rslt_idx;
	int ret;
	aal_l2_vlan_default_cfg_t	cfg;
	aal_l2_vlan_default_cfg_get(0,&cfg);

	arb_fib_entry.ldpid=fwdAction->ldpid;

	if(fwdAction->cos_en)
	{
		arb_fib_entry.cos_cmd = MCFIB_COS_CMD_EN;
		arb_fib_entry.cos = fwdAction->cos;
	}
	else
	{
		arb_fib_entry.cos_cmd = MCFIB_COS_CMD_DIS;
	}

	if(fwdAction->mac_sa_cmd)
	{
		ca_uint16_t saMacIdx=0;
		l2fe_pe_my_mac_tbl_entry_t sa_mac = {{0}};
		_array_reverse_copy(sa_mac.mac_addr, fwdAction->mac_sa, sizeof(ca_mac_addr_t));
		if(aal_l2fe_pe_my_mac_add(0,&saMacIdx,&sa_mac)!=CA_E_OK)
			return CA_E_FULL;
		arb_fib_entry.mac_sa_cmd=1;
		arb_fib_entry.mac_sa_sel=saMacIdx;
		arb_fib_entry.ip_ttl_dec_cmd=1;
	}

	if(fwdAction->src_port_filter_dis)
		arb_fib_entry.permit_spid_en=1;
	else
		arb_fib_entry.permit_spid_en=0;

	//always assign
	arb_fib_entry.pol_id = fwdAction->wifi_flowid;

	//svlan
	arb_fib_entry.s_vlan_cmd = fwdAction->svlanId_cmd;
	if(fwdAction->svlanId_cmd==ACTION_VLANTAG_BYTBL   )
	{
		arb_fib_entry.s_vid =  fwdAction->svlanId;
	}

	arb_fib_entry.s_tpid_cmd=fwdAction->svlan_tpid_cmd;
	if(fwdAction->svlan_tpid_cmd==ACTION_VLANTAG_BYTBL)
	{
		//get tpid idx
		if(cfg.tx_tpid0 == fwdAction->svlan_tpid)
			arb_fib_entry.s_tpid_sel=0;
		else if(cfg.tx_tpid1 == fwdAction->svlan_tpid)
			arb_fib_entry.s_tpid_sel=1;
		else if(cfg.tx_tpid2 == fwdAction->svlan_tpid)
			arb_fib_entry.s_tpid_sel=2;
		else if(cfg.tx_tpid3 == fwdAction->svlan_tpid)
			arb_fib_entry.s_tpid_sel=3;
		else
			printk("error can't get expect tpid \n");
	}
	arb_fib_entry.dot1p_cmd = fwdAction->svlanPri_cmd;
	if(fwdAction->svlanPri_cmd==ACTION_VLANTAG_BYTBL)
		arb_fib_entry.dot1p = fwdAction->svlanPri;

	arb_fib_entry.dei_cmd = fwdAction->svlanDei_cmd;
	if(fwdAction->svlanDei_cmd==ACTION_VLANTAG_BYTBL)
		arb_fib_entry.dei=fwdAction->svlanDei;


	//cvlan
	arb_fib_entry.c_vlan_cmd = fwdAction->cvlanId_cmd;
	if(fwdAction->cvlanId_cmd==ACTION_VLANTAG_BYTBL   )
	{
		arb_fib_entry.c_vid =  fwdAction->cvlanId;
	}

	arb_fib_entry.c_tpid_cmd=fwdAction->cvlan_tpid_cmd;
	if(fwdAction->cvlan_tpid_cmd==ACTION_VLANTAG_BYTBL)
	{
		//get tpid idx
		if(cfg.tx_tpid2 == fwdAction->cvlan_tpid)
			arb_fib_entry.c_tpid_sel=0;
		else if(cfg.tx_tpid3 == fwdAction->cvlan_tpid)
			arb_fib_entry.c_tpid_sel=1;
		else
			printk("error can't get expect tpid \n");
	}
	arb_fib_entry.c_dot1p_cmd = fwdAction->cvlanPri_cmd;
	if(fwdAction->cvlanPri_cmd==ACTION_VLANTAG_BYTBL)
		arb_fib_entry.c_dot1p = fwdAction->cvlanPri;

	arb_fib_entry.c_dei_cmd = fwdAction->cvlanDei_cmd;
	if(fwdAction->cvlanDei_cmd==ACTION_VLANTAG_BYTBL)
		arb_fib_entry.c_dei=fwdAction->cvlanDei;



	ret=aal_arb_fib_entry_add(&arb_fib_entry, &rslt_idx);

	*fibIdx=rslt_idx;

	return ret;


}


ca_status_t _aal_arb_mc_fibIdx_get(ca_uint16_t *fibIdx ,portForwardActionVlanExtend_t *fwdAction)
{
	//init to zero
	l2fe_arb_fib_tbl_entry_t arb_fib_entry = {0};
	unsigned int rslt_idx;
	int ret;
	aal_l2_vlan_default_cfg_t	cfg;

	*fibIdx=CA_UINT16_INVALID;
	aal_l2_vlan_default_cfg_get(0,&cfg);

	arb_fib_entry.ldpid=fwdAction->ldpid;

	if(fwdAction->cos_en)
	{
		arb_fib_entry.cos_cmd = MCFIB_COS_CMD_EN;
		arb_fib_entry.cos = fwdAction->cos;
	}
	else
	{
		arb_fib_entry.cos_cmd = MCFIB_COS_CMD_DIS;
	}

	if(fwdAction->mac_sa_cmd)
	{
		ca_uint16_t saMacIdx=0;
		l2fe_pe_my_mac_tbl_entry_t sa_mac = {{0}};
		_array_reverse_copy(sa_mac.mac_addr, fwdAction->mac_sa, sizeof(ca_mac_addr_t));
		if(aal_l2fe_pe_my_mac_add(0,&saMacIdx,&sa_mac)!=CA_E_OK)
			return CA_E_FULL;
		arb_fib_entry.mac_sa_cmd=1;
		arb_fib_entry.mac_sa_sel=saMacIdx;
		arb_fib_entry.ip_ttl_dec_cmd=1;
	}

	if(fwdAction->src_port_filter_dis)
		arb_fib_entry.permit_spid_en=1;
	else
		arb_fib_entry.permit_spid_en=0;

	//always assign
	arb_fib_entry.pol_id = fwdAction->wifi_flowid;

	//svlan
	arb_fib_entry.s_vlan_cmd = fwdAction->svlanId_cmd;
	if(fwdAction->svlanId_cmd==ACTION_VLANTAG_BYTBL   )
	{
		arb_fib_entry.s_vid =  fwdAction->svlanId;
	}

	arb_fib_entry.s_tpid_cmd=fwdAction->svlan_tpid_cmd;
	if(fwdAction->svlan_tpid_cmd==ACTION_VLANTAG_BYTBL)
	{
		//get tpid idx
		if(cfg.tx_tpid0 == fwdAction->svlan_tpid)
			arb_fib_entry.c_tpid_sel=0;
		else if(cfg.tx_tpid1 == fwdAction->svlan_tpid)
			arb_fib_entry.c_tpid_sel=1;
		else if(cfg.tx_tpid2 == fwdAction->svlan_tpid)
			arb_fib_entry.c_tpid_sel=2;
		else if(cfg.tx_tpid3 == fwdAction->svlan_tpid)
			arb_fib_entry.c_tpid_sel=3;
		else
			printk("error can't get expect tpid ");
	}
	arb_fib_entry.dot1p_cmd = fwdAction->svlanPri_cmd;
	if(fwdAction->svlanPri_cmd==ACTION_VLANTAG_BYTBL)
		arb_fib_entry.dot1p = fwdAction->svlanPri;

	arb_fib_entry.dei_cmd = fwdAction->svlanDei_cmd;
	if(fwdAction->svlanDei_cmd==ACTION_VLANTAG_BYTBL)
		arb_fib_entry.dei=fwdAction->svlanDei;


	//cvlan
	arb_fib_entry.c_vlan_cmd = fwdAction->cvlanId_cmd;
	if(fwdAction->cvlanId_cmd==ACTION_VLANTAG_BYTBL   )
	{
		arb_fib_entry.c_vid =  fwdAction->cvlanId;
	}

	arb_fib_entry.c_tpid_cmd=fwdAction->cvlan_tpid_cmd;
	if(fwdAction->cvlan_tpid_cmd==ACTION_VLANTAG_BYTBL)
	{
		//get tpid idx
		if(cfg.tx_tpid2 == fwdAction->cvlan_tpid)
			arb_fib_entry.c_tpid_sel=0;
		else if(cfg.tx_tpid3 == fwdAction->cvlan_tpid)
			arb_fib_entry.c_tpid_sel=1;
		else
			printk("error can't get expect tpid ");
	}
	arb_fib_entry.c_dot1p_cmd = fwdAction->cvlanPri_cmd;
	if(fwdAction->cvlanPri_cmd==ACTION_VLANTAG_BYTBL)
		arb_fib_entry.c_dot1p = fwdAction->cvlanPri;

	arb_fib_entry.c_dei_cmd = fwdAction->cvlanDei_cmd;
	if(fwdAction->cvlanDei_cmd==ACTION_VLANTAG_BYTBL)
		arb_fib_entry.c_dei=fwdAction->cvlanDei;


	ret = aal_arb_fib_entry_get(&arb_fib_entry, &rslt_idx);

	*fibIdx = rslt_idx;

	return ret;


}



ca_status_t _aal_arb_mc_fib_action_del(ca_uint16_t fibIdx)
{
	ca_int32_t ret;
	l2fe_arb_fib_tbl_entry_t arb_fib_entry = {0};
	ret = aal_arb_fib_entry_get_by_idx(fibIdx,&arb_fib_entry);
	if(ret!=AAL_E_OK)
	{
		//printk("aal_arb_fib_entry_get_by_idx  failed ret=%d",ret);
		return ret;
	}
	if(arb_fib_entry.mac_sa_cmd)
	{
		aal_l2fe_pe_my_mac_del(0,arb_fib_entry.mac_sa_sel);
	}
	return aal_arb_fib_entry_del(fibIdx);
}

ca_status_t aal_port_forward_action_add(ca_uint16_t sw_mcgid ,portForwardActionVlanExtend_t *fwdAction)
{
	ca_uint32_t fibId=CA_UINT16_INVALID;
	ca_uint32_t tmpfibId=CA_UINT16_INVALID;
	ca_int32_t ret;
	ni_mce_indx_tbl_entry_t hwMcgid_vect={0};
	int i =0;
	l2fe_arb_fib_tbl_entry_t arb_fib_entry = {0};

	if(sw_mcgid>=SW_MCGID_TBL_ENTRY_MAX || !swMcgid[sw_mcgid].valid)
		return CA_E_NOT_FOUND;


	ret=_aal_arb_mc_fib_action_add(&fibId,fwdAction);
	if(ret!=AAL_E_OK)
	{
		//printk("_aal_arb_mc_fib_action_add add failed ret=%d",ret);
		return ret;
	}

	if(swMcgid[sw_mcgid].tmpMcgidVector.mc_vec==0)
	{
		if(swMcgid[sw_mcgid].hwMcgid!=CA_UINT16_INVALID)
		{
			if(aal_mce_indx_entry_get_by_idx(swMcgid[sw_mcgid].hwMcgid,&hwMcgid_vect)!=AAL_E_OK)
				return CA_E_NOT_FOUND;
		}
		swMcgid[sw_mcgid].tmpMcgidVector.mc_vec=hwMcgid_vect.mc_vec;
		//add a copy refernece count
		for(i=0;i<ARB_FIB_TBL_ENTRY_MAX;i++)
		{
			if( (((ca_int64_t)1) << i) &  swMcgid[sw_mcgid].tmpMcgidVector.mc_vec )
			{
				if(aal_arb_fib_entry_get_by_idx(i,&arb_fib_entry)==AAL_E_OK)
				{
					aal_arb_fib_entry_add(&arb_fib_entry,&tmpfibId);
					free_l2fe_pe_mymac_pool[arb_fib_entry.mac_sa_sel].myMac_refCnt++;
				}
			}
		}
	}
	swMcgid[sw_mcgid].tmpMcgidVector.mc_vec |=  ((ca_int64_t)1)<<fibId ;
	swMcgid[sw_mcgid].hwMcgidNeedUpdate=1;

	return CA_E_OK;
}




ca_status_t aal_port_forward_action_del(ca_uint16_t sw_mcgid ,portForwardActionVlanExtend_t *fwdAction)
{
	ca_uint32_t fibId=CA_UINT16_INVALID;
	ca_uint32_t tmpfibId=CA_UINT16_INVALID;
	ca_int32_t ret;
	ni_mce_indx_tbl_entry_t hwMcgid_vect={0};
	int i =0;
	l2fe_arb_fib_tbl_entry_t arb_fib_entry = {0};

	if(sw_mcgid>=SW_MCGID_TBL_ENTRY_MAX || !swMcgid[sw_mcgid].valid)
		return CA_E_NOT_FOUND;


	if(swMcgid[sw_mcgid].tmpMcgidVector.mc_vec==0)
	{
		if(swMcgid[sw_mcgid].hwMcgid!=CA_UINT16_INVALID)
		{
			if(aal_mce_indx_entry_get_by_idx(swMcgid[sw_mcgid].hwMcgid,&hwMcgid_vect)!=AAL_E_OK)
				return CA_E_NOT_FOUND;
		}
		else
			return CA_E_NOT_FOUND;

		swMcgid[sw_mcgid].tmpMcgidVector.mc_vec=hwMcgid_vect.mc_vec;
		//add a copy refernece count
		for(i=0;i<ARB_FIB_TBL_ENTRY_MAX;i++)
		{
			if( (((ca_int64_t)1) << i) &  swMcgid[sw_mcgid].tmpMcgidVector.mc_vec )
			{
				if(aal_arb_fib_entry_get_by_idx(i,&arb_fib_entry)==AAL_E_OK)
				{
					aal_arb_fib_entry_add(&arb_fib_entry,&tmpfibId);
					free_l2fe_pe_mymac_pool[arb_fib_entry.mac_sa_sel].myMac_refCnt++;
				}
			}
		}
	}
	if(_aal_arb_mc_fibIdx_get(&fibId,fwdAction)!= AAL_E_OK)
		return CA_E_NOT_FOUND;
	if((((ca_int64_t)1) << fibId) & swMcgid[sw_mcgid].tmpMcgidVector.mc_vec)
	{
		_aal_arb_mc_fib_action_del(fibId);
		swMcgid[sw_mcgid].tmpMcgidVector.mc_vec &=  ~(((ca_int64_t)1)<<fibId) ;
	}
	else
		return CA_E_NOT_FOUND;
	
	swMcgid[sw_mcgid].hwMcgidNeedUpdate=1;

	return CA_E_OK;

}


//new export api
ca_status_t aal_sw_mcgid_alloc(ca_uint16_t *sw_mcgid)
{
	int i;
	for(i=0 ; i<SW_MCGID_TBL_ENTRY_MAX ; i++ )
	{
		if(!swMcgid[i].valid)
			break;
	}
	if(i==SW_MCGID_TBL_ENTRY_MAX)
	{
		return AAL_E_TBLFULL;
	}
	else
	{
		//init to default
		swMcgid[i].valid=1;
		swMcgid[i].tmpMcgidVector.mc_vec=0;
		swMcgid[i].hwMcgid=CA_UINT16_INVALID;
		swMcgid[i].prev_hwMcgid = CA_UINT16_INVALID;
		swMcgid[i].hwMcgidNeedUpdate=0;
		*sw_mcgid = i;
		return AAL_E_OK;
	}
}


ca_status_t aal_sw_mcgid_free(ca_uint16_t sw_mcgid)
{
	int i;
	if(sw_mcgid>=SW_MCGID_TBL_ENTRY_MAX || !swMcgid[sw_mcgid].valid)
		return AAL_E_ENTRYNOTFOUND;

	//clear tmp reference count
	if(swMcgid[sw_mcgid].tmpMcgidVector.mc_vec)
	{
		for(i=0;i<ARB_FIB_TBL_ENTRY_MAX;i++)
		{
			if( (((ca_int64_t)1) << i) &  swMcgid[sw_mcgid].tmpMcgidVector.mc_vec)
			{
				_aal_arb_mc_fib_action_del(i);
			}
		}
	}

	//clear hw reference count
	if(swMcgid[sw_mcgid].hwMcgid!=CA_UINT16_INVALID)
	{
		aal_hw_mcgid_free(sw_mcgid,swMcgid[sw_mcgid].hwMcgid);
	}
	if(swMcgid[sw_mcgid].prev_hwMcgid!=CA_UINT16_INVALID)
	{
		aal_hw_mcgid_free(sw_mcgid,swMcgid[sw_mcgid].prev_hwMcgid);
	}

	//init to default
	swMcgid[sw_mcgid].valid=0;
	swMcgid[sw_mcgid].tmpMcgidVector.mc_vec=0;
	swMcgid[sw_mcgid].hwMcgid=CA_UINT16_INVALID;
	swMcgid[sw_mcgid].prev_hwMcgid=CA_UINT16_INVALID;
	swMcgid[sw_mcgid].hwMcgidNeedUpdate=0;
	return AAL_E_OK;

}


//sync tmpMcgidVector to hwMcgidVector
ca_status_t aal_hw_mcgid_new(ca_uint16_t sw_mcgid ,ca_uint16_t *hw_mcgid)
{
	int i;
	int ret;
	unsigned int rslt_idx;

	*hw_mcgid=CA_UINT16_INVALID;

	if(sw_mcgid>=SW_MCGID_TBL_ENTRY_MAX || !swMcgid[sw_mcgid].valid)
		return AAL_E_INVALID;

	if(swMcgid[sw_mcgid].hwMcgidNeedUpdate)
	{
		if(swMcgid[sw_mcgid].tmpMcgidVector.mc_vec)
		{
			ret = aal_mce_indx_entry_add(&swMcgid[sw_mcgid].tmpMcgidVector,&rslt_idx);
			if(ret != AAL_E_OK)
				return ret;
			*hw_mcgid=rslt_idx;
			
			if(swMcgid[sw_mcgid].prev_hwMcgid!=CA_UINT16_INVALID)
			{
				aal_hw_mcgid_free(sw_mcgid,swMcgid[sw_mcgid].prev_hwMcgid);
			}

			swMcgid[sw_mcgid].prev_hwMcgid = swMcgid[sw_mcgid].hwMcgid;
			swMcgid[sw_mcgid].hwMcgid=*hw_mcgid;
			//reset to zero
			swMcgid[sw_mcgid].tmpMcgidVector.mc_vec=0;
		}
		else
		{
			//needupdate but all mcvec zero, we free all hwMcgid and return RESERVED_MEC_INDEX
			if(swMcgid[sw_mcgid].hwMcgid!=CA_UINT16_INVALID)
			{
				aal_hw_mcgid_free(sw_mcgid,swMcgid[sw_mcgid].hwMcgid);
			}
			if(swMcgid[sw_mcgid].prev_hwMcgid!=CA_UINT16_INVALID)
			{
				aal_hw_mcgid_free(sw_mcgid,swMcgid[sw_mcgid].prev_hwMcgid);
			}
			*hw_mcgid=RESERVED_MEC_INDEX;
		}
		swMcgid[sw_mcgid].hwMcgidNeedUpdate=0;
	}
	else
	{
		//return now hwMcgid
		*hw_mcgid=swMcgid[sw_mcgid].hwMcgid;
	}
	
	return AAL_E_OK;
}


ca_status_t aal_hw_mcgid_free(ca_uint16_t sw_mcgid ,ca_uint16_t hw_mcgid)
{
	int i;
	ni_mce_indx_tbl_entry_t hwMcgid_vect={0};
	if(sw_mcgid>=SW_MCGID_TBL_ENTRY_MAX || !swMcgid[sw_mcgid].valid)
		return AAL_E_ENTRYNOTFOUND;
	
	if(hw_mcgid==RESERVED_MEC_INDEX || hw_mcgid==CA_UINT16_INVALID)
		return AAL_E_INVALID;

	if(swMcgid[sw_mcgid].hwMcgid!=hw_mcgid && swMcgid[sw_mcgid].prev_hwMcgid!=hw_mcgid)
		return AAL_E_INVALID;

	//de-reference fib
	if(aal_mce_indx_entry_get_by_idx(hw_mcgid,&hwMcgid_vect)!=AAL_E_OK)
		return CA_E_NOT_FOUND;
	for(i=0;i<ARB_FIB_TBL_ENTRY_MAX;i++)
	{
		if( (((ca_int64_t)1) << i) &  hwMcgid_vect.mc_vec )
		{
			_aal_arb_mc_fib_action_del(i);
		}
	}
	
	//de-reference hwmcgid
	aal_mce_indx_entry_del(hw_mcgid);

	if(swMcgid[sw_mcgid].hwMcgid==hw_mcgid)
		swMcgid[sw_mcgid].hwMcgid = CA_UINT16_INVALID;

	if(swMcgid[sw_mcgid].prev_hwMcgid==hw_mcgid)
		swMcgid[sw_mcgid].prev_hwMcgid = CA_UINT16_INVALID;

	return AAL_E_OK;
}


EXPORT_SYMBOL(aal_mc_ni_mce_indx_get);
EXPORT_SYMBOL(aal_mc_ni_mce_indx_set);
EXPORT_SYMBOL(aal_mc_l2fe_arb_fib_get);
EXPORT_SYMBOL(aal_mc_l2fe_arb_fib_set);
EXPORT_SYMBOL(aal_mc_ni_mce_indx_dump);
EXPORT_SYMBOL(aal_l2fe_pe_my_mac_get);
EXPORT_SYMBOL(aal_l2fe_pe_my_mac_add);
EXPORT_SYMBOL(aal_l2fe_pe_my_mac_del);
EXPORT_SYMBOL(aal_l2fe_pe_my_mac_direct_set);
EXPORT_SYMBOL(aal_l2fe_pe_my_mac_direct_get);


EXPORT_SYMBOL(aal_sw_mcgid_alloc);
EXPORT_SYMBOL(aal_sw_mcgid_free);
EXPORT_SYMBOL(aal_port_forward_action_add);
EXPORT_SYMBOL(aal_port_forward_action_del);
EXPORT_SYMBOL(aal_hw_mcgid_new);
EXPORT_SYMBOL(aal_hw_mcgid_free);

EXPORT_SYMBOL(aal_mc_well_known_ip_cfg_set);
EXPORT_SYMBOL(aal_mc_well_known_ip_cfg_get);


