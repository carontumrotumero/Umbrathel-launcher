# Umbrathel Launcher

Launcher moderno de Minecraft (Qt6 / C++17, mismo stack que Prism Launcher) con:

- Auto-actualizacion via GitHub Releases
- Login con cuenta Microsoft (device code + Xbox Live + XSTS)
- Instalacion y lanzamiento de Vanilla, Fabric y Forge
- Instalacion de mods, shaders y resource packs desde Modrinth y CurseForge, directo desde la app
- Builds para Windows y Linux via GitHub Actions

## Stack

- **C++17 / Qt6** (Widgets, Network, Concurrent) — sin Electron
- **CMake + CPack** para build y empaquetado (NSIS+ZIP en Windows, DEB+TGZ en Linux)
- Iconos de [dqev/reicon](https://github.com/dqev/reicon) (MIT)

## Compilar localmente

Requiere Qt6 (Widgets, Network, Concurrent), CMake 3.21+ y un compilador C++17.

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
cd build && cpack -C Release
```

## CI/CD

`.github/workflows/build.yml` compila para Windows y Linux en cada push a `main` y en
cada tag `vX.Y.Z`. Los tags publican automaticamente un GitHub Release con los
instaladores adjuntos — la app los detecta con `GitHubUpdater` (Ajustes → Buscar
actualizaciones) y avisa dentro del launcher.

Para cortar una release:

```bash
git tag v0.1.1
git push origin v0.1.1
```

## Limitaciones conocidas (MVP)

- **Login Microsoft**: usa un client ID publico generico de tipo device-code. Para uso
  en produccion propia, registrar una app en [Azure Portal](https://portal.azure.com)
  y reemplazar `CLIENT_ID` en `src/net/MicrosoftAuth.cpp`.
- **Forge**: solo soporta el esquema de id moderno `<mc>-forge-<forge>` (1.13+). Forge
  1.12 y anteriores usan otro formato y no estan soportados por el instalador automatico.
- **CurseForge**: requiere que cada usuario configure su propia API key
  (console.curseforge.com) en Ajustes; sin ella solo funciona Modrinth.
- **Extraccion de nativos**: usa `Expand-Archive` (PowerShell, Windows) o `unzip`
  (Linux) en vez de vendorizar una libreria de zip.
- **Auto-update**: en Windows descarga y corre el instalador NSIS en silencioso; en
  Linux abre la pagina de la release (reinstalar `.deb` requiere permisos que el
  launcher no gestiona automaticamente).

## Estructura

```
src/
  core/     Instance/Account/Settings, persistencia JSON local
  net/      Clientes HTTP: Mojang, Microsoft/Xbox, Modrinth, CurseForge, Fabric, Forge, GitHub
  launch/   Resolucion de version.json, descargas, extraccion de nativos, GameLauncher (QProcess)
  ui/       MainWindow + paginas (Inicio, Instancias, Mods, Shaders, Resource Packs, Cuentas, Ajustes)
resources/icons/  Iconos (reicon, MIT)
packaging/        .desktop (Linux), .rc/.ico (Windows)
.github/workflows/build.yml  CI multi-plataforma + publish de releases
```
