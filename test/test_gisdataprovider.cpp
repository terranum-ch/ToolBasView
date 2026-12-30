#include <wx/file.h>

#include "gisdataprovider.h"
#include "gtest/gtest.h"
#include "test_param.h"

class TestGISOgrProvider : public ::testing::Test {
  protected:
    static void SetUpTestSuite() {
        GDALAllRegister();
        wxFileName::Mkdir(UNIT_TESTING_DATA_OUTPUT_PATH, wxS_DIR_DEFAULT, wxPATH_MKDIR_FULL);
    }
};

TEST_F(TestGISOgrProvider, OpenFailed) {
    // no crash when the file wasn't opened
    GISOgrProvider provider;
    EXPECT_FALSE(provider.GISOpen(""));
    EXPECT_FALSE(provider.GISOpen("not_existing.shp"));
    EXPECT_FALSE(provider.GISIsOpened());
    EXPECT_EQ(provider.GISGetFeatureCount(), 0);
    EXPECT_TRUE(provider.GISGetExtend() == nullptr);
    wxArrayString features;
    EXPECT_FALSE(provider.GISGetNextFeatureAsWktBuffer(&features, 10));
}

TEST_F(TestGISOgrProvider, OpenPathWithAccents) {
    wxFileName path(UNIT_TESTING_DATA_OUTPUT_PATH, wxString::FromUTF8("été.geojson"));
    wxFile file(path.GetFullPath(), wxFile::write);
    ASSERT_TRUE(
        file.Write("{\"type\":\"FeatureCollection\",\"features\":[{\"type\":\"Feature\",\"properties\":{},"
                   "\"geometry\":{\"type\":\"LineString\",\"coordinates\":[[0,0],[1,1]]}}]}"));
    file.Close();

    GISOgrProvider provider;
    ASSERT_TRUE(provider.GISOpen(path.GetFullPath()));
    EXPECT_EQ(provider.GISGetFeatureCount(), 1);
    wxArrayString features;
    ASSERT_TRUE(provider.GISGetNextFeatureAsWktBuffer(&features, 10));
    ASSERT_EQ(features.GetCount(), 1);
    EXPECT_EQ(features[0], "LINESTRING (0 0,1 1)");

    EXPECT_TRUE(provider.GISClose());
    EXPECT_EQ(provider.GISGetFeatureCount(), 0);
}
