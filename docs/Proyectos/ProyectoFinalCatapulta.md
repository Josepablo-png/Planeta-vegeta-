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

Mi catapulta quedó un poco distinta a la de los "A's", porque a mí me pidieron que el cucharón se moviera sobre un **rodamiento**. Ese cambio obligó a adaptar la forma en que el brazo se une a la base y cómo gira durante el disparo.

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

## 4. Impresión 3D

La mayor parte de la catapulta se fabricó con impresión 3D. Como la estructura recibe golpes fuertes en cada disparo y está sometida a la tensión constante de las ligas, las piezas no se podían imprimir con la configuración normal. En el laminador se ajustó lo siguiente:

* **Mucho relleno:** se usó un porcentaje de relleno alto para que las piezas fueran más sólidas y no se deformaran con la tensión.
* **Capas extra:** se aumentó el número de perímetros y de capas superiores e inferiores. Las paredes más gruesas son las que más ayudan a resistir los impactos, porque ahí se concentran los esfuerzos.
* **Orientación de las piezas:** cada pieza se colocó de forma que las capas quedaran en la dirección más resistente al esfuerzo, ya que una pieza impresa suele romperse entre capas.

Durante este proceso aprendí mucho sobre **Prusa**, tanto de sus impresoras como de PrusaSlicer: cómo configurar el relleno, los perímetros y los soportes, cómo orientar las piezas y cómo preparar un modelo para que salga bien a la primera. Fue una de las partes del proyecto que más me dejó.

## 5. Modificaciones

Sobre el diseño base hicimos los siguientes cambios:

* **Rodamiento:** a diferencia de las catapultas de los "A's", en la mía se agregó un rodamiento en el eje del cucharón para que girara con menos fricción. Así el brazo pierde menos energía al soltarse y el lanzamiento es más suave y constante.
* **Base de madera:** la catapulta se montó sobre una base de madera, que le da peso y estabilidad y evita que se mueva o se levante al momento del disparo.
* **Piezas de metal reutilizadas:** el resto de la estructura se armó con piezas de metal desechadas que encontramos en la universidad. Esto redujo el costo del proyecto y aportó más rigidez que una pieza impresa.
* **Ligas de lanzamiento:** las ligas se colocaron alrededor de la estructura de la catapulta. Al tensarlas almacenan energía elástica, que se libera al soltar el cucharón y se transforma en el movimiento del proyectil.
* **Amortiguación:** también usamos ligas como amortiguador para el golpe del cucharón al final de su recorrido. Así el impacto no se transmite directo a la estructura impresa y se reduce el riesgo de que se agriete o se rompa con los disparos.
* **Seguro:** el seguro que detiene el cucharón antes del disparo lo hicimos con un perfil de aluminio relleno de madera, atravesado por un clavo. La madera le da firmeza al perfil y el clavo funciona como pasador para trabar y liberar el cucharón.

![Catapulta terminada](../recursos/imgs/catapulta_final.png)

*Figura 3. Catapulta terminada, con el cucharón, el rodamiento y la estructura impresa en 3D.*

## 6. Funcionamiento

El funcionamiento es sencillo: al jalar el cucharón hacia atrás, las ligas se estiran y acumulan energía. Al soltarlo, esa energía se libera de golpe y el cucharón gira sobre el rodamiento hasta topar, lanzando el proyectil hacia adelante.

Al terminar su recorrido, el cucharón golpea contra las ligas de amortiguación, que absorben parte del impacto y protegen la estructura.

Mientras más se tensan las ligas, más energía se almacena y mayor es el alcance. Por eso la cantidad de ligas y la forma de colocarlas influyen directamente en la distancia del tiro.

## 7. Pruebas y resultados

Se hicieron varios lanzamientos ajustando la tensión de las ligas. El **alcance máximo fue de 17 metros**, con lo que se superó el mínimo de 12 metros que pedía el proyecto.

| Concepto | Distancia |
|---|---|
| Mínimo requerido | 12 m |
| Alcance máximo logrado | **17 m** |

El rodamiento ayudó a que el cucharón girara de forma más libre, y la base de madera mantuvo la catapulta firme durante los disparos. Comparada con la catapulta original de Roberto, nuestra versión alcanzó menos distancia, pero cumplió el objetivo usando principalmente materiales reutilizados.

## 8. Escaneo 3D del equipo

Como parte del proyecto, el equipo también escaneó en 3D los rostros de sus integrantes para convertirlos en figuras impresas. El proceso tuvo varias etapas:

### Captura

Para escanear las caras usamos **Creality Scan** junto con el escáner de Creality. La persona se queda quieta mientras el escáner se mueve lentamente a su alrededor, capturando la cara desde distintos ángulos. Es importante mantener una distancia constante y no moverse rápido, porque si el software pierde el seguimiento el escaneo se desalinea.

### Reconstrucción

Al terminar la captura, Creality Scan une todas las tomas en una sola nube de puntos y a partir de ella genera una malla, es decir, la superficie 3D formada por triángulos. En esta etapa se eliminan los puntos que no forman parte de la cara, como el fondo o los hombros, y se recorta el modelo para quedarse solo con la cabeza.

### Limpieza de la malla

El escaneo casi nunca sale perfecto. Quedan huecos en las zonas que el escáner no alcanza a ver bien, como debajo de la barbilla, detrás de las orejas o en el cabello. Una malla con huecos no se puede imprimir, así que hay que cerrarlos y revisar que el modelo quede como un sólido completo. Esta fue la parte que más trabajo requirió.

### Cuerpo e impresión

Con la cabeza ya limpia, se le agregó un cuerpo para formar la figura completa. Después se preparó en PrusaSlicer, donde se escaló, se orientó y se generaron los soportes necesarios, y finalmente se imprimió en 3D.

![Figuras del equipo impresas en 3D](../recursos/imgs/catapulta_figuras_equipo.png)

*Figura 4. Figuras del equipo obtenidas a partir del escaneo 3D.*

## 9. Archivos

* [Base (SolidWorks)](../recursos/archivos/catapulta_base.SLDPRT)
* [Cucharón (SolidWorks)](../recursos/archivos/catapulta_cucharon.SLDPRT)
* [Base (STL)](../recursos/archivos/catapulta_base.STL)
* [Cucharón (STL)](../recursos/archivos/catapulta_cucharon.STL)

## 10. Conclusiones

El proyecto mostró que no siempre es necesario diseñar todo desde cero: partir de un diseño que ya funcionaba, como la catapulta de Roberto, nos permitió enfocarnos en mejorarlo y adaptarlo. Agregar un rodamiento fue un cambio pequeño, pero ayudó a reducir la fricción en el giro del cucharón, y las ligas de amortiguación protegieron la estructura de los golpes repetidos.

También aprendimos que se pueden obtener buenos resultados con materiales reutilizados. Las piezas de metal desechadas, la base de madera y el seguro hecho con un perfil de aluminio, madera y un clavo dieron firmeza a la catapulta, y el alcance de 17 metros superó el objetivo del proyecto. Además, comprobamos que la tensión de las ligas es el factor que más influye en la distancia del lanzamiento.

En lo personal, el proyecto me ayudó a entender mejor la impresión 3D. Aprendí que el relleno, los perímetros y la orientación cambian por completo la resistencia de una pieza, y aprendí a usar mejor las herramientas de Prusa. El escaneo 3D también me mostró que obtener un modelo imprimible a partir de una persona real requiere mucho trabajo de reconstrucción y limpieza, no solo capturar la imagen.
