#
# Makefile for the packet AF.
#

ifeq ($(HTC_UT_BUILD),true)
ccflags-$(CONFIG_HTC_DEBUG_RIL_PCN0016_NET_PACKAGE_DEBUG) += -DENABLE_RIL_PCN0016=1
else
ccflags-$(CONFIG_HTC_DEBUG_RIL_PCN0016_NET_PACKAGE_DEBUG) += -DENABLE_RIL_PCN0016=0
endif

obj-$(CONFIG_PACKET) += af_packet.o
obj-$(CONFIG_PACKET_DIAG) += af_packet_diag.o
af_packet_diag-y += diag.o
