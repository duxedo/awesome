/*
 * ewmh.c - EWMH support functions
 *
 * Copyright © 2007-2009 Julien Danjou <julien@danjou.info>
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License along
 * with this program; if not, write to the Free Software Foundation, Inc.,
 * 51 Franklin Street, Fifth Floor, Boston, MA 02110-1301 USA.
 *
 */

#include "ewmh.h"

#include "common/atoms.h"
#include "draw.h"
#include "globalconf.h"
#include "objects/client.h"
#include "objects/tag.h"
#include "xwindow.h"

#include <sys/types.h>
#include <unistd.h>
#include <xcb/xcb.h>
#include <xcb/xcb_atom.h>

#define NET_WM_STATE_REMOVE 0
#define NET_WM_STATE_ADD 1
#define NET_WM_STATE_TOGGLE 2

#define ALL_DESKTOPS 0xffffffff

/** Update client EWMH hints.
 * \param L The Lua VM state.
 */
static int ewmh_client_update_hints(lua_State* L) {
    auto c = client_class.checkudata<client>(L, 1);
    xcb_atom_t state[10]; /* number of defined state atoms */
    size_t i = 0;

    if (c->modal) {
        state[i++] = ATOM_NET_WM_STATE_MODAL;
    }
    if (c->fullscreen) {
        state[i++] = ATOM_NET_WM_STATE_FULLSCREEN;
    }
    if (c->maximized_vertical || c->maximized) {
        state[i++] = ATOM_NET_WM_STATE_MAXIMIZED_VERT;
    }
    if (c->maximized_horizontal || c->maximized) {
        state[i++] = ATOM_NET_WM_STATE_MAXIMIZED_HORZ;
    }
    if (c->sticky) {
        state[i++] = ATOM_NET_WM_STATE_STICKY;
    }
    if (c->skip_taskbar) {
        state[i++] = ATOM_NET_WM_STATE_SKIP_TASKBAR;
    }
    if (c->above) {
        state[i++] = ATOM_NET_WM_STATE_ABOVE;
    }
    if (c->below) {
        state[i++] = ATOM_NET_WM_STATE_BELOW;
    }
    if (c->minimized) {
        state[i++] = ATOM_NET_WM_STATE_HIDDEN;
    }
    if (c->urgent) {
        state[i++] = ATOM_NET_WM_STATE_DEMANDS_ATTENTION;
    }

    getConnection().replace_property(c->window, ATOM_NET_WM_STATE, XCB_ATOM_ATOM, std::span{state, i});

    return 0;
}

static int ewmh_update_net_active_window(lua_State* /*L*/) {
    xcb_window_t win;

    if (Manager::get().focus.client) {
        win = Manager::get().focus.client->window;
    } else {
        win = XCB_NONE;
    }

    getConnection().replace_property(
      Manager::get().screen->root, ATOM_NET_ACTIVE_WINDOW, XCB_ATOM_WINDOW, win);
    return 0;
}

static int ewmh_update_net_client_list(lua_State* /*L*/) {
    xcb_window_t* wins = p_alloca(xcb_window_t, Manager::get().clients.size());

    int n = 0;
    for (auto* client : Manager::get().clients) {
        wins[n++] = (client)->window;
    }

    getConnection().replace_property(
      Manager::get().screen->root, ATOM_NET_CLIENT_LIST, XCB_ATOM_WINDOW, std::span(wins, n));

    return 0;
}

static int ewmh_client_update_frame_extents(lua_State* L) {
    auto c = client_class.checkudata<client>(L, 1);
    uint32_t extents[4];

    extents[0] = c->border_width + c->titlebar[CLIENT_TITLEBAR_LEFT].size;
    extents[1] = c->border_width + c->titlebar[CLIENT_TITLEBAR_RIGHT].size;
    extents[2] = c->border_width + c->titlebar[CLIENT_TITLEBAR_TOP].size;
    extents[3] = c->border_width + c->titlebar[CLIENT_TITLEBAR_BOTTOM].size;

    getConnection().replace_property(c->window, ATOM_NET_FRAME_EXTENTS, XCB_ATOM_CARDINAL, extents);

    return 0;
}

void ewmh_init(void) {
    xcb_atom_t atom[] = {ATOM_NET_SUPPORTED,
                         ATOM_NET_SUPPORTING_WM_CHECK,
                         ATOM_NET_STARTUP_ID,
                         ATOM_NET_CLIENT_LIST,
                         ATOM_NET_CLIENT_LIST_STACKING,
                         ATOM_NET_NUMBER_OF_DESKTOPS,
                         ATOM_NET_CURRENT_DESKTOP,
                         ATOM_NET_DESKTOP_NAMES,
                         ATOM_NET_ACTIVE_WINDOW,
                         ATOM_NET_CLOSE_WINDOW,
                         ATOM_NET_FRAME_EXTENTS,
                         ATOM_NET_WM_NAME,
                         ATOM_NET_WM_STRUT_PARTIAL,
                         ATOM_NET_WM_ICON_NAME,
                         ATOM_NET_WM_VISIBLE_ICON_NAME,
                         ATOM_NET_WM_DESKTOP,
                         ATOM_NET_WM_WINDOW_TYPE,
                         ATOM_NET_WM_WINDOW_TYPE_DESKTOP,
                         ATOM_NET_WM_WINDOW_TYPE_DOCK,
                         ATOM_NET_WM_WINDOW_TYPE_TOOLBAR,
                         ATOM_NET_WM_WINDOW_TYPE_MENU,
                         ATOM_NET_WM_WINDOW_TYPE_UTILITY,
                         ATOM_NET_WM_WINDOW_TYPE_SPLASH,
                         ATOM_NET_WM_WINDOW_TYPE_DIALOG,
                         ATOM_NET_WM_WINDOW_TYPE_DROPDOWN_MENU,
                         ATOM_NET_WM_WINDOW_TYPE_POPUP_MENU,
                         ATOM_NET_WM_WINDOW_TYPE_TOOLTIP,
                         ATOM_NET_WM_WINDOW_TYPE_NOTIFICATION,
                         ATOM_NET_WM_WINDOW_TYPE_COMBO,
                         ATOM_NET_WM_WINDOW_TYPE_DND,
                         ATOM_NET_WM_WINDOW_TYPE_NORMAL,
                         ATOM_NET_WM_ICON,
                         ATOM_NET_WM_PID,
                         ATOM_NET_WM_STATE,
                         ATOM_NET_WM_STATE_STICKY,
                         ATOM_NET_WM_STATE_SKIP_TASKBAR,
                         ATOM_NET_WM_STATE_FULLSCREEN,
                         ATOM_NET_WM_STATE_MAXIMIZED_HORZ,
                         ATOM_NET_WM_STATE_MAXIMIZED_VERT,
                         ATOM_NET_WM_STATE_ABOVE,
                         ATOM_NET_WM_STATE_BELOW,
                         ATOM_NET_WM_STATE_MODAL,
                         ATOM_NET_WM_STATE_HIDDEN,
                         ATOM_NET_WM_STATE_DEMANDS_ATTENTION};

    xcb_screen_t* xscreen = Manager::get().screen;

    getConnection().replace_property(xscreen->root, ATOM_NET_SUPPORTED, XCB_ATOM_ATOM, atom);

    /* create our own window */
    xcb_window_t father = getConnection().generate_id();

    getConnection().create_window(xscreen->root_depth,
                                  father,
                                  xscreen->root,
                                  {-1, -1, 1, 1},
                                  0,
                                  XCB_COPY_FROM_PARENT,
                                  xscreen->root_visual,
                                  0);

    getConnection().replace_property(
      xscreen->root, ATOM_NET_SUPPORTING_WM_CHECK, XCB_ATOM_WINDOW, father);

    getConnection().replace_property(father, ATOM_NET_SUPPORTING_WM_CHECK, XCB_ATOM_WINDOW, father);

    /* set the window manager name */
    getConnection().replace_property(father, ATOM_NET_WM_NAME, ATOM_UTF8_STRING, "awesome");

    /* Set an instance, just because we can */
    xwindow_set_class_instance(father);

    /* set the window manager PID */
    int32_t i = getpid();
    getConnection().replace_property(father, ATOM_NET_WM_PID, XCB_ATOM_CARDINAL, i);
}

static void ewmh_update_maximize(bool h, bool status, bool toggle) {
    lua_State* L = globalconf_get_lua_State();

    if (h) {
        lua_pushliteral(L, "client_maximize_horizontal");
    } else {
        lua_pushliteral(L, "client_maximize_vertical");
    }

    /* Create table argument with raise=true. */
    lua_newtable(L);
    lua_pushliteral(L, "toggle");
    lua_pushboolean(L, toggle);
    lua_settable(L, -3);
    lua_pushliteral(L, "status");
    lua_pushboolean(L, status);
    lua_settable(L, -3);

    luaA_object_emit_signal(L, -3, "request::geometry", 2);
}

void ewmh_init_lua(void) {
    lua_State* L = globalconf_get_lua_State();

    client_class.connect_signal(L, "focus", ewmh_update_net_active_window);
    client_class.connect_signal(L, "unfocus", ewmh_update_net_active_window);
    client_class.connect_signal(L, "request::manage", ewmh_update_net_client_list);
    client_class.connect_signal(L, "request::unmanage", ewmh_update_net_client_list);
    client_class.connect_signal(L, "property::modal", ewmh_client_update_hints);
    client_class.connect_signal(L, "property::fullscreen", ewmh_client_update_hints);
    client_class.connect_signal(L, "property::maximized_horizontal", ewmh_client_update_hints);
    client_class.connect_signal(L, "property::maximized_vertical", ewmh_client_update_hints);
    client_class.connect_signal(L, "property::maximized", ewmh_client_update_hints);
    client_class.connect_signal(L, "property::sticky", ewmh_client_update_hints);
    client_class.connect_signal(L, "property::skip_taskbar", ewmh_client_update_hints);
    client_class.connect_signal(L, "property::above", ewmh_client_update_hints);
    client_class.connect_signal(L, "property::below", ewmh_client_update_hints);
    client_class.connect_signal(L, "property::minimized", ewmh_client_update_hints);
    client_class.connect_signal(L, "property::urgent", ewmh_client_update_hints);
    client_class.connect_signal(L, "property::titlebar_top", ewmh_client_update_frame_extents);
    client_class.connect_signal(L, "property::titlebar_bottom", ewmh_client_update_frame_extents);
    client_class.connect_signal(L, "property::titlebar_right", ewmh_client_update_frame_extents);
    client_class.connect_signal(L, "property::titlebar_left", ewmh_client_update_frame_extents);
    client_class.connect_signal(L, "property::border_width", ewmh_client_update_frame_extents);
    client_class.connect_signal(L, "request::manage", ewmh_client_update_frame_extents);
    /* NET_CURRENT_DESKTOP handling */
    client_class.connect_signal(L, "focus", ewmh_update_net_current_desktop);
    client_class.connect_signal(L, "unfocus", ewmh_update_net_current_desktop);
    client_class.connect_signal(L, "tagged", ewmh_update_net_current_desktop);
    client_class.connect_signal(L, "untagged", ewmh_update_net_current_desktop);
    tag_class.connect_signal(L, "property::selected", ewmh_update_net_current_desktop);
}

/** Set the client list in stacking order, bottom to top.
 */
void ewmh_update_net_client_list_stacking(void) {
    size_t n = 0;
    std::vector<xcb_window_t> wins(Manager::get().getStack().size());

    for (auto* client : Manager::get().getStack()) {
        wins[n++] = (client)->window;
    }

    getConnection().replace_property(
      Manager::get().screen->root, ATOM_NET_CLIENT_LIST_STACKING, XCB_ATOM_WINDOW, std::span{wins});
}

void ewmh_update_net_numbers_of_desktop(void) {
    uint32_t count = Manager::get().tags.size();

    getConnection().replace_property(
      Manager::get().screen->root, ATOM_NET_NUMBER_OF_DESKTOPS, XCB_ATOM_CARDINAL, count);
}

int ewmh_update_net_current_desktop(lua_State* /*L*/) {
    uint32_t idx = tags_get_current_or_first_selected_index();

    getConnection().replace_property(
      Manager::get().screen->root, ATOM_NET_CURRENT_DESKTOP, XCB_ATOM_CARDINAL, idx);
    return 0;
}

void ewmh_update_net_desktop_names(void) {
    std::vector<char> buf;

    for (const auto& tag : Manager::get().tags) {
        auto tagname = tag.get()->name;
        buf.insert(buf.begin() + buf.size(), tagname.data(), tagname.data() + (tagname.size()) + 1);
    }

    getConnection().replace_property(
      Manager::get().screen->root, ATOM_NET_DESKTOP_NAMES, ATOM_UTF8_STRING, buf);
}

static void ewmh_process_state_atom(client* c, xcb_atom_t state, int set) {
    lua_State* L = globalconf_get_lua_State();
    luaA_object_push(L, c);

    if (state == ATOM_NET_WM_STATE_STICKY) {
        if (set == NET_WM_STATE_REMOVE) {
            client_set_sticky(L, -1, false);
        } else if (set == NET_WM_STATE_ADD) {
            client_set_sticky(L, -1, true);
        } else if (set == NET_WM_STATE_TOGGLE) {
            client_set_sticky(L, -1, !c->sticky);
        }
    } else if (state == ATOM_NET_WM_STATE_SKIP_TASKBAR) {
        if (set == NET_WM_STATE_REMOVE) {
            client_set_skip_taskbar(L, -1, false);
        } else if (set == NET_WM_STATE_ADD) {
            client_set_skip_taskbar(L, -1, true);
        } else if (set == NET_WM_STATE_TOGGLE) {
            client_set_skip_taskbar(L, -1, !c->skip_taskbar);
        }
    } else if (state == ATOM_NET_WM_STATE_FULLSCREEN) {
        if (set == NET_WM_STATE_REMOVE) {
            client_set_fullscreen(L, -1, false);
        } else if (set == NET_WM_STATE_ADD) {
            client_set_fullscreen(L, -1, true);
        } else if (set == NET_WM_STATE_TOGGLE) {
            client_set_fullscreen(L, -1, !c->fullscreen);
        }
    } else if (state == ATOM_NET_WM_STATE_MAXIMIZED_HORZ) {
        if (set == NET_WM_STATE_REMOVE) {
            ewmh_update_maximize(true, false, false);
        } else if (set == NET_WM_STATE_ADD) {
            ewmh_update_maximize(true, true, false);
        } else if (set == NET_WM_STATE_TOGGLE) {
            ewmh_update_maximize(true, false, true);
        }
    } else if (state == ATOM_NET_WM_STATE_MAXIMIZED_VERT) {
        if (set == NET_WM_STATE_REMOVE) {
            ewmh_update_maximize(false, false, false);
        } else if (set == NET_WM_STATE_ADD) {
            ewmh_update_maximize(false, true, false);
        } else if (set == NET_WM_STATE_TOGGLE) {
            ewmh_update_maximize(false, false, true);
        }
    } else if (state == ATOM_NET_WM_STATE_ABOVE) {
        if (set == NET_WM_STATE_REMOVE) {
            client_set_above(L, -1, false);
        } else if (set == NET_WM_STATE_ADD) {
            client_set_above(L, -1, true);
        } else if (set == NET_WM_STATE_TOGGLE) {
            client_set_above(L, -1, !c->above);
        }
    } else if (state == ATOM_NET_WM_STATE_BELOW) {
        if (set == NET_WM_STATE_REMOVE) {
            client_set_below(L, -1, false);
        } else if (set == NET_WM_STATE_ADD) {
            client_set_below(L, -1, true);
        } else if (set == NET_WM_STATE_TOGGLE) {
            client_set_below(L, -1, !c->below);
        }
    } else if (state == ATOM_NET_WM_STATE_MODAL) {
        if (set == NET_WM_STATE_REMOVE) {
            client_set_modal(L, -1, false);
        } else if (set == NET_WM_STATE_ADD) {
            client_set_modal(L, -1, true);
        } else if (set == NET_WM_STATE_TOGGLE) {
            client_set_modal(L, -1, !c->modal);
        }
    } else if (state == ATOM_NET_WM_STATE_HIDDEN) {
        if (set == NET_WM_STATE_REMOVE) {
            client_set_minimized(L, -1, false);
        } else if (set == NET_WM_STATE_ADD) {
            client_set_minimized(L, -1, true);
        } else if (set == NET_WM_STATE_TOGGLE) {
            client_set_minimized(L, -1, !c->minimized);
        }
    } else if (state == ATOM_NET_WM_STATE_DEMANDS_ATTENTION) {
        if (set == NET_WM_STATE_REMOVE) {
            lua_pushboolean(L, false);
            /*TODO v5: Add a context */
            luaA_object_emit_signal(L, -2, "request::urgent", 1);
        } else if (set == NET_WM_STATE_ADD) {
            lua_pushboolean(L, true);
            /*TODO v5: Add a context */
            luaA_object_emit_signal(L, -2, "request::urgent", 1);
        } else if (set == NET_WM_STATE_TOGGLE) {
            lua_pushboolean(L, !c->urgent);
            /*TODO v5: Add a context */
            luaA_object_emit_signal(L, -2, "request::urgent", 1);
        }
    }

    lua_pop(L, 1);
}

static void ewmh_process_desktop(client* c, uint32_t desktop) {
    lua_State* L = globalconf_get_lua_State();
    int idx = desktop;
    if (desktop == ALL_DESKTOPS) {
        luaA_object_push(L, c);
        lua_pushboolean(L, true);
        /*TODO v5: Move the context argument to arg1 */
        luaA_object_emit_signal(L, -2, "request::tag", 1);
        /* Pop the client, arguments are already popped */
        lua_pop(L, 1);
    } else if (idx >= 0 && idx < (int)Manager::get().tags.size()) {
        luaA_object_push(L, c);
        luaA_object_push(L, Manager::get().tags[idx].get());
        /*TODO v5: Move the context argument to arg1 */
        luaA_object_emit_signal(L, -2, "request::tag", 1);
        /* Pop the client, arguments are already popped */
        lua_pop(L, 1);
    }
}

int ewmh_process_client_message(xcb_client_message_event_t* ev) {
    client* c;

    if (ev->type == ATOM_NET_CURRENT_DESKTOP) {
        int idx = ev->data.data32[0];
        if (idx >= 0 && idx < (int)Manager::get().tags.size()) {
            lua_State* L = globalconf_get_lua_State();
            luaA_object_push(L, Manager::get().tags[idx].get());
            lua_pushliteral(L, "ewmh");
            luaA_object_emit_signal(L, -2, "request::select", 1);
            lua_pop(L, 1);
        }
    } else if (ev->type == ATOM_NET_CLOSE_WINDOW) {
        if ((c = client_getbywin(ev->window))) {
            client_kill(c);
        }
    } else if (ev->type == ATOM_NET_WM_DESKTOP) {
        if ((c = client_getbywin(ev->window))) {
            ewmh_process_desktop(c, ev->data.data32[0]);
        }
    } else if (ev->type == ATOM_NET_WM_STATE) {
        if ((c = client_getbywin(ev->window))) {
            ewmh_process_state_atom(c, (xcb_atom_t)ev->data.data32[1], ev->data.data32[0]);
            if (ev->data.data32[2]) {
                ewmh_process_state_atom(c, (xcb_atom_t)ev->data.data32[2], ev->data.data32[0]);
            }
        }
    } else if (ev->type == ATOM_NET_ACTIVE_WINDOW) {
        if ((c = client_getbywin(ev->window))) {
            lua_State* L = globalconf_get_lua_State();
            luaA_object_push(L, c);
            lua_pushliteral(L, "ewmh");

            /* Create table argument with raise=true. */
            lua_newtable(L);
            lua_pushliteral(L, "raise");
            lua_pushboolean(L, true);
            lua_settable(L, -3);

            luaA_object_emit_signal(L, -3, "request::activate", 2);
            lua_pop(L, 1);
        }
    }

    return 0;
}

/** Update the client active desktop.
 * This is "wrong" since it can be on several tags, but EWMH has a strict view
 * of desktop system so just take the first tag.
 * \param c The client.
 */
void ewmh_client_update_desktop(client* c) {
    uint32_t i;

    if (c->sticky) {
        static uint32_t desktops = ALL_DESKTOPS;
        getConnection().replace_property(c->window, ATOM_NET_WM_DESKTOP, XCB_ATOM_CARDINAL, desktops);
        return;
    }
    for (i = 0; i < (size_t)Manager::get().tags.size(); i++) {
        if (is_client_tagged(c, Manager::get().tags[i].get())) {
            getConnection().replace_property(c->window, ATOM_NET_WM_DESKTOP, XCB_ATOM_CARDINAL, i);
            return;
        }
    }
    /* It doesn't have any tags, remove the property */
    getConnection().delete_property(c->window, ATOM_NET_WM_DESKTOP);
}

/** Update the client struts.
 * \param window The window to update the struts for.
 * \param strut The strut type to update the window with.
 */
void ewmh_update_strut(xcb_window_t window, strut_t* strut) {
    if (window) {
        const uint32_t state[] = {strut->left,
                                  strut->right,
                                  strut->top,
                                  strut->bottom,
                                  strut->left_start_y,
                                  strut->left_end_y,
                                  strut->right_start_y,
                                  strut->right_end_y,
                                  strut->top_start_x,
                                  strut->top_end_x,
                                  strut->bottom_start_x,
                                  strut->bottom_end_x};

        getConnection().replace_property(window, ATOM_NET_WM_STRUT_PARTIAL, XCB_ATOM_CARDINAL, state);
    }
}

/** Update the window type.
 * \param window The window to update.
 * \param type The new type to set.
 */
void ewmh_update_window_type(xcb_window_t window, uint32_t type) {
    getConnection().replace_property(window, ATOM_NET_WM_WINDOW_TYPE, XCB_ATOM_ATOM, type);
}

void ewmh_client_check_hints(client* c) {
    xcb_atom_t* state;
    void* data = NULL;
    bool is_h_max = false;
    bool is_v_max = false;

    /* Send the GetProperty requests which will be processed later */
    auto c0 = getConnection().get_property_unchecked(
      false, c->window, ATOM_NET_WM_DESKTOP, XCB_GET_PROPERTY_TYPE_ANY, 0, 1);

    auto c1 = getConnection().get_property_unchecked(
      false, c->window, ATOM_NET_WM_STATE, XCB_ATOM_ATOM, 0, UINT32_MAX);

    auto c2 = getConnection().get_property_unchecked(
      false, c->window, ATOM_NET_WM_WINDOW_TYPE, XCB_ATOM_ATOM, 0, UINT32_MAX);

    auto reply = getConnection().get_property_reply(c0);
    if (reply && reply->value_len && (data = xcb_get_property_value(reply.get()))) {
        ewmh_process_desktop(c, *(uint32_t*)data);
    }

    reply = getConnection().get_property_reply(c1);
    if (reply && (data = xcb_get_property_value(reply.get()))) {
        state = reinterpret_cast<xcb_atom_t*>(data);
        for (int i = 0; i < xcb_get_property_value_length(reply.get()) / (int)sizeof(xcb_atom_t);
             i++) {
            if (state[i] == ATOM_NET_WM_STATE_MAXIMIZED_HORZ) {
                is_h_max = true;
            } else if (state[i] == ATOM_NET_WM_STATE_MAXIMIZED_VERT) {
                is_v_max = true;
            } else {
                ewmh_process_state_atom(c, state[i], NET_WM_STATE_ADD);
            }
        }
    }

    /* Check maximization manually */
    if (is_h_max && is_v_max) {
        lua_State* L = globalconf_get_lua_State();
        luaA_object_push(L, c);
        client_set_maximized(L, -1, true);
        lua_pop(L, 1);
    } else if (is_h_max) {
        lua_State* L = globalconf_get_lua_State();
        luaA_object_push(L, c);
        client_set_maximized_horizontal(L, -1, true);
        lua_pop(L, 1);
    } else if (is_v_max) {
        lua_State* L = globalconf_get_lua_State();
        luaA_object_push(L, c);
        client_set_maximized_vertical(L, -1, true);
        lua_pop(L, 1);
    }

    reply = getConnection().get_property_reply(c2);
    if (reply && (data = xcb_get_property_value(reply.get()))) {
        c->has_NET_WM_WINDOW_TYPE = true;
        state = reinterpret_cast<xcb_atom_t*>(data);
        for (int i = 0; i < xcb_get_property_value_length(reply.get()) / (int)sizeof(xcb_atom_t);
             i++) {
            if (state[i] == ATOM_NET_WM_WINDOW_TYPE_DESKTOP) {
                c->type = MAX(c->type, WINDOW_TYPE_DESKTOP);
            } else if (state[i] == ATOM_NET_WM_WINDOW_TYPE_DIALOG) {
                c->type = MAX(c->type, WINDOW_TYPE_DIALOG);
            } else if (state[i] == ATOM_NET_WM_WINDOW_TYPE_SPLASH) {
                c->type = MAX(c->type, WINDOW_TYPE_SPLASH);
            } else if (state[i] == ATOM_NET_WM_WINDOW_TYPE_DOCK) {
                c->type = MAX(c->type, WINDOW_TYPE_DOCK);
            } else if (state[i] == ATOM_NET_WM_WINDOW_TYPE_MENU) {
                c->type = MAX(c->type, WINDOW_TYPE_MENU);
            } else if (state[i] == ATOM_NET_WM_WINDOW_TYPE_TOOLBAR) {
                c->type = MAX(c->type, WINDOW_TYPE_TOOLBAR);
            } else if (state[i] == ATOM_NET_WM_WINDOW_TYPE_UTILITY) {
                c->type = MAX(c->type, WINDOW_TYPE_UTILITY);
            }
        }
    } else {
        c->has_NET_WM_WINDOW_TYPE = false;
    }
}

/** Process the WM strut of a client.
 * \param c The client.
 */
void ewmh_process_client_strut(client* c) {
    void* data;

    xcb_get_property_cookie_t strut_q = getConnection().get_property_unchecked(
      false, c->window, ATOM_NET_WM_STRUT_PARTIAL, XCB_ATOM_CARDINAL, 0, 12);
    auto strut_r = getConnection().get_property_reply(strut_q);

    if (strut_r && strut_r->value_len && (data = xcb_get_property_value(strut_r.get()))) {
        auto strut = (uint32_t*)data;

        if (c->strut.left != strut[0] || c->strut.right != strut[1] || c->strut.top != strut[2] ||
            c->strut.bottom != strut[3] || c->strut.left_start_y != strut[4] ||
            c->strut.left_end_y != strut[5] || c->strut.right_start_y != strut[6] ||
            c->strut.right_end_y != strut[7] || c->strut.top_start_x != strut[8] ||
            c->strut.top_end_x != strut[9] || c->strut.bottom_start_x != strut[10] ||
            c->strut.bottom_end_x != strut[11]) {
            c->strut.left = strut[0];
            c->strut.right = strut[1];
            c->strut.top = strut[2];
            c->strut.bottom = strut[3];
            c->strut.left_start_y = strut[4];
            c->strut.left_end_y = strut[5];
            c->strut.right_start_y = strut[6];
            c->strut.right_end_y = strut[7];
            c->strut.top_start_x = strut[8];
            c->strut.top_end_x = strut[9];
            c->strut.bottom_start_x = strut[10];
            c->strut.bottom_end_x = strut[11];

            lua_State* L = globalconf_get_lua_State();
            luaA_object_push(L, c);
            luaA_object_emit_signal(L, -1, "property::struts", 0);
            lua_pop(L, 1);
        }
    }
}

/** Send request to get NET_WM_ICON (EWMH)
 * \param w The window.
 * \return The cookie associated with the request.
 */
xcb_get_property_cookie_t ewmh_window_icon_get_unchecked(xcb_window_t w) {
    return getConnection().get_property_unchecked(
      false, w, ATOM_NET_WM_ICON, XCB_ATOM_CARDINAL, 0, UINT32_MAX);
}

static cairo_surface_t* ewmh_window_icon_from_reply_next(uint32_t** data, uint32_t* data_end) {
    uint32_t width, height;
    uint64_t data_len;
    uint32_t* icon_data;

    if (data_end - *data <= 2) {
        return NULL;
    }

    width = (*data)[0];
    height = (*data)[1];

    /* Check that we have enough data, handling overflow */
    data_len = width * (uint64_t)height;
    if (width < 1 || height < 1 || data_len > (uint64_t)(data_end - *data) - 2) {
        return NULL;
    }

    icon_data = *data + 2;
    *data += 2 + data_len;
    return draw_surface_from_data(width, height, icon_data);
}

static std::vector<cairo_surface_handle> ewmh_window_icon_from_reply(xcb_get_property_reply_t* r) {
    uint32_t *data, *data_end;
    std::vector<cairo_surface_handle> result;
    cairo_surface_t* s;

    if (!r || r->type != XCB_ATOM_CARDINAL || r->format != 32) {
        return result;
    }

    data = (uint32_t*)xcb_get_property_value(r);
    data_end = &data[r->length];
    if (!data) {
        return result;
    }

    while ((s = ewmh_window_icon_from_reply_next(&data, data_end)) != NULL) {
        result.emplace_back(s);
    }

    return result;
}

/** Get NET_WM_ICON.
 * \param cookie The cookie.
 * \return An array of icons.
 */
std::vector<cairo_surface_handle> ewmh_window_icon_get_reply(xcb_get_property_cookie_t cookie) {
    auto r = getConnection().get_property_reply(cookie);
    return ewmh_window_icon_from_reply(r.get());
}

// vim: filetype=c:expandtab:shiftwidth=4:tabstop=8:softtabstop=4:textwidth=80
