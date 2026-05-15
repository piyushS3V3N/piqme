all:
	mkdir -p build && cd build && cmake .. && make
	cp build/piqme .
	cp build/kernel.metallib .

clean:
	rm -rf build piqme kernel.metallib tests/*.piqme restored.txt

setup:
	mkdir -p build bin tests docs scripts include src
