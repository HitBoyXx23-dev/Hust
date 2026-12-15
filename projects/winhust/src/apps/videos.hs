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
    state.position_ms = native.winhust.math.min_u64(state.position_ms, duration_ms)
    native.winhust.media.set_volume(session, state.volume)?
    native.winhust.media.set_muted(session, state.is_muted)?
    native.winhust.media.set_playback_rate(session, state.playback_rate)?
    native.winhust.media.seek(session, state.position_ms)?
    native.winhust.media.play(session)?
    state.is_buffering = false
    state.is_playing = true
    return ok()
end

fn play(state: mut ref VideoState) -> result<void, string>
    if state.is_buffering
        return error("Video is still loading")
    end
    session = state.session_handle?
    native.winhust.media.play(session)?
    state.is_playing = true
    return ok()
end

fn pause(state: mut ref VideoState) -> result<void, string>
    if state.is_buffering
        return error("Video is still loading")
    end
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
    next_volume = native.winhust.math.clamp_f64(volume, 0.0, 1.0)
    native.winhust.media.set_volume(session, next_volume)?
    state.volume = next_volume
    return ok()
end

fn set_muted(state: mut ref VideoState, muted: bool) -> result<void, string>
    session = state.session_handle?
    native.winhust.media.set_muted(session, muted)?
    state.is_muted = muted
    return ok()
end

fn set_playback_rate(state: mut ref VideoState, rate: f64) -> result<void, string>
    session = state.session_handle?
    next_rate = native.winhust.math.clamp_f64(rate, 0.25, 4.0)
    native.winhust.media.set_playback_rate(session, next_rate)?
    state.playback_rate = next_rate
    return ok()
end

fn select_audio(state: mut ref VideoState, track: optional<int>) -> result<void, string>
    session = state.session_handle?
    native.winhust.media.select_audio(session, track)?
    state.audio_track = track
    return ok()
end

fn select_subtitle(state: mut ref VideoState, track: optional<int>) -> result<void, string>
    session = state.session_handle?
    native.winhust.media.select_subtitle(session, track)?
    state.subtitle_track = track
    return ok()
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

    state.position_ms = native.winhust.math.min_u64(position_ms, state.duration_ms)
    native.winhust.media.save_position_throttled(state.path, state.position_ms)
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
    state.position_ms = state.duration_ms
    if state.is_looping
        seek(state, 0)?
        return play(state)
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
    state.path = ""
    state.is_playing = false
    state.is_buffering = false
    state.is_fullscreen = false
    state.is_looping = false
    state.is_muted = false
    state.audio_track = none
    state.subtitle_track = none
    state.duration_ms = 0
    state.position_ms = 0
    state.error_text = ""
end
