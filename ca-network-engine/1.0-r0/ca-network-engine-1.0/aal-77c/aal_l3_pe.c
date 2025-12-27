#include <generated/ca_ne_autoconf.h>
#include <linux/spinlock.h>
#include <linux/in.h>
#include <linux/in6.h>
#include <net/ipv6.h>
#include "ca_types.h"
#include "aal_common.h"
#include "aal_table.h"
#include "aal_l3_pe.h"
#include "aal_l3fe.h"
#include "osal_common.h"
#include "ca_aal_proc.h"


#define TABLE_TRY_TIMEOUT	1000

//static aal_table_t l3pe_sixrd_tbl;
//static aal_table_t l3pe_dsl_tbl;
static aal_table_t l3pe_dual_content_tbl;
static aal_table_t l3pe_dual_control_tbl;
static aal_table_t l3pe_dual_fmr_tbl;

/***************************************************************************
 * PPPoE encapsulation
 ***************************************************************************/

static DEFINE_SPINLOCK(l3pe_pppoe_prot_lock);

/* Set the PPPoE encapsulation: code, version, type.
 *   ver_type[7:4]: version
 *   ver_type[3:0]: type
 */
int aal_l3pe_pppoe_cfg_set(unsigned char code, unsigned char ver_type)
{
	L3FE_PE_PPPOE_CFG_t val;

	val.bf.pppoe_code = code;
	val.bf.sess_ver_type = ver_type;
	CA_NE_REG_WRITE(val.wrd, L3FE_PE_PPPOE_CFG);

	return AAL_E_OK;
}

/* Get the PPPoE encapsulation: code, version, type.
 *   ver_type[7:4]: version
 *   ver_type[3:0]: type
 */
int aal_l3pe_pppoe_cfg_get(unsigned char *code, unsigned char *ver_type)
{
	L3FE_PE_PPPOE_CFG_t val;

	if ((code == NULL) || (ver_type == NULL)) return AAL_E_NULLPTR;

	val.wrd = CA_NE_REG_READ(L3FE_PE_PPPOE_CFG);
	*code = val.bf.pppoe_code;
	*ver_type = val.bf.sess_ver_type;

	return AAL_E_OK;
}

/* Set the IPv4 protocol for PPPoE encapsulation */
int aal_l3pe_pppoe_ipv4_prot_set(unsigned short prot)
{
	L3FE_PE_PPPOE_PROT_CFG_t val;

	spin_lock(&l3pe_pppoe_prot_lock);

	val.wrd = CA_NE_REG_READ(L3FE_PE_PPPOE_PROT_CFG);
	val.bf.ipv4_protocol = prot;
	CA_NE_REG_WRITE(val.wrd, L3FE_PE_PPPOE_PROT_CFG);

	spin_unlock(&l3pe_pppoe_prot_lock);

	return AAL_E_OK;
}

/* Get the IPv4 protocol for PPPoE encapsulation */
int aal_l3pe_pppoe_ipv4_prot_get(unsigned short *prot)
{
	L3FE_PE_PPPOE_PROT_CFG_t val;

	if (prot == NULL) return AAL_E_NULLPTR;

	spin_lock(&l3pe_pppoe_prot_lock);

	val.wrd = CA_NE_REG_READ(L3FE_PE_PPPOE_PROT_CFG);
	*prot = val.bf.ipv4_protocol;

	spin_unlock(&l3pe_pppoe_prot_lock);

	return AAL_E_OK;
}

/* Set the IPv6 protocol for PPPoE encapsulation */
int aal_l3pe_pppoe_ipv6_prot_set(unsigned short prot)
{
	L3FE_PE_PPPOE_PROT_CFG_t val;

	spin_lock(&l3pe_pppoe_prot_lock);

	val.wrd = CA_NE_REG_READ(L3FE_PE_PPPOE_PROT_CFG);
	val.bf.ipv6_protocol = prot;
	CA_NE_REG_WRITE(val.wrd, L3FE_PE_PPPOE_PROT_CFG);

	spin_unlock(&l3pe_pppoe_prot_lock);

	return AAL_E_OK;
}

/* Get the IPv6 protocol for PPPoE encapsulation */
int aal_l3pe_pppoe_ipv6_prot_get(unsigned short *prot)
{
	L3FE_PE_PPPOE_PROT_CFG_t val;

	if (prot == NULL) return AAL_E_NULLPTR;

	spin_lock(&l3pe_pppoe_prot_lock);

	val.wrd = CA_NE_REG_READ(L3FE_PE_PPPOE_PROT_CFG);
	*prot = val.bf.ipv6_protocol;

	spin_unlock(&l3pe_pppoe_prot_lock);

	return AAL_E_OK;
}

/***************************************************************************
 * PE configuration
 ***************************************************************************/

#if 0 // 8277C new design
int aal_l3pe_dsl_tbl_clear(void)
{
	L3FE_PE_DSL_CLR_t val;

	val.bf.clear = 1;
	CA_NE_REG_WRITE(val.wrd, L3FE_PE_DSL_CLR);

	return AAL_E_OK;
}

int aal_l3pe_6rd_tbl_clear(void)
{
	L3FE_PE_XRD_CLR_t val;

	val.bf.clear = 1;
	CA_NE_REG_WRITE(val.wrd, L3FE_PE_XRD_CLR);

	return AAL_E_OK;
}
#endif

int aal_l3pe_pe_stomp_crc_set(bool mode)
{
	L3FE_PE_PE_CFG_t val;

	val.wrd = CA_NE_REG_READ(L3FE_PE_PE_CFG);
	val.bf.stomp_crc = (mode) ? 1 : 0;
	CA_NE_REG_WRITE(val.wrd, L3FE_PE_PE_CFG);

	return AAL_E_OK;
}

int aal_l3pe_pe_stomp_crc_get(bool *mode)
{
	L3FE_PE_PE_CFG_t val;

	if (mode == NULL) return AAL_E_NULLPTR;

	val.wrd = CA_NE_REG_READ(L3FE_PE_PE_CFG);
	*mode = (val.bf.stomp_crc == 1) ? true : false;

	return AAL_E_OK;
}

int aal_l3pe_pe_bypass_crc_set(bool mode)
{
	L3FE_PE_PE_CFG_t val;

	val.wrd = CA_NE_REG_READ(L3FE_PE_PE_CFG);
	val.bf.bypass_crc_update = (mode) ? 1 : 0;
	CA_NE_REG_WRITE(val.wrd, L3FE_PE_PE_CFG);

	return AAL_E_OK;
}

int aal_l3pe_pe_bypass_crc_get(bool *mode)
{
	L3FE_PE_PE_CFG_t val;

	if (mode == NULL) return AAL_E_NULLPTR;

	val.wrd = CA_NE_REG_READ(L3FE_PE_PE_CFG);
	*mode = (val.bf.bypass_crc_update == 1) ? true : false;

	return AAL_E_OK;
}

int aal_l3pe_pe_ignore_tqm_fe_rdy_set(bool mode)
{
	L3FE_PE_PE_CFG_t val;

	val.wrd = CA_NE_REG_READ(L3FE_PE_PE_CFG);
	val.bf.ignore_tqm_fe_rdy = (mode) ? 1 : 0;
	CA_NE_REG_WRITE(val.wrd, L3FE_PE_PE_CFG);

	return AAL_E_OK;
}

int aal_l3pe_pe_ignore_tqm_fe_rdy_get(bool *mode)
{
	L3FE_PE_PE_CFG_t val;

	if (mode == NULL) return AAL_E_NULLPTR;

	val.wrd = CA_NE_REG_READ(L3FE_PE_PE_CFG);
	*mode = (val.bf.ignore_tqm_fe_rdy == 1) ? true : false;

	return AAL_E_OK;
}

int aal_l3pe_pe_gemid_map_get(bool *mode)
{
	L3FE_PE_PE_CFG_t val;

	if (mode == NULL) return AAL_E_NULLPTR;

	val.wrd = CA_NE_REG_READ(L3FE_PE_PE_CFG);
	*mode = (val.bf.gemid_map == 1) ? true : false;

	return AAL_E_OK;
}

int aal_l3pe_pe_gemid_map_set(bool mode)
{
	L3FE_PE_PE_CFG_t val;

	val.wrd = CA_NE_REG_READ(L3FE_PE_PE_CFG);
	val.bf.gemid_map = (mode) ? 1 : 0;
	CA_NE_REG_WRITE(val.wrd, L3FE_PE_PE_CFG);

	return AAL_E_OK;
}

int aal_l3pe_pe_ldpid_base_get(ca_uint32_t        *ldpid_base)
{
	L3FE_PE_PE_CFG_t val;

	if (ldpid_base == NULL) return AAL_E_NULLPTR;

	val.wrd = CA_NE_REG_READ(L3FE_PE_PE_CFG);
	*ldpid_base = val.bf.ldpid_base;

	return AAL_E_OK;
}

int aal_l3pe_pe_ldpid_base_set(ca_uint32_t        ldpid_base)
{
	L3FE_PE_PE_CFG_t val;

	val.wrd = CA_NE_REG_READ(L3FE_PE_PE_CFG);
	val.bf.ldpid_base = ldpid_base;
	CA_NE_REG_WRITE(val.wrd, L3FE_PE_PE_CFG);

	return AAL_E_OK;
}
int aal_l3pe_pe_mtu_failed_ldpid_set(ca_uint32_t ldpid)
{
	L3FE_PE_PE_CFG_t val;

	val.wrd = CA_NE_REG_READ(L3FE_PE_PE_CFG);
	val.bf.mtu_fail_ldpid = ldpid;
	CA_NE_REG_WRITE(val.wrd, L3FE_PE_PE_CFG);

	return AAL_E_OK;
}

int aal_l3pe_pe_mtu_failed_ldpid_get(ca_uint32_t *ldpid)
{
	L3FE_PE_PE_CFG_t val;

	if (ldpid == NULL) return AAL_E_NULLPTR;

	val.wrd = CA_NE_REG_READ(L3FE_PE_PE_CFG);
	*ldpid = val.bf.mtu_fail_ldpid;

	return AAL_E_OK;
}
int aal_l3pe_pe_mtu_failed_cos_set(ca_uint32_t cos)
{
	L3FE_PE_PE_CFG_t val;

	val.wrd = CA_NE_REG_READ(L3FE_PE_PE_CFG);
	val.bf.mtu_fail_cos = cos;
	CA_NE_REG_WRITE(val.wrd, L3FE_PE_PE_CFG);

	return AAL_E_OK;
}

int aal_l3pe_pe_mtu_failed_cos_get(ca_uint32_t *cos)
{
	L3FE_PE_PE_CFG_t val;

	if (cos == NULL) return AAL_E_NULLPTR;

	val.wrd = CA_NE_REG_READ(L3FE_PE_PE_CFG);
	*cos = val.bf.mtu_fail_cos;

	return AAL_E_OK;
}
int aal_l3pe_pe_pad_ctrl_set(ca_uint32_t pad_ctrl)
{
	L3FE_PE_PE_CFG_t val;

	val.wrd = CA_NE_REG_READ(L3FE_PE_PE_CFG);
	val.bf.pad_ctrl = pad_ctrl;
	CA_NE_REG_WRITE(val.wrd, L3FE_PE_PE_CFG);

	return AAL_E_OK;
}

int aal_l3pe_pe_pad_ctrl_get(ca_uint32_t *pad_ctrl)
{
	L3FE_PE_PE_CFG_t val;

	if (pad_ctrl == NULL) return AAL_E_NULLPTR;

	val.wrd = CA_NE_REG_READ(L3FE_PE_PE_CFG);
	*pad_ctrl = val.bf.pad_ctrl;

	return AAL_E_OK;
}
EXPORT_SYMBOL(aal_l3pe_pe_mtu_failed_ldpid_set);
EXPORT_SYMBOL(aal_l3pe_pe_mtu_failed_ldpid_get);
EXPORT_SYMBOL(aal_l3pe_pe_mtu_failed_cos_set);
EXPORT_SYMBOL(aal_l3pe_pe_mtu_failed_cos_get);
EXPORT_SYMBOL(aal_l3pe_pe_pad_ctrl_set);
EXPORT_SYMBOL(aal_l3pe_pe_pad_ctrl_get);




/***************************************************************************
 * MTU
 ***************************************************************************/

#define NUM_MTU_ENTRY	16
#define MAX_MTU_SIZE	0x3FFF

/* Set MTU size for MTU size encoding.
 * The HW reg can store NUM_MTU_ENTRY MTUs. HDR_I.ip_mtu_enc[1:0] decides to use which MTU.
 *   idx: MTU index to be set.
 *   mtu: MTU size, 14 bits.
 */
int aal_l3pe_mtu_size_set(unsigned int idx, unsigned int mtu)
{
	L3FE_PE_MTU_SIZE_0_t val;

	if (idx >= NUM_MTU_ENTRY) return AAL_E_OUTRANGE;
	if (mtu > MAX_MTU_SIZE) return AAL_E_INVALID;

	switch (idx) {
	case 0:
		val.wrd = CA_NE_REG_READ(L3FE_PE_MTU_SIZE_0);
		val.bf.mtu_0 = mtu;
		CA_NE_REG_WRITE(val.wrd, L3FE_PE_MTU_SIZE_0);
		break;

	case 1:
		val.wrd = CA_NE_REG_READ(L3FE_PE_MTU_SIZE_0);
		val.bf.mtu_1 = mtu;
		CA_NE_REG_WRITE(val.wrd, L3FE_PE_MTU_SIZE_0);
		break;

	case 2:
		val.wrd = CA_NE_REG_READ(L3FE_PE_MTU_SIZE_1);
		val.bf.mtu_0 = mtu;
		CA_NE_REG_WRITE(val.wrd, L3FE_PE_MTU_SIZE_1);
		break;

	case 3:
		val.wrd = CA_NE_REG_READ(L3FE_PE_MTU_SIZE_1);
		val.bf.mtu_1 = mtu;
		CA_NE_REG_WRITE(val.wrd, L3FE_PE_MTU_SIZE_1);
		break;

	case 4:
		val.wrd = CA_NE_REG_READ(L3FE_PE_MTU_SIZE_2);
		val.bf.mtu_0 = mtu;
		CA_NE_REG_WRITE(val.wrd, L3FE_PE_MTU_SIZE_2);
		break;

	case 5:
		val.wrd = CA_NE_REG_READ(L3FE_PE_MTU_SIZE_2);
		val.bf.mtu_1 = mtu;
		CA_NE_REG_WRITE(val.wrd, L3FE_PE_MTU_SIZE_2);
		break;

	case 6:
		val.wrd = CA_NE_REG_READ(L3FE_PE_MTU_SIZE_3);
		val.bf.mtu_0 = mtu;
		CA_NE_REG_WRITE(val.wrd, L3FE_PE_MTU_SIZE_3);
		break;

	case 7:
		val.wrd = CA_NE_REG_READ(L3FE_PE_MTU_SIZE_3);
		val.bf.mtu_1 = mtu;
		CA_NE_REG_WRITE(val.wrd, L3FE_PE_MTU_SIZE_3);
		break;

	case 8:
		val.wrd = CA_NE_REG_READ(L3FE_PE_MTU_SIZE_4);
		val.bf.mtu_0 = mtu;
		CA_NE_REG_WRITE(val.wrd, L3FE_PE_MTU_SIZE_4);
		break;

	case 9:
		val.wrd = CA_NE_REG_READ(L3FE_PE_MTU_SIZE_4);
		val.bf.mtu_1 = mtu;
		CA_NE_REG_WRITE(val.wrd, L3FE_PE_MTU_SIZE_4);
		break;

	case 10:
		val.wrd = CA_NE_REG_READ(L3FE_PE_MTU_SIZE_5);
		val.bf.mtu_0 = mtu;
		CA_NE_REG_WRITE(val.wrd, L3FE_PE_MTU_SIZE_5);
		break;

	case 11:
		val.wrd = CA_NE_REG_READ(L3FE_PE_MTU_SIZE_5);
		val.bf.mtu_1 = mtu;
		CA_NE_REG_WRITE(val.wrd, L3FE_PE_MTU_SIZE_5);
		break;

	case 12:
		val.wrd = CA_NE_REG_READ(L3FE_PE_MTU_SIZE_6);
		val.bf.mtu_0 = mtu;
		CA_NE_REG_WRITE(val.wrd, L3FE_PE_MTU_SIZE_6);
		break;

	case 13:
		val.wrd = CA_NE_REG_READ(L3FE_PE_MTU_SIZE_6);
		val.bf.mtu_1 = mtu;
		CA_NE_REG_WRITE(val.wrd, L3FE_PE_MTU_SIZE_6);
		break;

	case 14:
		val.wrd = CA_NE_REG_READ(L3FE_PE_MTU_SIZE_7);
		val.bf.mtu_0 = mtu;
		CA_NE_REG_WRITE(val.wrd, L3FE_PE_MTU_SIZE_7);
		break;

	case 15:
		val.wrd = CA_NE_REG_READ(L3FE_PE_MTU_SIZE_7);
		val.bf.mtu_1 = mtu;
		CA_NE_REG_WRITE(val.wrd, L3FE_PE_MTU_SIZE_7);
		break;

	default:
		return AAL_E_OUTRANGE;
	}

	return AAL_E_OK;
}

/* Get MTU size for MTU size encoding.
 * The HW reg can store NUM_MTU_ENTRY MTUs. HDR_I.ip_mtu_enc[1:0] decides to use which MTU.
 *   idx: MTU index to be set.
 *   mtu: MTU size, 14 bits.
 */
int aal_l3pe_mtu_size_get(unsigned int idx, unsigned int *mtu)
{
	L3FE_PE_MTU_SIZE_0_t val;

	if (idx >= NUM_MTU_ENTRY) return AAL_E_OUTRANGE;
	if (mtu == NULL) return AAL_E_NULLPTR;

	switch (idx) {
	case 0:
		val.wrd = CA_NE_REG_READ(L3FE_PE_MTU_SIZE_0);
		*mtu = val.bf.mtu_0;
		break;

	case 1:
		val.wrd = CA_NE_REG_READ(L3FE_PE_MTU_SIZE_0);
		*mtu = val.bf.mtu_1;
		break;

	case 2:
		val.wrd = CA_NE_REG_READ(L3FE_PE_MTU_SIZE_1);
		*mtu = val.bf.mtu_0;
		break;

	case 3:
		val.wrd = CA_NE_REG_READ(L3FE_PE_MTU_SIZE_1);
		*mtu = val.bf.mtu_1;
		break;

	case 4:
		val.wrd = CA_NE_REG_READ(L3FE_PE_MTU_SIZE_2);
		*mtu = val.bf.mtu_0;
		break;

	case 5:
		val.wrd = CA_NE_REG_READ(L3FE_PE_MTU_SIZE_2);
		*mtu = val.bf.mtu_1;
		break;

	case 6:
		val.wrd = CA_NE_REG_READ(L3FE_PE_MTU_SIZE_3);
		*mtu = val.bf.mtu_0;
		break;

	case 7:
		val.wrd = CA_NE_REG_READ(L3FE_PE_MTU_SIZE_3);
		*mtu = val.bf.mtu_1;
		break;

	case 8:
		val.wrd = CA_NE_REG_READ(L3FE_PE_MTU_SIZE_4);
		*mtu = val.bf.mtu_0;
		break;

	case 9:
		val.wrd = CA_NE_REG_READ(L3FE_PE_MTU_SIZE_4);
		*mtu = val.bf.mtu_1;
		break;

	case 10:
		val.wrd = CA_NE_REG_READ(L3FE_PE_MTU_SIZE_5);
		*mtu = val.bf.mtu_0;
		break;

	case 11:
		val.wrd = CA_NE_REG_READ(L3FE_PE_MTU_SIZE_5);
		*mtu = val.bf.mtu_1;
		break;

	case 12:
		val.wrd = CA_NE_REG_READ(L3FE_PE_MTU_SIZE_6);
		*mtu = val.bf.mtu_0;
		break;

	case 13:
		val.wrd = CA_NE_REG_READ(L3FE_PE_MTU_SIZE_6);
		*mtu = val.bf.mtu_1;
		break;

	case 14:
		val.wrd = CA_NE_REG_READ(L3FE_PE_MTU_SIZE_7);
		*mtu = val.bf.mtu_0;
		break;

	case 15:
		val.wrd = CA_NE_REG_READ(L3FE_PE_MTU_SIZE_7);
		*mtu = val.bf.mtu_1;
		break;

	default:
		return AAL_E_OUTRANGE;
	}

	return AAL_E_OK;
}
EXPORT_SYMBOL(aal_l3pe_mtu_size_get);

struct mtu_mgnt {
	unsigned int mtu_size;
	unsigned int ref_cnt;
};

static struct mtu_mgnt mtu_table[NUM_MTU_ENTRY];
static ca_uint aal_mtu_lock;

static int aal_l3pe_mtu_size_mgnt(void)
{
	int i;

	ca_spin_lock_init(&aal_mtu_lock, SPINLOCK_CMN);

	for (i = 0; i < NUM_MTU_ENTRY; i++) {
		mtu_table[i].mtu_size = 0;
		mtu_table[i].ref_cnt = 0;

		aal_l3pe_mtu_size_set(i, mtu_table[i].mtu_size);
	}

	return 0;
}

int aal_l3pe_mtu_size_add(unsigned int mtu, unsigned int *idx)
{
	int i, ret = AAL_E_TBLFULL;

	if (mtu > MAX_MTU_SIZE)
		return AAL_E_INVALID;

	ca_spin_lock(aal_mtu_lock);

	for (i = 0; i < NUM_MTU_ENTRY; i++) {
		if (mtu_table[i].mtu_size == mtu) {
			mtu_table[i].ref_cnt++;
			*idx = i;
			ret = AAL_E_OK;
			break;
		} else if ((mtu_table[i].mtu_size != mtu) &&
		           (mtu_table[i].ref_cnt == 0)) {
			mtu_table[i].mtu_size = mtu;
			mtu_table[i].ref_cnt++;
			aal_l3pe_mtu_size_set(i, mtu);
			*idx = i;
			ret = AAL_E_OK;
			break;
		}
	}

	ca_spin_unlock(aal_mtu_lock);

	return ret;
}

int aal_l3pe_mtu_size_del(unsigned int idx)
{
	int ret;

	ca_spin_lock(aal_mtu_lock);

	if (mtu_table[idx].ref_cnt > 0) {
		mtu_table[idx].ref_cnt--;

		if (mtu_table[idx].ref_cnt == 0) {
			aal_l3pe_mtu_size_set(idx, 0);
			mtu_table[idx].mtu_size = 0;
		}

		ret = AAL_E_OK;
	} else {
		ret = AAL_E_ENTRYNOTFOUND;
	}

	ca_spin_unlock(aal_mtu_lock);

	return ret;
}

int aal_l3pe_mtu_size_lookup(unsigned int mtu, unsigned int *idx)
{
	int ret = AAL_E_ENTRYNOTFOUND;
	int i;

	if (idx == NULL)
		return AAL_E_NULLPTR;

	ca_spin_lock(aal_mtu_lock);
	for (i = 0; i < NUM_MTU_ENTRY; i++) {
		if ((mtu_table[i].mtu_size == mtu) && (mtu_table[i].ref_cnt > 0)) {
			*idx = i;
			ret = AAL_E_OK;
			break;
		}
	}
	ca_spin_unlock(aal_mtu_lock);

	return ret;
}

/***************************************************************************
 * Mirror
 ***************************************************************************/

/* Set for Mirror (CPU COPY FIFO)
 *   ldpid: set to HDR_A.ldpid
 *   cos: set to HDR_A.cos
 *   fifo_high_thold: high threshold of CPU COPY FIFO
 *   fifo_low_thold: low threshold of CPU COPY FIFO
 */
int aal_l3pe_mirror_set(unsigned int ldpid, unsigned int cos, unsigned int fifo_high_thold, unsigned int fifo_low_thold)
{
	L3FE_PE_MIRROR_CFG_t val;

	val.bf.mirr_ldpid = ldpid;
	val.bf.mirr_cos = cos;
	val.bf.mirr_fifo_high_threshold = fifo_high_thold;
	CA_NE_REG_WRITE(val.wrd, L3FE_PE_MIRROR_CFG);

	return AAL_E_OK;
}

/* Set mirror length, max 11 bits */
int aal_l3pe_mirror_len_set(unsigned int len)
{
	L3FE_PE_MIRROR_LEN_CFG_t val;

	val.bf.mirr_len = len;
	CA_NE_REG_WRITE(val.wrd, L3FE_PE_MIRROR_LEN_CFG);

	return AAL_E_OK;
}

/***************************************************************************
 * L3 PE DUAL HDR REGISTER
 ***************************************************************************/

int aal_l3pe_gre_ack_set(unsigned int idx, unsigned int gre_ack)
{
	L3FE_PE_GRE_ACK0__t val;

	if (idx >= L3PE_DUAL_HDR_GRE_ACK_MAX) return AAL_E_OUTRANGE;

	val.bf.val = gre_ack;
	CA_NE_REG_WRITE(val.wrd, L3FE_PE_GRE_ACK0_ + (idx<<2));

	return AAL_E_OK;
}

int aal_l3pe_gre_ack_get(unsigned int idx, unsigned int *gre_ack)
{
	L3FE_PE_GRE_ACK0__t val;

	if (idx >= L3PE_DUAL_HDR_GRE_ACK_MAX) return AAL_E_OUTRANGE;
	if (gre_ack == NULL) return AAL_E_NULLPTR;

	val.wrd = CA_NE_REG_READ(L3FE_PE_GRE_ACK0_ + (idx<<2));
	*gre_ack = val.bf.val;

	return AAL_E_OK;
}

int aal_l3pe_gre_seq_set(unsigned int idx, unsigned int gre_seq)
{
	L3FE_PE_GRE_SEQ0__t val;

	if (idx >= L3PE_DUAL_HDR_GRE_SEQ_MAX) return AAL_E_OUTRANGE;

	val.bf.val = gre_seq;
	CA_NE_REG_WRITE(val.wrd, L3FE_PE_GRE_SEQ0_ + (idx<<2));

	return AAL_E_OK;
}

int aal_l3pe_gre_seq_get(unsigned int idx, unsigned int *gre_seq)
{
	L3FE_PE_GRE_SEQ0__t val;

	if (idx >= L3PE_DUAL_HDR_GRE_SEQ_MAX) return AAL_E_OUTRANGE;
	if (gre_seq == NULL) return AAL_E_NULLPTR;

	val.wrd = CA_NE_REG_READ(L3FE_PE_GRE_SEQ0_ + (idx<<2));
	*gre_seq = val.bf.val;

	return AAL_E_OK;
}

int aal_l3pe_ipv4_id_set(unsigned int idx, unsigned short ipv4_id)
{
	L3FE_PE_IP4_ID0__t val;

	if (idx >= L3PE_DUAL_HDR_IPV4_ID_MAX) return AAL_E_OUTRANGE;

	val.bf.val = ipv4_id;
	CA_NE_REG_WRITE(val.wrd, L3FE_PE_IP4_ID0_ + (idx<<2));

	return AAL_E_OK;
}

int aal_l3pe_ipv4_id_get(unsigned int idx, unsigned short *ipv4_id)
{
	L3FE_PE_IP4_ID0__t val;

	if (idx >= L3PE_DUAL_HDR_IPV4_ID_MAX) return AAL_E_OUTRANGE;
	if (ipv4_id == NULL) return AAL_E_NULLPTR;

	val.wrd = CA_NE_REG_READ(L3FE_PE_IP4_ID0_ + (idx<<2));
	*ipv4_id = val.bf.val;

	return AAL_E_OK;
}

int aal_l3pe_vxlan_hash1_sport_range_set(unsigned short min_sport, unsigned short max_sport)
{
	L3FE_PE_VXLAN_HASH1_t val;

	val.bf.min_sport = min_sport;
	val.bf.max_sport = max_sport;
	CA_NE_REG_WRITE(val.wrd, L3FE_PE_VXLAN_HASH1);

	return AAL_E_OK;
}
int aal_l3pe_vxlan_hash1_sport_range_get(unsigned short *min_sport, unsigned short *max_sport)
{
	L3FE_PE_VXLAN_HASH1_t val;

	if (min_sport==NULL || max_sport==NULL) return AAL_E_NULLPTR;
	
	val.wrd = CA_NE_REG_READ(L3FE_PE_VXLAN_HASH1);
	*min_sport = val.bf.min_sport;
	*max_sport = val.bf.max_sport;

	return AAL_E_OK;
}
int aal_l3pe_vxlan_hash2_ptn_set(l3pe_vxlan_hash2Ptn_t ptnType, unsigned int code)
{
	switch(ptnType)
	{
		case L3PE_VXLAN_HASH2_PTN_SPORT:
		{
			L3FE_PE_VXLAN_HASH2_SPORT_t val;

			val.bf.ptn = code;
			val.bf.rsrvd1 = 0;
			CA_NE_REG_WRITE(val.wrd, L3FE_PE_VXLAN_HASH2_SPORT);
		}
			break;
		case L3PE_VXLAN_HASH2_PTN_DPORT:
		{
			L3FE_PE_VXLAN_HASH2_DPORT_t val;

			val.bf.ptn = code;
			val.bf.rsrvd1 = 0;
			CA_NE_REG_WRITE(val.wrd, L3FE_PE_VXLAN_HASH2_DPORT);
		}	
			break;
		case L3PE_VXLAN_HASH2_PTN_SIP:
		{
			L3FE_PE_VXLAN_HASH2_SIP_t val;

			val.bf.ptn = code;
			val.bf.rsrvd1 = 0;
			CA_NE_REG_WRITE(val.wrd, L3FE_PE_VXLAN_HASH2_SIP);
		}	
			break;
		case L3PE_VXLAN_HASH2_PTN_DIP:
		{
			L3FE_PE_VXLAN_HASH2_DIP_t val;

			val.bf.ptn = code;
			val.bf.rsrvd1 = 0;
			CA_NE_REG_WRITE(val.wrd, L3FE_PE_VXLAN_HASH2_DIP);
		}		
			break;	
		default:
			break;
	}
	
	return AAL_E_OK;
}
int aal_l3pe_vxlan_hash2_ptn_get(l3pe_vxlan_hash2Ptn_t ptnType, unsigned int *code)
{
	if (code==NULL) return AAL_E_NULLPTR;

	switch(ptnType)
	{
		case L3PE_VXLAN_HASH2_PTN_SPORT:
		{
			L3FE_PE_VXLAN_HASH2_SPORT_t val;

			val.wrd = CA_NE_REG_READ(L3FE_PE_VXLAN_HASH2_SPORT);
			*code = val.bf.ptn;
		}
			break;
		case L3PE_VXLAN_HASH2_PTN_DPORT:
		{
			L3FE_PE_VXLAN_HASH2_DPORT_t val;

			val.wrd = CA_NE_REG_READ(L3FE_PE_VXLAN_HASH2_DPORT);
			*code = val.bf.ptn;
		}
			break;
		case L3PE_VXLAN_HASH2_PTN_SIP:
		{
			L3FE_PE_VXLAN_HASH2_SIP_t val;

			val.wrd = CA_NE_REG_READ(L3FE_PE_VXLAN_HASH2_SIP);
			*code = val.bf.ptn;
		}
			break;
		case L3PE_VXLAN_HASH2_PTN_DIP:
		{
			L3FE_PE_VXLAN_HASH2_DIP_t val;

			val.wrd = CA_NE_REG_READ(L3FE_PE_VXLAN_HASH2_DIP);
			*code = val.bf.ptn;
		}
			break;	
		default:
			break;
	}
	
	return AAL_E_OK;
}

EXPORT_SYMBOL(aal_l3pe_gre_ack_set);
EXPORT_SYMBOL(aal_l3pe_gre_ack_get);
EXPORT_SYMBOL(aal_l3pe_gre_seq_set);
EXPORT_SYMBOL(aal_l3pe_gre_seq_get);
EXPORT_SYMBOL(aal_l3pe_ipv4_id_set);
EXPORT_SYMBOL(aal_l3pe_ipv4_id_get);
EXPORT_SYMBOL(aal_l3pe_vxlan_hash1_sport_range_set);
EXPORT_SYMBOL(aal_l3pe_vxlan_hash1_sport_range_get);
EXPORT_SYMBOL(aal_l3pe_vxlan_hash2_ptn_set);
EXPORT_SYMBOL(aal_l3pe_vxlan_hash2_ptn_get);


/***************************************************************************
 * L3 PE DUAL CONTENT TABLE
 ***************************************************************************/

int aal_pe_dual_content_entry_add (
CA_IN	unsigned int		idx,
CA_IN	l3pe_dual_tbl_entry_t *dual_buff_entry)
{
	unsigned int *pData;
	_l3pe_dual_tbl_entry_t entry;

	if (dual_buff_entry == NULL)
		return AAL_E_NULLPTR;
	
	pData = (unsigned int *)&dual_buff_entry->buff[0];
	entry.data15 = htonl(pData[0]);
	entry.data14 = htonl(pData[1]);
	entry.data13 = htonl(pData[2]);
	entry.data12 = htonl(pData[3]);
	entry.data11 = htonl(pData[4]);
	entry.data10 = htonl(pData[5]);
	entry.data9 = htonl(pData[6]);
	entry.data8 = htonl(pData[7]);
	entry.data7 = htonl(pData[8]);
	entry.data6 = htonl(pData[9]);
	entry.data5 = htonl(pData[10]);
	entry.data4 = htonl(pData[11]);
	entry.data3 = htonl(pData[12]);
	entry.data2 = htonl(pData[13]);
	entry.data1 = htonl(pData[14]);
	entry.data0 = htonl(pData[15]);

	return __l3pe_dual_tbl_entry_add_by_idx(&entry, idx);
}

int aal_pe_dual_content_entry_del (
CA_IN	unsigned int		idx)
{
	return __l3pe_dual_tbl_entry_del(idx);
}

int aal_pe_dual_content_entry_get (
CA_IN	unsigned int		idx,
CA_OUT	l3pe_dual_tbl_entry_t *dual_buff_entry)
{
	int ret;
	unsigned int *pData;
	_l3pe_dual_tbl_entry_t entry;

	if (dual_buff_entry == NULL)
		return AAL_E_NULLPTR;

	ret = __l3pe_dual_tbl_entry_get_by_idx(idx, &entry);
	pData = (unsigned int *)&dual_buff_entry->buff[0];
	pData[0] = ntohl(entry.data15);
	pData[1] = ntohl(entry.data14);
	pData[2] = ntohl(entry.data13);
	pData[3] = ntohl(entry.data12);
	pData[4] = ntohl(entry.data11);
	pData[5] = ntohl(entry.data10);
	pData[6] = ntohl(entry.data9);
	pData[7] = ntohl(entry.data8);
	pData[8] = ntohl(entry.data7);
	pData[9] = ntohl(entry.data6);
	pData[10] = ntohl(entry.data5);
	pData[11] = ntohl(entry.data4);
	pData[12] = ntohl(entry.data3);
	pData[13] = ntohl(entry.data2);
	pData[14] = ntohl(entry.data1);
	pData[15] = ntohl(entry.data0);
	
	return ret;
}

int aal_pe_dual_content_table_flush(void)
{
	return __l3pe_dual_tbl_table_flush();
}

static DEFINE_SPINLOCK(l3pe_dual_cfg_lock);

/* Clear the entry with given index and table */
int __l3pe_dual_hw_entry_clear(aal_table_t *table, unsigned int idx)
{
	int i;
	uint32_t val = 0;
	ca_device_id_t device_id;

	if (table == NULL || table->entry == NULL) return AAL_E_TBLNOTEXIST;
	if (idx >= table->max_entry) return AAL_E_OUTRANGE;

	device_id = (table->table_id < __AAL_TABLE_8279_START__) ? 0 : 1;

	/* write the value to the specific data registers */
	for (i = 0; i < table->data_reg_num ; i++)
		ca_ne_reg_write(device_id, table->table_id==AAL_TABLE_L3PE_DUAL_FMR_TBL?0xFFFFFFFF:0, table->access_reg + ((table->data_reg_num - i) << 2));

	/* start the write access (prepare access register) */
	val |= 1 << 30;		/* set rbw to write */
	val |= 1 << 31;		/* set access to start */
	switch(table->table_id)
	{
		case AAL_TABLE_L3PE_DUAL_CONTENT_TBL:
			val |= (idx&0xf);
			break;
		case AAL_TABLE_L3PE_DUAL_CONTROL_TBL:
			val |= (0x1<<4);
			val |= (idx&0xf);
			break;
		case AAL_TABLE_L3PE_DUAL_FMR_TBL:
			val |= (0x2<<4);
			val |= (idx&0x7);
			break;
		default:
			val = 0;
			break;
	}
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

int __l3pe_dual_hw_entry_set(aal_table_t *table, unsigned int idx)
{
	int i;
	uint32_t val = 0;
	unsigned int *ptr;
	ca_device_id_t device_id;

	if (table == NULL || table->entry == NULL) return AAL_E_TBLNOTEXIST;
	if (idx >= table->max_entry) return AAL_E_OUTRANGE;
	if (table->entry[idx].data == NULL) return AAL_E_NULLPTR;

	device_id = (table->table_id < __AAL_TABLE_8279_START__) ? 0 : 1;

	ptr = table->entry[idx].data;
	/* write the value to the specific data registers */
	for (i = 0; i < table->data_reg_num ; i++)
		ca_ne_reg_write(device_id, ptr[i], table->access_reg + ((table->data_reg_num - i) << 2));

	/* start the write access (prepare access register) */
	val |= 1 << 30;		/* set rbw to write */
	val |= 1 << 31;		/* set access to start */
	switch(table->table_id)
	{
		case AAL_TABLE_L3PE_DUAL_CONTENT_TBL:
			val |= (idx&0xf);
			break;
		case AAL_TABLE_L3PE_DUAL_CONTROL_TBL:
			val |= (0x1<<4);
			val |= (idx&0xf);
			break;
		case AAL_TABLE_L3PE_DUAL_FMR_TBL:
			val |= (0x2<<4);
			val |= (idx&0x7);
			break;
		default:
			val = 0;
			break;
	}
	ca_ne_reg_write(device_id, val, table->access_reg);

	/* wait write complete */
	i = 0;
	do {
		val = ca_ne_reg_read(device_id, table->access_reg);
	} while (((1 << 31) & val) && (++i < TABLE_TRY_TIMEOUT));
	if (i >= TABLE_TRY_TIMEOUT)
		return AAL_E_ACCESSINCOMP;	/* ACCESS can't complete */

	return AAL_E_OK;
} /* hw_entry_set */

/* Get the value from HW table entry with given index and table type */
int __l3pe_dual_hw_entry_get(aal_table_t *table, unsigned int idx, void *data)
{
	int i;
	uint32_t val = 0;
	unsigned int *ptr;
	ca_device_id_t device_id;

	if (table == NULL || table->entry == NULL) return AAL_E_TBLNOTEXIST;
	if (idx >= table->max_entry) return AAL_E_OUTRANGE;
	if (data == NULL) return AAL_E_NULLPTR;

	device_id = (table->table_id < __AAL_TABLE_8279_START__) ? 0 : 1;

	ptr = data;

	/* start the write access (prepare access register) */
	val |= 0 << 30;		/* set rbw to read */
	val |= 1 << 31;		/* set access to start */
	switch(table->table_id)
	{
		case AAL_TABLE_L3PE_DUAL_CONTENT_TBL:
			val |= (idx&0xf);
			break;
		case AAL_TABLE_L3PE_DUAL_CONTROL_TBL:
			val |= (0x1<<4);
			val |= (idx&0xf);
			break;
		case AAL_TABLE_L3PE_DUAL_FMR_TBL:
			val |= (0x2<<4);
			val |= (idx&0x7);
			break;
		default:
			val = 0;
			break;
	}
	ca_ne_reg_write(device_id, val, table->access_reg);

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


int __l3pe_dual_tbl_entry_add(void *entry, unsigned int *rslt_idx)
{
	return generic_entry_add(&l3pe_dual_content_tbl, entry, rslt_idx);
}

int __l3pe_dual_tbl_entry_add_by_idx(void *entry, unsigned int idx)
{
	return generic_entry_add_by_idx(&l3pe_dual_content_tbl, entry, idx);
}

int __l3pe_dual_tbl_entry_del(unsigned int idx)
{
	return generic_entry_del(&l3pe_dual_content_tbl, idx);
}

int __l3pe_dual_tbl_entry_set(unsigned int idx, void *entry)
{
	return generic_entry_set(&l3pe_dual_content_tbl, idx, entry);
}

int __l3pe_dual_tbl_entry_get(void *entry, unsigned int *rslt_idx)
{
	return generic_entry_get(&l3pe_dual_content_tbl, entry, rslt_idx);
}

int __l3pe_dual_tbl_entry_get_by_idx(unsigned int idx, void *entry)
{
	return generic_entry_get_by_idx(&l3pe_dual_content_tbl, idx, entry);
}

int __l3pe_dual_tbl_table_flush(void)
{
	return generic_table_flush(&l3pe_dual_content_tbl);
}

int __l3pe_dual_tbl_get_avail_count(void)
{
	return generic_get_avail_count(&l3pe_dual_content_tbl);
}

void __l3pe_dual_tbl_entry_print(unsigned int start_idx, int count)
{
	aal_table_t *table = &l3pe_dual_content_tbl;
	_l3pe_dual_tbl_entry_t entry;
	int end_idx;
	int i, ret;
	unsigned int refcnt;


	if (start_idx >= L3PE_DUAL_TBL_ENTRY_MAX) {
		printk(KERN_ERR "%s: Out of range!\n", __func__);
		return;
	}

	if ((count < 0) || (start_idx + count > L3PE_DUAL_TBL_ENTRY_MAX)) {
		end_idx = L3PE_DUAL_TBL_ENTRY_MAX;
	} else {
		end_idx = start_idx + count;
	}

	printk(KERN_INFO "|===== DUAL content Table ==================================================|\n");

	for (i = start_idx; i < end_idx; i++) {
		if (ca_aal_table_sw_cache) {
			ret = __l3pe_dual_tbl_entry_get_by_idx(i, &entry);
		} else {
			ret = __l3pe_dual_hw_entry_get(&l3pe_dual_content_tbl, i, &entry);
		}
		if ((ret == AAL_E_ENTRYNOTRSVD) || (ret == AAL_E_ENTRYNOTFOUND) || (ret == AAL_E_NULLPTR)) {
			printk(KERN_INFO "index %04d, NOT USED\n", i);
		} else {
			refcnt = atomic_read(&table->entry[i].refcnt);

			printk(KERN_INFO "index %04d, ref count %d\n", i, refcnt);		
			printk(KERN_INFO "Data 15 = 0x%08x\n", entry.data15);
			printk(KERN_INFO "Data 14 = 0x%08x\n", entry.data14);
			printk(KERN_INFO "Data 13 = 0x%08x\n", entry.data13);
			printk(KERN_INFO "Data 12 = 0x%08x\n", entry.data12);
			printk(KERN_INFO "Data 11 = 0x%08x\n", entry.data11);
			printk(KERN_INFO "Data 10 = 0x%08x\n", entry.data10);
			printk(KERN_INFO "Data 09 = 0x%08x\n", entry.data9);
			printk(KERN_INFO "Data 08 = 0x%08x\n", entry.data8);
			printk(KERN_INFO "Data 07 = 0x%08x\n", entry.data7);
			printk(KERN_INFO "Data 06 = 0x%08x\n", entry.data6);
			printk(KERN_INFO "Data 05 = 0x%08x\n", entry.data5);
			printk(KERN_INFO "Data 04 = 0x%08x\n", entry.data4);
			printk(KERN_INFO "Data 03 = 0x%08x\n", entry.data3);
			printk(KERN_INFO "Data 02 = 0x%08x\n", entry.data2);
			printk(KERN_INFO "Data 01 = 0x%08x\n", entry.data1);
			printk(KERN_INFO "Data 00 = 0x%08x\n", entry.data0);
			
		} /* if (ret == AAL_E_XXX) */
		printk(KERN_INFO "|------------------------------------------------------------------|\n");
		cond_resched();
	}
}


static aal_table_t l3pe_dual_content_tbl = {
	.table_id = AAL_TABLE_L3PE_DUAL_CONTENT_TBL,
	.table_name = "L3FE PE DUAL HEADER TABLE",
	.max_entry = L3PE_DUAL_TBL_ENTRY_MAX,
	.used_entry = 0,
	.curr_ptr = 0,
	.entry_size = sizeof(_l3pe_dual_tbl_entry_t),
	.access_reg = L3FE_PE_DUAL_TBL_ACCESS,
	.data_reg_num = 16,
	.op = {
		.entry_add 			= __l3pe_dual_tbl_entry_add,
		.entry_add_by_idx 	= __l3pe_dual_tbl_entry_add_by_idx,
		.entry_del 			= __l3pe_dual_tbl_entry_del,
		.entry_set 			= __l3pe_dual_tbl_entry_set,
		.entry_get 			= __l3pe_dual_tbl_entry_get,
		.entry_get_by_idx 	= __l3pe_dual_tbl_entry_get_by_idx,
		.table_flush 		= __l3pe_dual_tbl_table_flush,
		.get_avail_count 	= __l3pe_dual_tbl_get_avail_count,
		.entry_print 		= __l3pe_dual_tbl_entry_print,
	},
	.hw_entry_set	= __l3pe_dual_hw_entry_set,
	.hw_entry_get	= __l3pe_dual_hw_entry_get,
	.hw_entry_clear = __l3pe_dual_hw_entry_clear,
};
int aal_l3pe_dual_content_tbl_init(void)
{
	aal_table_t *table_p = &l3pe_dual_content_tbl;

	spin_lock_init(&l3pe_dual_content_tbl.lock);

	return __aal_table_register(table_p->table_id, table_p);
}

void aal_l3pe_dual_content_tbl_exit(void)
{
	aal_table_t *table_p = &l3pe_dual_content_tbl;

	__aal_table_unregister(table_p->table_id);
}
EXPORT_SYMBOL(aal_pe_dual_content_entry_add);
EXPORT_SYMBOL(aal_pe_dual_content_entry_del);
EXPORT_SYMBOL(aal_pe_dual_content_entry_get);
EXPORT_SYMBOL(aal_pe_dual_content_table_flush);


/***************************************************************************
 * L3 PE DUAL CONTROL TABLE
 ***************************************************************************/
int aal_pe_dual_control_entry_add (
CA_IN	unsigned int		idx,
CA_OUT	l3pe_dual_control_tbl_entry_t *entry){
	return __l3pe_dual_control_tbl_entry_add_by_idx(entry, idx);
}

int aal_pe_dual_control_entry_del (
CA_IN	unsigned int		idx){
	return __l3pe_dual_control_tbl_entry_del(idx);
}

int aal_pe_dual_control_entry_get (
CA_IN	unsigned int		idx,
CA_OUT	l3pe_dual_control_tbl_entry_t *entry){
	return __l3pe_dual_control_tbl_entry_get_by_idx(idx, entry);
}

int aal_pe_dual_control_table_flush(void)
{
	return __l3pe_dual_control_tbl_table_flush();
}

int __l3pe_dual_control_tbl_entry_add(void *entry, unsigned int *rslt_idx)
{
	return generic_entry_add(&l3pe_dual_control_tbl, entry, rslt_idx);
}

int __l3pe_dual_control_tbl_entry_add_by_idx(void *entry, unsigned int idx)
{
	return generic_entry_add_by_idx(&l3pe_dual_control_tbl, entry, idx);
}

int __l3pe_dual_control_tbl_entry_del(unsigned int idx)
{
	return generic_entry_del(&l3pe_dual_control_tbl, idx);
}

int __l3pe_dual_control_tbl_entry_set(unsigned int idx, void *entry)
{
	return generic_entry_set(&l3pe_dual_control_tbl, idx, entry);
}

int __l3pe_dual_control_tbl_entry_get(void *entry, unsigned int *rslt_idx)
{
	return generic_entry_get(&l3pe_dual_control_tbl, entry, rslt_idx);
}

int __l3pe_dual_control_tbl_entry_get_by_idx(unsigned int idx, void *entry)
{
	return generic_entry_get_by_idx(&l3pe_dual_control_tbl, idx, entry);
}

int __l3pe_dual_control_tbl_table_flush(void)
{
	return generic_table_flush(&l3pe_dual_control_tbl);
}

int __l3pe_dual_control_tbl_get_avail_count(void)
{
	return generic_get_avail_count(&l3pe_dual_control_tbl);
}

void __l3pe_dual_control_tbl_entry_print(unsigned int start_idx, int count)
{
	aal_table_t *table = &l3pe_dual_control_tbl;
	l3pe_dual_control_tbl_entry_t entry;
	int end_idx;
	int i, ret;
	unsigned int refcnt;


	if (start_idx >= L3PE_DUAL_CONTROL_TBL_ENTRY_MAX) {
		printk(KERN_ERR "%s: Out of range!\n", __func__);
		return;
	}

	if ((count < 0) || (start_idx + count > L3PE_DUAL_CONTROL_TBL_ENTRY_MAX)) {
		end_idx = L3PE_DUAL_CONTROL_TBL_ENTRY_MAX;
	} else {
		end_idx = start_idx + count;
	}

	printk(KERN_INFO "|===== DUAL control Table ==================================================|\n");

	for (i = start_idx; i < end_idx; i++) {
		if (ca_aal_table_sw_cache) {
			ret = __l3pe_dual_control_tbl_entry_get_by_idx(i, &entry);
		} else {
			ret = __l3pe_dual_hw_entry_get(&l3pe_dual_control_tbl, i, &entry);
		}
		if ((ret == AAL_E_ENTRYNOTRSVD) || (ret == AAL_E_ENTRYNOTFOUND) || (ret == AAL_E_NULLPTR)) {
			printk(KERN_INFO "index %04d, NOT USED\n", i);
		} else {
			refcnt = atomic_read(&table->entry[i].refcnt);

			printk(KERN_INFO "index %04d, ref count %d\n", i, refcnt);
			printk(KERN_INFO "dual_ctrl_hdr_fmt = %d\n",entry.dual_ctrl_hdr_fmt);
			printk(KERN_INFO "dual_ctrl_hdr_len = %d\n",entry.dual_ctrl_hdr_len);
			printk(KERN_INFO "dual_ctrl_mtu_diff = %d\n",entry.dual_ctrl_mtu_diff);
			printk(KERN_INFO "dual_ctrl_rep_ip_en = %d\n",entry.dual_ctrl_rep_ip_en);
			printk(KERN_INFO "dual_ctrl_rep_ip_ver = %d\n",entry.dual_ctrl_rep_ip_ver);
			printk(KERN_INFO "dual_ctrl_rep_len_ost1 = %d\n",entry.dual_ctrl_rep_len_ost1);
			printk(KERN_INFO "dual_ctrl_rep_len_diff1 = %d\n",entry.dual_ctrl_rep_len_diff1);
			printk(KERN_INFO "dual_ctrl_rep_len_ost2 = %d\n",entry.dual_ctrl_rep_len_ost2);
			printk(KERN_INFO "dual_ctrl_rep_len_diff2 = %d\n",entry.dual_ctrl_rep_len_diff2);
			printk(KERN_INFO "dual_ctrl_ip4_ost = %d\n",entry.dual_ctrl_ip4_ost);
			printk(KERN_INFO "dual_ctrl_gre_seq_ack_ost = %d\n",entry.dual_ctrl_gre_seq_ack_ost);
			printk(KERN_INFO "dual_ctrl_gre_mod_fld = %d\n",entry.dual_ctrl_gre_mod_fld);
			printk(KERN_INFO "dual_ctrl_ip6_oft = 0x%x\n",entry.dual_ctrl_ip6_oft);
			printk(KERN_INFO "dual_ctrl_rep_ip_dscp_en = %d\n",entry.dual_ctrl_rep_ip_dscp_en);
			printk(KERN_INFO "dual_ctrl_rep_ip_ecn_en = %d\n",entry.dual_ctrl_rep_ip_ecn_en);
			printk(KERN_INFO "dual_ctrl_rep_ip_len = %d\n",entry.dual_ctrl_rep_ip_len);	
			printk(KERN_INFO "dual_ctrl_rep_ip_len_diff = %d\n",entry.dual_ctrl_rep_ip_len_diff);
			printk(KERN_INFO "dual_ctrl_rep_ip_ptc = %d\n",entry.dual_ctrl_rep_ip_ptc);
			printk(KERN_INFO "dual_ctrl_rep_ip_ttl = %d\n",entry.dual_ctrl_rep_ip_ttl);
			printk(KERN_INFO "dual_ctrl_mapt_pre_len = %d\n",entry.dual_ctrl_mapt_pre_len);
			printk(KERN_INFO "dual_ctrl_map_drf_ver = %d\n",entry.dual_ctrl_map_drf_ver);
			printk(KERN_INFO "dual_ctrl_6rd_dip_pre_len = %d\n",entry.dual_ctrl_6rd_dip_pre_len);
			printk(KERN_INFO "dual_ctrl_6rd_dip_suf_str_bit = 0x%x\n",entry.dual_ctrl_6rd_dip_suf_str_bit);
			printk(KERN_INFO "dual_ctrl_dsl_uc_chk = %d\n",entry.dual_ctrl_dsl_uc_chk);
			printk(KERN_INFO "dual_ctrl_dsl_mc_chk = %d\n",entry.dual_ctrl_dsl_mc_chk);
			printk(KERN_INFO "dual_ctrl_l4sum_rec = %d\n",entry.dual_ctrl_l4sum_rec);
			printk(KERN_INFO "dual_ctrl_vxlan_sp_ost = %d\n",entry.dual_ctrl_vxlan_sp_ost);
			printk(KERN_INFO "dual_ctrl_inr_to_out_fld = 0x%x\n",entry.dual_ctrl_inr_to_out_fld);		
			printk(KERN_INFO "dual_ctrl_tos_hsh_sel = %d\n",entry.dual_ctrl_tos_hsh_sel);	
			printk(KERN_INFO "dual_ctrl_mc_mac_map = %d\n",entry.dual_ctrl_mc_mac_map);
			printk(KERN_INFO "dual_ctrl_ppp_ip_ver_ost = %d\n",entry.dual_ctrl_ppp_ip_ver_ost);
			printk(KERN_INFO "dual_ctrl_rep_ip_len_diff_pad_ctrl = %d\n",entry.dual_ctrl_rep_ip_len_diff_pad_ctrl);
			printk(KERN_INFO "dual_ctrl_rep_len_diff1_pad_ctrl = %d\n",entry.dual_ctrl_rep_len_diff1_pad_ctrl);
			printk(KERN_INFO "dual_ctrl_rep_len_diff2_pad_ctrl = %d\n",entry.dual_ctrl_rep_len_diff2_pad_ctrl);
			
		} /* if (ret == AAL_E_XXX) */
		printk(KERN_INFO "|------------------------------------------------------------------|\n");
		cond_resched();
	}
}


static aal_table_t l3pe_dual_control_tbl = {
	.table_id = AAL_TABLE_L3PE_DUAL_CONTROL_TBL,
	.table_name = "L3FE PE DUAL CONTROL TABLE",
	.max_entry = L3PE_DUAL_CONTROL_TBL_ENTRY_MAX,
	.used_entry = 0,
	.curr_ptr = 0,
	.entry_size = sizeof(l3pe_dual_control_tbl_entry_t),
	.access_reg = L3FE_PE_DUAL_TBL_ACCESS,
	.data_reg_num = 16,
	.op = {
		.entry_add 			= __l3pe_dual_control_tbl_entry_add,
		.entry_add_by_idx 	= __l3pe_dual_control_tbl_entry_add_by_idx,
		.entry_del 			= __l3pe_dual_control_tbl_entry_del,
		.entry_set 			= __l3pe_dual_control_tbl_entry_set,
		.entry_get 			= __l3pe_dual_control_tbl_entry_get,
		.entry_get_by_idx 	= __l3pe_dual_control_tbl_entry_get_by_idx,
		.table_flush 		= __l3pe_dual_control_tbl_table_flush,
		.get_avail_count 	= __l3pe_dual_control_tbl_get_avail_count,
		.entry_print 		= __l3pe_dual_control_tbl_entry_print,
	},
	.hw_entry_set	= __l3pe_dual_hw_entry_set,
	.hw_entry_get	= __l3pe_dual_hw_entry_get,
	.hw_entry_clear = __l3pe_dual_hw_entry_clear,
};
int aal_l3pe_dual_control_tbl_init(void)
{
	aal_table_t *table_p = &l3pe_dual_control_tbl;

	spin_lock_init(&l3pe_dual_control_tbl.lock);

	return __aal_table_register(table_p->table_id, table_p);
}

void aal_l3pe_dual_control_tbl_exit(void)
{
	aal_table_t *table_p = &l3pe_dual_control_tbl;

	__aal_table_unregister(table_p->table_id);
}
EXPORT_SYMBOL(aal_pe_dual_control_entry_add);
EXPORT_SYMBOL(aal_pe_dual_control_entry_del);
EXPORT_SYMBOL(aal_pe_dual_control_entry_get);
EXPORT_SYMBOL(aal_pe_dual_control_table_flush);

/***************************************************************************
 * L3 PE DUAL FMR TABLE
 ***************************************************************************/
int aal_pe_dual_fmr_entry_add (
CA_IN	unsigned int		idx,
CA_IN	l3pe_dual_FMR_tbl_entry_t *dual_FMR_entry)
{
	unsigned int *pData;
	_l3pe_dual_FMR_tbl_entry_t entry;

	if (dual_FMR_entry == NULL)
		return AAL_E_NULLPTR;

	pData = (unsigned int *)&dual_FMR_entry->fmr_pre_addr[0];
	entry.fmr_pre_addr_h = htonl(pData[0]);
	entry.fmr_pre_addr_l = htonl(pData[1]);
	entry.fmr_psid_str_ost = dual_FMR_entry->fmr_psid_str_ost;
	entry.fmr_psid_end_ost = dual_FMR_entry->fmr_psid_end_ost;
	entry.fmr_psid_refill = dual_FMR_entry->fmr_psid_refill;
	entry.fmr_pref_len = dual_FMR_entry->fmr_pref_len;
	entry.fmr_drf_ver = dual_FMR_entry->fmr_drf_ver;

	return __l3pe_dual_fmr_tbl_entry_add_by_idx(&entry, idx);
}

int aal_pe_dual_fmr_entry_del (
CA_IN	unsigned int		idx){
	return __l3pe_dual_fmr_tbl_entry_del(idx);
}

int aal_pe_dual_fmr_entry_get (
CA_IN	unsigned int		idx,
CA_OUT	l3pe_dual_FMR_tbl_entry_t *dual_FMR_entry)
{
	unsigned int *pData;
	_l3pe_dual_FMR_tbl_entry_t entry;
	int ret ;
	ret=__l3pe_dual_fmr_tbl_entry_get_by_idx(idx, &entry);
	if(ret)
		return ret;
	else
	{
		pData = (unsigned int *)&dual_FMR_entry->fmr_pre_addr[0];
		pData[0] = ntohl(entry.fmr_pre_addr_h);
		pData[1] = ntohl(entry.fmr_pre_addr_l);
		dual_FMR_entry->fmr_psid_str_ost = entry.fmr_psid_str_ost;
		dual_FMR_entry->fmr_psid_end_ost = entry.fmr_psid_end_ost;
		dual_FMR_entry->fmr_psid_refill = entry.fmr_psid_refill;
		dual_FMR_entry->fmr_pref_len = entry.fmr_pref_len;
		dual_FMR_entry->fmr_drf_ver = entry.fmr_drf_ver ;
		dual_FMR_entry->fmr_resv=0;
		return AAL_E_OK;
	}

}

int aal_pe_dual_fmr_table_flush(void)
{
	return __l3pe_dual_fmr_tbl_table_flush();
}

int __l3pe_dual_fmr_tbl_entry_add(void *entry, unsigned int *rslt_idx)
{
	return generic_entry_add(&l3pe_dual_fmr_tbl, entry, rslt_idx);
}

int __l3pe_dual_fmr_tbl_entry_add_by_idx(void *entry, unsigned int idx)
{
	return generic_entry_add_by_idx(&l3pe_dual_fmr_tbl, entry, idx);
}

int __l3pe_dual_fmr_tbl_entry_del(unsigned int idx)
{
	return generic_entry_del(&l3pe_dual_fmr_tbl, idx);
}

int __l3pe_dual_fmr_tbl_entry_set(unsigned int idx, void *entry)
{
	return generic_entry_set(&l3pe_dual_fmr_tbl, idx, entry);
}

int __l3pe_dual_fmr_tbl_entry_get(void *entry, unsigned int *rslt_idx)
{
	return generic_entry_get(&l3pe_dual_fmr_tbl, entry, rslt_idx);
}

int __l3pe_dual_fmr_tbl_entry_get_by_idx(unsigned int idx, void *entry)
{
	return generic_entry_get_by_idx(&l3pe_dual_fmr_tbl, idx, entry);
}

int __l3pe_dual_fmr_tbl_table_flush(void)
{
	return generic_table_flush(&l3pe_dual_fmr_tbl);
}

int __l3pe_dual_fmr_tbl_get_avail_count(void)
{
	return generic_get_avail_count(&l3pe_dual_fmr_tbl);
}

void __l3pe_dual_fmr_tbl_entry_print(unsigned int start_idx, int count)
{
	aal_table_t *table = &l3pe_dual_fmr_tbl;
	_l3pe_dual_FMR_tbl_entry_t entry;
	int end_idx;
	int i, ret;
	unsigned int refcnt;


	if (start_idx >= L3PE_DUAL_FMR_TBL_ENTRY_MAX) {
		printk(KERN_ERR "%s: Out of range!\n", __func__);
		return;
	}

	if ((count < 0) || (start_idx + count > L3PE_DUAL_FMR_TBL_ENTRY_MAX)) {
		end_idx = L3PE_DUAL_FMR_TBL_ENTRY_MAX;
	} else {
		end_idx = start_idx + count;
	}

	printk(KERN_INFO "|===== DUAL FMR Table ==================================================|\n");

	for (i = start_idx; i < end_idx; i++) {
		if (ca_aal_table_sw_cache) {
			ret = __l3pe_dual_fmr_tbl_entry_get_by_idx(i, &entry);
		} else {
			ret = __l3pe_dual_hw_entry_get(&l3pe_dual_fmr_tbl, i, &entry);
		}
		if ((ret == AAL_E_ENTRYNOTRSVD) || (ret == AAL_E_ENTRYNOTFOUND) || (ret == AAL_E_NULLPTR)) {
			printk(KERN_INFO "index %04d, NOT USED\n", i);
		} else {
			refcnt = atomic_read(&table->entry[i].refcnt);

			printk(KERN_INFO "index %04d, ref count %d\n", i, refcnt);
			printk(KERN_INFO "fmr_pre_addr 0x08%x08%x\n", entry.fmr_pre_addr_h, entry.fmr_pre_addr_l);
			printk(KERN_INFO "fmr_psid_str_ost 0x%x\n", entry.fmr_psid_str_ost);
			printk(KERN_INFO "fmr_psid_end_ost 0x%x\n", entry.fmr_psid_end_ost);
			printk(KERN_INFO "fmr_psid_refill 0x%x\n", entry.fmr_psid_refill);
			printk(KERN_INFO "fmr_pref_len 0x%x\n", entry.fmr_pref_len);
			printk(KERN_INFO "fmr_drf_ver 0x%x\n", entry.fmr_drf_ver);

		} /* if (ret == AAL_E_XXX) */
		printk(KERN_INFO "|------------------------------------------------------------------|\n");
		cond_resched();
	}
}


static aal_table_t l3pe_dual_fmr_tbl = {
	.table_id = AAL_TABLE_L3PE_DUAL_FMR_TBL,
	.table_name = "L3FE PE DUAL FMR TABLE",
	.max_entry = L3PE_DUAL_FMR_TBL_ENTRY_MAX,
	.used_entry = 0,
	.curr_ptr = 0,
	.entry_size = sizeof(l3pe_dual_FMR_tbl_entry_t),
	.access_reg = L3FE_PE_DUAL_TBL_ACCESS,
	.data_reg_num = 16,
	.op = {
		.entry_add 			= __l3pe_dual_fmr_tbl_entry_add,
		.entry_add_by_idx 	= __l3pe_dual_fmr_tbl_entry_add_by_idx,
		.entry_del 			= __l3pe_dual_fmr_tbl_entry_del,
		.entry_set 			= __l3pe_dual_fmr_tbl_entry_set,
		.entry_get 			= __l3pe_dual_fmr_tbl_entry_get,
		.entry_get_by_idx 	= __l3pe_dual_fmr_tbl_entry_get_by_idx,
		.table_flush 		= __l3pe_dual_fmr_tbl_table_flush,
		.get_avail_count 	= __l3pe_dual_fmr_tbl_get_avail_count,
		.entry_print 		= __l3pe_dual_fmr_tbl_entry_print,
	},
	.hw_entry_set	= __l3pe_dual_hw_entry_set,
	.hw_entry_get	= __l3pe_dual_hw_entry_get,
	.hw_entry_clear = __l3pe_dual_hw_entry_clear,
};
int aal_l3pe_dual_fmr_tbl_init(void)
{
	aal_table_t *table_p = &l3pe_dual_fmr_tbl;

	spin_lock_init(&l3pe_dual_fmr_tbl.lock);

	return __aal_table_register(table_p->table_id, table_p);
}

void aal_l3pe_dual_fmr_tbl_exit(void)
{
	aal_table_t *table_p = &l3pe_dual_fmr_tbl;

	__aal_table_unregister(table_p->table_id);
}

EXPORT_SYMBOL(aal_pe_dual_fmr_entry_add);
EXPORT_SYMBOL(aal_pe_dual_fmr_entry_del);
EXPORT_SYMBOL(aal_pe_dual_fmr_entry_get);
EXPORT_SYMBOL(aal_pe_dual_fmr_table_flush);

/***************************************************************************
 * Counter - DROP SRC PKT
 ***************************************************************************/

/*** set drop_src_pkt ***/

static int __aal_l3pe_cntr_drop_src_pkt_set(unsigned int idx, ca_uint64 count)
{
	unsigned int access_reg = L3FE_PE_DROP_SRC_PKT_CNT_TBL_ACCESS;
	int i, rc = AAL_E_OK;
	uint32_t val = 0;
	unsigned int *ptr;

	if (idx >= L3PE_CNTR_DROP_SRC_ENTRY_MAX) return AAL_E_OUTRANGE;

	ptr = (unsigned int *) &count;

	/* write the value to the specific data registers */
	for (i = 0; i < L3PE_CNTR_DROP_SRC_DATA_REG_NUM; i++)
		CA_NE_REG_WRITE(ptr[i], access_reg + ((L3PE_CNTR_DROP_SRC_DATA_REG_NUM - i) << 2));

	/* start the write access (prepare access register) */
	val |= 1 << 30;		/* set rbw to write */
	val |= 1 << 31;		/* set access to start */
	val |= idx;
	CA_NE_REG_WRITE(val, access_reg);

	/* wait write complete */
	i = 0;
	do {
		val = CA_NE_REG_READ(access_reg);
	} while (((1 << 31) & val) && (++i < TABLE_TRY_TIMEOUT));
	if (i >= TABLE_TRY_TIMEOUT)
		rc = AAL_E_ACCESSINCOMP;	/* ACCESS can't complete */

	return rc;
}

int aal_l3pe_cntr_drop_src_pkt_set(ca_device_id_t device_id, unsigned int idx, ca_uint64 count)
{
	return __aal_l3pe_cntr_drop_src_pkt_set(idx, count);
}

/*** get drop_src_pkt ***/

static int __aal_l3pe_cntr_drop_src_pkt_get(unsigned int idx, ca_uint64 *count)
{
	unsigned int access_reg = L3FE_PE_DROP_SRC_PKT_CNT_TBL_ACCESS;
	int i, rc = AAL_E_OK;
	uint32_t val = 0;
	unsigned int *ptr;

	if (idx >= L3PE_CNTR_DROP_SRC_ENTRY_MAX) return AAL_E_OUTRANGE;
	if (count == NULL) return AAL_E_NULLPTR;

	ptr = (unsigned int *) count;

	/* start the write access (prepare access register) */
	val |= 0 << 30;		/* set rbw to read */
	val |= 1 << 31;		/* set access to start */
	val |= idx;
	CA_NE_REG_WRITE(val, access_reg);

	/* wait write complete */
	i = 0;
	do {
		val = CA_NE_REG_READ(access_reg);
	} while (((1 << 31) & val) && (++i < TABLE_TRY_TIMEOUT));
	if (i >= TABLE_TRY_TIMEOUT) {
		rc = AAL_E_ACCESSINCOMP;	/* ACCESS can't complete */
	} else {
		for (i = 0; i < L3PE_CNTR_DROP_SRC_DATA_REG_NUM; i++)
			ptr[i] = CA_NE_REG_READ(access_reg + ((L3PE_CNTR_DROP_SRC_DATA_REG_NUM - i) << 2));
	}

	return rc;
}

int aal_l3pe_cntr_drop_src_pkt_get(ca_device_id_t device_id, unsigned int idx, ca_uint64 *count)
{
	return __aal_l3pe_cntr_drop_src_pkt_get(idx, count);
}

/*** clear drop_src_pkt ***/

int aal_l3pe_cntr_drop_src_pkt_clear(ca_device_id_t device_id)
{
	L3FE_PE_DROP_SRC_PKT_CLR_t val;

	val.bf.clear = 1;
	CA_NE_REG_WRITE(val.wrd, L3FE_PE_DROP_SRC_PKT_CLR);

	return AAL_E_OK;
}

/***************************************************************************
 * Counter - DROP SRC BYTE
 ***************************************************************************/

/*** set drop_src_byte ***/

static int __aal_l3pe_cntr_drop_src_byte_set(unsigned int idx, ca_uint64 count)
{
	unsigned int access_reg = L3FE_PE_DROP_SRC_BYTE_CNT_TBL_ACCESS;
	int i, rc = AAL_E_OK;
	uint32_t val = 0;
	unsigned int *ptr;

	if (idx >= L3PE_CNTR_DROP_SRC_ENTRY_MAX) return AAL_E_OUTRANGE;

	ptr = (unsigned int *) &count;

	/* write the value to the specific data registers */
	for (i = 0; i < L3PE_CNTR_DROP_SRC_DATA_REG_NUM; i++)
		CA_NE_REG_WRITE(ptr[i], access_reg + ((L3PE_CNTR_DROP_SRC_DATA_REG_NUM - i) << 2));

	/* start the write access (prepare access register) */
	val |= 1 << 30;		/* set rbw to write */
	val |= 1 << 31;		/* set access to start */
	val |= idx;
	CA_NE_REG_WRITE(val, access_reg);

	/* wait write complete */
	i = 0;
	do {
		val = CA_NE_REG_READ(access_reg);
	} while (((1 << 31) & val) && (++i < TABLE_TRY_TIMEOUT));
	if (i >= TABLE_TRY_TIMEOUT)
		rc = AAL_E_ACCESSINCOMP;	/* ACCESS can't complete */

	return rc;
}

int aal_l3pe_cntr_drop_src_byte_set(ca_device_id_t device_id, unsigned int idx, ca_uint64 count)
{
	return __aal_l3pe_cntr_drop_src_byte_set(idx, count);
}

/*** get drop_src_byte ***/

static int __aal_l3pe_cntr_drop_src_byte_get(unsigned int idx, ca_uint64 *count)
{
	unsigned int access_reg = L3FE_PE_DROP_SRC_BYTE_CNT_TBL_ACCESS;
	int i, rc = AAL_E_OK;
	uint32_t val = 0;
	unsigned int *ptr;

	if (idx >= L3PE_CNTR_DROP_SRC_ENTRY_MAX) return AAL_E_OUTRANGE;
	if (count == NULL) return AAL_E_NULLPTR;

	ptr = (unsigned int *) count;

	/* start the write access (prepare access register) */
	val |= 0 << 30;		/* set rbw to read */
	val |= 1 << 31;		/* set access to start */
	val |= idx;
	CA_NE_REG_WRITE(val, access_reg);

	/* wait write complete */
	i = 0;
	do {
		val = CA_NE_REG_READ(access_reg);
	} while (((1 << 31) & val) && (++i < TABLE_TRY_TIMEOUT));
	if (i >= TABLE_TRY_TIMEOUT) {
		rc = AAL_E_ACCESSINCOMP;	/* ACCESS can't complete */
	} else {
		for (i = 0; i < L3PE_CNTR_DROP_SRC_DATA_REG_NUM; i++)
			ptr[i] = CA_NE_REG_READ(access_reg + ((L3PE_CNTR_DROP_SRC_DATA_REG_NUM - i) << 2));
	}

	return rc;
}

int aal_l3pe_cntr_drop_src_byte_get(ca_device_id_t device_id, unsigned int idx, ca_uint64 *count)
{
	return __aal_l3pe_cntr_drop_src_byte_get(idx, count);
}

/*** clear drop_src_byte ***/

int aal_l3pe_cntr_drop_src_byte_clear(ca_device_id_t device_id)
{
	L3FE_PE_DROP_SRC_BYTE_CLR_t val;

	val.bf.clear = 1;
	CA_NE_REG_WRITE(val.wrd, L3FE_PE_DROP_SRC_BYTE_CLR);

	return AAL_E_OK;
}
EXPORT_SYMBOL(aal_l3pe_cntr_drop_src_byte_clear);

/***************************************************************************
 * Counter - RX IFID
 ***************************************************************************/

/*** set rx_ifid ***/

static int __aal_l3pe_cntr_rx_set(unsigned int idx, l3pe_cntr_rx_t *data)
{
	unsigned int access_reg = L3FE_PE_RX_IFID_CNT_TBL_ACCESS;
	int i, rc = AAL_E_OK;
	uint32_t val = 0;
	unsigned int *ptr;

	if (idx >= L3PE_CNTR_RX_ENTRY_MAX) return AAL_E_OUTRANGE;
	if (data == NULL) return AAL_E_NULLPTR;

	ptr = (unsigned int *) data;

	/* write the value to the specific data registers */
	for (i = 0; i < L3PE_CNTR_RX_DATA_REG_NUM; i++)
		CA_NE_REG_WRITE(ptr[i], access_reg + ((L3PE_CNTR_RX_DATA_REG_NUM - i) << 2));

	/* start the write access (prepare access register) */
	val |= 1 << 30;		/* set rbw to write */
	val |= 1 << 31;		/* set access to start */
	val |= idx;
	CA_NE_REG_WRITE(val, access_reg);

	/* wait write complete */
	i = 0;
	do {
		val = CA_NE_REG_READ(access_reg);
	} while (((1 << 31) & val) && (++i < TABLE_TRY_TIMEOUT));
	if (i >= TABLE_TRY_TIMEOUT)
		rc = AAL_E_ACCESSINCOMP;	/* ACCESS can't complete */

	return rc;
}

int aal_l3pe_cntr_rx_set(ca_device_id_t device_id, unsigned int idx, l3pe_cntr_rx_t *data)
{
	return __aal_l3pe_cntr_rx_set(idx, data);
}

/*** get rx_ifid ***/

static int __aal_l3pe_cntr_rx_get(unsigned int idx, l3pe_cntr_rx_t *data)
{
	unsigned int access_reg = L3FE_PE_RX_IFID_CNT_TBL_ACCESS;
	int i, rc = AAL_E_OK;
	uint32_t val = 0;
	unsigned int *ptr;

	if (idx >= L3PE_CNTR_RX_ENTRY_MAX) return AAL_E_OUTRANGE;
	if (data == NULL) return AAL_E_NULLPTR;

	ptr = (unsigned int *) data;

	/* start the write access (prepare access register) */
	val |= 0 << 30;		/* set rbw to read */
	val |= 1 << 31;		/* set access to start */
	val |= idx;
	CA_NE_REG_WRITE(val, access_reg);

	/* wait write complete */
	i = 0;
	do {
		val = CA_NE_REG_READ(access_reg);
	} while (((1 << 31) & val) && (++i < TABLE_TRY_TIMEOUT));
	if (i >= TABLE_TRY_TIMEOUT) {
		rc = AAL_E_ACCESSINCOMP;	/* ACCESS can't complete */
	} else {
		for (i = 0; i < L3PE_CNTR_RX_DATA_REG_NUM; i++)
			ptr[i] = CA_NE_REG_READ(access_reg + ((L3PE_CNTR_RX_DATA_REG_NUM - i) << 2));
	}

	return rc;
}

int aal_l3pe_cntr_rx_get(ca_device_id_t device_id, unsigned int idx, l3pe_cntr_rx_t *data)
{
	return __aal_l3pe_cntr_rx_get(idx, data);
}

/*** clear rx_ifid ***/

int aal_l3pe_cntr_rx_clear(ca_device_id_t device_id)
{
	L3FE_PE_RX_IFID_CLR_t val;

	val.bf.clear = 1;
	CA_NE_REG_WRITE(val.wrd, L3FE_PE_RX_IFID_CLR);

	return AAL_E_OK;
}

/***************************************************************************
 * Counter - TX IFID
 ***************************************************************************/

/*** set tx_ifid ***/

static int __aal_l3pe_cntr_tx_set(unsigned int idx, l3pe_cntr_tx_t *data)
{
	unsigned int access_reg = L3FE_PE_TX_IFID_CNT_TBL_ACCESS;
	int i, rc = AAL_E_OK;
	uint32_t val = 0;
	unsigned int *ptr;

	if (idx >= L3PE_CNTR_TX_ENTRY_MAX) return AAL_E_OUTRANGE;
	if (data == NULL) return AAL_E_NULLPTR;

	ptr = (unsigned int *) data;

	/* write the value to the specific data registers */
	for (i = 0; i < L3PE_CNTR_TX_DATA_REG_NUM; i++)
		CA_NE_REG_WRITE(ptr[i], access_reg + ((L3PE_CNTR_TX_DATA_REG_NUM - i) << 2));

	/* start the write access (prepare access register) */
	val |= 1 << 30;		/* set rbw to write */
	val |= 1 << 31;		/* set access to start */
	val |= idx;
	CA_NE_REG_WRITE(val, access_reg);

	/* wait write complete */
	i = 0;
	do {
		val = CA_NE_REG_READ(access_reg);
	} while (((1 << 31) & val) && (++i < TABLE_TRY_TIMEOUT));
	if (i >= TABLE_TRY_TIMEOUT)
		rc = AAL_E_ACCESSINCOMP;	/* ACCESS can't complete */

	return rc;
}

int aal_l3pe_cntr_tx_set(ca_device_id_t device_id, unsigned int idx, l3pe_cntr_tx_t *data)
{
	return __aal_l3pe_cntr_tx_set(idx, data);
}

/*** get tx_ifid ***/

static int __aal_l3pe_cntr_tx_get(unsigned int idx, l3pe_cntr_tx_t *data)
{
	unsigned int access_reg = L3FE_PE_TX_IFID_CNT_TBL_ACCESS;
	int i, rc = AAL_E_OK;
	uint32_t val = 0;
	unsigned int *ptr;

	if (idx >= L3PE_CNTR_TX_ENTRY_MAX) return AAL_E_OUTRANGE;
	if (data == NULL) return AAL_E_NULLPTR;

	ptr = (unsigned int *) data;

	/* start the write access (prepare access register) */
	val |= 0 << 30;		/* set rbw to read */
	val |= 1 << 31;		/* set access to start */
	val |= idx;
	CA_NE_REG_WRITE(val, access_reg);

	/* wait write complete */
	i = 0;
	do {
		val = CA_NE_REG_READ(access_reg);
	} while (((1 << 31) & val) && (++i < TABLE_TRY_TIMEOUT));
	if (i >= TABLE_TRY_TIMEOUT) {
		rc = AAL_E_ACCESSINCOMP;	/* ACCESS can't complete */
	} else {
		for (i = 0; i < L3PE_CNTR_TX_DATA_REG_NUM; i++)
			ptr[i] = CA_NE_REG_READ(access_reg + ((L3PE_CNTR_TX_DATA_REG_NUM - i) << 2));
	}

	return rc;
}

int aal_l3pe_cntr_tx_get(ca_device_id_t device_id, unsigned int idx, l3pe_cntr_tx_t *data)
{
	return __aal_l3pe_cntr_tx_get(idx, data);
}

/*** clear tx_ifid ***/

int aal_l3pe_cntr_tx_clear(ca_device_id_t device_id)
{
	L3FE_PE_TX_IFID_CLR_t val;

	val.bf.clear = 1;
	CA_NE_REG_WRITE(val.wrd, L3FE_PE_TX_IFID_CLR);

	return AAL_E_OK;
}

/***************************************************************************
 * Counter Mode
 ***************************************************************************/

/* Counter mode.
 * cntr_wrap_around: the bit masks of L3PE_MODE_XXX, each bit represents a counter.
 *   1'b1: wrap around counter when it overflows.
 *   1'b0: stop counter when it overflows.
 */
int aal_l3pe_cntr_cfg_set(ca_device_id_t device_id, ca_uint32_t cntr_mode)
{
	L3FE_PE_MIB_CFG_t val;

	if ((cntr_mode & L3PE_MODE_MASK) == 0)
		return AAL_E_OUTRANGE;

	val.wrd = CA_NE_REG_READ(L3FE_PE_MIB_CFG);
	val.bf.counter_wrap_around = cntr_mode & L3PE_MODE_MASK;
	CA_NE_REG_WRITE(val.wrd, L3FE_PE_MIB_CFG);

	return AAL_E_OK;
}

int aal_l3pe_cntr_cfg_get(ca_device_id_t device_id, ca_uint32_t *cntr_mode)
{
	L3FE_PE_MIB_CFG_t val;

	val.wrd = CA_NE_REG_READ(L3FE_PE_MIB_CFG);
	*cntr_mode = val.bf.counter_wrap_around;

	return AAL_E_OK;
}

/***************************************************************************
 * Initialization
 ***************************************************************************/
int	aal_l3pe_pe_config_init(void)
{
	
	
	L3FE_PE_PE_CFG_t val;

	val.wrd 					= 0; //reset to 0
	val.bf.stomp_crc 			= 0;           
	val.bf.bypass_crc_update 	= 1;
	val.bf.rsrvd1 				= 0;
	val.bf.ignore_tqm_fe_rdy 	= 0;
	val.bf.ldpid_base          	= 0;
	val.bf.gemid_map          	= 0;
	val.bf.rsrvd2            	= 0;
	val.bf.mtu_fail_ldpid      	= AAL_LPORT_CPU_0;
	val.bf.rsrvd3              	= 0;
	val.bf.mtu_fail_cos        	= 0;
	val.bf.rsrvd4               = 0;
	val.bf.mtu_chk_en          	= 1;
	val.bf.pad_ctrl				= 1;
	CA_NE_REG_WRITE(val.wrd, L3FE_PE_PE_CFG);
	
	return AAL_E_OK;
}

int aal_l3pe_init(void)
{
	aal_l3pe_mtu_size_mgnt();
	aal_l3pe_pe_config_init();
#if 0 // 8277C new design
	aal_l3pe_dsl_tbl_clear();
	aal_l3pe_6rd_tbl_clear();
#endif

	return AAL_E_OK;
}
EXPORT_SYMBOL(aal_l3pe_cntr_rx_set);
EXPORT_SYMBOL(aal_l3pe_cntr_rx_get);
EXPORT_SYMBOL(aal_l3pe_cntr_tx_set);
EXPORT_SYMBOL(aal_l3pe_cntr_tx_get);
EXPORT_SYMBOL(aal_l3pe_cntr_drop_src_pkt_set);
EXPORT_SYMBOL(aal_l3pe_cntr_drop_src_pkt_get);
EXPORT_SYMBOL(aal_l3pe_cntr_drop_src_pkt_clear);
EXPORT_SYMBOL(aal_l3pe_cntr_drop_src_byte_set);
EXPORT_SYMBOL(aal_l3pe_cntr_drop_src_byte_get);
EXPORT_SYMBOL(aal_l3pe_mtu_size_add);
EXPORT_SYMBOL(aal_l3pe_mtu_size_del);
EXPORT_SYMBOL(aal_l3pe_mtu_size_lookup);
EXPORT_SYMBOL(aal_l3pe_pe_gemid_map_get);
EXPORT_SYMBOL(aal_l3pe_pe_gemid_map_set);
EXPORT_SYMBOL(aal_l3pe_pe_ldpid_base_get);
EXPORT_SYMBOL(aal_l3pe_pe_ldpid_base_set);
