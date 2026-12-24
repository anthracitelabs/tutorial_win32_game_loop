#if !defined(UI_SCROLL_VIEW_H)
#define UI_SCROLL_VIEW_H

#include "game_math.h"

typedef struct {
    Rect view_rect;     // Visible viewport box
    float content_h;         // Total height of scrollable items
    float scroll_y;          // Current rendered scroll offset
    float target_scroll_y;   // Target offset for smooth wheel scrolling
    v2 mouse_pos;
	v2 mouse_pressed_pos;
    // Scrollbar interaction state
    bool dragging_thumb;
    float drag_grab_offset;  // Mouse Y offset inside the thumb when grabbed
} UIScrollView;

static inline float clampf(float val, float min_v, float max_v) {
    if (val < min_v) return min_v;
    if (val > max_v) return max_v;
    return val;
}

void ui_scroll_update(UIScrollView *sv, v2 mouse, float wheel_dy, bool mouse_down, bool mouse_pressed, float dt) {
    float view_h = sv->view_rect.h;
    float max_scroll = sv->content_h - view_h;

    // 1. Nothing to scroll if content fits inside viewport
    if (max_scroll <= 0.0f) {
        sv->scroll_y = 0.0f;
        sv->target_scroll_y = 0.0f;
        sv->dragging_thumb = false;
        return;
    }

    // 2. Compute scrollbar track & thumb geometry (right edge of view_rect)
    float bar_w = 10.0f;
    Rect track = {
        sv->view_rect.x + sv->view_rect.w - bar_w,
        sv->view_rect.y,
        bar_w,
        view_h
    };

    float visible_ratio = view_h / sv->content_h;
    float thumb_h = clampf(view_h * visible_ratio, 20.0f, view_h);
    float max_thumb_travel = view_h - thumb_h;

    float scroll_ratio = clampf(sv->scroll_y / max_scroll, 0.0f, 1.0f);
    Rect thumb = {
        track.x,
        track.y + (scroll_ratio * max_thumb_travel),
        bar_w,
        thumb_h
    };

    // 3. Mouse wheel input (when hovering anywhere in the scroll view)
    if (wheel_dy != 0.0f && PointInRect(mouse, sv->view_rect)) {
        float wheel_speed = 5.0f; // Pixels per wheel notch
        sv->target_scroll_y -= wheel_dy * wheel_speed;
        sv->target_scroll_y = clampf(sv->target_scroll_y, 0.0f, max_scroll);
    }

    // 4. Scrollbar click & drag
    if (mouse_pressed) {
        if (PointInRect(mouse, thumb)) {
            sv->dragging_thumb = true;
            sv->drag_grab_offset = mouse.y - thumb.y;
        } else if (PointInRect(mouse, track)) {
            // Clicked on track: jump thumb center to mouse and start dragging
            sv->dragging_thumb = true;
            sv->drag_grab_offset = thumb_h * 0.5f;
        }
    }

    if (!mouse_down) {
        sv->dragging_thumb = false;
    }

    if (sv->dragging_thumb && max_thumb_travel > 0.0f) {
        float new_thumb_y = mouse.y - sv->drag_grab_offset;
        float t = clampf((new_thumb_y - track.y) / max_thumb_travel, 0.0f, 1.0f);
        sv->target_scroll_y = t * max_scroll;
        sv->scroll_y = sv->target_scroll_y; // Snap immediately while dragging
    } else {
        // 5. Smoothly damp toward target_scroll_y for wheel input
        float blend = 1.0f - expf(-25.0f * dt);
        sv->scroll_y += (sv->target_scroll_y - sv->scroll_y) * blend;
        if (fabsf(sv->target_scroll_y - sv->scroll_y) < 0.1f) {
            sv->scroll_y = sv->target_scroll_y;
        }
    }

    // 6. Final safety clamp (handles dynamic content_h shrinking)
    sv->target_scroll_y = clampf(sv->target_scroll_y, 0.0f, max_scroll);
    sv->scroll_y = clampf(sv->scroll_y, 0.0f, max_scroll);
	sv->mouse_pos.x = mouse.x;
	sv->mouse_pos.y = mouse.y;
}


#endif
