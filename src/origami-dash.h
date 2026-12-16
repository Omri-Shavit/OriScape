// SPDX-License-Identifier: GPL-2.0-or-later
/** @file
 * Dash patterns for fold lines, fitted to their length.
 *
 * A mountain or valley fold is drawn with a dash pattern whose gaps are sized so that a whole
 * number of dashes (and, for mountains, dots) fits the line exactly. Whenever a document changes
 * the patterns of its fold lines are refitted to their current lengths: that covers creating a
 * fold, moving its endpoints and scaling a diagram that contains it.
 */
/*
 * Released under GNU GPL v2+, read the file 'COPYING' for more information.
 */

#ifndef INKSCAPE_ORIGAMI_DASH_H
#define INKSCAPE_ORIGAMI_DASH_H

#include <string>
#include <vector>

class SPDocument;

namespace Inkscape::Origami {

/// The dash lengths a fold line of this kind ("valleyFold", "smallMountainFold", ...) is drawn with:
/// fitted to its length, in the units of the length and stroke width given. Empty for any other kind.
std::vector<double> fold_dashes(std::string const &kind, double length, double width);

/// Keep the dash patterns of @a doc's fold lines fitted to their lengths from now on.
void watch_fold_dashes(SPDocument *doc);

} // namespace Inkscape::Origami

#endif // INKSCAPE_ORIGAMI_DASH_H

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
