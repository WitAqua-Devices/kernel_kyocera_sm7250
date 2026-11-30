# SPDX-License-Identifier: GPL-2.0
# TORQUE 5G (KYG01) - Kyocera MIZUKI03

dtb-$(CONFIG_MACH_KYOCERA_KYG01) += \
	lito.dtb \
	lito-v2.dtb

ifeq ($(CONFIG_BUILD_ARM64_DT_OVERLAY),y)
dtbo-$(CONFIG_MACH_KYOCERA_KYG01) += \
	sm7250-MIZUKI03-rev10-overlay.dtbo \
	sm7250-MIZUKI03-rev60-overlay.dtbo

sm7250-MIZUKI03-rev10-overlay.dtbo-base := lito.dtb lito-v2.dtb
sm7250-MIZUKI03-rev60-overlay.dtbo-base := lito.dtb lito-v2.dtb
endif

always		:= $(dtb-y)
subdir-y	:= $(dts-dirs)
clean-files	:= *.dtb *.dtbo
