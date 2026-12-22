# sysmon

Monitor de recursos del sistema en tiempo real para Linux escrito en C, sin dependencias externas. Lee directamente `/proc/stat`, `/proc/meminfo` y `/proc/[pid]/status`.

## Características
* Uso de CPU y memoria RAM en tiempo real con barras de color ANSI.
* Listado del top de procesos ordenados por consumo de RAM (`VmRSS`).
* Opciones por línea de comandos (`-n`, `-i`, `-h`).
* Salida limpia al presionar `Ctrl+C` (`SIGINT`).

## Estructura
* `main.c`: bucle principal, flags CLI y renderizado en consola.
* `funciones.c` / `funciones.h`: lectura de `/proc`, ordenamiento y utilidades.
* `Makefile`: compilación del proyecto.

## Compilación y uso
```bash
make
./sysmon
