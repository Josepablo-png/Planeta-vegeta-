# Proyecto Final: Carro Autónomo (Fútbol de robots VSSS)

**Institución:** Universidad Iberoamericana Puebla  
**Materia:** Introducción a la Mecatrónica  
**Periodo:** Otoño 2026  
**Integrantes:**  

* Daniel Alejandro Trejo Macías  
* Carlos Mario Díaz Moscoso  
* Johan Mauricio Cerqueda Rojas  
* Jose Pablo Sánchez Guerrero  
* Abraham Ramírez García  

**Equipo:** Grupo A, equipo 3 (marcador ArUco **ID 3**)

## Objetivo

En el Proyecto 1 el carro se manejaba con un control de Xbox. En el Proyecto Final **nadie lo maneja: el carro juega solo**. Una cámara fija sobre la cancha ve el carro y la pelota, la laptop decide qué hacer y le manda al carro las velocidades de cada rueda por Bluetooth. Es una versión simplificada (1 contra 1) de la categoría IEEE Very Small Size Soccer (VSSS) de la LARC, usando el mismo carro que construimos en el Proyecto 1.

| Nivel | El carro logra… |
|---|---|
| N1 · Navegar | Llegar solo a un marcador objetivo (ID 0) y detenerse |
| N2 · Cazar | Llegar solo a la pelota, detectada por color y sin marcador |
| N3 · Anotar | Empujar la pelota y meter gol en portería vacía |
| N4 · Competir | Jugar 1 contra 1 contra otro carro autónomo en el torneo |

Nuestro programa tiene implementados los niveles **N1, N2 y N3**, y se cambia entre ellos con las teclas `1`, `2` y `3`. En la demostración con la maestra, **el carro cumplió los tres niveles**.

## Arquitectura del sistema

Todo el procesamiento vive en la laptop; el carro solo obedece velocidades. El ciclo se repite con cada cuadro de la cámara.

```mermaid
flowchart LR
    A["Celular con DroidCam<br/>(cámara cenital)"] -- "Wi-Fi<br/>video" --> B["Laptop (Python + OpenCV)<br/>1. Detecta ArUco ID 3<br/>2. Detecta pelota verde<br/>3. Calcula e_dist y e_ang<br/>4. PID de giro y de avance"]
    B -- "Bluetooth<br/>M,izq,der" --> C["ESP32<br/>+ TB6612FNG"]
    C --> D["Motores izquierdo<br/>y derecho"]
    D -. "el carro se mueve<br/>y la cámara vuelve a medir" .-> A
```

| Parte | Qué hace en nuestro proyecto |
|---|---|
| Cámara | Usamos un **celular con la app DroidCam** como cámara cenital. La laptop recibe el video por Wi-Fi (`http://IP:4747/video`), con el celular y la laptop en la misma red |
| Laptop | Corre `proyecto_final.py`: detecta el marcador del carro y la pelota, calcula los errores, corre los dos PID y manda las velocidades |
| ESP32 | Recibe `M,izq,der` por Bluetooth y aplica esas velocidades a los motores con el puente H TB6612FNG. También recibe `S` (paro) y `K` (patear) |

### Protocolo de comandos (laptop → carro)

| Comando | Qué hace |
|---|---|
| `M,izq,der` | Velocidad de la rueda izquierda y derecha, de −255 a 255. Se manda **en cada ciclo**, así el failsafe del ESP32 sabe que el enlace sigue vivo |
| `S` | Paro. Se manda con la tecla `ESPACIO` y siempre al cerrar el programa |
| `K` | Patear (tecla `k`) |

## Visión: cómo el programa "ve" la cancha

### 1. El carro: marcador ArUco ID 3

Cada carro lleva un marcador ArUco del diccionario `DICT_4X4_50`. Al nuestro le tocó el **ID 3**. Lo imprimimos en papel mate de **7.2 × 7.2 cm** (solo la parte negra), con su borde blanco, pegado plano y horizontal sobre el carro con el borde superior hacia el frente.

<figure markdown>
  ![Marcador ArUco ID 3](../recursos/imgs/PF_aruco_id3.png){ width="220" }
  <figcaption>Figura 1. Nuestro marcador: ArUco DICT_4X4_50, ID 3.</figcaption>
</figure>

De un solo marcador se obtienen tres cosas: **identidad** (el ID), **posición** (el centro, promedio de las 4 esquinas) y **orientación** (el *heading*, ángulo del vector centro → punto medio del borde superior).

![Pose con ArUco](../recursos/imgs/PF_pose_aruco.jpg)
*Figura 2. Cómo se obtiene la pose del carro con las esquinas del marcador (fuente: presentación "Visión 101: Aplicaciones proyecto").*

Además, el programa usa el tamaño real del marcador para medir **cuántos píxeles mide un centímetro**. Así todas las distancias del control se configuran en cm y sirven igual aunque la cámara esté a otra altura (por ejemplo, la cámara de la competencia):

$$
\text{px/cm} = \sqrt{\frac{\text{área del marcador en px}^2}{7.2 \times 7.2\ \text{cm}^2}}
$$

### 2. La pelota: segmentación por color (verde)

La pelota no lleva marcador, así que se detecta por color en el espacio **HSV**, que separa el color (H) del brillo (V) y aguanta mejor los cambios de luz.

```mermaid
flowchart LR
    A["Cuadro<br/>(BGR)"] --> B["Suavizado<br/>y HSV"]
    B --> C["Máscara verde<br/>inRange"]
    C --> D["Cierre<br/>(rellena huecos)"]
    D --> E["Apertura<br/>(quita ruido)"]
    E --> F["Contornos<br/>¿es redondo?"]
    F -- sí --> G["Centro (x, y)<br/>de la pelota"]
    F -- no --> H["Se descarta<br/>(se dibuja en gris)"]
```

Nuestro pipeline:

1. **Suavizado y HSV:** `GaussianBlur` de 5 × 5 y conversión con `cvtColor(..., COLOR_BGR2HSV)`.
2. **Máscara verde:** `inRange` con un solo rango (el verde no "da la vuelta" como el rojo).
3. **Limpieza morfológica:** primero un **cierre** para rellenar los huequitos (nuestra pelota estaba impresa en 3D y tenía huecos) y después una **apertura** para quitar puntos sueltos. Si se hace al revés, la apertura se come la red de plástico entre los huecos.
4. **Contornos y forma:** con `findContours` se buscan las manchas verdes y solo se acepta la que es **redonda**: se mide su circularidad (4π·área / perímetro²) y qué tanto llena su círculo mínimo. Así otras cosas verdes de la cancha no se confunden con la pelota.
5. **Centro:** con los momentos del contorno (`m10/m00`, `m01/m00`).

Para no ajustar los rangos a mano, el programa tiene **autocalibración**: con un clic izquierdo sobre la pelota mide su color, tamaño y forma y mueve los deslizadores solo. La calibración se guarda con la tecla `g` en `calibracion.json` y se carga sola al iniciar.

## Control: del error al movimiento

### Errores

![Errores](../recursos/imgs/PF_errores.jpg)
*Figura 3. Error de distancia y error de ángulo (fuente: presentación "Visión 101: Aplicaciones proyecto").*

Con la pose del carro \((x_c, y_c, \theta)\) y el punto objetivo \((x_o, y_o)\):

$$
e_{dist} = \sqrt{(x_o - x_c)^2 + (y_o - y_c)^2}
\qquad
e_{ang} = \operatorname{atan2}\big(\sin(\alpha - \theta),\ \cos(\alpha - \theta)\big),\quad \alpha = \operatorname{atan2}(y_o - y_c,\ x_o - x_c)
$$

El error de ángulo se normaliza a \([-\pi, \pi]\); si no, un error de 350° haría que el carro diera la vuelta larga en vez de girar 10° al otro lado.

### Dos PID y mezcla diferencial

Usamos dos PID independientes: uno de **giro** \(w\) (con `e_ang`) y uno de **avance** \(v\) (con `e_dist` en cm). Ambos miden el `dt` real con el reloj, tienen anti-windup (integral limitada) y salida limitada. Después se mezclan en la velocidad de cada rueda:

$$
\text{izq} = v - w \qquad \text{der} = v + w
$$

El carro no tiene dirección: lleva un motor por rueda y gira por la diferencia de velocidad entre ellas. Si las dos ruedas van igual, avanza recto; si una va más rápido, gira hacia el lado de la más lenta.

En cada cuadro, el control decide así (niveles N1 y N2):

```mermaid
flowchart TD
    A["Pose del carro y<br/>punto objetivo"] --> B["Calcular e_dist y e_ang"]
    B --> C{"¿Cerca del objetivo?<br/>(e_dist < UMBRAL_LLEGADA)"}
    C -- no --> D["w = PID giro(e_ang)<br/>v = PID avance(e_dist)<br/>v se reduce si está chueco"]
    C -- sí --> E{"¿De frente?<br/>(e_ang < ANG_LLEGADA)"}
    E -- no --> F["v = 0<br/>solo gira para alinearse"]
    E -- sí --> G{"¿Nivel?"}
    G -- N1 --> H["Alto: M,0,0"]
    G -- N2 --> I["Empuja a VEL_EMPUJE<br/>corrigiendo el giro"]
    D --> J["izq = v − w<br/>der = v + w"]
    F --> J
    I --> J
    J --> K["Enviar M,izq,der"]
    H --> K
```

Mejoras que le agregamos al control básico:

* **Llegar de frente:** solo se da por "llegado" si está cerca **y** apuntando al objetivo (error menor a `ANG_LLEGADA`). Lejos puede avanzar haciendo curva (hasta `ANG_PRIMERO_GIRA`), y conforme se acerca ese margen se va cerrando, para empujar con el centro del frente y no con una esquina.
* **Avance suave:** la velocidad de avance se reduce en proporción al error de ángulo; si está muy chueco, solo gira.
* **N2, empujar:** al llegar de frente a la pelota no se detiene, sigue avanzando a `VEL_EMPUJE` corrigiendo la dirección para no perderla.

### N3: estrategia para anotar

Para meter gol no basta con ir a la pelota: si se llega por el lado equivocado, se mete en la portería propia. Por eso el N3 calcula puntos auxiliares (se marca la portería con clic derecho):

* **A:** punto detrás de la pelota, en la línea pelota → portería.
* **W:** punto a un lado de la pelota, para rodearla si está en medio del camino a A.
* **E:** punto más allá de la pelota, en la línea a la portería; es hacia donde se empuja.

```mermaid
stateDiagram-v2
    [*] --> APROXIMAR
    APROXIMAR --> RODEAR: la pelota estorba el camino a A
    APROXIMAR --> EMPUJAR: cerca de A y alineado
    RODEAR --> IR_A: llegó a W
    IR_A --> EMPUJAR: cerca de A y alineado
    IR_A --> APROXIMAR: la pelota se movió al camino
    EMPUJAR --> APROXIMAR: perdió la línea (desvío > ANG_EMPUJE)
    EMPUJAR --> [*]: ¡gol! (pelota dentro de GOL_RADIO)
```

Para entrar a EMPUJAR se pide estar alineado con la mitad de `ANG_EMPUJE`, y para salir hay que desalinearse más que `ANG_EMPUJE` (histéresis), así el carro no titubea entre estados.

## Firmware del ESP32

El ESP32 corre el programa [`carro_futbol.ino`](https://github.com/Josepablo-png/Planeta-vegeta-/blob/main/ProyectoFinal/carro_futbol/carro_futbol.ino). Tiene dos modos que se eligen con una constante antes de subirlo: `MODO_AUTONOMO 1` (obedece a la laptop por **Bluetooth Classic**, el que usamos en el Proyecto Final) y `MODO_AUTONOMO 0` (control de Xbox por BLE, el del Proyecto 1). Los pines, el manejo de motores y el servo son los mismos en los dos modos.

En modo autónomo el carro **no piensa: solo obedece**. Se empareja en Windows con el nombre `CarroFutbol_ID3` y se usa el puerto COM saliente.

| Parte | Qué hace |
|---|---|
| Lectura de comandos | Lee línea por línea lo que llega por Bluetooth (y también por el Monitor Serie, para probar sin laptop). Acepta `M,izq,der`, `S` y `K`; cualquier otra cosa se ignora y no renueva el failsafe |
| Escalado | Convierte −255…255 en PWM útil: el 0 sigue siendo 0 y cualquier otro valor se estira entre `PWM_MINIMO` (110) y 255, porque por debajo de 110 los motores no arrancan |
| Rampa | La velocidad sube como máximo 15 unidades de PWM cada 10 ms; frenar es inmediato y, al cambiar de sentido, la rueda pasa primero por cero |
| **Failsafe** | Si pasan **500 ms** sin un comando válido, las dos ruedas se ponen en 0 (alto total) y el LED parpadea. Con comandos llegando, el LED queda fijo |
| Ajustes de cableado | `INTERCAMBIAR_MOTORES`, `INVERTIR_MOTOR_A` e `INVERTIR_MOTOR_B` corrigen en software qué salida del TB6612 es cada rueda y su sentido |
| Balance | `FACTOR_MOTOR_A = 0.90` baja un poco la rueda izquierda, que iba más rápido y hacía que el carro se fuera a la derecha |
| Freno | Con velocidad 0 ambos pines IN del driver van en alto (freno corto); el pin STBY se pone en HIGH al iniciar |
| Patada | `K` mueve el servo de 0° a 90° durante 120 ms y lo regresa, con 300 ms de recarga |
| Diagnóstico | Por el Monitor Serie (115200) describe en palabras cada movimiento ("AVANZA RECTO", "GIRA EN SU SITIO A LA DERECHA"…), avisa cuando la laptop se conecta o entra el failsafe, y al encender indica con el LED si el último reinicio fue por **bajo voltaje** |

### Conexiones

| Función | Pin del ESP32 | Pin del componente |
|---|---|---|
| PWM motor A | GPIO14 | PWMA (TB6612FNG) |
| Dirección motor A | GPIO27 / GPIO26 | AIN1 / AIN2 |
| Dirección motor B | GPIO25 / GPIO33 | BIN1 / BIN2 |
| PWM motor B | GPIO32 | PWMB |
| Standby del driver | GPIO4 | STBY |
| Señal del servo | GPIO13 | Señal (SG90) |
| LED indicador | GPIO2 | LED integrado |

## Seguridad

| Medida | Cómo funciona |
|---|---|
| Arranque en PARO | El programa inicia detenido; el carro solo se mueve al elegir un nivel |
| Paro desde la PC (R6) | `ESPACIO` pone el modo PARO y manda `S` |
| Comando en cada ciclo (R5) | Se manda `M,izq,der` en cada cuadro, aunque sea `M,0,0`; si pasan 500 ms sin comandos, el failsafe del ESP32 detiene el carro |
| Sin imagen | Si la cámara deja de mandar cuadros, se manda alto y se intenta reabrir la cámara |
| Sin marcador o sin pelota | Si no se ve el objetivo, la velocidad es 0 |
| Reconexión | Si el Bluetooth se cae y vuelve, el programa pasa a PARO por seguridad |
| Al salir | Siempre manda `S`: nunca se deja el carro andando |

## Parámetros (R8)

Todos los parámetros se ajustan en vivo con dos ventanas de deslizadores ("Controles: vision" y "Controles: control"). Estos son los valores con los que arranca el código:

| Parámetro | Valor |
|---|---|
| Diccionario / ID del carro / ID objetivo | `DICT_4X4_50` / 3 / 0 |
| Tamaño del marcador | 7.2 × 7.2 cm |
| HSV de la pelota verde | H 35–85, S ≥ 80, V ≥ 50 |
| Limpieza | Cierre 9 px, apertura 3 px, área mínima 150 px² |
| Forma de la pelota | Circularidad ≥ 0.75, relleno ≥ 0.70 |
| PID de giro | Kp = 120, Ki = 0, Kd = 8, límite 180 |
| PID de avance | Kp = 6.0 por cm, Ki = 0, Kd = 0, límite 200 |
| Umbral de llegada / aproximación | 15 cm / 18 cm |
| Distancia del punto A detrás de la pelota | 20 cm |
| Ángulos | Gira primero > 30°, llegar de frente < 8°, empuje 35° |
| Velocidad de empuje | 150 (de 255) |
| Signo de giro | −1 |
| Resolución de trabajo | 640 × 480 |

Los rangos HSV finales se calibraban con el clic sobre la pelota en cada lugar donde probábamos, porque cambian con la luz.

**FPS y latencia:** no los medimos. El programa sí muestra los FPS en pantalla y guarda un registro (`log.csv`) con tiempo, modo, errores, velocidades y FPS de cada ciclo, pero no hicimos las mediciones de latencia visual ni de retardo de comando que pedía la práctica.

## Pruebas

Las pruebas las hicimos usando **el celular como cámara con la app DroidCam**, conectado por Wi-Fi a la laptop. Para que el video no se atrasara, el programa lee la cámara en un hilo aparte y el control siempre usa el cuadro más reciente.

En el **torneo el carro no funcionó**, porque la conexión a internet del lugar no nos dejó mantener el enlace entre la cámara del celular y la laptop. Después **le mostramos el funcionamiento a la maestra** con nuestra propia conexión y el carro funcionó correctamente, **cumpliendo los niveles N1 (navegar), N2 (cazar la pelota) y N3 (anotar en portería vacía)**.

### Video de funcionamiento

<iframe width="315" height="560" src="https://www.youtube.com/embed/LCi0_zI_6mM" title="Proyecto Final: Carro Autónomo" frameborder="0" allow="accelerometer; autoplay; clipboard-write; encrypted-media; gyroscope; picture-in-picture" allowfullscreen></iframe>

[Ver el video en YouTube](https://www.youtube.com/shorts/LCi0_zI_6mM)

## Bitácora de fallas

| ¿Qué falló? | ¿Cómo lo encontramos? | ¿Cómo lo resolvimos? |
|---|---|---|
| La conexión entre la cámara y el carro era muy difícil de mantener | El video se trababa o se atrasaba y el Bluetooth se desconectaba mientras el carro navegaba | Hicimos que la cámara y el Bluetooth trabajaran en hilos aparte, que solo se mande el comando más nuevo, que el programa se reconecte solo y que al reconectar pase a PARO. Aun así, en el torneo la red no nos dejó conectar |
| El Bluetooth se atrasaba al mismo tiempo que el Wi-Fi de la cámara | Aparecían envíos lentos sin que el carro estuviera desconectado | Los envíos lentos se descartan en lugar de bloquear el programa; solo si pasan 3 s sin poder enviar se reconecta |
| Uno de los motores no respondía bien | El carro no avanzaba derecho y una rueda no reaccionaba a los comandos | Encontramos que, sin querer, habíamos soldado mal unos cables. Revisamos las conexiones y las volvimos a soldar |
| Al pedir la rueda izquierda se movía la derecha, y las dos giraban hacia atrás | Con un script de prueba mandamos comandos a cada rueda por separado | Lo corregimos en el firmware con `INTERCAMBIAR_MOTORES` e invirtiendo el sentido de los dos motores |
| Con `M,150,150` el carro se iba a la derecha | Probando el avance recto | La rueda izquierda iba más rápido: le bajamos la velocidad con `FACTOR_MOTOR_A = 0.90` |
| Con valores pequeños los motores no arrancaban | El PID mandaba velocidades bajas y el carro se quedaba quieto antes de llegar | El firmware estira cualquier valor distinto de 0 para que nunca baje de `PWM_MINIMO` (110) |
| La pelota impresa en 3D no se detectaba completa | En la ventana de la máscara la pelota salía en pedazos por sus huecos | Cambiamos el orden de la limpieza: primero cierre (rellenar) y luego apertura (quitar ruido), y agregamos el filtro de forma redonda |
| Otras cosas verdes se confundían con la pelota | Aparecían detecciones falsas en la cancha | Se acepta solo la mancha verde más grande que además sea redonda; las demás se dibujan en gris con su medida de forma |

## Requisitos vs resultados

| # | Requisito | ¿Se cumplió? |
|---|---|---|
| R1 | Detecta el marcador ArUco del equipo (posición y orientación) en video en vivo | Sí |
| R2 | El carro navega de forma autónoma a un objetivo y se detiene (N1) | Sí |
| R3 | Detecta la pelota por color (HSV); la pelota no lleva marcador | Sí |
| R4 | Cero intervención humana en modo autónomo | Sí, en la demostración con la maestra |
| R5 | Failsafe: sin comandos en ≤ 1 s, alto total | Sí: el ESP32 se detiene solo a los 500 ms sin comandos |
| R6 | Paro desde la PC con una tecla | Sí (`ESPACIO`) |
| R7 | Marcador plano y horizontal, ≥ 5 cm por lado, con borde blanco y el borde superior al frente | Sí (7.2 cm) |
| R8 | Parámetros documentados: ganancias PID, rangos HSV, FPS y latencia | Parcial: ganancias y HSV sí; FPS y latencia no se midieron |

## Código

* Código de la laptop: [`ProyectoFinal/proyecto_final.py`](https://github.com/Josepablo-png/Planeta-vegeta-/blob/main/ProyectoFinal/proyecto_final.py)
* Firmware del ESP32: [`ProyectoFinal/carro_futbol/carro_futbol.ino`](https://github.com/Josepablo-png/Planeta-vegeta-/blob/main/ProyectoFinal/carro_futbol/carro_futbol.ino)
* Instrucciones de uso: [`ProyectoFinal/README.md`](https://github.com/Josepablo-png/Planeta-vegeta-/blob/main/ProyectoFinal/README.md)

```bash
pip install opencv-contrib-python numpy pyserial
python proyecto_final.py --puerto COM5 --fuente 192.168.1.50   # IP que muestra DroidCam
```

| Tecla | Acción |
|---|---|
| `1` / `2` / `3` | Nivel N1 / N2 / N3 |
| `ESPACIO` | Paro |
| `k` | Patear |
| Clic derecho | Marcar la portería |
| Clic izquierdo sobre la pelota | Calibrar la pelota |
| `g` | Guardar calibración |
| `q` | Salir |

## Lecciones aprendidas

1. **La conexión es parte del sistema:** el mejor código no sirve si la cámara y el carro no se pueden comunicar. Hay que probar en las condiciones del lugar y tener un plan B (por ejemplo, una red propia o una cámara USB).
2. **Revisar las soldaduras antes de culpar al código:** una mala soldadura hizo que un motor no respondiera, y eso se veía como un problema de control.
3. **Medir mientras se prueba:** no registramos FPS ni latencia, y son datos que ayudan a entender por qué el carro oscila o reacciona tarde.

## Reflexiones individuales

### Daniel Alejandro Trejo Macías

Este proyecto me hizo ver la diferencia entre que algo funcione en la mesa y que funcione en la cancha. En el Proyecto 1 todo dependía de quien manejaba; aquí el carro tenía que decidir solo, y cada error se notaba de inmediato. Lo que más me costó fue entender cómo el error de ángulo se convierte en giro y por qué hay que normalizarlo; cuando lo vi en pantalla con la flecha del heading, por fin tuvo sentido. Me quedo con la frustración del torneo, porque sabíamos que el carro funcionaba y la conexión no nos dejó demostrarlo, pero también con la satisfacción de verlo funcionar frente a la maestra. Para la próxima llevaría siempre un plan B para la conexión.

### Carlos Mario Díaz Moscoso

Lo que más aprendí fue a no confiar en que el hardware está bien solo porque ya funcionó antes. Pasamos tiempo buscando el problema en el código cuando en realidad era una soldadura mal hecha que hacía que un motor no respondiera. También me gustó trabajar con la visión: ver la máscara de la pelota y ajustar los deslizadores hasta que solo quedara la pelota hizo que entendiera mucho mejor qué hace cada paso del pipeline. Si lo volviera a hacer, revisaría todas las conexiones antes de empezar a sintonizar y mediría la latencia desde el principio.

### Johan Mauricio Cerqueda Rojas

Este proyecto me enseñó lo importante que es la comunicación entre las partes de un sistema, y no solo entre nosotros como equipo. La cámara, la laptop y el carro tenían que hablar todo el tiempo, y cuando una conexión fallaba, todo lo demás dejaba de servir. Usar el celular con DroidCam fue una solución práctica para probar en cualquier lugar, pero también nos hizo depender de la red. Me quedo con haber entendido cómo funciona un lazo de control real: medir, calcular, actuar y volver a medir. Aunque en el torneo no salió, me siento contento de que al final el carro hiciera lo que tenía que hacer.

### Jose Pablo Sánchez Guerrero

Para mí lo más interesante fue ver cómo todo lo que vimos en el semestre se juntaba en un solo proyecto: el carro del Proyecto 1, el PID, la visión con OpenCV y el Bluetooth. Me tocó ver de cerca la parte del programa y aprendí que gran parte del trabajo no es hacer que el carro se mueva, sino que sea seguro: que arranque detenido, que se pare si se pierde la conexión y que nunca se quede andando solo. La experiencia del torneo fue difícil, porque el carro no funcionó por la conexión, pero cuando se lo mostramos a la maestra funcionó perfectamente, y eso me dejó tranquilo. Me llevo la lección de probar siempre en las condiciones reales antes del día importante.

### Abraham Ramírez García

Lo que más me sorprendió fue lo mucho que influye el ambiente en un sistema con cámara: la luz cambiaba los colores de la pelota y la red cambiaba si el carro podía o no recibir comandos. Por eso me pareció muy útil que el programa pudiera calibrar la pelota con un clic y guardar la calibración. También aprendí a trabajar con más paciencia, porque muchas veces el problema no estaba donde creíamos, como pasó con los cables mal soldados. Me hubiera gustado que en el torneo saliera bien, pero el proyecto me dejó claro cómo se integran la mecánica, la electrónica y la programación en un robot autónomo.

*Nota: se utilizó IA como apoyo para la estructura y redacción de este reporte. Las figuras 2 y 3 provienen de la presentación "Visión 101: Aplicaciones proyecto" de la materia.*
