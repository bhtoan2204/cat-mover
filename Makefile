.PHONY: build run clean

build:
	cmake -B build -S . -DCMAKE_BUILD_TYPE=Release -DUSE_CUDA=OFF
	cmake --build build --parallel $$(nproc)

run: build
	QT_QPA_PLATFORM=xcb ./build/DesktopCat

clean:
	rm -rf build
