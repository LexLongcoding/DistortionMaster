NAME = DistortionMaster
FILES_DSP = Plugin.cpp
FILES_UI  = UI.cpp
UI_TYPE = opengl
DPF_PATH = ../dpf
DPF_BUILD_DIR = ../build
DPF_TARGET_DIR = ../bin
include ../dpf/Makefile.plugins.mk
BUILD_CXX_FLAGS += -std=gnu++17 -O3 -fno-finite-math-only
TARGETS = vst3
all: $(TARGETS)
