module winhust.apps.photos

use winhust.core.model

fn is_supported_image(path: string) -> bool
    return native.winhust.media.is_image_path(path)
end

fn open(state: mut ref PhotoState, path: string) -> result<void, string>
    if not is_supported_image(path)
        return error("Unsupported image format")
    end

    close(state)
    state.files = native.winhust.fs.image_siblings(path)?
    state.index = native.winhust.fs.find_path(state.files, path)
    if state.index < 0 or state.index >= state.files.length
        close(state)
        return error("The selected photo is no longer in its folder")
    end
    state.zoom = 0.0
    state.offset_x = 0.0
    state.offset_y = 0.0
    state.error_text = ""
    return load_current(state)
end

fn load_current(state: mut ref PhotoState) -> result<void, string>
    if state.files.length == 0
        state.generation = state.generation + 1
        native.winhust.media.cancel_image_requests_before(state.generation)
        if state.image_handle != none
            native.winhust.media.release_image(state.image_handle?)
        end
        state.image_handle = none
        state.index = 0
        state.loading = false
        state.error_text = ""
        return ok()
    end

    if state.index < 0 or state.index >= state.files.length
        return error("Photo selection is out of range")
    end

    state.generation = state.generation + 1
    state.loading = true
    state.zoom = 0.0
    state.offset_x = 0.0
    state.offset_y = 0.0
    if state.image_handle != none
        native.winhust.media.release_image(state.image_handle?)
    end
    state.image_handle = none

    path = state.files[state.index]
    native.winhust.media.cancel_image_requests_before(state.generation)
    return native.winhust.media.decode_image_async(path, state.generation)
end

# Ignore late worker results. A slow decode must never replace a newer selection.
fn image_ready(state: mut ref PhotoState, generation: u64, image: usize) -> result<void, string>
    if generation != state.generation
        native.winhust.media.release_image(image)
        return ok()
    end

    if state.image_handle != none
        native.winhust.media.release_image(state.image_handle?)
    end

    state.image_handle = some(image)
    state.loading = false
    state.error_text = ""
    native.winhust.window.invalidate_active()
    return ok()
end

fn image_failed(state: mut ref PhotoState, generation: u64, message: string)
    if generation != state.generation
        return
    end

    if state.image_handle != none
        native.winhust.media.release_image(state.image_handle?)
    end
    state.image_handle = none
    state.loading = false
    state.error_text = message
    native.winhust.window.invalidate_active()
end

fn next(state: mut ref PhotoState) -> result<void, string>
    if state.index + 1 >= state.files.length
        return ok()
    end
    state.index = state.index + 1
    return load_current(state)
end

fn previous(state: mut ref PhotoState) -> result<void, string>
    if state.index <= 0
        return ok()
    end
    state.index = state.index - 1
    return load_current(state)
end

fn zoom_at_cursor(state: mut ref PhotoState, cursor_x: f64, cursor_y: f64, factor: f64) -> result<void, string>
    if state.image_handle == none
        return ok()
    end

    state.zoom = native.winhust.media.zoom_about_cursor(
        state.image_handle?,
        state.zoom,
        state.offset_x,
        state.offset_y,
        cursor_x,
        cursor_y,
        factor
    )
    native.winhust.window.invalidate_active()
    return ok()
end

fn actual_size(state: mut ref PhotoState)
    state.zoom = 1.0
    state.offset_x = 0.0
    state.offset_y = 0.0
    native.winhust.window.invalidate_active()
end

fn fit_to_window(state: mut ref PhotoState)
    state.zoom = 0.0
    state.offset_x = 0.0
    state.offset_y = 0.0
    native.winhust.window.invalidate_active()
end

fn pan_by(state: mut ref PhotoState, dx: f64, dy: f64)
    if state.zoom == 0.0
        return
    end
    state.offset_x = state.offset_x + dx
    state.offset_y = state.offset_y + dy
    native.winhust.window.invalidate_active()
end

fn rotate_clockwise(state: mut ref PhotoState) -> result<void, string>
    if state.image_handle == none
        return ok()
    end
    old = state.image_handle?
    rotated = native.winhust.media.rotate_image(old, 90)?
    state.image_handle = some(rotated)
    native.winhust.media.release_image(old)
    native.winhust.window.invalidate_active()
    return ok()
end

fn rotate_counterclockwise(state: mut ref PhotoState) -> result<void, string>
    if state.image_handle == none
        return ok()
    end
    old = state.image_handle?
    rotated = native.winhust.media.rotate_image(old, 270)?
    state.image_handle = some(rotated)
    native.winhust.media.release_image(old)
    native.winhust.window.invalidate_active()
    return ok()
end

fn start_slideshow(state: mut ref PhotoState, interval_ms: u32)
    if state.files.length < 2
        stop_slideshow(state)
        return
    end
    state.slideshow_interval_ms = native.winhust.math.clamp_u32(interval_ms, 1000, 60000)
    state.is_slideshow = true
    native.winhust.window.schedule_timer("photos.slideshow", state.slideshow_interval_ms)
end

fn stop_slideshow(state: mut ref PhotoState)
    state.is_slideshow = false
    native.winhust.window.cancel_timer("photos.slideshow")
end

fn slideshow_tick(state: mut ref PhotoState) -> result<void, string>
    if not state.is_slideshow
        return ok()
    end
    if state.files.length < 2
        stop_slideshow(state)
        return ok()
    end
    if state.index + 1 >= state.files.length
        state.index = 0
    else
        state.index = state.index + 1
    end
    return load_current(state)
end

fn recycle_current(state: mut ref PhotoState) -> result<void, string>
    if state.files.length == 0
        return ok()
    end

    path = state.files[state.index]
    if not native.winhust.shell.confirm_recycle(path)
        return ok()
    end

    native.winhust.fs.recycle_delete(path)?
    state.files = native.winhust.collections.remove_at(state.files, state.index)

    if state.index >= state.files.length and state.index > 0
        state.index = state.index - 1
    end

    return load_current(state)
end

fn close(state: mut ref PhotoState)
    stop_slideshow(state)
    state.generation = state.generation + 1
    native.winhust.media.cancel_image_requests_before(state.generation)
    if state.image_handle != none
        native.winhust.media.release_image(state.image_handle?)
    end
    state.image_handle = none
    state.files = list<string>()
    state.index = 0
    state.zoom = 0.0
    state.offset_x = 0.0
    state.offset_y = 0.0
    state.loading = false
    state.error_text = ""
end
