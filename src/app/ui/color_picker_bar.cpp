// Aseprite
// Copyright (C) 2026  Igara Studio S.A.
//
// This program is distributed under the terms of
// the End-User License Agreement for Aseprite.

#ifdef HAVE_CONFIG_H
  #include "config.h"
#endif

#include "app/ui/color_picker_bar.h"

#include "app/i18n/strings.h"
#include "app/ui/color_bar.h"
#include "app/ui/color_selector.h"
#include "app/ui/color_spectrum.h"
#include "app/ui/color_tint_shade_tone.h"
#include "app/ui/color_wheel.h"
#include "app/ui_context.h"
#include "ui/box.h"

namespace app {

ColorPickerBar::ColorPickerBar()
  : ui::VBox()
  , m_typeButtons(3)
  , m_fgColor(ColorBar::instance() ? ColorBar::instance()->getFgColor() : app::Color::fromRgb(0, 0, 0),
              ColorBar::instance() ? ColorBar::instance()->fgColorButton()->pixelFormat() :
                                     doc::IMAGE_RGB,
              ColorBarButtonsOptions())
  , m_bgColor(ColorBar::instance() ? ColorBar::instance()->getBgColor() : app::Color::fromRgb(0, 0, 0),
              ColorBar::instance() ? ColorBar::instance()->fgColorButton()->pixelFormat() :
                                     doc::IMAGE_RGB,
              ColorBarButtonsOptions())
{
  m_typeFiller.setExpansive(true);
  m_typeBar.setExpansive(false);
  m_typeBar.addChild(&m_typeFiller);

  m_typeButtons.setMultiMode(ButtonSet::MultiMode::One);
  m_typeButtons.addItem(Strings::Translate("color_picker_tint"));
  m_typeButtons.addItem(Strings::Translate("color_picker_spectrum"));
  m_typeButtons.addItem(Strings::Translate("color_picker_wheel"));
  m_typeConn = m_typeButtons.ItemChange.connect([this](ButtonSet::Item* item) {
    const int index = m_typeButtons.getItemIndex(item);
    if (index >= 0)
      setType(static_cast<Type>(index));
  });
  m_typeBar.addChild(&m_typeButtons);
  addChild(&m_typeBar);

  m_selectorPlaceholder.setExpansive(true);
  addChild(&m_selectorPlaceholder);

  m_colorHelpers.setExpansive(false);
  m_fgColor.setExpansive(true);
  m_bgColor.setExpansive(true);
  m_colorHelpers.addChild(&m_fgColor);
  m_colorHelpers.addChild(&m_bgColor);
  addChild(&m_colorHelpers);

  m_fgColor.Change.connect(&ColorPickerBar::onFgButtonChange, this);
  m_bgColor.Change.connect(&ColorPickerBar::onBgButtonChange, this);

  if (ColorBar* colorBar = ColorBar::instance()) {
    m_fgConn = colorBar->fgColorButton()->Change.connect(&ColorPickerBar::onFgButtonChange, this);
    m_bgConn = colorBar->bgColorButton()->Change.connect(&ColorPickerBar::onBgButtonChange, this);
  }

  UIContext* ctx = UIContext::instance();
  if (ctx)
    ctx->add_observer(this);

  setType(Type::RGBWheel);
  syncFromColorBar();
}

ColorPickerBar::~ColorPickerBar()
{
  UIContext* ctx = UIContext::instance();
  if (ctx)
    ctx->remove_observer(this);
}

void ColorPickerBar::setType(Type type)
{
  m_type = type;
  m_typeButtons.setSelectedItem(static_cast<int>(type), false);

  if (type == Type::TintShadeTone && !m_tintShadeTone) {
    m_tintShadeTone = new ColorTintShadeTone;
    m_tintShadeTone->setExpansive(true);
    m_tintShadeTone->ColorChange.connect(&ColorPickerBar::onPickColor, this);
    m_selectorPlaceholder.addChild(m_tintShadeTone);
  }
  else if (type == Type::Spectrum && !m_spectrum) {
    m_spectrum = new ColorSpectrum;
    m_spectrum->setExpansive(true);
    m_spectrum->ColorChange.connect(&ColorPickerBar::onPickColor, this);
    m_selectorPlaceholder.addChild(m_spectrum);
  }
  else if (type == Type::RGBWheel && !m_wheel) {
    auto* wheel = new ColorWheel;
    wheel->setExpansive(true);
    wheel->setColorModel(ColorWheel::ColorModel::RGB);
    wheel->ColorChange.connect(&ColorPickerBar::onPickColor, this);
    m_wheel = wheel;
    m_selectorPlaceholder.addChild(m_wheel);
  }

  if (m_tintShadeTone)
    m_tintShadeTone->setVisible(type == Type::TintShadeTone);
  if (m_spectrum)
    m_spectrum->setVisible(type == Type::Spectrum);
  if (m_wheel)
    m_wheel->setVisible(type == Type::RGBWheel);

  switch (type) {
    case Type::TintShadeTone: m_selector = m_tintShadeTone; break;
    case Type::Spectrum:      m_selector = m_spectrum; break;
    case Type::RGBWheel:      m_selector = m_wheel; break;
  }

  if (m_selector && ColorBar::instance())
    m_selector->selectColor(ColorBar::instance()->getFgColor());

  m_selectorPlaceholder.layout();
}

void ColorPickerBar::syncFromColorBar()
{
  ColorBar* colorBar = ColorBar::instance();
  if (!colorBar || m_updating)
    return;

  m_updating = true;
  const doc::PixelFormat pixelFormat = colorBar->fgColorButton()->pixelFormat();
  m_fgColor.setPixelFormat(pixelFormat);
  m_bgColor.setPixelFormat(pixelFormat);
  m_fgColor.setColor(colorBar->getFgColor());
  m_bgColor.setColor(colorBar->getBgColor());
  if (m_selector)
    m_selector->selectColor(colorBar->getFgColor());
  m_updating = false;
}

void ColorPickerBar::onPickColor(const app::Color& color, ui::MouseButton button)
{
  ColorBar* colorBar = ColorBar::instance();
  if (!colorBar || m_updating)
    return;

  m_updating = true;
  if (button == ui::kButtonRight) {
    m_bgColor.setColor(color);
    colorBar->setBgColor(color);
  }
  else {
    m_fgColor.setColor(color);
    colorBar->setFgColor(color);
  }
  if (m_selector)
    m_selector->selectColor(colorBar->getFgColor());
  m_updating = false;
}

void ColorPickerBar::onFgButtonChange(const app::Color& color)
{
  ColorBar* colorBar = ColorBar::instance();
  if (!colorBar || m_updating)
    return;

  m_updating = true;
  m_fgColor.setColor(color);
  colorBar->setFgColor(color);
  if (m_selector)
    m_selector->selectColor(color);
  m_updating = false;
}

void ColorPickerBar::onBgButtonChange(const app::Color& color)
{
  ColorBar* colorBar = ColorBar::instance();
  if (!colorBar || m_updating)
    return;

  m_updating = true;
  m_bgColor.setColor(color);
  colorBar->setBgColor(color);
  m_updating = false;
}

void ColorPickerBar::onActiveSiteChange(const Site& site)
{
  syncFromColorBar();
}

} // namespace app
