# Práctica 7: Lazo abierto, lazo cerrado y control PID

## 1. Propósito de la práctica

En esta práctica comparamos dos formas de controlar un sistema:

* **Lazo abierto (Parte A):** programamos el carro para que hiciera siempre la misma secuencia por tiempos con PWM fijo y medimos qué tan distinto quedaba al cambiar el piso y la carga.
* **Lazo cerrado con PID (Parte B):** usamos la demo interactiva para ajustar las ganancias Kp, Ki y Kd y observamos cómo cambian el sobreimpulso, el tiempo de establecimiento y el error permanente.

!!! abstract "Idea principal"
    En el Proyecto 1 quien corregía al carro era el piloto. Si el propio sistema puede **medir** lo que pasa y **compararlo** con lo que se desea, puede corregirse solo. Eso es el control, y el PID es una de las formas más usadas de lograrlo.

## 2. Marco teórico

### ¿Qué es controlar?

Controlar es lograr que un sistema se comporte como queremos, aunque cambien las condiciones a su alrededor. Todo sistema de control tiene cuatro elementos:

| Elemento | Qué es | Ejemplo: cruise control de un auto |
|---|---|---|
| Referencia (setpoint) | El valor deseado | Velocidad deseada |
| Sensor | Mide lo que realmente pasa | Velocímetro |
| Controlador | Decide cuánto actuar | Computadora del auto |
| Actuador | Ejecuta la acción | Acelerador y motor |

$$
\text{error} = \text{valor deseado} - \text{valor medido}
$$

Por ejemplo, si se desea 100 y se mide 90, el error es 10.

### Lazo abierto

El controlador manda una acción **sin medir el resultado**: ejecuta la "receta" y confía en que salga bien. Es como caminar 10 pasos en línea recta con los ojos cerrados.

```mermaid
flowchart LR
    A["Referencia"] --> B["Controlador"] --> C["Actuador"] --> D["Salida"]
```

Ejemplos: un tostador de tiempo fijo, un riego por temporizador, o el carro haciendo una secuencia por tiempos con PWM fijo.

### Perturbaciones

Una perturbación es cualquier cambio que afecta al sistema sin que nadie lo haya pedido. En lazo abierto el controlador no se entera y no puede compensarla.

| Perturbación | Qué cambia | Efecto en el carro |
|---|---|---|
| Tipo de piso | La fricción con las ruedas | En piso liso avanza más; en piso rugoso avanza menos |
| Nivel de batería | El voltaje de los motores | Con batería baja, el mismo PWM da menos velocidad |
| Carga | El peso que mueve el carro | Con más peso acelera más lento y se detiene en otro punto |

Además, dos motores nunca son idénticos: aun en las mismas condiciones, uno gira un poco más rápido y el carro se desvía.

### Lazo cerrado

Un **sensor mide la salida** y la regresa para compararla con la referencia (retroalimentación). Con esa comparación se calcula el error y el controlador corrige. Es como caminar hacia una marca con los ojos abiertos: los ojos son el sensor, el cerebro el controlador y las piernas el actuador.

```mermaid
flowchart LR
    A["Referencia"] --> B(("Comparador<br/>ref − medida"))
    B -- "error" --> C["Controlador"] --> D["Actuador"] --> E["Salida"]
    E --> F["Sensor"]
    F -- "medida" --> B
```

| | Lazo abierto | Lazo cerrado |
|---|---|---|
| ¿Mide la salida? | No | Sí |
| ¿Corrige perturbaciones? | No | Sí |
| ¿Requiere sensor? | No | Sí |
| Complejidad | Baja | Mayor |
| Riesgo | Resultado impredecible si algo cambia | Oscilaciones si está mal ajustado |

### Controlador PID

El PID decide **cuánto corregir** a partir del error. Su salida es la suma de tres componentes:

$$
u = K_p \cdot e \;+\; K_i \int e\,dt \;+\; K_d \frac{de}{dt}
$$

donde \(u\) es lo que se manda al actuador (por ejemplo, un valor de PWM).

| Componente | Mira… | Aporta… | Si se exagera… | Analogía |
|---|---|---|---|---|
| **P** (proporcional) | El presente: el error de ahora | Rapidez, reacción directa | Oscilaciones o inestabilidad | El volante: más desviación, más giro |
| **I** (integral) | El pasado: el error acumulado | Elimina el error permanente | Sobreimpulso y *windup* | Viento lateral: seguir corrigiendo hasta llegar |
| **D** (derivativa) | El futuro: hacia dónde va el error | Suaviza y frena | Respuesta nerviosa por el ruido | Semáforo: frenar antes de llegar |

!!! warning "Windup"
    Si el actuador ya está al máximo, la integral sigue acumulando error. Al llegar a la meta, ese acumulado tarda en "descargarse" y el sistema se pasa. Se evita limitando el valor máximo de la integral (**anti-windup**).

Combinaciones comunes: **P** reacciona rápido pero deja error permanente; **PI** elimina ese error a costa de más sobreimpulso; **PID** además amortigua las oscilaciones.

### Métricas de la respuesta a un escalón

Un **escalón** es un cambio repentino de la referencia, por ejemplo de 0 a 1. Es la forma estándar de evaluar un controlador.

| Métrica | Qué mide | Se busca |
|---|---|---|
| Sobreimpulso | Cuánto se pasa la salida de la referencia, en %. Si la referencia es 1 y el máximo es 1.2, es 20 % | Bajo |
| Tiempo de establecimiento | Cuánto tarda la salida en quedar dentro de una banda de **±5 %** alrededor de la referencia sin volver a salir | Corto |
| Error permanente | Diferencia entre la referencia y el valor donde se estabiliza la salida | Cercano a cero |

### Sintonía: una perilla a la vez

La receta para ajustar las ganancias es **P → D → I**, cambiando una sola a la vez:

1. **Solo P:** con Ki = 0 y Kd = 0, subir Kp hasta que reaccione rápido sin oscilar demasiado.
2. **Agregar D:** subir Kd hasta que se amortigüen las oscilaciones.
3. **Agregar I:** subir Ki poco a poco hasta que desaparezca el error permanente.
4. **Probar y registrar:** medir las tres métricas y anotar cada intento.

| Si se observa… | Ajuste |
|---|---|
| Respuesta lenta | Subir Kp |
| Oscila demasiado | Bajar Kp o subir Kd |
| Se queda por debajo de la referencia | Subir Ki, poco a poco |
| Sobreimpulso grande | Bajar Ki o subir Kd |
| Respuesta nerviosa | Bajar Kd |

### PID en código

En un microcontrolador, el PID se calcula en cada ciclo midiendo el tiempo `dt` que pasó desde el ciclo anterior:

```cpp
float kp = 3.0, ki = 1.0, kd = 1.0;
float integral = 0, errorAnterior = 0;
unsigned long tAnterior = 0;

float calcularPID(float referencia, float medida) {
  unsigned long ahora = millis();
  float dt = (ahora - tAnterior) / 1000.0;      // segundos
  tAnterior = ahora;
  if (dt <= 0) dt = 0.001;

  float error = referencia - medida;
  integral += error * dt;
  integral = constrain(integral, -100, 100);    // anti-windup
  float derivada = (error - errorAnterior) / dt;
  errorAnterior = error;

  float u = kp * error + ki * integral + kd * derivada;
  return constrain(u, 0, 255);                  // rango real del PWM
}
```

Tres cuidados: limitar la integral (anti-windup), limitar la salida al rango del actuador y empezar con ganancias pequeñas.

## 3. Procedimiento

### Parte A: lazo abierto con el carro

1. Programamos el carro con una secuencia por tiempos y PWM fijo, la misma para todas las pruebas.
2. Hicimos la primera medición en el piso del salón, sin peso, como referencia.
3. Repetimos la misma secuencia cambiando el tipo de piso y agregando peso al carro.
4. En cada prueba medimos en centímetros dónde terminaba el carro y lo registramos.

### Parte B: lazo cerrado con la demo

1. Iniciamos la simulación con una referencia de 1 (un escalón de 0 a 1).
2. Establecimos las primeras ganancias: Kp = 5, Ki = 1 y Kd = 1.
3. Registramos el sobreimpulso, el tiempo de establecimiento y el error permanente.
4. En el segundo intento bajamos Kp de 5 a 3, manteniendo Ki y Kd iguales.
5. Comparamos ambos intentos y elegimos los parámetros finales.

## 4. Tablas de resultados

### Parte A: lazo abierto

| Medición | Condición | Peso | Medición (cm) | Diferencia vs. salón |
|:---:|---|---|:---:|:---:|
| 1 | Piso del salón (referencia) | Sin peso | 51.5 | — |
| 2 | Alfombra rugosa | Sin peso | 45.6 | −5.9 cm (−11.5 %) |
| 3 | Metal rugoso | Con peso | 42.5 | −9.0 cm (−17.5 %) |
| 4 | Piso de cemento | Doble de peso | 41.3 | −10.2 cm (−19.8 %) |

```mermaid
xychart-beta
    title "Misma secuencia, distinto resultado"
    x-axis ["Salón", "Alfombra", "Metal + peso", "Cemento + doble peso"]
    y-axis "Medición (cm)" 0 --> 60
    bar [51.5, 45.6, 42.5, 41.3]
```

### Parte B: lazo cerrado (demo PID)

| Intento | Kp | Ki | Kd | Sobreimpulso (%) | Tiempo de establecimiento (s) | Error permanente | Observación |
|:---:|:---:|:---:|:---:|:---:|:---:|:---:|---|
| 1 | 5 | 1 | 1 | 27.04 | 8.03 | 0.006245 | Rápida al inicio, pero se pasó hasta ≈ 1.27 y osciló varias veces |
| 2 | 3 | 1 | 1 | 15.42 | 7.10 | 0.001662 | Más controlada, menos oscilaciones y más cerca de 1 |

![Respuesta del intento 1](../recursos/imgs/onda1.jpg){loading=lazy}
*Figura 1. Respuesta del intento 1 (Kp = 5, Ki = 1, Kd = 1).*

![Respuesta del intento 2](../recursos/imgs/Onda2.jpg){loading=lazy}
*Figura 2. Respuesta del intento 2 (Kp = 3, Ki = 1, Kd = 1).*

## 5. Análisis de resultados

### Parte A

Con **exactamente la misma secuencia**, el carro no terminó en el mismo lugar. Conforme aumentó la fricción del piso y el peso, el resultado bajó de 51.5 cm a 41.3 cm, una diferencia de **10.2 cm (casi 20 %)**. La alfombra rugosa por sí sola ya redujo la medición 5.9 cm, y al agregar peso la diferencia siguió creciendo.

Esto confirma lo que se vio en la teoría: en lazo abierto el carro no mide lo que pasa, así que no puede compensar las perturbaciones. El mismo comando no garantiza el mismo resultado.

### Parte B

Al bajar Kp de 5 a 3:

| Métrica | Intento 1 | Intento 2 | Cambio |
|---|:---:|:---:|:---:|
| Sobreimpulso | 27.04 % | 15.42 % | −11.62 puntos |
| Tiempo de establecimiento | 8.03 s | 7.10 s | −0.93 s |
| Error permanente | 0.006245 | 0.001662 | ≈ 3.8 veces menor |

Las tres métricas mejoraron. Esto demuestra que una ganancia proporcional más alta no siempre es mejor: hace que el sistema reaccione más fuerte, pero también que se pase de la referencia y oscile más.

## 6. Observaciones

**Parte A.** En la alfombra y en el metal rugoso las ruedas tenían más fricción, y con peso el carro arrancaba más lento. Como no había ningún sensor, el carro seguía la secuencia igual sin darse cuenta de que estaba quedando en otro lugar.

**Intento 1.** La respuesta fue rápida al principio, pero presentó un sobreimpulso elevado, llegando aproximadamente a 1.27 cuando el valor deseado era 1. Después tuvo varias oscilaciones antes de estabilizarse.

**Intento 2.** Al reducir Kp la respuesta fue más controlada. El sobreimpulso fue menor, las oscilaciones disminuyeron y la gráfica se estabilizó más cerca del valor deseado y en menos tiempo.

## 7. Parámetros finales

!!! success "Elegimos Kp = 3, Ki = 1, Kd = 1"
    Fue el mejor de los dos intentos en las tres métricas: menor sobreimpulso (15.42 %), menor tiempo de establecimiento (7.1 s) y menor error permanente (0.001662). Aún se podría mejorar, por ejemplo subiendo un poco Kd para reducir más el sobreimpulso, siguiendo la receta de sintonía.

## 8. Conclusión

La Parte A mostró el principal problema del lazo abierto: con la misma secuencia, el carro terminó hasta 10.2 cm más corto solo por cambiar el piso y el peso, porque no tenía forma de medir y corregir. La Parte B mostró cómo el lazo cerrado con PID sí puede corregir, pero que sus ganancias se tienen que ajustar con cuidado. Al reducir Kp de 5 a 3, manteniendo Ki y Kd iguales, conseguimos una respuesta más controlada, con menos sobreimpulso, menos oscilaciones y un error permanente menor. Ajustar un PID es encontrar el equilibrio entre rapidez, estabilidad y precisión.
