module winhust.apps.photos

use winhust.core.model

fn is_supported_image(path: string) -> bool
    return native.winhust.media.is_image_path(path)
end

fn open(state: mut ref PhotoState, path: string) -> result<void, string>
    if not is_supported_image(path)
        return error("Unsupported image format")
    end

    state.files = native.winhust.fs.image_siblings(path)?
    state.index = native.winhust.fs.find_path(state.files, path)
    state.zoom = 0.0
    state.offset_x = 0.0
    state.offset_y = 0.0
    state.error_text = ""
    return load_current(state)
end

fn load_current(state: mut ref PhotoState) -> result<void, string>
    if state.files.length == 0
        state.image_handle = none
        state.loading = false
        return ok()
    end

    state.generation = state.generation + 1
    state.loading = true
    state.zoom = 0.0
    state.offset_x = 0.0
    state.offset_y = 0.0

    path = state.files[state.index]
    native.winhust.media.cancel_image_requests_before(state.generation)
    return native.winhust.media.decode_image_async(path, state.generation)
end

# The generation check prevents a slow decode of the previous selection from
# replacing the image the user has already navigated to.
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

fn image_failed(state: mut ref PhotoState, generation: u64, message: string) -> result<void, string>
    if generation != state.generation
        return ok()
    end

    state.loading = false
    state.error_text = message
    native.winhust.window.invalidate_active()
    return ok()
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

fn fit_to_window(state: mut ref PhotoState) -> result<void, string>
    state.zoom = 0.0
    state.offset_x = 0.0
    state.offset_y = 0.0
    native.winhust.window.invalidate_active()
    return ok()
end

fn rotate_clockwise(state: mut ref PhotoState) -> result<void, string>
    if state.image_handle == none
        return ok()
    end
    state.image_handle = some(native.winhust.media.rotate_image(state.image_handle?, 90)?)
    native.winhust.window.invalidate_active()
    return ok()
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
    state.files.remove(state.index)

    if state.index >= state.files.length and state.index > 0
        state.index = state.index - 1
    end

    return load_current(state)
end

fn close(state: mut ref PhotoState)
    state.generation = state.generation + 1
    native.winhust.media.cancel_image_requests_before(state.generation)
    if state.image_handle != none
        native.winhust.media.release_image(state.image_handle?)
    end
    state.image_handle = none
    state.files.clear()
    state.loading = false
end
