module winhust.core.model

enum SortMode
    Name
    Type
    Size
    Modified
end

enum ExplorerLayout
    Details
    Tiles
    Thumbnails
end

struct FileEntry
    path: string
    name: string
    extension: string
    size: u64
    modified_ticks: u64
    is_directory: bool
    is_hidden: bool
end

struct ExplorerState
    location: string
    entries: list<FileEntry>
    selected_index: optional<int>
    filter_text: string
    sort_mode: SortMode
    ascending: bool
    layout: ExplorerLayout
end

struct PhotoState
    files: list<string>
    index: int
    generation: u64
    image_handle: optional<usize>
    zoom: f64
    offset_x: f64
    offset_y: f64
    loading: bool
    error_text: string
end

struct VideoState
    path: string
    session_handle: optional<usize>
    duration_ms: u64
    position_ms: u64
    volume: f64
    playback_rate: f64
    is_playing: bool
    is_muted: bool
    subtitle_track: optional<int>
    error_text: string
end
