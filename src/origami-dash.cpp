// SPDX-License-Identifier: GPL-2.0-or-later
/** @file
 * Dash patterns for fold lines, fitted to their length; see origami-dash.h.
 *
 * The dash constants are multiples of the line's stroke width, and the line's length is measured
 * in the same units as its stroke-dasharray, so the pattern stays right when the diagram scales
 * (the stroke width scales with it).
 */
/*
 * Released under GNU GPL v2+, read the file 'COPYING' for more information.
 */

#include "origami-dash.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <iomanip>
#include <regex>
#include <sstream>
#include <string>
#include <vector>

#include "document.h"
#include "display/curve.h"
#include "object/sp-path.h"
#include "object/sp-root.h"
#include "xml/repr.h"

namespace Inkscape::Origami {

namespace {

/// Valley folds: a dash, then a gap. Whole dashes are laid out along the line with the gaps
/// between them stretched to fill it exactly, the gap being @a default_gap when there is room
/// for only one dash.
double dashed_gap(double d, double dash, double default_gap)
{
    int const n = static_cast<int>(std::ceil((d - dash) / (dash + default_gap)));
    if (n < 2) {
        return default_gap;
    }
    double const total_dash_length = n * dash;
    double const total_negative_space = d - total_dash_length;
    return std::max(0.0, total_negative_space / (n - 1));
}

/// Mountain folds: a dash, then two dots, each followed by a gap. Whole units are laid out along
/// the line with the gaps stretched to fill it exactly, the gap being @a default_gap when there
/// is room for only one unit.
double dash_dot_gap(double d, double dash, double dot, double default_gap)
{
    double const unit_width = 3 * default_gap + 2 * dot + dash;
    int const n_units = static_cast<int>(std::floor((d - dash) / unit_width));
    if (n_units < 1) {
        return default_gap;
    }
    double const total_stroke_length = dash + n_units * (2 * dot + dash);
    double const total_negative_space = d - total_stroke_length;
    int const n_gaps = 3 * n_units;
    return std::max(0.0, total_negative_space / n_gaps);
}

std::string number(double value)
{
    std::ostringstream out;
    out << std::setprecision(8) << value;
    return out.str();
}

/// The dash lengths for a fold of the given kind, length and stroke width, or none for anything
/// else. The constants are lengths in multiples of the stroke width (a valley's dash is 10.2904
/// stroke widths), so the line is measured in stroke widths too and the result is scaled back.
std::vector<double> dash_values(std::string const &kind, double length, double width)
{
    double const d = length / width;
    std::vector<double> values;
    auto const dashed = [&](double dash, double default_gap) {
        values = {dash, dashed_gap(d, dash, default_gap)};
    };
    auto const dotted = [&](double dash, double dot, double default_gap) {
        double const gap = dash_dot_gap(d, dash, dot, default_gap);
        values = {dash, gap, dot, gap, dot, gap};
    };
    if (kind == "valleyFold") {
        dashed(10.2904, 7.20322);
    } else if (kind == "smallValleyFold") {
        dashed(6.6666, 5.83336);
    } else if (kind == "mountainFold") {
        dotted(7.20322, 0.102797, 4.32188);
    } else if (kind == "smallMountainFold") {
        dotted(5, 0.12, 4.58337);
    }
    for (auto &value : values) {
        value *= width;
    }
    return values;
}

/// The same as a stroke-dasharray value.
std::string dash_pattern(std::string const &kind, double length, double width)
{
    std::string pattern;
    for (auto const value : dash_values(kind, length, width)) {
        pattern += (pattern.empty() ? "" : " ") + number(value);
    }
    return pattern;
}
/// The kind of fold line an object is, from its id: "mountainFold" for both mountainFold7 and the
/// copy mountainFold7-2. Empty for anything that is not a fold line.
std::string fold_kind(char const *id)
{
    static std::regex const re(R"((smallMountainFold|smallValleyFold|mountainFold|valleyFold)\d+(-\d+)?)");
    std::cmatch match;
    if (id && std::regex_match(id, match, re)) {
        return match[1].str();
    }
    return {};
}

/// How long a path is in its own user units, which is what its dash pattern is measured in.
double length_of(SPPath const *path)
{
    auto const *curve = path->curveForEdit();
    if (!curve) {
        return 0;
    }
    double total = 0;
    for (auto const &sub : curve->get_pathvector()) {
        for (auto const &segment : sub) {
            total += segment.length();
        }
    }
    return total;
}

/// Write the fold's dash pattern if its length has changed since the last time it was written.
void fit_dash(SPPath *path, std::string const &kind)
{
    auto const repr = path->getRepr();
    SPCSSAttr *css = sp_repr_css_attr(repr, "style");
    char const *width_text = sp_repr_css_property(css, "stroke-width", "");
    double const width = width_text ? std::strtod(width_text, nullptr) : 0;
    auto const pattern = width > 0 ? dash_pattern(kind, length_of(path), width) : std::string();
    if (pattern.empty()) {
        sp_repr_css_attr_unref(css);
        return;
    }
    char const *current = sp_repr_css_property(css, "stroke-dasharray", "");
    if (!current || pattern != current) {
        sp_repr_css_set_property(css, "stroke-dasharray", pattern.c_str());
        sp_repr_css_set(repr, css, "style");
    }
    sp_repr_css_attr_unref(css);
}

void fit_below(SPObject *parent)
{
    for (auto &child : parent->children) {
        if (auto const path = cast<SPPath>(&child)) {
            if (auto const kind = fold_kind(child.getId()); !kind.empty()) {
                fit_dash(path, kind);
            }
        }
        fit_below(&child);
    }
}

/// Refit every fold line in the document. Writing a dash pattern changes the document again, so
/// the guard stops a refit from starting another one while it is still running.
void fit_all(SPDocument *doc)
{
    static bool fitting = false;
    if (fitting || !doc->getRoot()) {
        return;
    }
    fitting = true;
    fit_below(doc->getRoot());
    fitting = false;
}

} // namespace

std::vector<double> fold_dashes(std::string const &kind, double length, double width)
{
    return width > 0 ? dash_values(kind, length, width) : std::vector<double>();
}

void watch_fold_dashes(SPDocument *doc)
{
    doc->connectModified([doc](unsigned) { fit_all(doc); });
}

} // namespace Inkscape::Origami
