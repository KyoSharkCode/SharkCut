#pragma once

// Operaciones de edición de la línea de tiempo.
//
// Cada operación modifica el proyecto recibido y devuelve si cambió algo; si no
// hay nada que hacer, lo deja intacto. No registran deshacer: eso lo hace History,
// que aplica la operación sobre una copia (ver history.h).
//
// Reglas comunes:
// - Los clips enlazados (video + audio del mismo tramo) se editan siempre juntos.
// - Colocar o mover un clip sobrescribe lo que hubiera debajo (modo "sobrescribir"):
//   los clips tapados se recortan, se parten o se quitan.
//   Si un clip enlazado queda tapado solo en una de sus pistas, deja de estar enlazado.
// - Quitar o mover un clip deja un hueco; no se desplaza el resto. Las operaciones
//   "con rizo" (rippleTrim*, rippleDelete, closeGap) sí cierran el hueco.
// - Las pistas bloqueadas no cambian: sus clips no se mueven, recortan, dividen ni
//   quitan, y no se puede colocar nada en ellas.

#include "core/captions.h"
#include "core/project.h"

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace sharkcut {

// Añade un medio a la biblioteca y devuelve su nuevo identificador.
ObjectId addMedia(Project& project, MediaItem item);

// Quita un medio de la biblioteca y todos sus clips de la línea de tiempo.
bool removeMedia(Project& project, ObjectId media);

// --- Pistas ---

// Añade una pista encima de las de video (V3 sobre V2…) o debajo de las de audio.
// Devuelve su índice en project.tracks.
std::size_t addTrack(Project& project, TrackKind kind);

// Quita la pista y sus clips. Siempre queda al menos una pista de cada tipo.
bool removeTrack(Project& project, std::size_t track);

bool setTrackHidden(Project& project, std::size_t track, bool hidden); // solo video
bool setTrackMuted(Project& project, std::size_t track, bool muted);   // solo audio
bool setTrackLocked(Project& project, std::size_t track, bool locked);
// Alto de la pista en la línea de tiempo, limitado a [kMinTrackHeight, kMaxTrackHeight].
bool setTrackHeight(Project& project, std::size_t track, int height);
// Suma `delta` px al alto de todas las pistas de video y audio (cada una con su límite).
bool resizeAllTracks(Project& project, int delta);

// --- Clips ---

// Pistas donde se coloca un medio: números dentro de cada tipo (0 = V1 o A1). Las que
// falten se crean.
struct PlaceTarget {
    std::size_t video = 0;
    std::size_t audio = 0;
};

// Coloca el tramo [in, in + length) del medio a partir del fotograma `start`.
// El tramo se limita a la duración del medio. Crea un clip de video y otro de audio
// (enlazados) según lo que tenga el medio. Devuelve el clip de video (o el de audio
// si el medio no tiene video o su pista está bloqueada); 0 si no se colocó nada.
ObjectId placeClip(Project& project, ObjectId media, std::int64_t start, std::int64_t in,
                   std::int64_t length, PlaceTarget target = {});

// Coloca el medio entero a partir de `start`.
ObjectId placeClip(Project& project, ObjectId media, std::int64_t start, PlaceTarget target = {});

// --- Copiar y pegar ---

// Clips copiados, con su pista (tipo y número dentro del tipo: 0 = V1 o A1) y su inicio
// relativo al del primero. Lleva también los medios que usan (para pegar en otro
// proyecto o secuencia).
struct ClipboardClip {
    TrackKind kind = TrackKind::Video;
    std::size_t trackNumber = 0;
    Clip clip; // clip.start: desde el inicio de lo copiado
};
struct Clipboard {
    std::vector<ClipboardClip> clips;
    std::vector<MediaItem> media;
    std::int64_t length = 0; // de lo copiado, en fotogramas
    bool empty() const { return clips.empty(); }
};

// Copia los clips (y sus enlazados), con su transformación, efectos, keyframes y volumen.
Clipboard copyClips(const Project& project, const std::vector<ObjectId>& clips);

// Pega lo copiado a partir del fotograma `at`, en las mismas pistas (se crean las que
// falten), sobrescribiendo lo que haya. Los medios que el proyecto no tenga (por su ruta)
// se añaden. No se pega nada en pistas bloqueadas. Devuelve los clips nuevos.
std::vector<ObjectId> pasteClips(Project& project, const Clipboard& clipboard, std::int64_t at);

// --- Transiciones como clips ---

// Inicio de una transición-clip de `duration` fotogramas con su punto medio en `center`
// (su mitad, durationFrames / 2, como el golpe de su sonido). Nunca antes del 0.
std::int64_t effectStartCenteredAt(std::int64_t center, std::int64_t duration);

// Pone una transición-clip (ver Clip::effect) de params.durationFrames fotogramas a partir
// de `start`, en la pista de video `track` o, si ahí hay clips en ese tramo, en la
// primera de encima que esté libre (o en una nueva). Nunca tapa clips. Devuelve su id.
ObjectId placeEffect(Project& project, std::size_t track, std::int64_t start,
                     TransitionParams params);

// Cambia la transición del clip (tipo, intensidad, desenfoque, curva, duración). Con
// otra duración, el clip vuelve a mostrar el efecto entero desde su inicio (hasta donde
// quepa antes del clip siguiente).
bool setClipEffect(Project& project, ObjectId clip, TransitionParams params);

// Texto nuevo de `length` fotogramas a partir de `start`, en la pista de video `track` o
// en la primera de encima libre en ese tramo (o en una nueva). Devuelve su id.
ObjectId placeText(Project& project, std::size_t track, std::int64_t start, std::int64_t length,
                   TextClip text);
// Cambia el contenido o el estilo de un texto.
bool setClipText(Project& project, ObjectId clip, TextClip text);

// Parte en dos los clips que contienen el fotograma `frame` (sin contar su primer
// fotograma). Con `clips` vacío parte todas las pistas; si no, solo esos clips (y
// sus enlazados).
bool splitAt(Project& project, std::int64_t frame, const std::vector<ObjectId>& clips = {});

// Quita los clips (y sus enlazados) dejando un hueco.
bool removeClips(Project& project, const std::vector<ObjectId>& clips);

// Recorta el inicio del clip para que empiece en `start`, conservando el resto
// del tramo. limitTrimStart() da el valor que se aplicaría: sin pasar del inicio
// del medio, sin pisar el clip anterior y dejando al menos un fotograma.
std::int64_t limitTrimStart(const Project& project, ObjectId clip, std::int64_t start);
bool trimStart(Project& project, ObjectId clip, std::int64_t start);

// Recorta el final del clip para que termine en `end` (primer fotograma excluido).
// limitTrimEnd(): sin pasar del final del medio ni pisar el clip siguiente.
std::int64_t limitTrimEnd(const Project& project, ObjectId clip, std::int64_t end);
bool trimEnd(Project& project, ObjectId clip, std::int64_t end);

// Velocidad de un clip con medio (no una imagen fija) y su enlazado: el mismo tramo del
// medio en más o menos tiempo, desde el mismo inicio (de kMinSpeed a kMaxSpeed). Con
// `ripple` (el imán encendido), lo que empieza después de su final, en todas las pistas sin
// bloquear, y los marcadores y subtítulos, se desplazan con él; si al acortarse el hueco
// tiene algo de otra pista, se queda el hueco. Sin `ripple` no se mueve nada más: al
// alargarse llega como mucho al clip siguiente (y se ve menos del medio).
bool setClipSpeed(Project& project, ObjectId clip, Speed speed, bool ripple);

// Estirar (Ctrl + arrastrar un borde): el mismo tramo del medio en el tiempo que va hasta
// `frame` desde el otro borde, que no se mueve; cambia la velocidad. limitStretch() da el
// borde posible (de 0,1× a 10×, sin pisar el clip de al lado).
std::int64_t limitStretch(const Project& project, ObjectId clip, bool atStart, std::int64_t frame);
bool stretchClip(Project& project, ObjectId clip, bool atStart, std::int64_t frame);

// Desplaza los clips (y sus enlazados) `delta` fotogramas y, los de tipo `shiftKind`,
// `trackShift` pistas (+1 = una pista más arriba en video, más abajo en audio),
// sobrescribiendo lo que haya en el destino. Los enlazados del otro tipo se quedan en
// su pista. limitMove() da el desplazamiento aplicable (nada antes del 0) y
// limitTrackShift() el cambio de pista posible (a pistas que existen y no están
// bloqueadas).
std::int64_t limitMove(const Project& project, const std::vector<ObjectId>& clips,
                       std::int64_t delta);
int limitTrackShift(const Project& project, const std::vector<ObjectId>& clips, TrackKind shiftKind,
                    int trackShift);
bool moveClips(Project& project, const std::vector<ObjectId>& clips, std::int64_t delta,
               int trackShift = 0, TrackKind shiftKind = TrackKind::Video);

// Guía de unión (mientras se arrastra): los fotogramas donde lo que se mueve queda borde
// con borde con otro clip de cualquier pista, para dibujar ahí una línea. `edges` son los
// bordes de lo que se mueve, ya en su sitio nuevo; `doubledCenters`, el doble del centro
// de cada transición-clip que se mueve (2·inicio + duración, sin decimales), que cuenta si
// queda a menos de medio fotograma de un borde (con una duración impar no puede caer
// exacto). `exclude`: los clips que se mueven. Ordenados y sin repetir.
std::vector<std::int64_t> joinFrames(const Project& project,
                                     const std::vector<std::int64_t>& edges,
                                     const std::vector<std::int64_t>& doubledCenters,
                                     const std::vector<ObjectId>& exclude);

// Posición, escala, opacidad y recorte de un clip de video (valores fuera de rango
// se ajustan con clampTransform).
ClipTransform clampTransform(ClipTransform transform);
bool setClipTransform(Project& project, ObjectId clip, const ClipTransform& transform);

// --- Keyframes (clips de video de pistas sin bloquear) -------------------------------
// `frame` es siempre un fotograma de la línea de tiempo; el keyframe se guarda en la
// posición del medio que se ve ahí (Clip::mediaFrameAt).

// Aplica la transformación que se quiere ver en `frame`: las propiedades animadas que
// cambian reciben (o actualizan) un keyframe ahí; las demás cambian su valor fijo. Es lo
// que hace cualquier cambio desde Propiedades o el visor.
bool setClipTransformAt(Project& project, ObjectId clip, const ClipTransform& transform,
                        std::int64_t frame);
// Empezar a animar la propiedad (un keyframe en `frame` con el valor que tiene ahí) o dejar
// de animarla (se queda fija con el valor que tenía en `frame`).
bool setPropertyAnimated(Project& project, ObjectId clip, AnimProperty property, bool animated,
                         std::int64_t frame);
// Crea o cambia el keyframe de la propiedad en `frame` (la propiedad pasa a estar animada).
bool setKeyframe(Project& project, ObjectId clip, AnimProperty property, std::int64_t frame,
                 double value);
// Quita el keyframe en `frame`; si era el último, la propiedad se queda fija con su valor.
bool removeKeyframe(Project& project, ObjectId clip, AnimProperty property, std::int64_t frame);
// Curva (hasta el siguiente) de los keyframes que hay en `frame`, de todas las propiedades.
bool setKeyframeEasing(Project& project, ObjectId clip, std::int64_t frame, Easing easing);
// Mueve los keyframes de `from` a `to` (todas las propiedades). Los que chocarían con
// otro que ya está en `to` no se mueven.
bool moveKeyframes(Project& project, ObjectId clip, std::int64_t from, std::int64_t to);
// Sustituye toda la animación del clip (p. ej. quitarla al restablecer, o un ajuste guardado).
bool setClipAnimation(Project& project, ObjectId clip, const ClipAnimation& animation);

// Volumen de un clip de audio, en dB (entre kMinVolumeDb y kMaxVolumeDb).
bool setClipVolume(Project& project, ObjectId clip, double volumeDb);

// Cambia el lienzo y los fps de la secuencia. Con otros fps, todos los tiempos (clips, su
// tramo en el medio, keyframes, transiciones, subtítulos y marcadores) se pasan a los
// nuevos fotogramas manteniendo los mismos segundos; los bordes que coincidían siguen
// coincidiendo. Las posiciones en píxeles no cambian. Deja de adoptar el lienzo y los
// fps del primer clip. false si no cambia nada o los valores no valen.
bool setSequenceSettings(Project& project, int width, int height, FrameRate rate);

// Pista de audio del archivo que suena en un clip de audio (−1 = la principal).
bool setClipAudioStream(Project& project, ObjectId clip, int stream);
// Archivo con varias pistas de audio (MKV de OBS): el clip de audio se queda con la que
// suena (`main` si era la principal) y cada una de las demás va a un clip igual (mismo
// tramo y volumen, sin enlace) en la primera pista de audio libre de debajo, o en una
// nueva. `streams` es cuántas tiene el archivo. Devuelve los clips nuevos.
std::vector<ObjectId> separateAudioStreams(Project& project, ObjectId clip, int streams, int main);

// Separa los clips de sus enlazados: a partir de ahí se editan por separado.
bool unlinkClips(Project& project, const std::vector<ObjectId>& clips);

// Enlaza una transición-clip con un clip de audio (su efecto de sonido): se mueven, se
// copian y se quitan juntos, pero cada uno conserva su tramo al recortarlo. Deshace los
// enlaces que tuvieran antes. false si no es esa pareja o alguno está bloqueado.
bool linkEffectSound(Project& project, ObjectId effect, ObjectId sound);

// --- Edición con rizo ---
//
// Con "bloqueo de sincronización": al cerrar un hueco se desplaza todo
// lo que hay después en todas las pistas no bloqueadas (así el audio y la facecam siguen
// sincronizados con el video). Las bloqueadas no se mueven. Los marcadores también se
// desplazan.

// Bordes de clip (inicios y finales) de las pistas no bloqueadas más cercanos a `frame`:
// el último antes (0 si no hay) y el primero después (nada si no hay).
std::int64_t previousEdit(const Project& project, std::int64_t frame);
std::optional<std::int64_t> nextEdit(const Project& project, std::int64_t frame);

// Quita el tramo [from, to) de todas las pistas no bloqueadas (partiendo los clips que lo
// cruzan) y trae todo lo posterior `to - from` fotogramas hacia atrás.
bool extractRange(Project& project, std::int64_t from, std::int64_t to);

// Q: quita desde el borde anterior hasta el cabezal y cierra el hueco.
// W: quita desde el cabezal hasta el borde siguiente y cierra el hueco.
bool rippleTrimPrevious(Project& project, std::int64_t frame);
bool rippleTrimNext(Project& project, std::int64_t frame);

enum class RippleResult {
    Nothing, // no había nada que hacer
    Closed,  // hecho, con el hueco cerrado
    Blocked, // (eliminar con rizo) se quitaron los clips, pero algún hueco no se pudo
             // cerrar porque otras pistas tienen clips en ese tramo
};

// Quita los clips (y sus enlazados) y cierra los huecos que dejan, si en ese tramo no
// queda nada en ninguna pista no bloqueada.
RippleResult rippleDelete(Project& project, const std::vector<ObjectId>& clips);

// Hueco de la pista que contiene `frame`: entre el clip anterior (o el 0) y el
// siguiente. Nada si ahí hay un clip o si después no hay ninguno.
struct Gap {
    std::int64_t start = 0;
    std::int64_t end = 0;
};
std::optional<Gap> gapAt(const Project& project, std::size_t track, std::int64_t frame);

// Cierra el hueco de la pista en `frame` (Blocked si otras pistas tienen clips en él).
RippleResult closeGap(Project& project, std::size_t track, std::int64_t frame);

// --- Marcadores ---

// Añade un marcador en `frame` (0 si ya hay uno ahí). Devuelve su id.
ObjectId addMarker(Project& project, std::int64_t frame, std::string name = {});
bool removeMarker(Project& project, ObjectId marker);
bool renameMarker(Project& project, ObjectId marker, std::string name);
bool moveMarker(Project& project, ObjectId marker, std::int64_t frame);

// --- Transiciones ---
//
// Una transición vive en el corte entre dos clips seguidos de una pista de video. Si
// una edición separa los clips (mover, recortar, quitar…), la transición desaparece; si
// parte el clip saliente, pasa a su parte derecha. Su efecto de sonido es un clip de
// audio normal (se puede mover, cambiar de volumen o quitar).

// Lo que puede durar la transición a cada lado del corte: sin salirse de los clips ni
// pisar la transición del otro extremo de cada uno.
struct TransitionLimits {
    std::int64_t maxBefore = 0;
    std::int64_t maxAfter = 0;
};
TransitionLimits transitionLimits(const Project& project, ObjectId transition);

// Pone una transición en el corte de la pista `track` que está en el fotograma `cut`
// (donde termina un clip y empieza el siguiente), centrada y con la duración
// `params.durationFrames` limitada a lo que cabe. Si ya había una en ese corte, cambia
// sus parámetros y conserva su sonido. Devuelve su id, o 0 si ahí no hay corte (o la
// pista está bloqueada).
ObjectId addTransition(Project& project, std::size_t track, std::int64_t cut,
                       const TransitionParams& params);

// Pega una transición al inicio (variante In, entrada) o al final (Out, salida) del clip,
// hacia dentro de él (params.durationFrames, limitado a lo que cabe). Solo tipos con
// variantes (hasVariants) y clips que leen un medio de una pista de video sin bloquear. Si
// ese borde ya tenía una, la sustituye y conserva su sonido. Devuelve su id, o 0.
ObjectId attachTransition(Project& project, ObjectId clip, TransitionVariant variant,
                          const TransitionParams& params);

// Cambia la variante de una transición de los clips: a entrada o salida, se queda pegada
// al clip que la lleva (de una de corte, B o A); a corte, va al corte de su borde (si hay
// un clip pegado al otro lado). Conserva la duración en lo que quepa.
bool setTransitionVariant(Project& project, ObjectId transition, TransitionVariant variant);

// Quita la transición y, con `withSound`, también su efecto de sonido.
bool removeTransition(Project& project, ObjectId transition, bool withSound = true);

// Tipo, intensidad, desenfoque y curva (la duración se cambia con setTransitionLength).
bool setTransitionParams(Project& project, ObjectId transition, const TransitionParams& params);

// Fotogramas antes y después del corte (limitados por transitionLimits; en total, al
// menos 2).
bool setTransitionLength(Project& project, ObjectId transition, std::int64_t before,
                         std::int64_t after);

// Coloca un efecto de sonido (medio de audio) con su golpe (`hitFrames` desde su inicio)
// en el fotograma `hit`, en la primera pista de audio libre en ese tramo (o en una nueva
// debajo), con `volumeDb`. Devuelve el clip de audio, o 0.
ObjectId placeSoundHit(Project& project, ObjectId soundMedia, std::int64_t hit,
                       std::int64_t hitFrames, double volumeDb);

// Coloca el sonido `soundMedia` con su golpe (`hitFrames` desde su inicio) en el corte
// de la transición, en la primera pista de audio libre en ese tramo (o en una nueva), y
// lo empareja con la transición (quitando el anterior). Devuelve el clip, o 0.
ObjectId placeTransitionSound(Project& project, ObjectId transition, ObjectId soundMedia,
                              std::int64_t hitFrames, double volumeDb = 0.0);

// Los clips indicados más sus enlazados, sin repetir y solo los que existen.
std::vector<ObjectId> withLinked(const Project& project, const std::vector<ObjectId>& clips);

// Comprueba los enlaces: se conservan los recíprocos entre un clip de video y uno de
// audio con el mismo medio, posición y tramo, y entre una transición-clip y un clip de
// audio; el resto se deshacen.
void repairLinks(Project& project);

// Formato antiguo (versión 1 del .sharkp, sin enlaces fiables): enlaza el clip de V1
// con el de A1 que comparte medio, posición y tramo.
void linkMatchingClips(Project& project);

// --- Subtítulos ---------------------------------------------------------------------
// Las pistas de subtítulos bloqueadas no se pueden editar. Las ediciones con rizo
// (extractRange y las que la usan) también mueven y recortan los subtítulos.

// Medidas válidas (tamaño, grosores, opacidades y posición dentro de sus límites).
CaptionStyle clampCaptionStyle(CaptionStyle style);

// Pista nueva al final (encima de las demás). Devuelve su índice.
std::size_t addCaptionTrack(Project& project, const CaptionStyle& style = {});
bool removeCaptionTrack(Project& project, std::size_t track);
bool setCaptionTrackHidden(Project& project, std::size_t track, bool hidden);
bool setCaptionTrackLocked(Project& project, std::size_t track, bool locked);

// Reemplaza los subtítulos de la pista (ids nuevos; se ordenan y los que se solapan se
// recortan).
bool setCaptions(Project& project, std::size_t track, std::vector<Caption> captions);
// Subtítulo nuevo en `start`, recortado al hueco libre de la pista. 0 si no cabe.
ObjectId addCaption(Project& project, std::size_t track, std::int64_t start, std::int64_t length,
                    std::string text);
bool removeCaptions(Project& project, const std::vector<ObjectId>& captions);
// Cambiar el texto descarta los tiempos de sus palabras.
bool setCaptionText(Project& project, ObjectId caption, std::string text);
// Mueve el subtítulo a `start`, sin pisar a sus vecinos (se queda lo más cerca posible).
bool moveCaption(Project& project, ObjectId caption, std::int64_t start);
// Nuevo tramo [start, end), limitado por los vecinos (al menos un fotograma).
bool trimCaption(Project& project, ObjectId caption, std::int64_t start, std::int64_t end);
// Hasta dónde puede ir cada borde del subtítulo con trimCaptionEdge: el del vecino si hay
// hueco, o casi el otro borde del vecino si van pegados. `high` = INT64_MAX si no hay
// nada después.
std::pair<std::int64_t, std::int64_t> captionEdgeRoom(const Project& project, ObjectId caption);
// Mueve un borde del subtítulo (`end`: el final) a `frame`. Si va pegado a un vecino por
// ese lado, el borde de los dos se mueve a la vez (uno se alarga y el otro se acorta, al
// menos un fotograma cada uno); si no, se alarga hasta el hueco que haya.
bool trimCaptionEdge(Project& project, ObjectId caption, bool end, std::int64_t frame);
// Parte en dos los subtítulos que contienen `frame` (sin contar su primer fotograma).
// Con `captions` vacío, los de todas las pistas sin bloquear; si no, solo esos. Cada
// mitad se queda con sus palabras: las de la transcripción según su momento y, si no lo
// tienen, el texto se reparte por palabras en proporción a su longitud.
bool splitCaptionsAt(Project& project, std::int64_t frame,
                     const std::vector<ObjectId>& captions = {});
// Estilo propio de unos subtítulos (std::nullopt: vuelven al de su pista).
bool setCaptionStyle(Project& project, const std::vector<ObjectId>& captions,
                     const std::optional<CaptionStyle>& style);
// Estilo de la pista; con `clearOwn`, sus subtítulos dejan su estilo propio.
bool setCaptionTrackStyle(Project& project, std::size_t track, const CaptionStyle& style,
                          bool clearOwn);
// Final del último clip de video o audio (sin contar los subtítulos).
std::int64_t mediaEnd(const Project& project);
// La duración mínima no debe alargar la secuencia: el último subtítulo acaba, como
// tarde, en `end` (si empieza antes).
void limitCaptionsTo(std::vector<Caption>& captions, std::int64_t end);
// Vuelve a dividir la pista con otras medidas, a partir de sus palabras (el último
// subtítulo no pasa del final de los clips).
bool relayoutCaptions(Project& project, std::size_t track, const CaptionLayout& layout);

} // namespace sharkcut
