#include "Application.h"
#include "ofMain.h"

int main() {
  ofGLFWWindowSettings settings;
  settings.setSize(1600, 900);
  settings.setGLVersion(3, 3);
  settings.windowMode = OF_WINDOW; // can also be OF_FULLSCREEN
  settings.decorated = true;

  auto window = ofCreateWindow(settings);

  // ✅ Réactiver VSync maintenant que les performances sont optimisées
  ofSetVerticalSync(true);
  
  ofRunApp(window, std::make_shared<Application>());
  ofRunMainLoop();
}
