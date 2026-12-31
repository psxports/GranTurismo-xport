#include "batch.h"

uint32 sub_80045958(uint32 output, uint32 path)
{
    uint32 length;
    uint32 seen = 0u;
    sint8 character;

    FUNCTION_MARKER(0x80045958, "GTMENU.EXE");
    if (!sub_80045F1C(output))
    {
        w_u32(0x8007B630u, 5u);
        return 0u;
    }
    length = gtmain_string_length(output);
    if (length != 1u)
    {
        w_u8(output + length, 47u);
        ++length;
    }
    character = r_s8(path);
    while (character)
    {
        if (gtend_path_separator(character))
        {
            if (!seen)
            {
                w_u8(output, 47u);
                length = 1u;
            }
            ++path;
        }
        else if (character == 46)
        {
            sint8 next = r_s8(path + 1u);

            if (!next)
            {
                ++path;
            }
            else if (gtend_path_separator(next))
            {
                path += 2u;
            }
            else if (next == 46)
            {
                if (!gtend_path_separator(r_s8(path + 2u)))
                {
                    break;
                }
                while ((sint32)length >= 2)
                {
                    --length;
                    if (gtend_path_separator(r_s8(output + length - 1u)))
                    {
                        break;
                    }
                }
                path += 3u;
            }
            else
            {
                goto copy_component;
            }
        }
        else
        {
copy_component:
            for (;;)
            {
                character = r_s8(path);
                if (!character)
                {
                    break;
                }
                if ((sint32)length >= 124)
                {
                    w_u32(0x8007B630u, 78u);
                    return 0u;
                }
                ++path;
                if (character == 92)
                {
                    character = 47;
                }
                w_u8(output + length, (uint8)character);
                ++length;
                if (character == 47)
                {
                    break;
                }
            }
        }
        character = r_s8(path);
        seen = 1u;
    }
    w_u8(output + length, 0u);
    w_u32(0x8007B630u, 0u);
    return output;
}

uint32 sub_80045F1C(uint32 destination)
{
    FUNCTION_MARKER(0x80045F1C, "GTMENU.EXE");
    return sub_80046C74(destination, 124);
}

uint32 sub_80046C74(uint32 destination, sint32 capacity)
{
    FUNCTION_MARKER(0x80046C74, "GTMENU.EXE");
    if (!capacity)
    {
        w_u32(0x8007B630u, 22u);
        return 0u;
    }
    if ((sint32)gtmain_string_length(0x8007B6D4u) >= capacity)
    {
        w_u32(0x8007B630u, 34u);
        return 0u;
    }
    w_u32(0x8007B630u, 0u);
    if (!destination)
    {
        destination = sub_800452F8((uint32)capacity);
        if (!destination)
        {
            w_u32(0x8007B630u, 12u);
            return 0u;
        }
    }
    return gtmain_string_copy(destination, 0x8007B6D4u);
}
