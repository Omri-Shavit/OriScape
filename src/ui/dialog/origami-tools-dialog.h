// SPDX-License-Identifier: GPL-2.0-or-later
/** @file
 * Dockable dialog hosting the origami tools panel.
 */
#ifndef INKSCAPE_UI_DIALOG_ORIGAMI_TOOLS_DIALOG_H
#define INKSCAPE_UI_DIALOG_ORIGAMI_TOOLS_DIALOG_H

#include <gtkmm/scrolledwindow.h>

#include "ui/dialog/dialog-base.h"

namespace Inkscape::UI::Widget {
class OrigamiToolsPanel;
} // namespace Inkscape::UI::Widget

namespace Inkscape::UI::Dialog {

class OrigamiToolsDialog final : public DialogBase
{
public:
    OrigamiToolsDialog();

private:
    void desktopReplaced() final;

    Gtk::ScrolledWindow _scroller;
    UI::Widget::OrigamiToolsPanel *_panel = nullptr;
};

} // namespace Inkscape::UI::Dialog

#endif // INKSCAPE_UI_DIALOG_ORIGAMI_TOOLS_DIALOG_H
