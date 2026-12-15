module winhust.core.thumbnail_cache

struct Thumbnail
    key: string
    image_handle: usize
    byte_size: u64
    last_used_tick: u64
    pin_count: u32
end

struct ThumbnailCache
    entries: list<Thumbnail>
    used_bytes: u64
    max_bytes: u64
end

fn new_cache(max_bytes: u64) -> ThumbnailCache
    return ThumbnailCache(
        entries = list<Thumbnail>(),
        used_bytes = 0,
        max_bytes = max_bytes
    )
end

fn get(cache: mut ref ThumbnailCache, key: string) -> optional<usize>
    index = native.winhust.collections.find_thumbnail(cache.entries, key)
    if index == none
        return none
    end

    cache.entries[index?].last_used_tick = native.winhust.clock.monotonic_ticks()
    return some(cache.entries[index?].image_handle)
end

fn pin(cache: mut ref ThumbnailCache, key: string)
    index = native.winhust.collections.find_thumbnail(cache.entries, key)
    if index == none
        return
    end
    cache.entries[index?].pin_count = cache.entries[index?].pin_count + 1
end

fn unpin(cache: mut ref ThumbnailCache, key: string)
    index = native.winhust.collections.find_thumbnail(cache.entries, key)
    if index == none
        return
    end
    if cache.entries[index?].pin_count > 0
        cache.entries[index?].pin_count = cache.entries[index?].pin_count - 1
    end
end

fn insert(cache: mut ref ThumbnailCache, key: string, image: usize, bytes: u64) -> result<void, string>
    if bytes > cache.max_bytes
        native.winhust.media.release_image(image)
        return error("Thumbnail exceeds the cache budget")
    end

    old_index = native.winhust.collections.find_thumbnail(cache.entries, key)
    if old_index != none
        old = cache.entries[old_index?]
        if old.image_handle == image
            cache.entries[old_index?].last_used_tick = native.winhust.clock.monotonic_ticks()
            return ok()
        end
        if old.pin_count > 0
            native.winhust.media.release_image(image)
            return error("Cannot replace a visible thumbnail")
        end

        old = native.winhust.collections.remove_at(cache.entries, old_index?)
        cache.used_bytes = cache.used_bytes - old.byte_size
        native.winhust.media.release_image(old.image_handle)
    end

    while cache.used_bytes > cache.max_bytes - bytes
        victim_index = native.winhust.collections.find_lru_unpinned_thumbnail(cache.entries)
        if victim_index == none
            native.winhust.media.release_image(image)
            return error("Thumbnail cache is full of visible items")
        end

        victim = native.winhust.collections.remove_at(cache.entries, victim_index?)
        cache.used_bytes = cache.used_bytes - victim.byte_size
        native.winhust.media.release_image(victim.image_handle)
    end

    cache.entries.push(Thumbnail(
        key = key,
        image_handle = image,
        byte_size = bytes,
        last_used_tick = native.winhust.clock.monotonic_ticks(),
        pin_count = 0
    ))
    cache.used_bytes = cache.used_bytes + bytes
    return ok()
end

fn clear(cache: mut ref ThumbnailCache) -> result<void, string>
    for entry in cache.entries
        if entry.pin_count > 0
            return error("Cannot clear thumbnail cache while visible items are pinned")
        end
    end

    for entry in cache.entries
        native.winhust.media.release_image(entry.image_handle)
    end
    cache.entries = list<Thumbnail>()
    cache.used_bytes = 0
    return ok()
end
