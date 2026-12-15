module winhust.apps.explorer

use winhust.core.model

fn new_state(location: string) -> ExplorerState
    return ExplorerState(
        location = location,
        entries = list<FileEntry>(),
        selected_index = none,
        selected_paths = list<string>(),
        filter_text = "",
        sort_mode = SortMode.Name,
        ascending = true,
        layout = ExplorerLayout.Details,
        back_history = list<string>(),
        forward_history = list<string>()
    )
end

fn new_workspace(location: string) -> result<ExplorerWorkspace, string>
    canonical = native.winhust.path.canonicalize(location)?
    if not native.winhust.fs.is_directory(canonical)?
        return error("The starting location is not a folder")
    end

    state = new_state(canonical)
    refresh(state)?
    tabs = list<ExplorerTab>()
    tabs.push(ExplorerTab(id = 1, state = state))
    return ok(ExplorerWorkspace(
        tabs = tabs,
        active_index = 0,
        next_tab_id = 2
    ))
end

fn new_tab(workspace: mut ref ExplorerWorkspace, location: string) -> result<void, string>
    if workspace.tabs.length == 0
        return error("Create a workspace before opening a tab")
    end
    if workspace.active_index < 0 or workspace.active_index >= workspace.tabs.length
        return error("The active tab is invalid")
    end
    target = location
    if target == ""
        target = workspace.tabs[workspace.active_index].state.location
    end
    canonical = native.winhust.path.canonicalize(target)?
    if not native.winhust.fs.is_directory(canonical)?
        return error("The selected path is not a folder")
    end

    state = new_state(canonical)
    refresh(state)?
    workspace.tabs.push(ExplorerTab(
        id = workspace.next_tab_id,
        state = state
    ))
    workspace.next_tab_id = workspace.next_tab_id + 1
    workspace.active_index = workspace.tabs.length - 1
    native.winhust.window.invalidate_active()
    return ok()
end

fn switch_tab(workspace: mut ref ExplorerWorkspace, index: int) -> result<void, string>
    if index < 0 or index >= workspace.tabs.length
        return error("The selected tab does not exist")
    end
    workspace.active_index = index
    native.winhust.window.invalidate_active()
    return ok()
end

fn close_tab(workspace: mut ref ExplorerWorkspace, index: int) -> result<void, string>
    if index < 0 or index >= workspace.tabs.length
        return error("The selected tab does not exist")
    end
    if workspace.tabs.length <= 1
        return error("WinHust must keep at least one tab open")
    end

    workspace.tabs = native.winhust.collections.remove_at(workspace.tabs, index)
    if index < workspace.active_index
        workspace.active_index = workspace.active_index - 1
    else
        if workspace.active_index >= workspace.tabs.length
            workspace.active_index = workspace.tabs.length - 1
        end
    end
    native.winhust.window.invalidate_active()
    return ok()
end

fn load_entries(location: string, filter_text: string, mode: SortMode, ascending: bool) -> result<list<FileEntry>, string>
    if filter_text == ""
        entries = native.winhust.fs.enumerate_directory(location)?
        native.winhust.fs.sort_entries(entries, mode, ascending)
        return ok(entries)
    end
    return native.winhust.fs.filter_entries(location, filter_text, mode, ascending)
end

fn clear_selection(state: mut ref ExplorerState)
    state.selected_index = none
    state.selected_paths = list<string>()
end

fn refresh(state: mut ref ExplorerState) -> result<void, string>
    entries = load_entries(state.location, state.filter_text, state.sort_mode, state.ascending)?
    state.entries = entries
    clear_selection(state)
    native.winhust.window.invalidate_active()
    return ok()
end

fn navigate(state: mut ref ExplorerState, path: string) -> result<void, string>
    canonical = native.winhust.path.canonicalize(path)?
    if not native.winhust.fs.is_directory(canonical)?
        return error("The selected path is not a folder")
    end
    if canonical == state.location
        return refresh(state)
    end

    entries = load_entries(canonical, state.filter_text, state.sort_mode, state.ascending)?
    state.back_history.push(state.location)
    state.forward_history = list<string>()
    state.location = canonical
    state.entries = entries
    clear_selection(state)
    native.winhust.window.invalidate_active()
    return ok()
end

fn go_back(state: mut ref ExplorerState) -> result<void, string>
    if state.back_history.length == 0
        return ok()
    end

    last = state.back_history.length - 1
    target = state.back_history[last]
    entries = load_entries(target, state.filter_text, state.sort_mode, state.ascending)?
    state.back_history = native.winhust.collections.remove_at(state.back_history, last)
    state.forward_history.push(state.location)
    state.location = target
    state.entries = entries
    clear_selection(state)
    native.winhust.window.invalidate_active()
    return ok()
end

fn go_forward(state: mut ref ExplorerState) -> result<void, string>
    if state.forward_history.length == 0
        return ok()
    end

    last = state.forward_history.length - 1
    target = state.forward_history[last]
    entries = load_entries(target, state.filter_text, state.sort_mode, state.ascending)?
    state.forward_history = native.winhust.collections.remove_at(state.forward_history, last)
    state.back_history.push(state.location)
    state.location = target
    state.entries = entries
    clear_selection(state)
    native.winhust.window.invalidate_active()
    return ok()
end

fn go_parent(state: mut ref ExplorerState) -> result<void, string>
    parent = native.winhust.path.parent(state.location)
    if parent == none
        return ok()
    end
    return navigate(state, parent?)
end

fn set_filter(state: mut ref ExplorerState, query: string) -> result<void, string>
    entries = load_entries(state.location, query, state.sort_mode, state.ascending)?
    state.filter_text = query
    state.entries = entries
    clear_selection(state)
    native.winhust.window.invalidate_active()
    return ok()
end

fn set_sort(state: mut ref ExplorerState, mode: SortMode, ascending: bool)
    selected_path = ""
    if state.selected_index != none
        old_index = state.selected_index?
        if old_index >= 0 and old_index < state.entries.length
            selected_path = state.entries[old_index].path
        end
    end

    state.sort_mode = mode
    state.ascending = ascending
    native.winhust.fs.sort_entries(state.entries, mode, ascending)

    state.selected_index = none
    if selected_path != ""
        state.selected_index = native.winhust.collections.find_file_entry(state.entries, selected_path)
    end
    native.winhust.window.invalidate_active()
end

fn set_layout(state: mut ref ExplorerState, layout: ExplorerLayout)
    state.layout = layout
    native.winhust.window.invalidate_active()
end

fn get_selected_index(state: ref ExplorerState) -> result<int, string>
    index = state.selected_index?
    if index < 0 or index >= state.entries.length
        return error("The selected item is no longer available")
    end
    return ok(index)
end

fn activate_selected(state: ref ExplorerState) -> result<void, string>
    index = get_selected_index(state)?
    entry = state.entries[index]

    if entry.is_directory
        return navigate(state, entry.path)
    end

    return native.winhust.shell.open_file(entry.path)
end

fn open_selected_in_photos(state: ref ExplorerState) -> result<void, string>
    index = get_selected_index(state)?
    entry = state.entries[index]

    if entry.is_directory or not native.winhust.media.is_image_path(entry.path)
        return error("Select a supported image file")
    end

    return native.winhust.app.open_photos(entry.path)
end

fn open_selected_in_videos(state: ref ExplorerState) -> result<void, string>
    index = get_selected_index(state)?
    entry = state.entries[index]

    if entry.is_directory or not native.winhust.media.is_video_path(entry.path)
        return error("Select a supported video file")
    end

    return native.winhust.app.open_videos(entry.path)
end

fn recycle_selected(state: mut ref ExplorerState) -> result<void, string>
    if state.selected_paths.length == 0
        index = get_selected_index(state)?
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
    index = get_selected_index(state)?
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
