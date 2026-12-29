# Compilar

Hace falta CMake, git y un compilador de C++20. Las bibliotecas se bajan solas.

    cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
    cmake --build build --config Release --target MidwestEmo_VST3

La version de Windows se compilo desde Linux con MinGW: agregar `-DCMAKE_TOOLCHAIN_FILE=mingw.cmake`.
Pruebas: `-DME_TESTS=ON`, objetivos `me_test` y `me_host`.

- `src/Dsp.h`: el sonido. `src/PluginProcessor.cpp`: que hace cada perilla. `src/PluginEditor.cpp`: la ventana.
- `arte/papel.py`: recorta en papel todas las piezas (`python3 papel.py ../assets`; pide numpy, scipy, shapely, opencv y pillow).
- `arte/estilos.py`: los otros estilos que se probaron. `arte/plastilina.cpp` y `arte/plastilina-png/`: la version anterior.
