# Life-game - C++ SDL2 Project

A high-performance pixel-level canvas implementation using C++ and SDL2.

## Prerequisites

### Ubuntu/Debian:
```bash
sudo apt update
sudo apt install build-essential cmake libsdl2-dev
sudo apt install libsdl2-ttf-dev
```

### Arch Linux:
```bash
sudo pacman -S base-devel cmake sdl2
```

### macOS:
```bash
brew install cmake sdl2
```

## Building

### Using CMake:
```bash
mkdir build && cd build
cmake ..
make
./bin/PixelCanvas
```

### Using Makefile:
```bash
make
./PixelCanvas
```


### Configure with CMake
cmake ..


### Run
```
./bin/PixelCanvas
```


## Troubleshooting

If you encounter build errors:
1. Ensure SDL2 development libraries are installed
2. Check that your compiler supports C++17
3. Verify CMake version is 3.10 or higher

## License

This project is open source. Feel free to use and modify as needed.
