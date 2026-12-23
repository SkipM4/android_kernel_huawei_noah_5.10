#ifndef ITRUSTEE_H_INCLUDED
#define ITRUSTEE_H_INCLUDED

#include <linux/types.h>

struct task_struct;

#define SIQ_DUMP_TIMEOUT 1U
#define SIQ_DUMP_SHELL   2U

void wakeup_tc_siq(uint32_t siq_mode);
bool is_tee_hungtask(struct task_struct *t);

#endif
