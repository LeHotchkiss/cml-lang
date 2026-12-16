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

#define _arrlen(_ar) ( sizeof(_ar) / sizeof(*_ar) )
#define _stringify(_x) #_x
#define _message(_en, _ar) "+++ ENUM '" _stringify(_en) "' IS DESYNCED WITH '" _stringify(_ar) "' +++"
#define check_enum(_ar, _en) static_assert( _arrlen(_ar) >= (size_t)(_en::LAST), _message(_en, _ar))

namespace cml {
	static const char* g_aErrorTexts[] = {
        "Ok",

        "Stray identifier",
        "Stray number",
        "Stray keyword",
        "Stray string",
        "Stray table",
        "Stray array",
        "Braces mismatch",

        "Undefined file reference",
        "A non-string value is marked as reference",
        "Concat not in a table, or not from a table",
        "Can`t find concat source",
        "Can`t override value of different type",

        "Not a number",
        "Source file not found",
        "Unexpected EOF",
        "Source file version is incompatible",
        "Bad version value",
        "Undefined escape character",
        "Undefined number type suffix",

        "Stack overflow",
        "Stack underflow",
        "Referenced file size exceeds the limit",
        "Allocation failure"
    };
    check_enum(g_aErrorTexts, ETextError);

    static const char* g_aPathErrorTexts[] = {
        "Ok",
        "Entry not found",
        "Indexing a table",
        "Accessing a list with '.'",
        "Bad list index",
        "Bad name separator",
        "Bad path syntax"
    };
    check_enum(g_aPathErrorTexts, EPathError);

    static const char* g_aClassNames[] = {
        "NIL",
        "Table",
        "List",
        "Binary",
        "Integer",
        "Float",
        "String"
    };
    check_enum(g_aClassNames, EObjectClass);
    
    static const char* g_aBinaryErrorNames[] = {
        "Ok",

        "Not a CDF file",
        "File not found",
        "Unexpected EOF",
        "Incompatible file version",
        "Allocation failure",
        "Invalid name ID",
        "Invalid type index",
        "Types mismatch",
        "Writing error",
        "File`s number bit width is too big",
        "Compression error"
	};
	check_enum(g_aBinaryErrorNames, EBinaryError);

    const char* StringError(ETextError iType) {
        return g_aErrorTexts[(size_t)iType];
    }

    const char* StringError(EPathError iType) {
        return g_aPathErrorTexts[(size_t)iType];
    }

    const char* ClassString(EObjectClass iClass) {
        return g_aClassNames[(size_t)iClass];
    }
    
    const char* StringError(EBinaryError iClass) {
		return g_aBinaryErrorNames[(size_t)iClass];
	}
}
