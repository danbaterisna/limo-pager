#include <fstream>
#include <iostream>

#include <ftxui/component/component.hpp>
#include <ftxui/component/screen_interactive.hpp>
#include <ftxui/dom/elements.hpp>
#include <ftxui/screen/terminal.hpp>

import ui;
import text_viewer;
import file;

std::string read_file(std::string filename) {
  std::ifstream file{filename};
  std::string contents, line;
  while (std::getline(file, line)) {
    contents += line + "\n";
  }
  return contents;
}

int main(int argc, char** argv) {
  using namespace ftxui;

  if (argc < 2) {
    std::cerr << "usage: " << argv[0] << " [filename]" << std::endl;
    return 1;
  }

  auto filename = std::string(argv[1]);
  auto text_to_display = read_file(std::string(argv[1]));
  auto input = input_file::input_file(filename, text_to_display);

  auto screen = ScreenInteractive::Fullscreen();
  auto screen_dims = Terminal::Size();
  auto viewer = text_viewer(screen_dims.dimy - 2, screen_dims.dimx, input);

  auto component = main_ui(viewer, &screen);

  auto wrapped = CatchEvent(component, [&](Event event) {
    if (event == Event::Character('q')) {
      screen.ExitLoopClosure()();
      return true;
    }
    return false;
  });

  screen.Loop(wrapped);
}
