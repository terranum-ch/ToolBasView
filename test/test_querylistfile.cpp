#include <wx/mstream.h>

#include "gtest/gtest.h"
#include "querylistfile.h"

static std::vector<QueryListEntry> ReadText(const wxString& text) {
    const wxScopedCharBuffer buffer = text.utf8_str();
    wxMemoryInputStream stream(buffer.data(), buffer.length());
    return QueryListFile::Read(stream);
}

static wxString QueryRoundTrip(const wxString& query) {
    QueryListEntry entry;
    entry.name = "name";
    entry.is_query = true;
    entry.query = query;
    std::vector<QueryListEntry> entries = ReadText(QueryListFile::ToLine(entry, ""));
    return entries.size() == 1 ? entries[0].query : wxString("wrong number of entries");
}

TEST(TestQueryListFile, LineFormat) {
    // format of the existing files: must not change
    QueryListEntry entry;
    entry.name = "all lines";
    entry.is_query = true;
    entry.query = "SELECT *\nFROM lines";
    EXPECT_EQ(QueryListFile::ToLine(entry, "Cat"), "Cat\tall lines\t1\t0\tSELECT *###FROM lines\n");

    QueryListEntry category;
    category.name = "Cat";
    category.is_expanded = true;
    EXPECT_EQ(QueryListFile::ToLine(category, ""), "\tCat\t0\t1\t\n");
}

TEST(TestQueryListFile, QueryRoundTrip) {
    EXPECT_EQ(QueryRoundTrip("SELECT a,\n\tb\n\tFROM t"), "SELECT a,\n\tb\n\tFROM t");
    EXPECT_EQ(QueryRoundTrip("SELECT a\r\nFROM t\rWHERE b"), "SELECT a\nFROM t\nWHERE b");
    const wxString accents = wxString::FromUTF8("SELECT 'érosion'");
    EXPECT_EQ(QueryRoundTrip(accents), accents);
}

TEST(TestQueryListFile, NameWithSeparators) {
    QueryListEntry entry;
    entry.name = "a\tb\nc";
    std::vector<QueryListEntry> entries = ReadText(QueryListFile::ToLine(entry, ""));
    ASSERT_EQ(entries.size(), 1);
    EXPECT_EQ(entries[0].name, "a b c");
}

TEST(TestQueryListFile, NestedCategories) {
    // the last query is in A, after the nested category B: was an infinite loop
    std::vector<QueryListEntry> entries = ReadText(
        "\tA\t0\t1\t\n"
        "A\tB\t0\t0\t\n"
        "B\tq1\t1\t0\tSELECT 1\n"
        "A\tq2\t1\t0\tSELECT 2\n"
        "\tq3\t1\t0\tSELECT 3\n");
    ASSERT_EQ(entries.size(), 5);
    EXPECT_EQ(entries[0].parent, wxNOT_FOUND);
    EXPECT_TRUE(entries[0].is_expanded);
    EXPECT_EQ(entries[1].parent, 0);
    EXPECT_EQ(entries[2].parent, 1);
    EXPECT_EQ(entries[3].parent, 0);
    EXPECT_EQ(entries[4].parent, wxNOT_FOUND);
}

TEST(TestQueryListFile, IncorrectData) {
    // unknown parent: first level; incorrect and empty lines: skipped, the following ones are read
    std::vector<QueryListEntry> entries = ReadText(
        "\tq1\t1\t0\tSELECT 1\n"
        "unknown\tq2\t1\t0\tSELECT 2\n"
        "incorrect line\n"
        "\n"
        "\tq3\t1\t0\tSELECT 3");
    ASSERT_EQ(entries.size(), 3);
    EXPECT_EQ(entries[1].parent, wxNOT_FOUND);
    EXPECT_EQ(entries[2].query, "SELECT 3");

    EXPECT_TRUE(ReadText("").empty());
}
