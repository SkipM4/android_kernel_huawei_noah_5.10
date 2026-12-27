// SPDX-License-Identifier: GPL-2.0-only
/* One-shot recovery for a tethered NEXT bring-up kernel without a UDC. */
#include <linux/kernel.h>
#include <linux/next_boot.h>
#include <linux/reboot.h>
#include <linux/suspend.h>
#include <linux/syscalls.h>
#include <linux/timekeeping.h>
#include <linux/workqueue.h>
#include <asm/system_misc.h>
#include <chipset_common/hwpower/common_module/power_cmdline.h>

#define TRIAL_HDC_READY	BIT(0)
#define TRIAL_PENDING	BIT(1)
#define TRIAL_ARMED	(TRIAL_HDC_READY | TRIAL_PENDING)
#define TRIAL_STOPPED	BIT(2)

static atomic_t trial_state = ATOMIC_INIT(0);
static time64_t trial_expiry;

static bool trial_can_restart(void)
{
	return atomic_read(&trial_state) == TRIAL_ARMED &&
		ktime_get_boottime_seconds() <= trial_expiry &&
		READ_ONCE(system_state) == SYSTEM_RUNNING && READ_ONCE(arm_pm_restart);
}

static void trial_timeout(struct work_struct *work)
{
	char cmd[] = "bootloader";

	if (!trial_can_restart())
		return;
	ksys_sync();
	if (!mutex_trylock(&system_transition_mutex))
		return;
	/* Sync can take long enough for the controller or a shutdown to arrive. */
	if (trial_can_restart() &&
	    atomic_cmpxchg(&trial_state, TRIAL_ARMED, TRIAL_STOPPED) == TRIAL_ARMED) {
		next_boot_mark(NEXT_BOOT_USB_FALLBACK);
		kernel_restart(cmd);
	}
	mutex_unlock(&system_transition_mutex);
}
static DECLARE_DELAYED_WORK(trial_work, trial_timeout);

void next_trial_cancel(void)
{
	atomic_or(TRIAL_STOPPED, &trial_state);
	cancel_delayed_work(&trial_work);
}

static void trial_signal(int event)
{
	time64_t seconds = ktime_get_boottime_seconds();
	int before = atomic_fetch_or(event, &trial_state);

	/* Either callback can run first. Never renew or rearm the deadline. */
	if ((before | event) != TRIAL_ARMED || before == TRIAL_ARMED)
		return;
	if (seconds >= 60 || power_cmdline_is_factory_mode() ||
	    power_cmdline_is_recovery_mode() || power_cmdline_is_erecovery_mode() ||
	    power_cmdline_is_powerdown_charging_mode()) {
		next_trial_cancel();
		return;
	}
	/* Do not restart long after a suspended test resumes. */
	trial_expiry = seconds + DIV_ROUND_UP(CONFIG_NEXT_USB_FALLBACK_TIMEOUT_MS, 1000) + 30;
	if (queue_delayed_work(system_freezable_wq, &trial_work,
			       msecs_to_jiffies(CONFIG_NEXT_USB_FALLBACK_TIMEOUT_MS)))
		next_boot_mark(NEXT_BOOT_USB_TRIAL_ARMED);
}

void next_trial_hdc_ready(void)
{
	trial_signal(TRIAL_HDC_READY);
}

void next_trial_pending(void)
{
	trial_signal(TRIAL_PENDING);
}
