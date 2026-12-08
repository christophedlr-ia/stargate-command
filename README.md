# stargate-command

Simulateur de gestion d'une porte des étoiles écrit en C++20 avec [SFML 3.1](https://www.sfml-dev.org/).
Tous les visuels sont générés par le code : aucune image n'est utilisée.

La documentation complète se trouve dans le wiki du dépôt.

## Compilation

Prérequis : CMake ≥ 3.24, un compilateur C++20 et les bibliothèques de développement
nécessaires au fenêtrage de SFML (sous Debian/Ubuntu : `libx11-dev libxrandr-dev
libxcursor-dev libxi-dev libudev-dev libgl1-mesa-dev`).
SFML et ses dépendances (FreeType, HarfBuzz, Vorbis, FLAC…) sont téléchargées et
compilées automatiquement.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
./build/stargate-command
```

## Licences

- Code : voir [LICENSE](LICENSE).
- Police *Share Tech Mono* : SIL Open Font License 1.1, voir [assets/fonts/OFL.txt](assets/fonts/OFL.txt).
