#pragma once
typedef enum WM_Key WM_Key;
enum WM_Key
{
  WM_Key_Null,

  //- Letters
  WM_Key_A,
  WM_Key_B,
  WM_Key_C,
  WM_Key_D,
  WM_Key_E,
  WM_Key_F,
  WM_Key_G,
  WM_Key_H,
  WM_Key_I,
  WM_Key_J,
  WM_Key_K,
  WM_Key_L,
  WM_Key_M,
  WM_Key_N,
  WM_Key_O,
  WM_Key_P,
  WM_Key_Q,
  WM_Key_R,
  WM_Key_S,
  WM_Key_T,
  WM_Key_U,
  WM_Key_V,
  WM_Key_W,
  WM_Key_X,
  WM_Key_Y,
  WM_Key_Z,

  //- Digits
  WM_Key_0,
  WM_Key_1,
  WM_Key_2,
  WM_Key_3,
  WM_Key_4,
  WM_Key_5,
  WM_Key_6,
  WM_Key_7,
  WM_Key_8,
  WM_Key_9,

  //- Function Keys
  WM_Key_F1,
  WM_Key_F2,
  WM_Key_F3,
  WM_Key_F4,
  WM_Key_F5,
  WM_Key_F6,
  WM_Key_F7,
  WM_Key_F8,
  WM_Key_F9,
  WM_Key_F10,
  WM_Key_F11,
  WM_Key_F12,

  //- Navigation & Editing
  WM_Key_Esc,
  WM_Key_Tab,
  WM_Key_CapsLock,
  WM_Key_Space,
  WM_Key_Enter,
  WM_Key_Backspace,
  WM_Key_Delete,
  WM_Key_Insert,
  WM_Key_Home,
  WM_Key_End,
  WM_Key_PageUp,
  WM_Key_PageDown,
  WM_Key_Left,
  WM_Key_Right,
  WM_Key_Up,
  WM_Key_Down,

  //- Modifiers
  WM_Key_LeftShift,
  WM_Key_RightShift,
  WM_Key_LeftCtrl,
  WM_Key_RightCtrl,
  WM_Key_LeftAlt,
  WM_Key_RightAlt,
  WM_Key_LeftSuper,
  WM_Key_RightSuper,

  //- Punctuation & Symbols
  WM_Key_Tick,
  WM_Key_Minus,
  WM_Key_Equal,
  WM_Key_LeftBracket,
  WM_Key_RightBracket,
  WM_Key_Backslash,
  WM_Key_Semicolon,
  WM_Key_Quote,
  WM_Key_Comma,
  WM_Key_Period,
  WM_Key_Slash,

  //- Mouse Buttons
  WM_Key_LeftMouseButton,
  WM_Key_MiddleMouseButton,
  WM_Key_RightMouseButton,

  WM_Key_COUNT
};
