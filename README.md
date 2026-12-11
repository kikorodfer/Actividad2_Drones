# Rutas multiobjetivo de drones (Actividad 2 · Diseño Avanzado de Algoritmos)

Un dron sale del hub, visita N destinos y vuelve, evitando zonas no-fly. Se minimizan
**distancia, riesgo y número de recargas** (frontera de Pareto) con tres métodos:

| Carpeta | Método |
|---|---|
| `exact_bb/` | Ramificación y poda multiobjetivo (cotas + tabla de dominancia, límite de tiempo) |
| `geo_heuristic/` | Geometría (intersección de segmentos, punto en polígono), vecino más próximo, barrido angular y 2-opt |
| `metaheuristic/` | Simulated annealing multiarranque que parte de las soluciones geométricas |
| `common/` | Instancia, grafo de visibilidad, decodificador de recargas, archivo de Pareto, CLI |

## Requisitos
`g++` (C++17), `make`, `python3`. Solo las gráficas necesitan `matplotlib`
(`sudo apt install python3-matplotlib`).

## Uso
```
make                 # compila ./drones
make test            # pruebas (geometría y B&B contra enumeración exhaustiva)
make run             # una ejecución: INSTANCE=instances/n15.json ALGO=bb|geo|sa
make experiments     # 4 tamaños x 3 métodos x 5 réplicas (~10 min, un solo núcleo)
make plots           # figuras en results/figures
```
`python3 scripts/experiments.py 20 --time 30 --resume` ejecuta solo el tamaño 20 y reutiliza
ejecuciones guardadas. Opciones del binario: `--algo --seed --time --eps --iter --out`.

## Instancia (JSON)
`battery`, `wind`, `hub`, `destinations`, `stations`, `no_fly` (polígonos convexos),
`sensitive` (círculos con `center`, `radius`, `level`) y, opcionalmente, `edges` con pesos
explícitos `{from,to,distance,risk,energy}`. Nodos: 0 = hub, 1..N destinos, después estaciones.
