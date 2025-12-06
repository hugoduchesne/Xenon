/**
 * @file GridRenderer.cpp
 * @brief Implementation of grid and axes rendering
 */

#include "GridRenderer.h"

#include <ofGraphics.h>

namespace render {

GridRenderer::GridRenderer() : color_(80, 80, 80) {}

void GridRenderer::draw() {
    if (!visible_) {
        return;
    }
    
    ofPushStyle();
    
    drawGrid();
    drawAxes();
    
    ofPopStyle();
}

void GridRenderer::drawGrid() {
    ofSetColor(color_);
    ofSetLineWidth(1);
    
    float step = gridSize_ / divisions_;
    
    // Draw ground grid (XZ plane, Y=0) - Y-up coordinate system
    for (int i = 0; i <= divisions_; i++) {
        float pos = -gridSize_ / 2 + i * step;
        
        // Lines parallel to X (left-right)
        ofDrawLine(pos, 0, -gridSize_ / 2, pos, 0, gridSize_ / 2);
        
        // Lines parallel to Z (front-back)
        ofDrawLine(-gridSize_ / 2, 0, pos, gridSize_ / 2, 0, pos);
    }
}

void GridRenderer::drawAxes() {
    ofSetLineWidth(2);
    
    // X axis (red) - Left/Right
    ofSetColor(255, 0, 0);
    ofDrawLine(-gridSize_ / 2, 0, 0, gridSize_ / 2, 0, 0);
    
    // Y axis (green) - Up/Down (vertical)
    ofSetColor(0, 255, 0);
    ofDrawLine(0, 0, 0, 0, 400, 0);
    
    // Z axis (blue) - Front/Back
    ofSetColor(0, 100, 255);
    ofDrawLine(0, 0, -gridSize_ / 2, 0, 0, gridSize_ / 2);
}

} // namespace render
