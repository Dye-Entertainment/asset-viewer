SHELL := /bin/bash
ROOT := $(abspath .)
EMSDK ?= $(HOME)/emsdk
CONFIGURATION ?= Release
THIRDPARTY_DIR ?= $(ROOT)/evogine/thirdparty
LINUX_TOOLCHAIN := $(ROOT)/evogine/src/platform/linux/toolchain/clang-toolchain.cmake
WEB_TOOLCHAIN := $(ROOT)/evogine/src/platform/emscripten/toolchain/emscripten.cmake
CMAKE_COMMON = -G Ninja -DCMAKE_BUILD_TYPE=$(CONFIGURATION) -DTHIRDPARTY_DIR=$(THIRDPARTY_DIR)
EVOGINE_SUBMODULES := fastgltf nlohmannjson sdl stb

.PHONY: help submodules linux run web mesh-check mesh-check-node samples pages clean

help: ## Show this list of targets
	@awk -F':' '/^[a-zA-Z0-9_-]+:.*## / { desc = substr($$0, index($$0, "## ") + 3); \
		printf "  %-16s %s\n", $$1, desc }' $(MAKEFILE_LIST)
	@echo
	@echo "Variables: CONFIGURATION (Release), EMSDK (~/emsdk), THIRDPARTY_DIR (evogine/thirdparty)"

submodules: ## Fetch evogine and the evogine submodules the viewer needs
	git submodule update --init evogine
	cd evogine && git submodule update --init --depth 1 $(addprefix thirdparty/,$(EVOGINE_SUBMODULES))

linux: ## Build the native viewer (build-linux)
	cmake -S . -B build-linux --toolchain=$(LINUX_TOOLCHAIN) $(CMAKE_COMMON)
	cmake --build build-linux

run: linux ## Run the native viewer, FILE=<path to .gltf/.glb>
	./build-linux/$(CONFIGURATION)/asset-viewer $(if $(FILE),-file $(FILE))

web: ## Build the web viewer with emscripten (build-web)
	source $(EMSDK)/emsdk_env.sh >/dev/null 2>&1 && \
	cmake -S . -B build-web --toolchain=$(WEB_TOOLCHAIN) $(CMAKE_COMMON) && \
	cmake --build build-web

mesh-check: ## Build the native mesh-check command line tool (build-mesh-check)
	cmake -S tools/mesh-check -B build-mesh-check $(CMAKE_COMMON) \
		-DCMAKE_C_COMPILER=clang -DCMAKE_CXX_COMPILER=clang++
	cmake --build build-mesh-check

mesh-check-node: ## Build mesh-check as a single-file node script (build-mesh-check-node)
	source $(EMSDK)/emsdk_env.sh >/dev/null 2>&1 && \
	emcmake cmake -S tools/mesh-check -B build-mesh-check-node $(CMAKE_COMMON) && \
	cmake --build build-mesh-check-node

samples: ## Regenerate the sample meshes in samples/
	python3 tools/make_samples.py samples

pages: web mesh-check-node ## Package the web viewer and mesh-check.js into ./site
	rm -rf site && mkdir -p site/samples site/tools
	cp build-web/asset-viewer.html site/index.html
	cp build-web/asset-viewer.js build-web/asset-viewer.wasm site/
	cp samples/*.gltf site/samples/
	cp build-mesh-check-node/mesh-check.js tools/mesh_check_comment.js site/tools/
	touch site/.nojekyll

clean: ## Delete build folders and ./site
	rm -rf build-linux build-web build-evogen build-mesh-check build-mesh-check-node site
