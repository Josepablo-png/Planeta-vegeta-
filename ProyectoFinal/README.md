# Proyecto Final: Carro Autónomo (Fútbol de robots VSSS)

Código de la laptop para el Proyecto Final de Introducción a la Mecatrónica (Otoño 2026).
La cámara ve la cancha, la laptop detecta el carro (ArUco ID 3) y la pelota verde, calcula los errores,
corre dos PID y manda `M,izq,der` por Bluetooth al ESP32.

Reporte completo: `docs/Proyectos/CarroAutonomo.md` (sección "Carro Autónomo" del portafolio).

## Archivos

| Archivo | Qué es |
|---|---|
| `proyecto_final.py` | Programa de la laptop (visión, PID y envío de comandos) |
| `carro_futbol/carro_futbol.ino` | Firmware del ESP32. Con `MODO_AUTONOMO 1` obedece a la laptop por Bluetooth Classic (`M,izq,der`, `S`, `K`) con failsafe de 500 ms. Se empareja como `CarroFutbol_ID3` |
| `requirements.txt` | Librerías de Python |

## Instalación

```bash
pip install -r requirements.txt
```

## Uso

```bash
python proyecto_final.py --puerto COM5                    # cámara USB
python proyecto_final.py --puerto COM5 --fuente 192.168.1.50   # celular con DroidCam (misma red Wi-Fi)
python proyecto_final.py --sin-bt                         # prueba sin carro
```

| Tecla | Acción |
|---|---|
| `1` / `2` / `3` | Nivel N1 (ir al marcador ID 0) / N2 (ir a la pelota y empujarla) / N3 (anotar) |
| `ESPACIO` | Paro (manda `S`) |
| `k` | Patear (manda `K`) |
| Clic derecho | Marcar el centro de la portería |
| Clic izquierdo sobre la pelota | Calibrar color, tamaño y forma |
| `c` | Cambiar pelota roja / verde |
| `g` | Guardar calibración en `calibracion.json` |
| `p` | Imprimir parámetros |
| `q` | Salir (deja el carro detenido) |
