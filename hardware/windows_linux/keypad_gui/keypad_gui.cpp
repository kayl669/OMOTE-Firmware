#include "keypad_gui.h"

#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <algorithm>
#include <vector>
#include <SDL2/SDL.h>
#include <SDL2/SDL_image.h>

#include "key_map.h"
#include "../simulator_state.h"

std::queue<KeyEvent> keyEventsQueue;

// ---- The window of the remote: the picture of the keypad, with the outline of the keys lit by the backlight --------

static SDL_Window* window = NULL;
static SDL_Renderer* renderer = NULL;
static SDL_Texture* keypadTexture = NULL;
static SDL_Texture* glowTexture = NULL;
static std::vector<KeyPadKey> keys;

static int backlightLevel = 0;

// The outline of the physical keys, found in the picture of the remote: the keys are the dark areas with their shadow (and the coloured
// dots) which do not touch the border of the picture. A texture with a lit outline and a halo around each key is built once.
static SDL_Texture* buildGlowTexture(SDL_Renderer* renderer, SDL_Surface* picture) {
  if (picture == NULL || picture->format->BytesPerPixel != 4) return NULL;
  const int w = picture->w;
  const int h = picture->h;
  std::vector<uint8_t> mask(w * h, 0);
  SDL_LockSurface(picture);
  for (int y = 0; y < h; y++) {
    for (int x = 0; x < w; x++) {
      Uint32 pixel = *(Uint32*)((Uint8*)picture->pixels + y * picture->pitch + x * 4);
      Uint8 r, g, b, a;
      SDL_GetRGBA(pixel, picture->format, &r, &g, &b, &a);
      int luma = (r * 30 + g * 59 + b * 11) / 100;
      int spread = std::max(r, std::max(g, b)) - std::min(r, std::min(g, b));
      mask[y * w + x] = (a > 128 && (luma < 172 || spread > 70)) ? 1 : 0;
    }
  }
  SDL_UnlockSurface(picture);

  // connected areas of the mask
  std::vector<uint8_t> shape(w * h, 0);
  std::vector<uint8_t> seen(w * h, 0);
  const int dx4[4] = {1, -1, 0, 0};
  const int dy4[4] = {0, 0, 1, -1};
  for (int start = 0; start < w * h; start++) {
    if (!mask[start] || seen[start]) continue;
    std::vector<int> area;
    area.push_back(start);
    seen[start] = 1;
    int minX = w, maxX = 0, minY = h, maxY = 0;
    for (size_t i = 0; i < area.size(); i++) {
      int x = area[i] % w, y = area[i] / w;
      minX = std::min(minX, x); maxX = std::max(maxX, x);
      minY = std::min(minY, y); maxY = std::max(maxY, y);
      for (int d = 0; d < 4; d++) {
        int nx = x + dx4[d], ny = y + dy4[d];
        if (nx < 0 || ny < 0 || nx >= w || ny >= h) continue;
        int n = ny * w + nx;
        if (mask[n] && !seen[n]) { seen[n] = 1; area.push_back(n); }
      }
    }
    bool touchesBorder = minX == 0 || minY == 0 || maxX == w - 1 || maxY == h - 1;
    // the outside, the border of the remote and the specks are not keys
    if (touchesBorder || area.size() < 40 || (maxX - minX) > 200 || (maxY - minY) > 300) continue;

    // fill the holes of the area (symbols drawn on the key), so only its outer outline lights up
    const int bw = maxX - minX + 3, bh = maxY - minY + 3;
    std::vector<uint8_t> local(bw * bh, 0);
    for (int p : area) local[(p / w - minY + 1) * bw + (p % w - minX + 1)] = 1;
    std::vector<uint8_t> outside(bw * bh, 0);
    std::vector<int> queue;
    queue.push_back(0);
    outside[0] = 1;
    for (size_t i = 0; i < queue.size(); i++) {
      int x = queue[i] % bw, y = queue[i] / bw;
      for (int d = 0; d < 4; d++) {
        int nx = x + dx4[d], ny = y + dy4[d];
        if (nx < 0 || ny < 0 || nx >= bw || ny >= bh) continue;
        int n = ny * bw + nx;
        if (!local[n] && !outside[n]) { outside[n] = 1; queue.push_back(n); }
      }
    }
    for (int y = 0; y < bh; y++) {
      for (int x = 0; x < bw; x++) {
        if (!outside[y * bw + x]) shape[(minY - 1 + y) * w + (minX - 1 + x)] = 1;
      }
    }
  }

  // distance of every pixel to the outline: 1 and 2 inside the key, 1 to 3 outside
  std::vector<int8_t> level(w * h, 0);   // >0 inside ring, <0 outside halo
  auto at = [&](int x, int y) -> int { return (x < 0 || y < 0 || x >= w || y >= h) ? 0 : shape[y * w + x]; };
  for (int y = 0; y < h; y++) {
    for (int x = 0; x < w; x++) {
      bool inside = shape[y * w + x];
      // smallest distance to a pixel of the other side, looking up to 3 pixels away (square neighbourhood)
      int best = 99;
      for (int oy = -3; oy <= 3; oy++) {
        for (int ox = -3; ox <= 3; ox++) {
          if (at(x + ox, y + oy) != (inside ? 1 : 0) && (ox || oy)) {
            int dist = std::max(abs(ox), abs(oy));
            if (dist < best) best = dist;
          }
        }
      }
      if (inside && best <= 2) level[y * w + x] = (int8_t)best;
      else if (!inside && best <= 3) level[y * w + x] = (int8_t)-best;
    }
  }

  SDL_Surface* glow = SDL_CreateRGBSurfaceWithFormat(0, w, h, 32, SDL_PIXELFORMAT_RGBA32);
  if (glow == NULL) return NULL;
  SDL_FillRect(glow, NULL, 0);
  const Uint8 alphaInside[3] = {0, 255, 210};
  const Uint8 alphaOutside[4] = {0, 170, 90, 40};
  for (int y = 0; y < h; y++) {
    for (int x = 0; x < w; x++) {
      int l = level[y * w + x];
      if (l == 0) continue;
      Uint8 alpha = l > 0 ? alphaInside[l] : alphaOutside[-l];
      *(Uint32*)((Uint8*)glow->pixels + y * glow->pitch + x * 4) = l > 0 ? SDL_MapRGBA(glow->format, 110, 175, 255, alpha)   // lit edge of the key, whiter
                                                                                          : SDL_MapRGBA(glow->format, 0, 100, 255, alpha);  // halo, blue LED
    }
  }
  SDL_Texture* texture = SDL_CreateTextureFromSurface(renderer, glow);
  SDL_FreeSurface(glow);
  if (texture != NULL) SDL_SetTextureBlendMode(texture, SDL_BLENDMODE_BLEND);
  return texture;
}

// Draws the keypad with the lit outline of its keys
static void render() {
  if (renderer == NULL) return;
  SDL_RenderCopy(renderer, keypadTexture, NULL, NULL);
  if (backlightLevel > 0 && glowTexture != NULL) {
    SDL_SetTextureAlphaMod(glowTexture, (Uint8)backlightLevel);
    SDL_RenderCopy(renderer, glowTexture, NULL, NULL);
  }
  SDL_RenderPresent(renderer);
}

// lights the outline of the physical keys: the backlight of the keyboard (level 0 to 255)
void keypad_gui_showBacklight(int level) {
  backlightLevel = level;
  render();
}

// the events of the window (mouse, close) are handled when they are received
void keypad_gui_pumpEvents(void) {
  SDL_PumpEvents();
}

// https://wrfranklin.org/Research/Short_Notes/pnpoly.html
static int pnpoly(int nvert, float *vertx, float *verty, float testx, float testy)
{
  int i, j, c = 0;
  for (i = 0, j = nvert-1; i < nvert; j = i++) {
    if ( ((verty[i]>testy) != (verty[j]>testy)) &&
	 (testx < (vertx[j]-vertx[i]) * (testy-verty[i]) / (verty[j]-verty[i]) + vertx[i]) )
       c = !c;
  }
  return c;
}

static int event_filter(void* userdata, SDL_Event* event) {
  // Capture all window close events, and quit requests like Ctrl+C
  if (event->type == SDL_QUIT ||
      (event->type == SDL_WINDOWEVENT && event->window.event == SDL_WINDOWEVENT_CLOSE)) {
    fflush(stdout);
    // not exit(): its cleanup of the streams can block, because the thread reading the console holds stdin
    _Exit(0);
  }

  if (event->type == SDL_MOUSEBUTTONDOWN || event->type == SDL_MOUSEBUTTONUP) {
    SDL_MouseButtonEvent* mouse = &event->button;
    for (auto const &key : keys) {
      // Check if the mouse event is inside one of the key polygons
      if (pnpoly(key.num_vert, key.vertx, key.verty, mouse->x, mouse->y)) {
        KeyEvent keyEvent;
        keyEvent.keyChar = key.key;
        keyEvent.keyCode = key.id;
        keyEvent.keyState = event->type == SDL_MOUSEBUTTONDOWN ? PRESSED_SIMULATOR : RELEASED_SIMULATOR;
        keyEventsQueue.push(keyEvent);
        break;
      }
    }
  }
  // every event is handled here: nothing has to wait in the queue
  return 0;
}

SDL_Window* keypad_gui_setup() {
  SDL_Surface* loaded = IMG_Load("./hardware/windows_linux/keypad_gui/buttons.png");
  if (loaded == NULL) {
    printf("Unable to load image! SDL_image Error: %s\n", IMG_GetError());
    return NULL;
  }
  SDL_Surface* picture = SDL_ConvertSurfaceFormat(loaded, SDL_PIXELFORMAT_ARGB8888, 0);
  SDL_FreeSurface(loaded);

  window = SDL_CreateWindow("OMOTE simulator", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, picture->w, picture->h, 0);
  renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_SOFTWARE);
  keypadTexture = SDL_CreateTextureFromSurface(renderer, picture);
  glowTexture = buildGlowTexture(renderer, picture);
  SDL_FreeSurface(picture);

  keys = loadKeypadMap();
  SDL_SetEventFilter(event_filter, NULL);
  render();
  return window;
}
