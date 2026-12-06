# Tarea 3 - Sistemas Operativos: simulación de asignación de archivos en disco


Simulación en C++ de tres mecanismos de asignación de archivos en un disco dividido en bloques: contigua, enlazada e indexada.
Trabajo hecho por Jesús Morán.
 
## Compilación
 
```bash
g++ -Wall -Wextra -std=c++17 -lpthread tarea3.cpp -o tarea3
```
 
Desarrollado y probado en Ubuntu Linux.
 
## Ejecución
 
```bash
./tarea3
```
 
El programa pide por entrada estándar:
 
| Parámetro | Descripción | Validación |
|---|---|---|
| Tamaño del disco (MB) | Capacidad total | 1 a 4096 |
| Tamaño del bloque (KB) | Tamaño de cada bloque | 1 a (disco en KB) |
| Mecanismo | `contigua`, `enlazada` o `indexada` | Se repite hasta ser válido |
| Tamaño mínimo de archivo (KB) | Límite inferior del rango | 1 a disco en KB |
| Tamaño máximo de archivo (KB) | Límite superior del rango | mínimo a disco en KB |
 
Modo de pruebas: `./tarea3` ejecución normal con cada segundo simulado "realmente" y `./tarea3 rapido` para reducir cada "segundo" simulado a 1 ms.
 
## Funcionamiento
 
Se usan dos hilos que comparten el estado del disco protegido por un `mutex`:
 
- **Hilo de creación:** cada 2 s crea un archivo de tamaño aleatorio dentro del rango dado.
- **Hilo de eventos:** desde t = 30 s, cada 5 s elimina un archivo aleatorio y simula un acceso a una posición lógica de otro archivo aleatorio.
 
La simulación termina cuando un archivo nuevo no se puede asignar (falta de espacio total, o espacio libre pero no contiguo en el mecanismo contiguo). Al terminar se imprimen las estadísticas.
 
### Estructuras principales
 
- `disco`: `0` = bloque libre, otro valor = id del archivo dueño.
- `sig`: siguiente bloque de datos (enlazada) o siguiente bloque índice (indexada); `-1` = fin.
- `esidx`: marca los bloques índice.
- `archivo`: id, tamaño, lista ordenada de bloques de datos y de bloques índice.
 
### Mecanismos
 
- Contigua: First-fit, se busca el primer hueco libre de `d` bloques consecutivos. Si hay bloques libres suficientes pero ningún hueco alcanza, se termina por fragmentación externa.
- Enlazada: Cada bloque reserva 4 bytes para el puntero al siguiente, por lo que el espacio útil por bloque es `bloque - 4` bytes. Los bloques se toman del primer libre disponible.
- Indexada: Cada bloque índice guarda `bloque / 4 - 1` punteros a datos (la última entrada apunta al siguiente bloque índice, formando una cadena). Los bloques se toman del primer libre disponible.
 
### Acceso y costo
 
Se elige un byte aleatorio dentro del archivo y se calcula su bloque lógico:
 
- **Contigua:** 1 acceso (inicio + desplazamiento).
- **Enlazada:** se recorre la lista desde el primer bloque, por lo que el costo es `bloque lógico + 1` accesos.
- **Indexada:** se recorre la cadena de bloques índice hasta el que contiene la entrada, más la lectura del bloque de datos.
 
Se imprime el byte, el bloque lógico, el bloque físico y la cantidad de accesos.
 
### Fragmentación externa
 
Se define como el porcentaje de bloques libres que quedan fuera del mayor hueco contiguo:
 
```
fragmentación = 100 * (libres - mayor_hueco) / libres
```
 
Se registra una muestra en cada evento (creación, eliminación y acceso) para calcular promedio y máximo.
 
### Salida
 
Cada evento muestra el tiempo, los bloques usados y la fragmentación. Si el disco tiene 128 bloques o menos, se dibuja un mapa: mayúscula = datos de un archivo, minúscula = bloque índice, `.` = libre.
 
### Estadísticas finales
 
Motivo del término, duración, bloques usados y libres, bloques índice o punteros según el mecanismo, archivos creados, eliminados y presentes, fragmentación final, promedio y máxima, promedio de accesos para localizar un bloque, y la ubicación de cada archivo presente.
