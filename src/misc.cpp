#include "settings.h"

namespace cml {
    cml_alloc_t g_defaultAlloc;
    cml_openfile_t g_fpFileOpen = hlib::FileOpen;

    void SetFileCallback(cml_openfile_t fp) {
        g_fpFileOpen = fp;
    }
}
