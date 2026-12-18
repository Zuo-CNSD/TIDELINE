CXX := clang++
COMMON := -std=c++20 -O2 -fno-strict-aliasing -Wall -Wextra -Isrc -Wno-deprecated-declarations -Wno-missing-field-initializers -mmacosx-version-min=13.0 -MMD -MP
FRAMEWORKS := -framework OpenGL -framework Cocoa -framework QuartzCore -framework CoreText -framework CoreGraphics -framework ImageIO -framework AVFoundation -framework CoreVideo -framework CoreMedia -framework AudioToolbox -framework GameController -framework CoreHaptics
BASE := -framework CoreGraphics -framework CoreFoundation -framework ImageIO
CPP := $(wildcard src/*.cpp)
MM := $(filter-out src/Mac.mm,$(wildcard src/*.mm))
OBJS := $(patsubst src/%.cpp,Build/%.o,$(CPP)) $(patsubst src/%.mm,Build/%.o,$(MM))
.PHONY: app qa sim sky maps all test test-media test-ui helpers boards leaves
all: app
Build:
	mkdir -p Build
Build/%.o: src/%.cpp | Build
	$(CXX) $(COMMON) -c $< -o $@
Build/%.o: src/%.mm | Build
	$(CXX) $(COMMON) -fobjc-arc -c $< -o $@
Build/qa_%.o: QA/%.cpp | Build
	$(CXX) $(COMMON) -c $< -o $@
Build/Tideline: $(OBJS) Build/Mac.o
	$(CXX) $(COMMON) $^ $(FRAMEWORKS) -o $@
Build/qa_%.o: QA/%.mm | Build
	$(CXX) $(COMMON) -fobjc-arc -c $< -o $@
CHECKS := session controls career knockout duel archive mixer run corridor
HELPERS := photo visibility lens screens snapshot scout reel layout
APPS := $(addprefix Build/,$(filter-out run,$(CHECKS)) $(HELPERS) movie)
$(APPS): Build/%: $(OBJS) Build/qa_%.o
	$(CXX) $(COMMON) $^ $(FRAMEWORKS) -o $@
Build/run: Build/Track.o Build/Race.o Build/qa_run.o
	$(CXX) $(COMMON) $^ -o $@
Build/sky: Tools/sky.cpp src/Image.hpp src/Math.hpp src/Noise.hpp src/Catalog.hpp | Build
	$(CXX) $(COMMON) -O3 -ffast-math $< $(BASE) -o $@
Build/maps: Tools/maps.cpp src/Image.hpp src/Math.hpp src/Noise.hpp | Build
	$(CXX) $(COMMON) -O3 -ffast-math $< $(BASE) -o $@
maps: Build/maps
	mkdir -p Resources/Maps
	Build/maps Resources/Maps
sky: Build/sky
	mkdir -p Resources/Maps
	for i in 0 1 2 3; do Build/sky $$i 5120 Resources/Maps/sky$$i.png; done
sim: Build/run
	Build/run
qa: Build/photo
app: Build/Tideline
	sh Tools/bundle.sh
-include $(wildcard Build/*.d)
Build/boards: Tools/boards.cpp src/Image.hpp src/Math.hpp | Build
	$(CXX) $(COMMON) $< $(BASE) -framework CoreText -o $@
boards: Build/boards
	Build/boards
Build/leaves: Tools/leaves.cpp src/Image.hpp src/Math.hpp src/Noise.hpp | Build
	$(CXX) $(COMMON) $< $(BASE) -o $@
leaves: Build/leaves
	Build/leaves
test: $(addprefix Build/,$(CHECKS))
	@set -e; for check in $(CHECKS); do echo "-- $$check --"; ./Build/$$check; done
test-media: Build/movie
	Build/movie
test-ui: Build/screens
	Build/screens
helpers: $(addprefix Build/,$(HELPERS)) Build/boards Build/maps Build/leaves Build/sky

