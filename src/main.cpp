#include <iostream>
#include <cstring>
#include <algorithm>
#include <array>
#include <cerrno>
#include <fcntl.h>
#include <poll.h>
#include <sys/mman.h>
#include <unistd.h>

#include <wayland-client.h>
#include <wayland-egl.h>
#include <xkbcommon/xkbcommon.h>

#include "renderer.hpp"

#include "xdg-shell-client-protocol.h"

inline constexpr int GLOBAL_WIDTH = 1080;
inline constexpr int GLOBAL_HEIGHT = 600;

struct WaylandState
{
    wl_display* display = nullptr;
    wl_registry* registry = nullptr;
    wl_seat* seat = nullptr;
    wl_keyboard* keyboard = nullptr;

    wl_compositor* compositor = nullptr;
    wl_surface* surface = nullptr;

    xdg_wm_base* wm_base = nullptr;
    xdg_surface* xdg_surface_obj = nullptr;
    xdg_toplevel* toplevel = nullptr;

    wl_egl_window* egl_window = nullptr;
    Renderer* renderer = nullptr;

    bool configured = false;
    bool running = false;
    int32_t width = GLOBAL_WIDTH;
    int32_t height = GLOBAL_HEIGHT;

    xkb_context* keyboard_context = nullptr;
    xkb_keymap* keyboard_keymap = nullptr;
    xkb_state* keyboard_state = nullptr;
    std::array<bool, 8> tracked_keys_pressed{};
};


static void seat_capabilities(void* data, wl_seat* seat, uint32_t capabilities);
static void seat_name(void* data, wl_seat* seat, const char* name);

static const wl_seat_listener seat_listener =
{
    seat_capabilities,
    seat_name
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
    else if (strcmp(interface, wl_seat_interface.name) == 0)
    {
        state->seat =
            static_cast<wl_seat*>(
                wl_registry_bind(
                    registry,
                    name,
                    &wl_seat_interface,
                    std::min(version, 8u)));
        wl_seat_add_listener(state->seat, &seat_listener, state);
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


static bool is_tracked_keysym(xkb_keysym_t keysym)
{
    return keysym == XKB_KEY_a || keysym == XKB_KEY_w ||
           keysym == XKB_KEY_s || keysym == XKB_KEY_d ||
           keysym == XKB_KEY_y || keysym == XKB_KEY_g ||
           keysym == XKB_KEY_h || keysym == XKB_KEY_j;
}


static std::size_t tracked_key_index(xkb_keysym_t keysym)
{
    switch (keysym)
    {
        case XKB_KEY_a: return 0;
        case XKB_KEY_w: return 1;
        case XKB_KEY_s: return 2;
        case XKB_KEY_d: return 3;
        case XKB_KEY_y: return 4;
        case XKB_KEY_g: return 5;
        case XKB_KEY_h: return 6;
        case XKB_KEY_j: return 7;
        default: return 0;
    }
}


static char tracked_key_name(xkb_keysym_t keysym)
{
    switch (keysym)
    {
        case XKB_KEY_a: return 'a';
        case XKB_KEY_w: return 'w';
        case XKB_KEY_s: return 's';
        case XKB_KEY_d: return 'd';
        case XKB_KEY_y: return 'y';
        case XKB_KEY_g: return 'g';
        case XKB_KEY_h: return 'h';
        case XKB_KEY_j: return 'j';
        default: return '\0';
    }
}


static void keyboard_keymap(
    void* data,
    wl_keyboard* keyboard,
    uint32_t format,
    int32_t fd,
    uint32_t size)
{
    auto* state = static_cast<WaylandState*>(data);

    if (format != WL_KEYBOARD_KEYMAP_FORMAT_XKB_V1)
    {
        close(fd);
        return;
    }

    void* buffer = mmap(nullptr, size, PROT_READ, MAP_PRIVATE, fd, 0);
    close(fd);
    if (buffer == MAP_FAILED)
        return;

    if (!state->keyboard_context)
        state->keyboard_context = xkb_context_new(XKB_CONTEXT_NO_FLAGS);

    xkb_keymap* keymap = xkb_keymap_new_from_buffer(
        state->keyboard_context,
        static_cast<const char*>(buffer),
        size - 1,
        XKB_KEYMAP_FORMAT_TEXT_V1,
        XKB_KEYMAP_COMPILE_NO_FLAGS);

    munmap(buffer, size);

    if (!keymap)
        return;

    xkb_state* keyboard_state = xkb_state_new(keymap);

    if (state->keyboard_keymap)
        xkb_keymap_unref(state->keyboard_keymap);
    if (state->keyboard_state)
        xkb_state_unref(state->keyboard_state);

    state->keyboard_keymap = keymap;
    state->keyboard_state = keyboard_state;
}


static void keyboard_enter(
    void* data,
    wl_keyboard* keyboard,
    uint32_t serial,
    wl_surface* surface,
    wl_array* keys)
{
}


static void keyboard_leave(
    void* data,
    wl_keyboard* keyboard,
    uint32_t serial,
    wl_surface* surface)
{
    auto* state = static_cast<WaylandState*>(data);
    state->tracked_keys_pressed.fill(false);
}


static void keyboard_key(
    void* data,
    wl_keyboard* keyboard,
    uint32_t serial,
    uint32_t time,
    uint32_t key,
    uint32_t state_value)
{
    auto* state = static_cast<WaylandState*>(data);

    if (!state->keyboard_state)
        return;

    xkb_keysym_t keysym = xkb_state_key_get_one_sym(
        state->keyboard_state,
        key + 8);

    if (!is_tracked_keysym(keysym))
        return;

    bool pressed = state_value == WL_KEYBOARD_KEY_STATE_PRESSED;
    state->tracked_keys_pressed[tracked_key_index(keysym)] = pressed;
    if (state->renderer)
        state->renderer->handleKeyEvent(tracked_key_name(keysym), pressed);
}


static void keyboard_modifiers(
    void* data,
    wl_keyboard* keyboard,
    uint32_t serial,
    uint32_t mods_depressed,
    uint32_t mods_latched,
    uint32_t mods_locked,
    uint32_t group)
{
    auto* state = static_cast<WaylandState*>(data);

    if (state->keyboard_state)
    {
        xkb_state_update_mask(
            state->keyboard_state,
            mods_depressed,
            mods_latched,
            mods_locked,
            0,
            0,
            group);
    }
}


static void keyboard_repeat_info(
    void* data,
    wl_keyboard* keyboard,
    int32_t rate,
    int32_t delay)
{
}


static const wl_keyboard_listener keyboard_listener =
{
    keyboard_keymap,
    keyboard_enter,
    keyboard_leave,
    keyboard_key,
    keyboard_modifiers,
    keyboard_repeat_info
};


static void seat_capabilities(
    void* data,
    wl_seat* seat,
    uint32_t capabilities)
{
    auto* state = static_cast<WaylandState*>(data);

    if ((capabilities & WL_SEAT_CAPABILITY_KEYBOARD) && !state->keyboard)
    {
        state->keyboard = wl_seat_get_keyboard(seat);
        wl_keyboard_add_listener(state->keyboard, &keyboard_listener, state);
    }
    else if (!(capabilities & WL_SEAT_CAPABILITY_KEYBOARD) && state->keyboard)
    {
        wl_keyboard_release(state->keyboard);
        state->keyboard = nullptr;
        state->tracked_keys_pressed.fill(false);
    }
}


static void seat_name(
    void* data,
    wl_seat* seat,
    const char* name)
{
}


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
    if (state.keyboard)
        wl_keyboard_release(state.keyboard);

    if (state.seat)
        wl_seat_release(state.seat);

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

    if (state.keyboard_state)
        xkb_state_unref(state.keyboard_state);

    if (state.keyboard_keymap)
        xkb_keymap_unref(state.keyboard_keymap);

    if (state.keyboard_context)
        xkb_context_unref(state.keyboard_context);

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
    state.renderer = &renderer;
    renderer.initializeRenderer(state.display, state.egl_window);
    renderer.initTriangle();
    while (state.running)
    {
        if (wl_display_dispatch_pending(state.display) < 0)
            break;

        if (wl_display_flush(state.display) < 0)
            break;

        pollfd fd{wl_display_get_fd(state.display), POLLIN, 0};
        if (wl_display_prepare_read(state.display) == 0)
        {
            int poll_result = poll(&fd, 1, 16);
            if (poll_result == 0)
            {
                wl_display_cancel_read(state.display);
            }
            else if (poll_result < 0)
            {
                wl_display_cancel_read(state.display);
                if (errno == EINTR)
                    continue;

                std::cerr << "Failed to poll Wayland events\n";
                break;
            }
            else if (fd.revents & POLLIN)
            {
                if (wl_display_read_events(state.display) < 0)
                    break;
            }
            else
            {
                wl_display_cancel_read(state.display);
            }

            if (fd.revents & (POLLERR | POLLHUP | POLLNVAL))
                break;
        }

        renderer.render(state.width, state.height);
    }
    cleanup_wayland(state);

    return 0;
}