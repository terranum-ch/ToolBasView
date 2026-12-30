#include "columntype.h"
#include "database.h"
#include "databaseresult.h"
#include "gtest/gtest.h"
#include "test_param.h"

// a real table: the temporary ones aren't in information_schema
class TestColumnType : public ::testing::Test {
  protected:
    DataBase m_db;
    const wxString m_table = "new_column type";

    void SetUp() override {
        ASSERT_TRUE(m_db.DataBaseOpen(UNIT_TESTING_DATA_PATH, "test_prj"));
        ASSERT_TRUE(m_db.DataBaseQueryNoResults(
            "DROP TABLE IF EXISTS `new_column type`; CREATE TABLE `new_column type` ("
            "id INT NOT NULL AUTO_INCREMENT PRIMARY KEY COMMENT 'it''s', a VARCHAR(20) CHARACTER SET latin1 COLLATE "
            "latin1_bin NOT NULL DEFAULT 'x''y', "
            "b TIMESTAMP NOT NULL DEFAULT current_timestamp() ON UPDATE current_timestamp(), n INT, m INT NOT NULL, "
            "ck INT DEFAULT 7 CHECK (ck > 0), g INT AS (n + 1) VIRTUAL) ENGINE=MyISAM DEFAULT CHARSET=utf8"));
    }

    void TearDown() override {
        EXPECT_TRUE(m_db.DataBaseQueryNoResults("DROP TABLE `new_column type`"));
    }

    wxString GetDefinition(const wxString& column) {
        EXPECT_TRUE(m_db.DataBaseQuery("SHOW CREATE TABLE `new_column type`"));
        DataBaseResult result;
        wxString text;
        m_db.DataBaseGetResults(&result);
        result.NextRow();
        result.GetValue(1, text);
        return text.Mid(text.Find("`" + column + "`")).BeforeFirst('\n').BeforeLast(',');
    }
};

TEST_F(TestColumnType, KeepAttributes) {
    EXPECT_TRUE(ChangeColumnType(m_db, m_table, "id", "FLOAT"));
    EXPECT_EQ(GetDefinition("id"), "`id` float NOT NULL AUTO_INCREMENT COMMENT 'it''s'");
    EXPECT_TRUE(ChangeColumnType(m_db, m_table, "a", "VARCHAR(50)"));
    EXPECT_EQ(GetDefinition("a"), "`a` varchar(50) CHARACTER SET latin1 COLLATE latin1_bin NOT NULL DEFAULT 'x''y'");
    EXPECT_TRUE(ChangeColumnType(m_db, m_table, "b", "DATETIME"));
    EXPECT_EQ(GetDefinition("b"), "`b` datetime NOT NULL DEFAULT current_timestamp() ON UPDATE current_timestamp()");
    EXPECT_TRUE(ChangeColumnType(m_db, m_table, "m", "VARCHAR(10)"));
    EXPECT_EQ(GetDefinition("m"), "`m` varchar(10) NOT NULL");
    EXPECT_TRUE(ChangeColumnType(m_db, m_table, "ck", "FLOAT"));
    EXPECT_EQ(GetDefinition("ck"), "`ck` float DEFAULT 7 CHECK (`ck` > 0)");
}

TEST_F(TestColumnType, NotSupported) {
    // default value isn't a number: the column isn't changed
    const wxString definition = GetDefinition("a");
    EXPECT_FALSE(ChangeColumnType(m_db, m_table, "a", "INTEGER"));
    EXPECT_EQ(GetDefinition("a"), definition);
    EXPECT_FALSE(ChangeColumnType(m_db, m_table, "g", "FLOAT"));
    EXPECT_FALSE(ChangeColumnType(m_db, m_table, "not_existing", "FLOAT"));
    EXPECT_FALSE(m_db.DataBaseHasResults());
}
