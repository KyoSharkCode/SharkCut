#include "media/timeline_audio.h"

#include "core/i18n.h"
#include "media/audio_decoder.h"
#include "media/media_error.h"

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cstring>
#include <exception>

namespace sharkcut {

namespace {

// Cuánto antes de que suene un clip se abre su archivo (2 s a 48 kHz).
constexpr std::int64_t kOpenAhead = 2 * kAudioSampleRate;

} // namespace

TimelineAudioSource::TimelineAudioSource(Project project) : m_project(std::move(project)) {
    if (!m_project.hasAudibleAudio()) {
        throw MediaError(trText("Media", "La línea de tiempo no tiene audio"));
    }
    m_info.streamIndex = 0;
    m_info.codec = "mezcla";
    m_info.sampleRate = kAudioSampleRate;
    m_info.channels = kAudioChannels;

    m_tracks.resize(m_project.tracks.size());
    for (std::size_t t = 0; t < m_project.tracks.size(); ++t) {
        const Track& track = m_project.tracks[t];
        if (track.kind != TrackKind::Audio || track.muted) {
            continue;
        }
        std::vector<Segment>& segments = m_tracks[t];
        for (const Clip& clip : track.clips) {
            Segment segment;
            segment.start = samplesOf(clip.start);
            segment.end = samplesOf(clip.end());
            segment.sourceFirst = samplesOf(clip.in);
            segment.media = clip.media;
            segment.audioStream = clip.audioStream;
            segment.speed = clip.speed;
            segment.gain = static_cast<float>(gainFromDb(clip.volumeDb));
            if (segment.end > segment.start) {
                segments.push_back(segment);
            }
        }
        // Fundidos en los cortes, salvo donde el audio continúa sin interrupción.
        for (std::size_t i = 0; i < segments.size(); ++i) {
            Segment& s = segments[i];
            // Donde acabaría el anterior en su medio (con su velocidad), a una muestra.
            const auto continues = [&s](const Segment& p) {
                const std::int64_t reached =
                    p.sourceFirst * p.speed.den + (p.end - p.start) * p.speed.num;
                return std::abs(reached - s.sourceFirst * p.speed.den) <= p.speed.den;
            };
            const bool continuesPrevious =
                i > 0 && segments[i - 1].end == s.start && segments[i - 1].media == s.media &&
                segments[i - 1].audioStream == s.audioStream && segments[i - 1].gain == s.gain &&
                segments[i - 1].speed == s.speed && continues(segments[i - 1]);
            s.fadeIn = !continuesPrevious;
            if (i > 0) {
                segments[i - 1].fadeOut = !continuesPrevious;
            }
        }
        if (!segments.empty()) {
            segments.back().fadeOut = true;
        }
    }
    m_total = samplesOf(m_project.length());
}

TimelineAudioSource::~TimelineAudioSource() = default;

std::int64_t TimelineAudioSource::samplesOf(std::int64_t frames) const {
    return rescale(frames, m_project.settings.frameRate.frameDuration(), kAudioSampleDuration);
}

AudioDecoder* TimelineAudioSource::decoder(std::size_t track, ObjectId media, int audioStream) {
    const DecoderKey key{track, media, audioStream};
    if (const auto it = m_decoders.find(key); it != m_decoders.end()) {
        return it->second.get();
    }
    if (m_unavailable.contains(Source{media, audioStream})) {
        return nullptr;
    }
    const MediaItem* item = m_project.findMedia(media);
    try {
        if (item) {
            // Se abre al llegar a su primer clip, en el hilo del audio: si tarda, el
            // audio se queda sin muestras (queda en el registro de la sesión).
            const auto began = std::chrono::steady_clock::now();
            auto opened = std::make_unique<AudioDecoder>(item->path, audioStream);
            const auto ms =
                std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - began)
                    .count();
            std::fprintf(stderr, "Audio de la mezcla: «%s» abierto en %.1f ms\n",
                         item->name.c_str(), ms);
            AudioDecoder* result = opened.get();
            m_decoders.emplace(key, std::move(opened));
            return result;
        }
    } catch (const std::exception&) {
        // archivo movido o sin audio: silencio
    }
    m_unavailable.insert(Source{media, audioStream});
    return nullptr;
}

void TimelineAudioSource::seekToSample(std::int64_t sample) {
    m_position = std::clamp<std::int64_t>(sample, 0, m_total);
}

void TimelineAudioSource::mixSegment(std::size_t track, const Segment& segment, std::int64_t from,
                                     std::int64_t to, float* out) {
    if (segment.gain <= 0.0f) {
        return; // silencio: no suma nada
    }
    if (!segment.speed.normal()) {
        if (!readScaled(track, segment, from, to)) {
            return;
        }
    } else {
        AudioDecoder* source = decoder(track, segment.media, segment.audioStream);
        if (!source) {
            return; // silencio: no suma nada
        }
        const std::int64_t wanted = segment.sourceFirst + (from - segment.start);
        if (source->position() != wanted) {
            source->seekToSample(wanted);
        }
        const auto count = static_cast<std::size_t>(to - from);
        m_scratch.assign(count * kAudioChannels, 0.0f);
        std::size_t remaining = count;
        float* cursor = m_scratch.data();
        while (remaining > 0) {
            const std::size_t got = source->read(cursor, remaining);
            if (got == 0) {
                break; // el medio se acaba antes que el clip: el resto, silencio
            }
            remaining -= got;
            cursor += got * kAudioChannels;
        }
    }

    // Volumen del clip y fundidos de los cortes.
    for (std::int64_t t = from; t < to; ++t) {
        float gain = segment.gain;
        if (segment.fadeIn && t - segment.start < kCutFade) {
            gain *= (static_cast<float>(t - segment.start) + 0.5f) / static_cast<float>(kCutFade);
        }
        if (segment.fadeOut && segment.end - t <= kCutFade) {
            gain *= (static_cast<float>(segment.end - t) - 0.5f) / static_cast<float>(kCutFade);
        }
        const auto offset = static_cast<std::size_t>(t - from) * kAudioChannels;
        for (int c = 0; c < kAudioChannels; ++c) {
            out[offset + static_cast<std::size_t>(c)] +=
                m_scratch[offset + static_cast<std::size_t>(c)] * gain;
        }
    }
}

bool TimelineAudioSource::readScaled(std::size_t track, const Segment& segment, std::int64_t from,
                                     std::int64_t to) {
    AudioDecoder* source = decoder(track, segment.media, segment.audioStream);
    if (!source) {
        return false;
    }
    const std::int64_t num = segment.speed.num;
    const std::int64_t den = segment.speed.den;
    // Posición del medio en la muestra `t` de la línea de tiempo, en 1/den de muestra.
    const auto position = [&](std::int64_t t) {
        return segment.sourceFirst * den + (t - segment.start) * num;
    };
    // Muestras del medio [first, first + need): la última hace falta para interpolar.
    const std::int64_t first = floorDiv(position(from), den);
    const std::int64_t need = floorDiv(position(to - 1), den) + 2 - first;
    m_source.assign(static_cast<std::size_t>(need) * kAudioChannels, 0.0f);

    Carry& carry = m_carry[DecoderKey{track, segment.media, segment.audioStream}];
    const std::int64_t at = source->position();
    std::int64_t have = 0;
    if (carry.index >= 0 && at == carry.index + 2 && first >= carry.index && first <= at) {
        // Empieza en lo último que se leyó: se toma de ahí, sin volver atrás.
        have = std::min<std::int64_t>(at - first, need);
        for (std::int64_t i = 0; i < have; ++i) {
            for (int c = 0; c < kAudioChannels; ++c) {
                m_source[static_cast<std::size_t>(i * kAudioChannels + c)] =
                    carry.frames[first - carry.index + i][c];
            }
        }
    } else if (at > first || first - at > kAudioSampleRate) {
        source->seekToSample(first);
    } else {
        // Un poco más adelante (al acelerar): se lee y se descarta, sin saltar.
        std::int64_t skip = first - at;
        float discard[256 * kAudioChannels];
        while (skip > 0) {
            const std::size_t got =
                source->read(discard, static_cast<std::size_t>(std::min<std::int64_t>(skip, 256)));
            if (got == 0) {
                break;
            }
            skip -= static_cast<std::int64_t>(got);
        }
    }
    float* cursor = m_source.data() + have * kAudioChannels;
    std::int64_t remaining = need - have;
    while (remaining > 0) {
        const std::size_t got = source->read(cursor, static_cast<std::size_t>(remaining));
        if (got == 0) {
            break; // el medio se acaba antes que el clip: el resto, silencio
        }
        remaining -= static_cast<std::int64_t>(got);
        cursor += got * kAudioChannels;
    }
    if (need >= 2) {
        carry.index = first + need - 2;
        for (int k = 0; k < 2; ++k) {
            for (int c = 0; c < kAudioChannels; ++c) {
                carry.frames[k][c] =
                    m_source[static_cast<std::size_t>((need - 2 + k) * kAudioChannels + c)];
            }
        }
    }

    // Cada muestra de la línea de tiempo, entre las dos del medio que la rodean.
    const auto count = static_cast<std::size_t>(to - from);
    m_scratch.assign(count * kAudioChannels, 0.0f);
    for (std::int64_t t = from; t < to; ++t) {
        const std::int64_t p = position(t);
        const std::int64_t i = floorDiv(p, den) - first;
        const float frac = static_cast<float>(p - floorDiv(p, den) * den) / static_cast<float>(den);
        for (int c = 0; c < kAudioChannels; ++c) {
            const float a = m_source[static_cast<std::size_t>(i * kAudioChannels + c)];
            const float b = m_source[static_cast<std::size_t>((i + 1) * kAudioChannels + c)];
            m_scratch[static_cast<std::size_t>((t - from) * kAudioChannels + c)] =
                a + (b - a) * frac;
        }
    }
    return true;
}

std::size_t TimelineAudioSource::read(float* out, std::size_t frames) {
    const auto n = static_cast<std::size_t>(
        std::clamp<std::int64_t>(m_total - m_position, 0, static_cast<std::int64_t>(frames)));
    if (n == 0) {
        return 0;
    }
    const std::int64_t start = m_position;
    const std::int64_t end = start + static_cast<std::int64_t>(n);
    std::memset(out, 0, n * kAudioChannels * sizeof(float));

    for (std::size_t track = 0; track < m_tracks.size(); ++track) {
        const std::vector<Segment>& segments = m_tracks[track];
        // Primer segmento que termina después de `start`.
        auto it = std::upper_bound(segments.begin(), segments.end(), start,
                                   [](std::int64_t t, const Segment& s) { return t < s.end; });
        for (; it != segments.end() && it->start < end; ++it) {
            const std::int64_t from = std::max(start, it->start);
            const std::int64_t to = std::min(end, it->end);
            mixSegment(track, *it, from, to,
                       out + static_cast<std::size_t>(from - start) * kAudioChannels);
        }
        // Los archivos de lo que va a sonar pronto se abren ya, con margen: abrirlos al
        // llegar a su clip dejaba al audio sin muestras un momento (y el visor se paraba).
        for (; it != segments.end() && it->start < end + kOpenAhead; ++it) {
            decoder(track, it->media, it->audioStream);
        }
    }
    m_position = end;
    return n;
}

} // namespace sharkcut
