$ErrorActionPreference = 'Stop'

function Assert-Contains {
    param([string]$Path, [string]$Text, [string]$Description)
    $content = Get-Content -LiteralPath $Path -Raw
    if (-not $content.Contains($Text)) { throw "Source invariant failed: $Description ($Path)" }
}

function Assert-NotContains {
    param([string]$Path, [string]$Text, [string]$Description)
    $content = Get-Content -LiteralPath $Path -Raw
    if ($content.Contains($Text)) { throw "Source invariant failed: $Description ($Path)" }
}

$model = 'projects/winhust/src/core/model.hs'
$library = 'projects/winhust/src/apps/media_library.hs'
$cache = 'projects/winhust/src/core/thumbnail_cache.hs'
$photos = 'projects/winhust/src/apps/photos.hs'
$videos = 'projects/winhust/src/apps/videos.hs'
$explorer = 'projects/winhust/src/apps/explorer.hs'
$model = 'projects/winhust/src/core/model.hs'
$preview = 'projects/winhust/native/preview.cpp'

Assert-Contains $model 'all_items: list<MediaItem>' 'media library retains an unfiltered source collection'
Assert-Contains $library 'contains_media_path(state.all_items, item.path)' 'scan batches deduplicate against all discovered items'
Assert-Contains $library 'filter_library_items(state.all_items, state.query)' 'queries are reapplied to the unfiltered collection'
Assert-Contains $library 'remove_media_path(state.all_items, path)' 'file removal updates the unfiltered collection'
Assert-Contains $library 'upsert_media_item(state.all_items, item)' 'file updates update the unfiltered collection'
Assert-Contains $library 'contains_media_path(state.items, state.selected_path)' 'filtered-out media cannot remain selected'
Assert-Contains $library 'state.selected_path = ""' 'rescans and filtering clear stale media selections'
Assert-NotContains $library 'filter_library_items(state.items, state.query)' 'query filtering must not destructively filter its own input'

Assert-Contains $cache 'old.pin_count > 0' 'visible thumbnail entries cannot be replaced'
Assert-Contains $cache 'cache.used_bytes > cache.max_bytes - bytes' 'thumbnail budget check avoids unsigned addition overflow'
Assert-Contains $cache 'Cannot clear thumbnail cache while visible items are pinned' 'cache clear preserves visible image handles'

Assert-Contains $photos 'Photo selection is out of range' 'photo index is validated before access'
Assert-Contains $photos 'state.image_handle = none' 'stale image handles are detached during navigation and failures'
Assert-Contains $photos 'cancel_image_requests_before(state.generation)' 'empty gallery invalidates outstanding decode requests'
Assert-Contains $photos 'state.files.length < 2' 'single-image galleries do not run a pointless slideshow decode loop'
Assert-Contains $photos 'stop_slideshow(state)' 'slideshow is stopped when fewer than two photos remain'

Assert-Contains $videos 'state.is_playing = true' 'successful media-ready event records playback state'
Assert-Contains $videos 'state.position_ms = native.winhust.math.min_u64(position_ms, state.duration_ms)' 'position callbacks are duration-bounded'
Assert-Contains $videos 'return play(state)' 'looped playback resumes after seeking to the beginning'
Assert-Contains $videos 'state.volume = next_volume' 'volume state updates only after native success'
Assert-Contains $videos 'state.subtitle_track = track' 'subtitle selection is committed after native success'

Assert-Contains $explorer 'return navigate(state, entry.path)' 'opening a folder navigates within WinHust'
Assert-Contains $explorer 'fn get_selected_index(state: ref ExplorerState)' 'selected item access is bounds-checked centrally'
Assert-Contains $explorer 'The selected item is no longer available' 'stale selection returns a useful error'
Assert-Contains $explorer 'index = get_selected_index(state)?' 'all item actions use the bounds-checked selection helper'
Assert-Contains $model 'struct ExplorerWorkspace' 'Explorer has a multi-tab workspace model'
Assert-Contains $model 'back_history: list<string>' 'each tab owns its back history'
Assert-Contains $explorer 'fn new_tab(workspace: mut ref ExplorerWorkspace' 'new tabs receive independent Explorer state'
Assert-Contains $explorer 'fn close_tab(workspace: mut ref ExplorerWorkspace' 'tabs can be closed with a last-tab guard'
Assert-NotContains $explorer 'else if workspace.active_index' 'tab closing uses the documented nested if/else block form'
Assert-Contains $explorer 'fn switch_tab(workspace: mut ref ExplorerWorkspace' 'tab switching validates the selected index'
Assert-Contains $explorer 'fn go_back(state: mut ref ExplorerState)' 'Explorer supports per-tab back navigation'
Assert-Contains $explorer 'find_file_entry(state.entries, selected_path)' 'sorting restores the primary selection by path'
Assert-Contains $explorer 'state.selected_index = none' 'sorting clears stale row indexes before restoring selection'
Assert-Contains $explorer 'fn go_forward(state: mut ref ExplorerState)' 'Explorer supports per-tab forward navigation'
Assert-Contains $explorer 'fn load_entries(location: string' 'Explorer has a shared list-loading path'
Assert-Contains $explorer 'entries = load_entries(canonical, state.filter_text, state.sort_mode, state.ascending)?' 'navigation loads the destination before mutating tab state'
Assert-Contains $explorer 'entries = load_entries(target, state.filter_text, state.sort_mode, state.ascending)?' 'history navigation preserves the old location on scan errors'
Assert-Contains $explorer 'state.forward_history = list<string>()' 'new navigation clears forward history'
Assert-Contains $explorer 'native.winhust.fs.filter_entries(' 'refresh preserves the active filename filter'
Assert-Contains $explorer 'fn refresh(state: mut ref ExplorerState)' 'Explorer refresh exists'
Assert-Contains $explorer 'native.winhust.window.invalidate_active()' 'Explorer state changes request a redraw'
Assert-NotContains $explorer 'return native.winhust.shell.open_folder(entry.path)' 'folder activation must not launch a separate Explorer window'

Assert-Contains $preview 'TIMER_PLAYBACK=78, TIMER_SEARCH_DEBOUNCE=79' 'playback and search timers have distinct IDs'
Assert-Contains $preview 'static_assert(TIMER_PLAYBACK!=TIMER_SEARCH_DEBOUNCE' 'timer collision is caught at compile time'
Assert-Contains $preview 'ICC_BAR_CLASSES' 'trackbar controls are initialized'
Assert-Contains $preview 'WM_PLAYER_FAILED' 'asynchronous media failures reach the UI'
Assert-Contains $preview 'runControlsSelfTest' 'trackbar creation and range behavior are smoke-tested'
Assert-Contains $preview 'SetRate(g_videoRates[index])' 'video playback speed uses MFPlay rate control'
Assert-Contains $preview 'g_videoRateLabels' 'speed choices have visible labels'
Assert-Contains $preview 'CB_GETCOUNT' 'speed options are checked in the control smoke test'
Assert-Contains $preview 'This video does not support the selected playback speed' 'unsupported playback rates are reported'
Assert-Contains $preview 'SetMute(nextMuted)' 'video mute uses MFPlay mute control'
Assert-Contains $preview 'MFP_EVENT_TYPE_PLAYBACK_ENDED' 'natural media completion is handled'
Assert-Contains $preview 'WM_PLAYER_ENDED' 'playback end is marshalled to the UI thread'
Assert-Contains $preview 'Could not restart looped playback' 'loop restart failures are surfaced'
Assert-Contains $preview 'CMD_LOOP' 'video looping is available from the Playback menu'
Assert-Contains $preview 'g_playbackError' 'playback errors persist while the media timer is running'
Assert-Contains $preview 'if(!g_playbackError.empty()) status+=' 'playback status keeps errors visible during progress updates'
Assert-Contains $preview 'Toggle mute\tM' 'mute is available from the Playback menu'
Assert-Contains $preview 'if(key==''M'')' 'mute has a keyboard shortcut'
Assert-Contains $preview 'setPlaybackControlsVisible(true)' 'video playback reveals its controls'
Assert-Contains $preview 'setPlaybackControlsVisible(false)' 'non-video preview hides its controls'
Assert-Contains $preview 'ShowWindow(g_seek,command)' 'seek control visibility is managed'
Assert-Contains $preview 'findAdjacentPhotoIndex' 'photo navigation skips non-image files'
Assert-Contains $preview 'restoreSelectionByPath' 'native Explorer sorting restores all selected paths'
Assert-Contains $preview 'const auto selectedBefore=selectedPaths()' 'column sorting snapshots multi-selection before reordering'
Assert-Contains $preview 'navigateAdjacentPhoto(-1)' 'left arrow navigates to the previous photo'
Assert-Contains $preview 'navigateAdjacentPhoto(1)' 'right arrow navigates to the next photo'
Assert-Contains $preview 'runPhotoNavigationSelfTest' 'adjacent photo navigation has edge-case smoke tests'
Assert-Contains $preview 'rotateImageCounterclockwise' 'counterclockwise rotation is implemented'
Assert-Contains $preview 'CMD_ROTATE_CCW' 'counterclockwise rotation is available from the View menu'
Assert-Contains $preview 'runPhotoTransformSelfTest' 'both photo rotation directions have pixel-level tests'

Write-Host 'WinHust Hust-source invariant checks passed.'
