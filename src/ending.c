#include <string.h>
#include <stdlib.h>
#include <stdio.h>

#include "arcade_video.h"
#include "archive.h"
#include "disc_files.h"
#include "game_main.h"
#include "menu_frames.h"
#include "stream.h"
#include "frame.h"
#include "hd.h"
#include "psx_gpu.h"
#include "render.h"
#include "font.h"
#include "ending.h"
#include "game_runtime.h"
#include "game_state.h"
#include "game_services.h"
#include "xport_trace.h"
#include "psx_spu.h"
#include "sound_bank.h"

void ending_drawing_apply(uint32 alternate)
{
    FUNCTION_MARKER(0x80012534, "GTEND.EXE");
    frame_draw_apply(alternate, &ending_frame);
}

uint32 ending_tables_bind(void)
{
    FUNCTION_MARKER(0x80012590, "GTEND.EXE");
    ordering_initialize();
    return ending_ordering_reset(2);
}

void ending_packets_bind(void)
{
    FUNCTION_MARKER(0x800125B8, "GTEND.EXE");
    static uint32 packets[2 * 4096];
    packet_buffers_publish(&ending_frame, packets, 16384);
}

uint32 ending_display_init(uint32 flags)
{
    FUNCTION_MARKER(0x800125D8, "GTEND.EXE");
    return display_mode_init(flags, &ending_frame, 1);
}

/* GTEND.EXE 80012C10 */
void ending_display_mask_set(uint32 mode)
{
    FUNCTION_MARKER(0x80012C10, "GTEND.EXE");
    display_mask_set(mode, &ending_frame.visible);
}

static void font_default_command(uint32 flags)
{
    text_command(flags);
}

static const GT_FONT_DEFAULT_PROFILE ending_font_default_profile = {ending_font_upload, ending_font_select, font_default_command, ending_text_color_set};

/* GTEND.EXE 80012C84 */
uint32 ending_font_defaults(uint32 font)
{
    FUNCTION_MARKER(0x80012C84, "GTEND.EXE");
    return font_defaults_apply(font, &ending_font_default_profile);
}

uint32 ending_font_upload(uint32 page)
{
    FUNCTION_MARKER(0x8001425C, "GTEND.EXE");
    return font_upload_file(&ending_text, page);
}

static sint32 ending_hd;

sint32 ending_vblank_init(uint32 mode)
{
    FUNCTION_MARKER(0x80015E14, "GTEND.EXE");
    frame_clock_start(&ending_frame, mode);
    return 0;
}

sint32 ending_vblank_stop(void)
{
    FUNCTION_MARKER(0x80015FF0, "GTEND.EXE");
    frame_clock_stop(&ending_frame);
    return 0;
}

FONT_STATE ending_text;
static PAD_STATE ending_pad;
static GAME_STATUS ending_status;

typedef struct
{
    const char *text;
    uint32 kind, y, height;
    sint32 font, x, width;
} CREDIT_ROW;

static struct
{
    CREDIT_ROW rows[266];
    uint32 count, height, first, scroll, delay, phase, fade, complete;
} credits;

/* GTEND credit sequence up to the end marker */
static const struct
{
    uint32 kind;
    const char *text;
} credit_sequence[] = {

    {4, "Gran Turismo"                                         },
    {8, NULL                                                   },
    {8, NULL                                                   },
    {8, NULL                                                   },
    {8, NULL                                                   },
    {4, "Sony Computer Entertainment Inc. Staff"               },
    {8, NULL                                                   },
    {8, NULL                                                   },
    {1, "Producer"                                             },
    {2, "Kazunori Yamauchi"                                    },
    {1, "Main Program"                                         },
    {2, "Seiichi Ikiuo"                                        },
    {1, "Simulation Algorithm"                                 },
    {2, "Akihiko Tan"                                          },
    {1, "Visual Effect Program"                                },
    {2, "Takeshi Yokouchi"                                     },
    {1, "Menu Program"                                         },
    {2, "Nobuo Sakai"                                          },
    {1, "Car Design"                                           },
    {2, "Yuichi Matsumoto"                                     },
    {2, "Hiroshi Samatsu"                                      },
    {2, "Yoichi Takahashi"                                     },
    {2, "Hajime Sakai"                                         },
    {2, "Hidekazu Saitou"                                      },
    {2, "Takeshi Ikegami"                                      },
    {2, "Cosmo Studio"                                         },
    {1, "Art Director"                                         },
    {2, "Masaaki Goto"                                         },
    {1, "Course & Movie Design"                                },
    {2, "Masaaki Goto"                                         },
    {2, "Kazumichi Otsubo"                                     },
    {2, "Sanae Ebihara"                                        },
    {2, "Miho Kato"                                            },
    {1, "Data Management"                                      },
    {2, "Hirotaka Komiyama"                                    },
    {2, "Tomokazu Murase"                                      },
    {2, "Masaru Suzuki"                                        },
    {1, "Game Design"                                          },
    {2, "Kazunori Yamauchi"                                    },
    {2, "Takeshi Yokouchi"                                     },
    {2, "Hirotaka Komiyama"                                    },
    {1, "Menu Design"                                          },
    {2, "Hironori Komiya"                                      },
    {2, "Koji Hasegawa"                                        },
    {2, "Eiichi Abe"                                           },
    {2, "Yasunori Aoki"                                        },
    {2, "Fumio Kikuchi"                                        },
    {2, "Manual Inn"                                           },
    {1, "Sound Director"                                       },
    {2, "Masamichi Seki"                                       },
    {1, "Sound Design"                                         },
    {2, "Masamichi Seki"                                       },
    {2, "Takashi Kanai"                                        },
    {2, "Yasuaki Yabuta"                                       },
    {2, "Mitsukuni Murai"                                      },
    {1, "Sound Driver"                                         },
    {2, "Yoshihiko Kurata"                                     },
    {2, "Masashi Fujita"                                       },
    {1, "Adviser"                                              },
    {2, "Shinsuke Saitou"                                      },
    {1, "Car Information Text"                                 },
    {2, "Manabu Kawaguchi"                                     },
    {1, "Quality Assurance"                                    },
    {2, "Masayuki Mizuno"                                      },
    {1, "Hospitality"                                          },
    {2, "Mayumi Suzaki"                                        },
    {1, "Paint Assistant"                                      },
    {2, "Nodoka Kinsho"                                        },
    {2, "Shinobu Sawamura"                                     },
    {2, "Yukari Sekizawa"                                      },
    {2, "Yoichi Inamura"                                       },
    {1, "Trouble Shooter"                                      },
    {2, "Yoshiko Furusawa"                                     },
    {1, "SCEI QA Team"                                         },
    {2, "Eiichi Matsui"                                        },
    {2, "Masaki Hiyoshi"                                       },
    {2, "Jun-ichi Akatsuka"                                    },
    {2, "Kei Shimo"                                            },
    {2, "Shunsuke Saitou"                                      },
    {2, "Kazuaki Higashijima"                                  },
    {2, "Yasuhiro Okada"                                       },
    {2, "Takanobu Furukawa"                                    },
    {2, "Yoshiyuki Nomura"                                     },
    {2, "Daisuke Okinaka"                                      },
    {2, "Hiroki Shibuya"                                       },
    {0, "Cooperation"                                          },
    {2, "Toyota Motor Corporation"                             },
    {2, "Nissan Motor Co.,Ltd"                                 },
    {2, "Honda Motor Co.,Ltd"                                  },
    {2, "Mitsubishi Motors Corporation"                        },
    {2, "Fuji Heavy Industries Ltd."                           },
    {2, "Mazda Motor Corporation"                              },
    {2, "Nissan Motorsports International Co.,Ltd"             },
    {2, "Toyota Technocraft"                                   },
    {2, "MUGEN Co.,Ltd"                                        },
    {2, "Ralliart Inc."                                        },
    {2, "Mazdaspeed Co.,Ltd"                                   },
    {2, "Subaru Technica International"                        },
    {2, "General Motors Corporation"                           },
    {2, "Chrysler Corporation"                                 },
    {2, "Aston Martin Lagonda Limited"                         },
    {2, "TVR Engineering Limited"                              },
    {2, "Bridgestone Corporation"                              },
    {2, "Castrol Limited"                                      },
    {0, "Special Thanks"                                       },
    {2, "Tomi Kambe"                                           },
    {3, "(SCEI)"                                               },
    {2, "Yukari Koseki"                                        },
    {3, "(Toyota)"                                             },
    {2, "Tomoko Nagamine"                                      },
    {3, "(Toyota)"                                             },
    {2, "Tsugizo Kubo"                                         },
    {3, "(Nissan)"                                             },
    {2, "Atsuko Suzuki"                                        },
    {3, "(Nissan)"                                             },
    {2, "Hideji Kato"                                          },
    {3, "(Honda)"                                              },
    {2, "Satoshi Kato"                                         },
    {3, "(Honda)"                                              },
    {2, "Keiko Shimizu"                                        },
    {3, "(Honda)"                                              },
    {2, "Jun-ichi Ozawa"                                       },
    {3, "(Mitsubishi)"                                         },
    {2, "Tatsuo Kawabuchi"                                     },
    {3, "(Mitsubishi)"                                         },
    {2, "Hideo Muto"                                           },
    {3, "(Subaru)"                                             },
    {2, "Kyouichi Takeda"                                      },
    {3, "(Subaru)"                                             },
    {2, "Kouichiro Akasaka"                                    },
    {3, "(Subaru)"                                             },
    {2, "Osamu Kinebuchi"                                      },
    {3, "(Mazda)"                                              },
    {2, "Hatsuki Kouno"                                        },
    {3, "(Nismo)"                                              },
    {2, "Kouichi Ogawara"                                      },
    {3, "(Nismo)"                                              },
    {2, "Akihiro Kojima"                                       },
    {3, "(MUGEN)"                                              },
    {2, "Eri Chikaoka"                                         },
    {3, "(TRD)"                                                },
    {2, "Masakazu Takahashi"                                   },
    {3, "(Bridgestone)"                                        },
    {2, "Junya Mizuno"                                         },
    {3, "(Castrol)"                                            },
    {2, "Yousuke Matsuzaki"                                    },
    {3, "(Mazdaspeed)"                                         },
    {2, "Hideo Senkou"                                         },
    {3, "(Ralliart)"                                           },
    {2, "Takashi Mitsuzuka"                                    },
    {3, "(Tom's Spirit)"                                       },
    {2, "Kunimitsu Takahashi"                                  },
    {2, "Masanori Sekiya"                                      },
    {2, "Masahiro Matsunaga"                                   },
    {2, "Eric Comas"                                           },
    {2, "Castrol Tom's Team"                                   },
    {2, "Munenori Ito"                                         },
    {2, "Sportsland SUGO"                                      },
    {2, "Suzuka Circuit Land"                                  },
    {2, "BANDIT Inc."                                          },
    {8, NULL                                                   },
    {8, NULL                                                   },
    {8, NULL                                                   },
    {8, NULL                                                   },
    {4, "Sony Computer Entertainment Europe Staff"             },
    {8, NULL                                                   },
    {8, NULL                                                   },
    {1, "Producer"                                             },
    {2, "Sean Kelly"                                           },
    {1, "Product Manager"                                      },
    {2, "Jason Falk"                                           },
    {1, "PR Manager"                                           },
    {2, "Liz Ashford"                                          },
    {1, "QA Manager"                                           },
    {2, "Tony Bourne"                                          },
    {1, "Head of Internal Testing"                             },
    {2, "Steve Archer"                                         },
    {1, "Lead Internal Tester"                                 },
    {2, "John Corcoran"                                        },
    {2, "Russell Power"                                        },
    {2, "Ed Valiente"                                          },
    {1, "Special Thanks"                                       },
    {2, "Chris Deering"                                        },
    {2, "Juan Montes"                                          },
    {2, "Diane Lomas"                                          },
    {3, "(SDL)"                                                },
    {8, NULL                                                   },
    {8, NULL                                                   },
    {8, NULL                                                   },
    {8, NULL                                                   },
    {4, "Sony Computer Entertainment America Staff"            },
    {8, NULL                                                   },
    {8, NULL                                                   },
    {1, "Produced by"                                          },
    {2, "Taku Imasaki"                                         },
    {1, "Senior Producer"                                      },
    {2, "Perry Rodgers"                                        },
    {1, "Senior Director, Product Marketing"                   },
    {2, "Peter Dille"                                          },
    {1, "Product Manager"                                      },
    {2, "Craig Rechenmacher"                                   },
    {1, "Senior Manager, Creative Services"                    },
    {2, "Howard Liebeskind"                                    },
    {1, "Public Relations"                                     },
    {2, "Kevin Horn"                                           },
    {1, "Licensing Manager"                                    },
    {2, "Etsuko Kobata"                                        },
    {1, "QA Manager"                                           },
    {2, "Mark Pentek"                                          },
    {1, "Lead Analyst"                                         },
    {2, "Kenneth Chan"                                         },
    {1, "Assistant Lead Analysts"                              },
    {2, "Chad Lowe"                                            },
    {2, "Ben Briones"                                          },
    {1, "Game Analysts"                                        },
    {2, "Christian Arends"                                     },
    {2, "Mike Benton"                                          },
    {2, "Andrew Byrne"                                         },
    {2, "Bruce Cochrane"                                       },
    {2, "Christian Davis"                                      },
    {2, "Conner Morlang"                                       },
    {2, "Raul Orozco"                                          },
    {2, "Sean Shimoda"                                         },
    {2, "Donovan Soto"                                         },
    {2, "Steve Szakal"                                         },
    {2, "Sam Thompson"                                         },
    {1, "Translation & Design"                                 },
    {2, "SDL International"                                    },
    {2, "IPG network"                                          },
    {2, "Brand Inman"                                          },
    {2, "Ivan Kougaenko"                                       },
    {0, "Special Thanks"                                       },
    {1, "Chevrolet cars"                                       },
    {2, "Adam Berg"                                            },
    {2, "Janet O'dea"                                          },
    {2, "Sonya Salame"                                         },
    {1, "Dodge cars"                                           },
    {2, "Larry Shurupoff"                                      },
    {2, "Lisa Shamus"                                          },
    {2, "Lee Sanft"                                            },
    {1, "Aston Martin cars"                                    },
    {2, "Chris Corcoran"                                       },
    {2, "Mike Hollander"                                       },
    {2, "Ed Espinoza"                                          },
    {1, "TVR cars"                                             },
    {2, "Ben Samuelson"                                        },
    {1, "Honda/Acura cars"                                     },
    {2, "Don Woods"                                            },
    {2, "Bruce Garfield"                                       },
    {2, "Dan Bonawitz"                                         },
    {8, NULL                                                   },
    {2, "Kaz Hirai"                                            },
    {2, "Andrew House"                                         },
    {2, "Jack Tretton"                                         },
    {2, "Phil Harrison"                                        },
    {2, "Jeff Fox"                                             },
    {2, "Marilyn Weyant"                                       },
    {2, "Michelle Whitmer"                                     },
    {2, "Peggy Gallagher"                                      },
    {2, "Maurice Liang"                                        },
    {2, "Phil Eiselin"                                         },
    {2, "Chris Colon"                                          },
    {2, "Gary Barth"                                           },
    {2, "Bruce Cochrane"                                       },
    {2, "Andrew Zaffron"                                       },
    {2, "Lisa Lunger"                                          },
    {2, "Ninalei Morrison"                                     },
    {2, "Kerry Hopkins"                                        },
    {2, "Marian Toole"                                         },
    {2, "Nainan Shah"                                          },
    {2, "Jason Jordan"                                         },
    {2, "Sean Kelly"                                           },
    {2, "Brian Wiklem"                                         },
    {2, "Mike McMillin"                                        },
    {2, "Grady Hunt"                                           },
    {2, "Seth Luisi"                                           },
    {2, "Dylan Cuthbert"                                       },
    {8, NULL                                                   },
    {8, NULL                                                   },
    {1, "Soundtracks"                                          },
    {2, "Chemical Brothers"                                    },
    {2, "Cubanate"                                             },
    {2, "Ash"                                                  },
    {2, "Garbage"                                              },
    {8, NULL                                                   },
    {8, NULL                                                   },
    {8, NULL                                                   },
    {8, NULL                                                   },
    {1, "Developed by"                                         },
    {2, "Polyphony Digital Inc."                               },
    {8, NULL                                                   },
    {8, NULL                                                   },
    {8, NULL                                                   },
    {8, NULL                                                   },
    {6, "Copyright 1997, 1998 Sony Computer Entertainment Inc."},
};

uint32 ending_main(void)
{
    FUNCTION_MARKER(0x80010154, "GTEND.EXE");
    ending_file_error = 0;
    menu_mixer = (MENU_MIXER){0};
    voices_initialize();
    pad_system_init();
    ResetGraph(3);
    InitGeom();
    ending_vblank_init(1);
    ending_frame.audio_tick = voices_update;
    program_status_read(&ending_status);
    if (!ending_status.launch.exec_mode)
        return return_to_menu();
    ending_catalog_load();
    sound_resources_initialize();
    ending_cd_mix_enable(1);
    ending_run();
    return return_to_menu();
}

uint32 return_to_menu(void)
{
    FUNCTION_MARKER(0x80010250, "GTEND.EXE");
    program_status_upload(&ending_status, ending_frame.clock);
    voices_shutdown();
    ending_vblank_stop();
    return program_switch(PROGRAM_ARCADE);
}

void sound_resources_initialize(void)
{
    FUNCTION_MARKER(0x80010324, "GTEND.EXE");
    ending_instrument_load();
}

uint32 controller_initialize(void)
{
    FUNCTION_MARKER(0x800102C0, "GTEND.EXE");
    return controller_state_initialize(&ending_pad);
}

uint32 controller_poll(void)
{
    const uint8 *packet;
    FUNCTION_MARKER(0x800102E8, "GTEND.EXE");
    packet = pad_packet(0);
    controller_state_update(&ending_pad, packet);
    return ending_pad.pressed;
}

uint32 entry_apply(uint32 index)
{
    FUNCTION_MARKER(0x80010374, "GTEND.EXE");
    if (index >= ending_effects.sample_count)
        game_failure("ending sample", index);
    return ending_sound_play(&ending_effects.samples[index], 0);
}

uint32 frame_tick(void)
{
    uint32 frame, count;
    FUNCTION_MARKER(0x800103AC, "GTEND.EXE");
    frame = ending_movie.display + 1;
    ending_movie.display = frame;
    if (frame == 2)
        ending_movie.display = 0;
    count = ending_movie.frame_count;
    ending_movie.ready = 1;
    ++count;
    ending_movie.frame_count = count;
    return count;
}

uint32 ending_sound_play(const SOUND_SAMPLE *entry, uint32 alternate)
{
    FUNCTION_MARKER(0x80012058, "GTEND.EXE");
    if (alternate)
    {
        ending_sound_default_gain(entry, 0x4000, 0, 0);
        return ending_sound_default_gain(entry + 1, 0x4000, 127, 0);
    }
    return ending_sound_default_gain(entry, 0x4000, 64, 0);
}

uint32 pad_reset(PAD_STATE *state, uint8 delay, uint8 interval)
{
    *state = (PAD_STATE){0};
    for (uint32 i = 0; i < 16; ++i)
    {
        state->counters[i].delay = delay;
        state->counters[i].interval = interval;
    }
    return 64;
}

void pad_repeat(PAD_STATE *state, uint32 buttons, sint32 (*repeat)(BUTTON_REPEAT *, uint32))
{
    uint32 repeated = 0;
    for (uint32 i = 0; i < 16; ++i)
    {
        uint32 bit = 1u << i;
        repeated |= bit & repeat(&state->counters[i], buttons & bit);
    }
    state->repeated = (uint16)repeated;
}

sint32 pad_decode(PAD_STATE *state, const uint8 *packet, void (*clear)(PAD_STATE *), uint32 (*update)(PAD_STATE *, uint32), sint32 (*repeat)(BUTTON_REPEAT *, uint32))
{
    uint32 buttons = 0;
    uint32 readable = packet && !packet[0];
    if (readable)
    {
        buttons = (uint16) ~(packet[2] | packet[3] << 8);
        uint32 family = packet[1] & 0xF0;
        readable = family != 0x10 && family != 0x30 && family != 0x60;
        if (family == 0x20)
        {
            if (packet[5] >= 104)
                buttons |= 0x4000;
            if (packet[6] >= 104)
                buttons |= 0x8000;
            if (packet[7] >= 104)
                buttons |= 0x0400;
        }
    }
    if (readable)
        update(state, buttons);
    else
    {
        buttons = 0;
        clear(state);
    }
    pad_repeat(state, buttons, repeat);
    return 0;
}

uint32 controller_state_initialize(PAD_STATE *state)
{
    FUNCTION_MARKER(0x80016030, "GTEND.EXE");
    return pad_reset(state, 30, 10);
}

uint32 controller_state_update(PAD_STATE *state, const uint8 *packet)
{
    FUNCTION_MARKER(0x800160D0, "GTEND.EXE");
    return pad_decode(state, packet, controller_buttons_clear, controller_buttons_update, controller_repeat);
}

/* GTEND.EXE 80016530 */
/* GTOS.EXE 8003BA80 */
/* SCUS_941.94 8001341C */
void controller_buttons_clear(PAD_STATE *state)
{
    state->valid = state->held = state->pressed = state->released = 0;
}

/* GTEND.EXE 80016544 */
/* GTMENU.EXE 800419BC */
/* GTOS.EXE 8003BA94 */
/* SCUS_941.94 80013430 */
uint32 controller_buttons_update(PAD_STATE *state, uint32 buttons)
{
    uint32 valid = state->valid, previous = state->held;
    uint32 changed = previous ^ buttons;
    uint32 released = changed & previous;
    state->valid = 0xFFFF;
    state->held = (uint16)buttons;
    state->pressed = (uint16)(valid & changed & buttons);
    state->released = (uint16)(valid & released);
    return released;
}

/* GTEND.EXE 80016578 */
/* GTMENU.EXE 800419F0 */
/* GTOS.EXE 8003BAC8 */
/* SCUS_941.94 80013464 */
sint32 controller_repeat(BUTTON_REPEAT *state, uint32 pressed)
{
    if (!pressed)
    {
        state->count = 0;
        return 0;
    }
    uint32 count = state->count + 1;
    if (count == (uint32)state->delay + state->interval)
        count = state->delay;
    state->count = (uint16)count;
    return count == state->delay ? -1 : 0;
}

sint32 ending_movie_display_poll(void)
{
    FUNCTION_MARKER(0x8001047C, "GTEND.EXE");
    if (!(sint8)ending_movie.ready)
        return -1;
    if (!(sint8)ending_movie.enabled)
        return -1;
    if ((sint8)ending_movie.warmup <= 0)
        return ending_movie.display;
    ending_movie.warmup -= 1u;
    return -1;
}

uint32 ending_textured_quad_draw(uint8 *ordering, uint32 position, uint32 size, sint16 u, uint32 uv_size, uint16 tpage, uint16 clut, uint32 color)
{
    uint8 *primitive;
    uint32 y, bottom, dv;
    sint32 x, right, du, end_u;
    FUNCTION_MARKER(0x800106D8, "GTEND.EXE");
    x = (sint16)position;
    right = x + (sint16)size;
    y = position >> 16;
    bottom = y + (size >> 16);
    du = (sint16)uv_size;
    dv = uv_size >> 16;
    primitive = ending_frame.cursor;
    ending_frame.cursor = primitive + 40;
    AddPrim(ordering, primitive);
    end_u = u + du;
    ((uint16 *)primitive)[5] = (uint16)y;
    ((uint16 *)primitive)[9] = (uint16)y;
    primitive[13] = (uint8)0;
    primitive[21] = (uint8)0;
    primitive[3] = (uint8)9;
    ((uint32 *)primitive)[1] = color ^ 0x2D000000;
    ((uint16 *)primitive)[7] = clut;
    ((uint16 *)primitive)[11] = tpage;
    ((uint16 *)primitive)[4] = (uint16)x;
    ((uint16 *)primitive)[8] = (uint16)right;
    ((uint16 *)primitive)[12] = (uint16)x;
    ((uint16 *)primitive)[13] = (uint16)bottom;
    ((uint16 *)primitive)[16] = (uint16)right;
    ((uint16 *)primitive)[17] = (uint16)bottom;
    primitive[12] = (uint8)u;
    primitive[20] = (uint8)end_u;
    primitive[28] = (uint8)u;
    primitive[29] = (uint8)dv;
    primitive[36] = (uint8)end_u;
    primitive[37] = (uint8)dv;
    return gpu_packet_link((uintptr)primitive);
}

uint32 ending_draw(void)
{
    sint32 frame;
    uint32 metric, brightness;
    FUNCTION_MARKER(0x800107BC, "GTEND.EXE");
    ending_text_draw(&render_layers.ending_credits);
    frame = ending_movie_display_poll();
    if (frame >= 0)
    {
        metric = credits_remaining();
        brightness = metric << 1;
        if ((sint32)metric >= 64)
        {
            if (ending_movie.frame_count < 16)
                brightness = (ending_movie.frame_count << 3) - credits.fade;
            else
                brightness = 128 - credits.fade;
            if ((sint32)brightness < 0)
                brightness = 0;
        }
        brightness &= 0xFF;
        ending_textured_quad_draw(render_layers.ending_credits.current, 0x00300020, 0x013E01FE, 0, 0x009F00FF, 0x320 | (frame ? 0x1A : 0xA), 0, 0x01000000 | brightness | brightness << 8 | brightness << 16);
    }
    ending_shapes_draw(&render_layers.ending_credits);
    if ((sint32)credits.fade >= 300)
        credits.complete = 1;
    return 1;
}

uint32 ending_input(void)
{
    FUNCTION_MARKER(0x8001090C, "GTEND.EXE");
    render_tick();
    pad_poll_ports();
    if (controller_poll() & 8)
        credits.phase = 2;
    return 2;
}

uint32 ending_complete(void)
{
    FUNCTION_MARKER(0x80010958, "GTEND.EXE");
    return credits.complete;
}

uint32 ending_frames_wait_sixty(void)
{
    uint32 frame;
    FUNCTION_MARKER(0x80010968, "GTEND.EXE");
    for (frame = 0; frame < 60; ++frame)
    {
        frame_wait(1);
    }
    return 0;
}

uint32 ending_frame_wait_one(void)
{
    FUNCTION_MARKER(0x800109A0, "GTEND.EXE");
    return frame_wait(1);
}

uint32 ending_clear(void)
{
    uint32 frame;
    FUNCTION_MARKER(0x800109C0, "GTEND.EXE");
    ending_drawing_apply(0);
    for (frame = 0; frame < 4; ++frame)
    {
        PSX_RECT area = {0, 0, 640, 480};
        ClearImage(&area, 0, 0, 0);
        frame_wait(1);
    }
    return 0;
}

/* GTEND.EXE 8001B4F8 */
/* GTMENU.EXE 8004C068 */
/* GTOS.EXE 80047858 */
/* SCUS_941.94 8001B728 */
uint32 gpu_draw_mode(uint32 dither, uint32 display, uint16 texture_page)
{
    uint32 command = display ? 0xE1000200 : 0xE1000000;
    uint32 bits = texture_page & 0x9FF;
    if (dither)
        bits |= 0x400;
    return command | bits;
}

/* GTEND.EXE 8001B648 */
/* GTMENU.EXE 8004C1B8 */
/* GTOS.EXE 800479A8 */
/* SCUS_941.94 8001B878 */
uint32 gpu_draw_offset(sint16 x, sint16 y)
{
    return 0xE5000000 | (y & 0x7FFu) << 11 | x & 0x7FF;
}

/* GTEND.EXE 8001E264 */
/* GTMENU.EXE 80045930 */
/* GTOS.EXE 80041E54 */
/* SCUS_941.94 800163CC */
sint32 ending_path_separator(sint8 character)
{
    return character == 47 || character == 92;
}

void file_retry_hook(void)
{
    FUNCTION_MARKER(0x80013940, "GTEND.EXE");
}

/* GTEND.EXE 8001E784 */
/* GTOS.EXE 8004221C */
/* SCUS_941.94 80011548 */
/* SCUS_941.94 800168F8 */
/* GTOS.EXE 8002A474 */
/* GTOS.EXE 8002F2D0 */
/* GTMAIN.EXE 80028A58 */
/* GTMAIN.EXE 8006F11C */
/* GTMAIN.EXE 80071964 */
/* GTMAIN.EXE 8007D33C */
/* GTMENU.EXE 80010E54 */
/* GTMENU.EXE 80035F54 */
/* GTMENU.EXE 80035FB8 */
/* GTMENU.EXE 80045D44 */
void runtime_noop(void)
{
}

uint32 credits_layout(void)
{
    FUNCTION_MARKER(0x80011154, "GTEND.EXE");
    static const uint16 before[] = {240, 76, 20, 4, 84, 20, 84, 20};
    static const uint16 after[] = {100, 26, 26, 12, 26, 12, 26, 12};
    credits.count = 0;
    credits.height = 0;
    for (uint32 i = 0; i < sizeof(credit_sequence) / sizeof(credit_sequence[0]); ++i)
    {
        uint32 kind = credit_sequence[i].kind;
        if (kind == 8)
        {
            credits.height += 82;
            continue;
        }
        if (kind >= 8 || credits.count >= sizeof(credits.rows) / sizeof(credits.rows[0]))
            game_failure("GTEND credit sequence", i);
        CREDIT_ROW *row = &credits.rows[credits.count++];
        row->kind = kind;
        row->text = credit_sequence[i].text;
        row->font = kind == 3 || kind == 5 || kind == 7 ? 2 : 3;
        row->height = row->font == 3 ? 26 : 20;
        credits.height += before[kind];
        row->y = credits.height;
        row->width = font_string_width_measure(row->font, row->text);
        row->x = kind >= 6 ? 320 - row->width / 2 : 608 - row->width;
        credits.height += after[kind];
    }
    return 8;
}

uint32 credits_reset(void)
{
    FUNCTION_MARKER(0x800115B8, "GTEND.EXE");
    credits.scroll = 0;
    credits.phase = 0;
    credits.first = 0;
    credits.fade = 0;
    credits.complete = 0;
    credits.delay = 90;
    return credits.delay;
}

uint32 credits_remaining(void)
{
    uint32 distance;
    FUNCTION_MARKER(0x80011A58, "GTEND.EXE");
    distance = credits.height - (credits.scroll - 240);
    return (sint32)distance < 0 ? 0 : distance;
}

uint32 ending_text_draw(const ORDERING_LAYER *state)
{
    FUNCTION_MARKER(0x800115EC, "GTEND.EXE");
    uint32 fade = credits.fade < 128 ? 128 - credits.fade : 0;
    uint32 low = fade * 48 / 128, high = fade * 80 / 128;
    uint32 gray = high | high << 8 | high << 16;
    sint32 threshold = (sint32)credits.scroll - 510;
    while (credits.first < credits.count && (sint32)credits.rows[credits.first].y < threshold)
    {
        ++credits.first;
    }
    uint32 index = credits.first;
    while (index < credits.count)
    {
        const CREDIT_ROW *row = &credits.rows[index];
        ending_font_select(row->font);
        sint32 y = row->y - credits.scroll + 480;
        if (y >= 481)
            return 0;
        uint32 color = gray;
        if (row->kind == 0)
            color = high | low << 8 | low << 16;
        else if (row->kind == 1)
            color = low | low << 8 | high << 16;
        ending_text_color_set(color);
        ending_string_draw(state->current, row->x, y, row->text);
        ++index;
    }
    return index << 3;
}

uint32 ending_shapes_draw(const ORDERING_LAYER *state)
{
    uint8 *ordering;
    uint32 index = 0, result = 2;
    FUNCTION_MARKER(0x80011878, "GTEND.EXE");
    ordering = state->current;
    if ((sint32)credits.first > 0)
        index = credits.first - 1;
    while ((sint32)index < (sint32)credits.count)
    {
        const CREDIT_ROW *row = &credits.rows[index];
        uint32 y, left, right, bottom, corners[2];
        y = row->y - credits.scroll + 484;
        if ((sint32)y >= 481)
            break;
        left = (uint16)row->x;
        corners[0] = left | (y & 0xFFFF) << 16;
        right = (uint16)row->width;
        right = left + right - 1;
        bottom = (uint16)row->height;
        bottom += y - 1;
        corners[1] = right & 0xFFFF | (bottom & 0xFFFF) << 16;
        ending_rectangle_draw(ordering, corners, 0);
        ++index;
    }
    if ((sint32)credits.scroll < (sint32)(credits.height + 240))
    {
        credits.scroll += 2;
    }
    else
    {
        if (!credits.phase)
        {
            credits.phase = 1;
            credits.delay = 90;
        }
        else if (credits.phase == 1)
        {
            uint32 delay = credits.delay - 1;
            credits.delay = delay;
            if (!delay)
                credits.phase = 2;
        }
    }
    if (credits.phase == 2)
    {
        result = credits.fade + 3;
        if ((sint32)credits.fade < 300)
            credits.fade = result;
    }
    return result;
}

uint32 ending_font_select(sint32 font)
{
    FUNCTION_MARKER(0x800132CC, "GTEND.EXE");
    return font_select(&ending_text, font);
}

uint32 ending_text_color_set(uint32 color)
{
    FUNCTION_MARKER(0x800133B0, "GTEND.EXE");
    ending_text.color = ending_text.color & 0xFF000000 | color & 0xFFFFFF;
    return 0x80058B4E;
}

uint32 ending_string_draw(uint8 *ordering, sint32 x, sint32 y, const char *text)
{
    FUNCTION_MARKER(0x8001354C, "GTEND.EXE");
    return ending_glyph_string_draw(ordering, x, y, text);
}

uint32 ending_rectangle_draw(uint8 *ordering, const uint32 corners[2], uint32 color)
{
    uint8 *primitive;
    sint32 left, top, right, bottom;
    sint32 reversed;
    FUNCTION_MARKER(0x8001358C, "GTEND.EXE");
    top = (sint16)(corners[0] >> 16);
    left = (sint16)corners[0];
    bottom = (sint16)(corners[1] >> 16);
    reversed = bottom < top;
    top += reversed;
    bottom += reversed ^ 1;
    primitive = ending_frame.cursor;
    right = (sint16)corners[1];
    ((uint32 *)primitive)[0] = 0x05000000;
    reversed = right < left;
    left += reversed;
    right += reversed ^ 1;
    ((uint32 *)primitive)[1] = color ^ 0x29000000;
    ((uint16 *)primitive)[4] = (uint16)left;
    ((uint16 *)primitive)[5] = (uint16)top;
    ((uint16 *)primitive)[6] = (uint16)right;
    ((uint16 *)primitive)[7] = (uint16)top;
    ((uint16 *)primitive)[8] = (uint16)left;
    ((uint16 *)primitive)[9] = (uint16)bottom;
    ((uint16 *)primitive)[10] = (uint16)right;
    ((uint16 *)primitive)[11] = (uint16)bottom;
    AddPrim(ordering, primitive);
    ending_frame.cursor = primitive + 24;
    return gpu_packet_link((uintptr)primitive);
}

sint32 font_string_width_measure(sint32 font, const char *text)
{
    FUNCTION_MARKER(0x8001343C, "GTEND.EXE");
    uint32 width = 0;
    if ((uint32)font >= 4)
        return 0;
    while (*text)
    {
        uint8 code = (uint8)*text++;
        width += 1 + font_glyph_width_measure(&font_glyphs[font][code], (uint8)*text);
    }
    return width;
}

uint32 ending_catalog_load(void)
{
    FUNCTION_MARKER(0x80011B20, "GTEND.EXE");
    system_catalog_load();
    ending_file_error = 0;
    return 1;
}

/* GTEND.EXE 80015F08 */
/* GTOS.EXE 8003A984 */
uint32 ending_cd_mix_enable(uint32 enabled)
{
    uint32 previous, value;
    if (!spu_mmio_read(NULL, 0x1F801DAA, 2, &previous))
        game_failure("Native SPU halfword control read", 0x80015F08);
    value = enabled ? previous | 1 : previous & 0xFFFE;
    if (!spu_mmio_write(NULL, 0x1F801DAA, 2, value, 3))
        game_failure("Native SPU halfword control write", 0x80015F08);
    return previous;
}

void text_command(uint8 flags)
{
    FUNCTION_MARKER(0x8001339C, "GTEND.EXE");
    ending_text.color = ending_text.color & 0xFFFFFF | (flags | 0x64u) << 24;
}

const char *ending_sound_path_get(void)
{
    FUNCTION_MARKER(0x80013948, "GTEND.EXE");
    return ending_setting("sound");
}

void ordering_initialize(void)
{
    FUNCTION_MARKER(0x8001403C, "GTEND.EXE");
    static uint32 tables[2 * 32];
    ordering_init(&ending_frame.ordering, tables, 32);
}

uint32 ending_ordering_reset(sint32 mode)
{
    FUNCTION_MARKER(0x8001405C, "GTEND.EXE");
    if (mode == 0)
        return ending_ordering_clear(ending_frame.display);
    if (mode == 1)
        return ending_ordering_clear(ending_frame.draw);
    if (mode == 2)
    {
        ending_ordering_clear(0);
        ending_ordering_clear(1);
        return 0;
    }
    return mode < 2 ? 1 : 2;
}

uint8 *font_draw_mode(uint8 *ordering)
{
    uint8 *primitive;
    uint32 status, command;
    FUNCTION_MARKER(0x80014B24, "GTEND.EXE");
    status = gpu_display_status_get();
    command = ending_text.page | status & 0x600 | 0xE1000000;
    primitive = ending_frame.cursor;
    ((uint32 *)primitive)[0] = 0x01000000;
    ((uint32 *)primitive)[1] = command;
    AddPrim(ordering, primitive);
    ending_frame.cursor = primitive + 8;
    return primitive;
}

uint32 ending_glyph_string_draw(uint8 *ordering, sint32 x, sint32 y, const char *text)
{
    FUNCTION_MARKER(0x80014B7C, "GTEND.EXE");
    uint8 *link = font_draw_mode(ordering);
    uint32 result = gpu_packet_link((uintptr)link), cursor = x;
    while (*text)
    {
        const FONT_GLYPH *glyph = &ending_text.glyphs[(uint8)*text++];
        ending_frame.cursor = font_emit_glyph(&ending_text, link, ending_frame.cursor, glyph, cursor, y);
        result = font_glyph_width_measure(glyph, (uint8)*text);
        cursor += result + 1;
    }
    return result;
}

void ending_ordering_partition(void)
{
    FUNCTION_MARKER(0x8001420C, "GTEND.EXE");
    ordering_partition(&ending_frame.ordering);
}

void ending_ordering_submit(uint32 slot)
{
    FUNCTION_MARKER(0x8001437C, "GTEND.EXE");
    DrawOTag((uint32 *)ending_ordering_end(slot));
}

void display_current(void)
{
    FUNCTION_MARKER(0x800143A4, "GTEND.EXE");
    display_buffer(0);
    ending_drawing_apply(1);
}

uint32 ending_ordering_clear(uint32 slot)
{
    FUNCTION_MARKER(0x80015644, "GTEND.EXE");
    ORDERING_TABLE *table = &ending_frame.ordering;
    if (slot >= 2)
        game_failure("ending ordering slot", slot);
    return ordering_clear(table, slot, 0x80015644);
}

uint8 *ending_ordering_end(uint32 slot)
{
    FUNCTION_MARKER(0x800156C0, "GTEND.EXE");
    return ordering_end(&ending_frame.ordering, slot);
}

void display_buffer(uint32 alternate)
{
    uint32 slot;
    FUNCTION_MARKER(0x800156E8, "GTEND.EXE");
    slot = (alternate ? ending_frame.draw : ending_frame.display);
    PutDispEnv(&ending_frame.screens[slot]);
}

void ordering_submit_buffer(uint32 alternate)
{
    FUNCTION_MARKER(0x80012CD4, "GTEND.EXE");
    ending_ordering_submit((alternate ? ending_frame.draw : ending_frame.display));
}

uint32 text_begin(uint8 *ordering)
{
    FUNCTION_MARKER(0x800131D0, "GTEND.EXE");
    ending_text.link = font_draw_mode(ordering);
    return gpu_packet_link((uintptr)ending_text.link);
}

sint32 text_character(sint8 input_character)
{
    FUNCTION_MARKER(0x800130B8, "GTEND.EXE");
    font_draw_fixed(&ending_text, &ending_frame.cursor, input_character, ending_text.advance);
    return 0;
}

void ending_text_position_set(sint16 x, sint16 y)
{
    FUNCTION_MARKER(0x800131A0, "GTEND.EXE");
    ending_text.x = x;
    ending_text.y = y;
    ending_text.offset = 0;
}

void display_enable(void)
{
    FUNCTION_MARKER(0x80012D14, "GTEND.EXE");
    ResetGraph(1);
    display_current();
}

uint32 frame_clear(sint32 mode)
{
    FUNCTION_MARKER(0x80012D3C, "GTEND.EXE");
    ending_ordering_reset(mode);
    return primitive_buffer_select(mode);
}

void ending_frame_swap(sint32 mode)
{
    uint32 current;
    FUNCTION_MARKER(0x80012D68, "GTEND.EXE");
    current = ending_frame.display;
    ending_frame.display = ending_frame.draw;
    ending_frame.draw = current;
    if (mode == 2)
        DrawSync(0);
    if (mode == 1 || mode == 2)
        ending_frame_wait();
    display_current();
    if (!ending_frame.visible)
    {
        ending_display_mask_set(1);
        return;
    }
    return;
}

uint32 primitive_buffer_select(uint32 alternate)
{
    FUNCTION_MARKER(0x800143CC, "GTEND.EXE");
    return primitive_buffer_reset((alternate ? ending_frame.draw : ending_frame.display));
}

uint32 primitive_buffer_reset(uint32 slot)
{
    FUNCTION_MARKER(0x8001573C, "GTEND.EXE");
    return packet_buffer_select(&ending_frame, slot);
}

uint32 ending_sound_default_gain(const SOUND_SAMPLE *entry, uint32 scale, uint32 pan, sint32 priority)
{
    FUNCTION_MARKER(0x80013C08, "GTEND.EXE");
    return sound_play_gain(entry, scale, pan, priority, 0x4000);
}

uint32 sound_play_gain(const SOUND_SAMPLE *entry, uint32 scale, uint32 pan, sint32 priority, uint32 gain)
{
    FUNCTION_MARKER(0x80013C10, "GTEND.EXE");
    MENU_VOICE_PARAMS parameters;
    if (!gain)
        return 0;
    sint32 amplitude = (sint32)(scale * gain) / 0x4000;
    amplitude = (sint32)(amplitude * (uint32)entry->gain) / 0x4000;
    voice_pan(&parameters, amplitude, pan);
    parameters.pitch = (uint16)voice_pitch((uint32)entry->low << 8, entry->reference);
    parameters.duration = entry->duration;
    parameters.adsr1 = entry->adsr1;
    parameters.adsr2 = entry->adsr2;
    parameters.start = entry->start;
    parameters.priority = priority < 0 ? entry->priority : (uint8)priority;
    parameters.flags = entry->flags;
    return (uint32)voice_start(NULL, &parameters);
}

void ending_sound_sample_upload(uint32 spu_address, const uint8 *source, uint32 size)
{
    FUNCTION_MARKER(0x80016D30, "GTEND.EXE");
    if (!size)
        return;
    SpuSetTransferStartAddr(spu_address);
    SpuSetTransferMode(0);
    if (spu_write_host(source, size) != size || SpuIsTransferCompleted(1) != 1)
        game_failure("ending samples", size);
}

const char *ending_setting_find(const char *name, uint32 length)
{
    FUNCTION_MARKER(0x8001E874, "GTEND.EXE");
    return catalog_setting(name, length);
}

/* suffix distinguishes the existing GTMAIN address symbol */
const char *ending_setting(const char *name)
{
    FUNCTION_MARKER(0x8001E600, "GTEND.EXE");
    uint32 length = (uint32)strlen(name);
    const char *entry = ending_setting_find(name, length);
    return entry ? entry + length + 1 : NULL;
}

/* GTEND.EXE 80010A18 */
uint32 ending_run(void)
{
    FUNCTION_MARKER(0x80010A18, "GTEND.EXE");
    credits_layout();
    credits_reset();
    ending_tables_bind();
    ending_packets_bind();
    ending_display_init(14);
    render_initialize();
    render_enable(9);
    ending_frame_interval(4);
    render_layers.ending_credits = (ORDERING_LAYER){.priority = 0, .count = 32};
    ending_layer_insert(&render_layers.ending_credits);
    frame_wait(1);
    ending_display_mask_set(0);
    ending_clear();
    ending_background_set(0, 0, 0, 0);
    controller_initialize();
    ending_font_defaults(15);
    ending_scene_run();
    render_disable();
    render_wait();
    return ending_frames_wait_sixty();
}

uint32 ending_scene_run(void)
{
    uint32 result;
    FUNCTION_MARKER(0x80010D0C, "GTEND.EXE");
    frame_wait(1);
    display_enable();
    HD_CLOCK clock = {0};
    ending_hd = xport_hd;
    hd_begin_step(ending_hd);
    hd_end_step(&ending_frame);
    result = 0;
    while (!result)
    {
        gpu_frame_begin();
        sint32 previous = ending_hd;
        ending_hd = xport_hd;
        gpu_set_raster(!ending_hd);
        frame_poll();
        uint32 steps = hd_clock_steps(&clock, xport_frame(), 2);
        for (uint32 step = 0; step < steps; ++step)
        {
            frame_clear(0);
            ending_input();
            result = ending_complete();
            if (result)
                break;
            ending_draw();
            ending_frame_swap(0);
            hd_begin_step(ending_hd);
            ordering_submit_buffer(1);
            hd_end_step(&ending_frame);
            clock.cursor += clock.advance;
            if (previous != ending_hd)
            {
                clock.cursor = xport_frame();
                break;
            }
        }
        gpu_frame_end();
        if (!result)
            hd_present(hd_clock_phase(&clock));
    }
    gpu_set_raster(1);

    DrawSync(0);
    return result;
}

void ending_voices_stop_if_enabled(uint32 enabled)
{
    FUNCTION_MARKER(0x80016EC8, "GTEND.EXE");
    if (enabled)
        voices_stop_all();
}

SOUND_BANK ending_effects;

void ending_instrument_load(void)
{
    FUNCTION_MARKER(0x80011F94, "GTEND.EXE");
    sound_bank_load(&ending_effects, ending_sound_path_get(), 0x40000, 0, ending_sound_sample_upload);
}

/* resolve the original music configuration key */
const char *arcade_music_path_get(void)
{
    FUNCTION_MARKER(0x8002F18C, "GTOS.EXE");
    return arcade_setting("music.file");
}

ENDING_MOVIE ending_movie = {.frame_count = 1};

static void movie_start(void)
{
    ending_movie.frame_count = 1;
    if (xport_fmv_open_decoded("DATA/VIDEO_SOURCE/GT_09.STR", ending_movie_decode) <= 0)
        game_failure("GTEND movie open", 9);
}

uint32 render_initialize(void)
{
    ending_movie.enabled = 0;
    xport_fmv_close();
    return 0;
}

uint32 render_enable(uint8 clip)
{
    uint32 result;
    if (clip != 9)
        game_failure("GTEND movie clip", clip);
    ending_movie.enabled = 1;
    ending_movie.delay = 15;
    ending_movie.warmup = 2;
    ending_movie.ready = 0;
    ending_movie.display = 0;
    ending_movie.upload = 1;
    result = (uint32)xport_frame();
    ending_movie.last_frame = result;
    return result;
}

uint32 render_tick(void)
{
    XportFmvFrame frame;
    static const PSX_RECT pages[2] = {
        {640, 0,   256, 160},
        {640, 256, 256, 160},
    };
    sint32 delay, status;
    uint32 slot, result;
    if (!(sint8)ending_movie.enabled)
        return 0;
    delay = (sint8)ending_movie.delay;
    if (delay > 0)
    {
        ending_movie.delay = delay - 1;
        if (delay == 1)
            movie_start();
        return 0;
    }
    slot = ending_movie.upload;
    if (slot >= 2)
        game_failure("GTEND movie texture slot", slot);
    status = xport_fmv_next_vram(pages[slot].x, pages[slot].y, pages[slot].w, pages[slot].h, &frame);
    if (status == 1)
    {
        ending_movie.upload = slot + 1 == 2 ? 0 : slot + 1;
        frame_tick();
    }
    else if (status != 0 && status != 2)
        game_failure("GTEND movie frame", 9);
    result = (uint32)xport_frame();
    ending_movie.last_frame = result;
    return result;
}

uint32 render_disable(void)
{
    ending_movie.enabled = 0;
    xport_fmv_close();
    return 0;
}

uint32 render_wait(void)
{
    xport_fmv_close();
    return 0;
}
