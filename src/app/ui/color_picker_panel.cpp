// Aseprite
// Copyright (C) 2026  Igara Studio S.A.
//
// This program is distributed under the terms of
// the End-User License Agreement for Aseprite.

#ifdef HAVE_CONFIG_H
  #include "config.h"
#endif

#include "app/ui/color_picker_panel.h"

#include "app/i18n/strings.h"
#include "app/ui/skin/skin_theme.h"
#include "os/system.h"
#include "ui/cursor_type.h"
#include "ui/graphics.h"
#include "ui/message.h"
#include "ui/paint_event.h"
#include "ui/resize_event.h"
#include "ui/scale.h"
#include "ui/system.h"

#include <algorithm>
#include <climits>
#include <cmath>
#include <string>

namespace app {

using namespace ui;

// Resize grip placed at the bottom-right corner of ColorPickerPanel.
class ColorPickerResizeGrip : public Widget {
public:
  explicit ColorPickerResizeGrip(ColorPickerPanel* panel) : m_panel(panel) {}

protected:
  bool onProcessMessage(Message* msg) override
  {
    switch (msg->type()) {
      case kMouseDownMessage: {
        auto* mouse = static_cast<MouseMessage*>(msg);
        if (mouse->left()) {
          m_resizing = true;
          m_startBounds = m_panel->bounds();
          m_startScreen = mouse->screenPosition();
          captureMouse();
          return true;
        }
        break;
      }

      case kMouseMoveMessage:
        if (m_resizing && hasCapture()) {
          auto* mouse = static_cast<MouseMessage*>(msg);
          const gfx::Point delta = mouse->screenPosition() - m_startScreen;
          const int minW = 180 * guiscale();
          const int minH = 220 * guiscale();
          const int w = std::max(minW, m_startBounds.w + delta.x);
          const int h = std::max(minH, m_startBounds.h + delta.y);
          m_panel->setBounds(gfx::Rect(m_startBounds.x, m_startBounds.y, w, h));
          m_panel->clampToParent();
          m_panel->onGripResize();
          return true;
        }
        break;

      case kMouseUpMessage:
        if (m_resizing) {
          releaseMouse();
          m_resizing = false;
          m_panel->notifyStateChanged();
          return true;
        }
        break;

      case kSetCursorMessage:
        set_mouse_cursor(kSizeSECursor);
        return true;
    }
    return Widget::onProcessMessage(msg);
  }

  void onPaint(PaintEvent& ev) override
  {
    Widget::onPaint(ev);

    auto* theme = skin::SkinTheme::get(this);
    Graphics* g = ev.graphics();
    const gfx::Rect b = clientBounds();
    const gfx::Color color = theme->colors.text();
    for (int i = 0; i < 3; ++i) {
      const int o = i * 4 * guiscale();
      g->drawLine(color,
                  gfx::Point(b.x2() - 2 - o, b.y2() - 2),
                  gfx::Point(b.x2() - 2, b.y2() - 2 - o));
    }
  }

private:
  ColorPickerPanel* m_panel;
  bool m_resizing = false;
  gfx::Rect m_startBounds;
  gfx::Point m_startScreen;
};

ColorPickerPanel::ColorPickerPanel()
  : m_title("")
  , m_closeButton("x")
  , m_bar()
{
  setBorder(gfx::Border(1 * guiscale()));

  m_box.setExpansive(true);

  std::string title = Strings::Translate("color_picker_title");
  if (title == "color_picker_title")
    title = "Color Picker";
  m_title.setText(title);
  m_title.setExpansive(true);
  m_titleBar.addChild(&m_title);
  m_closeButton.setExpansive(false);
  m_titleBar.addChild(&m_closeButton);

  m_box.addChild(&m_titleBar);
  m_bar.setExpansive(true);
  m_box.addChild(&m_bar);

  addChild(&m_box);

  m_grip = std::make_unique<ColorPickerResizeGrip>(this);
  addChild(m_grip.get());

  m_closeButton.Click.connect([this] { CloseRequested(); });

  // Start with a normal panel size.  The layout/state can override this
  // later, but never leave the widget at 0x0 (its children would
  // overflow into the surrounding UI as a thin strip).
  setBounds(gfx::Rect(0, 0, 240 * guiscale(), 320 * guiscale()));

  setVisible(false);
}

ColorPickerPanel::~ColorPickerPanel() = default;

void ColorPickerPanel::applyState(const Layout::ColorPickerState& state, bool notify)
{
  m_wantVisible = state.visible;
  m_floating = state.floating;
  m_corner = std::clamp(state.corner, 0, 3);
  if (state.bounds.w > 0 && state.bounds.h > 0)
    m_floatingBounds = state.bounds;

  if (m_floating) {
    setBounds(m_floatingBounds);
    clampToParent();
  }
  else {
    setBounds(m_floatingBounds);
    applyDockedBounds();
  }

  updateVisibility(m_allowed);
  if (notify)
    StateChanged();
}

Layout::ColorPickerState ColorPickerPanel::state() const
{
  Layout::ColorPickerState state;
  state.visible = m_wantVisible;
  state.floating = m_floating;
  state.corner = m_corner;
  state.bounds = bounds();
  return state;
}

void ColorPickerPanel::setWantedVisible(bool visible)
{
  if (m_wantVisible == visible)
    return;

  m_wantVisible = visible;
  updateVisibility(m_allowed);
}

void ColorPickerPanel::updateVisibility(bool allowed)
{
  m_allowed = allowed;
  const bool visible = m_wantVisible && m_allowed;
  if (visible) {
    // Reapply the geometry every time the panel becomes visible: the
    // parent can have a zero size while the layout is being loaded,
    // and we don't want to keep a degenerate 1x1 panel from that
    // moment.
    if (m_floating) {
      setBounds(m_floatingBounds);
      clampToParent();
    }
    else {
      applyDockedBounds();
    }
  }
  setVisible(visible);
}

void ColorPickerPanel::onParentResize()
{
  if (!m_wantVisible)
    return;

  if (m_floating)
    clampToParent();
  else
    applyDockedBounds();
}

void ColorPickerPanel::onGripResize()
{
  m_floatingBounds.w = bounds().w;
  m_floatingBounds.h = bounds().h;

  // If we are docked, keep the panel anchored to its corner and just
  // apply the new size chosen with the resize grip.
  if (!m_floating)
    applyDockedBounds();
}

void ColorPickerPanel::resetState()
{
  m_wantVisible = false;
  m_floating = false;
  m_corner = 0;
  m_floatingBounds = gfx::Rect(0, 0, 240, 320);
  setVisible(false);
}

void ColorPickerPanel::setAnchor(ui::Widget* anchor)
{
  m_anchor = anchor;
  if (isVisible())
    onParentResize();
}

gfx::Rect ColorPickerPanel::anchorBounds() const
{
  Widget* parentWidget = parent();
  if (!parentWidget)
    return gfx::Rect(0, 0, 640, 480);

  if (m_anchor && m_anchor->display() && parentWidget->display()) {
    const gfx::Rect a = m_anchor->boundsOnScreen();
    const gfx::Point po = parentWidget->boundsOnScreen().origin();
    if (a.w > 0 && a.h > 0)
      return gfx::Rect(a.origin() - po, a.size());
  }

  // Fallback for the case where the anchor is not yet attached to a
  // display: compute its rectangle by walking up to our parent.  This
  // is what makes the panel appear over the workspace (and not over the
  // palette/menu gap) even during the first layout pass.
  if (m_anchor) {
    gfx::Rect a = m_anchor->bounds();
    for (Widget* w = m_anchor->parent(); w && w != parentWidget; w = w->parent())
      a.offset(w->bounds().origin());
    if (a.w > 0 && a.h > 0)
      return a;
  }

  gfx::Rect pb = parentWidget->clientBounds();
  if (pb.w <= 0 || pb.h <= 0)
    pb = gfx::Rect(0, 0, 640, 480);
  return pb;
}

void ColorPickerPanel::clampToParent()
{
  Widget* parentWidget = parent();
  if (!parentWidget)
    return;

  const gfx::Rect pb = anchorBounds();
  gfx::Rect r = bounds();
  const int minW = 240 * guiscale();
  const int minH = 220 * guiscale();
  r.w = std::clamp(r.w, minW, std::max(minW, pb.w));
  r.h = std::clamp(r.h, minH, std::max(minH, pb.h));
  r.x = std::clamp(r.x, pb.x, std::max(pb.x, pb.x2() - r.w));
  r.y = std::clamp(r.y, pb.y, std::max(pb.y, pb.y2() - r.h));
  setBounds(r);
  if (m_floating)
    m_floatingBounds = r;
}

bool ColorPickerPanel::onProcessMessage(Message* msg)
{
  switch (msg->type()) {
    case kMouseDownMessage: {
      auto* mouse = static_cast<MouseMessage*>(msg);
      if (mouse->left() && titleBarHit(mouse->position())) {
        m_dragging = true;
        m_dragMoved = false;
        m_dragThreshold = 3 * guiscale();
        m_dragOffset = mouse->position();
        m_dragStartGlobal = bounds().origin() + mouse->position();
        m_lastMouse = m_dragStartGlobal;
        captureMouse();
        return true;
      }
      break;
    }

    case kMouseMoveMessage:
      if (m_dragging && hasCapture()) {
        auto* mouse = static_cast<MouseMessage*>(msg);
        const gfx::Point global = bounds().origin() + mouse->position();
        m_lastMouse = global;

        if (!m_dragMoved) {
          const gfx::Point d = global - m_dragStartGlobal;
          if (std::abs(d.x) + std::abs(d.y) > m_dragThreshold)
            m_dragMoved = true;
        }

        if (m_dragMoved) {
          m_floating = true;
          gfx::Rect r(global.x - m_dragOffset.x,
                      global.y - m_dragOffset.y,
                      bounds().w,
                      bounds().h);
          setBounds(r);
          clampToParent();
          m_floatingBounds = bounds();
        }
        return true;
      }
      break;

    case kMouseUpMessage:
      if (m_dragging) {
        releaseMouse();
        m_dragging = false;
        if (m_dragMoved) {
          maybeDock();
          notifyStateChanged();
        }
        return true;
      }
      break;

    case kSetCursorMessage: {
      auto* mouse = static_cast<MouseMessage*>(msg);
      if (titleBarHit(mouse->position())) {
        set_mouse_cursor(kMoveCursor);
        return true;
      }
      break;
    }
  }
  return Widget::onProcessMessage(msg);
}

void ColorPickerPanel::onResize(ResizeEvent& ev)
{
  // The editor (our parent when a document is open) lays out all its
  // children to fill its client area.  We are an overlay panel, so
  // ignore that assignment and restore our own bounds.
  if (parentWidget() &&
      ev.bounds() == parentWidget()->childrenBounds() &&
      m_desiredBounds.w > 0 &&
      m_desiredBounds.h > 0 &&
      ev.bounds() != m_desiredBounds) {
    ResizeEvent fixed(this, m_desiredBounds);
    Widget::onResize(fixed);
    return;
  }

  const int minW = 240 * guiscale();
  const int minH = 220 * guiscale();

  // A visible panel must never collapse to a strip.  This can happen if
  // the parent lays out before our anchor is available.
  if (isVisible() &&
      (ev.bounds().w < minW || ev.bounds().h < minH)) {
    const gfx::Rect fixed(ev.bounds().x,
                          ev.bounds().y,
                          std::max(minW, ev.bounds().w),
                          std::max(minH, ev.bounds().h));
    m_desiredBounds = fixed;
    Widget::onResize(ResizeEvent(this, fixed));
    return;
  }

  m_desiredBounds = ev.bounds();
  Widget::onResize(ev);

  const int gripSize = 12 * guiscale();
  const gfx::Rect cb = clientBounds();
  m_box.setBounds(gfx::Rect(cb.x,
                            cb.y,
                            std::max(1, cb.w - gripSize),
                            std::max(1, cb.h - gripSize)));
  m_grip->setBounds(gfx::Rect(cb.x2() - gripSize, cb.y2() - gripSize, gripSize, gripSize));

  if (m_floating)
    m_floatingBounds = bounds();
}

void ColorPickerPanel::onPaint(PaintEvent& ev)
{
  Widget::onPaint(ev);
}

void ColorPickerPanel::onInitTheme(InitThemeEvent& ev)
{
  Widget::onInitTheme(ev);
  auto* theme = skin::SkinTheme::get(this);
  setBgColor(theme->colors.face());
}

bool ColorPickerPanel::titleBarHit(const gfx::Point& pos) const
{
  const gfx::Point p = pos - m_box.bounds().origin();
  if (!m_titleBar.bounds().contains(p))
    return false;

  const gfx::Point q = p - m_titleBar.bounds().origin();
  return !m_closeButton.bounds().contains(q);
}

void ColorPickerPanel::applyDockedBounds()
{
  Widget* parentWidget = parent();
  if (!parentWidget)
    return;

  const gfx::Rect pb = anchorBounds();

  const int margin = 8 * guiscale();
  int w = std::max(240 * guiscale(), m_floatingBounds.w);
  int h = std::max(220 * guiscale(), m_floatingBounds.h);
  w = std::min(w, std::max(240 * guiscale(), pb.w - 2 * margin));
  h = std::min(h, std::max(220 * guiscale(), pb.h - 2 * margin));

  int x = margin;
  int y = margin;
  switch (m_corner) {
    case 0: // top-left
      x = pb.x + margin;
      y = pb.y + margin;
      break;
    case 1: // top-right
      x = pb.x2() - w - margin;
      y = pb.y + margin;
      break;
    case 2: // bottom-left
      x = pb.x + margin;
      y = pb.y2() - h - margin;
      break;
    case 3: // bottom-right
      x = pb.x2() - w - margin;
      y = pb.y2() - h - margin;
      break;
  }

  setBounds(gfx::Rect(x, y, w, h));
}

void ColorPickerPanel::maybeDock()
{
  Widget* parentWidget = parent();
  if (!parentWidget)
    return;

  const gfx::Rect pb = anchorBounds();
  const gfx::Point corners[4] = {
    gfx::Point(pb.x, pb.y),
    gfx::Point(pb.x2(), pb.y),
    gfx::Point(pb.x, pb.y2()),
    gfx::Point(pb.x2(), pb.y2())
  };

  int bestCorner = -1;
  int bestDistance = INT_MAX;
  for (int i = 0; i < 4; ++i) {
    const int distance = std::abs(m_lastMouse.x - corners[i].x) +
                         std::abs(m_lastMouse.y - corners[i].y);
    if (distance < bestDistance) {
      bestDistance = distance;
      bestCorner = i;
    }
  }

  if (bestCorner >= 0 && bestDistance <= 80 * guiscale()) {
    m_corner = bestCorner;
    m_floating = false;
    applyDockedBounds();
  }
  else {
    m_floating = true;
    m_floatingBounds = bounds();
    clampToParent();
  }
}

} // namespace app
