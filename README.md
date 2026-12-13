# SharkCut

Editor de video para Windows, gratuito y de código abierto, pensado para creadores de
contenido: editar VODs largos de stream y sacar de ellos clips y shorts.

**[Descargar SharkCut](https://kyosharkcode.github.io/SharkCut/)** ·
[Todas las versiones](https://github.com/KyoSharkCode/SharkCut/releases) ·
[Reportar un error o proponer una idea](https://github.com/KyoSharkCode/SharkCut/issues)

<!-- Capturas: cuando las haya, añadirlas aquí (por ejemplo, docs/capturas/*.png). -->

## Qué hace

- **Hecho para VODs largos.** Proyectos de horas con fluidez: proxies para la vista
  previa, una línea de tiempo que no se atasca con miles de cortes y edición con rizo
  (Q/W, eliminar con rizo, cerrar huecos).
- **Shorts en vertical.** Lienzos 16:9, 9:16 y 1:1, varias secuencias por proyecto y
  reencuadre directamente en el visor.
- **Subtítulos automáticos.** Transcripción en tu equipo, sin subir tu audio a ningún
  sitio (el motor se descarga una sola vez), división en subtítulos a tu gusto, estilos y
  archivos `.srt`.
- **Transiciones con sonido.** Fundidos de entrada y salida, zoom, giro, paneo, temblor y
  más, como clips que afectan a todo lo que tienen debajo o pegadas a tus clips, con su
  efecto de sonido.
- **Efectos y keyframes.** Pantalla verde, desenfoque, esquinas redondeadas, sombra y
  resplandor; posición, escala, rotación, opacidad y efectos animables con curvas.
- **Velocidad de los clips.** Acelera o ralentiza de 0,1× a 10×, o estira un clip con
  Ctrl + arrastrar su borde.
- **Punto de anclaje.** Pega un texto o una imagen a algo que se mueve en el video y lo
  sigue solo.
- **A tu manera.** En español o en inglés, atajos de teclado personalizables y pistas de
  la altura que quieras.
- **Rápido por la GPU.** Decodifica y exporta con la tarjeta gráfica (NVIDIA), en H.264 o
  H.265.
- **Edición no destructiva.** Tus archivos originales nunca se modifican.

## Requisitos e instalación

Windows 10 u 11 de 64 bits; recomendado, una tarjeta gráfica NVIDIA para decodificar y
exportar por la GPU (sin ella funciona por el procesador, más lento). Descarga
`SharkCut-X.Y.Z-Setup.exe` desde la [página de descarga](https://kyosharkcode.github.io/SharkCut/)
y ejecútalo; no pide permisos de administrador. También hay una versión portable en
`.zip`. Si Windows avisa («Windows protegió tu PC»), pulsa
**Más información → Ejecutar de todas formas**: aún no tiene firma digital.

SharkCut queda en la carpeta **SharkApps** del menú Inicio, busca actualizaciones al
abrirse y te las ofrece (se puede desactivar en la pestaña Proyectos). También puedes
instalarla, junto a las demás apps Shark, con
[SharkTools](https://kyosharkcode.github.io/SharkTools/).

## ¿Quién es KyoSumi?

Soy Kyo Sumi, una tiburoncita VTuber 🦈 que hace directos en Twitch y Kick como KyoSumiVT,
además de videos para YouTube y TikTok. En mis streams hay de todo: League of Legends,
Zenless Zone Zero, partidas multijugador con la comunidad y los lanzamientos del momento.

Fuera de cámara creo videojuegos y herramientas. Casi todas mis apps nacieron de algo que yo
misma necesitaba como creadora de contenido y que no encontraba como quería, así que me puse
a hacerlas. No soy desarrolladora: las ideo, las diseño y las pruebo, y están hechas con
inteligencia artificial, con la ayuda de Zoe (Claude, de Anthropic). Así nació SharkTools,
una familia de apps creadas con cariño para que crear sea más fácil, más rápido y más
divertido.

Cada app se puede descargar por separado o todas juntas en la suite SharkTools. El código es
abierto: puedes revisarlo y, si algo falla, contármelo en un *issue*. Si quieres saludarme,
me encuentras en directo como KyoSumiVT. ¡Bienvenid@ a la manada! 💙

## Privacidad

SharkCut no recoge datos: no hay cuentas, publicidad ni telemetría. Solo se conecta a
internet para buscar actualizaciones en GitHub y para descargar una vez el motor de
subtítulos. Ver [PRIVACIDAD.md](PRIVACIDAD.md).

## Desarrollo

- Plan del proyecto: [docs/PLAN.md](docs/PLAN.md) · hoja de ruta: [docs/ROADMAP.md](docs/ROADMAP.md)
- Preparar el PC para compilarlo: [docs/SETUP-WINDOWS.md](docs/SETUP-WINDOWS.md)
- Instrucciones para las sesiones de desarrollo: [CLAUDE.md](CLAUDE.md)
- Firma del código: [docs/FIRMA.md](docs/FIRMA.md)
- No se aceptan contribuciones de código, pero los reportes y las ideas ayudan muchísimo:
  ver [CONTRIBUTING.md](CONTRIBUTING.md).

```bash
cmake --preset windows-debug
```

```bash
cmake --build --preset windows-debug
```

```bash
ctest --preset windows-debug
```

### Publicar una versión

1. Sube la versión en `CMakeLists.txt` (`project(... VERSION X.Y.Z)`) y escribe
   `docs/novedades/X.Y.Z.md`.
2. Crea la etiqueta `vX.Y.Z`. La integración continua compila, crea el instalador y el
   `.zip` y publica la versión en GitHub Releases.

## Licencia

SharkCut es software libre bajo la licencia GPL 3.0 (ver [LICENSE](LICENSE)). Las
licencias de los componentes que usa y dónde está su código fuente están en
[licenses/LEEME.md](licenses/LEEME.md).

El nombre «SharkCut», el logotipo y el icono **no** están cubiertos por la GPL. Si
repartes una versión modificada, ponle otro nombre y otro icono. Ver
[MARCA.md](MARCA.md).

---

© 2026 KyoSumiVT
