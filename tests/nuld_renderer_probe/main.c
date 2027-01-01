// Standalone video/rendering proof for the NULD-derived 1280x720 engine.
// This ELF is separate from the LUNA launcher and does not initialize the backend.
#include <kernel.h>
#include "gfx.h"

static void draw_pattern(void)
{
    gfx_begin();
    gfx_alpha(0x80);
    gfx_rect(0, 0, GFX_W, GFX_H, 0x06111F);
    gfx_grad(0, 0, GFX_W, 168, 0x071A32, 0x123B66, 1);
    gfx_grad(0, 552, GFX_W, 168, 0x07101D, 0x102B45, 1);

    for (int x = 0; x <= GFX_W; x += 80)
        gfx_line((float)x, 0.0f, (float)x, (float)(GFX_H - 1), 0x25415C, 96, 96);
    for (int y = 0; y <= GFX_H; y += 60)
        gfx_line(0.0f, (float)y, (float)(GFX_W - 1), (float)y, 0x25415C, 96, 96);

    gfx_rect(0, 0, 8, GFX_H, 0xFF4040);
    gfx_rect(GFX_W - 8, 0, 8, GFX_H, 0x40FF40);
    gfx_rect(0, 0, GFX_W, 8, 0x4080FF);
    gfx_rect(0, GFX_H - 8, GFX_W, 8, 0xFFD040);
    gfx_line(0.0f, 0.0f, (float)(GFX_W - 1), (float)(GFX_H - 1), 0x507FA8, 112, 112);
    gfx_line((float)(GFX_W - 1), 0.0f, 0.0f, (float)(GFX_H - 1), 0x507FA8, 112, 112);

    gfx_rrect(48, 48, 560, 172, 18, 0x1B456A, 0x0A1B30);
    gfx_text(&gfx_font_title, 76, 70, "LUNA / NULD", 0xFFFFFF);
    gfx_text(&gfx_font_ui, 78, 130, "NATIVE 1280 x 720  |  16:9", 0xCDE8FF);
    gfx_text(&gfx_font_ui, 78, 166, "Renderer validation screen", 0xA9C5DF);

    gfx_rrect(48, 250, 560, 250, 18, 0x152D46, 0x091725);
    gfx_text(&gfx_font_ui, 78, 280, "COORDINATE / CLIPPING TEST", 0xFFFFFF);
    gfx_text(&gfx_font_ui, 78, 326, "LEFT: 0 px", 0xA9C5DF);
    gfx_text(&gfx_font_ui, 78, 362, "CENTRE: 640 x 360", 0xA9C5DF);
    gfx_text(&gfx_font_ui, 78, 398, "RIGHT: 1279 px", 0xA9C5DF);
    gfx_text(&gfx_font_ui, 78, 450, "Text: AAAAA 0123456789", 0xD3E8F8);

    gfx_scissor(660, 250, 1220, 500);
    gfx_rect(620, 250, 620, 250, 0x164B58);
    gfx_line(620.0f, 250.0f, 1240.0f, 500.0f, 0x72E0D1, 128, 128);
    gfx_line(1240.0f, 250.0f, 620.0f, 500.0f, 0x72E0D1, 128, 128);
    gfx_scissor(0, 0, GFX_W - 1, GFX_H - 1);

    gfx_rrect(660, 530, 560, 104, 16, 0x225B83, 0x10253D);
    gfx_text(&gfx_font_ui, 690, 548, "If all four edge markers are visible,", 0xFFFFFF);
    gfx_text(&gfx_font_ui, 690, 584, "the 720p output area is correctly mapped.", 0xCDE8FF);

    gfx_end();
    gfx_flip();
}

int main(void)
{
    if (!gfx_init()) {
        // gfx_init returns zero when renderer VRAM reservations fail.
        for (;;) SleepThread();
    }
    draw_pattern();
    // The picture remains visible until the console is reset or powered off.
    for (;;) SleepThread();
    return 0;
}
