// SPDX-License-Identifier: GPL-2.0
/*
 * wrong8007: power trigger
 *
 * Copyright (c) 2026, 03C0 (https://03c0.net/)
 */

#include <linux/power_supply.h>
#include <linux/notifier.h>
#include <linux/workqueue.h>
#include <linux/jiffies.h>
#include <linux/atomic.h>
#include <linux/string.h>

#include <wrong8007.h>

#define POWER_READ_RETRIES 5

enum power_event {
    POWER_UNPLUG,
    POWER_PLUG,
    POWER_ANY,
};

static char *supply_name;
module_param_named(power_supply, supply_name, charp, 0000);
MODULE_PARM_DESC(power_supply, "power supply whose online state the power trigger watches (see /sys/class/power_supply)");

static char *power_event;
module_param(power_event, charp, 0000);
MODULE_PARM_DESC(power_event, "unplug, plug or any (default unplug)");

static enum power_event event;
static bool registered;
static atomic_t notified = ATOMIC_INIT(0);

/* Only power_work touches these after init; it never runs concurrently with itself */
static bool stable_online;
static unsigned int read_failures;

static struct delayed_work power_work;

static bool event_matches(bool online)
{
    switch (event) {
    case POWER_UNPLUG:
        return !online;
    case POWER_PLUG:
        return online;
    default:
        return true;
    }
}

/*
 * Reads the watched supply's online state. Looking the supply up by name
 * for every read keeps no reference past the read and keeps watching a
 * supply that registers again under the same name.
 */
static int read_online(bool *online)
{
    union power_supply_propval val;
    struct power_supply *psy;
    int ret;

    psy = power_supply_get_by_name(supply_name);
    if (!psy)
        return -ENODEV;

    ret = power_supply_get_property(psy, POWER_SUPPLY_PROP_ONLINE, &val);
    power_supply_put(psy);
    if (ret)
        return ret;

    *online = val.intval != 0;
    return 0;
}

/*
 * Compares the supply's state with the last stable one. Every change
 * becomes the new stable state and activates when it matches power_event.
 * A failed read is retried a few times per notification.
 */
static void power_work_fn(struct work_struct *work)
{
    bool online;

    if (atomic_xchg(&notified, 0))
        read_failures = 0;

    if (read_online(&online)) {
        if (read_failures < POWER_READ_RETRIES) {
            read_failures++;
            queue_delayed_work(system_power_efficient_wq, &power_work, HZ);
        } else if (read_failures == POWER_READ_RETRIES) {
            read_failures++;
            wb_warn("power supply unreadable, waiting for its next change\n");
        }
        return;
    }
    read_failures = 0;

    if (online == stable_online)
        return;

    stable_online = online;
    if (!event_matches(online))
        return;

    wb_info("power trigger fired\n");
    wrong8007_activate();
}

/* Runs in atomic context on older kernels; the work item reads the supply */
static int power_notifier_cb(struct notifier_block *nb, unsigned long action, void *data)
{
    struct power_supply *changed = data;

    if (action == PSY_EVENT_PROP_CHANGED && !strcmp(changed->desc->name, supply_name)) {
        atomic_set(&notified, 1);
        mod_delayed_work(system_power_efficient_wq, &power_work, 0);
    }

    return NOTIFY_OK;
}

static struct notifier_block power_nb = {
    .notifier_call = power_notifier_cb,
};

static int parse_event(void)
{
    if (!power_event || !*power_event || !strcmp(power_event, "unplug"))
        event = POWER_UNPLUG;
    else if (!strcmp(power_event, "plug"))
        event = POWER_PLUG;
    else if (!strcmp(power_event, "any"))
        event = POWER_ANY;
    else
        return -EINVAL;

    return 0;
}

static int trigger_power_init(void)
{
    struct power_supply *psy;
    bool battery, online;
    int ret;

    if (parse_event()) {
        wb_err("invalid power_event (expected unplug, plug or any)\n");
        return -EINVAL;
    }

    if (!supply_name || !*supply_name) {
        wb_warn("power trigger disabled (no power supply)\n");
        return 0;
    }

    psy = power_supply_get_by_name(supply_name);
    if (!psy) {
        wb_err("no registered power supply matches power_supply\n");
        return -ENODEV;
    }
    battery = psy->desc->type == POWER_SUPPLY_TYPE_BATTERY;
    power_supply_put(psy);

    if (battery) {
        wb_err("power_supply must name a charger or adapter, not a battery\n");
        return -EINVAL;
    }

    if (read_online(&stable_online)) {
        wb_err("power supply reports no online state\n");
        return -EINVAL;
    }

    read_failures = 0;
    atomic_set(&notified, 0);
    INIT_DELAYED_WORK(&power_work, power_work_fn);

    ret = power_supply_reg_notifier(&power_nb);
    if (ret) {
        wb_err("failed to register power supply notifier: %d\n", ret);
        return ret;
    }
    registered = true;

    /* A change before registration sent no notification to this trigger */
    if (!read_online(&online) && online != stable_online)
        mod_delayed_work(system_power_efficient_wq, &power_work, 0);

    wb_info("power trigger initialized\n");
    return 0;
}

static void trigger_power_exit(void)
{
    if (registered) {
        power_supply_unreg_notifier(&power_nb);
        cancel_delayed_work_sync(&power_work);
        registered = false;
    }

    wb_info("power trigger exited\n");
}

struct wrong8007_trigger power_trigger = {
    .name = "power",
    .init = trigger_power_init,
    .exit = trigger_power_exit
};
