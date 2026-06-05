#include <unistd.h>
#include <iostream>
#include <map>
#include "joystick.h"

#define GAMEPAD_TYPE 1 // 1: XBOX, 0: SWITCH
#define MAX_AXES_VALUE 32768
#define MIN_AXES_VALUE -32768
using namespace std;

typedef union
{
  struct
  {
    uint8_t R1 : 1;
    uint8_t L1 : 1;
    uint8_t start : 1;
    uint8_t select : 1;
    uint8_t R2 : 1;
    uint8_t L2 : 1;
    uint8_t F1 : 1;
    uint8_t F2 : 1;
    uint8_t A : 1;
    uint8_t B : 1;
    uint8_t X : 1;
    uint8_t Y : 1;
    uint8_t up : 1;
    uint8_t right : 1;
    uint8_t down : 1;
    uint8_t left : 1;
  } components;
  uint16_t value;
} xKeySwitchUnion;

int main(int argc, char **argv)
{
  // Create an instance of Joystick
  Joystick joystick("/dev/input/js0");

  // Ensure that it was found and that we can use it
  if (!joystick.isFound())
  {
    printf("open failed.\n");
    exit(1);
  }

  xKeySwitchUnion unitree_key;
  map<string, int> AxisId =
      {
          {"LX", 0}, // Left stick axis x
          {"LY", 1}, // Left stick axis y
          {"RX", 3}, // Right stick axis x
          {"RY", 4}, // Right stick axis y
          {"LT", 2}, // Left trigger
          {"RT", 5}, // Right trigger
          {"DX", 6}, // Directional pad x
          {"DY", 7}, // Directional pad y
      };

  map<string, int> ButtonId =
      {
          {"X", 2},
          {"Y", 3},
          {"B", 1},
          {"A", 0},
          {"LB", 4},
          {"RB", 5},
          {"SELECT", 6},
          {"START", 7},
      };

  while (true)
  {

    // Attempt to sample an event from the joystick
    joystick.getState();

    unitree_key.components.R1 = joystick.button_[ButtonId["RB"]];
    unitree_key.components.L1 = joystick.button_[ButtonId["LB"]];
    unitree_key.components.start = joystick.button_[ButtonId["START"]];
    unitree_key.components.select = joystick.button_[ButtonId["SELECT"]];
// [OLD_MAP_DISABLED]     unitree_key.components.R2 = (joystick.axis_[AxisId["RT"]] > 0);
// [OLD_MAP_DISABLED]     unitree_key.components.L2 = (joystick.axis_[AxisId["LT"]] > 0);
    unitree_key.components.F1 = 0;
    unitree_key.components.F2 = 0;
    unitree_key.components.A = joystick.button_[ButtonId["A"]];
    unitree_key.components.B = joystick.button_[ButtonId["B"]];
    unitree_key.components.X = joystick.button_[ButtonId["X"]];
    unitree_key.components.Y = joystick.button_[ButtonId["Y"]];

    // ==== RUMBLEPAD_MIN_FIX_V2_BEGIN ====
    // Robust trigger + dpad detection (baseline + threshold), avoid "auto-press".
    auto get_axis = [&](const char* name)->int {
      auto it = AxisId.find(name);
      return (it == AxisId.end()) ? -1 : it->second;
    };

    const int AX_LT = get_axis("LT");
    const int AX_RT = get_axis("RT");
    const int AX_DX = (get_axis("DX") >= 0) ? get_axis("DX") : get_axis("HATX");
    const int AX_DY = (get_axis("DY") >= 0) ? get_axis("DY") : get_axis("HATY");

    static bool rp_cal = false;
    static int base_lt=0, base_rt=0, base_dx=0, base_dy=0;

    auto axis_val = [&](int idx)->int {
      if (idx < 0) return 0;
      return joystick.axis_[idx];
    };

    // RumblePad 2 often idles at ~128 (0..255), so use delta-threshold.
    const int THR_TRIG = 120;   // if still auto-press, raise to 80~120
    const int THR_DPAD = 1;    // hat is usually -1/0/1

    if (!rp_cal) {
      base_lt = axis_val(AX_LT);
      base_rt = axis_val(AX_RT);
      base_dx = axis_val(AX_DX);
      base_dy = axis_val(AX_DY);
      rp_cal = true;
    }

    auto pos_delta = [&](int idx, int base, int thr)->bool { return (axis_val(idx) - base) >  thr; };
    auto neg_delta = [&](int idx, int base, int thr)->bool { return (axis_val(idx) - base) < -thr; };

    bool l2_pressed = false;
    bool r2_pressed = false;
    if (AX_LT >= 0) l2_pressed = pos_delta(AX_LT, base_lt, THR_TRIG);
    if (AX_RT >= 0) r2_pressed = pos_delta(AX_RT, base_rt, THR_TRIG);

    unitree_key.components.L2 = l2_pressed;
    unitree_key.components.R2 = r2_pressed;

    bool up=false, down=false, left=false, right=false;
    if (AX_DX >= 0) { right = pos_delta(AX_DX, base_dx, THR_DPAD); left  = neg_delta(AX_DX, base_dx, THR_DPAD); }
    if (AX_DY >= 0) { down  = pos_delta(AX_DY, base_dy, THR_DPAD); up    = neg_delta(AX_DY, base_dy, THR_DPAD); }

    unitree_key.components.up    = up;
    unitree_key.components.down  = down;
    unitree_key.components.left  = left;
    unitree_key.components.right = right;
    // ==== RUMBLEPAD_MIN_FIX_V2_END ====

// [OLD_MAP_DISABLED]     unitree_key.components.up = (joystick.axis_[AxisId["DY"]] < 0);
// [OLD_MAP_DISABLED]     unitree_key.components.right = (joystick.axis_[AxisId["DX"]] > 0);
// [OLD_MAP_DISABLED]     unitree_key.components.down = (joystick.axis_[AxisId["DY"]] > 0);
// [OLD_MAP_DISABLED]     unitree_key.components.left = (joystick.axis_[AxisId["DX"]] < 0);

    cout << unitree_key.value << endl;

    // Restrict rate
    usleep(10000);
  }
  return 0;
};
