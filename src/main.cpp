#include <ftxui/component/component.hpp>
#include <ftxui/component/screen_interactive.hpp>
#include <ftxui/dom/elements.hpp>
#include <ftxui/screen/terminal.hpp>

import ui;
import text_viewer;

int main() {
  using namespace ftxui;

  auto screen = ScreenInteractive::Fullscreen();
  auto screen_dims = Terminal::Size();
  auto viewer = text_viewer(screen_dims.dimx, screen_dims.dimy, "big\nbig\nchungus\nisdjfiosajofjaiodjfoiajidojaof\nand the boys and girls see me\n");
  auto component = main_ui(viewer);

  auto wrapped = CatchEvent(component, [&](Event event) {
    if (event == Event::Character('q')) {
      screen.ExitLoopClosure()();
      return true;
    }
    return false;
  });

  screen.Loop(wrapped);
}
