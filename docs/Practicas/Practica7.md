# Práctica 7: Lazo abierto, lazo cerrado y control PID

## 1. Propósito de la práctica

En esta práctica comparamos dos formas de controlar un sistema:

* **Lazo abierto (Parte A):** programamos el carro para que hiciera siempre la misma secuencia por tiempos con PWM fijo y medimos qué tan distinto quedaba al cambiar el piso y la carga.
* **Lazo cerrado con PID (Parte B):** usamos la demo interactiva para ajustar las ganancias Kp, Ki y Kd y observamos cómo cambian el sobreimpulso, el tiempo de establecimiento y el error permanente.

!!! abstract "Idea principal"
    En el Proyecto 1 quien corregía al carro era el piloto. Si el propio sistema puede **medir** lo que pasa y **compararlo** con lo que se desea, puede corregirse solo. Eso es el control, y el PID es una de las formas más usadas de lograrlo.

## 2. Marco teórico

**Lazo abierto:** el controlador manda una acción sin medir el resultado. Es simple y no necesita sensor, pero si algo cambia (el piso, la carga, la batería), el resultado cambia y el sistema no se entera. Esos cambios se llaman **perturbaciones**.

**Lazo cerrado:** un sensor mide la salida y la compara con la referencia. La diferencia es el **error** (valor deseado − valor medido), y con él el controlador corrige.

| | Lazo abierto | Lazo cerrado |
|---|---|---|
| ¿Mide la salida? | No | Sí |
| ¿Corrige perturbaciones? | No | Sí |
| Riesgo | Resultado impredecible si algo cambia | Oscilaciones si está mal ajustado |

El **controlador PID** decide cuánto corregir sumando tres componentes:

$$
u = K_p \cdot e \;+\; K_i \int e\,dt \;+\; K_d \frac{de}{dt}
$$

- **Kp (Proporcional):** responde al error actual. Al aumentarlo, el sistema reacciona más rápido, aunque puede oscilar más.
- **Ki (Integral):** acumula el error a lo largo del tiempo y ayuda a eliminar el error permanente.
- **Kd (Derivativo):** mira qué tan rápido cambia el error; reduce el sobreimpulso y estabiliza la respuesta.

Para evaluar la respuesta se usan tres métricas: el **sobreimpulso** (cuánto se pasa de la referencia, en %), el **tiempo de establecimiento** (cuánto tarda en quedar dentro de ±5 % de la referencia) y el **error permanente** (la diferencia final con la referencia).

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

## 8. Video de la práctica

<iframe width="315" height="560" src="https://www.youtube.com/embed/yJoOEo70V0Q" title="Práctica 7: Lazo abierto y lazo cerrado" frameborder="0" allow="accelerometer; autoplay; clipboard-write; encrypted-media; gyroscope; picture-in-picture" allowfullscreen></iframe>

[Ver el video en YouTube](https://www.youtube.com/shorts/yJoOEo70V0Q)

## 9. Conclusión

La Parte A mostró el principal problema del lazo abierto: con la misma secuencia, el carro terminó hasta 10.2 cm más corto solo por cambiar el piso y el peso, porque no tenía forma de medir y corregir. La Parte B mostró cómo el lazo cerrado con PID sí puede corregir, pero que sus ganancias se tienen que ajustar con cuidado. Al reducir Kp de 5 a 3, manteniendo Ki y Kd iguales, conseguimos una respuesta más controlada, con menos sobreimpulso, menos oscilaciones y un error permanente menor. Ajustar un PID es encontrar el equilibrio entre rapidez, estabilidad y precisión.
