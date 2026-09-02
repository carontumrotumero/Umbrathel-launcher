# Voxelix

Launcher moderno de Minecraft (Qt6 / C++17, mismo stack que Prism Launcher) con:

- Auto-actualizacion via GitHub Releases
- Login con cuenta Microsoft (device code + Xbox Live + XSTS)
- Instalacion y lanzamiento de Vanilla, Fabric y Forge
- Instalacion de mods, shaders y resource packs desde Modrinth (y CurseForge opcional)
  con miniaturas reales, resolucion de dependencias obligatorias/opcionales, y filtro de
  compatibilidad por instancia
- Builds para Windows, Linux y macOS

## Stack

- **C++17 / Qt6** (Widgets, Network, Concurrent) — sin Electron
- **CMake + CPack** para build y empaquetado (NSIS+ZIP en Windows, DEB+TGZ en Linux,
  bundle .app + .dmg en macOS)
- Iconos de [dqev/reicon](https://github.com/dqev/reicon) (MIT)

## Compilar localmente

Requiere Qt6 (Widgets, Network, Concurrent), CMake 3.21+ y un compilador C++17.

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
cd build && cpack -C Release
```

## Login con Microsoft — configurar tu Client ID

El launcher necesita un **Microsoft Client ID propio y gratuito** para el login (device
code + Xbox Live). Es un registro de 2 minutos, una vez:

1. Anda a [Azure Portal → App registrations → New registration](https://portal.azure.com/#view/Microsoft_AAD_RegisteredApps/CreateApplicationBlade).
2. Nombre: cualquiera (ej. "Voxelix"). En **Supported account types** elegi
   *"Personal Microsoft accounts only"*. No hace falta Redirect URI.
3. Creada la app, andá a **Authentication → Advanced settings** y activa
   **"Allow public client flows"** → Yes → Guardar.
4. Copia el **Application (client) ID** de la pantalla Overview.
5. Pegalo en Voxelix → Ajustes → Microsoft Client ID.

Sin esto, el boton de login en Cuentas explica el mismo paso a paso y no intenta pegarle
a la red con un ID invalido.

## CurseForge (opcional)

Modrinth funciona sin configuracion. CurseForge requiere que **vos mismo** consigas una
API key gratuita en [console.curseforge.com](https://console.curseforge.com/) y la
pegues en Ajustes — el selector de proveedor en Mods/Shaders/Resource Packs solo muestra
CurseForge cuando hay una key cargada (si no, no tiene sentido mostrarlo).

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

- **Forge**: solo soporta el esquema de id moderno `<mc>-forge-<forge>` (1.13+). Forge
  1.12 y anteriores usan otro formato y no estan soportados por el instalador automatico.
- **Dependencias**: se resuelven a un solo nivel (las dependencias de una dependencia no
  se instalan automaticamente). Cubre el caso comun (ej. un mod que requiere Fabric API).
- **CurseForge**: sin metadata de dependencias todavia (solo Modrinth resuelve
  obligatorias/opcionales por ahora).
- **Extraccion de nativos**: usa `Expand-Archive` (PowerShell, Windows) o `unzip`
  (Linux/macOS) en vez de vendorizar una libreria de zip.
- **Auto-update**: en Windows descarga y corre el instalador NSIS en silencioso; en
  Linux/macOS abre la pagina de la release (reinstalar requiere permisos que el
  launcher no gestiona automaticamente).

## Estructura

```
src/
  core/     Instance/Account/Settings, persistencia JSON local, ContentManager (deps/compat)
  net/      Clientes HTTP: Mojang, Microsoft/Xbox, Modrinth, CurseForge, Fabric, Forge, GitHub
  launch/   Resolucion de version.json, descargas, extraccion de nativos, GameLauncher (QProcess)
  ui/       MainWindow + paginas (Inicio, Instancias, Mods, Shaders, Resource Packs, Cuentas, Ajustes)
resources/icons/  Iconos (reicon, MIT) + logo propio (resources/icons/app-icon.svg)
packaging/        .desktop (Linux), .rc/.ico (Windows), .icns (macOS)
.github/workflows/build.yml  CI multi-plataforma + publish de releases
```
