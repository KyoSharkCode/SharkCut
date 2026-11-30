#include "core/edit.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <limits>
#include <map>
#include <set>
#include <optional>
#include <unordered_map>

namespace sharkcut {

namespace {

// Clips partidos durante una operación: original → parte derecha (nuevo id) y el
// enlace que tenía el original. Sirve para enlazar entre sí las dos partes derechas
// de un par enlazado que se partió por el mismo sitio.
struct SplitInfo {
    ObjectId right = 0;
    ObjectId link = 0;
};
using Splits = std::map<ObjectId, SplitInfo>;

ObjectId newId(Project& project) {
    return project.nextId++;
}

bool contains(const std::vector<ObjectId>& ids, ObjectId id) {
    return std::find(ids.begin(), ids.end(), id) != ids.end();
}

Clip* findMutable(Project& project, ObjectId id) {
    const auto ref = project.findClip(id);
    return ref ? &project.tracks[ref->track].clips[ref->index] : nullptr;
}

bool inLockedTrack(const Project& project, ObjectId id) {
    const auto ref = project.findClip(id);
    return ref && project.tracks[ref->track].locked;
}

bool anyLocked(const Project& project, const std::vector<ObjectId>& ids) {
    return std::any_of(ids.begin(), ids.end(),
                       [&project](ObjectId id) { return inLockedTrack(project, id); });
}

void insertSorted(Track& track, const Clip& clip) {
    const auto it =
        std::lower_bound(track.clips.begin(), track.clips.end(), clip.start,
                         [](const Clip& c, std::int64_t start) { return c.start < start; });
    track.clips.insert(it, clip);
}

// Despeja [start, end) en la pista: los clips tapados se recortan, se parten o se quitan.
void clearRange(Project& project, std::size_t trackIndex, std::int64_t start, std::int64_t end,
                Splits& splits) {
    std::vector<Clip> result;
    result.reserve(project.tracks[trackIndex].clips.size() + 1);
    for (const Clip& clip : project.tracks[trackIndex].clips) {
        if (clip.end() <= start || clip.start >= end) {
            result.push_back(clip);
            continue;
        }
        if (clip.start < start) { // sobrevive la parte de la izquierda
            Clip left = clip;
            left.length = start - clip.start;
            result.push_back(left);
        }
        if (clip.end() > end) { // sobrevive la parte de la derecha
            Clip right = clip;
            if (clip.start < start) {
                right.id = newId(project); // el clip se partió en dos
                splits[clip.id] = {right.id, clip.link};
            }
            right.start = end;
            right.in = clip.mediaFrameAt(end);
            right.length = clip.end() - end;
            result.push_back(right);
        }
    }
    project.tracks[trackIndex].clips = std::move(result);
}

bool sameRange(const Clip& a, const Clip& b) {
    return a.media == b.media && a.start == b.start && a.in == b.in && a.length == b.length &&
           a.speed == b.speed;
}

// Transición-clip (en una pista de video) y su sonido: enlazados sin compartir tramo.
bool effectSoundPair(const Clip& a, TrackKind kindA, const Clip& b, TrackKind kindB) {
    return (a.isEffect() && kindB == TrackKind::Audio && !b.isEffect()) ||
           (b.isEffect() && kindA == TrackKind::Audio && !a.isEffect());
}

// ¿Pueden estar enlazados? Video y audio de un medio con el mismo tramo, o una
// transición-clip y un clip de audio.
bool linkable(const Clip& a, TrackKind kindA, const Clip& b, TrackKind kindB) {
    return kindA != kindB && (sameRange(a, b) || effectSoundPair(a, kindA, b, kindB));
}

const Clip* clipInTrack(const Track& track, ObjectId id) {
    for (const Clip& clip : track.clips) {
        if (clip.id == id) {
            return &clip;
        }
    }
    return nullptr;
}

TransitionLimits limitsIn(const Project& project, const Transition& t) {
    TransitionLimits limits;
    const Clip* a = project.clip(t.from);
    const Clip* b = project.clip(t.to);
    // Pegada a un solo clip: solo hacia dentro de él (entrada: después del inicio; salida:
    // antes del final), sin pisar la que tenga en el otro borde.
    if (a) {
        const Transition* intoA = project.transitionInto(a->id);
        limits.maxBefore = std::max<std::int64_t>(0, a->length - (intoA ? intoA->after : 0));
    }
    if (b) {
        const Transition* outOfB = project.transitionOutOf(b->id);
        limits.maxAfter = std::max<std::int64_t>(0, b->length - (outOfB ? outOfB->before : 0));
    }
    if ((t.from != 0 && !a) || (t.to != 0 && !b)) {
        return {};
    }
    return limits;
}

// Variante que corresponde a cómo está pegada: entre dos clips, corte; si no, entrada o
// salida.
TransitionVariant variantOf(const Transition& t) {
    if (t.from != 0 && t.to != 0) {
        return TransitionVariant::Cut;
    }
    return t.from == 0 ? TransitionVariant::In : TransitionVariant::Out;
}

// ¿Se puede pegar una entrada o una salida a este clip? Solo a los que leen un medio.
bool attachable(const Clip* clip) {
    return clip != nullptr && clip->hasMedia();
}

// Reparte `length` fotogramas alrededor del corte (centrado) sin pasar de los límites.
std::pair<std::int64_t, std::int64_t> centered(std::int64_t length, TransitionLimits limits) {
    std::int64_t before = std::min(length / 2, limits.maxBefore);
    std::int64_t after = std::min(length - before, limits.maxAfter);
    before = std::min(length - after, limits.maxBefore); // lo que no cupo detrás, delante
    return {before, after};
}

constexpr std::int64_t kMinTransition = 2;

// Tras una edición: las transiciones siguen al clip saliente si se partió (y las pegadas
// a un solo clip, a su clip si cambió de pista), y se quitan las que ya no están en un
// corte o en su clip (o no caben); se limita su duración a lo que cabe. Cada borde de un
// clip se queda con una como mucho (la primera).
void fixTransitions(Project& project, const Splits& splits) {
    std::vector<std::pair<std::size_t, Transition>> moved; // a otra pista con su clip
    for (std::size_t index = 0; index < project.tracks.size(); ++index) {
        Track& track = project.tracks[index];
        if (track.kind != TrackKind::Video) {
            track.transitions.clear();
            continue;
        }
        for (Transition& t : track.transitions) {
            // Si el clip saliente se partió, el corte queda al final de su parte derecha.
            for (int guard = 0; guard < 64 && t.from != 0; ++guard) {
                const auto it = splits.find(t.from);
                if (it == splits.end()) {
                    break;
                }
                t.from = it->second.right;
            }
        }
        std::erase_if(track.transitions, [&](const Transition& t) {
            if (t.from != 0 && t.to != 0) {
                const Clip* a = clipInTrack(track, t.from);
                const Clip* b = clipInTrack(track, t.to);
                return !a || !b || a->end() != b->start;
            }
            const ObjectId id = t.from != 0 ? t.from : t.to;
            if (id == 0) {
                return true;
            }
            if (clipInTrack(track, id)) {
                return !attachable(clipInTrack(track, id));
            }
            // Su clip está en otra pista de video: va con él.
            if (const auto ref = project.findClip(id);
                ref && project.tracks[ref->track].kind == TrackKind::Video &&
                attachable(&project.tracks[ref->track].clips[ref->index])) {
                moved.emplace_back(ref->track, t);
            }
            return true;
        });
    }
    for (auto& [index, t] : moved) {
        project.tracks[index].transitions.push_back(std::move(t));
    }
    for (Track& track : project.tracks) {
        if (track.kind != TrackKind::Video) {
            continue;
        }
        const auto cut = [&track](const Transition& t) {
            const Clip* b = clipInTrack(track, t.to);
            const Clip* a = clipInTrack(track, t.from);
            return b ? b->start : a->end();
        };
        std::stable_sort(track.transitions.begin(), track.transitions.end(),
                         [&cut](const Transition& x, const Transition& y) {
                             return cut(x) < cut(y);
                         });
        std::set<ObjectId> into;
        std::set<ObjectId> outOf;
        std::erase_if(track.transitions, [&](const Transition& t) {
            if ((t.to != 0 && into.count(t.to) != 0) ||
                (t.from != 0 && outOf.count(t.from) != 0)) {
                return true;
            }
            if (t.to != 0) {
                into.insert(t.to);
            }
            if (t.from != 0) {
                outOf.insert(t.from);
            }
            return false;
        });
    }
    for (Track& track : project.tracks) {
        for (std::size_t i = 0; i < track.transitions.size();) {
            Transition& t = track.transitions[i];
            t.params.variant = variantOf(t);
            const TransitionLimits limits = limitsIn(project, t);
            t.before = std::min(t.before, limits.maxBefore);
            t.after = std::min(t.after, limits.maxAfter);
            t.params.durationFrames = t.length();
            if (t.params.variant != TransitionVariant::Cut && !hasVariants(t.params.type)) {
                track.transitions.erase(track.transitions.begin() + static_cast<std::ptrdiff_t>(i));
                continue;
            }
            if (t.sound != 0 && !project.clip(t.sound)) {
                t.sound = 0;
            }
            if (t.length() < kMinTransition) {
                track.transitions.erase(track.transitions.begin() + static_cast<std::ptrdiff_t>(i));
                continue;
            }
            ++i;
        }
    }
}

// Tras una edición: enlaza las partes derechas de los pares que se partieron juntos y
// deshace los enlaces que ya no son válidos (y pone al día las transiciones).
void fixLinks(Project& project, const Splits& splits) {
    for (const auto& [original, info] : splits) {
        if (Clip* right = findMutable(project, info.right)) {
            right->link = 0; // heredado del original: no vale para la parte derecha
        }
    }
    for (const auto& [original, info] : splits) {
        const auto partner = splits.find(info.link);
        if (info.link == 0 || partner == splits.end()) {
            continue;
        }
        Clip* a = findMutable(project, info.right);
        Clip* b = findMutable(project, partner->second.right);
        if (a && b) {
            a->link = b->id;
            b->link = a->id;
        }
    }

    struct Entry {
        Clip* clip;
        TrackKind kind;
    };
    std::map<ObjectId, Entry> all;
    for (Track& track : project.tracks) {
        for (Clip& clip : track.clips) {
            all[clip.id] = {&clip, track.kind};
        }
    }
    std::vector<ObjectId> broken;
    for (const auto& [id, entry] : all) {
        const ObjectId link = entry.clip->link;
        if (link == 0) {
            continue;
        }
        const auto partner = all.find(link);
        const bool valid =
            partner != all.end() && partner->second.clip->link == id &&
            linkable(*entry.clip, entry.kind, *partner->second.clip, partner->second.kind);
        if (!valid) {
            broken.push_back(id);
        }
    }
    for (ObjectId id : broken) {
        all[id].clip->link = 0;
    }
    fixTransitions(project, splits);
}

Transition* findTransitionMutable(Project& project, ObjectId id) {
    const auto ref = project.findTransition(id);
    return ref ? &project.tracks[ref->track].transitions[ref->index] : nullptr;
}

bool transitionLocked(const Project& project, ObjectId id) {
    const auto ref = project.findTransition(id);
    return !ref || project.tracks[ref->track].locked;
}

// Clip de una imagen fija (o un texto): se alarga sin límite, también hacia la izquierda
// (`in` < 0).
bool isStill(const Project& project, const Clip& clip) {
    if (clip.isText()) {
        return true;
    }
    const MediaItem* item = clip.isEffect() ? nullptr : project.findMedia(clip.media);
    return item && item->still;
}

// Los clips que se recortan con `clip`: él y su enlazado si comparten tramo (una
// transición-clip y su sonido conservan cada uno el suyo).
std::vector<ObjectId> trimGroup(const Project& project, ObjectId clip) {
    const Clip* c = project.clip(clip);
    if (!c) {
        return {};
    }
    std::vector<ObjectId> group{clip};
    const Clip* partner = c->link != 0 ? project.clip(c->link) : nullptr;
    if (partner && sameRange(*c, *partner)) {
        group.push_back(partner->id);
    }
    return group;
}

} // namespace

ObjectId addMedia(Project& project, MediaItem item) {
    item.id = newId(project);
    project.media.push_back(std::move(item));
    return project.media.back().id;
}

bool removeMedia(Project& project, ObjectId media) {
    const auto removed =
        std::erase_if(project.media, [media](const MediaItem& item) { return item.id == media; });
    if (removed == 0) {
        return false;
    }
    for (Track& track : project.tracks) {
        std::erase_if(track.clips, [media](const Clip& clip) { return clip.media == media; });
    }
    fixLinks(project, {});
    return true;
}

// --- Pistas -----------------------------------------------------------------------

std::size_t addTrack(Project& project, TrackKind kind) {
    if (kind == TrackKind::Audio) {
        project.tracks.push_back(Track{TrackKind::Audio, {}});
        return project.tracks.size() - 1;
    }
    const std::size_t index = project.trackCount(TrackKind::Video);
    project.tracks.insert(project.tracks.begin() + static_cast<std::ptrdiff_t>(index),
                          Track{TrackKind::Video, {}});
    return index;
}

bool removeTrack(Project& project, std::size_t track) {
    if (track >= project.tracks.size() || project.trackCount(project.tracks[track].kind) <= 1) {
        return false;
    }
    project.tracks.erase(project.tracks.begin() + static_cast<std::ptrdiff_t>(track));
    fixLinks(project, {});
    return true;
}

bool setTrackHidden(Project& project, std::size_t track, bool hidden) {
    if (track >= project.tracks.size() || project.tracks[track].kind != TrackKind::Video ||
        project.tracks[track].hidden == hidden) {
        return false;
    }
    project.tracks[track].hidden = hidden;
    return true;
}

bool setTrackMuted(Project& project, std::size_t track, bool muted) {
    if (track >= project.tracks.size() || project.tracks[track].kind != TrackKind::Audio ||
        project.tracks[track].muted == muted) {
        return false;
    }
    project.tracks[track].muted = muted;
    return true;
}

bool setTrackLocked(Project& project, std::size_t track, bool locked) {
    if (track >= project.tracks.size() || project.tracks[track].locked == locked) {
        return false;
    }
    project.tracks[track].locked = locked;
    return true;
}

bool setTrackHeight(Project& project, std::size_t track, int height) {
    height = std::clamp(height, kMinTrackHeight, kMaxTrackHeight);
    if (track >= project.tracks.size() || project.tracks[track].height == height) {
        return false;
    }
    project.tracks[track].height = height;
    return true;
}

bool resizeAllTracks(Project& project, int delta) {
    bool changed = false;
    for (Track& track : project.tracks) {
        const int height = std::clamp(track.height + delta, kMinTrackHeight, kMaxTrackHeight);
        changed = changed || height != track.height;
        track.height = height;
    }
    return changed;
}

// --- Clips ------------------------------------------------------------------------

ObjectId placeClip(Project& project, ObjectId media, std::int64_t start, std::int64_t in,
                   std::int64_t length, PlaceTarget target) {
    const MediaItem* item = project.findMedia(media);
    if (!item || start < 0 || in < 0) {
        return 0;
    }
    if (!item->still) { // una imagen fija no tiene final
        length = std::min(length, project.mediaFrames(*item) - in);
    }
    if (length <= 0) {
        return 0;
    }
    const bool hasVideo = item->hasVideo;
    const bool hasAudio = item->hasAudio;

    // Pistas de destino (se crean las que falten).
    if (hasVideo) {
        while (project.trackCount(TrackKind::Video) <= target.video) {
            addTrack(project, TrackKind::Video);
        }
    }
    if (hasAudio) {
        while (project.trackCount(TrackKind::Audio) <= target.audio) {
            addTrack(project, TrackKind::Audio);
        }
    }
    std::optional<std::size_t> videoTrack =
        hasVideo ? project.trackIndex(TrackKind::Video, target.video) : std::nullopt;
    std::optional<std::size_t> audioTrack =
        hasAudio ? project.trackIndex(TrackKind::Audio, target.audio) : std::nullopt;
    if (videoTrack && project.tracks[*videoTrack].locked) {
        videoTrack.reset();
    }
    if (audioTrack && project.tracks[*audioTrack].locked) {
        audioTrack.reset();
    }
    if (!videoTrack && !audioTrack) {
        return 0;
    }

    Splits splits;
    const ObjectId videoId = videoTrack ? newId(project) : 0;
    const ObjectId audioId = audioTrack ? newId(project) : 0;
    auto put = [&](std::size_t track, ObjectId id, ObjectId link) {
        clearRange(project, track, start, start + length, splits);
        Clip clip;
        clip.id = id;
        clip.media = media;
        clip.link = link;
        clip.start = start;
        clip.in = in;
        clip.length = length;
        insertSorted(project.tracks[track], clip);
    };
    if (videoTrack) {
        put(*videoTrack, videoId, audioId);
    }
    if (audioTrack) {
        put(*audioTrack, audioId, videoId);
    }
    fixLinks(project, splits);
    return videoId != 0 ? videoId : audioId;
}

ObjectId placeClip(Project& project, ObjectId media, std::int64_t start, PlaceTarget target) {
    const MediaItem* item = project.findMedia(media);
    return item ? placeClip(project, media, start, 0, project.mediaFrames(*item), target) : 0;
}

Clipboard copyClips(const Project& project, const std::vector<ObjectId>& clips) {
    Clipboard clipboard;
    const std::vector<ObjectId> group = withLinked(project, clips);
    std::int64_t first = std::numeric_limits<std::int64_t>::max();
    std::int64_t last = 0;
    for (std::size_t t = 0; t < project.tracks.size(); ++t) {
        for (const Clip& clip : project.tracks[t].clips) {
            if (!contains(group, clip.id)) {
                continue;
            }
            clipboard.clips.push_back({project.tracks[t].kind, project.trackNumber(t), clip});
            first = std::min(first, clip.start);
            last = std::max(last, clip.end());
            const MediaItem* item = project.findMedia(clip.media);
            if (item && std::none_of(clipboard.media.begin(), clipboard.media.end(),
                                     [item](const MediaItem& m) { return m.id == item->id; })) {
                clipboard.media.push_back(*item);
            }
        }
    }
    if (clipboard.clips.empty()) {
        return {};
    }
    for (ClipboardClip& c : clipboard.clips) {
        c.clip.start -= first;
    }
    clipboard.length = last - first;
    return clipboard;
}

std::vector<ObjectId> pasteClips(Project& project, const Clipboard& clipboard, std::int64_t at) {
    if (clipboard.empty() || at < 0) {
        return {};
    }
    // Medios: los del proyecto con la misma ruta, o se añaden.
    std::unordered_map<ObjectId, ObjectId> mediaIds;
    for (const MediaItem& item : clipboard.media) {
        const auto it = std::find_if(project.media.begin(), project.media.end(),
                                     [&item](const MediaItem& m) { return m.path == item.path; });
        mediaIds[item.id] = it != project.media.end() ? it->id : addMedia(project, item);
    }
    // Pistas de destino (se crean las que falten) e identificadores nuevos.
    struct Pasting {
        std::size_t track;
        Clip clip;
        ObjectId oldLink;
    };
    std::vector<Pasting> pasting;
    std::unordered_map<ObjectId, ObjectId> ids;
    for (const ClipboardClip& c : clipboard.clips) {
        while (project.trackCount(c.kind) <= c.trackNumber) {
            addTrack(project, c.kind);
        }
        const std::size_t track = project.trackIndex(c.kind, c.trackNumber).value();
        const auto media = mediaIds.find(c.clip.media);
        if (project.tracks[track].locked || (media == mediaIds.end() && c.clip.hasMedia())) {
            continue;
        }
        Clip clip = c.clip;
        clip.id = newId(project);
        clip.media = c.clip.hasMedia() ? media->second : 0;
        clip.start += at;
        ids[c.clip.id] = clip.id;
        pasting.push_back({track, clip, c.clip.link});
    }
    // Enlaces entre los pegados (si el compañero no se pegó, queda suelto).
    for (Pasting& p : pasting) {
        const auto partner = ids.find(p.oldLink);
        p.clip.link = partner != ids.end() ? partner->second : 0;
    }
    Splits splits;
    for (const Pasting& p : pasting) {
        clearRange(project, p.track, p.clip.start, p.clip.end(), splits);
    }
    std::vector<ObjectId> pasted;
    for (const Pasting& p : pasting) {
        insertSorted(project.tracks[p.track], p.clip);
        pasted.push_back(p.clip.id);
    }
    fixLinks(project, splits);
    return pasted;
}

std::int64_t effectStartCenteredAt(std::int64_t center, std::int64_t duration) {
    return std::max<std::int64_t>(0, center - duration / 2);
}

ObjectId placeEffect(Project& project, std::size_t track, std::int64_t start,
                     TransitionParams params) {
    if (track >= project.tracks.size() || project.tracks[track].kind != TrackKind::Video ||
        start < 0) {
        return 0;
    }
    params.durationFrames = std::max<std::int64_t>(params.durationFrames, 2);
    const std::int64_t end = start + params.durationFrames;
    // La primera pista de video, desde `track` hacia arriba, libre en ese tramo (para no
    // tapar clips); si no hay, una nueva encima.
    auto free = [&](std::size_t t) {
        const Track& candidate = project.tracks[t];
        return candidate.kind == TrackKind::Video && !candidate.locked &&
               std::none_of(candidate.clips.begin(), candidate.clips.end(),
                            [&](const Clip& c) { return c.start < end && c.end() > start; });
    };
    std::optional<std::size_t> target;
    for (std::size_t t = track; t < project.tracks.size(); ++t) {
        if (free(t)) {
            target = t;
            break;
        }
    }
    if (!target) {
        target = addTrack(project, TrackKind::Video);
    }
    Clip clip;
    clip.id = newId(project);
    clip.start = start;
    clip.length = params.durationFrames;
    clip.effect = params;
    insertSorted(project.tracks[*target], clip);
    return clip.id;
}

ObjectId placeText(Project& project, std::size_t track, std::int64_t start, std::int64_t length,
                   TextClip text) {
    if (track >= project.tracks.size() || project.tracks[track].kind != TrackKind::Video ||
        start < 0 || length <= 0) {
        return 0;
    }
    const std::int64_t end = start + length;
    // Como una transición-clip: la primera pista de video libre en ese tramo, desde `track`
    // hacia arriba (un texto va encima de lo demás), o una nueva.
    std::optional<std::size_t> target;
    for (std::size_t t = track; t < project.tracks.size(); ++t) {
        const Track& candidate = project.tracks[t];
        if (candidate.kind == TrackKind::Video && !candidate.locked && !candidate.hidden &&
            std::none_of(candidate.clips.begin(), candidate.clips.end(),
                         [&](const Clip& c) { return c.start < end && c.end() > start; })) {
            target = t;
            break;
        }
    }
    if (!target) {
        target = addTrack(project, TrackKind::Video);
    }
    text.style = clampCaptionStyle(text.style);
    Clip clip;
    clip.id = newId(project);
    clip.start = start;
    clip.length = length;
    clip.text = std::move(text);
    insertSorted(project.tracks[*target], clip);
    return clip.id;
}

bool setClipText(Project& project, ObjectId id, TextClip text) {
    Clip* clip = findMutable(project, id);
    if (!clip || !clip->isText() || inLockedTrack(project, id)) {
        return false;
    }
    text.style = clampCaptionStyle(text.style);
    if (*clip->text == text) {
        return false;
    }
    clip->text = std::move(text);
    return true;
}

bool setClipEffect(Project& project, ObjectId id, TransitionParams params) {
    Clip* clip = findMutable(project, id);
    if (!clip || !clip->isEffect() || inLockedTrack(project, id)) {
        return false;
    }
    params.durationFrames = std::clamp<std::int64_t>(params.durationFrames, 2, 60 * 60 * 120);
    params.intensity = std::clamp(params.intensity, 0.0, 1.0);
    params.blur = std::clamp(params.blur, 0.0, 1.0);
    if (params.durationFrames != clip->effect->durationFrames) {
        // Otra duración: el efecto entero, desde su inicio, hasta donde quepa.
        const auto ref = project.findClip(id);
        const Track& track = project.tracks[ref->track];
        std::int64_t room = params.durationFrames;
        if (ref->index + 1 < track.clips.size()) {
            room = std::min(room, track.clips[ref->index + 1].start - clip->start);
        }
        clip->in = 0;
        clip->length = std::max<std::int64_t>(1, room);
    }
    if (clip->effect == params) {
        return false;
    }
    clip->effect = params;
    return true;
}

bool splitAt(Project& project, std::int64_t frame, const std::vector<ObjectId>& clips) {
    const bool all = clips.empty();
    const std::vector<ObjectId> targets =
        all ? std::vector<ObjectId>{} : withLinked(project, clips);
    Splits splits;
    for (Track& track : project.tracks) {
        if (track.locked) {
            continue;
        }
        for (std::size_t i = 0; i < track.clips.size(); ++i) {
            const Clip clip = track.clips[i];
            if (clip.start >= frame || frame >= clip.end() ||
                (!all && !contains(targets, clip.id))) {
                continue;
            }
            Clip right = clip;
            right.id = newId(project);
            right.start = frame;
            right.in = clip.mediaFrameAt(frame);
            right.length = clip.end() - frame;
            splits[clip.id] = {right.id, clip.link};
            track.clips[i].length = frame - clip.start;
            track.clips.insert(track.clips.begin() + static_cast<std::ptrdiff_t>(i) + 1, right);
            ++i;
        }
    }
    if (splits.empty()) {
        return false;
    }
    fixLinks(project, splits);
    return true;
}

bool removeClips(Project& project, const std::vector<ObjectId>& clips) {
    std::vector<ObjectId> group = withLinked(project, clips);
    std::erase_if(group, [&project](ObjectId id) { return inLockedTrack(project, id); });
    if (group.empty()) {
        return false;
    }
    for (Track& track : project.tracks) {
        std::erase_if(track.clips, [&group](const Clip& clip) { return contains(group, clip.id); });
    }
    fixLinks(project, {});
    return true;
}

std::int64_t limitTrimStart(const Project& project, ObjectId clip, std::int64_t start) {
    std::int64_t lo = 0;
    std::int64_t hi = std::numeric_limits<std::int64_t>::max();
    std::int64_t current = start;
    const std::vector<ObjectId> group = trimGroup(project, clip);
    for (ObjectId id : group) {
        const auto ref = project.findClip(id);
        const Track& track = project.tracks[ref->track];
        const Clip& c = track.clips[ref->index];
        current = c.start;
        if (!isStill(project, c)) {
            // No antes del inicio del medio (con la velocidad del clip).
            lo = std::max(lo, c.timelineFrameOf(0));
        }
        if (ref->index > 0) {
            lo = std::max(lo, track.clips[ref->index - 1].end()); // ni sobre el anterior
        }
        hi = std::min(hi, c.end() - 1); // al menos un fotograma
    }
    if (lo > hi || anyLocked(project, group)) {
        return current;
    }
    return std::clamp(start, lo, hi);
}

bool trimStart(Project& project, ObjectId clip, std::int64_t start) {
    const Clip* target = project.clip(clip);
    if (!target) {
        return false;
    }
    const std::int64_t delta = limitTrimStart(project, clip, start) - target->start;
    if (delta == 0) {
        return false;
    }
    for (ObjectId id : trimGroup(project, clip)) {
        Clip& c = *findMutable(project, id);
        c.in = c.mediaFrameAt(c.start + delta);
        c.start += delta;
        c.length -= delta;
    }
    fixLinks(project, {});
    return true;
}

std::int64_t limitTrimEnd(const Project& project, ObjectId clip, std::int64_t end) {
    std::int64_t lo = 0;
    std::int64_t hi = std::numeric_limits<std::int64_t>::max();
    std::int64_t current = end;
    const std::vector<ObjectId> group = trimGroup(project, clip);
    for (ObjectId id : group) {
        const auto ref = project.findClip(id);
        const Track& track = project.tracks[ref->track];
        const Clip& c = track.clips[ref->index];
        current = c.end();
        lo = std::max(lo, c.start + 1); // al menos un fotograma
        if (c.isEffect()) {
            hi = std::min(hi, c.start + c.effect->durationFrames - c.in); // fin del efecto
        } else if (const MediaItem* item = project.findMedia(c.media); item && !item->still) {
            // Fin del medio: el último fotograma cuya posición aún cae dentro.
            hi = std::min(hi, c.timelineFrameOf(project.mediaFrames(*item) + 1) - 1);
        }
        if (ref->index + 1 < track.clips.size()) {
            hi = std::min(hi, track.clips[ref->index + 1].start); // sin pisar el siguiente
        }
    }
    if (lo > hi || anyLocked(project, group)) {
        return current;
    }
    return std::clamp(end, lo, hi);
}

bool trimEnd(Project& project, ObjectId clip, std::int64_t end) {
    const Clip* target = project.clip(clip);
    if (!target) {
        return false;
    }
    const std::int64_t delta = limitTrimEnd(project, clip, end) - target->end();
    if (delta == 0) {
        return false;
    }
    for (ObjectId id : trimGroup(project, clip)) {
        findMutable(project, id)->length += delta;
    }
    fixLinks(project, {});
    return true;
}

namespace {

// ¿Tiene velocidad? Los clips que leen un medio que no es una imagen fija.
bool hasSpeed(const Project& project, const Clip& clip) {
    return clip.hasMedia() && !isStill(project, clip);
}

// Rizo de la velocidad: todo lo que empieza en `from` o después (salvo `exclude`) en las
// pistas sin bloquear, y los marcadores y subtítulos, se desplaza `delta` fotogramas.
void shiftFrom(Project& project, std::int64_t from, std::int64_t delta,
               const std::vector<ObjectId>& exclude) {
    for (Track& track : project.tracks) {
        if (track.locked) {
            continue;
        }
        for (Clip& clip : track.clips) {
            if (clip.start >= from && !contains(exclude, clip.id)) {
                clip.start += delta;
            }
        }
    }
    for (Marker& marker : project.markers) {
        if (marker.frame >= from) {
            marker.frame += delta;
        }
    }
    for (CaptionTrack& track : project.captionTracks) {
        if (track.locked) {
            continue;
        }
        for (Caption& caption : track.captions) {
            if (caption.start >= from) {
                caption.start += delta;
            }
        }
    }
}

// ¿Se puede traer lo de detrás desde `oldEnd` hasta `newEnd` sin que nada se pise? No, si
// en ese tramo hay algo (salvo `exclude`) en una pista sin bloquear.
bool canPull(const Project& project, std::int64_t newEnd, std::int64_t oldEnd,
             const std::vector<ObjectId>& exclude) {
    for (const Track& track : project.tracks) {
        if (track.locked) {
            continue;
        }
        for (const Clip& clip : track.clips) {
            if (!contains(exclude, clip.id) && clip.start < oldEnd && clip.end() > newEnd) {
                return false;
            }
        }
    }
    for (const CaptionTrack& track : project.captionTracks) {
        if (track.locked) {
            continue;
        }
        for (const Caption& caption : track.captions) {
            if (caption.start < oldEnd && caption.end() > newEnd) {
                return false;
            }
        }
    }
    return true;
}

} // namespace

bool setClipSpeed(Project& project, ObjectId clip, Speed speed, bool ripple) {
    speed = normalizeSpeed(speed);
    const Clip* target = project.clip(clip);
    if (!target || !hasSpeed(project, *target) || target->speed == speed) {
        return false;
    }
    const std::vector<ObjectId> group = trimGroup(project, clip);
    if (anyLocked(project, group)) {
        return false;
    }
    const std::int64_t start = target->start;
    const std::int64_t oldEnd = target->end();
    // El mismo tramo del medio, en el tiempo que le toca a la velocidad nueva.
    const std::int64_t span = std::max<std::int64_t>(1, target->out() - target->in);
    std::int64_t length = std::max<std::int64_t>(1, floorDiv(span * speed.den, speed.num));
    const std::int64_t delta = length - target->length;
    if (ripple && delta < 0 && !canPull(project, start + length, oldEnd, group)) {
        ripple = false; // algo ocupa el hueco en otra pista: se queda el hueco
    }
    if (!ripple) {
        // Sin rizo, al alargarse llega como mucho al clip siguiente de su pista.
        for (ObjectId id : group) {
            const auto ref = project.findClip(id);
            const Track& track = project.tracks[ref->track];
            if (ref->index + 1 < track.clips.size()) {
                length = std::min(length, track.clips[ref->index + 1].start - start);
            }
        }
        length = std::max<std::int64_t>(1, length);
    }
    for (ObjectId id : group) {
        Clip& c = *findMutable(project, id);
        c.speed = speed;
        c.length = length;
    }
    if (ripple && delta != 0) {
        shiftFrom(project, oldEnd, delta, group);
        // Un marcador que estaba en el tramo que se acorta puede quedar detrás de otro.
        std::stable_sort(project.markers.begin(), project.markers.end(),
                         [](const Marker& a, const Marker& b) { return a.frame < b.frame; });
    }
    fixLinks(project, {});
    return true;
}

std::int64_t limitStretch(const Project& project, ObjectId clip, bool atStart, std::int64_t frame) {
    const Clip* target = project.clip(clip);
    if (!target) {
        return frame;
    }
    const std::int64_t current = atStart ? target->start : target->end();
    const std::vector<ObjectId> group = trimGroup(project, clip);
    if (!hasSpeed(project, *target) || anyLocked(project, group)) {
        return current;
    }
    // Entre 0,1× y 10×: el tramo del medio en como mucho 10 veces su duración y como
    // poco una décima.
    const std::int64_t span = std::max<std::int64_t>(1, target->out() - target->in);
    const std::int64_t minLength =
        std::max<std::int64_t>(1, -floorDiv(-span * kMaxSpeed.den, kMaxSpeed.num));
    const std::int64_t maxLength = floorDiv(span * kMinSpeed.den, kMinSpeed.num);
    std::int64_t lo = 0;
    std::int64_t hi = std::numeric_limits<std::int64_t>::max();
    if (atStart) {
        lo = target->end() - maxLength;
        hi = target->end() - minLength;
    } else {
        lo = target->start + minLength;
        hi = target->start + maxLength;
    }
    for (ObjectId id : group) {
        const auto ref = project.findClip(id);
        const Track& track = project.tracks[ref->track];
        if (atStart && ref->index > 0) {
            lo = std::max(lo, track.clips[ref->index - 1].end()); // sin pisar el anterior
        }
        if (!atStart && ref->index + 1 < track.clips.size()) {
            hi = std::min(hi, track.clips[ref->index + 1].start); // ni el siguiente
        }
    }
    lo = std::max<std::int64_t>(lo, 0);
    if (lo > hi) {
        return current;
    }
    return std::clamp(frame, lo, hi);
}

bool stretchClip(Project& project, ObjectId clip, bool atStart, std::int64_t frame) {
    const Clip* target = project.clip(clip);
    if (!target) {
        return false;
    }
    const std::int64_t edge = limitStretch(project, clip, atStart, frame);
    const std::int64_t start = atStart ? edge : target->start;
    const std::int64_t end = atStart ? target->end() : edge;
    if (start == target->start && end == target->end()) {
        return false;
    }
    const std::int64_t span = std::max<std::int64_t>(1, target->out() - target->in);
    const Speed speed = normalizeSpeed({span, end - start});
    for (ObjectId id : trimGroup(project, clip)) {
        Clip& c = *findMutable(project, id);
        c.start = start;
        c.length = end - start;
        c.speed = speed;
    }
    fixLinks(project, {});
    return true;
}

std::vector<std::int64_t> joinFrames(const Project& project,
                                     const std::vector<std::int64_t>& edges,
                                     const std::vector<std::int64_t>& doubledCenters,
                                     const std::vector<ObjectId>& exclude) {
    const auto excluded = [&](ObjectId id) {
        return std::find(exclude.begin(), exclude.end(), id) != exclude.end();
    };
    // ¿Empieza o acaba en `frame` algún clip (que no se mueve) de alguna pista? Cada pista
    // está ordenada y sin solapes: sus inicios y sus finales están ordenados.
    const auto isEdge = [&](std::int64_t frame) {
        for (const Track& track : project.tracks) {
            const auto& clips = track.clips;
            auto s = std::lower_bound(clips.begin(), clips.end(), frame,
                                      [](const Clip& c, std::int64_t f) { return c.start < f; });
            if (s != clips.end() && s->start == frame && !excluded(s->id)) {
                return true;
            }
            auto e = std::lower_bound(clips.begin(), clips.end(), frame,
                                      [](const Clip& c, std::int64_t f) { return c.end() < f; });
            if (e != clips.end() && e->end() == frame && !excluded(e->id)) {
                return true;
            }
        }
        return false;
    };
    std::vector<std::int64_t> result;
    for (std::int64_t edge : edges) {
        if (isEdge(edge)) {
            result.push_back(edge);
        }
    }
    for (std::int64_t center : doubledCenters) {
        if (center < 0) {
            continue;
        }
        // Par: el centro cae en un borde de fotograma; impar: entre dos, a medio fotograma.
        const std::int64_t below = center / 2;
        for (std::int64_t frame : {below, center % 2 == 0 ? below : below + 1}) {
            if (isEdge(frame)) {
                result.push_back(frame);
            }
        }
    }
    std::sort(result.begin(), result.end());
    result.erase(std::unique(result.begin(), result.end()), result.end());
    return result;
}

std::int64_t limitMove(const Project& project, const std::vector<ObjectId>& clips,
                       std::int64_t delta) {
    const std::vector<ObjectId> group = withLinked(project, clips);
    if (group.empty() || anyLocked(project, group)) {
        return 0;
    }
    std::int64_t first = std::numeric_limits<std::int64_t>::max();
    for (ObjectId id : group) {
        first = std::min(first, project.clip(id)->start);
    }
    return std::max(delta, -first);
}

int limitTrackShift(const Project& project, const std::vector<ObjectId>& clips, TrackKind shiftKind,
                    int trackShift) {
    const std::vector<ObjectId> group = withLinked(project, clips);
    if (group.empty() || trackShift == 0 || anyLocked(project, group)) {
        return 0;
    }
    const auto count = static_cast<std::int64_t>(project.trackCount(shiftKind));
    std::int64_t lo = std::numeric_limits<std::int64_t>::min();
    std::int64_t hi = std::numeric_limits<std::int64_t>::max();
    for (ObjectId id : group) {
        const auto ref = project.findClip(id);
        if (project.tracks[ref->track].kind != shiftKind) {
            continue;
        }
        const auto number = static_cast<std::int64_t>(project.trackNumber(ref->track));
        lo = std::max(lo, -number);
        hi = std::min(hi, count - 1 - number);
    }
    if (lo > hi) {
        return 0;
    }
    const auto shift = static_cast<int>(std::clamp<std::int64_t>(trackShift, lo, hi));
    for (ObjectId id : group) {
        const auto ref = project.findClip(id);
        if (project.tracks[ref->track].kind != shiftKind) {
            continue;
        }
        const auto destination = project.trackIndex(
            shiftKind, static_cast<std::size_t>(
                           static_cast<std::int64_t>(project.trackNumber(ref->track)) + shift));
        if (!destination || project.tracks[*destination].locked) {
            return 0;
        }
    }
    return shift;
}

bool moveClips(Project& project, const std::vector<ObjectId>& clips, std::int64_t delta,
               int trackShift, TrackKind shiftKind) {
    const std::vector<ObjectId> group = withLinked(project, clips);
    delta = limitMove(project, group, delta);
    trackShift = limitTrackShift(project, group, shiftKind, trackShift);
    if (group.empty() || (delta == 0 && trackShift == 0)) {
        return false;
    }
    // Se sacan los clips que se mueven, se despeja su destino y se vuelven a poner.
    struct Moving {
        std::size_t track;
        Clip clip;
    };
    std::vector<Moving> moving;
    for (std::size_t t = 0; t < project.tracks.size(); ++t) {
        auto& trackClips = project.tracks[t].clips;
        if (std::none_of(trackClips.begin(), trackClips.end(),
                         [&group](const Clip& clip) { return contains(group, clip.id); })) {
            continue; // en esta pista no se mueve nada (y quizá no tiene pista de destino)
        }
        // limitTrackShift() ya comprobó que la pista de destino existe.
        std::size_t destination = t;
        if (trackShift != 0 && project.tracks[t].kind == shiftKind) {
            const auto number = static_cast<int>(project.trackNumber(t)) + trackShift;
            destination = project.trackIndex(shiftKind, static_cast<std::size_t>(number)).value();
        }
        for (const Clip& clip : trackClips) {
            if (contains(group, clip.id)) {
                Clip moved = clip;
                moved.start += delta;
                moving.push_back({destination, moved});
            }
        }
        std::erase_if(trackClips, [&group](const Clip& clip) { return contains(group, clip.id); });
    }
    Splits splits;
    for (const Moving& m : moving) {
        clearRange(project, m.track, m.clip.start, m.clip.end(), splits);
    }
    for (const Moving& m : moving) {
        insertSorted(project.tracks[m.track], m.clip);
    }
    fixLinks(project, splits);
    return true;
}

ClipTransform clampTransform(ClipTransform t) {
    auto finite = [](double value, double fallback) {
        return std::isfinite(value) ? value : fallback;
    };
    constexpr double kMaxOffset = 1'000'000.0;
    t.x = std::clamp(finite(t.x, 0.0), -kMaxOffset, kMaxOffset);
    t.y = std::clamp(finite(t.y, 0.0), -kMaxOffset, kMaxOffset);
    // Varias vueltas valen (para animar un giro de 720°…).
    t.rotation = std::clamp(finite(t.rotation, 0.0), -kMaxRotation, kMaxRotation);
    t.scale = std::clamp(finite(t.scale, 1.0), kMinScale, kMaxScale);
    t.opacity = std::clamp(finite(t.opacity, 1.0), 0.0, 1.0);
    t.cropLeft = std::clamp(finite(t.cropLeft, 0.0), 0.0, kMaxCrop);
    t.cropTop = std::clamp(finite(t.cropTop, 0.0), 0.0, kMaxCrop);
    t.cropRight = std::clamp(finite(t.cropRight, 0.0), 0.0, kMaxCrop - t.cropLeft);
    t.cropBottom = std::clamp(finite(t.cropBottom, 0.0), 0.0, kMaxCrop - t.cropTop);
    ClipEffects& fx = t.effects;
    fx.grayscale = std::clamp(finite(fx.grayscale, 1.0), 0.0, 1.0);
    fx.blur = std::clamp(finite(fx.blur, 12.0), 0.0, kMaxBlur);
    fx.corners = std::clamp(finite(fx.corners, 40.0), 0.0, kMaxEffectPixels);
    fx.shadowColor &= 0xFFFFFFu;
    fx.shadowOpacity = std::clamp(finite(fx.shadowOpacity, 0.6), 0.0, 1.0);
    fx.shadowSoftness = std::clamp(finite(fx.shadowSoftness, 30.0), 0.0, kMaxBlur);
    fx.shadowX = std::clamp(finite(fx.shadowX, 0.0), -kMaxEffectPixels, kMaxEffectPixels);
    fx.shadowY = std::clamp(finite(fx.shadowY, 12.0), -kMaxEffectPixels, kMaxEffectPixels);
    fx.shadowSpread = std::clamp(finite(fx.shadowSpread, 0.0), 0.0, kMaxBlur);
    fx.tintColor &= 0xFFFFFFu;
    fx.tint = std::clamp(finite(fx.tint, 1.0), 0.0, 1.0);
    ChromaKey& key = t.chromaKey;
    key.color &= 0xFFFFFFu;
    key.similarity = std::clamp(finite(key.similarity, 0.40), 0.0, kMaxChromaDistance);
    key.smoothness = std::clamp(finite(key.smoothness, 0.10), 0.0, kMaxChromaDistance);
    key.spill = std::clamp(finite(key.spill, 0.40), 0.0, kMaxChromaDistance);
    return t;
}

bool setClipTransform(Project& project, ObjectId clip, const ClipTransform& transform) {
    const auto ref = project.findClip(clip);
    if (!ref || project.tracks[ref->track].kind != TrackKind::Video ||
        project.tracks[ref->track].locked) {
        return false;
    }
    Clip& c = project.tracks[ref->track].clips[ref->index];
    const ClipTransform clamped = clampTransform(transform);
    if (c.transform == clamped) {
        return false;
    }
    c.transform = clamped;
    return true;
}

// --- Keyframes ----------------------------------------------------------------------

namespace {

// Clip de video editable (existe y su pista no está bloqueada), o nullptr.
Clip* editableVideoClip(Project& project, ObjectId id) {
    const auto ref = project.findClip(id);
    if (!ref || project.tracks[ref->track].kind != TrackKind::Video ||
        project.tracks[ref->track].locked) {
        return nullptr;
    }
    return &project.tracks[ref->track].clips[ref->index];
}

bool nearlyEqual(double a, double b) {
    return std::abs(a - b) <= 1e-9 * std::max(1.0, std::max(std::abs(a), std::abs(b)));
}

// Crea o actualiza el keyframe en `mediaFrame`. Devuelve si cambió algo.
bool upsertKeyframe(std::vector<Keyframe>& keys, std::int64_t mediaFrame, double value) {
    const auto it = std::lower_bound(keys.begin(), keys.end(), mediaFrame,
                                     [](const Keyframe& k, std::int64_t f) { return k.frame < f; });
    if (it != keys.end() && it->frame == mediaFrame) {
        if (nearlyEqual(it->value, value)) {
            return false;
        }
        it->value = value;
        return true;
    }
    // Uno nuevo entre dos: con la curva del anterior (así no cambia el estilo del tramo).
    const Easing easing = it != keys.begin() ? (it - 1)->easing : Easing::Linear;
    keys.insert(it, Keyframe{mediaFrame, value, easing});
    return true;
}

} // namespace

bool setClipTransformAt(Project& project, ObjectId id, const ClipTransform& transform,
                        std::int64_t frame) {
    Clip* clip = editableVideoClip(project, id);
    if (!clip) {
        return false;
    }
    const ClipTransform before = transformAt(*clip, frame);
    const ClipTransform wanted = clampTransform(transform);
    const std::int64_t mediaFrame = clip->mediaFrameAt(frame);
    bool changed = false;
    ClipTransform fixed = wanted; // lo no animado, tal cual
    for (std::size_t i = 0; i < kAnimPropertyCount; ++i) {
        const auto p = static_cast<AnimProperty>(i);
        if (!clip->animation.animated(p)) {
            continue;
        }
        transformField(fixed, p) = transformField(clip->transform, p);
        const double value = transformField(wanted, p);
        if (!nearlyEqual(value, transformField(before, p))) {
            changed = upsertKeyframe(clip->animation.of(p), mediaFrame, value) || changed;
        }
    }
    if (fixed != clip->transform) {
        clip->transform = fixed;
        changed = true;
    }
    return changed;
}

bool setPropertyAnimated(Project& project, ObjectId id, AnimProperty property, bool animated,
                         std::int64_t frame) {
    Clip* clip = editableVideoClip(project, id);
    if (!clip || clip->animation.animated(property) == animated) {
        return false;
    }
    const double value = transformField(transformAt(*clip, frame), property);
    if (animated) {
        clip->animation.of(property).push_back({clip->mediaFrameAt(frame), value, Easing::Linear});
    } else {
        clip->animation.of(property).clear();
        transformField(clip->transform, property) = value;
        clip->transform = clampTransform(clip->transform);
    }
    return true;
}

bool setKeyframe(Project& project, ObjectId id, AnimProperty property, std::int64_t frame,
                 double value) {
    Clip* clip = editableVideoClip(project, id);
    if (!clip || !std::isfinite(value)) {
        return false;
    }
    return upsertKeyframe(clip->animation.of(property), clip->mediaFrameAt(frame), value);
}

bool removeKeyframe(Project& project, ObjectId id, AnimProperty property, std::int64_t frame) {
    Clip* clip = editableVideoClip(project, id);
    if (!clip) {
        return false;
    }
    auto& keys = clip->animation.of(property);
    const std::int64_t mediaFrame = clip->mediaFrameAt(frame);
    const auto it = std::find_if(keys.begin(), keys.end(),
                                 [mediaFrame](const Keyframe& k) { return k.frame == mediaFrame; });
    if (it == keys.end()) {
        return false;
    }
    const double value = it->value;
    keys.erase(it);
    if (keys.empty()) {
        transformField(clip->transform, property) = value;
        clip->transform = clampTransform(clip->transform);
    }
    return true;
}

bool setKeyframeEasing(Project& project, ObjectId id, std::int64_t frame, Easing easing) {
    Clip* clip = editableVideoClip(project, id);
    if (!clip) {
        return false;
    }
    const std::int64_t mediaFrame = clip->mediaFrameAt(frame);
    bool changed = false;
    for (auto& keys : clip->animation.keys) {
        for (Keyframe& k : keys) {
            if (k.frame == mediaFrame && k.easing != easing) {
                k.easing = easing;
                changed = true;
            }
        }
    }
    return changed;
}

bool moveKeyframes(Project& project, ObjectId id, std::int64_t from, std::int64_t to) {
    Clip* clip = editableVideoClip(project, id);
    if (!clip || from == to) {
        return false;
    }
    const std::int64_t a = clip->mediaFrameAt(from);
    const std::int64_t b = clip->mediaFrameAt(to);
    bool changed = false;
    for (auto& keys : clip->animation.keys) {
        const bool taken =
            std::any_of(keys.begin(), keys.end(), [b](const Keyframe& k) { return k.frame == b; });
        for (Keyframe& k : keys) {
            if (k.frame == a && !taken) {
                k.frame = b;
                changed = true;
            }
        }
        std::sort(keys.begin(), keys.end(),
                  [](const Keyframe& x, const Keyframe& y) { return x.frame < y.frame; });
    }
    return changed;
}

bool setClipAnimation(Project& project, ObjectId id, const ClipAnimation& animation) {
    Clip* clip = editableVideoClip(project, id);
    if (!clip || clip->animation == animation) {
        return false;
    }
    clip->animation = animation;
    for (auto& keys : clip->animation.keys) {
        std::sort(keys.begin(), keys.end(),
                  [](const Keyframe& x, const Keyframe& y) { return x.frame < y.frame; });
    }
    return true;
}

bool setClipVolume(Project& project, ObjectId clip, double volumeDb) {
    const auto ref = project.findClip(clip);
    if (!ref || project.tracks[ref->track].kind != TrackKind::Audio ||
        project.tracks[ref->track].locked || !std::isfinite(volumeDb)) {
        return false;
    }
    Clip& c = project.tracks[ref->track].clips[ref->index];
    const double clamped = std::clamp(volumeDb, kMinVolumeDb, kMaxVolumeDb);
    if (c.volumeDb == clamped) {
        return false;
    }
    c.volumeDb = clamped;
    return true;
}

bool setSequenceSettings(Project& project, int width, int height, FrameRate rate) {
    if (width < 16 || height < 16 || width > 8192 || height > 8192 || rate.num <= 0 ||
        rate.den <= 0) {
        return false;
    }
    // Lienzo par (como lo exporta el codificador).
    width &= ~1;
    height &= ~1;
    ProjectSettings& s = project.settings;
    const FrameRate old = s.frameRate;
    const bool sameRate = old.num * rate.den == rate.num * old.den;
    if (s.width == width && s.height == height && sameRate && !s.adoptCanvas && !s.adoptFrameRate) {
        return false;
    }
    s.width = width;
    s.height = height;
    s.adoptCanvas = false;
    s.adoptFrameRate = false;
    if (sameRate) {
        return true;
    }
    s.frameRate = rate;
    // Mismo instante en los fotogramas nuevos.
    const auto at = [&](std::int64_t frame) {
        return rescale(frame, old.frameDuration(), rate.frameDuration());
    };
    // Un tramo [start, start + length): sus dos bordes, para no abrir huecos ni solapes.
    const auto span = [&](std::int64_t& start, std::int64_t& length) {
        const std::int64_t end = at(start + length);
        start = at(start);
        length = std::max<std::int64_t>(1, end - start);
    };
    for (Track& track : project.tracks) {
        // Las transiciones, con el corte aún en su sitio (el inicio de B): antes y
        // después, con los mismos segundos.
        for (Transition& t : track.transitions) {
            const ObjectId edgeClip = t.to != 0 ? t.to : t.from;
            const auto clip = std::find_if(track.clips.begin(), track.clips.end(),
                                           [edgeClip](const Clip& c) { return c.id == edgeClip; });
            if (clip == track.clips.end()) {
                continue;
            }
            const std::int64_t cut = t.to != 0 ? clip->start : clip->end();
            t.before = std::max<std::int64_t>(0, at(cut) - at(cut - t.before));
            t.after = std::max<std::int64_t>(0, at(cut + t.after) - at(cut));
            t.params.durationFrames = std::max<std::int64_t>(1, t.before + t.after);
        }
        for (Clip& clip : track.clips) {
            const std::int64_t oldIn = clip.in;
            span(clip.start, clip.length);
            clip.in = at(oldIn);
            for (auto& keys : clip.animation.keys) {
                for (Keyframe& k : keys) {
                    k.frame = at(k.frame);
                }
                // Dos que caen en el mismo fotograma nuevo: se queda el último.
                for (std::size_t i = keys.size(); i-- > 1;) {
                    if (keys[i - 1].frame == keys[i].frame) {
                        keys.erase(keys.begin() + static_cast<std::ptrdiff_t>(i - 1));
                    }
                }
            }
            if (clip.effect) {
                clip.effect->durationFrames =
                    std::max<std::int64_t>(1, at(clip.effect->durationFrames));
            }
        }
    }
    for (CaptionTrack& track : project.captionTracks) {
        for (Caption& c : track.captions) {
            const std::int64_t oldStart = c.start;
            span(c.start, c.length);
            for (CaptionWord& w : c.words) {
                w.start = at(oldStart + w.start) - c.start;
                w.end = at(oldStart + w.end) - c.start;
            }
        }
    }
    for (Marker& m : project.markers) {
        m.frame = at(m.frame);
    }
    return true;
}

bool setClipAudioStream(Project& project, ObjectId clip, int stream) {
    const auto ref = project.findClip(clip);
    if (!ref || project.tracks[ref->track].kind != TrackKind::Audio ||
        project.tracks[ref->track].locked || stream < -1) {
        return false;
    }
    Clip& c = project.tracks[ref->track].clips[ref->index];
    if (c.audioStream == stream) {
        return false;
    }
    c.audioStream = stream;
    return true;
}

std::vector<ObjectId> separateAudioStreams(Project& project, ObjectId clip, int streams, int main) {
    const auto ref = project.findClip(clip);
    if (!ref || project.tracks[ref->track].kind != TrackKind::Audio ||
        project.tracks[ref->track].locked || streams < 2 || main < 0 || main >= streams) {
        return {};
    }
    Clip& c = project.tracks[ref->track].clips[ref->index];
    if (c.audioStream < 0) {
        c.audioStream = main;
    }
    const Clip original = c; // `c` deja de valer al añadir pistas o clips
    std::vector<ObjectId> created;
    for (int s = 0; s < streams; ++s) {
        if (s == original.audioStream) {
            continue;
        }
        std::optional<std::size_t> target;
        for (std::size_t t = ref->track + 1; t < project.tracks.size(); ++t) {
            const Track& candidate = project.tracks[t];
            if (candidate.kind == TrackKind::Audio && !candidate.locked &&
                std::none_of(candidate.clips.begin(), candidate.clips.end(), [&](const Clip& o) {
                    return o.start < original.end() && o.end() > original.start;
                })) {
                target = t;
                break;
            }
        }
        if (!target) {
            target = addTrack(project, TrackKind::Audio);
        }
        Clip copy = original;
        copy.id = newId(project);
        copy.link = 0;
        copy.audioStream = s;
        insertSorted(project.tracks[*target], copy);
        created.push_back(copy.id);
    }
    return created;
}

bool unlinkClips(Project& project, const std::vector<ObjectId>& clips) {
    bool changed = false;
    for (ObjectId id : clips) {
        Clip* clip = findMutable(project, id);
        if (!clip || clip->link == 0 || inLockedTrack(project, id) ||
            inLockedTrack(project, clip->link)) {
            continue;
        }
        if (Clip* partner = findMutable(project, clip->link)) {
            partner->link = 0;
        }
        clip->link = 0;
        changed = true;
    }
    return changed;
}

bool linkEffectSound(Project& project, ObjectId effect, ObjectId sound) {
    const auto e = project.findClip(effect);
    const auto a = project.findClip(sound);
    if (!e || !a || inLockedTrack(project, effect) || inLockedTrack(project, sound)) {
        return false;
    }
    const Track& effectTrack = project.tracks[e->track];
    const Track& soundTrack = project.tracks[a->track];
    if (!effectSoundPair(effectTrack.clips[e->index], effectTrack.kind, soundTrack.clips[a->index],
                         soundTrack.kind)) {
        return false;
    }
    unlinkClips(project, {effect, sound});
    findMutable(project, effect)->link = sound;
    findMutable(project, sound)->link = effect;
    return true;
}

// --- Transiciones -------------------------------------------------------------------

TransitionLimits transitionLimits(const Project& project, ObjectId transition) {
    const Transition* t = project.transition(transition);
    return t ? limitsIn(project, *t) : TransitionLimits{};
}

ObjectId addTransition(Project& project, std::size_t track, std::int64_t cut,
                       const TransitionParams& params) {
    if (track >= project.tracks.size() || project.tracks[track].kind != TrackKind::Video ||
        project.tracks[track].locked) {
        return 0;
    }
    Track& target = project.tracks[track];
    const Clip* a = nullptr;
    const Clip* b = nullptr;
    for (const Clip& clip : target.clips) {
        if (clip.end() == cut) {
            a = &clip;
        }
        if (clip.start == cut) {
            b = &clip;
        }
    }
    if (!a || !b) {
        return 0;
    }
    // La que ya hubiera en ese corte (o pegada al final de A o al inicio de B) se convierte
    // en esta y conserva su sonido; las demás de esos bordes se quitan.
    Transition* reuse = nullptr;
    for (Transition& existing : target.transitions) {
        if (existing.to == b->id || existing.from == a->id) {
            if (reuse == nullptr) {
                reuse = &existing;
            } else {
                existing.id = 0; // se quita abajo
            }
        }
    }
    std::erase_if(target.transitions, [](const Transition& t) { return t.id == 0; });
    for (Transition& existing : target.transitions) {
        if (existing.to == b->id || existing.from == a->id) {
            existing.from = a->id;
            existing.to = b->id;
            TransitionParams changed = params;
            changed.variant = TransitionVariant::Cut;
            existing.params = changed;
            const auto [before, after] = centered(std::max(params.durationFrames, kMinTransition),
                                                  limitsIn(project, existing));
            existing.before = before;
            existing.after = after;
            existing.params.durationFrames = existing.length();
            fixTransitions(project, {});
            return project.transition(existing.id) ? existing.id : 0;
        }
    }
    Transition t;
    t.id = newId(project);
    t.from = a->id;
    t.to = b->id;
    t.params = params;
    t.params.variant = TransitionVariant::Cut;
    const auto [before, after] =
        centered(std::max(params.durationFrames, kMinTransition), limitsIn(project, t));
    if (before + after < kMinTransition) {
        return 0;
    }
    t.before = before;
    t.after = after;
    t.params.durationFrames = t.length();
    target.transitions.push_back(t);
    fixTransitions(project, {});
    return project.transition(t.id) ? t.id : 0;
}

bool removeTransition(Project& project, ObjectId transition, bool withSound) {
    const auto ref = project.findTransition(transition);
    if (!ref || project.tracks[ref->track].locked) {
        return false;
    }
    Track& track = project.tracks[ref->track];
    const ObjectId sound = track.transitions[ref->index].sound;
    track.transitions.erase(track.transitions.begin() + static_cast<std::ptrdiff_t>(ref->index));
    if (withSound && sound != 0) {
        removeClips(project, {sound}); // si su pista está bloqueada, se queda
    }
    return true;
}

ObjectId attachTransition(Project& project, ObjectId clipId, TransitionVariant variant,
                          const TransitionParams& params) {
    const auto ref = project.findClip(clipId);
    if (!ref || variant == TransitionVariant::Cut || !hasVariants(params.type)) {
        return 0;
    }
    Track& track = project.tracks[ref->track];
    const Clip& clip = track.clips[ref->index];
    if (track.kind != TrackKind::Video || track.locked || !attachable(&clip)) {
        return 0;
    }
    const bool in = variant == TransitionVariant::In;
    // La que ya tuviera ese borde se sustituye (conserva su id y su sonido).
    ObjectId id = 0;
    ObjectId sound = 0;
    std::erase_if(track.transitions, [&](const Transition& t) {
        const bool sameEdge = in ? t.to == clipId : t.from == clipId;
        if (sameEdge && id == 0) {
            id = t.id;
            sound = t.sound;
        }
        return sameEdge;
    });
    Transition t;
    t.id = id != 0 ? id : newId(project);
    t.from = in ? 0 : clipId;
    t.to = in ? clipId : 0;
    t.sound = sound;
    t.params = params;
    t.params.variant = variant;
    const TransitionLimits limits = limitsIn(project, t);
    const std::int64_t length = std::max(params.durationFrames, kMinTransition);
    t.before = in ? 0 : std::min(length, limits.maxBefore);
    t.after = in ? std::min(length, limits.maxAfter) : 0;
    if (t.length() < kMinTransition) {
        return 0;
    }
    t.params.durationFrames = t.length();
    track.transitions.push_back(t);
    fixTransitions(project, {});
    return project.transition(t.id) ? t.id : 0;
}

bool setTransitionVariant(Project& project, ObjectId transition, TransitionVariant variant) {
    const auto ref = project.findTransition(transition);
    if (!ref || project.tracks[ref->track].locked) {
        return false;
    }
    Track& track = project.tracks[ref->track];
    const Transition current = track.transitions[ref->index];
    if (variantOf(current) == variant) {
        return false;
    }
    TransitionParams params = current.params;
    params.durationFrames = current.length();
    if (variant == TransitionVariant::Cut) {
        // Al corte de su borde: hace falta un clip pegado al otro lado.
        const Clip* clip = project.clip(current.from != 0 ? current.from : current.to);
        if (!clip) {
            return false;
        }
        const std::int64_t cut = current.to != 0 ? clip->start : clip->end();
        const bool neighbour = std::any_of(track.clips.begin(), track.clips.end(),
                                           [&](const Clip& c) {
                                               return c.id != clip->id &&
                                                      (c.end() == cut || c.start == cut);
                                           });
        if (!neighbour) {
            return false;
        }
        const ObjectId sound = current.sound;
        track.transitions.erase(track.transitions.begin() + static_cast<std::ptrdiff_t>(ref->index));
        const ObjectId created = addTransition(project, ref->track, cut, params);
        if (created == 0) {
            return false;
        }
        if (Transition* t = findTransitionMutable(project, created); t && t->sound == 0) {
            t->sound = sound;
        }
        return true;
    }
    if (!hasVariants(params.type)) {
        return false;
    }
    // Entrada o salida: del clip que la lleva (de una de corte, B para la entrada y A para
    // la salida).
    const bool in = variant == TransitionVariant::In;
    const ObjectId clip = in ? (current.to != 0 ? current.to : current.from)
                             : (current.from != 0 ? current.from : current.to);
    Transition& t = track.transitions[ref->index];
    t.from = in ? 0 : clip;
    t.to = in ? clip : 0;
    t.params.variant = variant;
    // Las demás de ese borde se quitan.
    const ObjectId keep = t.id;
    std::erase_if(track.transitions, [&](const Transition& other) {
        return other.id != keep && (in ? other.to == clip : other.from == clip);
    });
    Transition* updated = findTransitionMutable(project, keep);
    const TransitionLimits limits = limitsIn(project, *updated);
    const std::int64_t length = std::max(params.durationFrames, kMinTransition);
    updated->before = in ? 0 : std::min(length, limits.maxBefore);
    updated->after = in ? std::min(length, limits.maxAfter) : 0;
    updated->params.durationFrames = updated->length();
    fixTransitions(project, {});
    return project.transition(keep) != nullptr;
}

bool setTransitionParams(Project& project, ObjectId transition, const TransitionParams& params) {
    Transition* t = findTransitionMutable(project, transition);
    if (!t || transitionLocked(project, transition)) {
        return false;
    }
    TransitionParams changed = params;
    changed.durationFrames = t->length();
    // La variante va con cómo está pegada (setTransitionVariant); pegada a un solo clip,
    // solo tipos con entrada y salida.
    changed.variant = t->params.variant;
    if (changed.variant != TransitionVariant::Cut && !hasVariants(changed.type)) {
        return false;
    }
    changed.intensity = std::clamp(changed.intensity, 0.0, 1.0);
    changed.blur = std::clamp(changed.blur, 0.0, 1.0);
    if (t->params == changed) {
        return false;
    }
    t->params = changed;
    return true;
}

bool setTransitionLength(Project& project, ObjectId transition, std::int64_t before,
                         std::int64_t after) {
    Transition* t = findTransitionMutable(project, transition);
    if (!t || transitionLocked(project, transition)) {
        return false;
    }
    const TransitionLimits limits = limitsIn(project, *t);
    before = std::clamp<std::int64_t>(before, 0, limits.maxBefore);
    after = std::clamp<std::int64_t>(after, 0, limits.maxAfter);
    if (before + after < kMinTransition || (before == t->before && after == t->after)) {
        return false;
    }
    t->before = before;
    t->after = after;
    t->params.durationFrames = t->length();
    return true;
}

ObjectId placeSoundHit(Project& project, ObjectId soundMedia, std::int64_t hit,
                       std::int64_t hitFrames, double volumeDb) {
    const MediaItem* item = project.findMedia(soundMedia);
    if (!item || !item->hasAudio || hit < 0) {
        return 0;
    }
    const std::int64_t length = project.mediaFrames(*item);
    if (length <= 0) {
        return 0;
    }
    // El golpe del sonido cae en `hit` (si empezaría antes del 0, se recorta).
    const std::int64_t start = std::max<std::int64_t>(0, hit - hitFrames);
    const std::int64_t in = start - (hit - hitFrames);
    if (in >= length) {
        return 0;
    }
    // Primera pista de audio sin nada en ese tramo; si no hay, una nueva debajo.
    const std::int64_t end = start + (length - in);
    std::size_t number = 0;
    for (;; ++number) {
        const auto index = project.trackIndex(TrackKind::Audio, number);
        if (!index) {
            break; // placeClip la crea
        }
        const Track& track = project.tracks[*index];
        const bool free = !track.locked &&
                          std::none_of(track.clips.begin(), track.clips.end(), [&](const Clip& c) {
                              return c.start < end && c.end() > start;
                          });
        if (free) {
            break;
        }
    }
    const ObjectId clip =
        placeClip(project, soundMedia, start, in, length - in, {.video = 0, .audio = number});
    if (clip != 0) {
        setClipVolume(project, clip, volumeDb);
    }
    return clip;
}

ObjectId placeTransitionSound(Project& project, ObjectId transition, ObjectId soundMedia,
                              std::int64_t hitFrames, double volumeDb) {
    const Transition* t = project.transition(transition);
    if (!t || transitionLocked(project, transition)) {
        return 0;
    }
    const std::int64_t cut = project.cutOf(*t);
    if (cut < 0) {
        return 0;
    }
    const ObjectId previous = t->sound;
    if (previous != 0) {
        removeClips(project, {previous});
    }
    const ObjectId clip = placeSoundHit(project, soundMedia, cut, hitFrames, volumeDb);
    if (clip == 0) {
        return 0;
    }
    if (Transition* mutableT = findTransitionMutable(project, transition)) {
        mutableT->sound = clip;
    }
    return clip;
}

std::vector<ObjectId> withLinked(const Project& project, const std::vector<ObjectId>& clips) {
    std::vector<ObjectId> result;
    auto add = [&](ObjectId id) {
        if (id != 0 && !contains(result, id) && project.clip(id)) {
            result.push_back(id);
        }
    };
    for (ObjectId id : clips) {
        if (const Clip* clip = project.clip(id)) {
            add(id);
            add(clip->link);
        }
    }
    return result;
}

void repairLinks(Project& project) {
    fixLinks(project, {});
}

void linkMatchingClips(Project& project) {
    for (Track& track : project.tracks) {
        for (Clip& clip : track.clips) {
            clip.link = 0;
        }
    }
    const auto videoIndex = project.trackIndex(TrackKind::Video, 0);
    const auto audioIndex = project.trackIndex(TrackKind::Audio, 0);
    if (!videoIndex || !audioIndex) {
        return;
    }
    auto& video = project.tracks[*videoIndex].clips;
    auto& audio = project.tracks[*audioIndex].clips;
    std::size_t j = 0;
    for (Clip& v : video) {
        while (j < audio.size() && audio[j].start < v.start) {
            ++j;
        }
        if (j < audio.size() && sameRange(audio[j], v)) {
            v.link = audio[j].id;
            audio[j].link = v.id;
        }
    }
}

// --- Edición con rizo -------------------------------------------------------------

std::int64_t previousEdit(const Project& project, std::int64_t frame) {
    std::int64_t best = 0;
    for (const Track& track : project.tracks) {
        if (track.locked) {
            continue;
        }
        for (const Clip& clip : track.clips) {
            for (const std::int64_t edge : {clip.start, clip.end()}) {
                if (edge < frame) {
                    best = std::max(best, edge);
                }
            }
        }
    }
    return best;
}

std::optional<std::int64_t> nextEdit(const Project& project, std::int64_t frame) {
    std::optional<std::int64_t> best;
    for (const Track& track : project.tracks) {
        if (track.locked) {
            continue;
        }
        for (const Clip& clip : track.clips) {
            for (const std::int64_t edge : {clip.start, clip.end()}) {
                if (edge > frame && (!best || edge < *best)) {
                    best = edge;
                }
            }
        }
    }
    return best;
}

namespace {

// ¿Está vacío [from, to) en todas las pistas no bloqueadas?
bool rangeFree(const Project& project, std::int64_t from, std::int64_t to) {
    for (const Track& track : project.tracks) {
        if (track.locked) {
            continue;
        }
        for (const Clip& clip : track.clips) {
            if (clip.start < to && clip.end() > from) {
                return false;
            }
        }
    }
    return true;
}

// Quita de la pista de subtítulos el tramo [from, to) y adelanta lo que sigue. Los que
// lo cruzan se recortan (y pierden las palabras que caían dentro).
bool extractCaptions(CaptionTrack& track, std::int64_t from, std::int64_t to) {
    const std::int64_t length = to - from;
    bool changed = false;
    std::vector<Caption> kept;
    for (Caption c : track.captions) {
        if (c.end() <= from) {
            kept.push_back(std::move(c));
            continue;
        }
        changed = true;
        if (c.start >= to) {
            c.start -= length;
            kept.push_back(std::move(c));
            continue;
        }
        // Lo que queda antes y después del tramo quitado, unido.
        const std::int64_t before = std::max<std::int64_t>(0, from - c.start);
        const std::int64_t after = std::max<std::int64_t>(0, c.end() - to);
        if (before + after <= 0) {
            continue; // estaba entero dentro
        }
        // Nuevo inicio; las palabras se recolocan en tiempo absoluto.
        const std::int64_t newStart = before > 0 ? c.start : from;
        std::vector<CaptionWord> words;
        for (CaptionWord w : c.words) {
            const std::int64_t a = c.start + w.start;
            const std::int64_t b = c.start + w.end;
            if (b <= from) {
                w.start = a - newStart;
                w.end = b - newStart;
                words.push_back(std::move(w));
            } else if (a >= to) {
                w.start = a - length - newStart;
                w.end = b - length - newStart;
                words.push_back(std::move(w));
            }
        }
        if (!c.words.empty() && words.empty()) {
            continue; // se quitaron todas sus palabras
        }
        if (!c.words.empty() && words.size() != c.words.size()) {
            std::string text;
            for (const CaptionWord& w : words) {
                text += (text.empty() ? "" : " ") + w.text;
            }
            c.text = text;
        }
        c.words = std::move(words);
        c.start = newStart;
        c.length = before + after;
        kept.push_back(std::move(c));
    }
    track.captions = std::move(kept);
    return changed;
}

void sortMarkers(Project& project) {
    std::stable_sort(project.markers.begin(), project.markers.end(),
                     [](const Marker& a, const Marker& b) { return a.frame < b.frame; });
}

} // namespace

bool extractRange(Project& project, std::int64_t from, std::int64_t to) {
    from = std::max<std::int64_t>(0, from);
    if (to <= from) {
        return false;
    }
    const std::int64_t length = to - from;
    bool changed = false;
    Splits splits;
    for (std::size_t t = 0; t < project.tracks.size(); ++t) {
        if (project.tracks[t].locked) {
            continue;
        }
        const std::vector<Clip> before = project.tracks[t].clips;
        clearRange(project, t, from, to, splits);
        for (Clip& clip : project.tracks[t].clips) {
            if (clip.start >= to) {
                clip.start -= length;
            }
        }
        changed = changed || project.tracks[t].clips != before;
    }
    for (Marker& marker : project.markers) {
        if (marker.frame >= to) {
            marker.frame -= length;
            changed = true;
        } else if (marker.frame > from) {
            marker.frame = from; // estaba en lo que se quitó: queda en el corte
            changed = true;
        }
    }
    for (CaptionTrack& track : project.captionTracks) {
        if (!track.locked) {
            changed = extractCaptions(track, from, to) || changed;
        }
    }
    if (!changed) {
        return false;
    }
    sortMarkers(project);
    fixLinks(project, splits);
    return true;
}

bool rippleTrimPrevious(Project& project, std::int64_t frame) {
    if (frame <= 0) {
        return false;
    }
    return extractRange(project, previousEdit(project, frame), frame);
}

bool rippleTrimNext(Project& project, std::int64_t frame) {
    const std::optional<std::int64_t> next = nextEdit(project, frame);
    return next && extractRange(project, frame, *next);
}

RippleResult rippleDelete(Project& project, const std::vector<ObjectId>& clips) {
    std::vector<ObjectId> group = withLinked(project, clips);
    std::erase_if(group, [&project](ObjectId id) { return inLockedTrack(project, id); });
    if (group.empty()) {
        return RippleResult::Nothing;
    }
    // Tramos que ocupaban los clips quitados, unidos si se tocan o se solapan.
    std::vector<Gap> ranges;
    for (ObjectId id : group) {
        const Clip* clip = project.clip(id);
        ranges.push_back({clip->start, clip->end()});
    }
    std::sort(ranges.begin(), ranges.end(),
              [](const Gap& a, const Gap& b) { return a.start < b.start; });
    std::vector<Gap> merged;
    for (const Gap& r : ranges) {
        if (!merged.empty() && r.start <= merged.back().end) {
            merged.back().end = std::max(merged.back().end, r.end);
        } else {
            merged.push_back(r);
        }
    }
    removeClips(project, group);
    // De derecha a izquierda: cerrar un hueco no mueve los anteriores.
    bool blocked = false;
    for (auto it = merged.rbegin(); it != merged.rend(); ++it) {
        if (rangeFree(project, it->start, it->end)) {
            extractRange(project, it->start, it->end);
        } else {
            blocked = true;
        }
    }
    return blocked ? RippleResult::Blocked : RippleResult::Closed;
}

std::optional<Gap> gapAt(const Project& project, std::size_t track, std::int64_t frame) {
    if (track >= project.tracks.size() || frame < 0) {
        return std::nullopt;
    }
    std::int64_t start = 0;
    for (const Clip& clip : project.tracks[track].clips) {
        if (clip.start <= frame && frame < clip.end()) {
            return std::nullopt; // hay un clip
        }
        if (clip.end() <= frame) {
            start = std::max(start, clip.end());
        } else if (clip.start > frame) {
            return Gap{start, clip.start};
        }
    }
    return std::nullopt; // después no hay nada: no es un hueco
}

RippleResult closeGap(Project& project, std::size_t track, std::int64_t frame) {
    const std::optional<Gap> gap = gapAt(project, track, frame);
    if (!gap || project.tracks[track].locked) {
        return RippleResult::Nothing;
    }
    if (!rangeFree(project, gap->start, gap->end)) {
        return RippleResult::Blocked;
    }
    return extractRange(project, gap->start, gap->end) ? RippleResult::Closed
                                                       : RippleResult::Nothing;
}

// --- Marcadores --------------------------------------------------------------------

ObjectId addMarker(Project& project, std::int64_t frame, std::string name) {
    if (frame < 0 || std::any_of(project.markers.begin(), project.markers.end(),
                                 [frame](const Marker& m) { return m.frame == frame; })) {
        return 0;
    }
    Marker marker;
    marker.id = newId(project);
    marker.frame = frame;
    marker.name = std::move(name);
    project.markers.push_back(std::move(marker));
    const ObjectId id = project.markers.back().id;
    sortMarkers(project);
    return id;
}

bool removeMarker(Project& project, ObjectId marker) {
    return std::erase_if(project.markers, [marker](const Marker& m) { return m.id == marker; }) > 0;
}

bool renameMarker(Project& project, ObjectId marker, std::string name) {
    for (Marker& m : project.markers) {
        if (m.id == marker && m.name != name) {
            m.name = std::move(name);
            return true;
        }
    }
    return false;
}

bool moveMarker(Project& project, ObjectId marker, std::int64_t frame) {
    frame = std::max<std::int64_t>(0, frame);
    for (Marker& m : project.markers) {
        if (m.id == marker && m.frame != frame) {
            m.frame = frame;
            sortMarkers(project);
            return true;
        }
    }
    return false;
}

// --- Subtítulos -------------------------------------------------------------------

namespace {

Caption* findCaptionMutable(Project& project, ObjectId id) {
    const auto ref = project.findCaption(id);
    return ref ? &project.captionTracks[ref->track].captions[ref->index] : nullptr;
}

bool captionLocked(const Project& project, ObjectId id) {
    const auto ref = project.findCaption(id);
    return !ref || project.captionTracks[ref->track].locked;
}

// Ordena y recorta los solapes (cada uno empieza donde acaba el anterior, como mínimo).
void normalizeCaptions(std::vector<Caption>& captions) {
    std::stable_sort(captions.begin(), captions.end(),
                     [](const Caption& a, const Caption& b) { return a.start < b.start; });
    std::vector<Caption> result;
    for (Caption& c : captions) {
        c.start = std::max<std::int64_t>(0, c.start);
        c.length = std::max<std::int64_t>(1, c.length);
        if (!result.empty() && c.start < result.back().end()) {
            Caption& previous = result.back();
            if (c.start <= previous.start) {
                c.start = previous.end(); // empieza igual: se pone detrás
            } else {
                previous.length = c.start - previous.start;
                std::erase_if(previous.words, [&previous](const CaptionWord& w) {
                    return w.start >= previous.length;
                });
                for (CaptionWord& w : previous.words) {
                    w.end = std::min(w.end, previous.length);
                }
            }
        }
        result.push_back(std::move(c));
    }
    captions = std::move(result);
}

// Límites libres alrededor del subtítulo `index` de la pista: [fin del anterior, inicio
// del siguiente) (el siguiente: sin límite si es el último).
std::pair<std::int64_t, std::int64_t> captionRoom(const CaptionTrack& track, std::size_t index) {
    const std::int64_t low = index > 0 ? track.captions[index - 1].end() : 0;
    const std::int64_t high = index + 1 < track.captions.size()
                                  ? track.captions[index + 1].start
                                  : std::numeric_limits<std::int64_t>::max();
    return {low, high};
}

} // namespace

std::int64_t mediaEnd(const Project& project) {
    std::int64_t end = 0;
    for (const Track& track : project.tracks) {
        if (!track.clips.empty()) {
            end = std::max(end, track.clips.back().end());
        }
    }
    return end;
}

void limitCaptionsTo(std::vector<Caption>& captions, std::int64_t end) {
    if (end > 0 && !captions.empty() && captions.back().end() > end &&
        captions.back().start < end) {
        Caption& last = captions.back();
        last.length = end - last.start;
        for (CaptionWord& w : last.words) {
            w.end = std::min(w.end, last.length);
            w.start = std::min(w.start, w.end - 1);
        }
    }
}

CaptionStyle clampCaptionStyle(CaptionStyle style) {
    auto finite = [](double value, double fallback) {
        return std::isfinite(value) ? value : fallback;
    };
    const CaptionStyle d;
    if (style.font.empty()) {
        style.font = d.font;
    }
    style.size = std::clamp(finite(style.size, d.size), 8.0, 400.0);
    style.outline = std::clamp(finite(style.outline, d.outline), 0.0, 40.0);
    style.shadow = std::clamp(finite(style.shadow, d.shadow), 0.0, 1.0);
    style.box = std::clamp(finite(style.box, d.box), 0.0, 1.0);
    style.x = std::clamp(finite(style.x, d.x), 0.0, 1.0);
    style.y = std::clamp(finite(style.y, d.y), 0.0, 1.0);
    style.maxWidth = std::clamp(finite(style.maxWidth, d.maxWidth), 0.1, 1.0);
    style.align = std::clamp(style.align, -1, 1);
    style.color &= 0xFFFFFFu;
    style.outlineColor &= 0xFFFFFFu;
    style.shadowColor &= 0xFFFFFFu;
    style.boxColor &= 0xFFFFFFu;
    return style;
}

std::size_t addCaptionTrack(Project& project, const CaptionStyle& style) {
    CaptionTrack track;
    track.style = clampCaptionStyle(style);
    project.captionTracks.push_back(std::move(track));
    return project.captionTracks.size() - 1;
}

bool removeCaptionTrack(Project& project, std::size_t track) {
    if (track >= project.captionTracks.size() || project.captionTracks[track].locked) {
        return false;
    }
    project.captionTracks.erase(project.captionTracks.begin() + static_cast<std::ptrdiff_t>(track));
    return true;
}

bool setCaptionTrackHidden(Project& project, std::size_t track, bool hidden) {
    if (track >= project.captionTracks.size() || project.captionTracks[track].hidden == hidden) {
        return false;
    }
    project.captionTracks[track].hidden = hidden;
    return true;
}

bool setCaptionTrackLocked(Project& project, std::size_t track, bool locked) {
    if (track >= project.captionTracks.size() || project.captionTracks[track].locked == locked) {
        return false;
    }
    project.captionTracks[track].locked = locked;
    return true;
}

bool setCaptions(Project& project, std::size_t track, std::vector<Caption> captions) {
    if (track >= project.captionTracks.size() || project.captionTracks[track].locked) {
        return false;
    }
    for (Caption& c : captions) {
        c.id = newId(project);
        if (c.style) {
            c.style = clampCaptionStyle(*c.style);
        }
    }
    normalizeCaptions(captions);
    if (project.captionTracks[track].captions == captions) {
        return false;
    }
    project.captionTracks[track].captions = std::move(captions);
    return true;
}

ObjectId addCaption(Project& project, std::size_t track, std::int64_t start, std::int64_t length,
                    std::string text) {
    if (track >= project.captionTracks.size() || project.captionTracks[track].locked || start < 0 ||
        length <= 0) {
        return 0;
    }
    std::vector<Caption>& list = project.captionTracks[track].captions;
    if (project.captionAt(track, start)) {
        return 0; // ya hay uno ahí
    }
    const auto next = std::find_if(list.begin(), list.end(),
                                   [start](const Caption& c) { return c.start > start; });
    if (next != list.end()) {
        length = std::min(length, next->start - start);
    }
    Caption caption;
    caption.id = newId(project);
    caption.start = start;
    caption.length = length;
    caption.text = std::move(text);
    const ObjectId id = caption.id;
    list.insert(next, std::move(caption));
    return id;
}

bool removeCaptions(Project& project, const std::vector<ObjectId>& captions) {
    bool changed = false;
    for (CaptionTrack& track : project.captionTracks) {
        if (track.locked) {
            continue;
        }
        changed =
            std::erase_if(track.captions,
                          [&captions](const Caption& c) { return contains(captions, c.id); }) > 0 ||
            changed;
    }
    return changed;
}

bool setCaptionText(Project& project, ObjectId id, std::string text) {
    Caption* c = captionLocked(project, id) ? nullptr : findCaptionMutable(project, id);
    if (!c || c->text == text) {
        return false;
    }
    c->text = std::move(text);
    c->words.clear();
    return true;
}

bool moveCaption(Project& project, ObjectId id, std::int64_t start) {
    const auto ref = project.findCaption(id);
    if (!ref || project.captionTracks[ref->track].locked) {
        return false;
    }
    CaptionTrack& track = project.captionTracks[ref->track];
    const auto [low, high] = captionRoom(track, ref->index);
    Caption& c = track.captions[ref->index];
    start = std::max(start, low);
    if (high != std::numeric_limits<std::int64_t>::max()) {
        start = std::min(start, high - c.length);
    }
    if (start < low || start == c.start) {
        return false; // no cabe donde está (no debería pasar) o no se mueve
    }
    c.start = start;
    return true;
}

bool trimCaption(Project& project, ObjectId id, std::int64_t start, std::int64_t end) {
    const auto ref = project.findCaption(id);
    if (!ref || project.captionTracks[ref->track].locked) {
        return false;
    }
    CaptionTrack& track = project.captionTracks[ref->track];
    const auto [low, high] = captionRoom(track, ref->index);
    Caption& c = track.captions[ref->index];
    start = std::max(start, low);
    end = std::min(end, high);
    if (end - start < 1 || (start == c.start && end == c.end())) {
        return false;
    }
    // Las palabras siguen en su sitio de la línea de tiempo; las que se salen se quitan.
    const std::int64_t shift = c.start - start;
    const std::int64_t length = end - start;
    std::vector<CaptionWord> words;
    for (CaptionWord w : c.words) {
        w.start += shift;
        w.end += shift;
        if (w.end > 0 && w.start < length) {
            w.start = std::max<std::int64_t>(w.start, 0);
            w.end = std::min(w.end, length);
            words.push_back(std::move(w));
        }
    }
    c.words = std::move(words);
    c.start = start;
    c.length = length;
    return true;
}

namespace {

// Las palabras del subtítulo que van a cada lado de `offset` (fotogramas desde su
// inicio): las de la izquierda, en orden. Con tiempos, por el centro de cada palabra; sin
// ellos (o si no cuadran con el texto), en proporción a su longitud, con al menos una
// palabra a cada lado.
std::size_t wordsBefore(const Caption& c, const std::vector<std::string_view>& words,
                        std::int64_t offset) {
    if (!c.words.empty() && c.words.size() == words.size()) {
        std::size_t count = 0;
        for (const CaptionWord& w : c.words) {
            if (w.start + w.end <= 2 * offset) {
                ++count;
            }
        }
        return count;
    }
    if (words.size() < 2) {
        return words.size();
    }
    std::int64_t total = 0;
    for (const std::string_view w : words) {
        total += static_cast<std::int64_t>(utf8Length(w)) + 1;
    }
    std::size_t count = 0;
    std::int64_t done = 0;
    for (const std::string_view w : words) {
        const std::int64_t size = static_cast<std::int64_t>(utf8Length(w)) + 1;
        // La palabra va a la izquierda si su centro queda antes del corte.
        if ((2 * done + size) * c.length > 2 * offset * total) {
            break;
        }
        done += size;
        ++count;
    }
    return std::clamp<std::size_t>(count, 1, words.size() - 1);
}

// Palabras del texto (separadas por espacios o saltos de línea), sin copiarlas.
std::vector<std::string_view> textWords(std::string_view text) {
    std::vector<std::string_view> words;
    std::size_t i = 0;
    while (i < text.size()) {
        while (i < text.size() && std::isspace(static_cast<unsigned char>(text[i]))) {
            ++i;
        }
        const std::size_t begin = i;
        while (i < text.size() && !std::isspace(static_cast<unsigned char>(text[i]))) {
            ++i;
        }
        if (i > begin) {
            words.push_back(text.substr(begin, i - begin));
        }
    }
    return words;
}

// Recorta los espacios del principio y del final.
std::string trimmed(std::string_view text) {
    while (!text.empty() && std::isspace(static_cast<unsigned char>(text.front()))) {
        text.remove_prefix(1);
    }
    while (!text.empty() && std::isspace(static_cast<unsigned char>(text.back()))) {
        text.remove_suffix(1);
    }
    return std::string(text);
}

} // namespace

std::pair<std::int64_t, std::int64_t> captionEdgeRoom(const Project& project, ObjectId id) {
    const auto ref = project.findCaption(id);
    if (!ref) {
        return {0, 0};
    }
    const std::vector<Caption>& list = project.captionTracks[ref->track].captions;
    const Caption& c = list[ref->index];
    auto [low, high] = captionRoom(project.captionTracks[ref->track], ref->index);
    if (ref->index > 0 && list[ref->index - 1].end() == c.start) {
        low = list[ref->index - 1].start + 1;
    }
    if (ref->index + 1 < list.size() && list[ref->index + 1].start == c.end()) {
        high = list[ref->index + 1].end() - 1;
    }
    return {low, high};
}

bool trimCaptionEdge(Project& project, ObjectId id, bool end, std::int64_t frame) {
    const auto ref = project.findCaption(id);
    if (!ref || project.captionTracks[ref->track].locked) {
        return false;
    }
    const std::vector<Caption>& list = project.captionTracks[ref->track].captions;
    const Caption c = list[ref->index];
    const auto [low, high] = captionEdgeRoom(project, id);
    if (end) {
        frame = std::clamp(frame, c.start + 1, std::max(c.start + 1, high));
        if (frame == c.end()) {
            return false;
        }
        const bool touching = ref->index + 1 < list.size() && list[ref->index + 1].start == c.end();
        if (!touching) {
            return trimCaption(project, id, c.start, frame);
        }
        const Caption next = list[ref->index + 1];
        // Primero el que se acorta, para que el otro tenga sitio.
        if (frame > c.end()) {
            return trimCaption(project, next.id, frame, next.end()) &&
                   trimCaption(project, id, c.start, frame);
        }
        return trimCaption(project, id, c.start, frame) &&
               trimCaption(project, next.id, frame, next.end());
    }
    frame = std::clamp(frame, std::min(low, c.end() - 1), c.end() - 1);
    if (frame == c.start) {
        return false;
    }
    const bool touching = ref->index > 0 && list[ref->index - 1].end() == c.start;
    if (!touching) {
        return trimCaption(project, id, frame, c.end());
    }
    const Caption previous = list[ref->index - 1];
    if (frame < c.start) {
        return trimCaption(project, previous.id, previous.start, frame) &&
               trimCaption(project, id, frame, c.end());
    }
    return trimCaption(project, id, frame, c.end()) &&
           trimCaption(project, previous.id, previous.start, frame);
}

bool splitCaptionsAt(Project& project, std::int64_t frame, const std::vector<ObjectId>& captions) {
    bool changed = false;
    for (CaptionTrack& track : project.captionTracks) {
        if (track.locked) {
            continue;
        }
        for (std::size_t i = 0; i < track.captions.size(); ++i) {
            const Caption c = track.captions[i];
            if (c.start >= frame || frame >= c.end() ||
                (!captions.empty() && !contains(captions, c.id))) {
                continue;
            }
            const std::int64_t offset = frame - c.start;
            Caption left = c;
            Caption right = c;
            right.id = newId(project);
            right.start = frame;
            right.length = c.length - offset;
            left.length = offset;

            // El texto se parte entre dos palabras y cada mitad conserva sus saltos de
            // línea; si no hay por dónde partirlo (una sola palabra), las dos lo llevan.
            const std::vector<std::string_view> words = textWords(c.text);
            const std::size_t before = wordsBefore(c, words, offset);
            if (words.size() >= 2 || !c.words.empty()) {
                const std::size_t cut =
                    before == 0 ? 0
                    : before >= words.size()
                        ? c.text.size()
                        : static_cast<std::size_t>(words[before].data() - c.text.data());
                left.text = trimmed(std::string_view(c.text).substr(0, cut));
                right.text = trimmed(std::string_view(c.text).substr(cut));
            }
            left.words.clear();
            right.words.clear();
            for (CaptionWord w : c.words) {
                if (w.start + w.end <= 2 * offset) {
                    w.end = std::min(w.end, offset);
                    w.start = std::min(w.start, w.end - 1);
                    left.words.push_back(std::move(w));
                } else {
                    w.start = std::max<std::int64_t>(w.start - offset, 0);
                    w.end = std::max(w.end - offset, w.start + 1);
                    right.words.push_back(std::move(w));
                }
            }
            track.captions[i] = std::move(left);
            track.captions.insert(track.captions.begin() + static_cast<std::ptrdiff_t>(i) + 1,
                                  std::move(right));
            ++i;
            changed = true;
        }
    }
    return changed;
}

bool setCaptionStyle(Project& project, const std::vector<ObjectId>& captions,
                     const std::optional<CaptionStyle>& style) {
    const std::optional<CaptionStyle> clamped =
        style ? std::optional<CaptionStyle>(clampCaptionStyle(*style)) : std::nullopt;
    bool changed = false;
    for (const ObjectId id : captions) {
        Caption* c = captionLocked(project, id) ? nullptr : findCaptionMutable(project, id);
        if (c && c->style != clamped) {
            c->style = clamped;
            changed = true;
        }
    }
    return changed;
}

bool setCaptionTrackStyle(Project& project, std::size_t track, const CaptionStyle& style,
                          bool clearOwn) {
    if (track >= project.captionTracks.size() || project.captionTracks[track].locked) {
        return false;
    }
    CaptionTrack& t = project.captionTracks[track];
    bool changed = false;
    const CaptionStyle clamped = clampCaptionStyle(style);
    if (t.style != clamped) {
        t.style = clamped;
        changed = true;
    }
    if (clearOwn) {
        for (Caption& c : t.captions) {
            if (c.style) {
                c.style.reset();
                changed = true;
            }
        }
    }
    return changed;
}

bool relayoutCaptions(Project& project, std::size_t track, const CaptionLayout& layout) {
    if (track >= project.captionTracks.size() || project.captionTracks[track].locked) {
        return false;
    }
    const FrameRate rate = project.settings.frameRate;
    const std::vector<TimedWord> words = captionWords(project.captionTracks[track], rate);
    std::vector<Caption> captions = layoutCaptions(words, layout, rate);
    limitCaptionsTo(captions, mediaEnd(project));
    return setCaptions(project, track, std::move(captions));
}

} // namespace sharkcut
