# Simulador SIR con OpenMP y Flask

Proyecto de simulacion epidemiologica SIR sobre una malla 2D, con nucleo en C/OpenMP y una interfaz web sencilla en Flask para lanzar experimentos y visualizar curvas.

## Estructura

- `src/sir_omp.c`: simulador principal en C con paralelizacion OpenMP.
- `web/app.py`: servidor Flask que ejecuta el simulador y procesa su salida.
- `web/templates/index.html`: interfaz principal.
- `web/static/style.css`: estilos de la aplicacion.

## Mejoras aplicadas

- Validacion de parametros en el simulador C.
- Probabilidad de contagio corregida usando `1 - (1 - beta)^k`.
- Generacion aleatoria segura por hilo con OpenMP.
- Uso de memoria contigua para mejor rendimiento y menor complejidad.
- Manejo de errores y rutas portables en Flask.
- Interfaz web mejorada, responsive y con metricas resumen.

## Compilacion

Linux:

```bash
gcc -O2 -fopenmp src/sir_omp.c -lm -o sir_omp
```

Windows con MinGW:

```bash
gcc -O2 -fopenmp src/sir_omp.c -lm -o sir_omp.exe
```

## Ejecucion web

Instala Flask y luego ejecuta:

```bash
cd web
python app.py
```

La aplicacion buscara `sir_omp` o `sir_omp.exe` en la raiz del proyecto o dentro de `web/`.
