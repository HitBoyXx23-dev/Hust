module winhust.core.model

enum SortMode
    Name
    Type
    Size
    Modified
    DateAdded
end

enum ExplorerLayout
    Details
    Tiles
    Thumbnails
end

enum MediaKind
    Photo
    Video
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
    selected_paths: list<string>
    filter_text: string
    sort_mode: SortMode
    ascending: bool
    layout: ExplorerLayout
    back_history: list<string>
    forward_history: list<string>
end

struct ExplorerTab
    id: u64
    state: ExplorerState
end

struct ExplorerWorkspace
    tabs: list<ExplorerTab>
    active_index: int
    next_tab_id: u64
end

struct MediaItem
    path: string
    name: string
    size: u64
    modified_ticks: u64
    kind: MediaKind
    width: u32
    height: u32
    duration_ms: u64
    is_favorite: bool
end

struct MediaLibraryState
    roots: list<string>
    all_items: list<MediaItem>
    items: list<MediaItem>
    query: string
    selected_path: string
    kind: MediaKind
    generation: u64
    is_scanning: bool
    error_text: string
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
    is_slideshow: bool
    slideshow_interval_ms: u32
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
    is_buffering: bool
    is_muted: bool
    is_fullscreen: bool
    is_looping: bool
    audio_track: optional<int>
    subtitle_track: optional<int>
    error_text: string
end
