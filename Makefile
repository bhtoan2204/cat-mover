.PHONY: configure build build-cuda test run install package clean

BUILD_DIR ?= build
BUILD_TYPE ?= Release
USE_CUDA ?= OFF
CUDA_BUILD_DIR ?= build-cuda
CMAKE_ARGS ?=

ifneq ($(strip $(VCPKG_ROOT)),)
TOOLCHAIN_ARG := -DCMAKE_TOOLCHAIN_FILE=$(VCPKG_ROOT)/scripts/buildsystems/vcpkg.cmake
endif

configure:
	cmake -B "$(BUILD_DIR)" -S . \
		-DCMAKE_BUILD_TYPE="$(BUILD_TYPE)" \
		-DUSE_CUDA="$(USE_CUDA)" \
		$(TOOLCHAIN_ARG) $(CMAKE_ARGS)

build: configure
	cmake --build "$(BUILD_DIR)" --parallel

build-cuda:
	$(MAKE) build BUILD_DIR="$(CUDA_BUILD_DIR)" USE_CUDA=ON

test: build
	ctest --test-dir "$(BUILD_DIR)" --output-on-failure

run: build
	./"$(BUILD_DIR)"/DesktopCat

package: build
	cmake --build "$(BUILD_DIR)" --target package

install: build
	cmake --install "$(BUILD_DIR)"

clean:
	cmake -E remove_directory "$(BUILD_DIR)"
