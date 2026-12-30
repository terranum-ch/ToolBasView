#include <wx/file.h>
#include <wx/filename.h>

#include "gtest/gtest.h"
#include "queryhistoryfile.h"
#include "test_param.h"

static wxString HistoryPath() {
    wxFileName::Mkdir(UNIT_TESTING_DATA_OUTPUT_PATH, wxS_DIR_DEFAULT, wxPATH_MKDIR_FULL);
    const wxString path = wxFileName(UNIT_TESTING_DATA_OUTPUT_PATH, "history.txt").GetFullPath();
    if (wxFileName::FileExists(path)) {
        wxRemoveFile(path);
    }
    return path;
}

TEST(TestQueryHistoryFile, MultipleLines) {
    const wxString path = HistoryPath();
    EXPECT_TRUE(QueryHistoryFile::Read(path).IsEmpty());

    wxArrayString queries;
    queries.Add("SELECT a\nFROM t\n\nWHERE b = '\\n' ### comment");
    queries.Add(wxString::FromUTF8("SELECT 'é€'"));
    ASSERT_TRUE(QueryHistoryFile::Write(path, queries));
    ASSERT_TRUE(QueryHistoryFile::Write(path, queries));
    EXPECT_EQ(QueryHistoryFile::Read(path), queries);
}

TEST(TestQueryHistoryFile, PreviousFormatAndLimit) {
    const wxString path = HistoryPath();
    wxFile(path, wxFile::write).Write("SELECT 1\nSELECT 2\n");
    wxArrayString queries = QueryHistoryFile::Read(path);
    ASSERT_EQ(queries.GetCount(), 2);
    EXPECT_EQ(queries[1], "SELECT 2");

    queries.Add("SELECT 3", 2000);
    ASSERT_TRUE(QueryHistoryFile::Write(path, queries));
    queries = QueryHistoryFile::Read(path);
    EXPECT_EQ(queries.GetCount(), 1000);
    EXPECT_EQ(queries[0], "SELECT 1");
}
