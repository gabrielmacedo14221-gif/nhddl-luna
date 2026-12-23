#ifndef LUNA_UI_ASPECT_DRAW_H
#define LUNA_UI_ASPECT_DRAW_H

/* Match OPL's pixel-aspect correction for textured artwork. Positions stay
 * in the existing 640x480 layout; only horizontal artwork dimensions shrink
 * by 3/4 in 720p so square art remains square on a 16:9 output. */

static inline void lunaAspectSpriteTexture(GSGLOBAL *g, GSTEXTURE *t,
    float x1, float y1, float u1, float v1, float x2, float y2,
    float u2, float v2, int z, uint64_t color) {
  if (lunaDisplayAspectScale() != 1.0f &&
      !(x1 <= 0 && x2 >= g->Width && y1 <= 0 && y2 >= g->Height))
    x2 = x1 + (x2 - x1) * lunaDisplayAspectScale();
  gsKit_prim_sprite_texture(g,t,x1,y1,u1,v1,x2,y2,u2,v2,z,color);
}

static inline void lunaAspectQuadTexture(GSGLOBAL *g, GSTEXTURE *t,
    float x1,float y1,float u1,float v1,float x2,float y2,float u2,float v2,
    float x3,float y3,float u3,float v3,float x4,float y4,float u4,float v4,
    int z,uint64_t color) {
  float s=lunaDisplayAspectScale();
  if(s!=1.0f) {
    float center=(x1+x2+x3+x4)*0.25f;
    x1=center+(x1-center)*s; x2=center+(x2-center)*s;
    x3=center+(x3-center)*s; x4=center+(x4-center)*s;
  }
  gsKit_prim_quad_texture(g,t,x1,y1,u1,v1,x2,y2,u2,v2,
      x3,y3,u3,v3,x4,y4,u4,v4,z,color);
}

static inline void lunaAspectQuadGouraudTexture(GSGLOBAL *g, GSTEXTURE *t,
    float x1,float y1,float u1,float v1,float x2,float y2,float u2,float v2,
    float x3,float y3,float u3,float v3,float x4,float y4,float u4,float v4,
    int z,uint64_t c1,uint64_t c2,uint64_t c3,uint64_t c4) {
  float s=lunaDisplayAspectScale();
  if(s!=1.0f) {
    float center=(x1+x2+x3+x4)*0.25f;
    x1=center+(x1-center)*s; x2=center+(x2-center)*s;
    x3=center+(x3-center)*s; x4=center+(x4-center)*s;
  }
  gsKit_prim_quad_goraud_texture(g,t,x1,y1,u1,v1,x2,y2,u2,v2,
      x3,y3,u3,v3,x4,y4,u4,v4,z,c1,c2,c3,c4);
}

#undef gsKit_prim_sprite_texture
#undef gsKit_prim_quad_texture
#undef gsKit_prim_quad_goraud_texture
#define gsKit_prim_sprite_texture lunaAspectSpriteTexture
#define gsKit_prim_quad_texture lunaAspectQuadTexture
#define gsKit_prim_quad_goraud_texture lunaAspectQuadGouraudTexture

#endif
