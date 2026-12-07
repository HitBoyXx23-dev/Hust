module fixed

// Integer fixed-point helpers. All operations must fit in a signed integer.
// The divisor must be positive. Division truncates toward zero in Hust.
fn fixed_floor_div(value, divisor)
    if value < 0 and value % divisor != 0
        return value / divisor - 1
    end
    return value / divisor
end

// Half-open intervals [lo, hi). Empty or inverted intervals do not overlap.
fn fixed_interval_overlaps(a0, a1, b0, b1)
    return a0 < a1 and b0 < b1 and a0 < b1 and b0 < a1
end

// Clip a requested translation against a non-overlapping obstacle interval.
// Call only for valid intervals whose perpendicular projections overlap.
// This does not resolve an existing penetration.
fn fixed_clip_interval(lo, hi, obstacle_lo, obstacle_hi, delta)
    if delta > 0 and hi <= obstacle_lo and delta > obstacle_lo - hi
        return obstacle_lo - hi
    end
    if delta < 0 and lo >= obstacle_hi and delta < obstacle_hi - lo
        return obstacle_hi - lo
    end
    return delta
end
