/**
 * @file GridRenderer.h
 * @brief Renders 3D grid and axes
 */

#pragma once

#include <ofColor.h>

namespace render {

/**
 * @brief Renders 3D grid and coordinate axes
 * @details Extracted from Renderer to follow Single Responsibility Principle
 */
class GridRenderer {
public:
    GridRenderer();
    
    /**
     * @brief Draw the 3D grid and axes
     */
    void draw();
    
    // Configuration
    void setGridSize(float size) { gridSize_ = size; }
    float getGridSize() const { return gridSize_; }
    
    void setDivisions(int divisions) { divisions_ = divisions; }
    int getDivisions() const { return divisions_; }
    
    void setColor(const ofColor& color) { color_ = color; }
    ofColor getColor() const { return color_; }
    
    void setVisible(bool visible) { visible_ = visible; }
    bool isVisible() const { return visible_; }
    
private:
    float gridSize_ = 2000.0f;
    int divisions_ = 40;
    ofColor color_;
    bool visible_ = true;
    
    void drawGrid();
    void drawAxes();
};

} // namespace render
