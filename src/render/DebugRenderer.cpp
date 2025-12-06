/**
 * @file DebugRenderer.cpp
 * @brief Implementation of debug info rendering
 */

#include "DebugRenderer.h"

#include <ofGraphics.h>
#include <ofUtils.h>
#include <ofAppRunner.h>

namespace render {

void DebugRenderer::drawInfo(
    const std::string& toolName,
    int selectionCount,
    int objectCount,
    const glm::vec3& cameraPos
) {
    if (!visible_) {
        return;
    }
    
    ofPushStyle();
    ofSetColor(255);
    
    // Line 1: System info
    std::string info = "Tool: " + toolName;
    info += " | Selection: " + std::to_string(selectionCount);
    info += " | Objects: " + std::to_string(objectCount);
    info += " | Camera: (" + ofToString(cameraPos.x, 0) + ", " 
                           + ofToString(cameraPos.y, 0) + ", "
                           + ofToString(cameraPos.z, 0) + ")";
    ofDrawBitmapString(info, 10, ofGetHeight() - 40);
    
    // Line 2: Shortcut help
    ofDrawBitmapString(
        "[S] Select | [W] Move | [E] Rotate | [R] Scale | [Delete] Delete | [Right-Click] Camera",
        10,
        ofGetHeight() - 20
    );
    
    ofPopStyle();
}

} // namespace render
