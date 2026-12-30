/*
 * PSBBN original space background — native LUNA renderer.
 *
 * Reconstructed from the matching source in ReNavi/Open-BN:
 *   src/bnx/common/bg.sma
 * and verified against the user's uploaded bg.xml/bg.amx/TIM2 assets.
 *
 * Reconstructed against the ReNavi 1.2.0 bg.amx bytecode and bg.xml.
 * The renderer preserves the script-driven space planes, Rich/Poor layouts,
 * additive blending, alpha transitions, black startup cover and Cloud shell.
 * Camera-follow messages (AJST/CRCT/LINK/RELS) still need a camera-pose bridge.
 */
#include "ui/psbbn_background.h"
#include "ui/graphics.h"

#include <dmaKit.h>
#include <malloc.h>
#include <math.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <zlib.h>

extern const unsigned char psbbnSpace0Data[];
extern const unsigned char psbbnSpace1Data[];
extern const unsigned char psbbnSpace2Data[];
extern const unsigned char psbbnCloud0000Data[];
extern const unsigned int psbbnSpace0DataSize;
extern const unsigned int psbbnSpace1DataSize;
extern const unsigned int psbbnSpace2DataSize;
extern const unsigned int psbbnCloud0000DataSize;
extern const unsigned char psbbnClassicLayer1[];
extern const unsigned int psbbnClassicLayer1Size;
extern const unsigned char psbbnNexusNebula0[];
extern const unsigned int psbbnNexusNebula0Size;
extern const unsigned char psbbnNexusNebula1[];
extern const unsigned int psbbnNexusNebula1Size;
extern const unsigned char psbbnNexusEclipse0[];
extern const unsigned int psbbnNexusEclipse0Size;
extern const unsigned char psbbnNexusEclipse1[];
extern const unsigned int psbbnNexusEclipse1Size;

enum {
  PSBBN_TEX_RENAVI_LAYER0=0, PSBBN_TEX_RENAVI_LAYER1=1,
  PSBBN_TEX_RENAVI_FAR=2, PSBBN_TEX_CLASSIC_LAYER1=3,
  PSBBN_TEX_NEBULA_LAYER0=4, PSBBN_TEX_NEBULA_LAYER1=5,
  PSBBN_TEX_ECLIPSE_LAYER0=6, PSBBN_TEX_ECLIPSE_LAYER1=7,
  PSBBN_TEX_COUNT=8
};

enum {
  PSBBN_LAYOUT_RICH1 = 1,
  PSBBN_LAYOUT_RICH2 = 2,
  PSBBN_LAYOUT_POOR1 = 3,
  PSBBN_LAYOUT_POOR2 = 4
};

enum {
  PSBBN_PARTICLE_COUNT = 50,
  PSBBN_DPARTICLE_COUNT = 25
};

typedef struct {
  GSTEXTURE gs;
  GSGLOBAL *boundContext;
  int ready;
  int failed;
  int bound;
  int loadError;
} PsbbnTexture;

typedef struct {
  GSTEST test;
  uint64_t blend;
  int alphaEnable;
  int pabe;
} PsbbnDrawState;

typedef struct {
  float x, y, z;
  float vx, vy, vz;
  uint8_t r, g, b;
} PsbbnParticle;

typedef struct {
  float from, to, value;
  uint32_t started, duration;
  int active;
} PsbbnAlpha;

static PsbbnTexture textures[PSBBN_TEX_COUNT];
static PsbbnTexture cloudTexture;
static int activeLook=PSBBN_LOOK_RENAVI;
static int lastPrepareError;
static PsbbnParticle particles[PSBBN_PARTICLE_COUNT];
static PsbbnParticle dparticles[PSBBN_DPARTICLE_COUNT];
static PsbbnAlpha layerAlpha[3];
static uint32_t clockPrevious;
static uint32_t clockElapsed;
static uint32_t coverStarted;
static uint32_t coverDuration = 2000U;
static int clockInitialized;
static int coverActive;
static int particlesInitialized;
static int currentLayout = PSBBN_LAYOUT_RICH1;
static int transitionLayout;
static int transitionState; /* 0 idle, 1 fading old layout out */
static uint32_t transitionFadeIn;
static uint32_t randomState = 0x4253424eU;

/* Avoid unaligned reads from the packed TIM2 data. */
static uint16_t readLE16(const unsigned char *p) {
  return (uint16_t)((uint16_t)p[0] | ((uint16_t)p[1] << 8));
}
static uint32_t readLE32(const unsigned char *p) {
  return (uint32_t)p[0] | ((uint32_t)p[1] << 8) |
         ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}
static uint64_t readLE64(const unsigned char *p) {
  return (uint64_t)readLE32(p) | ((uint64_t)readLE32(p + 4) << 32);
}
static uint32_t align128(uint32_t value) {
  return (value + 127U) & ~127U;
}
static float clamp01(float value) {
  if (value < 0.0f) return 0.0f;
  if (value > 1.0f) return 1.0f;
  return value;
}
static uint32_t psbbnRandom(void) {
  randomState = randomState * 1664525U + 1013904223U;
  return randomState;
}
static float psbbnRandomUnit(void) {
  return (float)(psbbnRandom() >> 16) / 65536.0f;
}

static void psbbnFinishQueuedDraws(void) {
  if (!gsGlobal) return;
  gsKit_queue_exec(gsGlobal);
  gsKit_finish();
  dmaKit_wait_fast();
}

static void psbbnReleaseTexture(PsbbnTexture *entry) {
  if (!entry) return;
  if (entry->gs.Mem) {
    if (gsGlobal) gsKit_TexManager_free(gsGlobal, &entry->gs);
    free(entry->gs.Mem); /* image and CLUT share one aligned allocation */
  }
  memset(entry, 0, sizeof(*entry));
}

/*
 * Decode the exact TIM2 v4 formats used by bg.xml:
 * 1024x512 PSMT4/16 CLUT and 512x256 PSMT8/256 CLUT.
 * No conversion to CT32 is performed; palette alpha and indexed texels stay
 * in the original GS representation.
 */
static int psbbnLoadTim2(PsbbnTexture *entry,
                         const unsigned char *source,
                         unsigned int sourceSize,
                         unsigned int expandedSize) {
  const unsigned char *file = source;
  unsigned char *expanded = NULL;
  unsigned char *pixels = NULL;
  uLongf fileSize = (uLongf)expandedSize;
  uint32_t total, clutSize, imageSize, pixelBytes, paletteBytes;
  uint32_t width, height, psm, cpsm, csm, expectedColors, allocation;
  uint32_t dataSize;
  uint16_t pictureHeaderSize, colors;
  int imageType, clutType;

  if (!entry || !source || !sourceSize)
    return 1;

  /*
   * Raw TIM2 must be detected by its magic, not by comparing its byte count
   * with a separately hard-coded expanded size. A valid raw TIM2 can have a
   * different length (e.g. another palette/mipmap layout); treating it as
   * zlib data makes uncompress() fail with Z_DATA_ERROR.
   */
  if (sourceSize >= 4U && memcmp(source, "TIM2", 4) == 0) {
    file = source;
    dataSize = sourceSize;
  } else {
    if (expandedSize < 64U)
      return 2;
    expanded = (unsigned char *)memalign(128, expandedSize);
    if (!expanded)
      return 8;
    if (uncompress(expanded, &fileSize, source, sourceSize) != Z_OK ||
        fileSize != expandedSize) {
      free(expanded);
      return 2;
    }
    file = expanded;
    dataSize = expandedSize;
  }

  if (dataSize < 64U || memcmp(file, "TIM2", 4) != 0 || file[4] != 4 ||
      readLE16(file + 6) != 1) {
    free(expanded);
    return 3;
  }

  total = readLE32(file + 16);
  clutSize = readLE32(file + 20);
  imageSize = readLE32(file + 24);
  pictureHeaderSize = readLE16(file + 28);
  colors = readLE16(file + 30);
  clutType = file[34];
  imageType = file[35];
  width = readLE16(file + 36);
  height = readLE16(file + 38);

  if (pictureHeaderSize != 48 || total < pictureHeaderSize ||
      total > dataSize - 16U ||
      imageSize > total - pictureHeaderSize ||
      clutSize > total - pictureHeaderSize - imageSize ||
      !width || !height || width > 1024U || height > 1024U) {
    free(expanded);
    return 4;
  }

  const uint64_t tex0 = readLE64(file + 40);
  psm = (uint32_t)((tex0 >> 20) & 63U);
  cpsm = (uint32_t)((tex0 >> 51) & 15U);
  csm = (uint32_t)((tex0 >> 55) & 1U);

  if (psm == GS_PSM_T4 && imageType == 4 && colors == 16U) {
    pixelBytes = (width * height + 1U) / 2U;
    expectedColors = 16U;
  } else if (psm == GS_PSM_T8 && imageType == 5 && colors == 256U) {
    pixelBytes = width * height;
    expectedColors = 256U;
  } else {
    free(expanded);
    return 5;
  }

    /* TIM2 ClutType contains flags in bits 6-7; only its low six bits
     identify the palette colour encoding. Bit 7 is a valid CLUT order flag
     and must not make a valid RGBA32 palette fail validation. */
if (cpsm != GS_PSM_CT32 || csm != 0 ||
      (clutType & 0x3FU) != 3U || imageSize < pixelBytes) {
    free(expanded);
    return 6;
  }

  paletteBytes = expectedColors * 4U;
  if (clutSize < paletteBytes) {
    free(expanded);
    return 7;
  }

  allocation = align128(pixelBytes + paletteBytes);
  pixels = (unsigned char *)memalign(128, allocation);
  if (!pixels) {
    free(expanded);
    return 8;
  }
  memset(pixels, 0, allocation);
  memcpy(pixels, file + 16U + pictureHeaderSize, pixelBytes);
  memcpy(pixels + pixelBytes,
         file + 16U + pictureHeaderSize + imageSize, paletteBytes);

  memset(&entry->gs, 0, sizeof(entry->gs));
  entry->gs.Width = width;
  entry->gs.Height = height;
  entry->gs.PSM = (u8)psm;
  entry->gs.ClutPSM = GS_PSM_CT32;
  entry->gs.TBW = (u8)((width + 63U) >> 6);
  entry->gs.Mem = (u32 *)pixels;
  entry->gs.Clut = (u32 *)(pixels + pixelBytes);
  entry->gs.Filter = GS_FILTER_LINEAR;
  entry->gs.ClutStorageMode = GS_CLUT_STORAGE_CSM1;
  entry->gs.Delayed = GS_SETTING_ON;
  entry->ready = 1;

  free(expanded);
  return 0;
}
/* The original cloud pattern is one 256x256 CT32 texture (RGBA bytes). */
static int psbbnLoadCloudPattern(void) {
  unsigned char *pixels;
  uLongf size = 256U * 256U * 4U;
  if (cloudTexture.ready) return 0;
  if (cloudTexture.failed) return -1;

  pixels = (unsigned char *)memalign(128, (uint32_t)size);
  if (!pixels) return -1;
  if (psbbnCloud0000DataSize == (uint32_t)size) {
    /* The ReNavi archive stores this cloud texture as original RGBA bytes. */
    memcpy(pixels, psbbnCloud0000Data, (size_t)size);
  } else if (uncompress(pixels, &size, psbbnCloud0000Data,
                        psbbnCloud0000DataSize) != Z_OK ||
             size != 256U * 256U * 4U) {
    free(pixels);
    cloudTexture.failed = 1;
    return -1;
  }

  memset(&cloudTexture.gs, 0, sizeof(cloudTexture.gs));
  cloudTexture.gs.Width = 256;
  cloudTexture.gs.Height = 256;
  cloudTexture.gs.PSM = GS_PSM_CT32;
  cloudTexture.gs.TBW = 4;
  cloudTexture.gs.Mem = (u32 *)pixels;
  cloudTexture.gs.Filter = GS_FILTER_LINEAR;
  cloudTexture.gs.Delayed = GS_SETTING_ON;
  cloudTexture.ready = 1;
  return 0;
}

static int psbbnBind(PsbbnTexture *entry) {
  if (!entry || !entry->ready || !entry->gs.Mem || !gsGlobal)
    return 0;
  /*
   * Always visit TexManager_bind(), even when this texture was bound before.
   * The manager updates its usage count on every bind and can reallocate a
   * texture whose VRAM block was reclaimed by another LUNA screen.
   */
  if (entry->boundContext != gsGlobal) {
    entry->gs.Vram = 0;
    entry->gs.VramClut = 0;
    entry->bound = 0;
  }
  if (!bindTextureSafe(gsGlobal, &entry->gs)) {
    /*
     * VRAM pressure may be temporary. Keep the decoded EE copy and retry on
     * the next frame instead of freeing it and permanently disabling the
     * background.
     */
    entry->bound = 0;
    return 0;
  }
  entry->bound = 1;
  entry->boundContext = gsGlobal;
  return 1;
}

static void psbbnSetAlpha(PsbbnAlpha *anim, float target, uint32_t duration) {
  if (!anim) return;
  anim->from = anim->value;
  anim->to = clamp01(target);
  anim->started = clockElapsed;
  anim->duration = duration;
  anim->active = duration != 0U;
  if (!anim->active) anim->value = anim->to;
}

static void psbbnUpdateAlpha(PsbbnAlpha *anim) {
  if (!anim || !anim->active) return;
  const uint32_t elapsed = clockElapsed - anim->started;
  if (elapsed >= anim->duration) {
    anim->value = anim->to;
    anim->active = 0;
    return;
  }
  const float t = (float)elapsed / (float)anim->duration;
  anim->value = anim->from + (anim->to - anim->from) * t;
}

static void psbbnSetLayoutTargets(int layout, uint32_t duration) {
  currentLayout = layout;
  if (layout == PSBBN_LAYOUT_POOR1 || layout == PSBBN_LAYOUT_POOR2) {
    psbbnSetAlpha(&layerAlpha[0], 0.70f, duration);
    psbbnSetAlpha(&layerAlpha[1], 1.00f, duration);
  } else {
    psbbnSetAlpha(&layerAlpha[0], 0.80f, duration);
    psbbnSetAlpha(&layerAlpha[1], 1.00f, duration);
  }
}

static void psbbnInitParticles(void) {
  int i;
  if (particlesInitialized) return;
  randomState = 0x4253424eU;

  for (i = 0; i < PSBBN_PARTICLE_COUNT; i++) {
    PsbbnParticle *p = &particles[i];
    p->x = psbbnRandomUnit() * 3.0f - 1.5f;
    p->y = psbbnRandomUnit() - 0.5f;
    p->z = psbbnRandomUnit() - 0.5f;
    p->vx = psbbnRandomUnit() * 0.0002f - 0.0001f;
    p->vy = psbbnRandomUnit() * 0.0002f - 0.0001f;
    p->vz = 0.0f; /* bg.sma's cloud is a flat, billboarded layer */
    p->r = (uint8_t)(255.0f * clamp01(0.3f + psbbnRandomUnit() * 0.2f - 0.1f));
    p->g = (uint8_t)(255.0f * clamp01(0.5f + psbbnRandomUnit() * 0.2f - 0.1f));
    p->b = 255;
  }

  for (i = 0; i < PSBBN_DPARTICLE_COUNT; i++) {
    PsbbnParticle *p = &dparticles[i];
    p->x = psbbnRandomUnit() * 3.0f - 1.5f;
    p->y = psbbnRandomUnit() - 0.5f;
    p->z = psbbnRandomUnit() - 0.5f;
    p->vx = psbbnRandomUnit() * 0.0002f - 0.0001f;
    p->vy = psbbnRandomUnit() * 0.0002f - 0.0001f;
    p->vz = 0.0f;
    p->r = p->g = p->b = 255;
  }

  particlesInitialized = 1;
}

/* Exact CLOUD_ALPHA_SHELL function from Open-BN's Cloud::CalcAlphaValue. */
static int psbbnCloudShellAlpha(const PsbbnParticle *p) {
  float r2 = p->x * p->x + p->y * p->y;
  float r3 = r2 + p->z * p->z;
  if (r3 > 0.25f) r3 = 0.25f;
  if (r2 > 0.09f) r2 = 0.09f;
  const float outer = 1.0f - r3 * 4.0f;
  float inner = 1.0f - r2 * (100.0f / 9.0f);
  if (inner < 0.0f) inner = 0.0f;
  const float value = (outer - inner) * 510.0f;
  if (value < 0.0f) return 0;
  if (value > 255.0f) return 255;
  return (int)value;
}

static void psbbnUpdateParticle(PsbbnParticle *p, float speed) {
  p->x += p->vx * speed;
  if (p->x < -1.5f) p->x += 3.0f;
  else if (p->x > 1.5f) p->x -= 3.0f;

  p->y += p->vy * speed;
  if (p->y < -0.5f) p->y += 1.0f;
  else if (p->y > 0.5f) p->y -= 1.0f;
}

static PsbbnDrawState psbbnBeginDraw(void) {
  PsbbnDrawState saved = {*gsGlobal->Test, gsGlobal->PrimAlpha,
                          gsGlobal->PrimAlphaEnable, gsGlobal->PABE};
  gsGlobal->PrimAlphaEnable = GS_SETTING_ON;
  /* Match the source script's ALPH=BLEND_ADD planes/cloud pass. */
  gsKit_set_primalpha(gsGlobal, GS_SETREG_ALPHA(0, 2, 0, 1, 0), 0);
  gsGlobal->Test->ATST = 6;
  gsGlobal->Test->AREF = 0;
  gsGlobal->Test->AFAIL = 0;
  gsKit_set_test(gsGlobal, GS_ATEST_ON);
  return saved;
}

static void psbbnEndDraw(PsbbnDrawState saved) {
  gsGlobal->PrimAlphaEnable = saved.alphaEnable;
  gsKit_set_primalpha(gsGlobal, saved.blend, saved.pabe);
  *gsGlobal->Test = saved.test;
  gsKit_set_test(gsGlobal, saved.test.ATE ? GS_ATEST_ON : GS_ATEST_OFF);
}

/*
 * A bg.sma plane is 1024x512 units with its actual position multiplied by
 * scale. On the 640x480 source canvas this makes x/1024 and y/512 the
 * normalized plane offsets. The screen-space renderer applies those
 * normalized offsets without changing 480p's 4:3 mode.
 */
static void psbbnDrawPlane(PsbbnTexture *entry, float alpha,
                           float sourceX, float sourceY, int rotate180) {
  GSTEXTURE *texture;
  const float screenW = (float)gsGlobal->Width;
  const float screenH = (float)gsGlobal->Height;
  float imageW, imageH, left, top;
  float u1 = 0.0f, v1 = 0.0f, u2, v2;
  const int opacity = (int)(128.0f * clamp01(alpha));

  if (!entry || !entry->ready || alpha <= 0.0f ||
      screenW <= 0.0f || screenH <= 0.0f || !psbbnBind(entry))
    return;

  texture = &entry->gs;
  imageH = screenH;
  imageW = ((float)texture->Width / (float)texture->Height) * imageH;

  /*
   * The original planes are 1024x512 and the screen is 640x480. Drawing
   * at the source aspect ratio and letting the GS clip the overscan matches
   * the 3D plane framing more closely than stretching the image to 4:3.
   * On 16:9 output this naturally reveals more of the sides.
   */
  left = (screenW - imageW) * 0.5f +
         sourceX * screenW / 1024.0f;
  top = (screenH - imageH) * 0.5f -
        sourceY * screenH / 512.0f;
  u2 = (float)texture->Width;
  v2 = (float)texture->Height;

  gsKit_set_primalpha(gsGlobal, GS_SETREG_ALPHA(0, 2, 0, 1, 0), 0);
  if (rotate180) {
    gsKit_prim_sprite_texture(gsGlobal, texture,
        left, top, u2, v2,
        left + imageW, top + imageH, u1, v1, 0,
        GS_SETREG_RGBA(128, 128, 128, opacity));
  } else {
    gsKit_prim_sprite_texture(gsGlobal, texture,
        left, top, u1, v1,
        left + imageW, top + imageH, u2, v2, 0,
        GS_SETREG_RGBA(128, 128, 128, opacity));
  }
}

static void psbbnDrawCloudSprite(const PsbbnParticle *p, int alpha,
                                  int secondary) {
  const float screenW = (float)gsGlobal->Width;
  const float screenH = (float)gsGlobal->Height;
  /* Project the original 15,000-unit cloud scale at z=-20,000 through the
     source 1024x512 plane framing. */
  /*
   * The cloud is at z=-20000 with local scale 15000. It shares the
   * scale-40 plane's depth (g_layer_dist is about 500), whose source
   * aspect ratio is 2:1. Use that projected plane width rather than the
   * 4:3/16:9 viewport width so cloud sprites line up with the nebula planes.
   */
  const float planeW = screenH * 2.0f;
  const float x = screenW * 0.5f +
      p->x * (15000.0f / (1024.0f * 40.0f)) * planeW;
  const float y = screenH * 0.5f -
      p->y * (15000.0f / (512.0f * 40.0f)) * screenH;
  const float halfW = (4500.0f / (1024.0f * 40.0f)) * planeW;
  const float halfH = (3750.0f / (512.0f * 40.0f)) * screenH;
  const int finalAlpha = secondary ? (alpha >> 2) : alpha;
  /*
   * ReNavi sets the Cloud object color to (0.3, 0.5, 1.0, 0.7);
   * Cloud::InitColor stores RGB as 0..255 vertex colors. gsKit's GS alpha
   * register uses 0..128, so convert the shell alpha before packing it.
   */
  const int gsAlpha = (int)((float)finalAlpha * 0.7f * (128.0f / 255.0f));
  const uint64_t tint = GS_SETREG_RGBA(
      secondary ? 255 : p->r,
      secondary ? 255 : p->g,
      255,
      gsAlpha);

  gsKit_prim_sprite_texture(gsGlobal, &cloudTexture.gs,
      x - halfW, y - halfH, 0.0f, 0.0f,
      x + halfW, y + halfH, 256.0f, 256.0f, 0, tint);
}

static void psbbnDrawClouds(void) {
  int i;
  if (!cloudTexture.ready || !psbbnBind(&cloudTexture))
    return;

  /* First 50 sprites: source uses additive blending. */
  gsKit_set_primalpha(gsGlobal, GS_SETREG_ALPHA(0, 2, 0, 1, 0), 0);
  for (i = 0; i < PSBBN_PARTICLE_COUNT; i++)
    psbbnDrawCloudSprite(&particles[i], psbbnCloudShellAlpha(&particles[i]), 0);

  /* Second 25 sprites: same pattern, quarter alpha, normal alpha blend. */
  gsKit_set_primalpha(gsGlobal, GS_SETREG_ALPHA(0, 1, 0, 1, 0), 0);
  for (i = 0; i < PSBBN_DPARTICLE_COUNT; i++)
    psbbnDrawCloudSprite(&dparticles[i], psbbnCloudShellAlpha(&dparticles[i]), 1);

  for (i = 0; i < PSBBN_PARTICLE_COUNT; i++)
    psbbnUpdateParticle(&particles[i], 1.0f);
  for (i = 0; i < PSBBN_DPARTICLE_COUNT; i++)
    psbbnUpdateParticle(&dparticles[i], 2.0f);
}

static int psbbnLookLayer0(int look) {
  if (look==PSBBN_LOOK_NEXUS_NEBULA) return PSBBN_TEX_NEBULA_LAYER0;
  if (look==PSBBN_LOOK_NEXUS_ECLIPSE) return PSBBN_TEX_ECLIPSE_LAYER0;
  return PSBBN_TEX_RENAVI_LAYER0;
}
static int psbbnLookLayer1(int look) {
  switch(look) {
    case PSBBN_LOOK_CLASSIC:
    case PSBBN_LOOK_NEXUS_ORIGINAL:return PSBBN_TEX_CLASSIC_LAYER1;
    case PSBBN_LOOK_NEXUS_NEBULA:return PSBBN_TEX_NEBULA_LAYER1;
    case PSBBN_LOOK_NEXUS_ECLIPSE:return PSBBN_TEX_ECLIPSE_LAYER1;
    default:return PSBBN_TEX_RENAVI_LAYER1;
  }
}
static int psbbnLookFarLayer(int look) {
  return look==PSBBN_LOOK_RENAVI?PSBBN_TEX_RENAVI_FAR:-1;
}
static int psbbnLoadTexture(int index) {
  const unsigned char *data=NULL;
  unsigned int size=0,expandedSize=0;
  if(index<0||index>=PSBBN_TEX_COUNT)return -1;
  switch(index) {
    case PSBBN_TEX_RENAVI_LAYER0:data=psbbnSpace0Data;size=psbbnSpace0DataSize;expandedSize=262272U;break;
    case PSBBN_TEX_RENAVI_LAYER1:data=psbbnSpace1Data;size=psbbnSpace1DataSize;expandedSize=132160U;break;
    case PSBBN_TEX_RENAVI_FAR:data=psbbnSpace2Data;size=psbbnSpace2DataSize;expandedSize=262272U;break;
    case PSBBN_TEX_CLASSIC_LAYER1:data=psbbnClassicLayer1;size=psbbnClassicLayer1Size;expandedSize=262272U;break;
    case PSBBN_TEX_NEBULA_LAYER0:data=psbbnNexusNebula0;size=psbbnNexusNebula0Size;expandedSize=132160U;break;
    case PSBBN_TEX_NEBULA_LAYER1:data=psbbnNexusNebula1;size=psbbnNexusNebula1Size;expandedSize=132160U;break;
    case PSBBN_TEX_ECLIPSE_LAYER0:data=psbbnNexusEclipse0;size=psbbnNexusEclipse0Size;expandedSize=132160U;break;
    case PSBBN_TEX_ECLIPSE_LAYER1:data=psbbnNexusEclipse1;size=psbbnNexusEclipse1Size;expandedSize=132160U;break;
    default:return -1;
  }
  if(!textures[index].ready&&!textures[index].failed) {
    const int error=psbbnLoadTim2(&textures[index],data,size,expandedSize);
    if(error) {
      textures[index].failed=1;
      textures[index].loadError=error;
    }
  }
  return textures[index].ready?0:-1;
}
static int psbbnHasAllocatedTextures(void) {
  for(int i=0;i<PSBBN_TEX_COUNT;i++)
    if(textures[i].ready || textures[i].failed || textures[i].gs.Mem)
      return 1;
  return cloudTexture.ready || cloudTexture.failed || cloudTexture.gs.Mem!=NULL;
}
int psbbnBackgroundSetLook(int look) {
  const int previous=activeLook;
  const int reload=psbbnHasAllocatedTextures();
  if(look<PSBBN_LOOK_RENAVI||look>=PSBBN_LOOK_COUNT)return -1;
  if(look==activeLook)return 0;
  if(reload)psbbnBackgroundRelease();
  activeLook=look;
  if(reload && psbbnBackgroundPrepare()) {
    /* Drop any first-layer allocation made before the next layer failed. */
    psbbnBackgroundRelease();
    activeLook=previous;
    return -1;
  }
  return 0;
}

static void psbbnDrawBlackCover(uint32_t nowMs) {
  float opacity;
  uint32_t elapsed;
  if (!coverActive) return;
  elapsed = nowMs - coverStarted;
  if (elapsed >= coverDuration) {
    coverActive = 0;
    return;
  }
  opacity = 1.0f - (float)elapsed / (float)coverDuration;
  gsKit_set_primalpha(gsGlobal, GS_SETREG_ALPHA(0, 1, 0, 1, 0), 0);
  gsKit_prim_sprite(gsGlobal, 0.0f, 0.0f,
      (float)gsGlobal->Width, (float)gsGlobal->Height, 1,
      GS_SETREG_RGBA(0, 0, 0, (int)(128.0f * opacity)));
}

int psbbnBackgroundPrepare(void) {
  const int layer0=psbbnLookLayer0(activeLook);
  const int layer1=psbbnLookLayer1(activeLook);
  const int farLayer=psbbnLookFarLayer(activeLook);
  lastPrepareError=0;
  if(!gsGlobal) { lastPrepareError=1; return -1; }
  if(psbbnLoadTexture(layer0)) {
    lastPrepareError=1000+(layer0*100)+textures[layer0].loadError;
    return -1;
  }
  if(psbbnLoadTexture(layer1)) {
    lastPrepareError=2000+(layer1*100)+textures[layer1].loadError;
    return -1;
  }
  if(farLayer>=0 && psbbnLoadTexture(farLayer))
    lastPrepareError=3000+(farLayer*100)+textures[farLayer].loadError;
  if(!cloudTexture.ready&&!cloudTexture.failed)(void)psbbnLoadCloudPattern();
  (void)psbbnBind(&textures[layer0]);
  (void)psbbnBind(&textures[layer1]);
  if(farLayer>=0 && textures[farLayer].ready)(void)psbbnBind(&textures[farLayer]);
  (void)psbbnBind(&cloudTexture);
  return 0;
}
int psbbnBackgroundLastError(void) { return lastPrepareError; }

void psbbnBackgroundStart(uint32_t durationMs) {
  coverActive = 1;
  coverDuration = durationMs ? durationMs : 2000U;
  coverStarted = clockElapsed;
}

void psbbnBackgroundFade(float layer0Alpha, float layer1Alpha,
                         uint32_t durationMs) {
  /* FADE in bg.amx targets only the two primary space layers. */
  psbbnSetAlpha(&layerAlpha[0], layer0Alpha, durationMs);
  psbbnSetAlpha(&layerAlpha[1], layer1Alpha, durationMs);
}

void psbbnBackgroundSetLayout(int rich, uint32_t fadeOutMs,
                              uint32_t fadeInMs) {
  int next;
  if (rich) {
    next = (currentLayout == PSBBN_LAYOUT_RICH1) ?
        PSBBN_LAYOUT_RICH2 : PSBBN_LAYOUT_RICH1;
  } else {
    next = (currentLayout == PSBBN_LAYOUT_POOR1) ?
        PSBBN_LAYOUT_POOR2 : PSBBN_LAYOUT_POOR1;
  }

  transitionLayout = next;
  transitionFadeIn = fadeInMs ? fadeInMs : 1000U;
  transitionState = 1;
  psbbnSetAlpha(&layerAlpha[0], 0.0f, fadeOutMs);
  psbbnSetAlpha(&layerAlpha[1], 0.0f, fadeOutMs);
  if (fadeOutMs == 0U) {
    psbbnSetLayoutTargets(transitionLayout, transitionFadeIn);
    transitionState = 0;
  }
}

void psbbnBackgroundSetCloudPattern(int patternIndex) {
  /* Only pattern 0000 exists in the partition export uploaded for this task. */
  if (patternIndex != 0) patternIndex = 0;
  (void)patternIndex;
}

void psbbnBackgroundRelease(void) {
  if(psbbnHasAllocatedTextures())psbbnFinishQueuedDraws();
  psbbnReleaseTexture(&cloudTexture);
  for(int i=0;i<PSBBN_TEX_COUNT;i++)psbbnReleaseTexture(&textures[i]);

  memset(layerAlpha, 0, sizeof(layerAlpha));
  clockPrevious = clockElapsed = coverStarted = 0;
  coverDuration = 2000U;
  clockInitialized = coverActive = particlesInitialized = 0;
  currentLayout = PSBBN_LAYOUT_RICH1;
  transitionLayout = transitionState = 0;
  transitionFadeIn = 0;
}

void psbbnBackgroundDraw(uint32_t nowMs) {
  const int layer0=psbbnLookLayer0(activeLook);
  const int layer1=psbbnLookLayer1(activeLook);
  const int farLayer=psbbnLookFarLayer(activeLook);
  if(!gsGlobal||psbbnBackgroundPrepare()!=0)return;

  if (!clockInitialized) {
    clockPrevious = nowMs;
    clockInitialized = 1;
    psbbnInitParticles();
    /* The BN parent sends STRT to uncover the scene; LUNA starts that same
       two-second reveal when this wallpaper is first selected. */
    psbbnBackgroundStart(2000U);
    psbbnSetLayoutTargets(PSBBN_LAYOUT_RICH1, 2500U);
    /* ReNavi's default look alone has the independent space2 far plane. */
    psbbnSetAlpha(&layerAlpha[2],farLayer>=0?0.50f:0.0f,2500U);
  }

  {
    const uint32_t delta = nowMs - clockPrevious;
    clockPrevious = nowMs;
    if (delta <= 250U) clockElapsed += delta;
  }

  psbbnUpdateAlpha(&layerAlpha[0]);
  psbbnUpdateAlpha(&layerAlpha[1]);
  psbbnUpdateAlpha(&layerAlpha[2]);

  if (transitionState == 1 &&
      !layerAlpha[0].active && !layerAlpha[1].active) {
    psbbnSetLayoutTargets(transitionLayout, transitionFadeIn);
    transitionState = 0;
  }

  {
    PsbbnDrawState saved = psbbnBeginDraw();
    psbbnDrawClouds();

    /* Only ReNavi has the separate space2 far plane. */
    if(farLayer>=0)
      psbbnDrawPlane(&textures[farLayer],layerAlpha[2].value,0.0f,0.0f,0);

    if (currentLayout == PSBBN_LAYOUT_POOR1 ||
        currentLayout == PSBBN_LAYOUT_POOR2) {
      const int poor1 = currentLayout == PSBBN_LAYOUT_POOR1;
      const float y0 = poor1 ? -32.0f : 32.0f;
      const float y1 = -y0;
      /* Both Poor variants use space1; the 180-degree flip alternates. */
      psbbnDrawPlane(&textures[layer1],layerAlpha[0].value,-80.0f,y0,poor1);
      psbbnDrawPlane(&textures[layer1],layerAlpha[1].value,50.0f,y1,!poor1);
    } else {
      const int rich1 = currentLayout == PSBBN_LAYOUT_RICH1;
      /* Rich1 flips space0; Rich2 flips space1. */
      psbbnDrawPlane(&textures[layer0],layerAlpha[0].value,0.0f,1.0f,rich1);
      psbbnDrawPlane(&textures[layer1],layerAlpha[1].value,0.0f,1.0f,!rich1);
    }

    psbbnDrawBlackCover(clockElapsed);
    psbbnEndDraw(saved);
  }
}