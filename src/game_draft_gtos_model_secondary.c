#include "batch.h"
#include "psx_gte.h"

static void secondary_link(uint32 bucket, uint32 first, uint32 last)
{
    uint32 old = r_u8(bucket) | ((uint32)r_u8(bucket + 1u) << 8u) | ((uint32)r_u8(bucket + 2u) << 16u);
    w_u8(bucket, first);
    w_u8(bucket + 1u, first >> 8u);
    w_u8(bucket + 2u, first >> 16u);
    w_u8(last, old);
    w_u8(last + 1u, old >> 8u);
    w_u8(last + 2u, old >> 16u);
}

static void secondary_load_vertex(uint32 address)
{
    gte_lwc2(0u, r_u32(address));
    gte_lwc2(1u, r_u32(address + 4u));
}

static void secondary_controls(uint32 context, uint32 offset, uint32 reg, uint32 count)
{
    uint32 i;
    for (i = 0u; i < count; ++i)
        gte_ctc2(r_u32(context + offset + 4u * i), reg + i);
}

static void secondary_restore(uint32 context)
{
    gte_ctc2(r_u16(context + 34u), 27u);
    gte_ctc2(r_u32(context + 36u), 28u);
    secondary_controls(context, 12u, 21u, 3u);
    secondary_controls(context, 84u, 5u, 3u);
    secondary_controls(context, 96u, 0u, 5u);
}

/* GTOS.EXE:80038680 clips flat polygons against the five camera planes */
uint32 gtos_model_clip_flat(uint32 context)
{
    uint32 vertex = context + 324u, list = context + 204u;
    uint32 packet = r_u32(context + 172u), mask_all = 0xFFFFFFFFu, mask_any = 0u;
    sint32 count = (sint16)r_u16(context + 184u);
    uint32 near_z = r_u16(context + 8u), plane, success = 0u;
    secondary_load_vertex(vertex);
    xport_gte_execute(0x180001u);
    secondary_controls(context, 116u, 8u, 5u);
    secondary_controls(context, 136u, 16u, 5u);
    w_u32(context + 192u, list);
    w_u32(context + 196u, context + 264u);
    w_u32(context + 200u, vertex + ((uint32)count << 5u));
    w_u32(context + 176u, packet);
    w_u32(context + 180u, packet);
    while (count != 0)
    {
        uint32 x = xport_gte_read_data(9u), y = xport_gte_read_data(10u), z = xport_gte_read_data(11u);
        uint32 screen = xport_gte_read_data(14u), a, b, c, d, mask;
        w_u32(vertex + 8u, screen);
        w_u32(list, vertex);
        list += 4u;
        xport_gte_execute(0x4BE012u);
        w_u16(vertex, x);
        w_u16(vertex + 2u, y);
        w_u16(vertex + 4u, z);
        secondary_load_vertex(vertex);
        a = xport_gte_read_data(9u);
        b = xport_gte_read_data(10u);
        z -= near_z;
        xport_gte_execute(0x4C6012u);
        mask = z >> 31u;
        w_u16(vertex + 20u, z);
        w_u16(vertex + 22u, a);
        w_u16(vertex + 24u, b);
        if ((sint32)a < 0)
            mask |= 2u;
        if ((sint32)b < 0)
            mask |= 4u;
        c = xport_gte_read_data(9u);
        d = xport_gte_read_data(10u);
        secondary_load_vertex(vertex + 32u);
        --count;
        xport_gte_execute(0x180001u);
        w_u16(vertex + 26u, c);
        w_u16(vertex + 28u, d);
        if ((sint32)c < 0)
            mask |= 8u;
        if ((sint32)d < 0)
            mask |= 16u;
        w_u16(vertex + 30u, mask);
        mask_any |= mask;
        mask_all &= mask;
        vertex += 32u;
    }
    w_u16(context + 186u, mask_any);
    if (mask_all != 0u)
        return 0u;
    gte_ctc2(1u, 27u);
    gte_ctc2(0u, 28u);
    gte_ctc2(0u, 5u);
    gte_ctc2(0u, 6u);
    gte_ctc2(0u, 7u);
    gte_ctc2(4096u, 0u);
    gte_ctc2(0u, 1u);
    gte_ctc2(4096u, 2u);
    gte_ctc2(0u, 3u);
    gte_ctc2(4096u, 4u);
    for (plane = 0u; plane < 5u && mask_any != 0u; ++plane)
    {
        uint32 bit = 1u << plane, input, output, base;
        if (!(mask_any & bit))
            continue;
        mask_any -= mask_any & bit;
        input = r_u32(context + 192u);
        output = r_u32(context + 196u);
        base = output;
        count = (sint16)r_u16(context + 184u);
        w_u32(context + 192u, output);
        w_u32(context + 196u, input);
        w_u32(input + ((uint32)count << 2u), r_u32(input));
        w_u16(context + 188u, 2u);
        while (count != 0)
        {
            uint32 inside = r_u32(input), outside = r_u32(input + 4u);
            uint32 a = r_u16(inside + 30u) & bit, b = r_u16(outside + 30u) & bit;
            if (a == 0u)
            {
                w_u32(output, inside);
                output += 4u;
            }
            --count;
            if (a != b)
            {
                sint32 allowance = (sint16)r_u16(context + 188u) - 1;
                if (a != 0u)
                {
                    uint32 swap = inside;
                    inside = outside;
                    outside = swap;
                }
                if (allowance != -1)
                {
                    sint32 distance, difference;
                    w_u16(context + 188u, allowance);
                    distance = (sint16)r_u16(inside + 20u + 2u * plane);
                    difference = distance - (sint16)r_u16(outside + 20u + 2u * plane);
                    if (distance != 0)
                    {
                        uint32 fraction, new_vertex, x, y, z, p, q, r, s, flags;
                        gte_ctc2((uint32)distance, 26u);
                        gte_ctc2((uint32)difference, 4u);
                        gte_lwc2(0u, 0u);
                        gte_lwc2(1u, 4096u);
                        xport_gte_execute(0x180001u);
                        gte_ctc2(r_u32(inside), 8u);
                        gte_ctc2(r_u32(outside), 10u);
                        gte_ctc2((r_u32(inside) & 0xFFFF0000u) | (r_u32(outside) & 0xFFFFu), 9u);
                        gte_ctc2(r_u32(inside + 4u), 11u);
                        gte_ctc2(r_u32(outside + 4u), 12u);
                        fraction = (uint32)((sint32)xport_gte_read_data(24u) >> 4);
                        gte_ctc2(r_u16(context + 32u), 26u);
                        gte_lwc2(2u, (4096u - fraction) & 0xFFFFu);
                        gte_lwc2(3u, fraction);
                        new_vertex = r_u32(context + 200u);
                        output += 4u;
                        xport_gte_execute(0x4AE012u);
                        w_u32(context + 200u, new_vertex + 32u);
                        x = xport_gte_read_data(9u);
                        y = xport_gte_read_data(10u);
                        z = xport_gte_read_data(11u);
                        w_u16(new_vertex, x);
                        if (plane == 0u)
                            z = r_u16(context + 8u);
                        w_u16(new_vertex + 2u, y);
                        w_u16(new_vertex + 4u, z);
                        gte_ctc2(4096u, 4u);
                        secondary_load_vertex(new_vertex);
                        xport_gte_execute(0x180001u);
                        secondary_controls(context, 116u, 8u, 5u);
                        gte_ctc2(r_u32(context + 136u), 16u);
                        w_u32(new_vertex + 8u, xport_gte_read_data(14u));
                        gte_ctc2(r_u32(context + 140u), 17u);
                        xport_gte_execute(0x4A6012u);
                        secondary_controls(context, 144u, 18u, 3u);
                        p = xport_gte_read_data(9u);
                        q = xport_gte_read_data(10u);
                        w_u32(output - 4u, new_vertex);
                        xport_gte_execute(0x4C6012u);
                        flags = (sint32)p < 0 ? 2u : 0u;
                        w_u16(new_vertex + 22u, p);
                        w_u16(new_vertex + 24u, q);
                        if ((sint32)q < 0)
                            flags |= 4u;
                        r = xport_gte_read_data(9u);
                        s = xport_gte_read_data(10u);
                        w_u16(new_vertex + 26u, r);
                        w_u16(new_vertex + 28u, s);
                        if ((sint32)r < 0)
                            flags |= 8u;
                        if ((sint32)s < 0)
                            flags |= 16u;
                        w_u16(new_vertex + 30u, flags);
                    }
                }
            }
            input += 4u;
        }
        count = (sint32)(output - base) >> 2;
        w_u16(context + 184u, count);
        if (count < 3)
        {
            secondary_restore(context);
            return 0u;
        }
    }
    {
        uint32 left = r_u32(context + 192u), right = left + 4u * (uint32)((sint16)r_u16(context + 184u) - 1);
        uint32 a = r_u32(left), b = r_u32(right), last = 0u;
        uint32 color = r_u32(context + 156u) | 0x08000000u;
        left += 4u;
        right -= 4u;
        packet = r_u32(context + 172u);
        while (left < right)
        {
            w_u8(packet, packet + 24u);
            w_u8(packet + 1u, (packet + 24u) >> 8u);
            w_u8(packet + 2u, (packet + 24u) >> 16u);
            w_u8(packet + 3u, 5u);
            w_u32(packet + 8u, r_u32(a + 8u));
            w_u32(packet + 16u, r_u32(b + 8u));
            a = r_u32(left);
            left += 4u;
            b = r_u32(right);
            right -= 4u;
            last = packet;
            w_u32(packet + 12u, r_u32(a + 8u));
            w_u32(packet + 4u, color);
            w_u32(packet + 20u, r_u32(b + 8u));
            packet += 24u;
        }
        w_u32(context + 180u, packet);
        if (left == right)
        {
            uint32 middle = r_u32(left);
            w_u32(packet + 8u, r_u32(a + 8u));
            w_u32(packet + 16u, r_u32(b + 8u));
            w_u32(packet, 0x04000000u);
            w_u32(packet + 4u, color & 0xF7FFFFFFu);
            last = packet;
            w_u32(packet + 12u, r_u32(middle + 8u));
            w_u32(context + 180u, packet + 20u);
        }
        secondary_link(r_u32(context + 168u), r_u32(context + 172u), last);
        success = 1u;
    }
    secondary_restore(context);
    return success;
}

static void gtos_shadow_link(uint32 packet, uint32 link)
{
    uint32 old = r_masked_u32(link, 7u);
    w_masked_u32(link, packet, 7u);
    w_masked_u32(packet, old, 7u);
}

static void gtos_shadow_vertices_save(uint32 context, uint32 quad)
{
    uint32 first = context + (quad ? 420 : 388);
    uint32 second = context + (quad ? 388 : 356);
    w_u32(first, xport_gte_read_data(0));
    w_u32(first + 4, xport_gte_read_data(1));
    w_u32(second, xport_gte_read_data(2));
    w_u32(second + 4, xport_gte_read_data(3));
    w_u32(context + 324, xport_gte_read_data(4));
    w_u32(context + 328, xport_gte_read_data(5));
}

static sint32 gtos_shadow_area_fallback(uint32 context)
{
    sint32 cx, cy, cz, vx, vy, vz, wx, wy, wz;
    uint32 x, y, z, a, b, c, restore0, restore2, restore4;
    cx = r_s16(context + 56);
    cy = r_s16(context + 58);
    cz = r_s16(context + 60);
    vx = r_s16(context + 356);
    vy = r_s16(context + 358);
    gte_ctc2(vx - cx, 0);
    vz = r_s16(context + 360);
    gte_ctc2(vy - cy, 2);
    wx = r_s16(context + 388);
    gte_ctc2(vz - cz, 4);
    wy = r_s16(context + 390);
    xport_gte_write_data(9, wx - cx);
    wz = r_s16(context + 392);
    xport_gte_write_data(10, wy - cy);
    xport_gte_write_data(11, wz - cz);
    vx = r_s16(context + 324);
    vy = r_s16(context + 326);
    xport_gte_execute(0x170000C);
    vz = r_s16(context + 328);
    x = xport_gte_read_data(25);
    y = xport_gte_read_data(26);
    z = xport_gte_read_data(27);
    xport_gte_write_data(9, vx - cx);
    xport_gte_write_data(10, vy - cy);
    xport_gte_write_data(11, vz - cz);
    gte_ctc2((x & 4095) | ((y & 4095) << 16), 16);
    a = (sint32)x >> 12;
    b = (sint32)y >> 12;
    gte_ctc2((z & 4095) | ((a & 4095) << 16), 17);
    c = (sint32)z >> 12;
    gte_ctc2((b & 4095) | ((c & 4095) << 16), 18);
    a = (sint32)a >> 12;
    b = (sint32)b >> 12;
    c = (sint32)c >> 12;
    gte_ctc2((a & 65535) | (b << 16), 19);
    gte_ctc2(c, 20);
    restore0 = r_u32(context + 96);
    restore2 = r_u32(context + 104);
    xport_gte_execute(0x45E012);
    restore4 = r_u32(context + 112);
    gte_ctc2(restore0, 0);
    gte_ctc2(restore2, 2);
    gte_ctc2(restore4, 4);
    x = xport_gte_read_data(25);
    y = xport_gte_read_data(26);
    z = xport_gte_read_data(27);
    return z + (uint32)((sint32)(y + ((sint32)x >> 12)) >> 12);
}

static sint32 gtos_shadow_screen_span(uint32 context, uint32 quad, uint32 *flags)
{
    sint32 first, second, third, fourth, minimum, maximum, extent;
    first = r_s16(context + 332);
    second = r_s16(context + 364);
    if (!quad)
        third = r_s16(context + 396);
    minimum = first < second ? first : second;
    maximum = first < second ? second : first;
    if (quad)
        third = r_s16(context + 396);
    if (third < minimum)
        minimum = third;
    if (maximum < third)
        maximum = third;
    if (quad)
    {
        fourth = r_s16(context + 428);
        if (fourth < minimum)
            minimum = fourth;
        if (maximum < fourth)
            maximum = fourth;
    }
    extent = r_s16(context + 4);
    if (maximum <= 0 || minimum >= extent)
        return 0;
    *flags |= 1023 - (maximum - minimum);
    first = r_s16(context + 334);
    second = r_s16(context + 366);
    if (!quad)
        third = r_s16(context + 398);
    minimum = first < second ? first : second;
    maximum = first < second ? second : first;
    if (quad)
        third = r_s16(context + 398);
    if (third < minimum)
        minimum = third;
    if (maximum < third)
        maximum = third;
    if (quad)
    {
        fourth = r_s16(context + 430);
        if (fourth < minimum)
            minimum = fourth;
        if (maximum < fourth)
            maximum = fourth;
    }
    extent = r_s16(context + 6);
    if (maximum <= 0 || minimum >= extent)
        return 0;
    *flags |= 511 - (maximum - minimum);
    return 1;
}

uint32 sub_8002D91C(uint32 context, uint32 mesh)
{
    uint32 x, y, z, cx, cy, cz, ax, ay, az, a, b, low_z, high_z, index, point;
    uint32 bounds, records, packet, count, words[6], next[6], ordering, shift, flags;
    uint32 area, first_area, link, near_depth, kind, quad, clipped, stride, result;
    sint32 exponent, minimum, difference, delta_shift, depth, z1, z2;
    FUNCTION_MARKER(0x8002D91C, "GTOS.EXE");
    x = r_u32(context + 864);
    cx = r_u32(context + 44);
    y = r_u32(context + 868);
    z = r_u32(context + 872);
    cy = r_u32(context + 48);
    cz = r_u32(context + 52);
    x -= cx;
    y -= cy;
    z -= cz;
    w_u32(context + 268, x);
    w_u32(context + 272, y);
    w_u32(context + 276, z);
    ax = (sint32)x < 0 ? 0 - x : x;
    ay = (sint32)y < 0 ? 0 - y : y;
    az = (sint32)z < 0 ? 0 - z : z;
    xport_gte_write_data(30, ax | ay | az);
    exponent = 31 - xport_gte_read_data(31);
    minimum = r_u16(mesh + 4);
    if (exponent < minimum)
        exponent = minimum;
    difference = exponent - minimum;
    delta_shift = exponent - 12;
    if (delta_shift < 0)
        delta_shift = 0;
    x = (sint32)x >> (delta_shift & 31);
    y = (sint32)y >> (delta_shift & 31);
    z = (sint32)z >> (delta_shift & 31);
    w_u16(context + 40, delta_shift);
    w_u16(context + 42, difference);
    w_u16(context + 280, x);
    w_u16(context + 282, y);
    w_u16(context + 284, z);
    gtmain_matrix_bind_packed_negation(context + 64);
    xport_gte_write_data(0, r_u32(context + 280));
    xport_gte_write_data(1, r_u32(context + 284));
    xport_gte_execute(0x486012);
    w_u32(context + 84, xport_gte_read_data(9));
    w_u32(context + 88, xport_gte_read_data(10));
    w_u32(context + 92, xport_gte_read_data(11));
    a = r_u32(context + 84);
    b = r_u32(context + 88);
    gte_ctc2(a, 5);
    a = r_u32(context + 92);
    gte_ctc2(b, 6);
    gte_ctc2(a, 7);
    gtmain_matrix_multiply(context + 96, context + 64, context + 884);
    gtmain_matrix_scale_gte(context + 96, context + 96, 4096);
    gtmain_matrix_shift(context + 96, context + 96, difference);
    sub_80031D14(context, context + 96);
    gtmain_lighting_bind(context);
    a = r_u32(mesh + 8);
    b = r_u32(mesh + 16);
    low_z = r_s16(mesh + 12);
    high_z = r_s16(mesh + 20);
    for (index = 0; index < 8; ++index)
    {
        point = context + 184 + index * 8;
        w_u16(point, index & 1 ? b : a);
        w_u16(point + 2, (index & 2 ? b : a) >> 16);
        w_u16(point + 4, index & 4 ? high_z : low_z);
    }
    bounds = gtmain_model_bounds_classify(context, context + 184, 8);
    if (bounds & 31)
        return bounds & 31;
    gtmain_matrix_transpose(context + 248, context + 884);
    gtmain_matrix_scale_gte(context + 248, context + 248, (uint16)-4096);
    gtmain_matrix_rotate_short(context + 56, context + 248, context + 280);
    a = r_u32(context + 96);
    b = r_u32(context + 100);
    gte_ctc2(a, 0);
    a = r_u32(context + 104);
    gte_ctc2(b, 1);
    b = r_u32(context + 108);
    gte_ctc2(a, 2);
    a = r_u32(context + 112);
    gte_ctc2(b, 3);
    gte_ctc2(a, 4);
    records = r_u32(mesh + 24);
    packet = r_u32(0x8007A024);
    w_u32(context + 932, packet);
    clipped = (bounds >> 16) & 63;
    for (kind = 0; kind < 2; ++kind)
    {
        quad = kind != 0;
        stride = quad ? 32 : 24;
        count = r_u16(mesh + kind * 2);
        if (quad || clipped)
            packet = r_u32(context + 932);
        if (!count)
            continue;
        for (index = 0; index < 6; ++index)
            words[index] = r_u32(records + index * 4);
        if (!quad)
        {
            if (!clipped)
                ordering = r_u32(context + 928);
            shift = r_u16(context + 40);
        }
        do
        {
            xport_gte_write_data(0, words[quad ? 2 : 4]);
            xport_gte_write_data(1, words[quad ? 3 : 5]);
            xport_gte_write_data(2, words[quad ? 4 : 2]);
            xport_gte_write_data(3, words[quad ? 5 : 3]);
            xport_gte_write_data(4, words[0]);
            xport_gte_write_data(5, words[1]);
            if (!clipped)
                --count;
            w_u32(packet, quad ? 0x05000000 : 0x04000000);
            xport_gte_execute(0x280030);
            if (clipped)
                --count;
            for (index = 0; index < 4; ++index)
                next[index] = r_u32(records + stride + index * 4);
            if (!quad && !clipped)
            {
                xport_gte_execute(0x1400006);
                next[4] = r_u32(records + 40);
                next[5] = r_u32(records + 44);
                area = xport_gte_read_data(24);
                depth = xport_gte_read_data(17);
                w_u32(packet + 4, 0x20000000);
                if ((sint32)area < 0)
                    goto gtos_shadow_next;
                z1 = xport_gte_read_data(18);
                z2 = xport_gte_read_data(19);
                w_u32(packet + 16, xport_gte_read_data(12));
                if (depth < z1)
                    depth = z1;
                w_u32(packet + 12, xport_gte_read_data(13));
                if (depth < z2)
                    depth = z2;
                w_u32(packet + 8, xport_gte_read_data(14));
            }
            else if (!quad)
            {
                flags = xport_gte_read_control(31);
                depth = xport_gte_read_data(17);
                ordering = r_u32(context + 928);
                near_depth = r_u16(context + 8);
                xport_gte_execute(0x1400006);
                next[4] = r_u32(records + 40);
                next[5] = r_u32(records + 44);
                area = xport_gte_read_data(24);
                z1 = xport_gte_read_data(18);
                z2 = xport_gte_read_data(19);
                w_u32(packet + 16, xport_gte_read_data(12));
                if (depth < z1)
                    depth = z1;
                w_u32(packet + 12, xport_gte_read_data(13));
                if (depth < z2)
                    depth = z2;
                if (depth < (sint32)near_depth)
                    goto gtos_shadow_next;
            }
            else
            {
                if (clipped)
                    flags = xport_gte_read_control(31);
                if (clipped)
                {
                    w_u32(packet + 12, xport_gte_read_data(12));
                    w_u32(context + 364, xport_gte_read_data(12));
                    w_u32(context + 356, xport_gte_read_data(0));
                    w_u32(context + 360, xport_gte_read_data(1));
                    ordering = r_u32(context + 928);
                    near_depth = r_u16(context + 8);
                }
                xport_gte_execute(0x1400006);
                xport_gte_write_data(0, r_u32(records + 24));
                xport_gte_write_data(1, r_u32(records + 28));
                first_area = xport_gte_read_data(24);
                if (!clipped)
                    w_u32(packet + 12, xport_gte_read_data(12));
                depth = xport_gte_read_data(17);
                z1 = xport_gte_read_data(18);
                z2 = xport_gte_read_data(19);
                if (clipped)
                    shift = r_u16(context + 40);
                else
                    ordering = r_u32(context + 928);
                xport_gte_execute(0x180001);
                if (depth < z1)
                    depth = z1;
                w_u32(packet + 4, 0x28000000);
                if (depth < z2)
                    depth = z2;
                next[4] = r_u32(records + 48);
                next[5] = r_u32(records + 52);
                if (clipped)
                    flags |= xport_gte_read_control(31);
                z1 = xport_gte_read_data(19);
                if (!clipped)
                    shift = r_u16(context + 40);
                xport_gte_execute(0x1400006);
                if (depth < z1)
                    depth = z1;
                if (clipped && depth < (sint32)near_depth)
                    goto gtos_shadow_next;
                area = 0 - first_area;
            }
            depth = (sint32)((uint32)depth << (shift & 31)) >> 13;
            link = ordering + (depth >= 4096 ? 16380 : (uint32)depth << 2);
            if (quad)
                area &= xport_gte_read_data(24);
            if (!clipped)
            {
                if (quad)
                {
                    w_u32(packet + 20, xport_gte_read_data(12));
                    w_u32(packet + 8, xport_gte_read_data(13));
                    if ((sint32)area < 0)
                        goto gtos_shadow_next;
                    w_u32(packet + 16, xport_gte_read_data(14));
                }
                gtos_shadow_link(packet, link);
                packet += quad ? 24 : 20;
                goto gtos_shadow_next;
            }
            if ((sint32)flags < 0)
            {
                gtos_shadow_vertices_save(context, quad);
                area = gtos_shadow_area_fallback(context);
            }
            if (quad)
                w_u32(context + 396, xport_gte_read_data(12));
            else
                w_u32(packet + 8, xport_gte_read_data(14));
            if ((sint32)area < 0)
                goto gtos_shadow_next;
            if (quad)
            {
                w_u32(context + 332, xport_gte_read_data(13));
                w_u32(context + 428, xport_gte_read_data(14));
            }
            else
            {
                w_u32(context + 396, xport_gte_read_data(12));
                w_u32(context + 364, xport_gte_read_data(13));
                w_u32(context + 332, xport_gte_read_data(14));
            }
            if (!gtos_shadow_screen_span(context, quad, &flags))
                goto gtos_shadow_next;
            if (!quad)
                w_u32(packet + 4, 0x20000000);
            if ((sint32)flags >= 0)
            {
                gtos_shadow_link(packet, link);
                if (quad)
                {
                    w_u32(packet + 20, xport_gte_read_data(12));
                    w_u32(packet + 8, xport_gte_read_data(13));
                    w_u32(packet + 16, xport_gte_read_data(14));
                }
                packet += quad ? 24 : 20;
            }
            else
            {
                gtos_shadow_vertices_save(context, quad);
                if (quad)
                    w_u16(context + 184, 4);
                w_u32(context + 168, link);
                w_u32(context + 172, packet);
                if (!quad)
                    w_u16(context + 184, 3);
                w_u32(context + 156, quad ? 0x28000000 : 0x20000000);
                gtmain_polygon_clip_flat(context);
                packet = r_u32(context + 180);
                for (index = 0; index < 6; ++index)
                    next[index] = r_u32(records + stride + index * 4);
            }
        gtos_shadow_next:
            records += stride;
            for (index = 0; index < 6; ++index)
                words[index] = next[index];
        } while (count);
        w_u32(context + 932, packet);
    }
    result = r_u32(context + 932);
    w_u32(0x8007A024, result);
    return result;
}
