# Pixel Canvas - C++ SDL2 Project

A high-performance pixel-level canvas implementation using C++ and SDL2.

## Prerequisites

### Ubuntu/Debian:
```bash
sudo apt update
sudo apt install build-essential cmake libsdl2-dev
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

## Features

# Configure with CMake
cmake ..

## Performance

# Run
./bin/PixelCanvas
```

## Project Structure

```
life/
├── src/
│   ├── main.cpp          # Main entry point
│   ├── Canvas.h          # Canvas class header
│   └── Canvas.cpp        # Canvas implementation
├── CMakeLists.txt        # CMake build configuration
├── Makefile             # Alternative build system
└── README.md            # This file
```

## Customization

To modify the pixel manipulation logic, edit the `update()` method in `src/Canvas.cpp`. This is where you can implement your own pixel-level algorithms.

## Troubleshooting

If you encounter build errors:
1. Ensure SDL2 development libraries are installed
2. Check that your compiler supports C++17
3. Verify CMake version is 3.10 or higher

### Runtime Issues:
1. Check console output for error messages
2. Verify SDL2 is properly linked
3. Check file permissions for logging

## Contributing

1. Fork the repository
2. Create a feature branch
3. Make your changes
4. Test thoroughly
5. Submit a pull request

## License

This project is open source. Feel free to use and modify as needed.

## Version History

- **v1.0** - Initial release with basic pixel canvas functionality
- **v1.1** - Added mouse input handling and object management
- **v1.2** - Added debug logging and parameter system



