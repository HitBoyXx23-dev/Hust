module winhust.main

# Native application entry point. The native host owns Win32 initialization,
# DPI awareness, the event loop, and deterministic shutdown.
fn main(args: list<string>) -> int
    return native.winhust.app.run(args)
end
