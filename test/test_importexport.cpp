#include <ogrsf_frmts.h>
#include <wx/file.h>

#include "database.h"
#include "databaseresult.h"
#include "gtest/gtest.h"
#include "tableexport.h"
#include "test_param.h"
#include "textimport.h"
#include "xlsxexport.h"

class TestImportExport : public ::testing::Test {
  protected:
    DataBase m_db;

    static void SetUpTestSuite() {
        GDALAllRegister();
        wxFileName::Mkdir(UNIT_TESTING_DATA_OUTPUT_PATH, wxS_DIR_DEFAULT, wxPATH_MKDIR_FULL);
    }

    void SetUp() override {
        ASSERT_TRUE(m_db.DataBaseOpen(UNIT_TESTING_DATA_PATH, "test_prj"));
    }

    static wxString OutputFile(const wxString& name) {
        return wxFileName(UNIT_TESTING_DATA_OUTPUT_PATH, name).GetFullPath();
    }

    static std::string ReadBytes(const wxString& filename) {
        wxFile file(filename);
        std::string bytes(file.Length(), '\0');
        file.Read(&bytes[0], bytes.size());
        return bytes;
    }

    wxString GetText(const wxString& query) {
        wxString value;
        EXPECT_TRUE(m_db.DataBaseQuery(query));
        m_db.DataBaseGetNextResult(value);
        m_db.DataBaseClearResults();
        return value;
    }
};

TEST_F(TestImportExport, SplitSQL) {
    wxArrayString statements = TextImport::SplitSQL(
        "-- a comment; with a separator\n--other comment\nSELECT a\nFROM t;\r\n\r\n"
        "INSERT INTO t VALUES('a;b', \"c;--d\", 'it''s; \\'; #', `e;f`); # end; \n"
        "/* removed; */ SELECT 5--1;;\n/*!40101 SET NAMES utf8; */;\nSELECT 'line\n-- text';\nSELECT 2");
    ASSERT_EQ(statements.GetCount(), 6);
    EXPECT_EQ(statements[0], "SELECT a\nFROM t");
    EXPECT_EQ(statements[1], "INSERT INTO t VALUES('a;b', \"c;--d\", 'it''s; \\'; #', `e;f`)");
    EXPECT_EQ(statements[2], "SELECT 5--1");
    EXPECT_EQ(statements[3], "/*!40101 SET NAMES utf8; */");
    EXPECT_EQ(statements[4], "SELECT 'line\n-- text'");
    EXPECT_EQ(statements[5], "SELECT 2");

    // not finished
    EXPECT_EQ(TextImport::SplitSQL("").GetCount(), 0);
    EXPECT_EQ(TextImport::SplitSQL("SELECT 'a;\\").GetCount(), 1);
    EXPECT_EQ(TextImport::SplitSQL("/* a").GetCount(), 0);
}

TEST_F(TestImportExport, ReadFile) {
    const wxString path = OutputFile("read.txt");
    const wxString expected = wxString::FromUTF8("é€");
    for (const std::string& bytes :
         {std::string("\xC3\xA9\xE2\x82\xAC"), std::string("\xEF\xBB\xBF\xC3\xA9\xE2\x82\xAC"), std::string("\xE9\x80"),
          std::string("\xFF\xFE\xE9\x00\xAC\x20", 6)}) {
        wxFile file(path, wxFile::write);
        file.Write(bytes.data(), bytes.size());
        file.Close();
        wxString text;
        EXPECT_TRUE(TextImport::ReadFile(path, text));
        EXPECT_EQ(text, expected) << bytes.size() << " bytes";
    }
    wxString text;
    EXPECT_FALSE(TextImport::ReadFile(OutputFile("not_existing.txt"), text));
}

TEST_F(TestImportExport, ImportTXT) {
    ASSERT_TRUE(m_db.DataBaseQueryNoResults("DROP TABLE IF EXISTS `new_txt import`"));
    // 30 columns, quotes, missing values, long text
    wxString header = "name";
    for (int i = 1; i < 30; i++) {
        header << "\tcol" << i;
    }
    const wxString text = "a \"quoted\" 'text' with \\ and ;";
    TextImport::Result result;
    ASSERT_TRUE(TextImport::ImportTXT(m_db, "new_txt import",
                                      header + "\r\n" + text + "\t\t3\r\n\r\n" + wxString('x', 5000) + "\n", result));
    EXPECT_EQ(result.imported, 2);
    EXPECT_EQ(result.skipped, 1);
    EXPECT_EQ(result.errors, 0);
    EXPECT_EQ(GetText("SELECT name FROM `new_txt import` WHERE col1 IS NULL AND col2 = '3'"), text);
    EXPECT_EQ(GetText("SELECT MAX(LENGTH(name)) FROM `new_txt import`"), "5000");

    // existing table
    EXPECT_FALSE(TextImport::ImportTXT(m_db, "new_txt import", header, result));
    EXPECT_TRUE(m_db.DataBaseQueryNoResults("DROP TABLE `new_txt import`"));
    EXPECT_FALSE(TextImport::ImportTXT(m_db, "new_txt import", "", result));

    // too many values
    ASSERT_TRUE(TextImport::ImportTXT(m_db, "new_txt import", "a\tb\n1\t2\t3\n4\t5", result));
    EXPECT_EQ(result.imported, 1);
    EXPECT_EQ(result.errors, 1);
    EXPECT_TRUE(m_db.DataBaseQueryNoResults("DROP TABLE `new_txt import`"));
}

TEST_F(TestImportExport, ExportCSV) {
    ASSERT_TRUE(m_db.DataBaseQueryNoResults(wxString::FromUTF8(
        "CREATE TEMPORARY TABLE tmp_csv (id INT, `a;b` TEXT) DEFAULT CHARSET=utf8;"
        "INSERT INTO tmp_csv VALUES (1, 'x;y'), (2, 'a \"q\"'), (3, 'l1\\nl2'), (4, NULL), (5, 'é€Ω')")));
    TableExport table_export(&m_db);
    const wxFileName path = wxFileName::DirName(UNIT_TESTING_DATA_OUTPUT_PATH);
    ASSERT_TRUE(table_export.ExportCSV("tmp_csv", path));
    const std::string start = "id;\"a;b\"\n1;\"x;y\"\n2;\"a \"\"q\"\"\"\n3;\"l1\nl2\"\n4;\n5;";
    EXPECT_EQ(ReadBytes(OutputFile("tmp_csv.csv")), "\xEF\xBB\xBF" + start + "é€Ω\n");

    // only the unsupported characters are replaced
    table_export.SetEncoding("windows-1252");
    ASSERT_TRUE(table_export.ExportCSV("tmp_csv", path, 5, true));
    EXPECT_EQ(ReadBytes(OutputFile("tmp_csv.csv")), "tmp_csv\n" + start + "\xE9\x80?\n");
    EXPECT_FALSE(table_export.ExportCSV("not_existing", path));
}

TEST_F(TestImportExport, SQLDump) {
    ASSERT_TRUE(m_db.DataBaseQueryNoResults(wxString::FromUTF8(
        "CREATE TEMPORARY TABLE `tmp dump` (id INT AUTO_INCREMENT PRIMARY KEY, t TEXT, d DATE, dt DATETIME, n DOUBLE, "
        "b BLOB, bi BIT(9), v VARCHAR(10), g GEOMETRY) DEFAULT CHARSET=utf8;"
        "INSERT INTO `tmp dump` VALUES (5, 'é \\'q\\' \"d\"; \\\\ \\n--x', '2026-01-02', '2026-01-02 03:04:05', 1.5, "
        "0x00FF27, b'100000001', '', GeomFromText('POINT(1 2)')), (6,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL);"
        "UPDATE `tmp dump` SET id = 0 WHERE id = 6")));
    TableExport table_export(&m_db);
    wxArrayString tables;
    tables.Add("tmp dump");
    wxString sql;
    ASSERT_TRUE(table_export.ExportSQLStructure(tables, sql));
    ASSERT_TRUE(table_export.ExportSQLData(tables, sql));
    ASSERT_TRUE(m_db.DataBaseQueryNoResults("DROP TEMPORARY TABLE `tmp dump`"));

    for (const wxString& statement : TextImport::SplitSQL(sql)) {
        EXPECT_TRUE(m_db.DataBaseQueryNoResults(statement)) << statement;
    }
    wxString sql_again;
    ASSERT_TRUE(table_export.ExportSQLStructure(tables, sql_again));
    ASSERT_TRUE(table_export.ExportSQLData(tables, sql_again));
    EXPECT_EQ(sql, sql_again);
    EXPECT_EQ(GetText("SELECT COUNT(*) FROM `tmp dump` WHERE id = 0 AND t IS NULL"), "1");
    EXPECT_EQ(GetText("SELECT AsText(g) FROM `tmp dump` WHERE id = 5"), "POINT(1 2)");
    EXPECT_EQ(GetText("SELECT HEX(b) FROM `tmp dump` WHERE id = 5"), "00FF27");
}

TEST_F(TestImportExport, ExportXLSX) {
    const wxString path = OutputFile("results.xlsx");
    wxArrayString columns;
    columns.Add("id");
    columns.Add(wxString::FromUTF8("données"));
    columns.Add("big");
    const wxString values[2][3] = {{"1", wxString::FromUTF8("été €"), "12345678901234567890"}, {"2.5", "=1+1", ""}};
    auto value = [&](long row, int col) { return values[row][col]; };
    // the second export replaces the file
    ASSERT_TRUE(ExportXLSX(path, columns, {true, false, true}, 1, value));
    ASSERT_TRUE(ExportXLSX(path, columns, {true, false, true}, 2, value));

    GDALDatasetUniquePtr dataset(GDALDataset::Open(path.utf8_str(), GDAL_OF_VECTOR));
    ASSERT_TRUE(dataset != nullptr);
    OGRLayer* layer = dataset->GetLayer(0);
    EXPECT_EQ(layer->GetFeatureCount(), 2);
    EXPECT_STREQ(layer->GetLayerDefn()->GetFieldDefn(1)->GetNameRef(), "données");
    EXPECT_EQ(layer->GetLayerDefn()->GetFieldDefn(0)->GetType(), OFTReal);
    EXPECT_EQ(layer->GetLayerDefn()->GetFieldDefn(2)->GetType(), OFTString);
    OGRFeatureUniquePtr feature(layer->GetNextFeature());
    EXPECT_STREQ(feature->GetFieldAsString(1), "été €");
    EXPECT_STREQ(feature->GetFieldAsString(2), "12345678901234567890");
    feature.reset(layer->GetNextFeature());
    EXPECT_DOUBLE_EQ(feature->GetFieldAsDouble(0), 2.5);
    EXPECT_STREQ(feature->GetFieldAsString(1), "=1+1");

    EXPECT_FALSE(ExportXLSX(OutputFile("not_existing_dir") + "/a.xlsx", columns, {}, 1, value));
    EXPECT_FALSE(ExportXLSX(path, columns, {}, 2000000, value));
}

TEST_F(TestImportExport, SQLDumpOldToolMapPoints) {
    // POINT in a MULTIPOINT column: can't be inserted again
    wxArrayString tables;
    tables.Add("generic_labels");
    tables.Add("generic_lines");
    wxString sql;
    ASSERT_TRUE(TableExport(&m_db).ExportSQLStructure(tables, sql));
    EXPECT_TRUE(sql.Contains("`OBJECT_GEOMETRY` point NOT NULL"));
    EXPECT_FALSE(sql.Contains("multipoint"));
    EXPECT_TRUE(sql.Contains("`OBJECT_GEOMETRY` linestring NOT NULL"));
}
