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
 * ca_aal_proc.c: Proc entry for Cortina AAL
 *
 */

#define pr_fmt(fmt)	KBUILD_MODNAME ":%s:%d: " fmt, __func__, __LINE__

#include <generated/ca_ne_autoconf.h>
#include <linux/string.h>
#include <linux/proc_fs.h>
#include <asm/uaccess.h>
#include <linux/seq_file.h>
#include <linux/version.h>
#include <soc/cortina/cortina-soc.h>

#include "aal_l3fe.h"
#include "aal_l3_pe.h"
#include "aal_l3_cls.h"
#include "aal_l3_stg0.h"
#include "aal_l3qm.h"
#include "aal_table.h"
#include "aal_hash.h"
#include "aal_l3_te.h"
#include "ca_aal_proc.h"

char *reason_code_str[]={
	/*reaseon #00*/"other trap",
	/*reaseon #01*/"pp/stag0 trap",
	/*reaseon #02*/"acl trap",
	/*reaseon #03*/"flow miss",
	/*reaseon #04*/"ttl equal to 0",
	/*reaseon #05*/"dmac lookup miss",
	/*reaseon #06*/"over mtu",
	/*reaseon #07*/"N/A",
	/*reaseon #08*/"N/A",
	/*reaseon #09*/"N/A",
	/*reaseon #10*/"N/A",
	/*reaseon #11*/"N/A",
	/*reaseon #12*/"N/A",
	/*reaseon #13*/"N/A",
	/*reaseon #14*/"N/A",
	/*reaseon #15*/"flow hit"
};

struct proc_dir_entry *proc_aal = NULL;

/***************************************************************************
 * cntr_drop
 ***************************************************************************/

#define CNTR_DROP_HELP_MSG \
	"Purpose: Packet/Byte Drop Counter of all sources.\n" \
	"  There are total 64 counters, the valid NUMBER range is 0 to 63.\n" \
	"  *** All dumpped numbers are not captured at same moment due to hardware design. ***\n" \
	"\n" \
	"DUMP ALL counter:\n" \
	"  echo dump > %s\n" \
	"  echo dump all > %s\n" \
	"\n" \
	"DUMP specific counter:\n" \
	"  echo dump NUMBER > %s\n" \
	"\n" \
	"CLEAR ALL counter:\n" \
	"  echo clear > %s\n" \
	"  echo clear all > %s\n" \
	"\n" \
	"CLEAR specific counter:\n" \
	"  echo clear NUMBER > %s\n" \
	"\n"

char CounterDesc[L3PE_CNTR_DROP_SRC_ENTRY_MAX][80] = {
	"PP: L2 pkt size illigal (L2_pkt_size < L2_hdr_size + L3_total_len)", // 0
	"PP: L3L4 header offset exceeds 254",
	"PP: IPv4 header checksum validation error",
	"PP: UDP checksum zero",
	"PP: Other detected errors",
	"PP: More than 2 VLAN ID", // 5
	"LPB: MRU check fail",
	"LPB: MyMAC filtering",
	"LPB: default drop",
	"Special packet drop",
	"reserved", // 10
	"DSLite/6RD: Decapsulate ECN check fail",
	"DSLite/6RD: Outer IPDA and IPSA reverse path of forwarding check fail",
	"6RD: outer and inner IPSA consistency check fail",
	"6RD: Decapsulate 6RD IPDA delegated prefix check fail",
	"6RD: Decapsulate 6RD IPMC drop", // 15
	"6RD: outer IPMC with inner IPUC packet",
	"DSLite: IPMC addr prefix check fail",
	"DSLite: IPMC embedded IPv4 addr check fail",
	"DSLite: outer IPMC with inner IPUC packet",
	"DSLite/6RD: IF ID check fail", // 20
	"DSLite: Decapsulate DSLite IPMC drop",
	"Hash Engine double check fail",
	"LPM search miss",
	"HashLite Engine double check fail",
	"T5: ILPB filter drop", // 25
	"T5: MC drop",
	"T5: SA deny",
	"T5: DA deny",
	"T5: software learning deny",
	"T5: unknown VLAN", // 30
	"T5: VLAN membership check fail",
	"T5: STP mode block drop",
	"T5: STP mode learn only and SMAC hit drop",
	"T5: VE deny",
	"T5: VE MC VLAN drop", // 35
	"T5: VE FIB drop",
	"T5: L2E FIB drop",
	"TE: unmarked PIE drop",
	"TE: marked PIE drop",
	"TE: unmarked WRED drop", // 40
	"TE: marked WRED drop",
	"TE: tail drop",
	"TE: policer drop",
	"TE: reserved7",
	"PE: TCP/UDP/RDPv1/RDPv2 checksum error", // 45
	"PE: L2 CRC error",
	"PE: MTU check fail",
	"STG1: L3 IF table",
	"STG1: FIB LDPID is blackhole",
	"STG1: TTL is 0", // 50
	"STG1: CR other drop",
	"STG2: L3 IF table",
	"STG2: FIB LDPID is blackhole",
	"STG2: TTL is 0",
	"STG2: CR other drop", // 55
	"STG3.U1: L3 IF table",
	"STG3.U1: FIB LDPID is blackhole",
	"STG3.U1: TTL is 0",
	"STG3.U1: CR other drop",
	"STG3.U2: L3 IF table", // 60
	"STG3.U2: FIB LDPID is blackhole",
	"STG3.U2: TTL is 0",
	"STG3.U2: CR other drop",
};

static int cntr_drop_show_help(struct seq_file *m, void *v)
{
	struct file *file = m->private;

	seq_printf(m, CNTR_DROP_HELP_MSG,
		file->f_path.dentry->d_iname, file->f_path.dentry->d_iname,
		file->f_path.dentry->d_iname, file->f_path.dentry->d_iname,
		file->f_path.dentry->d_iname, file->f_path.dentry->d_iname);

	return 0;
}

int cntr_drop_proc_open(struct inode *inode, struct file *file)
{
	return single_open(file, cntr_drop_show_help, (void *) file);
}

ssize_t __cntr_drop_proc_write(ca_device_id_t device_id, struct file *file, const char __user *buf, size_t count, loff_t *pos)
{
	char tmp[32];
	ssize_t len;
	char *token, *cp = tmp;
	bool isDump = true; /* false: clear counter, true: dump counter */
	bool isAll = false;
	unsigned long i, start = 0, end = L3PE_CNTR_DROP_SRC_ENTRY_MAX;
	uint64_t cntPkt, cntByte;
	int ret;

	len = min(count, (unsigned long)(sizeof(tmp) - 1));
	if (copy_from_user(tmp, buf, len))
		goto _cntr_drop_invalid;
	tmp[len] = '\0';

	/* parse 1st token */
	token = strsep(&cp, " \n");
	if (token != NULL) {
		if (strncmp(token, "clear", strlen(token)) == 0) {
			isDump = false;
		} else if (strncmp(token, "dump", strlen(token)) == 0) {
			isDump = true;
		} else {
			printk(KERN_ERR "ERROR! Invalid action '%s'.\n", token);
			goto _cntr_drop_invalid;
		}
	} else {
		goto _cntr_drop_invalid;
	}

	/* parse 2nd token */
	token = strsep(&cp, " \n");
	if (token != NULL) {
		if (strncmp(token, "all", strlen(token)) == 0) {
			isAll = true;
		} else {
#if LINUX_VERSION_CODE <= KERNEL_VERSION(3,14,35)
			if (strict_strtoul(token, 0, &start))
#else
			if (kstrtoul(token, 0, &start))
#endif
			{
				printk(KERN_ERR "ERROR! Invalid value '%s'.\n", token);
				goto _cntr_drop_invalid;
			}

			end = start + 1;
		}
	} else {
		goto _cntr_drop_invalid;
	}

	/* do action */
	if (start >= L3PE_CNTR_DROP_SRC_ENTRY_MAX) {
		printk(KERN_ERR "ERROR! Out of range. There is no counter #%lu.\n", start);
	}

	if ((isDump == false) && (isAll == true)) {
		if ((ret = aal_l3pe_cntr_drop_src_pkt_clear(device_id)) != AAL_E_OK) {
			printk(KERN_ERR "ERROR! Fail to clear drop packet count. (ret=%d)\n", ret);
			goto _cntr_drop_invalid;
		}

		if ((ret = aal_l3pe_cntr_drop_src_byte_clear(device_id)) != AAL_E_OK) {
			printk(KERN_ERR "ERROR! Fail to clear drop byte count. (ret=%d)\n", ret);
			goto _cntr_drop_invalid;
		}

		goto _cntr_drop_end;
	}

	if (isDump == true)
		printk(KERN_INFO "Counter#  PktCount       ByteCount  Description\n");
	for (i = start; i < end; i++) {
		if (isDump == true) {
			if ((ret = aal_l3pe_cntr_drop_src_pkt_get(device_id, i, &cntPkt)) != AAL_E_OK) {
				printk(KERN_ERR "ERROR! Fail to get packet count. (counter index=%lu, ret=%d)\n", i, ret);
				goto _cntr_drop_invalid;
			}

			if ((ret = aal_l3pe_cntr_drop_src_byte_get(device_id, i, &cntByte)) != AAL_E_OK) {
				printk(KERN_ERR "ERROR! Fail to get byte count. (counter index=%lu, ret=%d)\n", i, ret);
				goto _cntr_drop_invalid;
			}

			printk(KERN_INFO "%8lu  %8llu  %14llu  %s\n", i, cntPkt, cntByte, CounterDesc[i]);
		} else {
			if ((ret = aal_l3pe_cntr_drop_src_pkt_set(device_id, i, 0)) != AAL_E_OK) {
				printk(KERN_ERR "ERROR! Fail to clear packet count. (counter index=%lu, ret=%d)\n", i, ret);
				goto _cntr_drop_invalid;
			}

			if ((ret = aal_l3pe_cntr_drop_src_byte_set(device_id, i, 0)) != AAL_E_OK) {
				printk(KERN_ERR "ERROR! Fail to clear byte count. (counter index=%lu, ret=%d)\n", i, ret);
				goto _cntr_drop_invalid;
			}
		}
	}

_cntr_drop_end:
	return count;

_cntr_drop_invalid:
	/* if we return error code here, PROC fs may retry up to 3 times. */
	pr_err("ERROR! Invalid value '%s' for %s.\n", tmp, file->f_path.dentry->d_iname);
	return count;
}

ssize_t cntr_drop_proc_write(struct file *file, const char __user *buf, size_t count, loff_t *pos)
{
	return __cntr_drop_proc_write(0, file, buf, count, pos);
}

#if LINUX_VERSION_CODE < KERNEL_VERSION(5,6,0)
static const struct file_operations fops_cntr_drop __read_mostly = {
	.owner		= THIS_MODULE,
	.open		= cntr_drop_proc_open,
	.read		= seq_read,
	.write		= cntr_drop_proc_write,
};
#else
static const struct proc_ops fops_cntr_drop __read_mostly = {
	.proc_open           = cntr_drop_proc_open,
	.proc_read           = seq_read,
	.proc_write          = cntr_drop_proc_write,
};
#endif


/***************************************************************************
 * cntr_rx
 ***************************************************************************/

#define CNTR_RX_HELP_MSG \
	"Purpose: RX Couter based on Interface ID\n" \
	"\n" \
	"DUMP counter of specific Interface ID:\n" \
	"  echo dump IDX > %s\n" \
	"\n" \
	"CLEAR counter of specifc Interface ID:\n" \
	"  echo clear IDX > %s\n" \
	"\n" \
	"IDX:\n" \
	"  0 ~ 63: Interface ID 0 ~ 63\n" \
	"  64: Interface ID 64 ~ 254\n" \
	"  65: Interface ID 255\n" \
	"\n"

static int cntr_rx_show_help(struct seq_file *m, void *v)
{
	struct file *file = m->private;

	seq_printf(m, CNTR_RX_HELP_MSG, file->f_path.dentry->d_iname, file->f_path.dentry->d_iname);

	return 0;
}

int cntr_rx_proc_open(struct inode *inode, struct file *file)
{
	return single_open(file, cntr_rx_show_help, (void *) file);
}

ssize_t __cntr_rx_proc_write(ca_device_id_t device_id, struct file *file, const char __user *buf, size_t count, loff_t *pos)
{
	char tmp[32];
	ssize_t len;
	char *token, *cp = tmp;
	bool isDump = true; /* false: clear counter, true: dump counter */
	bool isAll = false;
	unsigned long index = 0;
	l3pe_cntr_rx_t data;
	int ret;

	len = min(count, (unsigned long)(sizeof(tmp) - 1));
	if (copy_from_user(tmp, buf, len))
		goto _cntr_rx_invalid;
	tmp[len] = '\0';

	/* parse 1st token */
	token = strsep(&cp, " \n");
	if (token != NULL) {
		if (strncmp(token, "clear", strlen(token)) == 0) {
			isDump = false;
		} else if (strncmp(token, "dump", strlen(token)) == 0) {
			isDump = true;
		} else {
			printk(KERN_ERR "ERROR! Invalid action '%s'.\n", token);
			goto _cntr_rx_invalid;
		}
	} else {
		goto _cntr_rx_invalid;
	}

	/* parse 2nd token */
	token = strsep(&cp, " \n");
	if (token != NULL) {
		if (strncmp(token, "all", strlen(token)) == 0) {
			isAll = true;
		} else {
#if LINUX_VERSION_CODE <= KERNEL_VERSION(3,14,35)
			if (strict_strtoul(token, 0, &index))
#else
			if (kstrtoul(token, 0, &index))
#endif
			{
				printk(KERN_ERR "ERROR! Invalid value '%s'.\n", token);
				goto _cntr_rx_invalid;
			}
		}
	} else {
		goto _cntr_rx_invalid;
	}

	/* do action */
	if (index >= L3PE_CNTR_RX_ENTRY_MAX) {
		printk(KERN_ERR "ERROR! Out of range. There is no counter #%lu.\n", index);
	}

	if ((isDump == true) && (isAll == true)) {
		printk(KERN_ERR "ERROR! Does not support DUMP ALL.\n");
		goto _cntr_rx_invalid;
	}

	if ((isDump == false) && (isAll == true)) {
		if ((ret = aal_l3pe_cntr_rx_clear(device_id)) != AAL_E_OK) {
			printk(KERN_ERR "ERROR! Fail to clear RX count. (ret=%d)\n", ret);
			goto _cntr_rx_invalid;
		}

		goto _cntr_rx_end;
	}

	if (isDump == true) {
		ret = aal_l3pe_cntr_rx_get(device_id, index, &data);
		if (ret != AAL_E_OK) {
			printk(KERN_ERR "ERROR! Fail to get RX counter #%lu. (ret=%d)\n", index, ret);
			goto _cntr_rx_invalid;
		}

		if (index < 64) {
			printk(KERN_INFO "RX counter of IFID #%lu:\n", index);
		} else if (index == 64) {
			printk(KERN_INFO "RX counter of IFID #64 ~ #254:\n");
		} else if (index == 65) {
			printk(KERN_INFO "RX counter of IFID #255:\n");
		} else {
			printk(KERN_INFO "RX counter of unknown IFID:\n");
		}

		printk(KERN_INFO "  RX bytes: %llu\n", data.byte);
		printk(KERN_INFO "  Unicast packets: %u\n", data.uc_pkt);
		printk(KERN_INFO "  None-Unicast packets: %u\n", data.nuc_pkt);
		printk(KERN_INFO "  Dropped bytes: %llu\n", data.drop_byte);
		printk(KERN_INFO "  Dropped packets: %u\n", data.drop_pkt);
		printk(KERN_INFO "  Error packets: %u\n", data.error_pkt);

	} else {

		memset(&data, 0, sizeof(data));
		ret = aal_l3pe_cntr_rx_set(device_id, index, &data);
		if (ret != AAL_E_OK) {
			printk(KERN_ERR "ERROR! Fail to clear RX counter #%lu. (ret=%d)\n", index, ret);
			goto _cntr_rx_invalid;
		}

		printk(KERN_INFO "RX counter #%lu is cleared.\n", index);

	}

_cntr_rx_end:
	return count;

_cntr_rx_invalid:
	/* if we return error code here, PROC fs may retry up to 3 times. */
	pr_err("ERROR! Invalid value '%s' for %s.\n", tmp, file->f_path.dentry->d_iname);
	return count;
}

ssize_t cntr_rx_proc_write(struct file *file, const char __user *buf, size_t count, loff_t *pos)
{
	return __cntr_rx_proc_write(0, file, buf, count, pos);
}


#if LINUX_VERSION_CODE < KERNEL_VERSION(5,6,0)
static const struct file_operations fops_cntr_rx __read_mostly = {
	.owner		= THIS_MODULE,
	.open		= cntr_rx_proc_open,
	.read		= seq_read,
	.write		= cntr_rx_proc_write,
};
#else
static const struct proc_ops fops_cntr_rx __read_mostly = {
	.proc_open           = cntr_rx_proc_open,
	.proc_read           = seq_read,
	.proc_write          = cntr_rx_proc_write,
};
#endif

/***************************************************************************
 * cntr_tx
 ***************************************************************************/

#define CNTR_TX_HELP_MSG \
	"Purpose: TX Couter based on Interface ID\n" \
	"\n" \
	"DUMP counter of specific Interface ID:\n" \
	"  echo dump IDX > %s\n" \
	"\n" \
	"CLEAR counter of specifc Interface ID:\n" \
	"  echo clear IDX > %s\n" \
	"\n" \
	"IDX:\n" \
	"  0 ~ 63: Interface ID 0 ~ 63\n" \
	"  64: Interface ID 64 ~ 254\n" \
	"  65: Interface ID 255\n" \
	"\n"

static int cntr_tx_show_help(struct seq_file *m, void *v)
{
	struct file *file = m->private;

	seq_printf(m, CNTR_TX_HELP_MSG, file->f_path.dentry->d_iname, file->f_path.dentry->d_iname);

	return 0;
}

int cntr_tx_proc_open(struct inode *inode, struct file *file)
{
	return single_open(file, cntr_tx_show_help, (void *) file);
}

ssize_t __cntr_tx_proc_write(ca_device_id_t device_id, struct file *file, const char __user *buf, size_t count, loff_t *pos)
{
	char tmp[32];
	ssize_t len;
	char *token, *cp = tmp;
	bool isDump = true; /* false: clear counter, true: dump counter */
	bool isAll = false;
	unsigned long index = 0;
	l3pe_cntr_tx_t data;
	int ret;

	len = min(count, (unsigned long)(sizeof(tmp) - 1));
	if (copy_from_user(tmp, buf, len))
		goto _cntr_tx_invalid;
	tmp[len] = '\0';

	/* parse 1st token */
	token = strsep(&cp, " \n");
	if (token != NULL) {
		if (strncmp(token, "clear", strlen(token)) == 0) {
			isDump = false;
		} else if (strncmp(token, "dump", strlen(token)) == 0) {
			isDump = true;
		} else {
			printk(KERN_ERR "ERROR! Invalid action '%s'.\n", token);
			goto _cntr_tx_invalid;
		}
	} else {
		goto _cntr_tx_invalid;
	}

	/* parse 2nd token */
	token = strsep(&cp, " \n");
	if (token != NULL) {
		if (strncmp(token, "all", strlen(token)) == 0) {
			isAll = true;
		} else {
#if LINUX_VERSION_CODE <= KERNEL_VERSION(3,14,35)
			if (strict_strtoul(token, 0, &index))
#else
			if (kstrtoul(token, 0, &index))
#endif
			{
				printk(KERN_ERR "ERROR! Invalid value '%s'.\n", token);
				goto _cntr_tx_invalid;
			}
		}
	} else {
		goto _cntr_tx_invalid;
	}

	/* do action */
	if (index >= L3PE_CNTR_TX_ENTRY_MAX) {
		printk(KERN_ERR "ERROR! Out of range. There is no counter #%lu.\n", index);
	}

	if ((isDump == true) && (isAll == true)) {
		printk(KERN_ERR "ERROR! Does not support DUMP ALL.\n");
		goto _cntr_tx_invalid;
	}

	if ((isDump == false) && (isAll == true)) {
		if ((ret = aal_l3pe_cntr_tx_clear(device_id)) != AAL_E_OK) {
			printk(KERN_ERR "ERROR! Fail to clear TX count. (ret=%d)\n", ret);
			goto _cntr_tx_invalid;
		}

		goto _cntr_tx_end;
	}

	if (isDump == true) {
		ret = aal_l3pe_cntr_tx_get(device_id, index, &data);
		if (ret != AAL_E_OK) {
			printk(KERN_ERR "ERROR! Fail to get TX counter #%lu. (ret=%d)\n", index, ret);
			goto _cntr_tx_invalid;
		}

		if (index < 64) {
			printk(KERN_INFO "TX counter of IFID #%lu:\n", index);
		} else if (index == 64) {
			printk(KERN_INFO "TX counter of IFID #64 ~ #254:\n");
		} else if (index == 65) {
			printk(KERN_INFO "TX counter of IFID #255:\n");
		} else {
			printk(KERN_INFO "TX counter of unknown IFID:\n");
		}

		printk(KERN_INFO "  TX bytes: %llu\n", data.byte);
		printk(KERN_INFO "  Unicast packets: %u\n", data.uc_pkt);
		printk(KERN_INFO "  None-Unicast packets: %u\n", data.nuc_pkt);
		printk(KERN_INFO "  Dropped bytes: %llu\n", data.drop_byte);
		printk(KERN_INFO "  Dropped packets: %u\n", data.drop_pkt);

	} else {

		memset(&data, 0, sizeof(data));
		ret = aal_l3pe_cntr_tx_set(device_id, index, &data);
		if (ret != AAL_E_OK) {
			printk(KERN_ERR "ERROR! Fail to clear TX counter #%lu. (ret=%d)\n", index, ret);
			goto _cntr_tx_invalid;
		}

		printk(KERN_INFO "TX counter #%lu is cleared.\n", index);

	}

_cntr_tx_end:
	return count;

_cntr_tx_invalid:
	/* if we return error code here, PROC fs may retry up to 3 times. */
	pr_err("ERROR! Invalid value '%s' for %s.\n", tmp, file->f_path.dentry->d_iname);
	return count;
}

ssize_t cntr_tx_proc_write(struct file *file, const char __user *buf, size_t count, loff_t *pos)
{
	return __cntr_tx_proc_write(0, file, buf, count, pos);
}


#if LINUX_VERSION_CODE < KERNEL_VERSION(5,6,0)
static const struct file_operations fops_cntr_tx __read_mostly = {
	.owner		= THIS_MODULE,
	.open		= cntr_tx_proc_open,
	.read		= seq_read,
	.write		= cntr_tx_proc_write,
};
#else
static const struct proc_ops fops_cntr_tx __read_mostly = {
	.proc_open           = cntr_tx_proc_open,
	.proc_read           = seq_read,
	.proc_write          = cntr_tx_proc_write,
};
#endif

/***************************************************************************
 * l3fe_debug
 ***************************************************************************/

#define L3FE_DEBUG_HELP_MSG \
	"Purpose: Debug packet in L3FE\n" \
	"  *** Not ensure the dump contents belong to same packet due to hardware design. ***\n" \
	"\n" \
	"READ Usage: cat %s\n" \
	"WRITE Usage: echo VALUE > %s\n" \
	"  0: HDR_I between PP ~ STG0\n" \
	"  1: HDR_I between STG0 ~ T1 (CLS); LPB & SPB results are merged\n" \
	"  2: HDR_I between STG1 ~ T2 (Hash); include IPnIP decapsulation result\n" \
	"  3: CLS result\n" \
	"  4: Parsed inner IP header between PP ~ STG0\n" \
	"  5: HDR_I after common FIB result merged (before IPnIP decapsulation)\n" \
	"  6: HDR_I between STG1 ~ T2 (Hash)\n" \
	"  7: HDR_I between T2 (Hash) ~ STG2\n" \
	"  8: HDR_I between STG2 ~ T3 (LPM); could check if hash is hit, and Hash FIB is merged if stage2_ctrl is 0\n" \
	"  9: HDR_I between T3 (LPM) ~ T4 (HashLite)\n" \
	"  10: HDR_I between T4 (HashLite) ~ STG3.U1; only could check if HashLite is hit\n" \
	"  11: HDR_I between STG3.U1 ~ STG3.U2; HashLite FIB is merged\n" \
	"  12: HDR_I between STG3.U2 ~ T5 (L2 Lookup); Hash FIB is merged if stage3_ctrl is 0\n" \
	"  13: HDR_I between T5 (L2 Lookup) ~ TE Control\n" \
	"  14: HDR_I between TE Control ~ Packet Editor\n" \
	"  15: HDR_A before Packet Parser\n" \
	"  16: HDR_A after Packet Editor\n" \
	"  17: L3FE 10-bit packet counter\n" \
	"  20: L3FE Latch debugging On\n" \
	"  21: L3FE Latch debugging Off\n" \
	"  22: L3FE Latch HDR_I between PP ~ STG0\n" \
	"  23: L3FE Latch INNER_IP between PP ~ STG0\n" \
	"  24: L3FE Latch HDR_I before PE\n" \
	"  25: L3FE Latch additional drop code\n" \
	"\n"

static int l3fe_debug_show_help(struct seq_file *m, void *v)
{
	struct file *file = m->private;

	seq_printf(m, L3FE_DEBUG_HELP_MSG, file->f_path.dentry->d_iname, file->f_path.dentry->d_iname);

	return 0;
}

static void l3fe_debug_dump_hdr_a(L3FE_HDR_A_t *hdr)
{
	printk(KERN_INFO "<HDR_A>\n");
	printk(KERN_INFO "  cpu_flg: %u, deep_q: %u\n", hdr->cpu_flg, hdr->deep_q);
	printk(KERN_INFO "  pol_grp_id(3): 0x%X, pol_id(9): 0x%03X, pol_en: %u ", hdr->pol_grp_id, hdr->pol_id, hdr->pol_en);
	switch (hdr->pol_en) {
	case 0: printk("[Disabled]\n"); break;
	case 1: printk("[L2 Enabled]\n"); break;
	case 2: printk("[L3 Enabled]\n"); break;
	case 3: printk("[L2 & L3 Enabled]\n"); break;
	default: printk("[INVALID]\n"); break;
	}

	printk(KERN_INFO "  mark: %u, mirror: %u, no_drop: %u, drop_code: %u\n",
		hdr->mark, hdr->mirror, hdr->no_drop, hdr->drop_code);

	printk(KERN_INFO "  rx_pkt_type: %u ", hdr->rx_pkt_type);
	switch (hdr->rx_pkt_type) {
	case 0: printk("[Unicast or Disable L2 Learning]\n"); break;
	case 1: printk("[Broadcast]\n"); break;
	case 2: printk("[Multicast]\n"); break;
	case 3: printk("[Unknown Unicast or Enable L2 Learning]\n"); break;
	}

	printk(KERN_INFO "  hdr_type: %u ", hdr->hdr_type);
	switch (hdr->hdr_type) {
	case 0: printk("[Generic Unicast HDR]\n"); break;
	case 1: printk("[Multicast HDR, MCGID is valid]\n"); break;
	case 2: printk("[CPU bound packet, MCGID contains L2 learning info]\n"); break;
	case 3: printk("[PTP Packet]\n"); break;
	default: printk("[INVALID]\n"); break;
	}

	printk(KERN_INFO "  mcgid(8): 0x%02X, fe_bypass: %u, pkt_size(14): 0x%04X\n",
		hdr->mcgid, hdr->fe_bypass, hdr->pkt_size);
	printk(KERN_INFO "  lspid(6): 0x%02X, ldpid(6): 0x%02X, cos: %u\n", hdr->lspid, hdr->ldpid, hdr->cos);
}

static void l3fe_debug_dump_hdr_i(L3FE_HDR_I_t *hdr, unsigned long where)
{
	#define SWIDSTRLEN	16
	char swid_str[SWIDSTRLEN]={0};
	
	snprintf(swid_str, SWIDSTRLEN, "%s", "---");

	printk(KERN_INFO "<Table Control>\n");
	printk(KERN_INFO "	t0_ctrl: %u, t1_ctrl(4): 0x%X, t2_ctrl(4): 0x%X\n", hdr->t0_ctrl, hdr->t1_ctrl, hdr->t2_ctrl);
	printk(KERN_INFO "	igr_l3_if_idx(6): %u, egr_l3_if_idx(6): %u, l3_if_counter_en: %u\n",	hdr->igr_l3_if_idx, hdr->egr_l3_if_idx, hdr->l3_if_counter_en);

	if (hdr->stage2_ctrl == 0) {
		printk(KERN_INFO "	stage2_ctrl: 0 [Merge type-0 and type-1 result of Hash Engine]\n");
	} else {
		printk(KERN_INFO "	stage2_ctrl: 1 [Do NOT merge type-0 result of Hash Engine]\n");
	}

	printk(KERN_INFO "	modify_vlan_only: %u\n", hdr->modify_vlan_only);

	printk(KERN_INFO "	keep_org_pkt: %u, keep_ts: %u, hdr_ptp: %u\n", hdr->keep_org_pkt, hdr->keep_ts, hdr->hdr_ptp);

	printk(KERN_INFO "	flow_type: %u (%s)\n", hdr->flow_type, (hdr->flow_type == 0)?"small":((hdr->flow_type == 1)?"middle":"big"));

	// --------------------------- //

	printk(KERN_INFO "<Info for PE module>\n");
	printk(KERN_INFO "orig_packet_len(14): 0x%04X, l4_offset(8): 0x%02X, l4_inner_offset(8): 0x%02X, l3_offset(8): 0x%02X, l3_inner_offset(8): 0x%02X\n",
		hdr->orig_packet_len, hdr->l4_offset, hdr->l4_inner_offset, hdr->l3_offset, hdr->l3_inner_offset);
	printk(KERN_INFO "	l4_rdp_hdr_len(8): 0x%02X, ori_pppoe_tag: %u, ori_inner_pppoe_tag: %u\n",
		hdr->l4_rdp_hdr_len, hdr->ori_pppoe_tag, hdr->ori_inner_pppoe_tag);
	printk(KERN_INFO "	l3_outer_popped: %u, drop_src(6): 0x%02X\n",
		hdr->l3_outer_popped, hdr->drop_src);

	// --------------------------- //

	printk(KERN_INFO "<CPU Header>\n");
	printk(KERN_INFO "	fwd_vld(9): 0x%03X\n", hdr->fwd_vld);
	printk(KERN_INFO "	  [CLS: %s]\n", (hdr->fwd_vld & 0x1) ? "Hit" : "NO Hit");
	printk(KERN_INFO "	  [Hash(type-0): ");
	switch ((hdr->fwd_vld >> 1) & 0x3) {
	case 0: printk("NO Hit"); break;
	case 1: printk("Hit Overflow Entry"); break;
	case 2: printk("Hit Cache Hash Entry"); break;
	case 3: printk("Hit Main Hash Entry"); break;
	}
	printk(", Hash(type-1): ");
	switch ((hdr->fwd_vld >> 3) & 0x3) {
	case 0: printk("NO Hit"); break;
	case 1: printk("Hit Overflow Entry"); break;
	case 2: printk("Hit Cache Hash Entry"); break;
	case 3: printk("Hit Main Hash Entry"); break;
	}
	printk("]\n");
	printk(KERN_INFO "	  [cos remarking hit: %s]\n", ((hdr->fwd_vld >> 5) & 0x1) ? "Hit" : "NO Hit");
	printk(KERN_INFO "	  [ldpid remapping hit: %s]\n", ((hdr->fwd_vld >> 6) & 0x1) ? "Hit" : "NO Hit");
	printk(KERN_INFO "	cls_action(12): 0x%03X [std_fib: %u, fib_index: %u]\n",
		hdr->cls_action, (hdr->cls_action & 0x400) >> 10, hdr->cls_action & 0x3ff);

	printk(KERN_INFO "	hash_dbl_chk_fail(3): 0x%X\n", hdr->hash_dbl_chk_fail);
	if (hdr->hash_dbl_chk_fail & 0x1) {
		printk(KERN_INFO "	  [Hash Engine double check fail (type-0)]\n");
	}
	if (hdr->hash_dbl_chk_fail & 0x2) {
		printk(KERN_INFO "	  [Hash Engine double check fail (type-1)]\n");
	}

	printk(KERN_INFO "	hash_idx(21): 0x%06X, cache_way(5): 0x%02X\n", hdr->hash_idx, hdr->cache_way);
	if (((hdr->fwd_vld >> 1) & 0x3) == 1) {
		printk(KERN_INFO "	  [overflow_hash_idx(6): 0x%02X]\n", hdr->hash_idx & 0x3f);
	}
	else if (((hdr->fwd_vld >> 1) & 0x3) == 2) {
		printk(KERN_INFO "	  [cache_hash_idx(11): 0x%03X, hash_profile(4): 0x%X]\n", hdr->hash_idx & 0x7ff, (hdr->hash_idx >> 16) & 0xf);
	}
	else if (((hdr->fwd_vld >> 1) & 0x3) == 3) {
		printk(KERN_INFO "	  [hash_idx(16): 0x%04X, hash_profile(4): 0x%X]\n", hdr->hash_idx & 0xffff, (hdr->hash_idx >> 16) & 0xf);
	}

	// --------------------------- //

	/* Some HDR_A fields filled by L2FE/NI are manipulated by L3FE.PP temporarily:
	 *	 HDR_A.ldpid --> HDR_I.lspid
	 *	 HDR_A.lspid --> HDR_I.o_lspid
	 *	 HDR_A.mcgid --> HDR_I.mcgid(ldpid)
	 * These manipulated fields are restored to proper fields by STG1.
	 *
	 * If L3FE_STG0_CTRL.lpb_idx_mode is 0, PP uses HDR_A.ldpid to index reg L3FE_STG0_LDPID_MAP.
	 * If L3FE_STG0_CTRL.lpb_idx_mode is 1, PP uses HDR_A.lspid to index reg L3FE_STG0_LPB_IDX_TBL.
	 */
	printk(KERN_INFO "<Source Port ID>\n");
	printk(KERN_INFO "	pspid(4): 0x%X, lspid(6): 0x%02X, o_lspid(6): 0x%02X\n", hdr->pspid, hdr->lspid, hdr->o_lspid);

	// --------------------------- //

	printk(KERN_INFO "<Destination Port ID>\n");
	printk(KERN_INFO "	dpid_pri: %u, mc: %u, mcgid/ldpid(10): 0x%03X, deepq: %u, no_drop: %u, mrr_en: %u\n",
		hdr->dpid_pri, hdr->mc, hdr->mcgid, hdr->deepq, hdr->no_drop, hdr->mrr_en);

	// --------------------------- //

	printk(KERN_INFO "<COS>\n");
	printk(KERN_INFO "	cos: %u\n", hdr->cos);

	// --------------------------- //

	printk(KERN_INFO "<Policer ID>\n");
	printk(KERN_INFO "	pol_grp_id(3): 0x%X, pol_id(8): 0x%02X, pol_en(2): %u, pol_all_bypass: %u, qos_premark: %u\n",
		hdr->pol_grp_id, hdr->pol_id, hdr->pol_en, hdr->pol_all_bypass, hdr->qos_premark);
	printk(KERN_INFO "	pol2_id_msb(3): 0x%X, pol2_en: %u, pol3_id(6): 0x%02X, pol3_en: %u\n",
		hdr->pol2_id_msb, hdr->pol2_en, hdr->pol3_id, hdr->pol3_en);

	// --------------------------- //

	if((hdr->keep_org_pkt==0)&&(hdr->mcgid>=0x10)&&(hdr->mcgid<=0x17))	
		snprintf(swid_str, SWIDSTRLEN, "%s", "to_wifi");
	else if((hdr->keep_org_pkt==1)&&(hdr->o_lspid!=0x7)&&(hdr->mdata_l & 0xff))
		snprintf(swid_str, SWIDSTRLEN, "%s", "from_wifi");
	else if(hdr->o_lspid==0x7)
		snprintf(swid_str, SWIDSTRLEN, "%s", "from_pon");

	printk(KERN_INFO "<MDATA>\n");
	printk(KERN_INFO "	mdata_h(32): 0x%08X, mdata_l(32): 0x%08X\n", hdr->mdata_h, hdr->mdata_l);
	printk(KERN_INFO "	  reason_code(4): 0x%X (%s), sw_id(%s)(8): 0x%02X\n", (hdr->mdata_l >> 8) & 0xf, reason_code_str[(hdr->mdata_l >> 8) & 0xf],  swid_str, hdr->mdata_l & 0xff);
	if(where < 8 ) // before main hash fib resolution
	{
		printk(KERN_INFO "	  [Before MainHash]\n");
		printk(KERN_INFO "	  pkt_type(4): 0x%X", (hdr->mdata_h >> 16) & 0xf);
		switch((hdr->mdata_h >> 16) & 0xf) {
			case 1: printk("[AH]"); break;
			case 2: printk("[ESP]"); break;
			case 3: printk("[L2TP_over_IP(ctrl)]"); break;
			case 4: printk("[L2TP_over_IP(data)]"); break;
			case 5: printk("[[L2TP_over_UDP(ctrl)]]"); break;
			case 6: printk("[[L2TP_over_UDP(data)]]"); break;
			case 7: printk("[VxLAN]"); break;
			case 8: printk("[PPTP GRE]"); break;
			case 9: printk("[IPv4 in IPv6]"); break;
			case 10: printk("[IPv6 in IPv4]"); break;
			case 11: printk("[IPv4 only]"); break;
			case 12: printk("[IPv6 only]"); break;
			default: printk("[rsvd]"); break;
		}
		printk(", dual_hdr_info(32): 0x%08X", ((hdr->mdata_h & 0xffff) << 16) | ((hdr->mdata_h >> 16) & 0xffff));
		switch((hdr->mdata_h >> 16) & 0xf) {
			case 1: printk("[Security Parameter Index(32)]\n"); break;
			case 2: printk("[Security Parameter Index(32)]\n"); break;
			case 3: printk("[Session ID(32)]\n"); break;
			case 4: printk("[Session ID(32)]\n"); break;
			case 5: printk("[Session ID(16), Tunnel ID(16)]\n"); break;
			case 6: printk("[Session ID(16), Tunnel ID(16)]\n"); break;
			case 7: printk("[rsvd(8), VNI(24)]\n"); break;
			case 8: printk("[rsvd(16), call ID(16)]\n"); break;
			default: printk("[rsvd(32)]\n"); break;
		}
	}else {
		printk(KERN_INFO "	  [After MainHash]\n");
		printk(KERN_INFO "	  CRC32(32): 0x%08X, CRC16(16): 0x%04X\n", hdr->mdata_h, (hdr->mdata_l >> 16) & 0xffff);
	}

	// --------------------------- //

	printk(KERN_INFO "<Special Packet>\n");
	printk(KERN_INFO "	spcl_pkt_enc(6): 0x%02X, spcl_pkt_hdr_mtch(8): 0x%02X\n", hdr->spcl_pkt_enc, hdr->spcl_pkt_hdr_mtch);

	// --------------------------- //

	printk(KERN_INFO "<L2>\n");
	printk(KERN_INFO "	l2_pkt_type: %u ", hdr->l2_pkt_type);
	switch (hdr->l2_pkt_type) {
		case 0: printk("[L2 Unicast]\n"); break;
		case 1: printk("[L2 Multicast]\n"); break;
		case 2: printk("[L2 Broadcast]\n"); break;
		default: printk("[Unknown Unicast/Multicast]\n"); break;
	}

	printk(KERN_INFO "	mac_da_ip_mc: %u, mac_da_rng: %u, mac_da_rsvd: %u\n",
		hdr->mac_da_ip_mc, hdr->mac_da_rng, hdr->mac_da_rsvd);
	printk(KERN_INFO "	mac_da: %02X-%02X-%02X-%02X-%02X-%02X, mac_da_an_sel(4): 0x%X\n",
		hdr->mac_da_5, hdr->mac_da_4, hdr->mac_da_3, hdr->mac_da_2, hdr->mac_da_1, hdr->mac_da_0, hdr->mac_da_an_sel);
	printk(KERN_INFO "	mac_sa: %02X-%02X-%02X-%02X-%02X-%02X, ethertype(16): 0x%04X, ethertype_enc(6): 0x%02X\n",
		hdr->mac_sa_5, hdr->mac_sa_4, hdr->mac_sa_3, hdr->mac_sa_2, hdr->mac_sa_1, hdr->mac_sa_0,
		hdr->ethertype, hdr->ethertype_enc);

	printk(KERN_INFO "	llc_snap(2): %u, len_encoded: %u, pktlen_rng_match_vec(4): 0x%X, llc_type_enc(2): %u, pad_len(6): 0x%02X\n",
		hdr->llc_snap, hdr->len_encoded, hdr->pktlen_rng_match_vec, hdr->llc_type_enc, hdr->pad_len);

	// --------------------------- //

	printk(KERN_INFO "<VLAN>\n");
	printk(KERN_INFO "	vlan_cnt: %u\n", hdr->vlan_cnt);
	printk(KERN_INFO "	top_tpid_enc(3): %u, top_vid(12): 0x%03X, top_dei: %u\n", hdr->top_tpid_enc, hdr->top_vid, hdr->top_dei);
	printk(KERN_INFO "	inner_tpid_enc(3): %u, inner_vid(12): 0x%03X, inner_dei: %u\n", hdr->inner_tpid_enc, hdr->inner_vid, hdr->inner_dei);

	// --------------------------- //

	printk(KERN_INFO "<802.1p>\n");
	printk(KERN_INFO "	top_802_1p(3): %u, inner_802_1p(3): %u\n", hdr->top_802_1p, hdr->inner_802_1p);

	// --------------------------- //

	printk(KERN_INFO "<PPP / PPPoE>\n");
	printk(KERN_INFO "	pppoe_type: %u [%s], pppoe_code_enc(4): 0x%X, pppoe_session_id(16): 0x%04X, ppp_protocol_enc(4): 0x%X\n",
		hdr->pppoe_type,
		(hdr->pppoe_type == 0) ? "INVALID" : ((hdr->pppoe_type == 1) ? "PPPoE Discovery" : "PPPoE Session"),
		hdr->pppoe_code_enc, hdr->pppoe_session_id, hdr->ppp_protocol_enc);

	// --------------------------- //

	printk(KERN_INFO "<L3>\n");
	printk(KERN_INFO "	ip_vld: %u, ip_ver: %u [%s], ip_mtu_enc(4): %u, ip_mtu_en: %u\n",
		hdr->ip_vld, hdr->ip_ver,
		(hdr->ip_ver == 0) ? "IPv4" : "IPv6",
		hdr->ip_mtu_enc, hdr->ip_mtu_en);

	printk(KERN_INFO "	ip_protocol(8): 0x%02X, ip_ihl(4): 0x%X\n", hdr->ip_protocol, hdr->ip_ihl);
	printk(KERN_INFO "	ip_l4_type(3): %u ", hdr->ip_l4_type);
	switch (hdr->ip_l4_type) {
		case 1: printk("[TCP]\n"); break;
		case 2: printk("[UDP]\n"); break;
		case 3: printk("[UDP-Lite]\n"); break;
		case 4: printk("[RDPv1]\n"); break;
		case 5: printk("[RDPv2]\n"); break;
		default: printk("[L4 INVALID]\n"); break;
	}

	printk(KERN_INFO "	ip_sa: %08X-%08X-%08X-%08X\n",
		hdr->ip_sa_3, hdr->ip_sa_2, hdr->ip_sa_1, hdr->ip_sa_0);
	printk(KERN_INFO "	ip_da: %08X-%08X-%08X-%08X, ip_da_mc: %u, ip_da_sa_equal: %u\n",
		hdr->ip_da_3, hdr->ip_da_2, hdr->ip_da_1, hdr->ip_da_0, hdr->ip_da_mc, hdr->ip_da_sa_equal);
	printk(KERN_INFO "	ipv6_flow_lbl(20): 0x%05X, ip_ttl(8): 0x%02X, ip_options: %u, ip_fragment: %u\n",
		hdr->ipv6_flow_lbl, hdr->ip_ttl, hdr->ip_options, hdr->ip_fragment);
	printk(KERN_INFO "	ipv6_ndp: %u, ipv6_hbh: %u, ipv6_rh: %u, ipv6_doh: %u\n",
		hdr->ipv6_ndp, hdr->ipv6_hbh, hdr->ipv6_rh, hdr->ipv6_doh);

	printk(KERN_INFO "	icmp_vld(3): %u ", hdr->icmp_vld);
	switch (hdr->icmp_vld) {
		case 3: printk("[ICMPv6 NDP]"); break;
		case 4: printk("[ICMPv4]"); break;
		case 5: printk("[ICMPv6]"); break;
		case 6: printk("[IGMP]"); break;
		case 7: printk("[MLD]"); break;
		default: printk("[INVALID]"); break;
	}
	printk(", icmp_type(8): 0x%02X\n", hdr->icmp_type);

	printk(KERN_INFO "	gre_seq_vld: %u , gre_seq(32): 0x%08X\n", hdr->gre_seq_vld, hdr->gre_seq);
	if(where >= 8) // after main hash fib resolution
	{
		printk(KERN_INFO "	  [After MainHash]\n");
		printk(KERN_INFO "	  === dual upstream info ===\n");
		printk(KERN_INFO "	  {MAP-E/MAP-T} FMR_IDX(2): %u\n", hdr->gre_seq & 0x3);
		printk(KERN_INFO "	  {6RD}         6rd_dip_remap(1): %u\n", hdr->gre_seq & 0x1);
		printk(KERN_INFO "	  {VXLAN}       vxlan_sport_update_en(1): %u,  vxlan_sport(16): 0x%04X\n", (hdr->gre_seq >> 15) & 0x1, (hdr->gre_seq >> 16) & 0xFFFF);
		printk(KERN_INFO "	  === dual downstream info ===\n");
		printk(KERN_INFO "	  content_hdr_format(2): %d\n", (hdr->gre_seq >> 9)&0x3);
		printk(KERN_INFO "	  l2tp_type: %u %s\n", (hdr->gre_seq >> 13)&0x1, ((hdr->gre_seq >> 13)&0x1)?"(L2TP over UDP)":" ");
		printk(KERN_INFO "	  === other info ===\n");
		printk(KERN_INFO "	  pppoe_pad_ctrl: %u\n", (hdr->gre_seq >> 14)&0x1);
		printk(KERN_INFO "	  ======================\n");
	}
	else if(where >= 6)// after Stage-1
	{
		printk(KERN_INFO "	  [After Stage-1] dual downstream info\n");
		printk(KERN_INFO "	  dual_outer_DSCP/TOS/TC(8): 0x%02X, mainHash dscp/ecn_identify:%s, content_hdr_format(2): %d\n",
			hdr->gre_seq & 0xFF, (hdr->gre_seq >> 8)&0x1?"by dual_outer_DSCP/TOS/TC":"by header-I", (hdr->gre_seq >> 9)&0x3);
		printk(KERN_INFO "	  lookup_fmr_idx(2): %u %s\n", (hdr->gre_seq >> 11)&0x3, (((hdr->gre_seq >> 11)&0x3) == 0x3)?"(un-matched(DMR))":" ");
		printk(KERN_INFO "	  l2tp_type: %u\n", (hdr->gre_seq >> 13)&0x1);

	}
	printk(KERN_INFO "	l3_chksum(16): 0x%04X, l3_chksum_err: %u\n", hdr->l3_chksum, hdr->l3_chksum_err);
	printk(KERN_INFO "	l3_total_len(14): 0x%04X\n", hdr->l3_total_len);

	// --------------------------- //

	printk(KERN_INFO "<QoS DSCP>\n");
	printk(KERN_INFO "	ip_dscp(6): 0x%02X, ip_dscp_markdown_en: %u, ip_dscp_marked_down(6): 0x%02X, ip_ecn(2): %u, ip_ecn_en: %u\n",
		hdr->ip_dscp, hdr->ip_dscp_markdown_en, hdr->ip_dscp_marked_down, hdr->ip_ecn, hdr->ip_ecn_en);

	// --------------------------- //

	printk(KERN_INFO "<L4>\n");
	printk(KERN_INFO "	l4_sp(16): 0x%04X, l4_dp(16): 0x%04X, l4_port_rng_match_vec(32): 0x%08X\n",
		hdr->l4_sp, hdr->l4_dp, hdr->l4_port_rng_match_vec);
	printk(KERN_INFO "	tcp_rdp_ctrl(9): 0x%03X", hdr->tcp_rdp_ctrl);
	switch (hdr->ip_l4_type) {
		case 1: printk("[TCP] N: %u, C: %u, E: %u, U: %u, A: %u, P: %u, R: %u, S: %u, F: %u\n",
			(hdr->tcp_rdp_ctrl >> 8)&0x1, (hdr->tcp_rdp_ctrl >> 7)&0x1, (hdr->tcp_rdp_ctrl >> 6)&0x1, (hdr->tcp_rdp_ctrl >> 5)&0x1, (hdr->tcp_rdp_ctrl >> 4)&0x1,
			(hdr->tcp_rdp_ctrl >> 3)&0x1, (hdr->tcp_rdp_ctrl >> 2)&0x1, (hdr->tcp_rdp_ctrl >> 1)&0x1, hdr->tcp_rdp_ctrl&0x1);
		break;
		case 4:
		case 5: printk("[RDP S: %u, A: %u, E: %u, R: %u, N: %u, VER: %u]\n",
			(hdr->tcp_rdp_ctrl >> 7)&0x1, (hdr->tcp_rdp_ctrl >> 6)&0x1, (hdr->tcp_rdp_ctrl >> 5)&0x1, (hdr->tcp_rdp_ctrl >> 4)&0x1,
			(hdr->tcp_rdp_ctrl >> 3)&0x1, hdr->tcp_rdp_ctrl&0x3);
		break;
		default: printk("\n"); break;
	}
	printk(KERN_INFO "	l4_chksum_zero: %u, l4_chksum(32): 0x%08X\n", hdr->l4_chksum_zero, hdr->l4_chksum);
}

static void l3fe_debug_dump_pkt_count(L3FE_DBG_PKT_COUNT_t *data)
{
	printk(KERN_INFO "L3FE_IN   : %u\n", data->cnt_l3fe_in);
	printk(KERN_INFO "L3FE_OUT  : %u\n", data->cnt_l3fe_out);
	printk(KERN_INFO "T1_T2     : %u\n", data->cnt_t1_t2);
	printk(KERN_INFO "STG3_PE   : %u\n", data->cnt_stage3_pe);
}

static void l3fe_debug_dump_hdr_inner_ip(L3FE_HDR_INNER_IP_t *hdr)
{
	printk(KERN_INFO "<Inner L2>\n");
	printk(KERN_INFO "	l2_pkt_type: %u ", hdr->l2_pkt_type);
	switch (hdr->l2_pkt_type) {
		case 0: printk("[L2 Unicast]\n"); break;
		case 1: printk("[L2 Multicast]\n"); break;
		case 2: printk("[L2 Broadcast]\n"); break;
		default: printk("[Unknown Unicast/Multicast]\n"); break;
	}

	printk(KERN_INFO "	mac_da_ip_mc: %u, mac_da_rng: %u, mac_da_rsvd: %u\n",
		hdr->mac_da_ip_mc, hdr->mac_da_rng, hdr->mac_da_rsvd);
	printk(KERN_INFO "	mac_da: %02X-%02X-%02X-%02X-%02X-%02X, mac_da_an_sel(4): 0x%X\n",
		hdr->mac_da_5, hdr->mac_da_4, hdr->mac_da_3, hdr->mac_da_2, hdr->mac_da_1, hdr->mac_da_0, hdr->mac_da_an_sel);
	printk(KERN_INFO "	mac_sa: %02X-%02X-%02X-%02X-%02X-%02X, ethertype(16): 0x%04X, ethertype_enc(6): 0x%02X\n",
		hdr->mac_sa_5, hdr->mac_sa_4, hdr->mac_sa_3, hdr->mac_sa_2, hdr->mac_sa_1, hdr->mac_sa_0,
		hdr->ethertype, hdr->ethertype_enc);

	printk(KERN_INFO "	llc_snap(2): %u, len_encoded: %u, pktlen_rng_match_vec(4): 0x%X, llc_type_enc(2): %u, pad_len(6): 0x%02X\n",
		hdr->llc_snap, hdr->len_encoded, hdr->pktlen_rng_match_vec, hdr->llc_type_enc, hdr->pad_len);

	// --------------------------- //

	printk(KERN_INFO "<Inner VLAN>\n");
	printk(KERN_INFO "	vlan_cnt: %u\n", hdr->vlan_cnt);
	printk(KERN_INFO "	top_tpid_enc(3): %u, top_vid(12): 0x%03X, top_dei: %u\n", hdr->top_tpid_enc, hdr->top_vid, hdr->top_dei);
	printk(KERN_INFO "	inner_tpid_enc(3): %u, inner_vid(12): 0x%03X, inner_dei: %u\n", hdr->inner_tpid_enc, hdr->inner_vid, hdr->inner_dei);

	// --------------------------- //

	printk(KERN_INFO "<Inner 802.1p>\n");
	printk(KERN_INFO "	top_802_1p(3): %u, inner_802_1p(3): %u\n", hdr->top_802_1p, hdr->inner_802_1p);

	// --------------------------- //

	printk(KERN_INFO "<Inner PPP / PPPoE>\n");
	printk(KERN_INFO "	pppoe_type: %u [%s], pppoe_code_enc(4): 0x%X, pppoe_session_id(16): 0x%04X, ppp_protocol_enc(4): 0x%X\n",
		hdr->pppoe_type,
		(hdr->pppoe_type == 0) ? "INVALID" : ((hdr->pppoe_type == 1) ? "PPPoE Discovery" : "PPPoE Session"),
		hdr->pppoe_code_enc, hdr->pppoe_session_id, hdr->ppp_protocol_enc);

	// --------------------------- //

	printk(KERN_INFO "<Inner L3>\n");
	printk(KERN_INFO "	ip_vld: %u, ip_ver: %u [%s], ip_mtu_enc(4): %u, ip_mtu_en: %u\n",
		hdr->ip_vld, hdr->ip_ver,
		(hdr->ip_ver == 0) ? "IPv4" : "IPv6",
		hdr->ip_mtu_enc, hdr->ip_mtu_en);

	printk(KERN_INFO "	ip_protocol(8): 0x%02X, ip_ihl(4): 0x%X\n", hdr->ip_protocol, hdr->ip_ihl);
	printk(KERN_INFO "	ip_l4_type(3): %u ", hdr->ip_l4_type);
	switch (hdr->ip_l4_type) {
		case 1: printk("[TCP]\n"); break;
		case 2: printk("[UDP]\n"); break;
		case 3: printk("[UDP-Lite]\n"); break;
		case 4: printk("[RDPv1]\n"); break;
		case 5: printk("[RDPv2]\n"); break;
		default: printk("[L4 INVALID]\n"); break;
	}

	printk(KERN_INFO "	ip_sa: %08X-%08X-%08X-%08X\n",
		hdr->ip_sa_3, hdr->ip_sa_2, hdr->ip_sa_1, hdr->ip_sa_0);
	printk(KERN_INFO "	ip_da: %08X-%08X-%08X-%08X, ip_da_mc: %u, ip_da_sa_equal: %u\n",
		hdr->ip_da_3, hdr->ip_da_2, hdr->ip_da_1, hdr->ip_da_0, hdr->ip_da_mc, hdr->ip_da_sa_equal);
	printk(KERN_INFO "	ipv6_flow_lbl(20): 0x%05X, ip_ttl(8): 0x%02X, ip_options: %u, ip_fragment: %u\n",
		hdr->ipv6_flow_lbl, hdr->ip_ttl, hdr->ip_options, hdr->ip_fragment);
	printk(KERN_INFO "	ipv6_ndp: %u, ipv6_hbh: %u, ipv6_rh: %u, ipv6_doh: %u\n",
		hdr->ipv6_ndp, hdr->ipv6_hbh, hdr->ipv6_rh, hdr->ipv6_doh);

	printk(KERN_INFO "	icmp_vld(3): %u ", hdr->icmp_vld);
	switch (hdr->icmp_vld) {
		case 3: printk("[ICMPv6 NDP]"); break;
		case 4: printk("[ICMPv4]"); break;
		case 5: printk("[ICMPv6]"); break;
		case 6: printk("[IGMP]"); break;
		case 7: printk("[MLD]"); break;
		default: printk("[INVALID]"); break;
	}
	printk(", icmp_type(8): 0x%02X\n", hdr->icmp_type);

	printk(KERN_INFO "	gre_seq_vld: %u , gre_seq(32): 0x%08X\n", hdr->gre_seq_vld, hdr->gre_seq);
	printk(KERN_INFO "	l3_chksum(16): 0x%04X, l3_chksum_err: %u\n", hdr->l3_chksum, hdr->l3_chksum_err);
	printk(KERN_INFO "	l3_total_len(14): 0x%04X\n", hdr->l3_total_len);

	// --------------------------- //

	printk(KERN_INFO "<Inner QoS DSCP>\n");
	printk(KERN_INFO "	ip_dscp(6): 0x%02X, ip_dscp_markdown_en: %u, ip_dscp_marked_down(6): 0x%02X, ip_ecn(2): %u, ip_ecn_en: %u\n",
		hdr->ip_dscp, hdr->ip_dscp_markdown_en, hdr->ip_dscp_marked_down, hdr->ip_ecn, hdr->ip_ecn_en);

	// --------------------------- //

	printk(KERN_INFO "<Inner L4>\n");
	printk(KERN_INFO "	l4_sp(16): 0x%04X, l4_dp(16): 0x%04X, l4_port_rng_match_vec(32): 0x%08X\n",
		hdr->l4_sp, hdr->l4_dp, hdr->l4_port_rng_match_vec);
	printk(KERN_INFO "	tcp_rdp_ctrl(9): 0x%03X", hdr->tcp_rdp_ctrl);
	switch (hdr->ip_l4_type) {
		case 1: printk("[TCP] N: %u, C: %u, E: %u, U: %u, A: %u, P: %u, R: %u, S: %u, F: %u\n",
			(hdr->tcp_rdp_ctrl >> 8)&0x1, (hdr->tcp_rdp_ctrl >> 7)&0x1, (hdr->tcp_rdp_ctrl >> 6)&0x1, (hdr->tcp_rdp_ctrl >> 5)&0x1, (hdr->tcp_rdp_ctrl >> 4)&0x1,
			(hdr->tcp_rdp_ctrl >> 3)&0x1, (hdr->tcp_rdp_ctrl >> 2)&0x1, (hdr->tcp_rdp_ctrl >> 1)&0x1, hdr->tcp_rdp_ctrl&0x1);
		break;
		case 4:
		case 5: printk("[RDP S: %u, A: %u, E: %u, R: %u, N: %u, VER: %u]\n",
			(hdr->tcp_rdp_ctrl >> 7)&0x1, (hdr->tcp_rdp_ctrl >> 6)&0x1, (hdr->tcp_rdp_ctrl >> 5)&0x1, (hdr->tcp_rdp_ctrl >> 4)&0x1,
			(hdr->tcp_rdp_ctrl >> 3)&0x1, hdr->tcp_rdp_ctrl&0x3);
		break;
		default: printk("\n"); break;
	}
	printk(KERN_INFO "	l4_chksum_zero: %u, l4_chksum(32): 0x%08X\n", hdr->l4_chksum_zero, hdr->l4_chksum);
}

static void l3fe_debug_dump_stage3_info(L3FE_DBG_STG3_INFO_t *stag3_info)
{
	printk(KERN_INFO "stage3_pe_hdr_a_mark: %d\n", stag3_info->hdr_a_mark);
	printk(KERN_INFO "stage3_pe_hdr_a_drop_code: %d\n", stag3_info->hdr_a_drop_code);
}

int l3fe_debug_proc_open(struct inode *inode, struct file *file)
{
	return single_open(file, l3fe_debug_show_help, (void *) file);
}

ssize_t __l3fe_debug_proc_write(ca_device_id_t device_id, struct file *file, const char __user *buf, size_t count, loff_t *pos)
{
	char tmp[32];
	unsigned long where;
	ssize_t len;
	L3FE_HDR_A_t hdr_a;
	L3FE_HDR_I_t hdr_i;
	L3FE_HDR_INNER_IP_t hdr_inner_ip;
	L3FE_DBG_PKT_COUNT_t l3fe_pkt_cnt;
	cls_fib_dbg_t cls_fib_dbg;
	L3FE_DBG_STG3_INFO_t stag3_info;
	int ret = AAL_E_OK;

	len = min(count, (unsigned long)(sizeof(tmp) - 1));
	if (copy_from_user(tmp, buf, len))
		goto _l3fe_debug_invalid;

	tmp[len] = '\0';
#if LINUX_VERSION_CODE <= KERNEL_VERSION(3,14,35)
	if (strict_strtoul(tmp, 0, &where))
#else
	if (kstrtoul(tmp, 0, &where))
#endif
		goto _l3fe_debug_invalid;

	switch (where) {
	/* The following dumps from L3FE_GLB_CLS_STG_MONITOR_CTRL */
	case 0:
	case 1:
	case 2:
	case 5:
		if ((ret = aal_l3fe_glb_cls_stg_monitor_get(where, &hdr_i, sizeof(hdr_i))) != AAL_E_OK)
			goto _l3fe_debug_invalid;
		l3fe_debug_dump_hdr_i(&hdr_i, where);
		break;

	case 3:
		if ((ret = aal_l3fe_glb_cls_stg_monitor_get(3, &cls_fib_dbg.cls_fib_data, sizeof(cls_dbg_fib_data_t))) != AAL_E_OK)
			goto _l3fe_debug_invalid;
		else {
			where = 4;
			if ((ret = aal_l3fe_glb_cls_stg_monitor_get(4, &cls_fib_dbg.cls_fib_hit, sizeof(cls_dbg_fib_hit_t))) != AAL_E_OK)
				goto _l3fe_debug_invalid;
		}
		l3fe_debug_dump_cls_fib(&cls_fib_dbg);
		break;

	case 4:
		memset(&hdr_inner_ip, 0, sizeof(hdr_inner_ip));
		if ((ret = aal_l3fe_glb_cls_stg_monitor_get(5, &hdr_inner_ip, sizeof(hdr_inner_ip))) != AAL_E_OK)
			goto _l3fe_debug_invalid;
		l3fe_debug_dump_hdr_inner_ip(&hdr_inner_ip);
		break;

	/* The following dumps from L3FE_GLB_DBG_IDX */
	case 6:
	case 7:
	case 8:
	case 9:
	case 10:
	case 11:
	case 12:
	case 13:
	case 14:
		if ((ret = aal_l3fe_glb_dbg_get(where - 6, &hdr_i, sizeof(hdr_i))) != AAL_E_OK)
			goto _l3fe_debug_invalid;
		l3fe_debug_dump_hdr_i(&hdr_i, where);
		break;

	case 15: /* dump from L3FE_PP_HEADER_A_* */
		if ((ret = aal_l3fe_pp_header_a_get(&hdr_a)) != AAL_E_OK)
			goto _l3fe_debug_invalid;
		l3fe_debug_dump_hdr_a(&hdr_a);
		break;

	case 16:
		if ((ret = aal_l3fe_glb_dbg_get(14, &hdr_a, sizeof(hdr_a))) != AAL_E_OK)
			goto _l3fe_debug_invalid;
		l3fe_debug_dump_hdr_a(&hdr_a);
		break;

	case 17:
		if ((ret = aal_l3fe_glb_dbg_get(15, &l3fe_pkt_cnt, sizeof(l3fe_pkt_cnt))) != AAL_E_OK)
			goto _l3fe_debug_invalid;
		l3fe_debug_dump_pkt_count(&l3fe_pkt_cnt);
		break;

	case 20:
		// turn on l3fe debug latch
		if ((ret = aal_l3fe_glb_dbg_latch_trigger_set(CA_TRUE)) != AAL_E_OK)
			goto _l3fe_debug_invalid;
		break;
	case 21:
		// turn oFF l3fe debug latch
		if ((ret = aal_l3fe_glb_dbg_latch_trigger_set(CA_FALSE)) != AAL_E_OK)
			goto _l3fe_debug_invalid;
		break;
	case 22:
		// dump 3'h0: hdr-i at the PP to STG0 interface
		if ((ret = aal_l3fe_glb_dbg_latch_monitor_get(LATCH_MONITOR_HDR_I_PP_STG0, &hdr_i, sizeof(hdr_i))) != AAL_E_OK)
			goto _l3fe_debug_invalid;
		l3fe_debug_dump_hdr_i(&hdr_i, where);
		break;
	case 23:
		// dump 3'h1: inner IP header at the PP to STG0 interface
		if ((ret = aal_l3fe_glb_dbg_latch_monitor_get(LATCH_MONITOR_INNER_IP_PP_STG0, &hdr_inner_ip, sizeof(hdr_inner_ip))) != AAL_E_OK)
			goto _l3fe_debug_invalid;
		l3fe_debug_dump_hdr_inner_ip(&hdr_inner_ip);
		break;
	case 24:
		// dump 3'h2: hdr-i before PE(Packet Edit)
		if ((ret = aal_l3fe_glb_dbg_latch_monitor_get(LATCH_MONITOR_HDR_I_BEFORE_PE, &hdr_i, sizeof(hdr_i))) != AAL_E_OK)
			goto _l3fe_debug_invalid;
		l3fe_debug_dump_hdr_i(&hdr_i, where);
		break;	
	case 25:
		// dump 3'h3: additional debug information before PE(Packet Edit)--{stage3_pe_hdr_a_mark, stage3_pe_hdr_a_drop_code[2:0]}
		if ((ret = aal_l3fe_glb_dbg_latch_monitor_get(LATCH_MONITOR_DROP_CODE_PE, &stag3_info, sizeof(stag3_info))) != AAL_E_OK)
			goto _l3fe_debug_invalid;
		l3fe_debug_dump_stage3_info(&stag3_info);
		break;

	default:
		goto _l3fe_debug_invalid;
	}

	return count;

_l3fe_debug_invalid:
	pr_err("ERROR! Invalid value '%s' for %s. (ret=%d)\n", tmp, file->f_path.dentry->d_iname, ret);
	/* if we return error code here, PROC fs may retry up to 3 times. */
	return count;
}

ssize_t l3fe_debug_proc_write(struct file *file, const char __user *buf, size_t count, loff_t *pos)
{
	return __l3fe_debug_proc_write(0, file, buf, count, pos);
}


#if LINUX_VERSION_CODE < KERNEL_VERSION(5,6,0)
static const struct file_operations fops_l3fe_debug __read_mostly = {
	.owner		= THIS_MODULE,
	.open		= l3fe_debug_proc_open,
	.read		= seq_read,
	.write		= l3fe_debug_proc_write,
};
#else
static const struct proc_ops fops_l3fe_debug __read_mostly = {
	.proc_open           = l3fe_debug_proc_open,
	.proc_read           = seq_read,
	.proc_write          = l3fe_debug_proc_write,
};
#endif

/***************************************************************************
 * l3qm_debug
 ***************************************************************************/

ca_status_t aal_l3qm_dump_empty_buffers(ca_device_id_t device_id);
ca_status_t aal_l3qm_dump_epps(ca_device_id_t device_id);
ca_status_t aal_l3qm_dump_rmu_fe_drop_counter(ca_device_id_t device_id);
ca_status_t aal_l3qm_dump_empty_buffers_phy_addr(ca_device_id_t device_id);
ca_status_t aal_l3qm_dump_cpu64_fifo_read_ptr(ca_device_id_t device_id);
ca_status_t aal_l3qm_dump_cpu64_fifo_write_ptr(ca_device_id_t device_id);
ca_uint32_t aal_l3qm_dump_cpu64_fifo_paddr_start(ca_device_id_t device_id);
ca_uint32_t aal_l3qm_dump_monitor_eq(ca_device_id_t device_id);
ca_status_t aal_l3qm_dump_axi_attribs(ca_device_id_t device_id);
ca_status_t aal_l3qm_check_bid_start(ca_device_id_t device_id);
ca_status_t aal_l3qm_check_epps(ca_device_id_t device_id);

ca_status_t aal_l3qm_cpu256_drop_counter_dump(ca_uint16_t counter_id);
void aal_l3qm_cpu256_drop_counter_map_dump(void);
ca_status_t aal_l3qm_cpu256_drop_counter_clear(ca_uint16_t counter_id);
void ca_l3te_dump_token_counter(ca_uint32_t shaper_id);
void aal_l3qm_cpu256_fifo_dump(void);
void aal_l3qm_cpu256a_fifo_drop_profile_dump(void);
ca_status_t ca_l3te_dump_shaper(int shaper_id);
ca_status_t ca_l3te_subtract_token(ca_uint32_t shaper_id, ca_boolean_t pir_flag, ca_uint32_t token_count);

#define L3QM_DEBUG_HELP_MSG \
	"Purpose: Debug packet in L3QM\n" \
	"\n" \
	"READ Usage: cat %s\n" \
	"WRITE Usage: echo VALUE > %s\n" \
	"  0: Dump Empty buffer queues settings for L3QM\n" \
	"  1: Dump EPP settings for L3QM\n" \
	"  2: Dump RMU FE drop counter for L3QM\n" \
	"  3: Dump Empty buffer queues physical addresses for L3QM\n" \
	"  4: Dump CPUEPP64 FIFO read pointer for L3QM\n" \
	"  5: Dump CPUEPP64 FIFO write pointer for L3QM\n" \
	"  6: Dump CPUEPP64 FIFO paddr start for L3QM\n" \
	"  7: Dump QM_QM_MONITOR_EQ for L3QM\n" \
	"  8: Dump QM_QM_AXI_ATTRIBUTE_DATA0/1 for L3QM\n" \
	"  9: Check the bid_start overlapped for L3QM\n" \
	"  10: Check the EPP magic number for L3QM\n" \
	"  11: (Venus only) Dump EPP256 drop-counter array for CPU256, syntax: echo 11 {drop_index} > l3qm_debug\n" \
	"  12: (Venus only) Dump EPP256 to 64 DROP-COUNTER Mapping Memory for CPU256\n" \
	"  13: (Venus only) Clear EPP256 drop-counter for CPU256, syntax: echo 13 {drop_index} >  l3qm_debug\n" \
	"  14: (Venus only) Dump TE TB2RATE shaper, syntax: echo 14 {shaper_id} >  l3qm_debug\n" \
	"  15: (Venus only) Dump TE TB2RATE counter, syntax: echo 15 {shaper_id} >  l3qm_debug\n" \
	"  16: (Venus only) Subtract TE TB2RATE counter, syntax: echo 16 {shaper_id} {token count}  >  l3qm_debug\n" \
	"  17: (Venus only) Dump CPU EPP256 FIFO profile selection Register\n" \
	"  18: (Venus only) Dump CPU EPP256 FIFO configuration Register\n" \
	"\n"

static int l3qm_debug_show_help(struct seq_file *m, void *v)
{
	struct file *file = m->private;

	seq_printf(m, L3QM_DEBUG_HELP_MSG, file->f_path.dentry->d_iname, file->f_path.dentry->d_iname);

	return 0;
}

int l3qm_debug_proc_open(struct inode *inode, struct file *file)
{
	return single_open(file, l3qm_debug_show_help, (void *) file);
}

ssize_t l3qm_debug_proc_write(struct file *file, const char __user *buf, size_t count, loff_t *pos)
{
	char tmp[32];
	char *token, *cp = tmp;
	ssize_t len;
	int ret = AAL_E_OK;
	unsigned long index, drop_index, shaper_id;
	unsigned long token_count;

	len = min(count, (unsigned long)(sizeof(tmp) - 1));
	if (copy_from_user(tmp, buf, len))
		goto _l3qm_debug_invalid;

	tmp[len] = '\0';

	/* parse 1st token */
	token = strsep(&cp, " \n");
	if (token != NULL) {
		if (kstrtoul(token, 0, &index))
		{
			printk(KERN_ERR "ERROR! Invalid 1st value '%s'.\n", token);
			goto _l3qm_debug_invalid;
		}
	} else {
		goto _l3qm_debug_invalid;
	}

	switch (index) {
		case 0:
			ret = aal_l3qm_dump_empty_buffers(0);
			break;
		case 1:
			ret = aal_l3qm_dump_epps(0);
			break;
		case 2:
			ret = aal_l3qm_dump_rmu_fe_drop_counter(0);
			break;
		case 3:
			ret = aal_l3qm_dump_empty_buffers_phy_addr(0);
			break;
		case 4:
			ret = aal_l3qm_dump_cpu64_fifo_read_ptr(0);
			break;
		case 5:
			ret = aal_l3qm_dump_cpu64_fifo_write_ptr(0);
			break;
		case 6:
			ret = aal_l3qm_dump_cpu64_fifo_paddr_start(0);
			break;
		case 7:
			ret = aal_l3qm_dump_monitor_eq(0);
			break;
		case 8:
			ret = aal_l3qm_dump_axi_attribs(0);
			break;
		case 9:
			ret = aal_l3qm_check_bid_start(0);
			break;
		case 10:
			ret = aal_l3qm_check_epps(0);
			break;
#if defined(CONFIG_NE_CPU256)
		case 11:
		case 13:
			/* parse 2nd token */
			token = strsep(&cp, " \n");
			if (token != NULL) {
				if (kstrtoul(token, 0, &drop_index))
				{
					printk(KERN_ERR "ERROR! Invalid 2nd value '%s'.\n", token);
					goto _l3qm_debug_invalid;
				}
			} else {
				goto _l3qm_debug_invalid;
			}

			if (index == 11) {
				aal_l3qm_cpu256_drop_counter_dump((ca_uint16_t)drop_index);
			}
			else {
				aal_l3qm_cpu256_drop_counter_clear((ca_uint16_t)drop_index);
			}
			break;
		case 12:
			aal_l3qm_cpu256_drop_counter_map_dump();
			break;
		case 14:
		case 15:
		case 16:
			/* parse 2nd token */
			token = strsep(&cp, " \n");
			if (token != NULL) {
				if (kstrtoul(token, 0, &shaper_id))
				{
					printk(KERN_ERR "ERROR! Invalid 2nd value '%s'.\n", token);
					goto _l3qm_debug_invalid;
				}
			} else {
				goto _l3qm_debug_invalid;
			}
			if (index == 14) {
				ca_l3te_dump_shaper(shaper_id);
			}
			else if (index == 15) {
				ca_l3te_dump_token_counter(shaper_id);
			}
			else {
				printk("%s: shaper_id=%lu\n", __func__, shaper_id);
				/* parse 3rd token */
				token = strsep(&cp, " \n");
				if (token != NULL) {
					if (kstrtoul(token, 0, &token_count))
					{
						printk(KERN_ERR "ERROR! Invalid 3rd value '%s'.\n", token);
						goto _l3qm_debug_invalid;
					}
				} else {
					goto _l3qm_debug_invalid;
				}
				printk("%s: token_count=%lu\n", __func__, token_count);
				ca_l3te_subtract_token((ca_uint32_t)shaper_id, 0, (ca_uint32_t)token_count);
			}
			break;
		case 17:
			aal_l3qm_cpu256_fifo_dump();
			break;
		case 18:
			aal_l3qm_cpu256a_fifo_drop_profile_dump();
			break;
#endif
		default:
			goto _l3qm_debug_invalid;
	}
	if (ret == AAL_E_OK)
		return count;

_l3qm_debug_invalid:
	pr_err("\nERROR! Invalid value '%s' for %s. (ret=%d)\n", tmp, file->f_path.dentry->d_iname, ret);
	/* if we return error code here, PROC fs may retry up to 3 times. */
	return count;
}

#if LINUX_VERSION_CODE < KERNEL_VERSION(5,6,0)
static const struct file_operations fops_l3qm_debug __read_mostly = {
	.owner		= THIS_MODULE,
	.open		= l3qm_debug_proc_open,
	.read		= seq_read,
	.write		= l3qm_debug_proc_write,
};
#else
static const struct proc_ops fops_l3qm_debug __read_mostly = {
	.proc_open           = l3qm_debug_proc_open,
	.proc_read           = seq_read,
	.proc_write          = l3qm_debug_proc_write,
};
#endif

/***************************************************************************
 * l3te_debug
 ***************************************************************************/



#define L3TE_DEBUG_HELP_MSG \
	"Purpose: Debug packet in L3TE\n" \
	"\n" \
	"READ Usage: cat %s\n" \
	"WRITE Usage: echo VALUE VALUE2 > %s\n" \
	"  0: Dump AQM timer settings\n" \
	"  1: Dump AQM settings\n" \
	"  2: Dump AQM middle settings\n" \
	"  3: Dump AQM big settings\n" \
	"  4: Dump PIE Glb Enable settings\n" \
	"  5: Dump PIE Glb Match settings\n" \
	"  6: Dump PIE Voq mapping settings\n" \
	"  7: Dump PIE Curr Accu Byte Count\n" \
	"  8: Dump PIE Curr Queue Delay\n" \
	"  9: Dump PIE Flow Type Small settings\n" \
	" 10: Dump PIE Flow Type Middle settings\n" \
	" 11: Dump PIE Flow Type Big settings\n" \
	" 12: Dump WRED AFGS\n" \
	" 13: Dump WRED Profile settings, VALUE2=id\n" \
	" 14: Dump WRED ProfileSel settings, VALUE2=addr\n" \
	"\n"

static int l3te_debug_show_help(struct seq_file *m, void *v)
{
	struct file *file = m->private;

	seq_printf(m, L3TE_DEBUG_HELP_MSG, file->f_path.dentry->d_iname, file->f_path.dentry->d_iname);

	return 0;
}

int l3te_debug_proc_open(struct inode *inode, struct file *file)
{
	return single_open(file, l3te_debug_show_help, (void *) file);
}

ssize_t l3te_debug_proc_write(struct file *file, const char __user *buf, size_t count, loff_t *pos)
{
	char tmp[32];
	char *token, *cp = tmp;
	ssize_t len;
	int ret = AAL_E_OK;
	unsigned long index, index2, shaper_id;
	unsigned long token_count;

	len = min(count, (unsigned long)(sizeof(tmp) - 1));
	if (copy_from_user(tmp, buf, len))
		goto _l3te_debug_invalid;

	tmp[len] = '\0';

	/* parse 1st token */
	token = strsep(&cp, " ");
	if (token != NULL) {
		if (kstrtoul(token, 0, &index))
		{
			printk(KERN_ERR "ERROR! Invalid 1st value '%s'.\n", token);
			goto _l3te_debug_invalid;
		}
	} else {
		goto _l3te_debug_invalid;
	}

	switch (index) {
		case 0:
		{
			int aal_ret = AAL_E_OK;
			l3fe_hash_aqm_timer_cfg_t aqm_timer_cfg;
			l3fe_hash_aqm_middle_cfg_t aqm_mid_cfg;
			l3fe_hash_aqm_big_cfg_t aqm_big_cfg;

			ca_aal_debug = AAL_DBG_TABLE_RAW;
			
			printk("|=========== AQM timer(L3FE_FE_L3E_HS_AQM_INTER) =====================================================================|\n");
			aal_ret = aal_l3fe_hash_aqm_timer_cfg_get(&aqm_timer_cfg);
			if(aal_ret)
				printk("Fail to get aqm timer cfg, ret = %d", aal_ret);
			else
			{
				printk("timer_interval=%d(0x%x) \n", aqm_timer_cfg.timer_interval, aqm_timer_cfg.timer_interval);
				printk("pktSize_window_shift=%d \n", aqm_timer_cfg.pktSize_window_shift);
				printk("byteCnt_weight_shift=%d \n", aqm_timer_cfg.byteCnt_weight_shift);
			}
			
			ca_aal_debug = 0;
			break;
		}
		case 1:
		{
			int aal_ret = AAL_E_OK;
			l3fe_hash_aqm_cfg_t aqm_cfg;
			
			ca_aal_debug = AAL_DBG_TABLE_RAW;
			
			printk("|=========== AQM(L3FE_FE_L3E_HS_AQM_SET) =====================================================================|\n");
			aal_ret = aal_l3fe_hash_aqm_cfg_get(&aqm_cfg);
			if(aal_ret)
				printk("Fail to get aqm cfg, ret = %d", aal_ret);
			else
			{
				printk("aqm_enable=%d \n", aqm_cfg.aqm_enable);
				printk("mib_mode=%d \n", aqm_cfg.mib_mode);
				printk("action_type=%d \n", aqm_cfg.action_type);
				printk("cos_enable_mask=0x%x \n", aqm_cfg.cos_enable_mask);
				printk("small_cos=%d \n", aqm_cfg.small_cos);
				printk("middle_cos=%d \n", aqm_cfg.middle_cos);
				printk("big_cos=%d \n", aqm_cfg.big_cos);
				printk("middle_protocol_mask=0x%x \n", aqm_cfg.middle_protocol_mask);
				printk("big_protocol_mask=0x%x \n", aqm_cfg.big_protocol_mask);
			}

			ca_aal_debug = 0;
			break;
		}
		case 2:
		{
			int aal_ret = AAL_E_OK;
			l3fe_hash_aqm_middle_cfg_t aqm_mid_cfg;
			l3fe_hash_aqm_big_cfg_t aqm_big_cfg;

			ca_aal_debug = AAL_DBG_TABLE_RAW;
			
			printk("|=========== AQM middle(L3FE_FE_L3E_HS_AQM_MID) =====================================================================|\n");
			aal_ret = aal_l3fe_hash_aqm_middle_cfg_get(&aqm_mid_cfg);
			if(aal_ret)
				printk("Fail to get aqm middle cfg, ret = %d", aal_ret);
			else
			{
				printk("byteCnt_threshold_on=%d \n", aqm_mid_cfg.byteCnt_threshold_on);
				printk("byteCnt_threshold_off=%d \n", aqm_mid_cfg.byteCnt_threshold_off);
				printk("pktSize_threshold_on=%d \n", aqm_mid_cfg.pktSize_threshold_on);
			}

			ca_aal_debug = 0;
			break;
		}
		case 3:
		{
			int aal_ret = AAL_E_OK;
			l3fe_hash_aqm_big_cfg_t aqm_big_cfg;

			ca_aal_debug = AAL_DBG_TABLE_RAW;
			
			printk("|=========== AQM big(L3FE_FE_L3E_HS_AQM_BIG) =====================================================================|\n");
			aal_ret = aal_l3fe_hash_aqm_big_cfg_get(&aqm_big_cfg);
			if(aal_ret)
				printk("Fail to get aqm big cfg, ret = %d", aal_ret);
			else
			{
				printk("byteCnt_threshold_on=%d \n", aqm_big_cfg.byteCnt_threshold_on);
				printk("byteCnt_threshold_off=%d \n", aqm_big_cfg.byteCnt_threshold_off);
				printk("pktSize_threshold_on=%d \n", aqm_big_cfg.pktSize_threshold_on);
			}

			ca_aal_debug = 0;
			break;
		}
		case 4:
		{
			int i;
			unsigned int value;
			ca_status_t ret;

			printk("|=========== PIE(L3TE_GLB_ENABLE) =====================================================================|\n");
			for(i=0;i<4;i++){
				ret=aal_l3_te_glb_pie_wred_port_enable_get(0, i, &value);
				if(ret!=CA_E_OK)
					printk("%s %d ret=%d!!",__FUNCTION__,__LINE__,ret);
				else if(value>0){
					printk("enable[%3d ~ %3d]    = 0x%x \n", (32*(i+1))-1, 32*i, value);
				}
			}

			break;
		}
		case 5:
		{
			int i;
			ca_status_t ret;
			aal_l3_te_glb_match_t pie_ldpid_cos_match;

			printk("|=========== PIE(L3TE_GLB_MATCH) =====================================================================|\n");
			for(i=0;i<TE_TE_GLB_MATCH0_COUNT;i++){
				ret=aal_l3_te_glb_match_get(0, i, &pie_ldpid_cos_match);
				if(ret!=CA_E_OK)
					printk("%s %d ret=%d!!",__FUNCTION__,__LINE__,ret);
				else if(pie_ldpid_cos_match.ena){
					printk("profile[%d]enable    = %d \n", i, pie_ldpid_cos_match.ena);
					printk("profile[%d]ldpid     = 0x%x \n", i, pie_ldpid_cos_match.ldpid);
					printk("profile[%d]ldpid_msk = 0x%x \n", i, pie_ldpid_cos_match.ldpid_msk);
					printk("profile[%d]cos       = 0x%x \n", i, pie_ldpid_cos_match.cos);
					printk("profile[%d]cos_msk   = 0x%x \n", i, pie_ldpid_cos_match.cos_msk);
				}
			}
			break;
		}
		case 6:
		{
			int i,j;
			ca_status_t ret;
			aal_l3_te_pie_lpid_qos_voq_t pie_ldpid_cos_voq;

			printk("|=========== PIE(L3TE_PIE_LPID_COS_VOQ) =====================================================================|\n");
			for(i=0;i<0x20;i++){	//lpid
				for(j=0;j<8;j++){	//cos
					ret=aal_l3_te_pie_lpid_qos_voq_get(0, i, j, &pie_ldpid_cos_voq);
					if(ret!=CA_E_OK)
						printk("%s %d ret=%d!!",__FUNCTION__,__LINE__,ret);
					else if(pie_ldpid_cos_voq.ena)
						printk("\tlpid[%d]cos[%d] => pie_voq[%d]\n",i,j,pie_ldpid_cos_voq.voq);
				}
			}
			break;
		}
		case 7:
		{
			int i;
			ca_status_t ret;
			TE_PIE_dbg_sel_t dbg_sel;
			TE_PIE_dbg_accu_byte_t curr_ac;

			printk("|=========== PIE(CURR_ACCU_BYTE_COUNT) =====================================================================|\n");
			dbg_sel.wrd=0x0;
			dbg_sel.bf.accu_byte_sel=0x10;
			CA_NE_REG_WRITE(dbg_sel.wrd, TE_PIE_dbg_sel);
			curr_ac.wrd = CA_NE_REG_READ(TE_PIE_dbg_accu_byte);
			printk("\tcurr_accu_byte_count: %d bytes\n",curr_ac.bf.cnt);
			for(i=0;i<16;i++){
				dbg_sel.wrd=0x0;
				dbg_sel.bf.accu_byte_sel=i;
				CA_NE_REG_WRITE(dbg_sel.wrd, TE_PIE_dbg_sel);
				curr_ac.wrd = CA_NE_REG_READ(TE_PIE_dbg_accu_byte);
				printk("\taccu_byte_count[%d]: %d bytes\n",i,curr_ac.bf.cnt);
			}
			break;
		}
		case 8:
		{
			int i;
			ca_status_t ret;
			TE_PIE_dbg_sel_t dbg_sel;
			TE_PIE_dbg_qdelay_t curr_qd;
			
			printk("|=========== PIE(CURR_QDELAY) =====================================================================|\n");
			dbg_sel.wrd=0x0;
			dbg_sel.bf.qdelay_sel=0x10;
			CA_NE_REG_WRITE(dbg_sel.wrd, TE_PIE_dbg_sel);
			curr_qd.wrd = CA_NE_REG_READ(TE_PIE_dbg_qdelay);
			printk("\tcurr_qdelay: %d \n",curr_qd.bf.delay);
			for(i=0;i<16;i++){
				dbg_sel.wrd=0x0;
				dbg_sel.bf.qdelay_sel=i;
				CA_NE_REG_WRITE(dbg_sel.wrd, TE_PIE_dbg_sel);
				curr_qd.wrd = CA_NE_REG_READ(TE_PIE_dbg_qdelay);
				printk("\tqdelay[%d]: %d \n",i,curr_qd.bf.delay);
			}
			break;
		}
		case 9:
		case 10:
		case 11:
		{
			int i,j;	
			int flowType=index-9;
			unsigned int value;
			ca_status_t ret;
			aal_l3_te_pie_dp_scaling_t pie_dp_scaling;
			aal_l3_te_pie_dp_cfg_t pie_dp_cfg;
			aal_l3_te_pie_dp_glb_cfg_t pie_dp_glb_cfg;
			aal_l3_te_pie_timer_cfg_t pie_timer_cfg;
			TE_PIE_dbg_sel_t dbg_sel;
			TE_PIE_dbg0_t qstate;

			printk("|=========== PIE(FlowType = %s) =====================================================================|\n",(flowType==0?"Small":(flowType==1?"Middle":"Big")));
			aal_l3_te_pie_dp_scaling_get(0, flowType, &pie_dp_scaling);
			printk("\tdp0(scaling value A): %d (right shift bits)\n",pie_dp_scaling.value_a);
			printk("\tdp0(scaling value B): 0x%x \n",pie_dp_scaling.value_b);
			printk("\t\t B[0-3]: %d (rsa)\n",pie_dp_scaling.value_b&0xf);
			printk("\t\t B[4-7]: %d (lsa)\n",(pie_dp_scaling.value_b&0xf0)>>4);
			printk("\t\t B[8-9]: %d (ea)\n",(pie_dp_scaling.value_b&0x300)>>8);
			aal_l3_te_pie_dp_ceiling_get(0, flowType, &value);
			printk("\tdp1(drop prob ceiling): %d(/1048572)\n",value);
			printk("\tdp config:\n",value);
			for(i=0;i<16;i++){
				aal_l3_te_pie_dp_cfg_get(0, flowType, i, &pie_dp_cfg);
				printk("\t\tq[%d]dp2(burst reset timeout): %d us\n",i,pie_dp_cfg.burst_reset_timeout);
				printk("\t\tq[%d]dp3(latency high thresh): %d\n",i,pie_dp_cfg.latency_threshold_hi);
				printk("\t\tq[%d]dp4(latency low thresh) : %d\n",i,pie_dp_cfg.latency_threshold_lo);
				printk("\t\tq[%d]dp5(latency target)     : %d\n",i,pie_dp_cfg.latency_target);
				printk("\t\tq[%d]dp6(max service rate)   : %d Bps\n",i,pie_dp_cfg.max_service_rate);
				printk("\t\tq[%d]dp8(peak rate)          : %d Bps\n",i,pie_dp_cfg.peak_rate);
			}
			aal_l3_te_pie_dp_glb_cfg_get(0, flowType, &pie_dp_glb_cfg);
			printk("\ten config:\n");
			printk("\t\tmax accu drop prob: %u(/1048572)\n",pie_dp_glb_cfg.high);
			printk("\t\tmin accu drop prob: %u(/1048572)\n",pie_dp_glb_cfg.low);
			printk("\t\trandom disabled: %s\n",pie_dp_glb_cfg.random_disable==1?"Disabled(by en3)":"Enabled(by LFSR)");
			printk("\t\tdrop prob scale: %s\n",pie_dp_glb_cfg.drop_prob_scale==1?"Scaled by cur_pkt_size/mean_pkt_size":"Disabled");
			if(pie_dp_glb_cfg.random_disable==1)
				printk("\t\t\tLFSR threshold: %u\n",pie_dp_glb_cfg.threshold);
			printk("\t\tmax burst allowance: %d us\n",pie_dp_glb_cfg.burst);
			aal_l3_te_pie_mean_pkt_get(0, flowType, &value);
			printk("\tmean: 2^%d bytes\n",value);
			aal_l3_te_pie_dp_qfull_get(0, flowType, &value);
			printk("\tpie(max thresh to drop): %d Bytes\n",value);
			aal_l3_te_pie_buff_threshold_get(0, flowType, &value);
			printk("\tbuf(threshold at 1/3 of queue depth): %d Bytes\n",value);
			aal_l3_te_pie_timer_get(0, flowType, &pie_timer_cfg);
			printk("\ttimer interval: %d*(%d+1)/333Mhz\n",pie_timer_cfg.interval,pie_timer_cfg.scalar);
			printk("\ttimer2(burst decrement): %d us\n",pie_timer_cfg.burst_dec);

			printk("\tpie-voq state:\n");
			dbg_sel.wrd=0x0;
			dbg_sel.bf.sel=flowType;
			CA_NE_REG_WRITE(dbg_sel.wrd, TE_PIE_dbg_sel);
			qstate.wrd = CA_NE_REG_READ(TE_PIE_dbg0);
			printk("\t\tqstate[ 0]: %s \n",qstate.bf.ivoq0==0?"INACTIVE":(qstate.bf.ivoq0==1?"QUIESCENT":"ACTIVE"));
			printk("\t\tqstate[ 1]: %s \n",qstate.bf.ivoq1==0?"INACTIVE":(qstate.bf.ivoq1==1?"QUIESCENT":"ACTIVE"));
			printk("\t\tqstate[ 2]: %s \n",qstate.bf.ivoq2==0?"INACTIVE":(qstate.bf.ivoq2==1?"QUIESCENT":"ACTIVE"));
			printk("\t\tqstate[ 3]: %s \n",qstate.bf.ivoq3==0?"INACTIVE":(qstate.bf.ivoq3==1?"QUIESCENT":"ACTIVE"));
			printk("\t\tqstate[ 4]: %s \n",qstate.bf.ivoq4==0?"INACTIVE":(qstate.bf.ivoq4==1?"QUIESCENT":"ACTIVE"));
			printk("\t\tqstate[ 5]: %s \n",qstate.bf.ivoq5==0?"INACTIVE":(qstate.bf.ivoq5==1?"QUIESCENT":"ACTIVE"));
			printk("\t\tqstate[ 6]: %s \n",qstate.bf.ivoq6==0?"INACTIVE":(qstate.bf.ivoq6==1?"QUIESCENT":"ACTIVE"));
			printk("\t\tqstate[ 7]: %s \n",qstate.bf.ivoq7==0?"INACTIVE":(qstate.bf.ivoq7==1?"QUIESCENT":"ACTIVE"));
			printk("\t\tqstate[ 8]: %s \n",qstate.bf.ivoq8==0?"INACTIVE":(qstate.bf.ivoq8==1?"QUIESCENT":"ACTIVE"));
			printk("\t\tqstate[ 9]: %s \n",qstate.bf.ivoq9==0?"INACTIVE":(qstate.bf.ivoq9==1?"QUIESCENT":"ACTIVE"));
			printk("\t\tqstate[10]: %s \n",qstate.bf.ivoq10==0?"INACTIVE":(qstate.bf.ivoq10==1?"QUIESCENT":"ACTIVE"));
			printk("\t\tqstate[11]: %s \n",qstate.bf.ivoq11==0?"INACTIVE":(qstate.bf.ivoq11==1?"QUIESCENT":"ACTIVE"));
			printk("\t\tqstate[12]: %s \n",qstate.bf.ivoq12==0?"INACTIVE":(qstate.bf.ivoq12==1?"QUIESCENT":"ACTIVE"));
			printk("\t\tqstate[13]: %s \n",qstate.bf.ivoq13==0?"INACTIVE":(qstate.bf.ivoq13==1?"QUIESCENT":"ACTIVE"));
			printk("\t\tqstate[14]: %s \n",qstate.bf.ivoq14==0?"INACTIVE":(qstate.bf.ivoq14==1?"QUIESCENT":"ACTIVE"));
			printk("\t\tqstate[15]: %s \n",qstate.bf.ivoq15==0?"INACTIVE":(qstate.bf.ivoq15==1?"QUIESCENT":"ACTIVE"));
			break;
		}
		case 12:
		{
			int i;
			unsigned int depth, depth_eq1;
			printk("|=========== WRED(AFGS dump) =====================================================================|\n");
			for(i=0;i<CA_AAL_L3_WRED_MAX_GLOBAL_POOL_NUMS;i++)
			{
				aal_l3_te_wred_global_free_mem_size_get(0, i, &depth, &depth_eq1);
				printk("\tPool[%d]:\n",i);
				printk("\t\tdepth=%d\n",depth);
				printk("\t\tdepth_eq1=%d\n",depth_eq1);
			}
			break;
		}
		case 13:
		case 14:
		{
			/* parse 2nd token */
			token = strsep(&cp, " \n");
			if (token != NULL) {
				if (kstrtoul(token, 0, &index2))
				{
					printk(KERN_ERR "ERROR! Invalid 2nd value '%s'.\n", token);
					goto _l3te_debug_invalid;
				}
			} else {
				goto _l3te_debug_invalid;
			}

			if(index==13)
			{
				int i;
				aal_l3_te_wred_profile_t profile;
				aal_l3_te_wred_profile_get(0, index2, &profile);
				printk("|=========== WRED(profile) =====================================================================|\n");
				printk("\tProfile[%d]\n",index2);
				for(i=0;i<CA_AAL_L3_WRED_MAX_DROP_PROBABILTY;i++)
					printk("\t\tunmark_dp[%02d]=%d\n",i,profile.unmark_dp[i]);
				for(i=0;i<CA_AAL_L3_WRED_MAX_DROP_PROBABILTY;i++)
					printk("\t\tmark_dp[%02d]=%d\n",i,profile.mark_dp[i]);
				printk("\t\tunmark_idx=%d\n",profile.unmark_idx);
				printk("\t\tmark_idx=%d\n",profile.mark_idx);
			}
			if(index==14)
			{
				int i;
				aal_l3_te_wred_profile_sel_t sel;
				aal_l3_te_wred_profile_sel_get(0, index2, &sel);
				printk("|=========== WRED(profile selection) =====================================================================|\n");
				printk("\tAddress index is %d {packet_is_us, LDPID[4:0]}\n",index2);
				for(i=0;i<8;i++)
					printk("\t\tcos[%d] use profile %d\n",i,sel.profile_id[i]);
			}
			break;
		}
		default:
			goto _l3te_debug_invalid;
	}
	if (ret == AAL_E_OK)
		return count;

_l3te_debug_invalid:
	pr_err("\nERROR! Invalid value '%s' for %s. (ret=%d)\n", tmp, file->f_path.dentry->d_iname, ret);
	/* if we return error code here, PROC fs may retry up to 3 times. */
	return count;
}

#if LINUX_VERSION_CODE < KERNEL_VERSION(5,6,0)
static const struct file_operations fops_l3te_debug __read_mostly = {
	.owner		= THIS_MODULE,
	.open		= l3te_debug_proc_open,
	.read		= seq_read,
	.write		= l3te_debug_proc_write,
};
#else
static const struct proc_ops fops_l3te_debug __read_mostly = {
	.proc_open		= l3te_debug_proc_open,
	.proc_read		= seq_read,
	.proc_write		= l3te_debug_proc_write,
};
#endif

/***************************************************************************
 * ni_debug
 ***************************************************************************/

void aal_ni_rx_l3fe_demux_dump_registers(void);
void aal_ni_dma_lso_dump_registers(void);

ca_status_t aal_ni_dma_lso_dump_aft_l2fib(int index);
ca_status_t aal_ni_set_dma_lso_aft_l2fib_top_vlan(int index, ca_vlan_id_t vlan_id, ca_uint8_t op);
ca_status_t aal_ni_set_dma_lso_aft_l2fib_inner_vlan(int index, ca_vlan_id_t vlan_id, ca_uint8_t op);
ca_status_t aal_ni_set_dma_lso_aft_l2fib_top_vlan_8021p_dei(int index, ca_uint8_t vlan_8021p_dei, ca_uint8_t op);
ca_status_t aal_ni_set_dma_lso_aft_l2fib_inner_vlan_8021p_dei(int index, ca_uint8_t vlan_8021p_dei, ca_uint8_t op);
ca_status_t aal_ni_set_dma_lso_aft_l2fib_top_tpid(int index, ca_uint8_t tpid_enc, ca_uint8_t op);
ca_status_t aal_ni_set_dma_lso_aft_l2fib_inner_tpid(int index, ca_uint8_t tpid_enc, ca_uint8_t op);
ca_status_t aal_ni_set_dma_lso_aft_l2fib_pppoe(int index, ca_uint16_t session_id, ca_uint8_t op);
ca_status_t aal_ni_dma_lso_clean_aft_l2fib(int index);

#define NI_DEBUG_HELP_MSG \
	"Purpose: Debug packet in NI\n" \
	"\n" \
	"READ Usage: cat %s\n" \
	"WRITE Usage: echo VALUE > %s\n" \
	"  0: Dump NI RX L3FE DEMUX CFG settings\n" \
	"  1: Dump DMA LSO regsiters settings\n" \
	"  2: (Venus only)Dump DMA LSO AFT L2FIB table, echo 2 1 > ni_debug \n" \
	"  3: (Venus only)Set DMA LSO AFT L2FIB table top vlan, echo 3 1 100 1 > ni_debug \n" \
	"  4: (Venus only)Set DMA LSO AFT L2FIB table inner vlan, echo 4 1 100 1 > ni_debug \n" \
	"  5: (Venus only)Set DMA LSO AFT L2FIB table top dei/8021p, echo 5 1 0xf 1 > ni_debug \n" \
	"  6: (Venus only)Set DMA LSO AFT L2FIB table inner dei/8021p, echo 6 1 0xf 1 > ni_debug \n" \
	"  7: (Venus only)Set DMA LSO AFT L2FIB table top tpid, echo 7 1 1 1 > ni_debug \n" \
	"  8: (Venus only)Set DMA LSO AFT L2FIB table inner tpid, echo 8 1 1 1 > ni_debug \n" \
	"  9: (Venus only)Set DMA LSO AFT L2FIB table pppoe session id, echo 9 1 0x1234 1 > ni_debug \n" \
	" 10: (Venus only)Clean DMA LSO AFT L2FIB table, echo 10 1 > ni_debug \n" \
	" 11: (Taruas only)Dump PHY fail recovery counters, echo 11 > ni_debug \n" \
	" 12: (Taruas only)Dump RXAUI ICCs, echo 12 > ni_debug \n" \
	"\n"

static int ni_debug_show_help(struct seq_file *m, void *v)
{
	struct file *file = m->private;

	seq_printf(m, NI_DEBUG_HELP_MSG, file->f_path.dentry->d_iname, file->f_path.dentry->d_iname);

	return 0;
}

static int ni_debug_proc_open(struct inode *inode, struct file *file)
{
	return single_open(file, ni_debug_show_help, (void *) file);
}

static ca_status_t ni_debug_get_dma_aft_para(char *cp, unsigned long *index, unsigned long *vlan_id, unsigned long *op)
{
	char *token;

	token = strsep(&cp, " \n");
	if (token != NULL) {
		if (kstrtoul(token, 0, index))
		{
			printk(KERN_ERR "ERROR! Invalid 2nd value '%s'.\n", token);
			return CA_E_ERROR;
		}
	} else {
		return CA_E_ERROR;
	}
	/* parse 3rd token */
	token = strsep(&cp, " \n");
	if (token != NULL) {
		if (kstrtoul(token, 0, vlan_id))
		{
			printk(KERN_ERR "ERROR! Invalid 3rd value '%s'.\n", token);
			return CA_E_ERROR;
		}
	} else {
		return CA_E_ERROR;
	}
	/* parse 4th token */
	token = strsep(&cp, " \n");
	if (token != NULL) {
		if (kstrtoul(token, 0, op))
		{
			printk(KERN_ERR "ERROR! Invalid 3rd value '%s'.\n", token);
			return CA_E_ERROR;
		}
	} else {
		return CA_E_ERROR;
	}

	printk("%s: index=%lu, vlan_id=%lu, op=%lu\n", __func__, *index, *vlan_id, *op);
	return CA_E_OK;
}

static ssize_t ni_debug_proc_write(struct file *file, const char __user *buf, size_t count, loff_t *pos)
{
	char tmp[32];
	ssize_t len;
	int ret = AAL_E_OK;
	unsigned long where;
	unsigned long index;
	char *cp=tmp, *token;
	unsigned long vlan_id, op;

        len = min(count, (unsigned long)(sizeof(tmp) - 1));
        if (copy_from_user(tmp, buf, len))
                goto _ni_debug_invalid;

        tmp[len] = '\0';

        /* parse 1st token */
        token = strsep(&cp, " \n");
        if (token != NULL) {
                        if (kstrtoul(token, 0, &where))
                        {
                                printk(KERN_ERR "ERROR! Invalid 1st value '%s'.\n", token);
                                goto _ni_debug_invalid;
                        }
        } else {
                goto _ni_debug_invalid;
        }

	switch (where) {
		case 0:
			aal_ni_rx_l3fe_demux_dump_registers();
			ret = AAL_E_OK;
			break;
		case 1:
			aal_ni_dma_lso_dump_registers();
			ret = AAL_E_OK;
			break;
		case 2:
		case 10:
			/* parse 2nd token */
			token = strsep(&cp, " \n");
			printk("%s: token=0x%p\n", __func__, token);
			if (token != NULL) {
				if (kstrtoul(token, 0, &index))
				{
					printk(KERN_ERR "ERROR! Invalid 2nd value '%s'.\n", token);
					goto _ni_debug_invalid;
				}
			} else {
				goto _ni_debug_invalid;
			}
			if (where == 2) {
				aal_ni_dma_lso_dump_aft_l2fib(index);
			}
			else {
				aal_ni_dma_lso_clean_aft_l2fib(index);
			}
			break;

		case 3:
			if (ni_debug_get_dma_aft_para(cp, &index, &vlan_id, &op) != CA_E_OK)
				goto _ni_debug_invalid;
			aal_ni_set_dma_lso_aft_l2fib_top_vlan((int)index, (ca_vlan_id_t)vlan_id, (ca_uint8_t)op);
			break;
		case 4:
			if (ni_debug_get_dma_aft_para(cp, &index, &vlan_id, &op) != CA_E_OK)
				goto _ni_debug_invalid;
			aal_ni_set_dma_lso_aft_l2fib_inner_vlan((int)index, (ca_vlan_id_t)vlan_id, (ca_uint8_t)op);
			break;
		case 5:
			if (ni_debug_get_dma_aft_para(cp, &index, &vlan_id, &op) != CA_E_OK)
				goto _ni_debug_invalid;
			aal_ni_set_dma_lso_aft_l2fib_top_vlan_8021p_dei((int)index, (ca_uint8_t)vlan_id, (ca_uint8_t)op);
			break;
		case 6:
			if (ni_debug_get_dma_aft_para(cp, &index, &vlan_id, &op) != CA_E_OK)
				goto _ni_debug_invalid;
			aal_ni_set_dma_lso_aft_l2fib_inner_vlan_8021p_dei((int)index, (ca_uint8_t)vlan_id, (ca_uint8_t)op);
			break;

		case 7:
			if (ni_debug_get_dma_aft_para(cp, &index, &vlan_id, &op) != CA_E_OK)
				goto _ni_debug_invalid;
			aal_ni_set_dma_lso_aft_l2fib_top_tpid((int)index, (ca_uint8_t)vlan_id, (ca_uint8_t)op);
			break;
		case 8:
			if (ni_debug_get_dma_aft_para(cp, &index, &vlan_id, &op) != CA_E_OK)
				goto _ni_debug_invalid;
			aal_ni_set_dma_lso_aft_l2fib_inner_tpid((int)index, (ca_uint8_t)vlan_id, (ca_uint8_t)op);
			break;

		case 9:
			if (ni_debug_get_dma_aft_para(cp, &index, &vlan_id, &op) != CA_E_OK)
				goto _ni_debug_invalid;

			aal_ni_set_dma_lso_aft_l2fib_pppoe((int)index, (ca_uint16_t)vlan_id, (ca_uint8_t)op);
				break;
		case 11:
        {
            extern unsigned int gphy_recover_counter[];

            printk("GPHY-recovery count p0 %u p1 %u p2 %u p3 %u\n",
                gphy_recover_counter[0],gphy_recover_counter[1],
                gphy_recover_counter[2],gphy_recover_counter[3]);
		}
			break;
		case 12:
		{
			extern unsigned int p5_rxaui_iccs[];
			printk("ICCs:%u %u %u %u\n",
				p5_rxaui_iccs[0],p5_rxaui_iccs[1],p5_rxaui_iccs[2],p5_rxaui_iccs[3]);
		}
			break;
		default:
			goto _ni_debug_invalid;
	}
	if (ret == AAL_E_OK)
		return count;

_ni_debug_invalid:
	pr_err("\nERROR! Invalid value '%s' for %s. (ret=%d)\n", tmp, file->f_path.dentry->d_iname, ret);
	/* if we return error code here, PROC fs may retry up to 3 times. */
	return count;
}

#if LINUX_VERSION_CODE < KERNEL_VERSION(5,6,0)
static const struct file_operations fops_ni_debug __read_mostly = {
	.owner		= THIS_MODULE,
	.open		= ni_debug_proc_open,
	.read		= seq_read,
	.write		= ni_debug_proc_write,
};
#else
static const struct proc_ops fops_ni_debug __read_mostly = {
	.proc_open           = ni_debug_proc_open,
	.proc_read           = seq_read,
	.proc_write          = ni_debug_proc_write,
};
#endif

/***************************************************************************
 * aal_debug
 ***************************************************************************/

#define AAL_DEBUG_HELP_MSG \
	"Purpose: Enable NI driver AAL layer debug message\n" \
	"READ Usage: cat %s\n" \
	"WRITE Usage: echo [bitwise flag] > %s\n" \
	"  0x00000001: AAL layer NI debug message\n" \
	"  0x00000002: AAL layer L3QM debug message\n" \
	"  0x00000004: AAL layer L3FE debug message\n" \
	"  0x00000008: AAL layer L3CLS debug message\n" \
	"  0x00000010: AAL layer HashLite debug message\n" \
	"  0x00000020: AAL layer Hash debug message\n" \
	"  0x00000040: AAL layer Multicast debug message\n" \
	"  0x00000080: AAL layer DMA LSO debug message\n" \
	"  0x00000100: AAL layer XFI debug message\n" \
	"  0x00000200: AAL layer PSDS debug message\n" \
	"  0x00000400: AAL layer PHY debug message\n" \
	"  0x00000800: AAL layer MDIO debug message\n" \
	"  0x00001000: AAL layer SCFG debug message\n" \
	"  0x00002000: AAL layer NI L2 debug message\n" \
	"  0x00004000: More debug message when DMA LSO error interrupt is triggered\n" \
	"\n"

static int aal_debug_show_help(struct seq_file *m, void *v)
{
	struct file *file = m->private;

	seq_printf(m, AAL_DEBUG_HELP_MSG, file->f_path.dentry->d_iname, file->f_path.dentry->d_iname);
	seq_printf(m, "\n%s = 0x%08x\n", file->f_path.dentry->d_iname, ca_aal_debug);

	return 0;
}

int aal_debug_proc_open(struct inode *inode, struct file *file)
{
	return single_open(file, aal_debug_show_help, (void *) file);
}

void aal_debug_set(uint32_t aal_debug)
{
	ca_aal_debug =aal_debug;
	return;
}


ssize_t aal_debug_proc_write(struct file *file, const char __user *buf, size_t count, loff_t *pos)
{
	char tmp[32];
	unsigned long mask;
	ssize_t len;

	len = min(count, (unsigned long)(sizeof(tmp) - 1));
	if (copy_from_user(tmp, buf, len))
		goto _aal_debug_invalid;

	tmp[len] = '\0';
#if LINUX_VERSION_CODE <= KERNEL_VERSION(3,14,35)
	if (strict_strtoul(tmp, 0, &mask))
#else
	if (kstrtoul(tmp, 0, &mask))
#endif
		goto _aal_debug_invalid;

	ca_aal_debug = mask;
	pr_info("Set %s as 0x%08x\n", file->f_path.dentry->d_iname, ca_aal_debug);

	return count;

_aal_debug_invalid:
	pr_err("ERROR! Invalid value %s for %s.\n", tmp, file->f_path.dentry->d_iname);
	/* if we return error code here, PROC fs may retry up to 3 times. */
	return count;
}

#if LINUX_VERSION_CODE < KERNEL_VERSION(5,6,0)
static const struct file_operations fops_aal_debug __read_mostly = {
	.owner		= THIS_MODULE,
	.open		= aal_debug_proc_open,
	.read		= seq_read,
	.write		= aal_debug_proc_write,
};
#else
static const struct proc_ops fops_aal_debug __read_mostly = {
	.proc_open           = aal_debug_proc_open,
	.proc_read           = seq_read,
	.proc_write          = aal_debug_proc_write,
};
#endif

/***************************************************************************
 * aal_table
 ***************************************************************************/

#define AAL_TABLE_HELP_MSG \
	"Purpose: Dump AAL table\n" \
	"\n" \
	"Usage: Dump the TABLE which entry range is IDX to IDX+NUM-1:\n" \
	"  echo TABLE IDX [NUM] > %s\n" \
	"\n" \
	"Example: For table 3, dump index 5.\n" \
	"  echo 3 5 > %s\n" \
	"\n" \
	"Example: For table 3, dump 10 entries from index 5.\n" \
	"  echo 3 5 10 > %s\n" \
	"\n"

static int aal_table_show_help(struct seq_file *m, void *v)
{
	struct file *file = m->private;
	int i;
	int used_count = 0, max_count = 0;

	seq_printf(m, AAL_TABLE_HELP_MSG, file->f_path.dentry->d_iname, file->f_path.dentry->d_iname, file->f_path.dentry->d_iname);
	seq_printf(m, "Current available TABLE: (used_entry / max_entry)\n");
	for (i = 0; i < AAL_TABLE_MAX; i++) {
		used_count = aal_table_get_used_count(i);
		max_count = aal_table_get_max_count(i);

		seq_printf(m, " %2d: %s ", i, aal_table_name_get(i));
		if ((used_count < 0) || (max_count < 0))
			seq_printf(m, "\n");
		else
			seq_printf(m, "(%d / %d)\n", used_count, max_count);

	}
	seq_printf(m, "\n");

	return 0;
}

int aal_table_proc_open(struct inode *inode, struct file *file)
{
	return single_open(file, aal_table_show_help, (void *) file);
}

ssize_t aal_table_proc_write(struct file *file, const char __user *buf, size_t count, loff_t *pos)
{
	char tmp[32];
	ssize_t len;
	char *token, *cp = tmp;
	unsigned long table_id = 0;
	unsigned long start = 0, num = 1;
	int ret;
	int used_count = 0, max_count = 0;

	len = min(count, (unsigned long)(sizeof(tmp) - 1));
	if (copy_from_user(tmp, buf, len))
		goto _aal_table_invalid;
	tmp[len] = '\0';

	/* parse 1st token */
	token = strsep(&cp, " \n");
	if (token != NULL) {
#if LINUX_VERSION_CODE <= KERNEL_VERSION(3,14,35)
		if (strict_strtoul(token, 0, &table_id))
#else
		if (kstrtoul(token, 0, &table_id))
#endif
		{
			printk(KERN_ERR "ERROR! Invalid 1st value '%s'.\n", token);
			goto _aal_table_invalid;
		}
	} else {
		goto _aal_table_invalid;
	}

	/* parse 2nd token */
	token = strsep(&cp, " \n");
	if (token != NULL) {
#if LINUX_VERSION_CODE <= KERNEL_VERSION(3,14,35)
		if (strict_strtoul(token, 0, &start))
#else
		if (kstrtoul(token, 0, &start))
#endif
		{
			printk(KERN_ERR "ERROR! Invalid 2nd value '%s'.\n", token);
			goto _aal_table_invalid;
		}
	} else {
		goto _aal_table_invalid;
	}

	/* parse 3rd token */
	token = strsep(&cp, " \n");
	if ((token != NULL) && (token[0] != '\0')) {
#if LINUX_VERSION_CODE <= KERNEL_VERSION(3,14,35)
		if (strict_strtoul(token, 0, &num))
#else
		if (kstrtoul(token, 0, &num))
#endif
		{
			printk(KERN_ERR "ERROR! Invalid 3rd value '%s'.\n", token);
			goto _aal_table_invalid;
		}
	}

	/* do action */
	used_count = aal_table_get_used_count(table_id);
	max_count = aal_table_get_max_count(table_id);
	printk(KERN_INFO "used_entry / max_entry = ");

	if (used_count < 0) printk("UNKNOWN");
	else printk("%d", used_count);

	if (max_count < 0) printk(" / UNKNOWN\n");
	else printk(" / %d\n", max_count);

	printk(KERN_INFO "Dump table ID '%lu' entry from %lu to %lu\n", table_id, start, start + num - 1);

	ret = aal_entry_print(table_id, start, num);
	if (ret != AAL_E_OK) {
		printk(KERN_ERR "ERROR! Fail to dump for table id %lu. (ret=%d)\n", table_id, ret);
	}

	return count;

_aal_table_invalid:
	pr_err("ERROR! Invalid value '%s' for %s.\n", tmp, file->f_path.dentry->d_iname);
	return count;
}

#if LINUX_VERSION_CODE < KERNEL_VERSION(5,6,0)
static const struct file_operations fops_aal_table __read_mostly = {
	.owner		= THIS_MODULE,
	.open		= aal_table_proc_open,
	.read		= seq_read,
	.write		= aal_table_proc_write,
};
#else
static const struct proc_ops fops_aal_table __read_mostly = {
	.proc_open           = aal_table_proc_open,
	.proc_read           = seq_read,
	.proc_write          = aal_table_proc_write,
};
#endif

/***************************************************************************
 * aal_table_sw_cache
 ***************************************************************************/

#define AAL_TABLE_SW_CACHE_HELP_MSG \
	"Purpose: Flag to indicate that dumping AAL Table entries from software cache.\n" \
	"\n" \
	"Usage: Enable SW cache\n" \
	"  echo 1 > %s\n" \
	"\n" \
	"Usage: Disable SW cache\n" \
	"  echo 0 > %s\n" \
	"\n"

static int aal_table_sw_cache_show_help(struct seq_file *m, void *v)
{
	struct file *file = m->private;

	seq_printf(m, AAL_TABLE_SW_CACHE_HELP_MSG, file->f_path.dentry->d_iname, file->f_path.dentry->d_iname);
	seq_printf(m, "\nCurrent SW cache: %u\n\n", ca_aal_table_sw_cache);

	return 0;
}

int aal_table_sw_cache_proc_open(struct inode *inode, struct file *file)
{
	return single_open(file, aal_table_sw_cache_show_help, (void *) file);
}

ssize_t aal_table_sw_cache_proc_write(struct file *file, const char __user *buf, size_t count, loff_t *pos)
{
	char tmp[32];
	ssize_t len;
	unsigned long value;

	len = min(count, (unsigned long)(sizeof(tmp) - 1));
	if (copy_from_user(tmp, buf, len))
		goto _aal_table_sw_cache_invalid;
	tmp[len] = '\0';

#if LINUX_VERSION_CODE <= KERNEL_VERSION(3,14,35)
	if (strict_strtoul(tmp, 0, &value))
#else
	if (kstrtoul(tmp, 0, &value))
#endif
	{
		pr_err("ERROR! Invalid value '%s'.\n", tmp);
		goto _aal_table_sw_cache_invalid;
	}

	switch (value) {
	case 0:
		ca_aal_table_sw_cache = 0;
		break;

	case 1:
		ca_aal_table_sw_cache = 1;
		break;

	default:
		goto _aal_table_sw_cache_invalid;
	}

	printk(KERN_INFO "Current SW cache: %u\n", ca_aal_table_sw_cache);

	return count;

_aal_table_sw_cache_invalid:
	pr_err("ERROR! Invalid value '%s' for %s.\n", tmp, file->f_path.dentry->d_iname);
	return count;
}

#if LINUX_VERSION_CODE < KERNEL_VERSION(5,6,0)
static const struct file_operations fops_aal_table_sw_cache __read_mostly = {
	.owner		= THIS_MODULE,
	.open		= aal_table_sw_cache_proc_open,
	.read		= seq_read,
	.write		= aal_table_sw_cache_proc_write,
};
#else
static const struct proc_ops fops_aal_table_sw_cache __read_mostly = {
	.proc_open           = aal_table_sw_cache_proc_open,
	.proc_read           = seq_read,
	.proc_write          = aal_table_sw_cache_proc_write,
};
#endif

/***************************************************************************
 * dslite_6rd
 ***************************************************************************/

#define DSLITE_6RD_HELP_MSG \
	"DS-Lite / 6RD global settings\n"

static int dslite_6rd_show_help(struct seq_file *m, void *v)
{
#if 0
	int ret;
	uint32_t tmp_mac;
	uint8_t *cp = (uint8_t *) &tmp_mac;

	bool sixrd_df = false;
	uint8_t sixrd_nh = 0;
	uint16_t sixrd_encap_ethertype = 0;
	uint16_t sixrd_decap_ethertype = 0;

	uint8_t dsl_nh = 0;
	uint16_t dsl_encap_ethertype = 0;
	uint16_t dsl_decap_ethertype = 0;

	l3fe_stg1_ipnip_ctrl_reg_t ipnip_ctrl;
	l3fe_stg1_ecn_fail_fwd_ctrl_t ecn_fail_fwd_ctrl;
	l3fe_stg1_ipnip_fail_fwd_ctrl_t ipnip_fail_fwd_ctrl;
	l3fe_stg1_sixrd_ipmc_fwd_ctrl_t sixrd_ipmc_fwd_ctrl;
	l3fe_stg1_dsl_ipmc_fwd_ctrl_t dsl_ipmc_fwd_ctrl;
	l3fe_stg1_sixrd_ipmc_new_mac_da_t sixrd_ipmc_new_mac_da;
	l3fe_stg1_dsl_ipmc_new_mac_da_t dsl_ipmc_new_mac_da;

	seq_printf(m, DSLITE_6RD_HELP_MSG);

	if ((ret = aal_l3pe_6rd_df_get(&sixrd_df)) != AAL_E_OK)
		printk(KERN_ERR "ERROR! aal_l3pe_6rd_df_get() returns %d.\n", ret);

	if ((ret = aal_l3pe_6rd_encap_nh_get(&sixrd_nh)) != AAL_E_OK)
		printk(KERN_ERR "ERROR! aal_l3pe_6rd_encap_nh_get() returns %d.\n", ret);

	if ((ret = aal_l3pe_6rd_encap_ethertype_get(&sixrd_encap_ethertype)) != AAL_E_OK)
		printk(KERN_ERR "ERROR! aal_l3pe_6rd_encap_ethertype_get() returns %d.\n", ret);

	if ((ret = aal_l3pe_6rd_decap_ethertype_get(&sixrd_decap_ethertype)) != AAL_E_OK)
		printk(KERN_ERR "ERROR! aal_l3pe_6rd_decap_ethertype_get() returns %d.\n", ret);

	if ((ret = aal_l3pe_dsl_encap_nh_get(&dsl_nh)) != AAL_E_OK)
		printk(KERN_ERR "ERROR! aal_l3pe_dsl_encap_nh_get() returns %d.\n", ret);

	if ((ret = aal_l3pe_dsl_encap_ethertype_get(&dsl_encap_ethertype)) != AAL_E_OK)
		printk(KERN_ERR "ERROR! aal_l3pe_dsl_encap_ethertype_get() returns %d.\n", ret);

	if ((ret = aal_l3pe_dsl_decap_ethertype_get(&dsl_decap_ethertype)) != AAL_E_OK)
		printk(KERN_ERR "ERROR! aal_l3pe_dsl_decap_ethertype_get() returns %d.\n", ret);

	if ((ret = aal_l3fe_stg1_ipnip_ctrl_get(&ipnip_ctrl)) != AAL_E_OK)
		printk(KERN_ERR "ERROR! aal_l3fe_stg1_ipnip_ctrl_get() returns %d.\n", ret);

	if ((ret = aal_l3fe_stg1_ecn_fail_fwd_ctrl_get(&ecn_fail_fwd_ctrl)) != AAL_E_OK)
		printk(KERN_ERR "ERROR! aal_l3fe_stg1_ecn_fail_fwd_ctrl_get() returns %d.\n", ret);

	if ((ret = aal_l3fe_stg1_ipnip_fail_fwd_ctrl_get(&ipnip_fail_fwd_ctrl)) != AAL_E_OK)
		printk(KERN_ERR "ERROR! aal_l3fe_stg1_ipnip_fail_fwd_ctrl_get() returns %d.\n", ret);

	if ((ret = aal_l3fe_stg1_sixrd_ipmc_fwd_ctrl_get(&sixrd_ipmc_fwd_ctrl)) != AAL_E_OK)
		printk(KERN_ERR "ERROR! aal_l3fe_stg1_sixrd_ipmc_fwd_ctrl_get() returns %d.\n", ret);

	if ((ret = aal_l3fe_stg1_dsl_ipmc_fwd_ctrl_get(&dsl_ipmc_fwd_ctrl)) != AAL_E_OK)
		printk(KERN_ERR "ERROR! aal_l3fe_stg1_dsl_ipmc_fwd_ctrl_get() returns %d.\n", ret);

	if ((ret = aal_l3fe_stg1_sixrd_ipmc_new_mac_da_get(&sixrd_ipmc_new_mac_da)) != AAL_E_OK)
		printk(KERN_ERR "ERROR! aal_l3fe_stg1_sixrd_ipmc_new_mac_da_get() returns %d.\n", ret);

	if ((ret = aal_l3fe_stg1_dsl_ipmc_new_mac_da_get(&dsl_ipmc_new_mac_da)) != AAL_E_OK)
		printk(KERN_ERR "ERROR! aal_l3fe_stg1_dsl_ipmc_new_mac_da_get() returns %d.\n", ret);

	/*** 6RD ***/

	seq_printf(m, "\n6RD\n");

	seq_printf(m, "  df = %d.  Fragment bit in IPv4 header.\n", (sixrd_df) ? 1 : 0);
	seq_printf(m, "  nh = 0x%02x.  Protocol of L3 outer header after encapsulation.\n", sixrd_nh);
	seq_printf(m, "  encap_ethertype = 0x%04x.  New EtherType after encapsulation.\n", sixrd_encap_ethertype);
	seq_printf(m, "  decap_ethertype = 0x%04x.  New EtherType after decapsulation.\n", sixrd_decap_ethertype);
	seq_printf(m, "  sixrd_ttl_keep_outer = %d\n", ipnip_ctrl.bf.sixrd_ttl_keep_outer);
	seq_printf(m, "  sixrd_dscp_keep_outer = %d\n", ipnip_ctrl.bf.sixrd_dscp_keep_outer);
	seq_printf(m, "  sixrd_ecn_keep_outer = %d\n", ipnip_ctrl.bf.sixrd_ecn_keep_outer);

	seq_printf(m, "\n");

	/* sixrd_decap_chk_fail_fwd_ctl */

	seq_printf(m, "  sixrd_decap_chk_fail_fwd_ctl = %d\n", ipnip_ctrl.bf.sixrd_decap_chk_fail_fwd_ctl);
	seq_printf(m, "    There are IPv6DA delegated prefix check, reverse path check, IPSA address consistency check.\n");
	seq_printf(m, "    If 6rd_entry.ingr_chk_en is 1 and any check fails, ");
	switch (ipnip_ctrl.bf.sixrd_decap_chk_fail_fwd_ctl) {
	case 0:
		seq_printf(m, "no trap, just drop packet.\n");
		seq_printf(m, "    Also set HDR_I: keep_orig_pkt = 1, cos = unchanged, t2_ctrl = 0xf, t3_ctrl = 0xf, t4_ctrl = 0xf, t5_ctrl = 0xf.\n");
		break;
	case 1:
		seq_printf(m, "packet is trapped.\n");
		break;
	case 2:
		seq_printf(m, "forward directly, no trap. Any failure event is ignored.\n");
		break;
	case 3:
		seq_printf(m, "N/A.\n");
		break;
	}
	seq_printf(m, "    Trap info:\n");
	seq_printf(m, "      keep_orig_pkt = %d\n", ipnip_fail_fwd_ctrl.bf.keep_orig_pkt);
	seq_printf(m, "      ldpid = 0x%02x\n", ipnip_fail_fwd_ctrl.bf.ldpid);
	seq_printf(m, "      cos = %d\n", ipnip_fail_fwd_ctrl.bf.cos);
	seq_printf(m, "      t2_ctrl = 0x%x\n", ipnip_fail_fwd_ctrl.bf.t2_ctrl);
	seq_printf(m, "      t3_ctrl = 0x%x\n", ipnip_fail_fwd_ctrl.bf.t3_ctrl);
	seq_printf(m, "      t4_ctrl = 0x%x\n", ipnip_fail_fwd_ctrl.bf.t4_ctrl);
	seq_printf(m, "      t5_ctrl = 0x%x\n", ipnip_fail_fwd_ctrl.bf.t5_ctrl);

	seq_printf(m, "\n");

	/* sixrd_ipmc_new_mac_en */

	if (ipnip_ctrl.bf.sixrd_ipmc_new_mac_en) {
		seq_printf(m, "  sixrd_ipmc_new_mac_en = 1.  MAC_DA of MC packet is replaced after decapsulation.\n");
	} else {
		seq_printf(m, "  sixrd_ipmc_new_mac_en = 0.  MAC_DA of MC packet is NOT replaced after decapsulation.\n");
	}
	tmp_mac = (uint32_t) sixrd_ipmc_new_mac_da.bf.addr_prfx;
	seq_printf(m, "    addr_prfx = %02x-%02x-00-00-00-00 / 16\n", *(cp + 1), *cp);

	/* sixrd_ipmc_ilg_chk_en */

	if (ipnip_ctrl.bf.sixrd_ipmc_ilg_chk_en) {
		seq_printf(m, "  sixrd_ipmc_ilg_chk_en = 1.  Filter packet if outer IP is MC and inner IP is UC.\n");
	} else {
		seq_printf(m, "  sixrd_ipmc_ilg_chk_en = 0.  Decapsulate packet if outer IP is MC and inner IP is UC; handle packet as UC.\n");
	}

	/* sixrd_ipmc_fwd_ctl */

	if (ipnip_ctrl.bf.sixrd_ipmc_fwd_ctl) {
		seq_printf(m, "  sixrd_ipmc_fwd_ctl = 1.  MC packet is trapped.\n");
	} else {
		seq_printf(m, "  sixrd_ipmc_fwd_ctl = 0.  MC packet is forwarded directly, any failure event is ignored.\n");
	}
	seq_printf(m, "    Trap info:\n");
	if (sixrd_ipmc_fwd_ctrl.bf.keep_orig_pkt) {
		seq_printf(m, "      keep_orig_pkt = 1.  MC packet will NOT be decapsulated.\n");
	} else {
		seq_printf(m, "      keep_orig_pkt = 0.  MC packet will be decapsulated.\n");
	}

	seq_printf(m, "      ldpid = 0x%02x\n", sixrd_ipmc_fwd_ctrl.bf.ldpid);
	seq_printf(m, "      cos = %d\n", sixrd_ipmc_fwd_ctrl.bf.cos);
	seq_printf(m, "      t2_ctrl = 0x%x\n", sixrd_ipmc_fwd_ctrl.bf.t2_ctrl);
	seq_printf(m, "      t3_ctrl = 0x%x\n", sixrd_ipmc_fwd_ctrl.bf.t3_ctrl);
	seq_printf(m, "      t4_ctrl = 0x%x\n", sixrd_ipmc_fwd_ctrl.bf.t4_ctrl);
	seq_printf(m, "      t5_ctrl = 0x%x\n", sixrd_ipmc_fwd_ctrl.bf.t5_ctrl);


	/*** DS-Lite ***/

	seq_printf(m, "\nDS-Lite\n");

	seq_printf(m, "  nh = 0x%02x.  Protocol of L3 outer header after encapsulation.\n", dsl_nh);
	seq_printf(m, "  encap_ethertype = 0x%04x.  New EtherType after encapsulation.\n", dsl_encap_ethertype);
	seq_printf(m, "  decap_ethertype = 0x%04x.  New EtherType after decapsulation.\n", dsl_decap_ethertype);
	seq_printf(m, "  dsl_ttl_keep_outer = %d\n", ipnip_ctrl.bf.dsl_ttl_keep_outer);
	seq_printf(m, "  dsl_dscp_keep_outer = %d\n", ipnip_ctrl.bf.dsl_dscp_keep_outer);
	seq_printf(m, "  dsl_ecn_keep_outer = %d\n", ipnip_ctrl.bf.dsl_ecn_keep_outer);

	seq_printf(m, "\n");

	/* dsl_rpf_chk_en */

	if (ipnip_ctrl.bf.dsl_rpf_chk_en) {
		seq_printf(m, "  dsl_rpf_chk_en = 1.  Enable reverse path check for outer UC packet. IPv6DA/IPv6SA must match B4/AFTR settings.\n");
	} else {
		seq_printf(m, "  dsl_rpf_chk_en = 0.  Disable reverse path check for outer UC packet.\n");
	}

	/* dsl_decap_chk_fail_fwd_ctl */

	seq_printf(m, "  dsl_decap_chk_fail_fwd_ctl = %d\n", ipnip_ctrl.bf.dsl_decap_chk_fail_fwd_ctl);
	seq_printf(m, "    If dsl_rpf_chek_en is 1 and reverse path check fails for UC packet, ");
	switch (ipnip_ctrl.bf.dsl_decap_chk_fail_fwd_ctl) {
	case 0:
		seq_printf(m, "no trap, just drop packet.\n");
		seq_printf(m, "    Also set HDR_I: keep_orig_pkt = 1, cos = unchanged, t2_ctrl = 0xf, t3_ctrl = 0xf, t4_ctrl = 0xf, t5_ctrl = 0xf.\n");
		break;
	case 1:
		seq_printf(m, "packet is trapped.\n");
		break;
	case 2:
		seq_printf(m, "forward directly, no trap. Any failure event is ignored.\n");
		break;
	case 3:
		seq_printf(m, "N/A.\n");
		break;
	}
	seq_printf(m, "    Trap info:\n");
	seq_printf(m, "      keep_orig_pkt = %d\n", ipnip_fail_fwd_ctrl.bf.keep_orig_pkt);
	seq_printf(m, "      ldpid = 0x%02x\n", ipnip_fail_fwd_ctrl.bf.ldpid);
	seq_printf(m, "      cos = %d\n", ipnip_fail_fwd_ctrl.bf.cos);
	seq_printf(m, "      t2_ctrl = 0x%x\n", ipnip_fail_fwd_ctrl.bf.t2_ctrl);
	seq_printf(m, "      t3_ctrl = 0x%x\n", ipnip_fail_fwd_ctrl.bf.t3_ctrl);
	seq_printf(m, "      t4_ctrl = 0x%x\n", ipnip_fail_fwd_ctrl.bf.t4_ctrl);
	seq_printf(m, "      t5_ctrl = 0x%x\n", ipnip_fail_fwd_ctrl.bf.t5_ctrl);

	seq_printf(m, "\n");

	/* dsl_ipmc_new_mac_en */

	if (ipnip_ctrl.bf.dsl_ipmc_new_mac_en) {
		seq_printf(m, "  dsl_ipmc_new_mac_en = 1.  MAC_DA of MC packet is replaced after decapsulation.\n");
	} else {
		seq_printf(m, "  dsl_ipmc_new_mac_en = 0.  MAC_DA of MC packet is NOT replaced after decapsulation.\n");
	}
	tmp_mac = (uint32_t) dsl_ipmc_new_mac_da.bf.addr_prfx << 7;
	seq_printf(m, "    addr_prfx = %02x-%02x-%02x-%02x-00-00 / 25\n", *(cp + 3), *(cp + 2), *(cp + 1), *cp);

	/* dsl_ipmc_ilg_chk_en */

	if (ipnip_ctrl.bf.dsl_ipmc_ilg_chk_en) {
		seq_printf(m, "  dsl_ipmc_ilg_chk_en = 1.  Drop packet if outer IP is MC and inner IP is UC.\n");
	} else {
		seq_printf(m, "  dsl_ipmc_ilg_chk_en = 0.  Decapsulate packet if outer IP is MC and inner IP is UC; handle packet as UC.\n");
	}

	/* dsl_ipmc_ext_det_chk_en */

	if (ipnip_ctrl.bf.dsl_ipmc_ext_det_en) {
		seq_printf(m, "  dsl_ipmc_ext_det_en = 1.  Treat as DSLite MC packet if outer IP is UC and inner IP is MC.\n");
	} else {
		seq_printf(m, "  dsl_ipmc_ext_det_en = 0.  If outer IP is UC and inner IP is MC, decapsulate packet. Not handle as MC nor UC.\n");
	}

	/* dsl_ipmc_addr_prfx_chk_en */

	if (ipnip_ctrl.bf.dsl_ipmc_addr_prfx_chk_en) {
		seq_printf(m, "  dsl_ipmc_addr_prfx_chk_en = 1.  Check IPv6SA/IPv6DA address prefix of MC packet with DSLite AAL entry.\n");
	} else {
		seq_printf(m, "  dsl_ipmc_addr_prfx_chk_en = 0.  NOT check IPv6SA/IPv6DA address prefix of MC packet, decapsulate directly.\n");
	}

	/* dsl_ipmc_addr_consistency_chk_en */

	if (ipnip_ctrl.bf.dsl_ipmc_addr_consistency_chk_en) {
		seq_printf(m, "  dsl_ipmc_addr_consistency_chk_en = 1.  Check outer and inner MC address consistency. (suffix 32 bits)\n");
	} else {
		seq_printf(m, "  dsl_ipmc_addr_consistency_chk_en = 0.  NOT check outer and inner MC address consistency. (suffix 32 bits)\n");
	}
	/* dsl_ipmc_fwd_ctl */

	if (ipnip_ctrl.bf.dsl_ipmc_fwd_ctl) {
		seq_printf(m, "  dsl_ipmc_fwd_ctl = 1.  MC packet is trapped.\n");
	} else {
		seq_printf(m, "  dsl_ipmc_fwd_ctl = 0.  MC packet is forwarded directly, any failure event is ignored.\n");
	}
	seq_printf(m, "    Trap info:\n");
	if (dsl_ipmc_fwd_ctrl.bf.keep_orig_pkt) {
		seq_printf(m, "      keep_orig_pkt = 1.  MC packet will NOT be decapsulated.\n");
	} else {
		seq_printf(m, "      keep_orig_pkt = 0.  MC packet will be decapsulated.\n");
	}

	seq_printf(m, "      ldpid = 0x%02x\n", dsl_ipmc_fwd_ctrl.bf.ldpid);
	seq_printf(m, "      cos = %d\n", dsl_ipmc_fwd_ctrl.bf.cos);
	seq_printf(m, "      t2_ctrl = 0x%x\n", dsl_ipmc_fwd_ctrl.bf.t2_ctrl);
	seq_printf(m, "      t3_ctrl = 0x%x\n", dsl_ipmc_fwd_ctrl.bf.t3_ctrl);
	seq_printf(m, "      t4_ctrl = 0x%x\n", dsl_ipmc_fwd_ctrl.bf.t4_ctrl);
	seq_printf(m, "      t5_ctrl = 0x%x\n", dsl_ipmc_fwd_ctrl.bf.t5_ctrl);

	/*** Common ***/

	seq_printf(m, "\nCommon\n");

	/* intf_chk_fail_fwd_ctl */

	seq_printf(m, "  intf_chk_fail_fwd_ctl = %d\n", ipnip_ctrl.bf.intf_chk_fail_fwd_ctl);
	seq_printf(m, "    If ingress_IF_ID (mdata[31:24]) check fails (not for DSLite nor 6RD), ");
	switch (ipnip_ctrl.bf.intf_chk_fail_fwd_ctl) {
	case 0:
		seq_printf(m, "no trap, just drop packet.\n");
		seq_printf(m, "    Also set HDR_I: keep_orig_pkt = 1, cos = unchanged, t2_ctrl = 0xf, t3_ctrl = 0xf, t4_ctrl = 0xf, t5_ctrl = 0xf.\n");
		break;
	case 1:
		seq_printf(m, "packet is trapped.\n");
		break;
	case 2:
		seq_printf(m, "packet is forwarded directly, no trap. Any failure event is ignored.\n");
		break;
	case 3:
		seq_printf(m, "N/A.\n");
		break;
	}
	seq_printf(m, "    Trap info:\n");
	seq_printf(m, "      keep_orig_pkt = %d\n", ipnip_fail_fwd_ctrl.bf.keep_orig_pkt);
	seq_printf(m, "      ldpid = 0x%02x\n", ipnip_fail_fwd_ctrl.bf.ldpid);
	seq_printf(m, "      cos = %d\n", ipnip_fail_fwd_ctrl.bf.cos);
	seq_printf(m, "      t2_ctrl = 0x%x\n", ipnip_fail_fwd_ctrl.bf.t2_ctrl);
	seq_printf(m, "      t3_ctrl = 0x%x\n", ipnip_fail_fwd_ctrl.bf.t3_ctrl);
	seq_printf(m, "      t4_ctrl = 0x%x\n", ipnip_fail_fwd_ctrl.bf.t4_ctrl);
	seq_printf(m, "      t5_ctrl = 0x%x\n", ipnip_fail_fwd_ctrl.bf.t5_ctrl);

	/* ecn_chk_fail_fwd_ctl */

	seq_printf(m, "  ecn_chk_fail_fwd_ctl = %d\n", ipnip_ctrl.bf.ecn_chk_fail_fwd_ctl);
	if (ipnip_ctrl.bf.ecn_chk_fail_fwd_ctl) {
		seq_printf(m, "    If ECN check fails (outer ECN is set, inner ECN is zero), packet is trapped.\n");
	} else {
		seq_printf(m, "    If ECN check fails (outer ECN is set, inner ECN is zero),\n");
		seq_printf(m, "    packet is forwarded directly, no trap. Any failure event is ignored.\n");
	}
	seq_printf(m, "    Trap info:\n");
	seq_printf(m, "      keep_orig_pkt = %d\n", ecn_fail_fwd_ctrl.bf.keep_orig_pkt);
	seq_printf(m, "      ldpid = 0x%02x\n", ecn_fail_fwd_ctrl.bf.ldpid);
	seq_printf(m, "      cos = %d\n", ecn_fail_fwd_ctrl.bf.cos);
	seq_printf(m, "      t2_ctrl = 0x%x\n", ecn_fail_fwd_ctrl.bf.t2_ctrl);
	seq_printf(m, "      t3_ctrl = 0x%x\n", ecn_fail_fwd_ctrl.bf.t3_ctrl);
	seq_printf(m, "      t4_ctrl = 0x%x\n", ecn_fail_fwd_ctrl.bf.t4_ctrl);
	seq_printf(m, "      t5_ctrl = 0x%x\n", ecn_fail_fwd_ctrl.bf.t5_ctrl);
#endif
	return 0;
}

int dslite_6rd_proc_open(struct inode *inode, struct file *file)
{
	return single_open(file, dslite_6rd_show_help, (void *) file);
}

#if LINUX_VERSION_CODE < KERNEL_VERSION(5,6,0)
static const struct file_operations fops_dslite_6rd __read_mostly = {
	.owner		= THIS_MODULE,
	.open		= dslite_6rd_proc_open,
	.read		= seq_read,
	.write		= NULL,
};
#else
static const struct proc_ops fops_dslite_6rd __read_mostly = {
	.proc_open           = dslite_6rd_proc_open,
	.proc_read           = seq_read,
	.proc_write          = NULL,
};
#endif

/***************************************************************************
 * bypass_l3fe
 ***************************************************************************/

#define BYPASS_L3FE_HELP_MSG \
	"Purpose: Let packets Bypass L3FE or not.\n" \
	"\n" \
	"Bypass L3FE\n" \
	"  echo 1 > %s\n" \
	"\n" \
	"Not bypass L3FE\n" \
	"  echo 0 > %s\n" \
	"\n"

/* CLS rule index in profile #0 and #1 */
ca_int32_t to_cpu_cls[2] = { -1, -1};

/* LPB mac_da_match_en in profile #0 ~ #3 */
ca_int32_t g_mac_da_match_en[AAL_L3FE_LPB_TBL_NUM] = { -1, -1, -1, -1 };

static int bypass_l3fe_show_help(struct seq_file *m, void *v)
{
	struct file *file = m->private;

	seq_printf(m, BYPASS_L3FE_HELP_MSG, file->f_path.dentry->d_iname, file->f_path.dentry->d_iname);
	seq_printf(m, "%s = %u\n", file->f_path.dentry->d_iname, ca_bypass_l3fe);

	if (ca_bypass_l3fe) {
		seq_printf(m, "cls_key_idx=%u, %u\n", CLS_TBL_ID(to_cpu_cls[0]), CLS_TBL_ID(to_cpu_cls[1]));
	}

	return 0;
}

int bypass_l3fe_proc_open(struct inode *inode, struct file *file)
{
	return single_open(file, bypass_l3fe_show_help, (void *) file);
}

static int __create_classifier_to_cpu(void)
{
	l3_cls_rule_t aal_rule;
	int ret;

	memset(&aal_rule, 0, sizeof(l3_cls_rule_t));
	/* ignore all fields */
	aal_l3_cls_key_clean(&aal_rule.key);
	aal_rule.pri = CL_RUL_PRIO_MAX;
	aal_rule.rslt_type = CL_RSLT_TYPE_0;
	aal_rule.action.keep_orig_pkt_vld = 1;
	aal_rule.action.keep_orig_pkt = 1;
	aal_rule.action.t2_ctrl_vld = 1;
	aal_rule.action.t2_ctrl	 = T2_CTRL_BYPASS;
	aal_rule.action.mc = 0;
	aal_rule.action.permit = 1;
	aal_rule.action.dpid_pri = 1;
	aal_rule.action.dpid_vld = 1;
	aal_rule.action.mcgid = AAL_LPORT_CPU_0;
	aal_rule.action.deepq = 1;
	if ((ret = aal_l3_cls_add(0, 0, &aal_rule, &to_cpu_cls[0])) != AAL_E_OK) {
		printk(KERN_INFO "%s: Fail to add CLS rule into profile#0. (ret=%d)\n", __func__, ret);
		return ret;
	}

	aal_rule.action.mcgid = AAL_LPORT_CPU_1;
	if ((ret = aal_l3_cls_add(0, 1, &aal_rule, &to_cpu_cls[1])) != AAL_E_OK) {
		aal_l3_cls_delete(0, 0, to_cpu_cls[0]);
		printk(KERN_INFO "%s: Fail to add CLS rule into profile#1. (ret=%d)\n", __func__, ret);
		return ret;
	}
	return CA_E_OK;
}

static int __delete_classifier_to_cpu(void)
{
	int ret;

	if ((to_cpu_cls[0] >= 0) && (ret = aal_l3_cls_delete(0, 0, to_cpu_cls[0]))) {
		printk(KERN_INFO "%s: Fail to delete CLS rule from profile#0. (ret=%d)\n", __func__, ret);
		return ret;
	}
	to_cpu_cls[0] = -1;

	if ((to_cpu_cls[1] >= 0) && (ret = aal_l3_cls_delete(0, 1, to_cpu_cls[1]))) {
		printk(KERN_INFO "%s: Fail to delete CLS rule from profile#1. (ret=%d)\n", __func__, ret);
		return ret;
	}
	to_cpu_cls[1] = -1;

	return CA_E_OK;
}

ssize_t bypass_l3fe_proc_write(struct file *file, const char __user *buf, size_t count, loff_t *pos)
{
	char tmp[32];
	ssize_t len;
	char *token, *cp = tmp;
	unsigned long bypass_l3fe = 0;
	aal_l3fe_lpb_tbl_cfg_t lpb_tbl_cfg;
	aal_l3fe_lpb_tbl_cfg_mask_t lpb_tbl_cfg_mask;
	int i;

	len = min(count, (unsigned long)(sizeof(tmp) - 1));
	if (copy_from_user(tmp, buf, len))
		goto _bypass_l3fe_invalid;
	tmp[len] = '\0';

	/* parse 1st token */
	token = strsep(&cp, " \n");
	if (token != NULL) {
#if LINUX_VERSION_CODE <= KERNEL_VERSION(3,14,35)
		if (strict_strtoul(token, 0, &bypass_l3fe))
#else
		if (kstrtoul(token, 0, &bypass_l3fe))
#endif
		{
			printk(KERN_ERR "ERROR! Invalid 1st value '%s'.\n", token);
			goto _bypass_l3fe_invalid;
		}
	} else {
		goto _bypass_l3fe_invalid;
	}

	/* validation */
	if ((bypass_l3fe == 0) && (ca_bypass_l3fe == 0)) {
		printk(KERN_INFO "WARNING! bypass_l3fe is already disabled.\n");
		return count;
	}
	if ((bypass_l3fe != 0) && (ca_bypass_l3fe != 0)) {
		printk(KERN_INFO "WARNING! bypass_l3fe is already enabled.\n");
		return count;
	}

	/* do action */
	if (bypass_l3fe == 0) {
		if (__delete_classifier_to_cpu() == CA_E_OK)
			ca_bypass_l3fe = 0;

		/* restore LPB mac_da_match_en */
		memset(&lpb_tbl_cfg_mask, 0, sizeof(lpb_tbl_cfg_mask));
		lpb_tbl_cfg_mask.s.mac_da_match_en = 1;
		for (i = 0; i < AAL_L3FE_LPB_TBL_NUM; i++) {
			(void) aal_l3_stg0_lpb_tbl_get(0, i, &lpb_tbl_cfg);
			if (g_mac_da_match_en[i] >= 0)
				lpb_tbl_cfg.mac_da_match_en = g_mac_da_match_en[i];
			(void) aal_l3_stg0_lpb_tbl_set(0, i, lpb_tbl_cfg_mask, &lpb_tbl_cfg);
		}

		printk(KERN_INFO "%s = %u\n", file->f_path.dentry->d_iname, ca_bypass_l3fe);
	} else {
		if (__create_classifier_to_cpu() == CA_E_OK)
			ca_bypass_l3fe = 1;

		/* disable LPB mac_da_match_en */
		memset(&lpb_tbl_cfg_mask, 0, sizeof(lpb_tbl_cfg_mask));
		lpb_tbl_cfg_mask.s.mac_da_match_en = 1;
		for (i = 0; i < AAL_L3FE_LPB_TBL_NUM; i++) {
			(void) aal_l3_stg0_lpb_tbl_get(0, i, &lpb_tbl_cfg);
			g_mac_da_match_en[i] = lpb_tbl_cfg.mac_da_match_en;
			lpb_tbl_cfg.mac_da_match_en = 0;
			(void) aal_l3_stg0_lpb_tbl_set(0, i, lpb_tbl_cfg_mask, &lpb_tbl_cfg);
		}

		printk(KERN_INFO "%s = %u\n", file->f_path.dentry->d_iname, ca_bypass_l3fe);
	}

	if (ca_bypass_l3fe) {
		printk(KERN_INFO "cls_key_idx=%u, %u\n", CLS_TBL_ID(to_cpu_cls[0]), CLS_TBL_ID(to_cpu_cls[1]));
	}

	return count;

_bypass_l3fe_invalid:
	pr_err("ERROR! Invalid value '%s' for %s.\n", tmp, file->f_path.dentry->d_iname);
	return count;
}

#if LINUX_VERSION_CODE < KERNEL_VERSION(5,6,0)
static const struct file_operations fops_bypass_l3fe __read_mostly = {
	.owner		= THIS_MODULE,
	.open		= bypass_l3fe_proc_open,
	.read		= seq_read,
	.write		= bypass_l3fe_proc_write,
};
#else
static const struct proc_ops fops_bypass_l3fe __read_mostly = {
	.proc_open           = bypass_l3fe_proc_open,
	.proc_read           = seq_read,
	.proc_write          = bypass_l3fe_proc_write,
};
#endif

#include "aal_l2_vlan.h"
#include "aal_l3fe.h"
#include "aal_l3_cls.h"
#include "aal_l3_cam.h"
#include "aal_l3_specpkt.h"	//<<FC ACL>> for AAL_L3_SPECPKT_TYPE_
//#include "classifier.h"
#include <aal_l3_pe.h>
#include <aal_l2_te.h>
#include <aal_l2_tm.h>
#include <aal_l2_qm.h>
#include <aal_l2_tm_cb.h>
#include <aal_l3_te.h>
#include <aal_l3_tm.h>
#include <aal_l3_te_cb.h>


#define COLOR_Y "\033[1;33m"
#define COLOR_NM "\033[0m"
#define COLOR_H "\033[1;37;41m"
#define COLOR_G "\033[1;32m"

#define rtk_ne_reg_read(x) ca_ne_reg_read(0, x)
#define rtk_ne_reg_write(x, y) ca_ne_reg_write(0, x, y)
#define CA_DEF_DEVID 0
#define G3_DEF_DEVID 0
#define CMD_BUFF_SIZE 256
#define uint64 unsigned long long
#define uint32 unsigned int


#define rtlglue_printf printk
#define MAX_PROC_PRINT_SIZE	512
char proc_print_buf[MAX_PROC_PRINT_SIZE];
char *proc_printf(struct seq_file *s, char *fmt, ...)
{
    int n;
    int size = MAX_PROC_PRINT_SIZE;     /* Guess we need no more than 512 bytes */
    va_list ap;

    while (1) {
        va_start(ap, fmt);
        n = vsnprintf(proc_print_buf, size, fmt, ap);

		if((s==NULL)/*||(rg_db.systemGlobal.proc_to_pipe==0)*/)
			{rtlglue_printf("%s",proc_print_buf);}
		else
			{seq_puts(s,proc_print_buf);}

        va_end(ap);

		if (n < 0)
		    return NULL;

		if (n < size)
		    return proc_print_buf;

		size = n + 1;

    }
	return NULL;
}
#define PROC_PRINTF( comment ,arg...)	do { proc_printf(s,comment,##arg); }while(0)

#define PROC_PRINT_REG(reg) \
do {\
	uint32 regvalue = rtk_ne_reg_read(reg);\
	if(regvalue!=0)\
		PROC_PRINTF("%-28s(0x%x): %u\n", #reg, reg, regvalue);\
}while(0)

#define PROC_PRINT_REG_WITH_NAME(reg, name) \
do {\
	uint32 regvalue = rtk_ne_reg_read(reg);\
	if(regvalue!=0)\
		PROC_PRINTF("%-28s(0x%x): %u\n", name, reg, regvalue);\
}while(0)


#ifndef ASSERT_EQ
#define ASSERT_EQ(value1, value2) \
do { \
}while(0)
#endif

static int _proc_pasring_string_to_integer(const char *buff,unsigned long len)
{
	char cmd_buf[CMD_BUFF_SIZE];
	char *tmpbuf;
	int ret;
	tmpbuf=&cmd_buf[0];
	
	if(len>=CMD_BUFF_SIZE)
		len = CMD_BUFF_SIZE;

	if (buff)
	{
		/* copy data to the buffer */
		strncpy(tmpbuf, buff, len);

		tmpbuf[len-1] = '\0';
	}
	ret=simple_strtol(tmpbuf, NULL, 0);

	return ret;
}
	
int dump_dropcount_show(struct seq_file *s, void *v)
{
	ca_status_t ret = CA_E_OK;
	ca_uint16_t num16 = 0;
	ca_uint32_t regvalue;
	int i =0, j = 0;
	uint64 cntPkt;
	aal_l2_fe_drop_source_t l2fedrop;
	aal_l2_te_pm_egress_t pm_stats;
	aal_l2_te_pm_stats_t pm_stat_stats;
	aal_l2_te_pm_policer_t	pm_pol;
	aal_l3_te_pm_egress_t l3pm_stats;
	aal_l3_te_pm_stats_t l3pm_stat_stats;
	aal_l3_te_pm_policer_t l3pm_pol;
	
	QM_QM_INT_SRC_t			int_src;
	QM_QM_RMU0_RX_PKT_CNTR_t	rx_pkt_cntr;
 	QM_QM_TX_PKT_CNTR_t 		tx_pkt_schedule_cntr;
	QM_QM_TX_PKT_CNTR_ALL_NI_t tx_pkt_ni_cntr;
	QM_QM_TX_PKT_CNTR_CPU0_t tx_pkt_cpu_cntr;
	QM_QM_RMU0_NO_BUF_DROP_PKT_INFO_t	no_buf_drop_info;
	QM_QM_RMU0_NO_BUF_DROP_PKT_CNTR_t	no_buf_drop_cntr;
#if !defined(CONFIG_FC_G3_G3LITE_SERIES)
	QM_QM_RMU0_FE_DROP_PKT_CNTR_t	drop_cntr;
	QM_QM_RX_EOP_DROP_CNTR_t eop_drop_cntr;
	QM_QM_RX_LEN_CHK_ERROR_CNTR_t rx_len_err_cntr;
	QM_QM_RX_L2TE_TAIL_DROP_CNTR_t qm_l2te_tail_drop_cntr;
#endif
	//printk("re-entrant check @%s(%d)\n", __FUNCTION__, __LINE__);

	PROC_PRINTF("usage:\t cat THISPROC before and after your test to show if any hw drop happens.\n");
	PROC_PRINTF("\t echo 0 > THISPROC to clear voq max buffer count.\n");
	PROC_PRINTF("\t echo [OpCode] > THISPROC to show page usage.\n");
	PROC_PRINTF("\t\t OpCode_bit 0 (0x00000001): Port Free Buffer Count and High/Low Threshold\n");
	PROC_PRINTF("\t\t OpCode_bit 1 (0x00000002): Voq NON-ZERO Used Pages and High/Low Threshold\n");
	PROC_PRINTF("\t\t OpCode_bit 2 (0x00000004): Voq ALL      Used Pages and High/Low Threshold\n");
	PROC_PRINTF("\t\t OpCode_bit 3 (0x00000008): L2TM and L3QM page size and numbers\n");
	PROC_PRINTF("\t\t OpCode_bit 4 (0x00000010): QM active and inactive counter\n");
	PROC_PRINTF("\t\t OpCode_bit 5 (0x00000020): NE module ready signals\n");
	PROC_PRINTF("\t\t OpCode_bit31 (0x80000000): Clear all count without display\n\n");

	// port mib
	// TODO: ...
	
	//2 NI drop cnt
	PROC_PRINTF("===== "COLOR_Y"NI counter"COLOR_NM" ===== (read-and-clear)\n");
	{
		PROC_PRINT_REG_WITH_NAME(NI_HV_INTPT_TX_PKT_CNT, 		"NI_HV_INTPT_TX_PKT_CNT_L3FE");
		PROC_PRINT_REG_WITH_NAME(NI_HV_INTPT_RX_PKT_CNT, 		"NI_HV_INTPT_RX_PKT_CNT_L3FE");
		
		PROC_PRINT_REG_WITH_NAME(NI_HV_INTPT_TX_PKT_CNT+0x40, 	"NI_HV_INTPT_TX_PKT_CNT_L3QM");
		PROC_PRINT_REG_WITH_NAME(NI_HV_INTPT_RX_PKT_CNT+0x40, 	"NI_HV_INTPT_RX_PKT_CNT_L3QM");
		
		PROC_PRINT_REG_WITH_NAME(NI_HV_INTPT_TX_PKT_CNT+0x80, 	"NI_HV_INTPT_TX_PKT_CNT_MCE");
		PROC_PRINT_REG_WITH_NAME(NI_HV_INTPT_RX_PKT_CNT+0x80, 	"NI_HV_INTPT_RX_PKT_CNT_MCE");
		
		PROC_PRINT_REG_WITH_NAME(NI_HV_INTPT_RX_PKT_CNT+0xc0, 	"NI_HV_INTPT_RX_PKT_CNT_DMA");

		cntPkt = rtk_ne_reg_read(NI_HV_INTPT_TX_PKT_BYTE_HI_CNT);
		cntPkt = ((cntPkt << 32) | rtk_ne_reg_read(NI_HV_INTPT_TX_PKT_BYTE_LO_CNT));
		if(cntPkt!=0) PROC_PRINTF("%-40s: %llu\n", "NI_HV_INTPT_TX_PKT_BYTE_L3FE", cntPkt);
		cntPkt = rtk_ne_reg_read(NI_HV_INTPT_RX_PKT_BYTE_HI_CNT);
		cntPkt = ((cntPkt << 32) | rtk_ne_reg_read(NI_HV_INTPT_RX_PKT_BYTE_LO_CNT));
		if(cntPkt!=0) PROC_PRINTF("%-40s: %llu\n", "NI_HV_INTPT_RX_PKT_BYTE_L3FE", cntPkt);
		
		cntPkt = rtk_ne_reg_read(NI_HV_INTPT_TX_PKT_BYTE_HI_CNT+0x40);
		cntPkt = ((cntPkt << 32) | rtk_ne_reg_read(NI_HV_INTPT_TX_PKT_BYTE_LO_CNT+0x40));
		if(cntPkt!=0) PROC_PRINTF("%-40s: %llu\n", "NI_HV_INTPT_TX_PKT_BYTE_L3QM", cntPkt);
		cntPkt = rtk_ne_reg_read(NI_HV_INTPT_RX_PKT_BYTE_HI_CNT+0x40);
		cntPkt = ((cntPkt << 32) | rtk_ne_reg_read(NI_HV_INTPT_RX_PKT_BYTE_LO_CNT+0x40));
		if(cntPkt!=0) PROC_PRINTF("%-40s: %llu\n", "NI_HV_INTPT_RX_PKT_BYTE_L3QM", cntPkt);		

		regvalue = rtk_ne_reg_read(NI_HV_INTPT_RX_MISSING_SOP_EOP_CNT);
		if(regvalue!=0) PROC_PRINTF("%-40s: sop %d eop %d\n", "NI_HV_INTPT_RX_MISSING_SOP_EOP_CNT_L3FE", regvalue>>16 & 0xffff, regvalue & 0xffff);
		regvalue = rtk_ne_reg_read(NI_HV_INTPT_RX_MISSING_SOP_EOP_CNT+0x40);
		if(regvalue!=0) PROC_PRINTF("%-40s: sop %d eop %d\n", "NI_HV_INTPT_RX_MISSING_SOP_EOP_CNT_L3QM", regvalue>>16 & 0xffff, regvalue & 0xffff);
		regvalue = rtk_ne_reg_read(NI_HV_INTPT_RX_MISSING_SOP_EOP_CNT+0x80);
		if(regvalue!=0) PROC_PRINTF("%-40s: sop %d eop %d\n", "NI_HV_INTPT_RX_MISSING_SOP_EOP_CNT_MCE", regvalue>>16 & 0xffff, regvalue & 0xffff);
		regvalue = rtk_ne_reg_read(NI_HV_INTPT_RX_MISSING_SOP_EOP_CNT+0xc0);
		if(regvalue!=0) PROC_PRINTF("%-40s: sop %d eop %d\n", "NI_HV_INTPT_RX_MISSING_SOP_EOP_CNT_DMA", regvalue>>16 & 0xffff, regvalue & 0xffff);
		
		regvalue = rtk_ne_reg_read(NI_HV_INTPT_RX_SHORT_ERR_CNT);
		if(regvalue!=0) PROC_PRINTF("%-40s: short %d err %d\n", "NI_HV_INTPT_RX_SHORT_ERR_CNT_L3FE", regvalue>>16 & 0xffff, regvalue & 0xffff);
		regvalue = rtk_ne_reg_read(NI_HV_INTPT_RX_SHORT_ERR_CNT+0x40);
		if(regvalue!=0) PROC_PRINTF("%-40s: short %d err %d\n", "NI_HV_INTPT_RX_SHORT_ERR_CNT_L3QM", regvalue>>16 & 0xffff, regvalue & 0xffff);
		regvalue = rtk_ne_reg_read(NI_HV_INTPT_RX_SHORT_ERR_CNT+0x80);
		if(regvalue!=0) PROC_PRINTF("%-40s: short %d err %d\n", "NI_HV_INTPT_RX_SHORT_ERR_CNT_MCE", regvalue>>16 & 0xffff, regvalue & 0xffff);
		regvalue = rtk_ne_reg_read(NI_HV_INTPT_RX_SHORT_ERR_CNT+0xc0);
		if(regvalue!=0) PROC_PRINTF("%-40s: short %d err %d\n", "NI_HV_INTPT_RX_SHORT_ERR_CNT_DMA", regvalue>>16 & 0xffff, regvalue & 0xffff);
		
		regvalue = rtk_ne_reg_read(NI_HV_INTPT_TX_MISSING_SOP_EOP_CNT);
		if(regvalue!=0) PROC_PRINTF("%-40s: sop %d eop %d\n", "NI_HV_INTPT_TX_MISSING_SOP_EOP_CNT_L3FE", regvalue>>16 & 0xffff, regvalue & 0xffff);
		regvalue = rtk_ne_reg_read(NI_HV_INTPT_TX_MISSING_SOP_EOP_CNT+0x40);
		if(regvalue!=0) PROC_PRINTF("%-40s: sop %d eop %d\n", "NI_HV_INTPT_TX_MISSING_SOP_EOP_CNT_L3QM", regvalue>>16 & 0xffff, regvalue & 0xffff);
		regvalue = rtk_ne_reg_read(NI_HV_INTPT_TX_MISSING_SOP_EOP_CNT+0x80);
		if(regvalue!=0) PROC_PRINTF("%-40s: sop %d eop %d\n", "NI_HV_INTPT_TX_MISSING_SOP_EOP_CNT_MCE", regvalue>>16 & 0xffff, regvalue & 0xffff);
		
		regvalue = rtk_ne_reg_read(NI_HV_INTPT_TX_SHORT_ERR_CNT);
		if(regvalue!=0) PROC_PRINTF("%-40s: short %d err %d\n", "NI_HV_INTPT_TX_SHORT_ERR_CNT_L3FE", regvalue>>16 & 0xffff, regvalue & 0xffff);
		regvalue = rtk_ne_reg_read(NI_HV_INTPT_TX_SHORT_ERR_CNT+0x40);
		if(regvalue!=0) PROC_PRINTF("%-40s: short %d err %d\n", "NI_HV_INTPT_TX_SHORT_ERR_CNT_L3QM", regvalue>>16 & 0xffff, regvalue & 0xffff);
		regvalue = rtk_ne_reg_read(NI_HV_INTPT_TX_SHORT_ERR_CNT+0x80);
		if(regvalue!=0) PROC_PRINTF("%-40s: short %d err %d\n", "NI_HV_INTPT_TX_SHORT_ERR_CNT_MCE", regvalue>>16 & 0xffff, regvalue & 0xffff);
	 	
	}
	PROC_PRINTF("\n");

	//2 L2FE cnt
	PROC_PRINTF("===== "COLOR_Y"L2FE counter"COLOR_NM" ===== (read-and-clear)\n");
	{
		PROC_PRINT_REG(L2FE_PP_NI_INTF_DROP_CNT);
		regvalue = rtk_ne_reg_read(L2FE_PP_NI_INTF_PKT_CNT);
		if(regvalue!=0) PROC_PRINTF("%-40s: sop %d eop %d\n", "L2FE_PP_NI_INTF_PKT_CNT (16bits)", regvalue>>16 & 0xffff, regvalue & 0xffff);

		// clear
		rtk_ne_reg_write(0, L2FE_PP_NI_INTF_PKT_CNT);
		
		if((ret =aal_l2_fe_drop_source_cnt_get(G3_DEF_DEVID, &l2fedrop))!= AAL_E_OK){
			PROC_PRINTF("ERROR! Fail to get l2fe drop count,  ret=%d)\n", ret);

		}else {
			if(l2fedrop.ipv4_cs_chk_drp_01 != 0) PROC_PRINTF("%-40s: %13u\n", "ipv4_cs_chk_drp_01", l2fedrop.ipv4_cs_chk_drp_01);
			if(l2fedrop.dpid_blackhole_drp_02 != 0) PROC_PRINTF("%-40s: %13u\n", "dpid_blackhole_drp_02", l2fedrop.dpid_blackhole_drp_02);
			if(l2fedrop.ilpb_stp_chk_drp_03 != 0) PROC_PRINTF("%-40s: %13u\n", "ilpb_stp_chk_drp_03", l2fedrop.ilpb_stp_chk_drp_03);
			if(l2fedrop.drop_source_cnt_04 != 0) PROC_PRINTF("%-40s: %13u\n", "drop_source_cnt_04", l2fedrop.drop_source_cnt_04);
			if(l2fedrop.ilpb_vlan_type_drp_05 != 0) PROC_PRINTF("%-40s: %13u\n", "ilpb_vlan_type_drp_05", l2fedrop.ilpb_vlan_type_drp_05);
			if(l2fedrop.igr_cls_drp_06 != 0) PROC_PRINTF("%-40s: %13u\n", "igr_cls_drp_06", l2fedrop.igr_cls_drp_06);
			if(l2fedrop.vid4095_drp_07 != 0) PROC_PRINTF("%-40s: %13u\n", "vid4095_drp_07", l2fedrop.vid4095_drp_07);
			if(l2fedrop.unknown_vlan_drp_08 != 0) PROC_PRINTF("%-40s: %13u\n", "unknown_vlan_drp_08", l2fedrop.unknown_vlan_drp_08);
			if(l2fedrop.mc_vlan_but_rx_uc_drp_09 != 0) PROC_PRINTF("%-40s: %13u\n", "mc_vlan_but_rx_uc_drp_09", l2fedrop.mc_vlan_but_rx_uc_drp_09);
			if(l2fedrop.l2e_da_deny_drp_10 != 0) PROC_PRINTF("%-40s: %13u\n", "l2e_da_deny_drp_10", l2fedrop.l2e_da_deny_drp_10);
			if(l2fedrop.non_std_sa_drp_11 != 0) PROC_PRINTF("%-40s: %13u\n", "non_std_sa_drp_11", l2fedrop.non_std_sa_drp_11);
			if(l2fedrop.sw_learn_err_drp_12 != 0) PROC_PRINTF("%-40s: %13u\n", "sw_learn_err_drp_12", l2fedrop.sw_learn_err_drp_12);
			if(l2fedrop.l2e_sa_deny_drp_13 != 0) PROC_PRINTF("%-40s: %13u\n", "l2e_sa_deny_drp_13", l2fedrop.l2e_sa_deny_drp_13);
			if(l2fedrop.sa_mis_or_sa_limit_drp_14 != 0) PROC_PRINTF("%-40s: %13u\n", "sa_mis_or_sa_limit_drp_14", l2fedrop.sa_mis_or_sa_limit_drp_14);
			if(l2fedrop.uuc_umc_bc_drp_15 != 0) PROC_PRINTF("%-40s: %13u\n", "uuc_umc_bc_drp_15", l2fedrop.uuc_umc_bc_drp_15);
			if(l2fedrop.ingress_vlan_drp_16 != 0) PROC_PRINTF("%-40s: %13u\n", "ingress_vlan_drp_16", l2fedrop.ingress_vlan_drp_16);
			if(l2fedrop.dpid_not_in_port_mem_drp_17 != 0) PROC_PRINTF("%-40s: %13u\n", "dpid_not_in_port_mem_drp_17", l2fedrop.dpid_not_in_port_mem_drp_17);
			if(l2fedrop.egress_vlan_drp_18 != 0) PROC_PRINTF("%-40s: %13u\n", "egress_vlan_drp_18", l2fedrop.egress_vlan_drp_18);
			if(l2fedrop.drop_source_cnt_19 != 0) PROC_PRINTF("%-40s: %13u\n", "drop_source_cnt_19", l2fedrop.drop_source_cnt_19);
			if(l2fedrop.classification_drp_20 != 0) PROC_PRINTF("%-40s: %13u\n", "classification_drp_20", l2fedrop.classification_drp_20);
			if(l2fedrop.loopback_drp_21 != 0) PROC_PRINTF("%-40s: %13u\n", "loopback_drp_21", l2fedrop.loopback_drp_21);
			if(l2fedrop.elpb_stp_drp_22 != 0) PROC_PRINTF("%-40s: %13u\n", "elpb_stp_drp_22", l2fedrop.elpb_stp_drp_22);
			if(l2fedrop.drop_source_cnt_23 != 0) PROC_PRINTF("%-40s: %13u\n", "drop_source_cnt_23", l2fedrop.drop_source_cnt_23);
			if(l2fedrop.drop_source_cnt_24 != 0) PROC_PRINTF("%-40s: %13u\n", "drop_source_cnt_24", l2fedrop.drop_source_cnt_24);
			if(l2fedrop.drop_source_cnt_25 != 0) PROC_PRINTF("%-40s: %13u\n", "drop_source_cnt_25", l2fedrop.drop_source_cnt_25);
			if(l2fedrop.blackhole_26 != 0) PROC_PRINTF("%-40s: %13u\n", "blackhole_26", l2fedrop.blackhole_26);
			if(l2fedrop.loopback_filter_drp_27 != 0) PROC_PRINTF("%-40s: %13u\n", "loopback_filter_drp_27", l2fedrop.loopback_filter_drp_27);
			if(l2fedrop.ttl_zero_28 != 0) PROC_PRINTF("%-40s: %13u\n", "ttl_zero_28", l2fedrop.ttl_zero_28);
			if(l2fedrop.dos_drp_29 != 0) PROC_PRINTF("%-40s: %13u\n", "dos_drp_29", l2fedrop.dos_drp_29);
			if(l2fedrop.drop_source_cnt_30 != 0) PROC_PRINTF("%-40s: %13u\n", "drop_source_cnt_30", l2fedrop.drop_source_cnt_30);
			if(l2fedrop.drop_source_cnt_31 != 0) PROC_PRINTF("%-40s: %13u\n", "drop_source_cnt_31", l2fedrop.drop_source_cnt_31);
		}
	}
	PROC_PRINTF("\n");

	//2 L3FE cnt
	PROC_PRINTF("===== "COLOR_Y"L3FE counter"COLOR_NM" ===== (read-and-clear)\n");
	{
		L3FE_PP_SPCL_PKT_DETECTION_CFG_t l3spcl_cfg;

		l3spcl_cfg.wrd = rtk_ne_reg_read(L3FE_PP_SPCL_PKT_DETECTION_CFG);
		if(l3spcl_cfg.bf.ni2fe_pkt_cnt_wrap_en==0) {
			l3spcl_cfg.bf.ni2fe_pkt_cnt_wrap_en = 1;
			rtk_ne_reg_write(l3spcl_cfg.wrd, L3FE_PP_SPCL_PKT_DETECTION_CFG);
		}
			
		regvalue = rtk_ne_reg_read(L3FE_PP_NI_INTF_PKT_CNT0);
		if(regvalue!=0) PROC_PRINTF("%-40s: sop %u\n", "L3FE_PP_NI_INTF_PKT_CNT0", regvalue);

		regvalue = rtk_ne_reg_read(L3FE_PP_NI_INTF_PKT_CNT1);
		if(regvalue!=0) PROC_PRINTF("%-40s: eop %u\n", "L3FE_PP_NI_INTF_PKT_CNT1", regvalue);
		
		regvalue = rtk_ne_reg_read(L3FE_PP_PARSING_STTS_0);
		if(regvalue!=0) PROC_PRINTF("%-40s: 0x%x\n", "L3FE_PP_PARSING_STTS_0_L4ERR", regvalue);
		PROC_PRINT_REG(L3FE_PP_L4_CS_ERR);
		regvalue = rtk_ne_reg_read(L3FE_PP_PARSING_STTS_1);
		if(regvalue!=0) PROC_PRINTF("%-40s: 0x%x\n", "L3FE_PP_PARSING_STTS_1_PKTERR", regvalue);

		PROC_PRINT_REG(L3FE_PE_SOP_CNT);
		PROC_PRINT_REG(L3FE_PE_EOP_CNT);	
		
		regvalue = rtk_ne_reg_read(L3FE_PE_ERR_CNT);
		if(regvalue!=0) PROC_PRINTF("%-40s: sop/eop %d len %d\n", "L3FE_PE_ERR_CNT", (regvalue>>8) & 0xff, regvalue & 0xff);
		
		cntPkt = rtk_ne_reg_read(L3FE_PE_BYTE_CNT1);
		cntPkt = ((cntPkt << 32) | rtk_ne_reg_read(L3FE_PE_BYTE_CNT0));
		if(cntPkt!=0) PROC_PRINTF("%-40s: %llu\n", "L3FE_PE_BYTE_CNT", cntPkt);

		// clear
		rtk_ne_reg_write(0, L3FE_PP_NI_INTF_PKT_CNT0);
		rtk_ne_reg_write(0, L3FE_PP_NI_INTF_PKT_CNT1);
		rtk_ne_reg_write(0, L3FE_PP_PARSING_STTS_0);
		rtk_ne_reg_write(0, L3FE_PP_PARSING_STTS_1);
		rtk_ne_reg_write(0, L3FE_PP_L4_CS_ERR);
		rtk_ne_reg_write(0, L3FE_PE_SOP_CNT);
		rtk_ne_reg_write(0, L3FE_PE_EOP_CNT);
		rtk_ne_reg_write(0, L3FE_PE_ERR_CNT);
		rtk_ne_reg_write(0, L3FE_PE_BYTE_CNT1);
		rtk_ne_reg_write(0, L3FE_PE_BYTE_CNT0);
		
		for (i = 0; i < L3PE_CNTR_DROP_SRC_ENTRY_MAX; i++) {
			if ((ret = aal_l3pe_cntr_drop_src_pkt_get(G3_DEF_DEVID, i, &cntPkt)) != AAL_E_OK) {
				PROC_PRINTF("ERROR! Fail to get l3fe drop count. (counter index=%lu, ret=%d)\n", i, ret);
				continue;
			}
			if(cntPkt != 0) {
				PROC_PRINTF("%-40s: %u\n", CounterDesc[i], cntPkt);
			}
		}
		aal_l3pe_cntr_drop_src_pkt_clear(G3_DEF_DEVID);
	}
	PROC_PRINTF("\n");

	//2 L2TE drop cnt
	PROC_PRINTF("===== "COLOR_Y"L2TE counter"COLOR_NM" ===== (read-and-clear)\n");
	PROC_PRINTF("%-13s  %-13s  %-13s  %-13s  %-13s  %-13s  %-13s\r\n", "TotalPkt", "PolDropPkt", "TailDropPkt", "WredYellow", "WredGreen", "Bypass", "BypassFlow");
	PROC_PRINTF("-----------------------------------------------------------------------------------\r\n");
	{
		memset(&pm_stat_stats, 0, sizeof(pm_stat_stats));
		ret = aal_l2_te_pm_stats_get(G3_DEF_DEVID, &pm_stat_stats);
		if (CA_E_OK != ret) {
			PROC_PRINTF("ERROR! Fail to get l2 te stats counter. (ret=%d)\n", ret);
		}else {
			if(pm_stat_stats.total_cnt!=0) {
				PROC_PRINTF("%-13u  %-13u  %-13u  %-13u  %-13u  %-13u  %-13u\r\n",
					pm_stat_stats.total_cnt, pm_stat_stats.policer_drop_cnt, pm_stat_stats.tail_drop_cnt, pm_stat_stats.wred_yellow_drop_cnt, pm_stat_stats.wred_green_drop_cnt, 
					pm_stat_stats.bypass_cnt, pm_stat_stats.bypass_flow_cnt);
			}
		}
	}

	PROC_PRINTF("\n");

	// l2te dpid
	//PROC_PRINTF("===== "COLOR_Y"L3TE voq  counter"COLOR_NM" ===== (read-and-clear)\n");
	PROC_PRINTF("%-4s %-8s  %-13s  %-13s  %-13s  %-13s\r\n", "DPID", "Alias", "TotalPkt", "TailDropPkt", "WredMarkPkt", "WredUnMarkPkt");
	PROC_PRINTF("-----------------------------------------------------------------------------------\r\n");
	for (i = 0; i < CA_AAL_MAX_PORT_ID; i++) {
		char alias[16] = {0};
		memset(&pm_stats, 0, sizeof(pm_stats));
		ret = aal_l2_te_pm_egress_port_get(G3_DEF_DEVID, i, &pm_stats);
		if (CA_E_OK != ret) {
			PROC_PRINTF("ERROR! Fail to get l2 te port counter. (voq index=%lu, ret=%d)\n", i, ret);
			continue;
		}
		if (0 == pm_stats.total_pkt + pm_stats.td_drop_pkt + pm_stats.wred_mark_pkt + pm_stats.wred_unmark_pkt)
			continue;

		switch(i) {
			case 0 ... 7:
   				sprintf(alias, "%s", "Phy");
				break;
			case 8:
   				sprintf(alias, "%s", "DQ-NI");
				break;
			case 9:
   				sprintf(alias, "%s", "DQ-CPU");
				break;
			case 10:
   				sprintf(alias, "%s", "L3FE-WAN");
				break;
			case 13:
   				sprintf(alias, "%s", "L3FE-LAN");
				break;
			case 11:
   				sprintf(alias, "%s", "MC-ENG");
				break;
			default:
   				sprintf(alias, "%s", "---");
				break;
		}
		

		PROC_PRINTF("%-4u %-8s  %-13u  %-13u  %-13u  %-13u\r\n",
			i, alias, pm_stats.total_pkt, pm_stats.td_drop_pkt, pm_stats.wred_mark_pkt, pm_stats.wred_unmark_pkt);
	}
	PROC_PRINTF("\n");
	
	// l2te voq
	//PROC_PRINTF("===== "COLOR_Y"L2TE voq  counter"COLOR_NM" ===== (read-and-clear)\n");
	PROC_PRINTF("%-4s %-8s  %-13s  %-13s  %-13s  %-13s  %-13s\r\n", "Voq", "Port-Voq", "TotalPkt", "TailDropPkt", "WredMarkPkt", "WredUnMarkPkt", "Max-Buf");
	PROC_PRINTF("-----------------------------------------------------------------------------------\r\n");
	for (i = 0; i <= CA_AAL_MAX_VOQ_ID; i++) {
		memset(&pm_stats, 0, sizeof(pm_stats));
		ret = aal_l2_te_pm_egress_voq_get(G3_DEF_DEVID, i, &pm_stats);
		if (CA_E_OK != ret) {
			PROC_PRINTF("ERROR! Fail to get l2 te voq counter. (voq index=%lu, ret=%d)\n", i, ret);
			continue;
		}
		
		ret = aal_l2_tm_cb_voq_max_buf_get(G3_DEF_DEVID, i, &num16);
		
		if ((0 == pm_stats.total_pkt + pm_stats.td_drop_pkt + pm_stats.wred_mark_pkt + pm_stats.wred_unmark_pkt) && (num16<25))
			continue;


		PROC_PRINTF("%-4u %2u-%-5u  %-13u  %-13u  %-13u  %-13u  %-13u\r\n",
			i, i/8, i%8,pm_stats.total_pkt, pm_stats.td_drop_pkt, pm_stats.wred_mark_pkt, pm_stats.wred_unmark_pkt, num16);
	}
	PROC_PRINTF("\n");
	
	// l2te pol - Flow/AgrFlow/Port/PktType
	//PROC_PRINTF("===== "COLOR_Y"L2TE pol  counter"COLOR_NM" ===== (read-and-clear)\n");
	PROC_PRINTF("%-8s %-4s  %-13s  %-13s  %-13s  %-13s\r\n", "Policer", "Idx", "TotalPkt", "RedPkt(drop)", "YellowPkt", "GreenPkt");
	PROC_PRINTF("-----------------------------------------------------------------------------------\r\n");
#if 0 // removed
	for (i = 0; i < CA_AAL_MAX_FLOW_ID; i++) {
		memset(&pm_pol, 0, sizeof(pm_pol));
		ret = aal_l2_te_pm_policer_flow_get(G3_DEF_DEVID, i, &pm_pol);
		if (CA_E_OK != ret) {
			PROC_PRINTF("ERROR! Fail to get l2 te Flow pol counter. (pol index=%lu, ret=%d)\n", i, ret);
			continue;
		}
		if ((cntPkt = (pm_pol.red_pkt + pm_pol.yellow_pkt + pm_pol.green_pkt)) == 0)
			continue;

		PROC_PRINTF("%-8s %-4u  %-13llu  %-13u  %-13u  %-13u\r\n",
			"Flow", i, cntPkt, pm_pol.red_pkt, pm_pol.yellow_pkt, pm_pol.green_pkt);
	}
#endif 
	for (i = 0; i <= CA_AAL_MAX_AGR_FLOW_ID; i++) {
		memset(&pm_pol, 0, sizeof(pm_pol));
		ret = aal_l2_te_pm_policer_agr_flow_get(G3_DEF_DEVID, i, &pm_pol);
		if (CA_E_OK != ret) {
			PROC_PRINTF("ERROR! Fail to get l2 te AgrFlow pol counter. (pol index=%lu, ret=%d)\n", i, ret);
			continue;
		}
		if ((cntPkt = (pm_pol.red_pkt + pm_pol.yellow_pkt + pm_pol.green_pkt)) == 0)
			continue;

		PROC_PRINTF("%-8s %-4u  %-13llu  %-13u  %-13u  %-13u\r\n",
			"AgrFlow", i, cntPkt, pm_pol.red_pkt, pm_pol.yellow_pkt, pm_pol.green_pkt);
	}
	for (i = 0; i <= CA_AAL_MAX_PORT_ID; i++) {
		memset(&pm_pol, 0, sizeof(pm_pol));
		ret = aal_l2_te_pm_policer_port_get(G3_DEF_DEVID, i, &pm_pol);
		if (CA_E_OK != ret) {
			PROC_PRINTF("ERROR! Fail to get l2 te Port pol counter. (pol index=%lu, ret=%d)\n", i, ret);
			continue;
		}
		if ((cntPkt = (pm_pol.red_pkt + pm_pol.yellow_pkt + pm_pol.green_pkt)) == 0)
			continue;

		PROC_PRINTF("%-8s %-4u  %-13llu  %-13u  %-13u  %-13u\r\n",
			"SrcPort", i, cntPkt, pm_pol.red_pkt, pm_pol.yellow_pkt, pm_pol.green_pkt);
	}
	for (i = 0; i < CA_AAL_POLICER_PKT_TYPE_END; i++) {
		memset(&pm_pol, 0, sizeof(pm_pol));
		ret = aal_l2_te_pm_policer_pkt_type_get(G3_DEF_DEVID, i, &pm_pol);
		if (CA_E_OK != ret) {
			PROC_PRINTF("ERROR! Fail to get l2 te PKTTYPE pol counter. (pol index=%lu, ret=%d)\n", i, ret);
			continue;
		}
		if ((cntPkt = (pm_pol.red_pkt + pm_pol.yellow_pkt + pm_pol.green_pkt)) == 0)
			continue;

		PROC_PRINTF("%-8s %-4u  %-13llu  %-13u  %-13u  %-13u\r\n",
			"PktType", i, cntPkt, pm_pol.red_pkt, pm_pol.yellow_pkt, pm_pol.green_pkt);
	}
	PROC_PRINTF("\n");

	//2 L2TM cnt
	PROC_PRINTF("===== "COLOR_Y"L2TM counter"COLOR_NM" ===== (read-and-clear)\n");
	{	
		PROC_PRINT_REG(L2TM_L2TM_BM_RX_DQ_PCNT);
		PROC_PRINT_REG(L2TM_L2TM_BM_RX_DQ_DPCNT);
#if !defined(CONFIG_FC_G3_G3LITE_SERIES)
		PROC_PRINT_REG(L2TM_L2TM_BM_RX_DQ_ABR_DPCNT);
#endif
		PROC_PRINT_REG(L2TM_L2TM_BM_RX_PCNT);
		PROC_PRINT_REG(L2TM_L2TM_BM_TX_PCNT);
		PROC_PRINT_REG(L2TM_L2TM_BM_SB_DPCNT);
		PROC_PRINT_REG(L2TM_L2TM_BM_HDR_DPCNT);
		PROC_PRINT_REG(L2TM_L2TM_BM_TE_DPCNT);
		PROC_PRINT_REG(L2TM_L2TM_BM_ERR_DPCNT);
		PROC_PRINT_REG(L2TM_L2TM_BM_FC_MIRROR0_DPCNT);
		PROC_PRINT_REG(L2TM_L2TM_BM_FC_MIRROR1_DPCNT);
		PROC_PRINT_REG(L2TM_L2TM_BM_FC_MIRROR2_DPCNT);
		PROC_PRINT_REG(L2TM_L2TM_BM_FC_MIRROR3_DPCNT);
		PROC_PRINT_REG(L2TM_L2TM_BM_RX_DPCNT);
#if !defined(CONFIG_FC_G3_G3LITE_SERIES)
		PROC_PRINT_REG(L2TM_L2TM_BM_RX_ABR_DPCNT);
#endif
		PROC_PRINT_REG(L2TM_L2TM_BM_NOBUF_DPCNT);
	}
	PROC_PRINTF("\n");
	
	//2 L3TE drop cnt
	PROC_PRINTF("===== "COLOR_Y"L3TE counter"COLOR_NM" ===== (read-and-clear)\n");
	PROC_PRINTF("%-13s  %-13s  %-13s  %-13s  %-13s  %-13s  %-13s\r\n", "TotalPkt", "PolDropPkt", "TailDropPkt", "WredYellow", "WredGreen", "Bypass", "BypassFlow");
	PROC_PRINTF("-----------------------------------------------------------------------------------\r\n");
	{
		memset(&l3pm_stat_stats, 0, sizeof(l3pm_stat_stats));
		ret = aal_l3_te_pm_stats_get(G3_DEF_DEVID, &l3pm_stat_stats);
		if (CA_E_OK != ret) {
			PROC_PRINTF("ERROR! Fail to get l2 te stats counter. (ret=%d)\n", ret);
		}else {
			if(l3pm_stat_stats.total_cnt!=0) {
				PROC_PRINTF("%-13u  %-13u  %-13u  %-13u  %-13u  %-13u  %-13u\r\n",
					l3pm_stat_stats.total_cnt, l3pm_stat_stats.policer_drop_cnt, l3pm_stat_stats.tail_drop_cnt, l3pm_stat_stats.wred_yellow_drop_cnt, l3pm_stat_stats.wred_green_drop_cnt, 
					l3pm_stat_stats.bypass_cnt, l3pm_stat_stats.bypass_flow_cnt);
			}
		}
	}
	PROC_PRINTF("\n");


	// l3te dpid
	//PROC_PRINTF("===== "COLOR_Y"L3TE voq  counter"COLOR_NM" ===== (read-and-clear)\n");
	PROC_PRINTF("%-4s %-8s  %-13s  %-13s  %-13s  %-13s\r\n", "DPID", "Alias", "TotalPkt", "TailDropPkt", "WredMarkPkt", "WredUnMarkPkt");
	PROC_PRINTF("-----------------------------------------------------------------------------------\r\n");
	for (i = 0; i <= AAL_L3TE_MAX_PORT_ID; i++) {
		memset(&l3pm_stats, 0, sizeof(l3pm_stats));
		ret = aal_l3_te_pm_egress_port_get(G3_DEF_DEVID, i, &l3pm_stats);
		if (CA_E_OK != ret) {
			PROC_PRINTF("ERROR! Fail to get l3 te port counter. (voq index=%lu, ret=%d)\n", i, ret);
			continue;
		}
		if (0 == l3pm_stats.total_pkt + l3pm_stats.td_drop_pkt + l3pm_stats.wred_mark_pkt + l3pm_stats.wred_unmark_pkt)
			continue;

		PROC_PRINTF("%-4u %s%-4u  %-13u  %-13u  %-13u  %-13u\r\n",
			i, i<8?"cpu ":"ni  ", (i<8)?(i):(i-8), l3pm_stats.total_pkt, l3pm_stats.td_drop_pkt, l3pm_stats.wred_mark_pkt, l3pm_stats.wred_unmark_pkt);
	}
	PROC_PRINTF("\n");


	// l3te voq
	//PROC_PRINTF("===== "COLOR_Y"L3TE voq  counter"COLOR_NM" ===== (read-and-clear)\n");
	PROC_PRINTF("%-4s %-8s  %-13s  %-13s  %-13s  %-13s  %-13s\r\n", "Voq", "Port-Voq", "TotalPkt", "TailDropPkt", "WredMarkPkt", "WredUnMarkPkt", "Max-Buf");
	PROC_PRINTF("-----------------------------------------------------------------------------------\r\n");
	for (i = 0; i <= AAL_L3TE_MAX_VOQ_ID; i++) {
		memset(&l3pm_stats, 0, sizeof(l3pm_stats));
		ret = aal_l3_te_pm_egress_voq_get(G3_DEF_DEVID, i, &l3pm_stats);
		if (CA_E_OK != ret) {
			PROC_PRINTF("ERROR! Fail to get l3 te voq counter. (voq index=%lu, ret=%d)\n", i, ret);
			continue;
		}
		if (0 == l3pm_stats.total_pkt + l3pm_stats.td_drop_pkt + l3pm_stats.wred_mark_pkt + l3pm_stats.wred_unmark_pkt)
			continue;

		ret = aal_l3_te_cb_voq_max_buf_get(G3_DEF_DEVID, i, &num16);

		PROC_PRINTF("%-4u %s%2u-%u  %-13u  %-13u  %-13u  %-13u  %-13u\r\n",
			i, i<64?"cpu ":"ni  ", (i<64)?(i/8):(i/8-8), i%8, l3pm_stats.total_pkt, l3pm_stats.td_drop_pkt, l3pm_stats.wred_mark_pkt, l3pm_stats.wred_unmark_pkt, num16);
	}
	PROC_PRINTF("\n");

	// l3te pol
	//PROC_PRINTF("===== "COLOR_Y"L3TE pol  counter"COLOR_NM" ===== (read-and-clear)\n");
	PROC_PRINTF("%-8s %-4s  %-13s  %-13s  %-13s  %-13s\r\n", "Policer", "Idx", "TotalPkt", "RedPkt(drop)", "YellowPkt", "GreenPkt");
	PROC_PRINTF("-----------------------------------------------------------------------------------\r\n");
	for (i = 0; i <= CA_AAL_L3_MAX_FLOW_ID; i++) {
		memset(&l3pm_pol, 0, sizeof(l3pm_pol));
		ret = aal_l3_te_pm_policer_flow_get(G3_DEF_DEVID, i, &l3pm_pol);
		if (CA_E_OK != ret) {
			PROC_PRINTF("ERROR! Fail to get l3 te pol counter. (pol index=%lu, ret=%d)\n", i, ret);
			continue;
		}
		if ((cntPkt = (l3pm_pol.red_pkt + l3pm_pol.yellow_pkt + l3pm_pol.green_pkt)) == 0)
			continue;

		PROC_PRINTF("%-8s %-4u  %-13llu  %-13u  %-13u  %-13u\r\n",
			"Flow", i, cntPkt, l3pm_pol.red_pkt, l3pm_pol.yellow_pkt, l3pm_pol.green_pkt);
	}
	for (i = 0; i <= CA_AAL_L3_MAX_FLOW2_ID; i++) {
		memset(&l3pm_pol, 0, sizeof(l3pm_pol));
		ret = aal_l3_te_pm_policer_agr_flow_get(G3_DEF_DEVID, i, &l3pm_pol);
		if (CA_E_OK != ret) {
			PROC_PRINTF("ERROR! Fail to get l3 te AgrFlow pol counter. (pol index=%lu, ret=%d)\n", i, ret);
			continue;
		}
		if ((cntPkt = (l3pm_pol.red_pkt + l3pm_pol.yellow_pkt + l3pm_pol.green_pkt)) == 0)
			continue;

		PROC_PRINTF("%-8s %-4u  %-13llu  %-13u  %-13u  %-13u\r\n",
			"Flow2", i, cntPkt, l3pm_pol.red_pkt, l3pm_pol.yellow_pkt, l3pm_pol.green_pkt);
	}
#if !defined(CONFIG_FC_G3_G3LITE_SERIES)
	for (i = 0; i <= CA_AAL_L3_MAX_FLOW3_ID; i++) {
		memset(&l3pm_pol, 0, sizeof(l3pm_pol));
		ret = aal_l3_te_pm_policer_flow3_get(G3_DEF_DEVID, i, &l3pm_pol);
		if (CA_E_OK != ret) {
			PROC_PRINTF("ERROR! Fail to get l3 te Flow3 pol counter. (pol index=%lu, ret=%d)\n", i, ret);
			continue;
		}
		if ((cntPkt = (l3pm_pol.red_pkt + l3pm_pol.yellow_pkt + l3pm_pol.green_pkt)) == 0)
			continue;

		PROC_PRINTF("%-8s %-4u  %-13llu  %-13u  %-13u  %-13u\r\n",
			"Flow3", i, cntPkt, l3pm_pol.red_pkt, l3pm_pol.yellow_pkt, l3pm_pol.green_pkt);
	}
#endif
	for (i = 0; i <= (CA_AAL_L3_MAX_PORT_ID+1); i++) {
		memset(&l3pm_pol, 0, sizeof(l3pm_pol));
		ret = aal_l3_te_pm_policer_port_get(G3_DEF_DEVID, i, &l3pm_pol);
		if (CA_E_OK != ret) {
			PROC_PRINTF("ERROR! Fail to get l3 te Port pol counter. (pol index=%lu, ret=%d)\n", i, ret);
			continue;
		}
		if ((cntPkt = (l3pm_pol.red_pkt + l3pm_pol.yellow_pkt + l3pm_pol.green_pkt)) == 0)
			continue;

		PROC_PRINTF("%-8s %-4u  %-13llu  %-13u  %-13u  %-13u\r\n",
			(i<=CA_AAL_L3_MAX_PORT_ID) ? "SrcPort" : "SrcPortx", i, cntPkt, l3pm_pol.red_pkt, l3pm_pol.yellow_pkt, l3pm_pol.green_pkt);
	}
	for (i = 0; i <= CA_AAL_POLICER_PKT_TYPE_RSV2; i++) {
		memset(&l3pm_pol, 0, sizeof(l3pm_pol));
		ret = aal_l3_te_pm_policer_pkt_type_get(G3_DEF_DEVID, i, &l3pm_pol);
		if (CA_E_OK != ret) {
			PROC_PRINTF("ERROR! Fail to get l3 te PKTTYPE pol counter. (pol index=%lu, ret=%d)\n", i, ret);
			continue;
		}
		if ((cntPkt = (l3pm_pol.red_pkt + l3pm_pol.yellow_pkt + l3pm_pol.green_pkt)) == 0)
			continue;

		PROC_PRINTF("%-8s %-4u  %-13llu  %-13u  %-13u  %-13u\r\n",
			"PktType", i, cntPkt, l3pm_pol.red_pkt, l3pm_pol.yellow_pkt, l3pm_pol.green_pkt);
	}

	PROC_PRINTF("\n");
	
	//2 L3QM cnt 
	// ref: aal_l3qm_dump_rmu_fe_drop_counter
	PROC_PRINTF("===== "COLOR_Y"L3QM counter"COLOR_NM" ===== (read-and-clear)\n");

	rx_pkt_cntr.wrd = rtk_ne_reg_read(QM_QM_RMU0_RX_PKT_CNTR);
	tx_pkt_schedule_cntr.wrd = rtk_ne_reg_read(QM_QM_TX_PKT_CNTR);
	tx_pkt_ni_cntr.wrd = rtk_ne_reg_read(QM_QM_TX_PKT_CNTR_ALL_NI);
	
	if(rx_pkt_cntr.bf.cntr!=0)
		PROC_PRINTF("%-30s = %u\n", "RX_PKT_CNTR (good pkts)", rx_pkt_cntr.bf.cntr);
	if(tx_pkt_schedule_cntr.bf.cntr!=0) {
		PROC_PRINTF("%-30s = %u\n", "TX_PKT_CNTR (scheduled pkts)", tx_pkt_schedule_cntr.bf.cntr);
		PROC_PRINTF("%-30s = %u\n", "TX_PKT_CNTR_NI", tx_pkt_ni_cntr.bf.cntr);
		for(i = 0; i<QM_QM_TX_PKT_CNTR_CPU0_COUNT; i++) {
			tx_pkt_cpu_cntr.wrd = rtk_ne_reg_read(QM_QM_TX_PKT_CNTR_CPU0 + (i*QM_QM_TX_PKT_CNTR_CPU0_STRIDE));
			if(tx_pkt_cpu_cntr.wrd!=0)
				PROC_PRINTF("%s[%d]%-12s = %u\n", "TX_PKT_CNTR_CPU",  i, " ", tx_pkt_cpu_cntr.bf.cntr);
		}
	}

	for(i = 0; i < QM_QM_CFG0_EQ0_COUNT; i++) {
		regvalue = rtk_ne_reg_read(QM_QM_EQ0_BUF_USG_STS + i * 4);
		if(regvalue) PROC_PRINTF("EQ Pool[%02d] rx cnt%-12s = %u\n", i, "", regvalue);
	}
	
	
	int_src.wrd = rtk_ne_reg_read(QM_QM_INT_SRC);
	
	no_buf_drop_info.wrd = rtk_ne_reg_read(QM_QM_RMU0_NO_BUF_DROP_PKT_INFO);
	no_buf_drop_cntr.wrd = rtk_ne_reg_read(QM_QM_RMU0_NO_BUF_DROP_PKT_CNTR);
#if !defined(CONFIG_FC_G3_G3LITE_SERIES)
	drop_cntr.wrd = rtk_ne_reg_read(QM_QM_RMU0_FE_DROP_PKT_CNTR);
	eop_drop_cntr.wrd = rtk_ne_reg_read(QM_QM_RX_EOP_DROP_CNTR);
	rx_len_err_cntr.wrd = rtk_ne_reg_read(QM_QM_RX_LEN_CHK_ERROR_CNTR);
	qm_l2te_tail_drop_cntr.wrd = rtk_ne_reg_read(QM_QM_RX_L2TE_TAIL_DROP_CNTR);
#endif
	
	if(int_src.wrd!= 0) {
		PROC_PRINTF("QM_QM_INT_SRC: 0x%x\n", int_src.wrd);
		PROC_PRINTF(" - rmu0_no_buffer_drop =%d (NO_BUF_DROP)\n", int_src.bf.rmu0_no_buffer_drop_int_src);
		PROC_PRINTF(" - rmu0_check_error =%d\n",	int_src.bf.rmu0_check_error_int_src);
		PROC_PRINTF(" - rmu0_fifo_error =%d, \n", int_src.bf.rmu0_fifo_error_int_src);
		PROC_PRINTF(" - pkt_lenght_error =%d \n",	int_src.bf.pkt_lenght_error_int_src);
		PROC_PRINTF(" - dqm_fe_drop =%d\n", int_src.bf.dqm_fe_drop_int_src);
		PROC_PRINTF(" - sop_eop_error =%d\n", int_src.bf.sop_eop_error_int_src);
	}


	if(no_buf_drop_cntr.bf.cntr!=0) {
		PROC_PRINTF("NO_BUF_DROP_CNTR =%d\n", no_buf_drop_cntr.bf.cntr);
		PROC_PRINTF("eqid=%d, voqid=%d\n", no_buf_drop_info.bf.eqid, no_buf_drop_info.bf.voqid);
	}

#if !defined(CONFIG_FC_G3_G3LITE_SERIES)
	if(drop_cntr.bf.cntr!=0)
		PROC_PRINTF("%-30s = %u\n", "RMU0_FE_DROP_PKT_CNTR", drop_cntr.bf.cntr);

	if(eop_drop_cntr.bf.cntr!=0)
		PROC_PRINTF("%-30s = %u\n", "RX_EOP_DROP_CNTR", eop_drop_cntr.bf.cntr);
	
	if(rx_len_err_cntr.bf.cntr!=0)
		PROC_PRINTF("%-30s = %u\n", "RX_LEN_CHK_ERROR_CNTR", rx_len_err_cntr.bf.cntr);

	if(qm_l2te_tail_drop_cntr.bf.cntr)
		PROC_PRINTF("%-30s = %u\n", "RX_L2TE_TAIL_DROP_CNTR", qm_l2te_tail_drop_cntr.bf.cntr);
#endif

	rtk_ne_reg_write(0xFFFFFFFF, QM_QM_INT_SRC);	// write 1 clear
	
	// enable QM EQ pool counter
	rtk_ne_reg_write(0xFFFF, QM_QM_EQ_USG_CTRL0);
	// reset QM EQ pool counter
	rtk_ne_reg_write(0xFFFF, QM_QM_EQ_USG_CTRL1);
	rtk_ne_reg_write(0x0, QM_QM_EQ_USG_CTRL1);
	
	PROC_PRINTF("\n");

	PROC_PRINTF("===== "COLOR_Y"DMALSO counter"COLOR_NM" =====\n");

	for(i = 0; i < CA_NI_DMA_LSO_VP_NUM; i++)
	{
		for(j = 0; j < CA_NI_DMA_LSO_TXQ_NUM; j++)
		{
			ca_uint32_t access_val = 0, data_val = 0;
			unsigned int tx_cnt;
			int timeout_counter;

			// read VP[i] txq[j] transmit packet counter
			access_val = 1 << 31;
			access_val |= j << 0;	// txq id
			CA_DMA_LSO_REG_WRITE(access_val, DMA_SEC_DMA_LSO_VP_TXQ_PKTCNT_ACCESS + (i * DMA_SEC_DMA_LSO_VP_STRIDE));

			timeout_counter = 0;
			do {
				access_val = CA_DMA_LSO_REG_READ(DMA_SEC_DMA_LSO_VP_TXQ_PKTCNT_ACCESS + (i * DMA_SEC_DMA_LSO_VP_STRIDE));
			} while (((1 << 31) & access_val) && (++timeout_counter < 1000));
			if (timeout_counter >= 1000)
				PROC_PRINTF("VP[%02d] txq[%d]                  = register access failed (read) !\n", i, j);

			data_val = CA_DMA_LSO_REG_READ(DMA_SEC_DMA_LSO_VP_TXQ_PKTCNT_DATA + (i * DMA_SEC_DMA_LSO_VP_STRIDE));
			tx_cnt = data_val & 0xFFFFFF;

			if(tx_cnt)
			{
				PROC_PRINTF("VP[%02d] txq[%d]                  = %d\n", i, j, tx_cnt);
#if 0	// these counters can not be cleared
				// clear VP[i] txq[j] transmit packet counter
				data_val = 0;
				CA_DMA_LSO_REG_WRITE(data_val, DMA_SEC_DMA_LSO_VP_TXQ_PKTCNT_DATA + (i * DMA_SEC_DMA_LSO_VP_STRIDE));

				access_val = 1 << 31;
				access_val |= 1 << 30;	//operation: write
				access_val |= j << 0;	// txq id
				CA_DMA_LSO_REG_WRITE(access_val, DMA_SEC_DMA_LSO_VP_TXQ_PKTCNT_ACCESS + (i * DMA_SEC_DMA_LSO_VP_STRIDE));

				timeout_counter = 0;
				do {
					access_val = CA_DMA_LSO_REG_READ(DMA_SEC_DMA_LSO_VP_TXQ_PKTCNT_ACCESS + (i * DMA_SEC_DMA_LSO_VP_STRIDE));
				} while (((1 << 31) & access_val) && (++timeout_counter < 1000));
				if (timeout_counter >= 1000)
					PROC_PRINTF("VP[%02d] txq[%d]                  = register access failed (write) !\n", i, j);
#endif
			}
		}
	}
	PROC_PRINTF("\n");

	return ret;
}


int dump_dropcount_open(struct inode *inode, struct file *file)
{
	return single_open_size(file, dump_dropcount_show, (void *) file, PAGE_SIZE<<3);
}
ssize_t dump_dropcount_write(struct file *file, const char __user *buffer, size_t count, loff_t *pos)
{
	ca_status_t ret = CA_E_OK;
	int i =0, opcode = 0;
	aal_l2_qm_eq_cfg_t l2qmeq_cfg0, l2qmeq_cfg1;
	aal_l2_tm_cb_free_buf_cnt_t free_buf_cnt_l2;
	aal_l3_te_cb_free_buf_cnt_t free_buf_cnt_l3;
	aal_l2_tm_cb_comb_threshold_t tecbportthresh_l2;
	aal_l2_tm_cb_threshold_t qmschportthresh_l2;
	aal_l3_te_cb_comb_threshold_t tecbportthresh_l3;
	aal_l3_te_cb_threshold_t qmschportthresh_l3;
    	TE_CB_EQ_PROFILE_THRSH0_t  pool_thrsh;
	ca_uint8_t profileid = 0;
	ca_uint32_t reg_off = 0, value = 0;
	int len = (count > 15) ? 15 : count;

	opcode = _proc_pasring_string_to_integer(buffer, len);

	// TM/QM page size & buffer size
	// port/queue threshold(H/L) & port current(free) buffer

	if(opcode == 0){
		rtlglue_printf(COLOR_Y"clear voq max buffer count ...\r\n"COLOR_NM);

		for (i = 0; i <= CA_AAL_MAX_VOQ_ID; i++) {
			ret = aal_l2_tm_cb_voq_max_buf_set(G3_DEF_DEVID, i, 0);
		}
		
		for (i = 0; i <= AAL_L3TE_MAX_VOQ_ID; i++) {
			ret = aal_l3_te_cb_voq_max_buf_set(G3_DEF_DEVID, i, 0);
		}
		
	}
	if(opcode & (1<<0)){
		rtlglue_printf(COLOR_Y"0x1: Port Free Buffer Count and High/Low Threshold ..."COLOR_NM"\r\n");

		ret = aal_l2_qm_eq_glb_free_cnt_get(G3_DEF_DEVID, &value);
		rtlglue_printf("L2TM run-time shared free buffer cnt: %d\r\n", value);

		rtlglue_printf("%-9s  %-6s  %-6s  %-11s  %-11s | %-10s  %-6s  %-6s  %-10s  %-11s\r\n",
			"L2TM-Port", "Pool0", "Pool1", "b.p. Thrsh", "drop Thrsh", "L3QM-Port", "Pool0", "Pool1", "b.p. Thrsh", "drop Thrsh");

		for (i = 0; i < AAL_L3QM_PORT_COUNT; i++) {
			if(i <= CA_AAL_MAX_PORT_ID) {
				// port 0~15
				ret = aal_l2_tm_cb_port_free_buf_cnt_get(G3_DEF_DEVID, i, &free_buf_cnt_l2);	//port_free_buf_cnt counts shred buffers
				ret = aal_l2_tm_cb_port_profile_sel_get(G3_DEF_DEVID, i, &profileid);
				ret = aal_l2_tm_cb_port_threshold_profile_get(G3_DEF_DEVID, profileid, &tecbportthresh_l2);
				ret = aal_l2_tm_cb_deep_q_port_profile_sel_get(G3_DEF_DEVID, i, &profileid);
				ret = aal_l2_tm_cb_deep_q_port_threshold_profile_get(G3_DEF_DEVID, profileid, &qmschportthresh_l2);

				ret = aal_l3_te_cb_port_free_buf_cnt_get(G3_DEF_DEVID, i, &free_buf_cnt_l3);
				ret = aal_l3_te_cb_port_profile_sel_get(G3_DEF_DEVID, i, &profileid);
				ret = aal_l3_te_cb_port_threshold_profile_get(G3_DEF_DEVID, profileid, &tecbportthresh_l3);
				profileid = 0;
				ret = aal_l3_te_cb_dqsch_port_thrsh_profile_sel_get(G3_DEF_DEVID, i, &profileid);				// actually CA didn't implement profile sel, profile index is 0 by default.
				ret = aal_l3_te_cb_dqsch_port_thrsh_profile_get(G3_DEF_DEVID, profileid, &qmschportthresh_l3);	// L3QM only support hi threshold, there is no low threshold in asic design.

				rtlglue_printf("%-9u  %-6u  %s%-6u  %-4u / %-4u  %-4u / %-4u | %-3u%s%02u   %s%-6u  %s%-6u  %-10u  %-4u / %-4u \r\n",
					i, free_buf_cnt_l2.cnt0, free_buf_cnt_l2.cnt1_msb==0?"-":"", free_buf_cnt_l2.cnt1, 
					qmschportthresh_l2.threshold_hi, qmschportthresh_l2.threshold_lo, tecbportthresh_l2.threshold_hi, tecbportthresh_l2.threshold_lo,
					i, (i<CA_AAL_L3_TE_NI_PORT_OFFSET) ? "cpu_" : " ni_",  (i<CA_AAL_L3_TE_NI_PORT_OFFSET) ? i : (i-CA_AAL_L3_TE_NI_PORT_OFFSET), 
					free_buf_cnt_l3.cnt0_msb==0?"-":"", free_buf_cnt_l3.cnt0, free_buf_cnt_l3.cnt1_msb==0?"-":"", free_buf_cnt_l3.cnt1, 
					qmschportthresh_l3.threshold_hi, tecbportthresh_l3.threshold_hi, tecbportthresh_l3.threshold_lo);

			}else {
				// L3QM port 16~31

	
				ret = aal_l3_te_cb_port_free_buf_cnt_get(G3_DEF_DEVID, i, &free_buf_cnt_l3);
				ret = aal_l3_te_cb_port_profile_sel_get(G3_DEF_DEVID, i, &profileid);
				ret = aal_l3_te_cb_port_threshold_profile_get(G3_DEF_DEVID, profileid, &tecbportthresh_l3);
				profileid = 0;
				ret = aal_l3_te_cb_dqsch_port_thrsh_profile_sel_get(G3_DEF_DEVID, i, &profileid);				// actually CA didn't implement profile sel, profile index is 0 by default.
				ret = aal_l3_te_cb_dqsch_port_thrsh_profile_get(G3_DEF_DEVID, profileid, &qmschportthresh_l3);	// L3QM only support hi threshold, there is no low threshold in asic design.

				//profileid = 0;
				//ret = aal_l3_te_cb_dqsch_port_thrsh_profile_sel_get(G3_DEF_DEVID, i, &profileid);				// actually CA didn't implement profile sel, profile index is 0 by default.
				//ret = aal_l3_te_cb_dqsch_port_thrsh_profile_get(G3_DEF_DEVID, profileid, &qmschportthresh_l3);	// L3QM only support hi threshold, there is no low threshold in asic design.

				rtlglue_printf("%-51s | %-3u%s%02u   %s%-6u  %s%-6u  %-10u  %-4u / %-4u \r\n",
					"", i, "pon_",  (i-(CA_AAL_MAX_PORT_ID+1)), 
					free_buf_cnt_l3.cnt0_msb==0?"-":"", free_buf_cnt_l3.cnt0, free_buf_cnt_l3.cnt1_msb==0?"-":"", free_buf_cnt_l3.cnt1, qmschportthresh_l3.threshold_hi, tecbportthresh_l3.threshold_hi, tecbportthresh_l3.threshold_lo);
			}
		}

		rtlglue_printf("-----------------------------------------------------------------------------------\r\n");
	}

	if((opcode & (1<<1)) || (opcode & (1<<2))){
		#define RG_CA_AAL_L3_TE_NI_VOQ_OFFSET ((CA_AAL_MAX_VOQ_ID+1)/2)
		aal_l2_tm_cb_free_buf_cnt_t free_buf_cnt_l2;
		aal_l3_te_cb_free_buf_cnt_t free_buf_cnt_l3;

		if(!(opcode & (1<<2)))
			rtlglue_printf(COLOR_Y"0x2: Voq \"NON-ZERO\" Used Pages and High/Low Threshold ..."COLOR_NM"\r\n");
		else
			rtlglue_printf(COLOR_Y"0x4: Voq \"ALL\"            Used Pages and High/Low Threshold ..."COLOR_NM"\r\n");

		ret = aal_l2_qm_eq_glb_free_cnt_get(G3_DEF_DEVID, &value);
		rtlglue_printf("L2TM run-time shared free buffer cnt: %d\r\n", value);

		rtlglue_printf("%-10s  %-6s  %-6s  %-11s  %-11s | %-10s  %-6s  %-6s  %-10s  %-11s\r\n",
					"L2Port-Voq", "Pool0", "Pool1", "b.p. Thrsh", "drop Thrsh", "L3Port-Voq", "Pool0", "Pool1", "b.p. Thrsh", "drop Thrsh");
		for (i = 0; i <= AAL_L3TE_MAX_VOQ_ID; i++) {
			if(i < RG_CA_AAL_L3_TE_NI_VOQ_OFFSET) {
				// cpu port 0~7
				ret = aal_l2_tm_cb_voq_buf_cnt_get(G3_DEF_DEVID, i, &free_buf_cnt_l2);		// voq_buf_cnt counts shared and private buffers
				ret = aal_l3_te_cb_voq_buf_cnt_get(G3_DEF_DEVID, i, &free_buf_cnt_l3);

				if(!(opcode & (1<<2)) && ((free_buf_cnt_l2.cnt0+free_buf_cnt_l2.cnt1+free_buf_cnt_l3.cnt0+free_buf_cnt_l3.cnt1) == 0))
					continue;

				ret = aal_l2_tm_cb_voq_profile_sel_get(G3_DEF_DEVID, i, &profileid);
				ret = aal_l2_tm_cb_voq_threshold_profile_get(G3_DEF_DEVID, profileid, &tecbportthresh_l2);
				
				ret = aal_l2_tm_cb_deep_q_voq_profile_sel_get(G3_DEF_DEVID, i, &profileid);
				ret = aal_l2_tm_cb_deep_q_voq_threshold_profile_get(G3_DEF_DEVID, profileid, &qmschportthresh_l2);

				ret = aal_l3_te_cb_voq_profile_sel_get(G3_DEF_DEVID, i, &profileid);
				ret = aal_l3_te_cb_voq_threshold_profile_get(G3_DEF_DEVID, profileid, &tecbportthresh_l3);
				
				rtlglue_printf("%2u-%-7u  %-6u  %-6u  %-4u / %-4u  %-4u / %-4u | cpu_%u-%-4u  %-6u  %-6u  %-10s  %-4u / %-4u \r\n",
					i/8, i%8, free_buf_cnt_l2.cnt0, free_buf_cnt_l2.cnt1, qmschportthresh_l2.threshold_hi, qmschportthresh_l2.threshold_lo, tecbportthresh_l2.threshold_hi, tecbportthresh_l2.threshold_lo,
					i/8, i%8, free_buf_cnt_l3.cnt0, free_buf_cnt_l3.cnt1, "N/A", tecbportthresh_l3.threshold_hi, tecbportthresh_l3.threshold_lo);
			}else {
				// others: l2te 8~15 are physical ports;
				//		l3te 0~7 are cpu ports;

				if(i <=CA_AAL_MAX_VOQ_ID)
					ret = aal_l2_tm_cb_voq_buf_cnt_get(G3_DEF_DEVID, i, &free_buf_cnt_l2);

				ret = aal_l3_te_cb_voq_buf_cnt_get(G3_DEF_DEVID, i, &free_buf_cnt_l3);

				if(!(opcode & (1<<2)) && ((free_buf_cnt_l2.cnt0+free_buf_cnt_l2.cnt1+free_buf_cnt_l3.cnt0+free_buf_cnt_l3.cnt1) == 0))
					continue;


				if(i <=CA_AAL_MAX_VOQ_ID) {
					ret = aal_l2_tm_cb_voq_profile_sel_get(G3_DEF_DEVID, i, &profileid);
					ret = aal_l2_tm_cb_voq_threshold_profile_get(G3_DEF_DEVID, profileid, &tecbportthresh_l2);
				
					ret = aal_l2_tm_cb_deep_q_voq_profile_sel_get(G3_DEF_DEVID, i, &profileid);
					ret = aal_l2_tm_cb_deep_q_voq_threshold_profile_get(G3_DEF_DEVID, profileid, &qmschportthresh_l2);
					
					ret = aal_l3_te_cb_voq_profile_sel_get(G3_DEF_DEVID, i, &profileid);
					ret = aal_l3_te_cb_voq_threshold_profile_get(G3_DEF_DEVID, profileid, &tecbportthresh_l3);
				}else {
				
					ret = aal_l3_te_cb_voq_profile_sel_get(G3_DEF_DEVID, i, &profileid);
					ret = aal_l3_te_cb_voq_threshold_profile_get(G3_DEF_DEVID, profileid, &tecbportthresh_l3);
				}

				profileid = 0;
				ret = aal_l3_te_cb_dqsch_voq_thrsh_profile_sel_get(G3_DEF_DEVID, i, &profileid);				// actually CA didn't implement profile sel, profile index is 0 by default.
				ret = aal_l3_te_cb_dqsch_voq_thrsh_profile_get(G3_DEF_DEVID, profileid, &qmschportthresh_l3);	// L3QM only support hi threshold, there is no low threshold in asic design.


				if(i <=CA_AAL_MAX_VOQ_ID) {
					rtlglue_printf("%2u-%-7u  %-6u  %-6u  %-4u / %-4u  %-4u / %-4u | ni_%u-%-5u  %-6u  %-6u  %-10u  %-4u / %-4u \r\n",
						i/8, i%8, free_buf_cnt_l2.cnt0, free_buf_cnt_l2.cnt1, qmschportthresh_l2.threshold_hi, qmschportthresh_l2.threshold_lo, tecbportthresh_l2.threshold_hi, tecbportthresh_l2.threshold_lo,
						(i-RG_CA_AAL_L3_TE_NI_VOQ_OFFSET)/8, i%8, free_buf_cnt_l3.cnt0, free_buf_cnt_l3.cnt1, qmschportthresh_l3.threshold_lo, tecbportthresh_l3.threshold_hi, tecbportthresh_l3.threshold_lo);
				}else {
					rtlglue_printf("%-53s| pon_%02u-%-3u  %-6u  %-6u  %-10u  %-4u / %-4u \r\n",
						"",
						(i-(CA_AAL_MAX_VOQ_ID+1))/8, i%8, free_buf_cnt_l3.cnt0, free_buf_cnt_l3.cnt1, qmschportthresh_l3.threshold_lo, tecbportthresh_l3.threshold_hi, tecbportthresh_l3.threshold_lo);
				}
			}
		}


		rtlglue_printf("-----------------------------------------------------------------------------------\r\n");
	}
	if(opcode & (1<<3)){
		uint32 portidx = 0;
		QM_QM_DEST_PORT0_EQ_CFG_t dest_port_eq_cfg;
		QM_QM_EQ_PROFILE0_t eq_profile;
		QM_QM_CFG1_EQ0_t cfg1_eq0, cfg1_eq1;
		QM_QM_CFG2_EQ0_t cfg2_eq0, cfg2_eq1;

		#define L2TM_PAGE_SIZE 64

		rtlglue_printf(COLOR_Y"0x8: L2TM and L3QM page size and numbers ..."COLOR_NM"\r\n");

		ret = aal_l2_qm_eq_cfg_get(G3_DEF_DEVID, 0, &l2qmeq_cfg0);
		if(l2qmeq_cfg0.eq_ena == FALSE) {
			rtlglue_printf("L2TM Pool0 is Disabled!\r\n");
		}else {

			rtlglue_printf("L2TM Pool0 total buffer %d (priv num %d + shared num %d), %d Bytes per 1 Buffer\r\n\n",
				l2qmeq_cfg0.buff_num * 1024, l2qmeq_cfg0.prvt_buff_num * 16, l2qmeq_cfg0.buff_num * 1024 - l2qmeq_cfg0.prvt_buff_num * 16, L2TM_PAGE_SIZE);
		}

		ret = aal_l2_qm_eq_cfg_get(G3_DEF_DEVID, 1, &l2qmeq_cfg1);
		if(l2qmeq_cfg1.eq_ena == FALSE) {
			rtlglue_printf("L2TM Pool1 is Disabled!\r\n\n");
		}else {

			rtlglue_printf("L2TM Pool1 total buffer %d (priv cnt %d + shared cnt %d), %d Bytes per 1 Buffer\r\n\n",
				l2qmeq_cfg1.buff_num * 1024, l2qmeq_cfg1.prvt_buff_num * 16, l2qmeq_cfg1.buff_num * 1024 - l2qmeq_cfg1.prvt_buff_num * 16, L2TM_PAGE_SIZE);
		}

		rtlglue_printf("%-11s %-10s  %-10s  %-10s  %-10s  %-10s  %-10s  %-10s  %-11s\r\n",
			"L3QM-Port", "EQ_Profile", "Pool0_ID", "Pool1_ID", "Pool0_Num", "Pool0_Size", "Pool1_Num", "Pool1_Size", "Prof_Thrsh");

		for (i = 0; i < AAL_L3QM_PORT_COUNT; i++) {
			
			portidx = i;
			
			reg_off = QM_QM_DEST_PORT0_EQ_CFG + (QM_QM_DEST_PORT0_EQ_CFG_STRIDE * portidx);
			dest_port_eq_cfg.wrd = rtk_ne_reg_read(reg_off);

			reg_off = QM_QM_EQ_PROFILE0 + (QM_QM_EQ_PROFILE0_STRIDE * dest_port_eq_cfg.bf.profile_sel);
			eq_profile.wrd = rtk_ne_reg_read(reg_off);

			reg_off = QM_QM_CFG1_EQ0 + (QM_QM_CFG1_EQ0_STRIDE * eq_profile.bf.eqp0);
			cfg1_eq0.wrd = rtk_ne_reg_read(reg_off);

			reg_off = QM_QM_CFG1_EQ0 + (QM_QM_CFG1_EQ0_STRIDE * eq_profile.bf.eqp1);
			cfg1_eq1.wrd = rtk_ne_reg_read(reg_off);

			reg_off = QM_QM_CFG2_EQ0 + (QM_QM_CFG2_EQ0_STRIDE * eq_profile.bf.eqp0);
			cfg2_eq0.wrd = rtk_ne_reg_read(reg_off);

			reg_off = QM_QM_CFG2_EQ0 + (QM_QM_CFG2_EQ0_STRIDE * eq_profile.bf.eqp1);
			cfg2_eq1.wrd = rtk_ne_reg_read(reg_off);

			
            		// refer to: aal_l3_te_cb_pool_profile_get
			reg_off = TE_CB_EQ_PROFILE_THRSH0 + (TE_CB_EQ_PROFILE_THRSH0_STRIDE * dest_port_eq_cfg.bf.profile_sel);
			pool_thrsh.wrd  = rtk_ne_reg_read(reg_off);

			rtlglue_printf("%-3u%-3s(%02u)  %-10u  %-10u  %-10u  %-10u  %-10u  %-10u  %-10u  %-4u / %-4u \r\n",
				portidx,  portidx<CA_AAL_L3_TE_NI_PORT_OFFSET ? "cpu" : portidx < (CA_AAL_MAX_PORT_ID+1) ? "ni" : "wan", 
					portidx<CA_AAL_L3_TE_NI_PORT_OFFSET? (portidx) : portidx < (CA_AAL_MAX_PORT_ID+1) ? (portidx-CA_AAL_L3_TE_NI_PORT_OFFSET) : (portidx - (CA_AAL_MAX_PORT_ID+1)), 
					dest_port_eq_cfg.bf.profile_sel, eq_profile.bf.eqp0, eq_profile.bf.eqp1,
					cfg1_eq0.bf.total_buffer_num, 64<<cfg2_eq0.bf.buffer_size, cfg1_eq1.bf.total_buffer_num, 64<<cfg2_eq1.bf.buffer_size, pool_thrsh.bf.th1, pool_thrsh.bf.th0);

		}

		rtlglue_printf("-----------------------------------------------------------------------------------\r\n");
	}


	if(opcode & (1<<4)){
		extern ca_uint32_t aal_l3qm_dump_monitor_eq(ca_device_id_t device_id);
		
		rtlglue_printf(COLOR_Y"0x10: QM active and inactive counter ..."COLOR_NM"\r\n");
		
		aal_l3qm_dump_monitor_eq(CA_DEF_DEVID);

		// enable QM counter
		CA_NE_REG_WRITE(0xFFFF, QM_QM_EQ_USG_CTRL0);
		// reset QM counter
		CA_NE_REG_WRITE(0xFFFF, QM_QM_EQ_USG_CTRL1);
		CA_NE_REG_WRITE(0x0, QM_QM_EQ_USG_CTRL1);
		
		rtlglue_printf("-----------------------------------------------------------------------------------\r\n");
	}

	if(opcode & (1<<5)){
		ca_uint32_t regvalue;

		rtlglue_printf(COLOR_Y"0x20: NE module ready signals ..."COLOR_NM"\r\n");
		rtlglue_printf("==================== %s ====================\n", COLOR_Y"NI"COLOR_NM);
		{
			unsigned char toTmRxFifoState = 0, rdy_Tm2NiL3FeQm = 0, rdy_nirx2Qm = 0, rdy_nirx2L3fe = 0, toL2FeRxFifoState = 0;
			unsigned char rdy_niQm2L3fe = 0 , rdy_niWan2L3fe = 0, rdy_niRxrmu2L3fe = 0;
			unsigned char rdy_l3egrMrr_niQm2L3fe = 0, rdy_l3egrMrr_niWan2L3fe = 0, rdy_l3egrMrr_niL2Fe2L3fe = 0;
			unsigned char rdy_ni2TmPort[16] = {0};
			char temp_str[10];
			int idx;
			uint32 bit_pos;

			regvalue = rtk_ne_reg_read(NI_HV_GLB_NIRX_L3QM_STS);
			rtlglue_printf("\t%-30s: \033[1;37;41m0x%08x\033[0m (READ)\n", "NI_HV_GLB_NIRX_L3QM_STS", regvalue);
			bit_pos = 2;
			toTmRxFifoState = (regvalue>>bit_pos)&0x1;
			rtlglue_printf("\t-[%02d]: %u, to TM RXFIFO status, L3FE to TM and L3QM to TM share the same FIFO\n", bit_pos, toTmRxFifoState);
			rtlglue_printf("\t       (FIFO usage %s NI_HV_GLB_RXFIFO_THRESHOLD_MISC_CFG.l3qm_rxfifo_hi[6:0])\n", toTmRxFifoState?"<=":">");
			rtlglue_printf("\t                           %12s -----%c-----> %s\n", "L3FE", toTmRxFifoState?'O':'X', "TM");
			rtlglue_printf("\t                           %12s -----%c-----> %s\n", "QM", toTmRxFifoState?'O':'X', "TM");
			bit_pos = 16;
			rdy_nirx2Qm = (regvalue>>bit_pos)&0x1;
			rtlglue_printf("\t-[%02d]: %u, ready signal for %12s -----%c-----> %s\n", bit_pos, rdy_nirx2Qm, "QM", rdy_nirx2Qm?'O':'X', "NIRX");
			bit_pos = 17;
			rdy_Tm2NiL3FeQm = (regvalue>>bit_pos)&0x1;
			rtlglue_printf("\t-[%02d]: %u, ready signal for %12s -----%c-----> %s\n", bit_pos, rdy_Tm2NiL3FeQm, "NI(L3FE/QM)", rdy_Tm2NiL3FeQm?'O':'X', "TM");

			regvalue = rtk_ne_reg_read(NI_HV_GLB_NITX_STS);
			rtlglue_printf("\t%-30s: \033[1;37;41m0x%08x\033[0m (READ)\n", "NI_HV_GLB_NITX_STS", regvalue);
			for(idx = 0 ; i < 16 ; i++)
			{
				bit_pos = i;
				rdy_ni2TmPort[i] = (regvalue>>bit_pos)&0x1;
				snprintf(temp_str, 10, "TM_Port%d", i);
				rtlglue_printf("\t-[%02d]: %u, ready signal for %12s -----%c-----> %s\n", bit_pos, rdy_ni2TmPort[i], temp_str, rdy_ni2TmPort[i]?'O':'X', "NI");
			}

			regvalue = rtk_ne_reg_read(NI_HV_GLB_NIRX_L3FE_STS);
			rtlglue_printf("\t%-30s: \033[1;37;41m0x%08x\033[0m (READ)\n", "NI_HV_GLB_NIRX_L3FE_STS", regvalue);
			bit_pos = 4;
			rdy_l3egrMrr_niQm2L3fe = (regvalue>>bit_pos)&0x1;
			rtlglue_printf("\t-[%02d]: %u, ready signal for %12s -----%c-----> %s\t(for L3FE egr mirror packet)\n", bit_pos, rdy_l3egrMrr_niQm2L3fe, "L3FE", rdy_l3egrMrr_niQm2L3fe?'O':'X', "NI(QM)");
			bit_pos = 5;
			rdy_l3egrMrr_niWan2L3fe = (regvalue>>bit_pos)&0x1;
			rtlglue_printf("\t-[%02d]: %u, ready signal for %12s -----%c-----> %s\t(for L3FE egr mirror packet)\n", bit_pos, rdy_l3egrMrr_niWan2L3fe, "L3FE", rdy_l3egrMrr_niWan2L3fe?'O':'X', "NI(WAN)");
			bit_pos = 6;
			rdy_l3egrMrr_niL2Fe2L3fe = (regvalue>>bit_pos)&0x1;
			rtlglue_printf("\t-[%02d]: %u, ready signal for %12s -----%c-----> %s\t(for L3FE egr mirror packet)\n", bit_pos, rdy_l3egrMrr_niL2Fe2L3fe, "L3FE", rdy_l3egrMrr_niL2Fe2L3fe?'O':'X', "NI(L2FE)");
			bit_pos = 7;
			rdy_nirx2L3fe = (regvalue>>bit_pos)&0x1;
			rtlglue_printf("\t-[%02d]: %u, ready signal for %12s -----%c-----> %s\n", bit_pos, rdy_nirx2L3fe, "L3FE", rdy_nirx2L3fe?'O':'X', "NIRX");
			bit_pos = 10;
			rdy_niQm2L3fe = (regvalue>>bit_pos)&0x1;
			rtlglue_printf("\t-[%02d]: %u, ready signal for %12s -----%c-----> %s\n", bit_pos, rdy_niQm2L3fe, "L3FE", rdy_niQm2L3fe?'O':'X', "NI(QM)");
			bit_pos = 11;
			rdy_niWan2L3fe = (regvalue>>bit_pos)&0x1;
			rtlglue_printf("\t-[%02d]: %u, ready signal for %12s -----%c-----> %s\n", bit_pos, rdy_niWan2L3fe, "L3FE", rdy_niWan2L3fe?'O':'X', "NI(WAN)");
			bit_pos = 12;
			rdy_niRxrmu2L3fe = (regvalue>>bit_pos)&0x1;
			rtlglue_printf("\t-[%02d]: %u, ready signal for %12s -----%c-----> NIRX (FIFO) ---> RXMUX(SRAM) ---> L2FE\n", bit_pos, rdy_niRxrmu2L3fe, "L3FE", rdy_niRxrmu2L3fe?'O':'X');
			bit_pos = 28;
			toL2FeRxFifoState = (regvalue>>bit_pos)&0x1;
			rtlglue_printf("\t-[%02d]: %u, L3FE to RXMUX/L2FE FIFO status\n", bit_pos, toL2FeRxFifoState);
			rtlglue_printf("\t       (FIFO usage %s NI_HV_GLB_RXFIFO_THRESHOLD_MISC_CFG.l3fe_rxfifo_hi[6:0])\n", toL2FeRxFifoState?"<=":">");
		}

		rtlglue_printf("==================== %s ====================\n", COLOR_Y"L2FE"COLOR_NM);
		{
			unsigned char rdy_l2fe2Ni = 0;
			uint32 bit_pos;
			regvalue = rtk_ne_reg_read(L2FE_PP_NI_INTF_STS);
			rtlglue_printf("\t%-30s: \033[1;37;41m0x%08x\033[0m (READ)\n", "L2FE_PP_NI_INTF_STS", regvalue);
			bit_pos = 0;
			rdy_l2fe2Ni = (regvalue>>bit_pos)&0x1;
			rtlglue_printf("\t-[%02d]: %u, ready signal for %12s -----%c-----> %s\n", bit_pos, rdy_l2fe2Ni, "NI", rdy_l2fe2Ni?'O':'X', "L2FE");
		}

		rtlglue_printf("==================== %s ====================\n", COLOR_Y"L2TM"COLOR_NM);
		{
			unsigned char rdy_l2tm2L2fe = 0;
			uint32 bit_pos;
			regvalue = rtk_ne_reg_read(L2TM_L2TM_BM_STS);
			rtlglue_printf("\t%-30s: \033[1;37;41m0x%08x\033[0m (READ)\n", "L2TM_L2TM_BM_STS", regvalue);
			bit_pos = 1;
			rdy_l2tm2L2fe = (regvalue>>bit_pos)&0x1;
			rtlglue_printf("\t-[%02d]: %u, ready signal for %12s -----%c-----> %s\n", bit_pos, rdy_l2tm2L2fe, "L2FE", rdy_l2tm2L2fe?'O':'X', "L2TM");
		}

		rtlglue_printf("==================== %s ====================\n", COLOR_Y"L3QM"COLOR_NM);
		{
			unsigned char rdy_qm2Nitx = 0, rdy_nirx2Qm = 0, /*rdy_rmuAxiW2Qm = 0, */rdy_rmuAxiR2Qm = 0;
			unsigned char vld_qmNirx = 0, vld_nitxQm = 0;
			uint32 bit_pos;
			regvalue = rtk_ne_reg_read(QM_QM_PHY_PORT_STS);
			rtlglue_printf("\t%-30s: \033[1;37;41m0x%08x\033[0m (READ)\n", "QM_QM_PHY_PORT_STS", regvalue);
			rtlglue_printf("\t-[%2d:%2d]: 0x%02x, nirx_qm_port_rdy[7:0] \"qm_rmu\" module FSM status\n", 7, 0, (regvalue>>0)&0xff);
			rtlglue_printf("\t-[%2d:%2d]: 0x%02x, te_qm_es_ni_ok[7:0]   \"qm_rmu\" module FSM status\n", 15, 8, (regvalue>>8)&0xff);
			rtlglue_printf("\t-[%2d:%2d]: 0x%02x, te_qm_es_cpu_ok[7:0]  \"qm_rmu\" module FSM status\n", 23, 16, (regvalue>>16)&0xff);

			bit_pos = 24;
			rdy_qm2Nitx = (regvalue>>bit_pos)&0x1;
			rtlglue_printf("\t-[%02d]: %u, ready signal for %12s -----%c-----> %s\n", bit_pos, rdy_qm2Nitx, "NITX", rdy_qm2Nitx?'O':'X', "QM");
			bit_pos = 25;
			vld_nitxQm = (regvalue>>bit_pos)&0x1;
			rtlglue_printf("\t-[%02d]: %u, valid signal     %12s -----%s--> %s\n", bit_pos, vld_nitxQm, "NITX", vld_nitxQm?"vld1":"vld0", "QM");
			bit_pos = 26;
			rdy_nirx2Qm = (regvalue>>bit_pos)&0x1;
			rtlglue_printf("\t-[%02d]: %u, ready signal for %12s -----%c-----> %s\n", bit_pos, rdy_nirx2Qm, "QM", rdy_nirx2Qm?'O':'X', "NIRX");
			bit_pos = 27;
			vld_qmNirx = (regvalue>>bit_pos)&0x1;
			rtlglue_printf("\t-[%02d]: %u, valid signal     %12s -----%s--> %s\n", bit_pos, vld_qmNirx, "QM", vld_qmNirx?"vld1":"vld0", "NIRX");
#if 0 // not ready signal, no need to show
			bit_pos = 28;
			rdy_rmuAxiW2Qm = (regvalue>>bit_pos)&0x1;
			rtlglue_printf("\t-[%02d]: %u, if data trans    %12s -----%s-> %s\n", bit_pos, rdy_rmuAxiW2Qm, "QM", rdy_rmuAxiW2Qm?"data-":"empty", "RMU-AXI-W");
#endif
			bit_pos = 29;
			rdy_rmuAxiR2Qm = (regvalue>>bit_pos)&0x1;
			rtlglue_printf("\t-[%02d]: %u, ready signal for %12s -----%c-----> %s (%s)\n", bit_pos, rdy_rmuAxiR2Qm, "RMU-AXI-R", rdy_rmuAxiR2Qm?'O':'X', "QM", rdy_rmuAxiR2Qm?"there is space in QM fifo to receive data":"there is NO space in QM fifo to receive data");
		}

		rtlglue_printf("==================== %s ====================\n", COLOR_Y"L3FE"COLOR_NM);
		{
			unsigned char rdy_nirx2L3fe = 0, rdy_l3fe2Nitx = 0;
			uint32 bit_pos;
			rtk_ne_reg_write(0x000001E0, L3FE_GLB_DBG_IDX);
			rtlglue_printf("\t%-30s: \033[1;37;41m0x%08x\033[0m (WRITE)\n", "L3FE_GLB_DBG_IDX", 0x000001E0);
			regvalue = rtk_ne_reg_read(L3FE_GLB_DBG_DAT);
			rtlglue_printf("\t%-30s: \033[1;37;41m0x%08x\033[0m (READ)\n", "L3FE_GLB_DBG_DAT", regvalue);
			bit_pos = 14;
			rdy_l3fe2Nitx = (regvalue>>bit_pos)&0x1;
			rtlglue_printf("\t-[%02d]: %u, ready signal for %12s -----%c-----> %s\n", bit_pos, rdy_l3fe2Nitx, "NITX", rdy_l3fe2Nitx?'O':'X', "L3FE");
			bit_pos = 30;
			rdy_nirx2L3fe = (regvalue>>bit_pos)&0x1;
			rtlglue_printf("\t-[%02d]: %u, ready signal for %12s -----%c-----> %s\n", bit_pos, rdy_nirx2L3fe, "L3FE", rdy_nirx2L3fe?'O':'X', "NIRX");
		}

		rtlglue_printf("==================== %s ====================\n", COLOR_Y"DMALSO"COLOR_NM);
		rtlglue_printf("\tThe following registers show the FSM status in DMALSO (0: normal)\n");
		regvalue = CA_DMA_LSO_REG_READ(DMA_SEC_DMA_GLB_DMA_LSO_DEBUG0);
		rtlglue_printf("\t%-30s: \033[1;37;41m0x%08x\033[0m (READ)\n", "DMA_SEC_DMA_GLB_DMA_LSO_DEBUG0", regvalue);
		regvalue = CA_DMA_LSO_REG_READ(DMA_SEC_DMA_GLB_DMA_LSO_DEBUG1);
		rtlglue_printf("\t%-30s: \033[1;37;41m0x%08x\033[0m (READ)\n", "DMA_SEC_DMA_GLB_DMA_LSO_DEBUG1", regvalue);
		regvalue = CA_DMA_LSO_REG_READ(DMA_SEC_DMA_GLB_DMA_LSO_DEBUG2);
		rtlglue_printf("\t%-30s: \033[1;37;41m0x%08x\033[0m (READ)\n", "DMA_SEC_DMA_GLB_DMA_LSO_DEBUG2", regvalue);

		rtlglue_printf("-----------------------------------------------------------------------------------\r\n");
	}

	if(opcode & (1<<31)){
		//clear all count without display
		ca_uint32_t regvalue;
		ca_uint16_t num16 = 0;
		aal_l2_fe_drop_source_t l2fedrop;
		aal_l2_te_pm_egress_t pm_stats;
		aal_l2_te_pm_stats_t pm_stat_stats;
		aal_l2_te_pm_policer_t	pm_pol;
		aal_l3_te_pm_egress_t l3pm_stats;
		aal_l3_te_pm_stats_t l3pm_stat_stats;
		aal_l3_te_pm_policer_t l3pm_pol;
		
		QM_QM_INT_SRC_t			int_src;
		QM_QM_RMU0_RX_PKT_CNTR_t	rx_pkt_cntr;
	 	QM_QM_TX_PKT_CNTR_t 		tx_pkt_schedule_cntr;
		QM_QM_TX_PKT_CNTR_ALL_NI_t tx_pkt_ni_cntr;
		QM_QM_TX_PKT_CNTR_CPU0_t tx_pkt_cpu_cntr;
		QM_QM_RMU0_NO_BUF_DROP_PKT_INFO_t	no_buf_drop_info;
		QM_QM_RMU0_NO_BUF_DROP_PKT_CNTR_t	no_buf_drop_cntr;
#if !defined(CONFIG_FC_G3_G3LITE_SERIES)
		QM_QM_RMU0_FE_DROP_PKT_CNTR_t	drop_cntr;
		QM_QM_RX_EOP_DROP_CNTR_t eop_drop_cntr;
		QM_QM_RX_LEN_CHK_ERROR_CNTR_t rx_len_err_cntr;
		QM_QM_RX_L2TE_TAIL_DROP_CNTR_t qm_l2te_tail_drop_cntr;
#endif
		//2 NI drop cnt			
		regvalue = rtk_ne_reg_read(NI_HV_INTPT_RX_PKT_CNT);
		regvalue = rtk_ne_reg_read(NI_HV_INTPT_RX_PKT_CNT+0x40);
		regvalue = rtk_ne_reg_read(NI_HV_INTPT_RX_PKT_CNT+0x80);
		regvalue = rtk_ne_reg_read(NI_HV_INTPT_RX_PKT_CNT+0xc0);
		regvalue = rtk_ne_reg_read(NI_HV_INTPT_TX_PKT_CNT);
		regvalue = rtk_ne_reg_read(NI_HV_INTPT_TX_PKT_CNT+0x40);
		regvalue = rtk_ne_reg_read(NI_HV_INTPT_TX_PKT_CNT+0x80);
		regvalue = rtk_ne_reg_read(NI_HV_INTPT_TX_PKT_CNT+0xc0);
		regvalue = rtk_ne_reg_read(NI_HV_INTPT_RX_PKT_BYTE_HI_CNT);
		regvalue = rtk_ne_reg_read(NI_HV_INTPT_RX_PKT_BYTE_HI_CNT+0x40);
		regvalue = rtk_ne_reg_read(NI_HV_INTPT_TX_PKT_BYTE_HI_CNT);
		regvalue = rtk_ne_reg_read(NI_HV_INTPT_TX_PKT_BYTE_HI_CNT+0x40);
		regvalue = rtk_ne_reg_read(NI_HV_INTPT_RX_PKT_BYTE_LO_CNT);
		regvalue = rtk_ne_reg_read(NI_HV_INTPT_RX_PKT_BYTE_LO_CNT+0x40);
		regvalue = rtk_ne_reg_read(NI_HV_INTPT_TX_PKT_BYTE_LO_CNT);
		regvalue = rtk_ne_reg_read(NI_HV_INTPT_TX_PKT_BYTE_LO_CNT+0x40);
		regvalue = rtk_ne_reg_read(NI_HV_INTPT_RX_MISSING_SOP_EOP_CNT);
		regvalue = rtk_ne_reg_read(NI_HV_INTPT_RX_MISSING_SOP_EOP_CNT+0x40);
		regvalue = rtk_ne_reg_read(NI_HV_INTPT_RX_MISSING_SOP_EOP_CNT+0x80);
		regvalue = rtk_ne_reg_read(NI_HV_INTPT_RX_MISSING_SOP_EOP_CNT+0xc0);
		regvalue = rtk_ne_reg_read(NI_HV_INTPT_RX_SHORT_ERR_CNT);
		regvalue = rtk_ne_reg_read(NI_HV_INTPT_RX_SHORT_ERR_CNT+0x40);
		regvalue = rtk_ne_reg_read(NI_HV_INTPT_RX_SHORT_ERR_CNT+0x80);
		regvalue = rtk_ne_reg_read(NI_HV_INTPT_RX_SHORT_ERR_CNT+0xc0);
		regvalue = rtk_ne_reg_read(NI_HV_INTPT_TX_MISSING_SOP_EOP_CNT);		
		regvalue = rtk_ne_reg_read(NI_HV_INTPT_TX_MISSING_SOP_EOP_CNT+0x40);		
		regvalue = rtk_ne_reg_read(NI_HV_INTPT_TX_MISSING_SOP_EOP_CNT+0x80);		
		regvalue = rtk_ne_reg_read(NI_HV_INTPT_TX_SHORT_ERR_CNT);		
		regvalue = rtk_ne_reg_read(NI_HV_INTPT_TX_SHORT_ERR_CNT+0x40);		
		regvalue = rtk_ne_reg_read(NI_HV_INTPT_TX_SHORT_ERR_CNT+0x80);

		//clear
		rtk_ne_reg_write(0, NI_HV_INTPT_RX_PKT_CNT);
		rtk_ne_reg_write(0, NI_HV_INTPT_RX_PKT_CNT+0x40);
		rtk_ne_reg_write(0, NI_HV_INTPT_RX_PKT_CNT+0x80);
		rtk_ne_reg_write(0, NI_HV_INTPT_RX_PKT_CNT+0xc0);
		rtk_ne_reg_write(0, NI_HV_INTPT_TX_PKT_CNT);
		rtk_ne_reg_write(0, NI_HV_INTPT_TX_PKT_CNT+0x40);
		rtk_ne_reg_write(0, NI_HV_INTPT_TX_PKT_CNT+0x80);
		rtk_ne_reg_write(0, NI_HV_INTPT_TX_PKT_CNT+0xc0);
		rtk_ne_reg_write(0, NI_HV_INTPT_RX_PKT_BYTE_HI_CNT);
		rtk_ne_reg_write(0, NI_HV_INTPT_RX_PKT_BYTE_HI_CNT+0x40);
		rtk_ne_reg_write(0, NI_HV_INTPT_TX_PKT_BYTE_HI_CNT);
		rtk_ne_reg_write(0, NI_HV_INTPT_TX_PKT_BYTE_HI_CNT+0x40);
		rtk_ne_reg_write(0, NI_HV_INTPT_RX_PKT_BYTE_LO_CNT);
		rtk_ne_reg_write(0, NI_HV_INTPT_RX_PKT_BYTE_LO_CNT+0x40);
		rtk_ne_reg_write(0, NI_HV_INTPT_TX_PKT_BYTE_LO_CNT);
		rtk_ne_reg_write(0, NI_HV_INTPT_TX_PKT_BYTE_LO_CNT+0x40);
		rtk_ne_reg_write(0, NI_HV_INTPT_RX_MISSING_SOP_EOP_CNT);
		rtk_ne_reg_write(0, NI_HV_INTPT_RX_MISSING_SOP_EOP_CNT+0x40);
		rtk_ne_reg_write(0, NI_HV_INTPT_RX_MISSING_SOP_EOP_CNT+0x80);
		rtk_ne_reg_write(0, NI_HV_INTPT_RX_MISSING_SOP_EOP_CNT+0xc0);
		rtk_ne_reg_write(0, NI_HV_INTPT_RX_SHORT_ERR_CNT);
		rtk_ne_reg_write(0, NI_HV_INTPT_RX_SHORT_ERR_CNT+0x40);
		rtk_ne_reg_write(0, NI_HV_INTPT_RX_SHORT_ERR_CNT+0x80);
		rtk_ne_reg_write(0, NI_HV_INTPT_RX_SHORT_ERR_CNT+0xc0);
		rtk_ne_reg_write(0, NI_HV_INTPT_TX_MISSING_SOP_EOP_CNT);
		rtk_ne_reg_write(0, NI_HV_INTPT_TX_MISSING_SOP_EOP_CNT+0x40);
		rtk_ne_reg_write(0, NI_HV_INTPT_TX_MISSING_SOP_EOP_CNT+0x80);
		rtk_ne_reg_write(0, NI_HV_INTPT_TX_SHORT_ERR_CNT);
		rtk_ne_reg_write(0, NI_HV_INTPT_TX_SHORT_ERR_CNT+0x40);
		rtk_ne_reg_write(0, NI_HV_INTPT_TX_SHORT_ERR_CNT+0x80);

		//2 L2FE cnt
		regvalue = rtk_ne_reg_read(L2FE_PP_NI_INTF_PKT_CNT);
		regvalue = rtk_ne_reg_read(L3FE_PP_NI_INTF_PKT_CNT0);
		regvalue = rtk_ne_reg_read(L3FE_PP_NI_INTF_PKT_CNT1);
		regvalue = rtk_ne_reg_read(L3FE_PP_PARSING_STTS_0);
		regvalue = rtk_ne_reg_read(L3FE_PP_PARSING_STTS_1);
		regvalue = rtk_ne_reg_read(L3FE_PE_SOP_CNT);
		regvalue = rtk_ne_reg_read(L3FE_PE_EOP_CNT);
		
		// clear
		rtk_ne_reg_write(0, L2FE_PP_NI_INTF_PKT_CNT);
		rtk_ne_reg_write(0, L3FE_PP_NI_INTF_PKT_CNT0);
		rtk_ne_reg_write(0, L3FE_PP_NI_INTF_PKT_CNT1);
		rtk_ne_reg_write(0, L3FE_PP_PARSING_STTS_0);
		rtk_ne_reg_write(0, L3FE_PP_PARSING_STTS_1);
		rtk_ne_reg_write(0, L3FE_PE_SOP_CNT);
		rtk_ne_reg_write(0, L3FE_PE_EOP_CNT);
		
		ret = aal_l2_fe_drop_source_cnt_get(G3_DEF_DEVID, &l2fedrop);

		//2 L3FE cnt
		{
			L3FE_PP_SPCL_PKT_DETECTION_CFG_t l3spcl_cfg;
			uint64 cntPkt;

			l3spcl_cfg.wrd = rtk_ne_reg_read(L3FE_PP_SPCL_PKT_DETECTION_CFG);
			if(l3spcl_cfg.bf.ni2fe_pkt_cnt_wrap_en==0) {
				l3spcl_cfg.bf.ni2fe_pkt_cnt_wrap_en = 1;
				rtk_ne_reg_write(l3spcl_cfg.wrd, L3FE_PP_SPCL_PKT_DETECTION_CFG);
			}
				
			regvalue = rtk_ne_reg_read(L3FE_PP_NI_INTF_PKT_CNT0);
			regvalue = rtk_ne_reg_read(L3FE_PP_NI_INTF_PKT_CNT1);
			regvalue = rtk_ne_reg_read(L3FE_PP_PARSING_STTS_0);
			regvalue = rtk_ne_reg_read(L3FE_PP_PARSING_STTS_1);
			regvalue = rtk_ne_reg_read(L3FE_PP_L4_CS_ERR);
			regvalue = rtk_ne_reg_read(L3FE_PE_SOP_CNT);
			regvalue = rtk_ne_reg_read(L3FE_PE_EOP_CNT);
			regvalue = rtk_ne_reg_read(L3FE_PE_ERR_CNT);
			regvalue = rtk_ne_reg_read(L3FE_PE_BYTE_CNT0);
			regvalue = rtk_ne_reg_read(L3FE_PE_BYTE_CNT1);

			// clear
			rtk_ne_reg_write(0, L3FE_PP_NI_INTF_PKT_CNT0);
			rtk_ne_reg_write(0, L3FE_PP_NI_INTF_PKT_CNT1);
			rtk_ne_reg_write(0, L3FE_PP_PARSING_STTS_0);
			rtk_ne_reg_write(0, L3FE_PP_PARSING_STTS_1);
			rtk_ne_reg_write(0, L3FE_PP_L4_CS_ERR);
			rtk_ne_reg_write(0, L3FE_PE_SOP_CNT);
			rtk_ne_reg_write(0, L3FE_PE_EOP_CNT);
			rtk_ne_reg_write(0, L3FE_PE_ERR_CNT);
			rtk_ne_reg_write(0, L3FE_PE_BYTE_CNT0);
			rtk_ne_reg_write(0, L3FE_PE_BYTE_CNT1);
			
			for (i = 0; i < L3PE_CNTR_DROP_SRC_ENTRY_MAX; i++) {
				ret = aal_l3pe_cntr_drop_src_pkt_get(G3_DEF_DEVID, i, &cntPkt);
			}
			aal_l3pe_cntr_drop_src_pkt_clear(G3_DEF_DEVID);
		}

		//2 L2TE drop cnt
		ret = aal_l2_te_pm_stats_get(G3_DEF_DEVID, &pm_stat_stats);

		// l2te dpid
		for (i = 0; i < CA_AAL_MAX_PORT_ID; i++) {
			ret = aal_l2_te_pm_egress_port_get(G3_DEF_DEVID, i, &pm_stats);
		}
		
		// l2te voq
		for (i = 0; i <= CA_AAL_MAX_VOQ_ID; i++) {
			ret = aal_l2_te_pm_egress_voq_get(G3_DEF_DEVID, i, &pm_stats);
			ret = aal_l2_tm_cb_voq_max_buf_get(G3_DEF_DEVID, i, &num16);
		}
		
		// l2te pol - Flow/AgrFlow/Port/PktType
		for (i = 0; i <= CA_AAL_MAX_AGR_FLOW_ID; i++) {
			ret = aal_l2_te_pm_policer_agr_flow_get(G3_DEF_DEVID, i, &pm_pol);
		}
		for (i = 0; i <= CA_AAL_MAX_PORT_ID; i++) {
			ret = aal_l2_te_pm_policer_port_get(G3_DEF_DEVID, i, &pm_pol);
		}
		for (i = 0; i < CA_AAL_POLICER_PKT_TYPE_END; i++) {
			ret = aal_l2_te_pm_policer_pkt_type_get(G3_DEF_DEVID, i, &pm_pol);
		}

		//2 L2TM cnt
		regvalue = rtk_ne_reg_read(L2TM_L2TM_BM_RX_DQ_PCNT);
		regvalue = rtk_ne_reg_read(L2TM_L2TM_BM_RX_DQ_DPCNT);
#if !defined(CONFIG_FC_G3_G3LITE_SERIES)
		regvalue = rtk_ne_reg_read(L2TM_L2TM_BM_RX_DQ_ABR_DPCNT);
#endif
		regvalue = rtk_ne_reg_read(L2TM_L2TM_BM_RX_PCNT);
		regvalue = rtk_ne_reg_read(L2TM_L2TM_BM_TX_PCNT);
		regvalue = rtk_ne_reg_read(L2TM_L2TM_BM_SB_DPCNT);
		regvalue = rtk_ne_reg_read(L2TM_L2TM_BM_HDR_DPCNT);
		regvalue = rtk_ne_reg_read(L2TM_L2TM_BM_TE_DPCNT);
		regvalue = rtk_ne_reg_read(L2TM_L2TM_BM_ERR_DPCNT);
		regvalue = rtk_ne_reg_read(L2TM_L2TM_BM_FC_MIRROR0_DPCNT);
		regvalue = rtk_ne_reg_read(L2TM_L2TM_BM_FC_MIRROR1_DPCNT);
		regvalue = rtk_ne_reg_read(L2TM_L2TM_BM_FC_MIRROR2_DPCNT);
		regvalue = rtk_ne_reg_read(L2TM_L2TM_BM_FC_MIRROR3_DPCNT);
		regvalue = rtk_ne_reg_read(L2TM_L2TM_BM_RX_DPCNT);
#if !defined(CONFIG_FC_G3_G3LITE_SERIES)
		regvalue = rtk_ne_reg_read(L2TM_L2TM_BM_RX_ABR_DPCNT);
#endif
		regvalue = rtk_ne_reg_read(L2TM_L2TM_BM_NOBUF_DPCNT);
		
		//2 L3TE drop cnt
		ret = aal_l3_te_pm_stats_get(G3_DEF_DEVID, &l3pm_stat_stats);

		// l3te dpid
		for (i = 0; i <= AAL_L3TE_MAX_PORT_ID; i++) {
			ret = aal_l3_te_pm_egress_port_get(G3_DEF_DEVID, i, &l3pm_stats);
		}

		// l3te voq
		for (i = 0; i <= AAL_L3TE_MAX_VOQ_ID; i++) {
			ret = aal_l3_te_pm_egress_voq_get(G3_DEF_DEVID, i, &l3pm_stats);
			ret = aal_l3_te_cb_voq_max_buf_get(G3_DEF_DEVID, i, &num16);
			num16=0;
			ret = aal_l3_te_cb_voq_max_buf_set(G3_DEF_DEVID, i, &num16);
		}

		// l3te pol
		for (i = 0; i <= CA_AAL_L3_MAX_FLOW_ID; i++) {
			ret = aal_l3_te_pm_policer_flow_get(G3_DEF_DEVID, i, &l3pm_pol);
		}
		for (i = 0; i <= CA_AAL_L3_MAX_AGR_FLOW_ID; i++) {
			ret = aal_l3_te_pm_policer_agr_flow_get(G3_DEF_DEVID, i, &l3pm_pol);
		}
#if !defined(CONFIG_FC_G3_G3LITE_SERIES)
		for (i = 0; i <= CA_AAL_L3_MAX_FLOW3_ID; i++) {
			ret = aal_l3_te_pm_policer_flow3_get(G3_DEF_DEVID, i, &l3pm_pol);
		}
#endif
		for (i = 0; i <= (CA_AAL_L3_MAX_PORT_ID+1); i++) {
			ret = aal_l3_te_pm_policer_port_get(G3_DEF_DEVID, i, &l3pm_pol);
		}
		for (i = 0; i <= CA_AAL_POLICER_PKT_TYPE_RSV2; i++) {
			ret = aal_l3_te_pm_policer_pkt_type_get(G3_DEF_DEVID, i, &l3pm_pol);
		}
		
		//2 L3QM cnt 
		// ref: aal_l3qm_dump_rmu_fe_drop_counter
		rx_pkt_cntr.wrd = rtk_ne_reg_read(QM_QM_RMU0_RX_PKT_CNTR);
		tx_pkt_schedule_cntr.wrd = rtk_ne_reg_read(QM_QM_TX_PKT_CNTR);
		tx_pkt_ni_cntr.wrd = rtk_ne_reg_read(QM_QM_TX_PKT_CNTR_ALL_NI);
		
		for(i = 0; i<QM_QM_TX_PKT_CNTR_CPU0_COUNT; i++) {
			tx_pkt_cpu_cntr.wrd = rtk_ne_reg_read(QM_QM_TX_PKT_CNTR_CPU0 + (i*QM_QM_TX_PKT_CNTR_CPU0_STRIDE));
		}
		
		// clear qm counter manually
		rtk_ne_reg_write(0, QM_QM_RMU0_RX_PKT_CNTR);
		rtk_ne_reg_write(0, QM_QM_TX_PKT_CNTR);
		rtk_ne_reg_write(0, QM_QM_TX_PKT_CNTR_ALL_NI);
		for(i = 0; i<QM_QM_TX_PKT_CNTR_CPU0_COUNT; i++) {
			rtk_ne_reg_write(0, (QM_QM_TX_PKT_CNTR_CPU0 + (i*QM_QM_TX_PKT_CNTR_CPU0_STRIDE)));
		}		
		
		rtk_ne_reg_write(0xFFFFFFFF, QM_QM_INT_SRC);	// write 1 clear
		
		no_buf_drop_info.wrd = rtk_ne_reg_read(QM_QM_RMU0_NO_BUF_DROP_PKT_INFO);
		no_buf_drop_cntr.wrd = rtk_ne_reg_read(QM_QM_RMU0_NO_BUF_DROP_PKT_CNTR);
#if !defined(CONFIG_FC_G3_G3LITE_SERIES)
		drop_cntr.wrd = rtk_ne_reg_read(QM_QM_RMU0_FE_DROP_PKT_CNTR);
		eop_drop_cntr.wrd = rtk_ne_reg_read(QM_QM_RX_EOP_DROP_CNTR);
		rx_len_err_cntr.wrd = rtk_ne_reg_read(QM_QM_RX_LEN_CHK_ERROR_CNTR);
		qm_l2te_tail_drop_cntr.wrd = rtk_ne_reg_read(QM_QM_RX_L2TE_TAIL_DROP_CNTR);
#endif
	}

	return count;
}

#if LINUX_VERSION_CODE < KERNEL_VERSION(5,6,0)
static const struct file_operations fops_dropcount __read_mostly = {
	.owner		= THIS_MODULE,
	.open		= dump_dropcount_open,
	.read		= seq_read,
	.write		= dump_dropcount_write,
};
#else
static const struct proc_ops fops_dropcount __read_mostly = {
	.proc_open		= dump_dropcount_open,
	.proc_read		= seq_read,
	.proc_write		= dump_dropcount_write,
};
#endif

static void dump_l2fe_hdr_a(aal_l2_fe_heada_t *hdr)
{
	rtlglue_printf("cpu_flg: %u deep_q: %u\n", hdr->cpu_flag, hdr->deep_q);
	rtlglue_printf("pol_grp_id: 0x%X, pol_id: 0x%03X, pol_en: %u ", hdr->policy_group_id, hdr->policy_id, hdr->policy_ena);
	switch (hdr->policy_ena) {
	case 0: rtlglue_printf("[Disabled]\n"); break;
	case 1: rtlglue_printf("[L2 Enabled]\n"); break;
	case 2: rtlglue_printf("[L3 Enabled]\n"); break;
	case 3: rtlglue_printf("[L2 & L3 Enabled]\n"); break;
	default: rtlglue_printf("[INVALID]\n"); break;
	}

	rtlglue_printf("mark: %u mirror: %u no_drop: %u drop_code: %u\n",
		hdr->marked, hdr->mirror, hdr->no_drop, hdr->drop_code);

	rtlglue_printf("rx_pkt_type: %u ", hdr->rx_packet_type);
	switch (hdr->rx_packet_type) {
	case 0: rtlglue_printf("[Unicast or Disable L2 Learning]\n"); break;
	case 1: rtlglue_printf("[Broadcast]\n"); break;
	case 2: rtlglue_printf("[Multicast]\n"); break;
	case 3: rtlglue_printf("[Unknown Unicast or Enable L2 Learning]\n"); break;
	}

	rtlglue_printf("hdr_type: %u ", hdr->header_type);
	switch (hdr->header_type) {
	case 0: rtlglue_printf("[Generic Unicast HDR]\n"); break;
	case 1: rtlglue_printf("[Multicast HDR, MCGID is valid]\n"); break;
	case 2: rtlglue_printf("[CPU bound packet, MCGID contains L2 learning info]\n"); break;
	case 3: rtlglue_printf("[PTP Packet]\n"); break;
	default: rtlglue_printf("[INVALID]\n"); break;
	}

	rtlglue_printf("mcgid: 0x%02X fe_bypass: %u pkt_size: 0x%04X\n",
		hdr->mc_group_id, hdr->fe_bypass, hdr->packet_size);
	rtlglue_printf("lspid: 0x%02X ldpid: 0x%02X cos: %u\n", hdr->logic_spid, hdr->logic_dpid, hdr->cos);
}

static void dump_l3fe_hdr_a(L3FE_HDR_A_t *hdr)
{
	rtlglue_printf("cpu_flg: %u deep_q: %u\n", hdr->cpu_flg, hdr->deep_q);
	rtlglue_printf("pol_grp_id: 0x%X, pol_id: 0x%03X, pol_en: %u ", hdr->pol_grp_id, hdr->pol_id, hdr->pol_en);
	switch (hdr->pol_en) {
	case 0: rtlglue_printf("[Disabled]\n"); break;
	case 1: rtlglue_printf("[L2 Enabled]\n"); break;
	case 2: rtlglue_printf("[L3 Enabled]\n"); break;
	case 3: rtlglue_printf("[L2 & L3 Enabled]\n"); break;
	default: rtlglue_printf("[INVALID]\n"); break;
	}

	rtlglue_printf("mark: %u mirror: %u no_drop: %u drop_code: %u\n",
		hdr->mark, hdr->mirror, hdr->no_drop, hdr->drop_code);

	rtlglue_printf("rx_pkt_type: %u ", hdr->rx_pkt_type);
	switch (hdr->rx_pkt_type) {
	case 0: rtlglue_printf("[Unicast or Disable L2 Learning]\n"); break;
	case 1: rtlglue_printf("[Broadcast]\n"); break;
	case 2: rtlglue_printf("[Multicast]\n"); break;
	case 3: rtlglue_printf("[Unknown Unicast or Enable L2 Learning]\n"); break;
	}

	rtlglue_printf("hdr_type: %u ", hdr->hdr_type);
	switch (hdr->hdr_type) {
	case 0: rtlglue_printf("[Generic Unicast HDR]\n"); break;
	case 1: rtlglue_printf("[Multicast HDR, MCGID is valid]\n"); break;
	case 2: rtlglue_printf("[CPU bound packet, MCGID contains L2 learning info]\n"); break;
	case 3: rtlglue_printf("[PTP Packet]\n"); break;
	default: rtlglue_printf("[INVALID]\n"); break;
	}

	rtlglue_printf("mcgid: 0x%02X fe_bypass: %u pkt_size: 0x%04X\n",
		hdr->mcgid, hdr->fe_bypass, hdr->pkt_size);
	rtlglue_printf("lspid: 0x%02X ldpid: 0x%02X cos: %u\n", hdr->lspid, hdr->ldpid, hdr->cos);
}

int dump_headera_show(struct seq_file *s, void *v)
{
	ca_status_t ret = CA_E_OK;
	aal_l2_fe_heada_t l2HdrA_before;
	aal_l2_fe_heada_t l2HdrA_after;
	aal_l2_fe_heada_t l2HdrA_tmrxfe;
	aal_l2_fe_heada_t l2HdrA_tmtxni;
	aal_l2_tm_heada_t l2HdrA_tm;
	L3FE_HDR_A_t l3HdrA_before;
	L3FE_HDR_A_t l3HdrA_after;
	L3FE_HDR_A_t l3HdrA_qmrx;
	int i, count;
	uint32_t *val = NULL;
	L3FE_GLB_DBG_IDX_t dbgVal;


	/* Get L2 HDR_A */
	ret = aal_l2_fe_pp_heada_get(G3_DEF_DEVID, &l2HdrA_before);

	/* Get L2 HDR_A */
	ret = aal_l2_fe_pe_heada_get(G3_DEF_DEVID, &l2HdrA_after);

	/* Get L2 TM rx fe HDR_A*/
	ret = aal_l2_tm_bm_rx_fe_hdr_get(G3_DEF_DEVID, &l2HdrA_tm);

	l2HdrA_tmrxfe.heada_hi = l2HdrA_tm.pkt_hdr1;
	l2HdrA_tmrxfe.heada_mid = l2HdrA_tm.pkt_hdr0;
	l2HdrA_tmrxfe.heada_low = 0;
	l2HdrA_tmrxfe.cpu_flag         = (l2HdrA_tm.pkt_hdr1>>31)&1;
    l2HdrA_tmrxfe.deep_q           = (l2HdrA_tm.pkt_hdr1>>30)&1;
    l2HdrA_tmrxfe.policy_ena       = (l2HdrA_tm.pkt_hdr1>>16)&3;
    l2HdrA_tmrxfe.policy_group_id  = (l2HdrA_tm.pkt_hdr1>>27)&7;
    l2HdrA_tmrxfe.policy_id        = (l2HdrA_tm.pkt_hdr1>>18)&0x1ff;
    l2HdrA_tmrxfe.marked           = (l2HdrA_tm.pkt_hdr1>>15)&1;
    l2HdrA_tmrxfe.mirror           = (l2HdrA_tm.pkt_hdr1>>14)&1;
    l2HdrA_tmrxfe.no_drop          = (l2HdrA_tm.pkt_hdr1>>13)&1;
    l2HdrA_tmrxfe.rx_packet_type   = (l2HdrA_tm.pkt_hdr1>>11)&3;
    l2HdrA_tmrxfe.drop_code        = (l2HdrA_tm.pkt_hdr1>>8)&7;
    l2HdrA_tmrxfe.mc_group_id      = (l2HdrA_tm.pkt_hdr1>>0)&0xff;
    l2HdrA_tmrxfe.header_type      = (l2HdrA_tm.pkt_hdr0>>30)&3;
    l2HdrA_tmrxfe.fe_bypass        = (l2HdrA_tm.pkt_hdr0>>29)&1;
    l2HdrA_tmrxfe.packet_size      = (l2HdrA_tm.pkt_hdr0>>15)&0x3fff;
    l2HdrA_tmrxfe.cos              = (l2HdrA_tm.pkt_hdr0>>0)&0x7;
    l2HdrA_tmrxfe.logic_spid       = (l2HdrA_tm.pkt_hdr0>>9)&0x3f;
    l2HdrA_tmrxfe.logic_dpid       = (l2HdrA_tm.pkt_hdr0>>3)&0x3f;

    /* Get L2 TM tx ni HDR_A*/
    ret = aal_l2_tm_bm_tx_ni_hdr_get(G3_DEF_DEVID, &l2HdrA_tm);
    l2HdrA_tmtxni.heada_hi = l2HdrA_tm.pkt_hdr1;
	l2HdrA_tmtxni.heada_mid = l2HdrA_tm.pkt_hdr0;
	l2HdrA_tmtxni.heada_low = 0;
	l2HdrA_tmtxni.cpu_flag         = (l2HdrA_tm.pkt_hdr1>>31)&1;
    l2HdrA_tmtxni.deep_q           = (l2HdrA_tm.pkt_hdr1>>30)&1;
    l2HdrA_tmtxni.policy_ena       = (l2HdrA_tm.pkt_hdr1>>16)&3;
    l2HdrA_tmtxni.policy_group_id  = (l2HdrA_tm.pkt_hdr1>>27)&7;
    l2HdrA_tmtxni.policy_id        = (l2HdrA_tm.pkt_hdr1>>18)&0x1ff;
    l2HdrA_tmtxni.marked           = (l2HdrA_tm.pkt_hdr1>>15)&1;
    l2HdrA_tmtxni.mirror           = (l2HdrA_tm.pkt_hdr1>>14)&1;
    l2HdrA_tmtxni.no_drop          = (l2HdrA_tm.pkt_hdr1>>13)&1;
    l2HdrA_tmtxni.rx_packet_type   = (l2HdrA_tm.pkt_hdr1>>11)&3;
    l2HdrA_tmtxni.drop_code        = (l2HdrA_tm.pkt_hdr1>>8)&7;
    l2HdrA_tmtxni.mc_group_id      = (l2HdrA_tm.pkt_hdr1>>0)&0xff;
    l2HdrA_tmtxni.header_type      = (l2HdrA_tm.pkt_hdr0>>30)&3;
    l2HdrA_tmtxni.fe_bypass        = (l2HdrA_tm.pkt_hdr0>>29)&1;
    l2HdrA_tmtxni.packet_size      = (l2HdrA_tm.pkt_hdr0>>15)&0x3fff;
    l2HdrA_tmtxni.cos              = (l2HdrA_tm.pkt_hdr0>>0)&0x7;
    l2HdrA_tmtxni.logic_spid       = (l2HdrA_tm.pkt_hdr0>>9)&0x3f;
    l2HdrA_tmtxni.logic_dpid       = (l2HdrA_tm.pkt_hdr0>>3)&0x3f;

	/* Get L3 HDR_A Before */
	//ASSERT_EQ((ret = aal_l3fe_pp_header_a_get(&l3HdrA)), CA_E_OK);
	val = (uint32_t *)&l3HdrA_before;
	*val = rtk_ne_reg_read(L3FE_PP_HEADER_A_LOW);
	val++;
	*val = rtk_ne_reg_read(L3FE_PP_HEADER_A_HI);

	/* Get L3 HDR_A After */
	//if ((ret = aal_l3fe_glb_dbg_get(14, &hdr_a, sizeof(hdr_a))) != AAL_E_OK)
	val = (uint32_t *)&l3HdrA_after;
	/* total read count is ceil(size/sizeof(int)) */
	count = (sizeof(L3FE_HDR_A_t) + sizeof(*val) - 1) / sizeof(*val);
	for (i = 0; i < count; i++) {
		/* idx[9:5] is debug vector, idx[4:0] chooses data bit range */
		dbgVal.bf.idx = (DBG_HDR_A_PE << 5) | i;
		rtk_ne_reg_write(dbgVal.wrd, L3FE_GLB_DBG_IDX);
		val[i] = rtk_ne_reg_read(L3FE_GLB_DBG_DAT);
	}

	val = (uint32_t *)&l3HdrA_qmrx;
	*val = rtk_ne_reg_read(QM_QM_RMU0_RX_PACKET_HEADER_INFO0);
	val++;
	*val = rtk_ne_reg_read(QM_QM_RMU0_RX_PACKET_HEADER_INFO1);

	/* Display L2 HDR_A Before */
	rtlglue_printf("---- "COLOR_Y "[L2 HDR_A - PktParser]" COLOR_NM "-------------------------\n");
	rtlglue_printf("hi:0x%x mid:0x%x(0x%x) low:0x%x\n", l2HdrA_before.heada_hi, l2HdrA_before.heada_mid, CA_NE_REG_READ(L2FE_PP_HEADER_A_MID), l2HdrA_before.heada_low);
	dump_l2fe_hdr_a(&l2HdrA_before);

	/* Display L2 HDR_A After */
	rtlglue_printf("---- "COLOR_Y "[L2 HDR_A - PktEditor]" COLOR_NM "--------------------------\n");
	rtlglue_printf("hi:0x%x mid:0x%x low:0x%x\n", l2HdrA_after.heada_hi, l2HdrA_after.heada_mid, l2HdrA_after.heada_low);
	dump_l2fe_hdr_a(&l2HdrA_after);
	
	rtlglue_printf("====================================================\n");

	/* Display L2 TM HDR_A Rx FE */
	rtlglue_printf("---- "COLOR_Y "[L2 HDR_A - TM Rx FE]" COLOR_NM "--------------------------\n");
	rtlglue_printf("hi:0x%x mid:0x%x low:0x%x\n", l2HdrA_tmrxfe.heada_hi, l2HdrA_tmrxfe.heada_mid, l2HdrA_tmrxfe.heada_low);
	dump_l2fe_hdr_a(&l2HdrA_tmrxfe);

	/* Display L2 TM HDR_A Tx NI */
	rtlglue_printf("---- "COLOR_Y "[L2 HDR_A - TM Tx NI]" COLOR_NM "--------------------------\n");
	rtlglue_printf("hi:0x%x mid:0x%x low:0x%x\n", l2HdrA_tmtxni.heada_hi, l2HdrA_tmtxni.heada_mid, l2HdrA_tmtxni.heada_low);
	dump_l2fe_hdr_a(&l2HdrA_tmtxni);

	rtlglue_printf("====================================================\n");

	/* Display L3 HDR_A Before */
	rtlglue_printf("---- "COLOR_Y "[L3 HDR_A - PktParser]" COLOR_NM "--------------------------\n");
	dump_l3fe_hdr_a(&l3HdrA_before);

	/* Display L3 HDR_A After */
	rtlglue_printf("---- "COLOR_Y "[L3 HDR_A - PktEditor]" COLOR_NM "---------------------------\n");
	dump_l3fe_hdr_a(&l3HdrA_after);

	rtlglue_printf("====================================================\n");
	
	/* Display L3QM HDR_A Rx  */
	rtlglue_printf("---- "COLOR_Y "[L3 HDR_A - QM Rx]" COLOR_NM "-----------------------------\n");
	dump_l3fe_hdr_a(&l3HdrA_qmrx);
	
	return ret;
}

int dump_headera_open(struct inode *inode, struct file *file)
{
	return single_open(file, dump_headera_show, (void *) file);
}

#if LINUX_VERSION_CODE < KERNEL_VERSION(5,6,0)
static const struct file_operations fops_headera __read_mostly = {
	.owner		= THIS_MODULE,
	.open		= dump_headera_open,
	.read		= seq_read,
	.write		= NULL,
};
#else
static const struct proc_ops fops_headera __read_mostly = {
	.proc_open		= dump_headera_open,
	.proc_read		= seq_read,
	.proc_write		= NULL,
};
#endif

int dump_l3cls_show(struct seq_file *s, void *v)
{
	ca_status_t ret;
	ca_uint8_t table_id;
	ca_uint16_t start_l3_key = 0, count_l3_key = L3_CLS_KEY_TBL_ENTRY_MAX, start_l3_fib = (L3_CLS_FIB_TBL_ENTRY_MAX-L3_CLS_FIB_TBL_DEF_ENTRY_MAX), count_l3_fib = (L3_CLS_FIB_TBL_DEF_ENTRY_MAX/2);

	table_id = AAL_TABLE_L3_CLS_KEY;
	ret = aal_used_entry_print(table_id, start_l3_key, count_l3_key);
	if (ret != AAL_E_OK) {
		printk(KERN_ERR "ERROR! Fail to dump for table id %lu. (ret=%d)\n", table_id, ret);
	}

	table_id = AAL_TABLE_L3_CLS_FIB;
	ret = aal_used_entry_print(table_id, start_l3_fib, count_l3_fib);
	if (ret != AAL_E_OK) {
		printk(KERN_ERR "ERROR! Fail to dump for table id %lu. (ret=%d)\n", table_id, ret);
	}

	return ret;
}

int dump_l3cls_open(struct inode *inode, struct file *file)
{
	return single_open(file, dump_l3cls_show, (void *) file);
}

#if LINUX_VERSION_CODE < KERNEL_VERSION(5,6,0)
static const struct file_operations fops_l3cls __read_mostly = {
	.owner		= THIS_MODULE,
	.open		= dump_l3cls_open,
	.read		= seq_read,
	.write		= NULL,
};
#else
static const struct proc_ops fops_l3cls __read_mostly = {
	.proc_open		= dump_l3cls_open,
	.proc_read		= seq_read,
	.proc_write		= NULL,
};
#endif

/***************************************************************************
 * init/exit functions
 ***************************************************************************/

int ca_aal_proc_init(void)
{
	proc_aal = proc_mkdir("aal", ca_proc_dir);

	if (proc_create("aal_table", S_IRUGO | S_IWUGO, proc_aal, &fops_aal_table) == NULL) {
		pr_err("Fail to create proc entry aal_table.\n");
		return -ENOMEM;
	}

	if (proc_create("aal_table_sw_cache", S_IRUGO | S_IWUGO, proc_aal, &fops_aal_table_sw_cache) == NULL) {
		pr_err("Fail to create proc entry aal_table_sw_cache.\n");
		return -ENOMEM;
	}

	if (proc_create("aal_debug", S_IRUGO | S_IWUGO, proc_aal, &fops_aal_debug) == NULL) {
		pr_err("Fail to create proc entry aal_debug.\n");
		return -ENOMEM;
	}

	if (SOC_HAS_L3FE()) {
		if (proc_create("l3fe_debug", S_IRUGO | S_IWUGO, proc_aal, &fops_l3fe_debug) == NULL) {
			pr_err("Fail to create proc entry l3fe_debug.\n");
			return -ENOMEM;
		}

		if (proc_create("cntr_rx", S_IRUGO | S_IWUGO, proc_aal, &fops_cntr_rx) == NULL) {
			pr_err("Fail to create proc entry cntr_rx.\n");
			return -ENOMEM;
		}

		if (proc_create("cntr_tx", S_IRUGO | S_IWUGO, proc_aal, &fops_cntr_tx) == NULL) {
			pr_err("Fail to create proc entry cntr_tx.\n");
			return -ENOMEM;
		}

		if (proc_create("cntr_drop", S_IRUGO | S_IWUGO, proc_aal, &fops_cntr_drop) == NULL) {
			pr_err("Fail to create proc entry cntr_drop.\n");
			return -ENOMEM;
		}

		if (proc_create("dslite_6rd", S_IRUGO | S_IWUGO, proc_aal, &fops_dslite_6rd) == NULL) {
			pr_err("Fail to create proc entry dslite_6rd.\n");
			return -ENOMEM;
		}

		if (proc_create("bypass_l3fe", S_IRUGO | S_IWUGO, proc_aal, &fops_bypass_l3fe) == NULL) {
			pr_err("Fail to create proc entry bypass_l3fe.\n");
			return -ENOMEM;
		}

		if (proc_create("dropcount", S_IRUGO | S_IWUGO, proc_aal, &fops_dropcount) == NULL) {
			pr_err("Fail to create proc entry droupcount.\n");
			return -ENOMEM;
		}
		if (proc_create("headera", S_IRUGO | S_IWUGO, proc_aal, &fops_headera) == NULL) {
			pr_err("Fail to create proc entry headera.\n");
			return -ENOMEM;
		}
		if (proc_create("l3cls", S_IRUGO | S_IWUGO, proc_aal, &fops_l3cls) == NULL) {
			pr_err("Fail to create proc entry l3cls.\n");
			return -ENOMEM;
		}
			
	}

	if (proc_create("l3qm_debug", S_IRUGO | S_IWUGO, proc_aal, &fops_l3qm_debug) == NULL) {
		pr_err("Fail to create proc entry l3qm_debug.\n");
		return -ENOMEM;
	}

	if (proc_create("l3te_debug", S_IRUGO | S_IWUGO, proc_aal, &fops_l3te_debug) == NULL) {
		pr_err("Fail to create proc entry l3te_debug.\n");
		return -ENOMEM;
	}

	if (proc_create("ni_debug", S_IRUGO | S_IWUGO, proc_aal, &fops_ni_debug) == NULL) {
		pr_err("Fail to create proc entry ni_debug.\n");
		return -ENOMEM;
	}

	return 0;
}

void ca_aal_proc_exit(void)
{
	remove_proc_entry("aal_debug", proc_aal);
	remove_proc_entry("l3te_debug", proc_aal);
	proc_remove(proc_aal);
}


#ifdef __KERNEL__
EXPORT_SYMBOL(dump_headera_show);
EXPORT_SYMBOL(dump_dropcount_show);
EXPORT_SYMBOL(dump_dropcount_write);
EXPORT_SYMBOL(aal_debug_set);
EXPORT_SYMBOL(l3fe_debug_dump_hdr_i);
EXPORT_SYMBOL(l3fe_debug_dump_hdr_inner_ip);
#endif
