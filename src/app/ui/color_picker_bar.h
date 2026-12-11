// Aseprite
// Copyright (C) 2026  Igara Studio S.A.
//
// This program is distributed under the terms of
// the End-User License Agreement for Aseprite.

#ifndef APP_UI_COLOR_PICKER_BAR_H_INCLUDED
#define APP_UI_COLOR_PICKER_BAR_H_INCLUDED
#pragma once

#include "app/context_observer.h"
#include "app/ui/color_button.h"
#include "obs/connection.h"
#include "ui/box.h"
#include "ui/combobox.h"
#include "ui/mouse_button.h"

namespace app {

class ColorSelector;
class ColorWheel;

// A small color picker that reuses the ColorBar selectors without
// the palette. It is meant to be hosted by ColorPickerPanel.
class ColorPickerBar : public ui::VBox,
                       public ContextObserver {
public:
  enum class Type {
    TintShadeTone,
    Spectrum,
    RGBWheel,
    RYBWheel,
    NormalMapWheel,
  };

  ColorPickerBar();
  ~ColorPickerBar();

  Type type() const { return m_type; }
  void setType(Type type, bool updateColorBar = true);

  void syncFromColorBar();

  // ContextObserver impl
  void onActiveSiteChange(const Site& site) override;

private:
  void onPickColor(const app::Color& color, ui::MouseButton button);
  void onFgButtonChange(const app::Color& color);
  void onBgButtonChange(const app::Color& color);

  ui::HBox m_typeBar;
  ui::BoxFiller m_typeFiller;
  ui::ComboBox m_typeCombo;
  ui::VBox m_selectorPlaceholder;
  ui::HBox m_colorHelpers;
  ColorButton m_fgColor;
  ColorButton m_bgColor;

  ColorSelector* m_tintShadeTone = nullptr;
  ColorSelector* m_spectrum = nullptr;
  ColorWheel* m_wheel = nullptr;
  ColorSelector* m_selector = nullptr;
  Type m_type = Type::RGBWheel;
  bool m_updating = false;
  bool m_updatingType = false;

  obs::scoped_connection m_fgConn;
  obs::scoped_connection m_bgConn;
  obs::scoped_connection m_typeConn;
  obs::scoped_connection m_selectorConn;
};

} // namespace app

#endif
