#include "database.h"
#include "databaseresult.h"
#include "gtest/gtest.h"
#include "ogr_geometry.h"
#include "test_param.h"

class TestDatabase : public ::testing::Test {
  protected:
    static DataBase* m_db;

    static void SetUpTestSuite() {
        if (m_db == nullptr) {
            m_db = new DataBase();
        }
    }

    static void TearDownTestSuite() {
        wxDELETE(m_db);
    }

    virtual void SetUp() {
        // create the output directory
        wxFileName output_path(UNIT_TESTING_DATA_OUTPUT_PATH, wxEmptyString);
        if (!output_path.Exists()) {
            ASSERT_TRUE(output_path.Mkdir());
        }
    }
};

DataBase* TestDatabase::m_db = nullptr;

TEST(TestGeneric, HaveGEOS) {
    ASSERT_TRUE(OGRGeometryFactory::haveGEOS());
}

TEST_F(TestDatabase, Empty) {
    ASSERT_TRUE(true);  // testing unit test
    ASSERT_TRUE(m_db != nullptr);
}

TEST_F(TestDatabase, DataBaseOpen) {
    ASSERT_TRUE(m_db->DataBaseOpen(UNIT_TESTING_DATA_PATH, "test_prj"));
    ASSERT_FALSE(m_db->DataBaseOpen(UNIT_TESTING_DATA_PATH, "test_prj_not_exist"));
    ASSERT_TRUE(m_db->DataBaseOpen(UNIT_TESTING_DATA_PATH, "test_prj"));
}

TEST_F(TestDatabase, DataBaseHasResults) {
    ASSERT_TRUE(m_db->DataBaseHasResults() == false);
    ASSERT_TRUE(m_db->DataBaseOpen(UNIT_TESTING_DATA_PATH, "test_prj"));
    ASSERT_TRUE(m_db->DataBaseQuery("SELECT OBJECT_ID FROM generic_lines"));
    ASSERT_TRUE(m_db->DataBaseHasResults());
    m_db->DataBaseClearResults();
}

TEST_F(TestDatabase, DataBaseQueryNoResults) {
    ASSERT_FALSE(m_db->DataBaseOpen(UNIT_TESTING_DATA_PATH, "test_prj_not_exist"));
    ASSERT_FALSE(m_db->DataBaseQueryNoResults("SELECT OBJECT_ID FROM generic_lines"));
    ASSERT_TRUE(m_db->DataBaseOpen(UNIT_TESTING_DATA_PATH, "test_prj"));
    ASSERT_TRUE(m_db->DataBaseQueryNoResults(_T("SELECT OBJECT_ID FROM generic_lines")));
    ASSERT_FALSE(m_db->DataBaseQueryNoResults(_T("SELECT COUNT(*) FROM generic_linesss")));
}

TEST_F(TestDatabase, ResultString) {
    ASSERT_TRUE(m_db->DataBaseOpen(UNIT_TESTING_DATA_PATH, "test_prj"));
    wxString myReturnedString = wxEmptyString;
    ASSERT_TRUE(m_db->DataBaseQuery(_T("SELECT OBJECT_DESC_0 FROM dmn_layer_object WHERE OBJECT_ID = 17")));
    ASSERT_TRUE(m_db->DataBaseGetNextResult(myReturnedString));
    ASSERT_TRUE(myReturnedString == wxString("bord d'érosion", wxConvUTF8));  // oid = 17
    ASSERT_FALSE(m_db->DataBaseGetNextResult(myReturnedString));
    ASSERT_TRUE(myReturnedString == wxEmptyString);
    m_db->DataBaseClearResults();

    ASSERT_TRUE(m_db->DataBaseQuery(_T("SELECT OBJECT_ID FROM dmn_layer_object WHERE OBJECT_ID = 17777")));
    ASSERT_FALSE(m_db->DataBaseGetNextResult(myReturnedString));
    ASSERT_TRUE(myReturnedString == wxEmptyString);
    ASSERT_FALSE(m_db->DataBaseHasResults());
}

TEST_F(TestDatabase, ResultArrayString) {
    ASSERT_TRUE(m_db->DataBaseOpen(UNIT_TESTING_DATA_PATH, "test_prj"));
    ASSERT_TRUE(m_db->DataBaseQuery(_T("SELECT * FROM dmn_layer_object WHERE OBJECT_ID = 17")));
    wxArrayString myResults;

    ASSERT_TRUE(m_db->DataBaseGetNextResult(myResults));
    ASSERT_TRUE(myResults.GetCount() == 13);  // 13 cols in dmn_layer_object
    ASSERT_TRUE(myResults.Item(4) == wxString("bord d'érosion", wxConvUTF8));
    m_db->DataBaseClearResults();
    // limit tests

    ASSERT_TRUE(m_db->DataBaseQuery(_T("SELECT OBJECT_ID FROM dmn_layer_object WHERE OBJECT_ID = 17")));
    ASSERT_TRUE(m_db->DataBaseGetNextResult(myResults));
    ASSERT_TRUE(myResults.GetCount() == 1);
    m_db->DataBaseClearResults();

    ASSERT_FALSE(m_db->DataBaseQuery(_T("SELECT OBJECT_ID FROM dmn_layer_object WHERE OBJCT_ID = 17777")));
    ASSERT_FALSE(m_db->DataBaseGetNextResult(myResults));
    ASSERT_TRUE(myResults.GetCount() == 0);
}

TEST_F(TestDatabase, CountResults) {
    ASSERT_TRUE(m_db->DataBaseOpen(UNIT_TESTING_DATA_PATH, "test_prj"));
    unsigned int myCols = 0;
    long myRows = 0;
    ASSERT_FALSE(m_db->DataBaseGetResultSize(&myCols, &myRows));
    ASSERT_TRUE(m_db->DataBaseQuery(_T("SELECT * FROM dmn_layer_object WHERE OBJECT_ID = 17")));
    ASSERT_TRUE(m_db->DataBaseGetResultSize(&myCols, nullptr));
    ASSERT_TRUE(myCols == 13);
    ASSERT_TRUE(m_db->DataBaseGetResultSize(nullptr, &myRows));
    ASSERT_TRUE(myRows == 1);
    myRows = 0;
    myCols = 0;
    ASSERT_TRUE(m_db->DataBaseGetResultSize(&myCols, &myRows));
    ASSERT_TRUE(myRows == 1 && myCols == 13);
    m_db->DataBaseClearResults();
}

TEST_F(TestDatabase, ResultLong) {
    ASSERT_TRUE(m_db->DataBaseOpen(UNIT_TESTING_DATA_PATH, "test_prj"));

    long myResult = 0;
    ASSERT_TRUE(m_db->DataBaseQuery(_T("SELECT OBJECT_ID FROM dmn_layer_object WHERE OBJECT_ID = 17")));
    ASSERT_TRUE(m_db->DataBaseGetNextResult(myResult));
    ASSERT_TRUE(myResult == 17);
    m_db->DataBaseClearResults();
}

TEST_F(TestDatabase, ResultArrayLong) {
    ASSERT_TRUE(m_db->DataBaseOpen(UNIT_TESTING_DATA_PATH, "test_prj"));
    ASSERT_TRUE(m_db->DataBaseQuery(_T("SELECT OBJECT_ID, OBJECT_CD FROM dmn_layer_object WHERE OBJECT_ID <= 17")));

    unsigned int myCols = 0;
    long myRows = 0;

    ASSERT_TRUE(m_db->DataBaseGetResultSize(&myCols, &myRows));
    ASSERT_TRUE(myCols == 2 && myRows == 17);

    wxArrayLong myResults;
    int i = 0;
    while (true) {
        bool bReturn = m_db->DataBaseGetNextResult(myResults);
        if (i < 17) {
            ASSERT_TRUE(bReturn == true);
        } else
            ASSERT_TRUE(bReturn == false);
        i++;
        if (!bReturn) break;
    }

    m_db->DataBaseClearResults();
    ASSERT_TRUE(
        m_db->DataBaseQuery(_T("SELECT OBJECT_ID FROM dmn_layer_object WHERE OBJECT_ID <= 17 ORDER BY OBJECT_ID")));
    ASSERT_TRUE(m_db->DataBaseGetNextResult(myResults));
    ASSERT_TRUE(m_db->DataBaseGetResultSize(&myCols, &myRows));
    ASSERT_TRUE(myCols == 1 && myRows == 17);
    m_db->DataBaseClearResults();
}

TEST_F(TestDatabase, ResultNull) {
    ASSERT_TRUE(m_db->DataBaseOpen(UNIT_TESTING_DATA_PATH, "test_prj"));
    const wxString query = "SELECT NULL, NULL";

    long long_value = -1;
    ASSERT_TRUE(m_db->DataBaseQuery(query));
    ASSERT_TRUE(m_db->DataBaseGetNextResult(long_value));
    EXPECT_EQ(long_value, 0);
    m_db->DataBaseClearResults();

    double double_value = -1;
    ASSERT_TRUE(m_db->DataBaseQuery(query));
    ASSERT_TRUE(m_db->DataBaseGetNextResult(double_value));
    EXPECT_EQ(double_value, 0);
    m_db->DataBaseClearResults();

    wxString text_value = "text";
    ASSERT_TRUE(m_db->DataBaseQuery(query));
    ASSERT_TRUE(m_db->DataBaseGetNextResult(text_value));
    EXPECT_TRUE(text_value.IsEmpty());
    m_db->DataBaseClearResults();

    // one row
    wxArrayLong longs;
    ASSERT_TRUE(m_db->DataBaseQuery(query));
    ASSERT_TRUE(m_db->DataBaseGetNextResult(longs));
    ASSERT_EQ(longs.GetCount(), 2);
    EXPECT_EQ(longs[1], 0);
    m_db->DataBaseClearResults();

    wxArrayDouble doubles;
    ASSERT_TRUE(m_db->DataBaseQuery(query));
    ASSERT_TRUE(m_db->DataBaseGetNextResult(doubles));
    ASSERT_EQ(doubles.GetCount(), 2);
    EXPECT_EQ(doubles[1], 0);
    m_db->DataBaseClearResults();

    // one column
    ASSERT_TRUE(m_db->DataBaseQuery(query));
    ASSERT_TRUE(m_db->DataBaseGetResults(longs));
    ASSERT_EQ(longs.GetCount(), 1);
    EXPECT_EQ(longs[0], 0);

    ASSERT_TRUE(m_db->DataBaseQuery(query));
    ASSERT_TRUE(m_db->DataBaseGetResults(doubles));
    ASSERT_EQ(doubles.GetCount(), 1);
    EXPECT_EQ(doubles[0], 0);
}

TEST_F(TestDatabase, ResultDouble) {
    ASSERT_TRUE(m_db->DataBaseOpen(UNIT_TESTING_DATA_PATH, "test_prj"));
    ASSERT_TRUE(m_db->DataBaseQuery(_T("SELECT TestFloat32 FROM layer_at10 WHERE OBJECT_ID = 369")));
    double value = 0;
    ASSERT_TRUE(m_db->DataBaseGetNextResult(value));
    EXPECT_NEAR(8.99, value, 0.01);
    ASSERT_TRUE(value == 8.99);
    m_db->DataBaseClearResults();
}

TEST_F(TestDatabase, ResultDoubleArray) {
    ASSERT_TRUE(m_db->DataBaseOpen(UNIT_TESTING_DATA_PATH, "test_prj"));
    ASSERT_TRUE(m_db->DataBaseQuery(_T("SELECT TestFloat32 FROM layer_at10 ORDER BY OBJECT_ID")));
    wxArrayDouble values;
    ASSERT_TRUE(m_db->DataBaseGetNextResult(values));
    ASSERT_TRUE(values.Item(0) == 6.00);
    m_db->DataBaseClearResults();
}

TEST_F(TestDatabase, ResultsStringArray) {
    ASSERT_TRUE(m_db->DataBaseOpen(UNIT_TESTING_DATA_PATH, "test_prj"));
    ASSERT_TRUE(m_db->DataBaseQuery(_T("SELECT TestText FROM layer_at10 ORDER BY OBJECT_ID")));
    wxArrayString myResults;
    ASSERT_TRUE(m_db->DataBaseGetResults(myResults));
    ASSERT_TRUE(myResults.GetCount() == 2);
    ASSERT_TRUE(myResults.Item(0) == _T("This is a test for the character length because it"));
    ASSERT_FALSE(m_db->DataBaseGetResults(myResults));
    ASSERT_TRUE(myResults.GetCount() == 0);
    ASSERT_TRUE(m_db->DataBaseQuery(_T("SELECT TestText FROM layer_at10 ORDER BY OBJECT_ID")));
    m_db->DataBaseClearResults();
}

TEST_F(TestDatabase, ResultsLongArray) {
    ASSERT_TRUE(m_db->DataBaseOpen(UNIT_TESTING_DATA_PATH, "test_prj"));
    ASSERT_TRUE(m_db->DataBaseQuery(_T("SELECT OBJECT_ID FROM layer_at10 ORDER BY OBJECT_ID")));
    wxArrayLong myResults;
    ASSERT_TRUE(m_db->DataBaseGetResults(myResults));
    ASSERT_TRUE(myResults.GetCount() == 2);
    ASSERT_TRUE(myResults.Item(1) == 369);
}

TEST_F(TestDatabase, ResultsDoubleArray) {
    ASSERT_TRUE(m_db->DataBaseOpen(UNIT_TESTING_DATA_PATH, "test_prj"));
    ASSERT_TRUE(m_db->DataBaseQuery(_T("SELECT TestFloat32 FROM layer_at10 ORDER BY OBJECT_ID")));
    wxArrayDouble myResults;
    ASSERT_TRUE(m_db->DataBaseGetResults(myResults));
    ASSERT_TRUE(myResults.GetCount() == 2);
    ASSERT_TRUE(myResults.Item(0) == 6.00);
    m_db->DataBaseClearResults();
}

TEST_F(TestDatabase, PathName) {
    ASSERT_TRUE(m_db->DataBaseOpen(UNIT_TESTING_DATA_PATH, "test_prj"));
    ASSERT_TRUE(m_db->DataBaseGetName() == _T("test_prj"));
    ASSERT_TRUE(m_db->DataBaseGetPath() == UNIT_TESTING_DATA_PATH);
    ASSERT_FALSE(m_db->DataBaseOpen(UNIT_TESTING_DATA_PATH, _T("no_existing_db")));
    ASSERT_TRUE(m_db->DataBaseGetName() == wxEmptyString);
    ASSERT_TRUE(m_db->DataBaseGetPath() == wxEmptyString);
}

TEST_F(TestDatabase, NumberQueries) {
    wxString myQueries = _T("SELECT * FROM COUCOU; INSERT INTO ..; SELECT ALL");
    ASSERT_EQ(m_db->DataBaseQueriesNumber(myQueries), 3);
}

TEST_F(TestDatabase, GetRawRow) {
    ASSERT_TRUE(m_db->DataBaseOpen(UNIT_TESTING_DATA_PATH, "test_prj"));
    ASSERT_TRUE(m_db->DataBaseQuery(
        _T("SELECT Envelope(OBJECT_GEOMETRY) FROM generic_lines WHERE OBJECT_ID = 1")));  // WHERE OBJECT_ID = 2")));
    MYSQL_ROW myRow;
    tmArrayULong myLength;
    ASSERT_TRUE(m_db->DataBaseGetNextRowResult(myRow, myLength));
    ASSERT_TRUE(myRow != NULL);
    ASSERT_TRUE(myLength.GetCount() > 0);
    ASSERT_FALSE(m_db->DataBaseGetNextRowResult(myRow, myLength));
    ASSERT_TRUE(myRow == NULL);
    ASSERT_TRUE(myLength.GetCount() == 0);
    m_db->DataBaseClearResults();
}

TEST_F(TestDatabase, CreateNewDatabase) {
    // remove database if existing
    wxFileName my_dirname(UNIT_TESTING_DATA_PATH, "new_db");
    if (my_dirname.Exists()) {
        m_db->DataBaseOpen(UNIT_TESTING_DATA_PATH, "new_db");
        m_db->DataBaseDelete();
        wxLogMessage("Removing: %s", my_dirname.GetFullPath());
    }
    ASSERT_FALSE(my_dirname.Exists());
    ASSERT_TRUE(m_db->DataBaseCreateNew(UNIT_TESTING_DATA_PATH, "new_db"));
}

TEST_F(TestDatabase, GetLastInsertID) {
    wxFileName db_path(UNIT_TESTING_DATA_PATH, "new_insert_id");
    if (db_path.Exists()) {
        m_db->DataBaseOpen(UNIT_TESTING_DATA_PATH, db_path.GetName());
        m_db->DataBaseDelete();
    }
    ASSERT_FALSE(db_path.Exists());

    ASSERT_TRUE(m_db->DataBaseCreateNew(UNIT_TESTING_DATA_PATH, db_path.GetName()));
    ASSERT_TRUE(m_db->DataBaseQueryNoResults(
        "CREATE TABLE Persons (PersonID int NOT NULL AUTO_INCREMENT, LastName varchar(255), PRIMARY KEY (PersonID));"));
    long myIID = m_db->DataBaseGetLastInsertedID();
    ASSERT_TRUE(myIID == wxNOT_FOUND);
    ASSERT_TRUE(m_db->DataBaseQueryNoResults("INSERT INTO Persons (LastName) VALUES ('Mr. SMITH');"));
    myIID = m_db->DataBaseGetLastInsertedID();
    ASSERT_TRUE(myIID != wxNOT_FOUND);
    wxLogMessage(_T("Last inserted ID = %ld"), myIID);
    myIID = m_db->DataBaseGetLastInsertedID();
    ASSERT_TRUE(myIID != wxNOT_FOUND);
}

TEST_F(TestDatabase, MultipleStatements) {
    ASSERT_TRUE(m_db->DataBaseOpen(UNIT_TESTING_DATA_PATH, "test_prj"));
    ASSERT_TRUE(
        m_db->DataBaseQueryNoResults("CREATE TEMPORARY TABLE multi (a INT); INSERT INTO multi VALUES (1); INSERT INTO "
                                     "multi VALUES (2), (3); -- end"));

    // errors of all the statements are detected
    EXPECT_FALSE(m_db->DataBaseQueryNoResults("INSERT INTO multi VALUES (4); INSERT INTO not_existing VALUES (5)"));
    EXPECT_FALSE(m_db->DataBaseQuery("SELECT * FROM multi; SELECT * FROM not_existing"));
    EXPECT_FALSE(m_db->DataBaseHasResults());

    // the first results are returned, the other ones don't block the next query
    long value = 0;
    ASSERT_TRUE(m_db->DataBaseQuery("INSERT INTO multi VALUES (6); SELECT COUNT(*) FROM multi; SELECT 100"));
    ASSERT_TRUE(m_db->DataBaseGetNextResult(value));
    EXPECT_EQ(value, 5);
    m_db->DataBaseClearResults();

    ASSERT_TRUE(m_db->DataBaseQueryNoResults("DELETE FROM multi WHERE a <= 3"));
    EXPECT_EQ(m_db->DataBaseGetAffectedRows(), 3);
    ASSERT_TRUE(m_db->DataBaseQueryNoResults("DROP TEMPORARY TABLE multi"));
}

TEST_F(TestDatabase, ResultsOwnership) {
    ASSERT_TRUE(m_db->DataBaseOpen(UNIT_TESTING_DATA_PATH, "test_prj"));
    DataBaseResult results;
    EXPECT_FALSE(results.HasResults());
    ASSERT_TRUE(m_db->DataBaseQuery("SELECT OBJECT_ID FROM generic_lines ORDER BY OBJECT_ID LIMIT 3"));
    ASSERT_TRUE(m_db->DataBaseGetResults(&results));
    EXPECT_FALSE(m_db->DataBaseHasResults());

    // other queries can be run and don't change the results
    wxArrayString columns;
    ASSERT_TRUE(m_db->DataBaseQuery("SHOW COLUMNS FROM generic_lines"));
    ASSERT_TRUE(m_db->DataBaseGetResults(columns));
    EXPECT_EQ(columns[0], "OBJECT_ID");

    EXPECT_TRUE(results.HasResults());
    EXPECT_EQ(results.GetRowCount(), 3);
    long value = 0;
    ASSERT_TRUE(results.NextRow());
    ASSERT_TRUE(results.GetValue(0, value));
    EXPECT_EQ(value, 1);

    // used again
    ASSERT_TRUE(m_db->DataBaseQuery("SELECT 42"));
    ASSERT_TRUE(m_db->DataBaseGetResults(&results));
    ASSERT_TRUE(results.NextRow());
    ASSERT_TRUE(results.GetValue(0, value));
    EXPECT_EQ(value, 42);
    results.Clear();
    EXPECT_FALSE(results.HasResults());
}

TEST_F(TestDatabase, OpenClearsPendingResults) {
    ASSERT_TRUE(m_db->DataBaseOpen(UNIT_TESTING_DATA_PATH, "test_prj"));
    ASSERT_TRUE(m_db->DataBaseQuery("SELECT 1"));
    EXPECT_TRUE(m_db->DataBaseOpen(UNIT_TESTING_DATA_PATH, "test_prj"));
}

TEST_F(TestDatabase, SamePathWithSeparator) {
    ASSERT_TRUE(m_db->DataBaseOpen(UNIT_TESTING_DATA_PATH, "test_prj"));
    EXPECT_TRUE(m_db->DataBaseOpen(UNIT_TESTING_DATA_PATH + wxFileName::GetPathSeparator(), "test_prj"));
    EXPECT_TRUE(m_db->DataBaseOpen(UNIT_TESTING_DATA_PATH, "test_prj"));
    // another path isn't supported
    EXPECT_FALSE(m_db->DataBaseOpen(wxFileName::DirName(UNIT_TESTING_DATA_PATH).GetPath(), "test_prj2"));
    EXPECT_TRUE(m_db->DataBaseOpen(UNIT_TESTING_DATA_PATH, "test_prj"));
}

TEST_F(TestDatabase, SpecialNames) {
    EXPECT_EQ(DataBase::DataBaseQuoteName("order"), "`order`");
    EXPECT_EQ(DataBase::DataBaseQuoteName("a`b"), "`a``b`");

    // names changed by MariaDB for the directory are refused
    EXPECT_FALSE(m_db->DataBaseCreateNew(UNIT_TESTING_DATA_PATH, "new-refused"));
    EXPECT_FALSE(m_db->DataBaseCreateNew(UNIT_TESTING_DATA_PATH, ""));

    // but existing directories can be used
    const wxString name = "new_with-dash";
    wxFileName path(UNIT_TESTING_DATA_PATH, name);
    if (!path.Exists()) {
        ASSERT_TRUE(wxFileName::Mkdir(path.GetFullPath()));
    }
    ASSERT_TRUE(m_db->DataBaseOpen(UNIT_TESTING_DATA_PATH, name));
    EXPECT_TRUE(m_db->DataBaseQueryNoResults("CREATE TABLE IF NOT EXISTS " + DataBase::DataBaseQuoteName("order x") +
                                             " (a INT)"));
    EXPECT_TRUE(m_db->DataBaseDelete());
    EXPECT_FALSE(path.Exists());
}
