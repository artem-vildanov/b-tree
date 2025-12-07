clean:
	rm -rf build

build: clean
	cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
	cmake --build build

test:
	ctest --test-dir build --output-on-failure