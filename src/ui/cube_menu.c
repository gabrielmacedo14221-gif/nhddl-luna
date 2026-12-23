#include "ui/animation.h"
/* Shared category menus with authored crystal rendering and portal effects. */
#include <math.h>
#include <stdint.h>
#include <string.h>
#include <stdio.h>
#include "ui/appearance.h"
#include "ui/cube_menu.h"
#include "ui/underground.h"
#define CUBE_PI 3.14159265359f
#define CUBE_PATH_COUNT 8
#define CUBE_LIST_PATTERN_COUNT 10
#define CUBE_LIST_RING_COUNT 9
#define CUBE_SCENE_CAPACITY (LUNA_MENU_VISIBLE_ROWS+1)
/* Keep the utility menu's eight paths separate from the list's ten patterns. */
typedef char CubeSceneCapacityMustHoldNativePaths[
    (CUBE_SCENE_CAPACITY >= CUBE_LIST_RING_COUNT) ? 1 : -1];
#define CUBE_LIST_TOP 167
#define CUBE_LIST_BOTTOM 352
#define CUBE_SIDE 40.0f
typedef struct { float x,y,z; } CubeVec;
typedef struct {
  float entry,exit,moveAge,rowFrom,row;
  float scrollFrom,scroll,listTop,listStep,listLine;
  float cubeSide,contentOffsetX;
  float listBaseX,listBaseY,listBaseZ,listScale;
  int listMode,crystalSeed;
  float light[CUBE_SCENE_CAPACITY],lightFrom[CUBE_SCENE_CAPACITY],lightTarget[CUBE_SCENE_CAPACITY];
  float lightAge[CUBE_SCENE_CAPACITY],lightDuration[CUBE_SCENE_CAPACITY];
  /* PSBBN keeps drift and spin on independent clocks. */
  float movePhase[CUBE_SCENE_CAPACITY],spinPhase[CUBE_SCENE_CAPACITY];
  CubeVec cameraTarget;
  uint32_t lastMs;
  int selected,closing,entering;
  int itemCount,firstRow;
  float submenuAge;
  int submenuOpen,submenuDirection;
} CubeMenu;
enum { CUBE_SUBMENU_MS = 1440 };
static float cubeClamp(float v) { return fmaxf(0,fminf(1,v)); }
static float cubeSmooth(float t) {t=cubeClamp(t);return t*t*(3-2*t);}
static float cubeSin(float degrees) { return sinf(degrees*CUBE_PI/180); }
static CubeVec cubePosition(int i,float seconds) {
  /* Keep the eight original PSBBN/ReNavi trajectories. Coordinates use the
   * same 25-unit conversion as the native scene; no per-frame allocations. */
  float t=seconds*30,x=0,y=0,z=0;
  switch(i) {
    case 0:
      x=5.5f;y=3.5f;z=-5.4f+1.5f*cubeSin(30.0f+0.1f*t);break;
    case 1:
      x=5.5f+cubeSin(135.0f+0.2f*t);y=5.0f;
      z=6.5f+cubeSin(60.0f+0.2f*t);break;
    case 2:
      x=1.0f+cubeSin(-0.1f*t);y=3.0f;
      z=2.0f+cubeSin(90.0f-0.1f*t);break;
    case 3:
      x=9.0f+2.0f*cubeSin(0.1f*t-130.0f);y=1.0f;
      z=18.0f+2.0f*cubeSin(30.0f-0.08f*t);break;
    case 4:
      x=2.0f*cubeSin(0.1f*t)-1.0f;y=-5.5f;
      z=13.0f+3.0f*cubeSin(90.0f+0.1f*t);break;
    case 5:
      x=11.0f+2.0f*cubeSin(180.0f+0.1f*t);
      y=-7.0f-cubeSin(-30.0f-0.1f*t);
      z=6.0f+3.0f*cubeSin(270.0f+0.1f*t);break;
    case 6:
      x=4.0f+cubeSin(0.1f*t);y=0.0f;
      z=8.0f+14.0f*cubeSin(0.08f*t-50.0f);break;
    case 7:
      x=cubeSin(0.1f*t-30.0f);y=0.0f;
      z=8.0f+10.0f*cubeSin(0.09f*t);break;
  }
  return (CubeVec){-25.0f*x,25.0f*y,25.0f*z};
}
static CubeVec cubeRotation(int i,float seconds) {
  float t=seconds*30,x=0,y=0,z=0;
  switch(i) {
    case 0:x=0.05f*t;y=-0.15f*t;z=0.1f*t;break;
    case 1:x=0.05f*t;y=-0.1f*t;z=45.0f+0.1f*t;break;
    case 2:x=45.0f-0.1f*t;y=0.15f*t;z=0.1f*t;break;
    case 3:x=0.1f*t;y=45.0f+0.15f*t;z=-0.05f*t;break;
    case 4:x=30.0f+0.1f*t;y=-0.05f*t;z=0.1f*t;break;
    case 5:x=0.1f*t;y=0.142f*t;z=0.05f*t;break;
    case 6:x=0.12f*t;y=0.15f*t;z=0.1f*t;break;
    case 7:x=0.1f*t;y=45.0f+0.1f*t;z=45.0f+0.1f*t;break;
  }
  return (CubeVec){x*CUBE_PI/180.0f,y*CUBE_PI/180.0f,z*CUBE_PI/180.0f};
}
static float cubeListSine(float degrees) {
  return sinf(0.017453289f*degrees);
}
static CubeVec cubeListRotation(int pattern,float phase) {
  float x=0,y=0,z=0;
  switch(pattern) {
    case 0:x=.05f*phase;y=-.15f*phase;z=.1f*phase;break;
    case 1:x=.05f*phase;y=-.1f*phase;z=45.0f+.1f*phase;break;
    case 2:x=45.0f-.1f*phase;y=.15f*phase;z=.1f*phase;break;
    case 3:x=.1f*phase;y=45.0f+.15f*phase;z=-.05f*phase;break;
    case 4:x=30.0f+.1f*phase;y=-.05f*phase;z=.1f*phase;break;
    case 5:x=.1f*phase;y=.14f*phase;z=.05f*phase;break;
    case 6:x=.12f*phase;y=.15f*phase;z=.1f*phase;break;
    case 7:x=.1f*phase;y=45.0f+.1f*phase;z=45.0f+.1f*phase;break;
    case 8:x=45.0f-.1f*phase;y=.15f*phase;z=.1f*phase;break;
    case 9:x=.1f*phase;y=45.0f+.15f*phase;z=-.05f*phase;break;
  }
  const float radians=.017453289f;
  return (CubeVec){x*radians,y*radians,z*radians};
}
static float cubeListY(const CubeMenu *m,float row,float scroll) {
  return m->listTop+(row-scroll)*m->listStep;
}
static void cubeSetListLayout(CubeMenu *m,int count) {
  if(count>8)count=8;
  if(count<=3) {
    m->listBaseX=195.0f;m->listBaseY=5.0f;m->listBaseZ=230.0f;m->listScale=15.0f;
  } else if(count==4) {
    m->listBaseX=195.0f;m->listBaseY=-5.0f;m->listBaseZ=220.0f;m->listScale=18.0f;
  } else if(count==5) {
    m->listBaseX=195.0f;m->listBaseY=-15.0f;m->listBaseZ=205.0f;m->listScale=20.5f;
  } else if(count==6) {
    m->listBaseX=200.0f;m->listBaseY=-15.0f;m->listBaseZ=185.0f;m->listScale=22.5f;
  } else if(count==7) {
    m->listBaseX=202.5f;m->listBaseY=-15.0f;m->listBaseZ=170.0f;m->listScale=24.0f;
  } else {
    m->listBaseX=205.0f;m->listBaseY=-15.0f;m->listBaseZ=150.0f;m->listScale=25.0f;
  }
}
/* List crystals use top_list.sma's own ten trajectories and nine-slot ring.
 * Convert the native world point so its projected center tracks the matching
 * text row, including the fractional row while a scroll is in progress. */
static CubeVec cubeListPosition(const CubeMenu *m,int row) {
  const int ring=row%CUBE_LIST_RING_COUNT;
  const int pattern=(ring+m->crystalSeed)%CUBE_LIST_PATTERN_COUNT;
  const float phase=m->movePhase[ring]*36.0f;
  float dx=0,dz=0;
  switch(pattern) {
    case 0:dx=0.0f;dz=1.0f-1.5f*cubeListSine(30.0f+.1f*phase);break;
    case 1:dx=1.2f;dz=4.0f+cubeListSine(60.0f+.2f*phase);break;
    case 2:dx=2.0f;dz=-2.5f*cubeListSine(90.0f-.1f*phase)-5.0f;break;
    case 3:dx=-1.8f;dz=4.5f-cubeListSine(30.0f-.08f*phase);break;
    case 4:dx=2.5f;dz=3.5f-2.0f*cubeListSine(.1f*phase);break;
    case 5:dx=0.0f;dz=1.5f-2.5f*cubeListSine(30.0f+.1f*phase);break;
    case 6:dx=-2.5f;dz=3.0f*cubeListSine(60.0f+.2f*phase)-4.0f;break;
    case 7:dx=1.5f;dz=1.5f+cubeListSine(90.0f-.1f*phase);break;
    case 8:dx=-1.5f;dz=5.0f-1.5f*cubeListSine(30.0f-.08f*phase);break;
    case 9:dx=5.5f;dz=-2.0f*cubeListSine(90.0f+.1f*phase)-2.0f;break;
  }
  const float x=m->listBaseX+dx*m->listScale;
  const float nativeZ=m->listBaseZ+dz*m->listScale;
  /* Match uiCubeGenreDraw's native scene conversion: camera Z=600,
   * LUNA camera Z=-500, hence depth=600-nativeZ and local Z=100-nativeZ. */
  const float depth=600.0f-nativeZ;
  const float rowY=cubeListY(m,(float)row,m->scroll)+m->listLine*.5f;
  CubeVec p={-x,(240.0f-rowY)*depth/500.0f+m->listBaseY,100.0f-nativeZ};
  if(m->contentOffsetX!=0)p.x-=m->contentOffsetX*depth/500.0f;
  return p;
}
static CubeVec cubeRowPosition(const CubeMenu *m,int row) {
  if(m->listMode)return cubeListPosition(m,row);
  const int path=row%CUBE_PATH_COUNT;
  CubeVec p=cubePosition(path,m->movePhase[path]);
  if(m->contentOffsetX!=0) {
    float depthScale=(500+p.z)/500;
    p.x-=m->contentOffsetX*depthScale;
  }
  return p;
}
/* The utility-menu source advances every crystal from one shared elapsed
 * time. Keep the per-slot phases in sync; selection changes only its light. */
static void cubeMotionStep(CubeMenu *m,float milliseconds,int moveEnabled) {
  const float seconds=milliseconds*.001f;
  for(int i=0;i<CUBE_SCENE_CAPACITY;i++) {
    /* Native cubes keep spinning during the camera/selection transition;
     * only their drift clock pauses while the camera is inside the menu. */
    m->spinPhase[i]+=seconds;
    if(moveEnabled)m->movePhase[i]+=seconds;
  }
}
static void cubeInit(CubeMenu *m,uint32_t now,int selected,int listMode) {
  memset(m,0,sizeof(*m));m->lastMs=now;m->selected=selected;
  m->listMode=listMode;m->crystalSeed=(int)((now/1000U)%CUBE_LIST_PATTERN_COUNT);
  m->row=m->rowFrom=selected;m->moveAge=1000;
  const int ring=selected%(listMode?CUBE_LIST_RING_COUNT:CUBE_PATH_COUNT);
  for(int i=0;i<CUBE_SCENE_CAPACITY;i++) {
    m->lightTarget[i]=i==ring;m->lightDuration[i]=150;
  }
}
int uiMenuFirstRow(int first,int visible,int selected,int count) {
  if(count<=visible)return 0;
  if(first>count-visible)first=count-visible;
  if(selected<first)return selected;
  if(selected>=first+visible)return selected-visible+1;
  return first;
}
static void cubeSelect(CubeMenu *m,int selected,int count) {
  if(m->closing)return;
  if(m->listStep>0)m->firstRow=uiMenuFirstRow(m->firstRow,m->itemCount,selected,count);
  m->selected=selected;
  m->rowFrom=m->row;m->moveAge=0;
  m->scrollFrom=m->scroll;
  const int selectedRing=selected%(m->listMode?CUBE_LIST_RING_COUNT:CUBE_PATH_COUNT);
  for(int i=0;i<CUBE_SCENE_CAPACITY;i++) {
    m->lightFrom[i]=m->light[i];m->lightTarget[i]=i==selectedRing;
    m->lightAge[i]=0;m->lightDuration[i]=m->lightTarget[i]?150:200;
  }
}
static void cubeMove(CubeMenu *m,int count,int dir) {
  cubeSelect(m,(m->selected+dir+count)%count,count);
}
static void cubeScrollMove(CubeMenu *m,int count,int offset) {
  int next=m->selected+offset;
  if(next<0)next=0;
  if(next>=count)next=count-1;
  if(next==m->selected||m->closing)return;
  cubeSelect(m,next,count);
}
static void cubeClose(CubeMenu *m,int entering) {
  m->closing=1;m->entering=entering;m->exit=0;
  CubeVec p=cubeRowPosition(m,m->selected);
  /* camera.bnx: lateral offset 96, vertical -4, near destination z+260.
   * Camera/root handedness is expressed in our projection coordinates. */
  const float cameraRatio=m->cubeSide/40.0f;
  m->cameraTarget=(CubeVec){-p.x-96*cameraRatio,p.y-4*cameraRatio,
      500+p.z-260*cameraRatio};
}
static void cubeStep(CubeMenu *m,uint32_t now) {
  uint32_t dt=now-m->lastMs;m->lastMs=now;
  if(dt>250)return;
  m->entry=fminf(500,m->entry+lunaAnimationStep(LUNA_ANIM_MENU_ENTRY,dt,500));
  if(m->closing)m->exit+=lunaAnimationStep(m->entering?LUNA_ANIM_MENU_ENTRY:LUNA_ANIM_MENU_EXIT,dt,m->entering?1440:500);
  if(lunaAnimationEffects()>0)
    cubeMotionStep(m,dt,!m->submenuOpen&&!m->closing);
  if(m->submenuDirection) {
    m->submenuAge=fmaxf(0,fminf(CUBE_SUBMENU_MS,
        m->submenuAge+lunaAnimationStep(m->submenuDirection>0?LUNA_ANIM_MENU_ENTRY:LUNA_ANIM_MENU_EXIT,dt,CUBE_SUBMENU_MS)*m->submenuDirection));
    if(m->submenuAge==0||m->submenuAge==CUBE_SUBMENU_MS) {
      m->submenuDirection=0;
      if(m->submenuAge==0)m->submenuOpen=0;
    }
  }
  m->moveAge=fminf(150,m->moveAge+lunaAnimationStep(LUNA_ANIM_MENU_MOVE,dt,150));
  float u=cubeClamp(m->moveAge/150);
  m->row=m->rowFrom+(m->selected-m->rowFrom)*u;
  m->scroll=m->scrollFrom+(m->firstRow-m->scrollFrom)*u;
  for(int i=0;i<CUBE_SCENE_CAPACITY;i++) {
    m->lightAge[i]+=lunaAnimationStep(LUNA_ANIM_MENU_MOVE,dt,m->lightDuration[i]);
    float a=cubeClamp(m->lightAge[i]/m->lightDuration[i]);
    m->light[i]=m->lightFrom[i]+(m->lightTarget[i]-m->lightFrom[i])*a;
  }
}
#include "ui/view_internal.h"
#include "ui/pad.h"
#include "ui/language.h"
#include <libpad.h>
#include <dmaKit.h>
#include <unistd.h>
static uint64_t cubeLabelColor(void) { return GS_SETREG_RGBA(0x37,0xB5,0xFF,0x80); }
static int cubeBackdropOnly;
static int cubePageSceneOnly;
static LunaMenuCubes cubeMenuStyle;

void uiCubeMenuSetAppearance(const LunaMenuCubes *style) {
  cubeMenuStyle=*style;
}

#include "cube_draw.inc"

void uiCubeAppearancePreviewDraw(float opacity) {
  if (!cubeWorkReady || opacity <= 0) return;
  const float centerY = 314, side = 41, extent = 43;
  const char *const labels[] = {"Idle", "Selected"};
  const CubeVec camera = {0,0,0};
  const CubeVec angles = {.34f,.53f,.14f};
  const CubeVec size = {side,side,side};
  const GSTEST savedTest = *gsGlobal->Test;
  const uint64_t savedBlend = gsGlobal->PrimAlpha;
  const int savedAlpha = gsGlobal->PrimAlphaEnable, savedPabe = gsGlobal->PABE;
  const CubeGlass *savedScene = cubeRenderScene;
  gsKit_set_test(gsGlobal, GS_ZTEST_OFF);
  gsKit_set_test(gsGlobal, GS_ATEST_OFF);
  gsGlobal->PrimAlphaEnable = GS_SETTING_ON;
  gsKit_set_primalpha(gsGlobal, GS_SETREG_ALPHA(0,1,0,1,0), 0);
  gsKit_prim_sprite(gsGlobal,cubeSX(98),cubeSY(271),cubeSX(442),cubeSY(375),6,
      glassPresetColor(2,4,8,(int)(128*opacity)));
  // The glass bends the same lines on each side so the finishes are comparable.
  for(int line=0;line<3;line++) {
    float y=centerY-13+line*12;
    gsKit_prim_sprite(gsGlobal,cubeSX(126),cubeSY(y),cubeSX(414),cubeSY(y+1.5f),6,
        cubeColor(94,120,154,.32f*opacity));
  }
  CubeGlass samples[2];
  const int order[2]={0,1};
  for(int selected=0;selected<2;selected++) {
    const float centerX=198+selected*144;
    samples[selected]=(CubeGlass){.position={320-centerX,240-centerY,0}, .depth=500, .side=side,
      .left=centerX-extent, .top=centerY-extent, .width=2*extent, .height=2*extent,
      .fade=opacity, .highlight=selected, .style=&cubeMenuStyle};
    cubeGlassBuildFaces(&samples[selected],angles,size,camera);
  }
  if(!crystalDrawScene(samples,order,2,camera,1,0)) {
    for(int i=0;i<2;i++)cubeGlassDraw(&samples[i],camera);
  }
  cubeRenderScene=savedScene;
  cubeRestoreGlassState();
  gsKit_set_primalpha(gsGlobal,savedBlend,savedPabe);
  gsGlobal->PrimAlphaEnable=savedAlpha;
  *gsGlobal->Test=savedTest;
  gsKit_set_test(gsGlobal,savedTest.ZTE?GS_ZTEST_ON:GS_ZTEST_OFF);
  gsKit_set_test(gsGlobal,savedTest.ATE?GS_ATEST_ON:GS_ATEST_OFF);
  for(int selected=0;selected<2;selected++) {
    const float centerX=198+selected*144;
    drawTextWindow((int)cubeSX(centerX-64),(int)cubeSY(349),(int)cubeSX(centerX+64),
        (int)cubeSY(375),7,cubeColor(222,235,251,opacity),ALIGN_HCENTER,lunaText(labels[selected]));
  }
}

static CubeMenu *activeCubeMenu;
static const LunaCubeHub *activeCubeHub;
static const LunaCubeSubmenu *activeCubeSubmenu;
static const char *activeCubeStatus;
static int activeCubeConfirm;
#include "cube_quick_glass.inc"

void uiCubeGenreBegin(void) {
  uiCubePanelGlassClose();
  cubeMaterialInit();
}
void uiCubeGenreEnd(void) { cubeMaterialClose(); }
void uiCubeGenreDraw(const LunaGenreCrystal *crystals,int count,float sceneScale) {
  /* Reuse the existing native-derived crystal material/geometry passes.
   * Existing hub construction, material choices and animation remain untouched. */
  GSTEST savedTest=*gsGlobal->Test;
  uint64_t savedBlend=gsGlobal->PrimAlpha;
  int savedAlpha=gsGlobal->PrimAlphaEnable,savedPabe=gsGlobal->PABE;
  gsKit_set_test(gsGlobal,GS_ZTEST_OFF);gsKit_set_test(gsGlobal,GS_ATEST_OFF);
  gsGlobal->PrimAlphaEnable=GS_SETTING_ON;
  cubeWorkReady=uiBorrowBackgroundWorkPages(cubeWork);
  cubeSceneScale=sceneScale;cubeSceneOffsetX=320*(1-sceneScale);cubeSceneOffsetY=240*(1-sceneScale);
  for(int i=0;i<count;i++) {
    const LunaGenreCrystal *c=&crystals[i];
    CubeGlass s={.style=&cubeMenuStyle};CubeVec camera={0,0,0};
    /* Original camera at Z=600; the shared adapter's camera is at Z=-500. */
    s.position=(CubeVec){-c->x,c->y,100-c->z};
    /* Native SetRot composes Ry*Rx*Rz. Express that same matrix in the
     * existing crystal renderer's Rz*Ry*Rx representation. */
    float cx=cosf(c->rx),sx=sinf(c->rx),cy=cosf(c->ry),sy=sinf(c->ry);
    float cz=cosf(c->rz),sz=sinf(c->rz);
    s.rotation=cubePrepareRotation((CubeVec){atan2f(sy*sz+cy*sx*cz,cy*cx),
        asinf(fmaxf(-1,fminf(1,sy*cz-cy*sx*sz))),atan2f(cx*sz,cy*cz+sy*sx*sz)});
    s.depth=600-c->z;s.highlight=c->highlight?.65f:.20f;
    /* Use Game Options' shared silver-blue reflections and white gloss
     * without the channel's extra blue tint or inactive-cube darkening.
     * Keep the genre-specific refraction animation enabled separately. */
    s.nativeTint=1;s.tint=(CubeVec){1,1,1};
    s.rff0=c->rff0;s.rff1=c->rff1;
    const float side=140,radius=side*.8660254038f;
    s.fade=c->alpha*cubeClamp((s.depth-16)/radius-1);
    if(s.fade<=0)continue;
    CubePoint center=cubeProject(s.position,camera);
    s.width=s.height=2*radius*500*sceneScale/fmaxf(16,s.depth-radius);
    s.left=fmaxf(0,center.x-s.width*.5f);s.top=fmaxf(0,center.y-s.height*.5f);
    float right=fminf(640,center.x+s.width*.5f),bottom=fminf(480,center.y+s.height*.5f);
    s.width=right-s.left;s.height=bottom-s.top;
    if(s.width<=0||s.height<=0)continue;
    for(int f=0;f<6;f++) {
      CubeGlassFace *face=&s.face[f];const float *n=cubeUnitMesh[f][0]+3;
      face->normal=cubeRotate((CubeVec){n[0],n[1],n[2]},&s.rotation);
      CubeVec fc={0};
      for(int j=0;j<4;j++) {
        const float *v=cubeUnitMesh[f][j];
        CubeVec q=cubeRotate((CubeVec){side*v[0],side*v[1],side*v[2]},&s.rotation);
        face->v[j]=(CubeVec){q.x+s.position.x,q.y+s.position.y,q.z+s.position.z};
        fc.x+=face->v[j].x*.25f;fc.y+=face->v[j].y*.25f;fc.z+=face->v[j].z*.25f;
      }
      face->front=face->normal.x*(-fc.x)+face->normal.y*(-fc.y)+face->normal.z*(-500-fc.z);
      if(face->front>0)s.visible|=1U<<f;
    }
    cubeGlassDraw(&s,camera);
  }
  cubeRestoreGlassState();
  cubeSceneScale=1;cubeSceneOffsetX=cubeSceneOffsetY=0;
  gsKit_set_primalpha(gsGlobal,savedBlend,savedPabe);gsGlobal->PrimAlphaEnable=savedAlpha;
  *gsGlobal->Test=savedTest;
  gsKit_set_test(gsGlobal,savedTest.ZTE?GS_ZTEST_ON:GS_ZTEST_OFF);
  gsKit_set_test(gsGlobal,savedTest.ATE?GS_ATEST_ON:GS_ATEST_OFF);
}

void uiCubeHubDrawBackdrop(void) {
  int saved=cubeBackdropOnly;
  cubeBackdropOnly=1;
  if(activeCubeMenu)cubeDraw(activeCubeMenu,activeCubeStatus,activeCubeConfirm,
                             activeCubeHub,activeCubeSubmenu);
  cubeBackdropOnly=saved;
}

void uiCubeHubPageDraw(const LunaCubePage *page,int selected,LunaCubePageFocus *focus) {
  int saved=cubePageSceneOnly;
  cubePageSceneOnly=1;
  uiCubeHubDrawBackdrop();
  cubePageSceneOnly=saved;
  gsKit_set_test(gsGlobal,GS_ZTEST_OFF);
  uiCubeSubmenuPageDraw(page,selected,focus,1);
}

static void cubeHubClose(void) {
  activeCubeMenu=NULL;activeCubeHub=NULL;activeCubeSubmenu=NULL;
  cubeMaterialClose();
}

int uiCubeHubLoop(int *selected,const char *status,const LunaCubeHub *hub) {
  static CubeMenu menu;
  if(!hub||!hub->labels||hub->count<1||(!hub->scrollable&&hub->count>LUNA_MENU_VISIBLE_ROWS))return -1;
  // Standalone lists use held repeats and page jumps. Category hubs keep wrapping.
  const int scrollShortcuts=hub->scrollable&&!hub->submenuCount;
  uiCubePanelGlassClose();
  int initial=*selected;
  if(initial<0||initial>=hub->count)initial=0;
  cubeInit(&menu,uiNowMs(),initial,hub->scrollable);
  menu.itemCount=uiMenuVisibleRows(hub->count);
  *selected=initial;
  /* Utility-menu crystals use native scale 40; list crystals use 25. */
  menu.cubeSide=hub->scrollable?25.0f:CUBE_SIDE;
  menu.contentOffsetX=hub->roomierLayout?-7.0f:0;
  if(hub->scrollable) {
    const float unitsPerPixel=480.0f/gsGlobal->Height;
    const float nativeRowHeight=.0583f*480.0f;
    const int titlePresent=hub->title&&hub->title[0];
    const int layoutCount=menu.itemCount<1?1:menu.itemCount;
    /* top_list.sma/layout.inc: lists reserve 4 row intervals for 1..5
     * options, then 5, 6 and 7 intervals for 6, 7 and 8 visible rows. */
    const int intervals=layoutCount<=5?4:layoutCount>=8?7:layoutCount-1;
    const float listHeight=.0875f+.0583f*intervals;
    const float topFraction=titlePresent?
        .0875f+(.5f-.5f*listHeight):(.5f-.5f*(listHeight-.0875f));
    menu.listLine=getFontLineHeight()*unitsPerPixel;
    menu.listTop=topFraction*480.0f;
    menu.listStep=nativeRowHeight;
    cubeSetListLayout(&menu,menu.itemCount);
    // Preserve the native eight-row/one-transition-slot scroll ring.
    menu.firstRow=uiMenuFirstRow(0,menu.itemCount,initial,hub->count);
    menu.scroll=menu.scrollFrom=menu.firstRow;
  }
  cubeMaterialInit();
  crystalReady=uiBorrowCubeGlassMaps(&crystalBump,&crystalReflection,&crystalScratch);
  int previous=pollInput(),destination=-1,confirm=0;
  const LunaCubeSubmenu *submenu=NULL;
  int repeatHeld=0;uint32_t repeatAt=0;
  for(;;) {
    int wasSubmenuOpen=menu.submenuOpen;
    cubeStep(&menu,uiNowMs());
    if(wasSubmenuOpen&&!menu.submenuOpen) {
      if(submenu->end)submenu->end(submenu->context);
      submenu=NULL;
    }
    *selected=menu.selected;
    activeCubeMenu=&menu;activeCubeHub=hub;activeCubeSubmenu=submenu;
    activeCubeStatus=status;activeCubeConfirm=confirm;
    int sceneReady=cubeDraw(&menu,status,confirm,hub,submenu);
    gsKit_queue_exec(gsGlobal);gsKit_finish();gsKit_sync_flip(gsGlobal);usleep(1000);
    int held=pollInput(),input=held&~previous;previous=held;
    if(scrollShortcuts&&!menu.closing) {
      int directions=held&(PAD_UP|PAD_DOWN);uint32_t now=uiNowMs();
      if(directions!=repeatHeld){repeatHeld=directions;repeatAt=now+350;}
      else if(directions&&(int32_t)(now-repeatAt)>=0){input|=directions;repeatAt=now+100;}
    }
    if(menu.submenuOpen) {
      if(menu.submenuDirection)continue;
      int result=submenu->input(submenu->context,input);
      /* Resample after actions that may open a blocking dialog. Idle frames
       * keep their original sample so a new press cannot be swallowed. */
      if(input)previous=pollInput();
      if(result==LUNA_CUBE_SUBMENU_BACK)menu.submenuDirection=-1;
      else if(result==LUNA_CUBE_SUBMENU_DONE) {
        if(submenu->end)submenu->end(submenu->context);
        cubeHubClose();return menu.selected;
      }
      continue;
    }
    if(menu.closing) {
      if(menu.exit>=(menu.entering?1440:500)&&sceneReady) {cubeHubClose();return destination;}
      continue;
    }
    if(hub->input) {
      int result=hub->input(hub->context,input);
      if(input)previous=pollInput();
      if(result==LUNA_CUBE_SUBMENU_DONE) {cubeHubClose();return menu.selected;}
    }
    if(confirm) {
      if(input&(PAD_CIRCLE|PAD_TRIANGLE|PAD_START))confirm=0;
      else if(input&PAD_CROSS) {destination=menu.selected;cubeClose(&menu,1);}
    } else if(input&(PAD_CIRCLE|PAD_TRIANGLE|PAD_START)) {
      destination=-1;cubeClose(&menu,0);
    } else if(scrollShortcuts&&(input&(PAD_UP|PAD_LEFT|PAD_L1|PAD_L2)))
      cubeScrollMove(&menu,hub->count,input&PAD_L2?-menu.itemCount:-1);
    else if(scrollShortcuts&&(input&(PAD_DOWN|PAD_RIGHT|PAD_R1|PAD_R2)))
      cubeScrollMove(&menu,hub->count,input&PAD_R2?menu.itemCount:1);
    else if(input&(PAD_UP|PAD_LEFT|PAD_L1))cubeMove(&menu,hub->count,-1);
    else if(input&(PAD_DOWN|PAD_RIGHT|PAD_R1))cubeMove(&menu,hub->count,1);
    else if(input&PAD_CROSS) {
      if(menu.selected==hub->confirmRow)confirm=1;
      else if(menu.selected<hub->submenuCount&&hub->submenus&&
              hub->submenus[menu.selected].draw&&hub->submenus[menu.selected].input) {
        submenu=&hub->submenus[menu.selected];
        if(submenu->begin)submenu->begin(submenu->context);
        menu.submenuOpen=1;menu.submenuDirection=1;menu.submenuAge=0;
      }
      else {destination=menu.selected;cubeClose(&menu,1);}
    }
    *selected=menu.selected;
  }
}

int uiCubeSettingsLoop(int *selected,const char *status,
                       const LunaCubeSubmenu submenus[6]) {
  static const char *const labels[]={"Memory Cards","Storage",
    "Language","Display","Defaults","PS2 IGR Return","About LUNA","Exit LUNA","Power Off"};
  static const int actions[]={LUNA_CUBE_VMC,LUNA_CUBE_STORAGE,LUNA_CUBE_LANGUAGE,
      LUNA_CUBE_DISPLAY,LUNA_CUBE_DEFAULTS,LUNA_CUBE_IGR_RETURN,
      LUNA_CUBE_ABOUT,LUNA_CUBE_EXIT,LUNA_CUBE_SHUTDOWN};
  const int count=sizeof(actions)/sizeof(actions[0]);
  const LunaCubeHub hub={.title="System Configuration",.labels=labels,.count=count,
    .submenus=submenus,.submenuCount=6,.confirmRow=count-1,.confirmText="Power off the console?",
    .logo=CUBE_LOGO_SETTINGS,.scrollable=1,.roomierLayout=1};
  int row=uiCubeHubLoop(selected,status,&hub);
  return row<0?LUNA_CUBE_BACK:actions[row];
}
