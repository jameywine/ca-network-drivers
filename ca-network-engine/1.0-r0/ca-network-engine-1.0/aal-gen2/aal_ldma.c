/*
 * Copyright (c) Cortina-Access Limited 2015.  All rights reserved.
 *
 */
 
#include <generated/ca_ne_autoconf.h>
#include <aal_ldma.h>

#define LDMA_GLB_QUEUE_ASSIGN_REGISTER			(LDMA_LDMA_GLB_QUEUE_ASSIGN_REGISTER)
#define LDMA_GLB_LDMA_RATE_LIMITER				(LDMA_LDMA_GLB_LDMA_RATE_LIMITER)
#define LDMA_QUEUE_RCPU_BASE					(LDMA_LDMA_QUEUE_DESCRIPTOR_ACCESS) //LDMA_RCPU_LDMA_QUEUE_DESCRIPTOR_ACCESS
#define LDMA_QUEUE_RCPU_REG_SIZE				(APB1_LDMA_LDMA_QUEUE_STRIDE) //APB1_LDMA_RCPU_LDMA_QUEUE_STRIDE

#define LDMA_QUEUE_DESCRIPTOR_ACCESS	0x00
#define LDMA_QUEUE_DESCRIPTOR_DATA2	0x04
#define LDMA_QUEUE_DESCRIPTOR_DATA1	0x08
#define LDMA_QUEUE_DESCRIPTOR_DATA0	0x0C
#define LDMA_QUEUE_CONTROL_REGISTER	0x10
#define LDMA_QUEUE_DWRR_REGISTER		0x14
#define LDMA_QUEUE_INTERRUPT_ENABLE	0x18
#define LDMA_QUEUE_INTERRUPT_STATUS	0x1C
#define LDMA_QUEUE_POINTER_REGISTER		0x20

/* LDMA_QUEUE_DESCRIPTOR_DATA2 definition */
#define LDMA_INT_ON_COMPLETE	(1<<15)
#define LDMA_WR_ZERO_TRN		(1<<14)

/* LDMA_QUEUE_CONTROL_REGISTER definition */
#define LDMA_CHAN_ENABLE		(1<<31)
#define LDMA_CHAN_RESET			(1<<28)

/* LDMA_QUEUE_INTERRUPT_ENABLE/LDMA_QUEUE_INTERRUPT_STATUS definition */
#define LDMA_INT_FOV_EN			(1<<1)
#define LDMA_INT_DD_EN			(1<<0)

/* LDMA_QUEUE_POINTER_REGISTER definition */
#define LDMA_POINTER_DESC_DEPTH	(0x1f<<24)
#define LDMA_POINTER_WR_PTR		(0xf<<0)


#define LDMA_INTERRUPT_MUX_RCPU_BASE		(LDMA_RCPU_LDMA_INTERRUPT_MUX_IRQ0_ENABLE)
#define LDMA_INTERRUPT_MUX_IRQ4_ENABLE		0x20
#define LDMA_INTERRUPT_MUX_IRQ4_STATUS		0x24

#define LDMA_COPY_DONE_POLL_NUM	20000
#define LDMA_RCPU_QUEUE_BASE(queue_id)	(LDMA_QUEUE_RCPU_BASE + queue_id * LDMA_QUEUE_RCPU_REG_SIZE)

static uint32_t ldma_init = 0;
#if 1//def TAROKO_0
#define LDMA_RCPU_QUEUE_OFFSET	0
uint32_t ldma_rcpu_queue_min = LDMA_RCPU_QUEUE_NUMBER_MIN;
#else
#define LDMA_RCPU_QUEUE_OFFSET	LDMA_RCPU_QUEUE_NUMBER
uint32_t ldma_rcpu_queue_min = 12;
#endif

int aal_ldma_polling_for_complete(uint32_t queue_id)
{
	int reg_v, loop = 0;
	uint32_t baseAddress = LDMA_RCPU_QUEUE_BASE(queue_id);

	if (queue_id < LDMA_RCPU_QUEUE_NUMBER_MIN || queue_id > LDMA_RCPU_QUEUE_NUMBER_MAX)
	{
		printk("[%s] queue_id(%d) is out of range(%d~%d)\n", __FUNCTION__, queue_id, LDMA_RCPU_QUEUE_NUMBER_MIN, LDMA_RCPU_QUEUE_NUMBER_MAX);
		return AAL_E_INVALID;
	}
	
	/* After LDMA done */
	for (loop = 0; loop < LDMA_COPY_DONE_POLL_NUM; loop++) 
	{
		reg_v = CA_LDMA_REG_READ(baseAddress + LDMA_QUEUE_POINTER_REGISTER);
		if (((reg_v & 0xff)==((reg_v & 0xff00)>>8)) && ((reg_v & LDMA_POINTER_DESC_DEPTH)==0))
			break;
	}
	if (loop == LDMA_COPY_DONE_POLL_NUM) 
	{
		printk("[WARNING] LDMA hardware error queue %d, reg_v=0x%x \n",queue_id, reg_v);
		CA_LDMA_REG_WRITE(baseAddress + LDMA_QUEUE_CONTROL_REGISTER, LDMA_CHAN_RESET);
		//k_busy_wait(10);
		CA_LDMA_REG_WRITE(baseAddress + LDMA_QUEUE_CONTROL_REGISTER, 0);
		CA_LDMA_REG_WRITE(baseAddress + LDMA_QUEUE_CONTROL_REGISTER, LDMA_CHAN_ENABLE);
		return AAL_E_TIMEOUT;
	}
	
	return AAL_E_OK;
}


int aal_ldma_async_copy(uint32_t queue_id, dma_addr_t dst, dma_addr_t src, uint32_t len)
{
	int loop = 0, length=len;
	uint32_t baseAddress = LDMA_RCPU_QUEUE_BASE(queue_id);
	uint32_t data0 = 0, data1 =0, data2 = 0;

	//printk("aal_ldma_async_copy: queue_id %d 0x%x\n", queue_id, baseAddress);

	if (queue_id < LDMA_RCPU_QUEUE_NUMBER_MIN || queue_id > LDMA_RCPU_QUEUE_NUMBER_MAX)
	{
		printk("[%s] queue_id(%d) is out of range(%d~%d)\n", __FUNCTION__, queue_id, LDMA_RCPU_QUEUE_NUMBER_MIN, LDMA_RCPU_QUEUE_NUMBER_MAX);
		return AAL_E_INVALID;
	}
	if(dst==src || len == 0)
		return AAL_E_OK;

	/* Get free HW desc from LDMA register */

	/* Programming sequence on LDMA:
	 * Data2 -> Data1 -> Data0
	 * HW wrt_prt increase once Data0 be write!
	*/
	while (length > 0) {
		data0 = src + loop * LDMA_MAX_LEN_IN_DESC;
		data1 = dst + loop * LDMA_MAX_LEN_IN_DESC;
		data2 = (length >= LDMA_MAX_LEN_IN_DESC) ? 0x0FFF : (length - 1);
		//if (w_zero)
			//data2 |= LDMA_WR_ZERO_TRN;

		CA_LDMA_REG_WRITE(baseAddress + LDMA_QUEUE_DESCRIPTOR_DATA1, data1);
		CA_LDMA_REG_WRITE(baseAddress + LDMA_QUEUE_DESCRIPTOR_DATA2, data2);
		CA_LDMA_REG_WRITE(baseAddress + LDMA_QUEUE_DESCRIPTOR_DATA0, data0);
		
		length -= LDMA_MAX_LEN_IN_DESC;
		loop++;
	}
	
	return AAL_E_OK;
}


int aal_ldma_sync_copy(uint32_t queue_id, dma_addr_t dst, dma_addr_t src, uint32_t len)
{
	int aal_ret;
	
	aal_ret = aal_ldma_async_copy(queue_id, dst, src, len);
	if(aal_ret != AAL_E_OK)
		return aal_ret;
	else
		return aal_ldma_polling_for_complete(queue_id);
}

int aal_ldma_init(void)
{
	uint32_t i, cnt, ldma_rcpu_queue_start = 0;
	uint32_t val;
	uint32_t baseAddress,queue_id;

	if (ldma_init)
		return AAL_E_OK;

		/* Assign all queue to host CPU */
	//writel(0, LDMA_LDMA_GLB_QUEUE_ASSIGN_REGISTER);
	CA_LDMA_REG_WRITE(LDMA_GLB_QUEUE_ASSIGN_REGISTER, 0x0000);
	//writel(0x00800000, LDMA_LDMA_GLB_LDMA_RATE_LIMITER);
	CA_LDMA_REG_WRITE(LDMA_GLB_LDMA_RATE_LIMITER, 0x00800000);
	//CA_LDMA_REG_WRITE(LDMA_AXIM2_CONFIG, 0x2FF);


	for(queue_id=LDMA_RCPU_QUEUE_NUMBER_MIN; queue_id<=LDMA_RCPU_QUEUE_NUMBER_MAX; queue_id++)
	{
		baseAddress = LDMA_RCPU_QUEUE_BASE(queue_id);
			/* Disable LDMA first */
		/* Reset */
		CA_LDMA_REG_WRITE(baseAddress + LDMA_QUEUE_CONTROL_REGISTER, LDMA_CHAN_RESET);

		//k_busy_wait(10);
		CA_LDMA_REG_WRITE(baseAddress + LDMA_QUEUE_CONTROL_REGISTER, 0);

		/* Enable IRQ */
		CA_LDMA_REG_WRITE(baseAddress + LDMA_QUEUE_INTERRUPT_ENABLE, (LDMA_INT_DD_EN | LDMA_INT_FOV_EN));

		/* Enable LDMA */
		CA_LDMA_REG_WRITE(baseAddress + LDMA_QUEUE_CONTROL_REGISTER, LDMA_CHAN_ENABLE);
	}

	ldma_init = 1;

	return AAL_E_OK;
}

EXPORT_SYMBOL(aal_ldma_init);
EXPORT_SYMBOL(aal_ldma_polling_for_complete);
EXPORT_SYMBOL(aal_ldma_async_copy);
EXPORT_SYMBOL(aal_ldma_sync_copy);

