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

#include <string>

namespace app {

namespace {

std::string pickerString(const char* key, const char* fallback)
{
  const std::string s = Strings::Translate(key);
  return (s == key ? std::string(fallback) : s);
}

ColorPickerBar::Type fromColorBarSelector(ColorBar::ColorSelector selector)
{
  switch (selector) {
    case ColorBar::ColorSelector::TINT_SHADE_TONE:  return ColorPickerBar::Type::TintShadeTone;
    case ColorBar::ColorSelector::SPECTRUM:         return ColorPickerBar::Type::Spectrum;
    case ColorBar::ColorSelector::RYB_WHEEL:        return ColorPickerBar::Type::RYBWheel;
    case ColorBar::ColorSelector::NORMAL_MAP_WHEEL: return ColorPickerBar::Type::NormalMapWheel;
    case ColorBar::ColorSelector::RGB_WHEEL:        return ColorPickerBar::Type::RGBWheel;
    case ColorBar::ColorSelector::NONE:             break;
  }
  return ColorPickerBar::Type::RGBWheel;
}

ColorBar::ColorSelector toColorBarSelector(ColorPickerBar::Type type)
{
  switch (type) {
    case ColorPickerBar::Type::TintShadeTone:  return ColorBar::ColorSelector::TINT_SHADE_TONE;
    case ColorPickerBar::Type::Spectrum:       return ColorBar::ColorSelector::SPECTRUM;
    case ColorPickerBar::Type::RGBWheel:       return ColorBar::ColorSelector::RGB_WHEEL;
    case ColorPickerBar::Type::RYBWheel:       return ColorBar::ColorSelector::RYB_WHEEL;
    case ColorPickerBar::Type::NormalMapWheel: return ColorBar::ColorSelector::NORMAL_MAP_WHEEL;
  }
  return ColorBar::ColorSelector::RGB_WHEEL;
}

} // namespace

ColorPickerBar::ColorPickerBar()
  : ui::VBox()
  , m_typeCombo()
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

  m_typeCombo.addItem(pickerString("color_tint_shade_tone", "Color Tint/Shade/Tone"));
  m_typeCombo.addItem(pickerString("color_spectrum", "Color Spectrum"));
  m_typeCombo.addItem(pickerString("rgb_color_wheel", "RGB Color Wheel"));
  m_typeCombo.addItem(pickerString("ryb_color_wheel", "RYB Color Wheel"));
  m_typeCombo.addItem(pickerString("normal_map_color_wheel", "Normal Map Color Wheel"));
  m_typeConn = m_typeCombo.Change.connect([this]() {
    if (m_updatingType)
      return;

    const int index = m_typeCombo.getSelectedItemIndex();
    if (index >= 0)
      setType(static_cast<Type>(index));
  });
  m_typeBar.addChild(&m_typeCombo);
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

  ColorBar* colorBar = ColorBar::instance();
  if (colorBar) {
    m_fgConn = colorBar->fgColorButton()->Change.connect(&ColorPickerBar::onFgButtonChange, this);
    m_bgConn = colorBar->bgColorButton()->Change.connect(&ColorPickerBar::onBgButtonChange, this);
    m_selectorConn = colorBar->SelectorChange.connect([this](ColorBar::ColorSelector selector) {
      const Type type = fromColorBarSelector(selector);
      if (type != m_type)
        setType(type, false);
    });
  }

  UIContext* ctx = UIContext::instance();
  if (ctx)
    ctx->add_observer(this);

  setType(fromColorBarSelector(colorBar ? colorBar->getColorSelector() : ColorBar::ColorSelector::RGB_WHEEL),
          false);
  syncFromColorBar();
}

ColorPickerBar::~ColorPickerBar()
{
  UIContext* ctx = UIContext::instance();
  if (ctx)
    ctx->remove_observer(this);
}

void ColorPickerBar::setType(Type type, bool updateColorBar)
{
  m_type = type;

  m_updatingType = true;
  m_typeCombo.setSelectedItemIndex(static_cast<int>(type));
  m_updatingType = false;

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
  else if (type == Type::RGBWheel || type == Type::RYBWheel || type == Type::NormalMapWheel) {
    if (!m_wheel) {
      m_wheel = new ColorWheel;
      m_wheel->setExpansive(true);
      m_wheel->ColorChange.connect(&ColorPickerBar::onPickColor, this);
      m_selectorPlaceholder.addChild(m_wheel);
    }

    if (type == Type::RGBWheel)
      m_wheel->setColorModel(ColorWheel::ColorModel::RGB);
    else if (type == Type::RYBWheel)
      m_wheel->setColorModel(ColorWheel::ColorModel::RYB);
    else
      m_wheel->setColorModel(ColorWheel::ColorModel::NORMAL_MAP);
  }

  if (m_tintShadeTone)
    m_tintShadeTone->setVisible(type == Type::TintShadeTone);
  if (m_spectrum)
    m_spectrum->setVisible(type == Type::Spectrum);
  if (m_wheel) {
    m_wheel->setVisible(type == Type::RGBWheel ||
                        type == Type::RYBWheel ||
                        type == Type::NormalMapWheel);
  }

  switch (type) {
    case Type::TintShadeTone:  m_selector = m_tintShadeTone; break;
    case Type::Spectrum:       m_selector = m_spectrum; break;
    case Type::RGBWheel:       m_selector = m_wheel; break;
    case Type::RYBWheel:       m_selector = m_wheel; break;
    case Type::NormalMapWheel: m_selector = m_wheel; break;
  }

  if (m_selector && ColorBar::instance())
    m_selector->selectColor(ColorBar::instance()->getFgColor());

  m_selectorPlaceholder.layout();

  if (updateColorBar) {
    if (ColorBar* colorBar = ColorBar::instance())
      colorBar->setColorSelector(toColorBarSelector(type));
  }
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
