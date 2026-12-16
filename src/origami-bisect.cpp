// SPDX-License-Identifier: GPL-2.0-or-later
/** @file
 * Angle bisector and perpendicular bisector tools; see origami-bisect.h.
 */
/*
 * Released under GNU GPL v2+, read the file 'COPYING' for more information.
 */

#include "origami-bisect.h"

#include <algorithm>
#include <cstdlib>
#include <string>
#include <vector>
#include <2geom/path.h>
#include <2geom/pathvector.h>
#include <gdk/gdkkeysyms.h>
#include <glib/gi18n.h>

#include "desktop.h"
#include "display/control/canvas-item-bpath.h"
#include "display/control/canvas-item-ptr.h"
#include "message-stack.h"
#include "origami-dash.h"
#include "origami-fold.h"
#include "object/sp-namedview.h"
#include "origami-tools.h"
#include "snap.h"
#include "svg/svg-color.h"
#include "xml/repr.h"

namespace Inkscape::Origami {

namespace {

double const TINY = 1e-6;      ///< two clicks closer than this are the same point
double const DOT_RADIUS = 4.0; ///< of a marked point, in screen pixels

struct Bisector
{
    SPDesktop *desktop = nullptr;
    BisectorKind kind = BisectorKind::Angle;
    bool active = false;
    Tool const *tool = nullptr;           ///< the line style the result is drawn in
    std::vector<Geom::Point> points;      ///< clicks so far, in document coordinates
    bool aimed = false;                   ///< the line's start and direction are known
    Geom::Point origin;                   ///< the line's first endpoint
    Geom::Point heading;                  ///< unit vector along the line
    bool hovering = false;
    Geom::Point hover;                    ///< the pointer, in document coordinates
    CanvasItemPtr<CanvasItemBpath> line;  ///< preview of the line, in its own style
    CanvasItemPtr<CanvasItemBpath> dots;  ///< the points clicked so far

    // How the line looks on screen, taken from the tool's style (in px).
    uint32_t stroke = 0x231f20ff;
    double width = 1;
    std::vector<double> dashes;
};

Bisector &bisector()
{
    static auto *state = new Bisector();
    return *state;
}

void say(SPDesktop *desktop, MessageType type, char const *text)
{
    if (desktop) {
        desktop->messageStack()->flash(type, text);
    }
}

size_t clicks_needed(Bisector const &b)
{
    return b.kind == BisectorKind::Angle ? 3 : 2;
}

Geom::Path circle(Geom::Point const &c, double r)
{
    double const k = 0.5522847498 * r;
    Geom::Path path(c + Geom::Point(r, 0));
    path.appendNew<Geom::CubicBezier>(c + Geom::Point(r, k), c + Geom::Point(k, r), c + Geom::Point(0, r));
    path.appendNew<Geom::CubicBezier>(c + Geom::Point(-k, r), c + Geom::Point(-r, k), c + Geom::Point(-r, 0));
    path.appendNew<Geom::CubicBezier>(c + Geom::Point(-r, -k), c + Geom::Point(-k, -r), c + Geom::Point(0, -r));
    path.appendNew<Geom::CubicBezier>(c + Geom::Point(k, -r), c + Geom::Point(r, -k), c + Geom::Point(r, 0));
    path.close();
    return path;
}

/// The point of the line through origin and heading nearest to @a point.
Geom::Point project(Bisector const &b, Geom::Point const &point)
{
    return b.origin + b.heading * Geom::dot(point - b.origin, b.heading);
}

/// Work out where the line starts and which way it runs, once the clicks are all in.
void aim(Bisector &b)
{
    if (b.kind == BisectorKind::Angle) {
        auto const &a = b.points[0];
        auto const &vertex = b.points[1];
        auto const &c = b.points[2];
        b.origin = vertex;
        bool const has_u = Geom::distance(a, vertex) > TINY;
        bool const has_v = Geom::distance(c, vertex) > TINY;
        auto const u = has_u ? Geom::unit_vector(a - vertex) : Geom::Point();
        auto const v = has_v ? Geom::unit_vector(c - vertex) : Geom::Point();
        if (has_u && has_v) {
            auto const sum = u + v;
            // Opposite rays make a straight angle, bisected by the perpendicular.
            b.heading = sum.length() < 1e-9 ? Geom::rot90(u) : Geom::unit_vector(sum);
        } else {
            b.heading = has_u ? u : v; // one ray is missing: the bisector runs along the other
        }
    } else {
        auto const &a = b.points[0];
        auto const &c = b.points[1];
        b.origin = (a + c) / 2;
        b.heading = Geom::unit_vector(Geom::rot90(c - a));
    }
    b.aimed = true;
}

void refresh(Bisector &b)
{
    if (!b.active || !b.desktop) {
        return;
    }
    double const zoom = std::max(b.desktop->current_zoom(), 1e-9);
    auto const to_screen_space = b.desktop->doc2dt();

    Geom::PathVector dots;
    for (auto const &point : b.points) {
        dots.push_back(circle(point * to_screen_space, DOT_RADIUS / zoom));
    }
    b.dots->set_bpath(dots);

    Geom::PathVector line;
    if (b.aimed && b.hovering) {
        auto const end = project(b, b.hover);
        if (Geom::distance(end, b.origin) > TINY) {
            Geom::Path path(b.origin * to_screen_space);
            path.appendNew<Geom::LineSegment>(end * to_screen_space);
            line.push_back(path);
        }
    }
    b.line->set_bpath(line);
    b.line->set_stroke_width(std::max(1.0, b.width * zoom));
    // Folds are fitted to the length they will have, just as they are once drawn; the lengths here
    // are in px, like the tool style, whatever units the document uses.
    auto pattern = b.dashes;
    if (!line.empty()) {
        auto const &path = line.front();
        auto const fitted = fold_dashes(b.tool->prefix, Geom::distance(path.initialPoint(), path.finalPoint()), b.width);
        if (!fitted.empty()) {
            pattern = fitted;
        }
    }
    std::vector<double> dashes;
    for (auto const length : pattern) {
        dashes.push_back(std::max(length * zoom, 0.1));
    }
    b.line->set_dashes(std::move(dashes));
}

void read_style(Bisector &b)
{
    b.stroke = 0x231f20ff;
    b.width = 1;
    b.dashes.clear();
    SPCSSAttr *css = sp_repr_css_attr_new();
    sp_repr_css_attr_add_from_string(css, b.tool->style.c_str());
    b.stroke = sp_svg_read_color(sp_repr_css_property(css, "stroke", "#231f20"), 0x231f20ff) | 0xff;
    b.width = std::atof(sp_repr_css_property(css, "stroke-width", "1"));
    std::string const dashes = sp_repr_css_property(css, "stroke-dasharray", "none");
    if (dashes != "none") {
        char const *text = dashes.c_str();
        char *end = nullptr;
        while (*text) {
            double const length = std::strtod(text, &end);
            if (end == text) {
                ++text; // a separator
                continue;
            }
            b.dashes.push_back(length);
            text = end;
        }
    }
    sp_repr_css_attr_unref(css);
}

void message_for_next_click(Bisector &b)
{
    char const *text = nullptr;
    if (b.aimed) {
        text = _("Click where the line ends: it stops at the point of the bisector nearest the click. Esc to cancel.");
    } else if (b.kind == BisectorKind::Angle) {
        text = b.points.empty() ? _("Angle bisector: click point a, then the corner b, then point c. Esc to cancel.")
                                : b.points.size() == 1 ? _("Click the corner of the angle, b.")
                                                       : _("Click point c.");
    } else {
        text = b.points.empty() ? _("Perpendicular bisector: click point a, then point b. Esc to cancel.")
                                : _("Click point b.");
    }
    say(b.desktop, NORMAL_MESSAGE, text);
}

} // namespace

void start_bisector(SPDesktop *desktop, BisectorKind kind)
{
    cancel_fold();
    cancel_bisector();
    if (!desktop) {
        return;
    }
    auto &b = bisector();
    b.desktop = desktop;
    b.kind = kind;
    b.active = true;
    b.tool = last_line_tool();
    if (!b.tool) {
        b.active = false;
        b.desktop = nullptr;
        return;
    }
    b.points.clear();
    b.aimed = false;
    b.hovering = false;
    read_style(b);

    b.dots = make_canvasitem<CanvasItemBpath>(desktop->getCanvasControls());
    b.dots->set_stroke(0x2b7fffff);
    b.dots->set_fill(0x2b7fffff, SP_WIND_RULE_NONZERO);
    b.dots->set_stroke_width(1);
    b.line = make_canvasitem<CanvasItemBpath>(desktop->getCanvasControls());
    b.line->set_stroke(b.stroke);
    b.line->set_fill(0x00000000, SP_WIND_RULE_NONZERO);
    refresh(b);
    message_for_next_click(b);
}

void cancel_bisector()
{
    auto &b = bisector();
    b.line.reset();
    b.dots.reset();
    b.points.clear();
    b.active = false;
    b.aimed = false;
    b.hovering = false;
    b.desktop = nullptr;
    b.tool = nullptr;
}

namespace {
/// The pointer position in document coordinates, snapped when snapping is on.
Geom::Point snapped_point(SPDesktop *desktop, Geom::Point const &world)
{
    auto p = desktop->w2d(world);
    auto &m = desktop->getNamedView()->snap_manager;
    m.setup(desktop);
    m.freeSnapReturnByRef(p, Inkscape::SNAPSOURCE_NODE_HANDLE);
    m.unSetup();
    return p * desktop->dt2doc();
}
} // namespace

bool bisect_on_motion(SPDesktop *desktop, Geom::Point const &world)
{
    auto &b = bisector();
    if (!b.active || b.desktop != desktop) {
        return false;
    }
    b.hover = snapped_point(desktop, world);
    b.hovering = true;
    refresh(b);
    return false; // the pointer is still the active tool's to use
}

bool bisect_on_button_press(SPDesktop *desktop, Geom::Point const &world, unsigned button)
{
    auto &b = bisector();
    if (!b.active || b.desktop != desktop) {
        return false;
    }
    if (button == 3) {
        cancel_bisector();
        return true;
    }
    if (button != 1) {
        return false;
    }
    auto const point = snapped_point(desktop, world);

    if (b.aimed) {
        auto const end = project(b, point);
        if (Geom::distance(end, b.origin) <= TINY) {
            say(desktop, WARNING_MESSAGE, _("Click somewhere else: that would make a line of no length."));
            return true;
        }
        auto const tool = b.tool;
        auto const origin = b.origin;
        cancel_bisector();
        add_line(desktop, *tool, origin, end);
        return true;
    }

    if (b.kind == BisectorKind::Angle && b.points.size() == 2 && Geom::distance(b.points[0], b.points[1]) <= TINY &&
        Geom::distance(point, b.points[1]) <= TINY) {
        say(desktop, WARNING_MESSAGE, _("All three points would be the same: click point c somewhere else."));
        return true;
    }
    if (b.kind == BisectorKind::Perpendicular && b.points.size() == 1 && Geom::distance(b.points[0], point) <= TINY) {
        say(desktop, WARNING_MESSAGE, _("Click point b somewhere other than point a."));
        return true;
    }

    b.points.push_back(point);
    if (b.points.size() == clicks_needed(b)) {
        aim(b);
    }
    b.hover = point;
    b.hovering = true;
    refresh(b);
    message_for_next_click(b);
    return true;
}

bool bisect_on_key_press(SPDesktop *desktop, unsigned keyval)
{
    auto &b = bisector();
    if (b.active && b.desktop == desktop && keyval == GDK_KEY_Escape) {
        cancel_bisector();
        return true;
    }
    return false;
}

} // namespace Inkscape::Origami
