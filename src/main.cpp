#include "Application.h"
#include "ofMain.h"

int main() {
  ofGLFWWindowSettings settings;
  settings.setSize(1024, 768);
  settings.setGLVersion(3, 3);
  settings.windowMode = OF_WINDOW; // can also be OF_FULLSCREEN
  settings.decorated = true;

  auto window = ofCreateWindow(settings);

  ofSetVerticalSync(true);
  ofRunApp(window, std::make_shared<Application>());
  ofRunMainLoop();
}
