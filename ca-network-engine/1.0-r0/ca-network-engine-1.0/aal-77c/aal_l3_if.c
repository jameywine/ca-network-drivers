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
 */
/*
 * aal_l3_if.c: Hardware Abstraction Layer for L3 IF to access hardware regsiters
 */

#include <generated/ca_ne_autoconf.h>
#include "aal_table.h"
#include "aal_l3_if.h"

/******************************************************************************/
static aal_table_t fe_l3e_if_tbl_table;

static int fe_l3e_if_tbl_entry_add(void *entry, unsigned int *rslt_idx)
{
	aal_table_t *table_p = &fe_l3e_if_tbl_table;

	return generic_entry_add(table_p, entry, rslt_idx);
}

static int fe_l3e_if_tbl_entry_add_by_idx(void *entry, unsigned int if_id)
{
	aal_table_t *table_p = &fe_l3e_if_tbl_table;
	int rc;

	rc = generic_entry_add_by_idx(table_p, entry, if_id);
	return rc;
}

static int fe_l3e_if_tbl_entry_del(unsigned int if_id)
{
	aal_table_t *table_p = &fe_l3e_if_tbl_table;
	int rc;

	rc = generic_entry_del(table_p, if_id);

	return rc;
}

static int fe_l3e_if_tbl_entry_set(unsigned int if_id, void *entry)
{
	aal_table_t *table_p = &fe_l3e_if_tbl_table;
	int rc;

	rc = generic_entry_set(table_p, if_id, entry);
	return rc;
}

static int fe_l3e_if_tbl_entry_get(void *entry, unsigned int *rslt_idx)
{
	aal_table_t *table_p = &fe_l3e_if_tbl_table;

	return generic_entry_get(table_p, entry, rslt_idx);
}

static int fe_l3e_if_tbl_entry_get_by_idx(unsigned int if_id, void *entry)
{
	aal_table_t *table_p = &fe_l3e_if_tbl_table;

	return generic_entry_get_by_idx(table_p, if_id, entry);
}

static int fe_l3e_if_tbl_table_flush(void)
{
	aal_table_t *table_p = &fe_l3e_if_tbl_table;
	int i, rc;

	rc =  generic_table_flush(table_p);

	return rc;
}

static int fe_l3e_if_tbl_get_avail_count(void)
{
	aal_table_t *table_p = &fe_l3e_if_tbl_table;

	return generic_get_avail_count(table_p);
}

static void __fe_l3e_if_tbl_entry_print(aal_table_t *table_p, unsigned int start_idx, int count)
{
	fe_l3e_if_tbl_entry_t entry;
	int end_idx;
	int i, ret;
	unsigned int refcnt;

	if (start_idx >= table_p->max_entry) {
		printk(KERN_ERR "%s: Out of range! Max is %u, but start_idx is %u.\n", __func__, table_p->max_entry, start_idx);
		return;
	}

	if ((count < 0) || (start_idx + count > table_p->max_entry)) {
		end_idx = table_p->max_entry;
	} else {
		end_idx = start_idx + count;
	}

	printk(KERN_INFO "|===== %s ==================================================|\n", table_p->table_name);

	for (i = start_idx; i < end_idx; i++) {
		if (ca_aal_table_sw_cache) {
			ret = table_p->op.entry_get_by_idx(i, &entry);
		} else {
			ret = hw_entry_get(table_p, i, &entry);
		}
		if ((ret == AAL_E_ENTRYNOTRSVD) || (ret == AAL_E_ENTRYNOTFOUND) || (ret == AAL_E_NULLPTR)) {
			printk(KERN_INFO "index %04d, NOT USED\n", i);
		} else {
			refcnt = atomic_read(&table_p->entry[i].refcnt);
			printk(KERN_INFO "index %04d, ref count %d\n", i, refcnt);
			printk(KERN_INFO "pppoe_set(1) = %d\n", entry.pppoe_set);
			printk(KERN_INFO "pppoe_vld(1) = %d\n", entry.pppoe_vld);
			printk(KERN_INFO "pppoe_session_id(16) = %d\n", entry.pppoe_session_id);
			printk(KERN_INFO "pppoe_len_control(1) = %d\n", entry.pppoe_len_control);
			printk(KERN_INFO "mac_sa_vld(1) = %d\n", entry.mac_sa_vld);
			printk(KERN_INFO "mac_sa_an_sel(4) = %d\n", entry.mac_sa_an_sel);
		}
		printk(KERN_INFO "|------------------------------------------------------------------|\n");
	}
}

static void fe_l3e_if_tbl_entry_print(unsigned int start_idx, int count)
{
	aal_table_t *table_p = &fe_l3e_if_tbl_table;

	__fe_l3e_if_tbl_entry_print(table_p, start_idx, count);
}

static aal_table_t fe_l3e_if_tbl_table = {
	.table_id = AAL_TABLE_FE_L3E_IF_TBL,
	.table_name = "L3 Interface Table",
	.max_entry = FE_L3E_IF_TBL_ENTRY_MAX,
	.used_entry = 0,
	.curr_ptr = 0,
	.entry_size = sizeof(fe_l3e_if_tbl_entry_t),
	.access_reg = L3FE_GLB_EGRESS_L3_IF_TBL_ACCESS,
	.data_reg_num = 1,
	.op = {
		.entry_add = fe_l3e_if_tbl_entry_add,
		.entry_add_by_idx = fe_l3e_if_tbl_entry_add_by_idx,
		.entry_del = fe_l3e_if_tbl_entry_del,
		.entry_set = fe_l3e_if_tbl_entry_set,
		.entry_get = fe_l3e_if_tbl_entry_get,
		.entry_get_by_idx = fe_l3e_if_tbl_entry_get_by_idx,
		.table_flush = fe_l3e_if_tbl_table_flush,
		.get_avail_count = fe_l3e_if_tbl_get_avail_count,
		.entry_print = fe_l3e_if_tbl_entry_print,
	},
};

/******************************************************************************/
int aal_fe_l3e_if_tbl_init(void)
{
	aal_table_t *table_p;
	int i, ret;

	table_p = &fe_l3e_if_tbl_table;

	spin_lock_init(&table_p->lock);

	ret = __aal_table_register(table_p->table_id, table_p);
	if (ret != AAL_E_OK)
		return ret;

	return AAL_E_OK;
}

void aal_fe_l3e_if_tbl_exit(void)
{
	aal_table_t *table_p;

	table_p = &fe_l3e_if_tbl_table;
	__aal_table_unregister(table_p->table_id);
}

/*******************************************************************************
 * APP CLI APIs
 ******************************************************************************/
ca_status_t aal_l3_if_get(
	CA_IN ca_device_id_t device_id,
	CA_IN ca_uint16_t entry_idx,
	CA_OUT fe_l3e_if_tbl_entry_t *entry
)
{
	aal_table_t *table_p = &fe_l3e_if_tbl_table;

	return hw_entry_get(table_p, entry_idx, entry);
}
EXPORT_SYMBOL(aal_l3_if_get);

ca_status_t aal_l3_if_set(
	CA_IN ca_device_id_t device_id,
	CA_IN ca_uint16_t entry_idx,
	CA_IN fe_l3e_if_tbl_entry_t *entry
)
{
	aal_table_t *table_p = &fe_l3e_if_tbl_table;
	fe_l3e_if_tbl_entry_t tmp_entry;

	if (AAL_E_OK != table_p->op.entry_get_by_idx(entry_idx, &tmp_entry))
		return table_p->op.entry_add_by_idx(entry, entry_idx);
	else
		return table_p->op.entry_set(entry_idx, entry);
}
EXPORT_SYMBOL(aal_l3_if_set);

