module winhust.apps.explorer

use winhust.core.model

fn refresh(state: mut ref ExplorerState) -> result<void, string>
    state.entries = native.winhust.fs.enumerate_directory(state.location)?
    native.winhust.fs.sort_entries(state.entries, state.sort_mode, state.ascending)
    state.selected_index = none
    return ok()
end

fn navigate(state: mut ref ExplorerState, path: string) -> result<void, string>
    if not native.winhust.fs.is_directory(path)?
        return error("The selected path is not a folder")
    end

    state.location = native.winhust.path.canonicalize(path)?
    return refresh(state)
end

fn go_parent(state: mut ref ExplorerState) -> result<void, string>
    parent = native.winhust.path.parent(state.location)
    if parent == none
        return ok()
    end
    return navigate(state, parent?)
end

fn set_filter(state: mut ref ExplorerState, query: string) -> result<void, string>
    state.filter_text = query
    state.entries = native.winhust.fs.filter_entries(state.location, query, state.sort_mode, state.ascending)?
    state.selected_index = none
    return ok()
end

fn activate_selected(state: ref ExplorerState) -> result<void, string>
    index = state.selected_index?
    entry = state.entries[index]

    if entry.is_directory
        return native.winhust.shell.open_folder(entry.path)
    end

    return native.winhust.shell.open_file(entry.path)
end

fn open_selected_in_photos(state: ref ExplorerState) -> result<void, string>
    index = state.selected_index?
    entry = state.entries[index]

    if entry.is_directory
        return error("Select an image file")
    end

    if not native.winhust.media.is_image_path(entry.path)
        return error("The selected file is not a supported image")
    end

    return native.winhust.app.open_photos(entry.path)
end

fn open_selected_in_videos(state: ref ExplorerState) -> result<void, string>
    index = state.selected_index?
    entry = state.entries[index]

    if entry.is_directory
        return error("Select a video file")
    end

    if not native.winhust.media.is_video_path(entry.path)
        return error("The selected file is not a supported video")
    end

    return native.winhust.app.open_videos(entry.path)
end

fn recycle_selected(state: mut ref ExplorerState) -> result<void, string>
    index = state.selected_index?
    entry = state.entries[index]

    if not native.winhust.shell.confirm_recycle(entry.path)
        return ok()
    end

    native.winhust.fs.recycle_delete(entry.path)?
    return refresh(state)
end
