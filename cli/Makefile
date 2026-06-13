# lf-upload — headless Littlefoot uploader for ROLI BLOCKS (macOS)
#
#   make            clone + build the BLOCKS SDK static lib, then build lf-upload
#   make sdk        just build the SDK static library
#   make clean      remove lf-upload build artifacts
#   make distclean  also remove the cloned SDK
#
# Requires the Xcode command-line tools (clang++, xcodebuild) and git.

SDK_REPO   := https://github.com/WeAreROLI/BLOCKS-SDK.git
EXTERN     := extern/BLOCKS-SDK
SDK_PATH   := $(EXTERN)/SDK

CONFIG     ?= Release
CXX        := clang++ -std=c++17
CXXFLAGS   += -O2 -DNDEBUG -Wno-deprecated-declarations
INCLUDES   := -I$(SDK_PATH)

# macOS frameworks the BLOCKS SDK (JUCE) links against.
LIBS := -framework Accelerate -framework AudioToolbox -framework Carbon \
        -framework Cocoa -framework CoreAudio -framework CoreMIDI \
        -framework IOKit -framework OpenGL -framework QuartzCore

BLOCKS_LIB := $(SDK_PATH)/Build/MacOS/$(CONFIG)/libBLOCKS-SDK.a
OBJDIR     := build/$(CONFIG)
OBJS       := $(OBJDIR)/lf-upload.o $(OBJDIR)/main.o

.PHONY: all sdk clean distclean

all: lf-upload

# Clone the SDK and its submodules (roli_blocks_basics). The 2017-era Mac
# Xcode project references the blocks module under its old name
# (juce_blocks_basics); the submodule now checks out as roli_blocks_basics, so
# add a compatibility symlink.
$(EXTERN):
	git clone --recurse-submodules $(SDK_REPO) $(EXTERN)
	ln -sfn roli_blocks_basics $(SDK_PATH)/juce_blocks_basics

# Build the BLOCKS SDK static library via its Xcode project. The project's own
# "Run Script" phase copies the result to $(SDK_PATH)/Build/MacOS/$(CONFIG)/,
# which is where BLOCKS_LIB points — so do NOT override CONFIGURATION_BUILD_DIR
# (that makes the copy source == destination and the script fails).
sdk: $(BLOCKS_LIB)
$(BLOCKS_LIB): | $(EXTERN)
	xcodebuild -project $(SDK_PATH)/Build/MacOS/BLOCKS-SDK.xcodeproj \
	    -configuration $(CONFIG)

lf-upload: $(OBJS) $(BLOCKS_LIB)
	$(CXX) $(OBJS) $(BLOCKS_LIB) -o $@ $(LIBS)

$(OBJDIR)/lf-upload.o: lf-upload.cpp lf-upload.h | $(EXTERN)
	@mkdir -p $(OBJDIR)
	$(CXX) $(CXXFLAGS) $(INCLUDES) -c $< -o $@

$(OBJDIR)/main.o: main.mm lf-upload.h | $(EXTERN)
	@mkdir -p $(OBJDIR)
	$(CXX) $(CXXFLAGS) $(INCLUDES) -c $< -o $@

clean:
	rm -rf build lf-upload

distclean: clean
	rm -rf $(EXTERN)
