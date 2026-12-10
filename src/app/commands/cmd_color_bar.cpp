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

class ColorBarCommand : public Command {
public:
  ColorBarCommand();

protected:
  bool onEnabled(Context* context) override;
  void onLoadParams(const Params& params) override;
  void onExecute(Context* context) override;
  bool onChecked(Context* context) override;

  bool m_open;
  bool m_close;
  bool m_switch;
};

ColorBarCommand::ColorBarCommand() : Command(CommandId::ColorBar())
  , m_open(false)
  , m_close(false)
  , m_switch(true)
{
}

bool ColorBarCommand::onEnabled(Context* context)
{
  return context->isUIAvailable();
}

void ColorBarCommand::onLoadParams(const Params& params)
{
  if (params.empty())
    return;

  m_open = params.get_as<bool>("open");
  m_close = params.get_as<bool>("close");
  m_switch = params.get_as<bool>("switch");
}

void ColorBarCommand::onExecute(Context* context)
{
  MainWindow* mainWin = App::instance()->mainWindow();
  if (!mainWin)
    return;

  const bool visible = mainWin->getColorBarVisibility();
  bool newVisible = visible;

  if (m_switch)
    newVisible = !visible;
  else if (m_close)
    newVisible = false;
  else if (m_open)
    newVisible = true;

  if (visible != newVisible)
    mainWin->setColorBarVisibility(newVisible);
}

bool ColorBarCommand::onChecked(Context* context)
{
  MainWindow* mainWin = App::instance()->mainWindow();
  return mainWin && mainWin->getColorBarVisibility();
}

Command* CommandFactory::createColorBarCommand()
{
  return new ColorBarCommand;
}

} // namespace app
