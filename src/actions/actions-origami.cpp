// SPDX-License-Identifier: GPL-2.0-or-later
/*
 * Gio::Actions for the origami tools.
 *
 * The contents of this file may be used under the GNU General Public License Version 2 or later.
 */

#include "actions-origami.h"

#include <giomm.h>
#include <glibmm/i18n.h>

#include "desktop.h"
#include "document.h"
#include "inkscape-application.h"
#include "inkscape-window.h"
#include "origami-bisect.h"
#include "origami-dash.h"
#include "origami-fold.h"
#include "origami-tools.h"

namespace {

void origami_add_step(SPDesktop *desktop)
{
    Inkscape::Origami::add_step(desktop);
}

void origami_add_empty_step(SPDesktop *desktop)
{
    Inkscape::Origami::add_step(desktop, false);
}

void origami_apply_fold(SPDesktop *desktop)
{
    Inkscape::Origami::apply_fold(desktop);
}

void origami_angle_bisector(SPDesktop *desktop)
{
    Inkscape::Origami::start_bisector(desktop, Inkscape::Origami::BisectorKind::Angle);
}

void origami_perpendicular_bisector(SPDesktop *desktop)
{
    Inkscape::Origami::start_bisector(desktop, Inkscape::Origami::BisectorKind::Perpendicular);
}

std::vector<std::vector<Glib::ustring>> const win_origami_actions = {
    // clang-format off
    {"win.origami-add-empty-step", N_("Add Empty Origami Step"), "Origami", N_("Start a new, empty step after the last one")},
    {"win.origami-add-step",   N_("Add Origami Step"), "Origami", N_("Copy the current step, without its arrows, into a new step")},
    {"win.origami-apply-fold", N_("Apply Fold"),       "Origami", N_("Fold the paper along the selected crease; click the half that moves")},
    {"win.origami-angle-bisector",         N_("Angle Bisector"),         "Origami", N_("Draw a line along the bisector of the angle made by three clicked points")},
    {"win.origami-perpendicular-bisector", N_("Perpendicular Bisector"), "Origami", N_("Draw a line along the perpendicular bisector of two clicked points")},
    // clang-format on
};

} // namespace

void add_actions_origami(InkscapeWindow *win)
{
    // Fold lines are refitted to their lengths on every change, whichever tool made it.
    if (auto const desktop = win->get_desktop()) {
        Inkscape::Origami::watch_fold_dashes(desktop->getDocument());
    }

    win->add_action("origami-add-step", sigc::bind(sigc::ptr_fun(&origami_add_step), win->get_desktop()));
    win->add_action("origami-add-empty-step", sigc::bind(sigc::ptr_fun(&origami_add_empty_step), win->get_desktop()));
    win->add_action("origami-apply-fold", sigc::bind(sigc::ptr_fun(&origami_apply_fold), win->get_desktop()));
    win->add_action("origami-angle-bisector", sigc::bind(sigc::ptr_fun(&origami_angle_bisector), win->get_desktop()));
    win->add_action("origami-perpendicular-bisector", sigc::bind(sigc::ptr_fun(&origami_perpendicular_bisector), win->get_desktop()));

    if (auto app = InkscapeApplication::instance()) {
        app->get_action_extra_data().add_data(win_origami_actions);
    }
}

/*
  Local Variables:
  mode:c++
  c-file-style:"stroustrup"
  c-file-offsets:((innamespace . 0)(inline-open . 0)(case-label . +))
  indent-tabs-mode:nil
  fill-column:99
  End:
*/
// vim: filetype=cpp:expandtab:shiftwidth=4:tabstop=8:softtabstop=4 :
