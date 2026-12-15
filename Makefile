# Tests and the face preview run on a normal PC: no board, no PlatformIO needed. Needs g++ (C++17).
CXX ?= g++
CORE = lib/alfred_core/src
SRCS = $(CORE)/alfred_face.cpp $(CORE)/alfred_render.cpp $(CORE)/alfred_alerts.cpp src/alfred/AlfredScreen.cpp
FLAGS = -std=c++17 -O2 -Wall -Wextra -Werror -I$(CORE)

.PHONY: test preview clean
test:
	@mkdir -p build
	$(CXX) $(FLAGS) -I test/native $(SRCS) test/native/test_alfred_core.cpp -o build/test_alfred_core
	./build/test_alfred_core

preview:
	@mkdir -p build
	$(CXX) $(FLAGS) $(SRCS) tools/preview/render_preview.cpp -o build/render_preview
	./build/render_preview build/preview
	python3 tools/preview/make_png.py build/preview

clean:
	rm -rf build
