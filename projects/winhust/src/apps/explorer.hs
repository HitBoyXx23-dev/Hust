module winhust.apps.explorer

use winhust.core.model

fn refresh(state: mut ref ExplorerState) -> result<void, string>
    state.entries = native.winhust.fs.enumerate_directory(state.location)?
    native.winhust.fs.sort_entries(state.entries, state.sort_mode, state.ascending)
    state.selected_index = none
    state.selected_paths = list<string>()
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
    state.selected_paths = list<string>()
    return ok()
end

fn set_sort(state: mut ref ExplorerState, mode: SortMode, ascending: bool)
    state.sort_mode = mode
    state.ascending = ascending
    native.winhust.fs.sort_entries(state.entries, mode, ascending)
end

fn set_layout(state: mut ref ExplorerState, layout: ExplorerLayout)
    state.layout = layout
    native.winhust.window.invalidate_active()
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

    if entry.is_directory or not native.winhust.media.is_image_path(entry.path)
        return error("Select a supported image file")
    end

    return native.winhust.app.open_photos(entry.path)
end

fn open_selected_in_videos(state: ref ExplorerState) -> result<void, string>
    index = state.selected_index?
    entry = state.entries[index]

    if entry.is_directory or not native.winhust.media.is_video_path(entry.path)
        return error("Select a supported video file")
    end

    return native.winhust.app.open_videos(entry.path)
end

fn recycle_selected(state: mut ref ExplorerState) -> result<void, string>
    if state.selected_paths.length == 0
        index = state.selected_index?
        state.selected_paths.push(state.entries[index].path)
    end

    if not native.winhust.shell.confirm_recycle_many(state.selected_paths)
        return ok()
    end

    for path in state.selected_paths
        native.winhust.fs.recycle_delete(path)?
    end

    return refresh(state)
end

fn copy_selected(state: ref ExplorerState, destination: string) -> result<void, string>
    if state.selected_paths.length == 0
        return error("Select at least one item")
    end
    return native.winhust.fs.copy_many(state.selected_paths, destination)
end

fn move_selected(state: mut ref ExplorerState, destination: string) -> result<void, string>
    if state.selected_paths.length == 0
        return error("Select at least one item")
    end
    native.winhust.fs.move_many(state.selected_paths, destination)?
    return refresh(state)
end

fn rename_selected(state: mut ref ExplorerState, new_name: string) -> result<void, string>
    index = state.selected_index?
    entry = state.entries[index]
    native.winhust.fs.rename(entry.path, new_name)?
    return refresh(state)
end

fn create_folder(state: mut ref ExplorerState, name: string) -> result<void, string>
    if name.trim() == ""
        return error("Folder name cannot be empty")
    end
    native.winhust.fs.create_directory(state.location, name)?
    return refresh(state)
end
