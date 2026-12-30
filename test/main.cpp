#include <gtest/gtest.h>
#include <wx/dir.h>

#include "test_param.h"

/// The tests modify the sample database: use a new copy, in the build folder.
static bool CopySampleDatabase() {
    if (wxFileName::DirExists(UNIT_TESTING_DATA_PATH) &&
        !wxFileName::Rmdir(UNIT_TESTING_DATA_PATH, wxPATH_RMDIR_RECURSIVE)) {
        return false;
    }

    const wxString copy = wxFileName(UNIT_TESTING_DATA_PATH, "test_prj").GetFullPath();
    if (!wxFileName::Mkdir(copy, wxS_DIR_DEFAULT, wxPATH_MKDIR_FULL)) {
        return false;
    }

    wxArrayString files;
    wxDir::GetAllFiles(wxFileName(UNIT_TESTING_SOURCE_PATH, "test_prj").GetFullPath(), &files, wxEmptyString,
                       wxDIR_FILES);
    for (const wxString& file : files) {
        if (!wxCopyFile(file, wxFileName(copy, wxFileName(file).GetFullName()).GetFullPath())) {
            return false;
        }
    }
    return !files.IsEmpty();
}

int main(int argc, char** argv) {
    wxInitialize();
    wxLog::SetActiveTarget(new wxLogStderr());
    ::testing::InitGoogleTest(&argc, argv);
    if (!CopySampleDatabase()) {
        wxLogError("Copying the sample database into '%s' failed", UNIT_TESTING_DATA_PATH);
        return 1;
    }
    return RUN_ALL_TESTS();
}
