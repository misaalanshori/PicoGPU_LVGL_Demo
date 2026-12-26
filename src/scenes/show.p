/* show.p — runs on the GPU in scene 17 of the demo.
 *
 * on_vblank() draws a complete frame at every display refresh. The host only
 * calls on_state() once per second. Compile with
 *     python ../PicoGPU/tools/pawnc.py src/scripts/show.p -H src/scripts/show.h
 */
#include <float>
#include <picogpu>

const { STARS = 48, SPRITES = 5, SPRITE_SIZE = 16 }

new sprite                      // where the host put the picture
new score, shown                // the counter runs after the real score
new updates                     // state packets received
new star_x[STARS], star_y[STARS]
new frames, fps, second
new sky, ink, dim, accent, key  // colours for the current profile

/* Called once by the host after loading. */
public setup()
{
    sprite = VramFind("star")
    if (sprite < 0) return 1
    sky    = Rgb(0, 0, 64)
    ink    = Rgb(255, 255, 255)
    dim    = Rgb(100, 100, 170)
    accent = Rgb(255, 210, 0)
    key    = Rgb(220, 0, 220)     // transparent colour of the demo's sprites
    for (new i = 0; i < STARS; i++)
    {
        star_x[i] = random(ScreenWidth())
        star_y[i] = random(ScreenHeight())
    }
    return 0
}

/* The host's state update. */
public on_state(new_score)
{
    score = new_score
    updates++
}

public on_vblank()
{
    new w = ScreenWidth(), h = ScreenHeight()
    frames++
    if (TimeMs() - second >= 1000)
    {
        fps = frames
        frames = 0
        second = TimeMs()
    }

    FillScreen(sky)
    for (new i = 0; i < STARS; i++)
    {
        star_x[i] -= 1 + i % 3
        if (star_x[i] < 0) star_x[i] = w - 1
        DrawPixel(star_x[i], star_y[i], (i % 3 == 2) ? ink : dim)
    }

    new phase = VblankCount() * 3
    for (new x = 0; x < w; x += 4) DrawPixel(x, wave(x, phase), dim)

    SetChromaKey(key)
    EnableTransparency(true)
    for (new i = 0; i < SPRITES; i++)
    {
        new x = (w * (2 * i + 1)) / (2 * SPRITES)
        DrawVramSprite(x - SPRITE_SIZE / 2, wave(x, phase) - SPRITE_SIZE / 2, SPRITE_SIZE, SPRITE_SIZE, sprite)
    }
    EnableTransparency(false)

    if (shown < score) shown += (score - shown + 15) / 16
    RenderText(8, 8, 0, accent, 2, "SCORE %06d", shown)
    FillRect(8, 28, shown % 1000 * (w - 16) / 1000, 3, accent)
    RenderText(8, h - 34, 0, ink, 1, "Drawn by a Pawn script on the GPU")
    RenderText(8, h - 22, 0, ink, 1, "%d fps, %d packets from the host", fps, updates)
    SwapBuffers()
}

wave(x, phase)
    return ScreenHeight() / 2 + floatround(floatsin(float(x + phase), degrees) * 50.0)

/* A faulty procedure is stopped; the rest of the script carries on. */
public faulty(i)
{
    new list[4]
    return list[i]
}
