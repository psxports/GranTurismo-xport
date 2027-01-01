#include "game_state.h"
#include "psx_gte.h"

static void primitive_screen(uint8 *packet, uint32 offset, uint32 reg)
{
    *(uint32 *)(packet + offset) = xport_gte_read_data(reg);
}

static uint32 primitive_abs(uint32 value)
{
    return (sint32)value < 0 ? 0 - value : value;
}

static uint32 depth_choose(uint32 a, uint32 b, uint32 selector)
{
    return ((sint32)a < (sint32)b == selector) ? b : a;
}

static uint32 depth_bucket(uint32 depth, uint32 shift)
{
    sint32 value = (sint32)(depth << (shift & 31)) >> 13;
    return value >= 4096 ? 4095 : (uint32)value;
}

void depth_quad_six(uint8 *packet)
{
    SPLIT_VERTEX *p = geometry_workspace.split, pool[5] = {0};
    uint32 tagged = gpu_packet_link((uintptr)packet) | 0x09000000;
    uint32 color = geometry_workspace.chain.color, clut = geometry_workspace.chain.clut, page = geometry_workspace.chain.page;
    uint32 a, b, c, d, center, ab, bc, cd, da;
    sint32 ya, yb, yc, yd, za, zb, zc, zd;
    uint32 xcenter;
    uint32 xab;
    uint32 xbc;
    uint32 xcd;
    uint32 xda;
    uint32 ycenter;
    uint32 yab;
    uint32 ybc;
    uint32 ycd;
    uint32 yda;
    ((uint32 *)packet)[0] = tagged + 40;
    ((uint32 *)packet)[10] = tagged + 80;
    ((uint32 *)packet)[20] = tagged + 120;
    ((uint32 *)packet)[30] = tagged + 160;
    ((uint32 *)packet)[40] = tagged + 200;
    ((uint32 *)packet)[50] = tagged;
    ((uint32 *)packet)[1] = color;
    ((uint32 *)packet)[11] = color;
    ((uint32 *)packet)[21] = color;
    ((uint32 *)packet)[31] = color;
    ((uint32 *)packet)[41] = color;
    ((uint32 *)packet)[51] = color;
    ((uint16 *)packet)[7] = (uint16)clut;
    ((uint16 *)packet)[27] = (uint16)clut;
    ((uint16 *)packet)[47] = (uint16)clut;
    ((uint16 *)packet)[67] = (uint16)clut;
    ((uint16 *)packet)[87] = (uint16)clut;
    ((uint16 *)packet)[107] = (uint16)clut;
    ((uint16 *)packet)[11] = (uint16)page;
    ((uint16 *)packet)[31] = (uint16)page;
    ((uint16 *)packet)[51] = (uint16)page;
    ((uint16 *)packet)[71] = (uint16)page;
    ((uint16 *)packet)[91] = (uint16)page;
    ((uint16 *)packet)[111] = (uint16)page;
    a = p[0].screen;
    b = p[1].screen;
    c = p[2].screen;
    d = p[3].screen;
    ((uint32 *)packet)[52] = a;
    ((uint32 *)packet)[6] = a;
    ((uint32 *)packet)[2] = b;
    ((uint32 *)packet)[12] = b;
    ((uint32 *)packet)[26] = b;
    ((uint32 *)packet)[22] = c;
    ((uint32 *)packet)[36] = c;
    ((uint32 *)packet)[32] = d;
    ((uint32 *)packet)[42] = d;
    ((uint32 *)packet)[56] = d;
    a = p[0].uv;
    b = p[1].uv;
    c = p[2].uv;
    d = p[3].uv;
    ((uint16 *)packet)[106] = (uint16)a;
    ((uint16 *)packet)[14] = (uint16)a;
    ((uint16 *)packet)[6] = (uint16)b;
    ((uint16 *)packet)[26] = (uint16)b;
    ((uint16 *)packet)[54] = (uint16)b;
    ((uint16 *)packet)[46] = (uint16)c;
    ((uint16 *)packet)[74] = (uint16)c;
    ((uint16 *)packet)[66] = (uint16)d;
    ((uint16 *)packet)[86] = (uint16)d;
    ((uint16 *)packet)[114] = (uint16)d;

    xcenter = (p[0].position.v[0] + p[1].position.v[0] + p[2].position.v[0] + p[3].position.v[0]) >> 2;
    xab = (p[0].position.v[0] + p[1].position.v[0]) >> 1;
    xbc = (p[1].position.v[0] + p[2].position.v[0]) >> 1;
    xcd = (p[2].position.v[0] + p[3].position.v[0]) >> 1;
    xda = (p[3].position.v[0] + p[0].position.v[0]) >> 1;
    ya = p[0].position.v[1];
    pool[2].position.v[0] = (sint16)xbc;
    yb = p[1].position.v[1];
    pool[3].position.v[0] = (sint16)xcd;
    yc = p[2].position.v[1];
    pool[4].position.v[0] = (sint16)xda;
    yd = p[3].position.v[1];
    pool[0].position.v[0] = (sint16)xcenter;
    pool[1].position.v[0] = (sint16)xab;
    ycenter = (ya + yb + yc + yd) >> 2;
    yab = (ya + yb) >> 1;
    ybc = (yb + yc) >> 1;
    ycd = (yc + yd) >> 1;
    yda = (yd + ya) >> 1;
    pool[0].position.v[1] = (sint16)ycenter;
    za = p[0].position.v[2];
    pool[2].position.v[1] = (sint16)ybc;
    zb = p[1].position.v[2];
    pool[3].position.v[1] = (sint16)ycd;
    zc = p[2].position.v[2];
    pool[4].position.v[1] = (sint16)yda;
    zd = p[3].position.v[2];
    pool[1].position.v[1] = (sint16)yab;
    pool[0].position.v[2] = (sint16)((za + zb + zc + zd) >> 2);
    pool[1].position.v[2] = (sint16)((za + zb) >> 1);
    pool[2].position.v[2] = (sint16)((zb + zc) >> 1);
    pool[3].position.v[2] = (sint16)((zc + zd) >> 1);
    pool[4].position.v[2] = (sint16)((zd + za) >> 1);
    model_vector_load(0, &pool[1].position);
    model_vector_load(2, &pool[2].position);
    model_vector_load(4, &pool[3].position);
    a = p[0].texel[0];
    b = p[1].texel[0];
    xport_gte_execute(0x280030);
    c = p[2].texel[0];
    d = p[3].texel[0];
    pool[0].texel[0] = (uint8)((a + b + c + d) >> 2);
    pool[1].texel[0] = (uint8)((a + b) >> 1);
    pool[2].texel[0] = (uint8)((b + c) >> 1);
    pool[3].texel[0] = (uint8)((c + d) >> 1);
    pool[4].texel[0] = (uint8)((d + a) >> 1);
    primitive_screen(packet, 16, 12);
    primitive_screen(packet, 56, 12);
    primitive_screen(packet, 96, 13);
    primitive_screen(packet, 152, 13);
    primitive_screen(packet, 192, 13);
    primitive_screen(packet, 136, 14);
    primitive_screen(packet, 176, 14);
    model_vector_load(0, &pool[4].position);
    model_vector_load(2, &pool[0].position);
    a = p[0].texel[1];
    b = p[1].texel[1];
    xport_gte_execute(0x280030);
    c = p[2].texel[1];
    d = p[3].texel[1];
    pool[0].texel[1] = (uint8)((a + b + c + d) >> 2);
    pool[1].texel[1] = (uint8)((a + b) >> 1);
    pool[2].texel[1] = (uint8)((b + c) >> 1);
    pool[3].texel[1] = (uint8)((c + d) >> 1);
    pool[4].texel[1] = (uint8)((d + a) >> 1);
    primitive_screen(packet, 216, 12);
    primitive_screen(packet, 32, 12);
    primitive_screen(packet, 72, 12);
    primitive_screen(packet, 64, 13);
    primitive_screen(packet, 112, 13);
    primitive_screen(packet, 184, 13);
    primitive_screen(packet, 232, 13);
    center = pool[0].uv;
    ab = pool[1].uv;
    bc = pool[2].uv;
    cd = pool[3].uv;
    da = pool[4].uv;
    ((uint16 *)packet)[34] = (uint16)center;
    ((uint16 *)packet)[58] = (uint16)center;
    ((uint16 *)packet)[94] = (uint16)center;
    ((uint16 *)packet)[118] = (uint16)center;
    ((uint16 *)packet)[10] = (uint16)ab;
    ((uint16 *)packet)[30] = (uint16)ab;
    ((uint16 *)packet)[50] = (uint16)bc;
    ((uint16 *)packet)[78] = (uint16)bc;
    ((uint16 *)packet)[98] = (uint16)bc;
    ((uint16 *)packet)[70] = (uint16)cd;
    ((uint16 *)packet)[90] = (uint16)cd;
    ((uint16 *)packet)[110] = (uint16)da;
    ((uint16 *)packet)[18] = (uint16)da;
    ((uint16 *)packet)[38] = (uint16)da;
    uint8 *ordering = geometry_workspace.chain.ordering;
    geometry_workspace.chain.last = packet + 200;
    geometry_workspace.chain.cursor = packet + 240;
    AddPrims(ordering, packet, packet + 200);
}

/* GTMAIN.EXE 800150A4 */
void model_depth_cued_draw(const COURSE_MESH *mesh)
{
    static const uint8 input_bytes[8] = {12, 12, 20, 24, 24, 24, 32, 36};
    static const uint8 output_bytes[8] = {20, 24, 28, 36, 32, 40, 40, 52};
    uint32 group;
    for (group = 0; group < 8; ++group)
    {
        uint32 count = mesh->counts[group];
        if (!count)
            continue;
        const uint32 *input = mesh->primitives[group];
        uint8 *packet = geometry_workspace.draw_cursor, *ordering_base;
        uint32 shift;
        ordering_base = geometry_workspace.draw_ordering;
        shift = geometry_workspace.depth_shift;
        do
        {
            uint32 flags = input[0], second = input[1], color, selector = flags >> 30 & 1;
            const COURSE_VERTEX *a = &mesh->vertices[flags & 1023];
            const COURSE_VERTEX *b = &mesh->vertices[flags >> 10 & 1023];
            const COURSE_VERTEX *c = &mesh->vertices[flags >> 20 & 1023];
            uint8 *ordering;
            uint32 depth, d1, d2, area, area2 = 0, cue, uv0, uv1, uv2;
            if (group & 1)
            {
                const COURSE_VERTEX *fourth = &mesh->vertices[second & 1023];
                course_vertex_load(0, b);
                course_vertex_load(2, c);
                if (group == 5)
                {
                    geometry_workspace.split[1].position.xy = xport_gte_read_data(0);
                    geometry_workspace.split[1].position.z = xport_gte_read_data(1);
                }
                course_vertex_load(4, a);
                --count;
                xport_gte_execute(0x280030);
                xport_gte_execute(0x1400006);
                course_vertex_load(0, fourth);
                area = xport_gte_read_data(24);
                depth = xport_gte_read_data(17);
                d1 = xport_gte_read_data(18);
                d2 = xport_gte_read_data(19);
                if (group == 5)
                    geometry_workspace.split[1].screen = xport_gte_read_data(12);
                primitive_screen(packet, group == 1 ? 12 : group == 7 ? 20 : 16, 12);
                xport_gte_execute(0x180001);
                area = 0 - area;
                depth = depth_choose(depth, d1, selector);
                depth = depth_choose(depth, d2, selector);
                xport_gte_write_data(6, input[2]);
                d1 = xport_gte_read_data(19);
                xport_gte_execute(0x1400006);
                depth = depth_choose(depth, d1, selector);
                depth = depth_bucket(depth, shift);
                area2 = xport_gte_read_data(24);
                primitive_screen(packet, group == 1 ? 20 : group == 7 ? 44 : 32, 12);
                primitive_screen(packet, 8, 13);
                if ((sint32)(flags & area & area2) < 0)
                    goto depth_next;
                cue = (second & 0x400) ? 0 : race_resources.depth_cue[depth];
                primitive_screen(packet, group == 1 ? 16 : group == 7 ? 32 : 24, 14);
                xport_gte_write_data(8, cue);
            }
            else
            {
                course_vertex_load(0, c);
                course_vertex_load(2, b);
                course_vertex_load(4, a);
                --count;
                xport_gte_execute(0x280030);
                xport_gte_execute(0x1400006);
                color = input[2];
                if (group == 0 || group == 4)
                    xport_gte_write_data(6, color);
                area = xport_gte_read_data(24);
                depth = xport_gte_read_data(17);
                packet[3] = (uint8)(group == 0 ? 4 : group == 2 ? 6 : group == 4 ? 7 : 9);
                if ((sint32)(flags & area) < 0)
                    goto depth_next;
                d1 = xport_gte_read_data(18);
                d2 = xport_gte_read_data(19);
                primitive_screen(packet, group == 0 ? 16 : group == 6 ? 32 : 24, 12);
                depth = depth_choose(depth, d1, selector);
                primitive_screen(packet, group == 0 ? 12 : group == 6 ? 20 : 16, 13);
                depth = depth_choose(depth, d2, selector);
                depth = depth_bucket(depth, shift);
                primitive_screen(packet, 8, 14);
                cue = (second & 0x400) ? 0 : race_resources.depth_cue[depth];
                if (group == 2 || group == 6)
                {
                    xport_gte_write_data(6, color);
                    xport_gte_write_data(20, color);
                    xport_gte_write_data(21, input[group == 2 ? 3 : 6]);
                    xport_gte_write_data(22, input[group == 2 ? 4 : 7]);
                }
                xport_gte_write_data(8, cue);
            }
            ordering = ordering_base + (sint32)(depth + ((0 - selector) & 0x60)) * 4;
            xport_gte_execute(group == 2 || group == 6 ? 0xF8002A : 0x780010);
            switch (group)
            {
                case 0u:
                    AddPrim(ordering, packet);
                    primitive_screen(packet, 4, 22);
                    break;
                case 1u:
                    ((uint32 *)packet)[0] = 0x05000000;
                    AddPrim(ordering, packet);
                    primitive_screen(packet, 4, 22);
                    break;
                case 2u:
                    AddPrim(ordering, packet);
                    primitive_screen(packet, 4, 20);
                    primitive_screen(packet, 12, 21);
                    primitive_screen(packet, 20, 22);
                    break;
                case 3u:
                case 7u:
                    uv0 = input[group == 3 ? 3 : 6];
                    uv1 = input[group == 3 ? 4 : 7];
                    uv2 = input[group == 3 ? 5 : 8];
                    primitive_screen(packet, 4, 22);
                    xport_gte_write_data(20, uv0);
                    xport_gte_write_data(21, uv1);
                    xport_gte_write_data(22, uv2);
                    xport_gte_execute(0xF8002A);
                    if (group == 3)
                    {
                        ((uint32 *)packet)[0] = 0x08000000;
                        AddPrim(ordering, packet);
                        primitive_screen(packet, 12, 20);
                        primitive_screen(packet, 28, 21);
                        primitive_screen(packet, 20, 22);
                    }
                    else
                    {
                        uv0 = input[3];
                        uv1 = input[4];
                        uv2 = input[5];
                        ((uint32 *)packet)[0] = 0x0C000000;
                        AddPrim(ordering, packet);
                        ((uint32 *)packet)[3] = uv0;
                        ((uint32 *)packet)[6] = uv1;
                        ((uint32 *)packet)[12] = uv2;
                        ((uint16 *)packet)[18] = (uint16)(uv2 >> 16);
                        primitive_screen(packet, 16, 20);
                        primitive_screen(packet, 40, 21);
                        primitive_screen(packet, 28, 22);
                    }
                    break;
                case 4u:
                case 5u:
                    uv0 = input[3];
                    uv1 = input[4];
                    uv2 = input[5];
                    if ((sint32)(primitive_abs(area) + (group == 5 ? primitive_abs(area2) : 0)) < (group == 5 ? 1568 : 800))
                    {
                        if (group == 5)
                            ((uint32 *)packet)[0] = 0x09000000;
                        AddPrim(ordering, packet);
                        ((uint32 *)packet)[3] = uv0;
                        ((uint32 *)packet)[5] = uv1;
                        ((uint32 *)packet)[group == 5 ? 9 : 7] = uv2;
                        if (group == 5)
                            ((uint16 *)packet)[14] = (uint16)(uv2 >> 16);
                        primitive_screen(packet, 4, 22);
                    }
                    else
                    {
                        uint32 quad = group == 5;
                        polygon_positions_save(quad);
                        polygon_split_setup(ordering, packet, quad, uv0, uv1, uv2, xport_gte_read_data(22));
                        if (quad && (sint32)(primitive_abs(area) + primitive_abs(area2)) < 3136)
                            depth_quad_six(packet);
                        else
                            polygon_subdivide(quad);
                        packet = geometry_workspace.chain.cursor;
                        goto depth_next;
                    }
                    break;
                case 6u:
                    uv0 = input[3];
                    uv1 = input[4];
                    uv2 = input[5];
                    AddPrim(ordering, packet);
                    ((uint32 *)packet)[3] = uv0;
                    ((uint32 *)packet)[6] = uv1;
                    ((uint32 *)packet)[9] = uv2;
                    primitive_screen(packet, 4, 20);
                    primitive_screen(packet, 16, 21);
                    primitive_screen(packet, 28, 22);
                    break;
            }
            packet += output_bytes[group];
        depth_next:
            input += input_bytes[group] / 4u;
        } while (count);
        geometry_workspace.draw_cursor = packet;
    }
}

static uint32 dcclip_flag(void)
{
    PsxGteSnapshot state;
    psx_gte_snapshot(&state);
    return state.flag;
}

static void dcclip_screen(uint8 *address, uint32 reg)
{
    ((uint32 *)address)[0] = xport_gte_read_data(reg);
}

static uint32 dcclip_abs(uint32 value)
{
    return (sint32)value < 0 ? 0 - value : value;
}

static void dcclip_vectors_save(uint32 quad, uint32 compact, uint32 complete)
{
    if (!quad || complete)
        clip_position_save(quad ? 3 : 2, 0);
    clip_position_save(quad ? 2 : 1, 2);
    clip_position_save(0, 4);
}

static uint32 dcclip_fallback(uint32 quad, uint32 compact)
{
    sint32 x, y, z;
    uint32 a, b, c, r0, r2, r4;
    dcclip_vectors_save(quad, compact, 0);
    x = geometry_workspace.eye.v[0];
    y = geometry_workspace.eye.v[1];
    z = geometry_workspace.eye.v[2];
    gte_ctc2((uint32)(geometry_workspace.clip[1].position.v[0] - x), 0);
    gte_ctc2((uint32)(geometry_workspace.clip[1].position.v[1] - y), 2);
    gte_ctc2((uint32)(geometry_workspace.clip[1].position.v[2] - z), 4);
    xport_gte_write_data(9, (uint32)(geometry_workspace.clip[2].position.v[0] - x));
    xport_gte_write_data(10, (uint32)(geometry_workspace.clip[2].position.v[1] - y));
    xport_gte_write_data(11, (uint32)(geometry_workspace.clip[2].position.v[2] - z));
    xport_gte_execute(0x170000C);
    a = xport_gte_read_data(25);
    b = xport_gte_read_data(26);
    c = xport_gte_read_data(27);
    xport_gte_write_data(9, (uint32)(geometry_workspace.clip[0].position.v[0] - x));
    xport_gte_write_data(10, (uint32)(geometry_workspace.clip[0].position.v[1] - y));
    xport_gte_write_data(11, (uint32)(geometry_workspace.clip[0].position.v[2] - z));
    gte_ctc2(a & 4095 | (b & 4095) << 16, 16);
    a = (sint32)a >> 12;
    b = (sint32)b >> 12;
    gte_ctc2(c & 4095 | (a & 4095) << 16, 17);
    c = (sint32)c >> 12;
    a = (sint32)a >> 12;
    gte_ctc2(b & 4095 | (c & 4095) << 16, 18);
    b = (sint32)b >> 12;
    c = (sint32)c >> 12;
    gte_ctc2(a & 65535 | b << 16, 19);
    gte_ctc2(c, 20);
    r0 = geometry_workspace.transform.word[0];
    r2 = geometry_workspace.transform.word[2];
    xport_gte_execute(0x45E012);
    r4 = geometry_workspace.transform.word[4];
    gte_ctc2(r0, 0);
    gte_ctc2(r2, 2);
    gte_ctc2(r4, 4);
    a = xport_gte_read_data(25);
    b = xport_gte_read_data(26);
    return xport_gte_read_data(27) + ((sint32)(b + ((sint32)a >> 12)) >> 12);
}

static uint32 dcclip_bounds(uint32 quad, uint32 compact, uint32 *flags)
{
    uint32 axis, i;
    for (axis = 0; axis != 4; axis += 2)
    {
        sint32 minimum = (axis ? geometry_workspace.clip[0].y : geometry_workspace.clip[0].x), maximum = minimum;
        for (i = 1; i != (quad ? 4 : 3u); ++i)
        {
            sint32 value = (axis ? geometry_workspace.clip[i].y : geometry_workspace.clip[i].x);
            if (value < minimum)
                minimum = value;
            if (maximum < value)
                maximum = value;
        }
        if (maximum <= 0 || minimum >= (axis ? geometry_workspace.view.height : geometry_workspace.view.width))
            return 0;
        *flags |= (uint32)((axis ? 511 : 1023) - (maximum - minimum));
    }
    return 1;
}

static void dcclip_fixed_uv(uint32 uv0, uint32 uv1, uint32 uv2, uint32 quad)
{
    geometry_workspace.clip[0].u = (uint16)(uv0 << 7 & 0x7F80 | 64);
    geometry_workspace.clip[0].v = (uint16)(uv0 >> 1 & 0x7F80 | 64);
    geometry_workspace.clip[1].u = (uint16)(uv1 << 7 & 0x7F80 | 64);
    geometry_workspace.clip[1].v = (uint16)(uv1 >> 1 & 0x7F80 | 64);
    if (quad)
        geometry_workspace.clip[3].u = (uint16)((uv2 >> 16) << 7 & 0x7F80 | 64);
    geometry_workspace.clip[2].u = (uint16)(uv2 << 7 & 0x7F80 | 64);
    geometry_workspace.clip[2].v = (uint16)(uv2 >> 1 & 0x7F80 | 64);
    if (quad)
        geometry_workspace.clip[3].v = (uint16)(uv2 >> 17 & 0x7F80 | 64);
}

/* GTMAIN.EXE 80016BCC */
void model_depth_cued_clipped_draw(const COURSE_MESH *mesh)
{
    static const uint32 stride[8] = {12, 12, 20, 24, 24, 24, 32, 36};
    static const uint32 size[8] = {20, 24, 28, 36, 32, 40, 40, 52};
    static const uint32 tag[8] = {4, 5, 6, 8, 7, 9, 9, 12};
    static const uint32 prefix[4] = {12, 16, 16, 20};
    uint32 group;
    for (group = 0; group != 8; ++group)
    {
        uint32 remaining = mesh->counts[group];
        if (!remaining)
            continue;
        const uint32 *records = mesh->primitives[group];
        uint8 *packet = geometry_workspace.draw_cursor;
        do
        {
            uint32 quad = group & 1, compact = group == 4 || group == 5;

            uint32 first = records[0], second = records[1], disable_fog;
            const COURSE_VERTEX *va = &mesh->vertices[first & 1023];
            const COURSE_VERTEX *vb = &mesh->vertices[first >> 10 & 1023];
            const COURSE_VERTEX *vc = &mesh->vertices[first >> 20 & 1023];
            uint32 flag, minimum, maximum, depth1, depth2, depth3, area, area2 = 0;
            uint8 *ordering;
            sint32 cull;
            uint32 shift;
            uint32 bucket;
            uint32 fog;
            uint32 uv0 = 0;
            uint32 uv1 = 0;
            uint32 uv2 = 0;
            if (quad)
            {
                const COURSE_VERTEX *fourth = &mesh->vertices[second & 1023];
                course_vertex_load(0, vb);
                course_vertex_load(2, vc);
                geometry_workspace.clip[1].position.xy = xport_gte_read_data(0);
                geometry_workspace.clip[1].position.z = xport_gte_read_data(1);
                course_vertex_load(4, va);
                xport_gte_execute(0x280030);
                geometry_workspace.clip[1].screen = xport_gte_read_data(12);
                dcclip_screen(packet + prefix[group / 2], 12);
                flag = dcclip_flag();
                --remaining;
                xport_gte_execute(0x1400006);
                course_vertex_load(0, fourth);
                area = 0 - xport_gte_read_data(24);
                minimum = xport_gte_read_data(17);
                depth1 = xport_gte_read_data(18);
                depth2 = xport_gte_read_data(19);
                disable_fog = second & 1024;
                xport_gte_execute(0x180001);
                maximum = minimum;
                if ((sint32)depth1 < (sint32)minimum)
                    minimum = depth1;
                if ((sint32)maximum < (sint32)depth1)
                    maximum = depth1;
                if ((sint32)depth2 < (sint32)minimum)
                    minimum = depth2;
                if ((sint32)maximum < (sint32)depth2)
                    maximum = depth2;
                flag |= dcclip_flag();
                depth3 = xport_gte_read_data(19);
                shift = geometry_workspace.depth_shift;
                xport_gte_execute(0x1400006);
                if ((sint32)maximum < (sint32)depth3)
                    maximum = depth3;
                if ((sint32)depth3 < (sint32)minimum)
                    minimum = depth3;
                if ((sint32)maximum < geometry_workspace.view.near_z)
                    goto dcclip_next;
                area2 = xport_gte_read_data(24);
                geometry_workspace.clip[2].screen = xport_gte_read_data(12);
                cull = area & area2 & first;
            }
            else
            {
                course_vertex_load(0, vc);
                course_vertex_load(2, vb);
                course_vertex_load(4, va);
                --remaining;
                xport_gte_execute(0x280030);
                flag = dcclip_flag();
                minimum = xport_gte_read_data(17);
                depth1 = xport_gte_read_data(18);
                depth2 = xport_gte_read_data(19);
                xport_gte_execute(0x1400006);
                maximum = minimum;
                if ((sint32)depth1 < (sint32)minimum)
                    minimum = depth1;
                if ((sint32)maximum < (sint32)depth1)
                    maximum = depth1;
                if ((sint32)depth2 < (sint32)minimum)
                    minimum = depth2;
                if ((sint32)maximum < (sint32)depth2)
                    maximum = depth2;
                disable_fog = second & 1024;
                area = xport_gte_read_data(24);
                geometry_workspace.clip[2].screen = xport_gte_read_data(12);
                if ((sint32)maximum < geometry_workspace.view.near_z)
                    goto dcclip_next;
                cull = area & first;
                shift = geometry_workspace.depth_shift;
            }
            if ((sint32)flag < 0)
            {
                cull = 0;
                if ((sint32)first < 0)
                    cull = dcclip_fallback(quad, compact);
            }
            geometry_workspace.clip[quad ? 0 : 1].screen = xport_gte_read_data(13);
            if (cull < 0)
                goto dcclip_next;
            bucket = ((first & 0x40000000) ? maximum : minimum) << (shift & 31);
            bucket = (sint32)bucket >> 13;
            geometry_workspace.clip[quad ? 3 : 0].screen = xport_gte_read_data(14);
            if ((sint32)bucket >= 4096)
                bucket = 4095;
            fog = disable_fog ? 0 : race_resources.depth_cue[bucket];
            if (group == 2 || group == 6)
            {
                uint32 color = records[2], offset = group == 2 ? 3 : 6;
                xport_gte_write_data(21, records[offset]);
                xport_gte_write_data(22, records[offset + 1]);
                xport_gte_write_data(6, color);
                xport_gte_write_data(20, color);
                xport_gte_write_data(8, fog);
                xport_gte_execute(0xF8002A);
            }
            else
            {
                xport_gte_write_data(6, records[2]);
                xport_gte_write_data(8, fog);
                xport_gte_execute(0x780010);
                if (group == 3 || group == 7)
                {
                    uint32 offset = group == 3 ? 3 : 6;
                    uint32 c1 = records[offset], c2 = records[offset + 1], c3 = records[offset + 2];
                    uint32 color = xport_gte_read_data(22);
                    xport_gte_write_data(20, c1);
                    xport_gte_write_data(21, c2);
                    xport_gte_write_data(22, c3);
                    geometry_workspace.chain.color = color;
                    geometry_workspace.clip[0].color = color;
                    xport_gte_execute(0xF8002A);
                    ((uint32 *)packet)[1] = color;
                }
            }
            ordering = geometry_workspace.draw_ordering + 4 * (sint32)(bucket + ((sint32)(first << 1) >> 31 & 96u));
            if (!dcclip_bounds(quad, compact, &flag))
                goto dcclip_next;
            if (group >= 4)
            {
                uv0 = records[3];
                uv1 = records[4];
                uv2 = records[5];
            }
            if (compact && (sint32)(quad ? dcclip_abs(area) + dcclip_abs(area2) : dcclip_abs(area)) >= (quad ? 2048 : 800))
                flag = 0xFFFFFFFF;
            if ((sint32)flag < 0)
            {
                geometry_workspace.chain.ordering = ordering;
                geometry_workspace.chain.first = packet;
                if (compact)
                {
                    if (quad)
                        geometry_workspace.split[1].position = geometry_workspace.clip[1].position;
                    polygon_positions_save(quad);
                    polygon_split_setup(ordering, packet, quad, uv0, uv1, uv2, xport_gte_read_data(22));
                    polygon_split_clipped(quad, 1);
                }
                else
                {
                    geometry_workspace.chain.clip_count = (sint16)(quad ? 4 : 3);
                    if (group >= 6)
                    {
                        geometry_workspace.chain.texture = uv1;
                        geometry_workspace.chain.clut = (uint16)(uv0 >> 16);
                        dcclip_fixed_uv(uv0, uv1, uv2, quad);
                    }
                    if (group == 0 || group == 1)
                        geometry_workspace.chain.color = xport_gte_read_data(22);
                    else if (!quad)
                    {
                        geometry_workspace.chain.color = xport_gte_read_data(20);
                        geometry_workspace.clip[0].color = xport_gte_read_data(20);
                        geometry_workspace.clip[1].color = xport_gte_read_data(21);
                        geometry_workspace.clip[2].color = xport_gte_read_data(22);
                    }
                    else
                    {
                        geometry_workspace.clip[1].color = xport_gte_read_data(20);
                        geometry_workspace.clip[2].color = xport_gte_read_data(21);
                        geometry_workspace.clip[3].color = xport_gte_read_data(22);
                    }
                    dcclip_vectors_save(quad, compact, 1);
                    if (group >= 6)
                        polygon_clip_textured_gouraud();
                    else if (group >= 2)
                        polygon_clip_gouraud();
                    else
                        polygon_clip_flat();
                }
                packet = geometry_workspace.chain.cursor;
                goto dcclip_next;
            }
            ((uint32 *)packet)[0] = tag[group] << 24;
            AddPrim(ordering, packet);
            if (group >= 4)
            {
                ((uint32 *)packet)[3] = uv0;
                ((uint32 *)packet)[group >= 6 ? 6 : 5] = uv1;
                ((uint32 *)packet)[group == 4 ? 7 : group <= 6 ? 9 : 12] = uv2;
                if (quad)
                {
                    uint32 offset = group == 5 ? 28 : 36;
                    packet[offset] = (uint8)(uv2 >> 16);
                    packet[offset + 1] = (uint8)(uv2 >> 24);
                }
            }
            if (quad)
            {
                dcclip_screen(packet + (group == 1 ? 20 : group == 3 || group == 5 ? 32 : 44), 12);
                dcclip_screen(packet + 8, 13);
                dcclip_screen(packet + (group == 1 ? 16 : group == 3 || group == 5 ? 24 : 32), 14);
            }
            else
            {
                dcclip_screen(packet + (group == 0 ? 16 : group == 2 || group == 4 ? 24 : 32), 12);
                dcclip_screen(packet + (group == 0 ? 12 : group == 2 || group == 4 ? 16 : 20), 13);
                dcclip_screen(packet + 8, 14);
            }
            if (group == 2 || group == 3 || group >= 6)
            {
                if (!quad)
                    dcclip_screen(packet + 4, 20);
                dcclip_screen(packet + (group == 2 || group == 3 ? 12 : 16), quad ? 20 : 21);
                dcclip_screen(packet + (group == 2 || group == 3 ? 20 : 28), 22);
                if (quad)
                    dcclip_screen(packet + (group == 3 ? 28 : 40), 21);
            }
            else
                dcclip_screen(packet + 4, 22);
            packet += size[group];
        dcclip_next:
            records += stride[group] / 4;
        } while (remaining);
        geometry_workspace.draw_cursor = packet;
    }
}
