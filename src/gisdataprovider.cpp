/***************************************************************************
                                                        gisdataprovider.cpp
                                        Generic class for providing GIS data
                             -------------------
    copyright            : (C) 2007 CREALP Lucien Schreiber
    email                : lucien.schreiber at crealp dot vs dot ch
 ***************************************************************************/

/***************************************************************************
 *                                                                         *
 *   This program is free software; you can redistribute it and/or modify  *
 *   it under the terms of the GNU General Public License as published by  *
 *   the Free Software Foundation; either version 2 of the License, or     *
 *   (at your option) any later version.                                   *
 *                                                                         *
 ***************************************************************************/

// comment doxygen

#include "gisdataprovider.h"

/*************************  GENERIC GIS PROVIDER ***************************/
IMPLEMENT_CLASS(GISDataProvider, wxObject);

GISDataProvider::GISDataProvider() {
    m_GISisOpen = FALSE;
}

GISDataProvider::~GISDataProvider() {}

bool GISDataProvider::GISOpen(const wxString& filename) {
    m_GISisOpen = TRUE;
    return TRUE;
}

OGREnvelope* GISDataProvider::GISGetExtend() {
    return NULL;
}

bool GISDataProvider::GISClose() {
    m_GISisOpen = FALSE;
    return TRUE;
}

bool GISDataProvider::GISIsOpened() {
    return m_GISisOpen;
}

/*************************  OGR GIS PROVIDER (SHP,...) ***************************/
GISOgrProvider::GISOgrProvider() {
    // m_NumOfVector		= 0;
    m_Layer = NULL;
    m_Datasource = NULL;
    m_iFeatureLoop = 0;
    m_LayerSpatType = GISSPATIAL_ERROR;
    m_OutputType = wkbUnknown;
}

GISOgrProvider::~GISOgrProvider() {
    if (GISIsOpened()) {
        GISOgrProvider::GISClose();
    }
}

/***************************************************************************/ /**
  @brief Open an OGR layer
  @details Try to open one of the supported ogr layer. The spatial type of the
  layer is then computed
  @param filename name and path of the layer to open
  @return  true if layer was sucessfully opened and spatial type computed, false
  if one failed
  @author Lucien Schreiber (c) CREALP 2008
  @date 22 September 2008
  *******************************************************************************/
bool GISOgrProvider::GISOpen(const wxString& filename) {
    m_Datasource = (GDALDataset*)GDALOpenEx(filename.utf8_str(), GDAL_OF_VECTOR | GDAL_OF_READONLY, NULL, NULL, NULL);

    if (m_Datasource != NULL) {
        GISDataProvider::GISOpen(filename);
        m_Layer = m_Datasource->GetLayer(0);
        if (m_Layer == NULL) {
            wxLogDebug(_T("No layer in file %s"), filename);
            GISClose();
            return FALSE;
        }
        m_Layer->ResetReading();

        wxLogDebug(_T("Opening vector file OK"));

        // compute spatial type
        m_LayerSpatType = GetLayerSpatialType();
        if (m_LayerSpatType == GISSPATIAL_ERROR) return FALSE;

        return TRUE;
    }

    // if we couldn't open the vector file try to know why
    // ERROR WITH WINDOWS WHY ???
    const char* myError = CPLGetLastErrorMsg();
    wxString myErrMsg = wxString::FromUTF8(myError);
    wxLogDebug(_T("Open vector failed for file %s, error msg is : %s"), filename.c_str(), myErrMsg.c_str());
    return FALSE;
}

OGREnvelope* GISOgrProvider::GISGetExtend() {
    // if returned value is not NULL then
    // caller must delete OGREnveloppe *
    // otherwise OGREnveloppe is deleted
    // here...
    if (m_Layer == NULL) return NULL;

    OGREnvelope* myEnveloppe = new OGREnvelope();
    // compute the extend
    if (m_Layer->GetExtent(myEnveloppe, TRUE) == OGRERR_NONE) {
        return myEnveloppe;
    } else {
        delete myEnveloppe;
    }
    return NULL;
}

long GISOgrProvider::GISGetFeatureCount() {
    if (m_Layer == NULL) return 0;

    return m_Layer->GetFeatureCount();
}

bool GISOgrProvider::GISGetNextFeatureAsWkT(wxString& wkbstring) {
    OGRFeature* poFeature;
    OGRGeometry* poGeometry;
    char* myExport;

    if (m_Layer == NULL || (poFeature = m_Layer->GetNextFeature()) == NULL) return FALSE;

    poGeometry = poFeature->GetGeometryRef();
    if (poGeometry != NULL) {
        if (wkbFlatten(poGeometry->getGeometryType()) == wkbLineString) {
            OGRLineString* poLine = (OGRLineString*)poGeometry;

            poLine->exportToWkt(&myExport);
            wkbstring = wxString::FromAscii(myExport);
            CPLFree(myExport);
        }
        m_iFeatureLoop++;
        OGRFeature::DestroyFeature(poFeature);
        return TRUE;
    }

    OGRFeature::DestroyFeature(poFeature);
    wxLogDebug(_T("No Geometery / Feature found"));
    return FALSE;
}

/***************************************************************************/ /**
  @brief Get Feature as text format
  @param featurelist adress of a valid array for storing the features.
  @param iBufferSize the number of feature to read (a value of 1000 seems nice)
  @details The geometries are exported in 2D (the only ones supported by MariaDB), features without
  geometry are ignored.
  @return  true if features were read, false at the end of the layer
  @author Lucien Schreiber (c) CREALP 2008
  @date 22 September 2008
  *******************************************************************************/
bool GISOgrProvider::GISGetNextFeatureAsWktBuffer(wxArrayString* featurelist, int iBufferSize) {
    if (m_Layer == NULL) return FALSE;

    bool bReturnValue = FALSE;

    // loop for reading multiple feature in memory
    // specify number of feature to read with iBuffersize
    for (int i = 0; i < iBufferSize; i++) {
        OGRFeature* poFeature = m_Layer->GetNextFeature();
        if (poFeature == NULL) {
            break;
        }
        bReturnValue = TRUE;

        OGRGeometry* poGeometry = poFeature->StealGeometry();
        OGRFeature::DestroyFeature(poFeature);
        if (poGeometry != NULL) {
            GISAddGeometryAsWkt(poGeometry, featurelist);
            OGRGeometryFactory::destroyGeometry(poGeometry);
        }
    }
    return bReturnValue;
}

void GISOgrProvider::GISAddGeometryAsWkt(OGRGeometry* geometry, wxArrayString* featurelist) {
    if (geometry->IsEmpty()) return;

    geometry->flattenTo2D();
    const OGRwkbGeometryType type = geometry->getGeometryType();

    // split multi-part geometries
    if (m_OutputType != wkbUnknown && type != m_OutputType && OGR_GT_GetSingle(type) == m_OutputType) {
        for (OGRGeometry* part : *geometry->toGeometryCollection()) {
            GISAddGeometryAsWkt(part, featurelist);
        }
        return;
    }

    char* myExport = NULL;
    if (type != m_OutputType && OGR_GT_GetCollection(type) == m_OutputType) {
        OGRGeometryCollection* multi = OGRGeometryFactory::createGeometry(m_OutputType)->toGeometryCollection();
        multi->addGeometry(geometry);
        multi->exportToWkt(&myExport);
        OGRGeometryFactory::destroyGeometry(multi);
    } else {
        geometry->exportToWkt(&myExport);
    }
    featurelist->Add(wxString::FromAscii(myExport));
    CPLFree(myExport);
}

bool GISOgrProvider::GISClose() {
    if (GISIsOpened()) {
        GDALClose(m_Datasource);
        m_Datasource = NULL;
        m_Layer = NULL;
        GISDataProvider::GISClose();
        return TRUE;
    }

    wxLogDebug(_T("Unable to close, no data open."));
    return FALSE;
}

/***************************************************************************/ /**
  @brief Return the spatial type of the layer
  @return  one of the #GISSPATIAL_TYPE
  @author Lucien Schreiber (c) CREALP 2008
  @date 22 September 2008
  *******************************************************************************/
GISSPATIAL_TYPE GISOgrProvider::GetLayerSpatialType() {
    OGRGeometry* poGeometry;
    OGRFeature* poFeature;
    GISSPATIAL_TYPE retvalue = GISSPATIAL_ERROR;

    wxASSERT(m_Layer);

    // computing features count, not able to know the
    // spatial type if no features are present.
    if (m_Layer->GetFeatureCount() <= 0) {
        wxLogError(_("Unable to add the layer, layer is empty"));
        return GISSPATIAL_ERROR;
    }

    // computing layer type (point, line, polygon or unknown)
    if ((poFeature = m_Layer->GetNextFeature()) == NULL) {
        wxLogError(_("Unable to read feature, layer may be corrupted"));
        return GISSPATIAL_ERROR;
    }

    wxString sLogType = _T("Layer type : ");
    poGeometry = poFeature->GetGeometryRef();
    if (poGeometry != NULL) {
        switch (OGR_GT_GetSingle(wkbFlatten(poGeometry->getGeometryType()))) {
            case wkbLineString:
                sLogType.Append(_T("Line"));
                retvalue = GISSPATIAL_LINE;
                break;
            case wkbPoint:
                sLogType.Append(_T("Point"));
                retvalue = GISSPATIAL_POINT;
                break;
            case wkbPolygon:
                sLogType.Append(_T("Polygon"));
                retvalue = GISSPATIAL_POLYGON;
                break;
            default:
                sLogType.Append(_T("Error"));
                retvalue = GISSPATIAL_ERROR;
                break;
        }
    }

    wxLogMessage(sLogType);

    OGRFeature::DestroyFeature(poFeature);

    if (retvalue == GISSPATIAL_ERROR) {
        wxLogDebug(_T("Error getting spatial layer type"));
    }

    // reset reading
    m_Layer->ResetReading();

    return retvalue;
}

/*************************  DB GIS PROVIDER (sqlite) ***************************/
GISDBProvider::GISDBProvider() {
    // m_NumOfVector		= 0;
    m_Layer = NULL;
    m_Datasource = NULL;
    m_iFeatureLoop = 0;
    m_LayerName = _T("");
    m_LayerType = wkbUnknown;
    m_pActiveDB = NULL;
}

GISDBProvider::~GISDBProvider() {}

bool GISDBProvider::GISOpen(const wxString& filename) {
    m_Datasource = (GDALDataset*)GDALOpenEx(filename.utf8_str(), GDAL_OF_VECTOR | GDAL_OF_UPDATE, NULL, NULL, NULL);
    if (m_Datasource != NULL) {
        GISDataProvider::GISOpen(filename);
        //		m_Layer = m_Datasource->GetLayer(0);
        //		m_Layer->ResetReading();

        wxLogDebug(_T("Opening Database vector file OK"));
        return TRUE;
    }

    // if we couldn't open the vector file try to know why
    // ERROR WITH WINDOWS WHY ???
    const char* myError = CPLGetLastErrorMsg();
    wxString myErrMsg = wxString::FromUTF8(myError);
    wxLogDebug(_T("Open vector failed for file %s, error msg is : %s"), filename.c_str(), myErrMsg.c_str());
    return FALSE;
}

bool GISDBProvider::GISOpen(DataBase* handle) {
    if (handle != NULL) {
        m_pActiveDB = handle;
        GISDataProvider::GISOpen(m_pActiveDB->DataBaseGetName());
        return TRUE;
    }
    wxLogDebug(_T("Database handle is null..."));
    return FALSE;
}

OGREnvelope* GISDBProvider::GISGetExtend() {
    // caller must delete the returned OGREnvelope, NULL if there are no geometries
    OGREnvelope myExtent;
    MYSQL_ROW row;
    tmArrayULong row_length;

    // query for the geometry enveloppe for all lines
    wxString sSentence = _T("SELECT Envelope(OBJECT_GEOMETRY) FROM ") + DataBase::DataBaseQuoteName(m_LayerName);
    if (m_pActiveDB->DataBaseQuery(sSentence) == false) {
        wxLogDebug(_T("Error computing extend"));
        return NULL;
    }

    // loop all lines
    while (m_pActiveDB->DataBaseGetNextRowResult(row, row_length) == true) {
        OGRGeometry* poGeometry = GISCreateDataBaseGeometry(row, row_length);
        if (poGeometry != NULL) {
            OGREnvelope oEnv;
            poGeometry->getEnvelope(&oEnv);
            myExtent.Merge(oEnv);
            OGRGeometryFactory::destroyGeometry(poGeometry);
        }
    }
    m_pActiveDB->DataBaseClearResults();

    if (!myExtent.IsInit()) return NULL;
    return new OGREnvelope(myExtent);
}

long GISDBProvider::GISGetFeatureCount() {
    wxString sSentence = wxString::Format(_T("SELECT  COUNT(*) FROM %s"), DataBase::DataBaseQuoteName(m_LayerName));
    long iRetVal = wxNOT_FOUND;
    if (m_pActiveDB->DataBaseQuery(sSentence)) {
        m_pActiveDB->DataBaseGetNextResult(iRetVal);
        m_pActiveDB->DataBaseClearResults();
    }
    return iRetVal;
}

int GISDBProvider::GISGetLayerCount() {
    return m_Datasource->GetLayerCount();
}

bool GISDBProvider::GISSetActiveLayer(const wxString& layername) {
    // fails if the table doesn't exist, no results if the table has no geometry
    wxArrayString myColumn;
    if (m_pActiveDB->DataBaseQuery(_T("SHOW COLUMNS FROM ") + DataBase::DataBaseQuoteName(layername) +
                                   _T(" LIKE 'OBJECT_GEOMETRY'")) == false) {
        return FALSE;
    }
    const bool bHasGeometry = m_pActiveDB->DataBaseHasResults() && m_pActiveDB->DataBaseGetNextResult(myColumn);
    m_pActiveDB->DataBaseClearResults();
    if (!bHasGeometry) {
        wxLogError(_("Table '%s' doesn't contain spatial data (no OBJECT_GEOMETRY column)"), layername);
        return FALSE;
    }

    m_LayerName = layername;
    // column type is the name of the geometry type, "geometry" supports all of them
    m_LayerType = OGRFromOGCGeomType(myColumn[1].utf8_str());
    return TRUE;
}

bool GISDBProvider::GISIsOldToolMapLayer() const {
    return m_LayerType == wkbMultiPoint &&
           (m_LayerName.IsSameAs(_T("generic_points"), false) || m_LayerName.IsSameAs(_T("generic_labels"), false) ||
            m_LayerName.IsSameAs(_T("generic_notes"), false));
}

OGRLayer* GISDBProvider::GISGetLayer(const wxString& layername) {
    //	// do not delete the returned layer... properties of datasource
    //	OGRLayer * myLayer = m_Datasource->GetLayerByName(layername.ToAscii());
    //	if (myLayer == NULL)
    //	{
    //		wxLogDebug(_T("No layer with name : %s"), layername.c_str());
    //	}
    //	return myLayer;
    return NULL;
}

bool GISDBProvider::GISComputeBoundingBox(wxString wktstring, OGREnvelope* enveloppe) {
    OGRSpatialReference mySpatRef;
    OGRLineString* myGeom;
    bool bReturnValue = FALSE;
    // OGREnvelope myEnveloppe;

    std::string nomtr((char const*)wktstring.mb_str(*wxConvCurrent));
    char* mypChar = (char*)nomtr.c_str();

    OGRErr myErr;
    myErr = OGRGeometryFactory::createFromWkt(mypChar, &mySpatRef, (OGRGeometry**)&myGeom);

    // check that a geometry was created
    if (myErr == 0) {
        // get the bounding box of the geometry
        myGeom->getEnvelope(enveloppe);
        bReturnValue = TRUE;

        // delete the geometry
        delete myGeom;
    } else
        wxLogDebug(_T("Unable to create geometry, error is %d"), myErr);

    // delete mypChar;
    return bReturnValue;
}

// array string is not used for mysql
bool GISDBProvider::GISComputeIndex(const wxArrayString& fields, const wxString& table) {
    wxString sSentence = wxString::Format(_T("CREATE SPATIAL INDEX sp_index ON %s (OBJECT_GEOMETRY);"),
                                          DataBase::DataBaseQuoteName(table));

    // the existing index was updated when adding the data
    if (m_pActiveDB->DataBaseQuery(_T("SHOW INDEX FROM ") + DataBase::DataBaseQuoteName(table) +
                                   _T(" WHERE Index_type = 'SPATIAL'")) &&
        m_pActiveDB->DataBaseHasResults()) {
        m_pActiveDB->DataBaseClearResults();
        wxLogMessage(_("Table '%s' already has a spatial index"), table);
        return true;
    }

    // process the query and return true if ok
    if (m_pActiveDB->DataBaseQueryNoResults(sSentence) == true) {
        return true;
    }

    wxLogDebug(_T("Not able to create index"));
    return false;
}

bool GISDBProvider::GISSetFeatureAsWkT(const wxString& wkbstring, bool bComputeExtend) {
    // double * rect;
    OGREnvelope myEnveloppe;
    wxString sSentence = _T("");

    // if we must compute the bounding box for new added line
    if (bComputeExtend) {
        // check if we can compute the enveloppe (a.k.a bounding box)
        if (GISComputeBoundingBox(wkbstring, &myEnveloppe)) {
            sSentence = wxString::Format(
                _T("INSERT INTO GENERIC_LINES ")
                _T("(WKT_GEOMETRY, MINX, MINY, MAXX, MAXY)")
                _T("VALUES (\"%s\", %f, %f, %f, %f)"),
                wkbstring.c_str(), myEnveloppe.MinX, myEnveloppe.MinY, myEnveloppe.MaxX, myEnveloppe.MaxY);
        }

    } else {
        sSentence = wxString::Format(_T("INSERT INTO GENERIC_LINES (WKT_GEOMETRY) VALUES (\"%s\")"), wkbstring.c_str());
    }

    // add WKT string to the database
    // warning the table must have a WKT_GEOMETRY field
    if (m_pActiveDB->DataBaseQuery(sSentence)) {
        return TRUE;
    }
    return FALSE;
}

// bcomputextend is not used for mysql
bool GISDBProvider::GISSetFeatureAsWkTBuffer(const wxArrayString& featurelist, bool bComputeExtend) {
    unsigned int i;
    wxString sSentence = _T("");

    for (i = 0; i < featurelist.GetCount(); i++) {
        sSentence.Append(
            wxString::Format(_T("INSERT INTO %s")
                             _T(" (OBJECT_GEOMETRY) VALUES (GeomFromText('%s')); "),
                             DataBase::DataBaseQuoteName(m_LayerName), featurelist.Item(i).c_str()));
    }

    // wxLogDebug(sSentence);

    if (sSentence.IsEmpty()) return true;

    return m_pActiveDB->DataBaseQueryNoResults(sSentence);
}

bool GISDBProvider::GISGetNextFeatureAsWkT(wxString& wkbstring) {
    //	OGRFeature *poFeature;
    //	OGRGeometry *poGeometry;
    //	char * myExport;
    //
    //	poFeature = m_Layer->GetNextFeature();
    //	poGeometry = poFeature->GetGeometryRef();
    //	if (poGeometry != NULL)
    //	{
    //		if (wkbFlatten(poGeometry->getGeometryType()) == wkbLineString )
    //		{
    //
    //			OGRLineString * poLine = (OGRLineString *) poGeometry;
    //
    //			poLine->exportToWkt(&myExport);
    //			wkbstring = wxString::FromAscii(myExport);
    //			delete myExport;
    //		}
    //
    //		wxLogDebug(_T("WKT : %s"), wkbstring.c_str());
    //
    //		m_iFeatureLoop ++;
    //		OGRFeature::DestroyFeature( poFeature );
    //		return TRUE;
    //
    //	}
    //
    //	OGRFeature::DestroyFeature( poFeature );
    //	wxLogDebug(_T("No Geometery / Feature found"));
    return FALSE;
}

bool GISDBProvider::GISClose() {
    if (GISIsOpened()) {
        // OGRDataSource::DestroyDataSource( m_Datasource);
        GISDataProvider::GISClose();
        return TRUE;
    }

    wxLogDebug(_T("Unable to close, no data open."));
    return FALSE;
}

OGRGeometry* GISDBProvider::GISGetFeatureByBuffer(const double& x, const double& y, const int& ibuffer,
                                                  int& iFidFound) {
    OGRGeometry* myFoundLine = NULL;
    long myRows = 0;

    // step one, create the buffer for point
    OGRGeometry* myBuffPoint = GISCreateBufferPoint(x, y, ibuffer);
    if (myBuffPoint != NULL) {
        // step two, calculate  use the spatial index
        if (GISSetSpatialFilter(m_LayerName, myBuffPoint)) {
            m_pActiveDB->DataBaseGetResultSize(NULL, &myRows);
            wxLogDebug(_T("Setting spatial filter OK, %ld results fetched"), myRows);
            if (m_pActiveDB->DataBaseHasResults()) {
                // step three, find the line
                myFoundLine = GISSearchLines(NULL, myBuffPoint, iFidFound);
            }
            // delete the temporary result set
            GISDeleteSpatialFilter(NULL);
        }
        OGRGeometryFactory::destroyGeometry(myBuffPoint);
    }

    return myFoundLine;
}

bool GISDBProvider::GISSetSpatialFilter(const wxString& table, OGRGeometry* enveloppe) {
    char* myExport;
    wxString sExport = _T("");

    enveloppe->exportToWkt(&myExport);
    sExport = wxString::FromAscii(myExport);
    CPLFree(myExport);

    // SELECT * FROM generic_lines WHERE MBRIntersects(GeomFromText('POINT(540000 155000)'), OBJECT_GEOMETRY)
    wxString sSentence = wxString::Format(
        _T("SELECT OBJECT_ID, OBJECT_GEOMETRY FROM %s WHERE ")
        _T("MBRIntersects(GeomFromText('%s'),OBJECT_GEOMETRY)"),
        DataBase::DataBaseQuoteName(table), sExport.c_str());

    if (m_pActiveDB->DataBaseQuery(sSentence)) {
        return TRUE;
    }

    return FALSE;
}

bool GISDBProvider::GISDeleteSpatialFilter(OGRLayer* templayer) {
    m_pActiveDB->DataBaseClearResults();
    return TRUE;
}

OGRGeometry* GISDBProvider::GISCreateDataBaseGeometry(MYSQL_ROW& row, const tmArrayULong& length, int geometry_col) {
    OGRGeometry* geometry = NULL;
    if (row[geometry_col] == NULL || length.Item(geometry_col) <= 4) return NULL;

    // Geometry columns will have the first 4 bytes contain the SRID.
    OGRGeometryFactory::createFromWkb(((unsigned char*)row[geometry_col]) + 4, NULL, &geometry,
                                      length.Item(geometry_col) - 4);
    return geometry;
}

/********************************* PRIVATE GIS DB FUNCTION *************************/

// delete the returned geometry when not more needed
OGRGeometry* GISDBProvider::GISCreateBufferPoint(const double& x, const double& y, const int& ibuffer) {
    OGRPoint myPoint;
    myPoint.setX(x);
    myPoint.setY(y);

    // show in the log
    // wxLogMessage (_("Selected point : %.*f, %.*f, buffer = %d"),2,x,2,y,ibuffer);

    // a buffer of 0 is an empty polygon
    if (ibuffer <= 0) return myPoint.clone();

    return myPoint.Buffer(ibuffer, 20);
}

OGRGeometry* GISDBProvider::GISSearchLines(OGRLayer* layer, OGRGeometry* pointbuffer, int& iFID) {
    // layer not used...

    iFID = 0;
    // int i=0;
    // bool bStatus = FALSE;
    //
    // OGRFeature *poFeature;
    OGRGeometry* iterateGeometry;
    MYSQL_ROW row;
    tmArrayULong row_length;

    // results are aleready created by setting spatial filter
    // now we iterate through the selected lines

    while (m_pActiveDB->DataBaseGetNextRowResult(row, row_length)) {
        iterateGeometry = GISCreateDataBaseGeometry(row, row_length, 1);
        if (iterateGeometry != NULL) {
            if (pointbuffer->Intersects(iterateGeometry)) {
                // get the FID
                iFID = atoi(row[0]);
                return iterateGeometry;
            }
            OGRGeometryFactory::destroyGeometry(iterateGeometry);
        }
    }

    return NULL;
}
