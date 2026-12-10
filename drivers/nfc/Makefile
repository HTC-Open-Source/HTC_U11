#
# Makefile for nfc devices
#

obj-$(CONFIG_NFC_PN544)		+= pn544/
obj-$(CONFIG_NFC_MICROREAD)	+= microread/
obj-$(CONFIG_NFC_PN533)		+= pn533.o
obj-$(CONFIG_NFC_WILINK)	+= nfcwilink.o
obj-$(CONFIG_NFC_MEI_PHY)	+= mei_phy.o
obj-$(CONFIG_NFC_QNCI)		+= nfc-nci.o
obj-$(CONFIG_NFC_NQ)		+= nq-nci.o
obj-$(CONFIG_SENSORS_NFC_PN553)        += nq-nci-htc.o
ifneq ($(findstring HarmonyADTWL,$(PRIVATE_SKU_NAME)),HarmonyADTWL)
obj-$(CONFIG_SENSORS_NFC_PN553)        += nq-nci-htc_nc_setting.o
obj-$(CONFIG_SENSORS_NFC_PN553)        += nq-nci-htc-mfg.o
else
obj-$(CONFIG_SENSORS_NFC_PN553)        += nq-nci-htc-mfg_hay_a.o
obj-$(CONFIG_SENSORS_NFC_PN553)        += pn80t_htc.o
endif

ccflags-$(CONFIG_NFC_DEBUG) := -DDEBUG
