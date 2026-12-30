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

TEST_F(TestGISOgrProvider, OutputType) {
    // multi-part, 3D, without geometry and single
    wxFileName path(UNIT_TESTING_DATA_OUTPUT_PATH, "multi.geojson");
    wxFile file(path.GetFullPath(), wxFile::write);
    const wxString feature = "{\"type\":\"Feature\",\"properties\":{},\"geometry\":";
    ASSERT_TRUE(file.Write("{\"type\":\"FeatureCollection\",\"features\":[" + feature +
                           "{\"type\":\"MultiLineString\",\"coordinates\":[[[0,0],[1,1]],[[2,2],[3,3]]]}}," + feature +
                           "null}," + feature + "{\"type\":\"LineString\",\"coordinates\":[[4,4,9],[5,5,9]]}}]}"));
    file.Close();

    GISOgrProvider provider;
    ASSERT_TRUE(provider.GISOpen(path.GetFullPath()));
    EXPECT_EQ(provider.GetLayerSpatialType(), GISSPATIAL_LINE);
    provider.GISSetOutputType(wkbLineString);

    // one feature by buffer: the feature without geometry doesn't stop the reading
    wxArrayString features;
    int buffers = 0;
    while (provider.GISGetNextFeatureAsWktBuffer(&features, 1)) {
        buffers++;
    }
    EXPECT_EQ(buffers, 3);
    ASSERT_EQ(features.GetCount(), 3);
    EXPECT_EQ(features[0], "LINESTRING (0 0,1 1)");
    EXPECT_EQ(features[1], "LINESTRING (2 2,3 3)");
    EXPECT_EQ(features[2], "LINESTRING (4 4,5 5)");

    ASSERT_TRUE(provider.GISClose());
    ASSERT_TRUE(provider.GISOpen(path.GetFullPath()));
    provider.GISSetOutputType(wkbMultiLineString);
    features.Clear();
    ASSERT_TRUE(provider.GISGetNextFeatureAsWktBuffer(&features, 10));
    ASSERT_EQ(features.GetCount(), 2);
    EXPECT_EQ(features[0], "MULTILINESTRING ((0 0,1 1),(2 2,3 3))");
    EXPECT_EQ(features[1], "MULTILINESTRING ((4 4,5 5))");
}

class TestGISDBProvider : public ::testing::Test {
  protected:
    DataBase m_db;
    GISDBProvider m_provider;

    void SetUp() override {
        ASSERT_TRUE(m_db.DataBaseOpen(UNIT_TESTING_DATA_PATH, "test_prj"));
        ASSERT_TRUE(m_provider.GISOpen(&m_db));
    }

    // temporary: the sample database isn't modified
    void CreateLayer(const wxString& name, const wxString& type) {
        ASSERT_TRUE(m_db.DataBaseQueryNoResults(
            "CREATE TEMPORARY TABLE " + name +
            " (OBJECT_ID INT UNSIGNED NOT NULL AUTO_INCREMENT PRIMARY KEY, OBJECT_GEOMETRY " + type +
            " NOT NULL) ENGINE=MyISAM"));
        ASSERT_TRUE(m_provider.GISSetActiveLayer(name));
    }
};

TEST_F(TestGISDBProvider, ActiveLayer) {
    EXPECT_TRUE(m_provider.GISSetActiveLayer("generic_lines"));
    EXPECT_EQ(m_provider.GISGetLayerType(), wkbLineString);
    EXPECT_FALSE(m_provider.GISIsOldToolMapLayer());
    EXPECT_EQ(m_provider.GISGetFeatureCount(), 368);
    EXPECT_TRUE(m_provider.GISSetActiveLayer("generic_points"));
    EXPECT_EQ(m_provider.GISGetLayerType(), wkbMultiPoint);
    EXPECT_TRUE(m_provider.GISIsOldToolMapLayer());
    EXPECT_FALSE(m_provider.GISSetActiveLayer("generic_dmn"));
    EXPECT_FALSE(m_provider.GISSetActiveLayer("not_existing"));
}

TEST_F(TestGISDBProvider, AddFeatures) {
    ASSERT_NO_FATAL_FAILURE(CreateLayer("tmp_lines", "LINESTRING"));
    EXPECT_TRUE(m_provider.GISGetExtend() == nullptr);

    wxArrayString features;
    EXPECT_TRUE(m_provider.GISSetFeatureAsWkTBuffer(features));
    features.Add("LINESTRING (10 20,30 40)");
    features.Add("LINESTRING (-5 25,12 90)");
    EXPECT_TRUE(m_provider.GISSetFeatureAsWkTBuffer(features));
    EXPECT_EQ(m_provider.GISGetFeatureCount(), 2);

    // max values must come from all the features, including the first one
    OGREnvelope* extent = m_provider.GISGetExtend();
    ASSERT_TRUE(extent != nullptr);
    EXPECT_DOUBLE_EQ(extent->MinX, -5);
    EXPECT_DOUBLE_EQ(extent->MinY, 20);
    EXPECT_DOUBLE_EQ(extent->MaxX, 30);
    EXPECT_DOUBLE_EQ(extent->MaxY, 90);
    delete extent;

    // can be asked again when the index exists
    EXPECT_TRUE(m_provider.GISComputeIndex(wxArrayString(), "tmp_lines"));
    EXPECT_TRUE(m_provider.GISComputeIndex(wxArrayString(), "tmp_lines"));

    // errors are returned
    features.Clear();
    features.Add("POINT (1 1)");
    EXPECT_FALSE(m_provider.GISSetFeatureAsWkTBuffer(features));
    EXPECT_EQ(m_provider.GISGetFeatureCount(), 2);
}

TEST_F(TestGISDBProvider, SearchFeature) {
    ASSERT_NO_FATAL_FAILURE(CreateLayer("tmp_search", "LINESTRING"));
    wxArrayString features;
    features.Add("LINESTRING (0 0,100 100)");  // its bounding box contains the point, but not the line
    features.Add("LINESTRING (0 80,50 80)");
    ASSERT_TRUE(m_provider.GISSetFeatureAsWkTBuffer(features));

    int id = 0;
    OGRGeometry* found = m_provider.GISGetFeatureByBuffer(20, 78, 5, id);
    ASSERT_TRUE(found != nullptr);
    EXPECT_EQ(id, 2);
    OGRGeometryFactory::destroyGeometry(found);

    EXPECT_TRUE(m_provider.GISGetFeatureByBuffer(20, 60, 5, id) == nullptr);

    // without buffer, on the line
    found = m_provider.GISGetFeatureByBuffer(20, 80, 0, id);
    ASSERT_TRUE(found != nullptr);
    EXPECT_EQ(id, 2);
    OGRGeometryFactory::destroyGeometry(found);
    EXPECT_FALSE(m_db.DataBaseHasResults());
}
