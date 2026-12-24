#ifndef LUNA_UI_ASPECT_DRAW_H
#define LUNA_UI_ASPECT_DRAW_H

#include <math.h>

/*
 * The 720p framebuffer is 640x360, while most LUNA layouts are authored in
 * 640x480 coordinates. Map the complete 2D scene into a centered 4:3 safe
 * region instead of resizing each primitive around its own midpoint.
 *
 * Applying the same affine transform to every vertex keeps rectangles,
 * borders, text, icons and textured artwork attached to one another. Objects
 * that span the complete screen width (backgrounds and full-width rules) stay
 * edge-to-edge. The video signal itself remains 1280x720 / 16:9.
 */

static inline float lunaAspectMapX(const GSGLOBAL *g, float x) {
  const float scale = lunaDisplayAspectScale();
  if (scale == 1.0f) return x;
  const float center = g->Width * 0.5f;
  return center + (x - center) * scale;
}

static inline int lunaAspectFullWidth(const GSGLOBAL *g,
                                      float minX, float maxX) {
  return minX <= 0.0f && maxX >= (float)g->Width;
}

static inline void lunaAspectSprite(GSGLOBAL *g, float x1, float y1,
                                    float x2, float y2, int z, uint64_t color) {
  if (!lunaAspectFullWidth(g, fminf(x1, x2), fmaxf(x1, x2))) {
    x1 = lunaAspectMapX(g, x1);
    x2 = lunaAspectMapX(g, x2);
  }
  gsKit_prim_sprite(g, x1, y1, x2, y2, z, color);
}

static inline void lunaAspectLine(GSGLOBAL *g, float x1, float y1,
                                  float x2, float y2, int z, uint64_t color) {
  if (!lunaAspectFullWidth(g, fminf(x1, x2), fmaxf(x1, x2))) {
    x1 = lunaAspectMapX(g, x1);
    x2 = lunaAspectMapX(g, x2);
  }
  gsKit_prim_line(g, x1, y1, x2, y2, z, color);
}

static inline void lunaAspectTriangle(GSGLOBAL *g, float x1, float y1,
    float x2, float y2, float x3, float y3, int z, uint64_t color) {
  const float minX = fminf(x1, fminf(x2, x3));
  const float maxX = fmaxf(x1, fmaxf(x2, x3));
  if (!lunaAspectFullWidth(g, minX, maxX)) {
    x1 = lunaAspectMapX(g, x1);
    x2 = lunaAspectMapX(g, x2);
    x3 = lunaAspectMapX(g, x3);
  }
  gsKit_prim_triangle(g, x1, y1, x2, y2, x3, y3, z, color);
}

static inline void lunaAspectTriangleGouraud(GSGLOBAL *g, float x1, float y1,
    float x2, float y2, float x3, float y3, int z,
    uint64_t c1, uint64_t c2, uint64_t c3) {
  const float minX = fminf(x1, fminf(x2, x3));
  const float maxX = fmaxf(x1, fmaxf(x2, x3));
  if (!lunaAspectFullWidth(g, minX, maxX)) {
    x1 = lunaAspectMapX(g, x1);
    x2 = lunaAspectMapX(g, x2);
    x3 = lunaAspectMapX(g, x3);
  }
  gsKit_prim_triangle_gouraud(g, x1, y1, x2, y2, x3, y3, z, c1, c2, c3);
}

static inline void lunaAspectQuadGouraud(GSGLOBAL *g,
    float x1, float y1, float x2, float y2, float x3, float y3,
    float x4, float y4, int z,
    uint64_t c1, uint64_t c2, uint64_t c3, uint64_t c4) {
  const float minX = fminf(fminf(x1, x2), fminf(x3, x4));
  const float maxX = fmaxf(fmaxf(x1, x2), fmaxf(x3, x4));
  if (!lunaAspectFullWidth(g, minX, maxX)) {
    x1 = lunaAspectMapX(g, x1);
    x2 = lunaAspectMapX(g, x2);
    x3 = lunaAspectMapX(g, x3);
    x4 = lunaAspectMapX(g, x4);
  }
  gsKit_prim_quad_gouraud(g, x1, y1, x2, y2, x3, y3, x4, y4,
                          z, c1, c2, c3, c4);
}

static inline void lunaAspectSpriteTexture(GSGLOBAL *g, GSTEXTURE *t,
    float x1, float y1, float u1, float v1, float x2, float y2,
    float u2, float v2, int z, uint64_t color) {
  if (!lunaAspectFullWidth(g, fminf(x1, x2), fmaxf(x1, x2))) {
    x1 = lunaAspectMapX(g, x1);
    x2 = lunaAspectMapX(g, x2);
  }
  gsKit_prim_sprite_texture(g, t, x1, y1, u1, v1, x2, y2, u2, v2, z, color);
}

static inline void lunaAspectQuadTexture(GSGLOBAL *g, GSTEXTURE *t,
    float x1, float y1, float u1, float v1,
    float x2, float y2, float u2, float v2,
    float x3, float y3, float u3, float v3,
    float x4, float y4, float u4, float v4, int z, uint64_t color) {
  const float minX = fminf(fminf(x1, x2), fminf(x3, x4));
  const float maxX = fmaxf(fmaxf(x1, x2), fmaxf(x3, x4));
  if (!lunaAspectFullWidth(g, minX, maxX)) {
    x1 = lunaAspectMapX(g, x1);
    x2 = lunaAspectMapX(g, x2);
    x3 = lunaAspectMapX(g, x3);
    x4 = lunaAspectMapX(g, x4);
  }
  gsKit_prim_quad_texture(g, t,
      x1, y1, u1, v1, x2, y2, u2, v2,
      x3, y3, u3, v3, x4, y4, u4, v4, z, color);
}

static inline void lunaAspectQuadGouraudTexture(GSGLOBAL *g, GSTEXTURE *t,
    float x1, float y1, float u1, float v1,
    float x2, float y2, float u2, float v2,
    float x3, float y3, float u3, float v3,
    float x4, float y4, float u4, float v4, int z,
    uint64_t c1, uint64_t c2, uint64_t c3, uint64_t c4) {
  const float minX = fminf(fminf(x1, x2), fminf(x3, x4));
  const float maxX = fmaxf(fmaxf(x1, x2), fmaxf(x3, x4));
  if (!lunaAspectFullWidth(g, minX, maxX)) {
    x1 = lunaAspectMapX(g, x1);
    x2 = lunaAspectMapX(g, x2);
    x3 = lunaAspectMapX(g, x3);
    x4 = lunaAspectMapX(g, x4);
  }
  gsKit_prim_quad_goraud_texture(g, t,
      x1, y1, u1, v1, x2, y2, u2, v2,
      x3, y3, u3, v3, x4, y4, u4, v4,
      z, c1, c2, c3, c4);
}

/*
 * camera_draw.h is included immediately before this file. When camera
 * animations are enabled, the calls above therefore pass through its scene
 * wrappers after the widescreen mapping, preserving camera zoom/fade behavior.
 */
#undef gsKit_prim_sprite
#undef gsKit_prim_line
#undef gsKit_prim_triangle
#undef gsKit_prim_triangle_gouraud
#undef gsKit_prim_quad_gouraud
#undef gsKit_prim_sprite_texture
#undef gsKit_prim_quad_texture
#undef gsKit_prim_quad_goraud_texture
#define gsKit_prim_sprite lunaAspectSprite
#define gsKit_prim_line lunaAspectLine
#define gsKit_prim_triangle lunaAspectTriangle
#define gsKit_prim_triangle_gouraud lunaAspectTriangleGouraud
#define gsKit_prim_quad_gouraud lunaAspectQuadGouraud
#define gsKit_prim_sprite_texture lunaAspectSpriteTexture
#define gsKit_prim_quad_texture lunaAspectQuadTexture
#define gsKit_prim_quad_goraud_texture lunaAspectQuadGouraudTexture

#endif
