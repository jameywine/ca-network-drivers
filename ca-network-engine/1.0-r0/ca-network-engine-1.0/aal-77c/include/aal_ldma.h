#ifndef _AAL_LDMA_H_
#define _AAL_LDMA_H_

#include <soc/cortina/registers.h>
#include "aal_table.h"
#include "aal_common.h"


extern uint32_t ldma_rcpu_queue_min;
#if 1//def TAROKO_0
#define LDMA_RCPU_QUEUE_NUMBER		4
#define LDMA_RCPU_QUEUE_NUMBER_MIN	8//ldma_rcpu_queue_min
#else
#define LDMA_RCPU_QUEUE_NUMBER		4
#define LDMA_RCPU_QUEUE_NUMBER_MIN	12//ldma_rcpu_queue_min
#endif
#define LDMA_TOTAL_QUEUE_NUMBER		APB1_LDMA_RCPU_LDMA_QUEUE_COUNT
#define LDMA_RCPU_QUEUE_NUMBER_MAX	(LDMA_RCPU_QUEUE_NUMBER_MIN + LDMA_RCPU_QUEUE_NUMBER - 1)


#define LDMA_MAX_DESC_SIZE				16
#define LDMA_MAX_LEN_IN_DESC			4096

int aal_ldma_init(void);
int aal_ldma_polling_for_complete(uint32_t queue_id);
int aal_ldma_async_copy(uint32_t queue_id, dma_addr_t dst, dma_addr_t src, uint32_t len);
int aal_ldma_sync_copy(uint32_t queue_id, dma_addr_t dst, dma_addr_t src, uint32_t len);

#endif /*_AAL_LDMA_H_ */
