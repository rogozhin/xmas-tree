#ifndef NYT_LED_MATRIX_hpp
#define NYT_LED_MATRIX_hpp

#include "led_settings.h"

static uint8_t ledAngles[8][8] = {
  {31, 38, 46, 57, 70, 80, 89, 96},
  {24, 31, 41, 55, 72, 86, 96, 102},
  {15, 21, 31, 50, 77, 96, 106, 111},
  {5, 7, 12, 31, 96, 114, 119, 122},
  {249, 247, 242, 223, 159, 141, 136, 133},
  {239, 233, 223, 204, 178, 159, 149, 144},
  {230, 223, 213, 199, 183, 169, 159, 153},
  {223, 216, 208, 197, 185, 175, 166, 159}
};

inline uint16_t *getMatrixLeds(uint8_t x, uint8_t y, uint8_t z) {
  if (x == 0) {
    if (y == 1) {
      if (z == 0) {
        static uint16_t a[] = {1, 29}; return a;
      }
    }
    if (y == 3) {
      if (z == 1) {
        static uint16_t a[] = {1, 37}; return a;
      }
    }
    if (y == 4) {
      if (z == 1) {
        static uint16_t a[] = {3, 38, 39, 40}; return a;
      }
      if (z == 4) {
        static uint16_t a[] = {1, 121}; return a;
      }
    }
    if (y == 5) {
      if (z == 1) {
        static uint16_t a[] = {1, 42}; return a;
      }
      if (z == 4) {
        static uint16_t a[] = {1, 122}; return a;
      }
    }
    if (y == 6) {
      if (z == 0) {
        static uint16_t a[] = {2, 50, 51}; return a;
      }
    }
  }
  if (x == 1) {
    if (y == 1) {
      if (z == 0) {
        static uint16_t a[] = {1, 28}; return a;
      }
    }
    if (y == 2) {
      if (z == 0) {
        static uint16_t a[] = {1, 27}; return a;
      }
      if (z == 1) {
        static uint16_t a[] = {1, 26}; return a;
      }
      if (z == 2) {
        static uint16_t a[] = {1, 95}; return a;
      }
    }
    if (y == 3) {
      if (z == 3) {
        static uint16_t a[] = {1, 112}; return a;
      }
    }
    if (y == 4) {
      if (z == 1) {
        static uint16_t a[] = {1, 41}; return a;
      }
      if (z == 2) {
        static uint16_t a[] = {1, 88}; return a;
      }
      if (z == 4) {
        static uint16_t a[] = {2, 118, 119}; return a;
      }
      if (z == 5) {
        static uint16_t a[] = {1, 167}; return a;
      }
    }
    if (y == 5) {
      if (z == 4) {
        static uint16_t a[] = {1, 123}; return a;
      }
      if (z == 5) {
        static uint16_t a[] = {2, 165, 166}; return a;
      }
    }
    if (y == 6) {
      if (z == 2) {
        static uint16_t a[] = {1, 85}; return a;
      }
      if (z == 10) {
        static uint16_t a[] = {1, 301}; return a;
      }
    }
    if (y == 7) {
      if (z == 0) {
        static uint16_t a[] = {3, 53, 54, 55}; return a;
      }
    }
  }
  if (x == 2) {
    if (y == 0) {
      if (z == 1) {
        static uint16_t a[] = {1, 25}; return a;
      }
    }
    if (y == 1) {
      if (z == 0) {
        static uint16_t a[] = {2, 21, 22}; return a;
      }
      if (z == 2) {
        static uint16_t a[] = {2, 96, 97}; return a;
      }
    }
    if (y == 2) {
      if (z == 2) {
        static uint16_t a[] = {1, 94}; return a;
      }
      if (z == 3) {
        static uint16_t a[] = {1, 109}; return a;
      }
      if (z == 8) {
        static uint16_t a[] = {1, 270}; return a;
      }
      if (z == 9) {
        static uint16_t a[] = {1, 275}; return a;
      }
    }
    if (y == 3) {
      if (z == 3) {
        static uint16_t a[] = {2, 110, 111}; return a;
      }
      if (z == 5) {
        static uint16_t a[] = {2, 170, 171}; return a;
      }
      if (z == 8) {
        static uint16_t a[] = {1, 269}; return a;
      }
    }
    if (y == 4) {
      if (z == 3) {
        static uint16_t a[] = {2, 89, 90}; return a;
      }
      if (z == 5) {
        static uint16_t a[] = {1, 120}; return a;
      }
    }
    if (y == 5) {
      if (z == 4) {
        static uint16_t a[] = {2, 124, 125}; return a;
      }
      if (z == 5) {
        static uint16_t a[] = {2, 163, 164}; return a;
      }
      if (z == 6) {
        static uint16_t a[] = {1, 211}; return a;
      }
      if (z == 12) {
        static uint16_t a[] = {1, 349}; return a;
      }
    }
    if (y == 6) {
      if (z == 2) {
        static uint16_t a[] = {2, 86, 87}; return a;
      }
      if (z == 6) {
        static uint16_t a[] = {1, 219}; return a;
      }
      if (z == 7) {
        static uint16_t a[] = {1, 220}; return a;
      }
    }
    if (y == 7) {
      if (z == 2) {
        static uint16_t a[] = {1, 81}; return a;
      }
      if (z == 5) {
        static uint16_t a[] = {2, 155, 156}; return a;
      }
    }
  }
  if (x == 3) {
    if (y == 0) {
      if (z == 3) {
        static uint16_t a[] = {1, 108}; return a;
      }
    }
    if (y == 1) {
      if (z == 0) {
        static uint16_t a[] = {1, 19}; return a;
      }
    }
    if (y == 2) {
      if (z == 2) {
        static uint16_t a[] = {2, 98, 99}; return a;
      }
      if (z == 5) {
        static uint16_t a[] = {2, 172, 174}; return a;
      }
      if (z == 6) {
        static uint16_t a[] = {2, 199, 201}; return a;
      }
      if (z == 13) {
        static uint16_t a[] = {1, 343}; return a;
      }
      if (z == 15) {
        static uint16_t a[] = {1, 368}; return a;
      }
    }
    if (y == 3) {
      if (z == 2) {
        static uint16_t a[] = {1, 93}; return a;
      }
      if (z == 4) {
        static uint16_t a[] = {2, 114, 115}; return a;
      }
      if (z == 8) {
        static uint16_t a[] = {2, 268, 271}; return a;
      }
      if (z == 10) {
        static uint16_t a[] = {5, 320, 321, 322, 323, 324}; return a;
      }
      if (z == 12) {
        static uint16_t a[] = {3, 344, 345, 346}; return a;
      }
      if (z == 15) {
        static uint16_t a[] = {3, 367, 369, 370}; return a;
      }
    }
    if (y == 4) {
      if (z == 1) {
        static uint16_t a[] = {2, 33, 36}; return a;
      }
      if (z == 2) {
        static uint16_t a[] = {1, 84}; return a;
      }
      if (z == 3) {
        static uint16_t a[] = {3, 91, 116, 117}; return a;
      }
      if (z == 8) {
        static uint16_t a[] = {1, 267}; return a;
      }
      if (z == 9) {
        static uint16_t a[] = {1, 264}; return a;
      }
      if (z == 12) {
        static uint16_t a[] = {2, 347, 348}; return a;
      }
      if (z == 15) {
        static uint16_t a[] = {2, 371, 372}; return a;
      }
    }
    if (y == 5) {
      if (z == 2) {
        static uint16_t a[] = {1, 83}; return a;
      }
      if (z == 5) {
        static uint16_t a[] = {1, 159}; return a;
      }
      if (z == 9) {
        static uint16_t a[] = {1, 263}; return a;
      }
      if (z == 12) {
        static uint16_t a[] = {1, 350}; return a;
      }
      if (z == 15) {
        static uint16_t a[] = {2, 373, 374}; return a;
      }
    }
    if (y == 6) {
      if (z == 2) {
        static uint16_t a[] = {1, 82}; return a;
      }
      if (z == 5) {
        static uint16_t a[] = {2, 157, 158}; return a;
      }
      if (z == 9) {
        static uint16_t a[] = {1, 302}; return a;
      }
    }
    if (y == 7) {
      if (z == 2) {
        static uint16_t a[] = {1, 79}; return a;
      }
    }
  }
  if (x == 4) {
    if (y == 0) {
      if (z == 0) {
        static uint16_t a[] = {1, 15}; return a;
      }
      if (z == 3) {
        static uint16_t a[] = {2, 104, 105}; return a;
      }
      if (z == 5) {
        static uint16_t a[] = {1, 179}; return a;
      }
      if (z == 6) {
        static uint16_t a[] = {1, 198}; return a;
      }
      if (z == 10) {
        static uint16_t a[] = {2, 288, 289}; return a;
      }
    }
    if (y == 1) {
      if (z == 3) {
        static uint16_t a[] = {1, 106}; return a;
      }
      if (z == 4) {
        static uint16_t a[] = {1, 178}; return a;
      }
      if (z == 9) {
        static uint16_t a[] = {1, 276}; return a;
      }
      if (z == 10) {
        static uint16_t a[] = {1, 291}; return a;
      }
    }
    if (y == 2) {
      if (z == 1) {
        static uint16_t a[] = {2, 12, 13}; return a;
      }
      if (z == 8) {
        static uint16_t a[] = {1, 274}; return a;
      }
      if (z == 9) {
        static uint16_t a[] = {1, 277}; return a;
      }
      if (z == 10) {
        static uint16_t a[] = {2, 292, 293}; return a;
      }
      if (z == 11) {
        static uint16_t a[] = {3, 316, 317, 318}; return a;
      }
      if (z == 15) {
        static uint16_t a[] = {1, 366}; return a;
      }
    }
    if (y == 3) {
      if (z == 0) {
        static uint16_t a[] = {2, 7, 8}; return a;
      }
      if (z == 8) {
        static uint16_t a[] = {3, 242, 266, 272}; return a;
      }
      if (z == 12) {
        static uint16_t a[] = {2, 339, 340}; return a;
      }
      if (z == 14) {
        static uint16_t a[] = {2, 357, 358}; return a;
      }
    }
    if (y == 4) {
      if (z == 2) {
        static uint16_t a[] = {1, 92}; return a;
      }
      if (z == 5) {
        static uint16_t a[] = {1, 160}; return a;
      }
      if (z == 6) {
        static uint16_t a[] = {4, 200, 203, 214, 216}; return a;
      }
      if (z == 7) {
        static uint16_t a[] = {1, 389}; return a;
      }
      if (z == 8) {
        static uint16_t a[] = {1, 273}; return a;
      }
      if (z == 9) {
        static uint16_t a[] = {1, 265}; return a;
      }
      if (z == 10) {
        static uint16_t a[] = {1, 325}; return a;
      }
      if (z == 11) {
        static uint16_t a[] = {1, 379}; return a;
      }
      if (z == 12) {
        static uint16_t a[] = {2, 341, 353}; return a;
      }
      if (z == 13) {
        static uint16_t a[] = {2, 356, 377}; return a;
      }
      if (z == 14) {
        static uint16_t a[] = {1, 376}; return a;
      }
      if (z == 15) {
        static uint16_t a[] = {1, 375}; return a;
      }
    }
    if (y == 5) {
      if (z == 0) {
        static uint16_t a[] = {1, 62}; return a;
      }
      if (z == 6) {
        static uint16_t a[] = {3, 215, 217, 228}; return a;
      }
      if (z == 8) {
        static uint16_t a[] = {2, 261, 262}; return a;
      }
      if (z == 12) {
        static uint16_t a[] = {2, 351, 352}; return a;
      }
    }
    if (y == 6) {
      if (z == 0) {
        static uint16_t a[] = {1, 63}; return a;
      }
      if (z == 3) {
        static uint16_t a[] = {2, 131, 132}; return a;
      }
      if (z == 5) {
        static uint16_t a[] = {1, 150}; return a;
      }
      if (z == 6) {
        static uint16_t a[] = {1, 227}; return a;
      }
      if (z == 7) {
        static uint16_t a[] = {2, 385, 386}; return a;
      }
      if (z == 9) {
        static uint16_t a[] = {1, 303}; return a;
      }
    }
    if (y == 7) {
      if (z == 5) {
        static uint16_t a[] = {2, 148, 149}; return a;
      }
    }
    if (y == 8) {
      if (z == 3) {
        static uint16_t a[] = {1, 130}; return a;
      }
    }
  }
  if (x == 5) {
    if (y == 1) {
      if (z == 1) {
        static uint16_t a[] = {1, 3}; return a;
      }
      if (z == 2) {
        static uint16_t a[] = {1, 100}; return a;
      }
      if (z == 5) {
        static uint16_t a[] = {4, 182, 183, 184, 194}; return a;
      }
      if (z == 8) {
        static uint16_t a[] = {1, 278}; return a;
      }
      if (z == 10) {
        static uint16_t a[] = {1, 290}; return a;
      }
    }
    if (y == 2) {
      if (z == 0) {
        static uint16_t a[] = {3, 4, 6, 10}; return a;
      }
      if (z == 1) {
        static uint16_t a[] = {1, 5}; return a;
      }
      if (z == 5) {
        static uint16_t a[] = {3, 191, 192, 193}; return a;
      }
      if (z == 9) {
        static uint16_t a[] = {1, 251}; return a;
      }
      if (z == 10) {
        static uint16_t a[] = {1, 315}; return a;
      }
    }
    if (y == 3) {
      if (z == 3) {
        static uint16_t a[] = {1, 76}; return a;
      }
      if (z == 6) {
        static uint16_t a[] = {1, 231}; return a;
      }
      if (z == 8) {
        static uint16_t a[] = {1, 245}; return a;
      }
      if (z == 10) {
        static uint16_t a[] = {1, 326}; return a;
      }
      if (z == 11) {
        static uint16_t a[] = {1, 338}; return a;
      }
      if (z == 12) {
        static uint16_t a[] = {2, 333, 334}; return a;
      }
      if (z == 14) {
        static uint16_t a[] = {3, 359, 360, 361}; return a;
      }
      if (z == 15) {
        static uint16_t a[] = {4, 362, 363, 364, 365}; return a;
      }
    }
    if (y == 4) {
      if (z == 6) {
        static uint16_t a[] = {1, 229}; return a;
      }
      if (z == 7) {
        static uint16_t a[] = {1, 258}; return a;
      }
      if (z == 8) {
        static uint16_t a[] = {2, 260, 384}; return a;
      }
      if (z == 12) {
        static uint16_t a[] = {3, 328, 330, 378}; return a;
      }
    }
    if (y == 5) {
      if (z == 8) {
        static uint16_t a[] = {3, 257, 382, 383}; return a;
      }
    }
    if (y == 6) {
      if (z == 0) {
        static uint16_t a[] = {1, 64}; return a;
      }
      if (z == 3) {
        static uint16_t a[] = {2, 78, 133}; return a;
      }
      if (z == 4) {
        static uint16_t a[] = {1, 136}; return a;
      }
      if (z == 8) {
        static uint16_t a[] = {2, 256, 259}; return a;
      }
    }
    if (y == 8) {
      if (z == 0) {
        static uint16_t a[] = {1, 65}; return a;
      }
      if (z == 4) {
        static uint16_t a[] = {2, 134, 135}; return a;
      }
    }
  }
  if (x == 6) {
    if (y == 0) {
      if (z == 0) {
        static uint16_t a[] = {1, 9}; return a;
      }
    }
    if (y == 1) {
      if (z == 9) {
        static uint16_t a[] = {1, 281}; return a;
      }
      if (z == 12) {
        static uint16_t a[] = {1, 337}; return a;
      }
    }
    if (y == 2) {
      if (z == 12) {
        static uint16_t a[] = {2, 335, 336}; return a;
      }
    }
    if (y == 3) {
      if (z == 3) {
        static uint16_t a[] = {1, 107}; return a;
      }
      if (z == 12) {
        static uint16_t a[] = {1, 329}; return a;
      }
    }
    if (y == 4) {
      if (z == 2) {
        static uint16_t a[] = {1, 75}; return a;
      }
      if (z == 8) {
        static uint16_t a[] = {1, 252}; return a;
      }
      if (z == 9) {
        static uint16_t a[] = {1, 253}; return a;
      }
      if (z == 12) {
        static uint16_t a[] = {2, 331, 332}; return a;
      }
    }
    if (y == 5) {
      if (z == 2) {
        static uint16_t a[] = {1, 77}; return a;
      }
      if (z == 5) {
        static uint16_t a[] = {1, 146}; return a;
      }
      if (z == 9) {
        static uint16_t a[] = {1, 254}; return a;
      }
      if (z == 10) {
        static uint16_t a[] = {1, 381}; return a;
      }
    }
    if (y == 6) {
      if (z == 8) {
        static uint16_t a[] = {1, 255}; return a;
      }
    }
  }
  if (x == 7) {
    if (y == 2) {
      if (z == 1) {
        static uint16_t a[] = {1, 2}; return a;
      }
      if (z == 5) {
        static uint16_t a[] = {1, 187}; return a;
      }
      if (z == 6) {
        static uint16_t a[] = {1, 189}; return a;
      }
      if (z == 9) {
        static uint16_t a[] = {1, 283}; return a;
      }
    }
    if (y == 4) {
      if (z == 5) {
        static uint16_t a[] = {1, 145}; return a;
      }
    }
    if (y == 5) {
      if (z == 2) {
        static uint16_t a[] = {1, 74}; return a;
      }
      if (z == 3) {
        static uint16_t a[] = {1, 142}; return a;
      }
      if (z == 5) {
        static uint16_t a[] = {2, 143, 144}; return a;
      }
    }
  }
  if (x == 8) {
    if (y == 3) {
      if (z == 1) {
        static uint16_t a[] = {1, 1}; return a;
      }
    }
  }

  static uint16_t a[] = {0};
  return a;
}

#endif
