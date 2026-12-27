/* SPDX-License-Identifier: GPL-2.0-only */
#ifndef _LINUX_NEXT_BOOT_H
#define _LINUX_NEXT_BOOT_H

/* NEXTBOOT1 and NEXTKMSG1 bit positions; keep in sync with next_hdc_diagnose.py. */
enum next_boot_event {
	NEXT_BOOT_PCH_RETURN,
	NEXT_BOOT_ISP_PROBED,
	NEXT_BOOT_ISP_REQUEST,
	NEXT_BOOT_ISP_POWERED,
	NEXT_BOOT_ISP_ERROR,
	NEXT_BOOT_GADGET_CREATED,
	NEXT_BOOT_HDC_READY,
	NEXT_BOOT_HDC_ERROR,
	NEXT_BOOT_UDC_PRESENT,
	NEXT_BOOT_UDC_PROBE,
	NEXT_BOOT_UDC_ERROR,
	NEXT_BOOT_UDC_BOUND,
	NEXT_BOOT_USB_CONNECTED,
	NEXT_BOOT_USB_CONFIGURED,
	NEXT_BOOT_TYPEC_PROBE,
	NEXT_BOOT_TYPEC_PD_READY,
	NEXT_BOOT_TCPC_NOTIFIER,
	NEXT_BOOT_TYPEC_SINK,
	NEXT_BOOT_RAM_CONSOLE,
	NEXT_BOOT_TCPC_START,
	NEXT_BOOT_DWC3_CONNECT,
	NEXT_BOOT_DWC3_PERIPHERAL,
	NEXT_BOOT_DWC3_CHARGE_ONLY,
	NEXT_BOOT_RADIO_DEFAULTS,
	NEXT_BOOT_RADIO_COMPLETE,
	NEXT_BOOT_RADIO_CMD_ERROR,
	NEXT_BOOT_TCPC_ERROR,
	NEXT_BOOT_ISP_TIME,
	NEXT_BOOT_ISP_POOL_READY,
	NEXT_BOOT_ISP_POOL_ERROR,
	NEXT_BOOT_USB_FALLBACK,
	NEXT_BOOT_USB_TRIAL_ARMED,
};

#ifdef CONFIG_PSTORE_RAM_OHOS_BOOT
void next_boot_mark(enum next_boot_event event);
#else
static inline void next_boot_mark(enum next_boot_event event) {}
#endif

#ifdef CONFIG_NEXT_USB_FALLBACK
void next_trial_hdc_ready(void);
void next_trial_pending(void);
void next_trial_cancel(void);
#else
static inline void next_trial_hdc_ready(void) {}
static inline void next_trial_pending(void) {}
static inline void next_trial_cancel(void) {}
#endif

#endif
