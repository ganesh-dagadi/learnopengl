#include <iostream>
#include <cstring>
#include <algorithm>

#include <wayland-client.h>
#include <wayland-egl.h>

#include "renderer.hpp"

#include "xdg-shell-client-protocol.h"

inline constexpr int GLOBAL_WIDTH = 1080;
inline constexpr int GLOBAL_HEIGHT = 600;

struct WaylandState
{
    wl_display* display = nullptr;
    wl_registry* registry = nullptr;

    wl_compositor* compositor = nullptr;
    wl_surface* surface = nullptr;

    xdg_wm_base* wm_base = nullptr;
    xdg_surface* xdg_surface_obj = nullptr;
    xdg_toplevel* toplevel = nullptr;

    wl_egl_window* egl_window = nullptr;

    bool configured = false;
    bool running = false;
    int32_t width = GLOBAL_WIDTH;
    int32_t height = GLOBAL_HEIGHT;
};


// Registry callback
static void registry_global(
    void* data,
    wl_registry* registry,
    uint32_t name,
    const char* interface,
    uint32_t version)
{
    auto* state = static_cast<WaylandState*>(data);

    if (strcmp(interface, wl_compositor_interface.name) == 0)
    {
        state->compositor =
            static_cast<wl_compositor*>(
                wl_registry_bind(
                    registry,
                    name,
                    &wl_compositor_interface,
                    std::min(version, 4u)));
    }
    else if (strcmp(interface, xdg_wm_base_interface.name) == 0)
    {
        state->wm_base =
            static_cast<xdg_wm_base*>(
                wl_registry_bind(
                    registry,
                    name,
                    &xdg_wm_base_interface,
                    1));
    }
}


static void registry_global_remove(
    void* data,
    wl_registry* registry,
    uint32_t name)
{
}


static const wl_registry_listener registry_listener =
{
    registry_global,
    registry_global_remove
};


// XDG WM Base ping callback
static void wm_base_ping(
    void* data,
    xdg_wm_base* wm_base,
    uint32_t serial)
{
    xdg_wm_base_pong(wm_base, serial);
}


static const xdg_wm_base_listener wm_base_listener =
{
    wm_base_ping
};


// XDG Surface configure callback
static void surface_configure(
    void* data,
    xdg_surface* surface,
    uint32_t serial)
{
    auto* state = static_cast<WaylandState*>(data);

    xdg_surface_ack_configure(surface, serial);

    state->configured = true;
}


static const xdg_surface_listener surface_listener =
{
    surface_configure
};


// Toplevel callbacks
static void toplevel_configure(
    void* data,
    xdg_toplevel* toplevel,
    int32_t width,
    int32_t height,
    wl_array* states)
{
    auto* state = static_cast<WaylandState*>(data);
    if (width > 0)
        state->width = width;
    if (height > 0)
        state->height = height;
}


static void toplevel_close(
    void* data,
    xdg_toplevel* toplevel)
{
    auto* state = static_cast<WaylandState*>(data);

    state->running = false;
}


static const xdg_toplevel_listener toplevel_listener =
{
    toplevel_configure,
    toplevel_close
};


// Initialize Wayland
bool initialize_wayland(WaylandState& state)
{
    // 1. Connect to compositor
    state.display = wl_display_connect(nullptr);

    if (!state.display)
    {
        std::cerr << "Failed to connect to Wayland\n";
        return false;
    }

    // 2. Get registry
    state.registry = wl_display_get_registry(state.display);

    wl_registry_add_listener(
        state.registry,
        &registry_listener,
        &state);

    // 3. Receive registry announcements
    if (wl_display_roundtrip(state.display) < 0)
        return false;

    if (!state.compositor || !state.wm_base)
    {
        std::cerr << "Required Wayland interfaces unavailable\n";
        return false;
    }

    // 4. Register WM Base listener
    xdg_wm_base_add_listener(
        state.wm_base,
        &wm_base_listener,
        &state);

    // 5. Create Wayland surface
    state.surface =
        wl_compositor_create_surface(state.compositor);

    // 6. Create XDG surface
    state.xdg_surface_obj =
        xdg_wm_base_get_xdg_surface(
            state.wm_base,
            state.surface);

    xdg_surface_add_listener(
        state.xdg_surface_obj,
        &surface_listener,
        &state);

    // 7. Create top-level window
    state.toplevel =
        xdg_surface_get_toplevel(state.xdg_surface_obj);

    xdg_toplevel_add_listener(
        state.toplevel,
        &toplevel_listener,
        &state);

    xdg_toplevel_set_title(
        state.toplevel,
        "EGL + OpenGL Learning");

    // 8. Commit surface
    wl_surface_commit(state.surface);

    // 9. Wait for compositor configuration
    while (!state.configured)
    {
        if (wl_display_dispatch(state.display) < 0)
            return false;
    }

    // 10. Create EGL-compatible Wayland window
    state.egl_window =
        wl_egl_window_create(
            state.surface,
            state.width,
            state.height);

    if (!state.egl_window)
    {
        std::cerr << "Failed to create wl_egl_window\n";
        return false;
    }

    return true;
}


// Cleanup
void cleanup_wayland(WaylandState& state)
{
    if (state.egl_window)
        wl_egl_window_destroy(state.egl_window);

    if (state.toplevel)
        xdg_toplevel_destroy(state.toplevel);

    if (state.xdg_surface_obj)
        xdg_surface_destroy(state.xdg_surface_obj);

    if (state.surface)
        wl_surface_destroy(state.surface);

    if (state.wm_base)
        xdg_wm_base_destroy(state.wm_base);

    if (state.compositor)
        wl_compositor_destroy(state.compositor);

    if (state.registry)
        wl_registry_destroy(state.registry);

    if (state.display)
        wl_display_disconnect(state.display);
}


int main()
{
    WaylandState state;

    if (!initialize_wayland(state))
    {
        cleanup_wayland(state);
        return 1;
    }
    state.running = true;
    std::cout << "Wayland initialized successfully!\n";
    std::cout << "EGL-compatible native window created!\n";
    Renderer renderer;
    renderer.initializeRenderer(state.display, state.egl_window);
    renderer.initTriangle();
    while (state.running)
    {
        if (wl_display_dispatch_pending(state.display) < 0)
            break;

        if (wl_display_flush(state.display) < 0)
            break;

        renderer.render(state.width, state.height);
    }
    cleanup_wayland(state);

    return 0;
}