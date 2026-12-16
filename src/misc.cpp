#include "settings.h"

namespace cml {
    cml_alloc_t g_defaultAlloc;
    cml_openfile_t g_fpFileOpen = FileOpen;

    void SetFileCallback(cml_openfile_t fp) {
        g_fpFileOpen = fp;
    }
    
    hlib::IFile* FileOpen(const char* path, int modes) {
		return hlib::FileOpen(&g_defaultAlloc, path, modes);
	}
	
	void FileClose(hlib::IFile* fp) {
		hlib::FileClose(&g_defaultAlloc, fp);
	}
}
