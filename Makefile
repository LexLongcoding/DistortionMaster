ifeq ($(MACOS_UNIVERSAL),true)
UNIVERSAL = -arch x86_64 -arch arm64 -mmacosx-version-min=10.15
export CFLAGS += $(UNIVERSAL)
export CXXFLAGS += $(UNIVERSAL)
export LDFLAGS += $(UNIVERSAL)
export NOOPT = true
endif

all: dgl
	$(MAKE) -C plugin vst3

dgl:
	$(MAKE) -C dpf/dgl opengl
clean:
	rm -rf bin build dpf/build
.PHONY: all dgl clean
