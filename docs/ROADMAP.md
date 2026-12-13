# Hoja de ruta de SharkCut

Qué trae cada versión, qué viene después y qué queda pendiente. Sale del feedback de la fase
de pruebas ([FEEDBACK.md](feedback/FEEDBACK.md)), organizado en
[PLAN-MEJORA.md](feedback/PLAN-MEJORA.md), donde está el detalle de cada punto (su código,
p. ej. M19, lleva a él).

Las próximas versiones salen de dos o tres puntos cada una; la siguiente es la 0.2.1. Lo
que aún no tiene versión («Más adelante») puede cambiar de orden con el feedback nuevo. La página de descarga lo muestra en `web/roadmap.html`: al cambiar este archivo,
actualizar también esa página.

Última actualización: 2026-12-13.

---

## Próximas versiones

### 0.2.1 · Familia SharkTools: la primera versión oficial
| Punto | Qué trae | Tamaño |
|-------|----------|--------|
| M43 | SharkCut en español e inglés (la app, el instalador y la web), con «Ajustes» para elegir el idioma. | Grande |
| M44 | Igual que el resto de apps Shark: carpeta «SharkApps» en el menú Inicio, interfaz pulida con el tema de la familia y documentos al día. Deja de ser acceso anticipado. | Medio |

### 0.2.2 · Propiedades a fondo
| Punto | Qué trae | Tamaño |
|-------|----------|--------|
| M14 | Propiedades con una pestaña por cada efecto del clip (va primero: las máscaras usan su pestaña). | Medio |
| M15 | Línea de tiempo de keyframes dentro de Propiedades, con zoom. | Grande |
| M16 | Máscaras con formas simples (rectángulo, elipse…). | Medio–grande |

### 0.2.3 · Velocidad a fondo
| Punto | Qué trae | Tamaño |
|-------|----------|--------|
| M30 | Rampas de velocidad (normal → lenta → normal). | Grande |
| M31 | Congelar un fotograma. | Medio |
| M32 | Opción para conservar el tono del sonido al cambiar la velocidad. | Medio |

### 0.2.4 · Transiciones con dirección
| Punto | Qué trae | Tamaño |
|-------|----------|--------|
| M33 | Pan en las cuatro direcciones. | Pequeño |
| M34 | Entrada y salida también para Zoom, Rotate, Shake y las demás. | Medio |

### 0.2.5 · Transiciones nuevas
| Punto | Qué trae | Tamaño |
|-------|----------|--------|
| M35 | Glitch, Spin, Whip y Slide, con sus sonidos. | Grande |

### 0.2.6 · Herramientas para VODs
| Punto | Qué trae | Tamaño |
|-------|----------|--------|
| M36 | Detectar silencios y quitarlos de una vez. | Grande |
| M37 | Marcadores automáticos en los momentos destacados. | Medio |

### 0.2.7 · Audio
| Punto | Qué trae | Tamaño |
|-------|----------|--------|
| M38 | Fundidos de entrada y salida del audio de un clip. | Pequeño |
| M39 | Keyframes de volumen. | Medio |
| M40 | Efectos de sonido nuevos: Riser, Glitch y Transición musical. | Medio |

### 0.2.8 · Color
| Punto | Qué trae | Tamaño |
|-------|----------|--------|
| M41 | LUTs básicas. | Medio |
| M42 | Brillo, contraste y saturación. | Pequeño |

### 0.2.9 · Tu espacio de trabajo
| Punto | Qué trae | Tamaño |
|-------|----------|--------|
| B1 | Paneles que se pueden mover y cambiar de tamaño, con diseños guardados. | Grande |
| B2 | Carpetas vinculadas que se comparten entre proyectos. | Medio |

### 0.3.0 · Bienvenida
| Punto | Qué trae | Tamaño |
|-------|----------|--------|
| B4 | Tutorial dentro de la app. | Grande |
| B3 | Descargas opcionales en el instalador (como el modelo de subtítulos). | Medio |

---

## Más adelante

Cambios grandes o comodidades que pueden esperar.

| Punto | Qué trae | Tamaño |
|-------|----------|--------|
| B6 | Más idiomas: japonés, alemán, coreano y chino, uno a uno. | Grande |

---

## Versiones publicadas

### 0.2.0 · 2026-11-30
- Logo nuevo: la aleta de tiburón entre olas (M8).
- Cabezal con forma de aleta (M13).
- Atajos de teclado personalizables (M18).
- Velocidad de los clips, de 0,1× a 10×, también con Ctrl + arrastrar el borde (M29).

### 0.1.9 · 2026-11-30
- Fade de entrada, de salida y de corte, como clip o pegado a los clips (M1).
- Altura de las pistas ajustable (M17).
- Guía de unión al arrastrar: clips borde con borde y transiciones centradas (M27).
- Línea amarilla entre dos keyframes iguales (M28).

### 0.1.8 · 2026-10-31
- Cambiar el lienzo y los fps de una secuencia ya creada, con ajustes guardados (M2).
- Resolución de la vista previa: completa, 1/2 o 1/4 (M5).
- Caché de medios en una carpeta común, con opción para vaciarla (M11).
- Sin «Sin título» de más al crear un proyecto (M24).
- La línea de tiempo se desplaza sola al arrastrar hasta su borde (M25).
- Ondas listas al importar (M26).

### 0.1.7 · 2026-10-28
- Editor de texto: textos libres en la línea de tiempo, con su estilo, keyframes y
  efectos. Pestaña nueva «Texto» (M21).
- Pistas de audio por separado de las grabaciones que guardan varias, como los MKV de OBS
  (M4).
- En un corte ya no aparece un instante el clip anterior (A18), y la imagen ya no se queda
  quieta al repetir desde un punto ya visto (A20).
- Registro más claro: tildes en Windows, sin los avisos de FFmpeg ni la falsa alarma de
  audio al final (A19).

### 0.1.6 · 2026-10-28
- Efecto de tinte de color y selector de color completo en todas las muestras (M3).
- Colores sólidos desde Medios, con clic derecho en un hueco (M22).
- Vista previa más fiable: clips que no aparecían y archivos de audio que se abrían tarde
  (A17).
- Girar 90° con un botón y ajustarse solo al lienzo (M23).

### 0.1.5 · 2026-10-27
- Los sonidos de SharkCut van a su carpeta de Medios, «Recursos de SharkCut» (M19).
- Medios se abre con miniaturas y recuerda la vista elegida (M20).
- Cortar subtítulos con la cuchilla y alargarlos desde el borde, también pegados (A15).
- Rastro en el registro de los clips que no aparecen o se congelan al reproducir (A16).

### 0.1.4 · 2026-10-26
- El cabezal llega hasta el final exacto de la secuencia (A14).
- Un clic en la flecha de una transición la pone en el cabezal, con su sonido (M12).
- «Preparar para» YouTube o TikTok en Exportar (M6).
- Apartado «Hardware y codificadores»: GPU, decodificación y codificador en uso (M7).
- Ondas de audio unas 4 veces más rápidas (A6).

### 0.1.3 · 2026-10-26
- Escuchar los efectos de sonido antes de usarlos (A7).
- Doble clic en un hueco de Medios para importar (M10).
- Botones de zoom arriba a la derecha (M9).
- Atajos de teclado a la vista en las ayudas de los botones (A4).
- Punto de anclaje explicado (A8) y aviso de descarga del modelo de subtítulos solo si
  hace falta (A9).
- Alt + rueda para desplazarse entre pistas (A5).

### 0.1.2 · 2026-10-25
- Arrastrar un medio recién importado (A12).
- Cortar durante la reproducción sin tirones (A10).
- Seleccionar clips muy cortos con la línea de tiempo alejada (A11).
- La línea de tiempo sigue al cabezal al saltar entre cortes (A13).
- Pantalla «Acerca de».

### 0.1.1 · 2026-10-22
- Imágenes PNG y JPG en la línea de tiempo (A1).
- Las transiciones y su sonido se mueven juntos (A2).
- Botón «Proxies» más claro (A3).

### 0.1.0 · 2026-10-21
- Primera versión de acceso anticipado.

---

## Cómo se mantiene

- Al decidir la versión de un punto, se apunta aquí, en su «Para:» de PLAN-MEJORA.md y en
  `web/roadmap.html` (con textos para el público, sin los códigos).
- Al terminarlo, se marca como hecho en PLAN-MEJORA.md y FEEDBACK.md; al publicar la
  versión, sus puntos pasan a «Versiones publicadas».
- El feedback nuevo entra primero en FEEDBACK.md y después aquí, cuando tiene prioridad.
