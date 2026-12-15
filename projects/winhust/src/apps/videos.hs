module winhust.apps.videos

use winhust.core.model

fn is_supported_video(path: string) -> bool
    return native.winhust.media.is_video_path(path)
end

fn open(state: mut ref VideoState, path: string) -> result<void, string>
    if not is_supported_video(path)
        return error("Unsupported video format")
    end

    close(state)
    session = native.winhust.media.open_video_async(path)?
    state.path = path
    state.session_handle = some(session)
    state.position_ms = native.winhust.media.saved_position(path)
    state.volume = 1.0
    state.playback_rate = 1.0
    state.is_playing = false
    state.is_buffering = true
    state.is_muted = false
    state.is_fullscreen = false
    state.is_looping = false
    state.audio_track = none
    state.subtitle_track = none
    state.error_text = ""
    return ok()
end

fn media_ready(state: mut ref VideoState, session: usize, duration_ms: u64) -> result<void, string>
    if state.session_handle != some(session)
        native.winhust.media.close_video(session)
        return ok()
    end

    state.duration_ms = duration_ms
    state.is_buffering = false
    native.winhust.media.set_volume(session, state.volume)?
    native.winhust.media.seek(session, state.position_ms)?
    return native.winhust.media.play(session)
end

fn play(state: mut ref VideoState) -> result<void, string>
    session = state.session_handle?
    native.winhust.media.play(session)?
    state.is_playing = true
    return ok()
end

fn pause(state: mut ref VideoState) -> result<void, string>
    session = state.session_handle?
    native.winhust.media.pause(session)?
    state.is_playing = false
    return ok()
end

fn toggle_playback(state: mut ref VideoState) -> result<void, string>
    if state.is_playing
        return pause(state)
    end
    return play(state)
end

fn seek(state: mut ref VideoState, position_ms: u64) -> result<void, string>
    session = state.session_handle?
    target = native.winhust.math.min_u64(position_ms, state.duration_ms)
    native.winhust.media.seek(session, target)?
    state.position_ms = target
    return ok()
end

fn set_volume(state: mut ref VideoState, volume: f64) -> result<void, string>
    session = state.session_handle?
    state.volume = native.winhust.math.clamp_f64(volume, 0.0, 1.0)
    return native.winhust.media.set_volume(session, state.volume)
end

fn set_muted(state: mut ref VideoState, muted: bool) -> result<void, string>
    session = state.session_handle?
    state.is_muted = muted
    return native.winhust.media.set_muted(session, muted)
end

fn set_playback_rate(state: mut ref VideoState, rate: f64) -> result<void, string>
    session = state.session_handle?
    state.playback_rate = native.winhust.math.clamp_f64(rate, 0.25, 4.0)
    return native.winhust.media.set_playback_rate(session, state.playback_rate)
end

fn select_audio(state: mut ref VideoState, track: optional<int>) -> result<void, string>
    session = state.session_handle?
    state.audio_track = track
    return native.winhust.media.select_audio(session, track)
end

fn select_subtitle(state: mut ref VideoState, track: optional<int>) -> result<void, string>
    session = state.session_handle?
    state.subtitle_track = track
    return native.winhust.media.select_subtitle(session, track)
end

fn set_fullscreen(state: mut ref VideoState, enabled: bool) -> result<void, string>
    session = state.session_handle?
    native.winhust.window.set_video_fullscreen(session, enabled)?
    state.is_fullscreen = enabled
    return ok()
end

fn set_looping(state: mut ref VideoState, enabled: bool)
    state.is_looping = enabled
end

fn on_position(state: mut ref VideoState, session: usize, position_ms: u64)
    if state.session_handle != some(session)
        return
    end

    state.position_ms = position_ms
    native.winhust.media.save_position_throttled(state.path, position_ms)
    native.winhust.window.invalidate_active()
end

fn on_buffering(state: mut ref VideoState, session: usize, buffering: bool)
    if state.session_handle != some(session)
        return
    end
    state.is_buffering = buffering
    native.winhust.window.invalidate_active()
end

fn on_ended(state: mut ref VideoState, session: usize) -> result<void, string>
    if state.session_handle != some(session)
        return ok()
    end

    state.is_playing = false
    if state.is_looping
        return seek(state, 0)
    end
    native.winhust.window.invalidate_active()
    return ok()
end

fn on_media_error(state: mut ref VideoState, session: usize, message: string)
    if state.session_handle != some(session)
        return
    end

    state.is_playing = false
    state.is_buffering = false
    state.error_text = message
    native.winhust.window.invalidate_active()
end

fn close(state: mut ref VideoState)
    if state.session_handle != none
        native.winhust.media.close_video(state.session_handle?)
    end

    if state.path != ""
        native.winhust.media.save_position(state.path, state.position_ms)
    end

    state.session_handle = none
    state.is_playing = false
    state.is_buffering = false
    state.is_fullscreen = false
    state.duration_ms = 0
    state.position_ms = 0
end
