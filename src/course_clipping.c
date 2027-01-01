#include "game_state.h"
#include "game_services.h"

static sint32 course_polygon_gte_flags_get(void)
{
    PsxGteSnapshot state;
    psx_gte_snapshot(&state);
    return state.flag;
}

static sint32 course_polygon_facing(void)
{
    sint32 eye_x = geometry_workspace.eye.v[0], eye_y = geometry_workspace.eye.v[1], eye_z = geometry_workspace.eye.v[2];
    sint32 first_y, first_z, second_x, second_y, second_z;
    sint32 last_x, last_y, last_z;
    uint32 mac_x, mac_y, mac_z, diagonal_x, diagonal_y, diagonal_z, result;
    first_y = geometry_workspace.clip[0].position.v[1];
    xport_gte_write_control(0, geometry_workspace.clip[0].position.v[0] - eye_x);
    first_z = geometry_workspace.clip[0].position.v[2];
    xport_gte_write_control(2, (uint32)(first_y - eye_y));
    second_x = geometry_workspace.clip[2].position.v[0];
    xport_gte_write_control(4, (uint32)(first_z - eye_z));
    second_y = geometry_workspace.clip[2].position.v[1];
    xport_gte_write_data(9, (uint32)(second_x - eye_x));
    second_z = geometry_workspace.clip[2].position.v[2];
    xport_gte_write_data(10, (uint32)(second_y - eye_y));
    xport_gte_write_data(11, (uint32)(second_z - eye_z));
    last_x = geometry_workspace.clip[1].position.v[0] - eye_x;
    last_y = geometry_workspace.clip[1].position.v[1] - eye_y;
    xport_gte_execute(0x170000C);
    last_z = geometry_workspace.clip[1].position.v[2] - eye_z;
    mac_x = xport_gte_read_data(25);
    mac_y = xport_gte_read_data(26);
    mac_z = xport_gte_read_data(27);
    xport_gte_write_data(9, last_x);
    xport_gte_write_data(10, last_y);
    xport_gte_write_data(11, last_z);
    xport_gte_write_control(16, mac_x & 0xFFF | (mac_y & 0xFFF) << 16);
    mac_x = (sint32)mac_x >> 12;
    mac_y = (sint32)mac_y >> 12;
    xport_gte_write_control(17, mac_z & 0xFFF | (mac_x & 0xFFF) << 16);
    mac_z = (sint32)mac_z >> 12;
    xport_gte_write_control(18, mac_y & 0xFFF | (mac_z & 0xFFF) << 16);
    mac_z = (sint32)mac_z >> 12;
    xport_gte_write_control(19, (uint16)((sint32)mac_x >> 12) | (uint32)((sint32)mac_y >> 12) << 16);
    xport_gte_write_control(20, mac_z);
    diagonal_x = geometry_workspace.transform.word[0];
    diagonal_y = geometry_workspace.transform.word[2];
    xport_gte_execute(0x45E012);
    diagonal_z = geometry_workspace.transform.word[4];
    xport_gte_write_control(0, diagonal_x);
    xport_gte_write_control(2, diagonal_y);
    xport_gte_write_control(4, diagonal_z);
    mac_x = xport_gte_read_data(25);
    mac_y = xport_gte_read_data(26);
    result = xport_gte_read_data(27) + ((sint32)(mac_y + ((sint32)mac_x >> 12)) >> 12);
    if (geometry_workspace.reverse_facing)
        result = 0 - result;
    return result;
}

/* GTMAIN.EXE 80011DA0 */
void course_clipped_draw(const COURSE_SEGMENT *segment, uint32 mode)
{
    uint8 *packet, *bucket;
    uint32 v5;
    uint32 v9;
    sint32 v14;
    sint32 v15;
    sint32 v22;
    sint32 v48;
    sint32 v51;
    sint32 v54;
    sint32 v55;
    sint32 v56;
    sint32 v57;
    sint32 v59;
    sint32 v60;
    sint32 v61;
    sint32 v75;
    uint32 v76;
    sint32 v87;
    sint32 v89;
    sint32 v91;
    sint32 v119;
    sint32 v121;
    sint32 v122;
    sint32 v125;
    sint32 v126;
    sint32 v128;
    sint32 v129;
    sint32 v135;
    sint32 v143;
    sint32 v144;
    sint32 v151;
    sint32 v177;
    sint32 v181;
    sint32 v184;
    sint32 v185;
    sint32 v186;
    sint32 v187;
    sint32 v189;
    sint32 v190;
    sint32 v191;
    sint32 v205;
    uint32 v206;
    sint32 v217;
    sint32 v219;
    sint32 v221;
    sint32 v253;
    sint32 v255;
    sint32 v256;
    sint32 v259;
    sint32 v260;
    sint32 v262;
    sint32 v263;
    sint32 v277;
    uint32 v278;
    sint32 v279;
    sint32 v286;
    sint32 v312;
    sint32 v315;
    sint32 v318;
    sint32 v321;
    sint32 v322;
    sint32 v323;
    sint32 v324;
    sint32 v327;
    sint32 v328;
    sint32 v329;
    sint32 v330;
    sint32 v331;
    sint32 v429;
    uint32 v430;
    uint32 v431;
    sint32 v442;
    sint32 v443;
    sint32 v444;
    sint32 v446;
    sint32 v475;
    sint32 v477;
    sint32 v479;
    sint32 v480;
    sint32 v483;
    sint32 v484;
    sint32 v486;
    sint32 v487;
    sint32 v490;
    sint32 v491;
    uint32 v492;
    sint32 v577;
    uint32 v588;
    sint32 v606;
    uint32 v607;
    sint32 v608;
    sint32 v615;
    sint32 v641;
    sint32 v644;
    uint32 v645;
    sint32 v648;
    sint32 v651;
    sint32 v652;
    sint32 v653;
    sint32 v654;
    sint32 v657;
    sint32 v658;
    uint32 v659;
    uint32 v660;
    uint32 v661;
    sint32 v674;
    uint32 v675;
    uint32 v676;
    sint32 v687;
    sint32 v688;
    sint32 v689;
    sint32 v691;
    sint32 v725;
    sint32 v727;
    sint32 v728;
    sint32 v731;
    sint32 v732;
    sint32 v734;
    sint32 v735;
    uint32 v739;
    uint32 v740;
    uint32 v741;
    uint32 v744;
    uint32 carrier_a0;
    uint32 carrier_a1;
    uint32 carrier_a2;
    uint32 carrier_t0;
    uint32 carrier_t2;
    uint32 carrier_t3;
    uint32 carrier_t4;
    uint32 carrier_t6;
    uint32 carrier_t7;
    uint32 carrier_v0;
    uint32 carrier_v1;
    const COURSE_MESH *mesh = &segment->meshes[mode != 0];
    course_segment_transform(segment);
    if (mesh->counts[0])
    {
        packet = geometry_workspace.draw_cursor;
        for (uint32 i = 0; i < mesh->counts[0]; ++i)
        {
            const uint32 *record = mesh->primitives[0] + i * 3;
            const COURSE_VERTEX *first = &mesh->vertices[record[0] & 511];
            const COURSE_VERTEX *second = &mesh->vertices[record[0] >> 9 & 511];
            const COURSE_VERTEX *third = &mesh->vertices[record[0] >> 18 & 511];
            uint32 polygon_metadata;
            uint16 near_depth, depth_shift;
            xport_gte_write_data(0, second->xz);
            xport_gte_write_data(1, second->height);
            xport_gte_write_data(2, first->xz);
            xport_gte_write_data(3, first->height);
            xport_gte_write_data(4, third->xz);
            xport_gte_write_data(5, third->height);
            v14 = record[0];
            xport_gte_execute(0x280030);
            polygon_metadata = record[1];
            near_depth = geometry_workspace.view.near_z;
            depth_shift = geometry_workspace.depth_shift;
            carrier_t6 = course_polygon_gte_flags_get();
            carrier_t0 = xport_gte_read_data(17);
            v15 = carrier_v1 = xport_gte_read_data(18);
            carrier_a0 = xport_gte_read_data(19);
            xport_gte_execute(0x1400006);
            if (carrier_t0 < carrier_v1)
                carrier_t0 = carrier_v1;
            if (carrier_t0 < carrier_a0)
                carrier_t0 = carrier_a0;
            if (carrier_t0 >= near_depth)
            {
                v5 = carrier_v0 = xport_gte_read_data(24);
                v22 = carrier_v0 & v14;
                if ((sint32)carrier_t6 < 0)
                {
                    v22 = 0;
                    if (v14 < 0)
                    {
                        geometry_workspace.clip[1].position.xy = xport_gte_read_data(0);
                        geometry_workspace.clip[1].position.z = xport_gte_read_data(1);
                        geometry_workspace.clip[0].position.xy = xport_gte_read_data(2);
                        geometry_workspace.clip[0].position.z = xport_gte_read_data(3);
                        geometry_workspace.clip[2].position.xy = xport_gte_read_data(4);
                        geometry_workspace.clip[2].position.z = xport_gte_read_data(5);
                        v22 = course_polygon_facing();
                    }
                }
                v48 = carrier_t0 >> (depth_shift & 31u);
                if (v22 >= 0)
                {
                    if (v48 >= 4096)
                        v48 = 4095;
                    carrier_v0 = 0;
                    if ((polygon_metadata & 0x8000000) == 0)
                        carrier_v0 = race_resources.depth_cue[v48];
                    geometry_workspace.clip[1].screen = xport_gte_read_data(12);
                    geometry_workspace.clip[0].screen = xport_gte_read_data(13);
                    geometry_workspace.clip[2].screen = xport_gte_read_data(14);
                    xport_gte_write_data(6, record[2]);
                    xport_gte_write_data(8, carrier_v0);
                    bucket = geometry_workspace.draw_ordering + 4 * ((sint32)((uint32)v14 >> 23 & 0x30) + v48);
                    xport_gte_execute(0x780010);
                    v51 = geometry_workspace.clip[0].x;
                    v54 = v51;
                    v55 = v51 < geometry_workspace.clip[1].x;
                    if (geometry_workspace.clip[1].x < v51)
                        v51 = geometry_workspace.clip[1].x;
                    if (v55)
                        v54 = geometry_workspace.clip[1].x;
                    if (geometry_workspace.clip[2].x < v51)
                        v51 = geometry_workspace.clip[2].x;
                    if (v54 < geometry_workspace.clip[2].x)
                        v54 = geometry_workspace.clip[2].x;
                    if (v54 > 0 && v51 < geometry_workspace.view.width)
                    {
                        v56 = carrier_t6 | 1023 - (v54 - v51);
                        v57 = geometry_workspace.clip[0].y;
                        v59 = geometry_workspace.clip[2].y;
                        v60 = v57;
                        v61 = v57 < geometry_workspace.clip[1].y;
                        if (geometry_workspace.clip[1].y < v57)
                            v57 = geometry_workspace.clip[1].y;
                        if (v61)
                            v60 = geometry_workspace.clip[1].y;
                        if (v59 < v57)
                            v57 = v59;
                        if (v60 < v59)
                            v60 = v59;
                        if (v60 > 0 && v57 < geometry_workspace.view.height)
                        {
                            if ((v56 | 511 - (v60 - v57)) >= 0)
                            {
                                ((uint32 *)packet)[0] = 0x4000000;
                                ((uint32 *)packet)[1] = xport_gte_read_data(22);
                                ((uint32 *)packet)[3] = xport_gte_read_data(12);
                                ((uint32 *)packet)[2] = xport_gte_read_data(13);
                                ((uint32 *)packet)[4] = xport_gte_read_data(14);
                                AddPrim(bucket, packet);
                                packet += 20;
                            }
                            else
                            {
                                geometry_workspace.chain.ordering = bucket;
                                geometry_workspace.chain.first = packet;
                                geometry_workspace.chain.clip_count = (sint16)3;
                                geometry_workspace.chain.color = xport_gte_read_data(22);
                                geometry_workspace.clip[1].position.xy = xport_gte_read_data(0);
                                geometry_workspace.clip[1].position.z = xport_gte_read_data(1);
                                geometry_workspace.clip[0].position.xy = xport_gte_read_data(2);
                                geometry_workspace.clip[0].position.z = xport_gte_read_data(3);
                                geometry_workspace.clip[2].position.xy = xport_gte_read_data(4);
                                geometry_workspace.clip[2].position.z = xport_gte_read_data(5);
                                polygon_clip_flat();
                                packet = geometry_workspace.chain.cursor;
                            }
                        }
                    }
                }
            }
        }
        geometry_workspace.draw_cursor = packet;
    }
    if (mesh->counts[1])
    {
        packet = geometry_workspace.draw_cursor;
        for (uint32 i = 0; i < mesh->counts[1]; ++i)
        {
            const uint32 *record = mesh->primitives[1] + i * 3;
            const COURSE_VERTEX *first = &mesh->vertices[record[0] & 511];
            const COURSE_VERTEX *second = &mesh->vertices[record[0] >> 9 & 511];
            const COURSE_VERTEX *third = &mesh->vertices[record[0] >> 18 & 511];
            const COURSE_VERTEX *fourth = &mesh->vertices[record[1] & 511];
            uint32 fourth_vertex_word;
            uint16 near_depth, depth_shift;
            xport_gte_write_data(0, second->xz);
            xport_gte_write_data(1, second->height);
            xport_gte_write_data(2, third->xz);
            xport_gte_write_data(3, third->height);
            geometry_workspace.clip[1].position.xy = xport_gte_read_data(0);
            geometry_workspace.clip[1].position.z = xport_gte_read_data(1);
            xport_gte_write_data(4, first->xz);
            xport_gte_write_data(5, first->height);
            v75 = record[0];
            xport_gte_execute(0x280030);
            fourth_vertex_word = record[1];
            carrier_v1 = fourth->xz;
            carrier_a0 = fourth->height;
            geometry_workspace.clip[1].screen = xport_gte_read_data(12);
            ((uint32 *)packet)[3] = xport_gte_read_data(12);
            v9 = carrier_t3 = course_polygon_gte_flags_get();
            near_depth = geometry_workspace.view.near_z;
            xport_gte_execute(0x1400006);
            xport_gte_write_data(0, carrier_v1);
            xport_gte_write_data(1, carrier_a0);
            carrier_a0 = xport_gte_read_data(24);
            v48 = carrier_t0 = xport_gte_read_data(17);
            carrier_v1 = xport_gte_read_data(18);
            v59 = carrier_a2 = xport_gte_read_data(19);
            depth_shift = geometry_workspace.depth_shift;
            xport_gte_execute(0x180001);
            if (carrier_t0 < carrier_v1)
                carrier_t0 = carrier_v1;
            if (carrier_t0 < carrier_a2)
                carrier_t0 = carrier_a2;
            xport_gte_write_data(6, record[2]);
            v76 = carrier_v0 = course_polygon_gte_flags_get();
            carrier_v1 = xport_gte_read_data(19);
            v87 = carrier_t3 | carrier_v0;
            xport_gte_execute(0x1400006);
            if (carrier_t0 < carrier_v1)
                carrier_t0 = carrier_v1;
            if (carrier_t0 >= near_depth)
            {
                v89 = carrier_t0 >> (depth_shift & 31u);
                v76 = carrier_v0 = xport_gte_read_data(24);
                v91 = v75 & (0 - carrier_a0) & carrier_v0;
                if (v87 < 0)
                {
                    v91 = 0;
                    if (v75 < 0)
                    {
                        geometry_workspace.clip[2].position.xy = xport_gte_read_data(2);
                        geometry_workspace.clip[2].position.z = xport_gte_read_data(3);
                        geometry_workspace.clip[0].position.xy = xport_gte_read_data(4);
                        geometry_workspace.clip[0].position.z = xport_gte_read_data(5);
                        v91 = course_polygon_facing();
                    }
                }
                if (v91 >= 0)
                {
                    if (v89 >= 4096)
                        v89 = 4095;
                    carrier_v0 = 0;
                    if ((fourth_vertex_word & 0x8000000) == 0)
                        carrier_v0 = race_resources.depth_cue[v89];
                    geometry_workspace.clip[2].screen = xport_gte_read_data(12);
                    geometry_workspace.clip[0].screen = xport_gte_read_data(13);
                    geometry_workspace.clip[3].screen = xport_gte_read_data(14);
                    xport_gte_write_data(8, carrier_v0);
                    bucket = geometry_workspace.draw_ordering + 4 * ((sint32)((uint32)v75 >> 23 & 0x30) + v89);
                    xport_gte_execute(0x780010);
                    v119 = geometry_workspace.clip[0].x;
                    v121 = v119;
                    v122 = v119 < geometry_workspace.clip[1].x;
                    if (geometry_workspace.clip[1].x < v119)
                        v119 = geometry_workspace.clip[1].x;
                    if (v122)
                        v121 = geometry_workspace.clip[1].x;
                    if (geometry_workspace.clip[2].x < v119)
                        v119 = geometry_workspace.clip[2].x;
                    if (v121 < geometry_workspace.clip[2].x)
                        v121 = geometry_workspace.clip[2].x;
                    if (geometry_workspace.clip[3].x < v119)
                        v119 = geometry_workspace.clip[3].x;
                    if (v121 < geometry_workspace.clip[3].x)
                        v121 = geometry_workspace.clip[3].x;
                    if (v121 > 0 && v119 < geometry_workspace.view.width)
                    {
                        v125 = v87 | 1023 - (v121 - v119);
                        v126 = geometry_workspace.clip[0].y;
                        v128 = v126;
                        v129 = v126 < geometry_workspace.clip[1].y;
                        if (geometry_workspace.clip[1].y < v126)
                            v126 = geometry_workspace.clip[1].y;
                        if (v129)
                            v128 = geometry_workspace.clip[1].y;
                        if (geometry_workspace.clip[2].y < v126)
                            v126 = geometry_workspace.clip[2].y;
                        if (v128 < geometry_workspace.clip[2].y)
                            v128 = geometry_workspace.clip[2].y;
                        if (geometry_workspace.clip[3].y < v126)
                            v126 = geometry_workspace.clip[3].y;
                        if (v128 < geometry_workspace.clip[3].y)
                            v128 = geometry_workspace.clip[3].y;
                        if (v128 > 0 && v126 < geometry_workspace.view.height)
                        {
                            if ((v125 | 511 - (v128 - v126)) >= 0)
                            {
                                ((uint32 *)packet)[0] = 83886080;
                                ((uint32 *)packet)[1] = xport_gte_read_data(22);
                                ((uint32 *)packet)[5] = xport_gte_read_data(12);
                                ((uint32 *)packet)[2] = xport_gte_read_data(13);
                                ((uint32 *)packet)[4] = xport_gte_read_data(14);
                                AddPrim(bucket, packet);
                                packet += 24;
                            }
                            else
                            {
                                geometry_workspace.chain.ordering = bucket;
                                geometry_workspace.chain.first = packet;
                                geometry_workspace.chain.clip_count = (sint16)4;
                                geometry_workspace.chain.color = xport_gte_read_data(22);
                                geometry_workspace.clip[3].position.xy = xport_gte_read_data(0);
                                geometry_workspace.clip[3].position.z = xport_gte_read_data(1);
                                geometry_workspace.clip[2].position.xy = xport_gte_read_data(2);
                                geometry_workspace.clip[2].position.z = xport_gte_read_data(3);
                                geometry_workspace.clip[0].position.xy = xport_gte_read_data(4);
                                geometry_workspace.clip[0].position.z = xport_gte_read_data(5);
                                polygon_clip_flat();
                                packet = geometry_workspace.chain.cursor;
                            }
                        }
                    }
                }
            }
        }
        geometry_workspace.draw_cursor = packet;
    }
    if (mesh->counts[2])
    {
        packet = geometry_workspace.draw_cursor;
        for (uint32 i = 0; i < mesh->counts[2]; ++i)
        {
            const uint32 *record = mesh->primitives[2] + i * 5;
            const COURSE_VERTEX *first = &mesh->vertices[record[0] & 511];
            const COURSE_VERTEX *second = &mesh->vertices[record[0] >> 9 & 511];
            const COURSE_VERTEX *third = &mesh->vertices[record[0] >> 18 & 511];
            uint32 polygon_metadata;
            uint16 near_depth, depth_shift;
            xport_gte_write_data(0, second->xz);
            xport_gte_write_data(1, second->height);
            xport_gte_write_data(2, first->xz);
            xport_gte_write_data(3, first->height);
            xport_gte_write_data(4, third->xz);
            xport_gte_write_data(5, third->height);
            v143 = record[0];
            xport_gte_execute(0x280030);
            polygon_metadata = record[1];
            near_depth = geometry_workspace.view.near_z;
            depth_shift = geometry_workspace.depth_shift;
            v56 = carrier_t6 = course_polygon_gte_flags_get();
            carrier_t0 = xport_gte_read_data(17);
            v144 = carrier_v1 = xport_gte_read_data(18);
            v91 = carrier_a0 = xport_gte_read_data(19);
            xport_gte_execute(0x1400006);
            if (carrier_t0 < carrier_v1)
                carrier_t0 = carrier_v1;
            if (carrier_t0 < carrier_a0)
                carrier_t0 = carrier_a0;
            if (carrier_t0 >= near_depth)
            {
                v126 = carrier_v0 = xport_gte_read_data(24);
                v151 = carrier_v0 & v143;
                if ((sint32)carrier_t6 < 0)
                {
                    v151 = 0;
                    if (v143 < 0)
                    {
                        geometry_workspace.clip[1].position.xy = xport_gte_read_data(0);
                        geometry_workspace.clip[1].position.z = xport_gte_read_data(1);
                        geometry_workspace.clip[0].position.xy = xport_gte_read_data(2);
                        geometry_workspace.clip[0].position.z = xport_gte_read_data(3);
                        geometry_workspace.clip[2].position.xy = xport_gte_read_data(4);
                        geometry_workspace.clip[2].position.z = xport_gte_read_data(5);
                        v151 = course_polygon_facing();
                    }
                }
                v177 = carrier_t0 >> (depth_shift & 31u);
                if (v151 >= 0)
                {
                    if (v177 >= 4096)
                        v177 = 4095;
                    carrier_v1 = 0;
                    if ((polygon_metadata & 0x8000000) == 0)
                        carrier_v1 = race_resources.depth_cue[v177];
                    geometry_workspace.clip[1].screen = xport_gte_read_data(12);
                    geometry_workspace.clip[0].screen = xport_gte_read_data(13);
                    geometry_workspace.clip[2].screen = xport_gte_read_data(14);
                    carrier_v0 = record[2];
                    xport_gte_write_data(21, record[3]);
                    xport_gte_write_data(22, record[4]);
                    xport_gte_write_data(6, carrier_v0);
                    xport_gte_write_data(20, carrier_v0);
                    xport_gte_write_data(8, carrier_v1);
                    bucket = geometry_workspace.draw_ordering + 4 * ((sint32)((uint32)v143 >> 23 & 0x30) + v177);
                    xport_gte_execute(0xF8002A);
                    v181 = geometry_workspace.clip[0].x;
                    v184 = v181;
                    v185 = v181 < geometry_workspace.clip[1].x;
                    if (geometry_workspace.clip[1].x < v181)
                        v181 = geometry_workspace.clip[1].x;
                    if (v185)
                        v184 = geometry_workspace.clip[1].x;
                    if (geometry_workspace.clip[2].x < v181)
                        v181 = geometry_workspace.clip[2].x;
                    if (v184 < geometry_workspace.clip[2].x)
                        v184 = geometry_workspace.clip[2].x;
                    if (v184 > 0 && v181 < geometry_workspace.view.width)
                    {
                        v186 = carrier_t6 | 1023 - (v184 - v181);
                        v187 = geometry_workspace.clip[0].y;
                        v189 = geometry_workspace.clip[2].y;
                        v190 = v187;
                        v191 = v187 < geometry_workspace.clip[1].y;
                        if (geometry_workspace.clip[1].y < v187)
                            v187 = geometry_workspace.clip[1].y;
                        if (v191)
                            v190 = geometry_workspace.clip[1].y;
                        if (v189 < v187)
                            v187 = v189;
                        if (v190 < v189)
                            v190 = v189;
                        if (v190 > 0 && v187 < geometry_workspace.view.height)
                        {
                            if ((v186 | 511 - (v190 - v187)) >= 0)
                            {
                                ((uint32 *)packet)[0] = 100663296;
                                ((uint32 *)packet)[1] = xport_gte_read_data(20);
                                ((uint32 *)packet)[3] = xport_gte_read_data(21);
                                ((uint32 *)packet)[5] = xport_gte_read_data(22);
                                ((uint32 *)packet)[4] = xport_gte_read_data(12);
                                ((uint32 *)packet)[2] = xport_gte_read_data(13);
                                ((uint32 *)packet)[6] = xport_gte_read_data(14);
                                AddPrim(bucket, packet);
                                packet += 28;
                            }
                            else
                            {
                                geometry_workspace.chain.ordering = bucket;
                                geometry_workspace.chain.first = packet;
                                geometry_workspace.chain.clip_count = (sint16)3;
                                geometry_workspace.chain.color = xport_gte_read_data(20);
                                geometry_workspace.clip[0].color = xport_gte_read_data(20);
                                geometry_workspace.clip[1].color = xport_gte_read_data(21);
                                geometry_workspace.clip[2].color = xport_gte_read_data(22);
                                geometry_workspace.clip[1].position.xy = xport_gte_read_data(0);
                                geometry_workspace.clip[1].position.z = xport_gte_read_data(1);
                                geometry_workspace.clip[0].position.xy = xport_gte_read_data(2);
                                geometry_workspace.clip[0].position.z = xport_gte_read_data(3);
                                geometry_workspace.clip[2].position.xy = xport_gte_read_data(4);
                                geometry_workspace.clip[2].position.z = xport_gte_read_data(5);
                                polygon_clip_gouraud();
                                packet = geometry_workspace.chain.cursor;
                            }
                        }
                    }
                }
            }
        }
        geometry_workspace.draw_cursor = packet;
    }
    if (mesh->counts[3])
    {
        packet = geometry_workspace.draw_cursor;
        for (uint32 i = 0; i < mesh->counts[3]; ++i)
        {
            const uint32 *record = mesh->primitives[3] + i * 6;
            const COURSE_VERTEX *first = &mesh->vertices[record[0] & 511];
            const COURSE_VERTEX *second = &mesh->vertices[record[0] >> 9 & 511];
            const COURSE_VERTEX *third = &mesh->vertices[record[0] >> 18 & 511];
            const COURSE_VERTEX *fourth = &mesh->vertices[record[1] & 511];
            uint32 fourth_vertex_word;
            uint16 near_depth, depth_shift;
            xport_gte_write_data(0, second->xz);
            xport_gte_write_data(1, second->height);
            xport_gte_write_data(2, third->xz);
            xport_gte_write_data(3, third->height);
            geometry_workspace.clip[1].position.xy = xport_gte_read_data(0);
            geometry_workspace.clip[1].position.z = xport_gte_read_data(1);
            xport_gte_write_data(4, first->xz);
            xport_gte_write_data(5, first->height);
            v205 = record[0];
            xport_gte_execute(0x280030);
            fourth_vertex_word = record[1];
            carrier_v1 = fourth->xz;
            carrier_a0 = fourth->height;
            geometry_workspace.clip[1].screen = xport_gte_read_data(12);
            ((uint32 *)packet)[4] = xport_gte_read_data(12);
            carrier_t3 = course_polygon_gte_flags_get();
            near_depth = geometry_workspace.view.near_z;
            xport_gte_execute(0x1400006);
            xport_gte_write_data(0, carrier_v1);
            xport_gte_write_data(1, carrier_a0);
            carrier_a0 = xport_gte_read_data(24);
            v177 = carrier_t0 = xport_gte_read_data(17);
            carrier_v1 = xport_gte_read_data(18);
            v189 = carrier_a2 = xport_gte_read_data(19);
            depth_shift = geometry_workspace.depth_shift;
            xport_gte_execute(0x180001);
            if (carrier_t0 < carrier_v1)
                carrier_t0 = carrier_v1;
            if (carrier_t0 < carrier_a2)
                carrier_t0 = carrier_a2;
            xport_gte_write_data(6, record[2]);
            v206 = carrier_v0 = course_polygon_gte_flags_get();
            carrier_v1 = xport_gte_read_data(19);
            v217 = carrier_t3 | carrier_v0;
            xport_gte_execute(0x1400006);
            if (carrier_t0 < carrier_v1)
                carrier_t0 = carrier_v1;
            if (carrier_t0 >= near_depth)
            {
                v219 = carrier_t0 >> (depth_shift & 31u);
                v206 = carrier_v0 = xport_gte_read_data(24);
                v221 = v205 & (0 - carrier_a0) & carrier_v0;
                if (v217 < 0)
                {
                    v221 = 0;
                    if (v205 < 0)
                    {
                        geometry_workspace.clip[2].position.xy = xport_gte_read_data(2);
                        geometry_workspace.clip[2].position.z = xport_gte_read_data(3);
                        geometry_workspace.clip[0].position.xy = xport_gte_read_data(4);
                        geometry_workspace.clip[0].position.z = xport_gte_read_data(5);
                        v221 = course_polygon_facing();
                    }
                }
                if (v221 >= 0)
                {
                    if (v219 >= 4096)
                        v219 = 4095;
                    carrier_v0 = 0;
                    if ((fourth_vertex_word & 0x8000000) == 0)
                        carrier_v0 = race_resources.depth_cue[v219];
                    geometry_workspace.clip[2].screen = xport_gte_read_data(12);
                    geometry_workspace.clip[0].screen = xport_gte_read_data(13);
                    geometry_workspace.clip[3].screen = xport_gte_read_data(14);
                    xport_gte_write_data(8, carrier_v0);
                    bucket = geometry_workspace.draw_ordering + 4 * ((sint32)((uint32)v205 >> 23 & 0x30) + v219);
                    xport_gte_execute(0x780010);
                    carrier_v1 = record[3];
                    carrier_a0 = record[4];
                    carrier_a1 = record[5];
                    carrier_v0 = xport_gte_read_data(22);
                    xport_gte_write_data(20, carrier_v1);
                    xport_gte_write_data(21, carrier_a0);
                    xport_gte_write_data(22, carrier_a1);
                    geometry_workspace.chain.color = carrier_v0;
                    geometry_workspace.clip[0].color = carrier_v0;
                    xport_gte_execute(0xF8002A);
                    ((uint32 *)packet)[1] = carrier_v0;
                    v253 = geometry_workspace.clip[0].x;
                    v255 = v253;
                    v256 = v253 < geometry_workspace.clip[1].x;
                    if (geometry_workspace.clip[1].x < v253)
                        v253 = geometry_workspace.clip[1].x;
                    if (v256)
                        v255 = geometry_workspace.clip[1].x;
                    if (geometry_workspace.clip[2].x < v253)
                        v253 = geometry_workspace.clip[2].x;
                    if (v255 < geometry_workspace.clip[2].x)
                        v255 = geometry_workspace.clip[2].x;
                    if (geometry_workspace.clip[3].x < v253)
                        v253 = geometry_workspace.clip[3].x;
                    if (v255 < geometry_workspace.clip[3].x)
                        v255 = geometry_workspace.clip[3].x;
                    if (v255 > 0 && v253 < geometry_workspace.view.width)
                    {
                        v259 = v217 | 1023 - (v255 - v253);
                        v260 = geometry_workspace.clip[0].y;
                        v262 = v260;
                        v263 = v260 < geometry_workspace.clip[1].y;
                        if (geometry_workspace.clip[1].y < v260)
                            v260 = geometry_workspace.clip[1].y;
                        if (v263)
                            v262 = geometry_workspace.clip[1].y;
                        if (geometry_workspace.clip[2].y < v260)
                            v260 = geometry_workspace.clip[2].y;
                        if (v262 < geometry_workspace.clip[2].y)
                            v262 = geometry_workspace.clip[2].y;
                        if (geometry_workspace.clip[3].y < v260)
                            v260 = geometry_workspace.clip[3].y;
                        if (v262 < geometry_workspace.clip[3].y)
                            v262 = geometry_workspace.clip[3].y;
                        if (v262 > 0 && v260 < geometry_workspace.view.height)
                        {
                            if ((v259 | 511 - (v262 - v260)) >= 0)
                            {
                                ((uint32 *)packet)[0] = 0x8000000;
                                ((uint32 *)packet)[3] = xport_gte_read_data(20);
                                ((uint32 *)packet)[7] = xport_gte_read_data(21);
                                ((uint32 *)packet)[5] = xport_gte_read_data(22);
                                ((uint32 *)packet)[8] = xport_gte_read_data(12);
                                ((uint32 *)packet)[2] = xport_gte_read_data(13);
                                ((uint32 *)packet)[6] = xport_gte_read_data(14);
                                AddPrim(bucket, packet);
                                packet += 36;
                            }
                            else
                            {
                                geometry_workspace.chain.ordering = bucket;
                                geometry_workspace.chain.first = packet;
                                geometry_workspace.chain.clip_count = (sint16)4;
                                geometry_workspace.clip[1].color = xport_gte_read_data(20);
                                geometry_workspace.clip[2].color = xport_gte_read_data(21);
                                geometry_workspace.clip[3].color = xport_gte_read_data(22);
                                geometry_workspace.clip[3].position.xy = xport_gte_read_data(0);
                                geometry_workspace.clip[3].position.z = xport_gte_read_data(1);
                                geometry_workspace.clip[2].position.xy = xport_gte_read_data(2);
                                geometry_workspace.clip[2].position.z = xport_gte_read_data(3);
                                geometry_workspace.clip[0].position.xy = xport_gte_read_data(4);
                                geometry_workspace.clip[0].position.z = xport_gte_read_data(5);
                                polygon_clip_gouraud();
                                packet = geometry_workspace.chain.cursor;
                            }
                        }
                    }
                }
            }
        }
        geometry_workspace.draw_cursor = packet;
    }
    if (mesh->counts[4])
    {
        packet = geometry_workspace.draw_cursor;
        for (uint32 i = 0; i < mesh->counts[4]; ++i)
        {
            const uint32 *record = mesh->primitives[4] + i * 3;
            const COURSE_VERTEX *first = &mesh->vertices[record[0] & 511];
            const COURSE_VERTEX *second = &mesh->vertices[record[0] >> 9 & 511];
            const COURSE_VERTEX *third = &mesh->vertices[record[0] >> 18 & 511];
            const uint32 *attribute = course_track.attributes + (record[1] >> 9 & 16383) * 8;
            const uint32 *uv;
            uint16 near_depth, depth_shift;
            xport_gte_write_data(0, second->xz);
            xport_gte_write_data(1, second->height);
            xport_gte_write_data(2, first->xz);
            xport_gte_write_data(3, first->height);
            xport_gte_write_data(4, third->xz);
            xport_gte_write_data(5, third->height);
            v277 = record[0];
            xport_gte_execute(0x280030);
            v278 = record[1];
            near_depth = geometry_workspace.view.near_z;
            depth_shift = geometry_workspace.depth_shift;
            carrier_t4 = course_polygon_gte_flags_get();
            carrier_t0 = xport_gte_read_data(17);
            v279 = carrier_v1 = xport_gte_read_data(18);
            carrier_a0 = xport_gte_read_data(19);
            xport_gte_execute(0x1400006);
            if (carrier_t0 < carrier_v1)
                carrier_t0 = carrier_v1;
            if (carrier_t0 < carrier_a0)
                carrier_t0 = carrier_a0;
            if (carrier_t0 >= near_depth)
            {
                v135 = carrier_t7 = xport_gte_read_data(24);
                v286 = carrier_t7 & v277;
                if ((sint32)carrier_t4 < 0)
                {
                    v286 = 0;
                    if (v277 < 0)
                    {
                        geometry_workspace.clip[1].position.xy = xport_gte_read_data(0);
                        geometry_workspace.clip[1].position.z = xport_gte_read_data(1);
                        geometry_workspace.clip[0].position.xy = xport_gte_read_data(2);
                        geometry_workspace.clip[0].position.z = xport_gte_read_data(3);
                        geometry_workspace.clip[2].position.xy = xport_gte_read_data(4);
                        geometry_workspace.clip[2].position.z = xport_gte_read_data(5);
                        v286 = course_polygon_facing();
                    }
                }
                v312 = carrier_t0 >> (depth_shift & 31u);
                if (v286 >= 0)
                {
                    if (v312 >= 4096)
                        v312 = 4095;
                    carrier_a0 = 0;
                    if ((v278 & 0x8000000) == 0)
                        carrier_a0 = race_resources.depth_cue[v312];
                    if ((sint32)carrier_t7 < 0)
                        carrier_t7 = 0 - carrier_t7;
                    v315 = (sint32)((uint32)v277 >> 23 & 0x30) + v312;
                    uv = attribute + 4;
                    if ((uint16)attribute[0] < carrier_t7)
                        uv = attribute + 1;
                    geometry_workspace.clip[1].screen = xport_gte_read_data(12);
                    geometry_workspace.clip[0].screen = xport_gte_read_data(13);
                    geometry_workspace.clip[2].screen = xport_gte_read_data(14);
                    xport_gte_write_data(6, record[2]);
                    xport_gte_write_data(8, carrier_a0);
                    bucket = geometry_workspace.draw_ordering + 4 * v315;
                    xport_gte_execute(0x780010);
                    v318 = geometry_workspace.clip[0].x;
                    v321 = v318;
                    v322 = v318 < geometry_workspace.clip[1].x;
                    if (geometry_workspace.clip[1].x < v318)
                        v318 = geometry_workspace.clip[1].x;
                    if (v322)
                        v321 = geometry_workspace.clip[1].x;
                    if (geometry_workspace.clip[2].x < v318)
                        v318 = geometry_workspace.clip[2].x;
                    if (v321 < geometry_workspace.clip[2].x)
                        v321 = geometry_workspace.clip[2].x;
                    if (v321 > 0 && v318 < geometry_workspace.view.width)
                    {
                        v323 = carrier_t4 | 1023 - (v321 - v318);
                        v324 = geometry_workspace.clip[0].y;
                        v327 = v324;
                        v328 = v324 < geometry_workspace.clip[1].y;
                        if (geometry_workspace.clip[1].y < v324)
                            v324 = geometry_workspace.clip[1].y;
                        if (v328)
                            v327 = geometry_workspace.clip[1].y;
                        if (geometry_workspace.clip[2].y < v324)
                            v324 = geometry_workspace.clip[2].y;
                        if (v327 < geometry_workspace.clip[2].y)
                            v327 = geometry_workspace.clip[2].y;
                        if (v327 > 0 && v324 < geometry_workspace.view.height)
                        {
                            if ((sint32)carrier_t7 >= 800)
                                v323 = -1;
                            v329 = uv[0];
                            v330 = uv[1];
                            v331 = uv[2];
                            if ((v323 | 511 - (v327 - v324)) >= 0)
                            {
                                ((uint32 *)packet)[0] = 117440512;
                                ((uint32 *)packet)[3] = v329;
                                ((uint32 *)packet)[5] = v330;
                                ((uint32 *)packet)[7] = v331;
                                ((uint32 *)packet)[1] = xport_gte_read_data(22);
                                ((uint32 *)packet)[4] = xport_gte_read_data(12);
                                ((uint32 *)packet)[2] = xport_gte_read_data(13);
                                ((uint32 *)packet)[6] = xport_gte_read_data(14);
                                AddPrim(bucket, packet);
                                packet += 32;
                            }
                            else
                            {
                                for (uint32 i = 0; i < 3; ++i)
                                {
                                    uint32 reg = i == 0 ? 2 : i == 1 ? 0 : 4;
                                    geometry_workspace.split[i].position.xy = xport_gte_read_data(reg);
                                    geometry_workspace.split[i].position.z = xport_gte_read_data(reg + 1);
                                }
                                polygon_split_setup(bucket, packet, 0, v329, v330, v331, xport_gte_read_data(22));
                                polygon_split_clipped(0, 1);
                                packet = geometry_workspace.chain.cursor;
                            }
                        }
                    }
                }
            }
        }
        geometry_workspace.draw_cursor = packet;
    }
    if (mesh->counts[5])
    {
        packet = geometry_workspace.draw_cursor;
        for (uint32 i = 0; i < mesh->counts[5]; ++i)
        {
            const uint32 *record = mesh->primitives[5] + i * 3;
            const COURSE_VERTEX *first = &mesh->vertices[record[0] & 511];
            const COURSE_VERTEX *second = &mesh->vertices[record[0] >> 9 & 511];
            const COURSE_VERTEX *third = &mesh->vertices[record[0] >> 18 & 511];
            const COURSE_VERTEX *fourth = &mesh->vertices[record[1] & 511];
            const uint32 *attribute = course_track.attributes + (record[1] >> 9 & 16383) * 8;
            const uint32 *uv;
            uint16 near_depth, depth_shift;
            xport_gte_write_data(0, second->xz);
            xport_gte_write_data(1, second->height);
            xport_gte_write_data(2, third->xz);
            xport_gte_write_data(3, third->height);
            geometry_workspace.clip[1].position.xy = xport_gte_read_data(0);
            geometry_workspace.clip[1].position.z = xport_gte_read_data(1);
            xport_gte_write_data(4, first->xz);
            xport_gte_write_data(5, first->height);
            v429 = record[0];
            xport_gte_execute(0x280030);
            v430 = record[1];
            carrier_v1 = fourth->xz;
            carrier_a0 = fourth->height;
            geometry_workspace.clip[1].screen = xport_gte_read_data(12);
            ((uint32 *)packet)[4] = xport_gte_read_data(12);
            carrier_t3 = course_polygon_gte_flags_get();
            near_depth = geometry_workspace.view.near_z;
            xport_gte_execute(0x1400006);
            xport_gte_write_data(0, carrier_v1);
            xport_gte_write_data(1, carrier_a0);
            carrier_t2 = xport_gte_read_data(24);
            carrier_t0 = xport_gte_read_data(17);
            carrier_v1 = xport_gte_read_data(18);
            carrier_a0 = xport_gte_read_data(19);
            depth_shift = geometry_workspace.depth_shift;
            xport_gte_execute(0x180001);
            if (carrier_t0 < carrier_v1)
                carrier_t0 = carrier_v1;
            if (carrier_t0 < carrier_a0)
                carrier_t0 = carrier_a0;
            xport_gte_write_data(6, record[2]);
            v431 = carrier_v0 = course_polygon_gte_flags_get();
            carrier_v1 = xport_gte_read_data(19);
            v442 = carrier_t3 | carrier_v0;
            xport_gte_execute(0x1400006);
            v443 = 0 - carrier_t2;
            if (carrier_t0 < carrier_v1)
                carrier_t0 = carrier_v1;
            if (carrier_t0 >= near_depth)
            {
                v444 = carrier_t0 >> (depth_shift & 31u);
                carrier_t4 = xport_gte_read_data(24);
                v446 = v429 & v443 & carrier_t4;
                if (v442 < 0)
                {
                    v446 = 0;
                    if (v429 < 0)
                    {
                        geometry_workspace.clip[2].position.xy = xport_gte_read_data(2);
                        geometry_workspace.clip[2].position.z = xport_gte_read_data(3);
                        geometry_workspace.clip[0].position.xy = xport_gte_read_data(4);
                        geometry_workspace.clip[0].position.z = xport_gte_read_data(5);
                        v446 = course_polygon_facing();
                    }
                }
                if (v446 >= 0)
                {
                    if (v444 >= 4096)
                        v444 = 4095;
                    carrier_v0 = 0;
                    if ((v430 & 0x8000000) == 0)
                        carrier_v0 = race_resources.depth_cue[v444];
                    geometry_workspace.clip[2].screen = xport_gte_read_data(12);
                    geometry_workspace.clip[0].screen = xport_gte_read_data(13);
                    geometry_workspace.clip[3].screen = xport_gte_read_data(14);
                    xport_gte_write_data(8, carrier_v0);
                    bucket = geometry_workspace.draw_ordering + 4 * ((sint32)((uint32)v429 >> 23 & 0x30) + v444);
                    xport_gte_execute(0x780010);
                    if (v443 < 0)
                        v443 = 0u - v443;
                    if ((sint32)carrier_t4 < 0)
                        carrier_t4 = 0 - carrier_t4;
                    v475 = v443 + carrier_t4;
                    uv = attribute + 4;
                    if ((uint16)attribute[0] < (uint32)v475)
                        uv = attribute + 1;
                    v477 = geometry_workspace.clip[0].x;
                    v479 = v477;
                    v480 = v477 < geometry_workspace.clip[1].x;
                    if (geometry_workspace.clip[1].x < v477)
                        v477 = geometry_workspace.clip[1].x;
                    if (v480)
                        v479 = geometry_workspace.clip[1].x;
                    if (geometry_workspace.clip[2].x < v477)
                        v477 = geometry_workspace.clip[2].x;
                    if (v479 < geometry_workspace.clip[2].x)
                        v479 = geometry_workspace.clip[2].x;
                    if (geometry_workspace.clip[3].x < v477)
                        v477 = geometry_workspace.clip[3].x;
                    if (v479 < geometry_workspace.clip[3].x)
                        v479 = geometry_workspace.clip[3].x;
                    if (v479 > 0 && v477 < geometry_workspace.view.width)
                    {
                        v483 = v442 | 1023 - (v479 - v477);
                        v484 = geometry_workspace.clip[0].y;
                        v486 = v484;
                        v487 = v484 < geometry_workspace.clip[1].y;
                        if (geometry_workspace.clip[1].y < v484)
                            v484 = geometry_workspace.clip[1].y;
                        if (v487)
                            v486 = geometry_workspace.clip[1].y;
                        if (geometry_workspace.clip[2].y < v484)
                            v484 = geometry_workspace.clip[2].y;
                        if (v486 < geometry_workspace.clip[2].y)
                            v486 = geometry_workspace.clip[2].y;
                        if (geometry_workspace.clip[3].y < v484)
                            v484 = geometry_workspace.clip[3].y;
                        if (v486 < geometry_workspace.clip[3].y)
                            v486 = geometry_workspace.clip[3].y;
                        if (v486 > 0 && v484 < geometry_workspace.view.height)
                        {
                            if (v475 >= 1568)
                                v483 = -1;
                            v490 = uv[0];
                            v491 = uv[1];
                            v492 = uv[2];
                            if ((v483 | 511 - (v486 - v484)) >= 0)
                            {
                                ((uint32 *)packet)[0] = 150994944;
                                ((uint32 *)packet)[3] = v490;
                                ((uint32 *)packet)[5] = v491;
                                ((uint32 *)packet)[9] = v492;
                                ((uint16 *)packet)[14] = (uint16)(v492 >> 16);
                                ((uint32 *)packet)[1] = xport_gte_read_data(22);
                                ((uint32 *)packet)[8] = xport_gte_read_data(12);
                                ((uint32 *)packet)[2] = xport_gte_read_data(13);
                                ((uint32 *)packet)[6] = xport_gte_read_data(14);
                                AddPrim(bucket, packet);
                                packet += 40;
                            }
                            else
                            {
                                geometry_workspace.split[1].position = geometry_workspace.clip[1].position;
                                polygon_positions_save(1);
                                polygon_split_setup(bucket, packet, 1, v490, v491, v492, xport_gte_read_data(22));
                                polygon_split_clipped(1, 1);
                                packet = geometry_workspace.chain.cursor;
                            }
                        }
                    }
                }
            }
        }
        geometry_workspace.draw_cursor = packet;
    }
    if (mesh->counts[6])
    {
        packet = geometry_workspace.draw_cursor;
        for (uint32 i = 0; i < mesh->counts[6]; ++i)
        {
            const uint32 *record = mesh->primitives[6] + i * 5;
            const COURSE_VERTEX *first = &mesh->vertices[record[0] & 511];
            const COURSE_VERTEX *second = &mesh->vertices[record[0] >> 9 & 511];
            const COURSE_VERTEX *third = &mesh->vertices[record[0] >> 18 & 511];
            const uint32 *attribute = course_track.attributes + (record[1] >> 9 & 16383) * 8;
            const uint32 *uv;
            uint16 near_depth, depth_shift;
            xport_gte_write_data(0, second->xz);
            xport_gte_write_data(1, second->height);
            xport_gte_write_data(2, first->xz);
            xport_gte_write_data(3, first->height);
            xport_gte_write_data(4, third->xz);
            xport_gte_write_data(5, third->height);
            v606 = record[0];
            xport_gte_execute(0x280030);
            v607 = record[1];
            near_depth = geometry_workspace.view.near_z;
            depth_shift = geometry_workspace.depth_shift;
            carrier_t7 = course_polygon_gte_flags_get();
            v577 = carrier_t0 = xport_gte_read_data(17);
            v608 = carrier_v1 = xport_gte_read_data(18);
            v588 = carrier_a0 = xport_gte_read_data(19);
            xport_gte_execute(0x1400006);
            if (carrier_t0 < carrier_v1)
                carrier_t0 = carrier_v1;
            if (carrier_t0 < carrier_a0)
                carrier_t0 = carrier_a0;
            if (carrier_t0 >= near_depth)
            {
                carrier_t3 = xport_gte_read_data(24);
                v615 = carrier_t3 & v606;
                if ((sint32)carrier_t7 < 0)
                {
                    v615 = 0;
                    if (v606 < 0)
                    {
                        geometry_workspace.clip[1].position.xy = xport_gte_read_data(0);
                        geometry_workspace.clip[1].position.z = xport_gte_read_data(1);
                        geometry_workspace.clip[0].position.xy = xport_gte_read_data(2);
                        geometry_workspace.clip[0].position.z = xport_gte_read_data(3);
                        geometry_workspace.clip[2].position.xy = xport_gte_read_data(4);
                        geometry_workspace.clip[2].position.z = xport_gte_read_data(5);
                        v615 = course_polygon_facing();
                    }
                }
                v641 = carrier_t0 >> (depth_shift & 31u);
                if (v615 >= 0)
                {
                    if (v641 >= 4096)
                        v641 = 4095;
                    carrier_a0 = 0;
                    if ((v607 & 0x8000000) == 0)
                        carrier_a0 = race_resources.depth_cue[v641];
                    if ((sint32)carrier_t3 < 0)
                        carrier_t3 = 0 - carrier_t3;
                    v644 = (sint32)((uint32)v606 >> 23 & 0x30) + v641;
                    uv = attribute + 4;
                    if ((uint16)attribute[0] < carrier_t3)
                        uv = attribute + 1;
                    geometry_workspace.clip[1].screen = xport_gte_read_data(12);
                    geometry_workspace.clip[0].screen = xport_gte_read_data(13);
                    geometry_workspace.clip[2].screen = xport_gte_read_data(14);
                    carrier_v0 = record[2];
                    xport_gte_write_data(21, record[3]);
                    xport_gte_write_data(22, record[4]);
                    xport_gte_write_data(6, carrier_v0);
                    xport_gte_write_data(20, carrier_v0);
                    xport_gte_write_data(8, carrier_a0);
                    bucket = geometry_workspace.draw_ordering + 4 * v644;
                    xport_gte_execute(0xF8002A);
                    v648 = geometry_workspace.clip[0].x;
                    v651 = v648;
                    v652 = v648 < geometry_workspace.clip[1].x;
                    if (geometry_workspace.clip[1].x < v648)
                        v648 = geometry_workspace.clip[1].x;
                    if (v652)
                        v651 = geometry_workspace.clip[1].x;
                    if (geometry_workspace.clip[2].x < v648)
                        v648 = geometry_workspace.clip[2].x;
                    if (v651 < geometry_workspace.clip[2].x)
                        v651 = geometry_workspace.clip[2].x;
                    if (v651 > 0 && v648 < geometry_workspace.view.width)
                    {
                        v653 = carrier_t7 | 1023 - (v651 - v648);
                        v654 = geometry_workspace.clip[0].y;
                        v657 = v654;
                        v658 = v654 < geometry_workspace.clip[1].y;
                        if (geometry_workspace.clip[1].y < v654)
                            v654 = geometry_workspace.clip[1].y;
                        if (v658)
                            v657 = geometry_workspace.clip[1].y;
                        if (geometry_workspace.clip[2].y < v654)
                            v654 = geometry_workspace.clip[2].y;
                        if (v657 < geometry_workspace.clip[2].y)
                            v657 = geometry_workspace.clip[2].y;
                        if (v657 > 0 && v654 < geometry_workspace.view.height)
                        {
                            v659 = uv[0];
                            v660 = uv[1];
                            v661 = uv[2];
                            if ((v653 | 511 - (v657 - v654)) >= 0)
                            {
                                ((uint32 *)packet)[0] = 150994944;
                                ((uint32 *)packet)[3] = v659;
                                ((uint32 *)packet)[6] = v660;
                                ((uint32 *)packet)[9] = v661;
                                ((uint32 *)packet)[1] = xport_gte_read_data(20);
                                ((uint32 *)packet)[4] = xport_gte_read_data(21);
                                ((uint32 *)packet)[7] = xport_gte_read_data(22);
                                ((uint32 *)packet)[5] = xport_gte_read_data(12);
                                ((uint32 *)packet)[2] = xport_gte_read_data(13);
                                ((uint32 *)packet)[8] = xport_gte_read_data(14);
                                AddPrim(bucket, packet);
                                packet += 40;
                            }
                            else
                            {
                                geometry_workspace.chain.ordering = bucket;
                                geometry_workspace.chain.first = packet;
                                geometry_workspace.chain.clip_count = (sint16)3;
                                geometry_workspace.chain.texture = v660;
                                geometry_workspace.chain.clut = (uint16)(v659 >> 16);
                                geometry_workspace.clip[0].u = (uint16)((uint16)v659 << 7 & 0x7F80 | 0x40);
                                geometry_workspace.clip[0].v = (uint16)(v659 >> 1 & 0x7F80 | 0x40);
                                geometry_workspace.clip[1].u = (uint16)((uint16)v660 << 7 & 0x7F80 | 0x40);
                                geometry_workspace.clip[1].v = (uint16)(v660 >> 1 & 0x7F80 | 0x40);
                                geometry_workspace.clip[2].u = (uint16)((uint16)v661 << 7 & 0x7F80 | 0x40);
                                geometry_workspace.clip[2].v = (uint16)(v661 >> 1 & 0x7F80 | 0x40);
                                geometry_workspace.chain.color = xport_gte_read_data(20);
                                geometry_workspace.clip[0].color = xport_gte_read_data(20);
                                geometry_workspace.clip[1].color = xport_gte_read_data(21);
                                geometry_workspace.clip[2].color = xport_gte_read_data(22);
                                geometry_workspace.clip[1].position.xy = xport_gte_read_data(0);
                                geometry_workspace.clip[1].position.z = xport_gte_read_data(1);
                                geometry_workspace.clip[0].position.xy = xport_gte_read_data(2);
                                geometry_workspace.clip[0].position.z = xport_gte_read_data(3);
                                geometry_workspace.clip[2].position.xy = xport_gte_read_data(4);
                                geometry_workspace.clip[2].position.z = xport_gte_read_data(5);
                                polygon_clip_textured_gouraud();
                                packet = geometry_workspace.chain.cursor;
                            }
                        }
                    }
                }
            }
        }
        geometry_workspace.draw_cursor = packet;
    }
    if (mesh->counts[7])
    {
        packet = geometry_workspace.draw_cursor;
        for (uint32 i = 0; i < mesh->counts[7]; ++i)
        {
            const uint32 *record = mesh->primitives[7] + i * 6;
            const COURSE_VERTEX *first = &mesh->vertices[record[0] & 511];
            const COURSE_VERTEX *second = &mesh->vertices[record[0] >> 9 & 511];
            const COURSE_VERTEX *third = &mesh->vertices[record[0] >> 18 & 511];
            const COURSE_VERTEX *fourth = &mesh->vertices[record[1] & 511];
            const uint32 *attribute = course_track.attributes + (record[1] >> 9 & 16383) * 8;
            const uint32 *uv;
            uint16 near_depth, depth_shift;
            xport_gte_write_data(0, second->xz);
            xport_gte_write_data(1, second->height);
            xport_gte_write_data(2, third->xz);
            xport_gte_write_data(3, third->height);
            geometry_workspace.clip[1].position.xy = xport_gte_read_data(0);
            geometry_workspace.clip[1].position.z = xport_gte_read_data(1);
            xport_gte_write_data(4, first->xz);
            xport_gte_write_data(5, first->height);
            v674 = record[0];
            xport_gte_execute(0x280030);
            v675 = record[1];
            carrier_v1 = fourth->xz;
            carrier_a0 = fourth->height;
            geometry_workspace.clip[1].screen = xport_gte_read_data(12);
            ((uint32 *)packet)[5] = xport_gte_read_data(12);
            carrier_t4 = course_polygon_gte_flags_get();
            near_depth = geometry_workspace.view.near_z;
            xport_gte_execute(0x1400006);
            xport_gte_write_data(0, carrier_v1);
            xport_gte_write_data(1, carrier_a0);
            v645 = carrier_t2 = xport_gte_read_data(24);
            v641 = carrier_t0 = xport_gte_read_data(17);
            carrier_v1 = xport_gte_read_data(18);
            carrier_a0 = xport_gte_read_data(19);
            depth_shift = geometry_workspace.depth_shift;
            xport_gte_execute(0x180001);
            if (carrier_t0 < carrier_v1)
                carrier_t0 = carrier_v1;
            if (carrier_t0 < carrier_a0)
                carrier_t0 = carrier_a0;
            xport_gte_write_data(6, record[2]);
            v676 = carrier_v0 = course_polygon_gte_flags_get();
            carrier_v1 = xport_gte_read_data(19);
            v687 = carrier_t4 | carrier_v0;
            xport_gte_execute(0x1400006);
            v688 = 0 - carrier_t2;
            if (carrier_t0 < carrier_v1)
                carrier_t0 = carrier_v1;
            if (carrier_t0 >= near_depth)
            {
                v689 = carrier_t0 >> (depth_shift & 31u);
                carrier_t3 = xport_gte_read_data(24);
                v691 = v674 & v688 & carrier_t3;
                if (v687 < 0)
                {
                    v691 = 0;
                    if (v674 < 0)
                    {
                        geometry_workspace.clip[2].position.xy = xport_gte_read_data(2);
                        geometry_workspace.clip[2].position.z = xport_gte_read_data(3);
                        geometry_workspace.clip[0].position.xy = xport_gte_read_data(4);
                        geometry_workspace.clip[0].position.z = xport_gte_read_data(5);
                        v691 = course_polygon_facing();
                    }
                }
                if (v691 >= 0)
                {
                    if (v689 >= 4096)
                        v689 = 4095;
                    carrier_v0 = 0;
                    if ((v675 & 0x8000000) == 0)
                        carrier_v0 = race_resources.depth_cue[v689];
                    geometry_workspace.clip[2].screen = xport_gte_read_data(12);
                    geometry_workspace.clip[0].screen = xport_gte_read_data(13);
                    geometry_workspace.clip[3].screen = xport_gte_read_data(14);
                    xport_gte_write_data(8, carrier_v0);
                    bucket = geometry_workspace.draw_ordering + 4 * ((sint32)((uint32)v674 >> 23 & 0x30) + v689);
                    xport_gte_execute(0x780010);
                    if (v688 < 0)
                        v688 = 0u - v688;
                    if ((sint32)carrier_t3 < 0)
                        carrier_t3 = 0 - carrier_t3;
                    uv = attribute + 4;
                    if ((uint16)attribute[0] < v688 + carrier_t3)
                        uv = attribute + 1;
                    carrier_v1 = record[3];
                    carrier_a0 = record[4];
                    carrier_a1 = record[5];
                    carrier_v0 = xport_gte_read_data(22);
                    xport_gte_write_data(20, carrier_v1);
                    xport_gte_write_data(21, carrier_a0);
                    xport_gte_write_data(22, carrier_a1);
                    geometry_workspace.chain.color = carrier_v0;
                    geometry_workspace.clip[0].color = carrier_v0;
                    xport_gte_execute(0xF8002A);
                    ((uint32 *)packet)[1] = carrier_v0;
                    v725 = geometry_workspace.clip[0].x;
                    v727 = v725;
                    v728 = v725 < geometry_workspace.clip[1].x;
                    if (geometry_workspace.clip[1].x < v725)
                        v725 = geometry_workspace.clip[1].x;
                    if (v728)
                        v727 = geometry_workspace.clip[1].x;
                    if (geometry_workspace.clip[2].x < v725)
                        v725 = geometry_workspace.clip[2].x;
                    if (v727 < geometry_workspace.clip[2].x)
                        v727 = geometry_workspace.clip[2].x;
                    if (geometry_workspace.clip[3].x < v725)
                        v725 = geometry_workspace.clip[3].x;
                    if (v727 < geometry_workspace.clip[3].x)
                        v727 = geometry_workspace.clip[3].x;
                    if (v727 > 0 && v725 < geometry_workspace.view.width)
                    {
                        v731 = v687 | 1023 - (v727 - v725);
                        v732 = geometry_workspace.clip[0].y;
                        v734 = v732;
                        v735 = v732 < geometry_workspace.clip[1].y;
                        if (geometry_workspace.clip[1].y < v732)
                            v732 = geometry_workspace.clip[1].y;
                        if (v735)
                            v734 = geometry_workspace.clip[1].y;
                        if (geometry_workspace.clip[2].y < v732)
                            v732 = geometry_workspace.clip[2].y;
                        if (v734 < geometry_workspace.clip[2].y)
                            v734 = geometry_workspace.clip[2].y;
                        if (geometry_workspace.clip[3].y < v732)
                            v732 = geometry_workspace.clip[3].y;
                        if (v734 < geometry_workspace.clip[3].y)
                            v734 = geometry_workspace.clip[3].y;
                        if (v734 > 0 && v732 < geometry_workspace.view.height)
                        {
                            v739 = uv[2];
                            v740 = uv[0];
                            v741 = uv[1];
                            if ((v731 | 511 - (v734 - v732)) >= 0)
                            {
                                ((uint32 *)packet)[0] = 201326592;
                                ((uint32 *)packet)[3] = v740;
                                ((uint32 *)packet)[6] = v741;
                                ((uint32 *)packet)[12] = v739;
                                ((uint16 *)packet)[18] = (uint16)(v739 >> 16);
                                ((uint32 *)packet)[4] = xport_gte_read_data(20);
                                ((uint32 *)packet)[10] = xport_gte_read_data(21);
                                ((uint32 *)packet)[7] = xport_gte_read_data(22);
                                ((uint32 *)packet)[11] = xport_gte_read_data(12);
                                ((uint32 *)packet)[2] = xport_gte_read_data(13);
                                ((uint32 *)packet)[8] = xport_gte_read_data(14);
                                AddPrim(bucket, packet);
                                packet += 52;
                            }
                            else
                            {
                                geometry_workspace.chain.ordering = bucket;
                                geometry_workspace.chain.first = packet;
                                geometry_workspace.chain.clip_count = (sint16)4;
                                geometry_workspace.chain.texture = v741;
                                geometry_workspace.chain.clut = (uint16)(v740 >> 16);
                                v744 = v739 >> 16 & 0xFFFF;
                                geometry_workspace.clip[0].u = (uint16)((uint16)v740 << 7 & 0x7F80 | 0x40);
                                geometry_workspace.clip[0].v = (uint16)(v740 >> 1 & 0x7F80 | 0x40);
                                geometry_workspace.clip[1].u = (uint16)((uint16)v741 << 7 & 0x7F80 | 0x40);
                                geometry_workspace.clip[1].v = (uint16)(v741 >> 1 & 0x7F80 | 0x40);
                                geometry_workspace.clip[3].u = (uint16)((uint16)v744 << 7 & 0x7F80 | 0x40);
                                geometry_workspace.clip[2].u = (uint16)((sint16)((uint16)v739 << 7) & 0x7F80 | 0x40);
                                geometry_workspace.clip[2].v = (uint16)(v739 >> 1 & 0x7F80 | 0x40);
                                geometry_workspace.clip[3].v = (uint16)(v744 >> 1 & 0x7F80 | 0x40);
                                geometry_workspace.clip[1].color = xport_gte_read_data(20);
                                geometry_workspace.clip[2].color = xport_gte_read_data(21);
                                geometry_workspace.clip[3].color = xport_gte_read_data(22);
                                geometry_workspace.clip[3].position.xy = xport_gte_read_data(0);
                                geometry_workspace.clip[3].position.z = xport_gte_read_data(1);
                                geometry_workspace.clip[2].position.xy = xport_gte_read_data(2);
                                geometry_workspace.clip[2].position.z = xport_gte_read_data(3);
                                geometry_workspace.clip[0].position.xy = xport_gte_read_data(4);
                                geometry_workspace.clip[0].position.z = xport_gte_read_data(5);
                                polygon_clip_textured_gouraud();
                                packet = geometry_workspace.chain.cursor;
                            }
                        }
                    }
                }
            }
        }
        geometry_workspace.draw_cursor = packet;
    }
    model_billboards_draw(mesh->primitives[8], mesh->counts[8]);
    model_radial_draw(mesh->primitives[9], mesh->counts[9]);
}
