# Bots del profesor 

## Contenido

```
bots_2pa/
  README.md                 este fichero
  include/bots/
    dumb_bot.hpp            cabecera pública de DumbBot
    smart_bot.hpp           cabecera pública de SmartBot
  lib/
    v143/                   Visual Studio 2022
      Debug/  dumb_bot.lib  smart_bot.lib
      Release/dumb_bot.lib  smart_bot.lib
    v145/                   Visual Studio 2026
      Debug/  dumb_bot.lib  smart_bot.lib
      Release/dumb_bot.lib  smart_bot.lib
```

`v143` y `v145` son los nombres que Visual Studio da a su conjunto de herramientas (*Platform Toolset*): v143 es el de Visual Studio 2022 y v145 el de Visual Studio 2026. Una librería solo se puede enlazar con un enlazador igual o más nuevo que el compilador que la creó, por eso hay una copia para cada versión.

## Requisitos

- Windows de 64 bits y Visual Studio 2022 o 2026 con el componente de C++.
- Tu repositorio debe partir de `2PA_blackjack` **sin cambios en `include/blackjack/`**. Los bots se compilaron con esas cabeceras: si añades, quitas o reordenas funciones virtuales de `IPlayer` o `ITable`, el bot llamará a la función equivocada y el programa fallará de formas raras (resultados absurdos o un cierre sin mensaje), sin ningún error al compilar.

## Paso 1: copiar el paquete en tu repositorio

Copia la carpeta `bots_2pa` dentro de `deps/` de tu repositorio y renómbrala a `bots`, junto a `deps/esat/`:

```
tu_repositorio/
  deps/
    bots/
      include/bots/...
      lib/v143/...
      lib/v145/...
    esat/
  include/blackjack/...
  premake5.lua
```
## Paso 2: añadirlo al `premake5.lua`

Cada proyecto ejecutable en el que se siente un bot necesita tres cosas:

1. `includedirs` con la carpeta de las cabeceras de los bots, para poder escribir `#include "bots/smart_bot.hpp"`.
2. `libdirs` con la carpeta de librerías que toca según la versión de Visual Studio y la configuración.
3. `links` con el nombre de las librerías, sin `.lib`.

Para la carpeta se usa `$(PlatformToolset)`, una variable que Visual Studio sustituye al compilar por `v143` o `v145`. Así se escoge la carpeta correcta sola.

Este es el `premake5.lua` público con los cambios marcados con `-- bots`:

```lua
workspace "Blackjack"
  configurations { "Debug", "Release" }
  location "build"
  cppdialect "C++20"
  includedirs { "include" }

  filter "system:windows"
    architecture "x86_64"

  filter "configurations:Debug"
    defines { "DEBUG" }
    symbols "On"

  filter "configurations:Release"
    defines { "NDEBUG" }
    optimize "On"

-- Los bots del profesor, para los proyectos que los sientan en la mesa.  -- bots
function link_bots()                                                      -- bots
  includedirs { "deps/bots/include" }                                     -- bots
  filter "system:windows"                                                 -- bots
    libdirs { "deps/bots/lib/$(PlatformToolset)/%{cfg.buildcfg}" }        -- bots
    links { "dumb_bot", "smart_bot" }                                     -- bots
  filter {}                                                               -- bots
end                                                                       -- bots

-- Your player, as a library others can link.
project "player"
  kind "StaticLib"
  files { "player/**" }

project "blackjack_console"
  kind "ConsoleApp"
  files { "include/**", "src/game/**", "src/console/**" }
  links { "player" }
  link_bots()                                                             -- bots

project "blackjack_esat"
  kind "ConsoleApp"
  files { "include/**", "src/game/**", "src/esat/**" }
  includedirs { "deps/esat/include" }
  links { "player" }
  link_bots()                                                             -- bots

  filter "system:windows"
    libdirs { "deps/esat/lib/win_x64" }
  -- ... el resto de blackjack_esat sigue igual
```

Detalles importantes:

- **No pongas los bots en el proyecto `player`** (ni en el `workspace`, que afectaría a `player`). En un proyecto `StaticLib`, `links` mete las otras librerías dentro de la tuya, y tu bot dejaría de ser independiente.
- `link_bots()` termina con `filter {}`, así que lo que escribas después en el proyecto vuelve a aplicarse a todas las configuraciones.
- Si solo quieres uno de los dos bots, deja en `links` solo el suyo.
- Si en tu `premake5.lua` los proyectos tienen otro nombre u otra organización, lo que cuenta es que las tres líneas (`includedirs`, `libdirs`, `links`) acaben dentro del proyecto ejecutable.

## Paso 3: regenerar la solución

Cierra la solución en Visual Studio y vuelve a generarla.

## Paso 4: sentar los bots en la mesa

Los bots son `IPlayer` como el tuyo: se crean y se pasan al controlador igual que tu jugador humano o tu bot. 

### Ejemplo
```cpp
#include "bots/dumb_bot.hpp"
#include "bots/smart_bot.hpp"

int main() {
  bots::DumbBot dumb_bot;
  bots::SmartBot smart_bot;

  blackjack::IPlayer* players[] = {
      // tu jugador humano
      // tu bot
      &dumb_bot,
      &smart_bot,
      // ...
  }
  // ... crear el modelo con tantos asientos como jugadores y pasar
  // players al controlador, como haces con los tuyos.
}
```

## Paso 5: comprobar que funciona

1. Compila en **Debug** y en **Release**: cada configuración enlaza su propia librería, y un error en una no se ve en la otra.
2. Juega o simula unas rondas y comprueba que los bots apuestan, juegan y cobran.
3. Una prueba útil para tu memoria: una simulación sin humano con tu bot y `Smart` en la misma mesa. Si tu bot juega bien, sin contar cartas no debería perder mucho más que él.

## Integración en la memoria

La guía pide documentar la integración de bots ajenos y los problemas encontrados. Explica qué cambiaste en el `premake5.lua` y cómo se elige la librería según el toolset y la configuración.