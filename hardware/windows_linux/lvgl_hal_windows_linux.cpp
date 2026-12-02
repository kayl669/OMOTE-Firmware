#include <stdlib.h>
#include <sys/time.h>
#include <lvgl.h>
#include <SDL2/SDL_thread.h>
#include "SDL2/SDL_events.h"
#include "SDL2/SDL_video.h"

#include "keypad_gui/keypad_gui.h"
#include "simulator_state.h"

/**
 * A task to measure the elapsed time for LittlevGL
 * @param data unused
 * @return never return
 */
static int tick_thread(void * data)
{
    Uint64 lastTimestamp = SDL_GetTicks64();
    Uint64 newTimestamp = 0;
    while(1) {
        // we don't use this blackbox
        // SDL_Delay(5);   /*Sleep for 5 millisecond*/
        // lv_tick_inc(5); /*Tell lvgl that 5 milliseconds were elapsed*/

        newTimestamp = SDL_GetTicks64();
        if ((newTimestamp - lastTimestamp) > 5) {
          lv_tick_inc(newTimestamp - lastTimestamp);
          lastTimestamp = newTimestamp;
        }
    }

    return 0;
}

static lv_disp_draw_buf_t draw_buf;


// the screen is drawn in the window of the remote (keypad_gui.cpp)
static void flush_cb(lv_disp_drv_t* drv, const lv_area_t* area, lv_color_t* color_p) {
  simulator_screen_update(area->x1, area->y1, area->x2, area->y2, color_p, lv_disp_flush_is_last(drv));
  lv_disp_flush_ready(drv);
}

// the mouse is the touch panel
static void mouse_read_cb(lv_indev_drv_t* drv, lv_indev_data_t* data) {
  int x, y;
  bool pressed;
  simulator_screen_getPointer(&x, &y, &pressed);
  data->point.x = x;
  data->point.y = y;
  data->state = pressed ? LV_INDEV_STATE_PR : LV_INDEV_STATE_REL;
}

// the events of the window (mouse, close) are handled when they are received
static void pump_events_cb(lv_timer_t* timer) {
  SDL_PumpEvents();
}

void init_lvgl_HAL() {
  // Workaround for sdl2 `-m32` crash
  // https://bugs.launchpad.net/ubuntu/+source/libsdl2/+bug/1775067/comments/7
  #ifndef WIN32
    setenv("DBUS_FATAL_WARNINGS", "0", 1);
  #endif

  #ifdef useTwoBuffersForlvgl
  lv_color_t * bufA = (lv_color_t *) malloc(sizeof(lv_color_t) * SDL_HOR_RES * SDL_VER_RES / 10);
  lv_color_t * bufB = (lv_color_t *) malloc(sizeof(lv_color_t) * SDL_HOR_RES * SDL_VER_RES / 10);
  lv_disp_draw_buf_init(&draw_buf, bufA, bufB, SDL_HOR_RES * SDL_VER_RES / 10);
  #else
  lv_color_t * bufA = (lv_color_t *) malloc(sizeof(lv_color_t) * SDL_HOR_RES * SDL_VER_RES / 10);
  lv_disp_draw_buf_init(&draw_buf, bufA, NULL, SDL_HOR_RES * SDL_VER_RES / 10);
  #endif

  // Initialize the display driver --------------------------------------------------------------------------
  static lv_disp_drv_t disp_drv;
  lv_disp_drv_init( &disp_drv );
  disp_drv.hor_res = SDL_HOR_RES;
  disp_drv.ver_res = SDL_VER_RES;
  disp_drv.flush_cb = flush_cb;    /*Used when `LV_VDB_SIZE != 0` in lv_conf.h (buffered drawing)*/
  disp_drv.draw_buf = &draw_buf;
  //disp_drv.disp_fill = monitor_fill;      /*Used when `LV_VDB_SIZE == 0` in lv_conf.h (unbuffered drawing)*/
  //disp_drv.disp_map = monitor_map;        /*Used when `LV_VDB_SIZE == 0` in lv_conf.h (unbuffered drawing)*/
  lv_disp_drv_register( &disp_drv );

  /* Add the mouse as input device
   * Use the 'mouse' driver which reads the PC's mouse*/
  static lv_indev_drv_t indev_drv_mouse;
  lv_indev_drv_init( &indev_drv_mouse );
  indev_drv_mouse.type = LV_INDEV_TYPE_POINTER;
  indev_drv_mouse.read_cb = mouse_read_cb;  /*This function will be called periodically (by the library) to get the mouse position and state*/
  lv_indev_drv_register( &indev_drv_mouse );

  // /* Add the keyboard as input device
  //  * did not work */
  // static lv_indev_drv_t indev_drv_keyboard;
  // lv_indev_drv_init( &indev_drv_keyboard );
  // indev_drv_keyboard.type = LV_INDEV_TYPE_KEYPAD;
  // indev_drv_keyboard.read_cb = sdl_keyboard_read;  /*This function will be called periodically (by the library) to get the keyboard events*/
  // lv_indev_t *keyboard_device = lv_indev_drv_register( &indev_drv_keyboard );
  // lv_group_t *group = lv_group_create();
  // lv_indev_set_group(keyboard_device, group);
  // lv_group_add_obj(group, lv_scr_act());
  // lv_group_add_obj(group, tabview);
  // lv_group_add_obj(group, lv_tabview_get_content(tabview));
  // lv_group_add_obj(group, tabs);
  //
  // need to be in a loop
  // printf("last key: %d\n",lv_indev_get_key(keyboard_device));

  SDL_Init(SDL_INIT_VIDEO);

  // The window of the remote: upper keys, screen, lower keys
  SDL_Window *window = keypad_gui_setup();
  lv_timer_create(pump_events_cb, 5, NULL);

  // Arrange our windows nicely: the remote and the hardware window next to it, in the middle of the display
  SDL_Rect display;
  SDL_GetDisplayBounds(0, &display);
  int windowW, windowH;
  SDL_GetWindowSize(window, &windowW, &windowH);
  const int hardwareWindowW = 340;
  int x = display.x + (display.w - (windowW + 10 + hardwareWindowW)) / 2;
  int y = display.y + (display.h - windowH) / 2 - 20;
  if (y < display.y) y = display.y;
  SDL_SetWindowPosition(window, x, y);
  SDL_RaiseWindow(window);

  // The window with the controls of the simulated hardware (battery, Wi-Fi, Bluetooth), right of the remote
  simulator_panel_start(x + windowW + 10, y);

  /* Tick init.
   * You have to call 'lv_tick_inc()' in periodically to inform lvgl about how much time were elapsed
   * Create an SDL thread to do this*/
  SDL_CreateThread(tick_thread, "tick", NULL);
}
