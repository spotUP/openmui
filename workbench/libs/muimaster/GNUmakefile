# GCC cross-build for AmigaOS 3, with generated register entry gates.
.DEFAULT_GOAL := all
.DELETE_ON_ERROR:
.SECONDARY:
CROSS ?= m68k-amigaos-
CC := $(CROSS)gcc
STRIP := $(CROSS)strip
HOSTCC ?= cc
PYTHON ?= python3
LHA ?= lha
RELEASE_DIR ?= $(BUILD)/release
SFDC ?= sfdc
FD2SFD ?= fd2sfd
BUILD ?= ../../../build/muimaster
CPUFLAGS ?= -m68000 -msoft-float
TRACE ?= 0
MUI5_TEST ?= 1
ifneq ($(MUI5_TEST),0)
ifneq ($(MUI5_TEST),1)
$(error MUI5_TEST must be 0 or 1)
endif
endif
ifneq ($(TRACE),0)
ifneq ($(TRACE),1)
$(error TRACE must be 0 or 1)
endif
endif
CRTFLAGS = -noixemul
# Longword-aligned code entry points cost ~0.1% in size and keep 68020+
# instruction fetch and cache behaviour independent of link layout.
CFLAGS ?= -std=gnu17 -Os -g -Wall -Wno-pointer-sign \
	-falign-functions=4 -falign-loops=4 -falign-jumps=4
# Every native build is a release build: compile out assert().
include ../../../tools/version.mk
CPPFLAGS += $(OPENMUI_VERSION_FLAGS) -DNDEBUG -DMUIMASTER_YES_INLINE_STDARG= -DZUNE68_GCC_NATIVE \
  -DMUI_OBSOLETE -DMUIMASTER_LIBRARY_BUILD \
  -I$(BUILD)/include -I$(BUILD) -Igcc -Iinclude -I. -include include/clib/muimaster_protos.h -include lazylib.h \
  -include $(BUILD)/trace-config.h
# LTO=1: link-time optimization of the library (off: it is measured not to
# pay under the stack rule, docs/lean/README.md "LTO, done right, and why it
# stays off"). The objects are compiled to GIMPLE (-flto) and the final
# link optimizes them together with the plain objects (start, the library
# init, the gates, modules.c, the class table); `make check` runs on the
# result. The vamos checks (tests/check_*.py) trap and call library
# functions by name: the names they look up (tests/trapped-symbols.txt,
# kept by tests/symbols.py) are declared noinline and kept visible through
# the generated $(BUILD)/trapped.h (gcc/trapped.py), so the traps are
# reached and the symbols stay. (The symbol hunk of an LTO link also lists
# every symbol the link made local, all at the end of the code; the names
# on the list are right, and they are what the checks use.) Class files and
# modules are linked without LTO (small links of their own). Knobs for
# measuring: LTO_ONCE (the called-once inlining), LTO_PARAMS (--param ...,
# at compile time: recorded per object, the link ignores them), LTO_KEEP
# (what gcc/trapped.py keeps out of line beyond the list).
LTO ?= 0
ifneq ($(LTO),0)
ifneq ($(LTO),1)
$(error LTO must be 0 or 1)
endif
LTO_ONCE ?= -fno-inline-functions-called-once
LTO_CFLAGS = -flto $(LTO_ONCE) $(LTO_PARAMS) -include $(BUILD)/trapped.h
LTO_LDFLAGS = -flto=auto $(filter-out $(LTO_CFLAGS),$(LIB_CFLAGS)) \
  $(LTO_ONCE) $(LTO_PARAMS)
LTO_GENERATED = $(BUILD)/trapped.h
# The methods stay functions of their own (gcc/trapped.py --noinline):
# LTO would otherwise inline each method its dispatcher alone calls into
# the dispatcher, whose frame every method of the class then carries
# (Poplist's 16 -> 124 bytes).
LTO_KEEP ?= --noinline '\w+__(OM|MUIM)_\w+'
# modules.c defines the module stubs in asm; an LTO object shows them to
# no nm, and the class files' interface (gcc/classfiles.py) needs them:
# it stays a plain object.
$(BUILD)/modules.o: LTO_CFLAGS =
endif
# bebbo's GCC 6.5 (m68k-amigaos-gcc with -fbbb): its "i" pass turns
# (a2) into (a2)+ and leaves the later offsets from a2 as they were, so
# Numeric's OM_SET compared the old minimum with the value and relaid out
# the parent group on every set (a slider set took 24 ms instead of
# 3 ms). Every other pass of the default -fbbb=+ stays on. AmigaPorts'
# GCC 16.2 has -fbbb too, so it gets the same flag; there the "i" pass
# changes no instruction in this library (docs/lean/compiler.md).
BBB_CFLAGS := $(shell $(CC) -fbbb=abcefhlmnprsz0 -S -o /dev/null -x c /dev/null \
  2>/dev/null && echo -fbbb=abcefhlmnprsz0)
# -fipa-pta: whole-unit points-to analysis, fewer reloads (-376 bytes of
# library code). Not for Group (its Layout frame grew 128 -> 136 bytes with
# it, on every nesting level) nor pointer.c (a line() clone 24 -> 28):
# docs/lean/README.md, "Toward the core".
$(BUILD)/classes/group.o $(BUILD)/pointer.o: PTA_CFLAGS = -fno-ipa-pta
LIB_CFLAGS = $(CPUFLAGS) $(CRTFLAGS) $(CFLAGS) $(BBB_CFLAGS) $(LTO_CFLAGS) \
  -fno-common -fno-builtin -fno-strict-aliasing -fipa-pta $(PTA_CFLAGS)
# Class files and modules are compiled without LTO (small links of their own)
CF_CFLAGS = $(filter-out $(LTO_CFLAGS),$(LIB_CFLAGS))
# LTO objects only show their symbols to the nm with the LTO plugin
CF_NM = $(if $(LTO_CFLAGS),$(CROSS)gcc-nm,$(CROSS)nm)
SOURCES = \
  gcc/format.c gcc/runtime.c muimaster_init.c identity.c datatypescache.c font.c \
  frame.c pointer.c imspec.c imspec_vector.c imspec_gradient.c muigfx.c \
  modules.c penspec.c support.c support_amigaos.c \
  support_classes.c textengine.c  locale.c \
  mui_addclipping.c mui_addclipregion.c mui_allocaslrequest.c \
  staticlib/mui_newobject.c staticlib/mui_makeobject.c staticlib/mui_request.c staticlib/mui_allocaslrequesttags.c mui_aslrequest.c \
  staticlib/mui_aslrequesttags.c mui_beginrefresh.c \
  mui_createcustomclass.c mui_deletecustomclass.c mui_disposeobject.c \
  mui_endrefresh.c mui_error.c mui_freeaslrequest.c mui_freeclass.c \
  mui_getclass.c mui_layout.c mui_layoutobj.c mui_show.c mui_hide.c \
  mui_offset.c mui_makeobject.c mui_newobject.c \
  mui_obtainpen.c mui_redraw.c mui_rejectidcmp.c \
  mui_releasepen.c mui_removeclipping.c mui_removeclipregion.c \
  requesters.c rtg.c mui_request.c mui_requestidcmp.c mui_seterror.c classes/aboutmui.c \
  classes/application.c classes/area.c classes/balance.c classes/bitmap.c \
  classes/bodychunk.c classes/boopsi.c classes/chunkyimage.c \
  classes/configdata.c classes/coloradjust.c classes/colorfield.c \
  classes/crawling.c classes/cycle.c classes/dataspace.c classes/datamap.c \
  classes/dirlist.c classes/dtpic.c classes/family.c classes/floattext.c \
  classes/frameadjust.c classes/framedisplay.c classes/gauge.c \
  classes/selectorpanel.c classes/filepanel.c classes/fontpanel.c \
  classes/group.c classes/selectgroup.c classes/image.c classes/imageadjust.c \
  classes/imagedisplay.c classes/keyadjust.c classes/knob.c classes/levelmeter.c \
  classes/list.c classes/listview.c classes/mccprefs.c classes/menuitem.c \
  classes/notify.c classes/numeric.c classes/numericbutton.c \
  classes/palette.c classes/penadjust.c classes/pendisplay.c \
  classes/poppen.c classes/popasl.c classes/popframe.c classes/popimage.c \
  classes/poplist.c classes/popobject.c classes/popscreen.c \
  classes/popstring.c classes/prop.c classes/radio.c classes/rectangle.c \
  classes/register.c classes/process.c classes/semaphore.c classes/scale.c \
  classes/scrollbar.c classes/scrollbutton.c classes/scrollgroup.c \
  classes/settings.c classes/settingsgroup.c classes/slider.c \
  classes/string.c classes/text.c classes/textdata.c classes/title.c classes/virtgroup.c \
  classes/volumelist.c classes/window.c \
  classes/zmenu.c classes/zpicture.c classes/zdragdrop.c classes/zrequest.c \
  classes/zgradient.c classes/zwintitle.c classes/zframes.c \
  classes/zlist.c classes/zmui45.c classes/zprefs.c classes/zapp.c \
  classes/zstring.c classes/zpropknob.c classes/zmui4draw.c classes/zpng.c \
  classes/zdarkpens.c classes/zcycle.c classes/zbubble.c
# The functions the checks trap, kept out of line in an LTO build (above).
# `make trapped-list` regenerates the list from a run of the checks on an
# LTO=0 build (tests/symbols.py records every name they look up).
TRAPPED_LIST = ../../../tests/trapped-symbols.txt
$(BUILD)/trapped.h: gcc/trapped.py $(TRAPPED_LIST) $(SOURCES) GNUmakefile
	@mkdir -p $(@D)
	$(PYTHON) gcc/trapped.py $@ $(TRAPPED_LIST) $(LTO_KEEP) $(filter %.c,$^)
.PHONY: trapped-list
trapped-list:
	rm -f $(BUILD)/symbols.log
	$(MAKE) -f GNUmakefile check BUILD=$(BUILD) LTO=0 ZUNE68_SYMBOLS_LOG=$(BUILD)/symbols.log
	sort -u $(BUILD)/symbols.log > $(TRAPPED_LIST)
export ZUNE68_SYMBOLS_LOG
# Classes built as files of their own, $(BUILD)/OpenMUI/<Name>.mui, installed
# in LIBS:OpenMUI/ and loaded the first time a program makes one of their
# objects, as MUI 3.8 does with MUI:Libs/mui (classfile.h). CLASSFILES=
# (empty) builds every class into the library again. The z* entries are
# modules (modules.h): rarely used parts of the library that are not
# classes, each behind a private class.
CLASSFILES ?= balance boopsi coloradjust colorfield dirlist floattext \
  frameadjust framedisplay gauge imageadjust imagedisplay knob levelmeter \
  numericbutton palette penadjust pendisplay popasl popframe popimage poppen \
  popscreen scale scrollgroup volumelist \
  fontpanel filepanel selectorpanel keyadjust title datamap textdata \
  selectgroup process dtpic register bitmap bodychunk chunkyimage \
  settingsgroup settings crawling radio aboutmui \
  zmenu zpicture zdragdrop zrequest zgradient zwintitle zframes \
  zlist zmui45 zprefs zapp zstring zpropknob zmui4draw zpng zdarkpens zcycle zbubble
CF_SOURCES = $(addprefix classes/,$(CLASSFILES:=.c))
CF_OBJECTS = $(addprefix $(BUILD)/cf/,$(CLASSFILES:=.o))
CF_FILES = $(foreach c,$(CLASSFILES),$(BUILD)/OpenMUI/$(shell echo $(c) | awk '{print toupper(substr($$0,1,1)) substr($$0,2)}').mui)
CF_OFF = $(foreach c,$(CLASSFILES),-DZUNE_BUILTIN_$(shell echo $(c) | tr a-z A-Z)=0)
SOURCES := $(filter-out $(CF_SOURCES),$(SOURCES))
CPPFLAGS += $(CF_OFF)
OBJECTS = $(addprefix $(BUILD)/,$(SOURCES:.c=.o))
LDLIBS = -Wl,--start-group -lgcc -lnix20 -lnix -lm -lamiga -ldebug \
  -Wl,--end-group
GENERATED = $(BUILD)/muimaster_strings.h $(BUILD)/trace-config.h $(BUILD)/build-date.h \
  $(BUILD)/include/libraries/mui.h \
  $(BUILD)/include/inline/muimaster.h $(BUILD)/include/inline/muiscreen.h $(BUILD)/gates.h \
  $(BUILD)/classfiles.h $(LTO_GENERATED)

.PHONY: all clean check check-core check-sdk release
include ../../../tools/flags.mk
# Programs compiled and linked in one step write their header dependencies here.
PROGRAM_DEPS = -MMD -MP -MF $@.d -MT $@
all: core $(BUILD)/compatcheck
core: $(BUILD)/muimaster.library $(BUILD)/opentest \
  $(CF_FILES)

release: all
	$(PYTHON) ../../../tools/release.py --build-dir "$(BUILD)" \
	  --output-dir "$(RELEASE_DIR)" --lha "$(LHA)" --strip "$(STRIP)"

# Keep the original 3.8 invocation while allowing a separate 3.9 SDK.
MUI_SDK_VERSION ?= 3.8
MUI_SDK ?= $(MUI38_SDK)
MUI_SDK_LABEL = mui$(subst .,,$(MUI_SDK_VERSION))
check-sdk: $(BUILD)/compatcheck
	@test -n "$(MUI_SDK)" || { echo 'Set MUI_SDK to the original SDK directory'; exit 1; }
	$(PYTHON) ../../../tools/check_sdk.py --sdk "$(MUI_SDK)" --release "$(MUI_SDK_VERSION)" \
	  --output "$(BUILD)/sdk-check" --cc "$(CC)" --sfdc "$(SFDC)" --fd2sfd "$(FD2SFD)" \
	  --build-include "$(BUILD)/include"
	$(PYTHON) ../../../tests/check_opentest_stack.py $(BUILD)/compatcheck $(BUILD)/sdk-check/compatcheck-$(MUI_SDK_LABEL)

$(BUILD)/compatcheck: ../../../tests/native/compatcheck.c \
  ../../../tests/native/numeric_cases.h $(GENERATED)
	$(CC) $(CPUFLAGS) $(CRTFLAGS) $(CFLAGS) -DMUIMASTER_YES_INLINE_STDARG= \
	  $(PROGRAM_DEPS) -I$(BUILD)/include -Iinclude -Wl,-u,___stkinit -o $@ $< -lmui

check: all check-core

$(BUILD)/mui5-layout-probe: ../../../tests/native/mui5_layout_probe.c $(GENERATED)
	$(CC) $(CPUFLAGS) $(CRTFLAGS) $(CFLAGS) -DMUIMASTER_YES_INLINE_STDARG= \
	  $(PROGRAM_DEPS) -I$(BUILD)/include -Iinclude -Wl,-u,___stkinit -o $@ $< -lmui

$(BUILD)/mui5-pointer-probe: ../../../tests/native/mui5_pointer_probe.c $(GENERATED)
	$(CC) $(CPUFLAGS) $(CRTFLAGS) $(CFLAGS) -DMUIMASTER_YES_INLINE_STDARG= \
	  $(PROGRAM_DEPS) -I$(BUILD)/include -Iinclude -Wl,-u,___stkinit -o $@ $< -lmui

MUI5_PROBES = classes data selection menu menu_input string string_input image ibrowse title text list \
  panel requesters process keyadjust text_escape rtg memory marking list_format calltips \
  textinput
MUI5_PROBE_BINS = $(addprefix $(BUILD)/mui5-,$(addsuffix -probe,$(MUI5_PROBES)))

$(MUI5_PROBE_BINS): $(BUILD)/mui5-%-probe: ../../../tests/native/mui5_%_probe.c $(GENERATED)
	$(CC) $(CPUFLAGS) $(CRTFLAGS) $(CFLAGS) -Wno-int-conversion \
	  $(PROGRAM_DEPS) -I$(BUILD)/include -Iinclude -Wl,-u,___stkinit -o $@ $< -lmui

$(BUILD)/mui5-ibrowse-probe: ../../../tests/native/mui5_fixture.h

$(BUILD)/mui5-version_gate-probe: ../../../tests/native/mui5_version_gate.c ../../../tests/native/mui5_fixture.h $(GENERATED)
	$(CC) $(CPUFLAGS) $(CRTFLAGS) $(CFLAGS) \
	  $(PROGRAM_DEPS) -I$(BUILD)/include -Iinclude -Wl,-u,___stkinit -o $@ $< -lmui

$(BUILD)/list-repaint-probe: ../../../tests/native/list_repaint_probe.c $(GENERATED)
	$(CC) $(CPUFLAGS) $(CRTFLAGS) $(CFLAGS) $(PROGRAM_DEPS) -I$(BUILD)/include -Iinclude \
	  -Wl,-u,___stkinit -o $@ $< -lmui

$(BUILD)/config-init-probe: ../../../tests/native/config_init_probe.c $(GENERATED) prefs.h
	$(CC) $(CPUFLAGS) $(CRTFLAGS) $(CFLAGS) $(PROGRAM_DEPS) -I$(BUILD)/include -Iinclude -I. \
	  -Wl,-u,___stkinit -o $@ $< -lmui

# The checks look into the library for each class's code. With classes in
# files of their own (CLASSFILES) they run on a second build in
# $(BUILD)/check-builtin with every class inside the library: the class
# files hold the same code. The class files themselves are tested on an
# Amiga (tests/lean/scripts/fullcheck.sh).
ifneq ($(strip $(CLASSFILES)),)
check-core:
	$(MAKE) check-core CLASSFILES= BUILD=$(BUILD)/check-builtin
else
check-core: $(BUILD)/list-repaint-probe $(BUILD)/config-init-probe $(MUI5_PROBE_BINS) $(BUILD)/mui5-version_gate-probe core $(BUILD)/compatcheck $(BUILD)/mui5-layout-probe $(BUILD)/mui5-pointer-probe
	$(PYTHON) ../../../tests/check_native_init.py $(BUILD)/muimaster.library
	$(PYTHON) ../../../tests/check_png_remap.py
	$(PYTHON) ../../../tests/check_gcc_library.py \
	  $(BUILD)/muimaster.library
	$(PYTHON) ../../../tests/check_class_lifetime.py \
	  $(BUILD)/muimaster.library
	$(PYTHON) ../../../tests/check_window_disposal.py \
	  $(BUILD)/muimaster.library
	$(PYTHON) ../../../tests/check_window_pens.py \
	  $(BUILD)/muimaster.library
	$(PYTHON) ../../../tests/check_window_lifecycle.py \
	  $(BUILD)/muimaster.library
	$(PYTHON) ../../../tests/check_window_handlers.py \
	  $(BUILD)/muimaster.library
	$(PYTHON) ../../../tests/check_coloradjust.py \
	  $(BUILD)/muimaster.library
	$(PYTHON) ../../../tests/check_colorfield.py \
	  $(BUILD)/muimaster.library
	$(PYTHON) ../../../tests/check_penspec.py \
	  $(BUILD)/muimaster.library
	$(PYTHON) ../../../tests/check_disabled_paint.py \
	  $(BUILD)/muimaster.library
	$(PYTHON) ../../../tests/check_floattext.py \
	  $(BUILD)/muimaster.library
	$(PYTHON) ../../../tests/check_ztext_compact.py \
	  $(BUILD)/muimaster.library
	ZUNE68_TEST_MUI5=$(MUI5_TEST) $(PYTHON) ../../../tests/check_notifications.py \
	  $(BUILD)/muimaster.library
	$(PYTHON) ../../../tests/check_config_items.py \
	  $(BUILD)/muimaster.library
	$(PYTHON) ../../../tests/check_mui38_import.py
	$(PYTHON) ../../../tests/check_icon_shade.py
	$(PYTHON) ../../../tests/check_custom_backfill.py \
	  $(BUILD)/muimaster.library
	$(PYTHON) ../../../tests/check_application_services.py \
	  $(BUILD)/muimaster.library
	$(PYTHON) ../../../tests/check_application_disposal.py \
	  $(BUILD)/muimaster.library
	$(PYTHON) ../../../tests/check_application_reopen.py \
	  $(BUILD)/muimaster.library
	$(PYTHON) ../../../tests/check_inputhandler.py \
	  $(BUILD)/muimaster.library
	$(PYTHON) ../../../tests/check_group_parent.py \
	  $(BUILD)/muimaster.library
	$(PYTHON) ../../../tests/check_dynamic_layout.py \
	  $(BUILD)/muimaster.library
	$(PYTHON) ../../../tests/check_pointer.py \
	  $(BUILD)/muimaster.library
	$(PYTHON) ../../../tests/check_layout_vectors.py \
	  $(BUILD)/muimaster.library
	$(PYTHON) ../../../tests/check_virtual_notify.py \
	  $(BUILD)/muimaster.library
	$(PYTHON) ../../../tests/check_area_live.py \
	  $(BUILD)/muimaster.library
	$(PYTHON) ../../../tests/check_virtual_scroll.py \
	  $(BUILD)/muimaster.library
	$(PYTHON) ../../../tests/check_resources.py \
	  $(BUILD)/muimaster.library
	$(PYTHON) ../../../tests/check_clipping.py \
	  $(BUILD)/muimaster.library
	$(PYTHON) ../../../tests/check_textengine.py \
	  $(BUILD)/muimaster.library
	$(PYTHON) ../../../tests/check_textdata.py \
	  $(BUILD)/muimaster.library
	$(PYTHON) ../../../tests/check_numeric.py \
	  $(BUILD)/muimaster.library
	$(PYTHON) ../../../tests/check_string_selection.py \
	  $(BUILD)/muimaster.library
	$(PYTHON) ../../../tests/check_list_sort.py \
	  $(BUILD)/muimaster.library
	$(PYTHON) ../../../tests/check_trace.py \
	  $(BUILD)/muimaster.library
	$(PYTHON) ../../../tests/check_release.py
	$(PYTHON) ../../../tests/check_version.py
	$(PYTHON) ../../../tests/check_opentest_stack.py $(BUILD)/opentest $(BUILD)/compatcheck
endif

# Changing TRACE in an existing build must also recompile the callers.
$(BUILD)/trace-config.h: FORCE
	@mkdir -p $(@D)
	@printf '#define ZUNE68_TRACE %s\n#define ZUNE68_MUI5_TEST %s\n' '$(TRACE)' '$(MUI5_TEST)' | cmp -s - $@ || \
	  printf '#define ZUNE68_TRACE %s\n#define ZUNE68_MUI5_TEST %s\n' '$(TRACE)' '$(MUI5_TEST)' > $@

# The date in the $VER strings: the day of the build, or ZUNE68_DATE=DD.MM.YYYY.
# Written only when it changes, so a build on the same day recompiles nothing.
$(BUILD)/build-date.h: FORCE
	@mkdir -p $(@D)
	@printf '#define ZUNE68_LIBRARY_DATE "%s"\n' '$(ZUNE68_DATE)' | cmp -s - $@ || \
	  printf '#define ZUNE68_LIBRARY_DATE "%s"\n' '$(ZUNE68_DATE)' > $@

$(BUILD)/cflags: FORCE
	@$(call record_flags,$(CC) $(CPPFLAGS) $(LIB_CFLAGS) $(LDFLAGS) $(LTO_LDFLAGS))

$(BUILD)/buildincludes: buildincludes.c GNUmakefile
	@mkdir -p $(@D)
	$(HOSTCC) -O2 -Wall -Wno-pointer-sign -o $@ $<

$(BUILD)/include/libraries/mui.h: $(BUILD)/buildincludes $(wildcard *.h classes/*.h)
	@mkdir -p $(@D)
	$(BUILD)/buildincludes > $@.tmp
	mv $@.tmp $@

# Old SFD typedef hints are names, not complete C typedef declarations.
$(BUILD)/muimaster.sfd: muimaster_lib.sfd
	@mkdir -p $(@D)
	sed '/^==typedef /d' $< > $@

# The tag-list varargs (MUI_NewObject, MUI_MakeObject, MUI_Request and
# the ASL tag calls) are libmui.a stubs unless a program defines
# MUIMASTER_YES_INLINE_STDARG, as on AROS. sfdc's macro form cannot be
# closed by the End macro of the usual "XxxObject, ..., End" style, and
# GCC 14 and later reject pointer tag values in its ULONG tag array.
$(BUILD)/include/inline/muimaster.h: $(BUILD)/muimaster.sfd
	@mkdir -p $(@D)
	$(SFDC) --quiet --target=m68k-amigaos --mode=macros --output=$@.tmp $<
	sed -e 's|^#ifndef NO_INLINE_STDARG$$|#if defined(MUIMASTER_YES_INLINE_STDARG) \&\& !defined(NO_INLINE_STDARG)|' \
	    -e 's|^#ifndef NO_INLINE_VARARGS$$|#if defined(MUIMASTER_YES_INLINE_STDARG) \&\& !defined(NO_INLINE_VARARGS)|' \
	    -e '/^#define _INLINE_MUIMASTER_H$$/r inline_stdarg.txt' $@.tmp > $@.tmp2
	@! grep -q '^#ifndef NO_INLINE_\(STDARG\|VARARGS\)$$' $@.tmp2 || \
	  { echo 'sfdc output changed: varargs guards not rewritten' >&2; exit 1; }
	rm -f $@.tmp
	mv $@.tmp2 $@

$(BUILD)/muiscreen.sfd: include/fd/muiscreen_lib.fd include/clib/muiscreen_protos.h
	@mkdir -p $(@D)
	$(FD2SFD) --quiet $^ $@

$(BUILD)/include/inline/muiscreen.h: $(BUILD)/muiscreen.sfd
	@mkdir -p $(@D)
	$(SFDC) --quiet --target=m68k-amigaos --mode=macros --output=$@ $<

$(BUILD)/gates.c: $(BUILD)/muimaster.sfd
	$(SFDC) --quiet --target=m68k-amigaos --mode=gatestubs --gateprefix=Gate_ --output=$@ $<

$(BUILD)/gates.h: $(BUILD)/muimaster.sfd
	$(SFDC) --quiet --target=m68k-amigaos --mode=gateproto --gateprefix=Gate_ --output=$@ $<

# The gates stay a plain object: they are linked after the LTO step
$(BUILD)/gates.o: $(BUILD)/gates.c $(GENERATED)
	$(CC) $(CPPFLAGS) $(filter-out $(LTO_CFLAGS),$(LIB_CFLAGS)) -MMD -MP -c $< -o $@

$(BUILD)/%.o: %.c $(GENERATED)
	@mkdir -p $(@D)
	$(CC) $(CPPFLAGS) $(LIB_CFLAGS) -MMD -MP -c $< -o $@

$(BUILD)/start.o: gcc/start.S
	@mkdir -p $(@D)
	$(CC) $(CPUFLAGS) -c $< -o $@

$(BUILD)/muimaster_lib.o: muimaster_lib.c $(GENERATED)
	$(CC) $(CPPFLAGS) $(filter-out $(LTO_CFLAGS),$(LIB_CFLAGS)) -I$(BUILD) -MMD -MP -c $< -o $@

# Keep start.o first regardless of the compiler's function ordering.
LINK_OBJECTS = $(BUILD)/gates.o $(OBJECTS) $(BUILD)/cf/classtable.o
$(BUILD)/%.library: $(BUILD)/start.o $(BUILD)/%_lib.o $(LINK_OBJECTS)
	$(CC) $(CPUFLAGS) $(CRTFLAGS) -nostdlib $(LDFLAGS) $(LTO_LDFLAGS) \
	  -Wl,-Map,$@.map -o $@ $^ $(LDLIBS)

# Class files (classfile.h): which class is in which file, the class code
# compiled for a file of its own, the function table both sides share, and
# the files themselves.
$(BUILD)/classfiles.h: $(CF_SOURCES) gcc/classfiles.py GNUmakefile
	@mkdir -p $(@D)
	$(PYTHON) gcc/classfiles.py header $@ $(CF_SOURCES)

$(BUILD)/cf/%.o: classes/%.c $(GENERATED)
	@mkdir -p $(@D)
	$(CC) $(filter-out $(CF_OFF),$(CPPFLAGS)) -DZUNE_CLASSFILE $(CF_CFLAGS) \
	  -MMD -MP -c $< -o $@

$(BUILD)/cf/classfile-%.o: classfile.c classfile.h native_version.h $(GENERATED)
	@mkdir -p $(@D)
	$(CC) -I. -I$(BUILD) $(OPENMUI_VERSION_FLAGS) -include $(BUILD)/trace-config.h $(CF_CFLAGS) \
	  $$(cat $(BUILD)/cf/$*.flags) -c $< -o $@

$(BUILD)/cf/cfbases.o: cfbases.c classfile.h
	@mkdir -p $(@D)
	$(CC) -I. $(CF_CFLAGS) -c $< -o $@

$(BUILD)/cf/classtable.c: $(OBJECTS) $(CF_OBJECTS) \
  $(BUILD)/cf/cfbases.o gcc/classfiles.py
	@mkdir -p $(@D)
	$(PYTHON) gcc/classfiles.py iface $(CF_NM) $(BUILD)/cf $(OBJECTS) -- \
	  $(CF_OBJECTS) $(BUILD)/cf/cfbases.o

$(BUILD)/cf/classtable.o: $(BUILD)/cf/classtable.c classfile.h
	$(CC) -I. $(CF_CFLAGS) -c $< -o $@

# The jumps as a link library: each class file takes only those it calls.
$(BUILD)/cf/libclassstubs.a: $(BUILD)/cf/classtable.c
	rm -f $@ $(BUILD)/cf/stubs/*.o
	for f in $(BUILD)/cf/stubs/*.s; do \
	  $(CC) $(CPUFLAGS) -c $$f -o $${f%.s}.o || exit 1; done
	$(CROSS)ar rcs $@ $(BUILD)/cf/stubs/*.o

define classfile_rule
$(BUILD)/OpenMUI/$(shell echo $(1) | awk '{print toupper(substr($$0,1,1)) substr($$0,2)}').mui: $(BUILD)/start.o \
  $(BUILD)/cf/classfile-$(1).o $(BUILD)/cf/$(1).o $(BUILD)/cf/cfbases.o \
  $(BUILD)/cf/libclassstubs.a
	@mkdir -p $$(@D)
	$$(CC) $$(CPUFLAGS) $$(CRTFLAGS) -nostdlib $$(LDFLAGS) -o $$@ \
	  $$(filter %.o,$$^) $(BUILD)/cf/libclassstubs.a $$(LDLIBS)
endef
$(foreach c,$(CLASSFILES),$(eval $(call classfile_rule,$(c))))

$(BUILD)/opentest: opentest.c $(GENERATED)
	$(CC) $(CPUFLAGS) $(CRTFLAGS) $(CFLAGS) -DMUIMASTER_YES_INLINE_STDARG= $(PROGRAM_DEPS) \
	  -I$(BUILD)/include -Iinclude -Wl,-u,___stkinit -o $@ $<

PROGRAMS = $(BUILD)/opentest $(BUILD)/compatcheck $(BUILD)/mui5-layout-probe \
  $(BUILD)/mui5-pointer-probe $(MUI5_PROBE_BINS) $(BUILD)/mui5-version_gate-probe \
  $(BUILD)/list-repaint-probe $(BUILD)/config-init-probe
$(OBJECTS) $(BUILD)/start.o $(BUILD)/gates.o $(BUILD)/muimaster_lib.o \
  $(PROGRAMS): GNUmakefile $(BUILD)/cflags

clean:
	rm -rf $(BUILD)

-include $(OBJECTS:.o=.d) $(CF_OBJECTS:.o=.d) $(BUILD)/gates.d \
  $(BUILD)/muimaster_lib.d $(PROGRAMS:=.d)

include ../../../tools/components.mk

$(BUILD)/muimaster_strings.h: catalogs/muimaster.cd
	@mkdir -p $(@D)
	$(FLEXCAT) $< $@=../../../tools/flexcat/CatComp_h.sd
