/* SPDX-License-Identifier: GPL-2.0 */
/* Baltimore V1 register fields and DAPM graph for NOH 4.2.0.196. */

static const struct snd_kcontrol_new asp_controls[] = {
	/* audio */
	SOC_SINGLE("FS_S1_IF_I2S", 0x014, 13, 7, 0),
	SOC_SINGLE("I2S1_FUNC_MODE", 0x014, 21, 7, 0),
	SOC_SINGLE("I2S1_I2S_DIRECT_MODE", 0x014, 19, 3, 0),
	SOC_SINGLE("I2S1_FRAME_MODE", 0x014, 24, 1, 0),
	SOC_SINGLE("I2S1_RX_CLK_SEL", 0x014, 31, 1, 0),
	SOC_SINGLE("I2S1_TX_CLK_SEL", 0x014, 30, 1, 0),
	SOC_SINGLE("I2S1_TDM_TX_SLOT_SEL_I0", 0x018, 19, 7, 0),
	SOC_SINGLE("I2S1_TDM_TX_SLOT_SEL_V0", 0x018, 16, 7, 0),
	SOC_SINGLE("I2S1_TDM_TX_SLOT_SEL_I1", 0x018, 27, 7, 0),
	SOC_SINGLE("I2S1_TDM_TX_SLOT_SEL_V1", 0x018, 24, 7, 0),
	SOC_SINGLE("I2S1_TDM_TX_SLOT_SEL_I2", 0x01c, 3, 7, 0),
	SOC_SINGLE("I2S1_TDM_TX_SLOT_SEL_V2", 0x01c, 0, 7, 0),
	SOC_SINGLE("I2S1_TDM_TX_SLOT_SEL_I3", 0x01c, 11, 7, 0),
	SOC_SINGLE("I2S1_TDM_TX_SLOT_SEL_V3", 0x01c, 8, 7, 0),
	SOC_SINGLE("I2S1_TDM_RX_CLK_SEL", 0x018, 23, 1, 0),
	SOC_SINGLE("I2S1_TDM_TX_CLK_SEL", 0x018, 22, 1, 0),
	SOC_SINGLE("I2S1_TDM_DIRECT_MODE", 0x018, 5, 3, 0),
	SOC_SINGLE("I2S1_TDM_FRAME_MODE", 0x018, 2, 7, 0),
	SOC_SINGLE("FS_S1_TDM", 0x134, 3, 3, 0),
	SOC_SINGLE("I2S1_TDM_TX_SLOT_SEL_I0_32", 0x270, 25, 1, 0),
	SOC_SINGLE("I2S1_TDM_TX_SLOT_SEL_V0_32", 0x270, 21, 1, 0),
	SOC_SINGLE("I2S1_TDM_TX_SLOT_SEL_I1_32", 0x270, 24, 1, 0),
	SOC_SINGLE("I2S1_TDM_TX_SLOT_SEL_V1_32", 0x270, 20, 1, 0),
	SOC_SINGLE("I2S1_TDM_TX_SLOT_SEL_I2_32", 0x270, 23, 1, 0),
	SOC_SINGLE("I2S1_TDM_TX_SLOT_SEL_V2_32", 0x270, 19, 1, 0),
	SOC_SINGLE("I2S1_TDM_TX_SLOT_SEL_I3_32", 0x270, 22, 1, 0),
	SOC_SINGLE("I2S1_TDM_TX_SLOT_SEL_V3_32", 0x270, 18, 1, 0),
	SOC_SINGLE("I2S1_TDM_TX_SLOT_SEL_I0_16", 0x274, 30, 3, 0),
	SOC_SINGLE("I2S1_TDM_TX_SLOT_SEL_V0_16", 0x274, 22, 3, 0),
	SOC_SINGLE("I2S1_TDM_TX_SLOT_SEL_I1_16", 0x274, 28, 3, 0),
	SOC_SINGLE("I2S1_TDM_TX_SLOT_SEL_V1_16", 0x274, 20, 3, 0),
	SOC_SINGLE("I2S1_TDM_TX_SLOT_SEL_I2_16", 0x274, 26, 3, 0),
	SOC_SINGLE("I2S1_TDM_TX_SLOT_SEL_V2_16", 0x274, 18, 3, 0),
	SOC_SINGLE("I2S1_TDM_TX_SLOT_SEL_I3_16", 0x274, 24, 3, 0),
	SOC_SINGLE("I2S1_TDM_TX_SLOT_SEL_V3_16", 0x274, 16, 3, 0),
	SOC_SINGLE("I2S1_TDM_TX_SLOT_SEL_D0_16", 0x274, 14, 3, 0),
	SOC_SINGLE("I2S1_TDM_TX_SLOT_SEL_D1_16", 0x274, 12, 3, 0),
	SOC_SINGLE("I2S1_TDM_TX_SLOT_SEL_D2_16", 0x274, 10, 3, 0),
	SOC_SINGLE("I2S1_TDM_TX_SLOT_SEL_D3_16", 0x274, 8, 3, 0),
	SOC_SINGLE("I2S1_TDM_TX_SLOT_SEL_VB0_16", 0x274, 6, 3, 0),
	SOC_SINGLE("I2S1_TDM_TX_SLOT_SEL_VB1_16", 0x274, 4, 3, 0),
	SOC_SINGLE("I2S1_TDM_TX_SLOT_SEL_VB2_16", 0x274, 2, 3, 0),
	SOC_SINGLE("I2S1_TDM_TX_SLOT_SEL_VB3_16", 0x274, 0, 3, 0),
	SOC_SINGLE("I2S1_TDM_256_DIRECT_MODE", 0x270, 8, 3, 0),
	SOC_SINGLE("I2S1_TDM_256_FRAME_MODE", 0x270, 6, 3, 0),
	SOC_SINGLE("DACL_MIXER4_S1_GAIN", 0x0b4, 12, 3, 0),
	SOC_SINGLE("DACL_MIXER4_S2_GAIN", 0x0b4, 14, 3, 0),
	SOC_SINGLE("DACL_MIXER4_S3_GAIN", 0x0b4, 16, 3, 0),
	SOC_SINGLE("DACL_MIXER4_S4_GAIN", 0x0b4, 18, 3, 0),
	SOC_SINGLE("DACR_MIXER4_S1_GAIN", 0x0bc, 12, 3, 0),
	SOC_SINGLE("DACR_MIXER4_S2_GAIN", 0x0bc, 14, 3, 0),
	SOC_SINGLE("DACR_MIXER4_S3_GAIN", 0x0bc, 16, 3, 0),
	SOC_SINGLE("DACR_MIXER4_S4_GAIN", 0x0bc, 18, 3, 0),
	SOC_SINGLE("DACL_MIXER4_SRCUP_DIN", 0x128, 6, 3, 0),
	SOC_SINGLE("DACL_MIXER4_SRCUP_DOUT", 0x128, 8, 3, 0),
	SOC_SINGLE("DACL_MIXER4_SRCUP_MODE", 0x0a8, 24, 7, 0),
	SOC_SINGLE("DACR_MIXER4_SRCUP_DIN", 0x128, 10, 3, 0),
	SOC_SINGLE("DACR_MIXER4_SRCUP_DOUT", 0x128, 12, 3, 0),
	SOC_SINGLE("DACR_MIXER4_SRCUP_MODE", 0x0a8, 28, 7, 0),
	SOC_SINGLE("FS_DACL_MIXER4", 0x130, 24, 3, 0),
	SOC_SINGLE("FS_DACR_MIXER4", 0x130, 26, 3, 0),
	SOC_SINGLE("FS_SPA_1_UP_AFIFO", 0x118, 0, 7, 0),
	SOC_SINGLE("FS_SPA_2_UP_AFIFO", 0x118, 3, 7, 0),
	SOC_SINGLE("FS_SPA_3_UP_AFIFO", 0x118, 6, 7, 0),
	SOC_SINGLE("FS_SPA_4_UP_AFIFO", 0x118, 9, 7, 0),
	SOC_SINGLE("FS_AUDIO_L_DN_AFIFO", 0x118, 18, 3, 0),
	SOC_SINGLE("FS_AUDIO_R_DN_AFIFO", 0x118, 20, 3, 0),
	SOC_SINGLE("FS_CODEC3_L_DN_AFIFO", 0x118, 12, 7, 0),
	SOC_SINGLE("FS_CODEC3_R_DN_AFIFO", 0x118, 15, 7, 0),
	SOC_SINGLE("FS_AUDIO_DN_L_PGA", 0x120, 6, 3, 0),
	SOC_SINGLE("FS_AUDIO_DN_R_PGA", 0x120, 8, 3, 0),
	SOC_SINGLE("FS_CODEC3_DN_L_PGA", 0x120, 0, 7, 0),
	SOC_SINGLE("FS_CODEC3_DN_R_PGA", 0x120, 3, 7, 0),
	SOC_SINGLE("AUDIO_DN_L_PGA_BYPASS", 0x058, 10, 1, 0),
	SOC_SINGLE("AUDIO_DN_R_PGA_BYPASS", 0x05c, 10, 1, 0),
	SOC_SINGLE("CODEC3_DN_L_PGA_BYPASS", 0x050, 10, 1, 0),
	SOC_SINGLE("CODEC3_DN_R_PGA_BYPASS", 0x054, 10, 1, 0),
	SOC_SINGLE("AUDIO_DN_L_PGA_GAIN", 0x058, 24, 255, 0),
	SOC_SINGLE("AUDIO_DN_R_PGA_GAIN", 0x05c, 24, 255, 0),
	SOC_SINGLE("CODEC3_DN_L_PGA_GAIN", 0x050, 24, 255, 0),
	SOC_SINGLE("CODEC3_DN_R_PGA_GAIN", 0x054, 24, 255, 0),
	SOC_SINGLE("AUDIO_DN_L_SRCUP_DOUT", 0x124, 20, 3, 0),
	SOC_SINGLE("AUDIO_DN_L_SRCUP_DIN", 0x124, 18, 3, 0),
	SOC_SINGLE("AUDIO_DN_L_SRCUP_MODE", 0x0a8, 8, 7, 0),
	SOC_SINGLE("AUDIO_DN_R_SRCUP_DOUT", 0x124, 24, 3, 0),
	SOC_SINGLE("AUDIO_DN_R_SRCUP_DIN", 0x124, 22, 3, 0),
	SOC_SINGLE("AUDIO_DN_R_SRCUP_MODE", 0x0a8, 12, 7, 0),
	SOC_SINGLE("CODEC3_DN_L_SRCUP_DOUT", 0x124, 9, 7, 0),
	SOC_SINGLE("CODEC3_DN_L_SRCUP_DIN", 0x124, 6, 7, 0),
	SOC_SINGLE("CODEC3_DN_L_SRCUP_MODE", 0x0a8, 0, 7, 0),
	SOC_SINGLE("CODEC3_DN_R_SRCUP_DOUT", 0x124, 15, 7, 0),
	SOC_SINGLE("CODEC3_DN_R_SRCUP_DIN", 0x124, 12, 7, 0),
	SOC_SINGLE("CODEC3_DN_R_SRCUP_MODE", 0x0a8, 4, 7, 0),
	/* play_dn_8pa */
	SOC_SINGLE("FS_MDM_5G_L_DN_AFIFO", 0x11c, 12, 7, 0),
	SOC_SINGLE("FS_MDM_5G_R_DN_AFIFO", 0x11c, 15, 7, 0),
	SOC_SINGLE("FS_MDM5G_DN_L_PGA", 0x190, 18, 7, 0),
	SOC_SINGLE("FS_MDM5G_DN_R_PGA", 0x190, 21, 7, 0),
	SOC_SINGLE("ULTR_DN_L_PGA_BYPASS", 0x280, 10, 1, 0),
	SOC_SINGLE("ULTR_DN_R_PGA_BYPASS", 0x284, 10, 1, 0),
	SOC_SINGLE("MDM5G_DN_L_PGA_BYPASS", 0x1a4, 10, 1, 0),
	SOC_SINGLE("MDM5G_DN_R_PGA_BYPASS", 0x1a8, 10, 1, 0),
	SOC_SINGLE("ULTR_DN_L_PGA_GAIN", 0x280, 24, 255, 0),
	SOC_SINGLE("ULTR_DN_R_PGA_GAIN", 0x284, 24, 255, 0),
	SOC_SINGLE("MDM5G_DN_L_PGA_GAIN", 0x1a8, 24, 255, 0),
	SOC_SINGLE("MDM5G_DN_R_PGA_GAIN", 0x1a4, 24, 255, 0),
	/* uplink */
	SOC_SINGLE("ADC1_UP_PGA_BYPASS", 0x094, 10, 1, 0),
	SOC_SINGLE("ADC2_UP_PGA_BYPASS", 0x098, 10, 1, 0),
	SOC_SINGLE("ADC3_UP_PGA_BYPASS", 0x09c, 10, 1, 0),
	SOC_SINGLE("ADC4_UP_PGA_BYPASS", 0x0a0, 10, 1, 0),
	SOC_SINGLE("ADC5_UP_PGA_BYPASS", 0x0a4, 10, 1, 0),
	SOC_SINGLE("ADC6_UP_PGA_BYPASS", 0x180, 10, 1, 0),
	SOC_SINGLE("ADC7_UP_PGA_BYPASS", 0x17c, 10, 1, 0),
	SOC_SINGLE("ADC8_UP_PGA_BYPASS", 0x178, 10, 1, 0),
	SOC_SINGLE("AUDIO_UP_L_PGA_BYPASS", 0x064, 10, 1, 0),
	SOC_SINGLE("AUDIO_UP_R_PGA_BYPASS", 0x068, 10, 1, 0),
	SOC_SINGLE("VOICE_UP_L_PGA_BYPASS", 0x06c, 10, 1, 0),
	SOC_SINGLE("VOICE_UP_R_PGA_BYPASS", 0x070, 10, 1, 0),
	SOC_SINGLE("ASP_CODEC_MIC3_UP_PGA_BYPASS", 0x074, 10, 1, 0),
	SOC_SINGLE("ASP_CODEC_MIC4_UP_PGA_BYPASS", 0x078, 10, 1, 0),
	SOC_SINGLE("ASP_CODEC_MIC5_UP_PGA_BYPASS", 0x174, 10, 1, 0),
	SOC_SINGLE("ASP_CODEC_MIC6_UP_PGA_BYPASS", 0x170, 10, 1, 0),
	SOC_SINGLE("ASP_CODEC_MIC7_UP_PGA_BYPASS", 0x16c, 10, 1, 0),
	SOC_SINGLE("ASP_CODEC_MIC8_UP_PGA_BYPASS", 0x168, 10, 1, 0),
	SOC_SINGLE("ADC1_PGA_GAIN", 0x094, 24, 255, 0),
	SOC_SINGLE("ADC2_PGA_GAIN", 0x098, 24, 255, 0),
	SOC_SINGLE("ADC3_PGA_GAIN", 0x09c, 24, 255, 0),
	SOC_SINGLE("ADC4_PGA_GAIN", 0x0a0, 24, 255, 0),
	SOC_SINGLE("ADC5_PGA_GAIN", 0x0a4, 24, 255, 0),
	SOC_SINGLE("ADC6_PGA_GAIN", 0x180, 24, 255, 0),
	SOC_SINGLE("ADC7_PGA_GAIN", 0x17c, 24, 255, 0),
	SOC_SINGLE("ADC8_PGA_GAIN", 0x178, 24, 255, 0),
	SOC_SINGLE("AUDIO_UP_L_PGA_GAIN", 0x064, 24, 255, 0),
	SOC_SINGLE("AUDIO_UP_R_PGA_GAIN", 0x068, 24, 255, 0),
	SOC_SINGLE("VOICE_UP_L_PGA_GAIN", 0x06c, 24, 255, 0),
	SOC_SINGLE("VOICE_UP_R_PGA_GAIN", 0x070, 24, 255, 0),
	SOC_SINGLE("ASP_CODEC_MIC3_PGA_GAIN", 0x074, 24, 255, 0),
	SOC_SINGLE("ASP_CODEC_MIC4_PGA_GAIN", 0x078, 24, 255, 0),
	SOC_SINGLE("ASP_CODEC_MIC5_PGA_GAIN", 0x174, 24, 255, 0),
	SOC_SINGLE("ASP_CODEC_MIC6_PGA_GAIN", 0x170, 24, 255, 0),
	SOC_SINGLE("ASP_CODEC_MIC7_PGA_GAIN", 0x16c, 24, 255, 0),
	SOC_SINGLE("ASP_CODEC_MIC8_PGA_GAIN", 0x168, 24, 255, 0),
	SOC_SINGLE("ADC1_CIC_6SEL", 0x28c, 0, 1, 0),
	SOC_SINGLE("ADC2_CIC_6SEL", 0x28c, 1, 1, 0),
	SOC_SINGLE("ADC3_CIC_6SEL", 0x28c, 2, 1, 0),
	SOC_SINGLE("ADC4_CIC_6SEL", 0x28c, 3, 1, 0),
	SOC_SINGLE("ADC5_CIC_6SEL", 0x28c, 4, 1, 0),
	SOC_SINGLE("ADC6_CIC_6SEL", 0x28c, 5, 1, 0),
	SOC_SINGLE("ADC7_CIC_6SEL", 0x28c, 6, 1, 0),
	SOC_SINGLE("ADC8_CIC_6SEL", 0x28c, 7, 1, 0),
	SOC_SINGLE("FS_AUDIO_UP_L_FIFO", 0x11c, 28, 3, 0),
	SOC_SINGLE("FS_AUDIO_UP_R_FIFO", 0x11c, 30, 3, 0),
	SOC_SINGLE("FS_VOICE_UP_L_FIFO", 0x11c, 0, 7, 0),
	SOC_SINGLE("FS_VOICE_UP_R_FIFO", 0x11c, 3, 7, 0),
	SOC_SINGLE("FS_MIC3_UP_FIFO", 0x11c, 6, 7, 0),
	SOC_SINGLE("FS_MIC4_UP_FIFO", 0x11c, 9, 7, 0),
	SOC_SINGLE("FS_MIC5_UP_FIFO", 0x18c, 12, 7, 0),
	SOC_SINGLE("FS_MIC6_UP_FIFO", 0x18c, 15, 7, 0),
	SOC_SINGLE("FS_MIC7_UP_FIFO", 0x18c, 18, 7, 0),
	SOC_SINGLE("FS_MIC8_UP_FIFO", 0x18c, 21, 7, 0),
	SOC_SINGLE("AUDIO_UP_L_SRCDN_DIN", 0x128, 14, 3, 0),
	SOC_SINGLE("AUDIO_UP_L_SRCDN_DOUT", 0x128, 16, 3, 0),
	SOC_SINGLE("AUDIO_UP_L_SRCDN_MODE", 0x0ac, 0, 7, 0),
	SOC_SINGLE("AUDIO_UP_R_SRCDN_DIN", 0x128, 18, 3, 0),
	SOC_SINGLE("AUDIO_UP_R_SRCDN_DOUT", 0x128, 20, 3, 0),
	SOC_SINGLE("AUDIO_UP_R_SRCDN_MODE", 0x0ac, 4, 7, 0),
	SOC_SINGLE("VOICE_UP_L_SRCDN_DIN", 0x128, 22, 3, 0),
	SOC_SINGLE("VOICE_UP_L_SRCDN_DOUT", 0x128, 24, 7, 0),
	SOC_SINGLE("VOICE_UP_L_SRCDN_MODE", 0x0ac, 8, 7, 0),
	SOC_SINGLE("VOICE_UP_R_SRCDN_DIN", 0x128, 27, 3, 0),
	SOC_SINGLE("VOICE_UP_R_SRCDN_DOUT", 0x128, 29, 7, 0),
	SOC_SINGLE("VOICE_UP_R_SRCDN_MODE", 0x0ac, 12, 7, 0),
	SOC_SINGLE("MIC3_UP_SRCDN_DIN", 0x12c, 0, 7, 0),
	SOC_SINGLE("MIC3_UP_SRCDN_DOUT", 0x12c, 3, 7, 0),
	SOC_SINGLE("MIC3_UP_SRCDN_MODE", 0x0ac, 16, 7, 0),
	SOC_SINGLE("MIC4_UP_SRCDN_DIN", 0x12c, 6, 7, 0),
	SOC_SINGLE("MIC4_UP_SRCDN_DOUT", 0x12c, 9, 7, 0),
	SOC_SINGLE("MIC4_UP_SRCDN_MODE", 0x0ac, 20, 7, 0),
	SOC_SINGLE("MIC5_UP_SRCDN_DOUT", 0x130, 16, 7, 0),
	SOC_SINGLE("MIC5_UP_SRCDN_MODE", 0x0b0, 16, 7, 0),
	SOC_SINGLE("MIC6_UP_SRCDN_DOUT", 0x130, 19, 7, 0),
	SOC_SINGLE("MIC6_UP_SRCDN_MODE", 0x0b0, 20, 7, 0),
	SOC_SINGLE("MIC7_UP_SRCDN_DOUT", 0x190, 12, 7, 0),
	SOC_SINGLE("MIC7_UP_SRCDN_MODE", 0x0b0, 24, 7, 0),
	SOC_SINGLE("MIC8_UP_SRCDN_DOUT", 0x190, 15, 7, 0),
	SOC_SINGLE("MIC8_UP_SRCDN_MODE", 0x0b0, 28, 7, 0),
	SOC_SINGLE("FS_AUDIO_UP_L_PGA", 0x120, 10, 3, 0),
	SOC_SINGLE("FS_AUDIO_UP_R_PGA", 0x120, 12, 3, 0),
	SOC_SINGLE("FS_VOICE_UP_L_PGA", 0x120, 14, 7, 0),
	SOC_SINGLE("FS_VOICE_UP_R_PGA", 0x120, 17, 7, 0),
	SOC_SINGLE("FS_MIC3_UP_PGA", 0x120, 20, 7, 0),
	SOC_SINGLE("FS_MIC4_UP_PGA", 0x120, 23, 7, 0),
	SOC_SINGLE("FS_MIC5_UP_PGA", 0x190, 0, 7, 0),
	SOC_SINGLE("FS_MIC6_UP_PGA", 0x190, 3, 7, 0),
	SOC_SINGLE("FS_MIC7_UP_PGA", 0x190, 6, 7, 0),
	SOC_SINGLE("FS_MIC8_UP_PGA", 0x190, 9, 7, 0),
	/* au_pa */
	SOC_SINGLE("DACL_SPA_SRCUP_CLKEN", 0x0c8, 17, 1, 0),
	SOC_SINGLE("DACR_SPA_SRCUP_CLKEN", 0x0c8, 16, 1, 0),
	SOC_SINGLE("DACL_SPA_SRCUP_MODE", 0x288, 24, 7, 0),
	SOC_SINGLE("DACR_SPA_SRCUP_MODE", 0x288, 28, 7, 0),
	SOC_SINGLE("AU_DIRECT_LOOP", 0x110, 2, 3, 0),
	SOC_SINGLE("CLASSH_L_BYPASS", 0x1c0, 31, 1, 0),
	SOC_SINGLE("CLASSH_L_FALL_DELAY", 0x1c0, 16, 0x7fff, 0),
	SOC_SINGLE("CLASSH_L_DO_CFG", 0x1c0, 8, 15, 0),
	SOC_SINGLE("CLASSH_L_FALL_DELAY_EN", 0x1c0, 4, 1, 0),
	SOC_SINGLE("CLASSH_L_DN_CFG", 0x1c0, 0, 15, 0),
	SOC_SINGLE("CLASSH_L_FALL_STEP", 0x1c8, 24, 63, 0),
	SOC_SINGLE("CLASSH_L_REG_VCTRL1", 0x1c8, 16, 255, 0),
	SOC_SINGLE("CLASSH_L_EN", 0x1c8, 10, 1, 0),
	SOC_SINGLE("CLASSH_L_DYM_EN", 0x1c8, 9, 1, 0),
	SOC_SINGLE("CLASSH_L_PGA_GAIN", 0x1c8, 0, 511, 0),
	SOC_SINGLE("CLASSH_R_BYPASS", 0x1d0, 31, 1, 0),
	SOC_SINGLE("CLASSH_R_FALL_DELAY", 0x1d0, 16, 0x7fff, 0),
	SOC_SINGLE("CLASSH_R_DO_CFG", 0x1d0, 8, 15, 0),
	SOC_SINGLE("CLASSH_R_FALL_DELAY_EN", 0x1d0, 4, 1, 0),
	SOC_SINGLE("CLASSH_R_DN_CFG", 0x1d0, 0, 15, 0),
	SOC_SINGLE("CLASSH_R_FALL_STEP", 0x1d4, 24, 63, 0),
	SOC_SINGLE("CLASSH_R_REG_VCTRL1", 0x1d4, 16, 255, 0),
	SOC_SINGLE("CLASSH_R_EN", 0x1d4, 10, 1, 0),
	SOC_SINGLE("CLASSH_R_DYM_EN", 0x1d4, 9, 1, 0),
	SOC_SINGLE("CLASSH_R_PGA_GAIN", 0x1d4, 0, 511, 0),
	SOC_SINGLE("LUT_L_REG0_3", 0x1d8, 0, 0x7fffffff, 0),
	SOC_SINGLE("LUT_L_REG4_7", 0x1e0, 0, 0x7fffffff, 0),
	SOC_SINGLE("LUT_L_REG8_11", 0x1e8, 0, 0x7fffffff, 0),
	SOC_SINGLE("LUT_L_REG12_15", 0x1f0, 0, 0x7fffffff, 0),
	SOC_SINGLE("LUT_L_REG16_19", 0x1f8, 0, 0x7fffffff, 0),
	SOC_SINGLE("LUT_L_REG20_23", 0x200, 0, 0x7fffffff, 0),
	SOC_SINGLE("LUT_L_REG24_27", 0x208, 0, 0x7fffffff, 0),
	SOC_SINGLE("LUT_L_REG28_31", 0x210, 0, 0x7fffffff, 0),
	SOC_SINGLE("LUT_L_REG32_35", 0x218, 0, 0x7fffffff, 0),
	SOC_SINGLE("LUT_L_REG36_39", 0x220, 0, 0x7fffffff, 0),
	SOC_SINGLE("LUT_L_REG40_43", 0x228, 0, 0x7fffffff, 0),
	SOC_SINGLE("LUT_L_REG44_47", 0x230, 0, 0x7fffffff, 0),
	SOC_SINGLE("LUT_L_REG48_51", 0x238, 0, 0x7fffffff, 0),
	SOC_SINGLE("LUT_L_REG52_55", 0x240, 0, 0x7fffffff, 0),
	SOC_SINGLE("LUT_L_REG56_59", 0x248, 0, 0x7fffffff, 0),
	SOC_SINGLE("LUT_L_REG60_63", 0x250, 0, 0x7fffffff, 0),
	SOC_SINGLE("LUT_L_REG64_67", 0x258, 0, 0x7fffffff, 0),
	SOC_SINGLE("LUT_R_REG0_3", 0x1dc, 0, 0x7fffffff, 0),
	SOC_SINGLE("LUT_R_REG4_7", 0x1e4, 0, 0x7fffffff, 0),
	SOC_SINGLE("LUT_R_REG8_11", 0x1ec, 0, 0x7fffffff, 0),
	SOC_SINGLE("LUT_R_REG12_15", 0x1f4, 0, 0x7fffffff, 0),
	SOC_SINGLE("LUT_R_REG16_19", 0x1fc, 0, 0x7fffffff, 0),
	SOC_SINGLE("LUT_R_REG20_23", 0x204, 0, 0x7fffffff, 0),
	SOC_SINGLE("LUT_R_REG24_27", 0x20c, 0, 0x7fffffff, 0),
	SOC_SINGLE("LUT_R_REG28_31", 0x214, 0, 0x7fffffff, 0),
	SOC_SINGLE("LUT_R_REG32_35", 0x21c, 0, 0x7fffffff, 0),
	SOC_SINGLE("LUT_R_REG36_39", 0x224, 0, 0x7fffffff, 0),
	SOC_SINGLE("LUT_R_REG40_43", 0x22c, 0, 0x7fffffff, 0),
	SOC_SINGLE("LUT_R_REG44_47", 0x234, 0, 0x7fffffff, 0),
	SOC_SINGLE("LUT_R_REG48_51", 0x23c, 0, 0x7fffffff, 0),
	SOC_SINGLE("LUT_R_REG52_55", 0x244, 0, 0x7fffffff, 0),
	SOC_SINGLE("LUT_R_REG56_59", 0x24c, 0, 0x7fffffff, 0),
	SOC_SINGLE("LUT_R_REG60_63", 0x254, 0, 0x7fffffff, 0),
	SOC_SINGLE("LUT_R_REG64_67", 0x25c, 0, 0x7fffffff, 0),
	/* btfm */
	SOC_SINGLE("I2S2_TX_L_SRCDN_CLKEN", 0x00c, 0, 1, 0),
	SOC_SINGLE("I2S2_TX_L_SRCDN_DIN", 0x130, 6, 3, 0),
	SOC_SINGLE("I2S2_TX_L_SRCDN_DOUT", 0x130, 8, 7, 0),
	SOC_SINGLE("I2S2_TX_L_SRCDN_MODE", 0x0b0, 8, 7, 0),
	SOC_SINGLE("I2S2_TX_R_SRCDN_CLKEN", 0x00c, 1, 1, 0),
	SOC_SINGLE("I2S2_TX_R_SRCDN_DIN", 0x130, 11, 3, 0),
	SOC_SINGLE("I2S2_TX_R_SRCDN_DOUT", 0x130, 13, 7, 0),
	SOC_SINGLE("I2S2_TX_R_SRCDN_MODE", 0x0b0, 12, 7, 0),
	SOC_SINGLE("I2S2_RX_L_SRCUP_CLKEN", 0x008, 17, 1, 0),
	SOC_SINGLE("I2S2_RX_L_SRCUP_DIN", 0x124, 26, 7, 0),
	SOC_SINGLE("I2S2_RX_L_SRCUP_DOUT", 0x124, 29, 7, 0),
	SOC_SINGLE("I2S2_RX_L_SRCUP_MODE", 0x0a8, 16, 7, 0),
	SOC_SINGLE("I2S2_RX_R_SRCUP_CLKEN", 0x008, 18, 1, 0),
	SOC_SINGLE("I2S2_RX_R_SRCUP_DIN", 0x128, 0, 7, 0),
	SOC_SINGLE("I2S2_RX_R_SRCUP_DOUT", 0x128, 3, 7, 0),
	SOC_SINGLE("I2S2_RX_R_SRCUP_MODE", 0x0a8, 20, 7, 0),
	SOC_SINGLE("I2S2_RX_L_SRCDN_CLKEN", 0x008, 29, 1, 0),
	SOC_SINGLE("I2S2_RX_L_SRCDN_DIN", 0x12c, 24, 7, 0),
	SOC_SINGLE("I2S2_RX_L_SRCDN_DOUT", 0x12c, 27, 7, 0),
	SOC_SINGLE("I2S2_RX_L_SRCDN_MODE", 0x0b0, 0, 7, 0),
	SOC_SINGLE("I2S2_RX_R_SRCDN_CLKEN", 0x008, 30, 1, 0),
	SOC_SINGLE("I2S2_RX_R_SRCDN_DIN", 0x130, 0, 7, 0),
	SOC_SINGLE("I2S2_RX_R_SRCDN_DOUT", 0x130, 3, 7, 0),
	SOC_SINGLE("I2S2_RX_R_SRCDN_MODE", 0x0b0, 4, 7, 0),
	SOC_SINGLE("FS_I2S2_TX_MIXER2", 0x134, 0, 7, 0),
	SOC_SINGLE("FS_I2S2_RX_L_PGA", 0x124, 0, 7, 0),
	SOC_SINGLE("FS_I2S2_RX_R_PGA", 0x124, 3, 7, 0),
	SOC_SINGLE("I2S2_RX_L_PGA_GAIN", 0x084, 24, 255, 0),
	SOC_SINGLE("I2S2_RX_R_PGA_GAIN", 0x088, 24, 255, 0),
	SOC_SINGLE("I2S2_TX_MIXER2_S1_GAIN", 0x0c4, 22, 3, 0),
	SOC_SINGLE("I2S2_TX_MIXER2_S2_GAIN", 0x0c4, 24, 3, 0),
	SOC_SINGLE("I2S2_R_RX_PGA_BYPASS", 0x088, 10, 1, 0),
	SOC_SINGLE("I2S2_L_RX_PGA_BYPASS", 0x084, 10, 1, 0),
	SOC_SINGLE("FS_S2_IF_I2S", 0x020, 13, 7, 0),
	SOC_SINGLE("I2S2_FUNC_MODE", 0x020, 21, 7, 0),
	SOC_SINGLE("I2S2_I2S_DIRECT_MODE", 0x020, 19, 3, 0),
	SOC_SINGLE("I2S2_FRAME_MODE", 0x020, 24, 1, 0),
	SOC_SINGLE("I2S2_RX_CLK_SEL", 0x020, 31, 1, 0),
	SOC_SINGLE("I2S2_TX_CLK_SEL", 0x020, 30, 1, 0),
	SOC_SINGLE("I2S2_CODEC_IO_WORDLENGTH", 0x020, 28, 3, 0),
	SOC_SINGLE("I2S2_LRCLK_MODE", 0x020, 25, 1, 0),
	/* sidetone */
	SOC_SINGLE("ASP_CODEC_SIDETONE_PGA_BYPASS", 0x060, 10, 1, 0),
	SOC_SINGLE("ASP_CODEC_SIDETONE_PGA_GAIN", 0x060, 24, 255, 0),
};

static const struct snd_kcontrol_new dac_l_mixer4[] = {
	SOC_DAPM_SINGLE("I2S2_RX_L", 0x0b4, 20, 1, 1),
	SOC_DAPM_SINGLE("CODEC3_DN_L", 0x0b4, 21, 1, 1),
	SOC_DAPM_SINGLE("AUDIO_DN_L", 0x0b4, 22, 1, 1),
	SOC_DAPM_SINGLE("SIDETONE", 0x0b4, 23, 1, 1),
};

static const struct snd_kcontrol_new dac_r_mixer4[] = {
	SOC_DAPM_SINGLE("I2S2_RX_R", 0x0bc, 20, 1, 1),
	SOC_DAPM_SINGLE("CODEC3_DN_R", 0x0bc, 21, 1, 1),
	SOC_DAPM_SINGLE("AUDIO_DN_R", 0x0bc, 22, 1, 1),
	SOC_DAPM_SINGLE("SIDETONE", 0x0bc, 23, 1, 1),
};

static const char * const i2s1_tx_l_mux_texts[] = {
	"AU_UP_L", "NULL", "MIXER4_SRC_L",
};
static SOC_ENUM_SINGLE_DECL(i2s1_tx_l_mux_enum, 0x138, 0, i2s1_tx_l_mux_texts);
static const struct snd_kcontrol_new i2s1_tx_l_mux =
	SOC_DAPM_ENUM("Mux", i2s1_tx_l_mux_enum);

static const char * const i2s1_tx_r_mux_texts[] = {
	"AU_UP_R", "NULL", "MIXER4_SRC_R",
};
static SOC_ENUM_SINGLE_DECL(i2s1_tx_r_mux_enum, 0x138, 2, i2s1_tx_r_mux_texts);
static const struct snd_kcontrol_new i2s1_tx_r_mux =
	SOC_DAPM_ENUM("Mux", i2s1_tx_r_mux_enum);

static const char * const i2s1_tdm_tx_l_mux_texts[] = {
	"AUDIO_DN_L", "MIXER4_SRC_L",
};
static SOC_ENUM_SINGLE_DECL(i2s1_tdm_tx_l_mux_enum, 0x13c, 10, i2s1_tdm_tx_l_mux_texts);
static const struct snd_kcontrol_new i2s1_tdm_tx_l_mux =
	SOC_DAPM_ENUM("Mux", i2s1_tdm_tx_l_mux_enum);

static const char * const i2s1_tdm_tx_r_mux_texts[] = {
	"AUDIO_DN_R", "MIXER4_SRC_R",
};
static SOC_ENUM_SINGLE_DECL(i2s1_tdm_tx_r_mux_enum, 0x13c, 11, i2s1_tdm_tx_r_mux_texts);
static const struct snd_kcontrol_new i2s1_tdm_tx_r_mux =
	SOC_DAPM_ENUM("Mux", i2s1_tdm_tx_r_mux_enum);

static const struct snd_kcontrol_new i2s1_tx_tdm_switch =
	SOC_DAPM_SINGLE("ENABLE", ASP_SW(1), 9, 1, 0);
static const struct snd_kcontrol_new i2s1_tx_i2s_switch =
	SOC_DAPM_SINGLE("ENABLE", ASP_SW(1), 10, 1, 0);
static const struct snd_kcontrol_new codec3_dn_44k1_switch =
	SOC_DAPM_SINGLE("ENABLE", ASP_SW(1), 2, 1, 0);
static const struct snd_kcontrol_new i2s1_tx_tdm256_switch =
	SOC_DAPM_SINGLE("ENABLE", ASP_SW(1), 26, 1, 0);
static const struct snd_kcontrol_new audio_2pa_dn_switch =
	SOC_DAPM_SINGLE("ENABLE", ASP_SW(1), 6, 1, 0);
static const struct snd_kcontrol_new audio_4pa_dn_switch =
	SOC_DAPM_SINGLE("ENABLE", ASP_SW(1), 0, 1, 0);
static const struct snd_kcontrol_new codec3_dn_r_switch =
	SOC_DAPM_SINGLE("ENABLE", ASP_SW(1), 27, 1, 0);
static const struct snd_kcontrol_new iv_2pa_48k_switch =
	SOC_DAPM_SINGLE("ENABLE", ASP_SW(1), 11, 1, 0);
static const struct snd_kcontrol_new asp_codec_iv_4pa_switch =
	SOC_DAPM_SINGLE("ENABLE", ASP_SW(1), 12, 1, 0);
static const struct snd_kcontrol_new carkit_48k_switch =
	SOC_DAPM_SINGLE("ENABLE", ASP_SW(1), 20, 1, 0);
static const struct snd_kcontrol_new audio_8pa_dn_switch =
	SOC_DAPM_SINGLE("ENABLE", ASP_SW(1), 1, 1, 0);
static const struct snd_kcontrol_new asp_codec_iv_8pa_switch =
	SOC_DAPM_SINGLE("ENABLE", ASP_SW(1), 30, 1, 0);
static const struct snd_kcontrol_new dmic1_in_switch =
	SOC_DAPM_SINGLE("ENABLE", 0x00c, 27, 1, 0);
static const struct snd_kcontrol_new dmic2_in_switch =
	SOC_DAPM_SINGLE("ENABLE", 0x00c, 28, 1, 0);
static const struct snd_kcontrol_new dmic3_in_switch =
	SOC_DAPM_SINGLE("ENABLE", 0x0c8, 3, 1, 0);
static const struct snd_kcontrol_new dmic4_in_switch =
	SOC_DAPM_SINGLE("ENABLE", 0x0c8, 4, 1, 0);
static const struct snd_kcontrol_new cic_adc1_switch =
	SOC_DAPM_SINGLE("ENABLE", 0x00c, 22, 1, 0);
static const struct snd_kcontrol_new cic_adc2_switch =
	SOC_DAPM_SINGLE("ENABLE", 0x00c, 23, 1, 0);
static const struct snd_kcontrol_new cic_adc3_switch =
	SOC_DAPM_SINGLE("ENABLE", 0x00c, 24, 1, 0);
static const struct snd_kcontrol_new cic_adc4_switch =
	SOC_DAPM_SINGLE("ENABLE", 0x00c, 25, 1, 0);
static const struct snd_kcontrol_new cic_adc5_switch =
	SOC_DAPM_SINGLE("ENABLE", 0x00c, 26, 1, 0);
static const struct snd_kcontrol_new cic_adc6_switch =
	SOC_DAPM_SINGLE("ENABLE", 0x0c8, 5, 1, 0);
static const struct snd_kcontrol_new cic_adc7_switch =
	SOC_DAPM_SINGLE("ENABLE", 0x0c8, 6, 1, 0);
static const struct snd_kcontrol_new cic_adc8_switch =
	SOC_DAPM_SINGLE("ENABLE", 0x0c8, 7, 1, 0);
static const struct snd_kcontrol_new audio_up_l_o_switch =
	SOC_DAPM_SINGLE("ENABLE", ASP_SW(0), 16, 1, 0);
static const struct snd_kcontrol_new audio_up_r_o_switch =
	SOC_DAPM_SINGLE("ENABLE", ASP_SW(0), 17, 1, 0);
static const struct snd_kcontrol_new audio_2mic_o_switch =
	SOC_DAPM_SINGLE("ENABLE", ASP_SW(1), 24, 1, 0);
static const struct snd_kcontrol_new voice_up_l_o_switch =
	SOC_DAPM_SINGLE("ENABLE", ASP_SW(0), 18, 1, 0);
static const struct snd_kcontrol_new voice_up_r_o_switch =
	SOC_DAPM_SINGLE("ENABLE", ASP_SW(0), 19, 1, 0);
static const struct snd_kcontrol_new voice_2mic_o_switch =
	SOC_DAPM_SINGLE("ENABLE", ASP_SW(1), 25, 1, 0);
static const struct snd_kcontrol_new asp_codec_mic3_o_switch =
	SOC_DAPM_SINGLE("ENABLE", ASP_SW(0), 20, 1, 0);
static const struct snd_kcontrol_new asp_codec_mic4_o_switch =
	SOC_DAPM_SINGLE("ENABLE", ASP_SW(0), 21, 1, 0);
static const struct snd_kcontrol_new audio_4mic_o_switch =
	SOC_DAPM_SINGLE("ENABLE", ASP_SW(0), 22, 1, 0);
static const struct snd_kcontrol_new voice_4mic_o_switch =
	SOC_DAPM_SINGLE("ENABLE", ASP_SW(0), 23, 1, 0);
static const struct snd_kcontrol_new audio_6mic_o_switch =
	SOC_DAPM_SINGLE("ENABLE", ASP_SW(0), 28, 1, 0);
static const struct snd_kcontrol_new audio_8mic_o_switch =
	SOC_DAPM_SINGLE("ENABLE", ASP_SW(0), 25, 1, 0);
static const struct snd_kcontrol_new voice_8mic_o_switch =
	SOC_DAPM_SINGLE("ENABLE", ASP_SW(0), 26, 1, 0);
static const struct snd_kcontrol_new asp_codec_mic34_o_switch =
	SOC_DAPM_SINGLE("ENABLE", ASP_SW(1), 21, 1, 0);
static const struct snd_kcontrol_new asp_codec_mic_o_switch =
	SOC_DAPM_SINGLE("ENABLE", ASP_SW(2), 9, 1, 0);
static const char * const adc1_mux_texts[] = {
	"AU", "DMIC1",
};
static SOC_ENUM_SINGLE_DECL(adc1_mux_enum, 0x138, 8, adc1_mux_texts);
static const struct snd_kcontrol_new adc1_mux =
	SOC_DAPM_ENUM("Mux", adc1_mux_enum);

static const char * const adc2_mux_texts[] = {
	"AU", "DMIC1",
};
static SOC_ENUM_SINGLE_DECL(adc2_mux_enum, 0x138, 9, adc2_mux_texts);
static const struct snd_kcontrol_new adc2_mux =
	SOC_DAPM_ENUM("Mux", adc2_mux_enum);

static const char * const adc3_mux_texts[] = {
	"AU", "DMIC2",
};
static SOC_ENUM_SINGLE_DECL(adc3_mux_enum, 0x138, 10, adc3_mux_texts);
static const struct snd_kcontrol_new adc3_mux =
	SOC_DAPM_ENUM("Mux", adc3_mux_enum);

static const char * const adc4_mux_texts[] = {
	"AU", "DMIC2",
};
static SOC_ENUM_SINGLE_DECL(adc4_mux_enum, 0x138, 11, adc4_mux_texts);
static const struct snd_kcontrol_new adc4_mux =
	SOC_DAPM_ENUM("Mux", adc4_mux_enum);

static const char * const audio_up_l_mux_texts[] = {
	"ASP_CODEC_MIC1_ADC", "ASP_CODEC_MIC2_ADC", "I2S2_RX_L", "MIXER4_L", "AUDIO_DN_L",
};
static SOC_ENUM_SINGLE_DECL(audio_up_l_mux_enum, 0x138, 12, audio_up_l_mux_texts);
static const struct snd_kcontrol_new audio_up_l_mux =
	SOC_DAPM_ENUM("Mux", audio_up_l_mux_enum);

static const char * const audio_up_r_mux_texts[] = {
	"ASP_CODEC_MIC1_ADC", "ASP_CODEC_MIC2_ADC", "I2S2_RX_R", "MIXER4_R", "AUDIO_DN_R",
};
static SOC_ENUM_SINGLE_DECL(audio_up_r_mux_enum, 0x138, 15, audio_up_r_mux_texts);
static const struct snd_kcontrol_new audio_up_r_mux =
	SOC_DAPM_ENUM("Mux", audio_up_r_mux_enum);

static const char * const voice_up_l_mux_texts[] = {
	"ASP_CODEC_MIC1_ADC", "ASP_CODEC_MIC2_ADC", "I2S2_RX_L", "MIXER4_L", "CODEC3_DN_L",
};
static SOC_ENUM_SINGLE_DECL(voice_up_l_mux_enum, 0x138, 18, voice_up_l_mux_texts);
static const struct snd_kcontrol_new voice_up_l_mux =
	SOC_DAPM_ENUM("Mux", voice_up_l_mux_enum);

static const char * const voice_up_r_mux_texts[] = {
	"ASP_CODEC_MIC1_ADC", "ASP_CODEC_MIC2_ADC", "I2S2_RX_R", "MIXER4_R", "CODEC3_DN_R",
};
static SOC_ENUM_SINGLE_DECL(voice_up_r_mux_enum, 0x138, 21, voice_up_r_mux_texts);
static const struct snd_kcontrol_new voice_up_r_mux =
	SOC_DAPM_ENUM("Mux", voice_up_r_mux_enum);

static const char * const asp_codec_mic3_mux_texts[] = {
	"ASP_CODEC_MIC3_ADC", "ASP_CODEC_MIC4_ADC", "I2S3_RX_L",
};
static SOC_ENUM_SINGLE_DECL(asp_codec_mic3_mux_enum, 0x138, 24, asp_codec_mic3_mux_texts);
static const struct snd_kcontrol_new asp_codec_mic3_mux =
	SOC_DAPM_ENUM("Mux", asp_codec_mic3_mux_enum);

static const char * const asp_codec_mic4_mux_texts[] = {
	"ASP_CODEC_MIC3_ADC", "ASP_CODEC_MIC4_ADC", "I2S3_RX_R",
};
static SOC_ENUM_SINGLE_DECL(asp_codec_mic4_mux_enum, 0x138, 26, asp_codec_mic4_mux_texts);
static const struct snd_kcontrol_new asp_codec_mic4_mux =
	SOC_DAPM_ENUM("Mux", asp_codec_mic4_mux_enum);

static const struct snd_kcontrol_new spa1_i_up_fifo_switch =
	SOC_DAPM_SINGLE("ENABLE", ASP_SW(2), 13, 1, 0);
static const struct snd_kcontrol_new spa1_v_up_fifo_switch =
	SOC_DAPM_SINGLE("ENABLE", ASP_SW(2), 14, 1, 0);
static const struct snd_kcontrol_new spa2_i_up_fifo_switch =
	SOC_DAPM_SINGLE("ENABLE", ASP_SW(2), 15, 1, 0);
static const struct snd_kcontrol_new spa2_v_up_fifo_switch =
	SOC_DAPM_SINGLE("ENABLE", ASP_SW(2), 16, 1, 0);
static const struct snd_kcontrol_new au_l_en_mixer[] = {
	SOC_DAPM_SINGLE("AU_DAC_SPA1_EN", 0x0cc, 7, 1, 0),
	SOC_DAPM_SINGLE("AU_ADC_SPA1_EN", ASP_SW(2), 11, 1, 0),
};

static const struct snd_kcontrol_new au_r_en_mixer[] = {
	SOC_DAPM_SINGLE("AU_DAC_SPA2_EN", 0x0cc, 4, 1, 0),
	SOC_DAPM_SINGLE("AU_ADC_SPA2_EN", ASP_SW(2), 12, 1, 0),
};

static const char * const dacl_mux_texts[] = {
	"AUDIO_DN_L_PGA_OUT", "CODEC3_DN_L_PGA_OUT",
};
static SOC_ENUM_SINGLE_DECL(dacl_mux_enum, 0x138, 29, dacl_mux_texts);
static const struct snd_kcontrol_new dacl_mux =
	SOC_DAPM_ENUM("Mux", dacl_mux_enum);

static const char * const dacr_mux_texts[] = {
	"AUDIO_DN_R_PGA_OUT", "CODEC3_DN_R_PGA_OUT",
};
static SOC_ENUM_SINGLE_DECL(dacr_mux_enum, 0x138, 28, dacr_mux_texts);
static const struct snd_kcontrol_new dacr_mux =
	SOC_DAPM_ENUM("Mux", dacr_mux_enum);

static const struct snd_kcontrol_new i2s2_tx_mixer2[] = {
	SOC_DAPM_SINGLE("MIXER4_L", 0x0c4, 26, 1, 1),
	SOC_DAPM_SINGLE("MIXER4_R", 0x0c4, 27, 1, 1),
};

static const char * const bt_tx_srcdn_mux_texts[] = {
	"I2S2_MIXER2", "MIXER4_L",
};
static SOC_ENUM_SINGLE_DECL(bt_tx_srcdn_mux_enum, 0x13c, 17, bt_tx_srcdn_mux_texts);
static const struct snd_kcontrol_new bt_tx_srcdn_mux =
	SOC_DAPM_ENUM("Mux", bt_tx_srcdn_mux_enum);

static const char * const i2s2_tx_r_sel_mux_texts[] = {
	"I2S2_TX_L_BTMATCH", "I2S2_TX_R_BTMATCH",
};
static SOC_ENUM_SINGLE_DECL(i2s2_tx_r_sel_mux_enum, 0x138, 4, i2s2_tx_r_sel_mux_texts);
static const struct snd_kcontrol_new i2s2_tx_r_sel_mux =
	SOC_DAPM_ENUM("Mux", i2s2_tx_r_sel_mux_enum);

static const struct snd_kcontrol_new i2s2_tx_l_srcdn_switch =
	SOC_DAPM_SINGLE("ENABLE", ASP_SW(2), 1, 1, 0);
static const struct snd_kcontrol_new i2s2_tx_r_srcdn_switch =
	SOC_DAPM_SINGLE("ENABLE", ASP_SW(2), 2, 1, 0);
static const struct snd_kcontrol_new i2s2_tx_l_switch =
	SOC_DAPM_SINGLE("ENABLE", ASP_SW(1), 13, 1, 0);
static const struct snd_kcontrol_new i2s2_tx_r_switch =
	SOC_DAPM_SINGLE("ENABLE", ASP_SW(1), 14, 1, 0);
static const struct snd_kcontrol_new i2s2_rx_l_switch =
	SOC_DAPM_SINGLE("ENABLE", ASP_SW(1), 15, 1, 0);
static const struct snd_kcontrol_new i2s2_rx_r_switch =
	SOC_DAPM_SINGLE("ENABLE", ASP_SW(1), 16, 1, 0);
static const struct snd_kcontrol_new i2s2_rx_l_src_switch =
	SOC_DAPM_SINGLE("ENABLE", ASP_SW(2), 3, 1, 0);
static const struct snd_kcontrol_new i2s2_rx_r_src_switch =
	SOC_DAPM_SINGLE("ENABLE", ASP_SW(2), 4, 1, 0);
static const struct snd_kcontrol_new i2s2_bluetooth_loop_switch =
	SOC_DAPM_SINGLE("ENABLE", ASP_SW(2), 29, 1, 0);
static const struct snd_kcontrol_new i2s2_ultra_pll_trk_switch =
	SOC_DAPM_SINGLE("ENABLE", ASP_SW(2), 27, 1, 0);
static const struct snd_kcontrol_new sidetone_switch =
	SOC_DAPM_SINGLE("ENABLE", ASP_SW(1), 31, 1, 0);
static const char * const sidetone_pag_din_mux_texts[] = {
	"MIC1_ADC", "MIC2_ADC", "MIC3_ADC", "MIC4_ADC", "MIC5_ADC", "MIC6_ADC", "MIC7_ADC", "MIC8_ADC",
};
static SOC_ENUM_SINGLE_DECL(sidetone_pag_din_mux_enum, 0x138, 5, sidetone_pag_din_mux_texts);
static const struct snd_kcontrol_new sidetone_pag_din_mux =
	SOC_DAPM_ENUM("Mux", sidetone_pag_din_mux_enum);


static const struct asp_step asp_init_steps[] = {
	ASP_SET(0x094, 10),
	ASP_SET(0x098, 10),
	ASP_SET(0x09c, 10),
	ASP_SET(0x0a0, 10),
	ASP_SET(0x0a4, 10),
	ASP_SET(0x180, 10),
	ASP_SET(0x17c, 10),
	ASP_SET(0x178, 10),
	{ 0x020, 0xe000, 0x0 },
	ASP_SET(0x014, 30),
};

static const struct asp_step asp_mute_steps[] = {
	{ 0x058, 0xff000000, 0x88000000 },
	{ 0x05c, 0xff000000, 0x88000000 },
	{ 0x050, 0xff000000, 0x88000000 },
	{ 0x054, 0xff000000, 0x88000000 },
	{ 0x0b4, 0x3000, 0x0 },
	{ 0x0b4, 0xc000, 0x0 },
	{ 0x0b4, 0x30000, 0x0 },
	{ 0x0b4, 0xc0000, 0x0 },
	{ 0x0bc, 0x3000, 0x0 },
	{ 0x0b4, 0xc000, 0x0 },
	{ 0x0b4, 0x30000, 0x0 },
	{ 0x0b4, 0xc0000, 0x0 },
};

static const struct asp_step i2s1_tx_tdm_up[] = {
	ASP_SET(0x01c, 17),
	ASP_SET(0x018, 7),
	ASP_SET(0x270, 31),
};

static const struct asp_step i2s1_tx_tdm_down[] = {
	ASP_CLEAR(0x01c, 17),
	ASP_CLEAR(0x018, 7),
};

static const struct asp_path i2s1_tx_tdm_path = {
	.up = ASP_SEQUENCE(i2s1_tx_tdm_up),
	.down = ASP_SEQUENCE(i2s1_tx_tdm_down),
};

static const struct asp_step i2s1_tx_i2s_up[] = {
	ASP_CLEAR(0x01c, 17),
	ASP_SET(0x270, 31),
};

static const struct asp_step i2s1_tx_i2s_down[] = {
	ASP_SET(0x01c, 17),
	ASP_CLEAR(0x270, 31),
};

static const struct asp_path i2s1_tx_i2s_path = {
	.up = ASP_SEQUENCE(i2s1_tx_i2s_up),
	.down = ASP_SEQUENCE(i2s1_tx_i2s_down),
};

static const struct asp_step codec3_dn_44k1_up[] = {
	ASP_DSP_SET(0x010, 1),
};

static const struct asp_step codec3_dn_44k1_down[] = {
	ASP_DSP_CLEAR(0x010, 1),
};

static const struct asp_path codec3_dn_44k1_path = {
	.up = ASP_SEQUENCE(codec3_dn_44k1_up),
	.down = ASP_SEQUENCE(codec3_dn_44k1_down),
};

static const struct asp_step i2s1_tx_tdm256_up[] = {
	ASP_SET(0x01c, 17),
	ASP_SET(0x270, 28),
	ASP_CLEAR(0x270, 31),
};

static const struct asp_step i2s1_tx_tdm256_down[] = {
	ASP_CLEAR(0x01c, 17),
	ASP_CLEAR(0x270, 28),
};

static const struct asp_path i2s1_tx_tdm256_path = {
	.up = ASP_SEQUENCE(i2s1_tx_tdm256_up),
	.down = ASP_SEQUENCE(i2s1_tx_tdm256_down),
};

static const struct asp_step audio_2pa_dn_up[] = {
	ASP_DSP_CLEAR(0x004, 6),
	ASP_DSP_CLEAR(0x004, 7),
	ASP_FIFO_DELAY,
	ASP_DSP_SET(0x004, 6),
	ASP_DSP_SET(0x004, 7),
};

static const struct asp_step audio_2pa_dn_down[] = {
	ASP_DSP_CLEAR(0x004, 6),
	ASP_DSP_CLEAR(0x004, 7),
};

static const struct asp_path audio_2pa_dn_path = {
	.up = ASP_SEQUENCE(audio_2pa_dn_up),
	.down = ASP_SEQUENCE(audio_2pa_dn_down),
};

static const struct asp_step audio_4pa_dn_up[] = {
	ASP_DSP_CLEAR(0x004, 6),
	ASP_DSP_CLEAR(0x004, 7),
	ASP_DSP_CLEAR(0x004, 4),
	ASP_DSP_CLEAR(0x004, 5),
	ASP_FIFO_DELAY,
	ASP_DSP_SET(0x004, 6),
	ASP_DSP_SET(0x004, 7),
	ASP_DSP_SET(0x004, 4),
	ASP_DSP_SET(0x004, 5),
};

static const struct asp_step audio_4pa_dn_down[] = {
	ASP_DSP_CLEAR(0x004, 6),
	ASP_DSP_CLEAR(0x004, 7),
	ASP_DSP_CLEAR(0x004, 4),
	ASP_DSP_CLEAR(0x004, 5),
};

static const struct asp_path audio_4pa_dn_path = {
	.up = ASP_SEQUENCE(audio_4pa_dn_up),
	.down = ASP_SEQUENCE(audio_4pa_dn_down),
};

static const struct asp_step codec3_dn_r_up[] = {
	ASP_DSP_CLEAR(0x004, 5),
	ASP_FIFO_DELAY,
	ASP_DSP_SET(0x004, 5),
};

static const struct asp_step codec3_dn_r_down[] = {
	ASP_DSP_CLEAR(0x004, 5),
};

static const struct asp_path codec3_dn_r_path = {
	.up = ASP_SEQUENCE(codec3_dn_r_up),
	.down = ASP_SEQUENCE(codec3_dn_r_down),
};

static const struct asp_step iv_2pa_48k_up[] = {
	ASP_DSP_CLEAR(0x00c, 17),
	ASP_DSP_CLEAR(0x00c, 19),
	ASP_FIFO_DELAY,
	ASP_DSP_SET(0x00c, 17),
	ASP_DSP_SET(0x00c, 19),
};

static const struct asp_step iv_2pa_48k_down[] = {
	ASP_DSP_CLEAR(0x00c, 17),
	ASP_DSP_CLEAR(0x00c, 19),
};

static const struct asp_path iv_2pa_48k_path = {
	.up = ASP_SEQUENCE(iv_2pa_48k_up),
	.down = ASP_SEQUENCE(iv_2pa_48k_down),
};

static const struct asp_step asp_codec_iv_4pa_up[] = {
	ASP_DSP_SET(0x010, 5),
	ASP_DSP_SET(0x010, 0),
	ASP_CLEAR(0x270, 31),
	ASP_CLEAR(0x270, 28),
	ASP_DSP_CLEAR(0x00c, 17),
	ASP_DSP_CLEAR(0x00c, 18),
	ASP_DSP_CLEAR(0x00c, 19),
	ASP_DSP_CLEAR(0x00c, 20),
	ASP_DSP_CLEAR(0x00c, 6),
	ASP_FIFO_DELAY,
	ASP_SET(0x270, 31),
	ASP_SET(0x270, 28),
	ASP_DSP_SET(0x00c, 17),
	ASP_DSP_SET(0x00c, 18),
	ASP_DSP_SET(0x00c, 19),
	ASP_DSP_SET(0x00c, 20),
	ASP_DSP_SET(0x00c, 6),
	ASP_DSP_CLEAR(0x010, 5),
};

static const struct asp_step asp_codec_iv_4pa_down[] = {
	ASP_DSP_CLEAR(0x00c, 17),
	ASP_DSP_CLEAR(0x00c, 18),
	ASP_DSP_CLEAR(0x00c, 19),
	ASP_DSP_CLEAR(0x00c, 20),
};

static const struct asp_path asp_codec_iv_4pa_path = {
	.up = ASP_SEQUENCE(asp_codec_iv_4pa_up),
	.down = ASP_SEQUENCE(asp_codec_iv_4pa_down),
};

static const struct asp_path carkit_48k_path = {
	.up = ASP_SEQUENCE(audio_2pa_dn_up),
	.down = ASP_SEQUENCE(audio_2pa_dn_down),
};

static const struct asp_step audio_8pa_dn_up[] = {
	ASP_DSP_CLEAR(0x004, 6),
	ASP_DSP_CLEAR(0x004, 7),
	ASP_DSP_CLEAR(0x004, 4),
	ASP_DSP_CLEAR(0x004, 5),
	ASP_DSP_CLEAR(0x004, 8),
	ASP_DSP_CLEAR(0x004, 9),
	ASP_DSP_CLEAR(0x004, 19),
	ASP_DSP_CLEAR(0x004, 20),
	ASP_FIFO_DELAY,
	ASP_DSP_SET(0x004, 6),
	ASP_DSP_SET(0x004, 7),
	ASP_DSP_SET(0x004, 4),
	ASP_DSP_SET(0x004, 5),
	ASP_DSP_SET(0x004, 8),
	ASP_DSP_SET(0x004, 9),
	ASP_DSP_SET(0x004, 19),
	ASP_DSP_SET(0x004, 20),
};

static const struct asp_step audio_8pa_dn_down[] = {
	ASP_DSP_CLEAR(0x004, 6),
	ASP_DSP_CLEAR(0x004, 7),
	ASP_DSP_CLEAR(0x004, 4),
	ASP_DSP_CLEAR(0x004, 5),
	ASP_DSP_CLEAR(0x004, 8),
	ASP_DSP_CLEAR(0x004, 9),
	ASP_DSP_CLEAR(0x004, 19),
	ASP_DSP_CLEAR(0x004, 20),
};

static const struct asp_path audio_8pa_dn_path = {
	.up = ASP_SEQUENCE(audio_8pa_dn_up),
	.down = ASP_SEQUENCE(audio_8pa_dn_down),
};

static const struct asp_step asp_codec_iv_8pa_up[] = {
	ASP_DSP_SET(0x010, 6),
	ASP_DSP_SET(0x010, 0),
	ASP_CLEAR(0x270, 31),
	ASP_CLEAR(0x270, 28),
	ASP_DSP_CLEAR(0x00c, 17),
	ASP_DSP_CLEAR(0x00c, 18),
	ASP_DSP_CLEAR(0x00c, 19),
	ASP_DSP_CLEAR(0x00c, 20),
	ASP_DSP_CLEAR(0x00c, 2),
	ASP_DSP_CLEAR(0x00c, 3),
	ASP_DSP_CLEAR(0x00c, 4),
	ASP_DSP_CLEAR(0x00c, 5),
	ASP_FIFO_DELAY,
	ASP_SET(0x270, 28),
	ASP_DSP_SET(0x00c, 17),
	ASP_DSP_SET(0x00c, 18),
	ASP_DSP_SET(0x00c, 19),
	ASP_DSP_SET(0x00c, 20),
	ASP_DSP_SET(0x00c, 2),
	ASP_DSP_SET(0x00c, 3),
	ASP_DSP_SET(0x00c, 4),
	ASP_DSP_SET(0x00c, 5),
	{ 0x118, 0x7, 0x3 },
	{ 0x118, 0x38, 0x18 },
	{ 0x118, 0x1c0, 0xc0 },
	{ 0x118, 0xe00, 0x600 },
	ASP_DSP_CLEAR(0x010, 6),
};

static const struct asp_step asp_codec_iv_8pa_down[] = {
	ASP_DSP_CLEAR(0x00c, 17),
	ASP_DSP_CLEAR(0x00c, 18),
	ASP_DSP_CLEAR(0x00c, 19),
	ASP_DSP_CLEAR(0x00c, 20),
	ASP_DSP_CLEAR(0x00c, 2),
	ASP_DSP_CLEAR(0x00c, 3),
	ASP_DSP_CLEAR(0x00c, 4),
	ASP_DSP_CLEAR(0x00c, 5),
	{ 0x118, 0x7, 0x3 },
	{ 0x118, 0x38, 0x18 },
	{ 0x118, 0x1c0, 0xc0 },
	{ 0x118, 0xe00, 0x600 },
};

static const struct asp_path asp_codec_iv_8pa_path = {
	.up = ASP_SEQUENCE(asp_codec_iv_8pa_up),
	.down = ASP_SEQUENCE(asp_codec_iv_8pa_down),
};

static const struct asp_step audio_2mic_o_up[] = {
	{ 0x004, 0x18000000, 0x18000000, true },
	{ 0x008, 0x600000, 0x600000 },
	{ 0x004, 0x1800, 0x0, true },
	ASP_FIFO_DELAY,
	{ 0x004, 0x1800, 0x1800, true },
};

static const struct asp_step audio_2mic_o_down[] = {
	{ 0x004, 0x18000000, 0x0, true },
	{ 0x008, 0x600000, 0x0 },
	{ 0x004, 0x1800, 0x0, true },
};

static const struct asp_path audio_2mic_o_path = {
	.up = ASP_SEQUENCE(audio_2mic_o_up),
	.down = ASP_SEQUENCE(audio_2mic_o_down),
};

static const struct asp_step voice_2mic_o_up[] = {
	{ 0x004, 0x60000000, 0x60000000, true },
	{ 0x008, 0x1800000, 0x1800000 },
	{ 0x004, 0x6000, 0x0, true },
	ASP_FIFO_DELAY,
	{ 0x004, 0x6000, 0x6000, true },
};

static const struct asp_step voice_2mic_o_down[] = {
	{ 0x004, 0x60000000, 0x0, true },
	{ 0x008, 0x1800000, 0x0 },
	{ 0x004, 0x6000, 0x0, true },
};

static const struct asp_path voice_2mic_o_path = {
	.up = ASP_SEQUENCE(voice_2mic_o_up),
	.down = ASP_SEQUENCE(voice_2mic_o_down),
};

static const struct asp_step audio_4mic_o_up[] = {
	ASP_DSP_SET(0x010, 3),
	{ 0x004, 0x18000000, 0x18000000, true },
	{ 0x008, 0x600000, 0x600000 },
	ASP_DSP_SET(0x004, 31),
	{ 0x008, 0x6000001, 0x6000001 },
	{ 0x004, 0x1800, 0x0, true },
	{ 0x004, 0x18000, 0x0, true },
	ASP_FIFO_DELAY,
	{ 0x004, 0x1800, 0x1800, true },
	{ 0x004, 0x18000, 0x18000, true },
	ASP_DSP_CLEAR(0x010, 3),
};

static const struct asp_step audio_4mic_o_down[] = {
	{ 0x004, 0x18000000, 0x0, true },
	{ 0x008, 0x600000, 0x0 },
	{ 0x004, 0x1800, 0x0, true },
	{ 0x008, 0x6000001, 0x0 },
	ASP_DSP_CLEAR(0x004, 31),
	{ 0x004, 0x18000, 0x0, true },
};

static const struct asp_path audio_4mic_o_path = {
	.up = ASP_SEQUENCE(audio_4mic_o_up),
	.down = ASP_SEQUENCE(audio_4mic_o_down),
};

static const struct asp_step voice_4mic_o_up[] = {
	ASP_DSP_SET(0x010, 2),
	{ 0x004, 0x60000000, 0x60000000, true },
	{ 0x008, 0x1800000, 0x1800000 },
	ASP_DSP_SET(0x004, 31),
	{ 0x008, 0x6000001, 0x6000001 },
	{ 0x004, 0x6000, 0x0, true },
	{ 0x004, 0x18000, 0x0, true },
	ASP_FIFO_DELAY,
	{ 0x004, 0x6000, 0x6000, true },
	{ 0x004, 0x18000, 0x18000, true },
	ASP_DSP_CLEAR(0x010, 2),
};

static const struct asp_step voice_4mic_o_down[] = {
	{ 0x004, 0x60000000, 0x0, true },
	{ 0x008, 0x1800000, 0x0 },
	{ 0x008, 0x6000001, 0x0 },
	ASP_DSP_CLEAR(0x004, 31),
	{ 0x004, 0x6000, 0x0, true },
	{ 0x004, 0x18000, 0x0, true },
};

static const struct asp_path voice_4mic_o_path = {
	.up = ASP_SEQUENCE(voice_4mic_o_up),
	.down = ASP_SEQUENCE(voice_4mic_o_down),
};

static const struct asp_step audio_6mic_o_up[] = {
	ASP_DSP_SET(0x010, 7),
	{ 0x11c, 0xfc0, 0x6c0 },
	{ 0x120, 0x3f00000, 0x1b00000 },
	{ 0x18c, 0x3f000, 0x1b000 },
	{ 0x190, 0x3f, 0x1b },
	{ 0x004, 0x18000000, 0x18000000, true },
	ASP_DSP_SET(0x004, 31),
	ASP_SET(0x008, 0),
	{ 0x0cc, 0x3, 0x3 },
	{ 0x0d8, 0x15, 0x15 },
	{ 0x004, 0x1800, 0x0, true },
	{ 0x004, 0x18000, 0x0, true },
	{ 0x0c8, 0x1800, 0x0 },
	ASP_FIFO_DELAY,
	{ 0x004, 0x1800, 0x1800, true },
	{ 0x004, 0x18000, 0x18000, true },
	{ 0x0c8, 0x1800, 0x1800 },
	ASP_DSP_CLEAR(0x010, 7),
};

static const struct asp_step audio_6mic_o_down[] = {
	{ 0x004, 0x18000000, 0x0, true },
	{ 0x008, 0x600000, 0x0 },
	{ 0x004, 0x1800, 0x0, true },
	{ 0x008, 0x6000001, 0x0 },
	ASP_DSP_CLEAR(0x004, 31),
	{ 0x00c, 0x18000, 0x0, true },
	{ 0x0cc, 0x3, 0x0 },
	{ 0x004, 0x18000, 0x0, true },
	{ 0x0c8, 0x1800, 0x0 },
	{ 0x0d8, 0x15, 0x0 },
};

static const struct asp_path audio_6mic_o_path = {
	.up = ASP_SEQUENCE(audio_6mic_o_up),
	.down = ASP_SEQUENCE(audio_6mic_o_down),
};

static const struct asp_step audio_8mic_o_up[] = {
	ASP_DSP_SET(0x010, 7),
	{ 0x004, 0x18000000, 0x18000000, true },
	{ 0x008, 0x600000, 0x600000 },
	ASP_DSP_SET(0x004, 31),
	{ 0x008, 0x6000001, 0x6000001 },
	{ 0x0cc, 0xf, 0xf },
	{ 0x00c, 0xc0018000, 0xc0018000, true },
	{ 0x004, 0x1800, 0x0, true },
	{ 0x004, 0x18000, 0x0, true },
	{ 0x0c8, 0x7800, 0x0 },
	ASP_FIFO_DELAY,
	{ 0x004, 0x1800, 0x1800, true },
	{ 0x004, 0x18000, 0x18000, true },
	{ 0x0c8, 0x7800, 0x7800 },
	ASP_DSP_CLEAR(0x010, 7),
};

static const struct asp_step audio_8mic_o_down[] = {
	{ 0x004, 0x18000000, 0x0, true },
	{ 0x008, 0x600000, 0x0 },
	{ 0x004, 0x1800, 0x0, true },
	{ 0x008, 0x6000001, 0x0 },
	ASP_DSP_CLEAR(0x004, 31),
	{ 0x00c, 0xc0018000, 0x0, true },
	{ 0x0cc, 0xf, 0x0 },
	{ 0x004, 0x18000, 0x0, true },
	{ 0x0c8, 0x7800, 0x0 },
};

static const struct asp_path audio_8mic_o_path = {
	.up = ASP_SEQUENCE(audio_8mic_o_up),
	.down = ASP_SEQUENCE(audio_8mic_o_down),
};

static const struct asp_step voice_8mic_o_up[] = {
	ASP_DSP_SET(0x010, 7),
	{ 0x004, 0x60000000, 0x60000000, true },
	{ 0x008, 0x1800000, 0x1800000 },
	ASP_DSP_SET(0x004, 31),
	{ 0x008, 0x6000001, 0x6000001 },
	{ 0x0cc, 0xf, 0xf },
	{ 0x00c, 0xc0018000, 0xc0018000, true },
	{ 0x004, 0x6000, 0x0, true },
	{ 0x004, 0x18000, 0x0, true },
	{ 0x0c8, 0x7800, 0x0 },
	ASP_FIFO_DELAY,
	{ 0x004, 0x6000, 0x6000, true },
	{ 0x004, 0x18000, 0x18000, true },
	{ 0x0c8, 0x7800, 0x7800 },
	ASP_DSP_CLEAR(0x010, 7),
};

static const struct asp_step voice_8mic_o_down[] = {
	{ 0x004, 0x60000000, 0x0, true },
	{ 0x008, 0x1800000, 0x0 },
	{ 0x008, 0x6000001, 0x0 },
	ASP_DSP_CLEAR(0x004, 31),
	{ 0x00c, 0xc0018000, 0x0, true },
	{ 0x0cc, 0xf, 0x0 },
	{ 0x004, 0x6000, 0x0, true },
	{ 0x004, 0x18000, 0x0, true },
	{ 0x0c8, 0x7800, 0x0 },
};

static const struct asp_path voice_8mic_o_path = {
	.up = ASP_SEQUENCE(voice_8mic_o_up),
	.down = ASP_SEQUENCE(voice_8mic_o_down),
};

static const struct asp_step asp_codec_mic34_o_up[] = {
	{ 0x004, 0x18000, 0x18000, true },
};

static const struct asp_step asp_codec_mic34_o_down[] = {
	{ 0x004, 0x18000, 0x0, true },
};

static const struct asp_path asp_codec_mic34_o_path = {
	.up = ASP_SEQUENCE(asp_codec_mic34_o_up),
	.down = ASP_SEQUENCE(asp_codec_mic34_o_down),
};

static const struct asp_step asp_codec_mic_o_up[] = {
	{ 0x0cc, 0xf, 0xf },
	{ 0x00c, 0xc0018000, 0xc0018000, true },
	{ 0x0c8, 0x7800, 0x0 },
	ASP_FIFO_DELAY,
	{ 0x0c8, 0x7800, 0x7800 },
};

static const struct asp_step asp_codec_mic_o_down[] = {
	{ 0x00c, 0xc0018000, 0x0, true },
	{ 0x0cc, 0xf, 0x0 },
	{ 0x0c8, 0x7800, 0x0 },
};

static const struct asp_path asp_codec_mic_o_path = {
	.up = ASP_SEQUENCE(asp_codec_mic_o_up),
	.down = ASP_SEQUENCE(asp_codec_mic_o_down),
};

static const struct asp_step adc1_up[] = {
	ASP_SET(0x008, 6),
	ASP_DSP_SET(0x004, 0),
};

static const struct asp_step adc1_down[] = {
	ASP_DSP_CLEAR(0x004, 0),
	ASP_CLEAR(0x008, 6),
};

static const struct asp_path adc1_path = {
	.up = ASP_SEQUENCE(adc1_up),
	.down = ASP_SEQUENCE(adc1_down),
};

static const struct asp_step adc2_up[] = {
	ASP_SET(0x008, 7),
	ASP_DSP_SET(0x004, 1),
};

static const struct asp_step adc2_down[] = {
	ASP_DSP_CLEAR(0x004, 1),
	ASP_CLEAR(0x008, 7),
};

static const struct asp_path adc2_path = {
	.up = ASP_SEQUENCE(adc2_up),
	.down = ASP_SEQUENCE(adc2_down),
};

static const struct asp_step adc3_up[] = {
	ASP_SET(0x008, 8),
	ASP_DSP_SET(0x004, 2),
};

static const struct asp_step adc3_down[] = {
	ASP_DSP_CLEAR(0x004, 2),
	ASP_CLEAR(0x008, 8),
};

static const struct asp_path adc3_path = {
	.up = ASP_SEQUENCE(adc3_up),
	.down = ASP_SEQUENCE(adc3_down),
};

static const struct asp_step adc4_up[] = {
	ASP_SET(0x008, 9),
	ASP_DSP_SET(0x004, 3),
};

static const struct asp_step adc4_down[] = {
	ASP_DSP_CLEAR(0x004, 3),
	ASP_CLEAR(0x008, 9),
};

static const struct asp_path adc4_path = {
	.up = ASP_SEQUENCE(adc4_up),
	.down = ASP_SEQUENCE(adc4_down),
};

static const struct asp_step adc5_up[] = {
	ASP_SET(0x008, 10),
	ASP_DSP_SET(0x00c, 21),
};

static const struct asp_step adc5_down[] = {
	ASP_DSP_CLEAR(0x00c, 21),
	ASP_CLEAR(0x008, 10),
};

static const struct asp_path adc5_path = {
	.up = ASP_SEQUENCE(adc5_up),
	.down = ASP_SEQUENCE(adc5_down),
};

static const struct asp_step adc6_up[] = {
	ASP_SET(0x0c8, 0),
	ASP_SET(0x0c8, 8),
};

static const struct asp_step adc6_down[] = {
	ASP_CLEAR(0x0c8, 8),
	ASP_CLEAR(0x0c8, 0),
};

static const struct asp_path adc6_path = {
	.up = ASP_SEQUENCE(adc6_up),
	.down = ASP_SEQUENCE(adc6_down),
};

static const struct asp_step adc7_up[] = {
	ASP_SET(0x0c8, 1),
	ASP_SET(0x0c8, 9),
};

static const struct asp_step adc7_down[] = {
	ASP_CLEAR(0x0c8, 9),
	ASP_CLEAR(0x0c8, 1),
};

static const struct asp_path adc7_path = {
	.up = ASP_SEQUENCE(adc7_up),
	.down = ASP_SEQUENCE(adc7_down),
};

static const struct asp_step adc8_up[] = {
	ASP_SET(0x0c8, 2),
	ASP_SET(0x0c8, 10),
};

static const struct asp_step adc8_down[] = {
	ASP_CLEAR(0x0c8, 10),
	ASP_CLEAR(0x0c8, 2),
};

static const struct asp_path adc8_path = {
	.up = ASP_SEQUENCE(adc8_up),
	.down = ASP_SEQUENCE(adc8_down),
};

static const struct asp_step spa1_i_up_fifo_up[] = {
	ASP_CLEAR(0x0cc, 13),
	ASP_FIFO_DELAY,
	ASP_SET(0x0cc, 13),
};

static const struct asp_step spa1_i_up_fifo_down[] = {
	ASP_CLEAR(0x0cc, 13),
};

static const struct asp_path spa1_i_up_fifo_path = {
	.up = ASP_SEQUENCE(spa1_i_up_fifo_up),
	.down = ASP_SEQUENCE(spa1_i_up_fifo_down),
};

static const struct asp_step spa1_v_up_fifo_up[] = {
	ASP_CLEAR(0x0cc, 12),
	ASP_FIFO_DELAY,
	ASP_SET(0x0cc, 12),
};

static const struct asp_step spa1_v_up_fifo_down[] = {
	ASP_CLEAR(0x0cc, 12),
};

static const struct asp_path spa1_v_up_fifo_path = {
	.up = ASP_SEQUENCE(spa1_v_up_fifo_up),
	.down = ASP_SEQUENCE(spa1_v_up_fifo_down),
};

static const struct asp_step spa2_i_up_fifo_up[] = {
	ASP_CLEAR(0x0cc, 11),
	ASP_FIFO_DELAY,
	ASP_SET(0x0cc, 11),
};

static const struct asp_step spa2_i_up_fifo_down[] = {
	ASP_CLEAR(0x0cc, 11),
};

static const struct asp_path spa2_i_up_fifo_path = {
	.up = ASP_SEQUENCE(spa2_i_up_fifo_up),
	.down = ASP_SEQUENCE(spa2_i_up_fifo_down),
};

static const struct asp_step spa2_v_up_fifo_up[] = {
	ASP_CLEAR(0x0cc, 10),
	ASP_FIFO_DELAY,
	ASP_SET(0x0cc, 10),
};

static const struct asp_step spa2_v_up_fifo_down[] = {
	ASP_CLEAR(0x0cc, 10),
};

static const struct asp_path spa2_v_up_fifo_path = {
	.up = ASP_SEQUENCE(spa2_v_up_fifo_up),
	.down = ASP_SEQUENCE(spa2_v_up_fifo_down),
};

static const struct asp_step adc_spai1_filter_up[] = {
	ASP_SET(0x0cc, 8),
	ASP_SET(0x13c, 21),
	ASP_SET(0x0cc, 22),
};

static const struct asp_step adc_spai1_filter_down[] = {
	ASP_CLEAR(0x0cc, 8),
	ASP_CLEAR(0x13c, 21),
	ASP_CLEAR(0x0cc, 22),
};

static const struct asp_path adc_spai1_filter_path = {
	.up = ASP_SEQUENCE(adc_spai1_filter_up),
	.down = ASP_SEQUENCE(adc_spai1_filter_down),
};

static const struct asp_step adc_spav1_filter_up[] = {
	ASP_SET(0x0cc, 9),
	ASP_CLEAR(0x13c, 20),
};

static const struct asp_step adc_spav1_filter_down[] = {
	ASP_CLEAR(0x0cc, 9),
};

static const struct asp_path adc_spav1_filter_path = {
	.up = ASP_SEQUENCE(adc_spav1_filter_up),
	.down = ASP_SEQUENCE(adc_spav1_filter_down),
};

static const struct asp_step adc_spai2_filter_up[] = {
	ASP_SET(0x0cc, 5),
	ASP_SET(0x13c, 19),
	ASP_SET(0x0cc, 14),
};

static const struct asp_step adc_spai2_filter_down[] = {
	ASP_CLEAR(0x0cc, 5),
	ASP_CLEAR(0x13c, 19),
	ASP_CLEAR(0x0cc, 14),
};

static const struct asp_path adc_spai2_filter_path = {
	.up = ASP_SEQUENCE(adc_spai2_filter_up),
	.down = ASP_SEQUENCE(adc_spai2_filter_down),
};

static const struct asp_step adc_spav2_filter_up[] = {
	ASP_SET(0x0cc, 6),
	ASP_CLEAR(0x13c, 18),
};

static const struct asp_step adc_spav2_filter_down[] = {
	ASP_CLEAR(0x0cc, 6),
};

static const struct asp_path adc_spav2_filter_path = {
	.up = ASP_SEQUENCE(adc_spav2_filter_up),
	.down = ASP_SEQUENCE(adc_spav2_filter_down),
};

static const struct asp_step dacl_filter_up[] = {
	{ 0x0c8, 0xaa0000, 0xaa0000 },
	ASP_SET(0x0cc, 23),
	ASP_SET(0x1c4, 4),
};

static const struct asp_step dacl_filter_down[] = {
	{ 0x0c8, 0xaa0000, 0x0 },
	ASP_CLEAR(0x0cc, 23),
	ASP_CLEAR(0x1c4, 4),
};

static const struct asp_path dacl_filter_path = {
	.up = ASP_SEQUENCE(dacl_filter_up),
	.down = ASP_SEQUENCE(dacl_filter_down),
};

static const struct asp_step dacr_filter_up[] = {
	{ 0x0c8, 0x550000, 0x550000 },
	ASP_SET(0x0cc, 15),
	ASP_SET(0x1c4, 0),
};

static const struct asp_step dacr_filter_down[] = {
	{ 0x0c8, 0x550000, 0x0 },
	ASP_CLEAR(0x0cc, 15),
	ASP_CLEAR(0x1c4, 0),
};

static const struct asp_path dacr_filter_path = {
	.up = ASP_SEQUENCE(dacr_filter_up),
	.down = ASP_SEQUENCE(dacr_filter_down),
};

static const struct asp_step i2s2_tx_l_srcdn_up[] = {
	ASP_DSP_SET(0x00c, 0),
};

static const struct asp_step i2s2_tx_l_srcdn_down[] = {
	ASP_DSP_CLEAR(0x00c, 0),
};

static const struct asp_path i2s2_tx_l_srcdn_path = {
	.up = ASP_SEQUENCE(i2s2_tx_l_srcdn_up),
	.down = ASP_SEQUENCE(i2s2_tx_l_srcdn_down),
};

static const struct asp_step i2s2_tx_r_srcdn_up[] = {
	ASP_DSP_SET(0x00c, 1),
};

static const struct asp_step i2s2_tx_r_srcdn_down[] = {
	ASP_DSP_CLEAR(0x00c, 1),
};

static const struct asp_path i2s2_tx_r_srcdn_path = {
	.up = ASP_SEQUENCE(i2s2_tx_r_srcdn_up),
	.down = ASP_SEQUENCE(i2s2_tx_r_srcdn_down),
};

static const struct asp_step i2s2_rx_l_src_up[] = {
	ASP_SET(0x008, 17),
};

static const struct asp_step i2s2_rx_l_src_down[] = {
	ASP_CLEAR(0x008, 17),
};

static const struct asp_path i2s2_rx_l_src_path = {
	.up = ASP_SEQUENCE(i2s2_rx_l_src_up),
	.down = ASP_SEQUENCE(i2s2_rx_l_src_down),
};

static const struct asp_step i2s2_rx_r_src_up[] = {
	ASP_SET(0x008, 18),
};

static const struct asp_step i2s2_rx_r_src_down[] = {
	ASP_CLEAR(0x008, 18),
};

static const struct asp_path i2s2_rx_r_src_path = {
	.up = ASP_SEQUENCE(i2s2_rx_r_src_up),
	.down = ASP_SEQUENCE(i2s2_rx_r_src_down),
};

static const struct asp_step i2s2_bluetooth_loop_up[] = {
	{ 0x020, 0x30000, 0x30000 },
	ASP_SET(0x00c, 7),
};

static const struct asp_step i2s2_bluetooth_loop_down[] = {
	ASP_CLEAR(0x00c, 7),
	{ 0x020, 0x30000, 0x0 },
};

static const struct asp_path i2s2_bluetooth_loop_path = {
	.up = ASP_SEQUENCE(i2s2_bluetooth_loop_up),
	.down = ASP_SEQUENCE(i2s2_bluetooth_loop_down),
};

static const struct asp_step i2s2_ultra_pll_trk_up[] = {
	{ 0x024, 0x3e000, 0x38000 },
	ASP_DSP_SET(0x00c, 8),
};

static const struct asp_step i2s2_ultra_pll_trk_down[] = {
	ASP_DSP_CLEAR(0x00c, 8),
	{ 0x024, 0x3e000, 0x0 },
};

static const struct asp_path i2s2_ultra_pll_trk_path = {
	.up = ASP_SEQUENCE(i2s2_ultra_pll_trk_up),
	.down = ASP_SEQUENCE(i2s2_ultra_pll_trk_down),
};

static const struct asp_step i2s2_ultra_pll_trk_s1_up[] = {
	{ 0x020, 0x3e000, 0x36000 },
	ASP_DSP_SET(0x00c, 7),
};

static const struct asp_step i2s2_ultra_pll_trk_s1_down[] = {
	ASP_DSP_CLEAR(0x00c, 7),
	{ 0x020, 0x3e000, 0x0 },
};

static const struct asp_path i2s2_ultra_pll_trk_s1_path = {
	.up = ASP_SEQUENCE(i2s2_ultra_pll_trk_s1_up),
	.down = ASP_SEQUENCE(i2s2_ultra_pll_trk_s1_down),
};

static const struct asp_step sidetone_up[] = {
	ASP_SET(0x008, 5),
};

static const struct asp_step sidetone_down[] = {
	ASP_CLEAR(0x008, 5),
};

static const struct asp_path sidetone_path = {
	.up = ASP_SEQUENCE(sidetone_up),
	.down = ASP_SEQUENCE(sidetone_down),
};

static const struct snd_soc_dapm_widget asp_widgets[] = {
	SND_SOC_DAPM_INPUT("CODEC3_DN_INPUT"),
	SND_SOC_DAPM_OUTPUT("CODEC3_OUTPUT"),
	SND_SOC_DAPM_INPUT("I2S1_RX_INPUT"),
	SND_SOC_DAPM_OUTPUT("SMARTPA_UP_FIFO_OUTPUT"),
	SND_SOC_DAPM_INPUT("AUDIO_DN_FIFO_INPUT"),
	SND_SOC_DAPM_OUTPUT("I2S1_TX_OUTPUT"),
	SND_SOC_DAPM_INPUT("CODEC3_DN_FIFO_INPUT"),
	SND_SOC_DAPM_INPUT("CARKIT_INPUT"),
	SND_SOC_DAPM_OUTPUT("CARKIT_OUTPUT"),
	SOC_MIXER_ARRAY("DAC_L_MIXER4", 0x00c, 10, 0, dac_l_mixer4),
	SOC_MIXER_ARRAY("DAC_R_MIXER4", 0x00c, 11, 0, dac_r_mixer4),
	SND_SOC_DAPM_MUX("I2S1_TX_L_MUX", SND_SOC_NOPM, 0, 0, &i2s1_tx_l_mux),
	SND_SOC_DAPM_MUX("I2S1_TX_R_MUX", SND_SOC_NOPM, 0, 0, &i2s1_tx_r_mux),
	SND_SOC_DAPM_MUX("I2S1_TDM_TX_L_MUX", SND_SOC_NOPM, 0, 0, &i2s1_tdm_tx_l_mux),
	SND_SOC_DAPM_MUX("I2S1_TDM_TX_R_MUX", SND_SOC_NOPM, 0, 0, &i2s1_tdm_tx_r_mux),
	ASP_SWITCH("I2S1_TX_TDM_SWITCH", &i2s1_tx_tdm_switch, i2s1_tx_tdm_path, ASP_PRE_POST),
	ASP_SWITCH("I2S1_TX_I2S_SWITCH", &i2s1_tx_i2s_switch, i2s1_tx_i2s_path, ASP_PRE_POST),
	ASP_SWITCH("CODEC3_DN_44K1_SWITCH", &codec3_dn_44k1_switch, codec3_dn_44k1_path, ASP_PRE_POST),
	ASP_SWITCH("I2S1_TX_TDM256_SWITCH", &i2s1_tx_tdm256_switch, i2s1_tx_tdm256_path, ASP_PRE_POST),
	ASP_SWITCH("AUDIO_2PA_DN_SWITCH", &audio_2pa_dn_switch, audio_2pa_dn_path, ASP_PRE_POST),
	ASP_SWITCH("AUDIO_4PA_DN_SWITCH", &audio_4pa_dn_switch, audio_4pa_dn_path, ASP_PRE_POST),
	ASP_SWITCH("CODEC3_DN_R_SWITCH", &codec3_dn_r_switch, codec3_dn_r_path, ASP_PRE_POST),
	ASP_SWITCH("IV_2PA_48K_SWITCH", &iv_2pa_48k_switch, iv_2pa_48k_path, ASP_PRE_POST),
	ASP_SWITCH("ASP_CODEC_IV_4PA_SWITCH", &asp_codec_iv_4pa_switch, asp_codec_iv_4pa_path, ASP_PRE_POST),
	ASP_SWITCH("CARKIT_48K_SWITCH", &carkit_48k_switch, carkit_48k_path, ASP_PRE_POST),
	SND_SOC_DAPM_PGA("AUDIO_DN_L_PGA", 0x004, 25, 0, NULL, 0),
	SND_SOC_DAPM_PGA("AUDIO_DN_R_PGA", 0x004, 26, 0, NULL, 0),
	SND_SOC_DAPM_PGA("CODEC3_DN_L_PGA", 0x004, 23, 0, NULL, 0),
	SND_SOC_DAPM_PGA("CODEC3_DN_R_PGA", 0x004, 24, 0, NULL, 0),
	SND_SOC_DAPM_OUT_DRV("I2S1_TX_DRV", 0x014, 16, 0, NULL, 0),
	SND_SOC_DAPM_PGA("DACL_MIXER4_SRC23_CLKEN", 0x008, 19, 0, NULL, 0),
	SND_SOC_DAPM_PGA("DACR_MIXER4_SRC24_CLKEN", 0x008, 20, 0, NULL, 0),
	SND_SOC_DAPM_PGA("AUDIO_DN_L_SRC3_EN", 0x008, 15, 0, NULL, 0),
	SND_SOC_DAPM_PGA("AUDIO_DN_R_SRC4_EN", 0x008, 16, 0, NULL, 0),
	SND_SOC_DAPM_PGA("CODEC3_DN_L_SRC1_EN", 0x008, 13, 0, NULL, 0),
	SND_SOC_DAPM_PGA("CODEC3_DN_R_SRC2_EN", 0x008, 14, 0, NULL, 0),
	SND_SOC_DAPM_SUPPLY("I2S1_SUPPLY", 0x00c, 6, 0, NULL, 0),
	SND_SOC_DAPM_SUPPLY("I2S1_RX_SUPPLY", 0x014, 17, 0, NULL, 0),
	SND_SOC_DAPM_SUPPLY("PLL", SND_SOC_NOPM, 0, 0, asp_pll_event, ASP_PRE_POST),
	SND_SOC_DAPM_INPUT("ULTR_DN_FIFO_INPUT"),
	SND_SOC_DAPM_INPUT("MDM5G_DN_FIFO_INPUT"),
	ASP_SWITCH("AUDIO_8PA_DN_SWITCH", &audio_8pa_dn_switch, audio_8pa_dn_path, ASP_PRE_POST),
	ASP_SWITCH("ASP_CODEC_IV_8PA_SWITCH", &asp_codec_iv_8pa_switch, asp_codec_iv_8pa_path, ASP_PRE_POST),
	SND_SOC_DAPM_PGA("UTLR_DN_L_PGA", 0x004, 21, 0, NULL, 0),
	SND_SOC_DAPM_PGA("UTLR_DN_R_PGA", 0x004, 22, 0, NULL, 0),
	SND_SOC_DAPM_PGA("MDM5G_DN_L_PGA", 0x00c, 13, 0, NULL, 0),
	SND_SOC_DAPM_PGA("MDM5G_DN_R_PGA", 0x00c, 12, 0, NULL, 0),
	SND_SOC_DAPM_INPUT("PDM_MIC12_INPUT"),
	SND_SOC_DAPM_INPUT("PDM_MIC34_INPUT"),
	SND_SOC_DAPM_INPUT("PDM_MIC56_INPUT"),
	SND_SOC_DAPM_INPUT("PDM_MIC78_INPUT"),
	SND_SOC_DAPM_INPUT("AUDIO_MIC_INPUT"),
	SND_SOC_DAPM_INPUT("VOICE_MIC_INPUT"),
	SND_SOC_DAPM_INPUT("ASP_CODEC_MIC3_INPUT"),
	SND_SOC_DAPM_INPUT("ASP_CODEC_MIC4_INPUT"),
	SND_SOC_DAPM_INPUT("ASP_CODEC_MIC5_INPUT"),
	SND_SOC_DAPM_INPUT("ASP_CODEC_MIC6_INPUT"),
	SND_SOC_DAPM_INPUT("ASP_CODEC_MIC7_INPUT"),
	SND_SOC_DAPM_INPUT("ASP_CODEC_MIC8_INPUT"),
	SND_SOC_DAPM_INPUT("ASP_CODEC_MIC34_INPUT"),
	SND_SOC_DAPM_INPUT("ASP_CODEC_MIC_INPUT"),
	SND_SOC_DAPM_OUTPUT("AUDIO_FIFO_OUTPUT"),
	SND_SOC_DAPM_OUTPUT("VOICE_FIFO_OUTPUT"),
	SND_SOC_DAPM_OUTPUT("AUDIO_MIC_OUTPUT"),
	SND_SOC_DAPM_OUTPUT("VOICE_MIC_OUTPUT"),
	SND_SOC_DAPM_OUTPUT("ASP_CODEC_MIC3_FIFO_OUTPUT"),
	SND_SOC_DAPM_OUTPUT("ASP_CODEC_MIC4_FIFO_OUTPUT"),
	SND_SOC_DAPM_OUTPUT("ASP_CODEC_MIC3_OUTPUT"),
	SND_SOC_DAPM_OUTPUT("ASP_CODEC_MIC4_OUTPUT"),
	SND_SOC_DAPM_OUTPUT("ASP_CODEC_MIC34_OUTPUT"),
	SND_SOC_DAPM_OUTPUT("ASP_CODEC_MIC5_FIFO_OUTPUT"),
	SND_SOC_DAPM_OUTPUT("ASP_CODEC_MIC6_FIFO_OUTPUT"),
	SND_SOC_DAPM_OUTPUT("ASP_CODEC_MIC7_FIFO_OUTPUT"),
	SND_SOC_DAPM_OUTPUT("ASP_CODEC_MIC8_FIFO_OUTPUT"),
	SND_SOC_DAPM_OUTPUT("ASP_CODEC_MIC_OUTPUT"),
	SND_SOC_DAPM_SWITCH("DMIC1_IN_SWITCH", SND_SOC_NOPM, 0, 0, &dmic1_in_switch),
	SND_SOC_DAPM_SWITCH("DMIC2_IN_SWITCH", SND_SOC_NOPM, 0, 0, &dmic2_in_switch),
	SND_SOC_DAPM_SWITCH("DMIC3_IN_SWITCH", SND_SOC_NOPM, 0, 0, &dmic3_in_switch),
	SND_SOC_DAPM_SWITCH("DMIC4_IN_SWITCH", SND_SOC_NOPM, 0, 0, &dmic4_in_switch),
	SND_SOC_DAPM_SWITCH("CIC_ADC1_SWITCH", SND_SOC_NOPM, 0, 0, &cic_adc1_switch),
	SND_SOC_DAPM_SWITCH("CIC_ADC2_SWITCH", SND_SOC_NOPM, 0, 0, &cic_adc2_switch),
	SND_SOC_DAPM_SWITCH("CIC_ADC3_SWITCH", SND_SOC_NOPM, 0, 0, &cic_adc3_switch),
	SND_SOC_DAPM_SWITCH("CIC_ADC4_SWITCH", SND_SOC_NOPM, 0, 0, &cic_adc4_switch),
	SND_SOC_DAPM_SWITCH("CIC_ADC5_SWITCH", SND_SOC_NOPM, 0, 0, &cic_adc5_switch),
	SND_SOC_DAPM_SWITCH("CIC_ADC6_SWITCH", SND_SOC_NOPM, 0, 0, &cic_adc6_switch),
	SND_SOC_DAPM_SWITCH("CIC_ADC7_SWITCH", SND_SOC_NOPM, 0, 0, &cic_adc7_switch),
	SND_SOC_DAPM_SWITCH("CIC_ADC8_SWITCH", SND_SOC_NOPM, 0, 0, &cic_adc8_switch),
	SND_SOC_DAPM_SWITCH("AUDIO_UP_L_O_SWITCH", SND_SOC_NOPM, 0, 0, &audio_up_l_o_switch),
	SND_SOC_DAPM_SWITCH("AUDIO_UP_R_O_SWITCH", SND_SOC_NOPM, 0, 0, &audio_up_r_o_switch),
	ASP_SWITCH("AUDIO_2MIC_O_SWITCH", &audio_2mic_o_switch, audio_2mic_o_path, ASP_PRE_POST),
	SND_SOC_DAPM_SWITCH("VOICE_UP_L_O_SWITCH", SND_SOC_NOPM, 0, 0, &voice_up_l_o_switch),
	SND_SOC_DAPM_SWITCH("VOICE_UP_R_O_SWITCH", SND_SOC_NOPM, 0, 0, &voice_up_r_o_switch),
	ASP_SWITCH("VOICE_2MIC_O_SWITCH", &voice_2mic_o_switch, voice_2mic_o_path, ASP_PRE_POST),
	SND_SOC_DAPM_SWITCH("ASP_CODEC_MIC3_O_SWITCH", SND_SOC_NOPM, 0, 0, &asp_codec_mic3_o_switch),
	SND_SOC_DAPM_SWITCH("ASP_CODEC_MIC4_O_SWITCH", SND_SOC_NOPM, 0, 0, &asp_codec_mic4_o_switch),
	ASP_SWITCH("AUDIO_4MIC_O_SWITCH", &audio_4mic_o_switch, audio_4mic_o_path, ASP_PRE_POST),
	ASP_SWITCH("VOICE_4MIC_O_SWITCH", &voice_4mic_o_switch, voice_4mic_o_path, ASP_PRE_POST),
	ASP_SWITCH("AUDIO_6MIC_O_SWITCH", &audio_6mic_o_switch, audio_6mic_o_path, ASP_PRE_POST),
	ASP_SWITCH("AUDIO_8MIC_O_SWITCH", &audio_8mic_o_switch, audio_8mic_o_path, ASP_PRE_POST),
	ASP_SWITCH("VOICE_8MIC_O_SWITCH", &voice_8mic_o_switch, voice_8mic_o_path, ASP_PRE_POST),
	ASP_SWITCH("ASP_CODEC_MIC34_O_SWITCH", &asp_codec_mic34_o_switch, asp_codec_mic34_o_path, ASP_PRE_POST),
	ASP_SWITCH("ASP_CODEC_MIC_O_SWITCH", &asp_codec_mic_o_switch, asp_codec_mic_o_path, ASP_PRE_POST),
	SND_SOC_DAPM_MUX("ADC1_MUX", SND_SOC_NOPM, 0, 0, &adc1_mux),
	SND_SOC_DAPM_MUX("ADC2_MUX", SND_SOC_NOPM, 0, 0, &adc2_mux),
	SND_SOC_DAPM_MUX("ADC3_MUX", SND_SOC_NOPM, 0, 0, &adc3_mux),
	SND_SOC_DAPM_MUX("ADC4_MUX", SND_SOC_NOPM, 0, 0, &adc4_mux),
	SND_SOC_DAPM_MUX("AUDIO_UP_L_MUX", SND_SOC_NOPM, 0, 0, &audio_up_l_mux),
	SND_SOC_DAPM_MUX("AUDIO_UP_R_MUX", SND_SOC_NOPM, 0, 0, &audio_up_r_mux),
	SND_SOC_DAPM_MUX("VOICE_UP_L_MUX", SND_SOC_NOPM, 0, 0, &voice_up_l_mux),
	SND_SOC_DAPM_MUX("VOICE_UP_R_MUX", SND_SOC_NOPM, 0, 0, &voice_up_r_mux),
	SND_SOC_DAPM_MUX("ASP_CODEC_MIC3_MUX", SND_SOC_NOPM, 0, 0, &asp_codec_mic3_mux),
	SND_SOC_DAPM_MUX("ASP_CODEC_MIC4_MUX", SND_SOC_NOPM, 0, 0, &asp_codec_mic4_mux),
	ASP_PGA("ADC1", 1, adc1_path, ASP_PRE_POST),
	ASP_PGA("ADC2", 1, adc2_path, ASP_PRE_POST),
	ASP_PGA("ADC3", 1, adc3_path, ASP_PRE_POST),
	ASP_PGA("ADC4", 1, adc4_path, ASP_PRE_POST),
	ASP_PGA("ADC5", 1, adc5_path, ASP_PRE_POST),
	ASP_PGA("ADC6", 1, adc6_path, ASP_PRE_POST),
	ASP_PGA("ADC7", 1, adc7_path, ASP_PRE_POST),
	ASP_PGA("ADC8", 1, adc8_path, ASP_PRE_POST),
	SND_SOC_DAPM_INPUT("ADC_SPA1_INPUT"),
	SND_SOC_DAPM_INPUT("ADC_SPA2_INPUT"),
	SND_SOC_DAPM_OUTPUT("SPA1_UP_FIFO_OUTPUT"),
	SND_SOC_DAPM_OUTPUT("SPA2_UP_FIFO_OUTPUT"),
	SND_SOC_DAPM_OUTPUT("DAC_SPA1_OUTPUT"),
	SND_SOC_DAPM_OUTPUT("DAC_SPA2_OUTPUT"),
	ASP_SWITCH("SPA1_I_UP_FIFO_SWITCH", &spa1_i_up_fifo_switch, spa1_i_up_fifo_path, ASP_POST_PRE),
	ASP_SWITCH("SPA1_V_UP_FIFO_SWITCH", &spa1_v_up_fifo_switch, spa1_v_up_fifo_path, ASP_POST_PRE),
	ASP_SWITCH("SPA2_I_UP_FIFO_SWITCH", &spa2_i_up_fifo_switch, spa2_i_up_fifo_path, ASP_POST_PRE),
	ASP_SWITCH("SPA2_V_UP_FIFO_SWITCH", &spa2_v_up_fifo_switch, spa2_v_up_fifo_path, ASP_POST_PRE),
	ASP_PGA("ADC_SPAI1_FILTER", 0, adc_spai1_filter_path, ASP_POST_PRE),
	ASP_PGA("ADC_SPAV1_FILTER", 0, adc_spav1_filter_path, ASP_POST_PRE),
	ASP_PGA("ADC_SPAI2_FILTER", 0, adc_spai2_filter_path, ASP_POST_PRE),
	ASP_PGA("ADC_SPAV2_FILTER", 0, adc_spav2_filter_path, ASP_POST_PRE),
	ASP_PGA("DACL_FILTER", 0, dacl_filter_path, ASP_POST_PRE),
	ASP_PGA("DACR_FILTER", 0, dacr_filter_path, ASP_POST_PRE),
	SOC_MIXER_ARRAY("AU_L_EN_MIXER", 0x0c8, 24, 0, au_l_en_mixer),
	SOC_MIXER_ARRAY("AU_R_EN_MIXER", 0x0c8, 15, 0, au_r_en_mixer),
	SND_SOC_DAPM_MUX("DACL_MUX", SND_SOC_NOPM, 0, 0, &dacl_mux),
	SND_SOC_DAPM_MUX("DACR_MUX", SND_SOC_NOPM, 0, 0, &dacr_mux),
	SND_SOC_DAPM_INPUT("I2S2_RX_INPUT"),
	SND_SOC_DAPM_OUTPUT("I2S2_TX_OUTPUT"),
	SND_SOC_DAPM_OUTPUT("I2S2_ULTRA_PLL_TRK_OUTPUT"),
	/* DA Combine V5 owns the unprefixed factory loopback on this card. */
	SND_SOC_DAPM_OUTPUT("ASP_I2S2_BLUETOOTH_LOOP_OUTPUT"),
	SND_SOC_DAPM_INPUT("ASP_I2S2_BLUETOOTH_LOOP_INPUT"),
	SND_SOC_DAPM_INPUT("I2S2_ULTRA_PLL_TRK_INPUT"),
	SOC_MIXER_ARRAY("I2S2_TX_MIXER2", 0x00c, 14, 0, i2s2_tx_mixer2),
	SND_SOC_DAPM_MUX("BT_TX_SRCDN_MUX", SND_SOC_NOPM, 0, 0, &bt_tx_srcdn_mux),
	SND_SOC_DAPM_MUX("I2S2_TX_R_SEL_MUX", SND_SOC_NOPM, 0, 0, &i2s2_tx_r_sel_mux),
	ASP_SWITCH("I2S2_TX_L_SRCDN_SWITCH", &i2s2_tx_l_srcdn_switch, i2s2_tx_l_srcdn_path, ASP_PRE_POST),
	ASP_SWITCH("I2S2_TX_R_SRCDN_SWITCH", &i2s2_tx_r_srcdn_switch, i2s2_tx_r_srcdn_path, ASP_PRE_POST),
	SND_SOC_DAPM_SWITCH("I2S2_TX_L_SWITCH", SND_SOC_NOPM, 0, 0, &i2s2_tx_l_switch),
	SND_SOC_DAPM_SWITCH("I2S2_TX_R_SWITCH", SND_SOC_NOPM, 0, 0, &i2s2_tx_r_switch),
	SND_SOC_DAPM_SWITCH("I2S2_RX_L_SWITCH", SND_SOC_NOPM, 0, 0, &i2s2_rx_l_switch),
	SND_SOC_DAPM_SWITCH("I2S2_RX_R_SWITCH", SND_SOC_NOPM, 0, 0, &i2s2_rx_r_switch),
	ASP_SWITCH("I2S2_RX_L_SRC_SWITCH", &i2s2_rx_l_src_switch, i2s2_rx_l_src_path, ASP_PRE_POST),
	ASP_SWITCH("I2S2_RX_R_SRC_SWITCH", &i2s2_rx_r_src_switch, i2s2_rx_r_src_path, ASP_PRE_POST),
	SND_SOC_DAPM_PGA("I2S2_RX_L_PGA", 0x008, 3, 0, NULL, 0),
	SND_SOC_DAPM_PGA("I2S2_RX_R_PGA", 0x008, 4, 0, NULL, 0),
	SND_SOC_DAPM_OUT_DRV("I2S2_TX_DRV", 0x020, 16, 0, NULL, 0),
	SND_SOC_DAPM_SUPPLY("I2S2_SUPPLY", 0x00c, 7, 0, NULL, 0),
	SND_SOC_DAPM_SUPPLY("I2S2_RX_SUPPLY", 0x020, 17, 0, NULL, 0),
	ASP_SWITCH("ASP_I2S2_BLUETOOTH_LOOP_SWITCH", &i2s2_bluetooth_loop_switch, i2s2_bluetooth_loop_path, ASP_PRE_POST),
	ASP_SWITCH("I2S2_ULTRA_PLL_TRK_SWITCH", &i2s2_ultra_pll_trk_switch, i2s2_ultra_pll_trk_path, ASP_PRE_POST),
	SND_SOC_DAPM_INPUT("SIDETONE_INPUT"),
	SND_SOC_DAPM_OUTPUT("SIDETONE_OUTPUT"),
	ASP_SWITCH("SIDETONE_SWITCH", &sidetone_switch, sidetone_path, ASP_PRE_POST),
	SND_SOC_DAPM_MUX("SIDETONE_PAG_DIN_MUX", SND_SOC_NOPM, 0, 0, &sidetone_pag_din_mux),
};

static const struct snd_soc_dapm_route asp_routes[] = {
	/* audio */
	{ "I2S1_RX_INPUT", NULL, "I2S1_SUPPLY" },
	{ "I2S1_RX_INPUT", NULL, "I2S1_RX_SUPPLY" },
	{ "IV_2PA_48K_SWITCH", "ENABLE", "I2S1_RX_INPUT" },
	{ "ASP_CODEC_IV_4PA_SWITCH", "ENABLE", "I2S1_RX_INPUT" },
	{ "SMARTPA_UP_FIFO_OUTPUT", NULL, "IV_2PA_48K_SWITCH" },
	{ "SMARTPA_UP_FIFO_OUTPUT", NULL, "ASP_CODEC_IV_4PA_SWITCH" },
	{ "AUDIO_2PA_DN_SWITCH", "ENABLE", "AUDIO_DN_FIFO_INPUT" },
	{ "AUDIO_DN_L_PGA", NULL, "AUDIO_2PA_DN_SWITCH" },
	{ "AUDIO_DN_R_PGA", NULL, "AUDIO_2PA_DN_SWITCH" },
	{ "AUDIO_DN_L_SRC3_EN", NULL, "AUDIO_DN_L_PGA" },
	{ "AUDIO_DN_R_SRC4_EN", NULL, "AUDIO_DN_R_PGA" },
	{ "DAC_L_MIXER4", "AUDIO_DN_L", "AUDIO_DN_L_SRC3_EN" },
	{ "DAC_R_MIXER4", "AUDIO_DN_R", "AUDIO_DN_R_SRC4_EN" },
	{ "I2S1_TX_TDM256_SWITCH", "ENABLE", "AUDIO_DN_L_SRC3_EN" },
	{ "I2S1_TX_TDM256_SWITCH", "ENABLE", "AUDIO_DN_R_SRC4_EN" },
	{ "DACL_MIXER4_SRC23_CLKEN", NULL, "DAC_L_MIXER4" },
	{ "DACR_MIXER4_SRC24_CLKEN", NULL, "DAC_R_MIXER4" },
	{ "I2S1_TX_L_MUX", "MIXER4_SRC_L", "DACL_MIXER4_SRC23_CLKEN" },
	{ "I2S1_TX_R_MUX", "MIXER4_SRC_R", "DACR_MIXER4_SRC24_CLKEN" },
	{ "I2S1_TX_I2S_SWITCH", "ENABLE", "I2S1_TX_L_MUX" },
	{ "I2S1_TX_I2S_SWITCH", "ENABLE", "I2S1_TX_R_MUX" },
	{ "I2S1_TX_DRV", NULL, "I2S1_TX_TDM256_SWITCH" },
	{ "I2S1_TX_DRV", NULL, "I2S1_TX_I2S_SWITCH" },
	{ "I2S1_TX_OUTPUT", NULL, "I2S1_TX_DRV" },
	{ "I2S1_TX_OUTPUT", NULL, "I2S1_SUPPLY" },
	{ "AUDIO_DN_FIFO_INPUT", NULL, "PLL" },
	{ "AUDIO_4PA_DN_SWITCH", "ENABLE", "AUDIO_DN_FIFO_INPUT" },
	{ "AUDIO_4PA_DN_SWITCH", "ENABLE", "CODEC3_DN_FIFO_INPUT" },
	{ "CODEC3_DN_44K1_SWITCH", "ENABLE", "CODEC3_DN_INPUT" },
	{ "CODEC3_DN_R_SWITCH", "ENABLE", "CODEC3_DN_FIFO_INPUT" },
	{ "AUDIO_DN_L_PGA", NULL, "AUDIO_4PA_DN_SWITCH" },
	{ "AUDIO_DN_R_PGA", NULL, "AUDIO_4PA_DN_SWITCH" },
	{ "CODEC3_DN_L_PGA", NULL, "AUDIO_4PA_DN_SWITCH" },
	{ "CODEC3_DN_R_PGA", NULL, "AUDIO_4PA_DN_SWITCH" },
	{ "CODEC3_DN_R_PGA", NULL, "CODEC3_DN_R_SWITCH" },
	{ "CODEC3_DN_L_SRC1_EN", NULL, "CODEC3_DN_L_PGA" },
	{ "CODEC3_DN_R_SRC2_EN", NULL, "CODEC3_DN_R_PGA" },
	{ "I2S1_TDM_TX_L_MUX", "AUDIO_DN_L", "AUDIO_DN_L_SRC3_EN" },
	{ "I2S1_TDM_TX_R_MUX", "AUDIO_DN_R", "AUDIO_DN_R_SRC4_EN" },
	{ "I2S1_TDM_TX_L_MUX", "MIXER4_SRC_L", "DACL_MIXER4_SRC23_CLKEN" },
	{ "I2S1_TDM_TX_R_MUX", "MIXER4_SRC_R", "DACR_MIXER4_SRC24_CLKEN" },
	{ "I2S1_TX_TDM_SWITCH", "ENABLE", "I2S1_TDM_TX_L_MUX" },
	{ "I2S1_TX_TDM_SWITCH", "ENABLE", "I2S1_TDM_TX_R_MUX" },
	{ "I2S1_TX_TDM_SWITCH", "ENABLE", "CODEC3_DN_L_SRC1_EN" },
	{ "I2S1_TX_TDM_SWITCH", "ENABLE", "CODEC3_DN_R_SRC2_EN" },
	{ "I2S1_TX_TDM256_SWITCH", "ENABLE", "CODEC3_DN_L_SRC1_EN" },
	{ "I2S1_TX_TDM256_SWITCH", "ENABLE", "CODEC3_DN_R_SRC2_EN" },
	{ "DAC_L_MIXER4", "CODEC3_DN_L", "CODEC3_DN_L_SRC1_EN" },
	{ "DAC_R_MIXER4", "CODEC3_DN_R", "CODEC3_DN_R_SRC2_EN" },
	{ "I2S1_TX_DRV", NULL, "I2S1_TX_TDM_SWITCH" },
	{ "CODEC3_OUTPUT", NULL, "CODEC3_DN_44K1_SWITCH" },
	{ "CARKIT_48K_SWITCH", "ENABLE", "CARKIT_INPUT" },
	{ "CARKIT_OUTPUT", NULL, "CARKIT_48K_SWITCH" },
	/* play_dn_8pa */
	{ "AUDIO_8PA_DN_SWITCH", "ENABLE", "AUDIO_DN_FIFO_INPUT" },
	{ "AUDIO_8PA_DN_SWITCH", "ENABLE", "CODEC3_DN_FIFO_INPUT" },
	{ "AUDIO_8PA_DN_SWITCH", "ENABLE", "ULTR_DN_FIFO_INPUT" },
	{ "AUDIO_8PA_DN_SWITCH", "ENABLE", "MDM5G_DN_FIFO_INPUT" },
	{ "ASP_CODEC_IV_8PA_SWITCH", "ENABLE", "I2S1_RX_INPUT" },
	{ "AUDIO_DN_L_PGA", NULL, "AUDIO_8PA_DN_SWITCH" },
	{ "AUDIO_DN_R_PGA", NULL, "AUDIO_8PA_DN_SWITCH" },
	{ "CODEC3_DN_L_PGA", NULL, "AUDIO_8PA_DN_SWITCH" },
	{ "CODEC3_DN_R_PGA", NULL, "AUDIO_8PA_DN_SWITCH" },
	{ "UTLR_DN_L_PGA", NULL, "AUDIO_8PA_DN_SWITCH" },
	{ "UTLR_DN_R_PGA", NULL, "AUDIO_8PA_DN_SWITCH" },
	{ "MDM5G_DN_L_PGA", NULL, "AUDIO_8PA_DN_SWITCH" },
	{ "MDM5G_DN_R_PGA", NULL, "AUDIO_8PA_DN_SWITCH" },
	{ "I2S1_TX_TDM256_SWITCH", "ENABLE", "AUDIO_DN_L_PGA" },
	{ "I2S1_TX_TDM256_SWITCH", "ENABLE", "AUDIO_DN_R_PGA" },
	{ "I2S1_TX_TDM256_SWITCH", "ENABLE", "CODEC3_DN_L_PGA" },
	{ "I2S1_TX_TDM256_SWITCH", "ENABLE", "CODEC3_DN_R_PGA" },
	{ "I2S1_TX_TDM256_SWITCH", "ENABLE", "UTLR_DN_L_PGA" },
	{ "I2S1_TX_TDM256_SWITCH", "ENABLE", "UTLR_DN_R_PGA" },
	{ "I2S1_TX_TDM256_SWITCH", "ENABLE", "MDM5G_DN_L_PGA" },
	{ "I2S1_TX_TDM256_SWITCH", "ENABLE", "MDM5G_DN_R_PGA" },
	{ "SMARTPA_UP_FIFO_OUTPUT", NULL, "ASP_CODEC_IV_8PA_SWITCH" },
	/* uplink */
	{ "DMIC1_IN_SWITCH", "ENABLE", "PDM_MIC12_INPUT" },
	{ "CIC_ADC1_SWITCH", "ENABLE", "DMIC1_IN_SWITCH" },
	{ "CIC_ADC2_SWITCH", "ENABLE", "DMIC1_IN_SWITCH" },
	{ "ADC1_MUX", "DMIC1", "CIC_ADC1_SWITCH" },
	{ "ADC2_MUX", "DMIC1", "CIC_ADC2_SWITCH" },
	{ "ADC1", NULL, "ADC1_MUX" },
	{ "ADC2", NULL, "ADC2_MUX" },
	{ "AUDIO_UP_L_MUX", "ASP_CODEC_MIC1_ADC", "ADC1" },
	{ "AUDIO_UP_R_MUX", "ASP_CODEC_MIC1_ADC", "ADC1" },
	{ "VOICE_UP_L_MUX", "ASP_CODEC_MIC1_ADC", "ADC1" },
	{ "VOICE_UP_R_MUX", "ASP_CODEC_MIC1_ADC", "ADC1" },
	{ "AUDIO_UP_L_MUX", "ASP_CODEC_MIC2_ADC", "ADC2" },
	{ "AUDIO_UP_R_MUX", "ASP_CODEC_MIC2_ADC", "ADC2" },
	{ "VOICE_UP_L_MUX", "ASP_CODEC_MIC2_ADC", "ADC2" },
	{ "VOICE_UP_R_MUX", "ASP_CODEC_MIC2_ADC", "ADC2" },
	{ "AUDIO_UP_L_O_SWITCH", "ENABLE", "AUDIO_UP_L_MUX" },
	{ "AUDIO_UP_R_O_SWITCH", "ENABLE", "AUDIO_UP_R_MUX" },
	{ "VOICE_UP_L_O_SWITCH", "ENABLE", "VOICE_UP_L_MUX" },
	{ "VOICE_UP_R_O_SWITCH", "ENABLE", "VOICE_UP_R_MUX" },
	{ "AUDIO_FIFO_OUTPUT", NULL, "AUDIO_UP_L_O_SWITCH" },
	{ "AUDIO_FIFO_OUTPUT", NULL, "AUDIO_UP_R_O_SWITCH" },
	{ "VOICE_FIFO_OUTPUT", NULL, "VOICE_UP_L_O_SWITCH" },
	{ "VOICE_FIFO_OUTPUT", NULL, "VOICE_UP_R_O_SWITCH" },
	{ "AUDIO_2MIC_O_SWITCH", "ENABLE", "AUDIO_MIC_INPUT" },
	{ "VOICE_2MIC_O_SWITCH", "ENABLE", "VOICE_MIC_INPUT" },
	{ "AUDIO_MIC_OUTPUT", NULL, "AUDIO_2MIC_O_SWITCH" },
	{ "VOICE_MIC_OUTPUT", NULL, "VOICE_2MIC_O_SWITCH" },
	{ "DMIC2_IN_SWITCH", "ENABLE", "PDM_MIC34_INPUT" },
	{ "CIC_ADC3_SWITCH", "ENABLE", "DMIC2_IN_SWITCH" },
	{ "CIC_ADC4_SWITCH", "ENABLE", "DMIC2_IN_SWITCH" },
	{ "ADC3_MUX", "DMIC2", "CIC_ADC3_SWITCH" },
	{ "ADC4_MUX", "DMIC2", "CIC_ADC4_SWITCH" },
	{ "ADC3", NULL, "ADC3_MUX" },
	{ "ADC4", NULL, "ADC4_MUX" },
	{ "ASP_CODEC_MIC3_MUX", "ASP_CODEC_MIC3_ADC", "ADC3" },
	{ "ASP_CODEC_MIC3_MUX", "ASP_CODEC_MIC4_ADC", "ADC4" },
	{ "ASP_CODEC_MIC4_MUX", "ASP_CODEC_MIC3_ADC", "ADC3" },
	{ "ASP_CODEC_MIC4_MUX", "ASP_CODEC_MIC4_ADC", "ADC4" },
	{ "ASP_CODEC_MIC3_O_SWITCH", "ENABLE", "ASP_CODEC_MIC3_MUX" },
	{ "ASP_CODEC_MIC4_O_SWITCH", "ENABLE", "ASP_CODEC_MIC4_MUX" },
	{ "ASP_CODEC_MIC3_FIFO_OUTPUT", NULL, "ASP_CODEC_MIC3_O_SWITCH" },
	{ "ASP_CODEC_MIC4_FIFO_OUTPUT", NULL, "ASP_CODEC_MIC4_O_SWITCH" },
	{ "AUDIO_4MIC_O_SWITCH", "ENABLE", "AUDIO_MIC_INPUT" },
	{ "VOICE_4MIC_O_SWITCH", "ENABLE", "VOICE_MIC_INPUT" },
	{ "AUDIO_MIC_OUTPUT", NULL, "AUDIO_4MIC_O_SWITCH" },
	{ "VOICE_MIC_OUTPUT", NULL, "VOICE_4MIC_O_SWITCH" },
	{ "ASP_CODEC_MIC34_O_SWITCH", "ENABLE", "ASP_CODEC_MIC34_INPUT" },
	{ "ASP_CODEC_MIC34_OUTPUT", NULL, "ASP_CODEC_MIC34_O_SWITCH" },
	{ "DMIC3_IN_SWITCH", "ENABLE", "PDM_MIC56_INPUT" },
	{ "CIC_ADC5_SWITCH", "ENABLE", "DMIC3_IN_SWITCH" },
	{ "CIC_ADC6_SWITCH", "ENABLE", "DMIC3_IN_SWITCH" },
	{ "ADC5", NULL, "CIC_ADC5_SWITCH" },
	{ "ADC6", NULL, "CIC_ADC6_SWITCH" },
	{ "ASP_CODEC_MIC5_FIFO_OUTPUT", NULL, "ADC5" },
	{ "ASP_CODEC_MIC6_FIFO_OUTPUT", NULL, "ADC6" },
	{ "ASP_CODEC_MIC_O_SWITCH", "ENABLE", "ASP_CODEC_MIC_INPUT" },
	{ "ASP_CODEC_MIC_OUTPUT", NULL, "ASP_CODEC_MIC_O_SWITCH" },
	{ "AUDIO_6MIC_O_SWITCH", "ENABLE", "AUDIO_MIC_INPUT" },
	{ "AUDIO_MIC_OUTPUT", NULL, "AUDIO_6MIC_O_SWITCH" },
	{ "DMIC4_IN_SWITCH", "ENABLE", "PDM_MIC78_INPUT" },
	{ "CIC_ADC7_SWITCH", "ENABLE", "DMIC4_IN_SWITCH" },
	{ "CIC_ADC8_SWITCH", "ENABLE", "DMIC4_IN_SWITCH" },
	{ "ADC7", NULL, "CIC_ADC7_SWITCH" },
	{ "ADC8", NULL, "CIC_ADC8_SWITCH" },
	{ "ASP_CODEC_MIC7_FIFO_OUTPUT", NULL, "ADC7" },
	{ "ASP_CODEC_MIC8_FIFO_OUTPUT", NULL, "ADC8" },
	{ "AUDIO_8MIC_O_SWITCH", "ENABLE", "AUDIO_MIC_INPUT" },
	{ "VOICE_8MIC_O_SWITCH", "ENABLE", "VOICE_MIC_INPUT" },
	{ "AUDIO_MIC_OUTPUT", NULL, "AUDIO_8MIC_O_SWITCH" },
	{ "VOICE_MIC_OUTPUT", NULL, "VOICE_8MIC_O_SWITCH" },
	{ "AUDIO_UP_L_MUX", "MIXER4_L", "DAC_L_MIXER4" },
	{ "AUDIO_UP_L_MUX", "AUDIO_DN_L", "AUDIO_DN_L_SRC3_EN" },
	{ "AUDIO_UP_R_MUX", "MIXER4_R", "DAC_R_MIXER4" },
	{ "AUDIO_UP_R_MUX", "AUDIO_DN_R", "AUDIO_DN_R_SRC4_EN" },
	{ "VOICE_UP_L_MUX", "MIXER4_L", "DAC_L_MIXER4" },
	{ "VOICE_UP_L_MUX", "CODEC3_DN_L", "CODEC3_DN_L_SRC1_EN" },
	{ "VOICE_UP_R_MUX", "CODEC3_DN_R", "CODEC3_DN_R_SRC2_EN" },
	{ "VOICE_UP_R_MUX", "MIXER4_R", "DAC_R_MIXER4" },
	/* au_pa */
	{ "AU_L_EN_MIXER", "AU_ADC_SPA1_EN", "ADC_SPA1_INPUT" },
	{ "AU_R_EN_MIXER", "AU_ADC_SPA2_EN", "ADC_SPA2_INPUT" },
	{ "ADC_SPAI1_FILTER", NULL, "AU_L_EN_MIXER" },
	{ "ADC_SPAV1_FILTER", NULL, "AU_L_EN_MIXER" },
	{ "ADC_SPAI2_FILTER", NULL, "AU_R_EN_MIXER" },
	{ "ADC_SPAV2_FILTER", NULL, "AU_R_EN_MIXER" },
	{ "SPA1_I_UP_FIFO_SWITCH", "ENABLE", "ADC_SPAI1_FILTER" },
	{ "SPA1_V_UP_FIFO_SWITCH", "ENABLE", "ADC_SPAV1_FILTER" },
	{ "SPA2_I_UP_FIFO_SWITCH", "ENABLE", "ADC_SPAI2_FILTER" },
	{ "SPA2_V_UP_FIFO_SWITCH", "ENABLE", "ADC_SPAV2_FILTER" },
	{ "SPA1_UP_FIFO_OUTPUT", NULL, "SPA1_I_UP_FIFO_SWITCH" },
	{ "SPA1_UP_FIFO_OUTPUT", NULL, "SPA1_V_UP_FIFO_SWITCH" },
	{ "SPA2_UP_FIFO_OUTPUT", NULL, "SPA2_I_UP_FIFO_SWITCH" },
	{ "SPA2_UP_FIFO_OUTPUT", NULL, "SPA2_V_UP_FIFO_SWITCH" },
	{ "DACL_MUX", "AUDIO_DN_L_PGA_OUT", "AUDIO_DN_L_PGA" },
	{ "DACL_MUX", "CODEC3_DN_L_PGA_OUT", "CODEC3_DN_L_PGA" },
	{ "DACR_MUX", "AUDIO_DN_R_PGA_OUT", "AUDIO_DN_R_PGA" },
	{ "DACR_MUX", "CODEC3_DN_R_PGA_OUT", "CODEC3_DN_R_PGA" },
	{ "DACL_FILTER", NULL, "DACL_MUX" },
	{ "DACR_FILTER", NULL, "DACR_MUX" },
	{ "AU_L_EN_MIXER", "AU_DAC_SPA1_EN", "DACL_FILTER" },
	{ "AU_R_EN_MIXER", "AU_DAC_SPA2_EN", "DACR_FILTER" },
	{ "DAC_SPA1_OUTPUT", NULL, "AU_L_EN_MIXER" },
	{ "DAC_SPA2_OUTPUT", NULL, "AU_R_EN_MIXER" },
	/* btfm */
	{ "I2S2_TX_MIXER2", "MIXER4_L", "DAC_L_MIXER4" },
	{ "I2S2_TX_MIXER2", "MIXER4_R", "DAC_R_MIXER4" },
	{ "BT_TX_SRCDN_MUX", "MIXER4_L", "DAC_L_MIXER4" },
	{ "I2S2_TX_R_SRCDN_SWITCH", "ENABLE", "DAC_R_MIXER4" },
	{ "BT_TX_SRCDN_MUX", "I2S2_MIXER2", "I2S2_TX_MIXER2" },
	{ "I2S2_TX_L_SRCDN_SWITCH", "ENABLE", "BT_TX_SRCDN_MUX" },
	{ "I2S2_TX_L_SWITCH", "ENABLE", "I2S2_TX_L_SRCDN_SWITCH" },
	{ "I2S2_TX_R_SEL_MUX", "I2S2_TX_L_BTMATCH", "I2S2_TX_L_SRCDN_SWITCH" },
	{ "I2S2_TX_R_SEL_MUX", "I2S2_TX_R_BTMATCH", "I2S2_TX_R_SRCDN_SWITCH" },
	{ "I2S2_TX_R_SWITCH", "ENABLE", "I2S2_TX_R_SEL_MUX" },
	{ "I2S2_TX_DRV", NULL, "I2S2_TX_L_SWITCH" },
	{ "I2S2_TX_DRV", NULL, "I2S2_TX_R_SWITCH" },
	{ "I2S2_TX_OUTPUT", NULL, "I2S2_TX_DRV" },
	{ "I2S2_TX_OUTPUT", NULL, "I2S2_SUPPLY" },
	{ "I2S2_RX_INPUT", NULL, "I2S2_SUPPLY" },
	{ "I2S2_RX_INPUT", NULL, "I2S2_RX_SUPPLY" },
	{ "I2S2_RX_L_SWITCH", "ENABLE", "I2S2_RX_INPUT" },
	{ "I2S2_RX_R_SWITCH", "ENABLE", "I2S2_RX_INPUT" },
	{ "I2S2_RX_L_PGA", NULL, "I2S2_RX_L_SWITCH" },
	{ "I2S2_RX_R_PGA", NULL, "I2S2_RX_R_SWITCH" },
	{ "I2S2_RX_L_SRC_SWITCH", "ENABLE", "I2S2_RX_L_PGA" },
	{ "I2S2_RX_R_SRC_SWITCH", "ENABLE", "I2S2_RX_R_PGA" },
	{ "VOICE_UP_L_MUX", NULL, "I2S2_RX_L_PGA" },
	{ "VOICE_UP_R_MUX", NULL, "I2S2_RX_R_PGA" },
	{ "VOICE_UP_L_MUX", "I2S2_RX_L", "I2S2_RX_L_SRC_SWITCH" },
	{ "VOICE_UP_R_MUX", "I2S2_RX_R", "I2S2_RX_R_SRC_SWITCH" },
	{ "AUDIO_UP_L_MUX", "I2S2_RX_L", "I2S2_RX_L_SRC_SWITCH" },
	{ "AUDIO_UP_R_MUX", "I2S2_RX_R", "I2S2_RX_R_SRC_SWITCH" },
	{ "DAC_L_MIXER4", "I2S2_RX_L", "I2S2_RX_L_SRC_SWITCH" },
	{ "DAC_R_MIXER4", "I2S2_RX_R", "I2S2_RX_R_SRC_SWITCH" },
	{ "I2S2_ULTRA_PLL_TRK_SWITCH", "ENABLE", "I2S2_ULTRA_PLL_TRK_INPUT" },
	{ "I2S2_ULTRA_PLL_TRK_OUTPUT", NULL, "I2S2_ULTRA_PLL_TRK_SWITCH" },
	{ "ASP_I2S2_BLUETOOTH_LOOP_OUTPUT", NULL, "I2S2_SUPPLY" },
	{ "ASP_I2S2_BLUETOOTH_LOOP_SWITCH", "ENABLE", "ASP_I2S2_BLUETOOTH_LOOP_INPUT" },
	{ "ASP_I2S2_BLUETOOTH_LOOP_OUTPUT", NULL, "ASP_I2S2_BLUETOOTH_LOOP_SWITCH" },
	/* sidetone */
	{ "SIDETONE_PAG_DIN_MUX", "MIC1_ADC", "ADC1" },
	{ "SIDETONE_PAG_DIN_MUX", "MIC2_ADC", "ADC2" },
	{ "SIDETONE_PAG_DIN_MUX", "MIC3_ADC", "ADC3" },
	{ "SIDETONE_PAG_DIN_MUX", "MIC4_ADC", "ADC4" },
	{ "SIDETONE_PAG_DIN_MUX", "MIC5_ADC", "ADC5" },
	{ "SIDETONE_PAG_DIN_MUX", "MIC6_ADC", "ADC6" },
	{ "SIDETONE_PAG_DIN_MUX", "MIC7_ADC", "ADC7" },
	{ "SIDETONE_PAG_DIN_MUX", "MIC8_ADC", "ADC8" },
	{ "SIDETONE_SWITCH", "ENABLE", "SIDETONE_PAG_DIN_MUX" },
	{ "SIDETONE_SWITCH", "ENABLE", "SIDETONE_INPUT" },
	{ "SIDETONE_OUTPUT", NULL, "SIDETONE_SWITCH" },
	{ "DAC_L_MIXER4", "SIDETONE", "SIDETONE_SWITCH" },
	{ "DAC_R_MIXER4", "SIDETONE", "SIDETONE_SWITCH" },
};
