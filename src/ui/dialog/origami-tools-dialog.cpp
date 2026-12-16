// SPDX-License-Identifier: GPL-2.0-or-later
/** @file
 * Dockable dialog hosting the origami tools panel.
 */
#include "ui/dialog/origami-tools-dialog.h"

#include "ui/pack.h"
#include "ui/widget/origami-tools-panel.h"

namespace Inkscape::UI::Dialog {

OrigamiToolsDialog::OrigamiToolsDialog()
    : DialogBase("/dialogs/origami", "OrigamiTools")
{
    _panel = Gtk::make_managed<UI::Widget::OrigamiToolsPanel>();
    _scroller.set_policy(Gtk::POLICY_NEVER, Gtk::POLICY_AUTOMATIC);
    _scroller.set_hexpand(true);
    _scroller.set_vexpand(true);
    _scroller.add(*_panel);
    UI::pack_start(*this, _scroller, true, true);
    show_all_children();
}

void OrigamiToolsDialog::desktopReplaced()
{
    _panel->setDesktop(getDesktop());
}

} // namespace Inkscape::UI::Dialog
