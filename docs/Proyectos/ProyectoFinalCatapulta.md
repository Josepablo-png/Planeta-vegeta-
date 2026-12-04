# Proyecto Final: Catapulta
**Institución:** Universidad Iberoamericana Puebla (Ibero Puebla)  
**Materia:** Proyecto de Ingeniería  
**Alumno:** Carlos Mario Díaz Moscoso  
**Profesor:** Oliver Ochoa García  
**Ubicación:** Fab Lab Puebla  
**Fecha:** Diciembre de 2026

## 1. Introducción

El proyecto final consistió en diseñar y construir una catapulta capaz de lanzar un objeto a la mayor distancia posible, con un mínimo requerido de 12 metros. El trabajo se hizo en equipo junto con los compañeros del repositorio del curso, y cada integrante construyó y probó su propia versión.

Como punto de partida tomamos la catapulta que diseñó primero nuestro compañero **Roberto**. A partir de su diseño hicimos algunas modificaciones para adaptarlo a los materiales que teníamos disponibles y para mejorar el giro del brazo de lanzamiento.

## 2. Objetivo

Construir una catapulta funcional que superara los 12 metros de alcance, reutilizando un diseño base en SolidWorks y combinándolo con materiales de bajo costo.

## 3. Diseño base

Del diseño de Roberto en SolidWorks se tomaron dos piezas principales:

* **La base:** estructura sobre la que se monta todo el mecanismo.
* **El cucharón:** brazo que sostiene el proyectil y que gira para lanzarlo.

Ambas piezas se fabricaron con impresión 3D a partir del modelo original, sin cambios importantes en su geometría. La base es una estructura triangular con huecos que la hacen ligera sin perder rigidez, y el cucharón es una barra con un recipiente semiesférico en un extremo y perforaciones para el eje de giro.

![Base en SolidWorks](../recursos/imgs/catapulta_base_sw.png)

*Figura 1. Base de la catapulta modelada en SolidWorks.*

![Cucharón en SolidWorks](../recursos/imgs/catapulta_cucharon_sw.png)

*Figura 2. Cucharón modelado en SolidWorks.*

## 4. Modificaciones

Sobre el diseño base hicimos los siguientes cambios:

* **Rodamiento:** se agregó un rodamiento en el eje del cucharón para que girara con menos fricción. Así el brazo pierde menos energía al soltarse y el lanzamiento es más suave y constante.
* **Base de madera:** la catapulta se montó sobre una base de madera, que le da peso y estabilidad y evita que se mueva o se levante al momento del disparo.
* **Piezas de metal reutilizadas:** el resto de la estructura se armó con piezas de metal desechadas que encontramos en la universidad. Esto redujo el costo del proyecto y aportó más rigidez que una pieza impresa.
* **Ligas de lanzamiento:** las ligas se colocaron alrededor de la estructura de la catapulta. Al tensarlas almacenan energía elástica, que se libera al soltar el cucharón y se transforma en el movimiento del proyectil.
* **Amortiguación:** también usamos ligas como amortiguador para el golpe del cucharón al final de su recorrido. Así el impacto no se transmite directo a la estructura impresa y se reduce el riesgo de que se agriete o se rompa con los disparos.
* **Seguro:** el seguro que detiene el cucharón antes del disparo lo hicimos con un perfil de aluminio relleno de madera, atravesado por un clavo. La madera le da firmeza al perfil y el clavo funciona como pasador para trabar y liberar el cucharón.

![Catapulta terminada](../recursos/imgs/catapulta_final.png)

*Figura 3. Catapulta terminada, con el cucharón, el rodamiento y la estructura impresa en 3D.*

## 5. Funcionamiento

El funcionamiento es sencillo: al jalar el cucharón hacia atrás, las ligas se estiran y acumulan energía. Al soltarlo, esa energía se libera de golpe y el cucharón gira sobre el rodamiento hasta topar, lanzando el proyectil hacia adelante.

Al terminar su recorrido, el cucharón golpea contra las ligas de amortiguación, que absorben parte del impacto y protegen la estructura.

Mientras más se tensan las ligas, más energía se almacena y mayor es el alcance. Por eso la cantidad de ligas y la forma de colocarlas influyen directamente en la distancia del tiro.

## 6. Pruebas y resultados

Se hicieron varios lanzamientos ajustando la tensión de las ligas. El **alcance máximo fue de 17 metros**, con lo que se superó el mínimo de 12 metros que pedía el proyecto.

| Concepto | Distancia |
|---|---|
| Mínimo requerido | 12 m |
| Alcance máximo logrado | **17 m** |

El rodamiento ayudó a que el cucharón girara de forma más libre, y la base de madera mantuvo la catapulta firme durante los disparos. Comparada con la catapulta original de Roberto, nuestra versión alcanzó menos distancia, pero cumplió el objetivo usando principalmente materiales reutilizados.

## 7. Escaneo 3D del equipo

Como parte del proyecto, el equipo también escaneó en 3D los rostros de sus integrantes. A cada escaneo se le agregó un cuerpo y las figuras se imprimieron en 3D.

![Figuras del equipo impresas en 3D](../recursos/imgs/catapulta_figuras_equipo.png)

*Figura 4. Figuras del equipo obtenidas a partir del escaneo 3D.*

## 8. Archivos

* [Base (SolidWorks)](../recursos/archivos/catapulta_base.SLDPRT)
* [Cucharón (SolidWorks)](../recursos/archivos/catapulta_cucharon.SLDPRT)
* [Base (STL)](../recursos/archivos/catapulta_base.STL)
* [Cucharón (STL)](../recursos/archivos/catapulta_cucharon.STL)

## 9. Conclusiones

El proyecto mostró que no siempre es necesario diseñar todo desde cero: partir de un diseño que ya funcionaba, como la catapulta de Roberto, nos permitió enfocarnos en mejorarlo y adaptarlo. Agregar un rodamiento fue un cambio pequeño, pero ayudó a reducir la fricción en el giro del cucharón, y las ligas de amortiguación protegieron la estructura de los golpes repetidos.

También aprendimos que se pueden obtener buenos resultados con materiales reutilizados. Las piezas de metal desechadas, la base de madera y el seguro hecho con un perfil de aluminio, madera y un clavo dieron firmeza a la catapulta, y el alcance de 17 metros superó el objetivo del proyecto. Por último, comprobamos que la tensión de las ligas es el factor que más influye en la distancia del lanzamiento.
