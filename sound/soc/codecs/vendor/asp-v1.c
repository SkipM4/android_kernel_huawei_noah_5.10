// SPDX-License-Identifier: GPL-2.0
/* HiSilicon Baltimore ASP V1 digital audio paths */
#include <linux/clk.h>
#include <linux/iopoll.h>
#include <linux/module.h>
#include <linux/of.h>
#include <linux/pinctrl/consumer.h>
#include <linux/platform_device.h>
#include <linux/pm_runtime.h>
#include <linux/regulator/consumer.h>
#include <sound/soc.h>

#define ASP_RESET_EN		0x000
#define ASP_RESET_DIS		0x004
#define ASP_GATE_EN		0x00c
#define ASP_DSP_LOCK		0x090
#define ASP_CODEC_DMA_SEL	0x218

/* DAPM-only switches live outside the codec MMIO range. */
#define ASP_SW(n)		(0x1000 + (n) * 4)

struct asp_codec {
	void __iomem *base;
	void __iomem *cfg;
	struct regulator *supply;
	struct clk_bulk_data clocks[2];
	u32 switches[3];
	u32 ultra_i2s;
	bool pll_active;
	bool powered_down;
};

struct asp_step {
	u32 reg;
	u32 mask;
	u32 value;
	bool shared;
};

struct asp_sequence {
	const struct asp_step *steps;
	unsigned int count;
};

struct asp_path {
	struct asp_sequence up;
	struct asp_sequence down;
};

#define ASP_SET(r, b)		{ (r), BIT(b), BIT(b) }
#define ASP_CLEAR(r, b)		{ (r), BIT(b), 0 }
#define ASP_DSP_SET(r, b)	{ (r), BIT(b), BIT(b), true }
#define ASP_DSP_CLEAR(r, b)	{ (r), BIT(b), 0, true }
#define ASP_FIFO_DELAY		{ .mask = 0 }
#define ASP_SEQUENCE(s)		{ (s), ARRAY_SIZE(s) }
#define ASP_PRE_POST		(SND_SOC_DAPM_PRE_PMU | SND_SOC_DAPM_POST_PMD)
#define ASP_POST_PRE		(SND_SOC_DAPM_POST_PMU | SND_SOC_DAPM_PRE_PMD)
#define ASP_EVENT(n, path, flags) \
	.name = (n), .reg = SND_SOC_NOPM, .event = asp_path_event, \
	.event_flags = (flags), .priv = (void *)&(path)
#define ASP_SWITCH(n, ctl, path, flags) \
	{ .id = snd_soc_dapm_switch, .kcontrol_news = (ctl), .num_kcontrols = 1, \
	  ASP_EVENT(n, path, flags) }
#define ASP_PGA(n, seq, path, flags) \
	{ .id = snd_soc_dapm_pga, .subseq = (seq), ASP_EVENT(n, path, flags) }

static int asp_path_event(struct snd_soc_dapm_widget *w,
			  struct snd_kcontrol *ctl, int event);
static int asp_pll_event(struct snd_soc_dapm_widget *w,
			 struct snd_kcontrol *ctl, int event);

#include "asp-v1-tables.h"

static void asp_put(struct device *dev)
{
	pm_runtime_mark_last_busy(dev);
	pm_runtime_put_autosuspend(dev);
}

static unsigned int asp_read(struct snd_soc_component *component, unsigned int reg)
{
	struct asp_codec *asp = snd_soc_component_get_drvdata(component);
	u32 val;
	int ret;

	if (reg >= ASP_SW(0) && reg <= ASP_SW(2))
		return asp->switches[(reg - ASP_SW(0)) / 4];
	if (reg > 0x28c || !IS_ALIGNED(reg, 4))
		return -EINVAL;
	ret = pm_runtime_resume_and_get(component->dev);
	if (ret < 0)
		return ret;
	val = readl(asp->base + reg);
	asp_put(component->dev);
	return val;
}

static int asp_write(struct snd_soc_component *component, unsigned int reg,
		     unsigned int val)
{
	struct asp_codec *asp = snd_soc_component_get_drvdata(component);
	int ret;

	if (reg >= ASP_SW(0) && reg <= ASP_SW(2)) {
		asp->switches[(reg - ASP_SW(0)) / 4] = val;
		return 0;
	}
	if (reg > 0x28c || !IS_ALIGNED(reg, 4))
		return -EINVAL;
	ret = pm_runtime_resume_and_get(component->dev);
	if (ret < 0)
		return ret;
	writel(val, asp->base + reg);
	asp_put(component->dev);
	return 0;
}

/* Hold runtime power across the entire FIFO reset or clock transition. */
static int asp_run(struct snd_soc_component *component, struct asp_sequence seq)
{
	struct asp_codec *asp = snd_soc_component_get_drvdata(component);
	void __iomem *lock = asp->cfg + ASP_DSP_LOCK;
	unsigned int i;
	u32 busy;
	int ret;

	ret = pm_runtime_resume_and_get(component->dev);
	if (ret < 0)
		return ret;
	for (i = 0; i < seq.count; i++) {
		const struct asp_step *step = &seq.steps[i];

		if (!step->mask) {
			udelay(1);
			continue;
		}
		if (step->shared) {
			ret = readl_poll_timeout_atomic(lock, busy, !busy, 10, 3000);
			if (ret) {
				dev_err(component->dev, "DSP busy at %#x\n", step->reg);
				break;
			}
			writel(1, lock);
		}
		ret = snd_soc_component_update_bits(component, step->reg,
						    step->mask, step->value);
		if (step->shared)
			writel(0, lock);
		if (ret < 0)
			break;
	}
	asp_put(component->dev);
	return ret < 0 ? ret : 0;
}

static int asp_path_event(struct snd_soc_dapm_widget *w,
			  struct snd_kcontrol *ctl, int event)
{
	struct snd_soc_component *component = snd_soc_dapm_to_component(w->dapm);
	struct asp_codec *asp = snd_soc_component_get_drvdata(component);
	const struct asp_path *path = w->priv;

	if (path == &i2s2_ultra_pll_trk_path && !asp->ultra_i2s)
		path = &i2s2_ultra_pll_trk_s1_path;
	return asp_run(component, SND_SOC_DAPM_EVENT_ON(event) ? path->up : path->down);
}

static int asp_pll_event(struct snd_soc_dapm_widget *w,
			 struct snd_kcontrol *ctl, int event)
{
	struct snd_soc_component *component = snd_soc_dapm_to_component(w->dapm);
	struct asp_codec *asp = snd_soc_component_get_drvdata(component);

	asp->pll_active = SND_SOC_DAPM_EVENT_ON(event);
	return 0;
}

static void asp_init_hw(struct asp_codec *asp)
{
	const struct asp_step *step;
	unsigned int i;
	u32 val;

	writel(BIT(9), asp->cfg + ASP_RESET_EN);
	writel(BIT(9), asp->cfg + ASP_RESET_DIS);
	writel(BIT(3), asp->cfg + ASP_GATE_EN);
	val = readl(asp->cfg + ASP_CODEC_DMA_SEL);
	writel(val | BIT(17), asp->cfg + ASP_CODEC_DMA_SEL);
	for (i = 0; i < ARRAY_SIZE(asp_init_steps); i++) {
		step = &asp_init_steps[i];
		val = readl(asp->base + step->reg);
		writel((val & ~step->mask) | step->value, asp->base + step->reg);
	}
}

#define ASP_FORMATS (SNDRV_PCM_FMTBIT_S16_LE | SNDRV_PCM_FMTBIT_S24_LE | \
		     SNDRV_PCM_FMTBIT_S24_3LE | SNDRV_PCM_FMTBIT_S32_LE)

static struct snd_soc_dai_driver asp_dai = {
	.name = "asp-codec-codecless-dai",
	.playback = {
		.stream_name = "Playback",
		.channels_min = 2,
		.channels_max = 32,
		.rates = SNDRV_PCM_RATE_8000_384000,
		.formats = ASP_FORMATS,
	},
	.capture = {
		.stream_name = "Capture",
		.channels_min = 1,
		.channels_max = 64,
		.rates = SNDRV_PCM_RATE_8000_384000,
		.formats = ASP_FORMATS,
	},
};

static const struct snd_soc_component_driver asp_component = {
	.name = "asp-codecless",
	.non_legacy_dai_naming = 1,
	.read = asp_read,
	.write = asp_write,
	.controls = asp_controls,
	.num_controls = ARRAY_SIZE(asp_controls),
	.dapm_widgets = asp_widgets,
	.num_dapm_widgets = ARRAY_SIZE(asp_widgets),
	.dapm_routes = asp_routes,
	.num_dapm_routes = ARRAY_SIZE(asp_routes),
};

static int asp_runtime_resume(struct device *dev)
{
	struct asp_codec *asp = dev_get_drvdata(dev);
	int ret;

	ret = clk_bulk_prepare_enable(ARRAY_SIZE(asp->clocks), asp->clocks);
	if (ret)
		return ret;
	ret = pinctrl_pm_select_default_state(dev);
	if (ret)
		clk_bulk_disable_unprepare(ARRAY_SIZE(asp->clocks), asp->clocks);
	return ret;
}

static int asp_runtime_suspend(struct device *dev)
{
	struct asp_codec *asp = dev_get_drvdata(dev);
	int ret;

	ret = pinctrl_pm_select_idle_state(dev);
	if (ret)
		return ret;
	clk_bulk_disable_unprepare(ARRAY_SIZE(asp->clocks), asp->clocks);
	return 0;
}

static int asp_power_on(struct device *dev)
{
	struct asp_codec *asp = dev_get_drvdata(dev);
	int ret;

	ret = regulator_enable(asp->supply);
	if (ret)
		return ret;
	ret = asp_runtime_resume(dev);
	if (ret) {
		regulator_disable(asp->supply);
		return ret;
	}
	asp_init_hw(asp);
	return 0;
}

static int asp_suspend(struct device *dev)
{
	struct asp_codec *asp = dev_get_drvdata(dev);
	int ret;

	/* Keep an active DSP path powered throughout system sleep. */
	ret = pm_runtime_resume_and_get(dev);
	if (ret < 0 || asp->pll_active)
		return ret;
	ret = asp_runtime_suspend(dev);
	if (ret)
		goto put;
	ret = regulator_disable(asp->supply);
	if (ret) {
		asp_runtime_resume(dev);
		goto put;
	}
	asp->powered_down = true;
	return 0;
put:
	asp_put(dev);
	return ret;
}

static int asp_resume(struct device *dev)
{
	struct asp_codec *asp = dev_get_drvdata(dev);
	int ret = 0;

	if (asp->powered_down) {
		ret = asp_power_on(dev);
		asp->powered_down = false;
	}
	asp_put(dev);
	return ret;
}

static const struct dev_pm_ops asp_pm = {
	SET_RUNTIME_PM_OPS(asp_runtime_suspend, asp_runtime_resume, NULL)
	SET_SYSTEM_SLEEP_PM_OPS(asp_suspend, asp_resume)
};

static void asp_power_off(void *data)
{
	struct device *dev = data;
	struct asp_codec *asp = dev_get_drvdata(dev);

	pm_runtime_disable(dev);
	if (!pm_runtime_status_suspended(dev))
		asp_runtime_suspend(dev);
	regulator_disable(asp->supply);
	pm_runtime_set_suspended(dev);
}

static int asp_probe(struct platform_device *pdev)
{
	struct device *dev = &pdev->dev;
	struct resource *res;
	struct asp_codec *asp;
	int ret;

	if (!of_machine_is_compatible("hisilicon,baltimore"))
		return -ENODEV;
	asp = devm_kzalloc(dev, sizeof(*asp), GFP_KERNEL);
	if (!asp)
		return -ENOMEM;
	platform_set_drvdata(pdev, asp);
	asp->base = devm_platform_ioremap_resource(pdev, 0);
	if (IS_ERR(asp->base))
		return PTR_ERR(asp->base);
	/* The ASP configuration page is shared with asp_cfg and the DSP. */
	res = platform_get_resource(pdev, IORESOURCE_MEM, 1);
	if (!res || resource_size(res) < ASP_CODEC_DMA_SEL + sizeof(u32))
		return -EINVAL;
	asp->cfg = devm_ioremap(dev, res->start, resource_size(res));
	if (!asp->cfg)
		return -ENOMEM;
	of_property_read_u32(dev->of_node, "ultra_pll_xfs_i2s_id", &asp->ultra_i2s);
	asp->supply = devm_regulator_get(dev, "asp");
	if (IS_ERR(asp->supply))
		return dev_err_probe(dev, PTR_ERR(asp->supply), "ASP supply\n");
	asp->clocks[0].id = "clk_asp_subsys";
	asp->clocks[1].id = "clk_asp_codec";
	ret = devm_clk_bulk_get(dev, ARRAY_SIZE(asp->clocks), asp->clocks);
	if (ret)
		return dev_err_probe(dev, ret, "ASP clocks\n");
	ret = asp_power_on(dev);
	if (ret)
		return dev_err_probe(dev, ret, "ASP power on\n");
	pm_runtime_get_noresume(dev);
	pm_runtime_set_active(dev);
	pm_runtime_set_autosuspend_delay(dev, 200);
	pm_runtime_use_autosuspend(dev);
	pm_runtime_enable(dev);
	asp_put(dev);
	ret = devm_add_action_or_reset(dev, asp_power_off, dev);
	if (ret)
		return ret;

	/* The DA combine machine binds its CODECLESS_OUTPUT by name. */
	ret = dev_set_name(dev, "asp-codec-codecless");
	if (ret)
		return ret;
	return devm_snd_soc_register_component(dev, &asp_component, &asp_dai, 1);
}

static void asp_shutdown(struct platform_device *pdev)
{
	struct snd_soc_component *component;
	const struct asp_sequence mute = ASP_SEQUENCE(asp_mute_steps);

	component = snd_soc_lookup_component(&pdev->dev, NULL);
	if (component && asp_run(component, mute))
		dev_err(&pdev->dev, "Failed to mute ASP output\n");
}

static const struct of_device_id asp_match[] = {
	{ .compatible = "hisilicon,asp-codec-codecless" },
	{}
};
MODULE_DEVICE_TABLE(of, asp_match);

static struct platform_driver asp_driver = {
	.driver = {
		.name = "asp-codec-codecless",
		.of_match_table = asp_match,
		.pm = &asp_pm,
	},
	.probe = asp_probe,
	.shutdown = asp_shutdown,
};
module_platform_driver(asp_driver);

MODULE_DESCRIPTION("HiSilicon Baltimore ASP V1 digital codec");
MODULE_LICENSE("GPL");
