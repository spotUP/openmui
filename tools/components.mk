# Included from the native muimaster GNUmakefile, sharing its build root.
ROOT := $(abspath ../../..)
COMPONENT_BUILD := $(abspath $(BUILD))
FLEXCAT ?= flexcat
PLUGIN_DIRS := $(shell $(PYTHON) $(ROOT)/tools/components.py list)
PLUGIN_TARGETS := $(addprefix plugin-,$(PLUGIN_DIRS))
EXAMPLE_NAMES := HelloZune HGroup VGroup VHGroup VHGroup2 HVGroup Notify TheBarDemo
EXAMPLES := $(addprefix $(BUILD)/Examples/,$(EXAMPLE_NAMES))

.PHONY: core prefs plugins catalogs sdk examples tools $(PLUGIN_TARGETS)
all: prefs plugins catalogs sdk examples tools
prefs: $(GENERATED)
	$(MAKE) -C ../../prefs/Zune -f GNUmakefile BUILD=$(COMPONENT_BUILD)
plugins: $(PLUGIN_TARGETS) imageclasses
.PHONY: imageclasses
imageclasses: $(GENERATED)
	$(MAKE) -C $(ROOT)/tools/imageclass BUILD=$(COMPONENT_BUILD) \
	  CFLAGS='$(CFLAGS)' FLEXCAT='$(FLEXCAT)' PYTHON='$(PYTHON)'

$(PLUGIN_TARGETS):
	$(MAKE) -C $(ROOT)/workbench/classes/zune/$(patsubst thebar/mcc-virtual,thebar/mcc,$(patsubst plugin-%,%,$@)) \
	  -f $(ROOT)/tools/plugin.mk BUILD=$(COMPONENT_BUILD) \
	  OBJDIR=$(COMPONENT_BUILD)/plugins/$(patsubst plugin-%,%,$@) \
	  PLUGIN_MAKEFILE=$(ROOT)/tools/plugin.mk FC=$(FLEXCAT) \
	  PLUGIN_CFLAGS='$(CFLAGS)' LDFLAGS_EXTRA='$(LDFLAGS)' \
	  $(if $(filter plugin-thebar/mcc-virtual,$@),PLUGIN_DEFINES=-DVIRTUAL PLUGIN_NAME=TheBarVirt.mcc) \
	  $(if $(filter plugin-thebar/%,$@),PLUGIN_ADAPTER=$(ROOT)/tools/thebar/runtime.h)
catalogs:
	$(PYTHON) $(ROOT)/tools/components.py catalogs --build $(COMPONENT_BUILD) --flexcat $(FLEXCAT)
sdk: $(GENERATED)
	$(PYTHON) $(ROOT)/tools/components.py sdk --build $(COMPONENT_BUILD)
check: check-components
.PHONY: check-components
check-components: prefs plugins catalogs sdk examples
	$(PYTHON) $(ROOT)/tests/check_components.py $(COMPONENT_BUILD)
	$(PYTHON) $(ROOT)/tests/check_installer.py $(COMPONENT_BUILD)
	$(PYTHON) $(ROOT)/tests/check_prefs_cancel.py $(COMPONENT_BUILD)/Prefs/OpenMUI
	$(PYTHON) $(ROOT)/tests/check_theme_update.py $(COMPONENT_BUILD)/Prefs/OpenMUI
	$(PYTHON) $(ROOT)/tests/check_mui4_specs.py
	$(PYTHON) $(ROOT)/tests/check_theme_panels.py
	$(PYTHON) $(ROOT)/tests/check_thebar.py $(COMPONENT_BUILD)
	$(PYTHON) $(ROOT)/tests/check_bzip2.py
	$(PYTHON) $(ROOT)/tests/check_pixmap.py $(COMPONENT_BUILD)/Libs/MUI/Pixmap.mui
	$(PYTHON) $(ROOT)/tests/check_pixmap_render.py $(COMPONENT_BUILD)/Libs/MUI/Pixmap.mui
# The installer's switch and uninstall tool (dist/Install, SYS:OpenMUI);
# muiscreen.library and PSI, its public screen inspector (SYS:Prefs/PSI)
tools: $(BUILD)/Tools/OpenMUISwitch $(BUILD)/Prefs/PSI muiscreen
.PHONY: muiscreen
muiscreen: sdk
	$(MAKE) -C $(ROOT)/workbench/libs/muiscreen BUILD=$(COMPONENT_BUILD)
$(BUILD)/Prefs/PSI: $(ROOT)/workbench/prefs/PSI/psi.c $(GENERATED)
	@mkdir -p $(@D)
	$(CC) $(CPUFLAGS) $(CRTFLAGS) $(CFLAGS) -Wno-pointer-sign -Wno-format-truncation $(PROGRAM_DEPS) \
	  -I$(BUILD)/include -Iinclude -o $@ $< -lmui
	cp $(ROOT)/dist/OpenMUI-Prefs.info $(BUILD)/Prefs/PSI.info
-include $(BUILD)/Prefs/PSI.d
$(BUILD)/Tools/openmuiswitch_strings.h: $(ROOT)/workbench/tools/openmuiswitch/catalogs/openmuiswitch.cd
	@mkdir -p $(@D)
	$(FLEXCAT) $< $@=$(ROOT)/tools/flexcat/CatComp_h.sd
$(BUILD)/Tools/OpenMUISwitch: $(ROOT)/workbench/tools/openmuiswitch/OpenMUISwitch.c \
  $(BUILD)/Tools/openmuiswitch_strings.h
	@mkdir -p $(@D)
	$(CC) $(CPUFLAGS) $(CRTFLAGS) $(CFLAGS) -Wno-pointer-sign $(OPENMUI_VERSION_FLAGS) $(PROGRAM_DEPS) \
	  -I$(BUILD)/Tools -I$(ROOT)/workbench/tools/openmuiswitch -o $@ $<
$(BUILD)/Tools/OpenMUISwitch: $(BUILD)/cflags
-include $(BUILD)/Tools/OpenMUISwitch.d
examples: $(EXAMPLES)
$(BUILD)/Examples/%: tutorial/examples/%.c tutorial/examples/muizunesupport.h $(GENERATED)
	@mkdir -p $(@D)
	$(CC) $(CPUFLAGS) $(CRTFLAGS) $(CFLAGS) -DNO_INLINE_STDARG $(PROGRAM_DEPS) \
	  -I$(BUILD)/include -Iinclude -Wl,-u,___stkinit -o $@ $< -lmui

$(BUILD)/Examples/TheBarDemo: $(ROOT)/tests/native/thebar_demo.c $(GENERATED) \
  $(ROOT)/workbench/classes/zune/thebar/include/mui/TheBar_mcc.h \
  $(ROOT)/workbench/classes/zune/thebar/include/mui/Toolbar_mcc.h
	@mkdir -p $(@D)
	$(CC) $(CPUFLAGS) $(CRTFLAGS) $(CFLAGS) -DNO_INLINE_STDARG $(PROGRAM_DEPS) \
	  -I$(BUILD)/include -Iinclude -I$(ROOT)/workbench/classes/zune/thebar/include \
	  -Wl,-u,___stkinit -o $@ $< -lmui
$(EXAMPLES): $(BUILD)/cflags
-include $(EXAMPLES:=.d)
