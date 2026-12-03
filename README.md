# Kung Fu (2.5D Beat 'em Up en C++ y SFML)

Prototipo de videojuego *beat 'em up* en 2.5D desarrollado en **C++17** y **SFML** para **Linux**, con movimiento en el plano de profundidad ($X, Y$), altura de salto y desniveles de terreno ($Z$), gravedad global, aceleración/fricción y carrera mediante doble toque.

## Requisitos previos (Linux)

En distribuciones basadas en Debian/Ubuntu (como Linux Mint), instala el compilador, las herramientas de construcción y las librerías de desarrollo de SFML:

```bash
sudo apt update
sudo apt install build-essential libsfml-dev -y

Kung_fu/
├── assets/
│   ├── audio/
│   ├── fonts/
│   └── sprites/
├── include/
│   ├── Constants.hpp
│   └── Player.hpp
├── src/
│   ├── main.cpp
│   └── Player.cpp
├── Makefile
└── README.md

# Compilar y ejecutar
make run

# Solo compilar (genera bin/kung_fu_game)
make

# Limpiar archivos objeto y binarios generados
make clean

