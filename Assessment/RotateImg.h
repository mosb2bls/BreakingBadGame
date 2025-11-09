#pragma once

#include "GamesEngineeringBase.h"
#include <cmath>

inline void drawImageRotated(
    GamesEngineeringBase::Window& canvas,
    const GamesEngineeringBase::Image& img,
    float centerX,          // screen-space center x
    float centerY,          // screen-space center y
    float angleRad          // rotation in radians, counter-clockwise
)
{
    const int imgW = (int)img.width;
    const int imgH = (int)img.height;

    const int canvasW = (int)canvas.getWidth();
    const int canvasH = (int)canvas.getHeight();

    // Precompute sin/cos
    const float c = std::cos(angleRad);
    const float s = std::sin(angleRad);

    // Treat (0,0) at the image center
    const float halfW = imgW * 0.5f;
    const float halfH = imgH * 0.5f;

    // For each source pixel, rotate and draw
    for (int sy = 0; sy < imgH; ++sy) {
        for (int sx = 0; sx < imgW; ++sx) {

            // local coords relative to center
            float lx = sx - halfW;
            float ly = sy - halfH;

            // rotate (lx,ly) -> (rx,ry)
            float rx = lx * c - ly * s;
            float ry = lx * s + ly * c;

            // final screen position
            int px = (int)std::round(centerX + rx);
            int py = (int)std::round(centerY + ry);

            // clip to canvas
            if (px < 0 || px >= canvasW || py < 0 || py >= canvasH)
                continue;

            const unsigned char* pix = img.atUnchecked(sx, sy);
            unsigned char a = pix[3];
            if (a == 0) continue; // transparent

            canvas.draw(px, py, img.atUnchecked(sx, sy));
        }
    }
}
#pragma once
