// SPDX-License-Identifier: GPL-2.0-or-later
/** @file
 * Angle bisector and perpendicular bisector tools.
 *
 * Both draw a line in the style of the line button picked last (valley until one is picked).
 * The angle bisector takes three clicks a, b, c and starts its line at b, along the bisector of
 * the angle abc; the perpendicular bisector takes two clicks a, b and starts its line at their
 * midpoint, perpendicular to ab. One more click d ends the line at the point of that
 * line nearest to d, and until then the line follows the pointer as a preview.
 */
/*
 * Released under GNU GPL v2+, read the file 'COPYING' for more information.
 */

#ifndef INKSCAPE_ORIGAMI_BISECT_H
#define INKSCAPE_ORIGAMI_BISECT_H

#include <2geom/point.h>

class SPDesktop;

namespace Inkscape::Origami {

enum class BisectorKind
{
    Angle,
    Perpendicular,
};

/// Start collecting clicks for a bisector line.
void start_bisector(SPDesktop *desktop, BisectorKind kind);

/// Give up on the bisector in progress and take its preview down.
void cancel_bisector();

/// Canvas hooks while a bisector is in progress; each returns true if it consumed the event.
bool bisect_on_motion(SPDesktop *desktop, Geom::Point const &world);
bool bisect_on_button_press(SPDesktop *desktop, Geom::Point const &world, unsigned button);
bool bisect_on_key_press(SPDesktop *desktop, unsigned keyval);

} // namespace Inkscape::Origami

#endif // INKSCAPE_ORIGAMI_BISECT_H

/*
  Local Variables:
  mode:c++
  c-file-style:"stroustrup"
  c-file-offsets:((innamespace . 0)(inline-open . 0)(case-label . +))
  indent-tabs-mode:nil
  fill-column:99
  End:
*/
// vim: filetype=cpp:expandtab:shiftwidth=4:tabstop=8:softtabstop=4:fileencoding=utf-8:textwidth=99 :
