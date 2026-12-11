// Aseprite
// Copyright (C) 2026  Igara Studio S.A.
//
// This program is distributed under the terms of
// the End-User License Agreement for Aseprite.

#ifdef HAVE_CONFIG_H
  #include "config.h"
#endif

#include "app/app.h"
#include "app/commands/command.h"
#include "app/commands/params.h"
#include "app/context.h"
#include "app/ui/main_window.h"

namespace app {

class ColorPickerCommand : public Command {
public:
  ColorPickerCommand();

protected:
  bool onEnabled(Context* context) override;
  void onLoadParams(const Params& params) override;
  void onExecute(Context* context) override;
  bool onChecked(Context* context) override;

  bool m_open;
  bool m_close;
  bool m_switch;
};

ColorPickerCommand::ColorPickerCommand() : Command(CommandId::ColorPicker())
  , m_open(false)
  , m_close(false)
  , m_switch(true)
{
}

bool ColorPickerCommand::onEnabled(Context* context)
{
  return context->isUIAvailable();
}

void ColorPickerCommand::onLoadParams(const Params& params)
{
  if (params.empty())
    return;

  m_open = params.get_as<bool>("open");
  m_close = params.get_as<bool>("close");
  m_switch = params.get_as<bool>("switch");
}

void ColorPickerCommand::onExecute(Context* context)
{
  MainWindow* mainWin = App::instance()->mainWindow();
  if (!mainWin)
    return;

  const bool visible = mainWin->getColorPickerVisibility();
  bool newVisible = visible;

  if (m_switch)
    newVisible = !visible;
  else if (m_close)
    newVisible = false;
  else if (m_open)
    newVisible = true;

  if (visible != newVisible)
    mainWin->setColorPickerVisibility(newVisible);
}

bool ColorPickerCommand::onChecked(Context* context)
{
  MainWindow* mainWin = App::instance()->mainWindow();
  return (mainWin && mainWin->getColorPickerVisibility());
}

Command* CommandFactory::createColorPickerCommand()
{
  return new ColorPickerCommand;
}

} // namespace app
