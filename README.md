# Voxelix

[![Build](https://github.com/carontumrotumero/Voxelix/actions/workflows/build.yml/badge.svg)](https://github.com/carontumrotumero/Voxelix/actions/workflows/build.yml)
[![Latest release](https://img.shields.io/github/v/release/carontumrotumero/Voxelix?label=ultima%20version)](https://github.com/carontumrotumero/Voxelix/releases/latest)

## Descargar

**[⬇ Ultima version (todas las plataformas)](https://github.com/carontumrotumero/Voxelix/releases/latest)**

| Windows | Linux | macOS |
|---|---|---|
| [.exe (instalador)](https://github.com/carontumrotumero/Voxelix/releases/latest/download/Voxelix-0.1.0-win64.exe) · [.zip (portable)](https://github.com/carontumrotumero/Voxelix/releases/latest/download/Voxelix-0.1.0-win64.zip) | [.deb](https://github.com/carontumrotumero/Voxelix/releases/latest/download/Voxelix-0.1.0-Linux.deb) · [.tar.gz](https://github.com/carontumrotumero/Voxelix/releases/latest/download/Voxelix-0.1.0-Linux.tar.gz) | [.dmg](https://github.com/carontumrotumero/Voxelix/releases/latest/download/Voxelix-0.1.0-Darwin.dmg) |

Si un link de arriba da 404 (el nombre exacto del archivo cambia con la version), entra
directo a la pagina de [releases](https://github.com/carontumrotumero/Voxelix/releases/latest)
y bajate el instalador de tu sistema operativo desde ahi.

Launcher moderno de Minecraft (Qt6 / C++17, mismo stack que Prism Launcher) con:

- Auto-actualizacion via GitHub Releases
- Login con cuenta Microsoft (device code + Xbox Live + XSTS)
- Instalacion y lanzamiento de Vanilla, Fabric y Forge
- Instalacion de mods, shaders y resource packs desde Modrinth (y CurseForge opcional)
  con miniaturas reales, resolucion de dependencias obligatorias/opcionales, y filtro de
  compatibilidad por instancia
- Builds para Windows, Linux y macOS

> **Nota:** el desarrollo y testeo principal se hace en **macOS** (es donde se
> prueba cada feature a mano antes de mergear). Windows y Linux compilan y
> pasan CI en cada push, pero reciben menos verificacion manual — si encontras
> algo roto ahi, abri un issue.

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

## Login con Microsoft — Client ID

Voxelix trae compilado por defecto el Client ID publico de
[Prism Launcher](https://github.com/PrismLauncher/PrismLauncher) (`c36a9fb6-4f2a-...`),
que ese proyecto comparte explicitamente en su propio `CMakeLists.txt` para que forks y
builds de terceros lo usen mientras no registran uno propio ("By using this key in your
builds you accept the [terms of use](https://learn.microsoft.com/en-us/legal/microsoft-identity-platform/terms-of-use)").
Gracias a eso el login funciona de entrada, sin que nadie tenga que tocar Azure.

Registrar uno propio para Voxelix requiere: una cuenta Microsoft con un tenant de Azure
AD real (las cuentas personales sin tenant no pueden crear app registrations — hay que
crear una suscripcion de Azure gratuita, que pide verificacion con tarjeta aunque no
cobra nada) y, ademas, pasar la
[revision manual de Microsoft](https://aka.ms/mce-reviewappid) para habilitar el scope
de Minecraft/Xbox (`XboxLive.signin`) en la app nueva — sin esa aprobacion el login pasa
por Microsoft/Xbox pero falla al final contra `api.minecraftservices.com`. Si en algun
momento se consigue uno propio, se reemplaza en `CMakeLists.txt`
(`VOXELIX_MS_CLIENT_ID`) o via Ajustes → Microsoft Client ID (override sin recompilar).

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

## Java

Voxelix usa el `java` del PATH del sistema (configurable en Ajustes → Ruta de Java si
necesitas apuntar a otra instalacion). Se recomienda **Java 21 LTS** — versiones muy
nuevas/no-LTS pueden romper el instalador de Forge (`NoClassDefFoundError` u otros
errores de carga de clases); Voxelix detecta ese patron y te avisa en el mensaje de
error. En macOS el lanzamiento del juego agrega `-XstartOnFirstThread` automaticamente
(requisito de GLFW/LWJGL en ese SO).

## Dependencias de mods

Al instalar un mod, Voxelix resuelve **toda la cadena de dependencias obligatorias de
forma recursiva** (no solo el primer nivel: si A necesita B y B necesita C, se instalan
las tres), tanto en Modrinth como en CurseForge. Las dependencias opcionales encontradas
en cualquier nivel se juntan y se preguntan una sola vez con una lista para tildar. Al
terminar, el launcher te dice explicitamente que dependencias se instalaron ademas del
mod pedido (ej. "Instalado: Iris Shaders — tambien se instalaron sus dependencias:
Sodium").

## Limitaciones conocidas

- **Forge legacy (1.12 y anteriores)**: el instalador automatico solo soporta el esquema
  de id moderno `<mc>-forge-<forge>` (Forge 1.13+). Forge pre-1.13 usa un mecanismo de
  parcheo de jars completamente distinto (sin maven-metadata equivalente) que no
  reimplementamos por el riesgo de generar instalaciones corruptas sin forma de
  verificarlas contra una version real. Para esas versiones, instalar Forge manualmente
  y despues crear la instancia en Voxelix como Vanilla apuntando a esa carpeta.
- **Auto-update**: en Windows descarga y corre el instalador NSIS en silencioso; en
  Linux/macOS abre la pagina de la release (reinstalar un paquete del sistema requiere
  permisos que el launcher no gestiona automaticamente por diseño — nunca pide sudo).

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
