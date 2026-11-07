/////////////////////////////////////////////////////////////////////
//
// RCnix Library
//
// (c) 2012, Ryan A. Colyer
//
/////////////////////////////////////////////////////////////////////

#ifndef RCNIX_ANSI_H
#define RCNIX_ANSI_H

#include "../RC/RStr.h"

namespace RCnix {

#ifdef CPP11
class Ansi {
  public:

  enum AnsiParam { NORMAL=0, BOLD=1, ITALIC=3, UNDERLINE=4, INVERSE=7,
    STRIKEOUT=9, UNITALIC=23, BLACK=30, RED=31, GREEN=32, YELLOW=33, BLUE=34,
    MAGENTA=35, CYAN=36, WHITE=37, BLACKBACK=40, REDBACK=41, GREENBACK=42,
    YELLOWBACK=43, BLUEBACK=44, MAGENTABACK=45, CYANBACK=46, WHITEBACK=47 };

  protected:
  static RC::RStr ColorStr_Helper(RC::RStr str) {
    return RC::RStr("\33[")+str+"m";
  }
  template<class... T>
  static RC::RStr ColorStr_Helper(RC::RStr str, AnsiParam param1,
                                  T... ansi_params) {
    if (str.size()>0) {
      str += ";" + RC::RStr((u32)param1);
    }
    else {
      str = RC::RStr((u32)param1);
    }
    return ColorStr_Helper(str, ansi_params...);
  }

  public:
  template<class... T>
  static RC::RStr ColorStr(T... ansi_params) {
    return ColorStr_Helper("", ansi_params...);
  }

#define RC_ANSI_COLORF(Func, Color) \
  static inline RC::RStr Func(const RC::RStr& str) { \
    return ColorStr(Color) + str + NormalText(); \
  } \
  static inline RC::RStr Bold##Func(const RC::RStr& str) { \
    return ColorStr(BOLD, Color) + str + NormalText(); \
  }
  RC_ANSI_COLORF(Black, BLACK);
  RC_ANSI_COLORF(Red, RED);
  RC_ANSI_COLORF(Green, GREEN);
  RC_ANSI_COLORF(Yellow, YELLOW);
  RC_ANSI_COLORF(Blue, BLUE);
  RC_ANSI_COLORF(Magenta, MAGENTA);
  RC_ANSI_COLORF(Cyan, CYAN);
  RC_ANSI_COLORF(White, WHITE);

  static RC::RStr Normal() {
    return RC::RStr("\33[0m");
  }

  static RC::RStr NormalText() {
    return RC::RStr("\33[22;23;24;25;39m");
  }

  static RC::RStr NormalBack() {
    return RC::RStr("\33[49m");
  }

  static RC::RStr MoveUp(u32 amnt=1) {
    return RC::RStr("\33[")+RC::RStr(amnt)+"A";
  }
  static RC::RStr MoveDown(u32 amnt=1) {
    return RC::RStr("\33[")+RC::RStr(amnt)+"B";
  }
  static RC::RStr MoveLeft(u32 amnt=1) {
    return RC::RStr("\33[")+RC::RStr(amnt)+"D";
  }
  static RC::RStr MoveRight(u32 amnt=1) {
    return RC::RStr("\33[")+RC::RStr(amnt)+"C";
  }
  static RC::RStr MoveTo(u32 x, u32 y) {
    return RC::RStr("\33[")+RC::RStr(y)+";"+RC::RStr(x)+"H";
  }

  static RC::RStr SavePos() { return RC::RStr("\33[s"); }
  static RC::RStr RestorePos() { return RC::RStr("\33[u"); }

  static RC::RStr ClearScreen() { return RC::RStr("\33[2J"); }
  static RC::RStr ClearToEndScreen() { return RC::RStr("\33[0J"); }
  static RC::RStr ClearToTopScreen() { return RC::RStr("\33[1J"); }

  static RC::RStr ClearLine() { return RC::RStr("\33[2L"); }
  static RC::RStr ClearToEndLine() { return RC::RStr("\33[0L"); }
  static RC::RStr ClearToTopLine() { return RC::RStr("\33[1L"); }

  static RC::RStr HideCursor() { return RC::RStr("\33[?25l"); }
  static RC::RStr ShowCursor() { return RC::RStr("\33[?25h"); }

};
#endif // CPP11

}

#endif // RCNIX_ANSI_H

