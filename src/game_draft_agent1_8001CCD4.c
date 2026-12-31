#include "game_first2_registry.h"
#include <string.h>

/* GTMAIN.EXE:8001CCD4 */
/* Original: GTMAIN.EXE:sub_8001CCD4. */ uint32 gtmain_vector_length10(const uint8 *vector)
{
    uint32 x = (uint32)((sint32)(*(uint32 *)memcpy(&(uint32){0}, (vector), sizeof(uint32))) >> 10);
    uint32 x_squared = x * x;
    uint32 y = (uint32)((sint32)(*(uint32 *)memcpy(&(uint32){0}, (vector + 4u), sizeof(uint32))) >> 10);
    uint32 y_squared = y * y;
    uint32 z = (uint32)((sint32)(*(uint32 *)memcpy(&(uint32){0}, (vector + 8u), sizeof(uint32))) >> 10);
    return gtmain_fixed_sqrt(x_squared + y_squared + z * z, 0u);
}
