// Aseprite
// Copyright (C) 2026  Igara Studio S.A.
//
// This program is distributed under the terms of
// the End-User License Agreement for Aseprite.

#ifndef APP_UI_COLOR_PICKER_PANEL_H_INCLUDED
#define APP_UI_COLOR_PICKER_PANEL_H_INCLUDED
#pragma once

#include "app/ui/color_picker_bar.h"
#include "app/ui/layout.h"
#include "obs/signal.h"
#include "ui/button.h"
#include "ui/label.h"
#include "ui/widget.h"

#include <memory>

namespace app {

class ColorPickerResizeGrip;

// An in-app floating/dockable panel that contains ColorPickerBar.
// It is attached to the active Editor (so it is painted over the
// canvas) and keeps its own bounds instead of filling the editor.
class ColorPickerPanel : public ui::Widget {
public:
  ColorPickerPanel();
  ~ColorPickerPanel();

  void applyState(const Layout::ColorPickerState& state, bool notify = false);
  Layout::ColorPickerState state() const;

  void setWantedVisible(bool visible);
  bool isWantedVisible() const { return m_wantVisible; }
  void updateVisibility(bool allowed);

  void onParentResize();
  void clampToParent();
  void onGripResize();
  void resetState();

  // The widget that defines the four corners of the picker (typically
  // the workspace/canvas area, not the whole main window).
  void setAnchor(ui::Widget* anchor);
  void notifyStateChanged() { StateChanged(); }

  obs::signal<void()> CloseRequested;
  obs::signal<void()> StateChanged;

protected:
  bool onProcessMessage(ui::Message* msg) override;
  void onResize(ui::ResizeEvent& ev) override;
  void onPaint(ui::PaintEvent& ev) override;
  void onInitTheme(ui::InitThemeEvent& ev) override;

private:
  bool titleBarHit(const gfx::Point& pos) const;
  void applyDockedBounds();
  void maybeDock();
  gfx::Rect anchorBounds() const;

  ui::VBox m_box;
  ui::HBox m_titleBar;
  ui::Label m_title;
  ui::Button m_closeButton;
  ColorPickerBar m_bar;
  std::unique_ptr<ColorPickerResizeGrip> m_grip;

  bool m_wantVisible = false;
  bool m_allowed = false;
  bool m_floating = false;
  ui::Widget* m_anchor = nullptr;
  bool m_dragging = false;
  bool m_dragMoved = false;
  int m_dragThreshold = 0;
  int m_corner = 0;
  gfx::Point m_dragOffset;
  gfx::Point m_dragStartGlobal;
  gfx::Point m_lastMouse;
  gfx::Rect m_floatingBounds = gfx::Rect(0, 0, 240, 320);
  gfx::Rect m_desiredBounds = gfx::Rect(0, 0, 240, 320);
};

} // namespace app

#endif
