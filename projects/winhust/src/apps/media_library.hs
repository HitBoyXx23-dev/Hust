module winhust.apps.media_library

use winhust.core.model

fn start_scan(state: mut ref MediaLibraryState) -> result<void, string>
    state.generation = state.generation + 1
    state.all_items = list<MediaItem>()
    state.items = list<MediaItem>()
    state.selected_path = ""
    state.is_scanning = true
    state.error_text = ""

    if state.roots.length == 0
        state.is_scanning = false
        return error("Add a folder to build a media library")
    end

    return native.winhust.media.scan_roots_async(
        state.roots,
        state.kind,
        state.generation
    )
end

fn scan_batch(state: mut ref MediaLibraryState, generation: u64, batch: list<MediaItem>, finished: bool) -> result<void, string>
    if generation != state.generation
        return ok()
    end

    for item in batch
        if not native.winhust.collections.contains_media_path(state.all_items, item.path)
            state.all_items.push(item)
        end
    end

    if finished
        state.is_scanning = false
    end

    return apply_query(state)
end

fn scan_failed(state: mut ref MediaLibraryState, generation: u64, message: string)
    if generation != state.generation
        return
    end

    state.is_scanning = false
    state.error_text = message
    native.winhust.window.invalidate_active()
end

fn add_root(state: mut ref MediaLibraryState, path: string) -> result<void, string>
    canonical = native.winhust.path.canonicalize(path)?
    if not native.winhust.fs.is_directory(canonical)?
        return error("Media library locations must be folders")
    end

    if not native.winhust.collections.contains_string(state.roots, canonical)
        state.roots.push(canonical)
    end
    return start_scan(state)
end

fn remove_root(state: mut ref MediaLibraryState, path: string) -> result<void, string>
    state.roots = native.winhust.collections.remove_string(state.roots, path)
    return start_scan(state)
end

fn set_query(state: mut ref MediaLibraryState, query: string) -> result<void, string>
    state.query = query
    return apply_query(state)
end

fn apply_query(state: mut ref MediaLibraryState) -> result<void, string>
    state.items = native.winhust.media.filter_library_items(state.all_items, state.query)
    native.winhust.media.sort_library_items(state.items, SortMode.DateAdded, false)
    if state.selected_path != "" and not native.winhust.collections.contains_media_path(state.items, state.selected_path)
        state.selected_path = ""
    end
    native.winhust.window.invalidate_active()
    return ok()
end

fn select_item(state: mut ref MediaLibraryState, path: string)
    if native.winhust.collections.contains_media_path(state.items, path)
        state.selected_path = path
    else
        state.selected_path = ""
    end
    native.winhust.window.invalidate_active()
end

fn open_selected(state: ref MediaLibraryState) -> result<void, string>
    if state.selected_path == ""
        return error("Select a media item")
    end

    if state.kind == MediaKind.Photo
        return native.winhust.app.open_photos(state.selected_path)
    end

    return native.winhust.app.open_videos(state.selected_path)
end

fn file_changed(state: mut ref MediaLibraryState, path: string, removed: bool) -> result<void, string>
    if removed
        state.all_items = native.winhust.collections.remove_media_path(state.all_items, path)
        if state.selected_path == path
            state.selected_path = ""
        end
        return apply_query(state)
    end

    item = native.winhust.media.read_media_metadata(path, state.kind)?
    native.winhust.collections.upsert_media_item(state.all_items, item)
    return apply_query(state)
end

fn cancel_scan(state: mut ref MediaLibraryState)
    state.generation = state.generation + 1
    state.is_scanning = false
    native.winhust.media.cancel_media_scan_before(state.generation)
end
