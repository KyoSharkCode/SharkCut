# Política de privacidad de SharkCut

<!-- The same text as web/privacidad.html: change both at once. -->

*Última actualización: 13 de diciembre de 2026*

**En resumen:** SharkCut no recoge datos tuyos. No tiene cuentas, publicidad,
estadísticas de uso ni telemetría. Tus videos, proyectos y registros se quedan en tu
equipo.

## Lo que SharkCut no hace

- No envía tus videos, audios, imágenes, proyectos ni subtítulos a ningún sitio. La
  edición, la exportación y la transcripción de subtítulos se hacen en tu equipo.
- No recoge estadísticas de uso, informes de fallos ni identificadores de tu equipo.
- No usa cookies, publicidad ni servicios de análisis.

## Cuándo se conecta a internet

SharkCut solo se conecta en estos casos:

1. **Buscar actualizaciones.** Al abrirse, pregunta a GitHub (`api.github.com`) cuál es
   la última versión publicada. Puedes desactivarlo en la pestaña Proyectos («Buscar al
   abrir SharkCut») y buscarlas a mano con «Buscar actualizaciones». Si aceptas una
   actualización, el instalador se descarga de GitHub.
2. **Descargar el modelo de subtítulos.** La primera vez que creas subtítulos
   automáticos, SharkCut descarga el modelo de reconocimiento de voz de Hugging Face
   (`huggingface.co`). Solo se descarga el modelo: tu audio no sale de tu equipo.
3. **Abrir enlaces.** Si pulsas un enlace (GitHub, la página de SharkCut, las
   licencias…), se abre en tu navegador.

En esas conexiones, GitHub y Hugging Face reciben lo que recibe cualquier página web que
visitas: tu dirección IP y datos técnicos de la petición (en la búsqueda de
actualizaciones, también la versión de SharkCut que usas). Lo que hagan con esos datos
se rige por sus propias políticas de privacidad:

- GitHub: <https://docs.github.com/es/site-policy/privacy-policies/github-general-privacy-statement>
- Hugging Face: <https://huggingface.co/privacy>

## Lo que se guarda en tu equipo

- **Registros de cada sesión** (las últimas 8) y, si SharkCut se cierra por un fallo, un
  volcado del fallo (`ultimo-cierre.dmp`), en la carpeta de datos de la app. Sirven para
  investigar errores y **nunca se envían solos**: solo los recibe alguien si tú decides
  mandarlos (por ejemplo, adjuntándolos a un *issue* de GitHub). Pueden incluir las rutas
  de los archivos que abriste.
- **Copias de recuperación** de los proyectos sin guardar, los ajustes de la app (como el
  idioma y tus atajos de teclado) y la lista de proyectos recientes.
- **La caché de medios** (proxies y ondas de audio), común a todos tus proyectos. Por
  defecto va en la carpeta de caché de tu usuario; puedes verla, cambiarla de sitio o
  vaciarla en Ajustes → Caché de medios.

Para borrarlo todo, vacía la caché de medios, desinstala SharkCut y borra su carpeta de
datos (`%APPDATA%\KyoSumiVT\SharkCut`).

## La página de descarga

La página de descarga (<https://kyosharkcode.github.io/SharkCut/>) está alojada en GitHub
Pages, consulta la última versión a GitHub y carga sus tipografías de Google Fonts. No
usa cookies ni estadísticas propias, y no guarda el idioma que eliges.

## Cambios y contacto

Si esta política cambia, se actualizará aquí y en la página de descarga, con su fecha.
Para cualquier duda, abre un *issue* en
<https://github.com/KyoSharkCode/SharkCut/issues>.

---

## In English

*Last updated: December 13, 2026*

**In short:** SharkCut does not collect any data about you. It has no accounts, ads,
usage statistics or telemetry. Your videos, projects and logs stay on your computer.

### What SharkCut does not do

- It does not send your videos, audio, images, projects or subtitles anywhere. Editing,
  exporting and transcribing subtitles all happen on your computer.
- It does not collect usage statistics, crash reports or identifiers of your computer.
- It does not use cookies, ads or analytics services.

### When it connects to the internet

SharkCut only connects in these cases:

1. **Checking for updates.** When it opens, it asks GitHub (`api.github.com`) which is
   the latest published version. You can turn this off in the Projects tab (“Check when
   SharkCut opens”) and check by hand with “Check for updates”. If you accept an update,
   the installer is downloaded from GitHub.
2. **Downloading the subtitle model.** The first time you create automatic subtitles,
   SharkCut downloads the speech recognition model from Hugging Face (`huggingface.co`).
   Only the model is downloaded: your audio never leaves your computer.
3. **Opening links.** If you click a link (GitHub, the SharkCut page, the licenses…), it
   opens in your browser.

In those connections, GitHub and Hugging Face receive what any website you visit
receives: your IP address and technical details of the request (when checking for
updates, also the version of SharkCut you use). What they do with that data is governed
by their own privacy policies:

- GitHub: <https://docs.github.com/en/site-policy/privacy-policies/github-general-privacy-statement>
- Hugging Face: <https://huggingface.co/privacy>

### What is kept on your computer

- **Logs of each session** (the last 8) and, if SharkCut closes because of a crash, a
  crash dump (`ultimo-cierre.dmp`), in the app's data folder. They help investigate
  errors and **are never sent by themselves**: someone only gets them if you decide to
  send them (for example, by attaching them to a GitHub *issue*). They may include the
  paths of the files you opened.
- **Recovery copies** of unsaved projects, the app's settings (such as the language and
  your keyboard shortcuts) and the list of recent projects.
- **The media cache** (proxies and audio waveforms), shared by all your projects. By
  default it lives in your user's cache folder; you can see it, move it or empty it in
  Settings → Media cache.

To delete everything, empty the media cache, uninstall SharkCut and delete its data
folder (`%APPDATA%\KyoSumiVT\SharkCut`).

### The download page

The download page (<https://kyosharkcode.github.io/SharkCut/>) is hosted on GitHub Pages,
asks GitHub for the latest version and loads its fonts from Google Fonts. It uses no
cookies or statistics of its own, and it does not store the language you choose.

### Changes and contact

If this policy changes, it will be updated here and on the download page, with its date.
For any question, open an *issue* at <https://github.com/KyoSharkCode/SharkCut/issues>.
