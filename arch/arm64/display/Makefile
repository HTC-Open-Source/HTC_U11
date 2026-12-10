ifeq ($(CONFIG_MACH_UNE),y)

obj-y += lm36274.o

else

ifeq ($(CONFIG_MACH_HAY),y)
obj-y += htc_hay-panel.o
obj-y += lp8556.o
obj-y += nt50358a.o
else
obj-y += htc_8952-76-panel.o
endif

endif
