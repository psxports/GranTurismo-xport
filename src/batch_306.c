#include "batch.h"

/* reset the GPU before applying the SCUS environments */
void sub_80011CF4(void)
{
    FUNCTION_MARKER(0x80011CF4, "SCUS_941.94");
    ResetGraph(1);
    sub_80012B10();
}

/* retain the original SCUS ordering and packet header addresses */
uint32 sub_80012A94(uint32 index)
{
    FUNCTION_MARKER(0x80012A94, "SCUS_941.94");
    return gt_ordering_clear_guest(index, 0x800A37E4, 0x800A37F0,
        0x800A37E0, 0x80036AD4, 0x80036AC0, 0x80012A94);
}

/* both images use the same reviewed PAD state mapping and SDK services */
void sub_80012F90(void)
{
    FUNCTION_MARKER(0x80012F90, "SCUS_941.94");
    gtmain_input_stop_when_ready();
}
