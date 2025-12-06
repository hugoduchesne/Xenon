/**
 * @file LightingSystem.cpp
 * @brief Implementation of 3-point lighting
 */

#include "LightingSystem.h"

#include <ofLog.h>

namespace render {

LightingSystem::LightingSystem() {
    setup();
}

void LightingSystem::setup() {
    setupKeyLight();
    setupFillLight();
    setupRimLight();
    
    // Disable all lights at startup
    disableLights();
    
    ofLogNotice("LightingSystem") << "Configured 3-point lighting (key + fill + rim)";
}

void LightingSystem::setupKeyLight() {
    // Key light (main light) - Top-right-front
    keyLight_.setDirectional();
    keyLight_.setPosition(500, 800, 500);
    keyLight_.lookAt(glm::vec3(0, 0, 0));
    keyLight_.setDiffuseColor(ofColor(255, 255, 255));
    keyLight_.setSpecularColor(ofColor(255, 255, 255));
    keyLight_.setAmbientColor(ofColor(50, 50, 50));
}

void LightingSystem::setupFillLight() {
    // Fill light - Left-front, softer
    fillLight_.setDirectional();
    fillLight_.setPosition(-400, 300, 300);
    fillLight_.lookAt(glm::vec3(0, 0, 0));
    fillLight_.setDiffuseColor(ofColor(150, 150, 180));
    fillLight_.setSpecularColor(ofColor(100, 100, 100));
}

void LightingSystem::setupRimLight() {
    // Rim light - Behind-top, creates outline
    rimLight_.setDirectional();
    rimLight_.setPosition(0, 400, -600);
    rimLight_.lookAt(glm::vec3(0, 0, 0));
    rimLight_.setDiffuseColor(ofColor(200, 200, 220));
    rimLight_.setSpecularColor(ofColor(150, 150, 150));
}

void LightingSystem::enableLights() {
    if (!lightingActive_) {
        return;
    }
    
    ofEnableLighting();
    keyLight_.enable();
    fillLight_.enable();
    rimLight_.enable();
}

void LightingSystem::disableLights() {
    keyLight_.disable();
    fillLight_.disable();
    rimLight_.disable();
    ofDisableLighting();
}

} // namespace render
